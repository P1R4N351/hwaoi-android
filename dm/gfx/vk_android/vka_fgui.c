// SPDX-License-Identifier: MIT
// Frame generation without HUD ghosting. LSFG interpolates whatever it is given, and the window texture holds the HUD: its text and bars were blended between two
// frames and doubled wherever the scene behind them moved. KTGL draws a frame's 3D scene into its own target, composes it onto the window texture with one opaque
// full-screen draw (the HUD pass classifier's 'F', vka_minimap.h), and only then draws the HUD (a 50-minute Thor trace: 2,197 of 3,058 frames had exactly one, and
// 96 % of the draws after it carried a KTGL widget tag; frames without one are menus and loading screens). So at the first draw after that composition (or at the
// pass's end when none follows) the window texture is copied here: the pre-HUD snapshot. The present's frame generation (vka_framegen.c) gives LSFG the snapshot
// in place of the window texture, then puts the real frame's own pixels back wherever they differ from its snapshot (fgui/fg_hud_compose.comp), so the HUD in a
// generated frame is the real frame's, never an interpolation. A frame without a snapshot is generated from its window texture as before.
// DM_LSFG_PREUI=0 (live) turns it off; the threshold of a "different" pixel is DM_LSFG_PREUI_THR in 1/255 steps (default 1: any change of the stored bytes)
#if defined(__ANDROID__)
#include "vka.h"
#include "vka_fgui.h"
#include "vka_fgui_spv.h"
#include "vka_fgui_slots.h"
#include <pthread.h>
#include <string.h>

enum { NSNAP = 4 };
typedef struct { VkImage img; VkDeviceMemory mem; VkFormat fmt; uint32_t w, h; VkImage src; uint64_t after; int valid; } snap_t;
static struct {
    pthread_mutex_t mu;
    snap_t s[NSNAP];
    uint32_t shown_w, shown_h;   // the window image the present last generated from (vka_fgui_shown): snapshots of another size are skipped
    int cstate; VkDescriptorSetLayout dsl; VkPipelineLayout lay; VkPipeline pipe;   // the compose pass: 0 not made, 1 ready, -1 unavailable
    uint64_t snaps, takes, misses, skipped, remade;
} G = {.mu = PTHREAD_MUTEX_INITIALIZER};

int vka_fgui_wanted(void) {
    return vka_fg_wanted() && VKA_ENV("DM_LSFG_PREUI", 1) != 0 && G.cstate >= 0;
}

static void snap_free(snap_t *s) {
    if (s->img) vk.vkDestroyImage(V.dev, s->img, NULL);
    if (s->mem) vk.vkFreeMemory(V.dev, s->mem, NULL);
    memset(s, 0, sizeof *s);
}

static int snap_make(VkCommandBuffer cb, snap_t *s, VkFormat fmt, uint32_t w, uint32_t h) {
    if (s->img && s->fmt == fmt && s->w == w && s->h == h) return 1;
    if (s->img) { vka_queue_idle(); snap_free(s); G.remade++; }   // a new size or format (rare): nothing may still read the old one
    VkImageCreateInfo ci = {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D, .format = fmt, .extent = {w, h, 1}, .mipLevels = 1, .arrayLayers = 1,
        .samples = VK_SAMPLE_COUNT_1_BIT, .tiling = VK_IMAGE_TILING_OPTIMAL, .usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT};
    VkResult r = vk.vkCreateImage(V.dev, &ci, NULL, &s->img);
    VkMemoryRequirements mr = {0}; if (!r) vk.vkGetImageMemoryRequirements(V.dev, s->img, &mr);
    VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = mr.size, .memoryTypeIndex = vka_mem_type(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, 0)};
    if (!r && ai.memoryTypeIndex == UINT32_MAX) r = VK_ERROR_OUT_OF_DEVICE_MEMORY;
    if (!r) r = vk.vkAllocateMemory(V.dev, &ai, NULL, &s->mem);
    if (!r) r = vk.vkBindImageMemory(V.dev, s->img, s->mem, 0);
    if (r) { VRED("frame generation: pre-HUD snapshot %ux%u (VkFormat %d): %d", w, h, fmt, r); snap_free(s); return 0; }
    s->fmt = fmt; s->w = w; s->h = h;
    VkImageMemoryBarrier b = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, .srcAccessMask = 0, .dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT, .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
        .newLayout = VK_IMAGE_LAYOUT_GENERAL, .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .image = s->img,
        .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
    vk.vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &b);
    VLOG("frame generation: pre-HUD snapshot %ux%u (VkFormat %d) made", w, h, fmt);
    return 1;
}

