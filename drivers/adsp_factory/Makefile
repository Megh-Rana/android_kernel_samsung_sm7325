# SPDX-License-Identifier: GPL-2.0-only
obj-$(CONFIG_ADSP_FACTORY) += adsp_factory_module.o
adsp_factory_module-y := adsp_factory.o ssc_core.o
adsp_factory_module-$(CONFIG_LSM6DSO_FACTORY) += lsm6dso_accel.o lsm6dso_gyro.o
adsp_factory_module-$(CONFIG_STK31610_FACTORY) += stk31610_light.o
adsp_factory_module-$(CONFIG_AK09918_FACTORY) += ak09918_mag.o
adsp_factory_module-$(CONFIG_FLIP_COVER_DETECTOR_FACTORY) += flip_cover_detector.o
