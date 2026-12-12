// SPDX-License-Identifier: GPL-2.0-only OR MIT
/*
 * Value strings of fences, for the debug dumps and the trace events.
 */

#include <linux/dma-fence.h>
#include <linux/kernel.h>
#include <linux/version.h>

#include "pvr_fence_str.h"

static const struct pvr_fence_str_ops *
pvr_dma_fence_str_ops(struct dma_fence *fence)
{
	const struct pvr_fence_str_ops *ops;

	ops = pvr_fence_get_str_ops(fence);
	if (!ops)
		ops = pvr_sw_fence_get_str_ops(fence);
	if (!ops)
		ops = pvr_exp_fence_get_str_ops(fence);

	return ops;
}

void pvr_dma_fence_value_str(struct dma_fence *fence, char *str, int size)
{
	const struct pvr_fence_str_ops *ops = pvr_dma_fence_str_ops(fence);

	if (ops) {
		ops->fence_value_str(fence, str, size);
		return;
	}

#if (LINUX_VERSION_CODE < KERNEL_VERSION(6, 16, 0))
	if (fence->ops->fence_value_str) {
		fence->ops->fence_value_str(fence, str, size);
		return;
	}
#endif

	snprintf(str, size, "%llu", (u64) fence->seqno);
}

bool pvr_dma_fence_timeline_value_str(struct dma_fence *fence, char *str,
				      int size)
{
	const struct pvr_fence_str_ops *ops = pvr_dma_fence_str_ops(fence);

	if (ops) {
		ops->timeline_value_str(fence, str, size);
		return true;
	}

#if (LINUX_VERSION_CODE < KERNEL_VERSION(6, 16, 0))
	if (fence->ops->timeline_value_str) {
		fence->ops->timeline_value_str(fence, str, size);
		return true;
	}
#endif

	return false;
}
