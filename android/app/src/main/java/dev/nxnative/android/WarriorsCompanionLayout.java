// SPDX-License-Identifier: MIT
package dev.nxnative.android;

/**
 * The companion's geometry and motion in one place, shared verbatim by the Age of Calamity and Age of
 * Imprisonment ports (only the package line differs). Pure Java, no android.*: every rect is computed from
 * named constants in the 1240x1080 logical space, and every animated value is a closed-form function of the
 * frame time, so motion is frame-rate independent, retargetable mid-flight and allocation-free per frame.
 */
final class WarriorsCompanionLayout {
    private WarriorsCompanionLayout() { }

    static final float LOGIC_W = 1240f, LOGIC_H = 1080f;

    /*
     * Content-safe frame: at least 14 units inside both apps' Pad chrome. Header icons and their tab rules end
     * at y=77; the top edge bands end at 84 (AoI) / 92 (AoC); the bottom edge bands start at 996 (AoI) /
     * 1014 (AoC); the wall friezes occupy x 8..28 and 1212..1232; the AoC side rules x 30..42 and 1198..1210.
     * The AoI translucent side tint (x 20..116 and 1124..1220) is backdrop, not a keep-out.
     */
    static final float FRAME_L = 56f, FRAME_T = 108f, FRAME_R = 1184f, FRAME_B = 980f;
    static final float FRAME_W = FRAME_R - FRAME_L, CENTER_X = (FRAME_L + FRAME_R) * 0.5f;
    static final float GAP = 24f;

    /* Header: tab glyph top-left, settings glyph top-right. */
    static final float HEADER_B = 104f, TAB0_HIT_L = 1040f, TAB_SPLIT = 1128f;   // both tab glyphs sit in the right corner
    static final float TAB0_CX = 1090f, TAB1_CX = 1166f, NAV_CY = 62f, NAV_RULE_Y = 86f, NAV_RULE_HALF = 28f;

    // The objective starts below the tab bar and leaves a gap above the map.
    static final float OBJ_BAND_H = 192f, OBJ_FIT_W = 980f, OBJ_TOP = FRAME_T;
    static final float OBJ_FIT_H = OBJ_BAND_H + GAP * 0.5f;

    /*
     * Left HUD: the bitmap's visible content clusters (row bands split on empty gaps), each cropped to its
     * content and scaled up into the space left of the minimap circle, stacked top-down. The minimap is centred
     * in what a HUD_COL_W column leaves; clusters may reach further right where the circle curves away.
     */
    // Every left-HUD cluster is drawn between HUD_MIN_SCALE and HUD_MAX_UPSCALE of its size in the game: a narrow one
    // (an ally pill, the button guide) is not blown up to the column's width, and none is squeezed below the game's size.
    static final float HUD_COL_W = 400f, HUD_MAX_UPSCALE = 1.6f, HUD_MIN_SCALE = 1f;
    static final int MAX_CLUSTERS = 8, FIT_ITERS = 8;
    /** Left-HUD source families as the native atlas numbers them; the KO and level counter is pinned to the corner. */
    static final int FAM_STATUS = 0, FAM_ALLIES = 1, FAM_COMBO = 2, FAM_BUTTONS = 3, FAM_KO = 4, FAMILIES = 5;
    static final int PARTS_MAX = 2 + 6 * FAMILIES;
    static final float MAP_TOP = FRAME_T + OBJ_BAND_H + GAP;
    static final float HUD_LEFT = 16f, HUD_TOP = 24f;   // the column runs from the top-left corner along the screen's left edge
    static final float HUD_BOTTOM = LOGIC_H - 24f;
    static final float MAP_RING = 2f, MAP_APPEAR_SHRINK = 0.04f;
    static final int MAP_RING_COLOR = 0x705CE6C4;

    /* Status tab: telemetry column on the left, seven hairline setting rows on the right. */
    static final float ST_X = FRAME_L + 16f, ST_FPS_Y = 192f, ST_SUB_Y = 228f;
    static final float ST_GRAPH_Y = 258f, ST_GRAPH_W = 600f, ST_GRAPH_H = 204f;
    static final float ST_DEV_Y = 516f, ST_LINE = 28f, ST_FOOTER_Y = 950f;
    static final int ST_DEV_LINES = 7;
    static final float ROW_X0 = ST_X + ST_GRAPH_W + 72f, ROW_X1 = FRAME_R - 8f;
    static final float ROW_Y0 = 140f, ROW_STEP = 81f, ROW_RULE = 70f, ROW_MID = 34f, ROW_BASELINE = 41f;   // ten rows above the footer
    static final float ROW_DIAMOND_X = ROW_X0 + 12f, ROW_LABEL_X = ROW_X0 + 36f;
    static final int ROW_COUNT = 10;

