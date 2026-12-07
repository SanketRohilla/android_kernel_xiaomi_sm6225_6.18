// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2016-2021, The Linux Foundation. All rights reserved.
 * Copyright (c) 2023-2024 Qualcomm Innovation Center, Inc. All rights reserved.
 */

#include <linux/cpu.h>
#include <linux/cpufreq.h>
#include <linux/cpumask.h>
#include <linux/errno.h>
#include <linux/init.h>
#include <linux/kobject.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/mutex.h>
#include <linux/pm_qos.h>
#include <linux/string.h>
#include <linux/sysfs.h>
#include <soc/qcom/msm_performance.h>

struct cpu_status {
	unsigned int min;
	unsigned int max;
};

static DEFINE_PER_CPU(struct cpu_status, msm_perf_cpu_stats);
static DEFINE_PER_CPU(struct freq_qos_request, qos_req_min);
static DEFINE_PER_CPU(struct freq_qos_request, qos_req_max);
static DEFINE_MUTEX(freq_pmqos_lock);

static cpumask_var_t limit_mask_min;
static cpumask_var_t limit_mask_max;
static bool ready_for_freq_updates;

static struct kset *msm_perf_kset;
static struct kobject *param_kobj;

static void freq_qos_request_cleanup(void)
{
	unsigned int cpu;
	struct freq_qos_request *req;

	for_each_present_cpu(cpu) {
		req = &per_cpu(qos_req_min, cpu);
		if (freq_qos_request_active(req))
			freq_qos_remove_request(req);
		req = &per_cpu(qos_req_max, cpu);
		if (freq_qos_request_active(req))
			freq_qos_remove_request(req);
		per_cpu(msm_perf_cpu_stats, cpu).min = 0;
		per_cpu(msm_perf_cpu_stats, cpu).max = FREQ_QOS_MAX_DEFAULT_VALUE;
	}
}

static int freq_qos_request_init(void)
{
	unsigned int cpu;
	int ret;

	for_each_present_cpu(cpu) {
		struct cpufreq_policy *policy = cpufreq_cpu_get(cpu);

		if (!policy) {
			ret = -EAGAIN;
			goto cleanup;
		}
		per_cpu(msm_perf_cpu_stats, cpu).min = 0;
		ret = freq_qos_add_request(&policy->constraints,
					   &per_cpu(qos_req_min, cpu),
					   FREQ_QOS_MIN, FREQ_QOS_MIN_DEFAULT_VALUE);
		if (ret < 0) {
			cpufreq_cpu_put(policy);
			goto cleanup;
		}

		per_cpu(msm_perf_cpu_stats, cpu).max = FREQ_QOS_MAX_DEFAULT_VALUE;
		ret = freq_qos_add_request(&policy->constraints,
					   &per_cpu(qos_req_max, cpu),
					   FREQ_QOS_MAX, FREQ_QOS_MAX_DEFAULT_VALUE);
		cpufreq_cpu_put(policy);
		if (ret < 0)
			goto cleanup;
	}
	return 0;

cleanup:
	freq_qos_request_cleanup();
	return ret;
}

static int apply_cpu_freq_limits(bool is_min, const char *buf)
{
	int i, ntokens = 0, ret = 0;
	unsigned int val, cpu;
	const char *cp = buf;
	cpumask_var_t *mask = is_min ? &limit_mask_min : &limit_mask_max;

	mutex_lock(&freq_pmqos_lock);
	if (!ready_for_freq_updates) {
		ret = freq_qos_request_init();
		if (ret) {
			mutex_unlock(&freq_pmqos_lock);
			return ret;
		}
		ready_for_freq_updates = true;
	}

	while ((cp = strpbrk(cp + 1, " :")))
		ntokens++;

	if (!(ntokens % 2)) {
		mutex_unlock(&freq_pmqos_lock);
		return -EINVAL;
	}

	cp = buf;
	cpumask_clear(*mask);
	for (i = 0; i < ntokens; i += 2) {
		if (sscanf(cp, "%u:%u", &cpu, &val) != 2) {
			mutex_unlock(&freq_pmqos_lock);
			return -EINVAL;
		}
		if (cpu >= nr_cpu_ids)
			break;
		if (cpu_possible(cpu)) {
			struct cpu_status *st = &per_cpu(msm_perf_cpu_stats, cpu);

			if (is_min)
				st->min = val;
			else
				st->max = min_t(unsigned int, val,
						(unsigned int)FREQ_QOS_MAX_DEFAULT_VALUE);
			cpumask_set_cpu(cpu, *mask);
		}
		cp = strnchr(cp, strlen(cp), ' ');
		if (!cp)
			break;
		cp++;
	}

	cpus_read_lock();
	for_each_cpu(i, *mask) {
		struct cpu_status *st = &per_cpu(msm_perf_cpu_stats, i);
		struct freq_qos_request *req = is_min ? &per_cpu(qos_req_min, i) :
							&per_cpu(qos_req_max, i);
		s32 target = is_min ? (s32)st->min : (s32)st->max;

		freq_qos_update_request(req, target);
	}
	cpus_read_unlock();
	mutex_unlock(&freq_pmqos_lock);
	return 0;
}

