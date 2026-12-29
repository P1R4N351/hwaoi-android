// SPDX-License-Identifier: MIT
// Frame generation without HUD ghosting: pre-HUD snapshots and the compose pass (vka_fgui.c)
#pragma once
#include "vka.h"
int vka_fg_wanted(void);   // vka_framegen.c: frame generation is on (in a build with it)
int vka_fgui_wanted(void);   // snapshots are wanted: frame generation on, DM_LSFG_PREUI not 0, the compose pass not refused
void vka_fgui_snap(VkCommandBuffer cb, const vka_img *src, uint32_t w, uint32_t h);   // outside a render pass: src's top-left w x h, as it is now, for this frame
void vka_fgui_shown(uint32_t w, uint32_t h);   // the size of the picture frame generation reads (its crop, not the window image): snapshots of other sizes are skipped
int vka_fgui_take(VkImage img, uint64_t fence, VkImage *snap, uint32_t *w, uint32_t *h);   // the snapshot of window image img for the frame of timeline value fence
int vka_fgui_compose(VkCommandBuffer cb, VkImageView gen, VkImageView fin, VkImageView pre, uint32_t w, uint32_t h);   // gen := fin where fin != pre
