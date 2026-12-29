// SPDX-License-Identifier: MIT
package dev.nxnative.android;

import android.graphics.Bitmap;
import android.graphics.BitmapShader;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.PorterDuff;
import android.graphics.PorterDuffColorFilter;
import android.graphics.Rect;
import android.graphics.RectF;
import android.graphics.Shader;
import android.graphics.Typeface;
import java.util.Locale;

/**
 * Pure Purah Pad Canvas renderer for {@link WarriorsCompanionView}.
 * Zero card boxes or cell borders: renders tiled Zonai backdrop, edge fade filter,
 * glowing perimeter borders, borderless 2-tab navigation, passive live minimap + objective,
 * and unboxed telemetry + 7-row Status settings. Geometry and motion come from
 * {@link WarriorsCompanionLayout}; live elements and tab switches ease instead of snapping.
 */
final class WarriorsCompanionDraw {
    static final float LOGIC_W = WarriorsCompanionLayout.LOGIC_W, LOGIC_H = WarriorsCompanionLayout.LOGIC_H;
    private static final int COL_GLYPH_NAV = 0xFF5CE6C4, COL_GLYPH_OFF = 0xAA7FA39E, COL_GLYPH_DIM = 0xCC5CE6C4;
    private static final float VIS_EPS = 0.004f;

    private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint imgPaint = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
    private final Paint texPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint glyphNavPaint = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
    private final Paint glyphOffPaint = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
    private final Paint glyphDimPaint = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
    private final Rect dstRect = new Rect();
    private final RectF dstF = new RectF();
    private final Path clipPath = new Path();
    private final Path diamondPath = new Path();
    private final WarriorsCompanionLayout.Scene scene = new WarriorsCompanionLayout.Scene();
    private Bitmap mapAlert, pickup, currency;
    private Bitmap[] fly = new Bitmap[WarriorsCompanionLayout.FLY_STREAMS];
    private final float[] obstacles = new float[4 * WarriorsCompanionLayout.MAX_OBSTACLES], band = new float[4];
    private int nObstacles;
    private boolean mapAlertTop;
    private Bitmap lastBackdrop, lastMinimap, lastObjective, lastLeftHud;
    private BitmapShader backdropShader;
    private final Rect srcRect = new Rect();
    private float alpha = 1f;
    private int[] leftHudParts, lastLeftHudParts;

    WarriorsCompanionDraw() {
        glyphNavPaint.setColorFilter(new PorterDuffColorFilter(COL_GLYPH_NAV, PorterDuff.Mode.SRC_IN));
        glyphOffPaint.setColorFilter(new PorterDuffColorFilter(COL_GLYPH_OFF, PorterDuff.Mode.SRC_IN));
        glyphDimPaint.setColorFilter(new PorterDuffColorFilter(COL_GLYPH_DIM, PorterDuff.Mode.SRC_IN));
    }

    /** Draws one frame; returns true while an element is still easing, so the view should draw again. */
    boolean drawAll(
        Canvas c, WarriorsCompanionModel m, Bitmap backdrop, Bitmap filter, Bitmap glyph,
        Bitmap borderFrieze, Bitmap borderEdge, Bitmap borderSide,
        Bitmap minimap, Bitmap alert, boolean alertTop, Bitmap objective, Bitmap leftHud, int[] leftHudParts, Bitmap pickup, Bitmap currency, Bitmap[] fly, int w, int h, long nowMs) {
        c.drawColor(0xFF000000);
        if (w <= 0 || h <= 0) return false;
        mapAlert = minimap == null ? null : alert;
        mapAlertTop = alertTop;
        this.pickup = pickup;
        this.currency = currency;
        this.fly = fly;
        this.leftHudParts = leftHudParts;
        syncBackdropShader(backdrop);
        boolean moving = stepScene(m, minimap, objective, leftHud, nowMs);
        float sc = Math.min(w / LOGIC_W, h / LOGIC_H);
        float ox = (w - LOGIC_W * sc) * 0.5f + m.orbitDx();
        float oy = (h - LOGIC_H * sc) * 0.5f + m.orbitDy();
        c.save();
        c.translate(ox, oy);
        c.scale(sc, sc, 0f, 0f);
        drawChrome(c);
        drawPages(c, m, nowMs);
        alpha = 1f;
        float dim = scene.dimT(nowMs);
        if (dim > VIS_EPS) drawDimVeil(c, glyph, dim);
        drawTopNav(c, m, glyph, nowMs, 1f - 0.35f * dim);
        alpha = 1f;
        c.restore();
        return moving;
    }

