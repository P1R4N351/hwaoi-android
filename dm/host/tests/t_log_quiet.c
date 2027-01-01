// The quiet log (log_quiet.h): with DM_LOG_QUIET=1 a routine statistics line is printed once per call site, every other line always; without it nothing is left out
#include <stdio.h>
#include "../log_quiet.h"
static int fails;
#define CHECK(c) do { if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
static int printed, evaluated;
static int arg(void) { return ++evaluated; }
#define LOG(...) do { static signed char log_site_; if (dm_log_keep(&log_site_, DM_LOG_FMT_(__VA_ARGS__, 0))) { char b[256]; snprintf(b, sizeof b, "[dm] " __VA_ARGS__); printed++; } } while (0)
#define VLOG(...) LOG("[vk] " __VA_ARGS__)
static int runs(void (*f)(void)) { printed = 0; for (int i = 0; i < 5; i++) f(); return printed; }
// One function per state: a call site is looked up once
#define SITES(s) \
    static void longframe_##s(void) { LOG("[longframe] %s", "frame 1"); } static void pace_##s(void) { VLOG("pace up to frame %d", arg()); } \
    static void fps_##s(void) { VLOG("fps: %.1f game frames a second", 1.0); } static void red_##s(void) { LOG("[RED] vk: fence %d", 1); } \
    static void crash_##s(void) { LOG("CRASH sig=%d", 11); } static void maps_##s(void) { VLOG("memory maps: %ld of %d (vm.max_map_count, %d %%)", 1L, 2, 3); } \
    static void over_##s(void) { VLOG("memory maps: %ld of %d (%d %%), over the budget", 1L, 2, 3); } static void bare_##s(void) { LOG("plain"); }
SITES(off) SITES(on)
int main(void) {
    unsetenv("DM_LOG_QUIET");
    CHECK(runs(longframe_off) == 5); CHECK(runs(pace_off) == 5); CHECK(runs(red_off) == 5); CHECK(runs(maps_off) == 5); CHECK(runs(bare_off) == 5);
    CHECK(runs(fps_off) == 5); CHECK(runs(crash_off) == 5); CHECK(runs(over_off) == 5);
    setenv("DM_LOG_QUIET", "1", 1); evaluated = 0;
    CHECK(runs(longframe_on) == 1); CHECK(runs(pace_on) == 1); CHECK(evaluated == 1); CHECK(runs(fps_on) == 1); CHECK(runs(maps_on) == 1);
    CHECK(runs(red_on) == 5); CHECK(runs(crash_on) == 5); CHECK(runs(over_on) == 5); CHECK(runs(bare_on) == 5);
    printf("t_log_quiet: %s\n", fails ? "FAIL" : "PASS"); return fails != 0;
}
