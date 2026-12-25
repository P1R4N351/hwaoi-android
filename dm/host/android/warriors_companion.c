// SPDX-License-Identifier: MIT
// Android bridge between the Warriors HUD, frame samples, and the companion presentation.
#include "ktgl_companion.h"
#include "input_android.h"
#include "dm.h"
#include "plat/plat.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

_Static_assert(KTGL_BTN_A == DM_BTN_A && KTGL_BTN_B == DM_BTN_B &&
               KTGL_BTN_X == DM_BTN_X && KTGL_BTN_Y == DM_BTN_Y &&
               KTGL_BTN_RS == DM_BTN_RS && KTGL_BTN_L == DM_BTN_L &&
               KTGL_BTN_R == DM_BTN_R && KTGL_BTN_LEFT == DM_BTN_LEFT &&
               KTGL_BTN_UP == DM_BTN_UP && KTGL_BTN_RIGHT == DM_BTN_RIGHT &&
               KTGL_BTN_DOWN == DM_BTN_DOWN,
               "companion button bits must match dm_input.h");

__attribute__((weak)) int dm_movie_playing(void);
__attribute__((weak)) uint64_t dm_fs_commit_count(void);
__attribute__((weak)) int nxhost_fps(float *out, int n);
__attribute__((weak)) int nxhost_paused(void);
__attribute__((weak)) int nvn_game_fps(void);

static pthread_mutex_t g_companion_mu = PTHREAD_MUTEX_INITIALIZER;
static KtglCompanionCtx g_ktgl_ctx;
static int g_companion_inited;
static uint64_t g_prev_ktgl_btn;

static int companion_game_supported(void) {
    return strcmp(DM_GAME_ID, "04003F40232DE000") == 0;
}

static void companion_ensure_init_locked(void) {
    if (!g_companion_inited) {
        ktgl_companion_init(&g_ktgl_ctx, KTGL_GAME_AOI, 0, 0);
        g_companion_inited = 1;
    }
}

static int companion_enabled(void) {
    const char *e = getenv("DM_COMPANION");
    return !(e && strcmp(e, "0") == 0);
}

static uint64_t companion_main_base(void) {
    for (int i = 0; i < g_nmod; i++) {
        if (strcmp(g_mod[i].name, "main") == 0) return (uint64_t)(uintptr_t)g_mod[i].base;
    }
    return 0ULL;
}

static float companion_read_fps(void) {
    float fv[2] = {0.0f, 0.0f};
    if (nxhost_fps && nxhost_fps(fv, 2) && fv[0] > 0.0f) return fv[0];
    if (nvn_game_fps) return (float)nvn_game_fps();
    return 0.0f;
}

static void ktgl_companion_present_tick(int en, uint64_t now_ns) {
    const char *build = dm_main_build();
    int loaded = (build && build[0] != '\0' && companion_main_base() != 0ULL) ? 1 : 0;
    int32_t lx = 0, ly = 0, rx = 0, ry = 0;
    uint64_t phys = 0ULL;
    nxhost_companion_pad_peek(&lx, &ly, &rx, &ry, &phys);
    KtglHostSample sample = {
        .enabled = en, .game_kind = KTGL_GAME_AOI, .main_loaded = loaded,
        .build_ok = loaded,
        .host_paused = nxhost_paused ? nxhost_paused() : 0,
        .movie_playing = dm_movie_playing ? dm_movie_playing() : 0,
        .save_busy = 0,
        .save_commits = dm_fs_commit_count ? dm_fs_commit_count() : 0ULL,
        .now_ns = now_ns, .fps = companion_read_fps(),
        .lx = lx, .ly = ly, .rx = rx, .ry = ry, .phys_buttons = phys,
    };
    uint64_t seq_btn = 0ULL;
    int push = 0;
    if (pthread_mutex_lock(&g_companion_mu) != 0) return;
    companion_ensure_init_locked();
    ktgl_companion_present(&g_ktgl_ctx, &sample);
    seq_btn = g_ktgl_ctx.seq_buttons;
    if (seq_btn != g_prev_ktgl_btn) { g_prev_ktgl_btn = seq_btn; push = 1; }
    (void)pthread_mutex_unlock(&g_companion_mu);
    if (push) nxhost_companion_buttons_set(seq_btn);
}

