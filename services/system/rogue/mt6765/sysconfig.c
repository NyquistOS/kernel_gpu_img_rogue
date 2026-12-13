// SPDX-License-Identifier: GPL-2.0-only OR MIT
/*
 * System layer for the PowerVR GE8320 of the MediaTek MT6765, on the
 * standard kernel frameworks.
 *
 * It does what MediaTek's GPU frequency driver (gpufreq, v2_legacy) and
 * platform glue (rgx_mtk) do in the BSP:
 *
 * - power: Vcore (requested through DVFSRC), the MFG clock mux, then the
 *   MFG power domains (MFG_ASYNC, MFG, MFG_CORE0, nested in the devicetree
 *   so runtime PM powers them in that order). Power-off is the reverse, and
 *   parks the mux on the 26 MHz clock before gating it.
 * - after each power-on, the GPU power-island controller setup in MFGCFG.
 * - DVFS: frequency through the MFGPLL, parking the mux on the 26 MHz clock
 *   while the PLL changes, and voltage through the Vcore regulator. The
 *   operating points come from the devicetree, filtered by the speed bin
 *   in the eFuse; the DDK's devfreq support (pvr_dvfs_device.c) drives them.
 *
 * DVFS uses MediaTek's GPU frequency policy: the "mtk-ged" devfreq governor
 * of GED, which MediaTek's graphics userspace also talks to.
 */

#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/dma-mapping.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/nvmem-consumer.h>
#include <linux/platform_device.h>
#include <linux/pm_opp.h>
#include <linux/pm_runtime.h>
#include <linux/regulator/consumer.h>
#include <linux/slab.h>

#include "img_defs.h"
#include "interrupt_support.h"
#include "physheap.h"
#include "pvr_debug.h"
#include "pvrsrv.h"
#include "pvrsrv_device.h"
#include "rgxdevice.h"
#include "syscommon.h"
#include "sysconfig.h"
#include "uma_heap_fns.h"

/*
 * MediaTek's GPU frequency policy, a devfreq governor of GED, which must
 * be loaded first
 */
#define MT6765_GPU_GOVERNOR		"mtk-ged"
MODULE_SOFTDEP("pre: ged");

/* The GPU's DMA address width */
#define MT6765_GPU_DMA_BITS		34

/* MFGCFG: GPU power-island controller (HW APM) */
#define MFGCFG_APM_CTRL			0x024
#define MFGCFG_APM_TIMING(n)		(0x504 + 4 * (n))

/*
 * Power-island controller timings, written after each power-on, as
 * MediaTek's driver writes them (MTKInitHWAPM).
 */
static const u32 mt6765_apm_timing[] = {
	0x01a80000, 0x00080010, 0x00100008, 0x00b800c8, 0x00b000c0,
	0x00c000c8, 0x00b000b8, 0x00d000d0, 0x00d000d0, 0x00d00000,
};

#define MFGCFG_APM_CTRL_SETUP		0x9004001b
#define MFGCFG_APM_CTRL_RUN		0x8004001b

/* Vcore settling time after a change, as MediaTek's driver waits */
#define MT6765_VCORE_SETTLE_US		250

/* MFGPLL settling time after a change, as MediaTek's driver waits */
#define MT6765_MFGPLL_SETTLE_US		20

struct mt6765_gpu {
	struct device *dev;
	void __iomem *mfgcfg;

	/* mfg_sel mux, its MFGPLL parent and its 26 MHz parking parent */
	struct clk *clk_mux;
	struct clk *clk_main;
	struct clk *clk_sub;

	/* Vcore, through DVFSRC */
	struct regulator *vcore;
	int vcore_max_uv;

	/* Serialises power and DVFS changes */
	struct mutex lock;
	bool powered;
	unsigned long freq;
	int volt;

	PVRSRV_DEVICE_CONFIG config;
	RGX_DATA rgx_data;
	RGX_TIMING_INFORMATION timing;
	PHYS_HEAP_CONFIG heap;
};

static PVRSRV_ERROR mt6765_gpu_errno(int err)
{
	switch (err) {
	case 0:
		return PVRSRV_OK;
	case -EPROBE_DEFER:
		return PVRSRV_ERROR_PROBE_DEFER;
	case -ENOMEM:
		return PVRSRV_ERROR_OUT_OF_MEMORY;
	default:
		return PVRSRV_ERROR_INIT_FAILURE;
	}
}

