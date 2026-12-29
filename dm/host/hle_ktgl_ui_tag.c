#define KTGL_AOI_CALLOUT 1
/* Authoritative producer + deferred consumer KTGL UI widget tagging for AoI. */
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef KTGL_HOST_TEST
#include "dm.h"
#endif
#include "ktgl_wid_classify.h"
#include "ktgl_ui_tag.h"

void dm_nvn_enable_wid(void);
void dm_nvn_set_wid(uint8_t w);
void dm_nvn_set_pane_id(uint32_t id);
static void dm_nvn_set_source_tag(uint64_t tag) {
    dm_nvn_set_wid((uint8_t)(tag & 0xffu));
    dm_nvn_set_pane_id((uint32_t)(tag >> 8));
}


#if defined(__aarch64__)
extern void ktgl_ui_bridge(void);
#else
static void ktgl_ui_bridge(void) {}
#endif

enum {
    AOI_MGR_CTX_OFF = 0x40u,
    AOI_CTX_BATCH_OFF = 0x28e8u,
    AOI_CTX_SUB_OFF = 0x3fb0u,
    AOI_CTX_CUR_OFF = 0x4048u,
    AOI_CTX_BASE_OFF = 0x4050u,
    AOI_FLUSH_OFF = 0x719dc4u,
    AOI_SLACK_LO = 0x1ed7200u,
    AOI_SLACK_HI = 0x1ed8000u,
    AOI_SPAN_CAP = 8192u,
    AOI_SPAN_MAX_BYTES = 16u << 20,
    AOI_CTX_SLOTS = 64u,
    AOI_SITE_COUNT = 38u
};

static const char AOI_BUILD_ID[] = "659cb288b5c5b2b49853add616c0d5bf";

typedef struct {
    _Atomic uintptr_t ctx;
    uintptr_t lo, hi;
    uint64_t wid;
} KtglSpan;

typedef struct {
    KtglSpan items[AOI_SPAN_CAP];
    _Atomic uint32_t head;
    _Atomic uint32_t tail;
    _Atomic uint32_t gen;
    pthread_mutex_t mu;
} KtglSpanRing;

typedef struct {
    uintptr_t mgr, span_ctx, span_start, pend_ctx;
    uintptr_t pkt_ctx, pkt_lo, pkt_hi;
    const void *cur_pane;
    uint64_t wid, pend_wid, cons_wid, cons_pend_wid;
    uint8_t in_mgr, span_open, mgr_depth, pend_kind;
    uintptr_t last_ctx, last_lo, last_hi;
    uintptr_t miss_ctx, miss_lo, miss_hi;
    uint32_t last_gen, miss_gen;
    uint64_t last_wid;
} KtglThreadState;

static KtglSpanRing g_ring = {.gen = 1u, .mu = PTHREAD_MUTEX_INITIALIZER};
static KtglSnapMap g_snap_map;
static _Atomic uintptr_t g_ctx_keys[AOI_CTX_SLOTS];
static _Atomic uint64_t g_ctx_wids[AOI_CTX_SLOTS];
__attribute__((weak)) extern _Atomic uint32_t vka_env_gen;
static _Atomic uint32_t g_tag_env_gen = ~0u;
static _Atomic int g_tag_env_on = 1;
static _Atomic int g_logged_span = 0;
static _Atomic int g_logged_cons = 0;
static _Atomic int g_pane_diag_on = 0;


static int ktgl_tag_configured(void) {
    uint32_t g = (&vka_env_gen) ? atomic_load_explicit(&vka_env_gen, memory_order_relaxed) : 0u;
    if (atomic_load_explicit(&g_tag_env_gen, memory_order_relaxed) != g) {
        const char *e = getenv("DM_KTGL_TAG");
        int on = !(e && !strcmp(e, "0"));
        const char *pd = getenv("DM_KTGL_PANE_LOG");
        const char *trace = pd && !strcmp(pd, "1") ? getenv("DM_VK_MM_TRACE") : NULL;
        atomic_store_explicit(&g_pane_diag_on, trace && atoi(trace) > 0, memory_order_relaxed);
        atomic_store_explicit(&g_tag_env_on, on, memory_order_relaxed);
        atomic_store_explicit(&g_tag_env_gen, g, memory_order_release);
        return on;
    }
    return atomic_load_explicit(&g_tag_env_on, memory_order_relaxed);
}

/* Moragia can lose hit registration with extra UI batch flushes. Keep
 * observing submitted panes while extra flushes are suspended. The flight controls
 * disappear during a smash, but the boss bar persists with short draw gaps. */
uint64_t dm_nvn_frame_count(void);
static KtglAddrBounds g_bounds;
static _Atomic uint64_t g_air_until, g_boss_until, g_bypass_until, g_flight_until;

static void observe_flight_hud(const void *pane, uint8_t wid) {
    if (wid != KTGL_WID_AIR && wid != KTGL_WID_WORLD_MARKER && wid != KTGL_WID_AIR_KEYS
            && wid != KTGL_WID_SPEECH) return;
    uint64_t now = dm_nvn_frame_count();
    /* The reticle precedes weapon panels during the flight tutorial.
     * Allow gaps of up to five frames seen while locking on. */
    if (wid == KTGL_WID_AIR || wid == KTGL_WID_AIR_KEYS) {
        atomic_store(&g_flight_until, now + 8);
        if (wid == KTGL_WID_AIR_KEYS) return;
        atomic_store(&g_air_until, now + 4);
    } else {
        char name[64];
        if (!ktgl_pane_name(pane, &g_bounds, name, sizeof name)) return;
        /* The flight dialogue backing can appear before the weapon HUD. */
        if (!strcmp(name, "btl_parts_pointer_air") || !strcmp(name, "WIN_base_air")
                || !strcmp(name, "PIC_flare_plt_air"))
            atomic_store(&g_flight_until, now + 8);
        if (strcmp(name, "PIC_btl_gauge_hp_boss_info_base")) return;
        atomic_store(&g_boss_until, now + 12);
    }
    uint64_t boss = atomic_load(&g_boss_until);
    if (now < boss && (now < atomic_load(&g_air_until) || now < atomic_load(&g_bypass_until)))
        atomic_store(&g_bypass_until, boss);
}

