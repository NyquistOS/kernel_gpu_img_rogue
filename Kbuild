# SPDX-License-Identifier: GPL-2.0-only OR MIT
#
# PowerVR Rogue DDK 24.2@6620798 kernel driver for the GE8320 of the
# MediaTek MT6765 (BVNC 22.87.104.18).
#
# The build options of the driver are in include/config_kernel.h, which is
# included first in every file. The objects below are the ones that
# configuration needs, as in the DDK's own services/server/env/linux/Kbuild.mk.

PVR_ARCH := rogue
PVR_SYSTEM := mt6765

RGX_TOP := $(if $(filter /%,$(src)),,$(srctree)/)$(src)

obj-m += pvrsrvkm.o

ccflags-y += \
	-include $(RGX_TOP)/include/config_kernel.h \
	-D__linux__ \
	-fno-strict-aliasing \
	-Wno-missing-field-initializers \
	-Wno-format-zero-length \
	-Wmissing-prototypes \
	-Wstrict-prototypes \
	-Wno-unused-parameter \
	-Wno-sign-compare \
	-Wno-type-limits \
	-Wno-ignored-qualifiers

# Bridges
pvrsrvkm-y += \
	generated/$(PVR_ARCH)/cache_bridge/server_cache_bridge.o \
	generated/$(PVR_ARCH)/cache_bridge/client_cache_direct_bridge.o \
	generated/$(PVR_ARCH)/cmm_bridge/server_cmm_bridge.o \
	generated/$(PVR_ARCH)/devicememhistory_bridge/client_devicememhistory_direct_bridge.o \
	generated/$(PVR_ARCH)/devicememhistory_bridge/server_devicememhistory_bridge.o \
	generated/$(PVR_ARCH)/di_bridge/server_di_bridge.o \
	generated/$(PVR_ARCH)/dmabuf_bridge/server_dmabuf_bridge.o \
	generated/$(PVR_ARCH)/mm_bridge/client_mm_direct_bridge.o \
	generated/$(PVR_ARCH)/mm_bridge/server_mm_bridge.o \
	generated/$(PVR_ARCH)/mmextmem_bridge/server_mmextmem_bridge.o \
	generated/$(PVR_ARCH)/pvrtl_bridge/client_pvrtl_direct_bridge.o \
	generated/$(PVR_ARCH)/pvrtl_bridge/server_pvrtl_bridge.o \
	generated/$(PVR_ARCH)/rgxbreakpoint_bridge/server_rgxbreakpoint_bridge.o \
	generated/$(PVR_ARCH)/rgxcmp_bridge/server_rgxcmp_bridge.o \
	generated/$(PVR_ARCH)/rgxfwdbg_bridge/server_rgxfwdbg_bridge.o \
	generated/$(PVR_ARCH)/rgxhwperf_bridge/server_rgxhwperf_bridge.o \
	generated/$(PVR_ARCH)/rgxkicksync_bridge/server_rgxkicksync_bridge.o \
	generated/$(PVR_ARCH)/rgxregconfig_bridge/server_rgxregconfig_bridge.o \
	generated/$(PVR_ARCH)/rgxta3d_bridge/server_rgxta3d_bridge.o \
	generated/$(PVR_ARCH)/rgxtimerquery_bridge/server_rgxtimerquery_bridge.o \
	generated/$(PVR_ARCH)/rgxtq2_bridge/server_rgxtq2_bridge.o \
	generated/$(PVR_ARCH)/rgxtq_bridge/server_rgxtq_bridge.o \
	generated/$(PVR_ARCH)/srvcore_bridge/server_srvcore_bridge.o \
	generated/$(PVR_ARCH)/sync_bridge/client_sync_direct_bridge.o \
	generated/$(PVR_ARCH)/sync_bridge/server_sync_bridge.o \
	generated/$(PVR_ARCH)/synctracking_bridge/client_synctracking_direct_bridge.o \
	generated/$(PVR_ARCH)/synctracking_bridge/server_synctracking_bridge.o