static void mt6765_gpu_apm_init(struct mt6765_gpu *gpu)
{
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(mt6765_apm_timing); i++)
		writel(mt6765_apm_timing[i],
		       gpu->mfgcfg + MFGCFG_APM_TIMING(i));

	writel(MFGCFG_APM_CTRL_SETUP, gpu->mfgcfg + MFGCFG_APM_CTRL);
	writel(MFGCFG_APM_CTRL_RUN, gpu->mfgcfg + MFGCFG_APM_CTRL);
}

static int mt6765_gpu_power_on(struct mt6765_gpu *gpu)
{
	int ret;

	ret = regulator_enable(gpu->vcore);
	if (ret) {
		dev_err(gpu->dev, "failed to enable Vcore: %d\n", ret);
		return ret;
	}

	ret = clk_prepare_enable(gpu->clk_mux);
	if (ret) {
		dev_err(gpu->dev, "failed to enable the MFG clock: %d\n", ret);
		goto err_vcore;
	}

	ret = clk_set_parent(gpu->clk_mux, gpu->clk_main);
	if (ret) {
		dev_err(gpu->dev, "failed to switch the MFG clock to the MFGPLL: %d\n",
			ret);
		goto err_clk;
	}

	ret = pm_runtime_resume_and_get(gpu->dev);
	if (ret) {
		dev_err(gpu->dev, "failed to power the MFG domains: %d\n", ret);
		goto err_parent;
	}

	mt6765_gpu_apm_init(gpu);

	gpu->powered = true;

	return 0;

err_parent:
	clk_set_parent(gpu->clk_mux, gpu->clk_sub);
err_clk:
	clk_disable_unprepare(gpu->clk_mux);
err_vcore:
	regulator_disable(gpu->vcore);
	return ret;
}

static int mt6765_gpu_power_off(struct mt6765_gpu *gpu)
{
	int ret;

	ret = pm_runtime_put_sync(gpu->dev);
	if (ret < 0) {
		dev_err(gpu->dev, "failed to power off the MFG domains: %d\n",
			ret);
		return ret;
	}

	ret = clk_set_parent(gpu->clk_mux, gpu->clk_sub);
	if (ret)
		dev_warn(gpu->dev, "failed to park the MFG clock: %d\n", ret);

	clk_disable_unprepare(gpu->clk_mux);

	ret = regulator_disable(gpu->vcore);
	if (ret)
		dev_warn(gpu->dev, "failed to release Vcore: %d\n", ret);

	gpu->powered = false;

	return 0;
}

static PVRSRV_ERROR SysPrePowerState(IMG_HANDLE hSysData,
				     PVRSRV_SYS_POWER_STATE eNewPowerState,
				     PVRSRV_SYS_POWER_STATE eCurrentPowerState,
				     PVRSRV_POWER_FLAGS ePwrFlags)
{
	struct mt6765_gpu *gpu = hSysData;
	int ret = 0;

	PVR_UNREFERENCED_PARAMETER(ePwrFlags);

	if (eNewPowerState != PVRSRV_SYS_POWER_STATE_OFF ||
	    eCurrentPowerState != PVRSRV_SYS_POWER_STATE_ON)
		return PVRSRV_OK;

	mutex_lock(&gpu->lock);
	if (gpu->powered)
		ret = mt6765_gpu_power_off(gpu);
	mutex_unlock(&gpu->lock);

	return ret ? PVRSRV_ERROR_DEVICE_POWER_CHANGE_FAILURE : PVRSRV_OK;
}

static PVRSRV_ERROR SysPostPowerState(IMG_HANDLE hSysData,
				      PVRSRV_SYS_POWER_STATE eNewPowerState,
				      PVRSRV_SYS_POWER_STATE eCurrentPowerState,
				      PVRSRV_POWER_FLAGS ePwrFlags)
{
	struct mt6765_gpu *gpu = hSysData;
	int ret = 0;

	PVR_UNREFERENCED_PARAMETER(ePwrFlags);

	if (eNewPowerState != PVRSRV_SYS_POWER_STATE_ON ||
	    eCurrentPowerState != PVRSRV_SYS_POWER_STATE_OFF)
		return PVRSRV_OK;

	mutex_lock(&gpu->lock);
	if (!gpu->powered)
		ret = mt6765_gpu_power_on(gpu);
	mutex_unlock(&gpu->lock);

	return ret ? PVRSRV_ERROR_DEVICE_POWER_CHANGE_FAILURE : PVRSRV_OK;
}

