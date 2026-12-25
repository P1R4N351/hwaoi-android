// SPDX-License-Identifier: MIT
package dev.nxnative.android;

import android.content.Context;
import android.graphics.Bitmap;
import android.hardware.display.DeviceProductInfo;
import android.hardware.display.DisplayManager;
import android.os.Handler;
import android.os.SystemClock;
import android.util.Log;
import android.view.Display;
import android.view.Gravity;
import android.view.View;
import android.widget.FrameLayout;
import java.io.File;
import java.nio.ByteBuffer;

/**
 * Coordinates the Warriors second-screen Presentation (AYN Thor Display 4 via PnP match),
 * native Vulkan offscreen minimap RT streaming, runtime BYOG asset harvesting,
 * Display 0 dev-HUD migration, and opt-in single-screen drawer fallback.
 */
final class WarriorsCompanionController implements DisplayManager.DisplayListener {
    static final String AOC_TITLE_ID = "01002B00111A2000";
    static final String AOI_TITLE_ID = "04003F40232DE000";
    private static final String TAG = "WarriorsCompanion";
    private static final long POLL_MS = 50L;
    private static final int MINIMAP_MAX_BYTES = 768 * 768 * 4;
    private static final int OBJ_MAX_BYTES = 1152 * 288 * 4;
    private static final int LHUD_MAX_W = 1024, LHUD_MAX_H = 1440, LHUD_MAX_BYTES = LHUD_MAX_W * LHUD_MAX_H * 4;

    private final GameActivity activity;
    private final FrameLayout rootView;
    private final Handler ui;
    private final String titleId;
    private final DisplayManager dm;
    private final WarriorsCompanionModel model = new WarriorsCompanionModel();
    private final WarriorsAssetHarvester art = new WarriorsAssetHarvester();
    private final int displayMode;
    private final int[] ints = new int[WarriorsCompanionModel.DETAIL_INTS];
    private final float[] flts = new float[WarriorsCompanionModel.DETAIL_FLOATS];
    private final byte[] minimapBytes = new byte[MINIMAP_MAX_BYTES];
    private final int[] minimapMeta = new int[5];
    private final byte[] objBytes = new byte[OBJ_MAX_BYTES];
    private final byte[] objCropBytes = new byte[OBJ_MAX_BYTES];
    private final int[] objMeta = new int[4];
    private final byte[] lhudBytes = new byte[LHUD_MAX_BYTES];
    private final int[] lhudMeta = new int[4];
    private final int[] lhudParts = new int[WarriorsCompanionLayout.PARTS_MAX];

    private WarriorsCompanionPresentation presentation;
    private WarriorsCompanionView presView, drawerView;
    private final byte[] alertBytes = new byte[640 * 256 * 4];
    private final int[] alertMeta = new int[5];
    private Bitmap alertBmp, pickupBmp, currencyBmp;
    private static final int PICKUP_MAX_W = 1024, PICKUP_MAX_H = 384;
    private final byte[] pickupBytes = new byte[PICKUP_MAX_W * PICKUP_MAX_H * 4];
    private final int[] pickupMeta = new int[4];
    private static final int FLY_MAX_BYTES = 1920 * 384 * 4;
    private static final int[][] FLY_MAX = {{1600, 192}, {384, 256}, {1024, 128}, {1280, 320}, {1920, 384}};
    private final byte[] flyBytes = new byte[FLY_MAX_BYTES];
    private final int[][] flyMeta = new int[WarriorsCompanionLayout.FLY_STREAMS][4];
    private final Bitmap[] flyBmp = new Bitmap[WarriorsCompanionLayout.FLY_STREAMS];
    private static final int CURRENCY_MAX_W = 640, CURRENCY_MAX_H = 128;
    private final byte[] currencyBytes = new byte[CURRENCY_MAX_W * CURRENCY_MAX_H * 4];
    private final int[] currencyMeta = new int[4];
    private Bitmap minimapBmp, objBmp, lhudBmp;
    private int presDisplayId = -1, lastPublishedTab = -1;
    private boolean started, resumed, closed, drawerOpen, artInitialized;