    private static boolean live(Bitmap b, boolean flag) {
        return flag && b != null && !b.isRecycled();
    }

    private static int fade(int argb, float a) {
        int al = Math.round(((argb >>> 24) & 0xFF) * Math.max(0f, Math.min(1f, a)));
        return (al << 24) | (argb & 0x00FFFFFF);
    }

    private boolean stepScene(WarriorsCompanionModel m, Bitmap minimap, Bitmap objective, Bitmap leftHud, long now) {
        boolean mapIn = live(minimap, m.hasLiveMinimap);
        boolean hudIn = live(leftHud, m.hasLiveLeftHud);
        boolean objIn = live(objective, m.hasLiveObjective);
        if (mapIn) lastMinimap = minimap;
        if (hudIn) lastLeftHud = leftHud;
        if (objIn) lastObjective = objective;
        if (hudIn && leftHudParts != null) { lastLeftHudParts = leftHudParts; scene.ingestHud(leftHudParts, now); }
        boolean moving = scene.step(now, m.activeTab(), m.dimmed(), mapIn, hudIn,
                objIn, objIn ? objective.getWidth() : 0, objIn ? objective.getHeight() : 0);
        if (scene.map.hidden(now)) lastMinimap = null;
        if (!hudIn && scene.hudAlpha(now) <= 0f) { lastLeftHud = null; lastLeftHudParts = null; }
        if (scene.obj.hidden(now)) lastObjective = null;
        return moving;
    }

    private void syncBackdropShader(Bitmap backdrop) {
        if (backdrop == lastBackdrop) return;
        lastBackdrop = backdrop;
        backdropShader = (backdrop != null && !backdrop.isRecycled())
                ? new BitmapShader(backdrop, Shader.TileMode.REPEAT, Shader.TileMode.REPEAT) : null;
    }

    /**
     * The tiled backdrop alone: no bands, borders or overlays. It is drawn BLEED past every edge of the logical screen, so the
     * view is filled whatever its aspect and wherever the burn-in orbit has shifted the content; the view clips the rest.
     */
    private static final float BLEED = 400f;
    private void drawChrome(Canvas c) {
        p.setStyle(Paint.Style.FILL);
        p.setColor(0xFF181818);
        c.drawRect(-BLEED, -BLEED, LOGIC_W + BLEED, LOGIC_H + BLEED, p);
        if (backdropShader != null) {
            texPaint.setShader(backdropShader);
            c.drawRect(-BLEED, -BLEED, LOGIC_W + BLEED, LOGIC_H + BLEED, texPaint);
        }
    }

    private void drawTopNav(Canvas c, WarriorsCompanionModel m, Bitmap glyph, long now, float navAlpha) {
        boolean padSel = m.activeTab() == WarriorsCompanionModel.TAB_TACTICAL;
        float cx = WarriorsCompanionLayout.TAB0_CX, cy = WarriorsCompanionLayout.NAV_CY;
        int navA = Math.round(255f * Math.max(0f, Math.min(1f, navAlpha)));
        if (glyph != null && !glyph.isRecycled()) {
            Paint gp = padSel ? glyphNavPaint : glyphOffPaint;
            gp.setAlpha(navA);
            dstF.set(cx - 18f, cy - 18f, cx + 18f, cy + 18f);
            c.drawBitmap(glyph, null, dstF, gp);
            gp.setAlpha(255);
        } else {
            drawDiamond(c, cx, cy, 11f, fade(padSel ? m.primaryColor() : COL_GLYPH_OFF, navAlpha), true);
        }
        drawStatusIcon(c, WarriorsCompanionLayout.TAB1_CX, cy, fade(!padSel ? m.primaryColor() : COL_GLYPH_OFF, navAlpha));
        drawNavRules(c, fade(m.primaryColor(), navAlpha), now);
    }

