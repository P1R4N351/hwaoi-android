// SPDX-License-Identifier: MIT
#pragma once
// Native Vulkan HUD minimap, left-HUD & objective per-draw attachment redirection (2-slot staging rings)
// + one-shot UI texture harvest. Redirects HUD draws at recording time onto an offscreen color attachment
// sharing the pass depth/stencil views; never masks, clears, or overwrites Display 0.

#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

enum {
    VKA_MM_MIN_SIDE = 96u,
    VKA_MM_MAX_SIDE = 768u,
    VKA_MM_SAVE_MAX_W = 2560u,
    VKA_MM_SAVE_MAX_H = 1440u,
    VKA_CURRENCY_MAX_W = 640u, VKA_CURRENCY_MAX_H = 128u,
    VKA_PICKUP_MAX_W = 1024u, VKA_PICKUP_MAX_H = 384u,
    /* Flight HUD groups and battle dialogue, each read back on its own: weapons, gear levels, key guide, talk, balloons. */
    VKA_FLY_STREAMS = 5,
    VKA_OBJ_MAX_W = 1024u,
    VKA_OBJ_MAX_H = 288u,
    VKA_LHUD_MAX_W = 1024u,
    VKA_LHUD_MAX_H = 1440u,
    VKA_UI_TEX_SIDE = 512u,
    VKA_MM_SLOTS = 2,
    VKA_MM_MASK_RECTS = 96, VKA_MM_MASK_PAD = 2, VKA_MM_MASK_MAX_W = 2048,
    /* Left HUD source families, each packed as one band of the left-HUD atlas: status (hearts, gauge, batteries,
     * carried item, items), allies, combo, button guide, KO and level counter. */
    VKA_LHUD_FAMILIES = 5, VKA_LHUD_FAM_KO = 4, VKA_LHUD_ATLAS_GAP = 8,
    VKA_MM_MAX_CAND = 8,
    VKA_MM_TTL = 2u
};
#define VKA_MM_BUF_BYTES ((VkDeviceSize)(VKA_MM_MAX_SIDE * VKA_MM_MAX_SIDE * 4u))
#define VKA_OBJ_BUF_BYTES ((VkDeviceSize)(VKA_OBJ_MAX_W * VKA_OBJ_MAX_H * 4u))
#define VKA_LHUD_BUF_BYTES ((VkDeviceSize)(VKA_LHUD_MAX_W * VKA_LHUD_MAX_H * 4u))
#define VKA_UI_BUF_BYTES ((VkDeviceSize)(VKA_UI_TEX_SIDE * VKA_UI_TEX_SIDE * 4u))

uint64_t vka_frame(void);
uint64_t vka_done(void);
uint64_t vka_fence_queued(void);
int vka_origin_ll(void);
int vka_cpu_read(uint64_t addr, void *out, size_t n);
int dm_ktgl_tag_get(uint64_t ubo, uint64_t *chunk, uint32_t *off, uint32_t *len);
// vka_fgui.c, the pre-HUD snapshot of frame generation (declared here rather than through vka_fgui.h: the companion's C regression compiles this header with stub types)
int vka_fgui_wanted(void);
void vka_fgui_snap(VkCommandBuffer cb, const vka_img *src, uint32_t w, uint32_t h);

typedef struct { VkBuffer buf; VkDeviceMemory mem; uint8_t *ptr; } vka_mm_slot;
typedef struct { uint32_t w, h; VkFormat fmt; uint64_t serial; } vka_mm_cand;
typedef struct { int32_t x, y; uint32_t w, h; } vka_mm_rect;
typedef struct {
    VkImage img; uint32_t w, h; VkFormat fmt; uint64_t serial; int score;
} vka_ui_cand;

typedef struct {
    vka_mm_slot slot[VKA_MM_SLOTS];
    VkDeviceSize slot_bytes;
    int ring_ready, ring_failed;
    _Atomic int pending_valid;
    int write_slot, pending_slot, ready_slot, wrote_in_frame;
    uint32_t pending_frame, write_w, write_h, pending_w, pending_h, ready_w, ready_h, seq;
    VkFormat write_fmt, pending_fmt, ready_fmt;
    uint64_t pending_fence;
    /* Per-source mask: the rects of this stream's own draws in the frame (framebuffer pixels). Readback keeps only
     * pixels inside them, so a crop never carries another stream's draws that share the HUD image there. */
    int mask_on, mask_n;
    int16_t mask_r[VKA_MM_MASK_RECTS][4];
    uint8_t mask_tag[VKA_MM_MASK_RECTS];   /* left-HUD atlas: family + 1; 0 elsewhere */
    int slot_mask_n[VKA_MM_SLOTS];
    int16_t slot_mask_r[VKA_MM_SLOTS][VKA_MM_MASK_RECTS][4];
    uint8_t slot_mask_tag[VKA_MM_SLOTS][VKA_MM_MASK_RECTS];
    int32_t slot_crop_x[VKA_MM_SLOTS], slot_crop_y[VKA_MM_SLOTS];
} vka_mm_stream;

static struct {
    pthread_mutex_t mu;
    vka_mm_stream mm, obj, lhud, alert, pickup, currency;
    vka_mm_rect hit_alert, hit_pickup, hit_currency;
    vka_mm_stream fly[VKA_FLY_STREAMS];
    vka_mm_rect hit_fly[VKA_FLY_STREAMS];
    int saw_fly[VKA_FLY_STREAMS], air_seen, air_prev;
    float lfam[VKA_LHUD_FAMILIES][4];        /* this frame's union of each left-HUD family's draws */
    int lfam_on[VKA_LHUD_FAMILIES];
    int32_t lhud_tab[VKA_MM_SLOTS][VKA_LHUD_FAMILIES][6];   /* per staged slot: family, sx, sy, w, h, atlas y */
    int lhud_tab_n[VKA_MM_SLOTS];
    uint32_t lhud_tab_h[VKA_MM_SLOTS];
    _Atomic unsigned fly_ttl[VKA_FLY_STREAMS], fly_epoch[VKA_FLY_STREAMS];
    unsigned fly_slot_epoch[VKA_FLY_STREAMS][VKA_MM_SLOTS];
    int saw_pickup;
    int saw_currency;
    _Atomic unsigned pickup_ttl, pickup_epoch;
    _Atomic unsigned currency_ttl, currency_epoch;
    unsigned pickup_slot_epoch[VKA_MM_SLOTS];
    unsigned currency_slot_epoch[VKA_MM_SLOTS];
    int alert_top[VKA_MM_SLOTS], saw_alert;
    _Atomic unsigned alert_ttl, alert_epoch;
    unsigned alert_slot_epoch[VKA_MM_SLOTS];
    vka_mm_slot ui_slot;
    VkImage ui_img;
    VkDeviceMemory ui_mem;
    int ui_ready, ui_failed, ui_wrote_frame, ui_pending, ui_has_ready;
    uint32_t ui_pending_frame, ui_seq;
    uint64_t ui_pending_fence, ui_seen[8];
    int ui_seen_n, ui_seen_pos;
    _Atomic int ui_want;
    vka_ui_cand ui_cand;
    VkImage hud_img, hud_cleared_im, hud_state_im, pass_im, saved_hit_img;
    VkImageView hud_view, main_cview, depth_view, stencil_view;
    VkDeviceMemory hud_mem;
    VkFormat hud_fmt;
    VkImageLayout main_clayout, depth_layout, stencil_layout;
    VkRect2D pass_area;
    uint32_t hud_w, hud_h, pass_w, pass_h;
    int hud_ready, hud_failed, has_depth, has_stencil_att, cur_hud, pass_hud_cleared;
    vka_mm_cand cand[VKA_MM_MAX_CAND];
    _Atomic int cand_count, want_active;
    _Atomic int stream_mode[3];   // per module (0 minimap, 1 objective, 2 left HUD): 0 second screen, 1 first screen, 2 neither
    _Atomic uint32_t cand_idx;
    uint32_t frame_counter, mm_ttl, obj_ttl, lhud_ttl;
    int saw_mm_frame, saw_obj_frame, saw_lhud_frame;
    int in_hud_pass, pass_opaque_fs, pass_modal, pass_dialog;
    int escort_anchor_valid;
    float escort_anchor_y;
    int pass_mm_hit, pass_obj_hit, obj_bounds_init, pass_obj_icon, pass_obj_pill, pass_obj_text, cand_obj_text;
    int pass_lhud_any, pass_lhud_top, prev_lhud_top, nfp, fr_modal, pass_modal_late, mm_open, nwm_cur, nwm_prev;
    int fr_menu_band, prev_fr_menu_band, fr_wid_seen, prev_fr_wid_seen;
    float fp[8][4], wm_cur[4][4], wm_prev[4][4];
    uint64_t cur_tex, ring_tex;   // the texture the draw being classified samples first; the objective ring's, once learned
    float last_q[4]; int last_small;   // the previous draw of this pass, when it was a dot of a few pixels
    uint64_t hud_cleared_frame, hud_state_frame, frame_got_mm, frame_got_obj, frame_got_lhud;
    vka_mm_rect hit_mm, hit_obj, prev_hit_obj;
    uint32_t learn_mm_w, learn_mm_h;
    int32_t learn_mm_cx, learn_mm_cy, learn_mm_half;
    float obj_umin_x, obj_umin_y, obj_umax_x, obj_umax_y;
    float obj_icon_cx, obj_icon_core_w, obj_icon_cy, obj_pill_mn_x, obj_pill_cy;
    float cand_text_mn_x, cand_text_cy, learn_obj_icon_x, learn_obj_text_x, learn_obj_cy;
    uint32_t cur_pane_id;
    uint8_t stale_wid, cur_wid, cur_wid_bg, wid_dest[15];
    int pass_mm_on, fgui_pending, fgui_rebegun;   // the companion wants this pass (else only the pre-HUD snapshot, vka_fgui.c); a composition waits for its snapshot
    vka_img *pass_vim;
    int wid_init, skip_cur_draw, pass_lhud_tagged, pass_obj_tagged, pass_mm_tagged, pass_mm_square, mm_tbox_init;
    float mm_tbox[4];
} g_vka_mm = {
    .mu = PTHREAD_MUTEX_INITIALIZER,
    .pickup = { .slot_bytes = VKA_PICKUP_MAX_W * VKA_PICKUP_MAX_H * 4u, .pending_slot = -1, .ready_slot = -1, .mask_on = 1 },
    .currency = { .slot_bytes = VKA_CURRENCY_MAX_W * VKA_CURRENCY_MAX_H * 4u, .pending_slot = -1, .ready_slot = -1, .mask_on = 1 },
    .alert = { .slot_bytes = 640u * 256u * 4u, .pending_slot = -1, .ready_slot = -1, .mask_on = 1 },
    .mm = { .slot_bytes = VKA_MM_BUF_BYTES, .pending_slot = -1, .ready_slot = -1 },
    .obj = { .slot_bytes = VKA_OBJ_BUF_BYTES, .pending_slot = -1, .ready_slot = -1 },
    .lhud = { .slot_bytes = VKA_LHUD_BUF_BYTES, .pending_slot = -1, .ready_slot = -1, .mask_on = 1 },
    .fly = {
        { .slot_bytes = 1600u * 192u * 4u, .pending_slot = -1, .ready_slot = -1, .mask_on = 1 },
        { .slot_bytes = 384u * 256u * 4u, .pending_slot = -1, .ready_slot = -1, .mask_on = 1 },
        { .slot_bytes = 1024u * 128u * 4u, .pending_slot = -1, .ready_slot = -1, .mask_on = 1 },
        { .slot_bytes = 1280u * 320u * 4u, .pending_slot = -1, .ready_slot = -1, .mask_on = 1 },
        { .slot_bytes = 1920u * 384u * 4u, .pending_slot = -1, .ready_slot = -1, .mask_on = 1 },
    },
};

/* Record one routed draw's rect in its stream's per-source mask; past the cap, the last rect grows to cover it. */
static void vka_mm_mask_add(vka_mm_stream *st, const float *mn, const float *mx, uint8_t tag) {
    if (!st->mask_on) return;
    float l = fmaxf(-32768.f, fminf(32767.f, floorf(mn[0]) - VKA_MM_MASK_PAD));
    float t = fmaxf(-32768.f, fminf(32767.f, floorf(mn[1]) - VKA_MM_MASK_PAD));
    float r = fmaxf(-32768.f, fminf(32767.f, ceilf(mx[0]) + VKA_MM_MASK_PAD));
    float b = fmaxf(-32768.f, fminf(32767.f, ceilf(mx[1]) + VKA_MM_MASK_PAD));
    if (!(r > l && b > t)) return;
    int i = st->mask_n < VKA_MM_MASK_RECTS ? st->mask_n++ : VKA_MM_MASK_RECTS - 1;
    int16_t *q = st->mask_r[i];
    if (i == VKA_MM_MASK_RECTS - 1 && st->mask_n == VKA_MM_MASK_RECTS && q[2] > q[0] && st->mask_tag[i] != tag) {
        /* The cap is reached by another family's rect: keep it and drop this one rather than merge across families. */
        return;
    }
    st->mask_tag[i] = tag;
    if (i == VKA_MM_MASK_RECTS - 1 && st->mask_n == VKA_MM_MASK_RECTS && q[2] > q[0]) {
        if (l > q[0]) l = q[0];
        if (t > q[1]) t = q[1];
        if (r < q[2]) r = q[2];
        if (b < q[3]) b = q[3];
    }
    q[0] = (int16_t)l; q[1] = (int16_t)t; q[2] = (int16_t)r; q[3] = (int16_t)b;
}

/* Clear every pixel of an RGBA readback (w x h, crop origin cx,cy, rows flipped when flip) outside the masks. */
static void vka_mm_apply_mask(uint8_t *px, uint32_t w, uint32_t h, int32_t cx, int32_t cy, int flip,
                              const int16_t (*rects)[4], int n) {
    static uint8_t cov[VKA_MM_MASK_MAX_W];
    if (!px || w == 0u || w > VKA_MM_MASK_MAX_W || n < 0 || n > VKA_MM_MASK_RECTS) return;
    for (uint32_t row = 0; row < h; row++) {
        int32_t fy = cy + (int32_t)(flip ? (h - 1u - row) : row);
        memset(cov, 0, w);
        for (int k = 0; k < n; k++) {
            if (fy < rects[k][1] || fy >= rects[k][3]) continue;
            int32_t a = rects[k][0] - cx, z = rects[k][2] - cx;
            if (a < 0) a = 0;
            if (z > (int32_t)w) z = (int32_t)w;
            if (z > a) memset(cov + a, 1, (size_t)(z - a));
        }
        uint8_t *d = px + (size_t)row * w * 4u;
        for (uint32_t x = 0; x < w; x++) if (!cov[x]) memset(d + (size_t)x * 4u, 0, 4u);
    }
}

/* Largest crop per flight stream, matching the slot sizes above. */
static const int k_vka_fly_max[VKA_FLY_STREAMS][2] = {{1600, 192}, {384, 256}, {1024, 128}, {1280, 320}, {1920, 384}};

static struct {
    int on, valid, hb; char cls; uint8_t wid; int32_t cnt; uint32_t stt, sref, blend, mask, seq, mbase; float mn[2], mx[2];
    uint64_t ua, usz;   // the uniform block the draw's sprite matrices were read from: one per layout (widget) instance
    uint8_t b_srgb, b_drgb, b_op, b_sa, b_da, b_opa;
} g_vka_mm_tr;

static int vka_mm_supported_fmt(VkFormat fmt) {
    return fmt == VK_FORMAT_R8G8B8A8_UNORM || fmt == VK_FORMAT_R8G8B8A8_SRGB
        || fmt == VK_FORMAT_B8G8R8A8_UNORM || fmt == VK_FORMAT_B8G8R8A8_SRGB;
}

static int vka_mm_is_color4_fmt(VkFormat f) {
    if (f == VK_FORMAT_R8_UNORM || f == VK_FORMAT_R8_SNORM || f == VK_FORMAT_R16_UNORM
            || f == VK_FORMAT_R16_SFLOAT || f == VK_FORMAT_R32_SFLOAT
            || f == VK_FORMAT_R8G8_UNORM || f == VK_FORMAT_R8G8_SNORM || f == VK_FORMAT_R16G16_UNORM
            || f == VK_FORMAT_R16G16_SFLOAT || f == VK_FORMAT_R32G32_SFLOAT
            || f == VK_FORMAT_BC4_UNORM_BLOCK || f == VK_FORMAT_BC4_SNORM_BLOCK
            || f == VK_FORMAT_BC5_UNORM_BLOCK || f == VK_FORMAT_BC5_SNORM_BLOCK) return 0;
    return f != VK_FORMAT_UNDEFINED;
}

static int vka_mm_find_cand(uint32_t w, uint32_t h, VkFormat fmt, uint64_t serial) {
    int cnt = atomic_load_explicit(&g_vka_mm.cand_count, memory_order_relaxed);
    for (int i = 0; i < cnt && i < VKA_MM_MAX_CAND; i++) {
        vka_mm_cand *c = &g_vka_mm.cand[i];
        if (c->w == w && c->h == h && c->fmt == fmt) { c->serial = serial; return i; }
    }
    if (cnt >= VKA_MM_MAX_CAND) return -1;
    g_vka_mm.cand[cnt] = (vka_mm_cand){w, h, fmt, serial};
    atomic_store_explicit(&g_vka_mm.cand_count, cnt + 1, memory_order_release);
    VLOG("[companion-rt] HUD minimap stream #%d: %ux%u fmt=%d", cnt, w, h, (int)fmt);
    return cnt;
}

static void vka_mm_free_slot(vka_mm_slot *s) {
    if (s->ptr && s->mem) vk.vkUnmapMemory(V.dev, s->mem);
    if (s->buf) vk.vkDestroyBuffer(V.dev, s->buf, NULL);
    if (s->mem) vk.vkFreeMemory(V.dev, s->mem, NULL);
    memset(s, 0, sizeof *s);
}