static uint64_t dialogue_only(uint64_t tag) {
    uint8_t wid = (uint8_t)tag;
    return wid == KTGL_WID_SPEECH || wid == KTGL_WID_BALLOON ? wid : 0;
}

static int ktgl_flush_allowed(void) {
    return ktgl_tag_configured() && dm_nvn_frame_count() >= atomic_load(&g_bypass_until);
}

__attribute__((weak)) void svc_guest_range(uint8_t **base, size_t *size);

static __thread KtglThreadState t_st;
static __thread KtglWidCache t_cache;

enum {
    HK_NODE = 0,
    HK_EXIT = 1,
    HK_ROLL = 2,
    HK_CONS = 3,
    HK_CONS_END = 4,
    HK_ENTER = 5,
    HK_PANE = 6,
    HK_SUBMIT = 7,
    HK_CONS_PKT_BEGIN = 8,
    HK_CONS_PKT_END = 9,
    HK_CONS_EXIT = 10
};

static const KtglSiteSpec k_aoi_sites[AOI_SITE_COUNT] = {
    {0xae7ba8u, 0xb9010408u, 1u, 0u,  31u, 31u, HK_PANE},
    {0xae9b20u, 0xb9010408u, 1u, 0u,  31u, 31u, HK_PANE},
    {0xaf1e94u, 0xb9010409u, 1u, 0u,  31u, 31u, HK_PANE},
    {0xaf453cu, 0xb9010409u, 1u, 0u,  31u, 31u, HK_PANE},
    {0xaf52b8u, 0xb9010408u, 1u, 0u,  31u, 31u, HK_PANE},
    {0xaf56e4u, 0xb9010409u, 1u, 0u,  31u, 31u, HK_PANE},
    {0xaf5de4u, 0xb9010409u, 1u, 0u,  31u, 31u, HK_PANE},
    {0xafe498u, 0xb9010408u, 1u, 0u,  31u, 31u, HK_PANE},
    {0xb04548u, 0xb9010408u, 1u, 0u,  31u, 31u, HK_PANE},
    {0xb04d08u, 0xb9010408u, 1u, 0u,  31u, 31u, HK_PANE},
    {0xb05710u, 0xb90106a9u, 1u, 21u, 31u, 31u, HK_PANE},
    {0xb057e8u, 0xb9010408u, 1u, 0u,  31u, 31u, HK_PANE},
    {0xb07c58u, 0xb9010408u, 1u, 0u,  31u, 31u, HK_PANE},
    {0xb0bfe0u, 0xb9010409u, 1u, 0u,  31u, 31u, HK_PANE},
    {0x245974u, 0xf9401288u, 0u, 21u, 21u, 20u, HK_SUBMIT},
    {0xb2775cu, 0xf94002e8u, 0u, 23u, 21u, 20u, HK_SUBMIT},
    {0xb2e4d8u, 0xaa0003f5u, 1u, 0u,  31u, 31u, HK_ENTER},
    {0xb34ee8u, 0xaa0003f5u, 1u, 0u,  31u, 31u, HK_ENTER},
    {0xb2e634u, 0xf9400b20u, 1u, 0u,  21u, 31u, HK_NODE},
    {0xb2e6ecu, 0xf9400b34u, 1u, 20u, 21u, 31u, HK_NODE},
    {0xb2ec28u, 0xf9400b20u, 1u, 0u,  21u, 31u, HK_NODE},
    {0xb2ed14u, 0xf9400b36u, 1u, 22u, 21u, 31u, HK_NODE},
    {0xb2f658u, 0xf9400b37u, 1u, 23u, 21u, 31u, HK_NODE},
    {0xb31084u, 0xf9400b36u, 1u, 22u, 21u, 31u, HK_NODE},
    {0xb32084u, 0xf9400b20u, 1u, 0u,  21u, 31u, HK_NODE},
    {0xb325b0u, 0xf9400b34u, 1u, 20u, 21u, 31u, HK_NODE},
    {0xb32888u, 0xf9400b36u, 1u, 22u, 21u, 31u, HK_NODE},
    {0xb33f3cu, 0xf9400b36u, 1u, 22u, 21u, 31u, HK_NODE},
    {0xb34fb8u, 0xf940091cu, 1u, 28u, 21u, 31u, HK_NODE},
    {0xb34e58u, 0x6d4323e9u, 0u, 21u, 31u, 31u, HK_EXIT},
    {0xb37b20u, 0x6d5623e9u, 0u, 21u, 31u, 31u, HK_EXIT},
    {0x70bb34u, 0xa9005d28u, 1u, 23u, 20u, 19u, HK_ROLL},
    {0x7234f4u, 0xa9006d28u, 1u, 27u, 24u, 19u, HK_ROLL},
    {0x725280u, 0xeb09011fu, 0u, 21u, 8u,  9u,  HK_CONS_PKT_BEGIN},
    {0x725288u, 0x79400108u, 0u, 8u,  21u, 31u, HK_CONS},
    {0x7252acu, 0x3940e3e8u, 0u, 21u, 31u, 31u, HK_CONS_PKT_END},
    {0x7252ccu, 0xf94013f8u, 1u, 24u, 31u, 31u, HK_CONS_END},
    {0x7253e4u, 0xa94a4ff4u, 0u, 31u, 31u, 31u, HK_CONS_EXIT},
};

