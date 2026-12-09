// SPDX-License-Identifier: GPL-2.0-only
/*
 * SM6225 Flash I/O Scheduler ("sm6225")
 *
 * Lightweight 3-tier FIFO scheduler designed for SM6225 UFS 2.2 / eMMC
 * single- and shallow-queue flash storage:
 *   - Tier 0 (UI Read): RT / elevated-priority synchronous reads (16 ms SLA)
 *   - Tier 1 (Sync):    Standard reads & sync/flush writes (48 ms SLA)
 *   - Tier 2 (Async):   Background/async writes (250 ms SLA, anti-starvation)
 *
 * Keeps ~25% of hardware queue tags free from async writeback bursts so
 * foreground UI reads never stall behind dirty-page flushing.
 */

#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/blkdev.h>
#include <linux/bio.h>
#include <linux/hardirq.h>
#include <linux/ioprio.h>
#include <linux/jiffies.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/sched.h>
#include <linux/sched/rt.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <trace/events/block.h>

#include "elevator.h"
#include "blk.h"
#include "blk-mq.h"
#include "blk-mq-sched.h"

enum sm6225_io_tier {
	SM_TIER_UI_READ = 0,
	SM_TIER_SYNC,
	SM_TIER_ASYNC,
	SM_NR_TIERS,
};

struct sm6225_io_data {
	spinlock_t lock;
	struct list_head dispatch;
	struct list_head fifo[SM_NR_TIERS];
	unsigned int expire_ms[SM_NR_TIERS];
	unsigned int sync_batch;
	unsigned int sync_dispatched;
	unsigned int async_depth;
};

static enum sm6225_io_tier sm6225_classify_rq(struct request *rq)
{
	u8 ioprio_class = IOPRIO_PRIO_CLASS(req_get_ioprio(rq));

	if (req_op(rq) == REQ_OP_READ &&
	    (ioprio_class == IOPRIO_CLASS_RT ||
	     (!in_interrupt() && (rt_task(current) || task_nice(current) < 0))))
		return SM_TIER_UI_READ;

	if (op_is_sync(rq->cmd_flags))
		return SM_TIER_SYNC;

	return SM_TIER_ASYNC;
}

static void sm6225_depth_updated(struct request_queue *q)
{
	struct sm6225_io_data *io = q->elevator->elevator_data;
	unsigned int depth = q->nr_requests;

	/* Reserve ~25% of tags from async writeback to protect foreground read latency. */
	io->async_depth = max_t(unsigned int, 1U, (depth * 3U) / 4U);
	blk_mq_set_min_shallow_depth(q, 1);
}

static void sm6225_limit_depth(blk_opf_t opf, struct blk_mq_alloc_data *data)
{
	struct sm6225_io_data *io;

	if (op_is_sync(opf))
		return;

	io = data->q->elevator->elevator_data;
	data->shallow_depth = io->async_depth;
}

static bool sm6225_bio_merge(struct request_queue *q, struct bio *bio,
			     unsigned int nr_segs)
{
	struct sm6225_io_data *io = q->elevator->elevator_data;
	enum sm6225_io_tier tier = op_is_sync(bio->bi_opf) ? SM_TIER_SYNC : SM_TIER_ASYNC;
	bool merged;

	spin_lock(&io->lock);
	merged = blk_bio_list_merge(q, &io->fifo[tier], bio, nr_segs);
	if (!merged && tier == SM_TIER_SYNC && bio_op(bio) == REQ_OP_READ)
		merged = blk_bio_list_merge(q, &io->fifo[SM_TIER_UI_READ], bio, nr_segs);
	spin_unlock(&io->lock);

	return merged;
}