# Device
pvrsrvkm-y += \
	services/server/devices/rgx_bridge_init.o \
	services/server/devices/rgxbreakpoint.o \
	services/server/devices/rgxbvnc.o \
	services/server/devices/rgxccb.o \
	services/server/devices/rgxcompute.o \
	services/server/devices/rgxdebug_common.o \
	services/server/devices/rgxfwcmnctx.o \
	services/server/devices/rgxfwdbg.o \
	services/server/devices/rgxfwimageutils.o \
	services/server/devices/rgxfwriscv.o \
	services/server/devices/rgxfwtrace_strings.o \
	services/server/devices/rgxhwperf_common.o \
	services/server/devices/rgxkicksync.o \
	services/server/devices/rgxlayer_impl_common.o \
	services/server/devices/rgxmem.o \
	services/server/devices/rgxmmuinit.o \
	services/server/devices/rgxpower.o \
	services/server/devices/rgxregconfig.o \
	services/server/devices/rgxshader.o \
	services/server/devices/rgxsyncutils.o \
	services/server/devices/rgxtdmtransfer.o \
	services/server/devices/rgxtimecorr.o \
	services/server/devices/rgxtimerquery.o \
	services/server/devices/rgxutils.o \
	services/server/devices/$(PVR_ARCH)/rgxdebug.o \
	services/server/devices/$(PVR_ARCH)/rgxfwutils.o \
	services/server/devices/$(PVR_ARCH)/rgxhwperf.o \
	services/server/devices/$(PVR_ARCH)/rgxinit.o \
	services/server/devices/$(PVR_ARCH)/rgxlayer_impl.o \
	services/server/devices/$(PVR_ARCH)/rgxmipsmmuinit.o \
	services/server/devices/$(PVR_ARCH)/rgxmulticore.o \
	services/server/devices/$(PVR_ARCH)/rgxsrvinit.o \
	services/server/devices/$(PVR_ARCH)/rgxstartstop.o \
	services/server/devices/$(PVR_ARCH)/rgxta3d.o \
	services/server/devices/$(PVR_ARCH)/rgxtransfer.o \
	services/shared/devices/$(PVR_ARCH)/rgx_hwperf_table.o

# Common services
pvrsrvkm-y += \
	services/server/common/cache_km.o \
	services/server/common/connection_server.o \
	services/server/common/debug_common.o \
	services/server/common/devicemem_heapcfg.o \
	services/server/common/devicemem_history_server.o \
	services/server/common/devicemem_server.o \
	services/server/common/di_impl_brg.o \
	services/server/common/di_server.o \
	services/server/common/handle.o \
	services/server/common/info_page_km.o \
	services/server/common/lists.o \
	services/server/common/mmu_common.o \
	services/server/common/physheap.o \
	services/server/common/physmem.o \
	services/server/common/physmem_extmem.o \
	services/server/common/physmem_hostmem.o \
	services/server/common/physmem_lma.o \
	services/server/common/physmem_osmem.o \
	services/server/common/physmem_ramem.o \
	services/server/common/pmr.o \
	services/server/common/power.o \
	services/server/common/process_stats.o \
	services/server/common/pvr_notifier.o \
	services/server/common/pvrsrv.o \
	services/server/common/pvrsrv_bridge_init.o \
	services/server/common/pvrsrv_pool.o \
	services/server/common/srvcore.o \
	services/server/common/sync_checkpoint.o \
	services/server/common/sync_server.o \
	services/server/common/tlintern.o \
	services/server/common/tlserver.o \
	services/server/common/tlstream.o \
	services/server/common/vmm_pvz_client.o \
	services/server/common/vmm_pvz_server.o \
	services/server/common/vz_vmm_pvz.o \
	services/server/common/vz_vmm_vm.o \
	services/shared/common/devicemem.o \
	services/shared/common/devicemem_utils.o \
	services/shared/common/hash.o \
	services/shared/common/hash_functions.o \
	services/shared/common/mem_utils.o \
	services/shared/common/pvrsrv_error.o \
	services/shared/common/ra.o \
	services/shared/common/sync.o \
	services/shared/common/tlclient.o \
	services/shared/common/uniq_key_splay_tree.o

# Linux environment
pvrsrvkm-y += \
	services/server/env/linux/allocmem.o \
	services/server/env/linux/dkf_server.o \
	services/server/env/linux/event.o \
	services/server/env/linux/fwload.o \
	services/server/env/linux/handle_idr.o \
	services/server/env/linux/km_apphint.o \
	services/server/env/linux/module_common.o \
	services/server/env/linux/osconnection_server.o \
	services/server/env/linux/osfunc.o \
	services/server/env/linux/osmmap_stub.o \
	services/server/env/linux/physmem_dmabuf.o \
	services/server/env/linux/physmem_extmem_linux.o \
	services/server/env/linux/physmem_osmem_linux.o \
	services/server/env/linux/physmem_test.o \
	services/server/env/linux/pmr_env.o \
	services/server/env/linux/pmr_os.o \
	services/server/env/linux/pvr_bridge_k.o \
	services/server/env/linux/pvr_counting_timeline.o \
	services/server/env/linux/pvr_debug.o \
	services/server/env/linux/pvr_drm.o \
	services/server/env/linux/pvr_dvfs_common.o \
	services/server/env/linux/pvr_dvfs_device.o \
	services/server/env/linux/pvr_export_fence.o \
	services/server/env/linux/pvr_fence.o \
	services/server/env/linux/pvr_fence_str.o \
	services/server/env/linux/pvr_gpufreq.o \
	services/server/env/linux/pvr_platform_drv.o \
	services/server/env/linux/pvr_procfs.o \
	services/server/env/linux/pvr_sw_fence.o \
	services/server/env/linux/pvr_sync_file.o \
	services/server/env/linux/pvr_sync_ioctl_common.o \
	services/server/env/linux/pvr_sync_ioctl_dev.o

pvrsrvkm-$(CONFIG_ARM64) += services/server/env/linux/osfunc_arm64.o
pvrsrvkm-$(CONFIG_EVENT_TRACING) += \
	services/server/env/linux/pvr_gputrace.o \
	services/server/env/linux/trace_events.o

