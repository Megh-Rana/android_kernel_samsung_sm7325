/*
 * leds-sm5714-fled.c - SM5714 Flash-LEDs device driver
 *
 * Copyright (C) 2017 Samsung Electronics Co.Ltd
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/slab.h>
#include <linux/delay.h>
#include <linux/of.h>
#include <linux/gpio/consumer.h>
#include <linux/mfd/sm/sm5714/sm5714.h>
#include <linux/mfd/sm/sm5714/sm5714-private.h>
#include <linux/muic/sm/sm5714/sm5714-muic.h>
#if IS_ENABLED(CONFIG_BATTERY_NOTIFIER)
#include <linux/battery/battery_notifier.h>
#else
#include <linux/battery/sec_pd.h>
#endif
#include <linux/usb/typec/sm/sm5714/sm5714_pd.h>
#include <linux/module.h>
#include <linux/platform_device.h>

#define SM5714_FLED_VERSION "XXX.UA1"

static struct sm5714_fled_data *g_sm5714_fled;

static void fled_set_enable_push_event(int event_type)
{
	int current_op_status = sm5714_charger_oper_get_current_status();

	pr_info("sm5714-fled: %s : Set otg mode before flash_boost mode event_type=%d op_status=0x%x\n", __func__, event_type, current_op_status);

	if ((current_op_status & 0x20) || (current_op_status & 0x10)) {
		sm5714_charger_oper_push_event(event_type, 1);
		mdelay(2);
	} else {
		sm5714_charger_oper_push_event(SM5714_CHARGER_OP_EVENT_USB_OTG, 1);
		mdelay(2);
		sm5714_charger_oper_push_event(event_type, 1);
		sm5714_charger_oper_push_event(SM5714_CHARGER_OP_EVENT_USB_OTG, 0);
	}
}

static void fled_set_disable_push_event(int event_type)
{
	sm5714_charger_oper_push_event(event_type, 0);
}

static void fled_set_mode(struct sm5714_fled_data *fled, u8 mode)
{
	sm5714_update_reg(fled->i2c, SM5714_CHG_REG_FLEDCNTL1, (mode << 0), (0x3 << 0));
}

static void fled_set_fled_current(struct sm5714_fled_data *fled, u8 offset)
{
	sm5714_update_reg(fled->i2c, SM5714_CHG_REG_FLEDCNTL2, (offset << 0), (0xf << 0));
}

static void fled_set_mled_current(struct sm5714_fled_data *fled, u8 offset)
{
	sm5714_update_reg(fled->i2c, SM5714_CHG_REG_FLEDCNTL2, (offset << 4), (0x7 << 4));
}

static int sm5714_fled_check_vbus(struct sm5714_fled_data *fled)
{
	fled->vbus_voltage = sm5714_muic_get_vbus_voltage();
	if (fled->vbus_voltage > 5500) {
		muic_request_disable_afc_state();
		sm5714_request_default_power_src();
	}
	return 0;
}

static int sm5714_fled_control(struct sm5714_fled_data *fled, u8 fled_mode)
{
	lockdep_assert_held(&fled->fled_mutex);

	if (fled_mode == FLED_MODE_FLASH) {
		fled_set_mode(fled, FLED_MODE_EXTERNAL);
		gpiod_set_value_cansleep(fled->fen_gpio, 1);
		gpiod_set_value_cansleep(fled->men_gpio, 0);
		fled->pdata->led.used_gpio_ctrl = true;
		pr_info("sm5714-fled: %s: Flash mode & used gpio(%d).\n", __func__, fled->pdata->led.used_gpio_ctrl);

	} else if (fled_mode == FLED_MODE_TORCH) {
		fled_set_mode(fled, FLED_MODE_EXTERNAL);
		gpiod_set_value_cansleep(fled->men_gpio, 1);
		gpiod_set_value_cansleep(fled->fen_gpio, 0);
		fled->pdata->led.used_gpio_ctrl = true;
		pr_info("sm5714-fled: %s: Torch mode & used gpio(%d).\n", __func__, fled->pdata->led.used_gpio_ctrl);

	} else if (fled_mode == FLED_MODE_OFF) {
		pr_info("sm5714-fled: %s: off mode & used gpio = %d mled=%d en_fled=%d.\n",
			__func__, fled->pdata->led.used_gpio_ctrl, fled->pdata->led.en_mled, fled->pdata->led.en_fled);

		fled_set_mode(fled, fled_mode);

		if (fled->pdata->led.used_gpio_ctrl == true) {
			gpiod_set_value_cansleep(fled->men_gpio, 0);
			gpiod_set_value_cansleep(fled->fen_gpio, 0);
			fled->pdata->led.used_gpio_ctrl = false;
		}

		if (fled->pdata->led.en_mled == true) {
			fled->torch_on_cnt--;
			if (fled->torch_on_cnt == 0) {
				fled_set_disable_push_event(SM5714_CHARGER_OP_EVENT_TORCH);
				if (fled->flash_prepare_cnt == 0) {
					muic_check_fled_state(0, FLED_MODE_TORCH);
					sm5714_usbpd_check_fled_state(0, FLED_MODE_TORCH);
				}
			}
			fled->pdata->led.en_mled = false;
		}

		if (fled->pdata->led.en_fled == true) {
			fled->flash_on_cnt--;
			if (fled->flash_on_cnt == 0) {
				fled_set_disable_push_event(SM5714_CHARGER_OP_EVENT_FLASH);
				/* flash case, only vbus control, in prepare_flash & close_flash function  */

			}
			fled->pdata->led.en_fled = false;
		}
	} else {
		pr_err("sm5714-fled: %s: FLED_MODE = %d\n", __func__, fled_mode);
		return -EINVAL;
	}

	return 0;
}

