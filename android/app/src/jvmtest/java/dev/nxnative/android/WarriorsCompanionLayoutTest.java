// SPDX-License-Identifier: MIT
package dev.nxnative.android;

/**
 * Host JVM checks for {@link WarriorsCompanionLayout}: element rects in every state combination stay inside the
 * frame and apart, and the motion maths (spring, size hold, presence grace, scene sequencing) behaves as stated.
 * Shared verbatim by the Age of Calamity and Age of Imprisonment ports (only the package line differs).
 */
public final class WarriorsCompanionLayoutTest {
    private static final float E = 1e-3f;
    private static int checks;

    private static void check(boolean cond, String msg) {
        checks++;
        if (!cond) throw new AssertionError(msg);
    }

    private static boolean inFrame(float[] r) {
        return r[0] >= WarriorsCompanionLayout.FRAME_L - E && r[1] >= WarriorsCompanionLayout.FRAME_T - E
                && r[2] <= WarriorsCompanionLayout.FRAME_R + E && r[3] <= WarriorsCompanionLayout.FRAME_B + E;
    }

    /** Horizontal or vertical separation of two rects, at least gap. */
    private static boolean apart(float[] a, float[] b, float gap) {
        return a[2] + gap <= b[0] + E || b[2] + gap <= a[0] + E || a[3] + gap <= b[1] + E || b[3] + gap <= a[1] + E;
    }

    private static final int[][] OBJ_SIZES = {{1152, 224}, {160, 224}, {400, 224}, {1152, 40}, {4000, 224}, {64, 16}};

    /** Left-HUD source parts as the native atlas reports them: rows of {family, x0, y0, x1, y1} in screen pixels. */
    private static int[] parts(int[]... rects) {
        int[] p = new int[2 + 6 * rects.length];
        p[1] = rects.length;
        int ay = 0;
        for (int k = 0; k < rects.length; k++) {
            int[] r = rects[k];
            int o = 2 + 6 * k, h = r[4] - r[2];
            p[o] = r[0]; p[o + 1] = r[1]; p[o + 2] = r[2]; p[o + 3] = r[3] - r[1]; p[o + 4] = h; p[o + 5] = ay;
            ay += h + 8;
        }
        return p;
    }

    /** The live AoI battle HUD as measured: status block (hearts, gauge, batteries, items), ally pill, combo list. */
    private static int[] hudParts(boolean list, int heartsRight) {
        int[] status = {WarriorsCompanionLayout.FAM_STATUS, 43, 25, Math.max(heartsRight, 227), 226};
        int[] allies = {WarriorsCompanionLayout.FAM_ALLIES, 80, 256, 316, 320};
        int[] combo = {WarriorsCompanionLayout.FAM_COMBO, 56, 621, 458, 847};
        return list ? parts(status, allies, combo) : parts(status, allies);
    }

    private static void testHudPartsParse() {
        WarriorsCompanionLayout.HudParts s = new WarriorsCompanionLayout.HudParts();
        s.set(hudParts(true, 274));
        check(s.count() == 3, "three source families (status, allies, combo): " + s.count());
        check(s.fam[0] == WarriorsCompanionLayout.FAM_STATUS && s.x0[0] == 43 && s.y0[0] == 25 && s.x1[0] == 274 && s.y1[0] == 226, "status bounds");
        check(s.fam[1] == WarriorsCompanionLayout.FAM_ALLIES && s.y0[1] == 256 && s.y1[1] == 320, "ally bounds");
        check(s.fam[2] == WarriorsCompanionLayout.FAM_COMBO && s.atlasY[2] == (226 - 25) + 8 + (320 - 256) + 8, "combo atlas band");
        s.set(hudParts(false, 274));
        check(s.count() == 2, "an absent family takes no part");
        s.set(null);
        check(s.count() == 0, "no parts without a table");
        s.set(parts(new int[] {9, 0, 0, 10, 10}, new int[] {WarriorsCompanionLayout.FAM_KO, 0, 0, 0, 10}));
        check(s.count() == 0, "an unknown family and an empty rect are skipped");
    }

    private static int fitStrip(WarriorsCompanionLayout.ClusterHold h, boolean list, int[] idx, float[] sc, float[] out) {
        WarriorsCompanionLayout.HudParts s = new WarriorsCompanionLayout.HudParts();
        s.set(hudParts(list, 274));
        h.reset();
        h.ingest(s, 0L);
        int n = h.order(idx);
        WarriorsCompanionLayout.fitClusters(h, idx, n, sc, out);
        return n;
    }

    private static void checkClusterFit(WarriorsCompanionLayout.ClusterHold h, int[] idx, int n, float[] sc, float[] out) {
        float[] map = new float[4], r = new float[4];
        WarriorsCompanionLayout.mapRect(WarriorsCompanionLayout.hudColumnRight(), map);
        float cx = (map[0] + map[2]) * 0.5f, cy = (map[1] + map[3]) * 0.5f, rad = (map[2] - map[0]) * 0.5f;
        float prevBottom = -1f;
        for (int k = 0; k < n; k++) {
            int i = idx[k];
            r[0] = out[i * 4]; r[1] = out[i * 4 + 1]; r[2] = out[i * 4 + 2]; r[3] = out[i * 4 + 3];
            check(r[0] >= WarriorsCompanionLayout.HUD_LEFT - E && r[1] >= WarriorsCompanionLayout.HUD_TOP - E
                    && r[2] <= WarriorsCompanionLayout.FRAME_R + E && r[3] <= WarriorsCompanionLayout.FRAME_B + E, "cluster " + k + " inside the left column");
            if (k == 0) check(Math.abs(r[0] - WarriorsCompanionLayout.HUD_LEFT) < E && Math.abs(r[1] - WarriorsCompanionLayout.HUD_TOP) < E, "top cluster in the top-left corner");
            float qx = Math.max(r[0], Math.min(cx, r[2])), qy = Math.max(r[1], Math.min(cy, r[3]));
            float d = (float) Math.hypot(qx - cx, qy - cy);
            check(d >= rad + 8f, "cluster " + k + " clear of the minimap circle: " + (d - rad));
            float aspect = (r[2] - r[0]) / (r[3] - r[1]), src = h.width(i) / h.height(i);
            check(Math.abs(aspect - src) < 1e-3f * Math.max(1f, src), "cluster " + k + " keeps its aspect");
            if (prevBottom >= 0f) check(r[1] - prevBottom >= WarriorsCompanionLayout.GAP - E, "clusters stacked with GAP");
            if (k > 0) check(sc[k] <= sc[0] + E, "no cluster scaled above the top (hearts/batteries) cluster");
            prevBottom = r[3];
        }
    }