# System layer
pvrsrvkm-y += \
	services/system/common/env/linux/interrupt_support.o \
	services/system/common/sysconfig_cmn.o \
	services/system/common/uma_heap_fns.o \
	services/system/$(PVR_ARCH)/common/env/linux/dma_support.o \
	services/system/$(PVR_ARCH)/common/vmm_type_stub.o \
	services/system/$(PVR_ARCH)/$(PVR_SYSTEM)/sysconfig.o

pvrsrvkm-$(CONFIG_PCI) += services/system/common/env/linux/pci_support.o

ccflags-y += \
	-I$(RGX_TOP)/hwdefs/$(PVR_ARCH) \
	-I$(RGX_TOP)/hwdefs/$(PVR_ARCH)/km \
	-I$(RGX_TOP)/hwdefs/$(PVR_ARCH)/km/configs \
	-I$(RGX_TOP)/hwdefs/$(PVR_ARCH)/km/cores \
	-I$(RGX_TOP)/include \
	-I$(RGX_TOP)/include/$(PVR_ARCH) \
	-I$(RGX_TOP)/include/drm \
	-I$(RGX_TOP)/include/public \
	-I$(RGX_TOP)/kernel/drivers/staging/imgtec \
	-I$(RGX_TOP)/generated/$(PVR_ARCH)/cache_bridge \
	-I$(RGX_TOP)/generated/$(PVR_ARCH)/cmm_bridge \
	-I$(RGX_TOP)/generated/$(PVR_ARCH)/devicememhistory_bridge \
	-I$(RGX_TOP)/generated/$(PVR_ARCH)/di_bridge \
	-I$(RGX_TOP)/generated/$(PVR_ARCH)/dmabuf_bridge \
	-I$(RGX_TOP)/generated/$(PVR_ARCH)/mm_bridge \
	-I$(RGX_TOP)/generated/$(PVR_ARCH)/mmextmem_bridge \
	-I$(RGX_TOP)/generated/$(PVR_ARCH)/pvrtl_bridge \
	-I$(RGX_TOP)/generated/$(PVR_ARCH)/rgxbreakpoint_bridge \
	-I$(RGX_TOP)/generated/$(PVR_ARCH)/rgxcmp_bridge \
	-I$(RGX_TOP)/generated/$(PVR_ARCH)/rgxfwdbg_bridge \
	-I$(RGX_TOP)/generated/$(PVR_ARCH)/rgxhwperf_bridge \
	-I$(RGX_TOP)/generated/$(PVR_ARCH)/rgxkicksync_bridge \
	-I$(RGX_TOP)/generated/$(PVR_ARCH)/rgxregconfig_bridge \
	-I$(RGX_TOP)/generated/$(PVR_ARCH)/rgxta3d_bridge \
	-I$(RGX_TOP)/generated/$(PVR_ARCH)/rgxtimerquery_bridge \
	-I$(RGX_TOP)/generated/$(PVR_ARCH)/rgxtq2_bridge \
	-I$(RGX_TOP)/generated/$(PVR_ARCH)/rgxtq_bridge \
	-I$(RGX_TOP)/generated/$(PVR_ARCH)/srvcore_bridge \
	-I$(RGX_TOP)/generated/$(PVR_ARCH)/sync_bridge \
	-I$(RGX_TOP)/generated/$(PVR_ARCH)/synctracking_bridge \
	-I$(RGX_TOP)/services/include \
	-I$(RGX_TOP)/services/include/$(PVR_ARCH) \
	-I$(RGX_TOP)/services/include/env/linux \
	-I$(RGX_TOP)/services/server/common \
	-I$(RGX_TOP)/services/server/devices \
	-I$(RGX_TOP)/services/server/devices/$(PVR_ARCH) \
	-I$(RGX_TOP)/services/server/env/linux \
	-I$(RGX_TOP)/services/server/env/linux/$(PVR_ARCH) \
	-I$(RGX_TOP)/services/server/include \
	-I$(RGX_TOP)/services/server/include/$(PVR_ARCH) \
	-I$(RGX_TOP)/services/shared/common \
	-I$(RGX_TOP)/services/shared/devices/$(PVR_ARCH) \
	-I$(RGX_TOP)/services/shared/include \
	-I$(RGX_TOP)/services/system/include \
	-I$(RGX_TOP)/services/system/$(PVR_ARCH)/include \
	-I$(RGX_TOP)/services/system/$(PVR_ARCH)/$(PVR_SYSTEM)

# Ignore address-of-packed-member warning for all bridge files, as the DDK does
$(foreach _o,$(addprefix CFLAGS_,$(filter generated/%.o,$(pvrsrvkm-y))),$(eval $(_o) += -Wno-address-of-packed-member))

# The ftrace headers trip -Wmissing-prototypes, as in the DDK
CFLAGS_services/server/env/linux/trace_events.o := -Wno-missing-prototypes

# Build mem_utils in freestanding mode, so the compiler does not call out to
# C library functions
CFLAGS_services/shared/common/mem_utils.o := -ffreestanding