static void sm6225_insert_requests(struct blk_mq_hw_ctx *hctx,
				   struct list_head *list,
				   blk_insert_t flags)
{
	struct request_queue *q = hctx->queue;
	struct sm6225_io_data *io = q->elevator->elevator_data;

	spin_lock(&io->lock);
	while (!list_empty(list)) {
		struct request *rq = list_first_entry(list, struct request, queuelist);

		list_del_init(&rq->queuelist);
		trace_block_rq_insert(rq);

		if (flags & BLK_MQ_INSERT_AT_HEAD) {
			list_add(&rq->queuelist, &io->dispatch);
			rq->fifo_time = jiffies;
		} else {
			enum sm6225_io_tier tier = sm6225_classify_rq(rq);

			rq->fifo_time = jiffies + msecs_to_jiffies(io->expire_ms[tier]);
			if (flags & BLK_MQ_INSERT_ORDERED)
				blk_mq_insert_ordered(rq, &io->fifo[tier]);
			else
				list_add_tail(&rq->queuelist, &io->fifo[tier]);
		}
	}
	spin_unlock(&io->lock);
}

static struct request *sm6225_pop_fifo(struct list_head *head)
{
	struct request *rq;

	if (list_empty(head))
		return NULL;
	rq = list_first_entry(head, struct request, queuelist);
	list_del_init(&rq->queuelist);
	return rq;
}

static bool sm6225_fifo_expired(struct list_head *head, unsigned long now)
{
	struct request *rq;

	if (list_empty(head))
		return false;
	rq = list_first_entry(head, struct request, queuelist);
	return time_after_eq(now, (unsigned long)rq->fifo_time);
}

static struct request *sm6225_dispatch_request(struct blk_mq_hw_ctx *hctx)
{
	struct sm6225_io_data *io = hctx->queue->elevator->elevator_data;
	const unsigned long now = jiffies;
	struct request *rq = NULL;

	spin_lock(&io->lock);

	rq = sm6225_pop_fifo(&io->dispatch);
	if (rq)
		goto unlock;

	/* Service expired async writes or enforce sync_batch anti-starvation cap. */
	if (!list_empty(&io->fifo[SM_TIER_ASYNC]) &&
	    (sm6225_fifo_expired(&io->fifo[SM_TIER_ASYNC], now) ||
	     io->sync_dispatched >= io->sync_batch)) {
		rq = sm6225_pop_fifo(&io->fifo[SM_TIER_ASYNC]);
		io->sync_dispatched = 0;
		goto unlock;
	}

	/* Service expired sync request before non-expired UI reads to uphold its SLA. */
	if (sm6225_fifo_expired(&io->fifo[SM_TIER_SYNC], now) &&
	    !sm6225_fifo_expired(&io->fifo[SM_TIER_UI_READ], now)) {
		rq = sm6225_pop_fifo(&io->fifo[SM_TIER_SYNC]);
		io->sync_dispatched++;
		goto unlock;
	}

	rq = sm6225_pop_fifo(&io->fifo[SM_TIER_UI_READ]);
	if (rq) {
		io->sync_dispatched++;
		goto unlock;
	}

	rq = sm6225_pop_fifo(&io->fifo[SM_TIER_SYNC]);
	if (rq) {
		io->sync_dispatched++;
		goto unlock;
	}

	rq = sm6225_pop_fifo(&io->fifo[SM_TIER_ASYNC]);
	if (rq)
		io->sync_dispatched = 0;

unlock:
	spin_unlock(&io->lock);
	return rq;
}

static void sm6225_finish_request(struct request *rq)
{
	/* No per-request allocations; nothing to release on completion. */
}

static bool sm6225_has_work(struct blk_mq_hw_ctx *hctx)
{
	struct sm6225_io_data *io = hctx->queue->elevator->elevator_data;
	int i;

	if (!list_empty_careful(&io->dispatch))
		return true;
	for (i = 0; i < SM_NR_TIERS; i++) {
		if (!list_empty_careful(&io->fifo[i]))
			return true;
	}
	return false;
}

static int sm6225_init_sched(struct request_queue *q, struct elevator_queue *eq)
{
	struct sm6225_io_data *io;
	int i;

	io = kzalloc_node(sizeof(*io), GFP_KERNEL, q->node);
	if (!io)
		return -ENOMEM;

	spin_lock_init(&io->lock);
	INIT_LIST_HEAD(&io->dispatch);
	for (i = 0; i < SM_NR_TIERS; i++)
		INIT_LIST_HEAD(&io->fifo[i]);

	io->expire_ms[SM_TIER_UI_READ] = 16;
	io->expire_ms[SM_TIER_SYNC] = 48;
	io->expire_ms[SM_TIER_ASYNC] = 250;
	io->sync_batch = 8;

	eq->elevator_data = io;
	blk_queue_flag_set(QUEUE_FLAG_SQ_SCHED, q);
	q->elevator = eq;
	sm6225_depth_updated(q);
	return 0;
}