static int format_cpu_freq_limits(bool is_min, char *buf, size_t size)
{
	int cnt = 0, cpu;

	for_each_present_cpu(cpu) {
		struct cpu_status *st = &per_cpu(msm_perf_cpu_stats, cpu);

		cnt += scnprintf(buf + cnt, size - cnt, "%d:%u ", cpu,
				 is_min ? st->min : st->max);
	}
	cnt += scnprintf(buf + cnt, size - cnt, "\n");
	return cnt;
}

static ssize_t get_cpu_min_freq(struct kobject *kobj,
				struct kobj_attribute *attr, char *buf)
{
	return format_cpu_freq_limits(true, buf, PAGE_SIZE);
}

static ssize_t set_cpu_min_freq(struct kobject *kobj,
				struct kobj_attribute *attr, const char *buf,
				size_t count)
{
	int ret = apply_cpu_freq_limits(true, buf);

	return ret ? ret : count;
}

static ssize_t get_cpu_max_freq(struct kobject *kobj,
				struct kobj_attribute *attr, char *buf)
{
	return format_cpu_freq_limits(false, buf, PAGE_SIZE);
}

static ssize_t set_cpu_max_freq(struct kobject *kobj,
				struct kobj_attribute *attr, const char *buf,
				size_t count)
{
	int ret = apply_cpu_freq_limits(false, buf);

	return ret ? ret : count;
}

static int param_set_cpu_min_freq(const char *val, const struct kernel_param *kp)
{
	return apply_cpu_freq_limits(true, val);
}

static int param_get_cpu_min_freq(char *buf, const struct kernel_param *kp)
{
	return format_cpu_freq_limits(true, buf, PAGE_SIZE);
}

static const struct kernel_param_ops param_ops_cpu_min_freq = {
	.set = param_set_cpu_min_freq,
	.get = param_get_cpu_min_freq,
};
module_param_cb(cpu_min_freq, &param_ops_cpu_min_freq, NULL, 0644);

static int param_set_cpu_max_freq(const char *val, const struct kernel_param *kp)
{
	return apply_cpu_freq_limits(false, val);
}

static int param_get_cpu_max_freq(char *buf, const struct kernel_param *kp)
{
	return format_cpu_freq_limits(false, buf, PAGE_SIZE);
}

static const struct kernel_param_ops param_ops_cpu_max_freq = {
	.set = param_set_cpu_max_freq,
	.get = param_get_cpu_max_freq,
};
module_param_cb(cpu_max_freq, &param_ops_cpu_max_freq, NULL, 0644);

static struct kobj_attribute cpu_min_freq_attr =
	__ATTR(cpu_min_freq, 0644, get_cpu_min_freq, set_cpu_min_freq);
static struct kobj_attribute cpu_max_freq_attr =
	__ATTR(cpu_max_freq, 0644, get_cpu_max_freq, set_cpu_max_freq);

static struct attribute *param_attrs[] = {
	&cpu_min_freq_attr.attr,
	&cpu_max_freq_attr.attr,
	NULL,
};

static struct attribute_group param_attr_group = {
	.attrs = param_attrs,
};

void msm_perf_events_update(enum evt_update_t update_typ,
			    enum gfx_evt_t evt_typ, pid_t pid,
			    uint32_t ctx_id, uint32_t timestamp, bool end_of_frame)
{
}
EXPORT_SYMBOL_GPL(msm_perf_events_update);

static int __init msm_performance_init(void)
{
	int ret;

	if (!alloc_cpumask_var(&limit_mask_min, GFP_KERNEL))
		return -ENOMEM;

	if (!alloc_cpumask_var(&limit_mask_max, GFP_KERNEL)) {
		free_cpumask_var(limit_mask_min);
		return -ENOMEM;
	}

	msm_perf_kset = kset_create_and_add("msm_performance", NULL, kernel_kobj);
	if (!msm_perf_kset) {
		free_cpumask_var(limit_mask_min);
		free_cpumask_var(limit_mask_max);
		return -ENOMEM;
	}

	param_kobj = kobject_create_and_add("parameters", &msm_perf_kset->kobj);
	if (param_kobj) {
		ret = sysfs_create_group(param_kobj, &param_attr_group);
		if (ret)
			pr_warn("msm_perf: failed to create sysfs group (%d)\n", ret);
	}
	return 0;
}

static void __exit msm_performance_exit(void)
{
	if (param_kobj) {
		sysfs_remove_group(param_kobj, &param_attr_group);
		kobject_put(param_kobj);
	}
	if (msm_perf_kset)
		kset_unregister(msm_perf_kset);
	mutex_lock(&freq_pmqos_lock);
	if (ready_for_freq_updates)
		freq_qos_request_cleanup();
	mutex_unlock(&freq_pmqos_lock);
	free_cpumask_var(limit_mask_min);
	free_cpumask_var(limit_mask_max);
}

MODULE_DESCRIPTION("QCOM msm_performance freq_qos compatibility driver");
MODULE_LICENSE("GPL");
late_initcall(msm_performance_init);
module_exit(msm_performance_exit);