    private static void testClusterFit() {
        WarriorsCompanionLayout.ClusterHold h = new WarriorsCompanionLayout.ClusterHold();
        int[] idx = new int[WarriorsCompanionLayout.MAX_CLUSTERS];
        float[] sc = new float[WarriorsCompanionLayout.MAX_CLUSTERS], out = new float[4 * WarriorsCompanionLayout.MAX_CLUSTERS];
        int n = fitStrip(h, false, idx, sc, out);
        check(n == 2, "two clusters without the list");
        checkClusterFit(h, idx, n, sc, out);
        float noList = sc[0];
        check(noList >= 1.5f, "hearts/batteries scaled up (was 0.79x as one strip): " + noList);
        System.out.println("hud clusters, no list: scale " + sc[0] + " / " + sc[1] + ", status block "
                + out[idx[0] * 4] + "," + out[idx[0] * 4 + 1] + "," + out[idx[0] * 4 + 2] + "," + out[idx[0] * 4 + 3]);
        n = fitStrip(h, true, idx, sc, out);
        check(n == 3, "three clusters with the list");
        checkClusterFit(h, idx, n, sc, out);
        check(out[idx[2] * 4 + 3] <= WarriorsCompanionLayout.FRAME_B + E, "a full stack still fits the column");
        check(sc[0] >= 1.2f && sc[0] <= noList + E, "the list costs the top cluster some scale, not all: " + sc[0]);
        System.out.println("hud clusters, with list: scale " + sc[0] + " / " + sc[1] + " / " + sc[2]);
        WarriorsCompanionLayout.HudParts s = new WarriorsCompanionLayout.HudParts();
        s.set(parts(new int[] {WarriorsCompanionLayout.FAM_STATUS, 20, 20, 470, 120},    // wide top block: the circle limits it near 1x
                new int[] {WarriorsCompanionLayout.FAM_ALLIES, 20, 200, 60, 240}));     // small icon below: width alone would allow 3x
        h.reset();
        h.ingest(s, 0L);
        n = h.order(idx);
        WarriorsCompanionLayout.fitClusters(h, idx, n, sc, out);
        check(n == 2 && sc[0] < 1.5f, "wide top block is circle-limited: " + sc[0]);
        checkClusterFit(h, idx, n, sc, out);
    }

    private static void testPinnedBottomCluster() {
        WarriorsCompanionLayout.HudParts s = new WarriorsCompanionLayout.HudParts();
        WarriorsCompanionLayout.ClusterHold h = new WarriorsCompanionLayout.ClusterHold();
        int[] idx = new int[WarriorsCompanionLayout.MAX_CLUSTERS];
        float[] sc = new float[WarriorsCompanionLayout.MAX_CLUSTERS];
        float[] before = new float[4 * WarriorsCompanionLayout.MAX_CLUSTERS], after = new float[4 * WarriorsCompanionLayout.MAX_CLUSTERS];
        int[] status = {WarriorsCompanionLayout.FAM_STATUS, 43, 25, 274, 226}, allies = {WarriorsCompanionLayout.FAM_ALLIES, 80, 256, 316, 320};
        int[] combo = {WarriorsCompanionLayout.FAM_COMBO, 56, 621, 458, 847}, ko = {WarriorsCompanionLayout.FAM_KO, 52, 1001, 256, 1053};
        s.set(parts(status, allies, combo)); h.ingest(s, 0L);
        int n0 = h.order(idx), top = idx[0];
        WarriorsCompanionLayout.fitClusters(h, idx, n0, sc, before);
        check(!h.anchoredBottom(idx[n0 - 1]), "the combo list is not pinned");
        s.set(parts(status, allies, combo, ko)); h.ingest(s, 250L);
        int n1 = h.order(idx), k = idx[n1 - 1];
        check(n1 == n0 + 1 && k == WarriorsCompanionLayout.FAM_KO && h.anchoredBottom(k), "the KO family is the pinned cluster");
        float bottom = WarriorsCompanionLayout.fitClusters(h, idx, n1, sc, after);
        check(Math.abs(after[k * 4] - WarriorsCompanionLayout.HUD_LEFT) < E && Math.abs(after[k * 4 + 3] - WarriorsCompanionLayout.HUD_BOTTOM) < E
                && Math.abs(bottom - WarriorsCompanionLayout.HUD_BOTTOM) < E, "pinned to the bottom-left corner");
        boolean same = true;
        for (int q = 0; q < 4; q++) same &= Math.abs(before[top * 4 + q] - after[top * 4 + q]) < E;
        check(same, "the pinned cluster does not move or shrink the top cluster");
        for (int q = 0; q < n1 - 1; q++) check(after[idx[q] * 4 + 3] <= after[k * 4 + 1] - WarriorsCompanionLayout.GAP + E, "stack stays above the pinned cluster");
        // By source, not by position: a combo list drawn where the KO counter sits is not pinned.
        WarriorsCompanionLayout.ClusterHold h2 = new WarriorsCompanionLayout.ClusterHold();
        s.set(parts(status, new int[] {WarriorsCompanionLayout.FAM_COMBO, 52, 1001, 256, 1053})); h2.ingest(s, 0L);
        int n2 = h2.order(idx);
        check(n2 == 2 && !h2.anchoredBottom(idx[1]), "a non-KO family at the strip's bottom is not pinned");
    }

