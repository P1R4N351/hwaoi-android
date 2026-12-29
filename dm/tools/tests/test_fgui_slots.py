"""The pre-HUD snapshot ring's slot choice (dm/gfx/vk_android/vka_fgui_slots.h), compiled and run on the host."""
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]
HARNESS = r'''#include <assert.h>
#include <stdio.h>
#include "vka_fgui_slots.h"
enum { N = 4, W = 1920, H = 1080, SW = 1600, SH = 900, F = 37 };

/* One frame of the Thor trace's pattern: the scene target (1600x900) and then the window image (1920x1080) each composed, so each asks for a snapshot. */
static int frame(fgui_slot_meta *s, uint64_t after, uint32_t shown_w, uint32_t shown_h, int *remade) {
    const uint32_t sz[2][2] = {{SW, SH}, {W, H}};
    const uint64_t src[2] = {0x16000u, 0x19200u};
    int used = 0;
    for (int k = 0; k < 2; k++) {
        if (!fgui_size_wanted(shown_w, shown_h, sz[k][0], sz[k][1])) continue;
        int i = fgui_pick_slot(s, N, F, sz[k][0], sz[k][1], src[k], after);
        if (s[i].made && (s[i].w != sz[k][0] || s[i].h != sz[k][1])) (*remade)++;
        s[i] = (fgui_slot_meta){1, 1, F, sz[k][0], sz[k][1], src[k], after};
        used++;
    }
    for (int i = 0; i < N; i++) if (s[i].valid && s[i].after + 2 <= after) s[i].valid = 0;   /* the present took the frames two behind */
    return used;
}

int main(void) {
    /* size filter: nothing known yet takes every size; once known, only that one */
    assert(fgui_size_wanted(0, 0, SW, SH) && fgui_size_wanted(0, 0, W, H));
    assert(fgui_size_wanted(W, H, W, H) && !fgui_size_wanted(W, H, SW, SH) && !fgui_size_wanted(W, H, W, SH));

    /* the old round robin's failure: two sizes in four slots, the window size not yet known, must settle without remaking slots */
    fgui_slot_meta s[N] = {{0}};
    int remade = 0;
    for (uint64_t a = 1; a <= 200; a++) frame(s, a, 0, 0, &remade);
    assert(remade == 0);

    /* once the window size is known only window-sized snapshots are made, and the slots of the other size are not remade either */
    int used = 0;
    for (uint64_t a = 201; a <= 400; a++) used += frame(s, a, W, H, &remade);
    assert(remade == 0 && used == 200);

    /* the same frame's second composition of the same image replaces its first snapshot */
    fgui_slot_meta t[N] = {{1, 1, F, W, H, 0x19200u, 7}, {1, 0, F, W, H, 0, 3}, {0}, {0}};
    assert(fgui_pick_slot(t, N, F, W, H, 0x19200u, 7) == 0);
    /* a free slot of the size wins over a never-made one; a never-made one over remaking another size */
    assert(fgui_pick_slot(t, N, F, W, H, 0x19200u, 8) == 1);
    fgui_slot_meta u[N] = {{1, 1, F, SW, SH, 1, 5}, {0}, {1, 1, F, SW, SH, 1, 4}, {1, 1, F, SW, SH, 1, 6}};
    assert(fgui_pick_slot(u, N, F, W, H, 2, 9) == 1);
    /* all slots of another size: the oldest is made again */
    u[1] = (fgui_slot_meta){1, 1, F, SW, SH, 1, 7};
    assert(fgui_pick_slot(u, N, F, W, H, 2, 9) == 2);
    /* a format change is a different slot kind */
    fgui_slot_meta v[N] = {{1, 0, 44, W, H, 0, 1}, {1, 0, F, W, H, 0, 2}, {1, 1, F, W, H, 3, 3}, {1, 1, F, W, H, 3, 4}};
    assert(fgui_pick_slot(v, N, F, W, H, 3, 5) == 1);
    puts("fgui_slots: PASS");
    return 0;
}
'''


@unittest.skipUnless(shutil.which('cc'), 'no C compiler')
class FguiSlots(unittest.TestCase):
    def test_slot_choice(self):
        with tempfile.TemporaryDirectory(prefix='fgui_') as tmp:
            src = Path(tmp) / 't.c'
            exe = Path(tmp) / 't'
            src.write_text(HARNESS, encoding='utf-8')
            c = subprocess.run(['cc', '-std=c11', '-Wall', '-Wextra', '-Werror', '-O2', '-I' + str(REPO / 'dm/gfx/vk_android'), str(src), '-o', str(exe)],
                               capture_output=True, text=True, encoding='utf-8')
            self.assertEqual(c.returncode, 0, c.stderr)
            r = subprocess.run([str(exe)], capture_output=True, text=True, encoding='utf-8')
            self.assertEqual(r.returncode, 0, r.stderr + r.stdout)
            self.assertIn('fgui_slots: PASS', r.stdout)

    def test_present_reports_the_picture_not_the_image(self):
        # perf103 reported the window image (3840x2160) and skipped every 1920x1080 composition: no snapshot was ever made
        src = (REPO / 'dm/gfx/vk_android/vka_framegen.c').read_text(encoding='utf-8')
        calls = [l for l in src.splitlines() if 'vka_fgui_shown(' in l]
        self.assertEqual(len(calls), 1, calls)
        self.assertIn('r[0] + r[2]', calls[0])
        self.assertIn('r[1] + r[3]', calls[0])
        self.assertNotIn('im->w', calls[0])


if __name__ == '__main__':
    unittest.main()
