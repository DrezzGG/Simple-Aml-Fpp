# SwipeCam

SwipeCam is an open-source Android Mod Loader (AML) plugin for **Grand Theft Auto: San Andreas – Mobile**. It adds left/right swipe camera control to the game's existing vehicle camera button without creating an additional touch control.

## Features

- Swipe left or right on the existing vehicle camera button to control the camera.
- **HOLD mode:** camera look remains active while the camera button is held.
- **SWIPE mode:** keeps the reached camera angle after the finger is released.
- Optional release delays for HOLD and SWIPE modes.
- Configurable swipe distance, arrow position, arrow size, and arrow opacity.
- Optional camera direction inversion.
- Left and right arrow indicators use the game's mobile texture resources.
- 32-bit and 64-bit Android AML libraries.

## Modes

| Setting | Value | Behavior |
|---|---:|---|
| HOLD | `Mode Swipe = 0` | Camera look is active while the camera button is held. |
| SWIPE | `Mode Swipe = 1` | Camera angle remains at the reached direction after release. |

## Configuration

SwipeCam creates its configuration file automatically through AML. The INI file is **not bundled** with the plugin release.

Configuration file: `net.drezzswipecam.ini`

| Key | Default | Description |
|---|---:|---|
| `Invert Swipe Cam` | `0` | `0` = normal direction, `1` = reverse camera direction. |
| `Mode Swipe` | `1` | `0` = HOLD, `1` = SWIPE. |
| `Swipe Distance` | `60` | Horizontal movement threshold in pixels. |
| `Delay Hold` | `0` | HOLD release delay in milliseconds. `0` disables the delay. |
| `Delay Swipe` | `0` | SWIPE auto-return delay in milliseconds. `0` keeps the reached angle. |
| `Arrow Offset` | `30` | Distance between the camera button and the arrow. |
| `Arrow Size` | `55` | Arrow size. |
| `Arrow Opacity` | `100` | Arrow opacity from `0` to `255`. |

The configuration header identifies the author and credits. Existing configuration values are preserved when the header is repaired or added.

## Requirements

- Grand Theft Auto: San Andreas – Android.
- Android Mod Loader (AML).
- SAUtils 1.6 or later for the in-game settings integration.

The `Delay Hold` and `Delay Swipe` options are INI-only settings and are intentionally not exposed in SAUtils.

## Installation

1. Download the matching library from the latest GitHub release.
2. Install the library using your AML setup.
3. Launch the game. AML creates `net.drezzswipecam.ini` automatically.
4. Edit the INI file to customize the behavior.

Use `libSwipeCam32.so` for **armeabi-v7a (32-bit)** and `libSwipeCam64.so` for **arm64-v8a (64-bit)**.

## Build

The GitHub Actions workflow builds both Android ABIs using Android NDK 27.2.12479018. It fetches the required AML template, AML PSDK, and SAUtils source during the build.

The workflow uploads only the compiled shared libraries:

- `libSwipeCam32.so`
- `libSwipeCam64.so`

No generated INI file or dependency source archive is included in the build artifact.

## Open Source and Re-upload Policy

SwipeCam is released under the **MIT License**. You are allowed to use, study, modify, copy, redistribute, and include this project in other projects, including public re-uploads and modified versions, subject to the license terms.

If you re-upload or redistribute SwipeCam:

- Keep the original copyright notice and include the MIT License.
- Credit **Drezz** as the original author.
- Credit the project contributors and third-party components where applicable.
- Link to the original repository: https://github.com/DrezzGG/Simple-Aml-Fpp
- Clearly state whether your copy is modified or unchanged.
- Do not claim that the original project or another person's work is entirely yours.
- Do not imply that the original author endorses your fork or re-upload.

You may publish your own builds and modifications under the MIT License. You are responsible for complying with the licenses of any third-party components you redistribute.

## Credits

- **Author:** Drezz
- **Credits:** RusJJ, ChatGPT, GitHub
- **Technology:** Android Mod Loader, AML PSDK, SAUtils

## License

This project is licensed under the [MIT License](LICENSE).
