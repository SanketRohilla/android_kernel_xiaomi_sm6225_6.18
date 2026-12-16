// SPDX-License-Identifier: GPL-2.0
/*
 * ColorOS / OPLUS userspace compatibility & EEVDF UX bridge for Linux 6.18 (cos variant)
 *
 * 1. Exposes /proc/nandswap/{fn_enable,dev_life} and /proc/oplus_mem/swappiness_para
 *    used by ColorOS init.oplus.nandswap.sh for RAM Expansion + zram swappiness.
 * 2. Exposes /proc/oplus_scheduler/sched_assist/{sched_assist_enabled,sched_assist_scene,
 *    ux_task,ux_task_app,im_flag,im_flag_app} and /proc/oplus_binder/{async_ux_enable,
 *    ux_flag,all_tasks_ux_sts}.
 * 3. Implements native 6.18 EEVDF UX boost (tighter virtual deadline, Gold-core
 *    idle wake placement, and sync Binder UX inheritance) via ACK vendor hooks.
 */
#include <linux/atomic.h>
#include <linux/cpumask.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/pid.h>
#include <linux/proc_fs.h>
#include <linux/rcupdate.h>
#include <linux/sched.h>
#include <linux/sched/topology.h>
#include <linux/sched/signal.h>
#include <linux/sched/task.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <trace/hooks/binder.h>
#include <trace/hooks/sched.h>
#include "../android/binder_internal.h"

static int nandswap_fn_enable;
static int nandswap_dev_life;
static int oplus_vm_swappiness = 160;
static int oplus_direct_swappiness = 60;

static int sched_assist_enabled = 1;
static int sched_assist_scene;
static int binder_async_ux_enable = 1;
static pid_t last_queried_pid;

#define COS_UX_SLOT		5
#define COS_UX_MASK		0xFFULL
#define COS_IM_SHIFT		8
#define COS_IM_MASK		0xFFULL
#define COS_INH_SHIFT		16
#define COS_INH_MASK		0xFFULL

#define SA_OPT_SET		(1 << 7)
#define SA_OPT_RESET		(1 << 8)
#define UX_EEVDF_SLICE_NS	500000ULL

static inline u64 cos_read_meta(const struct task_struct *p)
{
#ifdef CONFIG_ANDROID_VENDOR_OEM_DATA
	return READ_ONCE(p->android_vendor_data1[COS_UX_SLOT]);
#else
	return 0;
#endif
}

static void cos_update_ux_bits(struct task_struct *p, u8 ux_state, u8 im_flag,
			       bool set_ux, bool set_im)
{
#ifdef CONFIG_ANDROID_VENDOR_OEM_DATA
	u64 old, new;

	do {
		old = READ_ONCE(p->android_vendor_data1[COS_UX_SLOT]);
		new = old;
		if (set_ux)
			new = (new & ~COS_UX_MASK) | (ux_state & COS_UX_MASK);
		if (set_im)
			new = (new & ~(COS_IM_MASK << COS_IM_SHIFT)) |
			      (((u64)im_flag & COS_IM_MASK) << COS_IM_SHIFT);
	} while (cmpxchg(&p->android_vendor_data1[COS_UX_SLOT], old, new) != old);
#endif
}

static void cos_adjust_inherit(struct task_struct *p, int delta)
{
#ifdef CONFIG_ANDROID_VENDOR_OEM_DATA
	u64 old, new;
	int cnt;

	do {
		old = READ_ONCE(p->android_vendor_data1[COS_UX_SLOT]);
		cnt = (int)((old >> COS_INH_SHIFT) & COS_INH_MASK) + delta;
		if (cnt < 0)
			cnt = 0;
		else if (cnt > 250)
			cnt = 250;
		new = (old & ~(COS_INH_MASK << COS_INH_SHIFT)) |
		      (((u64)cnt & COS_INH_MASK) << COS_INH_SHIFT);
	} while (cmpxchg(&p->android_vendor_data1[COS_UX_SLOT], old, new) != old);
#endif
}

