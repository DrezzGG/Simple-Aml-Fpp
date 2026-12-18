# SimpleAmlFpp

AML plugin for GTA San Andreas Android, targeting 32-bit ARM (armeabi-v7a).

## First-person camera

The plugin selects GTA San Andreas' native first-person camera modes:
- In vehicles: `MODE_1STPERSON_RUNABOUT`
- On foot (when enabled): `MODE_1STPERSON`

This is intended to use the game's first-person camera implementation, not a third-person camera pulled closer to the player. It does not yet replace the game's native camera calculation with custom driver-seat offsets. Vehicle-specific positioning and visual behavior still require in-game validation on the target Android game build.

## Controls

- Touch mode 1: hold the camera button for the configured duration.
- Touch mode 2: double-tap the camera button.
- Touch mode 3: triple-tap the camera button within the configured interval.
- Optional on-foot toggle: one tap on the camera button.
- Gamepad: SELECT + CUSTOM (Circle is the current default CUSTOM face button).
- Configurable behavior after exiting a vehicle: restore the previous camera or keep True First Person active on foot.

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

; 0 = Disabled
; 1 = Reset FPP when exiting vehicle
FPP Reset On Vehicle Exit=1

; Behavior after exiting a vehicle while FPP is active
; 0 = Restore the previous third-person camera
; 1 = Keep FPP active on foot (True First Person)
FPP On Foot After Vehicle Exit=0
```

## Build

GitHub Actions builds `libSimpleAmlFpp32.so` for `armeabi-v7a`. Run the **Build SimpleAmlFpp32** workflow and download its artifact.

## Compatibility and status

- Intended target: GTA SA Android v2.00 32-bit with AML.
- Version 0.3.0 adds the configurable on-foot behavior after exiting a vehicle. This source update is not yet runtime-verified.
- A successful build confirms compilation only. Touch gesture behavior, camera appearance, vehicle seating position, and gamepad input must still be tested in-game.
- Camera behavior can differ between vehicle models and game versions. No universal custom seat offset is claimed.

## Credits

- Author: Drezz
- Credits: ChatGPT Codex
- AML Mod Loader and AML PSDK contributors.