    /* Motion. */
    static final float OMEGA = 28f;              // rad/s: from rest, within 1% of target at ~237 ms
    static final long SPRING_MAX_MS = 1000L;     // hard stop: an animation can never run longer than this
    static final long ABSENT_GRACE_MS = 150L;    // a live element must be missing this long before it fades out
    static final long SIZE_HOLD_MS = 1200L;      // a live element's displayed size shrinks only after this long
    static final float POS_EPS = 0.1f, ALPHA_EPS = 0.002f, VISIBLE_ALPHA = 0.02f, TAB_SHIFT = 32f;

    /** Minimap centre: middle of the frame, or middle of the space right of the HUD (hudRight <= 0: no HUD). */
    static float mapCenterX(float hudRight) {
        float left = hudRight > 0f ? hudRight : FRAME_L;
        return (left + FRAME_R) * 0.5f;
    }

    static float mapCenterY() {
        return (MAP_TOP + FRAME_B) * 0.5f;
    }

    /** Radius that keeps the ring inside the frame and at least GAP clear of the HUD on both sides of the space. */
    static float mapRadius(float hudRight) {
        float left = hudRight > 0f ? hudRight : FRAME_L, pad = hudRight > 0f ? GAP : 0f;
        return Math.min((FRAME_R - left) * 0.5f - pad, (FRAME_B - MAP_TOP) * 0.5f) - MAP_RING;
    }

    /** Bounds of the minimap circle (ring included inside the frame). */
    static void mapRect(float hudRight, float[] out) {
        float cx = mapCenterX(hudRight), cy = mapCenterY(), r = mapRadius(hudRight);
        out[0] = cx - r; out[1] = cy - r; out[2] = cx + r; out[3] = cy + r;
    }

    /** Right edge of the HUD column the minimap centres against when a HUD is shown. */
    static float hudColumnRight() {
        return FRAME_L + HUD_COL_W;
    }

    /**
     * Largest x a HUD cluster spanning [ya, yb] may reach: GAP left of the minimap circle (placed for a HUD),
     * measured over the span widened by GAP so a corner never comes closer than the gap either.
     */
    static float hudFreeRight(float ya, float yb) {
        float cx = mapCenterX(hudColumnRight()), cy = mapCenterY(), r = mapRadius(hudColumnRight()) + MAP_RING;
        float a = ya - GAP, b = yb + GAP;
        float dy = (a <= cy && b >= cy) ? 0f : Math.min(Math.abs(a - cy), Math.abs(b - cy));
        float edge = dy >= r ? FRAME_R : cx - (float) Math.sqrt(r * r - dy * dy);
        float lim = Math.min(FRAME_R, edge - GAP);
        return ya < MAP_TOP ? Math.min(lim, hudColumnRight()) : lim;   // beside the objective: stay in the column
    }

