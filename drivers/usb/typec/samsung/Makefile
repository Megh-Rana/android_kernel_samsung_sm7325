# SPDX-License-Identifier: GPL-2.0-only
obj-$(CONFIG_PDIC_NOTIFIER) += pdic_notifier_module.o
pdic_notifier_module-y := pdic_notifier.o pdic_sysfs.o pdic_core.o pdic_misc.o pdic_param.o

obj-$(CONFIG_USB_TYPEC_MANAGER_NOTIFIER) += usb_typec_manager.o
usb_typec_manager-y := usb_typec_manager_notifier.o
usb_typec_manager-$(CONFIG_USB_HW_PARAM) += usb_typec_manager_hwparam.o

obj-$(CONFIG_IF_CB_MANAGER) += if_cb_manager.o

obj-$(CONFIG_PDIC_SM5714) += pdic_sm5714.o
pdic_sm5714-y := sm5714_typec.o sm5714_policy.o sm5714_pd.o