    private final Runnable pollTask = new Runnable() {
        @Override public void run() {
            if (closed || !resumed || !anyVisible()) return;
            refreshNow();
            ui.postDelayed(this, POLL_MS);
        }
    };

    static boolean supports(String gameId) {
        return AOI_TITLE_ID.equals(gameId);
    }

    static WarriorsCompanionController create(
        GameActivity activity, FrameLayout rootView, Handler ui, String gameId, int displayMode) {
        if (!supports(gameId)) return null;
        return new WarriorsCompanionController(activity, rootView, ui, gameId, displayMode);
    }

    private WarriorsCompanionController(
        GameActivity activity, FrameLayout rootView, Handler ui, String titleId, int displayMode) {
        this.activity = activity;
        this.rootView = rootView;
        this.ui = ui;
        this.titleId = titleId;
        this.displayMode = displayMode;
        this.model.gameKind = AOC_TITLE_ID.equals(titleId)
                ? WarriorsCompanionModel.GAME_AOC : WarriorsCompanionModel.GAME_AOI;
        this.model.devOnStatus = Prefs.overlayOnSecondScreen(activity);
        this.model.stickLights = Prefs.bifrost(activity, titleId);
        this.model.stickSync = Prefs.bifrostScreenSync(activity);
        BifrostBridge.setEnabled(this.model.stickLights);
        this.drawerOpen = Prefs.companionDrawer(activity, titleId);
        for (int i = 0; i < WarriorsCompanionModel.STREAM_COUNT; i++) {
            int mode = Prefs.companionStreamMode(activity, titleId, i);
            this.model.streamMode[i] = mode >= 0 && mode <= WarriorsCompanionModel.ON_NEITHER ? mode : 0;
        }
        this.dm = displayMode == 0 ? null : (DisplayManager) activity.getSystemService(Context.DISPLAY_SERVICE);
        if (this.dm != null) this.dm.registerDisplayListener(this, ui);
        ensurePresentation();
        applyDrawerVisibility();
    }

    boolean isSecondaryActive() { return presentation != null && started && !closed; }

    void setDevOverlay(String buildTag, String overlayText, boolean movedToStatus) {
        model.devBuildTag = buildTag != null ? buildTag : "";
        model.devOverlayText = overlayText != null ? overlayText : "";
        model.devOnStatus = movedToStatus;
    }

    private void onArtUpdated() {
        syncArtFlags();
        invalidateViews();
    }

    private void syncArtFlags() {
        model.hasBackdrop = art.backdrop() != null;
        model.hasFilter = art.filter() != null;
        model.hasGlyph = art.glyph() != null;
        model.hasBorders = art.borderFrieze() != null && art.borderEdge() != null && art.borderSide() != null;
        model.hasLiveMinimap = art.minimap() != null;
        model.hasLiveObjective = art.objective() != null;
        model.hasLiveLeftHud = art.leftHud() != null;
        model.assetSource = art.source();
    }

    private WarriorsCompanionView.Actions makeActions() {
        return new WarriorsCompanionView.Actions() {
            @Override public void onTabSelected(int tab) { handleTabSelected(); }
            @Override public void onToggleDevOnStatus() { toggleDevOnStatus(); }
            @Override public void onToggleStickLights() { toggleStickLights(); }
            @Override public void onToggleStickSync() { toggleStickSync(); }
            @Override public void onCycleRt() { cycleRt(); }
            @Override public void onRescanArt() { rescanArt(); }
            @Override public void onClearArt() { art.clearCache(activity); onArtUpdated(); }
            @Override public void onCycleStream(int stream) { cycleStream(stream); }
            @Override public void onTouchPulse() { BifrostBridge.touched(); }
        };
    }

    private void handleTabSelected() {
        Native.companionMinimapEnable(minimapWantActive());
        syncPublishedTab();
        refreshNow();
    }