static int vka_mm_alloc_slot(vka_mm_slot *s, VkDeviceSize sz) {
    VkBufferCreateInfo bi = {
        VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = sz, .usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT
    };
    if (vk.vkCreateBuffer(V.dev, &bi, NULL, &s->buf)) return 0;
    VkMemoryRequirements mr;
    vk.vkGetBufferMemoryRequirements(V.dev, s->buf, &mr);
    uint32_t t = vka_mem_type(mr.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT, 0);
    if (t == UINT32_MAX) {
        t = vka_mem_type(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, 0);
    }
    if (t == UINT32_MAX) { vka_mm_free_slot(s); return 0; }
    VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = mr.size, .memoryTypeIndex = t};
    void *p = NULL;
    if (vk.vkAllocateMemory(V.dev, &ai, NULL, &s->mem)
            || vk.vkBindBufferMemory(V.dev, s->buf, s->mem, 0)
            || vk.vkMapMemory(V.dev, s->mem, 0, VK_WHOLE_SIZE, 0, &p)) {
        vka_mm_free_slot(s);
        return 0;
    }
    s->ptr = (uint8_t *)p;
    return 1;
}

static int vka_mm_ensure_stream_ring(vka_mm_stream *st) {
    if (st->ring_ready) return 1;
    if (st->ring_failed || !V.dev) return 0;
    for (int i = 0; i < VKA_MM_SLOTS; i++) {
        if (!vka_mm_alloc_slot(&st->slot[i], st->slot_bytes)) {
            for (int j = 0; j < i; j++) vka_mm_free_slot(&st->slot[j]);
            st->ring_failed = 1;
            return 0;
        }
    }
    st->ring_ready = 1;
    return 1;
}

static int vka_mm_create_img(
    VkCommandBuffer cb, uint32_t w, uint32_t h, VkFormat fmt, VkImageUsageFlags usage,
    VkImage *im_out, VkDeviceMemory *mem_out) {
    VkImageCreateInfo ci = {
        VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D, .format = fmt,
        .extent = {w, h, 1}, .mipLevels = 1, .arrayLayers = 1,
        .samples = VK_SAMPLE_COUNT_1_BIT, .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = usage, .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED
    };
    if (vk.vkCreateImage(V.dev, &ci, NULL, im_out)) return 0;
    VkMemoryRequirements mr;
    vk.vkGetImageMemoryRequirements(V.dev, *im_out, &mr);
    uint32_t t = vka_mem_type(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, 0);
    if (t == UINT32_MAX) t = vka_mem_type(mr.memoryTypeBits, 0, 0);
    VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = mr.size, .memoryTypeIndex = t};
    if (t == UINT32_MAX || vk.vkAllocateMemory(V.dev, &ai, NULL, mem_out)
            || vk.vkBindImageMemory(V.dev, *im_out, *mem_out, 0)) {
        vk.vkDestroyImage(V.dev, *im_out, NULL);
        if (*mem_out) vk.vkFreeMemory(V.dev, *mem_out, NULL);
        *im_out = VK_NULL_HANDLE; *mem_out = VK_NULL_HANDLE;
        return 0;
    }
    VkImageMemoryBarrier ib = {
        VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, .dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT | VK_ACCESS_TRANSFER_READ_BIT,
        .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED, .newLayout = VK_IMAGE_LAYOUT_GENERAL,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = *im_out, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}
    };
    vk.vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &ib);
    return 1;
}

static void vka_mm_destroy_hud(void) {
    if (g_vka_mm.hud_view) vk.vkDestroyImageView(V.dev, g_vka_mm.hud_view, NULL);
    if (g_vka_mm.hud_img) vk.vkDestroyImage(V.dev, g_vka_mm.hud_img, NULL);
    if (g_vka_mm.hud_mem) vk.vkFreeMemory(V.dev, g_vka_mm.hud_mem, NULL);
    g_vka_mm.hud_view = VK_NULL_HANDLE; g_vka_mm.hud_img = VK_NULL_HANDLE;
    g_vka_mm.hud_mem = VK_NULL_HANDLE; g_vka_mm.hud_ready = 0;
    g_vka_mm.hud_cleared_frame = 0u; g_vka_mm.hud_state_frame = 0u;
    g_vka_mm.hud_cleared_im = VK_NULL_HANDLE; g_vka_mm.hud_state_im = VK_NULL_HANDLE;
    g_vka_mm.prev_hit_obj = (vka_mm_rect){0, 0, 0u, 0u};
}

static int vka_mm_ensure_hud(VkCommandBuffer cb, uint32_t w, uint32_t h, VkFormat fmt) {
    if (w > VKA_MM_SAVE_MAX_W || h > VKA_MM_SAVE_MAX_H) return 0;
    if (g_vka_mm.hud_ready) {
        if (g_vka_mm.hud_fmt == fmt && g_vka_mm.hud_w == w && g_vka_mm.hud_h == h) return 1;
        vk.vkDeviceWaitIdle(V.dev);
        vka_mm_destroy_hud();
    }
    if (g_vka_mm.hud_failed || !V.dev || !cb || !w || !h) return 0;
    if (!vka_mm_create_img(cb, w, h, fmt,
            VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
            &g_vka_mm.hud_img, &g_vka_mm.hud_mem)) {
        g_vka_mm.hud_failed = 1; return 0;
    }
    VkImageViewCreateInfo vi = {
        VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = g_vka_mm.hud_img, .viewType = VK_IMAGE_VIEW_TYPE_2D,
        .format = fmt, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u}
    };
    if (vk.vkCreateImageView(V.dev, &vi, NULL, &g_vka_mm.hud_view)) {
        vka_mm_destroy_hud(); g_vka_mm.hud_failed = 1; return 0;
    }
    g_vka_mm.hud_fmt = fmt; g_vka_mm.hud_w = w; g_vka_mm.hud_h = h;
    g_vka_mm.hud_ready = 1;
    return 1;
}

#include "../../host/ktgl_wid_ids.h"

static uint8_t vka_mm_default_wid_dest(uint8_t wid) {
    if (wid == KTGL_WID_MINIMAP) return KTGL_DEST_MM;
    if (wid == KTGL_WID_OBJECTIVE) return KTGL_DEST_OBJ;
    if (wid == KTGL_WID_SPEECH || wid == KTGL_WID_WORLD_MARKER || wid == KTGL_WID_MENU) return KTGL_DEST_TOP;
    if (wid >= KTGL_WID_HEARTS && wid < KTGL_WID_COUNT) return KTGL_DEST_LHUD;
    return KTGL_DEST_FALLBACK;
}

static uint8_t vka_mm_parse_dest_val(const char *s, size_t n, uint8_t wid) {
    if (n == 3u && !strncmp(s, "top", 3u)) return KTGL_DEST_TOP;
    if (n == 4u && !strncmp(s, "hide", 4u)) return KTGL_DEST_HIDE;
    if (n == 6u && !strncmp(s, "bottom", 6u)) {
        uint8_t d = vka_mm_default_wid_dest(wid);
        return (d == KTGL_DEST_TOP || d == KTGL_DEST_FALLBACK) ? KTGL_DEST_LHUD : d;
    }
    if (n == 2u && !strncmp(s, "mm", 2u)) return KTGL_DEST_MM;
    if (n == 3u && !strncmp(s, "obj", 3u)) return KTGL_DEST_OBJ;
    if (n == 4u && !strncmp(s, "lhud", 4u)) return KTGL_DEST_LHUD;
    return vka_mm_default_wid_dest(wid);
}

static void vka_mm_wid_dest_init(void) {
    if (g_vka_mm.wid_init) return;
    for (uint8_t i = 0u; i < KTGL_WID_COUNT; i++) g_vka_mm.wid_dest[i] = vka_mm_default_wid_dest(i);
    const char *e = getenv("DM_KTGL_WID_DEST");
    const char *p = e;
    for (int step = 0; p && *p && step < 64; step++) {
        while (*p == ',' || *p == ' ' || *p == ';') p++;
        if (!*p) break;
        char *eq = NULL;
        long id = strtol(p, &eq, 10);
        if (!eq || *eq != '=' || id <= 0 || id >= KTGL_WID_COUNT) {
            while (*p && *p != ',' && *p != ';') p++;
            continue;
        }
        const char *vs = eq + 1;
        size_t vl = 0u;
        while (vs[vl] && vs[vl] != ',' && vs[vl] != ';' && vs[vl] != ' ') vl++;
        g_vka_mm.wid_dest[(uint8_t)id] = vka_mm_parse_dest_val(vs, vl, (uint8_t)id);
        p = vs + vl;
    }
    g_vka_mm.wid_init = 1;
}

static uint8_t vka_mm_wid_dest(uint8_t wid) {
    vka_mm_wid_dest_init();
    return wid < KTGL_WID_COUNT ? g_vka_mm.wid_dest[wid] : KTGL_DEST_FALLBACK;
}

static int vka_mm_is_center_reset(const float *mn, const float *mx, float w) {
    float bw = mx[0] - mn[0], bh = mx[1] - mn[1];
    return bw <= 2.5f && bh <= 2.5f && mx[0] < w * 0.55f;
}

static inline void vka_minimap_note_draw_pane_id(uint32_t id) { g_vka_mm.cur_pane_id = id; }
static void vka_minimap_note_draw_wid(uint8_t wid) {
    uint8_t base = wid & 0x7fu;
    g_vka_mm.cur_wid = base <= KTGL_WID_LAST ? base : 0u;
    g_vka_mm.cur_wid_bg = (wid & (uint8_t)KTGL_WID_FLAG_BG) != 0u && g_vka_mm.cur_wid != 0u;
}

static int vka_minimap_on_hud_target(void) {
    return g_vka_mm.in_hud_pass && g_vka_mm.cur_hud;
}

static int vka_minimap_in_hud_pass(void) {
    return g_vka_mm.in_hud_pass;
}

static int vka_minimap_skip_draw(void) {
    return g_vka_mm.in_hud_pass && g_vka_mm.skip_cur_draw;
}

static int vka_hud_override_blend(
    uint8_t en, uint8_t src, uint8_t dst, uint8_t op,
    uint8_t *srca, uint8_t *dsta, uint8_t *opa, uint8_t *mask) {
    if (!en || (*mask & 0xfu) == 0u || op != 0u) return 0;
    if ((src == 6u || src == 1u) && dst == 7u) {
        *mask |= 0x8u; *srca = 1u; *dsta = 7u; *opa = 0u;
        return 1;
    }
    if ((src == 6u || src == 1u) && dst == 1u) {
        *mask |= 0x8u; *srca = 0u; *dsta = 1u; *opa = 0u;
        return 1;
    }
    return 0;
}

static void vka_minimap_pass_begin(
    VkCommandBuffer cb, vka_img *im, uint32_t nl, uint32_t w, uint32_t h,
    VkFormat att_fmt, VkRect2D area, VkImageView main_cview, VkImageLayout main_clayout,
    const VkRenderingAttachmentInfo *dp, const VkRenderingAttachmentInfo *sp, int load_c0, int classic) {
    vka_mm_wid_dest_init();
    g_vka_mm.in_hud_pass = 0; g_vka_mm.cur_hud = 0; g_vka_mm.pass_hud_cleared = 0;
    g_vka_mm.skip_cur_draw = 0;
    g_vka_mm.pass_opaque_fs = 0; g_vka_mm.pass_modal = 0; g_vka_mm.pass_dialog = 0; g_vka_mm.pass_modal_late = 0;
    g_vka_mm.pass_lhud_tagged = 0; g_vka_mm.pass_obj_tagged = 0; g_vka_mm.pass_mm_tagged = 0;
    g_vka_mm.ui_cand.img = VK_NULL_HANDLE; g_vka_mm.ui_cand.score = -1;
    g_vka_mm.fgui_pending = 0; g_vka_mm.pass_vim = NULL;
    if (classic || !cb || !im || !im->img || !main_cview || !sp || !sp->imageView || !V.dev || vka_hung()) return;
    int mm_on = atomic_load_explicit(&g_vka_mm.want_active, memory_order_acquire);
    if (!mm_on && !vka_fgui_wanted()) return;   // frame generation alone: the pass is watched for the composition, nothing is redirected
    if (!load_c0 || nl != 1u || im->samples > 1u || w < 640u || h < 360u) return;
    if (w > VKA_MM_SAVE_MAX_W || h > VKA_MM_SAVE_MAX_H) return;
    if (area.offset.x != 0 || area.offset.y != 0 || area.extent.width != w || area.extent.height != h) return;
    if (!vka_mm_supported_fmt(att_fmt) || (mm_on && !vka_mm_ensure_hud(cb, w, h, att_fmt))) return;
    uint64_t fr = vka_frame();
    if (g_vka_mm.hud_cleared_frame == fr && g_vka_mm.hud_cleared_im == im->img) g_vka_mm.pass_hud_cleared = 1;
    if (g_vka_mm.hud_state_frame != fr || g_vka_mm.hud_state_im != im->img) {
        g_vka_mm.hit_alert = g_vka_mm.hit_pickup = g_vka_mm.hit_currency = (vka_mm_rect){0};
        for (int k = 0; k < VKA_FLY_STREAMS; k++) { g_vka_mm.hit_fly[k] = (vka_mm_rect){0}; g_vka_mm.fly[k].mask_n = 0; }
        for (int k = 0; k < VKA_LHUD_FAMILIES; k++) g_vka_mm.lfam_on[k] = 0;
        g_vka_mm.lhud.mask_n = 0; g_vka_mm.pickup.mask_n = 0; g_vka_mm.currency.mask_n = 0; g_vka_mm.alert.mask_n = 0;
        g_vka_mm.air_prev = g_vka_mm.air_seen; g_vka_mm.air_seen = 0;
        g_vka_mm.pass_mm_hit = 0; g_vka_mm.pass_mm_square = 0; g_vka_mm.mm_tbox_init = 0; g_vka_mm.pass_obj_hit = 0; g_vka_mm.obj_bounds_init = 0;
        g_vka_mm.escort_anchor_valid = 0;
        g_vka_mm.pass_obj_icon = 0; g_vka_mm.pass_obj_pill = 0; g_vka_mm.pass_obj_text = 0; g_vka_mm.cand_obj_text = 0;
        g_vka_mm.obj_icon_cx = 0.f; g_vka_mm.obj_icon_core_w = 0.f;
        if (g_vka_mm.nwm_cur || g_vka_mm.pass_lhud_top) {
            memcpy(g_vka_mm.wm_prev, g_vka_mm.wm_cur, sizeof g_vka_mm.wm_prev);
            g_vka_mm.nwm_prev = g_vka_mm.nwm_cur; g_vka_mm.nwm_cur = 0;
            g_vka_mm.prev_lhud_top = g_vka_mm.pass_lhud_top; g_vka_mm.pass_lhud_top = 0;
        }
        g_vka_mm.pass_lhud_any = 0; g_vka_mm.nfp = 0; g_vka_mm.fr_modal = 0; g_vka_mm.mm_open = 0;
        g_vka_mm.hud_state_frame = fr; g_vka_mm.hud_state_im = im->img;
    }
    g_vka_mm.pass_area = area; g_vka_mm.main_cview = main_cview; g_vka_mm.main_clayout = main_clayout;
    g_vka_mm.has_depth = (dp && dp->imageView) ? 1 : 0;
    if (g_vka_mm.has_depth) { g_vka_mm.depth_view = dp->imageView; g_vka_mm.depth_layout = dp->imageLayout; }
    g_vka_mm.has_stencil_att = 1; g_vka_mm.stencil_view = sp->imageView; g_vka_mm.stencil_layout = sp->imageLayout;
    g_vka_mm.in_hud_pass = 1; g_vka_mm.pass_im = im->img; g_vka_mm.pass_w = w; g_vka_mm.pass_h = h;
    g_vka_mm.pass_mm_on = mm_on; g_vka_mm.pass_vim = im;
    g_vka_mm.last_small = 0; g_vka_mm.cur_tex = 0u;
    if (g_vka_mm.fr_modal || g_vka_mm.prev_fr_menu_band) g_vka_mm.pass_modal = 1;
    { int tn = VKA_ENV("DM_VK_MM_TRACE", 0); g_vka_mm_tr.on = tn > 0 && (fr % (uint64_t)tn) == 0u; g_vka_mm_tr.valid = 0; }
}

static void vka_mm_clear_hud_img(VkCommandBuffer cb) {
    VkImageMemoryBarrier pb = {
        VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_TRANSFER_READ_BIT,
        .dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
        .oldLayout = VK_IMAGE_LAYOUT_GENERAL, .newLayout = VK_IMAGE_LAYOUT_GENERAL,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = g_vka_mm.hud_img, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u}
    };
    VkClearColorValue clr = {{0.f, 0.f, 0.f, 0.f}};
    VkImageSubresourceRange rr = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vk.vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT, 0u, 0u, NULL, 0u, NULL, 1u, &pb);
    vk.vkCmdClearColorImage(cb, g_vka_mm.hud_img, VK_IMAGE_LAYOUT_GENERAL, &clr, 1u, &rr);
    g_vka_mm.pass_hud_cleared = 1;
    g_vka_mm.hud_cleared_frame = vka_frame();
    g_vka_mm.hud_cleared_im = g_vka_mm.pass_im;
}

enum { VKA_MM_ON_SECOND = 0, VKA_MM_ON_FIRST = 1, VKA_MM_ON_NEITHER = 2 };

static int vka_mm_cls_mode(char cls) {
    int i = (cls == 'm' || cls == 'S') ? 0 : cls == 'o' ? 1 : (cls == 'l' || cls == 'p' || cls == 'a' || cls == 't') ? 2 : -1;
    return i < 0 ? VKA_MM_ON_SECOND : atomic_load_explicit(&g_vka_mm.stream_mode[i], memory_order_relaxed);
}

// The pass begun again on the window texture (want_hud 0) or the HUD image, loading what is there: after a target switch or a pre-HUD snapshot
static void vka_mm_begin(VkCommandBuffer cb, int want_hud) {
    VkMemoryBarrier mb = {
        VK_STRUCTURE_TYPE_MEMORY_BARRIER,
        .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_TRANSFER_WRITE_BIT | VK_ACCESS_TRANSFER_READ_BIT,
        .dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT
            | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT
    };
    vk.vkCmdPipelineBarrier(cb,
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT,
        0u, 1u, &mb, 0u, NULL, 0u, NULL);
    VkRenderingAttachmentInfo ca = {
        VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .imageView = want_hud ? g_vka_mm.hud_view : g_vka_mm.main_cview,
        .imageLayout = want_hud ? VK_IMAGE_LAYOUT_GENERAL : g_vka_mm.main_clayout,
        .loadOp = VK_ATTACHMENT_LOAD_OP_LOAD, .storeOp = VK_ATTACHMENT_STORE_OP_STORE
    };
    VkRenderingAttachmentInfo da = {
        VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .imageView = g_vka_mm.depth_view, .imageLayout = g_vka_mm.depth_layout,
        .loadOp = VK_ATTACHMENT_LOAD_OP_LOAD, .storeOp = VK_ATTACHMENT_STORE_OP_STORE
    };
    VkRenderingAttachmentInfo sa = {
        VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .imageView = g_vka_mm.stencil_view, .imageLayout = g_vka_mm.stencil_layout,
        .loadOp = VK_ATTACHMENT_LOAD_OP_LOAD, .storeOp = VK_ATTACHMENT_STORE_OP_STORE
    };
    VkRenderingInfo ri = {
        VK_STRUCTURE_TYPE_RENDERING_INFO, .renderArea = g_vka_mm.pass_area, .layerCount = 1u,
        .colorAttachmentCount = 1u, .pColorAttachments = &ca,
        .pDepthAttachment = g_vka_mm.has_depth ? &da : NULL,
        .pStencilAttachment = g_vka_mm.has_stencil_att ? &sa : NULL
    };
    vk.vkCmdBeginRendering(cb, &ri);
}