// Outside a render pass, in the frame's own command buffer: the copy runs where the HUD would start, and the frame's timeline value covers it
void vka_fgui_snap(VkCommandBuffer cb, const vka_img *src, uint32_t w, uint32_t h) {
    if (!cb || !src || !src->img || src->levels != 1 || src->layers != 1 || src->samples != 1 || src->aspect != VK_IMAGE_ASPECT_COLOR_BIT || w > src->w || h > src->h) return;
    pthread_mutex_lock(&G.mu);
    if (!fgui_size_wanted(G.shown_w, G.shown_h, w, h)) { G.skipped++; pthread_mutex_unlock(&G.mu); return; }   // not the size of the image shown
    uint64_t after = vka_fence_queued();
    fgui_slot_meta m[NSNAP];   // a slot made in this size and format is reused; the frame's earlier snapshot of the same image is replaced (fgui_pick_slot)
    for (int i = 0; i < NSNAP; i++)
        m[i] = (fgui_slot_meta){G.s[i].img != VK_NULL_HANDLE, G.s[i].valid, (uint32_t)G.s[i].fmt, G.s[i].w, G.s[i].h, (uint64_t)(uintptr_t)G.s[i].src, G.s[i].after};
    snap_t *s = &G.s[fgui_pick_slot(m, NSNAP, (uint32_t)src->f.vk, w, h, (uint64_t)(uintptr_t)src->img, after)];
    s->valid = 0;
    if (snap_make(cb, s, src->f.vk, w, h)) {
        vka_barrier(cb);
        VkImageCopy c = {{VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, {0, 0, 0}, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, {0, 0, 0}, {w, h, 1}};
        vk.vkCmdCopyImage(cb, src->img, VK_IMAGE_LAYOUT_GENERAL, s->img, VK_IMAGE_LAYOUT_GENERAL, 1, &c);
        vka_barrier(cb);
        s->src = src->img; s->after = after; s->valid = 1; G.snaps++;
    }
    pthread_mutex_unlock(&G.mu);
}

// The size of the picture the present generates from: the window texture's crop from its corner, which the HUD pass composes at that size (the image itself can be
// larger: AoI's 1920x1080 picture sits in a 3840x2160 window image). Later snapshots are only of passes this size
void vka_fgui_shown(uint32_t w, uint32_t h) {
    pthread_mutex_lock(&G.mu);
    if (G.shown_w != w || G.shown_h != h) { G.shown_w = w; G.shown_h = h; VLOG("frame generation: pre-HUD snapshots of %ux%u passes only (the window image)", w, h); }
    pthread_mutex_unlock(&G.mu);
}

// The snapshot of window image img in the frame whose timeline value is fence: recorded after value `after` was handed to the queue and before fence, the latest such
int vka_fgui_take(VkImage img, uint64_t fence, VkImage *snap, uint32_t *w, uint32_t *h) {
    int hit = -1;
    pthread_mutex_lock(&G.mu);
    for (int i = 0; i < NSNAP; i++) {
        const snap_t *s = &G.s[i];
        if (!s->valid || s->src != img || (fence && s->after >= fence)) continue;
        if (hit < 0 || s->after > G.s[hit].after) hit = i;
    }
    if (hit >= 0) { *snap = G.s[hit].img; *w = G.s[hit].w; *h = G.s[hit].h; G.s[hit].valid = 0; G.takes++; } else G.misses++;
    uint64_t t = G.takes, m = G.misses, n = G.snaps, k = G.skipped, r = G.remade;
    pthread_mutex_unlock(&G.mu);
    if ((t + m) % 600 == 1) VLOG("frame generation: pre-HUD snapshots %llu made, %llu used, %llu frames without one; %llu passes of another size skipped, %llu slots made again",
                                 (unsigned long long)n, (unsigned long long)t, (unsigned long long)m, (unsigned long long)k, (unsigned long long)r);
    return hit >= 0;
}

static int compose_ready(void) {
    if (G.cstate) return G.cstate > 0;
    G.cstate = -1;
    if (!V.push_desc) { VRED("frame generation: no push descriptors: the HUD is interpolated with the picture"); return 0; }
    VkDescriptorSetLayoutBinding b[3];
    for (uint32_t i = 0; i < 3; i++) b[i] = (VkDescriptorSetLayoutBinding){i, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL};
    VkDescriptorSetLayoutCreateInfo dl = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR, .bindingCount = 3, .pBindings = b};
    VkPushConstantRange pc = {VK_SHADER_STAGE_COMPUTE_BIT, 0, 16};
    VkResult r = vk.vkCreateDescriptorSetLayout(V.dev, &dl, NULL, &G.dsl);
    VkPipelineLayoutCreateInfo li = {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1, .pSetLayouts = &G.dsl, .pushConstantRangeCount = 1, .pPushConstantRanges = &pc};
    if (!r) r = vk.vkCreatePipelineLayout(V.dev, &li, NULL, &G.lay);
    VkShaderModuleCreateInfo mi = {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = sizeof vka_fgui_compose_spv, .pCode = vka_fgui_compose_spv}; VkShaderModule m = VK_NULL_HANDLE;
    if (!r) r = vk.vkCreateShaderModule(V.dev, &mi, NULL, &m);
    VkComputePipelineCreateInfo ci = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO, .stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_COMPUTE_BIT, .module = m, .pName = "main"}, .layout = G.lay};
    if (!r) r = vk.vkCreateComputePipelines(V.dev, VK_NULL_HANDLE, 1, &ci, NULL, &G.pipe);
    if (m) vk.vkDestroyShaderModule(V.dev, m, NULL);
    if (r) { VRED("frame generation: HUD compose pipeline %d: the HUD is interpolated with the picture", r); return 0; }
    G.cstate = 1;
    VLOG("frame generation: HUD kept out of the interpolation (pre-HUD snapshots, DM_LSFG_PREUI)");
    return 1;
}