    private void toggleDevOnStatus() {
        boolean next = !Prefs.overlayOnSecondScreen(activity);
        Prefs.overlayOnSecondScreen(activity, next);
        model.devOnStatus = next;
        invalidateViews();
    }

    private void toggleStickLights() {
        boolean next = !Prefs.bifrost(activity, titleId);
        Prefs.bifrost(activity, titleId, next);
        BifrostBridge.setEnabled(next);
        model.stickLights = next;
        invalidateViews();
    }

    private void toggleStickSync() {
        boolean next = !Prefs.bifrostScreenSync(activity);
        Prefs.bifrostScreenSync(activity, next);
        BifrostBridge.syncScreenBrightness = next;
        model.stickSync = next;
        invalidateViews();
    }

    private void cycleStream(int stream) {
        if (stream < 0 || stream >= WarriorsCompanionModel.STREAM_COUNT) return;
        int next = WarriorsCompanionModel.nextStreamMode(model.streamMode[stream]);
        Prefs.companionStreamMode(activity, titleId, stream, next);
        model.streamMode[stream] = next;
        streamModesPushed = false;
        invalidateViews();
    }

    /** Tells the native capture where each module goes; cheap, and repeated only after a change. */
    private void pushStreamModes() {
        if (streamModesPushed) return;
        for (int i = 0; i < WarriorsCompanionModel.STREAM_COUNT; i++) Native.companionStreamMode(i, model.streamMode[i]);
        streamModesPushed = true;
    }

    private boolean streamModesPushed;

    private void cycleRt() {
        model.minimapCandIdx = Native.companionMinimapCycle();
        minimapMeta[2] = 0;
        refreshNow();
    }

    private void rescanArt() {
        art.harvestFromGameDirsAsync(activity, harvestDirs(), model.gameKind, this::onArtUpdated);
    }

    private void syncPublishedTab() {
        int tab = model.activeTab();
        if (tab != lastPublishedTab) {
            lastPublishedTab = tab;
            Native.companionSetPage(tab);
        }
    }

    private static String mainPnp(DisplayManager dm) {
        Display main = dm.getDisplay(Display.DEFAULT_DISPLAY);
        DeviceProductInfo info = main == null ? null : main.getDeviceProductInfo();
        return info == null ? null : info.getManufacturerPnpId();
    }

    private Display selectSecondaryDisplay() {
        if (dm == null) return null;
        Display own = activity.getDisplay();
        Display[] all = dm.getDisplays(DisplayManager.DISPLAY_CATEGORY_PRESENTATION);
        if (all == null || all.length == 0) return null;
        CompanionDisplay.Screen[] screens = new CompanionDisplay.Screen[all.length];
        for (int i = 0; i < all.length; i++) {
            Display d = all[i];
            DeviceProductInfo info = d.getDeviceProductInfo();
            boolean usable = d.isValid() && (d.getFlags() & Display.FLAG_PRIVATE) == 0
                    && (own == null || d.getDisplayId() != own.getDisplayId());
            screens[i] = new CompanionDisplay.Screen(
                    d.getDisplayId(), usable,
                    info == null ? CompanionDisplay.NO_INFO : info.getConnectionToSinkType(),
                    info == null ? null : info.getManufacturerPnpId());
        }
        boolean allowExt = displayMode == 2;
        int chosen = CompanionDisplay.select(screens, mainPnp(dm), allowExt);
        for (Display d : all) if (d.getDisplayId() == chosen) return d;
        return null;
    }

    private void ensurePresentation() {
        if (closed || activity.isFinishing() || activity.isDestroyed()) return;
        Display target = selectSecondaryDisplay();
        if (target == null) { dismissPresentation(); return; }
        if (presentation != null && target.getDisplayId() == presDisplayId) return;
        dismissPresentation();
        try {
            WarriorsCompanionPresentation p = new WarriorsCompanionPresentation(activity, target, model, art, makeActions());
            p.setOnDismissListener(dlg -> {
                if (presentation == p) {
                    presentation = null;
                    presView = null;
                    presDisplayId = -1;
                    schedulePoll();
                }
            });
            p.show();
            presentation = p;
            presView = p.companionView();
            presDisplayId = target.getDisplayId();
            android.graphics.Point sz = new android.graphics.Point();
            target.getRealSize(sz);
            Log.i(TAG, "presentation attached displayId=" + presDisplayId + " (" + sz.x + "x" + sz.y + ")");
        } catch (RuntimeException e) {
            Log.w(TAG, "presentation attach failed: " + e.getMessage());
            dismissPresentation();
        }
    }