    /**
     * Fit held clusters (source rects, top-down order in idx[0..n)) into the left column: each scaled as large as
     * the circle allows (capped at HUD_MAX_UPSCALE, and never above the first, topmost cluster's scale), stacked
     * with GAP between; if the stack overflows the column every scale shrinks by one factor and the fit reruns.
     * Writes destination rects (4 floats per cluster, indexed like the source) and returns the stack bottom.
     */
    static float fitClusters(ClusterHold h, int[] idx, int n, float[] scale, float[] out) {
        for (int k = 0; k < n; k++) scale[k] = HUD_MAX_UPSCALE;
        // Pinned clusters (KO counter, button guide) leave the stack: stable partition, stack first, pinned after.
        int m = 0;
        for (int k = 0; k < n; k++) {
            if (h.anchoredBottom(idx[k])) continue;
            int v = idx[k];
            for (int j = k; j > m; j--) idx[j] = idx[j - 1];   // shift the pinned ones seen so far right by one
            idx[m++] = v;
        }
        float bottom = fitPass(h, idx, m, scale, out), limit = FRAME_B;
        float pinScale = m > 0 ? Math.min(HUD_MAX_UPSCALE, scale[0]) : HUD_MAX_UPSCALE;
        float koRight = -1f;
        for (int k = m; k < n; k++) {
            int i = idx[k];
            if (i != FAM_KO) continue;
            float w = h.width(i), ht = h.height(i), s = pinScale;
            if (w > 0f) s = Math.min(s, (hudColumnRight() - HUD_LEFT) / w);
            scale[k] = s;
            float top = HUD_BOTTOM - ht * s;
            out[i * 4] = HUD_LEFT; out[i * 4 + 1] = top; out[i * 4 + 2] = HUD_LEFT + w * s; out[i * 4 + 3] = HUD_BOTTOM;
            limit = Math.min(limit, top - GAP);
            koRight = HUD_LEFT + w * s;
        }
        for (int k = m; k < n; k++) {
            int i = idx[k];
            if (i == FAM_KO) continue;
            // The button guide sits in the bottom-right corner; beside the KO counter it shrinks rather than overlap it.
            float w = h.width(i), ht = h.height(i), s = pinScale;
            if (w > 0f) s = Math.min(s, (LOGIC_W - 2f * HUD_LEFT) / w);
            scale[k] = s;
            float minX = koRight >= 0f ? koRight + GAP : HUD_LEFT, maxR = LOGIC_W - HUD_LEFT;
            if (w > 0f) s = Math.min(s, (maxR - minX) / w);   // too wide beside the KO counter: shrink, never overlap it
            s = Math.max(0f, s);
            scale[k] = s;
            float bw = w * s, x = Math.max(minX, maxR - bw);
            float top = HUD_BOTTOM - ht * s;
            out[i * 4] = x; out[i * 4 + 1] = top; out[i * 4 + 2] = x + bw; out[i * 4 + 3] = HUD_BOTTOM;
            if (x < hudColumnRight()) limit = Math.min(limit, top - GAP);
        }
        // Overflow is taken from the bottom of the stack up: the lowest cluster gives way first (to HUD_MIN_SCALE at most),
        // then the one above it, so a cluster appearing low in the column (combo messages) never shrinks what is above.
        for (int k = m - 1; k >= 1 && bottom > limit + 1e-3f; k--) {
            float hk = h.height(idx[k]) * scale[k];
            if (!(hk > 0f)) continue;
            float floor = h.height(idx[k]) * Math.min(scale[k], HUD_MIN_SCALE);
            float want = Math.max(floor, hk - (bottom - limit));
            scale[k] *= want / hk;
            bottom = fitPass(h, idx, m, scale, out);
        }
        if (bottom > limit + 1e-3f) {   // still too tall: the stack shrinks by one factor
            float sum = 0f;
            for (int k = 0; k < m; k++) sum += h.height(idx[k]) * scale[k];
            float room = limit - HUD_TOP - GAP * Math.max(0, m - 1);
            if (sum > 0f && room > 0f) {
                for (int k = 0; k < m; k++) scale[k] *= room / sum;
                bottom = fitPass(h, idx, m, scale, out);
            }
        }
        return m < n ? HUD_BOTTOM : bottom;
    }

    /**
     * A band in the bottom-right corner (the flight key guide): at maxScale, or as wide as fits right of minLeft.
     */
    static boolean cornerSlot(float w, float h, float maxScale, float minLeft, float[] out) {
        if (!(w > 0f && h > 0f)) return false;
        float r = LOGIC_W - HUD_LEFT, sc = Math.min(maxScale, (r - Math.max(HUD_LEFT, minLeft)) / w);
        if (!(sc > 0f)) return false;
        out[0] = r - w * sc; out[1] = HUD_BOTTOM - h * sc; out[2] = r; out[3] = HUD_BOTTOM;
        return true;
    }

    /**
     * The main dialogue pill: centred, at maxScale (or the frame width), resting BAND_PAD above whatever pinned
     * bottom-edge cluster (button guide, KO counter) lies under it, else on the bottom edge. Nothing else displaces
     * or shrinks it; only a pill taller than the room above those clusters is scaled down to fit.
     */
    static boolean talkSlot(float w, float h, float maxScale, float yTop, float[] pinned, int nPinned, float[] out) {
        if (!(w > 0f && h > 0f)) return false;
        float sc = Math.min(maxScale, FRAME_W / w), bw = w * sc, x0 = CENTER_X - bw * 0.5f, x1 = x0 + bw;
        float b = HUD_BOTTOM;
        int n = Math.min(Math.max(nPinned, 0), MAX_OBSTACLES);
        for (int i = 0; i < n; i++) {
            if (pinned[i * 4] < x1 && pinned[i * 4 + 2] > x0) b = Math.min(b, pinned[i * 4 + 1] - BAND_PAD);
        }
        if (b - h * sc < yTop) sc = Math.max(0f, (b - yTop) / h);
        if (!(sc > 0f)) return false;
        bw = w * sc;
        out[0] = CENTER_X - bw * 0.5f; out[1] = b - h * sc; out[2] = out[0] + bw; out[3] = b;
        return true;
    }

    private static float fitPass(ClusterHold h, int[] idx, int n, float[] scale, float[] out) {
        float y = HUD_TOP;
        for (int k = 0; k < n; k++) {
            int i = idx[k];
            float w = h.width(i), ht = h.height(i);
            float s = k == 0 ? scale[0] : Math.min(scale[k], scale[0]);
            for (int it = 0; it < FIT_ITERS && w > 0f; it++) {
                s = Math.min(s, (hudFreeRight(y, y + ht * s) - HUD_LEFT) / w);
            }
            s = Math.max(0f, s);
            scale[k] = s;
            out[i * 4] = HUD_LEFT; out[i * 4 + 1] = y; out[i * 4 + 2] = HUD_LEFT + w * s; out[i * 4 + 3] = y + ht * s;
            y += ht * s + GAP;
        }
        return n > 0 ? y - GAP : HUD_TOP;
    }

