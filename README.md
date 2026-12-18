# SwipeCam

AML plugin for GTA San Andreas Android.

Swipe on the native vehicle camera button to cycle the vehicle camera using GTA SA's built-in shoulder-button input.

## Controls

- Swipe right on the camera button: next camera view (native Right Shoulder 2 input).
- Swipe left on the camera button: previous camera view (native Left Shoulder 2 input).
- The gesture is read only from the native camera widget while the player is in a vehicle.
- No extra on-screen button and no custom camera implementation.

## Configuration

Config file: `net.drezzswipecam.ini`

```ini
; SwipeCam Configuration
; Author  : Drezz
; Credits : Rusjj, ChatGPT, Github

[SwipeCam]

; 1 = Invert swipe direction
; 0 = Normal swipe direction
Invert Swipe Cam = 0
```

## Build

GitHub Actions builds both Android ABIs and packages:
- `libSwipeCam32.so` (armeabi-v7a)
- `libSwipeCam64.so` (arm64-v8a)

## Status

Initial implementation. Compilation and in-game behavior must be validated on the target GTA SA DE/AML build. The Arrow swipe feedback effect will be added after its DE resource ID is confirmed.

## Credits

- Author: Drezz
- Credits: Rusjj, ChatGPT, Github