static int sm5714_fled_torch_on(struct sm5714_fled_data *fled, u8 brightness)
{
	lockdep_assert_held(&fled->fled_mutex);

	fled_set_mled_current(fled, brightness);

	if (fled->pdata->led.en_mled == false) {
		if (fled->torch_on_cnt == 0)
			fled_set_enable_push_event(SM5714_CHARGER_OP_EVENT_TORCH);
		fled->pdata->led.en_mled = true;
		fled->torch_on_cnt++;
	}

	return 0;
}

static int sm5714_fled_flash_on(struct sm5714_fled_data *fled, u8 brightness)
{
	lockdep_assert_held(&fled->fled_mutex);

	fled_set_fled_current(fled, brightness);

	if (fled->pdata->led.en_fled == false) {
		if (fled->flash_on_cnt == 0)
			fled_set_enable_push_event(SM5714_CHARGER_OP_EVENT_FLASH);
		fled->pdata->led.en_fled = true;
		fled->flash_on_cnt++;
	}

	return 0;
}

static int sm5714_fled_prepare_flash(struct sm5714_fled_data *fled)
{
	lockdep_assert_held(&fled->fled_mutex);

	if (fled->pdata->led.pre_fled == true) {
		pr_info("sm5714-fled: %s: already prepared\n", __func__);
		return 0;
	}

	if (fled->flash_prepare_cnt == 0) {
		sm5714_fled_check_vbus(fled);
		muic_check_fled_state(1, FLED_MODE_FLASH);
		sm5714_usbpd_check_fled_state(1, FLED_MODE_FLASH);
	}
	fled_set_fled_current(fled, fled->pdata->led.flash_brightness);
	fled_set_mled_current(fled, fled->pdata->led.torch_brightness);

	fled->flash_prepare_cnt++;
	fled->pdata->led.pre_fled = true;

	return 0;
}

static int sm5714_fled_close_flash(struct sm5714_fled_data *fled)
{
	lockdep_assert_held(&fled->fled_mutex);

	if (fled->pdata->led.pre_fled == false) {
		pr_info("sm5714-fled: %s: already closed\n", __func__);
		return 0;
	}

	fled_set_mode(fled, FLED_MODE_OFF);
	fled->flash_prepare_cnt--;

	if (fled->flash_prepare_cnt == 0) {
		fled_set_disable_push_event(SM5714_CHARGER_OP_EVENT_TORCH);
		fled_set_disable_push_event(SM5714_CHARGER_OP_EVENT_FLASH);
		muic_check_fled_state(0, FLED_MODE_FLASH);
		sm5714_usbpd_check_fled_state(0, FLED_MODE_FLASH);
	}
	fled->pdata->led.pre_fled = false;

	return 0;
}