    static float objectiveScale(float bw, float bh) {
        if (!(bw > 0f && bh > 0f)) return 0f;
        return Math.min(OBJ_FIT_W / bw, OBJ_FIT_H / bh);
    }

    /** Fit the objective below the tabs, aligned with the right edge. */
    static boolean objectiveSlot(float bw, float bh, float[] out) {
        float s = objectiveScale(bw, bh);
        if (s <= 0f) return clear(out);
        float sw = bw * s, sh = bh * s, left = LOGIC_W - sw;
        float top = OBJ_TOP;
        out[0] = left; out[1] = top; out[2] = left + sw; out[3] = top + sh;
        return true;
    }

    /** Header tab under a logical touch point, or -1. */
    static int headerTabAt(float lx, float ly) {
        if (ly < 0f || ly > HEADER_B) return -1;
        if (lx >= TAB0_HIT_L && lx < TAB_SPLIT) return 0;
        if (lx >= TAB_SPLIT && lx <= LOGIC_W) return 1;
        return -1;
    }

    /* Flight HUD bands and the dialogue pill: placed around what is already on screen. */
    static final float BAND_PAD = 12f, BAND_MIN_SCALE = 0.55f, BAND_SCALE_STEP = 0.05f;
    /** The weapons strip spans both weapon panels; below this it is too small to read, so it takes a lower row first. */
    static final float WEAPONS_MIN_SCALE = 0.75f;
    static final int FLY_STREAMS = 5, FLY_WEAPONS = 0, FLY_GEAR = 1, FLY_KEYS = 2, FLY_TALK = 3, FLY_BALLOONS = 4;
    static final int MAX_OBSTACLES = 16, BAND_ALIGN_LEFT = -1, BAND_ALIGN_CENTER = 0, BAND_ALIGN_RIGHT = 1;

    /**
     * Place a w x h source band at the largest scale (maxScale down to BAND_MIN_SCALE) that fits between FRAME_L and
     * FRAME_R without touching any obstacle (4 floats each). Candidate rows are tried in order: from yTop downward under
     * each obstacle, or, when fromBottom, from yBottom upward above each obstacle. Writes the rect to out; false if none.
     */
    static boolean placeBand(float w, float h, float maxScale, float yTop, float yBottom, boolean fromBottom,
                             int align, float[] obs, int nObs, float[] out) {
        return placeBand(w, h, maxScale, BAND_MIN_SCALE, yTop, yBottom, fromBottom, align, obs, nObs, out);
    }

    /** placeBand with its own smallest acceptable scale (at least BAND_MIN_SCALE). */
    static boolean placeBand(float w, float h, float maxScale, float minScale, float yTop, float yBottom, boolean fromBottom,
                             int align, float[] obs, int nObs, float[] out) {
        if (w <= 0f || h <= 0f || yBottom <= yTop) return false;
        float floor = Math.max(BAND_MIN_SCALE, Math.min(minScale, maxScale));
        int n = Math.min(Math.max(nObs, 0), MAX_OBSTACLES);
        for (int c = -1; c < n; c++) {
            float edge = c < 0 ? (fromBottom ? yBottom : yTop)
                    : (fromBottom ? obs[c * 4 + 1] - BAND_PAD : obs[c * 4 + 3] + BAND_PAD);
            if (edge < yTop - E_PX || edge > yBottom + E_PX) continue;
            int steps = Math.max(0, Math.round((maxScale - floor) / BAND_SCALE_STEP));
            for (int k = 0; k <= steps; k++) {
                float sc = maxScale - k * BAND_SCALE_STEP, bh = h * sc, bw = w * sc;
                float t = fromBottom ? edge - bh : edge, b = t + bh;
                if (t < yTop - E_PX || b > yBottom + E_PX) continue;
                if (fitGap(bw, t, b, align, obs, n, out)) { out[1] = t; out[3] = b; return true; }
            }
        }
        return false;
    }

    private static final float E_PX = 0.5f;

    /**
     * placeBand, or, when no free span exists, the same band drawn over the HUD at the largest scale (up to maxScale)
     * that fits [FRAME_L, FRAME_R] x [yTop, yBottom]. The renderer has already moved the element's draws to this
     * screen, so it must be drawn somewhere: overlapping another panel is better than showing on neither screen.
     * Returns false only for an empty band or an empty area.
     */
    static boolean placeBandOrOverlap(float w, float h, float maxScale, float yTop, float yBottom, boolean fromBottom,
                                      int align, float[] obs, int nObs, float[] out) {
        return placeBandOrOverlap(w, h, maxScale, BAND_MIN_SCALE, yTop, yBottom, fromBottom, align, obs, nObs, out);
    }

