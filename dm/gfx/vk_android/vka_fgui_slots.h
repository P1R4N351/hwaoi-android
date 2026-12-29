// SPDX-License-Identifier: MIT
// The pre-HUD snapshot ring's choices (vka_fgui.c), without Vulkan so the host test (dm/tools/tests/test_fgui_slots.py) runs them
#pragma once
#include <stdint.h>

typedef struct { int made, valid; uint32_t fmt, w, h; uint64_t src, after; } fgui_slot_meta;

// Whether a pass of w x h is worth a snapshot: once the shown window image's size is known (shown_w != 0), only passes of that size. KTGL also composes a
// smaller scene target the same way (1600x900 under a 1920x1080 window texture on the Thor): its snapshots never match the image shown and only cost a copy,
// and in a ring shared with the window's size they made slots flip between the two sizes, each flip a reallocation behind an idle queue (86-212 per session)
static inline int fgui_size_wanted(uint32_t shown_w, uint32_t shown_h, uint32_t w, uint32_t h) {
    return !shown_w || (w == shown_w && h == shown_h);
}

// The slot a snapshot of (fmt, w, h) of image src, recorded after timeline value `after`, goes to: the same frame's earlier snapshot of src (replaced); else a
// free slot already made in this size and format; else the oldest slot made in it; else a slot never made; else the oldest slot (made again in the new size).
// A made slot is reused as it is; only the last choice reallocates
static inline int fgui_pick_slot(const fgui_slot_meta *s, int n, uint32_t fmt, uint32_t w, uint32_t h, uint64_t src, uint64_t after) {
    int same_free = -1, same_old = -1, none = -1, old = -1;
    for (int i = 0; i < n; i++) {
        if (s[i].valid && s[i].src == src && s[i].after == after) return i;
        int same = s[i].made && s[i].fmt == fmt && s[i].w == w && s[i].h == h;
        if (same && !s[i].valid && same_free < 0) same_free = i;
        if (same && (same_old < 0 || s[i].after < s[same_old].after)) same_old = i;
        if (!s[i].made && none < 0) none = i;
        if (old < 0 || (!s[i].valid && s[old].valid) || (s[i].valid == s[old].valid && s[i].after < s[old].after)) old = i;
    }
    return same_free >= 0 ? same_free : same_old >= 0 ? same_old : none >= 0 ? none : old;
}
