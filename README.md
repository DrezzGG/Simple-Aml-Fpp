# SwipeCam

AML plugin for GTA San Andreas Android. Uses the existing vehicle camera button and does not create another touch control.

## Swipe behavior

- Swipe left or right on the existing vehicle camera button to look in that direction.
- The arrow indicator follows the physical swipe direction. Invert changes camera direction only.
- Returning the finger to the center zone clears the latched SWIPE arrow.
- HOLD stops camera look after release; SWIPE preserves the reached camera angle.

## Modes

- `Mode Swipe = 0` — HOLD: camera look remains active while the camera button is held. `Delay Hold` optionally keeps the look active for a short time after release.
- `Mode Swipe = 1` — SWIPE: camera angle remains at the reached direction after release. `Delay Swipe` optionally returns the camera to normal after the configured time.

## Configuration

The default INI template is included in the build artifact as `net.drezzswipecam.ini`.

| Key | Default | Description |
|---|---:|---|
| Invert Swipe Cam | 0 | 0 = normal direction, 1 = reverse camera direction |
| Mode Swipe | 1 | 0 = HOLD, 1 = SWIPE |
| Swipe Distance | 60 | Horizontal movement threshold in pixels |
| Delay Hold | 0 | HOLD release delay in milliseconds; 0 = normal immediate release |
| Delay Swipe | 0 | SWIPE auto-return delay in milliseconds; 0 = unlimited |
| Arrow Offset | 30 | Gap between camera button and arrow in pixels |
| Arrow Size | 55 | Arrow size in pixels |
| Arrow Opacity | 100 | Arrow opacity from 0 to 255 |

## SAUtils settings

Requires SAUtils 1.6. The visual and mode controls are available under Settings → Mods Settings. Delay Hold and Delay Swipe are INI-only settings and are intentionally not added to SAUtils.

## Built-in arrow textures

- `TVArrow_Left`
- `TVArrow_Right`

## Build outputs

- `libSwipeCam32.so` — armeabi-v7a
- `libSwipeCam64.so` — arm64-v8a
- `net.drezzswipecam.ini` — default configuration template

## Credits

Author: Drezz  
Credits: Rusjj, ChatGPT, GitHub
