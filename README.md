# SwipeCam

AML plugin for GTA San Andreas Android.

Swipe left or right on the existing native vehicle camera button to trigger GTA SA's built-in look input. Each detected gesture produces a one-frame input pulse, so keeping the finger inside the camera widget does not hold the look control.

## Controls

- Swipe right on the camera button: look right.
- Swipe left on the camera button: look left.
- The gesture is read only from the native camera widget while the player is in a vehicle.
- A gesture is triggered once when detected; holding a finger inside the widget does not continuously hold the look input.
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

Swipe input uses edge-triggered one-frame pulses. Compilation and in-game behavior must be validated on the target GTA SA/AML build. The Arrow swipe feedback effect will be added after its DE resource ID is confirmed.

## Credits

- Author: Drezz
- Credits: Rusjj, ChatGPT, Github
