# SPDX-License-Identifier: GPL-2.0-only
obj-$(CONFIG_BATTERY_SAMSUNG) += sec-battery.o
sec-battery-y := sec_charging_modprobe.o sec_battery.o sec_battery_vote.o \
		 sec_battery_thermal.o sec_battery_sysfs.o sec_battery_dt.o \
		 sec_battery_ttf.o sec_adc.o
sec-battery-$(CONFIG_BATTERY_CISD) += sec_cisd.o
sec-battery-$(CONFIG_STEP_CHARGING) += sec_step_charging.o

obj-$(CONFIG_SEC_PD) += sec_pd.o

obj-$(CONFIG_DIRECT_CHARGING) += sec-direct-charger.o
sec-direct-charger-y := sb_pass_through.o sec_direct_charger.o

obj-$(CONFIG_CHARGER_SM5714) += sm5714-charger.o
sm5714-charger-y := sm5714_charger.o sm5714_charger_oper.o

obj-$(CONFIG_FUELGAUGE_SM5714) += sm5714_fuelgauge.o

obj-$(CONFIG_CHARGER_PCA9468) += pca9468-charger.o
pca9468-charger-y := pca9468_charger.o
