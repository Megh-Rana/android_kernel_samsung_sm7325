// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2014-2018 Samsung Electronics Co., Ltd.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/atomic.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/init.h>
#include <linux/sec_class.h>
#include <linux/string.h>

static const struct class sec_class = {
	.name = "sec",
};

static bool sec_class_registered;
static atomic_t sec_dev;

static int sec_class_match_device_by_name(struct device *dev, const void *data)
{
	return sysfs_streq(data, dev_name(dev));
}

struct device *sec_dev_get_by_name(const char *name)
{
	if (!sec_class_registered)
		return NULL;

	return class_find_device(&sec_class, NULL, name,
				 sec_class_match_device_by_name);
}
EXPORT_SYMBOL_GPL(sec_dev_get_by_name);

struct device *___sec_device_create(void *drvdata, const char *name)
{
	struct device *dev;

	if (!sec_class_registered)
		return ERR_PTR(-EPROBE_DEFER);

	dev = device_create(&sec_class, NULL,
			    MKDEV(0, atomic_inc_return(&sec_dev)),
			    drvdata, "%s", name);
	if (IS_ERR(dev))
		pr_err("failed to create %s: %ld\n", name, PTR_ERR(dev));

	return dev;
}
EXPORT_SYMBOL_GPL(___sec_device_create);

void sec_device_destroy(dev_t devt)
{
	if (WARN_ON(!devt))
		return;

	device_destroy(&sec_class, devt);
}
EXPORT_SYMBOL_GPL(sec_device_destroy);

static int __init sec_class_init(void)
{
	int ret;

	ret = class_register(&sec_class);
	if (ret) {
		pr_err("failed to register class: %d\n", ret);
		return ret;
	}

	sec_class_registered = true;
	return 0;
}
arch_initcall(sec_class_init);
