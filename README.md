# SwipeCam

AML plugin for GTA San Andreas Android.

Swipe on the existing vehicle camera button to control GTA's native look input. No extra touch button is created.

## Swipe modes

- `Mode Swipe = 1` — Fixed angle mode. After a swipe, the camera look input stops on release and the resulting view is intended to remain fixed. A normal camera-button tap requests restoration of the original vehicle view instead of intentionally cycling to another camera.
- `Mode Swipe = 0` — Hold mode. Look input is active only while the finger is held; releasing the finger returns control to the normal camera behavior.

## Controls

- Swipe left on the camera button: look left.
- Swipe right on the camera button: look right.
- Keep the finger held after the swipe to sustain look input in Hold mode.
- The direction arrow is drawn beside the existing camera button while look input is active.

## Live settings

When SAUtils is installed, SwipeCam adds settings under **Settings → Mods Settings**:
- Invert Swipe Cam: OFF / ON
- Swipe Mode: HOLD / FIXED
- Swipe Distance
- Arrow Offset
- Arrow Size
- Arrow Opacity

Changes made in this menu are applied immediately and saved to the INI configuration. A game restart is not required for these menu changes.

## Configuration

Config file: `net.drezzswipecam.ini`

```ini
[SwipeCam]
Mode Swipe = 1
Invert Swipe Cam = 0
Swipe Distance = 22
Arrow Offset = 48
Arrow Size = 32
Arrow Opacity = 220
```

- `Swipe Distance`: horizontal movement threshold in pixels.
- `Arrow Offset`: gap between the arrow and camera button.
- `Arrow Size`: arrow width and height.
- `Arrow Opacity`: 0–255 alpha.

## Arrow textures

The plugin looks up the built-in mobile texture names:
- `TVArrow_Left`
- `TVArrow_Right`

## Build

GitHub Actions builds both Android ABIs:
- `libSwipeCam32.so` (armeabi-v7a)
- `libSwipeCam64.so` (arm64-v8a)

## Validation

The new SAUtils menu registration, live callbacks, fixed-mode camera restoration, and hold-mode release behavior require in-game validation on the target GTA SA mobile build.

## Credits

- Author: Drezz
- Credits: RusJJ, ChatGPT, Github