// The composition is done and the HUD starts with this draw: the window texture as it is now becomes the frame's pre-HUD snapshot (vka_fgui.c), outside the pass
static void vka_mm_fgui_capture(VkCommandBuffer cb) {
    g_vka_mm.fgui_pending = 0;
    if (!g_vka_mm.pass_vim || g_vka_mm.pass_vim->img != g_vka_mm.pass_im) return;
    vka_oq_pass_end();
    vk.vkCmdEndRendering(cb);
    vka_fgui_snap(cb, g_vka_mm.pass_vim, g_vka_mm.pass_w, g_vka_mm.pass_h);
    vka_mm_begin(cb, g_vka_mm.cur_hud);
    g_vka_mm.fgui_rebegun = 1;
}

// The pass was ended and begun again for a snapshot since the last call: the recorder's run and dynamic state start over (as after a target switch)
static int vka_mm_fgui_rebegun_take(void) {
    int r = g_vka_mm.fgui_rebegun; g_vka_mm.fgui_rebegun = 0; return r;
}

static int vka_mm_switch_target(VkCommandBuffer cb, int want_hud) {
    if (want_hud) {   // a module the player moved back to the first screen, or hid, is not sent to the HUD image
        int mode = vka_mm_cls_mode(g_vka_mm_tr.cls);
        if (mode == VKA_MM_ON_NEITHER) g_vka_mm.skip_cur_draw = 1;
        if (mode != VKA_MM_ON_SECOND) want_hud = 0;
    }
    if (!g_vka_mm.in_hud_pass || !g_vka_mm.hud_ready || g_vka_mm.cur_hud == want_hud) return 0;
    vka_oq_pass_end();
    vk.vkCmdEndRendering(cb);
    if (want_hud && !g_vka_mm.pass_hud_cleared) vka_mm_clear_hud_img(cb);
    vka_mm_begin(cb, want_hud);
    g_vka_mm.cur_hud = want_hud;
    return 1;
}

// The minimap's stencil masks are drawn where the minimap is drawn: left alone when it is captured (as before), on the
// first screen's target when the player keeps the minimap there, and not at all when it is hidden.
static int vka_mm_mask_target(VkCommandBuffer cb) {
    int mode = vka_mm_cls_mode('S');
    if (mode == VKA_MM_ON_SECOND) return 0;
    if (mode == VKA_MM_ON_NEITHER) g_vka_mm.skip_cur_draw = 1;
    return vka_mm_switch_target(cb, 0);
}

static int vka_minimap_bind_main(VkCommandBuffer cb) {
    return vka_mm_switch_target(cb, 0);
}

static float vka_mm_f16(uint16_t h) {
    uint32_t sg = (uint32_t)(h >> 15) << 31, e = (h >> 10) & 31u, m = h & 1023u;
    if (e == 0u) return m ? ((sg ? -1.f : 1.f) * (float)m / 16777216.f) : (sg ? -0.f : 0.f);
    uint32_t u = (e == 31u) ? (sg | 0x7f800000u | (m << 13)) : (sg | ((e + 112u) << 23) | (m << 13));
    float f = 0.f; memcpy(&f, &u, 4); return f;
}

static int vka_mm_fmt_info(uint32_t fmt, int *is_half) {
    *is_half = 0;
    if (fmt == NVN_FORMAT_R16F) { *is_half = 1; return 1; }
    if (fmt == NVN_FORMAT_RG16F) { *is_half = 1; return 2; }
    if (fmt == NVN_FORMAT_RGB16F) { *is_half = 1; return 3; }
    if (fmt == NVN_FORMAT_RGBA16F) { *is_half = 1; return 4; }
    if (fmt == NVN_FORMAT_R32F) return 1;
    if (fmt == NVN_FORMAT_RG32F) return 2;
    if (fmt == NVN_FORMAT_RGB32F) return 3;
    if (fmt == NVN_FORMAT_RGBA32F) return 4;
    return 0;
}

static int64_t vka_mm_vertex_idx(const p_draw *dw, const p_draw_idx *di, int32_t v) {
    if (di) {
        uint32_t ix = 0u;
        size_t isz = di->itype == 0 ? 1u : (di->itype == 1 ? 2u : 4u);
        if (!di->ibuf || !vka_cpu_read(di->ibuf + (uint64_t)v * isz, &ix, isz)) return -1;
        return (int64_t)di->base_vertex + (int64_t)ix;
    }
    return dw ? (int64_t)dw->first + v : -1;
}

static int vka_mm_read_fvec(
    const vka_dstate *d, int loc, int64_t vi, int ncomp, int half, float out[4]) {
    out[0] = 0.f; out[1] = 0.f; out[2] = 0.f; out[3] = 1.f;
    if (loc < 0 || loc >= d->nattr || loc >= 16 || ncomp < 1 || ncomp > 4) return 0;
    va_st a = d->attr[loc];
    if (a.stream >= 16u) return 0;
    uint64_t base = d->vbuf[a.stream].address;
    if (!base) return 0;
    int64_t eff = d->stream[a.stream].divisor ? (int64_t)d->b.base_instance : vi;
    if (eff < 0) return 0;
    uint32_t sd = d->stream[a.stream].stride;
    size_t elem = (size_t)ncomp * (half ? 2u : 4u);
    uint64_t vo = (uint64_t)eff * sd + a.offset;
    uint64_t bsz = d->vbuf[a.stream].size;
    if (bsz && (vo > bsz || bsz - vo < elem)) return 0;
    uint8_t raw[16] = {0};
    if (!vka_cpu_read(base + vo, raw, elem)) return 0;
    if (half) {
        uint16_t hv[4] = {0};
        memcpy(hv, raw, elem);
        for (int k = 0; k < ncomp; k++) out[k] = vka_mm_f16(hv[k]);
    } else {
        memcpy(out, raw, elem);
    }
    for (int k = 0; k < ncomp; k++) if (!isfinite(out[k])) return 0;
    return 1;
}

static int vka_mm_find_sprite_locs(
    const vka_dstate *d, uint32_t vin_mask, int *pos_loc, int *pos_n,
    int *pos_half, int *idx_loc, int *idx_half) {
    *pos_loc = -1; *pos_n = 0; *pos_half = 0; *idx_loc = -1; *idx_half = 0;
    int n = d->nattr < 16 ? d->nattr : 16;
    if (n <= 0) return 0;
    uint32_t mask = vin_mask ? vin_mask : (n == 16 ? 0xffffu : ((1u << n) - 1u));
    for (int loc = 0; loc < n; loc++) {
        if (!(mask & (1u << loc))) continue;
        int h = 0, nc = vka_mm_fmt_info(d->attr[loc].fmt, &h);
        if (nc >= 2) { *pos_loc = loc; *pos_n = nc; *pos_half = h; }
    }
    if (*pos_loc < 0) return 0;
    for (int loc = 0; loc < *pos_loc; loc++) {
        if (!(mask & (1u << loc))) continue;
        int h = 0, nc = vka_mm_fmt_info(d->attr[loc].fmt, &h);
        if (nc == 1) { *idx_loc = loc; *idx_half = h; break; }
    }
    return 1;
}

static void vka_mm_viewport(const vka_dstate *d, float vp[4], float *gvw, float *gvh) {
    float vx = d->has_vp ? d->vp[0][0] : 0.f;
    float vy = d->has_vp ? d->vp[0][1] : 0.f;
    float vw = d->has_vp ? d->vp[0][2] : (float)g_vka_mm.pass_w;
    float vh = d->has_vp ? d->vp[0][3] : (float)g_vka_mm.pass_h;
    *gvw = fabsf(vw); *gvh = fabsf(vh);
    if (vka_origin_ll()) { vy += vh; vh = -vh; }
    uint32_t sw = 0u;
    memcpy(&sw, d->vp_sw[0], 4u);
    if (sw == 0x100u) { vy += vh; vh = -vh; }
    if (!vw) vw = 1.f;
    if (!vh) vh = 1.f;
    vp[0] = vx; vp[1] = vy + vh; vp[2] = vw; vp[3] = -vh;
}

static int vka_mm_is_ortho_mat(const float p[16]) {
    for (int i = 0; i < 16; i++) if (!isfinite(p[i])) return 0;
    if (fabsf(p[15] - 1.f) >= 1e-2f) return 0;
    if (fabsf(p[1]) >= 1e-3f || fabsf(p[2]) >= 1e-3f || fabsf(p[3]) >= 1e-3f) return 0;
    if (fabsf(p[4]) >= 1e-3f || fabsf(p[6]) >= 1e-3f || fabsf(p[7]) >= 1e-3f) return 0;
    if (fabsf(p[8]) >= 1e-3f || fabsf(p[9]) >= 1e-3f || fabsf(p[11]) >= 1e-3f) return 0;
    float ax = fabsf(p[0]), ay = fabsf(p[5]);
    if (ax < (2.f / 8192.f) || ax > (2.f / 160.f)) return 0;
    if (ay < (2.f / 8192.f) || ay > (2.f / 160.f)) return 0;
    return fabsf(p[12]) <= 4.f && fabsf(p[13]) <= 4.f;
}

static int vka_mm_is_proj_mat(const float p[16]) {
    for (int i = 0; i < 16; i++) if (!isfinite(p[i])) return 0;
    float nx = p[0] * p[0] + p[1] * p[1] + p[2] * p[2];
    float ny = p[4] * p[4] + p[5] * p[5] + p[6] * p[6];
    if (nx < 1e-10f || nx > 16.f || ny < 1e-10f || ny > 16.f) return 0;
    float dot = p[0] * p[4] + p[1] * p[5] + p[2] * p[6];
    if (dot * dot >= 0.5f * nx * ny) return 0;
    float wnorm = fabsf(p[3]) + fabsf(p[7]) + fabsf(p[11]) + fabsf(p[15]);
    return wnorm >= 1e-4f;
}

static int vka_mm_proj_point(
    const float pos[4], const float m[12], const float p[16], const float vp[4], float xy[2]) {
    float wx = pos[0] * m[0] + pos[1] * m[1] + pos[2] * m[2] + pos[3] * m[3];
    float wy = pos[0] * m[4] + pos[1] * m[5] + pos[2] * m[6] + pos[3] * m[7];
    float wz = pos[0] * m[8] + pos[1] * m[9] + pos[2] * m[10] + pos[3] * m[11];
    float cx = p[0] * wx + p[4] * wy + p[8] * wz + p[12] * pos[3];
    float cy = p[1] * wx + p[5] * wy + p[9] * wz + p[13] * pos[3];
    float cw = p[3] * wx + p[7] * wy + p[11] * wz + p[15] * pos[3];
    if (!isfinite(cw) || fabsf(cw) < 1e-5f) return 0;
    xy[0] = vp[0] + ((cx / cw) * 0.5f + 0.5f) * vp[2];
    xy[1] = vp[1] + ((cy / cw) * 0.5f + 0.5f) * vp[3];
    return isfinite(xy[0]) && isfinite(xy[1]);
}

static int vka_mm_scan_ubo(
    const vka_dstate *d, int ortho_only, float p_out[16],
    uint64_t *ua_out, uint64_t *usz_out, uint32_t *m_base_out) {
    static const uint32_t k_poff[2] = { 32u, 0u };
    static const uint32_t k_mbase[2] = { 96u, 64u };
    for (int u = 0; u < 4; u++) {
        uint64_t ua = d->b.ubo[0][u].addr, usz = d->b.ubo[0][u].size;
        if (!ua || (usz && usz < 112u)) continue;
        for (int k = 0; k < 2; k++) {
            if (usz && k_mbase[k] + 48u > usz) continue;
            float p[16] = {0};
            if (!vka_cpu_read(ua + k_poff[k], p, sizeof p)) continue;
            int ok = ortho_only ? vka_mm_is_ortho_mat(p) : vka_mm_is_proj_mat(p);
            if (!ok) continue;
            memcpy(p_out, p, sizeof p);
            *ua_out = ua; *usz_out = usz; *m_base_out = k_mbase[k];
            return 1;
        }
    }
    return 0;
}

static int vka_mm_find_proj(
    const vka_dstate *d, int allow_proj, float p_out[16], float vp_out[4],
    uint64_t *ua_out, uint64_t *usz_out, uint32_t *m_base_out) {
    float gvw = 0.f, gvh = 0.f;
    vka_mm_viewport(d, vp_out, &gvw, &gvh);
    if (gvw < 64.f || gvh < 64.f) return 0;
    if (vka_mm_scan_ubo(d, 1, p_out, ua_out, usz_out, m_base_out)) return 1;
    if (allow_proj && vka_mm_scan_ubo(d, 0, p_out, ua_out, usz_out, m_base_out)) return 1;
    return 0;
}

static int vka_mm_ubo_xy_bounds(
    const vka_dstate *d, uint32_t vin_mask, const p_draw *dw, const p_draw_idx *di,
    int32_t cnt, float *mn, float *mx) {
    int pos_loc = -1, pos_n = 0, pos_half = 0, idx_loc = -1, idx_half = 0, h0 = 0;
    if (!vka_mm_find_sprite_locs(d, vin_mask, &pos_loc, &pos_n, &pos_half, &idx_loc, &idx_half)) return 0;
    int nc0 = vka_mm_fmt_info(d->attr[0].fmt, &h0);
    (void)h0;
    float p[16] = {0}, vp[4] = {0}, m[12] = {0};
    uint64_t ua = 0u, usz = 0u;
    uint32_t m_base = 0u;
    if (!vka_mm_find_proj(d, (idx_loc >= 0 || nc0 < 2), p, vp, &ua, &usz, &m_base)) return 0;
    if (g_vka_mm_tr.on) { g_vka_mm_tr.ua = ua; g_vka_mm_tr.usz = usz; g_vka_mm_tr.mbase = m_base; }
    int32_t lim = cnt < 256 ? cnt : 256, last_idx = -1;
    for (int32_t i = 0; i < lim; i++) {
        int32_t v = cnt <= 256 ? i : (int32_t)(((int64_t)i * cnt) / lim);
        int64_t vi = vka_mm_vertex_idx(dw, di, v);
        float pos[4] = {0}, iv[4] = {0}, xy[2] = {0};
        if (vi < 0 || !vka_mm_read_fvec(d, pos_loc, vi, pos_n, pos_half, pos)) return 0;
        int32_t idx = 0;
        if (idx_loc >= 0) {
            if (!vka_mm_read_fvec(d, idx_loc, vi, 1, idx_half, iv)) return 0;
            float tf = truncf(iv[0]);
            if (tf < 0.f || tf >= 512.f) return 0;
            idx = (int32_t)tf;
        }
        if (idx != last_idx) {
            uint64_t mo = (uint64_t)m_base + (uint64_t)idx * 48u;
            if ((usz && mo + 48u > usz) || !vka_cpu_read(ua + mo, m, sizeof m)) return 0;
            for (int k = 0; k < 12; k++) if (!isfinite(m[k])) return 0;
            last_idx = idx;
        }
        if (!vka_mm_proj_point(pos, m, p, vp, xy)) return 0;
        if (i == 0) { mn[0] = mx[0] = xy[0]; mn[1] = mx[1] = xy[1]; }
        else {
            if (xy[0] < mn[0]) { mn[0] = xy[0]; } if (xy[0] > mx[0]) { mx[0] = xy[0]; }
            if (xy[1] < mn[1]) { mn[1] = xy[1]; } if (xy[1] > mx[1]) { mx[1] = xy[1]; }
        }
    }
    float w = (float)g_vka_mm.pass_w, h = (float)g_vka_mm.pass_h;
    if (!isfinite(mn[0]) || !isfinite(mx[0]) || !isfinite(mn[1]) || !isfinite(mx[1])) return 0;
    if (mn[0] < -w || mx[0] > 2.f * w || mn[1] < -h || mx[1] > 2.f * h) return 0;
    return mx[0] >= mn[0] && mx[1] >= mn[1];
}

static int vka_mm_attr_xy_bounds(
    const vka_dstate *d, uint32_t vin_mask, const p_draw *dw, const p_draw_idx *di,
    int32_t cnt, float *mn, float *mx) {
    if (cnt <= 0) return 0;
    if (vka_mm_ubo_xy_bounds(d, vin_mask, dw, di, cnt, mn, mx)) return 1;
    int half = 0, nc = vka_mm_fmt_info(d->attr[0].fmt, &half);
    if (nc < 2 || d->nattr < 1) return 0;
    int32_t lim = cnt < 256 ? cnt : 256;
    for (int32_t i = 0; i < lim; i++) {
        int32_t v = cnt <= 256 ? i : (int32_t)(((int64_t)i * cnt) / lim);
        int64_t vi = vka_mm_vertex_idx(dw, di, v);
        float xy[4] = {0};
        if (vi < 0 || !vka_mm_read_fvec(d, 0, vi, 2, half, xy)) return 0;
        if (i == 0) { mn[0] = mx[0] = xy[0]; mn[1] = mx[1] = xy[1]; }
        else {
            if (xy[0] < mn[0]) { mn[0] = xy[0]; } if (xy[0] > mx[0]) { mx[0] = xy[0]; }
            if (xy[1] < mn[1]) { mn[1] = xy[1]; } if (xy[1] > mx[1]) { mx[1] = xy[1]; }
        }
    }
    return 1;
}