    /** The selected-tab rule cross-fades between the two header glyphs instead of jumping. */
    private void drawNavRules(Canvas c, int col, long now) {
        float t = scene.tabT(now), y = WarriorsCompanionLayout.NAV_RULE_Y, hw = WarriorsCompanionLayout.NAV_RULE_HALF;
        p.setStyle(Paint.Style.FILL);
        if (t < 1f - VIS_EPS) {
            p.setColor(fade(col, 1f - t));
            c.drawRect(WarriorsCompanionLayout.TAB0_CX - hw, y, WarriorsCompanionLayout.TAB0_CX + hw, y + 3f, p);
        }
        if (t > VIS_EPS) {
            p.setColor(fade(col, t));
            c.drawRect(WarriorsCompanionLayout.TAB1_CX - hw, y, WarriorsCompanionLayout.TAB1_CX + hw, y + 3f, p);
        }
    }

    private void drawStatusIcon(Canvas c, float cx, float cy, int col) {
        p.setStyle(Paint.Style.STROKE);
        p.setStrokeWidth(2f);
        p.setColor(col);
        c.drawLine(cx - 16f, cy - 9f, cx + 16f, cy - 9f, p);
        c.drawLine(cx - 16f, cy, cx + 16f, cy, p);
        c.drawLine(cx - 16f, cy + 9f, cx + 16f, cy + 9f, p);
        drawDiamond(c, cx - 6f, cy - 9f, 3.6f, col, true);
        drawDiamond(c, cx + 7f, cy, 3.6f, col, true);
        drawDiamond(c, cx - 2f, cy + 9f, 3.6f, col, true);
    }

    /** Both pages while switching: the outgoing one fades and slides out as the incoming one slides in. */
    private void drawPages(Canvas c, WarriorsCompanionModel m, long now) {
        float t = scene.tabT(now);
        if (t < 1f - VIS_EPS) {
            c.save();
            c.translate(-WarriorsCompanionLayout.TAB_SHIFT * t, 0f);
            alpha = 1f - t;
            drawMapTab(c, now);
            c.restore();
        }
        if (t > VIS_EPS) {
            c.save();
            c.translate(WarriorsCompanionLayout.TAB_SHIFT * (1f - t), 0f);
            alpha = t;
            drawStatusTab(c, m);
            c.restore();
        }
        alpha = 1f;
    }

    private void drawMapTab(Canvas c, long now) {
        drawLiveLeftHud(c, now);
        drawLiveMinimap(c, now);
        drawLiveObjective(c, now);
        drawLivePickup(c, now);
        drawLiveFly(c, now);
    }

    /**
     * Flight panels and the dialogue pill, placed around the visible HUD: the key guide in the bottom-right corner,
     * gear levels top right, weapons below the column, and the dialogue pill centred above the bottom-edge panels.
     */
    private void drawLiveFly(Canvas c, long now) {
        nObstacles = 0;
        for (WarriorsCompanionLayout.Slot s : scene.hudParts) addObstacle(s, now);
        addObstacle(scene.obj, now);
        addObstacle(scene.map, now);
        drawKeys(c, now);
        if (keysOn && nObstacles < WarriorsCompanionLayout.MAX_OBSTACLES) {
            System.arraycopy(keysRect, 0, obstacles, nObstacles++ * 4, 4);
        }
        float top = WarriorsCompanionLayout.HEADER_B + 8f, bottom = WarriorsCompanionLayout.HUD_BOTTOM;
        float min = WarriorsCompanionLayout.BAND_MIN_SCALE;
        drawFly(c, WarriorsCompanionLayout.FLY_GEAR, 1.2f, min, top, bottom, false, WarriorsCompanionLayout.BAND_ALIGN_RIGHT);
        drawFly(c, WarriorsCompanionLayout.FLY_WEAPONS, 1.0f, WarriorsCompanionLayout.WEAPONS_MIN_SCALE,
                top, bottom, false, WarriorsCompanionLayout.BAND_ALIGN_CENTER);
        drawTalk(c, now, top);
    }