static bool cos_is_builtin_ux_comm(const struct task_struct *p)
{
	return !strcmp(p->comm, "surfaceflinger") ||
	       !strcmp(p->comm, "RenderThread") ||
	       !strcmp(p->comm, "android.ui") ||
	       !strcmp(p->comm, "android.anim") ||
	       !strncmp(p->comm, "hwuiTask", 8) ||
	       !strncmp(p->comm, "OplusScreenDeco", 15);
}

static inline bool cos_is_ux(const struct task_struct *p)
{
	u64 meta = cos_read_meta(p);

	if ((meta & COS_UX_MASK) || ((meta >> COS_INH_SHIFT) & COS_INH_MASK) ||
	    ((meta >> COS_IM_SHIFT) & COS_IM_MASK))
		return true;
	return cos_is_builtin_ux_comm(p);
}

static int nandswap_fn_show(struct seq_file *m, void *v)
{
	seq_printf(m, "%d\n", nandswap_fn_enable);
	return 0;
}

static int nandswap_fn_open(struct inode *inode, struct file *file)
{
	return single_open(file, nandswap_fn_show, NULL);
}

static ssize_t nandswap_fn_write(struct file *file, const char __user *buf,
				 size_t count, loff_t *ppos)
{
	char kbuf[16];
	size_t len = min(count, sizeof(kbuf) - 1);
	int val;

	if (copy_from_user(kbuf, buf, len))
		return -EFAULT;
	kbuf[len] = '\0';
	if (kstrtoint(strim(kbuf), 10, &val) == 0)
		nandswap_fn_enable = val ? 1 : 0;
	return count;
}

static const struct proc_ops nandswap_fn_ops = {
	.proc_open	= nandswap_fn_open,
	.proc_read	= seq_read,
	.proc_write	= nandswap_fn_write,
	.proc_lseek	= seq_lseek,
	.proc_release	= single_release,
};

static int nandswap_devlife_show(struct seq_file *m, void *v)
{
	seq_printf(m, "%d\n", nandswap_dev_life);
	return 0;
}

static int nandswap_devlife_open(struct inode *inode, struct file *file)
{
	return single_open(file, nandswap_devlife_show, NULL);
}

static ssize_t nandswap_devlife_write(struct file *file, const char __user *buf,
				      size_t count, loff_t *ppos)
{
	char kbuf[16];
	size_t len = min(count, sizeof(kbuf) - 1);
	int val;

	if (copy_from_user(kbuf, buf, len))
		return -EFAULT;
	kbuf[len] = '\0';
	if (kstrtoint(strim(kbuf), 10, &val) == 0)
		nandswap_dev_life = val ? 1 : 0;
	return count;
}

static const struct proc_ops nandswap_devlife_ops = {
	.proc_open	= nandswap_devlife_open,
	.proc_read	= seq_read,
	.proc_write	= nandswap_devlife_write,
	.proc_lseek	= seq_lseek,
	.proc_release	= single_release,
};

static int swappiness_para_show(struct seq_file *m, void *v)
{
	seq_printf(m, "vm_swappiness=%d direct_swappiness=%d\n",
		   oplus_vm_swappiness, oplus_direct_swappiness);
	return 0;
}

static int swappiness_para_open(struct inode *inode, struct file *file)
{
	return single_open(file, swappiness_para_show, NULL);
}

static ssize_t swappiness_para_write(struct file *file, const char __user *buf,
				     size_t count, loff_t *ppos)
{
	char kbuf[64];
	size_t len = min(count, sizeof(kbuf) - 1);
	char *s;
	int val;

	if (copy_from_user(kbuf, buf, len))
		return -EFAULT;
	kbuf[len] = '\0';
	s = strim(kbuf);
	if (strncmp(s, "vm_swappiness=", 14) == 0) {
		if (kstrtoint(s + 14, 10, &val) == 0)
			oplus_vm_swappiness = val;
	} else if (strncmp(s, "direct_swappiness=", 18) == 0) {
		if (kstrtoint(s + 18, 10, &val) == 0)
			oplus_direct_swappiness = val;
	}
	return count;
}