static void vka_mm_fit_square(const float *mn, const float *mx, int tagged) {
    float w = (float)g_vka_mm.pass_w, h = (float)g_vka_mm.pass_h;
    float bw = mx[0] - mn[0], bh = mx[1] - mn[1];
    if (bw < h * 0.14f || bw > h * 0.46f || fabsf(bw - bh) > fmaxf(12.f, bw * 0.10f)) return;
    float cx = (mn[0] + mx[0]) * 0.5f, cy = (mn[1] + mx[1]) * 0.5f;
    int ll = vka_origin_ll();
    if (!tagged && (cx < w * 0.50f || cx > w * 0.99f)) return;
    if (!tagged && ((!ll && cy < h * 0.35f) || (ll && cy > h * 0.65f))) return;
    uint32_t side = (uint32_t)lrintf(fmaxf(bw, bh));
    if (side < VKA_MM_MIN_SIDE) side = VKA_MM_MIN_SIDE;
    if (side > VKA_MM_MAX_SIDE) side = VKA_MM_MAX_SIDE;
    if (side > g_vka_mm.pass_w) side = g_vka_mm.pass_w;
    if (side > g_vka_mm.pass_h) side = g_vka_mm.pass_h;
    int32_t x0 = (int32_t)lrintf(cx - side * 0.5f), y0 = (int32_t)lrintf(cy - side * 0.5f);
    if (x0 < 0) { x0 = 0; } if (y0 < 0) { y0 = 0; }
    if (x0 + (int32_t)side > (int32_t)g_vka_mm.pass_w) x0 = (int32_t)g_vka_mm.pass_w - (int32_t)side;
    if (y0 + (int32_t)side > (int32_t)g_vka_mm.pass_h) y0 = (int32_t)g_vka_mm.pass_h - (int32_t)side;
    g_vka_mm.hit_mm = (vka_mm_rect){x0, y0, side, side};
    g_vka_mm.pass_mm_hit = 1; g_vka_mm.pass_mm_square = 1; g_vka_mm.mm_open = 1;
    g_vka_mm.learn_mm_w = g_vka_mm.pass_w; g_vka_mm.learn_mm_h = g_vka_mm.pass_h;
    g_vka_mm.learn_mm_cx = (int32_t)lrintf(cx); g_vka_mm.learn_mm_cy = (int32_t)lrintf(cy);
    g_vka_mm.learn_mm_half = (int32_t)(side / 2u);
}

static void vka_mm_expand_obj_y(float h, int32_t *y0, int32_t *y1) {
    if (!g_vka_mm.obj_bounds_init) return;
    int32_t uy0 = (int32_t)floorf(g_vka_mm.obj_umin_y - h * 0.014f);
    int32_t uy1 = (int32_t)ceilf(g_vka_mm.obj_umax_y + h * 0.014f);
    if (uy0 < 0) uy0 = 0;
    if (uy1 > (int32_t)g_vka_mm.pass_h) uy1 = (int32_t)g_vka_mm.pass_h;
    if (uy0 < *y0) *y0 = uy0;
    if (uy1 > *y1) *y1 = uy1;
    int32_t max_h = (int32_t)(VKA_OBJ_MAX_H & ~1u);
    if (*y1 - *y0 <= max_h) return;
    *y0 = (int32_t)floorf(g_vka_mm.obj_umin_y);
    if (*y0 < 0) *y0 = 0;
    *y1 = *y0 + max_h;
    if (*y1 > (int32_t)g_vka_mm.pass_h) { *y1 = (int32_t)g_vka_mm.pass_h; *y0 = *y1 > max_h ? *y1 - max_h : 0; }
}

static void vka_mm_rebuild_obj_rect(void) {
    float h = (float)g_vka_mm.pass_h;
    float cy = g_vka_mm.pass_obj_text ? g_vka_mm.cand_text_cy
        : (g_vka_mm.pass_obj_pill ? g_vka_mm.obj_pill_cy : g_vka_mm.obj_icon_cy);
    int32_t oh = ((int32_t)lrintf(h * 0.19f)) & ~1;
    if (oh > (int32_t)VKA_OBJ_MAX_H) { oh = (int32_t)(VKA_OBJ_MAX_H & ~1u); }
    if (oh > (int32_t)g_vka_mm.pass_h) { oh = (int32_t)(g_vka_mm.pass_h & ~1u); }
    int32_t y0 = (int32_t)lrintf(cy) - oh / 2, y1 = y0 + oh;
    if (y0 < 0) { y0 = 0; y1 = oh; }
    if (y1 > (int32_t)g_vka_mm.pass_h) {
        y1 = (int32_t)g_vka_mm.pass_h;
        y0 = y1 > oh ? y1 - oh : 0;
    }
    vka_mm_expand_obj_y(h, &y0, &y1);
    float xmn = 1e9f, xmx = -1e9f;
    if (g_vka_mm.obj_bounds_init) {
        xmn = g_vka_mm.obj_umin_x - h * 0.018f;
        xmx = g_vka_mm.obj_umax_x + h * 0.018f;
    }
    int has_ic = g_vka_mm.pass_obj_icon;
    float icx = g_vka_mm.obj_icon_cx;
    if (!has_ic && g_vka_mm.obj_ttl > 0u && fabsf(cy - g_vka_mm.learn_obj_cy) <= h * 0.055f) {
        has_ic = 1; icx = g_vka_mm.learn_obj_icon_x;
    }
    if (has_ic) {
        float l = icx - h * 0.095f, r = icx + h * 0.095f;
        if (l < xmn) { xmn = l; } if (r > xmx) { xmx = r; }
    } else if (g_vka_mm.obj_bounds_init && !g_vka_mm.pass_obj_pill) {
        xmn = g_vka_mm.obj_umin_x - h * 0.065f;
    }
    if (xmn > xmx) return;
    int32_t x0 = (int32_t)floorf(xmn), x1 = (int32_t)ceilf(xmx);
    if (x0 < 0) { x0 = 0; } if (x1 > (int32_t)g_vka_mm.pass_w) { x1 = (int32_t)g_vka_mm.pass_w; }
    if (x1 - x0 > (int32_t)VKA_OBJ_MAX_W) { x1 = x0 + (int32_t)VKA_OBJ_MAX_W; }
    int32_t ow = (x1 - x0) & ~3;
    if (ow < 64 || y1 <= y0) return;
    vka_mm_rect nr = {x0, y0, (uint32_t)ow, (uint32_t)(y1 - y0)};
    vka_mm_rect pr = g_vka_mm.prev_hit_obj;
    if (g_vka_mm.obj_ttl > 0u && pr.w >= 64u && abs(x0 - pr.x) <= 6 && abs(y0 - pr.y) <= 6
            && abs(ow - (int32_t)pr.w) <= 8 && abs((y1 - y0) - (int32_t)pr.h) <= 6) {
        nr = pr;
    }
    g_vka_mm.hit_obj = nr;
}

static void vka_mm_add_bar_bounds(const float *mn, const float *mx) {
    if (!g_vka_mm.obj_bounds_init) {
        g_vka_mm.obj_umin_x = mn[0]; g_vka_mm.obj_umin_y = mn[1];
        g_vka_mm.obj_umax_x = mx[0]; g_vka_mm.obj_umax_y = mx[1];
        g_vka_mm.obj_bounds_init = 1;
    } else {
        if (mn[0] < g_vka_mm.obj_umin_x) { g_vka_mm.obj_umin_x = mn[0]; }
        if (mn[1] < g_vka_mm.obj_umin_y) { g_vka_mm.obj_umin_y = mn[1]; }
        if (mx[0] > g_vka_mm.obj_umax_x) { g_vka_mm.obj_umax_x = mx[0]; }
        if (mx[1] > g_vka_mm.obj_umax_y) { g_vka_mm.obj_umax_y = mx[1]; }
    }
    vka_mm_rebuild_obj_rect();
}

// A widget's draws are contiguous: backing panel first, then its children. A panel that starts in the left strip but reaches
// well past it (a speech pop-up, a menu row) is not left-HUD, and neither are the portrait and text drawn on it afterwards.
// The objective marker drawn over the 3D world: a ring that pulses from about 30 to 115 px with the marker's icon at its
// centre. It samples the same texture as the objective bar's own ring, so once that texture is learned from the bar the ring
// is known by it at any size, and a ring of any other texture (a combo highlight) is never taken for it.
static int vka_mm_obj_pill(const float *mn, const float *mx, int32_t cnt) {
    float w = (float)g_vka_mm.pass_w, h = (float)g_vka_mm.pass_h;
    float bw = mx[0] - mn[0], bh = mx[1] - mn[1], cy = (mn[1] + mx[1]) * 0.5f;
    if (cnt > 24 || mn[0] < w * 0.48f || mn[0] > w * 0.88f || mx[0] < w * 0.90f) return 0;
    if (bh < h * 0.018f || bh > h * 0.085f || bw < bh * 2.0f || bw < w * 0.16f) return 0;
    int known = (g_vka_mm.pass_obj_icon && fabsf(cy - g_vka_mm.obj_icon_cy) <= h * 0.06f)
        || (g_vka_mm.pass_obj_text && fabsf(cy - g_vka_mm.cand_text_cy) <= h * 0.06f && mn[0] <= g_vka_mm.cand_text_mn_x)
        || (g_vka_mm.obj_ttl > 0u && fabsf(cy - g_vka_mm.learn_obj_cy) <= h * 0.06f && mn[0] >= g_vka_mm.learn_obj_icon_x - 64.f);
    if (!known && !(mx[0] >= w * 0.88f && bw >= w * 0.16f)) return 0;
    g_vka_mm.pass_obj_pill = 1; g_vka_mm.obj_pill_mn_x = mn[0]; g_vka_mm.obj_pill_cy = cy;
    g_vka_mm.pass_obj_hit = 1;
    vka_mm_add_bar_bounds(mn, mx);
    return 1;
}

static int vka_mm_obj_text(const float *mn, const float *mx, int32_t cnt) {
    if (!g_vka_mm.pass_obj_pill) return 0;
    float w = (float)g_vka_mm.pass_w, h = (float)g_vka_mm.pass_h;
    float bw = mx[0] - mn[0], bh = mx[1] - mn[1], cy = (mn[1] + mx[1]) * 0.5f;
    if (cnt < 12 || cnt > 1200 || mn[0] < w * 0.52f || mx[0] > w + 24.f) return 0;
    if (bw < h * 0.045f || bw > w * 0.44f || bh < h * 0.014f || bh > h * 0.14f || bw < bh * 1.3f) return 0;
    float icx = g_vka_mm.obj_icon_cx;
    int near_pill = g_vka_mm.pass_obj_pill && fabsf(cy - g_vka_mm.obj_pill_cy) <= h * 0.055f
        && mn[0] >= g_vka_mm.obj_pill_mn_x - 24.f;
    int near_icon = g_vka_mm.pass_obj_icon && fabsf(cy - g_vka_mm.obj_icon_cy) <= h * 0.055f
        && mn[0] >= icx - 12.f && mn[0] <= icx + h * 0.10f;
    if (!g_vka_mm.cand_obj_text || near_pill || near_icon) {
        g_vka_mm.cand_obj_text = 1; g_vka_mm.cand_text_mn_x = mn[0]; g_vka_mm.cand_text_cy = cy;
    }
    if (!near_pill && !near_icon) return 0;
    g_vka_mm.pass_obj_text = 1; g_vka_mm.pass_obj_hit = 1;
    vka_mm_add_bar_bounds(mn, mx);
    return 1;
}

static int vka_mm_obj_icon(const float *mn, const float *mx, int32_t cnt) {
    if (!g_vka_mm.pass_obj_pill) return 0;
    float w = (float)g_vka_mm.pass_w, h = (float)g_vka_mm.pass_h;
    float bw = mx[0] - mn[0], bh = mx[1] - mn[1], cy = (mn[1] + mx[1]) * 0.5f;
    float icx = (mn[0] + mx[0]) * 0.5f;
    if (cnt > 12 || mx[0] > w * 0.92f || bw < h * 0.004f || bw > h * 0.18f || bh < h * 0.004f || bh > h * 0.18f) return 0;
    if (fabsf(bw - bh) > fmaxf(8.f, bw * 0.35f)) return 0;
    int near_text = (g_vka_mm.pass_obj_text || g_vka_mm.cand_obj_text)
        && fabsf(cy - g_vka_mm.cand_text_cy) <= h * 0.06f
        && icx <= g_vka_mm.cand_text_mn_x + 36.f && icx >= g_vka_mm.cand_text_mn_x - h * 0.12f;
    int near_pill = g_vka_mm.pass_obj_pill && fabsf(cy - g_vka_mm.obj_pill_cy) <= h * 0.06f
        && icx >= g_vka_mm.obj_pill_mn_x - h * 0.06f && icx <= g_vka_mm.obj_pill_mn_x + h * 0.14f;
    int near_learn = g_vka_mm.obj_ttl > 0u && fabsf(cy - g_vka_mm.learn_obj_cy) <= h * 0.06f
        && fabsf(icx - g_vka_mm.learn_obj_icon_x) <= h * 0.08f;
    int near_icon = g_vka_mm.pass_obj_icon && fabsf(cy - g_vka_mm.obj_icon_cy) <= h * 0.06f
        && fabsf(icx - g_vka_mm.obj_icon_cx) <= h * 0.05f;
    // Once the bar's icon column is known, an icon-shaped sprite elsewhere on its row is not the bar's: the game draws the
    // same marker over the 3D world, and it crosses that row as the camera turns.
    if (g_vka_mm.obj_ttl > 0u && !near_learn && !near_text && !near_pill) return 0;
    if (bw >= h * 0.016f || near_text || near_pill) {
        if (!g_vka_mm.pass_obj_icon || bw < g_vka_mm.obj_icon_core_w) {
            g_vka_mm.obj_icon_core_w = bw; g_vka_mm.obj_icon_cx = icx; g_vka_mm.obj_icon_cy = cy;
        }
        g_vka_mm.pass_obj_icon = 1;
    }
    if (!near_text && !near_pill && !(near_icon && (g_vka_mm.pass_obj_pill || g_vka_mm.cand_obj_text))) return 0;
    if (cnt == 12 && g_vka_mm.pass_obj_pill && g_vka_mm.cur_tex) g_vka_mm.ring_tex = g_vka_mm.cur_tex;   // the bar's ring
    g_vka_mm.pass_obj_hit = 1;
    vka_mm_rebuild_obj_rect();
    return 1;
}

// DM_VK_MM_TRACE=<n> (diagnostic, live): every n-th frame, one log line per HUD-pass draw with its identity
// (shader keys, first sampled texture, stencil state), its resolved bounds and the capture decision.
// cls: x pre-filter, b no bounds, F opaque fullscreen, S stencil mask, M modal/masked, m minimap, l left HUD, o objective, - main.
// The texture the next classified draw samples first (its serial; 0: none). Set by vka_draw.c before
// vka_minimap_select_target.
static void vka_minimap_note_draw_tex(uint64_t serial) {
    g_vka_mm.cur_tex = serial;
}

static void vka_minimap_trace_blend(uint8_t srgb, uint8_t drgb, uint8_t op, uint8_t sa, uint8_t da, uint8_t opa) {
    g_vka_mm_tr.b_srgb = srgb; g_vka_mm_tr.b_drgb = drgb; g_vka_mm_tr.b_op = op;
    g_vka_mm_tr.b_sa = sa; g_vka_mm_tr.b_da = da; g_vka_mm_tr.b_opa = opa;
}

static void vka_minimap_trace_draw(uint64_t vsk, uint64_t fsk, const vka_img *t0, int ntex) {
    if (!g_vka_mm_tr.on || !g_vka_mm_tr.valid) return;
    (void)vsk; (void)fsk; (void)t0; (void)ntex;   // read only by the log line
    uint64_t kch = 0u; uint32_t koff = 0u, klen = 0u;
    (void)dm_ktgl_tag_get(g_vka_mm_tr.ua, &kch, &koff, &klen);
    g_vka_mm_tr.valid = 0;
    VLOG("mm trace f%llu d%u: cls %c vs %016llx fs %016llx cnt %d st %u ref %u bl %u m %x b %d %.0f,%.0f %.0f,%.0f tex %ux%u l%u s%llu n%d ubo %llx+%llu m%u kt %llx+%u/%u bf %u,%u,%u/%u,%u,%u fmt %u wid %u pid %u",
         (unsigned long long)vka_frame(), g_vka_mm_tr.seq++, g_vka_mm_tr.cls, (unsigned long long)vsk, (unsigned long long)fsk,
         g_vka_mm_tr.cnt, g_vka_mm_tr.stt, g_vka_mm_tr.sref, g_vka_mm_tr.blend, g_vka_mm_tr.mask, g_vka_mm_tr.hb,
         g_vka_mm_tr.mn[0], g_vka_mm_tr.mn[1], g_vka_mm_tr.mx[0], g_vka_mm_tr.mx[1],
         t0 ? t0->w : 0u, t0 ? t0->h : 0u, t0 ? t0->levels : 0u, (unsigned long long)(t0 ? t0->serial : 0u), ntex,
         (unsigned long long)g_vka_mm_tr.ua, (unsigned long long)g_vka_mm_tr.usz, g_vka_mm_tr.mbase, (unsigned long long)kch, koff, klen,
         g_vka_mm_tr.b_srgb, g_vka_mm_tr.b_drgb, g_vka_mm_tr.b_op, g_vka_mm_tr.b_sa, g_vka_mm_tr.b_da, g_vka_mm_tr.b_opa, (unsigned)g_vka_mm.hud_fmt, (unsigned)g_vka_mm_tr.wid, g_vka_mm.cur_pane_id);
}

static void vka_mm_clear_learned_state(void) {
    vka_mm_rect zero = {0, 0, 0u, 0u};
    g_vka_mm.mm_ttl = 0u; g_vka_mm.obj_ttl = 0u; g_vka_mm.lhud_ttl = 0u;
    if (g_vka_mm.alert_ttl || g_vka_mm.saw_alert) ++g_vka_mm.alert_epoch;
    g_vka_mm.hit_alert = zero; g_vka_mm.alert_ttl = 0; g_vka_mm.saw_alert = 0;
    if (g_vka_mm.pickup_ttl || g_vka_mm.saw_pickup) ++g_vka_mm.pickup_epoch;
    g_vka_mm.hit_pickup = zero; g_vka_mm.pickup_ttl = 0; g_vka_mm.saw_pickup = 0;
    if (g_vka_mm.currency_ttl || g_vka_mm.saw_currency) ++g_vka_mm.currency_epoch;
    g_vka_mm.hit_currency = zero; g_vka_mm.currency_ttl = 0; g_vka_mm.saw_currency = 0;
    for (int k = 0; k < VKA_FLY_STREAMS; k++) {
        if (g_vka_mm.fly_ttl[k] || g_vka_mm.saw_fly[k]) ++g_vka_mm.fly_epoch[k];
        g_vka_mm.hit_fly[k] = zero; g_vka_mm.fly_ttl[k] = 0; g_vka_mm.saw_fly[k] = 0;
    }
    g_vka_mm.air_seen = 0; g_vka_mm.air_prev = 0;
    g_vka_mm.hit_mm = zero; g_vka_mm.hit_obj = zero; g_vka_mm.prev_hit_obj = zero;
    g_vka_mm.learn_mm_w = 0u; g_vka_mm.learn_mm_h = 0u;
    g_vka_mm.learn_mm_cx = 0; g_vka_mm.learn_mm_cy = 0; g_vka_mm.learn_mm_half = 0;
    g_vka_mm.nwm_cur = 0; g_vka_mm.nwm_prev = 0;
    g_vka_mm.pass_lhud_top = 0; g_vka_mm.prev_lhud_top = 0;
}