static u8 sm5714_fled_iq_cur(int state, uint32_t brightness)
{
	if (brightness > 0 && (state == SM5714_FLED_MODE_TORCH_FLASH || state == SM5714_FLED_MODE_PRE_FLASH)) {
		if (brightness < 50)
			return 0x0;
		else if (brightness > 225)
			return 0x7;
		else
			return (brightness - 50) / 25;
	} else if (brightness > 0 && state == SM5714_FLED_MODE_MAIN_FLASH) {
		if (brightness < 700)
			return 0x0;
		else if (brightness < 800)
			return 0x1;
		else if (brightness < 900)
			return 0x2;
		else
			return min_t(uint32_t, 3 + (brightness - 900) / 50, 0xf);
	}

	return 0;
}

int32_t sm5714_fled_mode_ctrl(int state, uint32_t flash_data)
{
	struct sm5714_fled_data *fled = g_sm5714_fled;
	int ret = 0;
	uint32_t brightness = flash_data & 0x0FFF;
	u8 iq_cur = sm5714_fled_iq_cur(state, brightness);

	if (fled == NULL) {
		pr_err("sm5714_fled: %s: g_sm5714_fled is not initialized.\n", __func__);
		return -EFAULT;
	}

	pr_info("sm5714-fled: %s: iq_cur=0x%x brightness=%u flash_data=0x%X state=%d\n", __func__, iq_cur, brightness, flash_data, state);

	mutex_lock(&fled->fled_mutex);

	switch (state) {
	case SM5714_FLED_MODE_MAIN_FLASH:
		if ((flash_data & 0xF000) >> 12 == FLED_MODE_FLASH)
			ret = sm5714_fled_control(fled, FLED_MODE_FLASH);
		else if (brightness > 0)
			ret = sm5714_fled_flash_on(fled, iq_cur);
		else
			ret = sm5714_fled_flash_on(fled, fled->pdata->led.flash_brightness);
		break;

	case SM5714_FLED_MODE_TORCH_FLASH:
		if (brightness > 0)
			ret = sm5714_fled_torch_on(fled, iq_cur);
		else
			ret = sm5714_fled_torch_on(fled, fled->pdata->led.torch_brightness);
		break;

	case SM5714_FLED_MODE_PRE_FLASH:
		if ((flash_data & 0xF000) >> 12 == FLED_MODE_TORCH)
			ret = sm5714_fled_control(fled, FLED_MODE_TORCH);
		else if (brightness > 0)
			ret = sm5714_fled_torch_on(fled, iq_cur);
		else
			ret = sm5714_fled_torch_on(fled, fled->pdata->led.preflash_brightness);
		break;

	case SM5714_FLED_MODE_PREPARE_FLASH:
		ret = sm5714_fled_prepare_flash(fled);
		break;

	case SM5714_FLED_MODE_CLOSE_FLASH:
		ret = sm5714_fled_close_flash(fled);
		break;

	case SM5714_FLED_MODE_OFF:
	default:
		ret = sm5714_fled_control(fled, FLED_MODE_OFF);
		break;
	}

	mutex_unlock(&fled->fled_mutex);

	if (ret < 0)
		pr_err("sm5714-fled: %s: state %d failed (%d)\n", __func__, state, ret);

	return ret;
}
EXPORT_SYMBOL_GPL(sm5714_fled_mode_ctrl);