// gen (a generated frame) takes fin's pixels wherever fin differs from pre; all three RGBA8 storage views in GENERAL, w x h
int vka_fgui_compose(VkCommandBuffer cb, VkImageView gen, VkImageView fin, VkImageView pre, uint32_t w, uint32_t h) {
    if (!compose_ready()) return 0;
    VkDescriptorImageInfo ii[3] = {{VK_NULL_HANDLE, gen, VK_IMAGE_LAYOUT_GENERAL}, {VK_NULL_HANDLE, fin, VK_IMAGE_LAYOUT_GENERAL}, {VK_NULL_HANDLE, pre, VK_IMAGE_LAYOUT_GENERAL}};
    VkWriteDescriptorSet wr[3];
    for (uint32_t i = 0; i < 3; i++) wr[i] = (VkWriteDescriptorSet){VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstBinding = i, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .pImageInfo = &ii[i]};
    struct { int32_t w, h; float thr, pad; } pc = {(int32_t)w, (int32_t)h, (VKA_ENV("DM_LSFG_PREUI_THR", 1) - 0.5f) / 255.0f, 0};
    vk.vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, G.pipe);
    vk.vkCmdPushDescriptorSetKHR(cb, VK_PIPELINE_BIND_POINT_COMPUTE, G.lay, 0, 3, wr);
    vk.vkCmdPushConstants(cb, G.lay, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof pc, &pc);
    vk.vkCmdDispatch(cb, (w + 7) / 8, (h + 7) / 8, 1);
    return 1;
}
#endif