static void sm6225_exit_sched(struct elevator_queue *eq)
{
	struct sm6225_io_data *io = eq->elevator_data;
	int i;

	WARN_ON_ONCE(!list_empty(&io->dispatch));
	for (i = 0; i < SM_NR_TIERS; i++)
		WARN_ON_ONCE(!list_empty(&io->fifo[i]));
	kfree(io);
}

#define SM_ATTR_SHOW(name, field)					\
static ssize_t sm6225_##name##_show(struct elevator_queue *e, char *page) \
{									\
	struct sm6225_io_data *io = e->elevator_data;			\
	return sysfs_emit(page, "%u\n", READ_ONCE(io->field));		\
}

#define SM_ATTR_STORE(name, field, min_v, max_v)			\
static ssize_t sm6225_##name##_store(struct elevator_queue *e,		\
				     const char *page, size_t count)	\
{									\
	struct sm6225_io_data *io = e->elevator_data;			\
	unsigned int val;						\
	int ret;							\
									\
	ret = kstrtouint(page, 0, &val);				\
	if (ret)							\
		return ret;						\
	WRITE_ONCE(io->field, clamp(val, (min_v), (max_v)));		\
	return count;							\
}

#define SM_ELV_ATTR(name, field, min_v, max_v)				\
	SM_ATTR_SHOW(name, field)					\
	SM_ATTR_STORE(name, field, min_v, max_v)

SM_ELV_ATTR(ui_read_expire_ms, expire_ms[SM_TIER_UI_READ], 1U, 1000U);
SM_ELV_ATTR(sync_expire_ms, expire_ms[SM_TIER_SYNC], 1U, 5000U);
SM_ELV_ATTR(async_expire_ms, expire_ms[SM_TIER_ASYNC], 10U, 30000U);
SM_ELV_ATTR(sync_batch, sync_batch, 1U, 64U);
SM_ELV_ATTR(async_depth, async_depth, 1U, 1024U);

static const struct elv_fs_entry sm6225_iosched_attrs[] = {
	__ATTR(ui_read_expire_ms, 0644, sm6225_ui_read_expire_ms_show, sm6225_ui_read_expire_ms_store),
	__ATTR(sync_expire_ms, 0644, sm6225_sync_expire_ms_show, sm6225_sync_expire_ms_store),
	__ATTR(async_expire_ms, 0644, sm6225_async_expire_ms_show, sm6225_async_expire_ms_store),
	__ATTR(sync_batch, 0644, sm6225_sync_batch_show, sm6225_sync_batch_store),
	__ATTR(async_depth, 0644, sm6225_async_depth_show, sm6225_async_depth_store),
	__ATTR_NULL
};

static struct elevator_type sm6225_iosched_type = {
	.ops = {
		.depth_updated		= sm6225_depth_updated,
		.limit_depth		= sm6225_limit_depth,
		.bio_merge		= sm6225_bio_merge,
		.insert_requests	= sm6225_insert_requests,
		.dispatch_request	= sm6225_dispatch_request,
		.finish_request		= sm6225_finish_request,
		.has_work		= sm6225_has_work,
		.init_sched		= sm6225_init_sched,
		.exit_sched		= sm6225_exit_sched,
	},
	.elevator_attrs = sm6225_iosched_attrs,
	.elevator_name = "sm6225",
	.elevator_owner = THIS_MODULE,
};

static int __init sm6225_iosched_init(void)
{
	return elv_register(&sm6225_iosched_type);
}

static void __exit sm6225_iosched_exit(void)
{
	elv_unregister(&sm6225_iosched_type);
}

module_init(sm6225_iosched_init);
module_exit(sm6225_iosched_exit);

MODULE_AUTHOR("SanketRohilla");
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("SM6225 3-tier Flash I/O scheduler");
