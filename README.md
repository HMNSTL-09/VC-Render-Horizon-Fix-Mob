# Render Horizon Fix (GTA Vice City Android / AML)

Android port of **eASIer – "III Style Render Horizon Gradient"** by luk234 (PC `.asi`).
Replaces the dark horizon haze with the III-style gradient that blends into the sky,
and lets you choose the haze colour.

## Requirements
- GTA Vice City Android (32-bit `libGTAVC.so`)
- [Android Mod Loader (AML)](https://github.com/RusJJ/AndroidModLoader)

## Install
1. Download `libRenderHorizonFix.so` from the Actions artifact / Releases.
2. Put it in the AML `mods` folder (next to your other `.so` mods).
3. Start the game once. AML creates the config `.ini` in its `configs` folder.
   (A sample is included: `RenderHorizonFix.ini`.)

## Config
```ini
[Settings]
Colour = auto
```
| Value | Meaning |
|---|---|
| `auto` | III style: haze uses the game's sky-bottom colour (changes with time/weather) |
| `R G B` | fixed colour, e.g. `Colour = 200 190 170` (0-255; commas or `#RRGGBB` also work) |

## How it works
The PC mod patches 3 colour operands inside `CClouds::RenderHorizon` (VC 1.0 exe, `0x53F452/458/45D`).
Those addresses don't exist on Android, so this mod hooks `_ZN7CClouds13RenderHorizonEv`
and redraws the same 3 quads (strip, gradient band, solid fill) via `CSprite2d::DrawAnyRect`,
using the haze colour instead of the dark `ms_colourBkGrd`. If a symbol is missing
(other game version) the mod disables itself and logs an error.

## Build
Push to GitHub – the workflow in `.github/workflows/build.yml` builds with NDK r26d
(`armeabi-v7a`) and uploads `libRenderHorizonFix.so`. The AML headers are cloned during the build.