    private static void testPinnedButtonGuide() {
        WarriorsCompanionLayout.HudParts s = new WarriorsCompanionLayout.HudParts();
        WarriorsCompanionLayout.ClusterHold h = new WarriorsCompanionLayout.ClusterHold();
        int[] idx = new int[WarriorsCompanionLayout.MAX_CLUSTERS];
        float[] sc = new float[WarriorsCompanionLayout.MAX_CLUSTERS], out = new float[4 * WarriorsCompanionLayout.MAX_CLUSTERS];
        int[] status = {WarriorsCompanionLayout.FAM_STATUS, 43, 25, 274, 226};
        int[] buttons = {WarriorsCompanionLayout.FAM_BUTTONS, 40, 560, 300, 610};   // drawn mid-column in the game
        int[] ko = {WarriorsCompanionLayout.FAM_KO, 52, 1001, 256, 1053};
        s.set(parts(status, buttons)); h.ingest(s, 0L);
        int n = h.order(idx);
        int b = WarriorsCompanionLayout.FAM_BUTTONS;
        check(h.anchoredBottom(b), "the button guide family is pinned");
        WarriorsCompanionLayout.fitClusters(h, idx, n, sc, out);
        check(Math.abs(out[b * 4 + 3] - WarriorsCompanionLayout.HUD_BOTTOM) < E, "button guide on the bottom edge: " + out[b * 4 + 3]);
        check(Math.abs(out[b * 4 + 2] - (WarriorsCompanionLayout.LOGIC_W - WarriorsCompanionLayout.HUD_LEFT)) < E, "button guide in the bottom-right corner: " + out[b * 4 + 2]);
        check(idx[n - 1] == b, "pinned families are ordered after the stack");
        s.set(parts(status, buttons, ko)); h.ingest(s, 250L);
        n = h.order(idx);
        WarriorsCompanionLayout.fitClusters(h, idx, n, sc, out);
        int k = WarriorsCompanionLayout.FAM_KO;
        check(Math.abs(out[b * 4 + 3] - WarriorsCompanionLayout.HUD_BOTTOM) < E && out[b * 4] >= out[k * 4 + 2] + WarriorsCompanionLayout.GAP - E,
                "button guide on the bottom edge, right of the KO counter");
        check(Math.abs(out[b * 4 + 2] - (WarriorsCompanionLayout.LOGIC_W - WarriorsCompanionLayout.HUD_LEFT)) < E, "button guide stays in the corner with the KO counter shown");
        check(Math.abs(out[k * 4] - WarriorsCompanionLayout.HUD_LEFT) < E && Math.abs(out[k * 4 + 3] - WarriorsCompanionLayout.HUD_BOTTOM) < E,
                "KO counter still bottom-left");
        check(out[WarriorsCompanionLayout.FAM_STATUS * 4 + 3] <= out[k * 4 + 1] - WarriorsCompanionLayout.GAP + E, "stack stays above both");
        // A guide wide enough that centring would cover the KO counter moves right of it; wider still, it shrinks.
        for (int wide : new int[] {500, 900}) {
            int[] wb = {WarriorsCompanionLayout.FAM_BUTTONS, 40, 560, 40 + wide, 610};
            WarriorsCompanionLayout.ClusterHold hw = new WarriorsCompanionLayout.ClusterHold();
            s.set(parts(status, wb, ko)); hw.ingest(s, 0L);
            n = hw.order(idx);
            WarriorsCompanionLayout.fitClusters(hw, idx, n, sc, out);
            check(out[b * 4] >= out[k * 4 + 2] + WarriorsCompanionLayout.GAP - E, wide + "px guide clears the KO counter: " + out[b * 4]);
            check(out[b * 4 + 2] <= WarriorsCompanionLayout.LOGIC_W - WarriorsCompanionLayout.HUD_LEFT + E, wide + "px guide inside the screen");
            check(Math.abs(out[b * 4 + 3] - WarriorsCompanionLayout.HUD_BOTTOM) < E, wide + "px guide on the bottom edge");
        }
    }

    private static void testKeysCorner() {
        float[] out = new float[4];
        float r = WarriorsCompanionLayout.LOGIC_W - WarriorsCompanionLayout.HUD_LEFT;
        // Sky key guide as measured in flight (723x62).
        check(WarriorsCompanionLayout.cornerSlot(723f, 62f, 1.2f, WarriorsCompanionLayout.HUD_LEFT, out), "key guide placed");
        check(Math.abs(out[2] - r) < E && Math.abs(out[3] - WarriorsCompanionLayout.HUD_BOTTOM) < E, "key guide in the bottom-right corner");
        check(Math.abs((out[2] - out[0]) / 723f - 1.2f) < E, "key guide at full size");
        check(WarriorsCompanionLayout.cornerSlot(723f, 62f, 1.2f, 600f, out) && out[0] >= 600f - E && Math.abs(out[2] - r) < E,
                "beside a wide KO counter it shrinks, still in the corner: " + out[0]);
        check(!WarriorsCompanionLayout.cornerSlot(0f, 62f, 1.2f, WarriorsCompanionLayout.HUD_LEFT, out), "an empty band is not placed");
    }