static PVRSRV_SYS_POWER_STATE SysGpuDomainPower(PPVRSRV_DEVICE_NODE psDevNode)
{
	struct mt6765_gpu *gpu = psDevNode->psDevConfig->hSysData;

	return READ_ONCE(gpu->powered) ? PVRSRV_SYS_POWER_STATE_ON :
					 PVRSRV_SYS_POWER_STATE_OFF;
}

static IMG_UINT32 SysClockFreqGet(IMG_HANDLE hSysData)
{
	struct mt6765_gpu *gpu = hSysData;

	return clk_get_rate(gpu->clk_main);
}

static int mt6765_gpu_set_rate(struct mt6765_gpu *gpu, unsigned long freq)
{
	int ret, err;

	if (!gpu->powered)
		return clk_set_rate(gpu->clk_main, freq);

	/* Run the GPU from the 26 MHz clock while the MFGPLL changes */
	ret = clk_set_parent(gpu->clk_mux, gpu->clk_sub);
	if (ret)
		return ret;

	ret = clk_set_rate(gpu->clk_main, freq);
	udelay(MT6765_MFGPLL_SETTLE_US);

	err = clk_set_parent(gpu->clk_mux, gpu->clk_main);

	return ret ? ret : err;
}

static void SysDVFSSetFrequency(IMG_HANDLE hSysData, IMG_UINT32 ui32Freq)
{
	struct mt6765_gpu *gpu = hSysData;
	int ret;

	mutex_lock(&gpu->lock);
	ret = mt6765_gpu_set_rate(gpu, ui32Freq);
	if (ret)
		dev_err(gpu->dev, "failed to set the GPU clock to %u Hz: %d\n",
			ui32Freq, ret);
	else
		gpu->freq = clk_get_rate(gpu->clk_main);
	mutex_unlock(&gpu->lock);
}

static void SysDVFSSetVoltage(IMG_HANDLE hSysData, IMG_UINT32 ui32Volt)
{
	struct mt6765_gpu *gpu = hSysData;
	int ret;

	mutex_lock(&gpu->lock);
	ret = regulator_set_voltage(gpu->vcore, ui32Volt, gpu->vcore_max_uv);
	if (ret) {
		dev_err(gpu->dev, "failed to request Vcore %u uV: %d\n",
			ui32Volt, ret);
	} else {
		gpu->volt = ui32Volt;
		udelay(MT6765_VCORE_SETTLE_US);
	}
	mutex_unlock(&gpu->lock);
}

/*
 * Keep the operating points of this chip's speed bin, and start at the
 * lowest one.
 */
static int mt6765_gpu_init_opps(struct mt6765_gpu *gpu)
{
	struct device *dev = gpu->dev;
	struct dev_pm_opp *opp;
	unsigned long freq;
	u32 speed_bin;
	int ret;

	ret = nvmem_cell_read_u32(dev, "speed-bin", &speed_bin);
	if (ret)
		return dev_err_probe(dev, ret, "failed to read the speed bin\n");

	ret = devm_pm_opp_set_supported_hw(dev, &speed_bin, 1);
	if (ret)
		return dev_err_probe(dev, ret, "failed to set the speed bin\n");

	ret = devm_pm_opp_of_add_table(dev);
	if (ret)
		return dev_err_probe(dev, ret,
				     "failed to add the operating points\n");

	freq = ULONG_MAX;
	opp = dev_pm_opp_find_freq_floor(dev, &freq);
	if (IS_ERR(opp))
		return dev_err_probe(dev, PTR_ERR(opp),
				     "no operating point for speed bin %#x\n",
				     speed_bin);
	gpu->vcore_max_uv = dev_pm_opp_get_voltage(opp);
	dev_pm_opp_put(opp);

	freq = 0;
	opp = dev_pm_opp_find_freq_ceil(dev, &freq);
	if (IS_ERR(opp))
		return PTR_ERR(opp);
	gpu->volt = dev_pm_opp_get_voltage(opp);
	dev_pm_opp_put(opp);

	ret = regulator_set_voltage(gpu->vcore, gpu->volt, gpu->vcore_max_uv);
	if (ret)
		return dev_err_probe(dev, ret, "failed to request Vcore\n");

	ret = clk_set_rate(gpu->clk_main, freq);
	if (ret)
		return dev_err_probe(dev, ret, "failed to set the GPU clock\n");
	gpu->freq = clk_get_rate(gpu->clk_main);

	dev_info(dev, "speed bin %#x, %lu MHz at %d mV, up to %d mV\n",
		 speed_bin, gpu->freq / 1000000, gpu->volt / 1000,
		 gpu->vcore_max_uv / 1000);

	return 0;
}