    private final float[] pinned = new float[4 * 4];
    private final float[] keysRect = new float[4];
    private boolean keysOn;

    /** The flight key guide in the bottom-right corner, right of the KO counter when it is shown. */
    private void drawKeys(Canvas c, long now) {
        keysOn = false;
        int k = WarriorsCompanionLayout.FLY_KEYS;
        Bitmap b = fly == null || k >= fly.length ? null : fly[k];
        if (b == null || b.isRecycled()) return;
        WarriorsCompanionLayout.Slot ko = scene.hudParts[WarriorsCompanionLayout.FAM_KO];
        float minLeft = ko.alpha(now) > VIS_EPS ? ko.right(now) + WarriorsCompanionLayout.GAP : WarriorsCompanionLayout.HUD_LEFT;
        if (!WarriorsCompanionLayout.cornerSlot(b.getWidth(), b.getHeight(), 1.2f, minLeft, keysRect)) return;
        keysOn = true;
        dstF.set(keysRect[0], keysRect[1], keysRect[2], keysRect[3]);
        drawImage(c, b, alpha);
    }

    private static final int[] PINNED_FAMILIES = {WarriorsCompanionLayout.FAM_BUTTONS, WarriorsCompanionLayout.FAM_KO};

    /** The main dialogue pill: centred at full size just above the bottom-edge clusters, drawn over anything else. */
    private void drawTalk(Canvas c, long now, float top) {
        if (fly == null) return;
        int n = 0;
        for (int f : PINNED_FAMILIES) {
            WarriorsCompanionLayout.Slot s = scene.hudParts[f];
            if (s.alpha(now) <= VIS_EPS) continue;
            pinned[n * 4] = s.left(now); pinned[n * 4 + 1] = s.top(now); pinned[n * 4 + 2] = s.right(now); pinned[n * 4 + 3] = s.bottom(now);
            n++;
        }
        if (keysOn) { System.arraycopy(keysRect, 0, pinned, n * 4, 4); n++; }
        // A frame can contain two moving bubbles and a portrait strip together.
        for (int k = WarriorsCompanionLayout.FLY_TALK; k <= WarriorsCompanionLayout.FLY_BALLOONS && k < fly.length; k++) {
            Bitmap b = fly[k];
            if (b == null || b.isRecycled()) continue;
            if (!WarriorsCompanionLayout.talkSlot(b.getWidth(), b.getHeight(), 1.2f, top, pinned, n, band)) continue;
            dstF.set(band[0], band[1], band[2], band[3]);
            drawImage(c, b, alpha);
            if (k == WarriorsCompanionLayout.FLY_TALK) System.arraycopy(band, 0, pinned, n++ * 4, 4);
        }
    }

    private void addObstacle(WarriorsCompanionLayout.Slot s, long now) {
        if (s.alpha(now) <= VIS_EPS || nObstacles >= WarriorsCompanionLayout.MAX_OBSTACLES) return;
        int o = nObstacles++ * 4;
        obstacles[o] = s.left(now); obstacles[o + 1] = s.top(now); obstacles[o + 2] = s.right(now); obstacles[o + 3] = s.bottom(now);
    }

    /** Draws flight stream k (over other panels when no free span exists); returns its bottom edge. */
    private float drawFly(Canvas c, int k, float maxScale, float preferScale, float top, float bottom, boolean fromBottom, int align) {
        Bitmap b = fly == null || k >= fly.length ? null : fly[k];
        if (b == null || b.isRecycled()) return top;
        if (!WarriorsCompanionLayout.placeBandOrOverlap(b.getWidth(), b.getHeight(), maxScale, preferScale, top, bottom, fromBottom, align,
                obstacles, nObstacles, band)) return top;
        dstF.set(band[0], band[1], band[2], band[3]);
        drawImage(c, b, alpha);
        if (nObstacles < WarriorsCompanionLayout.MAX_OBSTACLES) {
            int o = nObstacles++ * 4;
            obstacles[o] = band[0]; obstacles[o + 1] = band[1]; obstacles[o + 2] = band[2]; obstacles[o + 3] = band[3];
        }
        return band[3] + WarriorsCompanionLayout.BAND_PAD;
    }

