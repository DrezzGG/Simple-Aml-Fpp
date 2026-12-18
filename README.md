# SimpleAmlFpp

AML plugin for GTA San Andreas Android, targeting 32-bit ARM (armeabi-v7a).

## Native first-person camera

The plugin selects the game's native first-person camera modes and leaves camera-position calculation to GTA SA:

- On foot: `MODE_1STPERSON`.
- In vehicles: `MODE_1STPERSON_RUNABOUT`.

The engine's first-person vehicle path uses model-defined anchor data rather than a plugin-wide guessed offset:

- Cars use the vehicle model's front-seat dummy (`DUMMY_SEAT_FRONT`) and transform it through the vehicle matrix.
- Motorcycles use the driver's neck bone (`BONE_NECK`) with the game's native movement and obstruction handling.
- Boats have a separate native anchor/height branch.
- On foot, the native ped first-person path is built from the character skeleton's head node.

This plugin does **not** overwrite the camera source vector or hardcode a universal driver-seat coordinate. It keeps the game's native camera processing responsible for model-specific positioning.

Reverse-engineering references for the original GTA SA camera path:
- [Vehicle and on-foot first-person camera processing](https://github.com/gta-reversed/gta-reversed/blob/master/source/game_sa/Cam.cpp#L532-L748)
- [Camera mode handling and transitions](https://github.com/gta-reversed/gta-reversed/blob/master/source/game_sa/Camera.cpp#L2060-L2076)
- [Ped node to bone mapping](https://github.com/gta-reversed/gta-reversed/blob/master/source/game_sa/Plugins/RpAnimBlendPlugin/RpAnimBlend.cpp)

## Controls

- Touch mode 1: hold the camera button for the configured duration.
- Touch mode 2: double-tap the camera button.
- Touch mode 3: triple-tap the camera button within the configured interval.
- Optional on-foot toggle: one tap on the camera button.
- Gamepad: SELECT + CUSTOM (Circle is the current default CUSTOM face button).
- Configurable behavior after exiting a vehicle: restore the previous camera or keep native True First Person active on foot.

## Configuration

AML config name: `net.drezzsimplefpp.ini`.

```ini
; SimpleAmlFpp Configuration
; Author  : Drezz
; Credits : ChatGPT Codex

[Fpp Control]

; 1 = Hold camera button
; 2 = Double tap camera button
; 3 = Triple tap camera button
Fpp Touch Mode=1

; Hold duration before activating FPP (milliseconds)
Touch Hold Duration (ms)=500

; Maximum interval between taps (milliseconds)
Touch Tap Interval (ms)=300

; 0 = Disabled
; 1 = Enable single-tap FPP toggle on foot
Camera Button On Foot=0

; Gamepad combination
Gamepad Button Fpp=SELECT+CUSTOM 

; Legacy fallback used when the new setting is not present
; 0 = Do not reset FPP on vehicle exit
; 1 = Reset FPP on vehicle exit
FPP Reset On Vehicle Exit=1

; Behavior after exiting a vehicle while FPP is active
; 0 = Restore the previous camera
; 1 = Keep native FPP active on foot
FPP On Foot After Vehicle Exit=0
```

## Build

GitHub Actions builds `libSimpleAmlFpp32.so` for `armeabi-v7a`. Run the **Build SimpleAmlFpp32** workflow and download its artifact.

## Compatibility and status

- Intended target: GTA SA Android v2.00 32-bit with AML.
- Version 0.4.0 explicitly documents and enforces the native first-person mode path; it does not add plugin-owned camera offsets.
- A successful build confirms compilation only. Touch gesture behavior, camera appearance, vehicle seating position, and gamepad input still require in-game validation on the target Android game build.
- The reverse-engineered references describe GTA SA's engine camera logic; exact behavior can vary between game ports/builds.

## Credits

- Author: Drezz
- Credits: ChatGPT Codex
- AML Mod Loader and AML PSDK contributors.