static void vka_mm_mark_modal_band(void) {
    g_vka_mm.fr_modal = 1; g_vka_mm.pass_modal = 1; g_vka_mm.fr_menu_band = 1;
    vka_mm_clear_learned_state();
}

static void vka_mm_note_pass_overlays(float w, float h, const float *mn, const float *mx, uint32_t stt, uint32_t bl, int32_t cnt) {
    float bw = mx[0] - mn[0], bh = mx[1] - mn[1], cx = (mn[0] + mx[0]) * 0.5f, cy = (mn[1] + mx[1]) * 0.5f;
    // A blended quad over the whole pass (dim/fade) or a full-width menu header/footer band marks the pass modal.
    int fs_dim = stt == 0u && bl && cnt <= 6 && fabsf(mn[0]) <= 2.f && fabsf(mn[1]) <= 2.f
        && fabsf(mx[0] - w) <= 2.f && fabsf(mx[1] - h) <= 2.f;
    int menu_band = stt == 0u && bl && cnt <= 12 && mn[0] <= 2.f && mx[0] >= w - 2.f
        && bh >= h * 0.04f && bh <= h * 0.12f && (mn[1] <= 2.f || mx[1] >= h - 2.f);
    if (menu_band) {
        vka_mm_mark_modal_band();
    } else if (fs_dim) {
        g_vka_mm.fr_modal = 1; g_vka_mm.pass_modal = 1;
        vka_mm_clear_learned_state();
    }
    if (cnt >= 4 && bw >= w * 0.28f && bw <= w * 0.88f && bh >= h * 0.12f && bh <= h * 0.88f
            && fabsf(cx - w * 0.5f) < w * 0.16f && mn[1] < h * 0.66f && mx[1] > h * 0.20f) {
        // after HUD draws were captured in this pass, the panel stops capture of what follows it and no more
        if (g_vka_mm.pass_lhud_any || g_vka_mm.pass_mm_hit || g_vka_mm.pass_obj_hit) g_vka_mm.pass_modal_late = 1;
        else { g_vka_mm.fr_modal = 1; g_vka_mm.pass_modal = 1; }
    }
    if (cnt >= 4 && bw >= w * 0.34f && bw <= w * 0.88f && bh <= h * 0.45f && cy > h * 0.62f && fabsf(cx - w * 0.5f) < w * 0.18f)
        g_vka_mm.pass_dialog = 1;
}

static void vka_mm_grow_tagged_mm(const float *mn, const float *mx) {
    float x0 = mn[0] > 0.f ? mn[0] : 0.f, y0 = mn[1] > 0.f ? mn[1] : 0.f;
    float x1 = mx[0] < (float)g_vka_mm.pass_w ? mx[0] : (float)g_vka_mm.pass_w;
    float y1 = mx[1] < (float)g_vka_mm.pass_h ? mx[1] : (float)g_vka_mm.pass_h;
    if (x1 <= x0 || y1 <= y0) return;
    float nx0 = g_vka_mm.mm_tbox_init && g_vka_mm.mm_tbox[0] < x0 ? g_vka_mm.mm_tbox[0] : x0;
    float ny0 = g_vka_mm.mm_tbox_init && g_vka_mm.mm_tbox[1] < y0 ? g_vka_mm.mm_tbox[1] : y0;
    float nx1 = g_vka_mm.mm_tbox_init && g_vka_mm.mm_tbox[2] > x1 ? g_vka_mm.mm_tbox[2] : x1;
    float ny1 = g_vka_mm.mm_tbox_init && g_vka_mm.mm_tbox[3] > y1 ? g_vka_mm.mm_tbox[3] : y1;
    if (nx1 - nx0 > (float)VKA_MM_MAX_SIDE || ny1 - ny0 > (float)VKA_MM_MAX_SIDE) return;
    g_vka_mm.mm_tbox[0] = nx0; g_vka_mm.mm_tbox[1] = ny0;
    g_vka_mm.mm_tbox[2] = nx1; g_vka_mm.mm_tbox[3] = ny1;
    g_vka_mm.mm_tbox_init = 1;
    int32_t rx0 = (int32_t)floorf(nx0), ry0 = (int32_t)floorf(ny0);
    int32_t rx1 = (int32_t)ceilf(nx1), ry1 = (int32_t)ceilf(ny1);
    int32_t rw = rx1 - rx0 < (int32_t)VKA_MM_MIN_SIDE ? (int32_t)VKA_MM_MIN_SIDE : rx1 - rx0;
    int32_t rh = ry1 - ry0 < (int32_t)VKA_MM_MIN_SIDE ? (int32_t)VKA_MM_MIN_SIDE : ry1 - ry0;
    if (rw > (int32_t)g_vka_mm.pass_w) rw = (int32_t)g_vka_mm.pass_w;
    if (rh > (int32_t)g_vka_mm.pass_h) rh = (int32_t)g_vka_mm.pass_h;
    if (rx0 + rw > (int32_t)g_vka_mm.pass_w) rx0 = (int32_t)g_vka_mm.pass_w - rw;
    if (ry0 + rh > (int32_t)g_vka_mm.pass_h) ry0 = (int32_t)g_vka_mm.pass_h - rh;
    g_vka_mm.hit_mm = (vka_mm_rect){rx0, ry0, (uint32_t)rw, (uint32_t)rh};
    g_vka_mm.pass_mm_hit = 1;
}

static int vka_mm_tagged_mm(
    VkCommandBuffer cb, int32_t cnt, uint32_t stt, uint32_t c0_mask,
    int hb, const float *mn, const float *mx) {
    float w = (float)g_vka_mm.pass_w, h = (float)g_vka_mm.pass_h;
    int can_box = hb && cnt <= 12 && !vka_mm_is_center_reset(mn, mx, w)
        && (mx[0] - mn[0]) <= w * 0.30f && (mx[1] - mn[1]) <= h * 0.50f;
    if (stt != 0u && (c0_mask & 0xfu) == 0u) {
        g_vka_mm_tr.cls = 'S';
        if (can_box) vka_mm_fit_square(mn, mx, 1);
        return vka_mm_mask_target(cb);
    }
    if (!hb) return vka_mm_switch_target(cb, 0);
    if (vka_mm_is_center_reset(mn, mx, w)) {
        if ((mx[0] - mn[0]) < 0.9f && (mx[1] - mn[1]) < 0.9f) {
            g_vka_mm_tr.cls = 'm';
            if (vka_mm_cls_mode('m') != VKA_MM_ON_FIRST) {
                g_vka_mm.skip_cur_draw = 1;
                return 0;
            }
            return vka_mm_switch_target(cb, 0);
        }
        return -1;
    }
    if (can_box) {
        if (cnt <= 6) vka_mm_fit_square(mn, mx, 1);
        float bw = mx[0] - mn[0], bh = mx[1] - mn[1];
        if (stt == 0u && cnt == 12 && g_vka_mm.cur_tex && !g_vka_mm.ring_tex
                && fabsf(bw - bh) <= fmaxf(8.f, bw * 0.20f) && bw <= 170.f * (h / 1080.f)) {
            g_vka_mm.ring_tex = g_vka_mm.cur_tex;
        }
    }
    if (!g_vka_mm.pass_mm_hit && g_vka_mm.hit_mm.w >= VKA_MM_MIN_SIDE
            && g_vka_mm.learn_mm_w == g_vka_mm.pass_w && g_vka_mm.learn_mm_h == g_vka_mm.pass_h) {
        g_vka_mm.pass_mm_hit = 1; g_vka_mm.pass_mm_square = 1;
    }
    if (!g_vka_mm.pass_mm_square && can_box) vka_mm_grow_tagged_mm(mn, mx);
    const vka_mm_rect *mr = &g_vka_mm.hit_mm;
    int in_mm = g_vka_mm.pass_mm_hit && mr->w >= VKA_MM_MIN_SIDE
        && mx[0] >= (float)mr->x - 16.f && mn[0] <= (float)(mr->x + (int32_t)mr->w) + 16.f
        && mx[1] >= (float)mr->y - 16.f && mn[1] <= (float)(mr->y + (int32_t)mr->h) + 16.f;
    if (!in_mm) return -1;
    g_vka_mm_tr.cls = 'm';
    g_vka_mm.mm_open = 1;
    g_vka_mm.pass_mm_tagged = 1;
    return vka_mm_switch_target(cb, 1);
}

static int vka_mm_tagged_obj(
    VkCommandBuffer cb, int32_t cnt, int hb, const float *mn, const float *mx) {
    float w = (float)g_vka_mm.pass_w, h = (float)g_vka_mm.pass_h;
    if (!hb) return vka_mm_switch_target(cb, 0);
    if (vka_mm_is_center_reset(mn, mx, w) || mx[0] <= 0.f || mn[0] >= w || mx[1] <= 0.f || mn[1] >= h) return -1;
    float bw = mx[0] - mn[0], bh = mx[1] - mn[1], cy = (mn[1] + mx[1]) * 0.5f;
    if (cnt == 12 && fabsf(bw - bh) <= fmaxf(8.f, bw * 0.20f) && bw <= h * 0.26f) {
        if (bw <= 170.f * (h / 1080.f) && g_vka_mm.cur_tex) g_vka_mm.ring_tex = g_vka_mm.cur_tex;
        if (!g_vka_mm.pass_obj_hit && g_vka_mm.hit_obj.w < 64u) return -1;
        g_vka_mm_tr.cls = 'o'; g_vka_mm.pass_obj_hit = 1; g_vka_mm.pass_obj_tagged = 1;
        return vka_mm_switch_target(cb, 1);
    }
    float ux0 = g_vka_mm.obj_bounds_init && g_vka_mm.obj_umin_x < mn[0] ? g_vka_mm.obj_umin_x : mn[0];
    float ux1 = g_vka_mm.obj_bounds_init && g_vka_mm.obj_umax_x > mx[0] ? g_vka_mm.obj_umax_x : mx[0];
    float uy0 = g_vka_mm.obj_bounds_init && g_vka_mm.obj_umin_y < mn[1] ? g_vka_mm.obj_umin_y : mn[1];
    float uy1 = g_vka_mm.obj_bounds_init && g_vka_mm.obj_umax_y > mx[1] ? g_vka_mm.obj_umax_y : mx[1];
    if ((ux1 - ux0) > (float)(VKA_OBJ_MAX_W - 32u) || (uy1 - uy0) > (float)(VKA_OBJ_MAX_H - 24u)) return -1;
    g_vka_mm_tr.cls = 'o';
    g_vka_mm.pass_obj_hit = 1;
    g_vka_mm.pass_obj_tagged = 1;
    if (!vka_mm_obj_pill(mn, mx, cnt) && !vka_mm_obj_text(mn, mx, cnt)
            && !(cnt <= 6 && vka_mm_obj_icon(mn, mx, cnt))) {
        if (!g_vka_mm.pass_obj_pill && bw >= w * 0.12f && cnt <= 36) {
            g_vka_mm.pass_obj_pill = 1; g_vka_mm.obj_pill_mn_x = mn[0]; g_vka_mm.obj_pill_cy = cy;
        } else if (!g_vka_mm.obj_bounds_init && !g_vka_mm.pass_obj_pill) {
            g_vka_mm.obj_pill_mn_x = mn[0]; g_vka_mm.obj_pill_cy = cy;
        }
        vka_mm_add_bar_bounds(mn, mx);
    }
    return vka_mm_switch_target(cb, 1);
}

/* The left-HUD family of a tagged widget, or -1. Families are packed as separate atlas bands. */
static int vka_mm_lhud_family(uint8_t wid) {
    switch (wid) {
    case KTGL_WID_HEARTS: case KTGL_WID_GAUGE: case KTGL_WID_BATTERIES: case KTGL_WID_LEFT_OTHER: case KTGL_WID_ITEMS: return 0;
    case KTGL_WID_ALLIES: return 1;
    case KTGL_WID_COMBO: return 2;
    case KTGL_WID_BTN_GUIDE: return 3;
    case KTGL_WID_KO_COUNT: return VKA_LHUD_FAM_KO;
    default: return -1;
    }
}

/* Total atlas height if family f's rect became r (others as they are). */
static float vka_mm_lhud_atlas_h(int f, const float *r) {
    float total = 0.f;
    int n = 0;
    for (int k = 0; k < VKA_LHUD_FAMILIES; k++) {
        const float *q = k == f ? r : g_vka_mm.lfam[k];
        if (k != f && !g_vka_mm.lfam_on[k]) continue;
        total += ceilf(q[3]) - floorf(q[1]);
        n++;
    }
    return total + (float)(n > 0 ? n - 1 : 0) * (float)VKA_LHUD_ATLAS_GAP;
}

/* A tagged left-HUD draw: grows its family's source rect (never a screen-area strip) and goes to the atlas.
 * A family that would outgrow the atlas keeps the draw on the game screen. */
static int vka_mm_tagged_lhud(VkCommandBuffer cb, uint8_t wid, int hb, const float *mn, const float *mx) {
    if (!hb) return vka_mm_switch_target(cb, 0);
    int f = vka_mm_lhud_family(wid);
    if (f < 0) return -1;
    if (g_vka_mm.cur_wid_bg) {
        g_vka_mm_tr.cls = 'l';
        if (vka_mm_cls_mode('l') != VKA_MM_ON_FIRST) {
            g_vka_mm.skip_cur_draw = 1;
            return 0;
        }
        return vka_mm_switch_target(cb, 0);
    }
    float l = fmaxf(0.f, mn[0]), t = fmaxf(0.f, mn[1]);
    float r = fminf(mx[0], (float)g_vka_mm.pass_w), b = fminf(mx[1], (float)g_vka_mm.pass_h);
    /* Only the on-screen part of a draw of at least 2 px grows its family; an off-screen or degenerate draw still
     * routes, so a family sliding in from the edge never splits across the screens. */
    if (r - l >= 2.f && b - t >= 2.f) {
        float u[4] = {l, t, r, b};
        if (g_vka_mm.lfam_on[f]) {
            const float *q = g_vka_mm.lfam[f];
            u[0] = fminf(u[0], q[0]); u[1] = fminf(u[1], q[1]); u[2] = fmaxf(u[2], q[2]); u[3] = fmaxf(u[3], q[3]);
        }
        if (ceilf(u[2]) - floorf(u[0]) > (float)VKA_LHUD_MAX_W
                || vka_mm_lhud_atlas_h(f, u) > (float)VKA_LHUD_MAX_H) return -1;
        memcpy(g_vka_mm.lfam[f], u, sizeof u);
        g_vka_mm.lfam_on[f] = 1;
    }
    g_vka_mm_tr.cls = 'l';
    g_vka_mm.pass_lhud_any = 1;
    g_vka_mm.pass_lhud_top = 1;
    g_vka_mm.pass_lhud_tagged = 1;
    vka_mm_mask_add(&g_vka_mm.lhud, mn, mx, (uint8_t)(f + 1));
    return vka_mm_switch_target(cb, 1);
}

static void vka_mm_note_tagged_menu(
    float w, float h, const float *mn, const float *mx, uint32_t stt, uint32_t bl, int32_t cnt) {
    vka_mm_note_pass_overlays(w, h, mn, mx, stt, bl, cnt);
    if (stt != 0u || cnt < 4) return;
    float bw = mx[0] - mn[0], bh = mx[1] - mn[1];
    int inset_band = bw >= w * 0.55f && bh >= h * 0.03f && bh <= h * 0.18f
        && (mn[1] <= h * 0.12f || mx[1] >= h * 0.88f);
    int menu_panel = bw >= w * 0.22f && bh >= h * 0.25f;
    if (inset_band || menu_panel) vka_mm_mark_modal_band();
}

static int vka_mm_grow_overlay(vka_mm_rect *crop, vka_mm_stream *stream,
        int max_w, int max_h, const float *mn, const float *mx) {
    /* A sub-2px draw (an RT composite pass reports 0..1) has nothing to crop; it must not stretch the crop. */
    if (mx[0] - mn[0] < 2.f || mx[1] - mn[1] < 2.f) return vka_mm_ensure_stream_ring(stream);
    float left = fmaxf(0.f, mn[0]), top = fmaxf(0.f, mn[1]);
    float right = fminf(mx[0], (float)g_vka_mm.pass_w);
    float bottom = fminf(mx[1], (float)g_vka_mm.pass_h);
    if (!(right > left && bottom > top)) return 0;
    int x = (int)floorf(left), y = (int)floorf(top);
    int x1 = (int)ceilf(right), y1 = (int)ceilf(bottom);
    if (crop->w) {
        if (crop->x < x) x = crop->x;
        if (crop->y < y) y = crop->y;
        if (crop->x + (int)crop->w > x1) x1 = crop->x + (int)crop->w;
        if (crop->y + (int)crop->h > y1) y1 = crop->y + (int)crop->h;
    }
    if (x1 - x > max_w || y1 - y > max_h || !vka_mm_ensure_stream_ring(stream)) return 0;
    *crop = (vka_mm_rect){x, y, (uint32_t)(x1 - x), (uint32_t)(y1 - y)};
    return 1;
}

/* Connector pixels share the map attachment. Only the external label
 * gets a second readback, leaving the learned square and its scale intact. */