    private void drawImage(Canvas c, Bitmap b, float a) {
        imgPaint.setAlpha(Math.round(255f * a));
        c.drawBitmap(b, null, dstF, imgPaint);
        imgPaint.setAlpha(255);
    }

    /** Live bitmap at its own aspect, anchored top-left in its animated slot (held size, so no per-frame pulse). */
    private void drawAnchored(Canvas c, WarriorsCompanionLayout.Slot s, Bitmap b, float k, long now) {
        float a = alpha * s.alpha(now);
        if (a <= VIS_EPS || k <= 0f || b == null || b.isRecycled()) return;
        // The stream's rect grows and shrinks at its left and around its row (the marker's glow); its right edge is the game
        // screen's. Anchored right and on the row's centre, a narrower frame does not jump toward the middle.
        float r = s.right(now), cy = (s.top(now) + s.bottom(now)) * 0.5f, bw = b.getWidth() * k, bh = b.getHeight() * k;
        dstF.set(r - bw, cy - bh * 0.5f, r, cy + bh * 0.5f);
        drawImage(c, b, a);
    }

    /** Each visible content cluster of the left HUD, cropped to its held bounds, in its animated slot. */
    /**
     * Each left-HUD source family from its own atlas band. The slot was fitted to the family's held rect; this
     * frame's rect sits inside it, so it is drawn at the same scale and offset within the slot.
     */
    private void drawLiveLeftHud(Canvas c, long now) {
        Bitmap b = lastLeftHud;
        if (b == null || b.isRecycled() || lastLeftHudParts == null) return;
        WarriorsCompanionLayout.ClusterHold h = scene.clusters;
        for (int i = 0; i < WarriorsCompanionLayout.MAX_CLUSTERS; i++) {
            WarriorsCompanionLayout.Slot s = scene.hudParts[i];
            float a = alpha * s.alpha(now);
            if (a <= VIS_EPS || h.width(i) <= 0f || h.height(i) <= 0f) continue;
            float cw = h.curRight(i) - h.curLeft(i), ch = h.curBottom(i) - h.curTop(i);
            int at = h.atlasTop(i);
            if (cw <= 0f || ch <= 0f || at < 0 || at >= b.getHeight()) continue;
            srcRect.set(0, at, Math.min(b.getWidth(), Math.round(cw)), Math.min(b.getHeight(), at + Math.round(ch)));
            float sx = (s.right(now) - s.left(now)) / h.width(i), sy = (s.bottom(now) - s.top(now)) / h.height(i);
            float l = s.left(now) + (h.curLeft(i) - h.left(i)) * sx, t = s.top(now) + (h.curTop(i) - h.top(i)) * sy;
            dstF.set(l, t, l + cw * sx, t + ch * sy);
            imgPaint.setAlpha(Math.round(255f * a));
            c.drawBitmap(b, srcRect, dstF, imgPaint);
            imgPaint.setAlpha(255);
        }
    }

