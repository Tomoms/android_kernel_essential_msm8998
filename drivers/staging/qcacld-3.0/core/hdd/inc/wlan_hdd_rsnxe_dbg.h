/*
 * Copyright (c) 2026 The Linux Foundation. All rights reserved.
 *
 * Debug instrumentation for the Bug-5 beacon-RSNXE study (build15).
 * Kernel printk is unreachable from adb on this device (SELinux denies
 * both klogctl and /dev/kmsg reads), so traces go to a ring buffer
 * exposed via debugfs at /sys/kernel/debug/rsnxe_trace.
 */
#ifndef __WLAN_HDD_RSNXE_DBG_H
#define __WLAN_HDD_RSNXE_DBG_H

#include <linux/types.h>

#define RSNXE_DBG_EID 244

void rsnxe_dbg_log(const char *fmt, ...);
void rsnxe_dbg_init(void);

/*
 * Returns the byte offset of the first information element with the given
 * eid inside buf, or -1 if absent/unparseable. Optionally returns the IE
 * body length through ie_len.
 */
int rsnxe_dbg_find_ie(const uint8_t *buf, int buflen, uint8_t eid,
			      uint8_t *ie_len);

#endif /* __WLAN_HDD_RSNXE_DBG_H */