static int vka_mm_callout(VkCommandBuffer cb, uint8_t wid, int hb, const float *mn, const float *mx) {
    if (!g_vka_mm.pass_mm_hit || !hb) return -1;
    if (wid == KTGL_WID_MM_LABEL && vka_mm_cls_mode('m') == VKA_MM_ON_SECOND
            && !vka_mm_grow_overlay(&g_vka_mm.hit_alert, &g_vka_mm.alert, 640, 256, mn, mx)) return -1;
    if (wid == KTGL_WID_MM_LABEL) vka_mm_mask_add(&g_vka_mm.alert, mn, mx, 0u);
    g_vka_mm_tr.cls = 'm';
    return vka_mm_switch_target(cb, 1);
}

static int vka_mm_pickup(VkCommandBuffer cb, uint8_t wid, int hb, const float *mn, const float *mx) {
    int currency = wid == KTGL_WID_CURRENCY;
    vka_mm_rect *crop = currency ? &g_vka_mm.hit_currency : &g_vka_mm.hit_pickup;
    vka_mm_stream *stream = currency ? &g_vka_mm.currency : &g_vka_mm.pickup;
    int max_w = currency ? VKA_CURRENCY_MAX_W : VKA_PICKUP_MAX_W;
    int max_h = currency ? VKA_CURRENCY_MAX_H : VKA_PICKUP_MAX_H;
    if (vka_mm_cls_mode('p') == VKA_MM_ON_SECOND && (!hb
            || !vka_mm_grow_overlay(crop, stream, max_w, max_h, mn, mx))) return -1;
    vka_mm_mask_add(stream, mn, mx, 0u);
    g_vka_mm_tr.cls = 'p';
    return vka_mm_switch_target(cb, 1);
}

/* Flight stream for a tagged draw, or -1. Weapon batteries follow the weapon
 * panels while a flight panel was drawn in this or the previous frame. */
static int vka_mm_fly_index(uint8_t wid) {
    if (wid == KTGL_WID_AIR) return 0;
    if (wid == KTGL_WID_BATTERIES) return (g_vka_mm.air_seen || g_vka_mm.air_prev) ? 0 : -1;
    if (wid == KTGL_WID_GEAR) return 1;
    if (wid == KTGL_WID_AIR_KEYS) return 2;
    if (wid == KTGL_WID_SPEECH) return 3;
    if (wid == KTGL_WID_BALLOON) return 4;
    return -1;
}

static int vka_mm_fly(VkCommandBuffer cb, int k, int hb, const float *mn, const float *mx) {
    char cls = k >= 3 ? 't' : 'a';
    if (vka_mm_cls_mode(cls) == VKA_MM_ON_SECOND && (!hb
            || !vka_mm_grow_overlay(&g_vka_mm.hit_fly[k], &g_vka_mm.fly[k],
                k_vka_fly_max[k][0], k_vka_fly_max[k][1], mn, mx))) return -1;
    vka_mm_mask_add(&g_vka_mm.fly[k], mn, mx, 0u);
    g_vka_mm_tr.cls = cls;
    return vka_mm_switch_target(cb, 1);
}

static int vka_mm_select_tagged(
    VkCommandBuffer cb, uint8_t wid, uint8_t dest, int32_t cnt, uint32_t stt,
    uint32_t c0_mask, uint32_t blend_en, int hb, const float *mn, const float *mx) {
    if (wid == KTGL_WID_AIR) g_vka_mm.air_seen = 1;
    int fk = vka_mm_fly_index(wid);
    if (fk >= 0 && !g_vka_mm.pass_opaque_fs && !g_vka_mm.pass_modal && !g_vka_mm.pass_modal_late
            && !g_vka_mm.cur_wid_bg) {
        return vka_mm_fly(cb, fk, hb, mn, mx);
    }
    if (dest == KTGL_DEST_TOP) {
        if (hb && (c0_mask & 0xfu) != 0u && wid == KTGL_WID_MENU) {
            vka_mm_note_tagged_menu((float)g_vka_mm.pass_w, (float)g_vka_mm.pass_h, mn, mx, stt, blend_en, cnt);
        }
        g_vka_mm_tr.cls = g_vka_mm.pass_modal ? 'M' : '-';
        return vka_mm_switch_target(cb, 0);
    }
    if (g_vka_mm.pass_opaque_fs || g_vka_mm.pass_modal || g_vka_mm.pass_modal_late
            || (stt == 0u && (c0_mask & 0xfu) == 0u)) {
        g_vka_mm_tr.cls = 'M';
        return vka_mm_switch_target(cb, 0);
    }
    if (dest == KTGL_DEST_HIDE) {
        g_vka_mm_tr.cls = 'h';
        g_vka_mm.skip_cur_draw = 1;
        return 0;
    }
    if (wid == KTGL_WID_PICKUP || wid == KTGL_WID_CURRENCY) return vka_mm_pickup(cb, wid, hb, mn, mx);
    if (dest == KTGL_DEST_MM && (wid == KTGL_WID_MM_LABEL || wid == KTGL_WID_MM_LINK))
        return vka_mm_callout(cb, wid, hb, mn, mx);
    if (dest == KTGL_DEST_MM) return vka_mm_tagged_mm(cb, cnt, stt, c0_mask, hb, mn, mx);
    if (dest == KTGL_DEST_OBJ) {
        int routed = vka_mm_tagged_obj(cb, cnt, hb, mn, mx);
        if (routed >= 0 && wid == KTGL_WID_ESCORT_HP && hb && g_vka_mm_tr.cls == 'o') {
            g_vka_mm.escort_anchor_valid = 1;
            g_vka_mm.escort_anchor_y = (mn[1] + mx[1]) * 0.5f;
        }
        return routed;
    }
    return vka_mm_tagged_lhud(cb, wid, hb, mn, mx);
}

static int vka_minimap_select_target(
    VkCommandBuffer cb, const vka_dstate *d, uint32_t vin_mask, const p_draw *dw, const p_draw_idx *di,
    int mesh, uint64_t ind, uint32_t stt, uint32_t dt, uint32_t c0_mask, uint32_t blend_en) {
    g_vka_mm.skip_cur_draw = 0;
    if (!g_vka_mm.in_hud_pass) return 0;
    uint8_t wid = g_vka_mm.cur_wid;
    int32_t cnt = dw ? dw->count : (di ? di->count : 0);
    /* The stream selector needs the class even with tracing off. */
    g_vka_mm_tr.cls = 'x'; g_vka_mm_tr.wid = wid;
    if (g_vka_mm_tr.on) {
        g_vka_mm_tr.valid = 1; g_vka_mm_tr.hb = 0;
        g_vka_mm_tr.ua = 0u; g_vka_mm_tr.usz = 0u; g_vka_mm_tr.mbase = 0u;
        g_vka_mm_tr.cnt = cnt; g_vka_mm_tr.stt = stt;
        g_vka_mm_tr.sref = d->st_ref[0]; g_vka_mm_tr.blend = blend_en; g_vka_mm_tr.mask = c0_mask;
    }
    if (g_vka_mm.fgui_pending && (mesh || ind || dt != 0u || d->nattr < 1)) vka_mm_fgui_capture(cb);
    if (mesh || ind || dt != 0u || d->nattr < 1) return g_vka_mm.pass_mm_on ? vka_mm_switch_target(cb, 0) : 0;
    float mn[2] = {0}, mx[2] = {0};
    int hb = cnt >= 3 && cnt <= 4096 && vka_mm_attr_xy_bounds(d, vin_mask, dw, di, cnt, mn, mx);
    if (hb) {
        float w = (float)g_vka_mm.pass_w, h = (float)g_vka_mm.pass_h, bw = mx[0] - mn[0], bh = mx[1] - mn[1];
        g_vka_mm_tr.cls = '-';
        if (g_vka_mm_tr.on) {
            g_vka_mm_tr.hb = 1;
            g_vka_mm_tr.mn[0] = mn[0]; g_vka_mm_tr.mn[1] = mn[1];
            g_vka_mm_tr.mx[0] = mx[0]; g_vka_mm_tr.mx[1] = mx[1];
        }
        if (stt == 0u && !blend_en && cnt <= 6
                && ((bw >= w * 0.90f && bh >= h * 0.90f)
                    || (mn[0] <= -0.95f && mx[0] >= 0.95f && mn[1] <= -0.95f && mx[1] >= 0.95f))) {
            g_vka_mm.pass_opaque_fs = 1; g_vka_mm_tr.cls = 'F';
            g_vka_mm.stale_wid = g_vka_mm.cur_wid;   /* an id set before the HUD starts is not a HUD widget's */
            g_vka_mm.fgui_pending = vka_fgui_wanted();   /* the frame's picture is composed: its snapshot at the next draw, or at the pass's end */
            return g_vka_mm.pass_mm_on ? vka_mm_switch_target(cb, 0) : 0;
        }
    } else {
        g_vka_mm_tr.cls = 'b';
    }
    if (g_vka_mm.fgui_pending) vka_mm_fgui_capture(cb);
    if (!g_vka_mm.pass_mm_on) return 0;   /* frame generation alone: no HUD routing */
    if (g_vka_mm.stale_wid) {
        if (wid == g_vka_mm.stale_wid) wid = 0u;
        else g_vka_mm.stale_wid = 0u;
    }
    if (wid != 0u) g_vka_mm.fr_wid_seen = 1;
    uint8_t route = (wid == KTGL_WID_MM_LABEL || wid == KTGL_WID_MM_LINK) ? KTGL_WID_MINIMAP
        : (wid == KTGL_WID_PICKUP || wid == KTGL_WID_CURRENCY) ? KTGL_WID_ITEMS
        : (wid == KTGL_WID_AIR || wid == KTGL_WID_GEAR || wid == KTGL_WID_AIR_KEYS) ? KTGL_WID_BATTERIES
        : wid == KTGL_WID_ESCORT_HP ? KTGL_WID_OBJECTIVE
        : wid == KTGL_WID_BALLOON ? KTGL_WID_SPEECH
        : wid == KTGL_WID_BANNER ? KTGL_WID_WORLD_MARKER : wid;   /* the banner stays on the game screen */
    uint8_t dest = route ? vka_mm_wid_dest(route) : KTGL_DEST_FALLBACK;
    if (dest != KTGL_DEST_FALLBACK) {
        int rc = vka_mm_select_tagged(cb, wid, dest, cnt, stt, c0_mask, blend_en, hb, mn, mx);
        if (rc >= 0) return rc;
        /* A crop miss never changes the source's stream. Keep the original
         * visible when the selected stream cannot represent the draw. */
        g_vka_mm_tr.cls = '-';
        return vka_mm_switch_target(cb, 0);
    }
    if (!hb) return vka_mm_switch_target(cb, 0);
    /* Routing is by draw source only: a draw without a widget id stays on the game screen. It still feeds the
     * modal-pass detector, so a menu drawn from untagged panes keeps tagged HUD on the game screen too. When the
     * tagger is off or the build is unsupported, every draw lands here and the whole HUD stays where the game drew it. */
    if ((c0_mask & 0xfu) != 0u) {
        vka_mm_note_pass_overlays((float)g_vka_mm.pass_w, (float)g_vka_mm.pass_h, mn, mx, stt, blend_en, cnt);
    }
    g_vka_mm_tr.cls = g_vka_mm.pass_modal ? 'M' : '-';
    return vka_mm_switch_target(cb, 0);
}

static int vka_minimap_want_ui_tex(void) {
    return g_vka_mm.in_hud_pass && !g_vka_mm.pass_opaque_fs && !g_vka_mm.pass_modal
        && atomic_load_explicit(&g_vka_mm.ui_want, memory_order_relaxed) == 1;
}

static int vka_mm_ui_seen(uint64_t serial) {
    for (int i = 0; i < g_vka_mm.ui_seen_n; i++) if (g_vka_mm.ui_seen[i] == serial) return 1;
    return 0;
}

static void vka_minimap_note_fs_tex(vka_img *im, uint32_t dt) {
    if (!vka_minimap_want_ui_tex() || dt != 0u || !im || !im->img || im->gpu_owned) return;
    if (im->img == g_vka_mm.pass_im || im->layers != 1u || im->samples != 1u || im->depth > 1u) return;
    if (im->aspect != VK_IMAGE_ASPECT_COLOR_BIT || !(im->usage & VK_IMAGE_USAGE_TRANSFER_SRC_BIT)) return;
    if (im->w < 128u || im->h < 128u || im->w > 2048u || im->h > 2048u) return;
    if ((im->w == g_vka_mm.pass_w && im->h == g_vka_mm.pass_h)
            || (im->w == 1280u && im->h == 720u) || (im->w == 1920u && im->h == 1080u)) return;
    if (!vka_mm_is_color4_fmt(im->f.vk) || vka_mm_ui_seen(im->serial)) return;
    VkFormatProperties fp;
    vk.vkGetPhysicalDeviceFormatProperties(V.pd, im->f.vk, &fp);
    if (!(fp.optimalTilingFeatures & VK_FORMAT_FEATURE_BLIT_SRC_BIT)) return;
    int score = (im->w == im->h ? 20 : 5) + (im->w >= 512u && im->h >= 512u ? 20 : (im->w >= 256u ? 10 : 0));
    if (score > g_vka_mm.ui_cand.score) {
        g_vka_mm.ui_cand = (vka_ui_cand){im->img, im->w, im->h, im->f.vk, im->serial, score};
    }
}

static void vka_mm_stream_stage(vka_mm_stream *st, VkCommandBuffer cb, const vka_mm_rect *r) {
    // The HUD of one frame is recorded over several render passes: every pass end stages again into the same slot,
    // so the copy that is read back is the last one, taken after the frame's final HUD draw (the first held only a prefix).
    if (atomic_load_explicit(&st->pending_valid, memory_order_acquire)) return;
    VkDeviceSize need = (VkDeviceSize)r->w * r->h * 4u;
    if ((g_vka_mm.frame_counter & 1u) != 0u || !r->w || !r->h || need > st->slot_bytes) return;
    if (!g_vka_mm.hud_ready || !vka_mm_ensure_stream_ring(st)) return;
    vka_barrier(cb);
    vka_mm_slot *dst = &st->slot[st->write_slot];
    VkBufferImageCopy rg = {
        .bufferOffset = 0, .imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u},
        .imageOffset = {r->x, r->y, 0}, .imageExtent = {r->w, r->h, 1u}
    };
    vk.vkCmdCopyImageToBuffer(cb, g_vka_mm.hud_img, VK_IMAGE_LAYOUT_GENERAL, dst->buf, 1u, &rg);
    VkBufferMemoryBarrier bb = {
        VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER,
        .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT, .dstAccessMask = VK_ACCESS_HOST_READ_BIT,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .buffer = dst->buf, .offset = 0, .size = need
    };
    vk.vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0u, 0u, NULL, 1u, &bb, 0u, NULL);
    st->wrote_in_frame = 1; st->write_w = r->w; st->write_h = r->h; st->write_fmt = g_vka_mm.hud_fmt;
    if (st->mask_on) {
        int s = st->write_slot;
        st->slot_mask_n[s] = st->mask_n;
        memcpy(st->slot_mask_r[s], st->mask_r, sizeof st->mask_r[0] * (size_t)st->mask_n);
        st->slot_crop_x[s] = r->x; st->slot_crop_y[s] = r->y;
    }
}

/* Copy each left-HUD family's source rect into its own band of the atlas buffer, top to bottom. */
static void vka_mm_stage_lhud_atlas(VkCommandBuffer cb) {
    vka_mm_stream *st = &g_vka_mm.lhud;
    if (atomic_load_explicit(&st->pending_valid, memory_order_acquire)) return;
    if ((g_vka_mm.frame_counter & 1u) != 0u || !g_vka_mm.hud_ready || !vka_mm_ensure_stream_ring(st)) return;
    VkBufferImageCopy rg[VKA_LHUD_FAMILIES];
    int32_t tab[VKA_LHUD_FAMILIES][6];
    uint32_t aw = 0u, ah = 0u;
    int n = 0;
    for (int k = 0; k < VKA_LHUD_FAMILIES; k++) {
        if (!g_vka_mm.lfam_on[k]) continue;
        const float *q = g_vka_mm.lfam[k];
        int32_t x = (int32_t)floorf(q[0]), y = (int32_t)floorf(q[1]);
        uint32_t w = (uint32_t)(ceilf(q[2]) - (float)x), h = (uint32_t)(ceilf(q[3]) - (float)y);
        if (!w || !h) continue;
        tab[n][0] = k; tab[n][1] = x; tab[n][2] = y; tab[n][3] = (int32_t)w; tab[n][4] = (int32_t)h;
        tab[n][5] = (int32_t)(ah ? ah + VKA_LHUD_ATLAS_GAP : 0u);
        ah = (uint32_t)tab[n][5] + h;
        if (w > aw) aw = w;
        n++;
    }
    aw = (aw + 3u) & ~3u;
    if (!n || aw > VKA_LHUD_MAX_W || ah > VKA_LHUD_MAX_H || (VkDeviceSize)aw * ah * 4u > st->slot_bytes) return;
    for (int i = 0; i < n; i++) {
        rg[i] = (VkBufferImageCopy){
            .bufferOffset = (VkDeviceSize)tab[i][5] * aw * 4u, .bufferRowLength = aw, .bufferImageHeight = 0u,
            .imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u},
            .imageOffset = {tab[i][1], tab[i][2], 0}, .imageExtent = {(uint32_t)tab[i][3], (uint32_t)tab[i][4], 1u}
        };
    }
    vka_barrier(cb);
    vka_mm_slot *dst = &st->slot[st->write_slot];
    vk.vkCmdCopyImageToBuffer(cb, g_vka_mm.hud_img, VK_IMAGE_LAYOUT_GENERAL, dst->buf, (uint32_t)n, rg);
    VkBufferMemoryBarrier bb = {
        VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER,
        .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT, .dstAccessMask = VK_ACCESS_HOST_READ_BIT,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .buffer = dst->buf, .offset = 0, .size = (VkDeviceSize)aw * ah * 4u
    };
    vk.vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0u, 0u, NULL, 1u, &bb, 0u, NULL);
    int s = st->write_slot;
    st->wrote_in_frame = 1; st->write_w = aw; st->write_h = ah; st->write_fmt = g_vka_mm.hud_fmt;
    memcpy(g_vka_mm.lhud_tab[s], tab, sizeof tab[0] * (size_t)n);
    g_vka_mm.lhud_tab_n[s] = n;
    g_vka_mm.lhud_tab_h[s] = g_vka_mm.pass_h;
    st->slot_mask_n[s] = st->mask_n;
    memcpy(st->slot_mask_r[s], st->mask_r, sizeof st->mask_r[0] * (size_t)st->mask_n);
    memcpy(st->slot_mask_tag[s], st->mask_tag, (size_t)st->mask_n);
}