    private void drawLivePickup(Canvas c, long now) {
        Bitmap items = pickup != null && !pickup.isRecycled() ? pickup : null;
        Bitmap wallet = currency != null && !currency.isRecycled() ? currency : null;
        if (items == null && wallet == null) return;
        int width = Math.max(items == null ? 0 : items.getWidth(), wallet == null ? 0 : wallet.getWidth());
        int height = (items == null ? 0 : items.getHeight()) + (wallet == null ? 0 : wallet.getHeight());
        int gap = items != null && wallet != null ? 8 : 0;
        height += gap;
        float left = WarriorsCompanionLayout.HUD_LEFT;
        float columnRight = WarriorsCompanionLayout.hudColumnRight();
        float bestScale = 0f, bestY = 0f;
        int parts = scene.hudParts.length;
        // Try the top of the column and the space immediately below each visible panel.
        for (int i = -1; i <= parts + 1; i++) {
            WarriorsCompanionLayout.Slot after = i < 0 ? null
                    : i < parts ? scene.hudParts[i] : i == parts ? scene.obj : scene.map;
            if (after != null && after.alpha(now) <= VIS_EPS) continue;
            float y = after == null ? WarriorsCompanionLayout.HUD_TOP : after.bottom(now) + 12f;
            float room = WarriorsCompanionLayout.HUD_BOTTOM - y;
            float scale = Math.min(1.2f, Math.min((columnRight - left) / width, room / height));
            for (int j = 0; j <= parts + 1 && scale > bestScale; j++) {
                WarriorsCompanionLayout.Slot obstacle = j < parts ? scene.hudParts[j]
                        : j == parts ? scene.obj : scene.map;
                if (obstacle.alpha(now) <= VIS_EPS || obstacle.bottom(now) + 8f <= y) continue;
                float fitAbove = (obstacle.top(now) - y - 8f) / height;
                float fitBeside = (obstacle.left(now) - left - 8f) / width;
                scale = Math.min(scale, Math.max(fitAbove, fitBeside));
            }
            if (scale > bestScale) {
                bestScale = scale;
                bestY = y;
            }
        }
        if (bestScale <= 0f) return;
        if (items != null) {
            dstF.set(left, bestY, left + items.getWidth() * bestScale, bestY + items.getHeight() * bestScale);
            drawImage(c, items, alpha);
            bestY += (items.getHeight() + gap) * bestScale;
        }
        if (wallet != null) {
            dstF.set(left, bestY, left + wallet.getWidth() * bestScale, bestY + wallet.getHeight() * bestScale);
            drawImage(c, wallet, alpha);
        }
    }

    private void drawLiveObjective(Canvas c, long now) {
        drawAnchored(c, scene.obj, lastObjective, scene.objectiveDrawScale(now), now);
    }

    private void drawLiveMinimap(Canvas c, long now) {
        WarriorsCompanionLayout.Slot s = scene.map;
        float a = alpha * s.alpha(now);
        Bitmap b = lastMinimap;
        if (a <= VIS_EPS || b == null || b.isRecycled()) return;
        float l = s.left(now), t = s.top(now), r = s.right(now), bt = s.bottom(now);
        float cx = (l + r) * 0.5f, cy = (t + bt) * 0.5f, rad = Math.min(r - l, bt - t) * 0.5f;
        p.setStyle(Paint.Style.FILL);
        p.setColor(fade(0xFF000000, a));
        c.drawCircle(cx, cy, rad, p);
        c.save();
        clipPath.reset();
        clipPath.addCircle(cx, cy, rad - WarriorsCompanionLayout.MAP_RING, Path.Direction.CW);
        c.clipPath(clipPath);
        dstF.set(cx - rad, cy - rad, cx + rad, cy + rad);
        drawImage(c, b, a);
        c.restore();
        p.setStyle(Paint.Style.STROKE);
        p.setStrokeWidth(WarriorsCompanionLayout.MAP_RING);
        p.setColor(fade(WarriorsCompanionLayout.MAP_RING_COLOR, a));
        c.drawCircle(cx, cy, rad, p);
        // The callout has its own alpha and sits outside the map clip.
        if (mapAlert != null && !mapAlert.isRecycled()) {
            float width = Math.min(rad * 1.12f, mapAlert.getWidth() * 1.35f);
            float height = width * mapAlert.getHeight() / mapAlert.getWidth();
            float y = mapAlertTop ? t : bt - height;
            dstF.set(l, y, l + width, y + height);
            drawImage(c, mapAlert, a);
        }
    }

    private void drawStatusTab(Canvas c, WarriorsCompanionModel m) {
        drawStatusTelemetry(c, m);
        drawStatusSettings(c, m);
    }

