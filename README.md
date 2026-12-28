# BetterCamera 1.1.2

BetterCamera is an open-source Android Mod Loader (AML) plugin for **Grand Theft Auto: San Andreas – Mobile**. It adds left/right swipe camera control to the game's existing vehicle camera button without creating an additional touch control.

## Features

Version: **1.1.2**, renamed from SwipeCam.

- Swipe left or right on the active camera-look region; the vehicle camera button is a fallback.
- **HOLD mode:** camera look remains active while the camera button is held.
- **SWIPE mode:** keeps the reached camera angle after the finger is released.
- Optional release delay for HOLD mode only.
- Configurable swipe distance, arrow position, arrow size, and arrow opacity.
- Optional camera direction inversion.
- Two arrow texture choices: `TvArrow` or `Arrow.png`, both resolved from GTA's loaded mobile texture database.
- Both textures are loaded once after GTA loads its touch texture databases, retained for the session, and switched instantly from SAUtils.
- Uses the native look region first, then shoot-look and camera-toggle fallbacks for differing vehicle layouts.
- 32-bit and 64-bit Android AML libraries.

## Arrow Textures

Set `Arrow Texture` in the configuration:

| Value | Texture |
|---:|---|
| `0` | `TvArrow`: looked up directly in the loaded mobile texture database. |
| `1` | `Arrow.png`: looked up by its texture-database key; `Arrow` is tried if the extension is omitted. |

Both entries must exist in the loaded mobile texture database. BetterCamera does not decode a loose PNG from the AML config directory. If one entry is missing, it logs a warning and uses the other loaded texture.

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
| `Arrow Texture` | `0` | `0` = `TvArrow`, `1` = `Arrow.png`. |
| `Arrow Offset` | `30` | Distance between the camera button and the arrow. |
| `Arrow Size` | `55` | Arrow size. |
| `Arrow Opacity` | `100` | Arrow opacity from `0` to `255`. |

The settings are also available in SAUtils. `Delay Hold` remains INI-only and applies only to HOLD mode.

## Vehicle Compatibility

BetterCamera does not filter by vehicle model or class. It selects the enabled native look region first, then shoot-look and camera-toggle widgets. Aircraft layouts are routed through the look region; each vehicle layout still needs in-game verification.

## Requirements

- Grand Theft Auto: San Andreas – Android.
- Android Mod Loader (AML).
- SAUtils 1.6 or later for the in-game settings integration.

## Installation

1. Download the matching library from the [latest release](https://github.com/DrezzGG/SimpleSwipeCam/releases/latest).
2. Install `libBetterCamera32.so` for **armeabi-v7a (32-bit)** or `libBetterCamera64.so` for **arm64-v8a (64-bit)** using AML.
3. Launch the game. AML's config directory receives `net.drezz.bettercamera.ini` automatically if it does not already exist.
4. To use the custom arrow, set `Arrow Texture = 1` to select the `Arrow.png` mobile texture-database entry.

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
