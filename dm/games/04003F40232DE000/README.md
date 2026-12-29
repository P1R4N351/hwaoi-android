# Hyrule Warriors: Age of Imprisonment (`04003F40232DE000`)

A Switch 2 game: update v196608, SDK 20.5.15 built for the Switch 2 (`Ounce`). Koei Tecmo's KTGL engine on NVN2, modules `main`, `subsdk0` (NintendoSDK_movie: VP9 movies) and `sdk`. **Plays on the Mac** from a new save through the first-run settings, the opening movies and cutscenes into the first field, where Zelda walks; the frame time's median is 16.6 ms there, with long frames every few frames on a 16 GB Mac ([Performance](#performance)). Battles have not been reached. No IPA has been built.

## What it needs

| Setting | Where | Why |
|---|---|---|
| `mem_reserve 0x270000000`, `app_pool 0x240000000` | [`game.tsv`](game.tsv) | Donkey Kong Bananza's 9 GB layout, as Pokopia's; not measured here. The NPDM declares no system resource |
| `pad_layout full` | `game.tsv` | the camera is on the right stick |

The rewritten modules take 62.5 MB, so the default `mem_used` (64 MB) covers them. The rewriter needs no cut for this build.

## Files

- One [NUP container](../../../docs/development.md#the-packing-script-in-detail) of 47 GB: the base game and update v196608, whose RomFS (46 GB, 2,174 files) is whole; `pack_nup.py` packs it without the base's. It carries no NACP or icon; its name record says "HWAoI", so the app takes the profile's name.
- RomFS: KTGL's RDB under `b6e28c40` (`root.rdb`, `system.rdb`, 1,922 `.fdata` files, `data/*.file` and per-language `data/*.file`), and 129 `.bin` archives under `ebc8c781`.

## Shaders

- 101,860 in [`shader_map.tsv`](shader_map.tsv) (101,644 from the RDB, 161 GLSLC outputs in `main`, 55 others), split in about 90 s ([KTGL on NVN2](../../../docs/reference/shaders.md#ktgl-on-nvn2-switch-2-glslc-outputs-and-ld_--li_-linkdata)). The runs here used a partial Mac library of the 15,344 keys asked from boot to the first field ([Building selected Mac shaders](../../../docs/development.md#building-selected-mac-shaders)): 11,451 of them at boot, as KTGL makes its programs up front. A full Mac build was estimated at 13 hours. [`shader_seen.tsv`](shader_seen.tsv) lists the 15,449 keys of the playtests' library (the first-run settings, the opening, the first field and the areas a 12-minute playtest reached), which [Building selected Mac shaders](../../../docs/development.md#building-selected-mac-shaders) builds alone: 11,451 of them took about 30 minutes here from an empty cache, the next 3,900 another 29.
- Resolved: vertex shader `cc679c7b4d3e703c` (Pokopia's too) and pixel shader `059a0a910ff87a26` stopped at an indexed read of c1 with the bank in the address register ([LDC with the bank in its address register](../../../docs/reference/shaders.md#ldc-with-the-bank-in-its-address-register-is), chain 316fb82e2f22). With it every shader of the playtests' list translates.
- Resolved: pixel shaders `02e49c189b769074` and `49241cf469c76830` stopped at the barrier moves around their warp shuffles ([Barrier moves around warp shuffles](../../../docs/reference/shaders.md#barrier-moves-around-warp-shuffles), chain 95ba69b5403e).
- The opening movie's frame is drawn by pixel shader `3aafef4169955790` from `main`; while it was missing from the library the movie stayed black under its "+ Skip" prompt. The movie needs no `tex_flush_upload`.

## Performance

- The first field, from boot: frame time p50 16.6 ms, p95 about 18 ms, p99 100–114 ms on an M6 Mac with 16 GB. Each frame takes 3–6 ms of GPU time; the long frames wait for Metal's submission queue.
- Resolved: about 10 fps (p50 100 ms) in the field. Each dedicated c1 constant block of the partial library was a Metal buffer of its own, and the residency set's 16,118 objects made every commit slow (Dedicated c1 constants as slices of a bank).
- Current (open): the Metal driver wires and unwires memory for each submission, 2.8 s of every 4 s in a Metal System Trace. The game's own GPU memory pool is a constant 4,655 MB (`main+0x19eb098`), with a second pool of 350 MB, and its GPU allocations total 7 GB; the 16 GB Mac had 9.7 GB wired system-wide and about 160 MB free. With fewer commits per frame (`DM_NVN_CUT=0`) p99 was 52–69 ms. A Mac with more memory has not been tried.

## Saves

- The save is one file, `DATA.BIN` (8 MB). A new save creates it at boot with its defaults (operation 0 of the game's file request routine, `main+0x1325be0`); every boot reads its header and three areas (operations 1, 6, 7 and 8).
- The game writes it at its autosave points (operation 2; four of its nine write requests come from the state machine of the save manager, a sequence the game creates only when it saves, `main+0x15463d4`). The opening and the first field reach none, so until then every boot starts at the first-run settings again. Checked: in a 12-minute playtest the game asked for no write and called no file or SDK function to save.
- The autosave icon in the lower right corner after confirming the first-run settings is not a write: the game makes no request and no SDK call while it shows.
- A save written at an autosave point and loaded again has not been seen yet.

## Driving it on the Mac

Run headless: `DM_WINDOW` set to anything, `0` too, opens a window, and a covered window takes the focus away (`oe focus state → 2`), which slows the display link to about once a second and holds `DM_CTL` screenshots. Shots of the 3840x2160 swap chain hold the 1920x1080 picture in its top-left quarter. From a new save: about 40 s to the settings screen, `A` (Next), `A` (Yes), `A` at the autosave notice, then the movies and cutscenes, `A` every 25 s or so; a tap of `Plus` does not skip. Zelda is in the field about 8 minutes after boot, and `LUp` walks. Presses during fades are lost. The work folder has `boot.sh`, `ctl.sh`, `see.sh`, `shaders.sh` and `to_field.sh`.

## Open

- The long frames ([Performance](#performance)).
- Battles, the picture against a Switch 2, an IPA (a full iOS shader build first).

## Found on this game

- [GameChat at boot](../../../docs/reference/services.md#gamechat-at-boot): boot aborts.
- No Game language row in an app packed from a NUP or a dump: its NUP has no NACP. With `DM_LANG` it boots in German, Dutch and Simplified Chinese; Russian and Portuguese, which it lacks, show English.
- [Whether the language selection is limited](../../../docs/reference/services.md#whether-the-language-selection-is-limited).
- [The target frame rate (graphics frame length)](../../../docs/reference/services.md#the-target-frame-rate-graphics-frame-length).
- Dedicated c1 constants as slices of a bank: about 10 fps in the first field.
- [Barrier moves around warp shuffles](../../../docs/reference/shaders.md#barrier-moves-around-warp-shuffles): two pixel shaders left out of the build.
- [LDC with the bank in its address register (`.IS`)](../../../docs/reference/shaders.md#ldc-with-the-bank-in-its-address-register-is): two shaders left out of the build.

## Android (AYN Thor)

Verified live on a 16 GB **AYN Thor** (`QCS8550` / `Adreno (TM) 740`, Android 13 SDK `33`, `14.9 GiB` / `15,621,188 kB` RAM) running **Turnip** `Mesa 27.0.0-devel (git-3e8621cc0e)` (`driver ID 18`, custom driver `Turnip_27.0.0-devel_cs-slabs_`, Vulkan `1.4.363`, `VK_EXT_map_memory_placed`, `VK_EXT_push_descriptor`) with `AoI-Native-0.1.0-dev.apk` (`8,590,504` B, SHA-256 `ada9cd5893c39b80a34e7899e784960c357a4f2dc92bd90f1575d46d`) and pre-baked shader library `dmsh_vk.lib` (`15,449` shaders / `25,591` SPIR-V modules, `478.7 MB`):

- **Menus & NUP streaming:** Initial difficulty/language settings, confirmation, and autosave notice run at `59.8 fps` (`GPU busy p50/p90 1.7–1.9 ms`). Compressed NUP v1 `PKG[1]` `v196608` archives (`65`, `200`, `203`, `131`, `234 MiB`) decompress in `0.1–0.3 s` each; flat `8 MB` (`8,388,608` B) `DATA.BIN` save initializes cleanly under `saves/04003F40232DE000/`.
- **Opening VP9 cutscene:** `libvpx v1.17.0` (`4` threads, `1920x1080`) decoded `2,363` packets into `2,359` frames (`8.17 ms/packet` average, `25.20 ms` max) at `59.7–59.8 fps` (`GPU busy p50/p90 2.2/4.3 ms`); movie pixel shader `3aafef4169955790` is included in `shader_seen.tsv`.
- **Opening realtime cutscene & first playable 3D field:** Realtime cutscene peaked at `881` draws/frame (`46.6 fps`, `GPU busy p50/p90 20.0/21.3 ms`). In the first playable 3D forest field with Princess Zelda (`1920x1080`): `52.3–55.7 fps`, `300–357` draws/frame (`0` skipped draws in steady `ctl: stats`), `7` compute dispatches, `53` render passes, `6.0` submissions, `GPU 16.10–17.57 ms`, placed memory `1,440 MB`, images `868 MB` (`757` live). Pause menu (`Plus` / `Back B`): `59.8 fps`, `28` draws/frame, `GPU busy 5.1 ms`, `0` dropped frames.
- **Pipelines & indirect `QUADS`:** `316` graphics + `14` compute pipelines built with `0` failed and `0` missing shaders. Non-indexed indirect `QUADS` compute conversion (`DM_VK_QUAD_IND=1`) is compiled in; `[vk] indirect quad draws` did not trigger during the opening forest walk (`0` indirect-quad skips).
- **Audio:** AAudio `48000 Hz`, `2` channels (`OpenAudioOut` 6 ch) ran with `0` underruns across callbacks `4001–20000` (`0.0 ms` zero-padded) after `3` initial boot underruns (`60.0 ms`).
- **Controls verified (`DM_CTL`):** `A` menu confirmation, `LUp`/`LRight` movement, `RLeft`/`RRight` camera rotation, `Plus` pause and `B` unpause verified via `1920x1080` swapchain screenshots.
- **Memory footprint (frame `20812`, first field):** `TOTAL PSS: 7,183,483 kB` (`6.85 GiB`), `TOTAL RSS: 7,298,216 kB` (`6.96 GiB`), `MemAvailable: 6,183,676 kB` (`5.90 GiB` free), `SwapFree: 3,587,172 kB`, `0` `lmkd` events, `0` crashes.
- **Untested on Android:** combat encounters / full missions (and whether non-indexed indirect `QUADS` triggers there) and mid-mission autosave write/reload.
- **Shared-page write-fault optimization (`DM_VK_EDGE_UNPIN=1`):** Leaves shared sub-allocated boundary pages writable after `2` neighbor-only skips and polls their edge hashes directly (`fault_run` `2 * 257 = 514` released pages/frame -> `0` steady-state; `100.1x` cold / `148.1x` warm speedup in `t_edge_unpin`). See [KTGL commonalities & cross-venture optimizations](../../../docs/ktgl-commonalities.md).
- **KTGL shader/layout front-caches & VP9 NV12 optimizations (`DM_VK_KTGL_CACHE=1`, `DM_MOVIE_FAST_NV12=1`, `DM_MOVIE_LOOP_OPT=1`):** Zero-write `512x4` separable program and layout front-caches (`884,000 -> 0` steady `g_mu` locks; `6.58x–6.98x` in `t_ktgl_cache`), narrow `qdx_convert` transfer/compute barriers, border-only NV12 black padding (`1.25x–1.38x` on `720p -> 1080p`), and `VP9D_SET_LOOP_FILTER_OPT=1`. See [KTGL commonalities & cross-venture optimizations](../../../docs/ktgl-commonalities.md).

Support this port: [README](../../../README.md#support)


## Second-Screen Companion (`Display 4` & Opt-In Drawer)

- Implemented via `WarriorsCompanionController` + `WarriorsCompanionPresentation` (`FLAG_NOT_FOCUSABLE`) + `CompanionDisplay` PnP matcher + `WarriorsCompanionView` / `WarriorsCompanionDraw` / `WarriorsCompanionModel` backed by `ktgl_companion.h` (`04003F40232DE000` Zonai jade-teal `#5AC8B8` & Secret Stone amber `#E8B84B` theme) and `BifrostBridge` (`AOI_BASE` / `AOI_OPEN`).
- Live telemetry feeds `nxhost_fps`, `dm_movie_playing()` cutscene auto-dimming, `nxhost_paused()`, `dm_fs_commit_count()` (`DATA.BIN`), `nxhost_companion_pad_peek`, and `nxhost_companion_buttons_set` write-safe 2-step shoulder/combo chords.

## Moragia and flight boss HUD tagging

On the Thor running perf98, two fights stalled with no targetable head and
health remaining. Disabling DM_KTGL_TAG during the stall did not recover it.
Restarting the checkpoint with tagging disabled allowed the fight to finish.
The trace identifies HUD draws only. It cannot establish the collision state
or prove which hook caused the stall.

The AoI tagger now leaves UI batches intact when a flight weapon panel
(KTGL_WID_AIR) and PIC_btl_gauge_hp_boss_info_base appear together. It keeps
reading pane names to detect the end. The bar sustains the bypass while the
weapon panels hide for a smash. Twelve frames without the bar restore normal
routing, allowing for observed gaps of up to three missing frames. This also
affects other flight bosses with the same HUD. Ordinary flight and ground
bosses retain tagging. The player's DM_KTGL_TAG setting still takes precedence.

To verify on device, enter from the checkpoint with tagging enabled, check
that only dialogue tags remain during the boss and full routing returns afterward, and confirm
that Moragia can be defeated. The host test test_flight_boss_batches covers
batching and automatic recovery.

## Flight dialogue on the companion display

During flight the portrait strip uses stream 3. Stream 4 holds the moving speech bubbles
together, including their text. In the flight tutorial two speakers can
appear alongside the portrait strip in one frame. The lower display places
the bubbles immediately above the strip. The air pointer, weapon panels, sky controls or
flight-specific dialogue background identify flight, allowing seven intervening frames without a
signal. On the ground both the portrait strip and bubbles stay on the upper screen.

During a flight boss only dialogue tags pass through at the game's natural
batch boundaries. No hook requests a flush. To verify, check both the flight
tutorial and the boss with companion routing enabled. Confirm the upper
display retains the reticle and lock-on, the lower display has the dialogue,
and controls return to their normal layout after the boss.

### Contextual action prompts on dual displays

Recorded HUD groups sometimes assigned the lower-screen button guide tag
to PIC_icon_button_00 and TEXT28_action while PIC_btl_plt_guide_btn_action
stayed on top. Keep the glyph and caption on top when that plate is a
direct sibling in NULL_all. Ordinary corner guides still use the lower
screen. Menu classification takes precedence.

Run t_ktgl_wid for the synthetic pane regression. On Thor, check specials,
finishers and paired specials with companion routing enabled. Look for the
letter inside the upper-screen outline throughout each prompt.