/* Clear every atlas pixel that is not inside one of its own family's draw rects (rows flipped when flip). */
static void vka_mm_apply_atlas_mask(uint8_t *px, uint32_t w, uint32_t h, int flip, const int32_t (*tab)[6], int nt,
                                    const int16_t (*rects)[4], const uint8_t *tags, int nr) {
    static uint8_t cov[VKA_MM_MASK_MAX_W];
    if (!px || w == 0u || w > VKA_MM_MASK_MAX_W || nt < 0 || nt > VKA_LHUD_FAMILIES || nr < 0 || nr > VKA_MM_MASK_RECTS) return;
    for (uint32_t row = 0; row < h; row++) {
        int32_t b = (int32_t)(flip ? (h - 1u - row) : row);
        memset(cov, 0, w);
        for (int f = 0; f < nt; f++) {
            if (b < tab[f][5] || b >= tab[f][5] + tab[f][4]) continue;
            int32_t iy = tab[f][2] + (b - tab[f][5]);
            for (int k = 0; k < nr; k++) {
                if (tags[k] != (uint8_t)(tab[f][0] + 1) || iy < rects[k][1] || iy >= rects[k][3]) continue;
                int32_t a = rects[k][0] - tab[f][1], z = rects[k][2] - tab[f][1];
                if (a < 0) a = 0;
                if (z > tab[f][3]) z = tab[f][3];
                if (z > (int32_t)w) z = (int32_t)w;
                if (z > a) memset(cov + a, 1, (size_t)(z - a));
            }
            break;
        }
        uint8_t *d = px + (size_t)row * w * 4u;
        for (uint32_t x = 0; x < w; x++) if (!cov[x]) memset(d + (size_t)x * 4u, 0, 4u);
    }
}

static int vka_mm_ensure_ui(VkCommandBuffer cb) {
    if (g_vka_mm.ui_ready) return 1;
    if (g_vka_mm.ui_failed) return 0;
    VkFormatProperties fp;
    vk.vkGetPhysicalDeviceFormatProperties(V.pd, VK_FORMAT_R8G8B8A8_UNORM, &fp);
    if (!(fp.optimalTilingFeatures & VK_FORMAT_FEATURE_BLIT_DST_BIT)
            || !vka_mm_alloc_slot(&g_vka_mm.ui_slot, VKA_UI_BUF_BYTES)
            || !vka_mm_create_img(cb, VKA_UI_TEX_SIDE, VKA_UI_TEX_SIDE, VK_FORMAT_R8G8B8A8_UNORM,
                    VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
                    &g_vka_mm.ui_img, &g_vka_mm.ui_mem)) {
        vka_mm_free_slot(&g_vka_mm.ui_slot); g_vka_mm.ui_failed = 1; return 0;
    }
    g_vka_mm.ui_ready = 1; return 1;
}

static void vka_mm_stage_ui_tex(VkCommandBuffer cb) {
    vka_ui_cand *c = &g_vka_mm.ui_cand;
    if (!c->img || !vka_mm_ensure_ui(cb)) return;
    vka_barrier(cb);
    VkImageBlit bl = {
        .srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1},
        .srcOffsets = {{0, 0, 0}, {(int32_t)c->w, (int32_t)c->h, 1}},
        .dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1},
        .dstOffsets = {{0, 0, 0}, {(int32_t)VKA_UI_TEX_SIDE, (int32_t)VKA_UI_TEX_SIDE, 1}},
    };
    vk.vkCmdBlitImage(cb, c->img, VK_IMAGE_LAYOUT_GENERAL, g_vka_mm.ui_img, VK_IMAGE_LAYOUT_GENERAL, 1, &bl, VK_FILTER_LINEAR);
    vka_barrier(cb);
    VkBufferImageCopy rg = {
        .imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1},
        .imageExtent = {VKA_UI_TEX_SIDE, VKA_UI_TEX_SIDE, 1}
    };
    vk.vkCmdCopyImageToBuffer(cb, g_vka_mm.ui_img, VK_IMAGE_LAYOUT_GENERAL, g_vka_mm.ui_slot.buf, 1, &rg);
    VkBufferMemoryBarrier bb = {
        VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER,
        .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT, .dstAccessMask = VK_ACCESS_HOST_READ_BIT,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .buffer = g_vka_mm.ui_slot.buf, .offset = 0, .size = VKA_UI_BUF_BYTES
    };
    vk.vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 0, NULL, 1, &bb, 0, NULL);
    g_vka_mm.ui_wrote_frame = 1;
    g_vka_mm.ui_seen[g_vka_mm.ui_seen_pos] = c->serial;
    g_vka_mm.ui_seen_pos = (g_vka_mm.ui_seen_pos + 1) & 7;
    if (g_vka_mm.ui_seen_n < 8) g_vka_mm.ui_seen_n++;
    atomic_store_explicit(&g_vka_mm.ui_want, 2, memory_order_release);
}

/* The escort card's text and pulsing icon can change their draw bounds even
 * while the card is stationary. Its health strip is a stable vertical anchor. */
static void vka_mm_fit_escort_rect(void) {
    if (!g_vka_mm.escort_anchor_valid || !g_vka_mm.obj_bounds_init) return;
    float h = (float)g_vka_mm.pass_h;
    uint32_t w = (uint32_t)lrintf(h * 0.55f);
    uint32_t height = (uint32_t)lrintf(h * 0.22f);
    if (w > VKA_OBJ_MAX_W) w = VKA_OBJ_MAX_W;
    if (w > g_vka_mm.pass_w) w = g_vka_mm.pass_w;
    if (height > VKA_OBJ_MAX_H) height = VKA_OBJ_MAX_H;
    if (height > g_vka_mm.pass_h) height = g_vka_mm.pass_h;
    w &= ~3u;
    int32_t x = (int32_t)(g_vka_mm.pass_w - w);
    int32_t y = (int32_t)lrintf(g_vka_mm.escort_anchor_y - height * (vka_origin_ll() ? 0.30f : 0.70f));
    if (y < 0) y = 0;
    if (y + (int32_t)height > (int32_t)g_vka_mm.pass_h) y = (int32_t)(g_vka_mm.pass_h - height);
    if (w < 64u || !height || g_vka_mm.obj_umin_x < (float)x
            || fmaxf(0.f, g_vka_mm.obj_umin_y) < (float)y
            || fminf(h, g_vka_mm.obj_umax_y) > (float)(y + (int32_t)height)) return;
    g_vka_mm.hit_obj = (vka_mm_rect){x, y, w, height};
}

static void vka_minimap_pass_end(VkCommandBuffer cb, vka_img *im) {
    int was = g_vka_mm.in_hud_pass, cleared = g_vka_mm.pass_hud_cleared;
    int mh = g_vka_mm.pass_mm_hit, oh = g_vka_mm.pass_obj_hit, op = g_vka_mm.pass_opaque_fs, md = g_vka_mm.pass_modal;
    int lh = !op && g_vka_mm.pass_lhud_tagged;
    float oicx = g_vka_mm.obj_icon_cx;
    int obj_pair = (!op && !md && g_vka_mm.cand_obj_text && g_vka_mm.pass_obj_icon
        && fabsf(g_vka_mm.cand_text_cy - g_vka_mm.obj_icon_cy) <= (float)g_vka_mm.pass_h * 0.055f
        && g_vka_mm.cand_text_mn_x >= oicx - 12.f
        && g_vka_mm.cand_text_mn_x <= oicx + (float)g_vka_mm.pass_h * 0.10f);
    g_vka_mm.in_hud_pass = 0; g_vka_mm.cur_hud = 0;
    if (was && g_vka_mm.fgui_pending && cb && im && im == g_vka_mm.pass_vim && im->img == g_vka_mm.pass_im) vka_fgui_snap(cb, im, g_vka_mm.pass_w, g_vka_mm.pass_h);   /* nothing after the composition */
    g_vka_mm.fgui_pending = 0;
    if (!was || !cb || !im || im->img != g_vka_mm.pass_im || !V.dev || vka_hung()) return;
    if (!atomic_load_explicit(&g_vka_mm.want_active, memory_order_acquire) || op || md) return;
    uint64_t fr = vka_frame();
    if (obj_pair) {
        g_vka_mm.learn_obj_icon_x = oicx; g_vka_mm.learn_obj_text_x = g_vka_mm.cand_text_mn_x;
        g_vka_mm.learn_obj_cy = g_vka_mm.obj_icon_cy; g_vka_mm.saw_obj_frame = 1;
    } else if (oh && cleared) {
        g_vka_mm.saw_obj_frame = 1;
    }
    if (!cleared) return;
    if (mh) {
        vka_mm_find_cand(g_vka_mm.hit_mm.w, g_vka_mm.hit_mm.h, g_vka_mm.hud_fmt, im->serial);
        vka_mm_stream_stage(&g_vka_mm.mm, cb, &g_vka_mm.hit_mm);
        vka_mm_rect ar = g_vka_mm.hit_alert, mr = g_vka_mm.hit_mm;
        if (ar.w && !g_vka_mm.pass_modal_late && vka_mm_cls_mode('m') == VKA_MM_ON_SECOND) {
            vka_mm_stream *st = &g_vka_mm.alert;
            vka_mm_stream_stage(st, cb, &ar);
            if (st->wrote_in_frame) {
                int upper = 2 * ar.y + (int)ar.h < 2 * mr.y + (int)mr.h;
                g_vka_mm.alert_slot_epoch[st->write_slot] = g_vka_mm.alert_epoch;
                g_vka_mm.alert_top[st->write_slot] = upper != !!vka_origin_ll();
            }
            g_vka_mm.saw_alert = 1;
        }
        g_vka_mm.saw_mm_frame = 1; g_vka_mm.frame_got_mm = fr; g_vka_mm.saved_hit_img = im->img;
    }
    if (oh) {
        vka_mm_fit_escort_rect();
        if (g_vka_mm.hit_obj.w < 64u && g_vka_mm.prev_hit_obj.w >= 64u) g_vka_mm.hit_obj = g_vka_mm.prev_hit_obj;
        g_vka_mm.prev_hit_obj = g_vka_mm.hit_obj;
        vka_mm_stream_stage(&g_vka_mm.obj, cb, &g_vka_mm.hit_obj);
        g_vka_mm.frame_got_obj = fr; g_vka_mm.saved_hit_img = im->img;
    }
    if (lh) {
        vka_mm_stage_lhud_atlas(cb);
        g_vka_mm.saw_lhud_frame = 1; g_vka_mm.frame_got_lhud = fr; g_vka_mm.saved_hit_img = im->img;
    }
    if (g_vka_mm.hit_pickup.w && !g_vka_mm.pass_modal_late && vka_mm_cls_mode('p') == VKA_MM_ON_SECOND) {
        vka_mm_stream *st = &g_vka_mm.pickup;
        vka_mm_stream_stage(st, cb, &g_vka_mm.hit_pickup);
        if (st->wrote_in_frame) g_vka_mm.pickup_slot_epoch[st->write_slot] = g_vka_mm.pickup_epoch;
        g_vka_mm.saw_pickup = 1;
    }
    for (int k = 0; k < VKA_FLY_STREAMS; k++) {
        if (!g_vka_mm.hit_fly[k].w || g_vka_mm.pass_modal_late || vka_mm_cls_mode(k >= 3 ? 't' : 'a') != VKA_MM_ON_SECOND) continue;
        vka_mm_stream *st = &g_vka_mm.fly[k];
        vka_mm_stream_stage(st, cb, &g_vka_mm.hit_fly[k]);
        if (st->wrote_in_frame) g_vka_mm.fly_slot_epoch[k][st->write_slot] = g_vka_mm.fly_epoch[k];
        g_vka_mm.saw_fly[k] = 1;
    }
    if (g_vka_mm.hit_currency.w && !g_vka_mm.pass_modal_late && vka_mm_cls_mode('p') == VKA_MM_ON_SECOND) {
        vka_mm_stream *st = &g_vka_mm.currency;
        vka_mm_stream_stage(st, cb, &g_vka_mm.hit_currency);
        if (st->wrote_in_frame) g_vka_mm.currency_slot_epoch[st->write_slot] = g_vka_mm.currency_epoch;
        g_vka_mm.saw_currency = 1;
    }
    if ((mh || oh || lh) && atomic_load_explicit(&g_vka_mm.ui_want, memory_order_relaxed) == 1) vka_mm_stage_ui_tex(cb);
}

static void vka_minimap_pass_abort(void) {
    g_vka_mm.fgui_pending = 0;
    g_vka_mm.in_hud_pass = 0; g_vka_mm.cur_hud = 0; g_vka_mm.pass_hud_cleared = 0;
    g_vka_mm.pass_opaque_fs = 0; g_vka_mm.pass_modal = 0; g_vka_mm.pass_dialog = 0; g_vka_mm.pass_modal_late = 0;
}

static void vka_mm_stream_present(vka_mm_stream *st, uint32_t fr, uint64_t fence, uint64_t done) {
    if (st->wrote_in_frame) {
        st->pending_slot = st->write_slot; st->pending_fence = fence; st->pending_frame = fr;
        st->pending_w = st->write_w; st->pending_h = st->write_h; st->pending_fmt = st->write_fmt;
        atomic_store_explicit(&st->pending_valid, 1, memory_order_release);
        st->wrote_in_frame = 0;
    }
    if (!atomic_load_explicit(&st->pending_valid, memory_order_relaxed)) return;
    if ((fr - st->pending_frame) < 1u || (st->pending_fence != 0 && done < st->pending_fence)) return;
    pthread_mutex_lock(&g_vka_mm.mu);
    int prev = st->ready_slot;
    st->ready_slot = st->pending_slot; st->ready_w = st->pending_w; st->ready_h = st->pending_h; st->ready_fmt = st->pending_fmt;
    st->seq++;
    st->write_slot = prev >= 0 ? prev : (st->pending_slot ^ 1);
    atomic_store_explicit(&st->pending_valid, 0, memory_order_release);
    pthread_mutex_unlock(&g_vka_mm.mu);
}

void vka_minimap_present(void) {
    g_vka_mm.frame_counter++;
    uint32_t fr = g_vka_mm.frame_counter;
    uint64_t fq = vka_fence_queued(), dn = vka_done();
    vka_mm_stream_present(&g_vka_mm.mm, fr, fq, dn);
    vka_mm_stream_present(&g_vka_mm.alert, fr, fq, dn);
    vka_mm_stream_present(&g_vka_mm.pickup, fr, fq, dn);
    if (g_vka_mm.saw_pickup) g_vka_mm.pickup_ttl = 3u;
    else if (g_vka_mm.pickup_ttl && --g_vka_mm.pickup_ttl == 0) ++g_vka_mm.pickup_epoch;
    g_vka_mm.saw_pickup = 0;
    for (int k = 0; k < VKA_FLY_STREAMS; k++) {
        vka_mm_stream_present(&g_vka_mm.fly[k], fr, fq, dn);
        if (g_vka_mm.saw_fly[k]) g_vka_mm.fly_ttl[k] = 3u;
        else if (g_vka_mm.fly_ttl[k] && --g_vka_mm.fly_ttl[k] == 0) ++g_vka_mm.fly_epoch[k];
        g_vka_mm.saw_fly[k] = 0;
    }
    vka_mm_stream_present(&g_vka_mm.currency, fr, fq, dn);
    if (g_vka_mm.saw_currency) g_vka_mm.currency_ttl = 3u;
    else if (g_vka_mm.currency_ttl && --g_vka_mm.currency_ttl == 0) ++g_vka_mm.currency_epoch;
    g_vka_mm.saw_currency = 0;
    if (g_vka_mm.saw_alert) g_vka_mm.alert_ttl = 3u;
    else if (g_vka_mm.alert_ttl && --g_vka_mm.alert_ttl == 0) ++g_vka_mm.alert_epoch;
    g_vka_mm.saw_alert = 0;
    vka_mm_stream_present(&g_vka_mm.obj, fr, fq, dn);
    vka_mm_stream_present(&g_vka_mm.lhud, fr, fq, dn);
    if (g_vka_mm.ui_wrote_frame) {
        g_vka_mm.ui_pending = 1; g_vka_mm.ui_pending_fence = fq; g_vka_mm.ui_pending_frame = fr;
        g_vka_mm.ui_wrote_frame = 0;
    }
    if (g_vka_mm.ui_pending && (fr - g_vka_mm.ui_pending_frame) >= 1u && (!g_vka_mm.ui_pending_fence || dn >= g_vka_mm.ui_pending_fence)) {
        pthread_mutex_lock(&g_vka_mm.mu);
        g_vka_mm.ui_pending = 0; g_vka_mm.ui_has_ready = 1; g_vka_mm.ui_seq++;
        atomic_store_explicit(&g_vka_mm.ui_want, 0, memory_order_release);
        pthread_mutex_unlock(&g_vka_mm.mu);
    }
    if (g_vka_mm.saw_mm_frame) g_vka_mm.mm_ttl = VKA_MM_TTL;
    else if (g_vka_mm.mm_ttl > 0u) g_vka_mm.mm_ttl--;
    if (!g_vka_mm.saw_mm_frame && g_vka_mm.mm_ttl == 0u) {
        g_vka_mm.hit_mm = (vka_mm_rect){0, 0, 0u, 0u};
        g_vka_mm.learn_mm_w = 0u; g_vka_mm.learn_mm_h = 0u;
        g_vka_mm.learn_mm_cx = 0; g_vka_mm.learn_mm_cy = 0; g_vka_mm.learn_mm_half = 0;
    }
    if (g_vka_mm.saw_obj_frame) g_vka_mm.obj_ttl = VKA_MM_TTL;
    else if (g_vka_mm.obj_ttl > 0u) g_vka_mm.obj_ttl--;
    if (!g_vka_mm.saw_obj_frame && g_vka_mm.obj_ttl == 0u) {
        g_vka_mm.hit_obj = (vka_mm_rect){0, 0, 0u, 0u};
        g_vka_mm.prev_hit_obj = (vka_mm_rect){0, 0, 0u, 0u};
    }
    if (g_vka_mm.saw_lhud_frame) g_vka_mm.lhud_ttl = VKA_MM_TTL;
    else if (g_vka_mm.lhud_ttl > 0u) g_vka_mm.lhud_ttl--;
    g_vka_mm.saw_mm_frame = 0; g_vka_mm.saw_obj_frame = 0; g_vka_mm.saw_lhud_frame = 0;
    memcpy(g_vka_mm.wm_prev, g_vka_mm.wm_cur, sizeof g_vka_mm.wm_prev);
    g_vka_mm.nwm_prev = g_vka_mm.nwm_cur; g_vka_mm.nwm_cur = 0;
    g_vka_mm.prev_lhud_top = g_vka_mm.pass_lhud_top; g_vka_mm.pass_lhud_top = 0;
    g_vka_mm.prev_fr_menu_band = g_vka_mm.fr_menu_band; g_vka_mm.fr_menu_band = 0;
    g_vka_mm.prev_fr_wid_seen = g_vka_mm.fr_wid_seen; g_vka_mm.fr_wid_seen = 0;
    g_vka_mm.stale_wid = 0u; g_vka_mm.cur_wid = 0u; g_vka_mm.cur_wid_bg = 0u;
}