ssize_t sm5714_store(const char *buf)
{
	u32 store_value;
	int ret = 0;
	struct sm5714_fled_data *fled = g_sm5714_fled;

	if (fled == NULL) {
		pr_err("sm5714-fled: %s: g_sm5714_fled NULL\n", __func__);
		return -ENODEV;
	}

	if ((buf == NULL) || kstrtouint(buf, 10, &store_value))
		return -ENXIO;

	fled->pdata->led.sysfs_input_data = store_value;

	dev_info(fled->dev, "%s: value=%u\n", __func__, store_value);

	mutex_lock(&fled->fled_mutex);

	if (store_value == 0) { /* 0: Torch or Flash OFF */
		if (fled->pdata->led.en_mled == false && fled->pdata->led.en_fled == false)
			goto out_p;
		sm5714_fled_control(fled, FLED_MODE_OFF);

	} else if (store_value == 200) { /* 200 : Flash ON */
		fled_set_fled_current(fled, fled->pdata->led.factory_current); /* Set fled = 300mA */

		if (fled->pdata->led.en_fled == true)
			goto out_p;
		if (fled->flash_on_cnt == 0) {
			sm5714_fled_check_vbus(fled);
			muic_check_fled_state(1, FLED_MODE_FLASH);
			sm5714_usbpd_check_fled_state(1, FLED_MODE_FLASH);
			fled_set_enable_push_event(SM5714_CHARGER_OP_EVENT_FLASH);
		}
		sm5714_fled_control(fled, FLED_MODE_FLASH);

		fled->pdata->led.en_fled = true;
		fled->flash_on_cnt++;

	} else { /* 1, 100, 1001~1010, : Torch ON */
		/* Main Torch on */
		if (store_value == 1) {
			fled_set_mled_current(fled, 0x1); /* Set mled = 75mA(0x1) */
		/* Factory Torch on */
		} else if (store_value == 100) {
			fled_set_mled_current(fled, 0x7);    /* Set mled=225mA */
		} else if (store_value >= 1001 && store_value <= 1010) {
			/* Torch on (Normal) */
			if (store_value-1001 > 7)
				fled_set_mled_current(fled, 0x07); /* Max 225mA(0x7)  */
			else
				fled_set_mled_current(fled, (store_value-1001)); /* 50mA(0x0) ~ 225mA(0x7) at 25mA step */
		} else {
			dev_err(fled->dev, "%s: failed store cmd\n", __func__);
			ret = -EINVAL;
			goto out_p;
		}
		dev_info(fled->dev, "%s: en_mled=%d, torch_on_cnt = %d\n", __func__, fled->pdata->led.en_mled, fled->torch_on_cnt);

		if (fled->pdata->led.en_mled == true)
			goto out_p;

		if (fled->torch_on_cnt == 0) {
			sm5714_fled_check_vbus(fled);
			muic_check_fled_state(1, FLED_MODE_TORCH);
			sm5714_usbpd_check_fled_state(1, FLED_MODE_TORCH);
			fled_set_enable_push_event(SM5714_CHARGER_OP_EVENT_TORCH);
		}
		sm5714_fled_control(fled, FLED_MODE_TORCH);

		fled->pdata->led.en_mled = true;
		fled->torch_on_cnt++;
	}

out_p:
	mutex_unlock(&fled->fled_mutex);

	return ret;
}
EXPORT_SYMBOL_GPL(sm5714_store);

ssize_t sm5714_show(char *buf)
{
	struct sm5714_fled_data *fled = g_sm5714_fled;

	if (fled == NULL) {
		pr_err("sm5714-fled: %s: g_sm5714_fled is NULL\n", __func__);
		return -ENODEV;
	}

	return sprintf(buf, "%d\n", fled->pdata->led.sysfs_input_data);
}
EXPORT_SYMBOL_GPL(sm5714_show);

static u8 sm5714_fled_read_u8(struct device_node *np, const char *name)
{
	u32 temp = 0;

	of_property_read_u32(np, name, &temp);
	return temp & 0xff;
}