    private void dismissPresentation() {
        WarriorsCompanionPresentation prev = presentation;
        presentation = null;
        presView = null;
        presDisplayId = -1;
        if (prev != null) {
            try { prev.setOnDismissListener(null); prev.dismiss(); } catch (RuntimeException ignored) {}
        }
    }

    private void applyDrawerVisibility() {
        if (drawerOpen) {
            if (drawerView == null && rootView != null) {
                drawerView = new WarriorsCompanionView(activity, model, art, makeActions());
                int rootW = rootView.getWidth() > 0 ? rootView.getWidth()
                        : activity.getResources().getDisplayMetrics().widthPixels;
                int dw = Math.max(460, Math.round(rootW * 0.48f));
                FrameLayout.LayoutParams lp = new FrameLayout.LayoutParams(
                        dw, FrameLayout.LayoutParams.MATCH_PARENT, Gravity.START);
                View panel = activity.panelView();
                int idx = panel != null ? Math.max(0, rootView.indexOfChild(panel)) : rootView.getChildCount();
                rootView.addView(drawerView, idx, lp);
            }
            if (drawerView != null) drawerView.setVisibility(View.VISIBLE);
        } else if (drawerView != null) {
            drawerView.setVisibility(View.GONE);
        }
        schedulePoll();
    }

    void setDrawerOpen(boolean on) {
        drawerOpen = on;
        Prefs.companionDrawer(activity, titleId, on);
        applyDrawerVisibility();
        if (on) refreshNow();
    }

    boolean isDrawerOpen() { return drawerOpen; }

    private boolean anyVisible() { return (presentation != null && started) || drawerOpen; }

    private void schedulePoll() {
        ui.removeCallbacks(pollTask);
        if (!closed && resumed && anyVisible()) {
            ui.post(pollTask);
        } else {
            Native.companionMinimapEnable(false);
        }
    }

    private void invalidateViews() {
        if (presView != null) presView.invalidate();
        if (drawerView != null && drawerOpen) drawerView.invalidate();
    }

    private void refreshNow() {
        if (closed || !resumed || !anyVisible()) return;
        if (!artInitialized) {
            artInitialized = true;
            art.loadCached(activity);
            if (!art.hasAllPadArt()) rescanArt();
        }
        long now = SystemClock.elapsedRealtime();
        String text = Native.companionDetail(ints, flts);
        if (text != null) model.update(ints, flts, text, now);
        else model.updateOrbit(now);
        model.stickLights = BifrostBridge.enabled;
        model.stickSync = BifrostBridge.syncScreenBrightness;
        model.screenBrightnessPct = BifrostBridge.lastScreenPct;
        model.devOnStatus = Prefs.overlayOnSecondScreen(activity);
        if (minimapWantActive()) {
            Native.companionMinimapEnable(true);
            pushStreamModes();
            if (model.onSecond(WarriorsCompanionModel.STREAM_MINIMAP)) pollMinimapStream();
            else { minimapMeta[2] = 0; art.setMinimap(null); clearMapAlert(); }
            if (model.onSecond(WarriorsCompanionModel.STREAM_OBJECTIVE)) pollObjectiveStream();
            else { objMeta[2] = 0; art.setObjective(null); }
            if (model.onSecond(WarriorsCompanionModel.STREAM_HUD)) {
                pollLeftHudStream();
                pollPickupStream();
                pollCurrencyStream();
                pollFlyStreams();
            }
            else { lhudMeta[2] = 0; art.setLeftHud(null); clearPickup(); }
        } else {
            Native.companionMinimapEnable(false);
            minimapMeta[2] = 0; objMeta[2] = 0; lhudMeta[2] = 0;
            art.setMinimap(null); clearMapAlert();
            art.setObjective(null);
            art.setLeftHud(null);
            clearPickup();
        }
        syncArtFlags();
        syncPublishedTab();
        invalidateViews();
    }

