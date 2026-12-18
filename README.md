# SwipeCam

AML plugin for GTA San Andreas Android. Uses the existing vehicle camera button; it does not create another touch control.

## Swipe behavior

- Swipe left/right on the vehicle camera button to look in that direction.
- The arrow indicator follows the physical swipe direction. Invert changes camera direction only; it does not move the arrow to the opposite side.
- Releasing the finger hides the arrow.

### Mode Swipe

- `1` — FIXED: after the swipe is released, the camera stays at the reached angle. Tap the camera button without swiping to restore the original vehicle camera view.
- `0` — HOLD: while the finger is held, the camera look input is active. On release, SwipeCam requests restoration of the normal vehicle camera.

## SAUtils settings

Requires SAUtils 1.6. Options are registered under **Settings → Mods Settings**:
- Invert Swipe Cam: OFF / ON
- Swipe Mode: HOLD / FIXED
- Swipe Distance
- Arrow Offset
- Arrow Size
- Arrow Opacity

Changes from the menu update the active variables immediately and are saved to the INI; no game restart is needed.

## INI

```ini
[SwipeCam]
Mode Swipe = 1
Invert Swipe Cam = 0
Swipe Distance = 22
Arrow Offset = 48
Arrow Size = 32
Arrow Opacity = 220
```

- `Swipe Distance`: swipe threshold in pixels.
- `Arrow Offset`: gap from camera button.
- `Arrow Size`: arrow dimensions in pixels.
- `Arrow Opacity`: alpha from 0 to 255.

## Built-in arrow textures

- `TVArrow_Left`
- `TVArrow_Right`

## Build outputs

- `libSwipeCam32.so` — armeabi-v7a
- `libSwipeCam64.so` — arm64-v8a

## Credits

Author: Drezz  
Credits: RusJJ, ChatGPT, Github
