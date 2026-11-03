/*
 * Copyright (c) 2026 The Linux Foundation. All rights reserved.
 *
 * Ring-buffer trace for the beacon-RSNXE delivery path. See
 * wlan_hdd_rsnxe_dbg.h for why this exists (no usable kernel log channel).
 */
#include <linux/module.h>
#include <linux/debugfs.h>
#include <linux/seq_file.h>
#include <linux/spinlock.h>
#include <linux/jiffies.h>
#include <linux/string.h>
#include <linux/kernel.h>
#include <stdarg.h>
#include "wlan_hdd_rsnxe_dbg.h"

#define RSNXE_DBG_LINES 1024
#define RSNXE_DBG_LINE_LEN 176

static char rsnxe_dbg_ring[RSNXE_DBG_LINES][RSNXE_DBG_LINE_LEN];
static int rsnxe_dbg_len[RSNXE_DBG_LINES];
static DEFINE_SPINLOCK(rsnxe_dbg_lock);
static atomic_t rsnxe_dbg_total = ATOMIC_INIT(0);
static struct dentry *rsnxe_dbg_dentry;

void rsnxe_dbg_log(const char *fmt, ...)
{
	va_list ap;
	unsigned long flags;
	int slot, n;
	uint32_t ms = jiffies_to_msecs(jiffies);

	spin_lock_irqsave(&rsnxe_dbg_lock, flags);
	slot = (atomic_inc_return(&rsnxe_dbg_total) - 1) % RSNXE_DBG_LINES;
	n = scnprintf(rsnxe_dbg_ring[slot], RSNXE_DBG_LINE_LEN, "[%u.%03u] ",
		      ms / 1000, ms % 1000);
	va_start(ap, fmt);
	n += vscnprintf(rsnxe_dbg_ring[slot] + n, RSNXE_DBG_LINE_LEN - n,
			fmt, ap);
	va_end(ap);
	rsnxe_dbg_len[slot] = n;
	spin_unlock_irqrestore(&rsnxe_dbg_lock, flags);
}

int rsnxe_dbg_find_ie(const uint8_t *buf, int buflen, uint8_t eid,
		      uint8_t *ie_len)
{
	const uint8_t *p = buf;
	int left = buflen;

	if (!buf || left <= 0)
		return -1;
	while (left >= 2) {
		uint8_t id = p[0];
		uint8_t len = p[1];

		if ((int)len + 2 > left)
			return -1;
		if (id == eid) {
			if (ie_len)
				*ie_len = len;
			return (int)(p - buf);
		}
		left -= len + 2;
		p += len + 2;
	}
	return -1;
}

static int rsnxe_dbg_seq_show(struct seq_file *m, void *v)
{
	unsigned long flags;
	int total, start, i;

	spin_lock_irqsave(&rsnxe_dbg_lock, flags);
	total = atomic_read(&rsnxe_dbg_total);
	spin_unlock_irqrestore(&rsnxe_dbg_lock, flags);

	start = total > RSNXE_DBG_LINES ? total - RSNXE_DBG_LINES : 0;
	for (i = start; i < total; i++) {
		int slot = i % RSNXE_DBG_LINES;
		char tmp[RSNXE_DBG_LINE_LEN];
		int len;

		spin_lock_irqsave(&rsnxe_dbg_lock, flags);
		len = rsnxe_dbg_len[slot];
		if (len > 0)
			memcpy(tmp, rsnxe_dbg_ring[slot], len + 1);
		spin_unlock_irqrestore(&rsnxe_dbg_lock, flags);
		if (len > 0)
			seq_printf(m, "%s\n", tmp);
	}
	return 0;
}

static int rsnxe_dbg_open(struct inode *inode, struct file *file)
{
	return single_open(file, rsnxe_dbg_seq_show, NULL);
}

static const struct file_operations rsnxe_dbg_fops = {
	.owner = THIS_MODULE,
	.open = rsnxe_dbg_open,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = single_release,
};

void rsnxe_dbg_init(void)
{
	if (!rsnxe_dbg_dentry)
		rsnxe_dbg_dentry = debugfs_create_file("rsnxe_trace",
							0444, NULL, NULL,
							&rsnxe_dbg_fops);
}