    void onStart() {
        started = true;
        ensurePresentation();
        if (presentation != null) {
            try { presentation.show(); } catch (RuntimeException ignored) { dismissPresentation(); }
        }
        schedulePoll();
    }

    private void clearMapAlert() {
        alertMeta[2] = 0;
        art.setMapAlert(null, false);
    }

    private void pollMapAlert() {
        int got = Native.companionMapAlert(alertBytes, alertMeta);
        int w = alertMeta[0], h = alertMeta[1];
        if (alertMeta[3] == 0 || w <= 0 || w > 640 || h <= 0 || h > 256) {
            clearMapAlert();
        } else if (got == 1) {
            if (alertBmp == null || alertBmp.getWidth() != w || alertBmp.getHeight() != h)
                alertBmp = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
            alertBmp.copyPixelsFromBuffer(ByteBuffer.wrap(alertBytes, 0, w * h * 4));
            art.setMapAlert(alertBmp, alertMeta[4] != 0);
        }
    }

    private void pollMinimapStream() {
        int got = Native.companionMinimap(minimapBytes, minimapMeta);
        int rw = minimapMeta[0], rh = minimapMeta[1];
        model.minimapW = rw;
        model.minimapH = rh;
        model.minimapCandCount = minimapMeta[3];
        model.minimapCandIdx = minimapMeta[4];
        if (got == 1 && rw > 0 && rw <= 768 && rh > 0 && rh <= 768 && rw * rh * 4 <= minimapBytes.length) {
            if (minimapBmp == null || minimapBmp.getWidth() != rw || minimapBmp.getHeight() != rh) {
                minimapBmp = Bitmap.createBitmap(rw, rh, Bitmap.Config.ARGB_8888);
            }
            minimapBmp.copyPixelsFromBuffer(ByteBuffer.wrap(minimapBytes, 0, rw * rh * 4));
            art.setMinimap(minimapBmp);
        } else if (rw <= 0 || rh <= 0) {
            minimapMeta[2] = 0;
            art.setMinimap(null); clearMapAlert();
        }
        if (art.minimap() != null) pollMapAlert();
    }

    private void pollObjectiveStream() {
        int got = Native.companionObjective(objBytes, objMeta);
        int ow = objMeta[0], oh = objMeta[1], active = objMeta[3];
        model.objectiveW = ow;
        model.objectiveH = oh;
        if (active == 0) {
            objMeta[2] = 0;
            art.setObjective(null);
        } else if (got == 1 && ow > 0 && ow <= 1152 && oh > 0 && oh <= 288 && ow * oh * 4 <= objBytes.length) {
            art.setObjective(cropObjective(objBytes, ow, oh));
        }
    }

    private void clearPickup() {
        pickupMeta[2] = 0;
        art.setPickup(null);
        currencyMeta[2] = 0;
        art.setCurrency(null);
        for (int k = 0; k < WarriorsCompanionLayout.FLY_STREAMS; k++) {
            flyMeta[k][2] = 0;
            art.setFly(k, null);
        }
    }

    /** Flight panels and dialogue: one native readback each, into its own bitmap. */
    private void pollFlyStreams() {
        for (int k = 0; k < WarriorsCompanionLayout.FLY_STREAMS; k++) {
            int[] meta = flyMeta[k];
            int got = Native.companionFly(k, flyBytes, meta);
            int w = meta[0], h = meta[1];
            if (meta[3] == 0 || w <= 0 || w > FLY_MAX[k][0] || h <= 0 || h > FLY_MAX[k][1] || w * h * 4 > flyBytes.length) {
                meta[2] = 0;
                art.setFly(k, null);
            } else if (got == 1) {
                if (flyBmp[k] == null || flyBmp[k].getWidth() != w || flyBmp[k].getHeight() != h)
                    flyBmp[k] = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
                flyBmp[k].copyPixelsFromBuffer(ByteBuffer.wrap(flyBytes, 0, w * h * 4));
                art.setFly(k, flyBmp[k]);
            }
        }
    }