    /** As above, preferring rows that allow at least preferScale before accepting any smaller one. */
    static boolean placeBandOrOverlap(float w, float h, float maxScale, float preferScale, float yTop, float yBottom,
                                      boolean fromBottom, int align, float[] obs, int nObs, float[] out) {
        if (preferScale > BAND_MIN_SCALE
                && placeBand(w, h, maxScale, preferScale, yTop, yBottom, fromBottom, align, obs, nObs, out)) return true;
        if (placeBand(w, h, maxScale, yTop, yBottom, fromBottom, align, obs, nObs, out)) return true;
        if (w <= 0f || h <= 0f || yBottom <= yTop) return false;
        float sc = Math.min(maxScale, Math.min(FRAME_W / w, (yBottom - yTop) / h)), bw = w * sc, bh = h * sc;
        float x = align == BAND_ALIGN_LEFT ? FRAME_L : align == BAND_ALIGN_RIGHT ? FRAME_R - bw : CENTER_X - bw * 0.5f;
        float t = fromBottom ? yBottom - bh : yTop;
        out[0] = x; out[1] = t; out[2] = x + bw; out[3] = t + bh;
        return true;
    }

    /** Widest free span in [FRAME_L, FRAME_R] over rows [t, b]; places bw in it by align. */
    private static boolean fitGap(float bw, float t, float b, int align, float[] obs, int n, float[] out) {
        float bestL = 0f, bestR = -1f;
        // Gaps start at FRAME_L or just right of an obstacle; each ends at the nearest obstacle to its right.
        for (int g = -1; g < n; g++) {
            if (g >= 0 && !(obs[g * 4 + 1] < b && obs[g * 4 + 3] > t)) continue;
            float l = g < 0 ? FRAME_L : obs[g * 4 + 2] + BAND_PAD, r = FRAME_R;
            for (int k = 0; k < n; k++) {
                if (!(obs[k * 4 + 1] < b && obs[k * 4 + 3] > t)) continue;
                if (obs[k * 4 + 2] + BAND_PAD > l && obs[k * 4] - BAND_PAD < l) { r = -1f; break; }   // l is inside k
                if (obs[k * 4] - BAND_PAD >= l) r = Math.min(r, obs[k * 4] - BAND_PAD);
            }
            if (r - l > bestR - bestL) { bestL = l; bestR = r; }
        }
        if (bestR - bestL < bw) return false;
        float x = align == BAND_ALIGN_LEFT ? bestL : align == BAND_ALIGN_RIGHT ? bestR - bw : (bestL + bestR - bw) * 0.5f;
        out[0] = x; out[2] = x + bw;
        return true;
    }

    /** Status setting row under a logical touch point, or -1. */
    static int statusRowAt(float lx, float ly) {
        if (lx < ROW_X0 - 16f || lx > ROW_X1 + 12f || ly < ROW_Y0) return -1;
        int row = (int) ((ly - ROW_Y0) / ROW_STEP);
        return row >= 0 && row < ROW_COUNT ? row : -1;
    }

    static float rowTop(int row) {
        return ROW_Y0 + row * ROW_STEP;
    }

    private static boolean clear(float[] out) {
        out[0] = 0f; out[1] = 0f; out[2] = 0f; out[3] = 0f;
        return false;
    }

    /**
     * Critically damped spring in closed form: x(t) = T + (c1 + c2 t) e^(-wt), c1 = x0 - T, c2 = v0 + w c1.
     * The value is a pure function of the state and the frame time, so it does not depend on how often it is
     * sampled; a retarget carries position and velocity over, so an interrupted move bends instead of jumping.
     */
    static final class Spring {
        private final float eps;
        private float target, x0, v0;
        private long t0;
        private boolean init;

        Spring(float eps) {
            this.eps = eps;
        }

        void snap(float v, long now) {
            target = v; x0 = v; v0 = 0f; t0 = now; init = true;
        }

        void retarget(float to, long now) {
            if (!init) { snap(to, now); return; }
            if (Float.compare(to, target) == 0) return;   // same target: keep the flight in progress
            float x = value(now), v = velocity(now);
            x0 = x; v0 = v; t0 = now; target = to;
        }

        float target() {
            return target;
        }

        float value(long now) {
            float t = elapsed(now);
            if (settledAt(t)) return target;
            float c1 = x0 - target, c2 = v0 + OMEGA * c1;
            return target + (c1 + c2 * t) * (float) Math.exp(-OMEGA * t);
        }

        float velocity(long now) {
            float t = elapsed(now);
            if (settledAt(t)) return 0f;
            float c1 = x0 - target, c2 = v0 + OMEGA * c1;
            return (c2 - OMEGA * (c1 + c2 * t)) * (float) Math.exp(-OMEGA * t);
        }

