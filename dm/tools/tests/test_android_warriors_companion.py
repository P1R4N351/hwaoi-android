# SPDX-License-Identifier: MIT
"""Host JVM verification and pure-Java checks for Warriors companion model, display, and KTGL extractor."""
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]
JAVA = REPO / 'android/app/src/main/java/dev/nxnative/android'
PURE_NAMES = (
    'CompanionState.java',
    'CompanionDisplay.java',
    'WarriorsCompanionModel.java',
    'WarriorsCompanionLayout.java',
    'WarriorsKtglArt.java',
    'Nup.java',
    'Zstd.java',
)
CLOS_NAMES = (
    'Nsp.java',
    'Pack.java',
    'DumpLayout.java',
    'BuildCheck.java',
    'Profile.java',
    'ShaderLibs.java',
    'PickedPath.java',
    'CopyPlan.java',
    'Words.java',
)
SRCS = [JAVA / n for n in PURE_NAMES]
COMPILE_SRCS = [JAVA / n for n in PURE_NAMES + CLOS_NAMES]
TEST = REPO / 'android/app/src/jvmtest/java/dev/nxnative/android/WarriorsCompanionJvmTest.java'
LAYOUT_TEST = REPO / 'android/app/src/jvmtest/java/dev/nxnative/android/WarriorsCompanionLayoutTest.java'

STUB_BUILD_CONFIG = '''package dev.nxnative.android;
public final class BuildConfig {
    public static final String NX_PROFILES = "";
    public static final String NX_DMSH_VK_CHAIN = "";
    public static final String NX_DMSH_VK_ABI = "";
    public static final String NX_DMSH_VK_ABI_COMPAT = "";
    public static final String NX_DMSH_VK_ABI_SAME = "";
}
'''