    private static void testTalkSlot() {
        float[] out = new float[4];
        float top = WarriorsCompanionLayout.HEADER_B + 8f;
        // Dialogue pill as measured in flight (923x183); KO counter bottom-left, button guide bottom-centre.
        float[] pinned = {16f, 960f, 436f, 1056f, 456f, 976f, 900f, 1056f};
        check(WarriorsCompanionLayout.talkSlot(923f, 183f, 1.2f, top, pinned, 2, out), "dialogue placed");
        check(Math.abs((out[2] - out[0]) / 923f - 1.2f) < E, "dialogue at full size beside the KO counter: " + (out[2] - out[0]) / 923f);
        check(Math.abs((out[0] + out[2]) * 0.5f - WarriorsCompanionLayout.CENTER_X) < E, "dialogue centred");
        check(Math.abs(out[3] - (960f - WarriorsCompanionLayout.BAND_PAD)) < E, "dialogue rests just above the bottom-edge clusters: " + out[3]);
        float[] balloons = new float[4];
        check(WarriorsCompanionLayout.talkSlot(1544f, 163f, 1.2f, top, out, 1, balloons)
                && balloons[3] <= out[1] - WarriorsCompanionLayout.BAND_PAD && balloons[1] >= top,
                "flight balloons above portrait strip");
        float[] noKo = {456f, 976f, 900f, 1056f};
        float before = out[3];
        check(WarriorsCompanionLayout.talkSlot(923f, 183f, 1.2f, top, noKo, 1, out)
                && Math.abs(out[3] - (976f - WarriorsCompanionLayout.BAND_PAD)) < E && out[3] > before, "rests on the button guide alone");
        check(WarriorsCompanionLayout.talkSlot(923f, 183f, 1.2f, top, pinned, 0, out)
                && Math.abs(out[3] - WarriorsCompanionLayout.HUD_BOTTOM) < E, "bottom edge when nothing is pinned");
        float[] aside = {16f, 900f, 60f, 1056f};   // a pinned cluster not under the pill does not lift it
        check(WarriorsCompanionLayout.talkSlot(923f, 183f, 1.2f, top, aside, 1, out)
                && Math.abs(out[3] - WarriorsCompanionLayout.HUD_BOTTOM) < E, "a cluster beside the pill does not lift it");
        check(WarriorsCompanionLayout.talkSlot(4000f, 183f, 1.2f, top, pinned, 0, out)
                && out[2] - out[0] <= WarriorsCompanionLayout.FRAME_W + E, "a very wide pill is held to the frame width");
        check(!WarriorsCompanionLayout.talkSlot(0f, 183f, 1.2f, top, pinned, 0, out), "an empty pill is not placed");
    }

    private static boolean overlaps(float[] r, float[] obs, int i) {
        return r[0] < obs[i * 4 + 2] && r[2] > obs[i * 4] && r[1] < obs[i * 4 + 3] && r[3] > obs[i * 4 + 1];
    }

    private static void testFlightBands() {
        float[] out = new float[4];
        float top = WarriorsCompanionLayout.HEADER_B + 8f, bottom = WarriorsCompanionLayout.HUD_BOTTOM;
        // Dialogue pill as measured in flight (923x183) beside the pinned KO counter.
        float[] obs = {16f, 960f, 436f, 1056f};
        check(WarriorsCompanionLayout.placeBand(923f, 183f, 1.2f, top, bottom, true, WarriorsCompanionLayout.BAND_ALIGN_CENTER, obs, 1, out),
                "dialogue placed");
        check(Math.abs(out[3] - bottom) < E, "dialogue sits on the bottom edge: " + out[3]);
        check(!overlaps(out, obs, 0) && out[0] >= 436f + WarriorsCompanionLayout.BAND_PAD - E, "dialogue clears the KO counter");
        check(out[2] <= WarriorsCompanionLayout.FRAME_R + E && (out[2] - out[0]) / 923f >= WarriorsCompanionLayout.BAND_MIN_SCALE - E, "dialogue inside the frame and legible");
        // Weapons strip (1460x128) under a left column reaching y=400 and the gear icons at the top right.
        float[] two = {16f, 24f, 500f, 400f, 990f, 112f, 1184f, 236f};
        check(WarriorsCompanionLayout.placeBand(1460f, 128f, 1.0f, top, bottom, false, WarriorsCompanionLayout.BAND_ALIGN_CENTER, two, 2, out),
                "weapons placed");
        check(out[1] >= 400f + WarriorsCompanionLayout.BAND_PAD - E && !overlaps(out, two, 0) && !overlaps(out, two, 1), "weapons below the column");
        check(out[0] >= WarriorsCompanionLayout.FRAME_L - E && out[2] <= WarriorsCompanionLayout.FRAME_R + E, "weapons inside the frame");
        check(Math.abs((out[0] + out[2]) * 0.5f - WarriorsCompanionLayout.CENTER_X) < 1f, "weapons centred");
        // As measured on Thor (perf93): hearts/items column to x=110, gear icons top right. The weapons strip must not
        // squeeze into the gap beside the column; it takes the first row that holds it at WEAPONS_MIN_SCALE or more.
        float[] live = {16f, 24f, 110f, 180f, 930f, 112f, 1184f, 236f};
        check(WarriorsCompanionLayout.placeBandOrOverlap(1460f, 128f, 1.0f, WarriorsCompanionLayout.WEAPONS_MIN_SCALE, top, bottom, false,
                WarriorsCompanionLayout.BAND_ALIGN_CENTER, live, 2, out), "weapons placed (live layout)");
        check((out[2] - out[0]) / 1460f >= WarriorsCompanionLayout.WEAPONS_MIN_SCALE - E, "weapons at least WEAPONS_MIN_SCALE: " + (out[2] - out[0]) / 1460f);
        check(!overlaps(out, live, 0) && !overlaps(out, live, 1) && out[1] >= 236f + WarriorsCompanionLayout.BAND_PAD - E, "weapons below the gear row");
        check(WarriorsCompanionLayout.placeBand(1460f, 128f, 1.0f, top, bottom, false, WarriorsCompanionLayout.BAND_ALIGN_CENTER, live, 2, out)
                && out[1] < 236f, "without the preference the strip would take the small gap at the top");
        // Nothing fits: the whole frame is taken.
        float[] full = {0f, 0f, WarriorsCompanionLayout.LOGIC_W, WarriorsCompanionLayout.LOGIC_H};
        check(!WarriorsCompanionLayout.placeBand(300f, 60f, 1.2f, top, bottom, true, WarriorsCompanionLayout.BAND_ALIGN_CENTER, full, 1, out),
                "placeBand reports no free span");
        check(WarriorsCompanionLayout.placeBandOrOverlap(923f, 183f, 1.2f, top, bottom, true, WarriorsCompanionLayout.BAND_ALIGN_CENTER, full, 1, out),
                "an element already moved to this screen is still drawn when nothing is free");
        check(Math.abs(out[3] - bottom) < E && out[0] >= WarriorsCompanionLayout.FRAME_L - E && out[2] <= WarriorsCompanionLayout.FRAME_R + E
                && out[2] - out[0] > 0f, "overlap fallback stays on the bottom edge inside the frame");
        check(WarriorsCompanionLayout.placeBandOrOverlap(1460f, 128f, 1.0f, top, bottom, false, WarriorsCompanionLayout.BAND_ALIGN_CENTER, full, 1, out)
                && out[2] - out[0] <= WarriorsCompanionLayout.FRAME_W + E, "a wide band is scaled to the frame width");
        // Key guide right-aligned under the weapons.
        float[] w = {56f, 412f, 1184f, 511f};
        check(WarriorsCompanionLayout.placeBand(723f, 62f, 1.2f, 523f, bottom, false, WarriorsCompanionLayout.BAND_ALIGN_RIGHT, w, 1, out),
                "key guide placed");
        check(Math.abs(out[2] - WarriorsCompanionLayout.FRAME_R) < E && out[1] >= 523f - E, "key guide right-aligned below the weapons");
    }