    private void drawStatusTelemetry(Canvas c, WarriorsCompanionModel m) {
        float x = WarriorsCompanionLayout.ST_X;
        String fpsStr = m.fps > 0.5f ? String.format(Locale.ROOT, "%.1f", m.fps) : "—";
        float low1 = m.fpsOnePercentLow();
        String lowStr = low1 > 0.5f ? String.format(Locale.ROOT, "%.1f", low1) : "—";
        String msStr = m.frameMs > 0.1f ? String.format(Locale.ROOT, "%.1f ms", m.frameMs) : "—";
        drawText(c, fpsStr + " FPS", x, WarriorsCompanionLayout.ST_FPS_Y, 44f, 0xFFE9E5D5, true, Paint.Align.LEFT);
        drawText(c, lowStr + "  ·  " + msStr, x, WarriorsCompanionLayout.ST_SUB_Y, 18f, m.secondaryColor(), true, Paint.Align.LEFT);
        drawFpsGraph(c, m, x, WarriorsCompanionLayout.ST_GRAPH_Y, WarriorsCompanionLayout.ST_GRAPH_W, WarriorsCompanionLayout.ST_GRAPH_H);
        float y = WarriorsCompanionLayout.ST_DEV_Y;
        if (m.devBuildTag != null && !m.devBuildTag.isEmpty()) {
            drawText(c, m.devBuildTag, x, y, 18f, m.secondaryColor(), true, Paint.Align.LEFT);
            y += 30f;
        }
        if (m.devOverlayText != null && !m.devOverlayText.isEmpty()) {
            String[] lines = m.devOverlayText.split("\n");
            for (int i = 0; i < Math.min(lines.length, WarriorsCompanionLayout.ST_DEV_LINES); i++) {
                drawText(c, lines[i].trim(), x, y, 18f, 0xFFE9E5D5, false, Paint.Align.LEFT);
                y += WarriorsCompanionLayout.ST_LINE;
            }
        }
        String saveAge = m.lastSaveAgeS >= 0 ? ("  ·  " + m.lastSaveAgeS + "s") : "";
        String saveFooter = m.saveFileName() + "  ·  " + m.saveCommits + saveAge;
        drawText(c, saveFooter, x, WarriorsCompanionLayout.ST_FOOTER_Y, 17f, m.secondaryColor(), false, Paint.Align.LEFT);
    }

    private void drawFpsGraph(Canvas c, WarriorsCompanionModel m, float gx, float gy, float gw, float gh) {
        p.setStyle(Paint.Style.STROKE);
        p.setStrokeWidth(1f);
        p.setColor(fade(0x335CE6C4, alpha));
        c.drawLine(gx, gy, gx + gw, gy, p);
        c.drawLine(gx, gy + gh * 0.5f, gx + gw, gy + gh * 0.5f, p);
        drawText(c, "60", gx + 4f, gy + 18f, 14f, 0xFF6B7F7D, false, Paint.Align.LEFT);
        drawText(c, "30", gx + 4f, gy + gh * 0.5f - 6f, 14f, 0xFF6B7F7D, false, Paint.Align.LEFT);
        if (m.fpsHistCount < 2) return;
        p.setStyle(Paint.Style.STROKE);
        p.setColor(fade(m.primaryColor(), alpha));
        p.setStrokeWidth(3f);
        int start = (m.fpsHistHead + WarriorsCompanionModel.FPS_CAP - m.fpsHistCount) % WarriorsCompanionModel.FPS_CAP;
        float px = 0f, py = 0f;
        for (int i = 0; i < m.fpsHistCount; i++) {
            float v = Math.max(0f, Math.min(60f, m.fpsHist[(start + i) % WarriorsCompanionModel.FPS_CAP]));
            float sx = gx + (i * gw) / Math.max(1, WarriorsCompanionModel.FPS_CAP - 1);
            float sy = gy + gh - (v / 60f) * gh;
            if (i > 0) c.drawLine(px, py, sx, sy, p);
            px = sx; py = sy;
        }
    }