static int mt6765_gpu_init(struct mt6765_gpu *gpu)
{
	struct device *dev = gpu->dev;
	struct platform_device *pdev = to_platform_device(dev);
	PVRSRV_DEVICE_CONFIG *config = &gpu->config;
	struct resource *res;
	int irq, ret;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (!res)
		return dev_err_probe(dev, -ENODEV, "no GPU registers\n");
	config->sRegsCpuPBase.uiAddr = res->start;
	config->ui32RegsSize = resource_size(res);

	gpu->mfgcfg = devm_platform_ioremap_resource(pdev, 1);
	if (IS_ERR(gpu->mfgcfg))
		return dev_err_probe(dev, PTR_ERR(gpu->mfgcfg),
				     "failed to map MFGCFG\n");

	irq = platform_get_irq(pdev, 0);
	if (irq < 0)
		return irq;
	config->ui32IRQ = irq;

	gpu->clk_mux = devm_clk_get(dev, "mux");
	if (IS_ERR(gpu->clk_mux))
		return dev_err_probe(dev, PTR_ERR(gpu->clk_mux),
				     "failed to get the MFG clock mux\n");

	gpu->clk_main = devm_clk_get(dev, "main");
	if (IS_ERR(gpu->clk_main))
		return dev_err_probe(dev, PTR_ERR(gpu->clk_main),
				     "failed to get the MFGPLL\n");

	gpu->clk_sub = devm_clk_get(dev, "sub");
	if (IS_ERR(gpu->clk_sub))
		return dev_err_probe(dev, PTR_ERR(gpu->clk_sub),
				     "failed to get the parking clock\n");

	gpu->vcore = devm_regulator_get(dev, "vcore");
	if (IS_ERR(gpu->vcore))
		return dev_err_probe(dev, PTR_ERR(gpu->vcore),
				     "failed to get Vcore\n");

	ret = dma_set_mask_and_coherent(dev, DMA_BIT_MASK(MT6765_GPU_DMA_BITS));
	if (ret)
		return dev_err_probe(dev, ret, "failed to set the DMA mask\n");

	ret = mt6765_gpu_init_opps(gpu);
	if (ret)
		return ret;

	ret = devm_pm_runtime_enable(dev);
	if (ret)
		return ret;

	return 0;
}