        boolean settled(long now) {
            return settledAt(elapsed(now));
        }

        private boolean settledAt(float t) {
            if (!init || t * 1000f >= SPRING_MAX_MS) return true;
            float c1 = x0 - target, c2 = v0 + OMEGA * c1, e = (float) Math.exp(-OMEGA * t);
            float dx = (c1 + c2 * t) * e, dv = (c2 - OMEGA * (c1 + c2 * t)) * e;
            return Math.abs(dx) < eps && Math.abs(dv) < eps * OMEGA;
        }

        private float elapsed(long now) {
            long d = now - t0;
            return d <= 0L ? 0f : d / 1000f;
        }
    }

    /** A live element counts as present until it has been missing for ABSENT_GRACE_MS (one dropped frame is not a fade). */
    static final class Presence {
        private long lastSeen;
        private boolean seen;

        boolean update(boolean present, long now) {
            if (present) { lastSeen = now; seen = true; return true; }
            if (!seen) return false;
            long d = now - lastSeen;
            if (d < 0L) { lastSeen = now; return true; }
            if (d < ABSENT_GRACE_MS) return true;
            seen = false;
            return false;
        }
    }

    /**
     * Displayed source size: grows at once, shrinks only to the largest size seen during the last full
     * SIZE_HOLD_MS window, so a bitmap whose size jitters frame to frame does not make its element pulse.
     */
    static final class Hold {
        private float w, h, winW, winH;
        private long until;
        private boolean has;

        void sample(float sw, float sh, long now) {
            if (!has) { w = sw; h = sh; winW = sw; winH = sh; until = now + SIZE_HOLD_MS; has = true; return; }
            winW = Math.max(winW, sw); winH = Math.max(winH, sh);
            w = Math.max(w, sw); h = Math.max(h, sh);
            if (now >= until || now < until - SIZE_HOLD_MS) {
                w = winW; h = winH; winW = sw; winH = sh; until = now + SIZE_HOLD_MS;
            }
        }

        void reset() {
            has = false; w = 0f; h = 0f; winW = 0f; winH = 0f;
        }

        float w() { return w; }
        float h() { return h; }
    }

    /**
     * The left-HUD atlas as the renderer packed it: one part per source family (status, allies, combo, buttons, KO),
     * each with the screen rect its own draws covered and its band in the atlas bitmap. No pixels are inspected.
     */
    static final class HudParts {
        final int[] fam = new int[FAMILIES], x0 = new int[FAMILIES], y0 = new int[FAMILIES];
        final int[] x1 = new int[FAMILIES], y1 = new int[FAMILIES], atlasY = new int[FAMILIES];
        private int count;

        /** From native: p[0] seq, p[1] n, then n x {family, sx, sy, w, h, atlasY}; malformed entries are skipped. */
        void set(int[] p) {
            count = 0;
            if (p == null || p.length < 2) return;
            int n = Math.min(p[1], FAMILIES);
            for (int k = 0; k < n && 2 + 6 * k + 5 < p.length; k++) {
                int o = 2 + 6 * k, f = p[o], w = p[o + 3], h = p[o + 4];
                if (f < 0 || f >= FAMILIES || w <= 0 || h <= 0 || p[o + 5] < 0) continue;
                fam[count] = f; x0[count] = p[o + 1]; y0[count] = p[o + 2];
                x1[count] = p[o + 1] + w; y1[count] = p[o + 2] + h; atlasY[count] = p[o + 5];
                count++;
            }
        }

        int count() { return count; }
    }

    static final class ClusterHold {
        private final float[] x0 = new float[MAX_CLUSTERS], y0 = new float[MAX_CLUSTERS];
        private final float[] x1 = new float[MAX_CLUSTERS], y1 = new float[MAX_CLUSTERS];
        private final float[] wx0 = new float[MAX_CLUSTERS], wy0 = new float[MAX_CLUSTERS];
        private final float[] wx1 = new float[MAX_CLUSTERS], wy1 = new float[MAX_CLUSTERS];
        private final float[] cx0 = new float[MAX_CLUSTERS], cy0 = new float[MAX_CLUSTERS];
        private final float[] cx1 = new float[MAX_CLUSTERS], cy1 = new float[MAX_CLUSTERS];
        private final int[] atlasY = new int[MAX_CLUSTERS];
        private final long[] until = new long[MAX_CLUSTERS], seen = new long[MAX_CLUSTERS];
        private final boolean[] live = new boolean[MAX_CLUSTERS], hit = new boolean[MAX_CLUSTERS];

