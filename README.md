# SimpleAmlFpp

A lightweight AML plugin prototype for GTA San Andreas Android. The first target is **32-bit ARM (armeabi-v7a)**.

## Current scope

- Reads GTA SA's native camera-toggle touch widget (`WIDGET_CAM_TOGGLE`) through AML PSDK.
- Gesture modes: hold, double tap, and triple tap.
- Optional one-tap first-person toggle while on foot.
- Uses GTA SA's existing camera modes:
  - `MODE_1STPERSON_RUNABOUT` while in a vehicle.
  - `MODE_1STPERSON` while on foot.
- Optional reset when leaving a vehicle.
- Gamepad shortcut: SELECT + configurable face button.

## Configuration

AML config name: `net.drezzsimplefpp.ini`

| Key in `[Fpp Control]` | Default | Meaning |
|---|---:|---|
| `Fpp Touch Mode` | 1 | 1 = hold, 2 = double tap, 3 = triple tap |
| `Touch Hold Duration (ms)` | 500 | Hold threshold |
| `Touch Tap Interval (ms)` | 300 | Maximum interval between taps |
| `Camera Button On Foot` | 0 | Enable one-tap FPP toggle on foot |
| `Gamepad Button` | SELECT+CUSTOM | Shortcut label |
| `Gamepad Custom Button` | 4 | 1 = Square, 2 = Triangle, 3 = Cross, 4 = Circle |
| `FPP Reset On Vehicle Exit` | 1 | Restore camera mode after leaving a vehicle |
| `Debug Log` | 0 | Enable diagnostic logging |

A starter config is provided in `configs/net.drezzsimplefpp.ini`.

## Build

GitHub Actions builds `libSimpleAmlFpp32.so` for `armeabi-v7a`. Open **Actions → Build SimpleAmlFpp32 → Run workflow**, or push a commit. Download the artifact from the completed workflow run.

The workflow fetches the public AML mod template and AML PSDK at build time; upstream code is not copied into this repository.

## Compatibility / status

- Intended game target: GTA SA Android v2.00 32-bit, matching the AML PSDK's documented 32-bit target.
- 64-bit is intentionally not built yet.
- This is an initial implementation, not yet runtime-verified. Camera-mode behavior and gesture interaction must be tested in-game before calling it stable.
- A different game build or incompatible AML/PSDK revision may have incompatible offsets or hooks.

## Credits

- Author: Drezz
- Credits: ChatGPT Codex
- AML Mod Loader and AML PSDK contributors for the plugin framework and GTA SA SDK definitions.