void dm_companion_present(uint64_t frame) {
    (void)frame;
    if (!companion_game_supported()) return;
    ktgl_companion_present_tick(companion_enabled(), plat_clock_ns(CLOCK_MONOTONIC));
}

int nxhost_companion_state(int64_t out[COMPANION_STATE_FIELDS]) {
    if (!out) return 0;
    CompanionState st;
    uint64_t st_ns = 0ULL;
    if (pthread_mutex_lock(&g_companion_mu) != 0) return 0;
    companion_ensure_init_locked();
    st = g_ktgl_ctx.state;
    st_ns = g_ktgl_ctx.state_ns;
    (void)pthread_mutex_unlock(&g_companion_mu);
    if (!companion_game_supported() || !companion_enabled()) {
        companion_state_clear(&st);
        companion_state_words(&st, 0, out);
        return 0;
    }
    int64_t age_ms = -1;
    if (st_ns > 0ULL) {
        uint64_t now_ns = plat_clock_ns(CLOCK_MONOTONIC);
        age_ms = (now_ns >= st_ns) ? (int64_t)((now_ns - st_ns) / 1000000ULL) : 0;
    }
    companion_state_words(&st, age_ms, out);
    return (st.status != COMPANION_STATE_NONE && st_ns > 0ULL) ? 1 : 0;
}

void nxhost_companion_set_page(int page) {
    if (pthread_mutex_lock(&g_companion_mu) != 0) return;
    companion_ensure_init_locked();
    g_ktgl_ctx.user_page = (int32_t)page;
    (void)pthread_mutex_unlock(&g_companion_mu);
}

int nxhost_companion_detail(
    int32_t *ints, int max_ints, float *flts, int max_flts, char *txt, int max_txt) {
    if (!companion_game_supported() || !companion_enabled()) return 0;
    int ok = 0;
    if (pthread_mutex_lock(&g_companion_mu) != 0) return 0;
    companion_ensure_init_locked();
    if (g_ktgl_ctx.state.status != COMPANION_STATE_NONE && g_ktgl_ctx.state_ns > 0ULL) {
        ok = ktgl_companion_pack_detail(&g_ktgl_ctx, ints, max_ints, flts, max_flts, txt, max_txt);
    }
    (void)pthread_mutex_unlock(&g_companion_mu);
    return ok;
}

int nxhost_companion_fire(int action_id) {
    if (!companion_game_supported() || !companion_enabled()) return 0;
    uint64_t now_ns = plat_clock_ns(CLOCK_MONOTONIC);
    int ok = 0;
    uint64_t seq_btn = 0ULL;
    if (pthread_mutex_lock(&g_companion_mu) != 0) return 0;
    companion_ensure_init_locked();
    ok = ktgl_companion_fire(&g_ktgl_ctx, action_id, now_ns);
    seq_btn = g_ktgl_ctx.seq_buttons;
    if (ok && seq_btn != g_prev_ktgl_btn) g_prev_ktgl_btn = seq_btn;
    (void)pthread_mutex_unlock(&g_companion_mu);
    if (ok) nxhost_companion_buttons_set(seq_btn);
    return ok;
}

void nxhost_companion_abort_seq(void) {
    if (!companion_game_supported()) return;
    if (pthread_mutex_lock(&g_companion_mu) != 0) return;
    companion_ensure_init_locked();
    ktgl_companion_abort(&g_ktgl_ctx);
    g_prev_ktgl_btn = 0ULL;
    (void)pthread_mutex_unlock(&g_companion_mu);
    nxhost_companion_buttons_set(0ULL);
}

int nxhost_companion_pin(int op, int slot, const char *label) {
    if (!companion_game_supported() || !companion_enabled()) return -1;
    int rc = -1;
    if (pthread_mutex_lock(&g_companion_mu) != 0) return -1;
    companion_ensure_init_locked();
    rc = ktgl_companion_pin(&g_ktgl_ctx, op, slot, label);
    (void)pthread_mutex_unlock(&g_companion_mu);
    return rc;
}