static void ensure_guest_bounds(void) {
    if (g_bounds.mem_hi <= g_bounds.mem_lo && svc_guest_range) {
        uint8_t *gb = NULL;
        size_t gs = 0;
        svc_guest_range(&gb, &gs);
        if (gb && gs) {
            g_bounds.mem_lo = (uintptr_t)gb;
            g_bounds.mem_hi = (uintptr_t)gb + gs;
        }
    }
}

static uintptr_t rd_ptr_at(uintptr_t base, size_t off) {
    uintptr_t v = 0;
    if (base < 0x10000ULL || base + off < base) return 0;
    ensure_guest_bounds();
    return ktgl_read_mem(base + off, &v, sizeof v, &g_bounds) ? v : 0;
}

static uint32_t rd_u32_at(uintptr_t base, size_t off) {
    uint32_t v = 0;
    if (base < 0x10000ULL || base + off < base) return 0;
    ensure_guest_bounds();
    return ktgl_read_mem(base + off, &v, sizeof v, &g_bounds) ? v : 0;
}

static uint32_t ctx_wid_hash(uintptr_t ctx) {
    return (uint32_t)(((ctx >> 4) ^ (ctx >> 12)) & (AOI_CTX_SLOTS - 1u));
}

static uint64_t ctx_wid_get(uintptr_t ctx) {
    if (ctx < 0x10000ULL) return 0u;
    uint32_t h = ctx_wid_hash(ctx);
    for (uint32_t i = 0u; i < AOI_CTX_SLOTS; i++) {
        uint32_t idx = (h + i) & (AOI_CTX_SLOTS - 1u);
        uintptr_t k = atomic_load_explicit(&g_ctx_keys[idx], memory_order_acquire);
        if (k == ctx) return atomic_load_explicit(&g_ctx_wids[idx], memory_order_acquire);
        if (k == 0u) return 0u;
    }
    return 0u;
}

static void ctx_wid_set(uintptr_t ctx, uint64_t wid) {
    if (ctx < 0x10000ULL) return;
    uint32_t h = ctx_wid_hash(ctx);
    for (uint32_t i = 0u; i < AOI_CTX_SLOTS; i++) {
        uint32_t idx = (h + i) & (AOI_CTX_SLOTS - 1u);
        uintptr_t k = atomic_load_explicit(&g_ctx_keys[idx], memory_order_acquire);
        if (k == ctx) {
            atomic_store_explicit(&g_ctx_wids[idx], wid, memory_order_release);
            return;
        }
        if (k == 0u) {
            uintptr_t exp = 0u;
            if (atomic_compare_exchange_strong_explicit(
                    &g_ctx_keys[idx], &exp, ctx,
                    memory_order_acq_rel, memory_order_acquire) || exp == ctx) {
                atomic_store_explicit(&g_ctx_wids[idx], wid, memory_order_release);
                return;
            }
        }
    }
    atomic_store_explicit(&g_ctx_keys[h], ctx, memory_order_release);
    atomic_store_explicit(&g_ctx_wids[h], wid, memory_order_release);
}

static uintptr_t resolve_cons_ctx(uintptr_t prod_ctx, int *deferred) {
    uintptr_t sub = rd_ptr_at(prod_ctx, AOI_CTX_SUB_OFF);
    if (sub >= 0x10000ULL && sub + 0x10ULL > sub) {
        *deferred = 1;
        return sub + 0x10ULL;
    }
    *deferred = 0;
    return prod_ctx;
}

enum { AOI_DIAG_SRC_CAP = 8192u, AOI_DIAG_SNAP_CAP = 65536u };
typedef struct { uintptr_t pane; uint32_t id; uint8_t wid; char name[96], parent[96], grand[96]; } AoiDiagSource;
typedef struct { uintptr_t node; uint32_t id; uint8_t wid; } AoiDiagSnap;
static AoiDiagSource g_diag_src[AOI_DIAG_SRC_CAP];
static AoiDiagSnap g_diag_snap[AOI_DIAG_SNAP_CAP];
static pthread_mutex_t g_diag_mu = PTHREAD_MUTEX_INITIALIZER;
static uint32_t g_diag_next = 1u;
static int g_diag_src_overflow;