    private void pollPickupStream() {
        int got = Native.companionPickup(pickupBytes, pickupMeta);
        int w = pickupMeta[0], h = pickupMeta[1];
        if (pickupMeta[3] == 0 || w <= 0 || w > PICKUP_MAX_W || h <= 0 || h > PICKUP_MAX_H) {
            pickupMeta[2] = 0;
            art.setPickup(null);
        } else if (got == 1) {
            if (pickupBmp == null || pickupBmp.getWidth() != w || pickupBmp.getHeight() != h)
                pickupBmp = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
            pickupBmp.copyPixelsFromBuffer(ByteBuffer.wrap(pickupBytes, 0, w * h * 4));
            art.setPickup(pickupBmp);
        }
    }

    private void pollCurrencyStream() {
        int got = Native.companionCurrency(currencyBytes, currencyMeta);
        int w = currencyMeta[0], h = currencyMeta[1];
        if (currencyMeta[3] == 0 || w <= 0 || w > CURRENCY_MAX_W || h <= 0 || h > CURRENCY_MAX_H) {
            currencyMeta[2] = 0;
            art.setCurrency(null);
        } else if (got == 1) {
            if (currencyBmp == null || currencyBmp.getWidth() != w || currencyBmp.getHeight() != h)
                currencyBmp = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
            currencyBmp.copyPixelsFromBuffer(ByteBuffer.wrap(currencyBytes, 0, w * h * 4));
            art.setCurrency(currencyBmp);
        }
    }

    private void pollLeftHudStream() {
        int got = Native.companionLeftHud(lhudBytes, lhudMeta);
        int lw = lhudMeta[0], lh = lhudMeta[1], active = lhudMeta[3];
        model.leftHudW = lw;
        model.leftHudH = lh;
        if (active == 0) {
            lhudMeta[2] = 0;
            art.setLeftHud(null);
        } else if (got == 1 && lw > 0 && lw <= LHUD_MAX_W && lh > 0 && lh <= LHUD_MAX_H && lw * lh * 4 <= lhudBytes.length) {
            int n = Native.companionLeftHudParts(lhudParts);
            if (lhudParts[0] != lhudMeta[2] || n <= 0) {   // the parts belong to a newer atlas: read both again next poll
                lhudMeta[2] = 0;
                return;
            }
            if (lhudBmp == null || lhudBmp.getWidth() != lw || lhudBmp.getHeight() != lh) {
                lhudBmp = Bitmap.createBitmap(lw, lh, Bitmap.Config.ARGB_8888);
            }
            lhudBmp.copyPixelsFromBuffer(ByteBuffer.wrap(lhudBytes, 0, lw * lh * 4));
            art.setLeftHudParts(java.util.Arrays.copyOf(lhudParts, 2 + 6 * n));
            art.setLeftHud(lhudBmp);
        }
    }

    private Bitmap cropObjective(byte[] rgba, int ow, int oh) {
        if (objBmp == null || objBmp.getWidth() != ow || objBmp.getHeight() != oh) {
            objBmp = Bitmap.createBitmap(ow, oh, Bitmap.Config.ARGB_8888);
        }
        int rowBytes = ow * 4;
        for (int y = 0; y < oh; y++) softenObjectiveRow(rgba, y * rowBytes, objCropBytes, y * rowBytes, ow, y, oh);
        objBmp.copyPixelsFromBuffer(ByteBuffer.wrap(objCropBytes, 0, ow * oh * 4));
        return objBmp;
    }

