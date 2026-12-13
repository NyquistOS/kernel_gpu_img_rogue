/* SPDX-License-Identifier: GPL-2.0-only OR MIT */
/*
 * System configuration for the PowerVR GE8320 of the MediaTek MT6765.
 */

#ifndef SYSCONFIG_H
#define SYSCONFIG_H

#include "pvrsrv_device.h"
#include "rgxdevice.h"

#define RGX_HW_SYSTEM_NAME			"MT6765"

/*
 * Active power management: the firmware asks the host to power the GPU off
 * after it has been idle this long, as MediaTek sets it.
 */
#define SYS_RGX_ACTIVE_POWER_LATENCY_MS		(3)

/*
 * DVFS: how often the GPU's load is sampled. MediaTek's GED samples it
 * every 100 ms when the graphics stack gives it no frame timing, as
 * Android's does not.
 */
#define SYS_RGX_DVFS_POLL_MS			(100)

#endif /* SYSCONFIG_H */