/* This mapping is diagnostic only. An exhausted table yields id 0, never a guessed source. */
static uint32_t diag_find_source(uintptr_t pane, uint8_t wid) {
    char n[96] = {0}, p1[96] = {0}, p2[96] = {0};
    uintptr_t parent = rd_ptr_at(pane, KTGL_PANE_OFF_PARENT);
    uintptr_t grand = rd_ptr_at(parent, KTGL_PANE_OFF_PARENT);
    (void)ktgl_pane_name((const void *)pane, &g_bounds, n, sizeof n);
    (void)ktgl_pane_name((const void *)parent, &g_bounds, p1, sizeof p1);
    (void)ktgl_pane_name((const void *)grand, &g_bounds, p2, sizeof p2);
    uint32_t first = (uint32_t)((pane >> 4) & (AOI_DIAG_SRC_CAP - 1u));
    for (uint32_t i = 0; i < AOI_DIAG_SRC_CAP; i++) {
        AoiDiagSource *e = &g_diag_src[(first + i) & (AOI_DIAG_SRC_CAP - 1u)];
        if (e->pane == pane && e->wid == wid && !strcmp(e->name, n)
                && !strcmp(e->parent, p1) && !strcmp(e->grand, p2)) return e->id;
        if (!e->pane) {
            if (!g_diag_next) return 0u;
            e->pane = pane; e->wid = wid; e->id = g_diag_next++;
            memcpy(e->name, n, sizeof n); memcpy(e->parent, p1, sizeof p1); memcpy(e->grand, p2, sizeof p2);
#ifndef KTGL_HOST_TEST
            LOG("ktgl: source id=%u wid=%u name=%s parent=%s grand=%s", e->id, wid, n, p1, p2);
#endif
            return e->id;
        }
    }
#ifndef KTGL_HOST_TEST
    if (!g_diag_src_overflow) LOG("[RED] ktgl: source mapping table full; subsequent sources are unknown");
#endif
    g_diag_src_overflow = 1; return 0u;
}
static void diag_snap_put(uintptr_t node, uint32_t id, uint8_t wid) {
    uint32_t first = (uint32_t)((node >> 4) & (AOI_DIAG_SNAP_CAP - 1u));
    for (uint32_t i = 0; i < 16u; i++) {
        AoiDiagSnap *e = &g_diag_snap[(first + i) & (AOI_DIAG_SNAP_CAP - 1u)];
        if (!e->node || e->node == node) { e->node = node; e->id = id; e->wid = wid; return; }
    }
/* Evict one colliding entry rather than permanently disabling attribution.
       A missing entry yields an unknown ID; never attribute it to another node. */
    AoiDiagSnap *e = &g_diag_snap[first];
    e->node = node; e->id = id; e->wid = wid;
}
static int diag_snap_get(uintptr_t node, uint64_t *tag) {
    int found = 0;
    pthread_mutex_lock(&g_diag_mu);
    uint32_t first = (uint32_t)((node >> 4) & (AOI_DIAG_SNAP_CAP - 1u));
    for (uint32_t i = 0; i < 16u; i++) {
        AoiDiagSnap *e = &g_diag_snap[(first + i) & (AOI_DIAG_SNAP_CAP - 1u)];
        if (e->node == node) { *tag = ((uint64_t)e->id << 8) | e->wid; found = 1; break; }
        if (!e->node) break;
    }
    pthread_mutex_unlock(&g_diag_mu);
    return found;
}

static void span_trim_locked(uintptr_t ctx, uintptr_t lo, uintptr_t hi, int trim) {
    uint32_t h = atomic_load_explicit(&g_ring.head, memory_order_relaxed);
    uint32_t t = atomic_load_explicit(&g_ring.tail, memory_order_relaxed);
    uint32_t n = h - t;
    if (n > AOI_SPAN_CAP) { n = AOI_SPAN_CAP; t = h - AOI_SPAN_CAP; }
    for (uint32_t i = 0u; i < n; i++) {
        KtglSpan *s = &g_ring.items[(h - 1u - i) & (AOI_SPAN_CAP - 1u)];
        if (atomic_load_explicit(&s->ctx, memory_order_relaxed) != ctx) continue;
        if (s->lo >= hi || s->hi <= lo) continue;
        if (!trim || (s->lo >= lo && s->hi <= hi)) {
            atomic_store_explicit(&s->ctx, 0u, memory_order_release);
        } else if (s->hi <= hi) {
            s->hi = lo;
        } else if (s->lo >= lo) {
            s->lo = hi;
        } else {
            atomic_store_explicit(&s->ctx, 0u, memory_order_release);
        }
    }
    for (uint32_t step = 0u; step < AOI_SPAN_CAP && t != h; step++, t++) {
        if (atomic_load_explicit(&g_ring.items[t & (AOI_SPAN_CAP - 1u)].ctx, memory_order_relaxed) != 0u) break;
    }
    atomic_store_explicit(&g_ring.tail, t, memory_order_release);
}

static void span_bump_gen_locked(void) {
    uint32_t ng = atomic_load_explicit(&g_ring.gen, memory_order_relaxed) + 1u;
    if (ng == 0u) ng = 1u;
    atomic_store_explicit(&g_ring.gen, ng, memory_order_release);
}

static void span_retire_range(uintptr_t ctx, uintptr_t lo, uintptr_t hi) {
    if (ctx < 0x10000ULL || hi <= lo || (hi - lo) > AOI_SPAN_MAX_BYTES) return;
    pthread_mutex_lock(&g_ring.mu);
    span_trim_locked(ctx, lo, hi, 1);
    span_bump_gen_locked();
    pthread_mutex_unlock(&g_ring.mu);
}

static void span_push(uintptr_t ctx, uintptr_t lo, uintptr_t hi, uint64_t wid) {
    if (ctx < 0x10000ULL || hi <= lo || (hi - lo) > AOI_SPAN_MAX_BYTES) return;
    pthread_mutex_lock(&g_ring.mu);
    span_trim_locked(ctx, lo, hi, 0);
    uint32_t h = atomic_load_explicit(&g_ring.head, memory_order_relaxed);
    KtglSpan *slot = &g_ring.items[h & (AOI_SPAN_CAP - 1u)];
    slot->lo = lo;
    slot->hi = hi;
    slot->wid = wid;
    atomic_store_explicit(&slot->ctx, ctx, memory_order_release);
    atomic_store_explicit(&g_ring.head, h + 1u, memory_order_release);
    span_bump_gen_locked();
    pthread_mutex_unlock(&g_ring.mu);
#ifndef KTGL_HOST_TEST
    if (wid != 0u && !atomic_exchange_explicit(&g_logged_span, 1, memory_order_relaxed)) {
        LOG("ktgl: first UI cmd span ctx=%#llx wid=%u size=%llu",
            (unsigned long long)ctx, (unsigned)(wid & 0x7fu), (unsigned long long)(hi - lo));
    }
#endif
}