        /** Slot i holds source family i: a family keeps its slot whatever moves on screen. */
        void ingest(HudParts s, long now) {
            for (int i = 0; i < MAX_CLUSTERS; i++) hit[i] = false;
            for (int j = 0; j < s.count(); j++) {
                int i = s.fam[j];
                update(i, s.x0[j], s.y0[j], s.x1[j], s.y1[j], now);
                cx0[i] = s.x0[j]; cy0[i] = s.y0[j]; cx1[i] = s.x1[j]; cy1[i] = s.y1[j]; atlasY[i] = s.atlasY[j];
                hit[i] = true;
            }
            for (int i = 0; i < MAX_CLUSTERS; i++) {
                long d = now - seen[i];
                if (live[i] && !hit[i] && (d >= SIZE_HOLD_MS || d < 0L)) live[i] = false;
            }
        }

        private void update(int i, float l, float t, float r, float b, long now) {
            if (!live[i]) {
                x0[i] = l; y0[i] = t; x1[i] = r; y1[i] = b;
                wx0[i] = l; wy0[i] = t; wx1[i] = r; wy1[i] = b;
                until[i] = now + SIZE_HOLD_MS; live[i] = true; seen[i] = now;
                return;
            }
            seen[i] = now;
            wx0[i] = Math.min(wx0[i], l); wy0[i] = Math.min(wy0[i], t); wx1[i] = Math.max(wx1[i], r); wy1[i] = Math.max(wy1[i], b);
            x0[i] = Math.min(x0[i], l); y0[i] = Math.min(y0[i], t); x1[i] = Math.max(x1[i], r); y1[i] = Math.max(y1[i], b);
            if (now >= until[i] || now < until[i] - SIZE_HOLD_MS) {
                x0[i] = wx0[i]; y0[i] = wy0[i]; x1[i] = wx1[i]; y1[i] = wy1[i];
                wx0[i] = l; wy0[i] = t; wx1[i] = r; wy1[i] = b;
                until[i] = now + SIZE_HOLD_MS;
            }
        }

        void reset() {
            for (int i = 0; i < MAX_CLUSTERS; i++) live[i] = false;
        }

        /** Live clusters in top-down order into idx; returns how many. */
        int order(int[] idx) {
            int n = 0;
            for (int i = 0; i < MAX_CLUSTERS; i++) {
                if (!live[i]) continue;
                int k = n++;
                while (k > 0 && y0[idx[k - 1]] > y0[i]) { idx[k] = idx[k - 1]; k--; }
                idx[k] = i;
            }
            return n;
        }

        boolean live(int i) { return live[i]; }
        /** By source family: the KO and level counter is pinned bottom-left, the button guide bottom-right. */
        boolean anchoredBottom(int i) {
            return live[i] && (i == FAM_KO || i == FAM_BUTTONS);
        }
        /** This frame's screen rect of family i (inside the held rect) and its band in the atlas. */
        float curLeft(int i) { return cx0[i]; }
        float curTop(int i) { return cy0[i]; }
        float curRight(int i) { return cx1[i]; }
        float curBottom(int i) { return cy1[i]; }
        int atlasTop(int i) { return atlasY[i]; }
        float left(int i) { return x0[i]; }
        float top(int i) { return y0[i]; }
        float right(int i) { return x1[i]; }
        float bottom(int i) { return y1[i]; }
        float width(int i) { return x1[i] - x0[i]; }
        float height(int i) { return y1[i] - y0[i]; }
    }

    /** An animated rect with an animated alpha. */
    static final class Slot {
        private final Spring l = new Spring(POS_EPS), t = new Spring(POS_EPS);
        private final Spring r = new Spring(POS_EPS), b = new Spring(POS_EPS);
        private final Spring a = new Spring(ALPHA_EPS);

        /** Move to the target rect; an element that is fully hidden first jumps to its appear pose (dy, shrink). */
        void show(float[] rect, long now, float dy, float shrink) {
            if (hidden(now)) {
                float ix = (rect[2] - rect[0]) * shrink * 0.5f, iy = (rect[3] - rect[1]) * shrink * 0.5f;
                l.snap(rect[0] + ix, now); t.snap(rect[1] + iy + dy, now);
                r.snap(rect[2] - ix, now); b.snap(rect[3] - iy + dy, now);
            }
            l.retarget(rect[0], now); t.retarget(rect[1], now);
            r.retarget(rect[2], now); b.retarget(rect[3], now);
            a.retarget(1f, now);
        }

        void hide(long now) {
            a.retarget(0f, now);
        }

        /** True once faded out completely (or never shown). */
        boolean hidden(long now) {
            return a.target() == 0f && a.value(now) <= ALPHA_EPS;
        }

        float alpha(long now) {
            return Math.max(0f, Math.min(1f, a.value(now)));
        }

        float left(long now) { return l.value(now); }
        float top(long now) { return t.value(now); }
        float right(long now) { return r.value(now); }
        float bottom(long now) { return b.value(now); }

