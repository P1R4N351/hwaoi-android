// The quiet log (DM_LOG_QUIET=1): the host's periodic statistics lines, which a healthy run repeats for its whole length (39 of the 45 thousand lines of an 82-minute run were
// one kind), are printed once each and then left out. Every other line stays: start-up, [RED], warnings, crashes and their dumps, saves. A line is told by the start of its
// format, looked up once per call site; after that a kept or dropped line costs one byte's load
#pragma once
#include <stdlib.h>
#include <string.h>

#define DM_LOG_FMT_(fmt, ...) fmt
static inline int dm_log_quiet(void) { const char *e = getenv("DM_LOG_QUIET"); return e && !strcmp(e, "1"); }
__attribute__((unused, cold, noinline)) static int dm_log_routine(const char *fmt) {
    static const char *const k[] = {
        "[longframe] ", "[mem] rss: ", "audio #%d device callbacks ",
        "[nvn] timing up to ", "[nvn] on-screen up to ", "[nvn] frame interval up to ", "[nvn] vertex bindings up to ", "[nvn] pipelines up to ", "[nvn] translation up to ",
        "[nvn] packaged textures: first uploads ", "[nvn] threads up to ", "[nvn] file-backed pools at present ",
        "[vk] fps: ", "[vk] pace up to ", "[vk] pace cost up to ", "[vk] replay up to ", "[vk] replay worker up to ", "[vk] dispatches up to ",
        "[vk] memory: placed pools ", "[vk] memory maps: %ld of %d (vm.max_map_count", "[vk] frame generation: pre-HUD snapshots %llu made",
    };
    for (size_t i = 0; i < sizeof k / sizeof *k; i++) if (!strncmp(fmt, k[i], strlen(k[i]))) return 1;
    return 0;
}
// site: 0 = not looked up yet, 1 = always printed, 2 = printed once, now left out
static inline int dm_log_keep(signed char *site, const char *fmt) {
    signed char s = __atomic_load_n(site, __ATOMIC_RELAXED);
    if (__builtin_expect(s != 0, 1)) return s == 1;
    __atomic_store_n(site, dm_log_quiet() && dm_log_routine(fmt) ? 2 : 1, __ATOMIC_RELAXED);
    return 1;
}