    private static void testClusterSizeLimits() {
        WarriorsCompanionLayout.HudParts s = new WarriorsCompanionLayout.HudParts();
        WarriorsCompanionLayout.ClusterHold h = new WarriorsCompanionLayout.ClusterHold();
        int[] idx = new int[WarriorsCompanionLayout.MAX_CLUSTERS];
        float[] sc = new float[WarriorsCompanionLayout.MAX_CLUSTERS], out = new float[4 * WarriorsCompanionLayout.MAX_CLUSTERS];
        s.set(parts(new int[] {WarriorsCompanionLayout.FAM_ALLIES, 80, 40, 140, 80},        // a narrow pill-like part
                new int[] {WarriorsCompanionLayout.FAM_BUTTONS, 40, 200, 190, 330}));      // a button-guide-like part
        h.ingest(s, 0L);
        int n = h.order(idx);
        WarriorsCompanionLayout.fitClusters(h, idx, n, sc, out);
        check(n == 2, "two clusters");
        for (int k = 0; k < n; k++) {
            int i = idx[k];
            float drawn = (out[i * 4 + 2] - out[i * 4]) / h.width(i);
            check(drawn <= WarriorsCompanionLayout.HUD_MAX_UPSCALE + 1e-3f, "cluster " + k + " not above the maximum scale");
            check(drawn >= WarriorsCompanionLayout.HUD_MIN_SCALE - 1e-3f, "cluster " + k + " not below the minimum scale");
        }
    }

    private static void testClusterHold() {
        WarriorsCompanionLayout.HudParts s = new WarriorsCompanionLayout.HudParts();
        WarriorsCompanionLayout.ClusterHold h = new WarriorsCompanionLayout.ClusterHold();
        int[] idx = new int[WarriorsCompanionLayout.MAX_CLUSTERS];
        float right0 = -1f;
        boolean steady = true, listKept = true;
        for (long t = 0L; t < 4000L; t += 250L) {
            boolean odd = (t / 250L) % 2L == 1L;
            s.set(hudParts(!(t >= 1000L && t < 1500L), odd ? 200 : 274));   // hearts animate; list blinks
            h.ingest(s, t);
            int n = h.order(idx);
            if (right0 < 0f) right0 = h.right(idx[0]);
            steady &= Math.abs(h.right(idx[0]) - right0) < E;
            listKept &= n == 3;
        }
        check(steady, "an animating sprite does not move its cluster");
        check(listKept, "a list absent for under SIZE_HOLD_MS keeps its place");
        for (long t = 4000L; t < 6000L; t += 250L) { s.set(hudParts(false, 274)); h.ingest(s, t); }
        check(h.order(idx) == 2, "a list gone for longer is dropped and takes no space");
    }

    private static void testFamiliesKeepSlots() {
        WarriorsCompanionLayout.HudParts s = new WarriorsCompanionLayout.HudParts();
        WarriorsCompanionLayout.ClusterHold h = new WarriorsCompanionLayout.ClusterHold();
        int[] idx = new int[WarriorsCompanionLayout.MAX_CLUSTERS];
        int[] status = {WarriorsCompanionLayout.FAM_STATUS, 40, 400, 240, 470}, combo = {WarriorsCompanionLayout.FAM_COMBO, 40, 460, 200, 630};
        s.set(parts(status, combo)); h.ingest(s, 0L);
        check(h.order(idx) == 2 && idx[0] == WarriorsCompanionLayout.FAM_STATUS && idx[1] == WarriorsCompanionLayout.FAM_COMBO,
                "families that overlap on screen stay two parts, each in its own slot");
        s.set(parts(combo)); h.ingest(s, 250L);
        check(h.live(WarriorsCompanionLayout.FAM_COMBO) && h.top(WarriorsCompanionLayout.FAM_COMBO) == 460f, "a family keeps its slot and rect when another drops out");
    }

    private static void testStaticLayoutAllStates() {
        float[] map = new float[4], obj = new float[4], hud = new float[4];
        for (int hasHud = 0; hasHud <= 1; hasHud++) {
            WarriorsCompanionLayout.mapRect(hasHud == 1 ? WarriorsCompanionLayout.hudColumnRight() : 0f, map);
            check(inFrame(map), "minimap inside frame, hud=" + hasHud);
            check(Math.abs((map[2] - map[0]) - (map[3] - map[1])) < E, "minimap bounds are square");
            check(map[1] >= WarriorsCompanionLayout.HEADER_B, "minimap below header");
            hud[0] = WarriorsCompanionLayout.HUD_LEFT; hud[1] = WarriorsCompanionLayout.HUD_TOP;
            hud[2] = WarriorsCompanionLayout.hudColumnRight(); hud[3] = WarriorsCompanionLayout.FRAME_B;
            if (hasHud == 1) {
                check(map[0] - hud[2] >= WarriorsCompanionLayout.GAP - E, "minimap clear of the hud column");
                check(Math.abs((map[0] - hud[2]) - (WarriorsCompanionLayout.FRAME_R - map[2])) < E,
                        "minimap centred in the space the hud column leaves");
            }
            checkObjectives(obj, map, hasHud == 1 ? hud : null);
        }
        WarriorsCompanionLayout.mapRect(0f, map);
        check(Math.abs((map[0] + map[2]) * 0.5f - 620f) < E, "minimap centred without hud");
        check(!WarriorsCompanionLayout.objectiveSlot(10, 0, obj), "empty sources give no rect");
    }