    private void drawStatusSettings(Canvas c, WarriorsCompanionModel m) {
        drawSettingRow(c, m, 0, "Corner HUD", m.devOnStatus ? "ON" : "TOP", m.devOnStatus);
        drawSettingRow(c, m, 1, "Stick Lights", m.stickLights ? "ON" : "OFF", m.stickLights);
        drawSettingRow(c, m, 2, "Stick Brightness", m.stickLights ? m.stickSyncLabel() : "OFF",
                m.stickLights && m.stickSync);
        drawSettingRow(c, m, 3, "Cutscene Dim", m.autoDim ? "ON" : "OFF", m.autoDim);
        drawSettingRow(c, m, 4, "Minimap Layer", m.rtCandLabel(), m.minimapCandCount > 0);
        drawSettingRow(c, m, 5, "Rescan Assets", "", false);
        drawSettingRow(c, m, 6, "Clear Assets", "", false);
        drawSettingRow(c, m, 7, "Minimap", m.streamModeLabel(WarriorsCompanionModel.STREAM_MINIMAP), m.onSecond(WarriorsCompanionModel.STREAM_MINIMAP));
        drawSettingRow(c, m, 8, "Objective", m.streamModeLabel(WarriorsCompanionModel.STREAM_OBJECTIVE), m.onSecond(WarriorsCompanionModel.STREAM_OBJECTIVE));
        drawSettingRow(c, m, 9, "HUD Column", m.streamModeLabel(WarriorsCompanionModel.STREAM_HUD), m.onSecond(WarriorsCompanionModel.STREAM_HUD));
    }

    private void drawSettingRow(
        Canvas c, WarriorsCompanionModel m, int row, String label, String val, boolean active) {
        float y = WarriorsCompanionLayout.rowTop(row);
        drawDiamond(c, WarriorsCompanionLayout.ROW_DIAMOND_X, y + WarriorsCompanionLayout.ROW_MID, 7f, active ? m.primaryColor() : 0x665CE6C4, active);
        drawText(c, label, WarriorsCompanionLayout.ROW_LABEL_X, y + WarriorsCompanionLayout.ROW_BASELINE, 20f, 0xFFE9E5D5, true, Paint.Align.LEFT);
        if (val != null && !val.isEmpty()) {
            drawText(c, val, WarriorsCompanionLayout.ROW_X1, y + WarriorsCompanionLayout.ROW_BASELINE, 18f,
                    active ? m.primaryColor() : m.secondaryColor(), true, Paint.Align.RIGHT);
        }
        p.setStyle(Paint.Style.STROKE);
        p.setStrokeWidth(1f);
        p.setColor(fade(0x285CE6C4, alpha));
        c.drawLine(WarriorsCompanionLayout.ROW_X0, y + WarriorsCompanionLayout.ROW_RULE,
                WarriorsCompanionLayout.ROW_X1, y + WarriorsCompanionLayout.ROW_RULE, p);
    }

    private void drawDimVeil(Canvas c, Bitmap glyph, float d) {
        p.setStyle(Paint.Style.FILL);
        p.setColor(fade(0xDC000000, d));
        c.drawRect(-BLEED, -BLEED, LOGIC_W + BLEED, LOGIC_H + BLEED, p);
        if (glyph != null && !glyph.isRecycled()) {
            dstRect.set(536, 456, 704, 624);
            glyphDimPaint.setAlpha(Math.round(255f * d));
            c.drawBitmap(glyph, null, dstRect, glyphDimPaint);
            glyphDimPaint.setAlpha(255);
        }
    }

    private void drawDiamond(Canvas c, float cx, float cy, float r, int col, boolean filled) {
        diamondPath.reset();
        diamondPath.moveTo(cx, cy - r);
        diamondPath.lineTo(cx + r, cy);
        diamondPath.lineTo(cx, cy + r);
        diamondPath.lineTo(cx - r, cy);
        diamondPath.close();
        p.setStyle(filled ? Paint.Style.FILL : Paint.Style.STROKE);
        p.setStrokeWidth(1.5f);
        p.setColor(fade(col, alpha));
        c.drawPath(diamondPath, p);
    }

    private void drawText(Canvas c, String s, float x, float y, float sp, int col, boolean bold, Paint.Align align) {
        if (s == null || s.isEmpty()) return;
        p.setStyle(Paint.Style.FILL);
        p.setColor(fade(col, alpha));
        p.setTextSize(sp);
        p.setTextAlign(align);
        p.setTypeface(bold ? Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD) : Typeface.SANS_SERIF);
        c.drawText(s, x, y, p);
    }
}
