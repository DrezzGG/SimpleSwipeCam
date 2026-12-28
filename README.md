# BetterCamera 1.1.0

BetterCamera is an open-source Android Mod Loader (AML) plugin for **Grand Theft Auto: San Andreas – Mobile**. It adds left/right swipe camera control to the game's existing vehicle camera button without creating an additional touch control.

## Features

Version: **1.1.0**, renamed from SwipeCam.

- Swipe left or right on the existing vehicle camera button to control the camera.
- **HOLD mode:** camera look remains active while the camera button is held.
- **SWIPE mode:** keeps the reached camera angle after the finger is released.
- Optional release delay for HOLD mode only.
- Configurable swipe distance, arrow position, arrow size, and arrow opacity.
- Optional camera direction inversion.
- Two arrow texture choices: original GTA SA mobile arrows or the supplied `Arrow.png`.
- The custom `Arrow.png` is flipped horizontally for the left indicator, so one image serves both directions.
- No vehicle-model or vehicle-class whitelist. Swipe is handled through GTA's native camera-toggle widget for player vehicles where that widget is available.
- 32-bit and 64-bit Android AML libraries.

## Arrow Textures

Set `Arrow Texture` in the configuration:

| Value | Texture |
|---:|---|
| `0` | Original GTA SA mobile textures: `TVArrow_Left` and `TVArrow_Right`. |
| `1` | Custom `Arrow.png`. The same right-facing image is mirrored for the left direction. |

When using `Arrow Texture = 1`, copy `Arrow.png` into the same AML config directory as `net.drezz.bettercamera.ini`. If the custom image is missing or cannot be loaded, BetterCamera falls back to the original GTA SA arrows.

The custom image is also included as a separate `Arrow.png` release asset.

## Modes

| Setting | Value | Behavior |
|---|---:|---|
| HOLD | `Mode Swipe = 0` | Camera look is active while the camera button is held. |
| SWIPE | `Mode Swipe = 1` | Camera angle remains at the reached direction after release. |

## Configuration

Configuration file: `net.drezz.bettercamera.ini`.

If the file does not exist, BetterCamera generates it with the default template. An existing config file is left untouched on startup; BetterCamera does not rewrite its header, reorder entries, or replace user values.

| Key | Default | Description |
|---|---:|---|
| `Invert Swipe Cam` | `0` | `0` = normal direction, `1` = reverse camera direction. |
| `Mode Swipe` | `1` | `0` = HOLD, `1` = SWIPE. |
| `Swipe Distance` | `60` | Horizontal movement threshold in pixels. |
| `Delay Hold` | `0` | HOLD release delay in milliseconds. `0` disables the delay. |
| `Arrow Texture` | `0` | `0` = original GTA SA arrows, `1` = `Arrow.png`. |
| `Arrow Offset` | `30` | Distance between the camera button and the arrow. |
| `Arrow Size` | `55` | Arrow size. |
| `Arrow Opacity` | `100` | Arrow opacity from `0` to `255`. |

The settings are also available in SAUtils. `Delay Hold` remains INI-only and applies only to HOLD mode.

## Vehicle Compatibility

BetterCamera does not filter by vehicle model or class. It uses the native camera-toggle widget and the player's in-vehicle state, so the swipe logic applies to any vehicle using that camera widget. Actual availability of the camera control is determined by the game UI for the current vehicle.

## Requirements

- Grand Theft Auto: San Andreas – Android.
- Android Mod Loader (AML).
- SAUtils 1.6 or later for the in-game settings integration.

## Installation

1. Download the matching library from the [latest release](https://github.com/DrezzGG/SimpleSwipeCam/releases/latest).
2. Install `libBetterCamera32.so` for **armeabi-v7a (32-bit)** or `libBetterCamera64.so` for **arm64-v8a (64-bit)** using AML.
3. Launch the game. AML's config directory receives `net.drezz.bettercamera.ini` automatically if it does not already exist.
4. To use the custom arrow, copy the release's `Arrow.png` into the same directory as the INI and set `Arrow Texture = 1`.

## Build

GitHub Actions builds both Android ABIs using Android NDK 27.2.12479018. It fetches the required AML template, AML PSDK, and SAUtils source during the build.

The workflow produces:

- `libBetterCamera32.so`
- `libBetterCamera64.so`
- `Arrow.png`

## Open Source and Re-upload Policy

BetterCamera is released under the **MIT License**. You are allowed to use, study, modify, copy, redistribute, and include this project in other projects, including public re-uploads and modified versions, subject to the license terms.

If you re-upload or redistribute BetterCamera:

- Keep the original copyright notice and include the MIT License.
- Credit **Drezz** as the original author.
- Credit the project contributors and third-party components where applicable.
- Link to the original repository: https://github.com/DrezzGG/SimpleSwipeCam
- Clearly state whether your copy is modified or unchanged.
- Do not claim that the original project or another person's work is entirely yours.
- Do not imply that the original author endorses your fork or re-upload.

## Credits

- **Author:** Drezz
- **Credits:** RusJJ, ChatGPT
- **Technology:** Android Mod Loader, AML PSDK, SAUtils

## License

This project is licensed under the [MIT License](LICENSE).