    private static void checkObjectives(float[] obj, float[] map, float[] hud) {
        for (int[] os : OBJ_SIZES) {
            check(WarriorsCompanionLayout.objectiveSlot(os[0], os[1], obj), "objective slot " + os[0] + "x" + os[1]);
            float sw = obj[2] - obj[0], sh = obj[3] - obj[1];
            check(sw <= WarriorsCompanionLayout.OBJ_FIT_W + E && sh <= WarriorsCompanionLayout.OBJ_FIT_H + E, "objective within its fit box");
            check(Math.abs(sw - WarriorsCompanionLayout.OBJ_FIT_W) < E || Math.abs(sh - WarriorsCompanionLayout.OBJ_FIT_H) < E,
                    "objective as large as the fit box allows");
            check(Math.abs(sw / sh - (float) os[0] / os[1]) < 0.01f, "objective keeps its aspect");
            check(Math.abs(obj[2] - WarriorsCompanionLayout.LOGIC_W) < E, "objective comes out of the right edge");
            check(obj[1] >= WarriorsCompanionLayout.HEADER_B,
                    "objective clears the system tabs");
            check(obj[3] <= WarriorsCompanionLayout.MAP_TOP - WarriorsCompanionLayout.GAP * 0.5f + E,
                    "objective leaves a gap above the minimap");
            check(obj[0] >= 0f && obj[2] <= WarriorsCompanionLayout.LOGIC_W, "objective on screen");
        }
        check(map[1] >= WarriorsCompanionLayout.FRAME_T + WarriorsCompanionLayout.OBJ_BAND_H, "minimap below the objective band");
    }

    private static void testStatusAndHitTests() {
        float lastRule = WarriorsCompanionLayout.rowTop(WarriorsCompanionLayout.ROW_COUNT - 1) + WarriorsCompanionLayout.ROW_RULE;
        check(WarriorsCompanionLayout.rowTop(0) >= WarriorsCompanionLayout.FRAME_T && lastRule <= WarriorsCompanionLayout.FRAME_B,
                "setting rows inside frame");
        check(WarriorsCompanionLayout.ROW_X0 >= WarriorsCompanionLayout.ST_X + WarriorsCompanionLayout.ST_GRAPH_W + WarriorsCompanionLayout.GAP,
                "telemetry column clear of setting rows");
        check(WarriorsCompanionLayout.ROW_X1 <= WarriorsCompanionLayout.FRAME_R && WarriorsCompanionLayout.ST_X >= WarriorsCompanionLayout.FRAME_L,
                "status columns inside frame");
        float devEnd = WarriorsCompanionLayout.ST_DEV_Y + 30f + WarriorsCompanionLayout.ST_DEV_LINES * WarriorsCompanionLayout.ST_LINE;
        check(WarriorsCompanionLayout.ST_GRAPH_Y + WarriorsCompanionLayout.ST_GRAPH_H < WarriorsCompanionLayout.ST_DEV_Y - 18f
                && devEnd < WarriorsCompanionLayout.ST_FOOTER_Y - 17f && WarriorsCompanionLayout.ST_FOOTER_Y <= WarriorsCompanionLayout.FRAME_B,
                "telemetry blocks stack without collision");
        for (int r = 0; r < WarriorsCompanionLayout.ROW_COUNT; r++) {
            float y = WarriorsCompanionLayout.rowTop(r) + WarriorsCompanionLayout.ROW_MID;
            check(WarriorsCompanionLayout.statusRowAt(WarriorsCompanionLayout.ROW_LABEL_X, y) == r, "row " + r + " hit");
        }
        check(WarriorsCompanionLayout.statusRowAt(WarriorsCompanionLayout.ROW_LABEL_X, 100f) == -1, "above rows misses");
        check(WarriorsCompanionLayout.statusRowAt(WarriorsCompanionLayout.ROW_LABEL_X,
                WarriorsCompanionLayout.rowTop(WarriorsCompanionLayout.ROW_COUNT)) == -1, "below rows misses");
        check(WarriorsCompanionLayout.statusRowAt(400f, 200f) == -1, "telemetry column is not a row");
        check(WarriorsCompanionLayout.headerTabAt(WarriorsCompanionLayout.TAB0_CX, 50f) == 0 && WarriorsCompanionLayout.headerTabAt(WarriorsCompanionLayout.TAB1_CX, 50f) == 1,
                "header glyphs hit their tabs");
        check(WarriorsCompanionLayout.headerTabAt(620f, 50f) == -1 && WarriorsCompanionLayout.headerTabAt(74f, 50f) == -1
                && WarriorsCompanionLayout.headerTabAt(WarriorsCompanionLayout.TAB0_CX, 120f) == -1,
                "header misses");
    }

