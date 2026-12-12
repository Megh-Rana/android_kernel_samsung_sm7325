/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (C) 2014-2018 Samsung Electronics Co., Ltd.
 */
#ifndef __LINUX_SEC_CLASS_H
#define __LINUX_SEC_CLASS_H

#include <linux/err.h>
#include <linux/types.h>

struct device;

#if IS_ENABLED(CONFIG_DRV_SAMSUNG)
struct device *sec_dev_get_by_name(const char *name);
void sec_device_destroy(dev_t devt);
struct device *___sec_device_create(void *drvdata, const char *name);
#else
static inline struct device *sec_dev_get_by_name(const char *name)
{
	return NULL;
}

static inline void sec_device_destroy(dev_t devt) { }

static inline struct device *___sec_device_create(void *drvdata,
						   const char *name)
{
	return ERR_PTR(-ENODEV);
}
#endif

#define sec_device_create(__drvdata, __name) \
	___sec_device_create(__drvdata, __name)

#endif
