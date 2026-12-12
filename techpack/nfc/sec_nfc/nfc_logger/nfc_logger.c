/*
 * Copyright (c) 2016 Samsung Electronics Co., Ltd.
 *		http://www.samsung.com
 *
 * NFC logger
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/kernel.h>
#include <linux/errno.h>
#include <linux/string.h>
#include <linux/types.h>
#include <linux/stat.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/time.h>
#include <linux/uaccess.h>
#include <linux/ktime.h>
#include <linux/sched/clock.h>

#include "nfc_logger.h"

#define BUF_SIZE	SZ_128K
#define BOOT_LOG_SIZE	2400
#define MAX_STR_LEN	160
#define PROC_FILE_NAME	"nfclog"
#define LOG_PREFIX	"sec-nfc"
#define PRINT_DATE_FREQ	20

static char nfc_log_buf[BUF_SIZE];
static unsigned int g_curpos;
static int is_nfc_logger_init;
static int is_buf_full;
static int g_log_max_count = -1;
static void (*print_nfc_status)(void);
static struct proc_dir_entry *g_entry;

/* set max log count, if count is -1, no limit */
void nfc_logger_set_max_count(int count)
{
	g_log_max_count = count;
}

void nfc_logger_get_date_time(char *date_time, int size)
{
	struct timespec64 ts;
	struct tm tm;
	unsigned long sec;

	ktime_get_real_ts64(&ts);
	sec = ts.tv_sec - (sys_tz.tz_minuteswest * 60);
	time64_to_tm(sec, 0, &tm);
	snprintf(date_time, size, "%02d-%02d %02d:%02d:%02d.%03lu", tm.tm_mon + 1, tm.tm_mday,
				tm.tm_hour, tm.tm_min, tm.tm_sec, ts.tv_nsec / 1000000);
}

void nfc_logger_print(char *fmt, ...)
{
	int len;
	va_list args;
	char buf[MAX_STR_LEN] = {0, };
	u64 time;
	u32 nsec;
	unsigned int curpos;
	static unsigned int log_count = PRINT_DATE_FREQ;
	char date_time[64] = {0, };
	bool date_time_print = false;

	if (!is_nfc_logger_init)
		return;

	if (g_log_max_count == 0)
		return;
	else if (g_log_max_count > 0)
		g_log_max_count--;

	if (--log_count == 0) {
		nfc_logger_get_date_time(date_time, sizeof(date_time));
		log_count = PRINT_DATE_FREQ;
		date_time_print = true;
	}

	time = local_clock();
	nsec = do_div(time, 1000000000);
	if (g_curpos < BOOT_LOG_SIZE)
		len = snprintf(buf, sizeof(buf), "[B%4llu.%06u] ", time, nsec / 1000);
	else
		len = snprintf(buf, sizeof(buf), "[%5llu.%06u] ", time, nsec / 1000);

	if (date_time_print)
		len += snprintf(buf + len, sizeof(buf) - len, "[%s] ", date_time);

	va_start(args, fmt);
	len += vsnprintf(buf + len, MAX_STR_LEN - len, fmt, args);
	va_end(args);

	if (len > MAX_STR_LEN)
		len = MAX_STR_LEN;

	curpos = g_curpos;
	if (curpos + len >= BUF_SIZE) {
		g_curpos = curpos = BOOT_LOG_SIZE;
		is_buf_full = 1;
	}
	memcpy(nfc_log_buf + curpos, buf, len);
	g_curpos += len;
}

void nfc_logger_register_nfc_stauts_func(void (*print_status_callback)(void))
{
	print_nfc_status = print_status_callback;
}

void nfc_print_hex_dump(void *buf, void *pref, size_t size)
{
	uint8_t *ptr = buf;
	size_t i;
	char tmp[128] = {0x0, };
	char *ptmp = tmp;
	int len;

	if (!is_nfc_logger_init)
		return;

	if (g_log_max_count == 0)
		return;
	else if (g_log_max_count > 0)
		g_log_max_count--;

	for (i = 0; i < size; i++) {
		len = snprintf(ptmp, 4, "%02x ", *ptr++);
		ptmp = ptmp + len;
		if (((i+1)%16) == 0) {
			nfc_logger_print("%s%s\n", (char *)pref, tmp);
			ptmp = tmp;
		}
	}

	if (i % 16) {
		len = ptmp - tmp;
		tmp[len] = 0x0;
		nfc_logger_print("%s%s\n", (char *)pref, tmp);
	}
}

static ssize_t nfc_logger_read(struct file *file, char __user *buf, size_t len, loff_t *offset)
{
	loff_t pos = *offset;
	ssize_t count;
	size_t size;
	unsigned int curpos = g_curpos;

	if (is_buf_full || BUF_SIZE <= curpos)
		size = BUF_SIZE;
	else
		size = (size_t)curpos;

	if (pos >= size)
		return 0;

	if (print_nfc_status && !pos)
		print_nfc_status();

	count = min(len, size);

	if ((pos + count) > size)
		count = size - pos;

	if (copy_to_user(buf, nfc_log_buf + pos, count))
		return -EFAULT;

	*offset += count;

	return count;
}

static const struct proc_ops nfc_logger_ops = {
	.proc_read = nfc_logger_read,
	.proc_lseek = default_llseek,
};

int nfc_logger_init(void)
{
	struct proc_dir_entry *entry;

	if (is_nfc_logger_init)
		return 0;

	entry = proc_create(PROC_FILE_NAME, 0444, NULL, &nfc_logger_ops);
	if (!entry) {
		pr_err("%s: failed to create proc entry\n", __func__);
		return 0;
	}

	proc_set_size(entry, BUF_SIZE);
	is_nfc_logger_init = 1;
	nfc_logger_print("nfc logger init ok\n");

	g_entry = entry;

	return 0;
}

void nfc_logger_deinit(void)
{
	if (!g_entry)
		return;

	proc_remove(g_entry);
	g_entry = NULL;
	is_nfc_logger_init = 0;
}