    private static void testSpringEase() {
        WarriorsCompanionLayout.Spring s = new WarriorsCompanionLayout.Spring(WarriorsCompanionLayout.POS_EPS);
        s.snap(0f, 1000L);
        s.retarget(100f, 1000L);
        check(Math.abs(s.value(1000L)) < E && Math.abs(s.value(900L)) < E, "starts where it was (and ignores a clock step back)");
        float prev = 0f;
        long settledAt = -1L;
        for (long t = 1000L; t <= 2000L; t++) {
            float v = s.value(t);
            check(v >= prev - E && v <= 100f + E, "monotone, no overshoot at " + t);
            prev = v;
            if (settledAt < 0L && s.settled(t)) settledAt = t - 1000L;
        }
        check(Math.abs(s.value(1150L) - 100f) > 5f, "still visibly moving at 150 ms");
        check(Math.abs(s.value(1300L) - 100f) < 1f, "within 1 unit of target by 300 ms");
        check(settledAt > 150L && settledAt <= 400L, "settles between 150 and 400 ms: " + settledAt);
        check(s.value(5000L) == 100f && s.velocity(5000L) == 0f, "rests exactly on target");
        System.out.println("spring: 0->100, value@100ms=" + s.value(1100L) + " @150ms=" + s.value(1150L)
                + " @300ms=" + s.value(1300L) + " settled@" + settledAt + "ms");
    }

    private static void testSpringRetargetAndRateIndependence() {
        WarriorsCompanionLayout.Spring a = new WarriorsCompanionLayout.Spring(WarriorsCompanionLayout.POS_EPS);
        a.snap(0f, 0L);
        a.retarget(200f, 0L);
        float x = a.value(120L), v = a.velocity(120L);
        a.retarget(-50f, 120L);
        check(Math.abs(a.value(120L) - x) < E, "retarget keeps position");
        check(Math.abs(a.velocity(120L) - v) < 1e-2f * Math.max(1f, Math.abs(v)), "retarget keeps velocity");
        check(Math.abs(a.value(800L) + 50f) < 0.5f, "retargeted flight lands on the new target");
        WarriorsCompanionLayout.Spring fast = new WarriorsCompanionLayout.Spring(WarriorsCompanionLayout.POS_EPS);
        WarriorsCompanionLayout.Spring slow = new WarriorsCompanionLayout.Spring(WarriorsCompanionLayout.POS_EPS);
        fast.snap(10f, 0L); slow.snap(10f, 0L);
        fast.retarget(90f, 0L); slow.retarget(90f, 0L);
        for (long t = 0L; t <= 528L; t += 16L) fast.retarget(90f, t);
        for (long t = 0L; t <= 528L; t += 33L) slow.retarget(90f, t);
        check(fast.value(264L) == slow.value(264L) && fast.value(528L) == slow.value(528L),
                "value depends on time, not on frame rate (16 ms vs 33 ms frames)");
        WarriorsCompanionLayout.Spring stuck = new WarriorsCompanionLayout.Spring(0f);
        stuck.snap(0f, 0L);
        stuck.retarget(1e6f, 0L);
        check(!stuck.settled(999L) && stuck.settled(WarriorsCompanionLayout.SPRING_MAX_MS), "hard stop bounds every animation");
    }

    private static void testHoldAndPresence() {
        WarriorsCompanionLayout.Hold h = new WarriorsCompanionLayout.Hold();
        float minW = Float.MAX_VALUE, maxW = 0f;
        for (long t = 0L; t < 5000L; t += 50L) {
            h.sample((t / 50L) % 2L == 0L ? 1000f : 600f, 224f, t);
            minW = Math.min(minW, h.w()); maxW = Math.max(maxW, h.w());
        }
        check(minW == 1000f && maxW == 1000f, "frame-to-frame size jitter is held at the largest size");
        long shrunkAt = -1L;
        for (long t = 5000L; t < 9000L; t += 50L) {
            h.sample(600f, 224f, t);
            check(h.w() >= 600f, "never below the live size");
            if (shrunkAt < 0L && h.w() == 600f) shrunkAt = t - 5000L;
        }
        check(shrunkAt > 0L && shrunkAt <= 2L * WarriorsCompanionLayout.SIZE_HOLD_MS + 50L, "a real shrink lands: " + shrunkAt);
        h.sample(900f, 224f, 9000L);
        check(h.w() == 900f, "growth is immediate");
        WarriorsCompanionLayout.Presence p = new WarriorsCompanionLayout.Presence();
        check(!p.update(false, 0L) && p.update(true, 10L), "presence starts absent, shows at once");
        check(p.update(false, 110L), "a 100 ms drop-out is not an absence");
        check(p.update(true, 120L) && p.update(false, 200L) && !p.update(false, 300L), "a 180 ms drop-out is");
    }

    /** Scene frame: ingest the left-HUD source parts like the view does with each atlas, then step. */
    private static boolean frame(WarriorsCompanionLayout.Scene sc, long t, long[] lastScan, boolean hudOn, int[] strip,
                                 boolean mapIn, int tab, boolean dim, boolean objIn, int objW) {
        if (hudOn) {
            sc.ingestHud(strip, t);
            lastScan[0] = t;
        }
        return sc.step(t, tab, dim, mapIn, hudOn, objIn, objW, 224);
    }

    /** Worst intrusion (px) of a visible HUD cluster into the visible minimap circle (negative: clear). */
    private static float intrusion(WarriorsCompanionLayout.Scene sc, long t) {
        float cx = (sc.map.left(t) + sc.map.right(t)) * 0.5f, cy = (sc.map.top(t) + sc.map.bottom(t)) * 0.5f;
        float rad = (sc.map.right(t) - sc.map.left(t)) * 0.5f, worst = -Float.MAX_VALUE;
        for (int i = 0; i < WarriorsCompanionLayout.MAX_CLUSTERS; i++) {
            WarriorsCompanionLayout.Slot p = sc.hudParts[i];
            if (p.alpha(t) <= WarriorsCompanionLayout.VISIBLE_ALPHA) continue;
            float qx = Math.max(p.left(t), Math.min(cx, p.right(t))), qy = Math.max(p.top(t), Math.min(cy, p.bottom(t)));
            worst = Math.max(worst, rad - (float) Math.hypot(qx - cx, qy - cy));
        }
        return worst;
    }

