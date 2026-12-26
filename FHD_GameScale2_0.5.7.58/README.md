# FHD_GameScale2 (v0.5.7.58 — FHDNative Dynamic)

UI, dialog, government, font, and minimap scaling mod for **Space Rangers HD: A War Apart** (build `2.1.2500`, Full HD / 2K / 4K, 100%–200% scale).

## What's New in 0.5.7.58
- **Cached `FHDHudScalePercent` lookup (`game_scale.c`):** `read_hud_scale()` now caches the resolved value in `cached_ui_percent` (reset on settings save), eliminating 19 repeated `Exception EBlockPar with message GetEl. Path=FHDHudScalePercent` log entries on form transitions.
- **`EvoTranc` minimap compatibility (`hud.inc`):** `layout_minimap()` shifts `Tranc_panel` along `Y` when the flight minimap is enlarged.
- **GI Type 2 (`t2L3`) compliance:** all 12 radar/comm/pilot-star `.gi` sprites are encoded as canonical `GI Type 2` (0 `GI Type 0` files).
- **Compact small `.aft` fonts:** tightened line height on 13/14/15 pt fonts for 7-row search results.

## WinAPI Imports (`FHD_GameScale2.FHDPlugin.dll`, PE32 x86, zero CRT)
- `kernel32.dll`: `VirtualProtect`, `FlushInstructionCache`, `GetCurrentProcess`, `GetModuleHandleExW`
- `user32.dll`: `GetClipCursor`, `ClipCursor`, `GetClientRect`, `ClientToScreen`, `GetForegroundWindow`
- Exports: `FHDPlugin_Initialize`, `FHDPlugin_Query`

## Build (Linux / GitHub Actions)
```bash
bash Mods/FHD_MODS/FHD_GameScale2/SOURCE/build.sh
```
Requires `gcc` (with `-m32` multilib), GNU `ld` with `i386pe` support, and `python3`.
