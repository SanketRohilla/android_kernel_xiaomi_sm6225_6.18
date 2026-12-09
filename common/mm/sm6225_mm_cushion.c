// SPDX-License-Identifier: GPL-2.0-only
/*
 * SM6225-AD Proactive Watermark Cushion
 *
 * Keeps a small, RAM-scaled free-page cushion above WMARK_LOW by nudging
 * kswapd with a bounded watermark_boost before burst allocations drive free
 * memory into direct reclaim or order-0 swap-cluster failures.
 *
 * Pauses completely during system suspend via a freezable power-efficient
 * workqueue and PM notifier so s2idle sleep residency is unaffected.
 */

#define pr_fmt(fmt) "sm6225_mm_cushion: " fmt

#include <linux/atomic.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/ktime.h>
#include <linux/mm.h>
#include <linux/mmzone.h>
#include <linux/moduleparam.h>
#include <linux/notifier.h>
#include <linux/spinlock.h>
#include <linux/suspend.h>
#include <linux/vmstat.h>
#include <linux/workqueue.h>

#define CUSHION_MIN_POLL_MS	100U
#define CUSHION_MAX_POLL_MS	5000U
#define CUSHION_MAX_MB		256U
#define CUSHION_MAX_BOOST_PAGES	(16UL << (20 - PAGE_SHIFT))

static unsigned int cushion_mb;
module_param(cushion_mb, uint, 0644);
MODULE_PARM_DESC(cushion_mb, "Target cushion above WMARK_LOW in MiB (0 disables)");

static unsigned int poll_ms = 250;
module_param(poll_ms, uint, 0644);
MODULE_PARM_DESC(poll_ms, "Zone check interval in milliseconds (100-5000)");

static unsigned int cooldown_ms = 1000;
module_param(cooldown_ms, uint, 0644);
MODULE_PARM_DESC(cooldown_ms, "Minimum interval between kswapd nudges per zone (ms)");

static unsigned long wakeup_count;
module_param(wakeup_count, ulong, 0444);
MODULE_PARM_DESC(wakeup_count, "Count of proactive kswapd wakeups");

static atomic_t cushion_suspended = ATOMIC_INIT(0);
static u64 zone_last_wake_ns[MAX_NUMNODES][MAX_NR_ZONES];

static struct delayed_work cushion_work;

static void sm6225_cushion_check_zone(struct zone *z, int nid, int zid,
				      unsigned long cushion_pages, u64 now_ns,
				      u64 cooldown_ns)
{
	unsigned long free_pages, target_pages, deficit, boost_pages;
	unsigned long flags;

	if (!managed_zone(z) || zone_is_zone_device(z))
		return;

	free_pages = zone_page_state(z, NR_FREE_PAGES);
	target_pages = low_wmark_pages(z) + cushion_pages;
	if (free_pages >= target_pages)
		return;

	if (now_ns - zone_last_wake_ns[nid][zid] < cooldown_ns)
		return;

	if (READ_ONCE(z->watermark_boost))
		return;

	deficit = target_pages - free_pages;
	boost_pages = min(deficit, CUSHION_MAX_BOOST_PAGES);

	spin_lock_irqsave(&z->lock, flags);
	if (!z->watermark_boost)
		z->watermark_boost = boost_pages;
	spin_unlock_irqrestore(&z->lock, flags);

	zone_last_wake_ns[nid][zid] = now_ns;
	wakeup_count++;
	wakeup_kswapd(z, GFP_KERNEL, 0, (enum zone_type)zid);
}

static void sm6225_cushion_work_fn(struct work_struct *work)
{
	unsigned int cur_mb, cur_poll_ms, cur_cool_ms;
	unsigned long cushion_pages;
	u64 now_ns, cooldown_ns;
	int nid;

	if (atomic_read(&cushion_suspended))
		return;

	cur_mb = clamp(READ_ONCE(cushion_mb), 0U, CUSHION_MAX_MB);
	cur_poll_ms = clamp(READ_ONCE(poll_ms), CUSHION_MIN_POLL_MS,
			    CUSHION_MAX_POLL_MS);
	cur_cool_ms = clamp(READ_ONCE(cooldown_ms), CUSHION_MIN_POLL_MS, 10000U);

	if (cur_mb > 0) {
		cushion_pages = (unsigned long)cur_mb << (20 - PAGE_SHIFT);
		now_ns = ktime_get_boottime_ns();
		cooldown_ns = (u64)cur_cool_ms * NSEC_PER_MSEC;

		for_each_online_node(nid) {
			pg_data_t *pgdat = NODE_DATA(nid);
			int zid;

			if (!pgdat)
				continue;
			for (zid = 0; zid < MAX_NR_ZONES; zid++)
				sm6225_cushion_check_zone(&pgdat->node_zones[zid],
							  nid, zid,
							  cushion_pages,
							  now_ns, cooldown_ns);
		}
	}

	if (!atomic_read(&cushion_suspended))
		queue_delayed_work(system_freezable_power_efficient_wq,
				   &cushion_work, msecs_to_jiffies(cur_poll_ms));
}

static int sm6225_cushion_pm_notify(struct notifier_block *nb,
				    unsigned long event, void *unused)
{
	unsigned int cur_poll_ms;

	switch (event) {
	case PM_SUSPEND_PREPARE:
	case PM_HIBERNATION_PREPARE:
		atomic_set(&cushion_suspended, 1);
		cancel_delayed_work_sync(&cushion_work);
		break;
	case PM_POST_SUSPEND:
	case PM_POST_HIBERNATION:
		atomic_set(&cushion_suspended, 0);
		cur_poll_ms = clamp(READ_ONCE(poll_ms), CUSHION_MIN_POLL_MS,
				    CUSHION_MAX_POLL_MS);
		queue_delayed_work(system_freezable_power_efficient_wq,
				   &cushion_work, msecs_to_jiffies(cur_poll_ms));
		break;
	default:
		break;
	}
	return NOTIFY_DONE;
}

static struct notifier_block sm6225_cushion_pm_nb = {
	.notifier_call = sm6225_cushion_pm_notify,
};

static int __init sm6225_mm_cushion_init(void)
{
	unsigned long ram_mb = totalram_pages() >> (20 - PAGE_SHIFT);

	/* Scale default cushion safely to physical RAM (32 MiB on 4 GB, 48 MiB on 6+ GB). */
	cushion_mb = (ram_mb >= 4608UL) ? 48U : 32U;

	INIT_DELAYED_WORK(&cushion_work, sm6225_cushion_work_fn);
	register_pm_notifier(&sm6225_cushion_pm_nb);
	queue_delayed_work(system_freezable_power_efficient_wq,
			   &cushion_work, msecs_to_jiffies(5000));

	pr_info("initialized (ram=%lu MiB, cushion=%u MiB, poll=%u ms)\n",
		ram_mb, cushion_mb, poll_ms);
	return 0;
}
late_initcall(sm6225_mm_cushion_init);