    private static void softenObjectiveRow(byte[] src, int sOff, byte[] dst, int dOff, int cw, int y, int oh) {
        int fy = y < 10 ? (y * 25) : (y >= oh - 10 ? ((oh - 1 - y) * 25) : 255);
        for (int x = 0; x < cw; x++) {
            int si = sOff + x * 4, di = dOff + x * 4;
            int a = src[si + 3] & 0xFF;
            if (a == 0) { dst[di] = 0; dst[di + 1] = 0; dst[di + 2] = 0; dst[di + 3] = 0; continue; }
            int r = src[si] & 0xFF, g = src[si + 1] & 0xFF, b = src[si + 2] & 0xFF;
            int mx = Math.max(r, Math.max(g, b));
            int na = mx < 24 ? ((a * 112) >> 8) : a;
            int fx = x < 16 ? (x * 16) : 255;
            int edge = Math.min(fx, fy);
            if (edge < 255) na = (na * edge) >> 8;
            if (na < a) { r = (r * na) / a; g = (g * na) / a; b = (b * na) / a; }
            dst[di] = (byte) r; dst[di + 1] = (byte) g; dst[di + 2] = (byte) b; dst[di + 3] = (byte) na;
        }
    }

    private boolean minimapWantActive() {
        return !closed && resumed && anyVisible() && model.inGame && !model.moviePlaying && !model.hostPaused;
    }

    private File[] harvestDirs() {
        String g = activity.getIntent() != null ? activity.getIntent().getStringExtra("game") : null;
        String p = activity.getIntent() != null ? activity.getIntent().getStringExtra("pack") : null;
        Nup.Ref ref = parseNupSafe(g);
        File nupFile = ref != null ? new File(ref.path) : null;
        File gd = g != null && !g.isEmpty() ? new File(g) : null;
        File parent = nupFile != null ? nupFile.getParentFile() : (gd != null ? gd.getParentFile() : null);
        return new File[] {
            nupFile,
            parent,
            gd != null && gd.isDirectory() ? new File(gd, "romfs") : null,
            gd,
            p != null && !p.isEmpty() ? new File(p) : null,
            AppStorage.pack(activity, titleId),
            activity.getExternalFilesDir(null),
            new File("/sdcard/Games/Switch 2"),
        };
    }

    private static Nup.Ref parseNupSafe(String spec) {
        if (spec == null || spec.isEmpty()) return null;
        try { return Nup.parse(spec); } catch (IllegalArgumentException ignored) { return null; }
    }

    void onResume() {
        resumed = true;
        Native.companionMinimapEnable(minimapWantActive());
        schedulePoll();
    }

    void onPause() {
        resumed = false;
        ui.removeCallbacks(pollTask);
        Native.companionMinimapEnable(false);
        Native.companionAbortSeq();
    }

    void onStop() {
        started = false;
        Native.companionMinimapEnable(false);
        if (presentation != null) {
            try { presentation.hide(); } catch (RuntimeException ignored) {}
        }
        schedulePoll();
    }

    void close() {
        if (closed) return;
        closed = true;
        resumed = false;
        started = false;
        ui.removeCallbacks(pollTask);
        Native.companionMinimapEnable(false);
        Native.companionAbortSeq();
        art.setMinimap(null); clearMapAlert();
        art.setObjective(null);
        art.setLeftHud(null);
        clearPickup();
        pickupBmp = null;
        currencyBmp = null;
        for (int k = 0; k < WarriorsCompanionLayout.FLY_STREAMS; k++) flyBmp[k] = null;
        alertBmp = null;
        minimapBmp = null;
        objBmp = null;
        lhudBmp = null;
        dismissPresentation();
        if (drawerView != null && rootView != null) {
            rootView.removeView(drawerView);
            drawerView = null;
        }
        if (dm != null) dm.unregisterDisplayListener(this);
    }

    @Override public void onDisplayAdded(int id) { ensurePresentation(); schedulePoll(); }
    @Override public void onDisplayRemoved(int id) { ensurePresentation(); schedulePoll(); }
    @Override public void onDisplayChanged(int id) { ensurePresentation(); schedulePoll(); }
}