MM_C_HARNESS = r'''#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <assert.h>

typedef uint64_t VkImage;
typedef uint64_t VkImageView;
typedef uint64_t VkDeviceMemory;
typedef uint64_t VkBuffer;
typedef uint64_t VkCommandBuffer;
typedef uint64_t VkDevice;
typedef uint64_t VkPhysicalDevice;
typedef uint64_t VkDeviceSize;
typedef uint32_t VkFormat;
typedef uint32_t VkImageLayout;
typedef uint32_t VkFilter;
typedef uint32_t VkImageUsageFlags;
typedef uint32_t VkResult;

#define VK_NULL_HANDLE 0ull
#define VK_WHOLE_SIZE (~0ull)
#define VK_FORMAT_UNDEFINED 0u
#define VK_FORMAT_R8G8B8A8_UNORM 37u
#define VK_FORMAT_R8G8B8A8_SRGB 43u
#define VK_FORMAT_B8G8R8A8_UNORM 44u
#define VK_FORMAT_B8G8R8A8_SRGB 50u
#define VK_FORMAT_R8_UNORM 9u
#define VK_FORMAT_R8_SNORM 10u
#define VK_FORMAT_R16_UNORM 70u
#define VK_FORMAT_R16_SFLOAT 76u
#define VK_FORMAT_R32_SFLOAT 100u
#define VK_FORMAT_R8G8_UNORM 16u
#define VK_FORMAT_R8G8_SNORM 17u
#define VK_FORMAT_R16G16_UNORM 77u
#define VK_FORMAT_R16G16_SFLOAT 83u
#define VK_FORMAT_R32G32_SFLOAT 103u
#define VK_FORMAT_BC4_UNORM_BLOCK 139u
#define VK_FORMAT_BC4_SNORM_BLOCK 140u
#define VK_FORMAT_BC5_UNORM_BLOCK 141u
#define VK_FORMAT_BC5_SNORM_BLOCK 142u
#define VK_IMAGE_LAYOUT_UNDEFINED 0u
#define VK_IMAGE_LAYOUT_GENERAL 1u
#define VK_IMAGE_ASPECT_COLOR_BIT 1u
#define VK_IMAGE_USAGE_TRANSFER_SRC_BIT 1u
#define VK_IMAGE_USAGE_TRANSFER_DST_BIT 2u
#define VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT 16u
#define VK_FORMAT_FEATURE_BLIT_SRC_BIT 0x400u
#define VK_FORMAT_FEATURE_BLIT_DST_BIT 0x800u
#define VK_FILTER_LINEAR 1u
#define VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO 12u
#define VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO 5u
#define VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO 14u
#define VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO 15u
#define VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER 45u
#define VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER 44u
#define VK_STRUCTURE_TYPE_MEMORY_BARRIER 46u
#define VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO 1000044001u
#define VK_STRUCTURE_TYPE_RENDERING_INFO 1000044000u
#define VK_ATTACHMENT_LOAD_OP_LOAD 0u
#define VK_ATTACHMENT_STORE_OP_STORE 0u
#define VK_QUEUE_FAMILY_IGNORED (~0u)
#define VK_BUFFER_USAGE_TRANSFER_DST_BIT 2u
#define VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT 1u
#define VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT 2u
#define VK_MEMORY_PROPERTY_HOST_COHERENT_BIT 4u
#define VK_MEMORY_PROPERTY_HOST_CACHED_BIT 8u
#define VK_IMAGE_TYPE_2D 1u
#define VK_SAMPLE_COUNT_1_BIT 1u
#define VK_IMAGE_TILING_OPTIMAL 0u
#define VK_IMAGE_VIEW_TYPE_2D 1u
#define VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT 1u
#define VK_PIPELINE_STAGE_TRANSFER_BIT 0x1000u
#define VK_PIPELINE_STAGE_HOST_BIT 0x4000u
#define VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT 0x400u
#define VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT 0x100u
#define VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT 0x200u
#define VK_ACCESS_TRANSFER_READ_BIT 0x800u
#define VK_ACCESS_TRANSFER_WRITE_BIT 0x1000u
#define VK_ACCESS_HOST_READ_BIT 0x2000u
#define VK_ACCESS_COLOR_ATTACHMENT_READ_BIT 0x80u
#define VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT 0x100u
#define VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT 0x200u
#define VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT 0x400u
#define VKA_NSTAGE 8

enum {
    NVN_FORMAT_R16F = 0x5, NVN_FORMAT_R32F = 0xA,
    NVN_FORMAT_RG16F = 0x11, NVN_FORMAT_RG32F = 0x16,
    NVN_FORMAT_RGB16F = 0x1D, NVN_FORMAT_RGB32F = 0x22,
    NVN_FORMAT_RGBA16F = 0x29, NVN_FORMAT_RGBA32F = 0x2E,
};

typedef struct { int32_t x, y; } VkOffset2D;
typedef struct { uint32_t width, height; } VkExtent2D;
typedef struct { VkOffset2D offset; VkExtent2D extent; } VkRect2D;
typedef struct { int32_t x, y, z; } VkOffset3D;
typedef struct { uint32_t width, height, depth; } VkExtent3D;
typedef union { float float32[4]; } VkClearColorValue;
typedef struct { uint32_t aspectMask, baseMipLevel, levelCount, baseArrayLayer, layerCount; } VkImageSubresourceRange;
typedef struct { uint32_t aspectMask, mipLevel, baseArrayLayer, layerCount; } VkImageSubresourceLayers;
typedef struct { uint32_t sType; VkDeviceSize size; uint32_t usage; } VkBufferCreateInfo;
typedef struct { uint64_t size, alignment; uint32_t memoryTypeBits; } VkMemoryRequirements;
typedef struct { uint32_t sType; uint64_t allocationSize; uint32_t memoryTypeIndex; } VkMemoryAllocateInfo;
typedef struct { uint32_t sType, imageType; VkFormat format; VkExtent3D extent; uint32_t mipLevels, arrayLayers, samples, tiling, usage, initialLayout; } VkImageCreateInfo;
typedef struct { uint32_t sType; VkImage image; uint32_t viewType; VkFormat format; VkImageSubresourceRange subresourceRange; } VkImageViewCreateInfo;
typedef struct { uint32_t sType, srcAccessMask, dstAccessMask, oldLayout, newLayout, srcQueueFamilyIndex, dstQueueFamilyIndex; VkImage image; VkImageSubresourceRange subresourceRange; } VkImageMemoryBarrier;
typedef struct { uint32_t sType, srcAccessMask, dstAccessMask, srcQueueFamilyIndex, dstQueueFamilyIndex; VkBuffer buffer; uint64_t offset, size; } VkBufferMemoryBarrier;
typedef struct { uint32_t sType, srcAccessMask, dstAccessMask; } VkMemoryBarrier;
typedef struct { uint64_t bufferOffset; uint32_t bufferRowLength, bufferImageHeight; VkImageSubresourceLayers imageSubresource; VkOffset3D imageOffset; VkExtent3D imageExtent; } VkBufferImageCopy;
typedef struct { VkImageSubresourceLayers srcSubresource; VkOffset3D srcOffsets[2]; VkImageSubresourceLayers dstSubresource; VkOffset3D dstOffsets[2]; } VkImageBlit;
typedef struct { uint32_t optimalTilingFeatures; } VkFormatProperties;
typedef struct { uint32_t sType; VkImageView imageView; uint32_t imageLayout, loadOp, storeOp; } VkRenderingAttachmentInfo;
typedef struct { uint32_t sType; VkRect2D renderArea; uint32_t layerCount, colorAttachmentCount; const VkRenderingAttachmentInfo *pColorAttachments, *pDepthAttachment, *pStencilAttachment; } VkRenderingInfo;

typedef struct { uint64_t addr, size; } vka_range;
typedef struct { vka_range ubo[VKA_NSTAGE][16]; uint32_t base_instance; } vka_bstate;
typedef struct { uint32_t fmt : 8, offset : 19, stream : 5; } va_st;
typedef struct { uint32_t stride, divisor; } vs_st;
typedef struct { uint64_t address, size; } NVNbufferRange;
typedef struct { vka_bstate b; va_st attr[16]; int nattr; vs_st stream[16]; NVNbufferRange vbuf[16]; float vp[16][4]; int has_vp; uint8_t vp_sw[16][4]; uint32_t st_ref[2]; } vka_dstate;
typedef struct { int32_t prim, first, count, instances, base_instance; uint64_t ind; } p_draw;
typedef struct { int32_t prim, itype, count, base_vertex, base_instance, instances; uint64_t ibuf, ind; } p_draw_idx;
typedef struct { VkImage img; struct { VkFormat vk; } f; uint64_t serial; uint32_t w, h, layers, levels, samples, depth, usage, aspect; int gpu_owned; } vka_img;

static struct { VkDevice dev; VkPhysicalDevice pd; } V = { 1ull, 1ull };
static uint64_t g_f = 10;
static uint8_t g_bufs[16][1024 * 1024];
static uint32_t g_nbuf = 0;

static void stub_unmap(VkDevice d, VkDeviceMemory m) { (void)d; (void)m; }
static void stub_dbuf(VkDevice d, VkBuffer b, const void *a) { (void)d; (void)b; (void)a; }
static void stub_fmem(VkDevice d, VkDeviceMemory m, const void *a) { (void)d; (void)m; (void)a; }
static void stub_dimg(VkDevice d, VkImage i, const void *a) { (void)d; (void)i; (void)a; }
static void stub_div(VkDevice d, VkImageView v, const void *a) { (void)d; (void)v; (void)a; }
static void stub_wi(VkDevice d) { (void)d; }
static VkResult stub_cbuf(VkDevice d, const VkBufferCreateInfo *ci, const void *a, VkBuffer *o) { (void)d; (void)ci; (void)a; *o = ++g_nbuf; return 0; }
static void stub_bmr(VkDevice d, VkBuffer b, VkMemoryRequirements *r) { (void)d; (void)b; r->size = 1024 * 1024; r->memoryTypeBits = 1u; }
static VkResult stub_amem(VkDevice d, const VkMemoryAllocateInfo *ai, const void *a, VkDeviceMemory *o) { (void)d; (void)ai; (void)a; *o = g_nbuf; return 0; }
static VkResult stub_bindb(VkDevice d, VkBuffer b, VkDeviceMemory m, uint64_t o) { (void)d; (void)b; (void)m; (void)o; return 0; }
static VkResult stub_map(VkDevice d, VkDeviceMemory m, uint64_t o, uint64_t s, uint32_t fl, void **p) { (void)d; (void)o; (void)s; (void)fl; *p = g_bufs[m & 15u]; return 0; }
static VkResult stub_cimg(VkDevice d, const VkImageCreateInfo *ci, const void *a, VkImage *o) { (void)d; (void)ci; (void)a; *o = 100ull + ++g_nbuf; return 0; }
static void stub_imr(VkDevice d, VkImage i, VkMemoryRequirements *r) { (void)d; (void)i; r->size = 4096; r->memoryTypeBits = 1u; }
static VkResult stub_bindi(VkDevice d, VkImage i, VkDeviceMemory m, uint64_t o) { (void)d; (void)i; (void)m; (void)o; return 0; }
static VkResult stub_civ(VkDevice d, const VkImageViewCreateInfo *ci, const void *a, VkImageView *o) { (void)d; (void)ci; (void)a; *o = 200ull + ++g_nbuf; return 0; }
static void stub_fp(VkPhysicalDevice p, VkFormat f, VkFormatProperties *fp) { (void)p; (void)f; fp->optimalTilingFeatures = 0xfffu; }
static void stub_pb(VkCommandBuffer c, uint32_t s, uint32_t d, uint32_t f, uint32_t m, const VkMemoryBarrier *mb, uint32_t b, const VkBufferMemoryBarrier *bb, uint32_t i, const VkImageMemoryBarrier *ib) { (void)c; (void)s; (void)d; (void)f; (void)m; (void)mb; (void)b; (void)bb; (void)i; (void)ib; }
static void stub_clr(VkCommandBuffer c, VkImage i, uint32_t l, const VkClearColorValue *cv, uint32_t n, const VkImageSubresourceRange *r) { (void)c; (void)i; (void)l; (void)cv; (void)n; (void)r; }
static void stub_br(VkCommandBuffer c, const VkRenderingInfo *ri) { (void)c; (void)ri; }
static void stub_er(VkCommandBuffer c) { (void)c; }
static int g_ncib;   /* image-to-buffer copies: one per staged stream */
static uint32_t g_cib_n; static VkBufferImageCopy g_cib_r[8];
static void stub_cib(VkCommandBuffer c, VkImage i, uint32_t l, VkBuffer b, uint32_t n, const VkBufferImageCopy *r) {
    (void)c; (void)i; (void)l; (void)b; g_ncib++; g_cib_n = n;
    for (uint32_t k = 0; k < n && k < 8u; k++) g_cib_r[k] = r[k];
}
static void stub_bi(VkCommandBuffer c, VkImage s, uint32_t sl, VkImage d, uint32_t dl, uint32_t n, const VkImageBlit *r, VkFilter f) { (void)c; (void)s; (void)sl; (void)d; (void)dl; (void)n; (void)r; (void)f; }

static struct {
    void (*vkUnmapMemory)(VkDevice, VkDeviceMemory);
    void (*vkDestroyBuffer)(VkDevice, VkBuffer, const void *);
    void (*vkFreeMemory)(VkDevice, VkDeviceMemory, const void *);
    VkResult (*vkCreateBuffer)(VkDevice, const VkBufferCreateInfo *, const void *, VkBuffer *);
    void (*vkGetBufferMemoryRequirements)(VkDevice, VkBuffer, VkMemoryRequirements *);
    VkResult (*vkAllocateMemory)(VkDevice, const VkMemoryAllocateInfo *, const void *, VkDeviceMemory *);
    VkResult (*vkBindBufferMemory)(VkDevice, VkBuffer, VkDeviceMemory, uint64_t);
    VkResult (*vkMapMemory)(VkDevice, VkDeviceMemory, uint64_t, uint64_t, uint32_t, void **);
    VkResult (*vkCreateImage)(VkDevice, const VkImageCreateInfo *, const void *, VkImage *);
    void (*vkGetImageMemoryRequirements)(VkDevice, VkImage, VkMemoryRequirements *);
    VkResult (*vkBindImageMemory)(VkDevice, VkImage, VkDeviceMemory, uint64_t);
    void (*vkDestroyImage)(VkDevice, VkImage, const void *);
    void (*vkDestroyImageView)(VkDevice, VkImageView, const void *);
    void (*vkDeviceWaitIdle)(VkDevice);
    VkResult (*vkCreateImageView)(VkDevice, const VkImageViewCreateInfo *, const void *, VkImageView *);
    void (*vkGetPhysicalDeviceFormatProperties)(VkPhysicalDevice, VkFormat, VkFormatProperties *);
    void (*vkCmdPipelineBarrier)(VkCommandBuffer, uint32_t, uint32_t, uint32_t, uint32_t, const VkMemoryBarrier *, uint32_t, const VkBufferMemoryBarrier *, uint32_t, const VkImageMemoryBarrier *);
    void (*vkCmdClearColorImage)(VkCommandBuffer, VkImage, uint32_t, const VkClearColorValue *, uint32_t, const VkImageSubresourceRange *);
    void (*vkCmdBeginRendering)(VkCommandBuffer, const VkRenderingInfo *);
    void (*vkCmdEndRendering)(VkCommandBuffer);
    void (*vkCmdCopyImageToBuffer)(VkCommandBuffer, VkImage, uint32_t, VkBuffer, uint32_t, const VkBufferImageCopy *);
    void (*vkCmdBlitImage)(VkCommandBuffer, VkImage, uint32_t, VkImage, uint32_t, uint32_t, const VkImageBlit *, VkFilter);
} vk = {
    stub_unmap, stub_dbuf, stub_fmem, stub_cbuf, stub_bmr, stub_amem, stub_bindb, stub_map,
    stub_cimg, stub_imr, stub_bindi, stub_dimg, stub_div, stub_wi, stub_civ, stub_fp,
    stub_pb, stub_clr, stub_br, stub_er, stub_cib, stub_bi
};

static uint32_t vka_mem_type(uint32_t b, uint32_t r, uint32_t p) { (void)r; (void)p; return (b & 1u) ? 0u : UINT32_MAX; }
static int vka_hung(void) { return 0; }
static void vka_oq_pass_end(void) {}
static void vka_barrier(VkCommandBuffer c) { (void)c; }
uint64_t vka_frame(void) { return g_f; }
uint64_t vka_done(void) { return g_f; }
uint64_t vka_fence_queued(void) { return g_f; }
static int g_test_origin_ll;
int vka_origin_ll(void) { return g_test_origin_ll; }
int vka_cpu_read(uint64_t addr, void *out, size_t n) {
    if (!addr || !out || !n) return 0;
    memcpy(out, (const void *)(uintptr_t)addr, n);
    return 1;
}

#define VLOG(...) ((void)0)
#define VKA_ENV(key, def) (def)
static int chunk_reads;
int dm_ktgl_tag_get(uint64_t ubo, uint64_t *chunk, uint32_t *off, uint32_t *len) { ++chunk_reads; (void)ubo; (void)chunk; (void)off; (void)len; return 0; }
static int g_fgui_on, g_fgui_snaps; static uint32_t g_fgui_w, g_fgui_h;
int vka_fgui_wanted(void) { return g_fgui_on; }
void vka_fgui_snap(VkCommandBuffer cb, const vka_img *src, uint32_t w, uint32_t h) { (void)cb; (void)src; g_fgui_snaps++; g_fgui_w = w; g_fgui_h = h; }
#include "vka_minimap.h"

typedef struct { float x, y, z, idx; } vtx_idx_pos;

static void make_quad_vtx(vtx_idx_pos *q, float x0, float y0, float x1, float y1, float z, float idx) {
    float xs[6] = {x0, x1, x0, x1, x1, x0}, ys[6] = {y0, y0, y1, y0, y1, y1};
    for (int i = 0; i < 6; i++) { q[i].x = xs[i]; q[i].y = ys[i]; q[i].z = z; q[i].idx = idx; }
}

static void init_id_m34(float m[12]) {
    memset(m, 0, 48);
    m[0] = 1.f; m[5] = 1.f; m[10] = 1.f;
}

static void make_ortho_1280(float ubo[64]) {
    memset(ubo, 0, 256);
    ubo[8 + 0] = 2.f / 1280.f; ubo[8 + 5] = -2.f / 720.f; ubo[8 + 10] = 1.f;
    ubo[8 + 12] = -1.f; ubo[8 + 13] = 1.f; ubo[8 + 15] = 1.f;
    init_id_m34(&ubo[24]);
}

static void make_persp(float ubo[64]) {
    memset(ubo, 0, 256);
    ubo[0] = 1.f; ubo[5] = 16.f / 9.f; ubo[10] = -1.f; ubo[11] = -1.f; ubo[14] = -1.f;
    init_id_m34(&ubo[16]);
}

static vka_dstate make_dstate(void *vbuf, void *ubo0, uint64_t usz0, void *ubo1, uint64_t usz1) {
    vka_dstate d; memset(&d, 0, sizeof d);
    d.has_vp = 1; d.vp[0][2] = 1920.f; d.vp[0][3] = 1080.f;
    d.nattr = 2;
    d.attr[0] = (va_st){NVN_FORMAT_R32F, 12u, 0u};
    d.attr[1] = (va_st){NVN_FORMAT_RGB32F, 0u, 0u};
    d.stream[0] = (vs_st){16u, 0u};
    d.vbuf[0] = (NVNbufferRange){(uint64_t)(uintptr_t)vbuf, 4096u};
    d.b.ubo[0][0] = (vka_range){(uint64_t)(uintptr_t)ubo0, usz0};
    d.b.ubo[0][1] = (vka_range){(uint64_t)(uintptr_t)ubo1, usz1};
    return d;
}

static void test_proj_decode(void) {
    float ubo_ortho[64], ubo_persp[64], mn[2], mx[2];
    make_ortho_1280(ubo_ortho); make_persp(ubo_persp);
    vtx_idx_pos vq[64];
    memset(vq, 0, sizeof vq);
    make_quad_vtx(vq, 640.f, 360.f, 960.f, 540.f, 0.f, 0.f);
    vka_dstate d_o = make_dstate(vq, ubo_ortho, 256u, NULL, 0u);
    g_vka_mm.pass_w = 1920u; g_vka_mm.pass_h = 1080u;
    assert(vka_mm_ubo_xy_bounds(&d_o, 3u, &(p_draw){0, 0, 6, 1, 0, 0}, NULL, 6, mn, mx));
    assert(fabsf(mn[0] - 960.f) < 2.f && fabsf(mx[0] - 1440.f) < 2.f);
    assert(fabsf(mn[1] - 540.f) < 2.f && fabsf(mx[1] - 810.f) < 2.f);
    make_quad_vtx(vq, 0.f, 0.f, 0.25f, 0.1f, -2.f, 0.f);
    vka_dstate d_p = make_dstate(vq, NULL, 0u, ubo_persp, 0u);
    assert(vka_mm_ubo_xy_bounds(&d_p, 3u, &(p_draw){0, 0, 6, 1, 0, 0}, NULL, 6, mn, mx));
    assert(mn[0] >= 958.f && mx[0] <= 1210.f);
}

static int sel_box_1080(float fb[64], vtx_idx_pos *q, int32_t cnt, uint32_t st, uint32_t bl) {
    vka_dstate ds = make_dstate((void *)q, (void *)fb, 256u, NULL, 0u);
    vka_minimap_select_target(1ull, &ds, 3u, &(p_draw){0, 0, cnt, 1, 0, 0}, NULL, 0, 0u, st, 0u, 0xfu, bl);
    return g_vka_mm.cur_hud;
}

static void test_stream_modes(void) {
    float fb[64]; memset(fb, 0, sizeof fb);
    fb[8 + 0] = 2.f / 1920.f; fb[8 + 5] = -2.f / 1080.f; fb[8 + 10] = 1.f;
    fb[8 + 12] = -1.f; fb[8 + 13] = 1.f; fb[8 + 15] = 1.f;
    init_id_m34(&fb[24]);
    vka_img im = { .img = 55ull, .serial = 4ull, .w = 1920u, .h = 1080u, .layers = 1u, .samples = 1u };
    VkRenderingAttachmentInfo sp = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, 30ull, VK_IMAGE_LAYOUT_GENERAL, 0u, 0u };
    VkRect2D area = {{0, 0}, {1920u, 1080u}};
    vtx_idx_pos q_combo[6], q_bar[18];
    make_quad_vtx(q_combo, -60.f, 514.f, 396.f, 626.f, 0.f, 0.f);
    make_quad_vtx(&q_bar[0], 1420.f, 468.f, 1920.f, 524.f, 0.f, 0.f);
    make_quad_vtx(&q_bar[6], 1440.f, 472.f, 1920.f, 520.f, 0.f, 0.f);
    make_quad_vtx(&q_bar[12], 1460.f, 476.f, 1920.f, 516.f, 0.f, 0.f);
    nxhost_companion_minimap_enable(0); nxhost_companion_minimap_enable(1);
    g_f += 2;
    vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM, area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
    /* default: the HUD column is captured */
    vka_minimap_note_draw_wid(KTGL_WID_COMBO);
    (void)sel_box_1080(fb, q_combo, 6, 0u, 1u);
    assert(vka_minimap_on_hud_target() && vka_minimap_skip_draw() == 0);
    /* HUD column kept on the first screen: drawn there, not skipped */
    nxhost_companion_stream_mode(2, 1);
    (void)sel_box_1080(fb, q_combo, 6, 0u, 1u);
    assert(!vka_minimap_on_hud_target() && vka_minimap_skip_draw() == 0);
    /* HUD column hidden: drawn on neither */
    nxhost_companion_stream_mode(2, 2);
    (void)sel_box_1080(fb, q_combo, 6, 0u, 1u);
    assert(!vka_minimap_on_hud_target() && vka_minimap_skip_draw() == 1);
    /* the objective bar is a separate module and is still captured */
    vka_minimap_note_draw_wid(KTGL_WID_OBJECTIVE);
    (void)sel_box_1080(fb, q_bar, 18, 0u, 1u);
    assert(vka_minimap_on_hud_target() && vka_minimap_skip_draw() == 0);
    nxhost_companion_stream_mode(1, 1);
    (void)sel_box_1080(fb, q_bar, 18, 0u, 1u);
    assert(!vka_minimap_on_hud_target() && vka_minimap_skip_draw() == 0);
    /* out-of-range arguments change nothing; then back to the defaults */
    nxhost_companion_stream_mode(3, 1); nxhost_companion_stream_mode(0, 7);
    nxhost_companion_stream_mode(1, 0); nxhost_companion_stream_mode(2, 0);
    vka_minimap_note_draw_wid(KTGL_WID_COMBO);
    (void)sel_box_1080(fb, q_combo, 6, 0u, 1u);
    assert(vka_minimap_on_hud_target() && vka_minimap_skip_draw() == 0);
    vka_minimap_note_draw_wid(0u);
    vka_minimap_pass_end(1ull, &im);
    vka_minimap_present();
}

static void test_late_centre_plate_keeps_staging(void) {
    float fb[64]; memset(fb, 0, sizeof fb);
    fb[8 + 0] = 2.f / 1920.f; fb[8 + 5] = -2.f / 1080.f; fb[8 + 10] = 1.f;
    fb[8 + 12] = -1.f; fb[8 + 13] = 1.f; fb[8 + 15] = 1.f;
    init_id_m34(&fb[24]);
    vka_img im = { .img = 55ull, .serial = 4ull, .w = 1920u, .h = 1080u, .layers = 1u, .samples = 1u };
    VkRenderingAttachmentInfo sp = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, 30ull, VK_IMAGE_LAYOUT_GENERAL, 0u, 0u };
    VkRect2D area = {{0, 0}, {1920u, 1080u}};
    vtx_idx_pos q_heart[6], q_plate[6], q_after[6];
    make_quad_vtx(q_heart, 50.f, 25.f, 94.f, 69.f, 0.f, 0.f);
    make_quad_vtx(q_plate, 859.f, 374.f, 1439.f, 587.f, 0.f, 0.f);
    make_quad_vtx(q_after, 80.f, 25.f, 124.f, 69.f, 0.f, 0.f);
    nxhost_companion_minimap_enable(0); nxhost_companion_minimap_enable(1);
    g_f += 2;
    vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM, area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
    vka_minimap_note_draw_wid(KTGL_WID_HEARTS);
    (void)sel_box_1080(fb, q_heart, 6, 0u, 1u);
    assert(g_vka_mm_tr.cls == 'l' && vka_minimap_on_hud_target());
    vka_minimap_note_draw_wid(KTGL_WID_NONE);
    (void)sel_box_1080(fb, q_plate, 6, 0u, 1u);            /* the untagged plate itself stays on the first screen */
    assert(!vka_minimap_on_hud_target());
    vka_minimap_note_draw_wid(KTGL_WID_HEARTS);
    (void)sel_box_1080(fb, q_after, 6, 0u, 1u);            /* and tagged HUD that follows it in the pass is refused */
    assert(g_vka_mm_tr.cls == 'M' && !vka_minimap_on_hud_target());
    g_vka_mm.saw_lhud_frame = 0;
    vka_minimap_pass_end(1ull, &im);
    assert(g_vka_mm.saw_lhud_frame == 1);                  /* what was captured before the plate is still staged */
    vka_minimap_present();
}

static void test_escort_crop_stays_put_when_marker_pulses(void) {
    g_vka_mm.pass_w = 1920u;
    g_vka_mm.pass_h = 1080u;
    g_vka_mm.escort_anchor_valid = 1;
    g_vka_mm.escort_anchor_y = 583.f;
    g_vka_mm.obj_bounds_init = 1;
    g_vka_mm.obj_umin_x = 1436.f;
    g_vka_mm.obj_umax_x = 1964.f;
    g_vka_mm.obj_umin_y = 470.f;
    g_vka_mm.obj_umax_y = 612.f;
    vka_mm_fit_escort_rect();
    vka_mm_rect first = g_vka_mm.hit_obj;
    assert(first.w >= 590 && first.y <= 447 && first.y + (int)first.h >= 612);
    g_vka_mm.obj_umin_y = 447.f;
    g_vka_mm.obj_umin_x = 1413.f;
    g_vka_mm.hit_obj = (vka_mm_rect){1413, 398, 504, 212};
    vka_mm_fit_escort_rect();
    assert(!memcmp(&first, &g_vka_mm.hit_obj, sizeof first));
    g_test_origin_ll = 1;
    g_vka_mm.escort_anchor_y = 497.f;
    g_vka_mm.obj_umin_y = 468.f;
    g_vka_mm.obj_umax_y = 633.f;
    vka_mm_fit_escort_rect();
    assert(g_vka_mm.hit_obj.y >= 1080 - first.y - (int)first.h - 1
        && g_vka_mm.hit_obj.y <= 1080 - first.y - (int)first.h + 1);
    g_test_origin_ll = 0;
    g_vka_mm.escort_anchor_valid = 0;
    g_vka_mm.hit_obj = (vka_mm_rect){0};
    g_vka_mm.obj_bounds_init = 0;
}

static void test_wid_routing_and_stability(void) {
    float fb[64]; memset(fb, 0, sizeof fb);
    fb[8 + 0] = 2.f / 1920.f; fb[8 + 5] = -2.f / 1080.f; fb[8 + 10] = 1.f;
    fb[8 + 12] = -1.f; fb[8 + 13] = 1.f; fb[8 + 15] = 1.f;
    init_id_m34(&fb[24]);
    vka_img im = { .img = 55ull, .serial = 4ull, .w = 1920u, .h = 1080u, .layers = 1u, .samples = 1u };
    VkRenderingAttachmentInfo sp = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, 30ull, VK_IMAGE_LAYOUT_GENERAL, 0u, 0u };
    VkRect2D area = {{0, 0}, {1920u, 1080u}};
    vtx_idx_pos q_dummy[6], q_combo[6], q_heart_menu[6], q_speech[6], q_wm[12];
    vtx_idx_pos q_bar[18], q_txt[36], q_ic[6], q_ring0[12], q_ring1[12], q_mm[6];
    make_quad_vtx(q_dummy, 960.f, 540.f, 961.f, 541.f, 0.f, 0.f);
    make_quad_vtx(q_combo, -60.f, 514.f, 396.f, 626.f, 0.f, 0.f);
    make_quad_vtx(q_heart_menu, 50.f, 25.f, 94.f, 69.f, 0.f, 0.f);
    make_quad_vtx(q_speech, 520.f, 820.f, 1400.f, 910.f, 0.f, 0.f);
    make_quad_vtx(&q_wm[0], 1450.f, 420.f, 1570.f, 540.f, 0.f, 0.f);
    make_quad_vtx(&q_wm[6], 1450.f, 420.f, 1570.f, 540.f, 0.f, 0.f);
    make_quad_vtx(&q_bar[0], 1420.f, 468.f, 1920.f, 524.f, 0.f, 0.f);
    make_quad_vtx(&q_bar[6], 1440.f, 472.f, 1920.f, 520.f, 0.f, 0.f);
    make_quad_vtx(&q_bar[12], 1460.f, 476.f, 1920.f, 516.f, 0.f, 0.f);
    for (int i = 0; i < 36; i += 6) make_quad_vtx(&q_txt[i], 1493.f, 478.f, 1781.f, 514.f, 0.f, 0.f);
    make_quad_vtx(q_ic, 1443.f, 476.f, 1483.f, 516.f, 0.f, 0.f);
    make_quad_vtx(&q_ring0[0], 1433.f, 466.f, 1493.f, 526.f, 0.f, 0.f);
    make_quad_vtx(&q_ring0[6], 1433.f, 466.f, 1493.f, 526.f, 0.f, 0.f);
    make_quad_vtx(&q_ring1[0], 1363.f, 396.f, 1563.f, 596.f, 0.f, 0.f);
    make_quad_vtx(&q_ring1[6], 1363.f, 396.f, 1563.f, 596.f, 0.f, 0.f);
    make_quad_vtx(q_mm, 1540.f, 698.f, 1880.f, 1038.f, 0.f, 0.f);
    nxhost_companion_minimap_enable(0); nxhost_companion_minimap_enable(1);
    g_vka_mm.mm_ttl = 0u; g_vka_mm.obj_ttl = 0u;
    g_f += 2;
    vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM, area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
    vka_minimap_note_draw_wid((uint8_t)(KTGL_WID_COMBO | KTGL_WID_FLAG_BG));
    assert(sel_box_1080(fb, q_combo, 6, 0u, 1u) == 0 && vka_minimap_skip_draw() == 1);
    assert(g_vka_mm_tr.cls == 'l' && g_vka_mm_tr.wid == KTGL_WID_COMBO && g_vka_mm.pass_lhud_any == 0);
    vka_minimap_note_draw_wid(KTGL_WID_COMBO);
    assert(sel_box_1080(fb, q_combo, 6, 0u, 1u) == 1 && vka_minimap_skip_draw() == 0);
    assert(g_vka_mm_tr.cls == 'l' && g_vka_mm_tr.wid == KTGL_WID_COMBO);
    /* Untraced draws retain routing but do no diagnostic work. */
    assert(!g_vka_mm_tr.on && !g_vka_mm_tr.valid);
    vka_minimap_trace_draw(0, 0, NULL, 0);
    assert(chunk_reads == 0);
    g_vka_mm_tr.on = 1;
    sel_box_1080(fb, q_combo, 6, 0u, 1u);
    assert(g_vka_mm_tr.valid && g_vka_mm_tr.cnt == 6 && g_vka_mm_tr.hb);
    vka_minimap_trace_draw(0, 0, NULL, 0);
    assert(chunk_reads == 1 && !g_vka_mm_tr.valid);
    g_vka_mm_tr.on = 0;
    /* Battle dialogue has its own lower-screen stream; flight panels and their batteries share one. */
    vka_minimap_note_draw_wid(KTGL_WID_SPEECH);
    sel_box_1080(fb, q_speech, 6, 0u, 1u);
    assert(g_vka_mm_tr.cls == 't' && vka_minimap_on_hud_target() && g_vka_mm.hit_fly[3].w == 880u);
    /* Frame 5569 has two balloons in addition to the portrait strip. */
    vtx_idx_pos bubble[6];
    vka_minimap_note_draw_wid(KTGL_WID_BALLOON);
    make_quad_vtx(bubble, 231.f, 636.f, 641.f, 687.f, 0.f, 0.f);
    sel_box_1080(fb, bubble, 6, 0u, 1u);
    assert(g_vka_mm_tr.cls == 't' && vka_minimap_on_hud_target());
    make_quad_vtx(bubble, 1267.f, 524.f, 1509.f, 575.f, 0.f, 0.f);
    sel_box_1080(fb, bubble, 6, 0u, 1u);
    assert(vka_minimap_on_hud_target() && g_vka_mm.hit_fly[4].w >= 1278u && g_vka_mm.hit_fly[4].w <= 1280u);
    assert(g_vka_mm.fly[4].mask_n == 2 && g_vka_mm.hit_fly[3].w == 880u);
    assert(g_vka_mm.air_seen == 0 && g_vka_mm.air_prev == 0);
    vtx_idx_pos q_batt[6];
    make_quad_vtx(q_batt, 309.f, 723.f, 547.f, 771.f, 0.f, 0.f);   /* flight battery cells, measured */
    vka_minimap_note_draw_wid(KTGL_WID_BATTERIES);
    sel_box_1080(fb, q_batt, 6, 0u, 1u);
    assert(g_vka_mm_tr.cls == 'l' && g_vka_mm.hit_fly[0].w == 0u);   /* ground batteries stay with the status family */
    vka_minimap_note_draw_wid(KTGL_WID_AIR);
    sel_box_1080(fb, q_speech, 6, 0u, 1u);
    assert(g_vka_mm_tr.cls == 'a' && vka_minimap_on_hud_target() && g_vka_mm.air_seen == 1);
    vka_minimap_note_draw_wid(KTGL_WID_BATTERIES);
    sel_box_1080(fb, q_batt, 6, 0u, 1u);
    assert(g_vka_mm_tr.cls == 'a' && g_vka_mm.hit_fly[0].w >= 880u);   /* in flight they follow the weapon panels */
    vka_minimap_note_draw_wid(KTGL_WID_MENU);   /* back to the game target, as the speech draw used to leave it */
    sel_box_1080(fb, q_speech, 6, 0u, 1u);
    assert(!vka_minimap_on_hud_target());
    vka_minimap_note_draw_wid(KTGL_WID_MENU);
    assert(sel_box_1080(fb, q_heart_menu, 6, 0u, 1u) == 0);
    vka_minimap_note_draw_wid(KTGL_WID_WORLD_MARKER);
    assert(sel_box_1080(fb, q_wm, 12, 0u, 1u) == 0);
    vka_minimap_note_draw_wid(KTGL_WID_OBJECTIVE);
    assert(sel_box_1080(fb, q_bar, 18, 0u, 1u) == 1 && vka_minimap_on_hud_target());
    assert(sel_box_1080(fb, q_txt, 36, 0u, 1u) == 1 && sel_box_1080(fb, q_ic, 6, 0u, 1u) == 1);
    vka_mm_rect obj_r0 = g_vka_mm.hit_obj;
    assert(sel_box_1080(fb, q_ring0, 12, 0u, 1u) == 1 && memcmp(&obj_r0, &g_vka_mm.hit_obj, sizeof obj_r0) == 0);
    assert(sel_box_1080(fb, q_ring1, 12, 0u, 1u) == 1 && memcmp(&obj_r0, &g_vka_mm.hit_obj, sizeof obj_r0) == 0);
    vka_minimap_note_draw_wid(KTGL_WID_MINIMAP);
    assert(sel_box_1080(fb, q_mm, 6, 0u, 1u) == 1);
    vka_mm_rect mm_r0 = g_vka_mm.hit_mm;
    vtx_idx_pos label[6], line[6];
    make_quad_vtx(label, 1242.f, 980.f, 1559.f, 1060.f, 0.f, 0.f);
    make_quad_vtx(line, 1542.f, 901.f, 1750.f, 1028.f, 0.f, 0.f);
    vtx_idx_pos pickup[6];
    make_quad_vtx(pickup, 1454.f, 285.f, 2022.f, 321.f, 0.f, 0.f);
    vka_minimap_note_draw_wid(KTGL_WID_PICKUP);
    nxhost_companion_stream_mode(2, VKA_MM_ON_FIRST);
    assert(sel_box_1080(fb, pickup, 6, 0u, 1u) == 0 && !g_vka_mm.hit_pickup.w);
    nxhost_companion_stream_mode(2, VKA_MM_ON_NEITHER);
    (void)sel_box_1080(fb, pickup, 6, 0u, 1u);
    assert(vka_minimap_skip_draw() && !g_vka_mm.hit_pickup.w);
    nxhost_companion_stream_mode(2, VKA_MM_ON_SECOND);
    assert(sel_box_1080(fb, pickup, 6, 0u, 1u) == 1 && g_vka_mm_tr.cls == 'p');
    assert(g_vka_mm.hit_pickup.x == 1454 && g_vka_mm.hit_pickup.x + (int)g_vka_mm.hit_pickup.w == 1920);
    vtx_idx_pos currency[6];
    make_quad_vtx(currency, 1504.f, 25.f, 1920.f, 79.f, 0.f, 0.f);
    vka_mm_rect pickup_crop = g_vka_mm.hit_pickup;
    vka_minimap_note_draw_wid(KTGL_WID_CURRENCY);
    (void)sel_box_1080(fb, currency, 6, 0u, 1u);
    assert(g_vka_mm_tr.cls == 'p' && vka_minimap_on_hud_target());
    assert(g_vka_mm.hit_currency.w >= 416 && g_vka_mm.hit_currency.y < 30);
    assert(!memcmp(&pickup_crop, &g_vka_mm.hit_pickup, sizeof pickup_crop));
    assert(!memcmp(&mm_r0, &g_vka_mm.hit_mm, sizeof mm_r0));
    vka_minimap_note_draw_wid(KTGL_WID_MM_LABEL);
    nxhost_companion_stream_mode(0, VKA_MM_ON_FIRST);
    assert(sel_box_1080(fb, label, 6, 0u, 1u) == 0 && !g_vka_mm.hit_alert.w);
    nxhost_companion_stream_mode(0, VKA_MM_ON_NEITHER);
    (void)sel_box_1080(fb, label, 6, 0u, 1u);
    assert(vka_minimap_skip_draw() && !g_vka_mm.hit_alert.w);
    nxhost_companion_stream_mode(0, VKA_MM_ON_SECOND);
    assert(sel_box_1080(fb, label, 6, 0u, 1u) == 1 && g_vka_mm_tr.cls == 'm');
    vka_mm_rect saved_alert = g_vka_mm.hit_alert;
    assert(saved_alert.x == 1242 && saved_alert.w >= 317 && saved_alert.w <= 318 && saved_alert.y == 980 && saved_alert.h == 80);
    vka_minimap_note_draw_wid(KTGL_WID_MM_LINK);
    assert(sel_box_1080(fb, line, 6, 0u, 1u) == 1 && g_vka_mm_tr.cls == 'm');
    assert(!memcmp(&saved_alert, &g_vka_mm.hit_alert, sizeof saved_alert));
    assert(!memcmp(&mm_r0, &g_vka_mm.hit_mm, sizeof mm_r0));
    vka_minimap_note_draw_wid(KTGL_WID_MINIMAP);
    assert(sel_box_1080(fb, q_dummy, 6, 0u, 1u) == 0 && g_vka_mm_tr.cls == '-' && memcmp(&mm_r0, &g_vka_mm.hit_mm, sizeof mm_r0) == 0);
    vtx_idx_pos q_mm_in[6], q_mm_left[6], q_allies[6], q_ko_ctr[6], q_obj_left[6], q_obj_ext[6];
    make_quad_vtx(q_mm_in, 1700.f, 860.f, 1720.f, 880.f, 0.f, 0.f);
    make_quad_vtx(q_mm_left, 100.f, 100.f, 200.f, 200.f, 0.f, 0.f);
    make_quad_vtx(q_allies, 40.f, 200.f, 590.f, 300.f, 0.f, 0.f);
    make_quad_vtx(q_ko_ctr, 820.f, 100.f, 1100.f, 150.f, 0.f, 0.f);
    make_quad_vtx(q_obj_left, 80.f, 100.f, 260.f, 160.f, 0.f, 0.f);
    make_quad_vtx(q_obj_ext, 1320.f, 390.f, 1500.f, 430.f, 0.f, 0.f);
    assert(sel_box_1080(fb, q_mm_in, 6, 0u, 1u) == 1 && memcmp(&mm_r0, &g_vka_mm.hit_mm, sizeof mm_r0) == 0);
    assert(sel_box_1080(fb, q_mm_left, 6, 0u, 1u) == 0 && g_vka_mm_tr.cls == '-');
    vtx_idx_pos q_cleft[6], q_gzero[6], q_non_hud[6], q_bar_empty[6];
    make_quad_vtx(q_cleft, -60.f, 506.f, -52.f, 514.f, 0.f, 0.f);
    make_quad_vtx(q_gzero, 118.f, 88.f, 118.f, 88.f, 0.f, 0.f);
    make_quad_vtx(q_non_hud, 700.f, 100.f, 850.f, 160.f, 0.f, 0.f);
    make_quad_vtx(q_bar_empty, -118.f, 1008.f, 382.f, 1040.f, 0.f, 0.f);
    assert(sel_box_1080(fb, q_non_hud, 6, 0u, 1u) == 0 && g_vka_mm_tr.cls == '-');
    vka_minimap_note_draw_wid(KTGL_WID_COMBO);
    assert(sel_box_1080(fb, q_cleft, 6, 0u, 1u) == 1 && g_vka_mm_tr.cls == 'l');
    vka_minimap_note_draw_wid(KTGL_WID_LEFT_OTHER);
    (void)sel_box_1080(fb, q_bar_empty, 6, 0u, 1u);
    assert(g_vka_mm_tr.cls == 'l' && vka_minimap_on_hud_target());
    vka_minimap_note_draw_wid(KTGL_WID_GAUGE);
    assert(sel_box_1080(fb, q_gzero, 6, 0u, 1u) == 1 && g_vka_mm_tr.cls == 'l');
    vka_minimap_note_draw_wid(KTGL_WID_ALLIES);
    (void)sel_box_1080(fb, q_allies, 6, 0u, 1u);
    assert(g_vka_mm_tr.cls == 'l' && g_vka_mm.lfam_on[1] && fabsf(g_vka_mm.lfam[1][2] - g_vka_mm.lfam[1][0] - 550.f) < 0.5f);
    vka_minimap_note_draw_wid(KTGL_WID_KO_COUNT);                 /* by source: no screen strip refuses it */
    (void)sel_box_1080(fb, q_ko_ctr, 6, 0u, 1u);
    assert(g_vka_mm_tr.cls == 'l' && vka_minimap_on_hud_target() && g_vka_mm.lfam_on[VKA_LHUD_FAM_KO]);
    vka_minimap_note_draw_wid(KTGL_WID_OBJECTIVE);
    assert(sel_box_1080(fb, q_obj_left, 6, 0u, 1u) == 0 && g_vka_mm_tr.cls == '-');
    assert(sel_box_1080(fb, q_non_hud, 6, 0u, 1u) == 0 && g_vka_mm_tr.cls == '-');
    assert(sel_box_1080(fb, q_obj_ext, 6, 0u, 1u) == 1 && g_vka_mm.hit_obj.x <= 1320 && g_vka_mm.hit_obj.y <= 390);
    uint8_t saved_hide = g_vka_mm.wid_dest[KTGL_WID_ITEMS];
    g_vka_mm.wid_dest[KTGL_WID_ITEMS] = KTGL_DEST_HIDE;
    vka_minimap_note_draw_wid(KTGL_WID_ITEMS);
    (void)sel_box_1080(fb, q_combo, 6, 0u, 1u);
    assert(g_vka_mm_tr.cls == 'h' && vka_minimap_skip_draw() == 1);
    g_vka_mm.wid_dest[KTGL_WID_ITEMS] = saved_hide;
    vka_minimap_note_draw_wid(KTGL_WID_COMBO);
    assert(sel_box_1080(fb, q_combo, 6, 0u, 1u) == 1 && vka_minimap_skip_draw() == 0);
    vka_minimap_note_draw_wid(KTGL_WID_NONE);
    vka_minimap_pass_end(1ull, &im);
    assert(g_vka_mm.saw_lhud_frame == 1 && g_vka_mm.saw_mm_frame == 1);
    assert(g_vka_mm.saw_alert && g_vka_mm.saw_pickup && g_vka_mm.saw_currency);
    vka_minimap_present();
    assert(g_vka_mm.alert_ttl == 3u && g_vka_mm.pickup_ttl == 3u);
    int32_t alert_meta[5] = {0,0,77,1,1};
    unsigned epoch = g_vka_mm.alert_epoch;
    for (int k = 0; k < 3; ++k) vka_minimap_present();
    assert(!g_vka_mm.alert_ttl && g_vka_mm.alert_epoch != epoch);
    /* A new notification must not publish the previous label while waiting for its fence. */
    g_vka_mm.alert_ttl = 3u;
    assert(!nxhost_companion_map_alert(NULL, 0, alert_meta) && !alert_meta[3]);
    vka_mm_clear_learned_state();
    assert(!nxhost_companion_map_alert(NULL, 0, alert_meta));
    for (int k = 0; k < 5; ++k) assert(alert_meta[k] == 0);
    /* Move the map and the objective into the old left HUD band, in separate
     * passes. Their tags must still select the correct stream and crop. */
    nxhost_companion_minimap_enable(0); nxhost_companion_minimap_enable(1);
    g_f += 2;
    vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM, area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
    vka_minimap_note_draw_wid(KTGL_WID_OBJECTIVE);
    assert(sel_box_1080(fb, q_obj_left, 6, 0u, 1u) == 1 && g_vka_mm_tr.cls == 'o');
    assert(g_vka_mm.hit_obj.x <= 80 && g_vka_mm.hit_obj.x + (int)g_vka_mm.hit_obj.w >= 260);
    vka_minimap_note_draw_wid(KTGL_WID_SPEECH);
    (void)sel_box_1080(fb, q_obj_left, 6, 0u, 1u);
    assert(g_vka_mm_tr.cls == 't' && g_vka_mm.hit_fly[3].x <= 80);   /* dialogue keeps its own stream wherever it is drawn */
    vka_minimap_pass_end(1ull, &im);
    vka_minimap_present();
    g_f += 2;
    vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM, area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
    make_quad_vtx(q_mm_left, 80.f, 100.f, 420.f, 440.f, 0.f, 0.f);
    vka_minimap_note_draw_wid(KTGL_WID_MINIMAP);
    assert(sel_box_1080(fb, q_mm_left, 6, 0u, 1u) == 1 && g_vka_mm_tr.cls == 'm');
    assert(g_vka_mm.hit_mm.x == 80 && g_vka_mm.hit_mm.y == 100 && g_vka_mm.hit_mm.w == 340);
    assert(!g_vka_mm.pass_lhud_any);
    vka_minimap_pass_end(1ull, &im);
    vka_minimap_present();
}

static void test_zero_area_minimap_and_present_reset(void) {
    float fb[64]; memset(fb, 0, sizeof fb);
    fb[8 + 0] = 2.f / 1920.f; fb[8 + 5] = -2.f / 1080.f; fb[8 + 10] = 1.f;
    fb[8 + 12] = -1.f; fb[8 + 13] = 1.f; fb[8 + 15] = 1.f;
    init_id_m34(&fb[24]);
    vka_img im = { .img = 55ull, .serial = 4ull, .w = 1920u, .h = 1080u, .layers = 1u, .samples = 1u };
    VkRenderingAttachmentInfo sp = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, 30ull, VK_IMAGE_LAYOUT_GENERAL, 0u, 0u };
    VkRect2D area = {{0, 0}, {1920u, 1080u}};
    vtx_idx_pos q_mm[6], q_int[192], q_edge_mm[6], q_zero[6], q_sub[6];
    make_quad_vtx(q_mm, 1530.f, 688.f, 1890.f, 1048.f, 0.f, 0.f);
    for (int i = 0; i < 192; i += 6) make_quad_vtx(&q_int[i], 1669.f, 739.f, 1876.f, 962.f, 0.f, 0.f);
    make_quad_vtx(q_edge_mm, 1550.f, 860.f, 1603.f, 913.f, 0.f, 0.f);
    make_quad_vtx(q_zero, 960.f, 540.f, 960.f, 540.f, 0.f, 0.f);
    make_quad_vtx(q_sub, 960.f, 540.f, 960.7f, 540.7f, 0.f, 0.f);
    vtx_idx_pos q_bg[6], q_fs[6];
    make_quad_vtx(q_bg, 1494.f, 652.f, 1926.f, 1084.f, 0.f, 0.f);
    make_quad_vtx(q_fs, 0.f, 0.f, 1920.f, 1080.f, 0.f, 0.f);
    nxhost_companion_minimap_enable(0); nxhost_companion_minimap_enable(1);
    g_f += 2;
    vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM, area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
    vka_minimap_note_draw_wid(KTGL_WID_MENU);
    assert(sel_box_1080(fb, q_fs, 6, 0u, 0u) == 0 && g_vka_mm_tr.cls == 'F' && g_vka_mm_tr.wid == KTGL_WID_MENU);
    vka_minimap_pass_end(1ull, &im);
    vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM, area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
    vka_minimap_note_draw_wid(KTGL_WID_MINIMAP);
    assert(sel_box_1080(fb, q_bg, 6, 0u, 1u) == 1 && g_vka_mm.hit_mm.w == 432u);
    assert(sel_box_1080(fb, q_mm, 6, 0u, 1u) == 1 && g_vka_mm.hit_mm.w == 360u);
    vka_mm_rect mm_r0 = g_vka_mm.hit_mm;
    assert(sel_box_1080(fb, q_int, 192, 0u, 1u) == 1 && memcmp(&mm_r0, &g_vka_mm.hit_mm, sizeof mm_r0) == 0);
    assert(sel_box_1080(fb, q_edge_mm, 6, 0u, 1u) == 1 && g_vka_mm_tr.cls == 'm');
    vka_dstate ds_z = make_dstate((void *)q_zero, (void *)fb, 256u, NULL, 0u);
    int sel_z = vka_minimap_select_target(1ull, &ds_z, 3u, &(p_draw){0, 0, 6, 1, 0, 0}, NULL, 0, 0u, 0u, 0u, 0xfu, 1u);
    assert(sel_z == 0 && vka_minimap_skip_draw() == 1 && g_vka_mm_tr.cls == 'm');
    vka_dstate ds_s = make_dstate((void *)q_sub, (void *)fb, 256u, NULL, 0u);
    int sel_s = vka_minimap_select_target(1ull, &ds_s, 3u, &(p_draw){0, 0, 6, 1, 0, 0}, NULL, 0, 0u, 0u, 0u, 0xfu, 1u);
    assert(sel_s == 0 && vka_minimap_skip_draw() == 1 && g_vka_mm_tr.cls == 'm');
    assert(memcmp(&mm_r0, &g_vka_mm.hit_mm, sizeof mm_r0) == 0);
    vka_minimap_note_draw_wid((uint8_t)(KTGL_WID_COMBO | KTGL_WID_FLAG_BG));
    assert(g_vka_mm.cur_wid == KTGL_WID_COMBO && g_vka_mm.cur_wid_bg == 1u);
    vka_minimap_pass_end(1ull, &im);
    vka_minimap_present();
    assert(g_vka_mm.cur_wid == 0u && g_vka_mm.cur_wid_bg == 0u);
    g_vka_mm.fr_wid_seen = 0; g_vka_mm.prev_fr_wid_seen = 0;
}

static void test_menu_modal_blocks_tagged_and_untagged_scroll(void) {
    float fb[64]; memset(fb, 0, sizeof fb);
    fb[8 + 0] = 2.f / 1920.f; fb[8 + 5] = -2.f / 1080.f; fb[8 + 10] = 1.f;
    fb[8 + 12] = -1.f; fb[8 + 13] = 1.f; fb[8 + 15] = 1.f;
    init_id_m34(&fb[24]);
    vka_img im = { .img = 55ull, .serial = 4ull, .w = 1920u, .h = 1080u, .layers = 1u, .samples = 1u };
    VkRenderingAttachmentInfo sp = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, 30ull, VK_IMAGE_LAYOUT_GENERAL, 0u, 0u };
    VkRect2D area = {{0, 0}, {1920u, 1080u}};
    vtx_idx_pos q_q0[6], q_q1[6], q_q2[6], q_hd[6], q_panel[6], q_small_m[6], q_ht[6];
    make_quad_vtx(q_q0, 1420.f, 470.f, 1520.f, 540.f, 0.f, 0.f);
    make_quad_vtx(q_q1, 100.f, 120.f, 200.f, 220.f, 0.f, 0.f);
    make_quad_vtx(q_q2, 1650.f, 800.f, 1750.f, 900.f, 0.f, 0.f);
    make_quad_vtx(q_hd, 0.f, 0.f, 1920.f, 68.f, 0.f, 0.f);
    make_quad_vtx(q_panel, 40.f, 80.f, 520.f, 920.f, 0.f, 0.f);
    make_quad_vtx(q_small_m, 1410.f, 445.f, 1522.f, 557.f, 0.f, 0.f);
    make_quad_vtx(q_ht, 50.f, 25.f, 94.f, 69.f, 0.f, 0.f);
    nxhost_companion_minimap_enable(0); nxhost_companion_minimap_enable(1);
    /* 1. Late header band sets prev_fr_menu_band so Frame 2 content before header stays on Display 0 */
    g_f += 2;
    vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM, area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
    vka_minimap_note_draw_wid(KTGL_WID_MENU);
    assert(sel_box_1080(fb, q_hd, 6, 0u, 1u) == 0 && g_vka_mm.fr_menu_band == 1);
    vka_minimap_pass_end(1ull, &im); vka_minimap_present();
    g_f += 2;
    vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM, area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
    assert(g_vka_mm.pass_modal == 1);
    vka_minimap_note_draw_wid(KTGL_WID_OBJECTIVE); assert(sel_box_1080(fb, q_q0, 6, 0u, 1u) == 0 && g_vka_mm_tr.cls == 'M');
    vka_minimap_note_draw_wid(KTGL_WID_BTN_GUIDE); assert(sel_box_1080(fb, q_q1, 6, 0u, 1u) == 0 && g_vka_mm_tr.cls == 'M');
    vka_minimap_note_draw_wid(KTGL_WID_MINIMAP); assert(sel_box_1080(fb, q_q2, 6, 0u, 1u) == 0 && g_vka_mm_tr.cls == 'M');
    vka_minimap_note_draw_wid((uint8_t)(KTGL_WID_COMBO | KTGL_WID_FLAG_BG));
    assert(sel_box_1080(fb, q_q1, 6, 0u, 1u) == 0 && vka_minimap_skip_draw() == 0 && g_vka_mm_tr.cls == 'M');
    vka_minimap_note_draw_wid(0u);
    assert(sel_box_1080(fb, q_q0, 6, 0u, 1u) == 0 && sel_box_1080(fb, q_q1, 6, 0u, 1u) == 0 && sel_box_1080(fb, q_q2, 6, 0u, 1u) == 0);
    vka_minimap_pass_end(1ull, &im); vka_minimap_present();
    /* 2. Small battle MENU sprite (112x112) does not suppress battle capture; tall menu panel does; untagged stays on Display 0 */
    g_f += 2;
    vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM, area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
    assert(g_vka_mm.pass_modal == 0);
    vka_minimap_note_draw_wid(KTGL_WID_MENU); assert(sel_box_1080(fb, q_small_m, 6, 0u, 1u) == 0 && g_vka_mm.pass_modal == 0);
    vka_minimap_note_draw_wid(KTGL_WID_HEARTS); assert(sel_box_1080(fb, q_ht, 6, 0u, 1u) == 1);
    vka_minimap_note_draw_wid(0u);
    assert(sel_box_1080(fb, q_q1, 6, 0u, 1u) == 0 && sel_box_1080(fb, q_q0, 6, 0u, 1u) == 0 && sel_box_1080(fb, q_q2, 6, 0u, 1u) == 0);
    vka_minimap_note_draw_wid(KTGL_WID_MENU); assert(sel_box_1080(fb, q_panel, 6, 0u, 1u) == 0 && g_vka_mm.pass_modal == 1);
    vka_minimap_note_draw_wid(KTGL_WID_OBJECTIVE); assert(sel_box_1080(fb, q_q0, 6, 0u, 1u) == 0 && g_vka_mm_tr.cls == 'M');
    vka_minimap_pass_end(1ull, &im); vka_minimap_present();
    g_vka_mm.fr_menu_band = 0; g_vka_mm.prev_fr_menu_band = 0;
    g_vka_mm.fr_wid_seen = 0; g_vka_mm.prev_fr_wid_seen = 0;
}

static void test_menu_modal_opaque_multipass_and_onfirst(void) {
    float fb[64]; memset(fb, 0, sizeof fb);
    fb[8 + 0] = 2.f / 1920.f; fb[8 + 5] = -2.f / 1080.f; fb[8 + 10] = 1.f;
    fb[8 + 12] = -1.f; fb[8 + 13] = 1.f; fb[8 + 15] = 1.f;
    init_id_m34(&fb[24]);
    vka_img im = { .img = 55ull, .serial = 4ull, .w = 1920u, .h = 1080u, .layers = 1u, .samples = 1u };
    VkRenderingAttachmentInfo sp = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, 30ull, VK_IMAGE_LAYOUT_GENERAL, 0u, 0u };
    VkRect2D area = {{0, 0}, {1920u, 1080u}};
    vtx_idx_pos q_panel[6], q_cmod[6], q_zero[6], q_q0[6], q_q1[6];
    make_quad_vtx(q_panel, 40.f, 80.f, 520.f, 920.f, 0.f, 0.f);
    make_quad_vtx(q_cmod, 360.f, 180.f, 1560.f, 820.f, 0.f, 0.f);
    make_quad_vtx(q_zero, 960.f, 540.f, 960.f, 540.f, 0.f, 0.f);
    make_quad_vtx(q_q0, 1420.f, 470.f, 1520.f, 540.f, 0.f, 0.f);
    make_quad_vtx(q_q1, 100.f, 120.f, 200.f, 220.f, 0.f, 0.f);
    g_f += 2;
    vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM, area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
    vka_minimap_note_draw_wid(KTGL_WID_MENU);
    assert(sel_box_1080(fb, q_panel, 6, 0u, 0u) == 0 && g_vka_mm.pass_modal == 1);
    vka_minimap_pass_end(1ull, &im); vka_minimap_present();
    g_f += 2;
    vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM, area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
    vka_minimap_note_draw_wid(0u);
    assert(sel_box_1080(fb, q_cmod, 6, 0u, 1u) == 0 && g_vka_mm.pass_modal == 1 && g_vka_mm.fr_modal == 1);
    vka_minimap_pass_end(1ull, &im);
    vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM, area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
    assert(g_vka_mm.pass_modal == 1);
    vka_minimap_note_draw_wid(KTGL_WID_OBJECTIVE); assert(sel_box_1080(fb, q_q0, 6, 0u, 1u) == 0 && g_vka_mm_tr.cls == 'M');
    vka_minimap_pass_end(1ull, &im); vka_minimap_present();
    nxhost_companion_stream_mode(2, VKA_MM_ON_FIRST); nxhost_companion_stream_mode(0, VKA_MM_ON_FIRST);
    g_f += 2;
    vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM, area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
    vka_minimap_note_draw_wid((uint8_t)(KTGL_WID_COMBO | KTGL_WID_FLAG_BG));
    assert(sel_box_1080(fb, q_q1, 6, 0u, 1u) == 0 && vka_minimap_skip_draw() == 0);
    vka_minimap_note_draw_wid(KTGL_WID_MINIMAP);
    assert(sel_box_1080(fb, q_zero, 6, 0u, 1u) == 0 && vka_minimap_skip_draw() == 0);
    vka_minimap_pass_end(1ull, &im); vka_minimap_present();
    nxhost_companion_stream_mode(2, VKA_MM_ON_SECOND); nxhost_companion_stream_mode(0, VKA_MM_ON_SECOND);
    g_vka_mm.fr_menu_band = 0; g_vka_mm.prev_fr_menu_band = 0;
    g_vka_mm.fr_wid_seen = 0; g_vka_mm.prev_fr_wid_seen = 0;
}

static void test_modal_stencil_stale_rect_and_inactive_meta(void) {
    float fb[64]; memset(fb, 0, sizeof fb);
    fb[8 + 0] = 2.f / 1920.f; fb[8 + 5] = -2.f / 1080.f; fb[8 + 10] = 1.f;
    fb[8 + 12] = -1.f; fb[8 + 13] = 1.f; fb[8 + 15] = 1.f;
    init_id_m34(&fb[24]);
    vka_img im = { .img = 55ull, .serial = 4ull, .w = 1920u, .h = 1080u, .layers = 1u, .samples = 1u };
    VkRenderingAttachmentInfo sp = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, 30ull, VK_IMAGE_LAYOUT_GENERAL, 0u, 0u };
    VkRect2D area = {{0, 0}, {1920u, 1080u}};
    vtx_idx_pos q_sten[6], q_band[6], q_ring[12];
    make_quad_vtx(q_sten, 1480.f, 700.f, 1840.f, 1020.f, 0.f, 0.f);
    make_quad_vtx(q_band, 0.f, 0.f, 1920.f, 72.f, 0.f, 0.f);
    make_quad_vtx(&q_ring[0], 1440.f, 440.f, 1520.f, 520.f, 0.f, 0.f);
    make_quad_vtx(&q_ring[6], 1440.f, 440.f, 1520.f, 520.f, 0.f, 0.f);
    nxhost_companion_minimap_enable(0); nxhost_companion_minimap_enable(1);
    nxhost_companion_stream_mode(0, VKA_MM_ON_NEITHER);
    g_vka_mm.hit_obj = (vka_mm_rect){1420, 440, 480u, 96u};
    g_vka_mm.hit_mm = (vka_mm_rect){1500, 740, 320u, 320u};
    g_vka_mm.learn_mm_w = 1920u; g_vka_mm.learn_mm_h = 1080u;
    g_f += 2;
    vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM, area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
    vka_minimap_note_draw_wid(0u);
    assert(sel_box_1080(fb, q_band, 6, 0u, 1u) == 0 && g_vka_mm.pass_modal == 1);
    assert(g_vka_mm.hit_obj.w == 0u && g_vka_mm.hit_mm.w == 0u && g_vka_mm.learn_mm_w == 0u);
    assert(sel_box_1080(fb, q_sten, 6, 1u, 1u) == 0);
    assert(vka_minimap_skip_draw() == 0 && g_vka_mm.pass_mm_hit == 0 && g_vka_mm_tr.cls == 'M');
    vka_minimap_pass_end(1ull, &im); vka_minimap_present();
    nxhost_companion_stream_mode(0, VKA_MM_ON_SECOND);
    for (uint32_t k = 0u; k <= VKA_MM_TTL; k++) {
        g_f += 2;
        vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM, area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
        vka_minimap_pass_end(1ull, &im); vka_minimap_present();
    }
    g_f += 2;
    vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM, area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
    vka_minimap_note_draw_wid(KTGL_WID_OBJECTIVE);
    assert(sel_box_1080(fb, q_ring, 12, 0u, 1u) == 0);
    vka_minimap_pass_end(1ull, &im); vka_minimap_present();
    g_vka_mm.obj.ready_w = 400u; g_vka_mm.obj.ready_h = 80u;
    g_vka_mm.obj_ttl = 0u; g_vka_mm.saw_obj_frame = 0;
    atomic_store_explicit(&g_vka_mm.obj.pending_valid, 0, memory_order_relaxed);
    int32_t meta[4] = {1, 1, 0, 1};
    assert(nxhost_companion_objective(NULL, 0, meta) == 0);
    assert(meta[0] == 0 && meta[1] == 0 && meta[3] == 0);
    g_vka_mm.obj.ready_w = 0u; g_vka_mm.obj.ready_h = 0u;
    g_vka_mm.fr_menu_band = 0; g_vka_mm.prev_fr_menu_band = 0;
    g_vka_mm.fr_wid_seen = 0; g_vka_mm.prev_fr_wid_seen = 0;
}

static void test_no_companion_keeps_main_target(void) {
    vka_img im = { .img = 55ull, .w = 1920u, .h = 1080u, .layers = 1u, .samples = 1u };
    VkRenderingAttachmentInfo sp = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, 30ull, VK_IMAGE_LAYOUT_GENERAL, 0u, 0u };
    VkRect2D area = {{0, 0}, {1920u, 1080u}};
    int32_t meta[5] = {0};
    nxhost_companion_minimap_enable(0);
    nxhost_companion_minimap(NULL, 0, meta);
    nxhost_companion_objective(NULL, 0, meta);
    for (int on = 0; on <= 1; on++) {
        if (on) nxhost_companion_minimap_enable(1);
        vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM,
            area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
        assert(g_vka_mm.in_hud_pass == on);
        assert(g_vka_mm.cur_hud == 0 && !vka_minimap_skip_draw());
        vka_minimap_pass_end(1ull, &im);
    }
    nxhost_companion_minimap_enable(0);
    vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM,
        area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
    assert(g_vka_mm.in_hud_pass == 0 && g_vka_mm.cur_hud == 0 && !vka_minimap_skip_draw());
}

/* Frame generation with the companion closed: the pass is watched only for the composition (one opaque full-screen draw); the window texture is
   snapshotted at the next draw (the HUD's first), or at the pass's end when none follows; nothing is redirected; neither wanted: no pass */
static void test_fgui_snapshot_after_composition(void) {
    float fb_ortho[64]; memset(fb_ortho, 0, sizeof fb_ortho);
    fb_ortho[8 + 0] = 2.f / 1920.f; fb_ortho[8 + 5] = -2.f / 1080.f; fb_ortho[8 + 10] = 1.f;
    fb_ortho[8 + 12] = -1.f; fb_ortho[8 + 13] = 1.f; fb_ortho[8 + 15] = 1.f;
    init_id_m34(&fb_ortho[24]);
    vtx_idx_pos q_full[6], q_hud[6];
    make_quad_vtx(q_full, 0.f, 0.f, 1920.f, 1080.f, 0.f, 0.f);
    make_quad_vtx(q_hud, 1420.f, 468.f, 1780.f, 524.f, 0.f, 0.f);
    vka_img im = { .img = 55ull, .serial = 4ull, .w = 1920u, .h = 1080u, .layers = 1u, .samples = 1u };
    VkRenderingAttachmentInfo sp = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, 30ull, VK_IMAGE_LAYOUT_GENERAL, 0u, 0u };
    VkRect2D area = {{0, 0}, {1920u, 1080u}};
    nxhost_companion_minimap_enable(0); g_fgui_on = 1; g_fgui_snaps = 0; g_f++;
    vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM, area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
    assert(g_vka_mm.in_hud_pass == 1 && g_vka_mm.pass_mm_on == 0);
    vka_dstate ds_full = make_dstate((void *)q_full, (void *)fb_ortho, 256u, NULL, 0u);
    assert(vka_minimap_select_target(1ull, &ds_full, 3u, &(p_draw){0, 0, 6, 1, 0, 0}, NULL, 0, 0u, 0u, 0u, 0xfu, 0u) == 0);
    assert(g_vka_mm.pass_opaque_fs == 1 && g_vka_mm.fgui_pending == 1 && g_fgui_snaps == 0);
    vka_dstate ds_hud = make_dstate((void *)q_hud, (void *)fb_ortho, 256u, NULL, 0u);
    assert(vka_minimap_select_target(1ull, &ds_hud, 3u, &(p_draw){0, 0, 6, 1, 0, 0}, NULL, 0, 0u, 0u, 0u, 0xfu, 1u) == 0);
    assert(g_fgui_snaps == 1 && g_fgui_w == 1920u && g_fgui_h == 1080u && g_vka_mm.fgui_pending == 0);
    assert(vka_mm_fgui_rebegun_take() == 1 && vka_mm_fgui_rebegun_take() == 0);
    assert(g_vka_mm.cur_hud == 0 && !vka_minimap_skip_draw());   /* nothing redirected or hidden */
    vka_minimap_select_target(1ull, &ds_hud, 3u, &(p_draw){0, 0, 6, 1, 0, 0}, NULL, 0, 0u, 0u, 0u, 0xfu, 1u);
    assert(g_fgui_snaps == 1);   /* one snapshot per composition */
    vka_minimap_pass_end(1ull, &im);
    assert(g_fgui_snaps == 1);
    vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM, area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
    vka_minimap_select_target(1ull, &ds_full, 3u, &(p_draw){0, 0, 6, 1, 0, 0}, NULL, 0, 0u, 0u, 0u, 0xfu, 0u);
    vka_minimap_pass_end(1ull, &im);
    assert(g_fgui_snaps == 2 && vka_mm_fgui_rebegun_take() == 0);   /* no HUD after it: at the pass's end, no pass restarted */
    g_fgui_on = 0;
    vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM, area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
    assert(g_vka_mm.in_hud_pass == 0);
    vka_minimap_pass_abort();
    nxhost_companion_minimap_enable(1);
}

static void test_per_source_masks(void) {
    float fb[64]; memset(fb, 0, sizeof fb);
    fb[8 + 0] = 2.f / 1920.f; fb[8 + 5] = -2.f / 1080.f; fb[8 + 10] = 1.f;
    fb[8 + 12] = -1.f; fb[8 + 13] = 1.f; fb[8 + 15] = 1.f;
    init_id_m34(&fb[24]);
    vka_img im = { .img = 55ull, .serial = 4ull, .w = 1920u, .h = 1080u, .layers = 1u, .samples = 1u };
    VkRenderingAttachmentInfo sp = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, 30ull, VK_IMAGE_LAYOUT_GENERAL, 0u, 0u };
    VkRect2D area = {{0, 0}, {1920u, 1080u}};
    vtx_idx_pos q_heart[6], q_gear[6], q_zl[6], q_rt[6], q_key[6];
    make_quad_vtx(q_heart, 50.f, 25.f, 454.f, 69.f, 0.f, 0.f);
    make_quad_vtx(q_gear, 40.f, 120.f, 204.f, 216.f, 0.f, 0.f);       /* gear icons: inside the old left strip */
    make_quad_vtx(q_zl, 230.f, 699.f, 646.f, 795.f, 0.f, 0.f);        /* ZL panel: also inside it */
    make_quad_vtx(q_rt, 0.f, 0.f, 1.f, 1.f, 0.f, 0.f);                /* RT composite pass under NULL_key_sky */
    make_quad_vtx(q_key, 1113.f, 1020.f, 1775.f, 1066.f, 0.f, 0.f);
    nxhost_companion_minimap_enable(0); nxhost_companion_minimap_enable(1);
    g_f += 2;
    vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM, area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
    vka_minimap_note_draw_wid(KTGL_WID_HEARTS);  (void)sel_box_1080(fb, q_heart, 6, 0u, 1u);
    assert(g_vka_mm_tr.cls == 'l');
    vka_minimap_note_draw_wid(KTGL_WID_GEAR);    (void)sel_box_1080(fb, q_gear, 6, 0u, 1u);
    assert(g_vka_mm_tr.cls == 'a');
    vka_minimap_note_draw_wid(KTGL_WID_AIR);     (void)sel_box_1080(fb, q_zl, 6, 0u, 1u);
    assert(g_vka_mm_tr.cls == 'a');
    vka_minimap_note_draw_wid(KTGL_WID_AIR_KEYS); (void)sel_box_1080(fb, q_rt, 6, 0u, 1u);
    vka_minimap_note_draw_wid(KTGL_WID_AIR_KEYS); (void)sel_box_1080(fb, q_key, 6, 0u, 1u);
    /* The degenerate RT draw must not stretch the key-guide crop past its limit. */
    assert(g_vka_mm_tr.cls == 'a' && g_vka_mm.hit_fly[2].x >= 1100 && g_vka_mm.hit_fly[2].w <= 700u);
    /* The left strip's mask holds only its own source: the gear icons and the ZL panel are not in it. */
    assert(g_vka_mm.lhud.mask_n == 1 && g_vka_mm.lhud.mask_r[0][1] < 30 && g_vka_mm.lhud.mask_r[0][3] < 80);
    assert(g_vka_mm.fly[1].mask_n == 1 && g_vka_mm.fly[0].mask_n == 1);
    vka_minimap_note_draw_wid(KTGL_WID_NONE);
    vka_minimap_pass_end(1ull, &im);
    /* Readback masking: a 6x4 crop at (10,20), one rect covering x 11..13, y 21..22 (framebuffer). */
    uint8_t px[6 * 4 * 4]; memset(px, 0xAB, sizeof px);
    const int16_t r1[1][4] = {{11, 21, 14, 23}};
    vka_mm_apply_mask(px, 6u, 4u, 10, 20, 0, r1, 1);
    for (int y = 0; y < 4; y++) for (int x = 0; x < 6; x++) {
        int in = x >= 1 && x < 4 && y >= 1 && y < 3;
        assert((px[(y * 6 + x) * 4 + 3] == 0xAB) == in);
    }
    memset(px, 0xAB, sizeof px);
    vka_mm_apply_mask(px, 6u, 4u, 10, 20, 1, r1, 1);   /* flipped rows: framebuffer y 21..22 are rows 1..2 from the bottom */
    for (int y = 0; y < 4; y++) assert((px[(y * 6 + 2) * 4 + 3] == 0xAB) == (y == 1 || y == 2));
}

/* Routing is by draw source only. Untagged draws of every shape the removed positional rules used to route
 * (map square and stencil, objective pill and text, left-strip heart, ring world marker, centre speech popup)
 * stay on the game screen and set no crop, with or without a tagged draw earlier in the frame. */
/* The left HUD is one atlas band per source family: each family is copied from its own source rect, the parts
 * table reports where it was on screen and where it sits in the atlas, and the mask keeps only its own draws. */
static void test_lhud_atlas_by_family(void) {
    float fb[64]; memset(fb, 0, sizeof fb);
    fb[8 + 0] = 2.f / 1920.f; fb[8 + 5] = -2.f / 1080.f; fb[8 + 10] = 1.f;
    fb[8 + 12] = -1.f; fb[8 + 13] = 1.f; fb[8 + 15] = 1.f;
    init_id_m34(&fb[24]);
    vka_img im = { .img = 55ull, .serial = 4ull, .w = 1920u, .h = 1080u, .layers = 1u, .samples = 1u };
    VkRenderingAttachmentInfo sp = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, 30ull, VK_IMAGE_LAYOUT_GENERAL, 0u, 0u };
    VkRect2D area = {{0, 0}, {1920u, 1080u}};
    vtx_idx_pos q_heart[6], q_batt[6], q_ko[6], q_prompt[6];
    make_quad_vtx(q_heart, 50.f, 25.f, 454.f, 69.f, 0.f, 0.f);
    make_quad_vtx(q_batt, 47.f, 107.f, 227.f, 155.f, 0.f, 0.f);
    make_quad_vtx(q_ko, 48.f, 956.f, 437.f, 1066.f, 0.f, 0.f);
    make_quad_vtx(q_prompt, 1170.f, 533.f, 1900.f, 737.f, 0.f, 0.f);   /* action prompt: far outside the old strip */
    nxhost_companion_minimap_enable(0); nxhost_companion_minimap_enable(1);
    if (g_vka_mm.frame_counter & 1u) vka_minimap_present();
    g_f += 2;
    vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM, area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
    vka_minimap_note_draw_wid(KTGL_WID_HEARTS);     (void)sel_box_1080(fb, q_heart, 6, 0u, 1u);
    vka_minimap_note_draw_wid(KTGL_WID_BATTERIES);  (void)sel_box_1080(fb, q_batt, 6, 0u, 1u);
    vka_minimap_note_draw_wid(KTGL_WID_KO_COUNT);   (void)sel_box_1080(fb, q_ko, 6, 0u, 1u);
    vka_minimap_note_draw_wid(KTGL_WID_BTN_GUIDE);  (void)sel_box_1080(fb, q_prompt, 6, 0u, 1u);
    assert(g_vka_mm_tr.cls == 'l' && vka_minimap_on_hud_target());
    vka_minimap_note_draw_wid(KTGL_WID_NONE);
    g_cib_n = 0u;
    vka_minimap_pass_end(1ull, &im);
    assert(g_vka_mm.saw_lhud_frame == 1 && g_cib_n == 3u);
    /* status (hearts + batteries), buttons, KO: stacked in family order with the gap between bands */
    uint32_t h0 = g_cib_r[0].imageExtent.height, h1 = g_cib_r[1].imageExtent.height;
    assert(abs(g_cib_r[0].imageOffset.x - 47) <= 1 && abs(g_cib_r[0].imageOffset.y - 25) <= 1 && h0 >= 129u && h0 <= 132u);
    assert(abs(g_cib_r[1].imageOffset.x - 1170) <= 1 && g_cib_r[1].imageExtent.width >= 729u && g_cib_r[1].imageExtent.width <= 732u);
    assert(abs(g_cib_r[2].imageOffset.y - 956) <= 1);
    uint32_t aw = g_cib_r[0].bufferRowLength;
    assert(aw >= 729u && aw % 4u == 0u && g_cib_r[1].bufferRowLength == aw && g_cib_r[2].bufferRowLength == aw);
    assert(g_cib_r[0].bufferOffset == 0u);
    assert(g_cib_r[1].bufferOffset == (uint64_t)(h0 + 8u) * aw * 4u);
    assert(g_cib_r[2].bufferOffset == (uint64_t)(h0 + 8u + h1 + 8u) * aw * 4u);
    vka_minimap_present(); vka_minimap_present();
    int32_t parts[2 + 6 * 5];
    int n = nxhost_companion_lhud_parts(parts, (int)(sizeof parts / sizeof parts[0]));
    assert(n == 3 && parts[1] == 3);
    assert(parts[2] == 0 && abs(parts[3] - 47) <= 1 && abs(parts[4] - 25) <= 1 && parts[7] == 0);
    assert(parts[8] == 3 && parts[13] == (int32_t)(h0 + 8u));
    assert(parts[14] == VKA_LHUD_FAM_KO && abs(parts[16] - 956) <= 1 && parts[19] == (int32_t)(h0 + 8u + h1 + 8u));
    /* Bottom-left origin: rows come back flipped, so screen y and atlas y are reported top-down. */
    g_test_origin_ll = 1;
    int32_t fl[2 + 6 * 5];
    assert(nxhost_companion_lhud_parts(fl, (int)(sizeof fl / sizeof fl[0])) == 3);
    int32_t ah = (int32_t)(h0 + 8u + h1 + 8u) + fl[18];
    assert(fl[7] == ah - fl[6] && fl[19] == 0);                       /* status band is now last, KO band first */
    assert(fl[4] == 1080 - parts[4] - parts[6]);
    g_test_origin_ll = 0;
    /* Atlas mask: a stray pixel of another family inside the status band is cleared, own draws kept. */
    const int32_t tab[2][6] = {{0, 40, 20, 20, 10, 0}, {3, 40, 20, 20, 10, 18}};
    const int16_t rr[2][4] = {{40, 20, 50, 30}, {50, 20, 60, 30}};
    const uint8_t tg[2] = {1u, 4u};
    uint8_t px[20 * 28 * 4]; memset(px, 0xCD, sizeof px);
    vka_mm_apply_atlas_mask(px, 20u, 28u, 0, tab, 2, rr, tg, 2);
    assert(px[(2 * 20 + 3) * 4 + 3] == 0xCD && px[(2 * 20 + 13) * 4 + 3] == 0);       /* status band: x<10 kept, x>=10 cleared */
    assert(px[(20 * 20 + 13) * 4 + 3] == 0xCD && px[(20 * 20 + 3) * 4 + 3] == 0);     /* buttons band: the reverse */
    assert(px[(14 * 20 + 3) * 4 + 3] == 0);                                           /* gap rows are cleared */
}

static void test_untagged_never_routes(void) {
    float fb[64]; memset(fb, 0, sizeof fb);
    fb[8 + 0] = 2.f / 1920.f; fb[8 + 5] = -2.f / 1080.f; fb[8 + 10] = 1.f;
    fb[8 + 12] = -1.f; fb[8 + 13] = 1.f; fb[8 + 15] = 1.f;
    init_id_m34(&fb[24]);
    vka_img im = { .img = 55ull, .serial = 4ull, .w = 1920u, .h = 1080u, .layers = 1u, .samples = 1u };
    VkRenderingAttachmentInfo sp = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, 30ull, VK_IMAGE_LAYOUT_GENERAL, 0u, 0u };
    VkRect2D area = {{0, 0}, {1920u, 1080u}};
    vtx_idx_pos q[7][12];
    make_quad_vtx(q[0], 1540.f, 698.f, 1880.f, 1038.f, 0.f, 0.f);    /* minimap square */
    make_quad_vtx(q[1], 1420.f, 468.f, 1920.f, 524.f, 0.f, 0.f);     /* objective pill */
    make_quad_vtx(q[2], 1493.f, 478.f, 1781.f, 514.f, 0.f, 0.f);     /* objective text */
    make_quad_vtx(q[3], 50.f, 25.f, 94.f, 69.f, 0.f, 0.f);           /* left-strip heart */
    make_quad_vtx(q[4], 1450.f, 420.f, 1570.f, 540.f, 0.f, 0.f);     /* ring world marker */
    make_quad_vtx(&q[4][6], 1450.f, 420.f, 1570.f, 540.f, 0.f, 0.f);
    make_quad_vtx(q[5], 520.f, 820.f, 1400.f, 910.f, 0.f, 0.f);      /* speech popup */
    make_quad_vtx(q[6], 40.f, 200.f, 590.f, 300.f, 0.f, 0.f);        /* allies band */
    const int counts[7] = {6, 6, 6, 6, 12, 6, 6};
    nxhost_companion_minimap_enable(0); nxhost_companion_minimap_enable(1);
    for (int tagged_first = 0; tagged_first <= 1; tagged_first++) {
        for (int stencil = 0; stencil <= 1; stencil++) {
            g_f += 2;
            vka_minimap_pass_begin(1ull, &im, 1u, 1920u, 1080u, VK_FORMAT_R8G8B8A8_UNORM, area, 10ull, VK_IMAGE_LAYOUT_GENERAL, NULL, &sp, 1, 0);
            if (tagged_first) {
                vka_minimap_note_draw_wid(KTGL_WID_HEARTS);
                (void)sel_box_1080(fb, q[3], 6, 0u, 1u);
            }
            vka_minimap_note_draw_wid(KTGL_WID_NONE);
            for (int k = 0; k < 7; k++) {
                (void)sel_box_1080(fb, q[k], counts[k], stencil ? 1u : 0u, 1u);
                assert(!vka_minimap_on_hud_target() && !vka_minimap_skip_draw());
                assert(g_vka_mm_tr.cls == '-' || g_vka_mm_tr.cls == 'M');
            }
            assert(!g_vka_mm.pass_mm_hit && !g_vka_mm.pass_obj_hit && !g_vka_mm.hit_fly[3].w);
            vka_minimap_note_draw_wid(KTGL_WID_HEARTS);                 /* on the HUD target, then the banner */
            (void)sel_box_1080(fb, q[3], 6, 0u, 1u);
            vka_minimap_note_draw_wid(KTGL_WID_BANNER);
            (void)sel_box_1080(fb, q[1], 6, 0u, 1u);
            assert(!vka_minimap_on_hud_target() && !g_vka_mm.pass_obj_hit);   /* the new-mission banner stays on the game screen */
            vka_minimap_pass_end(1ull, &im);
            vka_minimap_present();
        }
    }
    /* Entry points vka_draw.c calls; referenced here so the harness compiles them (-Werror=unused-function). */
    (void)vka_minimap_bind_main; (void)vka_minimap_in_hud_pass; (void)vka_minimap_note_draw_tex;
    (void)vka_minimap_note_fs_tex; (void)vka_minimap_pass_abort; (void)vka_minimap_trace_blend; (void)vka_minimap_trace_draw;
}

int main(void) {
    test_fgui_snapshot_after_composition();
    test_proj_decode();
    test_wid_routing_and_stability();
    test_escort_crop_stays_put_when_marker_pulses();
    test_zero_area_minimap_and_present_reset();
    test_late_centre_plate_keeps_staging();
    test_stream_modes();
    test_menu_modal_blocks_tagged_and_untagged_scroll();
    test_menu_modal_opaque_multipass_and_onfirst();
    test_modal_stencil_stale_rect_and_inactive_meta();
    test_no_companion_keeps_main_target();
    test_per_source_masks();
    test_untagged_never_routes();
    test_lhud_atlas_by_family();
    {
        uint8_t sa = 1u, da = 0u, oa = 0u, mk = 0x7u;
        assert(vka_hud_override_blend(1u, 6u, 7u, 0u, &sa, &da, &oa, &mk) == 1);
        assert(sa == 1u && da == 7u && oa == 0u && mk == 0xfu);
        uint8_t px[4] = {7u, 7u, 7u, 166u}, out[4] = {0};
        vka_mm_copy_rgba(out, px, 1u, 1u, VK_FORMAT_R8G8B8A8_UNORM, 0, 2);
        assert(out[3] == 166u);
        sa = 6u; da = 1u; oa = 0u; mk = 0xfu;
        assert(vka_hud_override_blend(1u, 6u, 1u, 0u, &sa, &da, &oa, &mk) == 1);
        assert(sa == 0u && da == 1u && oa == 0u && mk == 0xfu);
        uint8_t glow[4] = {200u, 120u, 0u, 0u};
        vka_mm_copy_rgba(out, glow, 1u, 1u, VK_FORMAT_R8G8B8A8_UNORM, 0, 2);
        assert(out[3] == 200u);
        sa = 6u; da = 7u; oa = 0u; mk = 0u;
        assert(vka_hud_override_blend(1u, 6u, 7u, 0u, &sa, &da, &oa, &mk) == 0 && mk == 0u);
        mk = 0xfu;
        assert(vka_hud_override_blend(0u, 6u, 7u, 0u, &sa, &da, &oa, &mk) == 0 && sa == 6u);
        assert(vka_hud_override_blend(1u, 6u, 7u, 2u, &sa, &da, &oa, &mk) == 0 && sa == 6u);
        uint8_t srgb_frosted[4] = {109u, 109u, 109u, 38u};
        vka_mm_copy_rgba(out, srgb_frosted, 1u, 1u, VK_FORMAT_R8G8B8A8_SRGB, 0, 2);
        assert(out[0] >= 37u && out[0] <= 39u && out[1] == out[0] && out[2] == out[0] && out[3] == 38u);
        uint8_t srgb_face[4] = {149u, 98u, 58u, 255u};
        vka_mm_copy_rgba(out, srgb_face, 1u, 1u, VK_FORMAT_R8G8B8A8_SRGB, 0, 2);
        assert(out[0] == 149u && out[1] == 98u && out[2] == 58u && out[3] == 255u);
        vka_mm_copy_rgba(out, glow, 1u, 1u, VK_FORMAT_R8G8B8A8_SRGB, 0, 2);
        assert(out[3] == 200u);
    }
    puts("vka_minimap_c_regression: PASS");
    return 0;
}
'''