static _Atomic int g_vka_srgb_lut_ready;
static float g_vka_srgb_to_lin[256];
static float g_vka_lin_to_srgb[4097];

static void vka_mm_ensure_srgb_lut(void) {
    if (atomic_load_explicit(&g_vka_srgb_lut_ready, memory_order_acquire) == 2) return;
    int expected = 0;
    if (atomic_compare_exchange_strong(&g_vka_srgb_lut_ready, &expected, 1)) {
        for (uint32_t u = 0u; u < 256u; u++) {
            float x = (float)u * (1.0f / 255.0f);
            g_vka_srgb_to_lin[u] = x <= 0.04045f ? x * (1.0f / 12.92f) : powf((x + 0.055f) / 1.055f, 2.4f);
        }
        for (uint32_t i = 0u; i <= 4096u; i++) {
            float l = (float)i * (1.0f / 4096.0f);
            g_vka_lin_to_srgb[i] = l <= 0.0031308f ? l * 12.92f : 1.055f * powf(l, 1.0f / 2.4f) - 0.055f;
        }
        atomic_store_explicit(&g_vka_srgb_lut_ready, 2, memory_order_release);
        return;
    }
    for (int spin = 0; spin < 1000000; spin++) {
        if (atomic_load_explicit(&g_vka_srgb_lut_ready, memory_order_acquire) == 2) return;
    }
}

static float vka_mm_srgb_to_lin(uint8_t u) {
    return g_vka_srgb_to_lin[u];
}

static float vka_mm_lin_to_srgb(float l) {
    if (l <= 0.0f) return 0.0f;
    if (l >= 1.0f) return 1.0f;
    if (l <= 0.0031308f) return l * 12.92f;
    int idx = (int)(l * 4096.0f + 0.5f);
    if (idx < 0) idx = 0;
    if (idx > 4096) idx = 4096;
    return g_vka_lin_to_srgb[idx];
}

static void vka_mm_srgb_premul_pixel(uint8_t *r, uint8_t *g, uint8_t *b, uint8_t *a) {
    uint8_t av = *a;
    if (av == 0u) {
        uint8_t mx = *r > *g ? (*r > *b ? *r : *b) : (*g > *b ? *g : *b);
        *a = mx;
        return;
    }
    if (av == 255u) return;
    float lr = vka_mm_srgb_to_lin(*r), lg = vka_mm_srgb_to_lin(*g), lb = vka_mm_srgb_to_lin(*b);
    float ml = lr > lg ? (lr > lb ? lr : lb) : (lg > lb ? lg : lb);
    float af = (float)av * (1.0f / 255.0f);
    if (ml > af * 1.05f + 0.006f) {
        af = ml < 1.0f ? ml : 1.0f;
        av = (uint8_t)lrintf(af * 255.0f);
        *a = av;
    }
    float ch[3] = {lr, lg, lb};
    uint8_t *dst[3] = {r, g, b};
    for (int i = 0; i < 3; i++) {
        float s = ch[i] / af;
        if (s > 1.0f) s = 1.0f;
        uint32_t v = (uint32_t)lrintf(vka_mm_lin_to_srgb(s) * (float)av);
        *dst[i] = (uint8_t)(v > av ? av : v);
    }
}

static void vka_mm_copy_rgba(uint8_t *dst, const uint8_t *src, uint32_t w, uint32_t h, VkFormat fmt, int flip, int alpha_mode) {
    int bgra = (fmt == VK_FORMAT_B8G8R8A8_UNORM || fmt == VK_FORMAT_B8G8R8A8_SRGB);
    int srgb = (fmt == VK_FORMAT_R8G8B8A8_SRGB || fmt == VK_FORMAT_B8G8R8A8_SRGB);
    if (alpha_mode == 2 && srgb) vka_mm_ensure_srgb_lut();
    for (uint32_t y = 0; y < h; y++) {
        const uint8_t *sr = src + (size_t)(flip ? (h - 1u - y) : y) * w * 4u;
        uint8_t *dr = dst + (size_t)y * w * 4u;
        for (uint32_t x = 0; x < w; x++) {
            size_t o = (size_t)x * 4u;
            uint8_t r = sr[o + (bgra ? 2 : 0)], g = sr[o + 1], b = sr[o + (bgra ? 0 : 2)], a = sr[o + 3];
            if (alpha_mode == 0) a = 255u;
            else if (alpha_mode == 2 && srgb) vka_mm_srgb_premul_pixel(&r, &g, &b, &a);
            else if (alpha_mode == 2) {
                uint8_t mx = r > g ? (r > b ? r : b) : (g > b ? g : b);
                if (a < mx) a = mx;
            }
            dr[o + 0] = r; dr[o + 1] = g; dr[o + 2] = b; dr[o + 3] = a;
        }
    }
}

__attribute__((visibility("default")))
int nxhost_companion_minimap(uint8_t *rgba_out, int max_bytes, int32_t meta[5]) {
    if (!meta) return 0;
    uint32_t client_seq = (uint32_t)meta[2];
    int updated = 0;
    pthread_mutex_lock(&g_vka_mm.mu);
    int cnt = atomic_load_explicit(&g_vka_mm.cand_count, memory_order_acquire);
    int cidx = cnt > 0 ? (int)(atomic_load_explicit(&g_vka_mm.cand_idx, memory_order_acquire) % (uint32_t)cnt) : 0;
    int active = (g_vka_mm.mm_ttl > 0u || g_vka_mm.saw_mm_frame) ? 1 : 0;
    int rslot = g_vka_mm.mm.ready_slot;
    uint32_t w = active ? g_vka_mm.mm.ready_w : 0u, h = active ? g_vka_mm.mm.ready_h : 0u, seq = g_vka_mm.mm.seq;
    if (active && rslot >= 0 && rslot < VKA_MM_SLOTS && g_vka_mm.mm.slot[rslot].ptr && seq != client_seq) {
        size_t need = (size_t)w * h * 4u;
        if (rgba_out && need > 0 && (size_t)max_bytes >= need) {
            vka_mm_copy_rgba(rgba_out, g_vka_mm.mm.slot[rslot].ptr, w, h, g_vka_mm.mm.ready_fmt, vka_origin_ll(), 0);
            updated = 1;
        }
    }
    meta[0] = (int32_t)w; meta[1] = (int32_t)h; meta[2] = (int32_t)seq; meta[3] = cnt; meta[4] = cidx;
    pthread_mutex_unlock(&g_vka_mm.mu);
    return updated;
}

static int vka_mm_read_transient(vka_mm_stream *st, char cls, const _Atomic unsigned *ttl,
        const _Atomic unsigned *epoch, const unsigned *slot_epoch, const int *top,
        uint8_t *out, int cap, int32_t *meta) {
    if (!meta) return 0;
    int got = 0;
    pthread_mutex_lock(&g_vka_mm.mu);
    int i = st->ready_slot;
    int active = *ttl && vka_mm_cls_mode(cls) == VKA_MM_ON_SECOND
        && i >= 0 && i < VKA_MM_SLOTS && st->slot[i].ptr && st->ready_w && st->ready_h
        && slot_epoch[i] == *epoch;
    if (active && (uint32_t)meta[2] != st->seq && out && cap > 0
            && (size_t)cap >= (size_t)st->ready_w * st->ready_h * 4u) {
        vka_mm_copy_rgba(out, st->slot[i].ptr, st->ready_w, st->ready_h, st->ready_fmt, vka_origin_ll(), 2);
        if (st->mask_on) vka_mm_apply_mask(out, st->ready_w, st->ready_h, st->slot_crop_x[i], st->slot_crop_y[i],
            vka_origin_ll(), (const int16_t (*)[4])st->slot_mask_r[i], st->slot_mask_n[i]);
        got = 1;
    }
    meta[0] = active ? (int32_t)st->ready_w : 0;
    meta[1] = active ? (int32_t)st->ready_h : 0;
    if (!active) meta[2] = 0;
    else if (got) meta[2] = (int32_t)st->seq;
    meta[3] = active;
    if (top) meta[4] = active ? top[i] : 0;
    pthread_mutex_unlock(&g_vka_mm.mu);
    return got;
}

__attribute__((visibility("default")))
int nxhost_companion_map_alert(uint8_t *out, int cap, int32_t meta[5]) {
    return vka_mm_read_transient(&g_vka_mm.alert, 'm', &g_vka_mm.alert_ttl, &g_vka_mm.alert_epoch,
        g_vka_mm.alert_slot_epoch, g_vka_mm.alert_top, out, cap, meta);
}

__attribute__((visibility("default")))
int nxhost_companion_pickup(uint8_t *out, int cap, int32_t meta[4]) {
    return vka_mm_read_transient(&g_vka_mm.pickup, 'p', &g_vka_mm.pickup_ttl, &g_vka_mm.pickup_epoch,
        g_vka_mm.pickup_slot_epoch, NULL, out, cap, meta);
}

__attribute__((visibility("default")))
int nxhost_companion_currency(uint8_t *out, int cap, int32_t meta[4]) {
    return vka_mm_read_transient(&g_vka_mm.currency, 'p', &g_vka_mm.currency_ttl, &g_vka_mm.currency_epoch,
        g_vka_mm.currency_slot_epoch, NULL, out, cap, meta);
}

/* Flight stream k (0 weapons, 1 gear levels, 2 key guide, 3 dialogue, 4 flight balloons); meta = {w, h, seq, active}. */
__attribute__((visibility("default")))
int nxhost_companion_fly(int k, uint8_t *out, int cap, int32_t meta[4]) {
    if (k < 0 || k >= VKA_FLY_STREAMS) return 0;
    return vka_mm_read_transient(&g_vka_mm.fly[k], k >= 3 ? 't' : 'a', &g_vka_mm.fly_ttl[k], &g_vka_mm.fly_epoch[k],
        g_vka_mm.fly_slot_epoch[k], NULL, out, cap, meta);
}

static int vka_mm_read_overlay_stream(
    vka_mm_stream *st, uint32_t ttl, int saw_frame, uint8_t *rgba_out, int max_bytes, int32_t meta[4]) {
    if (!meta) return 0;
    uint32_t client_seq = (uint32_t)meta[2];
    int updated = 0;
    pthread_mutex_lock(&g_vka_mm.mu);
    int active = (ttl > 0u || saw_frame || atomic_load_explicit(&st->pending_valid, memory_order_relaxed)) ? 1 : 0;
    int rslot = st->ready_slot;
    uint32_t w = active ? st->ready_w : 0u, h = active ? st->ready_h : 0u, seq = st->seq;
    if (active && rslot >= 0 && rslot < VKA_MM_SLOTS && st->slot[rslot].ptr && seq != client_seq) {
        size_t need = (size_t)w * h * 4u;
        if (rgba_out && need > 0 && max_bytes > 0 && (size_t)max_bytes >= need) {
            vka_mm_copy_rgba(rgba_out, st->slot[rslot].ptr, w, h, st->ready_fmt, vka_origin_ll(), 2);
            if (st->mask_on) vka_mm_apply_mask(rgba_out, w, h, st->slot_crop_x[rslot], st->slot_crop_y[rslot],
                vka_origin_ll(), (const int16_t (*)[4])st->slot_mask_r[rslot], st->slot_mask_n[rslot]);
            updated = 1;
        }
    }
    meta[0] = (int32_t)w; meta[1] = (int32_t)h; meta[2] = (int32_t)seq; meta[3] = active;
    pthread_mutex_unlock(&g_vka_mm.mu);
    return updated;
}

__attribute__((visibility("default")))
int nxhost_companion_objective(uint8_t *rgba_out, int max_bytes, int32_t meta[4]) {
    return vka_mm_read_overlay_stream(&g_vka_mm.obj, g_vka_mm.obj_ttl, g_vka_mm.saw_obj_frame, rgba_out, max_bytes, meta);
}

__attribute__((visibility("default")))
int nxhost_companion_lhud(uint8_t *rgba_out, int max_bytes, int32_t meta[4]) {
    if (!meta) return 0;
    vka_mm_stream *st = &g_vka_mm.lhud;
    uint32_t client_seq = (uint32_t)meta[2];
    int updated = 0;
    pthread_mutex_lock(&g_vka_mm.mu);
    int active = (g_vka_mm.lhud_ttl > 0u || g_vka_mm.saw_lhud_frame
        || atomic_load_explicit(&st->pending_valid, memory_order_relaxed)) ? 1 : 0;
    int r = st->ready_slot;
    uint32_t w = active ? st->ready_w : 0u, h = active ? st->ready_h : 0u, seq = st->seq;
    if (active && r >= 0 && r < VKA_MM_SLOTS && st->slot[r].ptr && seq != client_seq) {
        size_t need = (size_t)w * h * 4u;
        if (rgba_out && need > 0 && max_bytes > 0 && (size_t)max_bytes >= need) {
            vka_mm_copy_rgba(rgba_out, st->slot[r].ptr, w, h, st->ready_fmt, vka_origin_ll(), 2);
            vka_mm_apply_atlas_mask(rgba_out, w, h, vka_origin_ll(), (const int32_t (*)[6])g_vka_mm.lhud_tab[r],
                g_vka_mm.lhud_tab_n[r], (const int16_t (*)[4])st->slot_mask_r[r], st->slot_mask_tag[r], st->slot_mask_n[r]);
            updated = 1;
        }
    }
    meta[0] = (int32_t)w; meta[1] = (int32_t)h; meta[2] = (int32_t)seq; meta[3] = active;
    pthread_mutex_unlock(&g_vka_mm.mu);
    return updated;
}

/* The left-HUD atlas parts of the ready slot: out[0] = seq, out[1] = n, then per part 6 ints:
 * family, screen x, screen y (top-down), w, h, atlas y (top-down in the RGBA the reader returns). Returns n. */
__attribute__((visibility("default")))
int nxhost_companion_lhud_parts(int32_t *out, int cap) {
    if (!out || cap < 2 + 6 * VKA_LHUD_FAMILIES) return 0;
    pthread_mutex_lock(&g_vka_mm.mu);
    vka_mm_stream *st = &g_vka_mm.lhud;
    int r = st->ready_slot, n = 0;
    out[0] = (int32_t)st->seq;
    if (r >= 0 && r < VKA_MM_SLOTS) {
        int flip = vka_origin_ll();
        int32_t ph = (int32_t)g_vka_mm.lhud_tab_h[r], ah = (int32_t)st->ready_h;
        for (int i = 0; i < g_vka_mm.lhud_tab_n[r] && i < VKA_LHUD_FAMILIES; i++) {
            const int32_t *t = g_vka_mm.lhud_tab[r][i];
            int32_t *o = out + 2 + 6 * n++;
            o[0] = t[0]; o[1] = t[1]; o[3] = t[3]; o[4] = t[4];
            o[2] = flip ? ph - t[2] - t[4] : t[2];
            o[5] = flip ? ah - t[5] - t[4] : t[5];
        }
    }
    out[1] = n;
    pthread_mutex_unlock(&g_vka_mm.mu);
    return n;
}

__attribute__((visibility("default")))
int nxhost_companion_ui_tex(uint8_t *rgba_out, int max_bytes, int32_t meta[4], int request) {
    if (!meta) return 0;
    uint32_t client_seq = (uint32_t)meta[2];
    int updated = 0;
    pthread_mutex_lock(&g_vka_mm.mu);
    int st = atomic_load_explicit(&g_vka_mm.ui_want, memory_order_relaxed);
    if (request && st == 0 && (!g_vka_mm.ui_has_ready || client_seq == g_vka_mm.ui_seq)) {
        atomic_store_explicit(&g_vka_mm.ui_want, 1, memory_order_release);
        st = 1;
    }
    if (g_vka_mm.ui_has_ready && g_vka_mm.ui_slot.ptr && g_vka_mm.ui_seq != client_seq) {
        if (rgba_out && (size_t)max_bytes >= (size_t)VKA_UI_BUF_BYTES) {
            vka_mm_copy_rgba(rgba_out, g_vka_mm.ui_slot.ptr, VKA_UI_TEX_SIDE, VKA_UI_TEX_SIDE, VK_FORMAT_R8G8B8A8_UNORM, 0, 1);
            updated = 1;
        }
    }
    meta[0] = (int32_t)VKA_UI_TEX_SIDE; meta[1] = (int32_t)VKA_UI_TEX_SIDE;
    meta[2] = (int32_t)g_vka_mm.ui_seq; meta[3] = st;
    pthread_mutex_unlock(&g_vka_mm.mu);
    return updated;
}

__attribute__((visibility("default")))
void nxhost_companion_stream_mode(int stream, int mode) {
    if (stream < 0 || stream > 2 || mode < VKA_MM_ON_SECOND || mode > VKA_MM_ON_NEITHER) return;
    atomic_store_explicit(&g_vka_mm.stream_mode[stream], mode, memory_order_release);
}

__attribute__((visibility("default")))
int nxhost_companion_minimap_cycle(void) {
    uint32_t next = atomic_fetch_add_explicit(&g_vka_mm.cand_idx, 1u, memory_order_acq_rel) + 1u;
    int cnt = atomic_load_explicit(&g_vka_mm.cand_count, memory_order_acquire);
    return cnt > 0 ? (int)(next % (uint32_t)cnt) : 0;
}

__attribute__((visibility("default")))
void nxhost_companion_minimap_enable(int on) {
    int v = on ? 1 : 0;
    atomic_store_explicit(&g_vka_mm.want_active, v, memory_order_release);
    if (!v) {
        vka_mm_clear_learned_state();
        g_vka_mm.fr_menu_band = 0; g_vka_mm.prev_fr_menu_band = 0;
        g_vka_mm.fr_wid_seen = 0; g_vka_mm.prev_fr_wid_seen = 0;
    }
}
