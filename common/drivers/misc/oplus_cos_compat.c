// SPDX-License-Identifier: GPL-2.0
/*
 * ColorOS / OPLUS userspace compatibility procfs bridge for Linux 6.18 (cos variant)
 *
 * Exposes the minimal /proc/nandswap/{fn_enable,dev_life} and
 * /proc/oplus_mem/swappiness_para hooks used by ColorOS init.oplus.nandswap.sh
 * so RAM Expansion (file-backed loop swap on /data/nandswap/swapfile) and
 * zram swappiness configuration succeed cleanly using upstream Linux loop+swap.
 */
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include <linux/uaccess.h>

static int nandswap_fn_enable;
static int nandswap_dev_life;
static int oplus_vm_swappiness = 160;
static int oplus_direct_swappiness = 60;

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

static int __init oplus_cos_compat_init(void)
{
	struct proc_dir_entry *ns_dir, *om_dir;

	ns_dir = proc_mkdir("nandswap", NULL);
	if (ns_dir) {
		proc_create("fn_enable", 0660, ns_dir, &nandswap_fn_ops);
		proc_create("dev_life", 0660, ns_dir, &nandswap_devlife_ops);
	}

	om_dir = proc_mkdir("oplus_mem", NULL);
	if (om_dir)
		proc_create("swappiness_para", 0660, om_dir, &swappiness_para_ops);

	pr_info("oplus_cos_compat: ColorOS procfs hooks initialized\n");
	return 0;
}
subsys_initcall(oplus_cos_compat_init);