class WarriorsCompanionTests(unittest.TestCase):
    """Compile and execute pure-JDK Warriors companion tests without the Android SDK."""

    def test_pure_jvm_sources_have_no_android_imports(self):
        self.assertGreater(len(SRCS), 0)
        for p in SRCS:
            self.assertNotIn('import android.', p.read_text(encoding='utf-8'), p.name)

    def test_draw_source_has_no_status_word_cutscene_or_boxes(self):
        draw_src = (JAVA / 'WarriorsCompanionDraw.java').read_text(encoding='utf-8')
        mm_src = (REPO / 'dm/gfx/vk_android/vka_minimap.h').read_text(encoding='utf-8')
        self.assertNotIn('"STATUS"', draw_src)
        self.assertNotIn('CUTSCENE', draw_src)
        self.assertNotIn('drawRoundRect', draw_src)
        self.assertNotIn('0xF205080A', draw_src)
        self.assertNotIn('drawWallFrieze', draw_src)   # no wall text, side border or scanline overlay on the left and right
        self.assertNotIn('drawFilter', draw_src)
        self.assertNotIn('sidePaint', draw_src)
        self.assertIn('vka_mm_ubo_xy_bounds', mm_src)
        draw_c = (REPO / 'dm/gfx/vk_android/vka_draw.c').read_text(encoding='utf-8')
        self.assertIn('vka_mm_find_proj', mm_src)
        for forbidden in ('save_img', 'pass_preclear', 'restore_box', 'mm_skip', 'skip_out'):
            self.assertNotIn(forbidden, mm_src)
            self.assertNotIn(forbidden, draw_c)

    @unittest.skipUnless(shutil.which('cc'), 'no C compiler')
    def test_vka_minimap_c_regression(self):
        inc = str(REPO / 'dm/gfx/vk_android')
        with tempfile.TemporaryDirectory(prefix='mm_c_') as tmp:
            src = Path(tmp) / 'mm_test.c'
            exe = Path(tmp) / 'mm_test'
            src.write_text(MM_C_HARNESS, encoding='utf-8')
            c = subprocess.run(
                ['cc', '-std=c11', '-Wall', '-Wextra', '-Werror', '-O2',
                 '-I' + inc, str(src), '-lm', '-lpthread', '-o', str(exe)],
                capture_output=True, text=True, encoding='utf-8',
            )
            self.assertEqual(c.returncode, 0, c.stderr)
            r = subprocess.run([str(exe)], capture_output=True, text=True, encoding='utf-8')
            self.assertEqual(r.returncode, 0, r.stderr + r.stdout)
            self.assertIn('vka_minimap_c_regression: PASS', r.stdout)

    @unittest.skipUnless(shutil.which('javac') and shutil.which('java'), 'no JDK')
    def test_warriors_companion_jvm_suite(self):
        with tempfile.TemporaryDirectory(prefix='wc_jvm_') as tmp:
            root = Path(tmp)
            classes = root / 'classes'
            classes.mkdir()
            bc = root / 'BuildConfig.java'
            bc.write_text(STUB_BUILD_CONFIG, encoding='utf-8')
            c = subprocess.run(
                ['javac', '-Xlint:all', '-Werror', '-encoding', 'UTF-8', '-d', str(classes),
                 *map(str, COMPILE_SRCS), str(bc), str(TEST)],
                capture_output=True, text=True, encoding='utf-8',
            )
            self.assertEqual(c.returncode, 0, c.stderr)
            r = subprocess.run(
                ['java', '-Dstdout.encoding=UTF-8', '-cp', str(classes), 'dev.nxnative.android.WarriorsCompanionJvmTest'],
                capture_output=True, text=True, encoding='utf-8',
            )
            self.assertEqual(r.returncode, 0, r.stderr + r.stdout)
            self.assertIn('WarriorsCompanionJvmTest: PASS', r.stdout)

    @unittest.skipUnless(shutil.which('javac') and shutil.which('java'), 'no JDK')
    def test_warriors_companion_layout_and_motion(self):
        # Shared verbatim with the Age of Calamity port: rects in every state apart and inside the frame,
        # frame-time easing, retargeting, size hold and HUD/minimap sequencing.
        with tempfile.TemporaryDirectory(prefix='wc_layout_') as tmp:
            c = subprocess.run(
                ['javac', '-Xlint:all', '-Werror', '-encoding', 'UTF-8', '-d', tmp,
                 str(JAVA / 'WarriorsCompanionLayout.java'), str(LAYOUT_TEST)],
                capture_output=True, text=True, encoding='utf-8',
            )
            self.assertEqual(c.returncode, 0, c.stderr)
            r = subprocess.run(
                ['java', '-cp', tmp, 'dev.nxnative.android.WarriorsCompanionLayoutTest'],
                capture_output=True, text=True, encoding='utf-8',
            )
            self.assertEqual(r.returncode, 0, r.stderr + r.stdout)
            self.assertIn('WarriorsCompanionLayoutTest: PASS', r.stdout)

    def test_draw_and_view_use_the_shared_layout(self):
        draw_src = (JAVA / 'WarriorsCompanionDraw.java').read_text(encoding='utf-8')
        view_src = (JAVA / 'WarriorsCompanionView.java').read_text(encoding='utf-8')
        self.assertIn('scene.step(', draw_src)
        self.assertNotIn('816f', draw_src)
        self.assertIn('if (moving) postInvalidateOnAnimation();', view_src)
        self.assertIn('WarriorsCompanionLayout.statusRowAt(', view_src)
        self.assertIn('WarriorsCompanionLayout.headerTabAt(', view_src)
        self.assertIn('scene.ingestHud(leftHudParts, now)', draw_src)
        self.assertNotIn('getPixels(', draw_src)
        self.assertIn('c.drawBitmap(b, srcRect, dstF, imgPaint);', draw_src)
        ctrl_src = (JAVA / 'WarriorsCompanionController.java').read_text(encoding='utf-8')
        self.assertNotIn('softenHudDarkBacking', ctrl_src)


if __name__ == '__main__':
    unittest.main()