static uint64_t span_lookup(uintptr_t ctx, uintptr_t va) {
    uint32_t g = atomic_load_explicit(&g_ring.gen, memory_order_acquire);
    if (ctx == t_st.last_ctx && g == t_st.last_gen && va >= t_st.last_lo && va < t_st.last_hi) {
        return t_st.last_wid;
    }
    uint32_t t = atomic_load_explicit(&g_ring.tail, memory_order_acquire);
    uint32_t h = atomic_load_explicit(&g_ring.head, memory_order_acquire);
    uint32_t dist = h - t;
    if (dist == 0u) return 0u;
    if (ctx == t_st.miss_ctx && g == t_st.miss_gen && va >= t_st.miss_lo && va < t_st.miss_hi) return 0u;
    uint32_t n = dist < AOI_SPAN_CAP ? dist : AOI_SPAN_CAP;
    uintptr_t max_lt = 0u, min_gt = UINTPTR_MAX;
    for (uint32_t i = 0; i < n; i++) {
        const KtglSpan *sp = &g_ring.items[(h - 1u - i) & (AOI_SPAN_CAP - 1u)];
        if (atomic_load_explicit(&sp->ctx, memory_order_acquire) != ctx) continue;
        uintptr_t slo = sp->lo, shi = sp->hi;
        uint64_t swid = sp->wid;
        if (va >= slo && va < shi) {
            t_st.last_ctx = ctx; t_st.last_lo = slo; t_st.last_hi = shi;
            t_st.last_wid = swid; t_st.last_gen = g;
            return swid;
        }
        if (shi <= va && shi > max_lt) max_lt = shi;
        if (slo > va && slo < min_gt) min_gt = slo;
    }
    t_st.miss_ctx = ctx; t_st.miss_lo = max_lt; t_st.miss_hi = min_gt; t_st.miss_gen = g;
    return 0u;
}

static void close_open_span(uintptr_t prod_ctx, uintptr_t cons_ctx, uintptr_t cur) {
    uintptr_t cbase = rd_ptr_at(prod_ctx, AOI_CTX_BASE_OFF);
    uintptr_t lo = (t_st.span_open && t_st.span_ctx == prod_ctx
                    && t_st.span_start >= cbase && t_st.span_start <= cur)
                       ? t_st.span_start
                       : cbase;
    if (t_st.in_mgr && cur > lo && lo >= 0x10000ULL && (cur - lo) <= AOI_SPAN_MAX_BYTES) {
        span_push(cons_ctx, lo, cur, t_st.wid);
    }
    t_st.span_ctx = prod_ctx;
    t_st.span_start = cur;
    t_st.span_open = (cur >= 0x10000ULL) ? 1u : 0u;
}

uintptr_t ktgl_aoi_on_pane(uintptr_t pane, uintptr_t u1, uintptr_t u2) {
    (void)u1;
    (void)u2;
    if (!ktgl_tag_configured()) return 0u;
    t_st.cur_pane = pane ? (const void *)pane : NULL;
    return 0u;
}

uintptr_t ktgl_aoi_on_submit(uintptr_t snap_node, uintptr_t live_node, uintptr_t mgr) {
    (void)mgr;
    if (!ktgl_tag_configured() || !ktgl_ptr_aligned((const void *)snap_node)) return 0u;
    ensure_guest_bounds();
    const void *pane = t_st.cur_pane;
    if (!pane && live_node == snap_node) {
        ktgl_snap_del(&g_snap_map, (const void *)snap_node);
        if (atomic_load_explicit(&g_pane_diag_on, memory_order_relaxed)) {
            pthread_mutex_lock(&g_diag_mu); diag_snap_put(snap_node, 0u, 0u); pthread_mutex_unlock(&g_diag_mu);
        }
        return 0u;
    }
    int cls = pane ? ktgl_classify_pane_cached(pane, &g_bounds, &t_cache) : -1;
    if (cls < 0 && live_node != snap_node) {
        const void *lp = ktgl_resolve_live_pane((const void *)live_node, &g_bounds);
        if (lp && lp != pane) { pane = lp; cls = ktgl_classify_pane_cached(lp, &g_bounds, &t_cache); }
    }
    uint8_t wid = cls >= 0 ? (uint8_t)cls : 0u;
    observe_flight_hud(pane, wid);
    /* Apply flight state after classification so cached panes can change screens. */
    if (wid == KTGL_WID_SPEECH || wid == KTGL_WID_BALLOON) {
        uint64_t now = dm_nvn_frame_count();
        if (now >= atomic_load(&g_flight_until) && now >= atomic_load(&g_bypass_until))
            wid = KTGL_WID_WORLD_MARKER;
    }
    if (atomic_load_explicit(&g_pane_diag_on, memory_order_relaxed)) {
        pthread_mutex_lock(&g_diag_mu);
        uint32_t id = pane ? diag_find_source((uintptr_t)pane, wid) : 0u;
        diag_snap_put(snap_node, id, wid);
        pthread_mutex_unlock(&g_diag_mu);
    }
    ktgl_snap_put(&g_snap_map, (const void *)snap_node, wid);
    return 0u;
}

