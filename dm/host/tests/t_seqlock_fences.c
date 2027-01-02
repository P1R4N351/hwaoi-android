// SPDX-License-Identifier: MIT
// Multi-threaded reader/writer invariant test for ARM64-fenced seqlocks (#3).
#define _DEFAULT_SOURCE
#include <assert.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "nvn_reg_fast.h"
#include "vka_pcache_fast.h"
#include "gate_fast.h"
#include "time_fast.h"
#include "vka_mem_sparse_fast.h"
#include "vka_tbuf_vl_fast.h"
#include "hle_codec_fast.h"

enum { SEQ_ITERS = 50000, SEQ_THREADS = 2 };

typedef struct {
    _Atomic int stop;
    _Atomic uint64_t reads_ok;
    nvn_fl_summary fl;
    nvn_ft_summary ft;
    vka_lshort_cache ls;
    gate_fast_om_cache gom;
    gate_fast_mod_idx gmod;
    time_fast_ctx_slot tctx;
    time_fast_cal_slot tcal;
    time_fast_loc_slot tloc;
    vka_mem_pool_map_t mpm;
    vka_pend_filter_t pf;
    vka_timg_wfilter_t wf;
    dm_opus_cache oc;
} seq_ctx;

static void write_step(seq_ctx *c, uint64_t i) {
    uint64_t tag = i + 1u;
    uintptr_t lo = (uintptr_t)((tag & 0xffu) * 0x10000u + 0x1000u);
    uintptr_t hi = lo + 0x2000u;
    nvn_fl_sum_wbegin(&c->fl);
    nvn_fl_sum_wadd(&c->fl, lo, hi);
    nvn_fl_sum_wend(&c->fl, 1u);
    nvn_ft_sum_wbegin(&c->ft);
    nvn_ft_sum_witem(&c->ft, lo, hi, tag);
    nvn_ft_sum_wend(&c->ft, 1u);
    uintptr_t sh[8];
    uint64_t val[4];
    for (int k = 0; k < 8; k++) sh[k] = (uintptr_t)(tag ^ (0x1111u * (uint64_t)(k + 1)));
    for (int k = 0; k < 4; k++) val[k] = tag ^ (0x9e3779b97f4a7c15ull * (uint64_t)(k + 1));
    vka_lshort_put(&c->ls, 0x42u, sh, (uint32_t)(tag & 1u), val, sizeof val);
    gate_fast_om_put(&c->gom, (const void *)0x1000, (const void *)(uintptr_t)tag, 1u);
    gate_fast_mod_write(&c->gmod, (const void *)0x100000, (void *)(uintptr_t)tag, 0x100000, 0x200000, 0, 0);
    uint8_t buf[0x24];
    memset(buf, (int)(tag & 0xffu), sizeof buf);
    time_fast_ctx_write(&c->tctx, (int64_t)tag, buf);
    uint64_t cw = tag ^ 0x55aa55aaull;
    uint64_t aw[3] = {tag ^ 1u, tag ^ 2u, tag ^ 3u};
    time_fast_cal_write(&c->tcal, (int64_t)tag, tag ^ 0x77u, &cw, aw);
    time_fast_loc_write(&c->tloc, tag ^ 0x33u, (const char *)buf);
    vka_mem_lazy_publish(&c->mpm, 1u, lo, hi, vka_ms_bloom_bits(lo, hi, 16u), vka_ms_bloom_bits(lo, hi, 22u));
    vka_pend_publish_ranges(&c->pf, &lo, &hi, 1u, 1);
    if (i & 1u) vka_timg_wf_add(&c->wf, (uint64_t)lo, 0x2000u);
    else vka_timg_wf_clear(&c->wf);
    dm_opus_cache_put(&c->oc, 0x8000u, (void *)(uintptr_t)tag, (int)(tag & 3u) + 1);
}