static const struct proc_ops swappiness_para_ops = {
	.proc_open	= swappiness_para_open,
	.proc_read	= seq_read,
	.proc_write	= swappiness_para_write,
	.proc_lseek	= seq_lseek,
	.proc_release	= single_release,
};

static int int_proc_open(struct inode *inode, struct file *file)
{
	return 0;
}

static ssize_t int_proc_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
	int *valp = pde_data(file_inode(file));
	char kbuf[24];
	int len = scnprintf(kbuf, sizeof(kbuf), "%d\n", READ_ONCE(*valp));

	return simple_read_from_buffer(buf, count, ppos, kbuf, len);
}

static ssize_t int_proc_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
	int *valp = pde_data(file_inode(file));
	char kbuf[24];
	size_t len = min(count, sizeof(kbuf) - 1);
	int val;

	if (copy_from_user(kbuf, buf, len))
		return -EFAULT;
	kbuf[len] = '\0';
	if (kstrtoint(strim(kbuf), 10, &val) == 0)
		WRITE_ONCE(*valp, val);
	return count;
}

static const struct proc_ops int_proc_ops = {
	.proc_open	= int_proc_open,
	.proc_read	= int_proc_read,
	.proc_write	= int_proc_write,
};

static int cos_apply_ux_pid(pid_t pid, int val, bool same_tgid_only, bool is_im)
{
	struct task_struct *task;
	u8 orig, next;

	rcu_read_lock();
	task = find_task_by_vpid(pid);
	if (task)
		get_task_struct(task);
	rcu_read_unlock();

	if (!task)
		return -ESRCH;

	if (same_tgid_only && task->tgid != current->tgid) {
		put_task_struct(task);
		return -EPERM;
	}

	if (is_im) {
		cos_update_ux_bits(task, 0, (u8)(val & 0xFF), false, true);
	} else {
		orig = (u8)(cos_read_meta(task) & COS_UX_MASK);
		if (val & SA_OPT_RESET)
			next = 0;
		else if (val & SA_OPT_SET)
			next = orig | (u8)(val & ~(SA_OPT_SET | SA_OPT_RESET) & 0xFF);
		else if (val == 0)
			next = 0;
		else
			next = orig & (u8)(~(val & 0xFF));
		cos_update_ux_bits(task, next, 0, true, false);
	}
	put_task_struct(task);
	return 0;
}

static ssize_t ux_task_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
	uintptr_t flags = (uintptr_t)pde_data(file_inode(file));
	bool is_im = !!(flags & 1);
	bool app_only = !!(flags & 2);
	char kbuf[64];
	char *s, *tok;
	char *args[4] = { NULL, NULL, NULL, NULL };
	size_t len = min(count, sizeof(kbuf) - 1);
	int n = 0, pid = 0, val = 0;

	if (copy_from_user(kbuf, buf, len))
		return -EFAULT;
	kbuf[len] = '\0';
	s = strim(kbuf);

	while ((tok = strsep(&s, " \t")) && n < 4) {
		if (*tok)
			args[n++] = tok;
	}
	if (n == 0)
		return count;

	if (!strcmp(args[0], "r") && n >= 2 && kstrtoint(args[1], 10, &pid) == 0) {
		WRITE_ONCE(last_queried_pid, pid);
		return count;
	}

	if (!strcmp(args[0], "p") && n >= 3) {
		if (kstrtoint(args[1], 10, &pid) == 0 && kstrtoint(args[2], 10, &val) == 0)
			cos_apply_ux_pid(pid, val, app_only, is_im);
	} else if (n == 2 && kstrtoint(args[0], 10, &pid) == 0 && kstrtoint(args[1], 10, &val) == 0) {
		cos_apply_ux_pid(pid, val, app_only, is_im);
	} else if (n >= 4 && kstrtoint(args[2], 10, &pid) == 0 && kstrtoint(args[3], 10, &val) == 0) {
		cos_apply_ux_pid(pid, val, true, is_im);
	}
	return count;
}

