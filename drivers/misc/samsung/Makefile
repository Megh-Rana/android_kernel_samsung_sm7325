# SPDX-License-Identifier: GPL-2.0-only
obj-$(CONFIG_SWITCH) += switch_class.o
obj-$(CONFIG_VBUS_NOTIFIER) += vbus_notifier.o

obj-$(CONFIG_MUIC_NOTIFIER) += common_muic.o
common_muic-y := muic-core.o muic_notifier.o muic_param.o

obj-$(CONFIG_MUIC_SM5714) += muic_sm5714.o
muic_sm5714-y := sm5714-muic.o sm5714-muic-afc.o
muic_sm5714-$(CONFIG_MUIC_SUPPORT_PDIC) += sm5714-muic-pdic.o