uintptr_t ktgl_aoi_mgr_enter(uintptr_t mgr, uintptr_t u1, uintptr_t u2) {
    (void)u1;
    (void)u2;
    if (!ktgl_tag_configured()) {
        if (t_st.wid != 0u) { t_st.wid = 0u; dm_nvn_set_source_tag(0u); }
        t_st.in_mgr = 0u;
        t_st.span_open = 0u;
        t_st.mgr_depth = 0u;
        t_st.mgr = mgr;
        return 0u;
    }
    if (t_st.in_mgr && t_st.mgr_depth > 0u) {
        if (t_st.mgr_depth < 255u) t_st.mgr_depth++;
        return 0u;
    }
    ensure_guest_bounds();
    static _Atomic uint32_t s_enter_gen = 0u;
    if (((atomic_fetch_add_explicit(&s_enter_gen, 1u, memory_order_relaxed) + 1u) & 63u) == 0u) {
        (void)ktgl_pg_bump_epoch();
    }
    t_st.mgr = mgr;
    uintptr_t ctx = rd_ptr_at(mgr, AOI_MGR_CTX_OFF);
    if (ctx < 0x10000ULL) return 0u;
    uintptr_t cur = rd_ptr_at(ctx, AOI_CTX_CUR_OFF);
    int deferred = 0;
    (void)resolve_cons_ctx(ctx, &deferred);
    t_st.in_mgr = 1u;
    t_st.mgr_depth = 1u;
    t_st.span_ctx = ctx;
    t_st.span_start = cur;
    t_st.span_open = (cur >= 0x10000ULL) ? 1u : 0u;
    t_st.wid = 0u;
    if (!deferred && rd_u32_at(ctx, AOI_CTX_BATCH_OFF) == 0u) dm_nvn_set_source_tag(0u);
    return 0u;
}

uintptr_t ktgl_aoi_pre_node(uintptr_t node_obj, uintptr_t mgr, uintptr_t unused) {
    (void)unused;
    if (!ktgl_tag_configured()) {
        if (t_st.wid != 0u) { t_st.wid = 0u; dm_nvn_set_source_tag(0u); }
        return 0u;
    }
    ensure_guest_bounds();
    int cls = ktgl_snap_get(&g_snap_map, (const void *)node_obj);
    uint64_t wid = cls >= 0 ? (uint8_t)cls : 0u;
    if (atomic_load_explicit(&g_pane_diag_on, memory_order_relaxed)) {
        uint64_t source_tag = 0u;
        if (diag_snap_get(node_obj, &source_tag)) wid = source_tag;
    }
    /* During a flight boss, route speech at natural batch boundaries.
     * No producer or consumer may request a guest flush in this mode. */
    if (!ktgl_flush_allowed()) wid = dialogue_only(wid);
    if (t_st.in_mgr && wid == t_st.wid) return 0u;
    uintptr_t eff_mgr = t_st.mgr ? t_st.mgr : mgr;
    uintptr_t ctx = rd_ptr_at(eff_mgr, AOI_MGR_CTX_OFF);
    if (ctx < 0x10000ULL) return 0u;
    uintptr_t cur = rd_ptr_at(ctx, AOI_CTX_CUR_OFF);
    int deferred = 0;
    uintptr_t cons_ctx = resolve_cons_ctx(ctx, &deferred);
    if (!t_st.in_mgr) {
        t_st.in_mgr = 1u;
        t_st.span_ctx = ctx;
        t_st.span_start = cur;
        t_st.span_open = (cur >= 0x10000ULL) ? 1u : 0u;
    } else if (wid != t_st.wid) {
        close_open_span(ctx, cons_ctx, cur);
    }
    if (wid == t_st.wid) return 0u;
    if (deferred) { t_st.wid = wid; return 0u; }
    if (rd_u32_at(ctx, AOI_CTX_BATCH_OFF) != 0u && ktgl_flush_allowed()) {
        t_st.pend_kind = 1u;
        t_st.pend_wid = wid;
        t_st.pend_ctx = ctx;
        return ctx;
    }
    t_st.wid = wid;
    dm_nvn_set_source_tag(wid);
    return 0u;
}

uintptr_t ktgl_aoi_mgr_exit(uintptr_t mgr, uintptr_t u1, uintptr_t u2) {
    (void)u1;
    (void)u2;
    if (t_st.mgr_depth > 1u) {
        t_st.mgr_depth--;
        return 0u;
    }
    t_st.mgr_depth = 0u;
    uintptr_t eff_mgr = t_st.mgr ? t_st.mgr : mgr;
    uintptr_t ctx = rd_ptr_at(eff_mgr, AOI_MGR_CTX_OFF);
    int deferred = 0;
    if (ctx >= 0x10000ULL) {
        uintptr_t cons_ctx = resolve_cons_ctx(ctx, &deferred);
        close_open_span(ctx, cons_ctx, rd_ptr_at(ctx, AOI_CTX_CUR_OFF));
    }
    t_st.in_mgr = 0u;
    t_st.span_open = 0u;
    t_st.mgr = 0u;
    t_st.cur_pane = NULL;
    if (deferred) { t_st.wid = 0u; return 0u; }
    if (ctx >= 0x10000ULL && rd_u32_at(ctx, AOI_CTX_BATCH_OFF) != 0u && t_st.wid != 0u && ktgl_flush_allowed()) {
        t_st.pend_kind = 1u;
        t_st.pend_wid = 0u;
        t_st.pend_ctx = ctx;
        return ctx;
    }
    t_st.wid = 0u;
    dm_nvn_set_source_tag(0u);
    return 0u;
}