static ssize_t ux_task_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
	char kbuf[192];
	struct task_struct *task;
	pid_t pid = READ_ONCE(last_queried_pid);
	int len;

	if (!pid)
		pid = current->pid;

	rcu_read_lock();
	task = find_task_by_vpid(pid);
	if (task)
		get_task_struct(task);
	rcu_read_unlock();

	if (task) {
		u64 meta = cos_read_meta(task);
		len = scnprintf(kbuf, sizeof(kbuf),
				"comm=%s pid=%d tgid=%d ux_state=0x%02llx inherit=%llu im_flag=0x%02llx\n",
				task->comm, task->pid, task->tgid,
				meta & COS_UX_MASK,
				(meta >> COS_INH_SHIFT) & COS_INH_MASK,
				(meta >> COS_IM_SHIFT) & COS_IM_MASK);
		put_task_struct(task);
	} else {
		len = scnprintf(kbuf, sizeof(kbuf), "Task not found\n");
	}
	return simple_read_from_buffer(buf, count, ppos, kbuf, len);
}

static const struct proc_ops ux_task_proc_ops = {
	.proc_open	= int_proc_open,
	.proc_read	= ux_task_read,
	.proc_write	= ux_task_write,
};

#if IS_ENABLED(CONFIG_ANDROID_VENDOR_HOOKS) && IS_ENABLED(CONFIG_ANDROID_VENDOR_OEM_DATA)
static void cos_rvh_sched_fork(void *unused, struct task_struct *p)
{
	WRITE_ONCE(p->android_vendor_data1[COS_UX_SLOT], 0);
}

static void cos_rvh_place_entity(void *unused, struct cfs_rq *cfs_rq,
				 struct sched_entity *se, int initial, u64 *vruntime)
{
	struct task_struct *p;
	u64 target_dl;

	if (!READ_ONCE(sched_assist_enabled))
		return;
#ifdef CONFIG_FAIR_GROUP_SCHED
	if (se->my_q)
		return;
#endif
	p = container_of(se, struct task_struct, se);
	if (!cos_is_ux(p))
		return;

	/* Give UX / binder-inherited threads a tighter 0.5 ms virtual EEVDF deadline */
	target_dl = se->vruntime + UX_EEVDF_SLICE_NS;
	if ((s64)(se->deadline - target_dl) > 0)
		se->deadline = target_dl;
}

static void cos_rvh_select_task_rq_fair(void *unused, struct task_struct *p,
					int prev_cpu, int sd_flag, int wake_flags, int *new_cpu)
{
	int cpu;

	if (!READ_ONCE(sched_assist_enabled))
		return;
	if (!(sd_flag & (SD_BALANCE_WAKE | SD_BALANCE_EXEC)))
		return;
	if (!cos_is_ux(p))
		return;

	/* Prefer an idle Kryo Gold core (cpu 4..7 on SM6225) for UX threads */
	if (prev_cpu >= 4 && cpu_online(prev_cpu) && idle_cpu(prev_cpu) &&
	    cpumask_test_cpu(prev_cpu, p->cpus_ptr)) {
		*new_cpu = prev_cpu;
		return;
	}
	for (cpu = 4; cpu < 8; cpu++) {
		if (cpu_online(cpu) && idle_cpu(cpu) && cpumask_test_cpu(cpu, p->cpus_ptr)) {
			*new_cpu = cpu;
			return;
		}
	}
}