PVRSRV_ERROR SysDevInit(void *pvOSDevice, PVRSRV_DEVICE_CONFIG **ppsDevConfig)
{
	struct device *dev = pvOSDevice;
	PVRSRV_DEVICE_CONFIG *config;
	struct mt6765_gpu *gpu;
	int ret;

	gpu = devm_kzalloc(dev, sizeof(*gpu), GFP_KERNEL);
	if (!gpu)
		return PVRSRV_ERROR_OUT_OF_MEMORY;

	gpu->dev = dev;
	mutex_init(&gpu->lock);

	ret = mt6765_gpu_init(gpu);
	if (ret)
		return mt6765_gpu_errno(ret);

	/* System memory, seen at the same addresses by the GPU */
	gpu->heap.eType = PHYS_HEAP_TYPE_UMA;
	gpu->heap.ui32UsageFlags = PHYS_HEAP_USAGE_GPU_LOCAL;
	gpu->heap.uConfig.sUMA.pszPDumpMemspaceName = "SYSMEM";
	gpu->heap.uConfig.sUMA.pszHeapName = "uma_gpu_local";
	gpu->heap.uConfig.sUMA.psMemFuncs = &g_sUmaHeapFns;
	gpu->heap.uConfig.sUMA.hPrivData = gpu;

	gpu->timing.ui32CoreClockSpeed = gpu->freq;
	gpu->timing.bEnableActivePM = IMG_TRUE;
	gpu->timing.ui32ActivePMLatencyms = SYS_RGX_ACTIVE_POWER_LATENCY_MS;
	gpu->timing.bEnableRDPowIsland = IMG_TRUE;
	gpu->rgx_data.psRGXTimingInfo = &gpu->timing;

	config = &gpu->config;
	config->pvOSDevice = dev;
	config->pszName = RGX_HW_SYSTEM_NAME;
	config->pszVersion = NULL;
	config->eCacheSnoopingMode = PVRSRV_DEVICE_SNOOP_NONE;
	config->hDevData = &gpu->rgx_data;
	config->hSysData = gpu;
	config->bHasNonMappableLocalMemory = IMG_FALSE;
	config->bHasFBCDCVersion31 = IMG_FALSE;
	config->eDefaultHeap = PVRSRV_PHYS_HEAP_GPU_LOCAL;
	config->pasPhysHeaps = &gpu->heap;
	config->ui32PhysHeapCount = 1;
	config->pfnPrePowerState = SysPrePowerState;
	config->pfnPostPowerState = SysPostPowerState;
	config->pfnGpuDomainPower = SysGpuDomainPower;
	config->pfnClockFreqGet = SysClockFreqGet;
	config->pfnSysDevErrorNotify = SysRGXErrorNotify;
	config->bDevicePA0IsValid = IMG_FALSE;
	config->eDriverMode = DRIVER_MODE_NATIVE;

	config->sDVFS.sDVFSDeviceCfg.ui32PollMs = SYS_RGX_DVFS_POLL_MS;
	/*
	 * Change the clock without idling the GPU, as MediaTek's driver does:
	 * the GPU runs from the 26 MHz clock while the MFGPLL changes.
	 */
	config->sDVFS.sDVFSDeviceCfg.bIdleReq = IMG_FALSE;
	config->sDVFS.sDVFSDeviceCfg.pfnSetFrequency = SysDVFSSetFrequency;
	config->sDVFS.sDVFSDeviceCfg.pfnSetVoltage = SysDVFSSetVoltage;
	config->sDVFS.sDVFSDeviceCfg.pszGovernor = MT6765_GPU_GOVERNOR;

	*ppsDevConfig = config;

	return PVRSRV_OK;
}

void SysDevDeInit(PVRSRV_DEVICE_CONFIG *psDevConfig)
{
	struct mt6765_gpu *gpu = psDevConfig->hSysData;

	mutex_lock(&gpu->lock);
	if (gpu->powered)
		mt6765_gpu_power_off(gpu);
	mutex_unlock(&gpu->lock);

	psDevConfig->pvOSDevice = NULL;
}

PVRSRV_ERROR SysInstallDeviceLISR(IMG_HANDLE hSysData,
				  IMG_UINT32 ui32IRQ,
				  const IMG_CHAR *pszName,
				  PFN_LISR pfnLISR,
				  void *pvData,
				  IMG_HANDLE *phLISRData)
{
	PVR_UNREFERENCED_PARAMETER(hSysData);

	/* The trigger type comes from the devicetree */
	return OSInstallSystemLISR(phLISRData, ui32IRQ, pszName, pfnLISR,
				   pvData, SYS_IRQ_FLAG_TRIGGER_DEFAULT);
}

PVRSRV_ERROR SysUninstallDeviceLISR(IMG_HANDLE hLISRData)
{
	return OSUninstallSystemLISR(hLISRData);
}

PVRSRV_ERROR SysDebugInfo(PVRSRV_DEVICE_CONFIG *psDevConfig,
			  DUMPDEBUG_PRINTF_FUNC *pfnDumpDebugPrintf,
			  void *pvDumpDebugFile)
{
	struct mt6765_gpu *gpu = psDevConfig->hSysData;

	PVR_DUMPDEBUG_LOG("------[ %s system layer ]------", RGX_HW_SYSTEM_NAME);
	PVR_DUMPDEBUG_LOG("Power: %s", READ_ONCE(gpu->powered) ? "on" : "off");
	PVR_DUMPDEBUG_LOG("Clock: %lu Hz (MFGPLL %lu Hz, mux on %s)",
			  READ_ONCE(gpu->freq), clk_get_rate(gpu->clk_main),
			  clk_is_match(clk_get_parent(gpu->clk_mux), gpu->clk_main) ?
			  "MFGPLL" : "26 MHz");
	PVR_DUMPDEBUG_LOG("Vcore request: %d uV, Vcore: %d uV",
			  READ_ONCE(gpu->volt), regulator_get_voltage(gpu->vcore));

	return PVRSRV_OK;
}
