# SwipeCam

AML plugin for GTA San Andreas Android.

Swipe on the existing vehicle camera button to control GTA's native look input. The selected direction remains active while the touch is held and stops immediately after release.

## Controls

- Swipe left on the camera button: look left.
- Swipe right on the camera button: look right.
- Keep the finger held after the swipe to sustain the camera look.
- Release the finger to stop looking.
- The direction arrow is drawn beside the existing camera button while the look input is held.
- No extra touch button is created.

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

; Distance between the arrow and the camera button (pixels)
Arrow Offset = 48

; Horizontal movement needed to trigger swipe (pixels)
; Lower = more sensitive, Higher = less sensitive
Swipe Distance = 22

; Arrow width and height (pixels)
Arrow Size = 32

; 0 = invisible, 255 = fully opaque
Arrow Opacity = 220
```

## Arrow textures

The plugin looks up the built-in mobile texture names:
- `TVArrow_Left`
- `TVArrow_Right`

Texture availability and exact in-game appearance must be validated on the target GTA SA mobile build.

## Build

GitHub Actions builds both Android ABIs:
- `libSwipeCam32.so` (armeabi-v7a)
- `libSwipeCam64.so` (arm64-v8a)

## Status

The hold-to-look state uses the camera widget's initial touch association and native release event. Swipe sensitivity is configurable per camera widget. Build success does not replace in-game validation of touch timing, texture lookup, and arrow placement.

## Credits

- Author: Drezz
- Credits: RusJJ, ChatGPT, Github