uintptr_t ktgl_aoi_rollover(uintptr_t base, uintptr_t end, uintptr_t ctx) {
    if (t_st.in_mgr && end > base && (end - base) <= AOI_SPAN_MAX_BYTES) {
        int deferred = 0;
        uintptr_t cons_ctx = resolve_cons_ctx(ctx, &deferred);
        uintptr_t lo = (t_st.span_open && t_st.span_ctx == ctx &&
                        t_st.span_start >= base && t_st.span_start <= end)
                           ? t_st.span_start
                           : base;
        span_push(cons_ctx, lo, end, t_st.wid);
        t_st.span_ctx = ctx;
        t_st.span_open = 1u;
        t_st.span_start = 0u;
        return 0u;
    }
    t_st.span_open = 0u;
    t_st.span_start = 0u;
    return 0u;
}

uintptr_t ktgl_aoi_cons_cmd(uintptr_t cmd_va, uintptr_t ctx, uintptr_t u2) {
    (void)u2;
    if (!ktgl_tag_configured()) {
        if (t_st.cons_wid != 0u) { t_st.cons_wid = 0u; dm_nvn_set_source_tag(0u); }
        return 0u;
    }
    uint64_t wid = span_lookup(ctx, cmd_va);
    if (!ktgl_flush_allowed()) wid = dialogue_only(wid);
#ifndef KTGL_HOST_TEST
    if (wid != 0u && !atomic_exchange_explicit(&g_logged_cons, 1, memory_order_relaxed)) {
        LOG("ktgl: first consumer UI tag ctx=%#llx wid=%u",
            (unsigned long long)ctx, (unsigned)(wid & 0x7fu));
    }
#endif
    uint64_t prev = ctx_wid_get(ctx);
    if (wid == prev) {
        if (t_st.cons_wid != wid) { t_st.cons_wid = wid; dm_nvn_set_source_tag(wid); }
        return 0u;
    }
    if (ctx >= 0x10000ULL && rd_u32_at(ctx, AOI_CTX_BATCH_OFF) != 0u && ktgl_flush_allowed()) {
        if (t_st.cons_wid != prev) { t_st.cons_wid = prev; dm_nvn_set_source_tag(prev); }
        t_st.pend_kind = 2u;
        t_st.cons_pend_wid = wid;
        t_st.pend_ctx = ctx;
        return ctx;
    }
    ctx_wid_set(ctx, wid);
    t_st.cons_wid = wid;
    dm_nvn_set_source_tag(wid);
    return 0u;
}

uintptr_t ktgl_aoi_cons_pkt_begin(uintptr_t ctx, uintptr_t lo, uintptr_t hi) {
    t_st.pkt_ctx = ctx;
    t_st.pkt_lo = (hi > lo) ? lo : 0u;
    t_st.pkt_hi = (hi > lo) ? hi : 0u;
    t_st.last_ctx = 0u;
    t_st.miss_ctx = 0u;
    if (ctx_wid_get(ctx) != 0u || t_st.cons_wid != 0u) {
        ctx_wid_set(ctx, 0u);
        t_st.cons_wid = 0u;
        dm_nvn_set_source_tag(0u);
    }
    return 0u;
}

uintptr_t ktgl_aoi_cons_pkt_end(uintptr_t ctx, uintptr_t u1, uintptr_t u2) {
    (void)u1;
    (void)u2;
    if (t_st.pkt_ctx == ctx && t_st.pkt_hi > t_st.pkt_lo) {
        span_retire_range(ctx, t_st.pkt_lo, t_st.pkt_hi);
    }
    t_st.pkt_ctx = 0u;
    t_st.pkt_lo = 0u;
    t_st.pkt_hi = 0u;
    t_st.last_ctx = 0u;
    t_st.miss_ctx = 0u;
    uint64_t prev = ctx_wid_get(ctx);
    if (ctx >= 0x10000ULL && rd_u32_at(ctx, AOI_CTX_BATCH_OFF) != 0u
            && (t_st.cons_wid != 0u || prev != 0u) && ktgl_flush_allowed()) {
        t_st.pend_kind = 2u;
        t_st.cons_pend_wid = 0u;
        t_st.pend_ctx = ctx;
        return ctx;
    }
    if (prev != 0u) ctx_wid_set(ctx, 0u);
    if (t_st.cons_wid != 0u) { t_st.cons_wid = 0u; dm_nvn_set_source_tag(0u); }
    return 0u;
}

uintptr_t ktgl_aoi_cons_end(uintptr_t ctx, uintptr_t u1, uintptr_t u2) {
    (void)u1;
    (void)u2;
    ctx_wid_set(ctx, 0u);
    t_st.cons_wid = 0u;
    dm_nvn_set_source_tag(0u);
    return 0u;
}

uintptr_t ktgl_aoi_cons_exit(uintptr_t u0, uintptr_t u1, uintptr_t u2) {
    (void)u0;
    (void)u1;
    (void)u2;
    t_st.cons_wid = 0u;
    dm_nvn_set_source_tag(0u);
    return 0u;
}

uintptr_t ktgl_aoi_post_flush(uintptr_t ctx, uintptr_t u1, uintptr_t u2) {
    (void)u1;
    (void)u2;
    if (t_st.pend_kind == 1u) {
        t_st.wid = t_st.pend_wid;
        dm_nvn_set_source_tag(t_st.wid);
        uintptr_t cur = rd_ptr_at(ctx, AOI_CTX_CUR_OFF);
        if (cur >= 0x10000ULL) {
            t_st.span_ctx = ctx;
            t_st.span_start = cur;
            t_st.span_open = 1u;
        }
    } else if (t_st.pend_kind == 2u) {
        ctx_wid_set(ctx, t_st.cons_pend_wid);
        t_st.cons_wid = t_st.cons_pend_wid;
        dm_nvn_set_source_tag(t_st.cons_wid);
    }
    t_st.pend_kind = 0u;
    return 0u;
}