static void cos_vh_binder_transaction_init(void *unused, struct binder_transaction *t)
{
	t->android_oem_data1 = 0;
	if (!READ_ONCE(binder_async_ux_enable))
		return;
	if (!t->is_async && cos_is_ux(current))
		t->android_oem_data1 = 1;
}

static void cos_vh_binder_set_priority(void *unused, struct binder_transaction *t,
				       struct task_struct *task)
{
	if (!t || !task || t->is_async)
		return;
	if (t->android_oem_data1 == 1) {
		cos_adjust_inherit(task, 1);
		t->android_oem_data1 = 2;
	}
}

static void cos_vh_binder_restore_priority(void *unused, struct binder_transaction *t)
{
	if (!t)
		return;
	if (t->android_oem_data1 == 2) {
		cos_adjust_inherit(current, -1);
		t->android_oem_data1 = 0;
	}
}
#endif

static int __init oplus_cos_compat_init(void)
{
	struct proc_dir_entry *ns_dir, *om_dir, *sched_dir, *sa_dir, *bd_dir;

	ns_dir = proc_mkdir("nandswap", NULL);
	if (ns_dir) {
		proc_create("fn_enable", 0660, ns_dir, &nandswap_fn_ops);
		proc_create("dev_life", 0660, ns_dir, &nandswap_devlife_ops);
	}

	om_dir = proc_mkdir("oplus_mem", NULL);
	if (om_dir)
		proc_create("swappiness_para", 0660, om_dir, &swappiness_para_ops);

	sched_dir = proc_mkdir("oplus_scheduler", NULL);
	if (sched_dir) {
		sa_dir = proc_mkdir("sched_assist", sched_dir);
		if (sa_dir) {
			proc_create_data("sched_assist_enabled", 0666, sa_dir,
					 &int_proc_ops, &sched_assist_enabled);
			proc_create_data("sched_assist_scene", 0666, sa_dir,
					 &int_proc_ops, &sched_assist_scene);
			proc_create_data("ux_task", 0666, sa_dir,
					 &ux_task_proc_ops, (void *)0);
			proc_create_data("ux_task_app", 0666, sa_dir,
					 &ux_task_proc_ops, (void *)2);
			proc_create_data("im_flag", 0666, sa_dir,
					 &ux_task_proc_ops, (void *)1);
			proc_create_data("im_flag_app", 0666, sa_dir,
					 &ux_task_proc_ops, (void *)3);
		}
	}

	bd_dir = proc_mkdir("oplus_binder", NULL);
	if (bd_dir) {
		proc_create_data("async_ux_enable", 0666, bd_dir,
				 &int_proc_ops, &binder_async_ux_enable);
		proc_create_data("ux_flag", 0666, bd_dir,
				 &int_proc_ops, &binder_async_ux_enable);
		proc_create_data("all_tasks_ux_sts", 0444, bd_dir,
				 &ux_task_proc_ops, (void *)0);
	}

#if IS_ENABLED(CONFIG_ANDROID_VENDOR_HOOKS) && IS_ENABLED(CONFIG_ANDROID_VENDOR_OEM_DATA)
	register_trace_android_rvh_sched_fork(cos_rvh_sched_fork, NULL);
	register_trace_android_rvh_place_entity(cos_rvh_place_entity, NULL);
	register_trace_android_rvh_select_task_rq_fair(cos_rvh_select_task_rq_fair, NULL);
	register_trace_android_vh_binder_transaction_init(cos_vh_binder_transaction_init, NULL);
	register_trace_android_vh_binder_set_priority(cos_vh_binder_set_priority, NULL);
	register_trace_android_vh_binder_restore_priority(cos_vh_binder_restore_priority, NULL);
#endif

	pr_info("oplus_cos_compat: ColorOS procfs + EEVDF UX/Binder hooks initialized\n");
	return 0;
}
subsys_initcall(oplus_cos_compat_init);