        boolean settled(long now) {
            return a.settled(now) && l.settled(now) && t.settled(now) && r.settled(now) && b.settled(now);
        }
    }

    /**
     * Per-view tactical scene: targets from what is live this frame, springs toward them. The left HUD clusters
     * and the minimap are sequenced so they never overlap while visible: the map moves right and settles before
     * the clusters fade in, and the clusters fade out before the map moves back.
     */
    static final class Scene {
        final Slot map = new Slot(), obj = new Slot();
        final Slot[] hudParts = new Slot[MAX_CLUSTERS];
        final ClusterHold clusters = new ClusterHold();
        private final HudParts parts = new HudParts();
        private final Spring tab = new Spring(ALPHA_EPS), dim = new Spring(ALPHA_EPS);
        private final Presence mapP = new Presence(), hudP = new Presence(), objP = new Presence();
        private final Hold objHold = new Hold();
        private final float[] tmp = new float[4], mapTarget = new float[4], partRects = new float[4 * MAX_CLUSTERS];
        private final float[] partScale = new float[MAX_CLUSTERS], one = new float[4];
        private final int[] order = new int[MAX_CLUSTERS];

        Scene() {
            for (int i = 0; i < MAX_CLUSTERS; i++) hudParts[i] = new Slot();
        }

        /** The left-HUD source parts of the latest atlas (see HudParts.set). */
        void ingestHud(int[] p, long now) {
            parts.set(p);
            clusters.ingest(parts, now);
        }

        /** Advance targets for this frame; returns true while anything is still moving. */
        boolean step(long now, int activeTab, boolean dimmed, boolean mapIn,
                     boolean hudIn, boolean objIn, int objW, int objH) {
            tab.retarget(activeTab == 0 ? 0f : 1f, now);
            dim.retarget(dimmed ? 1f : 0f, now);
            int n = clusters.order(order);
            boolean hudOn = hudP.update(hudIn && n > 0, now);
            boolean hudSide = hudOn || hudAlpha(now) > VISIBLE_ALPHA;
            stepMap(now, mapP.update(mapIn, now), hudSide ? hudColumnRight() : 0f);
            stepHud(now, hudOn, n);
            stepObjective(now, objP.update(objIn && objW > 0 && objH > 0, now), objW, objH);
            return !settled(now);
        }

        /** Most visible HUD cluster's alpha. */
        float hudAlpha(long now) {
            float a = 0f;
            for (int i = 0; i < MAX_CLUSTERS; i++) a = Math.max(a, hudParts[i].alpha(now));
            return a;
        }

        private void stepMap(long now, boolean on, float hudRight) {
            mapRect(hudRight, mapTarget);
            if (!on) { map.hide(now); return; }
            map.show(mapTarget, now, 0f, MAP_APPEAR_SHRINK);
        }

        private void stepHud(long now, boolean on, int n) {
            if (!on) {
                boolean allHidden = true;
                for (int i = 0; i < MAX_CLUSTERS; i++) { hudParts[i].hide(now); allHidden &= hudParts[i].hidden(now); }
                if (allHidden) clusters.reset();
                return;
            }
            fitClusters(clusters, order, n, partScale, partRects);
            boolean mapReady = map.alpha(now) <= VISIBLE_ALPHA || Math.abs(map.left(now) - mapTarget[0]) < 1f;
            for (int i = 0; i < MAX_CLUSTERS; i++) {
                Slot p = hudParts[i];
                if (!clusters.live(i)) { p.hide(now); continue; }
                if (!mapReady && p.hidden(now)) continue;
                one[0] = partRects[i * 4]; one[1] = partRects[i * 4 + 1]; one[2] = partRects[i * 4 + 2]; one[3] = partRects[i * 4 + 3];
                p.show(one, now, 0f, 0f);
            }
        }

        private void stepObjective(long now, boolean on, int w, int h) {
            if (!on) {
                obj.hide(now);
                if (obj.hidden(now)) objHold.reset();
                return;
            }
            objHold.sample(w, h, now);
            objectiveSlot(objHold.w(), objHold.h(), tmp);
            obj.show(tmp, now, 0f, 0f);
        }

        /** 0 on the tactical tab, 1 on the status tab, in between while switching. */
        float tabT(long now) {
            return Math.max(0f, Math.min(1f, tab.value(now)));
        }

        float dimT(long now) {
            return Math.max(0f, Math.min(1f, dim.value(now)));
        }

        float objectiveDrawScale(long now) {
            return objHold.h() > 0f ? (obj.bottom(now) - obj.top(now)) / objHold.h() : 0f;
        }

        boolean settled(long now) {
            if (!(tab.settled(now) && dim.settled(now) && map.settled(now) && obj.settled(now))) return false;
            for (int i = 0; i < MAX_CLUSTERS; i++) if (!hudParts[i].settled(now)) return false;
            return true;
        }
    }
}