static uintptr_t hook_va_for(uint8_t kind) {
    switch (kind) {
    case HK_NODE:      return (uintptr_t)ktgl_aoi_pre_node;
    case HK_EXIT:      return (uintptr_t)ktgl_aoi_mgr_exit;
    case HK_ROLL:      return (uintptr_t)ktgl_aoi_rollover;
    case HK_CONS:           return (uintptr_t)ktgl_aoi_cons_cmd;
    case HK_CONS_PKT_BEGIN: return (uintptr_t)ktgl_aoi_cons_pkt_begin;
    case HK_CONS_PKT_END:   return (uintptr_t)ktgl_aoi_cons_pkt_end;
    case HK_CONS_END:       return (uintptr_t)ktgl_aoi_cons_end;
    case HK_CONS_EXIT:      return (uintptr_t)ktgl_aoi_cons_exit;
    case HK_ENTER:          return (uintptr_t)ktgl_aoi_mgr_enter;
    case HK_PANE:           return (uintptr_t)ktgl_aoi_on_pane;
    case HK_SUBMIT:         return (uintptr_t)ktgl_aoi_on_submit;
    default:                return 0u;
    }
}

static int hook_needs_flush(uint8_t kind) {
    return kind == HK_NODE || kind == HK_EXIT || kind == HK_CONS || kind == HK_CONS_PKT_END;
}

void ktgl_ui_tag_reset_for_test(void) {
    pthread_mutex_lock(&g_ring.mu);
    memset(g_ring.items, 0, sizeof g_ring.items);
    atomic_store_explicit(&g_ring.head, 0u, memory_order_relaxed);
    atomic_store_explicit(&g_ring.tail, 0u, memory_order_relaxed);
    atomic_store_explicit(&g_ring.gen, 1u, memory_order_release);
    pthread_mutex_unlock(&g_ring.mu);
    for (uint32_t i = 0u; i < AOI_CTX_SLOTS; i++) {
        atomic_store_explicit(&g_ctx_keys[i], 0u, memory_order_relaxed);
        atomic_store_explicit(&g_ctx_wids[i], 0u, memory_order_relaxed);
    }
    atomic_store(&g_flight_until, 0);
    atomic_store(&g_air_until, 0);
    atomic_store(&g_boss_until, 0);
    atomic_store(&g_bypass_until, 0);
    ktgl_snap_reset(&g_snap_map);
    memset(&t_st, 0, sizeof t_st);
    atomic_store_explicit(&g_tag_env_gen, ~0u, memory_order_relaxed);
    atomic_store_explicit(&g_tag_env_on, 1, memory_order_relaxed);
    atomic_store_explicit(&g_logged_span, 0, memory_order_relaxed);
    atomic_store_explicit(&g_logged_cons, 0, memory_order_relaxed);
    memset(&t_cache, 0, sizeof t_cache);
}

void ktgl_ui_tag_set_bounds_for_test(KtglAddrBounds b) {
    g_bounds = b;
}

int ktgl_ui_tag_install_raw(
    uint8_t *base, uint64_t text_end, uint64_t ro_off, uint64_t data_off,
    uint64_t mod_end, const char *build_id) {
    const char *env = getenv("DM_KTGL_TAG");
    if (env && !strcmp(env, "0")) return 0;
    if (!base || !build_id || strcmp(build_id, AOI_BUILD_ID)) return 0;
    if (!ktgl_check_zero_slack(base, AOI_SLACK_LO, AOI_SLACK_HI)) return -1;
    if (!ktgl_check_sites(base, text_end, k_aoi_sites, AOI_SITE_COUNT)) return -1;
    uint64_t mhi = mod_end > data_off ? mod_end : data_off;
    g_bounds.ro_lo = (uintptr_t)base + ro_off;
    g_bounds.ro_hi = (uintptr_t)base + ktgl_nso_vtable_end(base, data_off, mhi);
    g_bounds.mod_lo = (uintptr_t)base;
    g_bounds.mod_hi = (uintptr_t)base + mhi;
    ensure_guest_bounds();
    KtglEmitCtx ctx = {
        .pool_lo = AOI_SLACK_LO, .pool_hi = AOI_SLACK_HI, .cur = AOI_SLACK_LO,
        .flush_off = AOI_FLUSH_OFF,
        .bridge_va = (uintptr_t)ktgl_ui_bridge,
        .post_flush_va = (uintptr_t)ktgl_aoi_post_flush,
    };
    if (!ktgl_emit_flush_trampoline(base, &ctx)) return -1;
    for (size_t i = 0; i < AOI_SITE_COUNT; i++) {
        uint8_t hk = k_aoi_sites[i].hook_kind;
        int ok = hook_needs_flush(hk)
            ? ktgl_emit_site_stub(base, &ctx, &k_aoi_sites[i], hook_va_for(hk))
            : ktgl_emit_call_stub(base, &ctx, &k_aoi_sites[i], hook_va_for(hk));
        if (!ok) return -1;
    }
    dm_nvn_enable_wid();
    return 1;
}

#ifndef KTGL_HOST_TEST
int ktgl_ui_tag_install(module_t *m) {
    if (!m) return 0;
    uint64_t mend = m->key_page_off ? m->key_page_off : m->size;
    int r = ktgl_ui_tag_install_raw(m->base, m->text_end, m->ro_off, m->data_off, mend, m->build_id);
    if (r > 0) LOG("ktgl: UI widget tagger enabled (%u hooks)", AOI_SITE_COUNT);
    else if (r < 0) LOG("[RED] ktgl: UI widget tagger skipped (site/slack mismatch)");
    return r;
}
#endif
