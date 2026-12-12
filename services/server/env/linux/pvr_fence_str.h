/* SPDX-License-Identifier: GPL-2.0-only OR MIT */
/*
 * Value strings of fences, for the debug dumps and the trace events.
 *
 * Until 6.16, struct dma_fence_ops carried a fence's value strings. The
 * DDK's own fences keep theirs here, so they read the same on any kernel.
 */

#ifndef PVR_FENCE_STR_H
#define PVR_FENCE_STR_H

#include <linux/types.h>

struct dma_fence;

struct pvr_fence_str_ops {
	void (*fence_value_str)(struct dma_fence *fence, char *str, int size);
	void (*timeline_value_str)(struct dma_fence *fence, char *str,
				   int size);
};

/* The value string ops of a DDK fence, or NULL if the fence is not one */
const struct pvr_fence_str_ops *pvr_fence_get_str_ops(struct dma_fence *fence);
const struct pvr_fence_str_ops *
pvr_sw_fence_get_str_ops(struct dma_fence *fence);
const struct pvr_fence_str_ops *
pvr_exp_fence_get_str_ops(struct dma_fence *fence);

/*
 * The value of any fence: a DDK fence describes itself, a foreign fence its
 * driver's way where the kernel still has one, or else by its seqno.
 */
void pvr_dma_fence_value_str(struct dma_fence *fence, char *str, int size);

/*
 * The value of the timeline of any fence. Returns false, leaving @str as it
 * was, if the fence's driver gives no way to read it.
 */
bool pvr_dma_fence_timeline_value_str(struct dma_fence *fence, char *str,
				      int size);

#endif /* PVR_FENCE_STR_H */