    private static float runHudToggle(long frameMs, float[] mapCxAt1056) {
        WarriorsCompanionLayout.Scene sc = new WarriorsCompanionLayout.Scene();
        int[] strip = hudParts(false, 274);
        long[] lastScan = {-1L};
        float worst = -Float.MAX_VALUE, objMin = Float.MAX_VALUE, objMax = -Float.MAX_VALUE;
        boolean stillAt3200 = true;
        int bothVisible = 0;
        for (long t = 0L; t <= 4000L; t += frameMs) {
            boolean hudOn = t >= 528L && t < 2112L;
            if (!hudOn) lastScan[0] = -1L;
            int objW = (t / frameMs) % 2L == 0L ? 1152 : 700;
            boolean moving = frame(sc, t, lastScan, hudOn, strip, true, 0, false, true, objW);
            if (t == 1056L) mapCxAt1056[0] = (sc.map.left(t) + sc.map.right(t)) * 0.5f;
            if (sc.hudAlpha(t) > WarriorsCompanionLayout.VISIBLE_ALPHA && sc.map.alpha(t) > WarriorsCompanionLayout.VISIBLE_ALPHA) {
                worst = Math.max(worst, intrusion(sc, t));
                bothVisible++;
            }
            if (t >= 400L) { objMin = Math.min(objMin, sc.obj.left(t)); objMax = Math.max(objMax, sc.obj.left(t)); }
            if (t >= 3200L && moving) stillAt3200 = false;
        }
        check(bothVisible > 1000 / (int) frameMs, "hud and minimap were shown together for over a second");
        check(objMax - objMin < E, "objective slot does not pulse with per-frame width jitter");
        check(stillAt3200, "scene comes to rest after the HUD leaves (" + frameMs + " ms frames)");
        float cx = (sc.map.left(4000L) + sc.map.right(4000L)) * 0.5f;
        check(Math.abs(cx - WarriorsCompanionLayout.mapCenterX(0f)) < E, "minimap back in the centre without hud");
        return worst;
    }

    private static void testSceneSequencing() {
        float[] cxFast = new float[1], cxSlow = new float[1];
        float worstFast = runHudToggle(16L, cxFast), worstSlow = runHudToggle(33L, cxSlow);
        check(worstFast < 0f && worstSlow < 0f,
                "hud clusters never enter the minimap circle while both visible: " + worstFast + " / " + worstSlow);
        check(Math.abs(cxFast[0] - cxSlow[0]) < 0.5f, "minimap position at 1056 ms does not depend on frame rate");
        WarriorsCompanionLayout.Scene sc = new WarriorsCompanionLayout.Scene();
        int[] strip = hudParts(false, 274);
        long[] ls = {-1L};
        frame(sc, 0L, ls, false, strip, true, 0, false, false, 0);
        check(!frame(sc, 1000L, ls, false, strip, true, 0, false, false, 0), "nothing moves once settled");
        frame(sc, 1000L, ls, true, strip, true, 0, false, false, 0);
        float startCx = (sc.map.left(1000L) + sc.map.right(1000L)) * 0.5f;
        float midCx = (sc.map.left(1100L) + sc.map.right(1100L)) * 0.5f;
        float endCx = WarriorsCompanionLayout.mapCenterX(WarriorsCompanionLayout.hudColumnRight());
        check(Math.abs(startCx - WarriorsCompanionLayout.mapCenterX(0f)) < E
                && midCx > startCx + 20f && midCx < endCx - 5f,
                "minimap recentres smoothly, not by snapping: " + startCx + " -> " + midCx);
        check(sc.hudAlpha(1000L) == 0f, "hud waits for the minimap to clear its column");
        for (long t = 1016L; t <= 1600L; t += 16L) frame(sc, t, ls, true, strip, true, 0, false, false, 0);
        check(Math.abs((sc.map.left(1600L) + sc.map.right(1600L)) * 0.5f - endCx) < E && sc.hudAlpha(1600L) > 0.5f,
                "minimap settles beside the hud, hud fades in");
        frame(sc, 1600L, ls, true, strip, true, 1, true, false, 0);
        float t1 = sc.tabT(1700L), d1 = sc.dimT(1700L);
        check(t1 > 0.2f && t1 < 1f && d1 > 0.2f && d1 < 1f, "tab switch and dim veil ease in");
        check(sc.tabT(2100L) == 1f && sc.dimT(2100L) == 1f, "tab switch and dim veil finish");
        frame(sc, 2084L, ls, false, strip, true, 0, false, false, 0);
        frame(sc, 2100L, ls, false, strip, false, 0, false, false, 0);
        check(sc.map.alpha(2120L) > 0.9f, "a one-frame stream drop-out does not fade the minimap");
        frame(sc, 2400L, ls, false, strip, false, 0, false, false, 0);
        check(sc.map.alpha(2700L) < WarriorsCompanionLayout.VISIBLE_ALPHA, "a real absence fades the minimap out");
    }

    public static void main(String[] args) {
        testStaticLayoutAllStates();
        testStatusAndHitTests();
        testSpringEase();
        testSpringRetargetAndRateIndependence();
        testHoldAndPresence();
        testHudPartsParse();
        testClusterFit();
        testClusterHold();
        testFamiliesKeepSlots();
        testPinnedBottomCluster();
        testPinnedButtonGuide();
        testTalkSlot();
        testKeysCorner();
        testFlightBands();
        testClusterSizeLimits();
        testSceneSequencing();
        float[] r = new float[4];
        WarriorsCompanionLayout.mapRect(0f, r);
        System.out.println("map(no hud)=" + r[0] + "," + r[1] + "," + r[2] + "," + r[3]);
        WarriorsCompanionLayout.mapRect(WarriorsCompanionLayout.hudColumnRight(), r);
        System.out.println("map(hud)=" + r[0] + "," + r[1] + "," + r[2] + "," + r[3]);
        WarriorsCompanionLayout.objectiveSlot(1152, 224, r);
        System.out.println("objective(1152x224)=" + r[0] + "," + r[1] + "," + r[2] + "," + r[3]);
        System.out.println("WarriorsCompanionLayoutTest: PASS (" + checks + " checks)");
    }
}