static void check_reader_step(seq_ctx *c, uint64_t iter) {
    uint64_t probe = (iter & 0xffu) * 0x10000u + 0x1000u;
    (void)nvn_fl_sum_disjoint(&c->fl, (uintptr_t)probe, (uintptr_t)(probe + 0x1000u));
    (void)nvn_ft_sum_empty(&c->ft);
    (void)nvn_ft_sum_no_serial(&c->ft, iter + 1u);
    (void)nvn_ft_sum_disjoint(&c->ft, (uintptr_t)probe, (uintptr_t)(probe + 0x1000u));
    uintptr_t sh[8];
    uint64_t val[4] = {0};
    uint64_t tag = (iter % 100u) + 1u;
    for (int k = 0; k < 8; k++) sh[k] = (uintptr_t)(tag ^ (0x1111u * (uint64_t)(k + 1)));
    if (vka_lshort_get(&c->ls, 0x42u, sh, (uint32_t)(tag & 1u), val, sizeof val, 0)) {
        for (int k = 0; k < 4; k++) assert(val[k] == (tag ^ (0x9e3779b97f4a7c15ull * (uint64_t)(k + 1))));
        atomic_fetch_add_explicit(&c->reads_ok, 1u, memory_order_relaxed);
    }
    void *ov = NULL;
    if (gate_fast_om_get(&c->gom, (const void *)0x1000, &ov)) assert((uintptr_t)ov > 0u);
    if (gate_fast_mod_try(&c->gmod, (const void *)0x100000, &ov) && ov) assert((uintptr_t)ov <= SEQ_ITERS);
    uint8_t buf[0x24];
    if (time_fast_ctx_read(&c->tctx, 0, 0, buf)) {
        for (int k = 1; k < 0x20; k++) assert(buf[k] == buf[0]);
        atomic_fetch_add_explicit(&c->reads_ok, 1u, memory_order_relaxed);
    }
    uint64_t cw = 0, aw[3] = {0};
    if (time_fast_cal_read(&c->tcal, (int64_t)tag, tag ^ 0x77u, &cw, aw)) {
        assert(cw == (tag ^ 0x55aa55aaull) && aw[0] == (tag ^ 1u) && aw[1] == (tag ^ 2u) && aw[2] == (tag ^ 3u));
    }
    if (time_fast_loc_read(&c->tloc, tag ^ 0x33u, (char *)buf)) {
        for (int k = 1; k < 0x24; k++) assert(buf[k] == buf[0]);
    }
    (void)vka_mem_lazy_may_overlap(&c->mpm, probe, probe + 0x1000u);
    (void)vka_pend_may_overlap(&c->pf, probe, probe + 0x1000u);
    (void)vka_timg_wf_may_overlap(&c->wf, probe, 0x1000u);
    int ch = 0;
    void *op = dm_opus_cache_get(&c->oc, 0x8000u, &ch);
    if (op) assert(ch == (int)((uintptr_t)op & 3u) + 1);
}

static void *writer_fn(void *arg) {
    seq_ctx *c = arg;
    for (uint64_t i = 0; i < SEQ_ITERS; i++) write_step(c, i);
    atomic_store_explicit(&c->stop, 1, memory_order_release);
    return NULL;
}

static void *reader_fn(void *arg) {
    seq_ctx *c = arg;
    for (uint64_t i = 0; i < SEQ_ITERS * 4u; i++) {
        if (atomic_load_explicit(&c->stop, memory_order_acquire)) break;
        check_reader_step(c, i);
    }
    return NULL;
}

static seq_ctx g_ctx;

int main(void) {
    memset(&g_ctx, 0, sizeof g_ctx);
    atomic_store(&g_ctx.gom.gen, 1u);
    gate_fast_mod_publish_span(&g_ctx.gmod, 0x100000, 0x200000);
    dm_opus_cache_init(&g_ctx.oc);
    pthread_t w, r[SEQ_THREADS];
    assert(pthread_create(&w, NULL, writer_fn, &g_ctx) == 0);
    for (int i = 0; i < SEQ_THREADS; i++) assert(pthread_create(&r[i], NULL, reader_fn, &g_ctx) == 0);
    assert(pthread_join(w, NULL) == 0);
    for (int i = 0; i < SEQ_THREADS; i++) assert(pthread_join(r[i], NULL) == 0);
    printf("t_seqlock_fences: ok (iters=%u, verified_reads=%llu)\n",
           SEQ_ITERS, (unsigned long long)atomic_load(&g_ctx.reads_ok));
    return 0;
}
