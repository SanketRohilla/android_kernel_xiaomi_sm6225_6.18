// SPDX-License-Identifier: GPL-2.0-only
/* Copyright (c) 2013, The Linux Foundation. All rights reserved.
 */

#include <linux/delay.h>
#include <linux/err.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/io.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/platform_device.h>
#include <linux/module.h>
#include <linux/reboot.h>
#include <linux/pm.h>
#include <linux/string.h>

/*
 * The bootloader decides where to go next from a word it reads in IMEM. The
 * word is a magic with the reason in the low byte, and writing the reason
 * without the magic leaves it ignored, which is what turns "reboot
 * bootloader" or "reboot recovery" into a normal boot. The values below are
 * the ones the vendor kernel writes from this same file before it drops
 * PS_HOLD.
 */
#define IMEM_RESTART_MAGIC		0x77665501
#define IMEM_RESTART_BOOTLOADER		0x77665500
#define IMEM_RESTART_RECOVERY		0x77665502
#define IMEM_RESTART_RTC		0x77665503
#define IMEM_RESTART_DMVERITY_CORRUPTED	0x77665508
#define IMEM_RESTART_DMVERITY_ENFORCE	0x77665509
#define IMEM_RESTART_KEYS_CLEAR		0x7766550a
#define IMEM_RESTART_OEM_BASE		0x6f656d00

static void __iomem *msm_ps_hold;
static void __iomem *msm_restart_reason;

struct msm_restart_reason {
	const char *cmd;
	u32 word;
};

static const struct msm_restart_reason msm_restart_reasons[] = {
	{ "bootloader",				IMEM_RESTART_BOOTLOADER },
	{ "fastboot",				IMEM_RESTART_BOOTLOADER },
	{ "recovery",				IMEM_RESTART_RECOVERY },
	{ "rtc",				IMEM_RESTART_RTC },
	{ "dm-verity device corrupted",		IMEM_RESTART_DMVERITY_CORRUPTED },
	{ "dm-verity enforcing",		IMEM_RESTART_DMVERITY_ENFORCE },
	{ "keys clear",				IMEM_RESTART_KEYS_CLEAR },
};

/*
 * Runs from a blocking reboot notifier, i.e. with the command string the
 * restart was asked for and before any device is shut down, which is where
 * the vendor kernel wrote the same word.
 */
static u32 msm_restart_reason_word(const char *cmd)
{
	unsigned long code;
	int i;

	if (!cmd)
		return IMEM_RESTART_MAGIC;

	for (i = 0; i < ARRAY_SIZE(msm_restart_reasons); i++) {
		if (!strcmp(cmd, msm_restart_reasons[i].cmd))
			return msm_restart_reasons[i].word;
	}

	/* "oem-<hex>" selects a boot mode the vendor bootloader knows. */
	if (!strncmp(cmd, "oem-", 4) && !kstrtoul(cmd + 4, 16, &code))
		return IMEM_RESTART_OEM_BASE | (code & 0xff);

	return IMEM_RESTART_MAGIC;
}

static int msm_restart_notify(struct notifier_block *nb, unsigned long action,
			      void *data)
{
	const char *cmd = data;
	u32 word;

	if (action != SYS_RESTART || !msm_restart_reason)
		return NOTIFY_DONE;

	word = msm_restart_reason_word(cmd);
	writel(word, msm_restart_reason);

	pr_info("restart reason \"%s\": IMEM 0x%08x\n",
		cmd ? cmd : "(none)", word);

	return NOTIFY_DONE;
}

static struct notifier_block msm_restart_nb = {
	.notifier_call = msm_restart_notify,
	.priority = 200,
};

static int do_msm_poweroff(struct sys_off_data *data)
{
	writel(0, msm_ps_hold);
	mdelay(10000);

	return NOTIFY_DONE;
}

static int msm_restart_probe(struct platform_device *pdev)
{
	struct device_node *np;

	msm_ps_hold = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(msm_ps_hold))
		return PTR_ERR(msm_ps_hold);

	np = of_find_compatible_node(NULL, NULL,
				     "qcom,msm-imem-restart_reason");
	if (np) {
		msm_restart_reason = of_iomap(np, 0);
		of_node_put(np);
		if (!msm_restart_reason)
			return -ENOMEM;
	} else {
		dev_warn(&pdev->dev,
			 "no IMEM restart reason node, reboot reasons are not recorded\n");
	}

	register_reboot_notifier(&msm_restart_nb);

	devm_register_sys_off_handler(&pdev->dev, SYS_OFF_MODE_RESTART,
				      128, do_msm_poweroff, NULL);

	devm_register_sys_off_handler(&pdev->dev, SYS_OFF_MODE_POWER_OFF,
				      SYS_OFF_PRIO_DEFAULT, do_msm_poweroff,
				      NULL);

	return 0;
}

static const struct of_device_id of_msm_restart_match[] = {
	{ .compatible = "qcom,pshold", },
	{},
};
MODULE_DEVICE_TABLE(of, of_msm_restart_match);

static struct platform_driver msm_restart_driver = {
	.probe = msm_restart_probe,
	.driver = {
		.name = "msm-restart",
		.of_match_table = of_match_ptr(of_msm_restart_match),
	},
};
builtin_platform_driver(msm_restart_driver);
