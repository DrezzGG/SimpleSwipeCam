# BetterCamera 1.1.5

BetterCamera is an open-source Android Mod Loader (AML) plugin for **Grand Theft Auto: San Andreas – Mobile**. It adds left/right swipe camera control to the game's existing vehicle camera button without creating an additional touch control.

## Features

Version: **1.1.5**, renamed from SwipeCam.

- Swipe left or right on the original GTA camera-toggle widget, matching the working 1.1.0 behavior.
- **HOLD mode:** camera look remains active while the camera button is held.
- **SWIPE mode:** keeps the reached camera angle after the finger is released.
- Optional release delay for HOLD mode only.
- Configurable swipe distance, arrow position, arrow size, and arrow opacity.
- Optional camera direction inversion.
- Native arrows use GTA's actual `TVArrow_Left` and `TVArrow_Right` texture-database keys. The optional `Arrow.png` is decoded from the AML config directory with the RenderWare PNG loader.
- Directional native textures are retained separately. BetterCamera loads them after GTA's `CTouchInterface::CreateAll()` registers the `mobile` texture database, then retries missing lookups during drawing; a missing custom texture falls back to the native directional arrows.
- Keeps the original camera-toggle widget target; does not add alternate look-widget routing for aircraft.
- 32-bit and 64-bit Android AML libraries.

## Arrow Textures

Set `Arrow Texture` in the configuration:

| Value | Texture |
|---:|---|
| `0` | Native `TVArrow_Left` / `TVArrow_Right` directional textures. |
| `1` | `Arrow.png`: loaded from the AML config directory (`Arrow.png`) using the PNG loader. If unavailable, native directional arrows are used. |

The native directional textures are part of GTA SA Mobile's touch texture set. BetterCamera does not decode a loose PNG from the AML config directory; the custom entry must already be registered in a loaded texture database.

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
| `Arrow Texture` | `0` | `0` = native TV arrows, `1` = custom `Arrow.png` entry. |
| `Arrow Offset` | `30` | Distance between the camera button and the arrow. |
| `Arrow Size` | `55` | Arrow size. |
| `Arrow Opacity` | `100` | Arrow opacity percentage from `0` (transparent) to `100` (fully opaque). |

The settings are also available in SAUtils. `Delay Hold` remains INI-only and applies only to HOLD mode.

## Vehicle Compatibility

BetterCamera retains the original 1.1.0 camera-toggle widget target. No extra swipe-camera routing is added for helicopters or airplanes; the feature remains scoped to the original supported control layout.

## Requirements

- Grand Theft Auto: San Andreas – Android.
- Android Mod Loader (AML).
- SAUtils 1.6 or later for the in-game settings integration.

## Installation

1. Download the matching library from the [latest release](https://github.com/DrezzGG/SimpleSwipeCam/releases/latest).
2. Install `libBetterCamera32.so` for **armeabi-v7a (32-bit)** or `libBetterCamera64.so` for **arm64-v8a (64-bit)** using AML.
3. Launch the game. AML's config directory receives `net.drezz.bettercamera.ini` automatically if it does not already exist.
4. To use a custom arrow, place `Arrow.png` in the AML config directory, then set `Arrow Texture = 1`; otherwise BetterCamera falls back to GTA's native directional arrows.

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
