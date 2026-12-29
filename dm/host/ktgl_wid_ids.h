#pragma once
/* Single source of truth for KTGL widget IDs and second-screen routing destinations. */

enum {
    KTGL_WID_NONE         = 0,
    KTGL_WID_HEARTS       = 1,
    KTGL_WID_GAUGE        = 2,
    KTGL_WID_BATTERIES    = 3,
    KTGL_WID_BTN_GUIDE    = 4,
    KTGL_WID_OBJECTIVE    = 5,
    KTGL_WID_MINIMAP      = 6,
    KTGL_WID_LEFT_OTHER   = 7,
    KTGL_WID_SPEECH       = 8,
    KTGL_WID_COMBO        = 9,
    KTGL_WID_WORLD_MARKER = 10,
    KTGL_WID_MENU         = 11,
    KTGL_WID_ALLIES       = 12,
    KTGL_WID_KO_COUNT     = 13,
    KTGL_WID_ITEMS        = 14,
    KTGL_WID_COUNT        = 15,
    /* AoI-only subparts inherit the minimap destination, outside the override table. */
    KTGL_WID_MM_LABEL     = KTGL_WID_COUNT,
    KTGL_WID_MM_LINK      = KTGL_WID_COUNT + 1,
    KTGL_WID_PICKUP       = KTGL_WID_MM_LINK + 1,
    KTGL_WID_CURRENCY     = KTGL_WID_PICKUP + 1,
    KTGL_WID_ESCORT_HP    = KTGL_WID_CURRENCY + 1,
    /* AoI flight HUD: ZL/ZR weapon panels, the gear level icons and the sky key guide. */
    KTGL_WID_AIR          = KTGL_WID_ESCORT_HP + 1,
    KTGL_WID_GEAR         = KTGL_WID_AIR + 1,
    KTGL_WID_AIR_KEYS     = KTGL_WID_GEAR + 1,
    /* AoI new-mission banner: shown briefly on the game screen, never captured. */
    KTGL_WID_BANNER       = KTGL_WID_AIR_KEYS + 1,
    KTGL_WID_BALLOON      = KTGL_WID_BANNER + 1,
    KTGL_WID_LAST         = KTGL_WID_BALLOON,
    KTGL_WID_FLAG_BG      = 0x80
};

enum {
    KTGL_DEST_FALLBACK = 0,
    KTGL_DEST_TOP      = 1,
    KTGL_DEST_MM       = 2,
    KTGL_DEST_OBJ      = 3,
    KTGL_DEST_LHUD     = 4,
    KTGL_DEST_HIDE     = 5
};
