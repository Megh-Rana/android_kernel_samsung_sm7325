// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2020 Samsung Electronics Co., Ltd.
 *		http://www.samsung.com
 */

#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

int __read_mostly mparam_ex;
EXPORT_SYMBOL(mparam_ex);
module_param(mparam_ex, int, 0444);

unsigned int __read_mostly lpcharge;
EXPORT_SYMBOL(lpcharge);
module_param(lpcharge, uint, 0444);

int __read_mostly fg_reset;
EXPORT_SYMBOL(fg_reset);
module_param(fg_reset, int, 0444);

int __read_mostly factory_mode;
EXPORT_SYMBOL(factory_mode);
module_param(factory_mode, int, 0444);

unsigned int __read_mostly pd_disable;
EXPORT_SYMBOL(pd_disable);
module_param(pd_disable, uint, 0444);

unsigned int __read_mostly wireless_ic;
EXPORT_SYMBOL(wireless_ic);
module_param(wireless_ic, uint, 0444);

int __read_mostly pmic_info;
EXPORT_SYMBOL(pmic_info);
module_param(pmic_info, int, 0444);

int __read_mostly ccic_info;
EXPORT_SYMBOL(ccic_info);
module_param(ccic_info, int, 0444);

unsigned int __read_mostly charging_mode;
EXPORT_SYMBOL(charging_mode);
module_param(charging_mode, uint, 0444);

unsigned int __read_mostly system_rev;
EXPORT_SYMBOL(system_rev);

static int __init sec_hw_rev_setup(char *p)
{
	int ret;

	ret = kstrtouint(p, 0, &system_rev);
	if (unlikely(ret < 0)) {
		pr_warn("androidboot.revision is malformed (%s)\n", p);
		return -EINVAL;
	}

	pr_info("androidboot.revision %x\n", system_rev);

	return 0;
}
early_param("androidboot.revision", sec_hw_rev_setup);

static int __init sec_ccic_info_setup(char *p)
{
	int ret;

	ret = kstrtoint(p, 0, &ccic_info);
	if (unlikely(ret < 0)) {
		pr_warn("ccic_info is malformed (%s)\n", p);
		return -EINVAL;
	}

	return 0;
}
early_param("ccic_info", sec_ccic_info_setup);

static int __init sec_mparam_init(void)
{
	pr_info("%s: lpcharge=%u, fg_reset=%d, factory_mode=%d, pd_disable=0x%x, wireless_ic=0x%08x\n",
		__func__, lpcharge, fg_reset, factory_mode, pd_disable, wireless_ic);
	pr_info("%s: pmic_info=%d, ccic_info=%d, charging_mode=%x\n",
		__func__, pmic_info, ccic_info, charging_mode);

	return 0;
}
module_init(sec_mparam_init);

MODULE_DESCRIPTION("Samsung bootloader module parameters");
MODULE_LICENSE("GPL");