static int sm5714_fled_parse_dt(struct sm5714_fled_data *fled, struct device_node *np)
{
	struct sm5714_fled_platform_data *pdata = fled->pdata;
	struct device *dev = fled->dev;

	pdata->led.flash_brightness = sm5714_fled_read_u8(np, "flash-brightness");
	pdata->led.preflash_brightness = sm5714_fled_read_u8(np, "preflash-brightness");
	pdata->led.torch_brightness = sm5714_fled_read_u8(np, "torch-brightness");
	pdata->led.timeout = sm5714_fled_read_u8(np, "timeout");
	pdata->led.factory_current = sm5714_fled_read_u8(np, "factory_current");

	fled->fen_gpio = devm_fwnode_gpiod_get(dev, of_fwnode_handle(np), "flash-en",
					       GPIOD_OUT_LOW, "sm5714_fled_flash");
	if (IS_ERR(fled->fen_gpio))
		return dev_err_probe(dev, PTR_ERR(fled->fen_gpio), "can't get flash-en-gpio\n");

	fled->men_gpio = devm_fwnode_gpiod_get(dev, of_fwnode_handle(np), "torch-en",
					       GPIOD_OUT_LOW, "sm5714_fled_torch");
	if (IS_ERR(fled->men_gpio))
		return dev_err_probe(dev, PTR_ERR(fled->men_gpio), "can't get torch-en-gpio\n");

	pdata->led.fen_pin = desc_to_gpio(fled->fen_gpio);
	pdata->led.men_pin = desc_to_gpio(fled->men_gpio);

	dev_info(dev, "%s: f_cur=0x%x, pre_cur=0x%x, t_cur=0x%x, tout=%d, gpio=%d:%d\n",
		__func__, pdata->led.flash_brightness, pdata->led.preflash_brightness,
		pdata->led.torch_brightness, pdata->led.timeout, pdata->led.fen_pin, pdata->led.men_pin);

	return 0;
}

static void sm5714_fled_init(struct sm5714_fled_data *fled)
{
	fled_set_mode(fled, FLED_MODE_OFF);
	fled->pdata->led.en_mled = 0;
	fled->pdata->led.en_fled = 0;
	fled->pdata->led.pre_fled = 0;
	fled->pdata->led.used_gpio_ctrl = 0;

	fled->torch_on_cnt = 0;
	fled->flash_on_cnt = 0;
	fled->flash_prepare_cnt = 0;
}

static int sm5714_fled_probe(struct platform_device *pdev)
{
	struct sm5714_dev *sm5714 = dev_get_drvdata(pdev->dev.parent);
	struct sm5714_fled_data *fled;
	struct device_node *np;
	int ret;

	fled = devm_kzalloc(&pdev->dev, sizeof(struct sm5714_fled_data), GFP_KERNEL);
	if (!fled)
		return -ENOMEM;

	fled->dev = &pdev->dev;
	fled->i2c = sm5714->charger;

	fled->pdata = devm_kzalloc(&pdev->dev, sizeof(struct sm5714_fled_platform_data), GFP_KERNEL);
	if (!fled->pdata)
		return -ENOMEM;

	np = of_get_child_by_name(pdev->dev.parent->of_node, "sm5714-fled");
	if (!np)
		return dev_err_probe(&pdev->dev, -ENODEV, "can't find sm5714-fled node\n");

	ret = sm5714_fled_parse_dt(fled, np);
	of_node_put(np);
	if (ret < 0)
		return ret;

	ret = devm_mutex_init(&pdev->dev, &fled->fled_mutex);
	if (ret)
		return ret;

	sm5714_fled_init(fled);
	platform_set_drvdata(pdev, fled);
	g_sm5714_fled = fled;

	dev_info(&pdev->dev, "sm5714 fled probe done [%s] (rev=%d).\n",
		 SM5714_FLED_VERSION, sm5714->pmic_rev);

	return 0;
}

static void sm5714_fled_remove(struct platform_device *pdev)
{
	struct sm5714_fled_data *fled = platform_get_drvdata(pdev);

	g_sm5714_fled = NULL;

	mutex_lock(&fled->fled_mutex);
	fled_set_mode(fled, FLED_MODE_OFF);
	gpiod_set_value_cansleep(fled->men_gpio, 0);
	gpiod_set_value_cansleep(fled->fen_gpio, 0);
	mutex_unlock(&fled->fled_mutex);
}

static const struct platform_device_id sm5714_fled_id[] = {
	{"sm5714-fled", 0},
	{},
};
MODULE_DEVICE_TABLE(platform, sm5714_fled_id);

static struct platform_driver sm5714_led_driver = {
	.driver = {
		.name  = "sm5714-fled",
	},
	.probe  = sm5714_fled_probe,
	.remove = sm5714_fled_remove,
	.id_table = sm5714_fled_id,
};
module_platform_driver(sm5714_led_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Samsung Electronics");
MODULE_DESCRIPTION("Flash-LED device driver for SM5714");
MODULE_VERSION(SM5714_FLED_VERSION);
