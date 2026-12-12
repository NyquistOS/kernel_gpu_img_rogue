/* SPDX-License-Identifier: GPL-2.0-only OR MIT */
/*
 * System information for the PowerVR GE8320 of the MediaTek MT6765.
 */

#ifndef SYSINFO_H
#define SYSINFO_H

/* System specific poll and timeout details, as MediaTek sets them */
#if defined(PVR_LINUX_USING_WORKQUEUES)
#define MAX_HW_TIME_US					(1000000)
#define DEVICES_WATCHDOG_POWER_ON_SLEEP_TIMEOUT		(10000)
#define DEVICES_WATCHDOG_POWER_OFF_SLEEP_TIMEOUT	(3600000)
#define WAIT_TRY_COUNT					(20000)
#else
#define MAX_HW_TIME_US					(5000000)
#define DEVICES_WATCHDOG_POWER_ON_SLEEP_TIMEOUT		(10000)
#define DEVICES_WATCHDOG_POWER_OFF_SLEEP_TIMEOUT	(3600000)
#define WAIT_TRY_COUNT					(100000)
#endif

#define EVENT_OBJECT_TIMEOUT_US				(100000)

#define SYS_RGX_DEV_NAME		"mt6765-gpu"
#define SYS_RGX_OF_COMPATIBLE		"mediatek,mt6765-gpu"

#endif /* SYSINFO_H */
