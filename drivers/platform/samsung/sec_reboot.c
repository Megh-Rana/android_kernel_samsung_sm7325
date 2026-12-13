// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2014-2020 Samsung Electronics Co., Ltd.
 *		http://www.samsung.com
 */

#include <linux/init.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/kstrtox.h>
#include <linux/notifier.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/panic_notifier.h>
#include <linux/printk.h>
#include <linux/reboot.h>
#include <linux/string.h>

#define RESTART_REASON_NORMAL			0x00000000
#define RESTART_REASON_BOOTLOADER		0x77665500
#define RESTART_REASON_REBOOT			0x77665501
#define RESTART_REASON_RECOVERY			0x77665502
#define RESTART_REASON_RTC			0x77665503
#define RESTART_REASON_DMVERITY_CORRUPTED	0x77665508
#define RESTART_REASON_DMVERITY_ENFORCE		0x77665509
#define RESTART_REASON_KEYS_CLEAR		0x7766550a
#define RESTART_REASON_SEC_DEBUG_MODE		0x776655ee
#define RESTART_REASON_OEM			0x6f656d00

#define UPLOAD_CAUSE_INIT			0xcafebabe
#define UPLOAD_CAUSE_KERNEL_PANIC		0xc8000000

static void __iomem *restart_reason;
static void __iomem *upload_cause;

struct sec_reboot_cmd {
	const char *cmd;
	bool prefix;
	u32 reason;
};

static const struct sec_reboot_cmd sec_reboot_cmds[] = {
	{ "bootloader",			true,	RESTART_REASON_BOOTLOADER },
	{ "recovery",			true,	RESTART_REASON_RECOVERY },
	{ "rtc",			false,	RESTART_REASON_RTC },
	{ "dm-verity device corrupted",	false,	RESTART_REASON_DMVERITY_CORRUPTED },
	{ "dm-verity enforcing",	false,	RESTART_REASON_DMVERITY_ENFORCE },
	{ "keys clear",			false,	RESTART_REASON_KEYS_CLEAR },
};

static void sec_reboot_write(void __iomem *addr, u32 val)
{
	if (addr)
		__raw_writel(val, addr);
}

static u32 sec_reboot_reason(const char *cmd)
{
	unsigned long code;
	size_t i;

	if (!cmd)
		return RESTART_REASON_NORMAL;

	for (i = 0; i < ARRAY_SIZE(sec_reboot_cmds); i++) {
		const struct sec_reboot_cmd *c = &sec_reboot_cmds[i];

		if (c->prefix ? !strncmp(cmd, c->cmd, strlen(c->cmd)) :
				!strcmp(cmd, c->cmd))
			return c->reason;
	}

	if (!strncmp(cmd, "oem-", 4)) {
		if (kstrtoul(cmd + 4, 16, &code))
			return RESTART_REASON_NORMAL;
		return RESTART_REASON_OEM | (code & 0xff);
	}

	return RESTART_REASON_REBOOT;
}

static int sec_reboot_notify(struct notifier_block *nb, unsigned long action,
			     void *data)
{
	if (action == SYS_RESTART)
		sec_reboot_write(restart_reason, sec_reboot_reason(data));
	else
		sec_reboot_write(restart_reason, RESTART_REASON_NORMAL);

	return NOTIFY_OK;
}

static struct notifier_block sec_reboot_nb = {
	.notifier_call = sec_reboot_notify,
};

static int sec_reboot_panic(struct notifier_block *nb, unsigned long action,
			    void *data)
{
	sec_reboot_write(restart_reason, RESTART_REASON_SEC_DEBUG_MODE);
	sec_reboot_write(upload_cause, UPLOAD_CAUSE_KERNEL_PANIC);

	return NOTIFY_DONE;
}

static struct notifier_block sec_reboot_panic_nb = {
	.notifier_call = sec_reboot_panic,
	.priority = -1,
};

static void __iomem *sec_reboot_map(const char *compatible)
{
	struct device_node *np;
	void __iomem *addr;

	np = of_find_compatible_node(NULL, NULL, compatible);
	if (!np)
		return NULL;

	addr = of_iomap(np, 0);
	of_node_put(np);
	if (!addr)
		pr_err("sec_reboot: unable to map %s\n", compatible);

	return addr;
}

static int __init sec_reboot_init(void)
{
	restart_reason = sec_reboot_map("qcom,msm-imem-restart_reason");
	if (!restart_reason)
		return -ENODEV;

	upload_cause = sec_reboot_map("qcom,msm-imem-upload_cause");

	sec_reboot_write(restart_reason, RESTART_REASON_SEC_DEBUG_MODE);
	sec_reboot_write(upload_cause, UPLOAD_CAUSE_INIT);

	register_reboot_notifier(&sec_reboot_nb);
	atomic_notifier_chain_register(&panic_notifier_list,
				       &sec_reboot_panic_nb);

	return 0;
}
arch_initcall_sync(sec_reboot_init);
