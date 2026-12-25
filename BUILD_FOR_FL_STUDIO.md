# goatedv2 VST3 — Build & FL Studio Install Guide

This package contains the complete cross-platform **JUCE 8 / C++17 VST3** source project for **goatedv2**, including all **334 witch house presets** exported directly from the browser prototype, the **FX Rack** (Shaper, Damped Comb, Chorus, Flanger, 4-type Delay, 4-type Reverb, Bus Compressor), **Step Arpeggiator**, **3 LFO lanes**, **Mutate & LFO history**, **Mono/Glide**, **Favorites**, and the **XY Remix Pad**.

## Option A — Easiest (No compiler needed): Free GitHub Actions Cloud Build
1. Create a new empty repository on [GitHub](https://github.com/new) and upload/push the unzipped files from this archive.
2. Open the **Actions** tab, select **Build goatedv2 VST3 (Windows + macOS)**, and click **Run workflow**.
3. Wait ~5–8 minutes, then download:
   - `goatedv2-Windows-VST3` (Windows x64 `.vst3`)
   - `goatedv2-macOS-Universal-VST3` (Apple Silicon + Intel Universal `.vst3`)

## Option B — Build Locally with CMake
### Windows
1. Install **Visual Studio 2022** (Desktop development with C++), **CMake**, and **Git**.
2. Open PowerShell inside this folder and run:
   ```powershell
   cmake -B build -DCMAKE_BUILD_TYPE=Release
   cmake --build build --config Release --target goatedv2_VST3
   ```
3. Output binary: `build\goatedv2_artefacts\Release\VST3\goatedv2.vst3`

### macOS
1. Install Xcode Command Line Tools (`xcode-select --install`), CMake, and Git.
2. In Terminal inside this folder, run:
   ```bash
   cmake -B build -DCMAKE_BUILD_TYPE=Release
   cmake --build build --config Release --target goatedv2_VST3 -j 4
   ```
3. Output binary: `build/goatedv2_artefacts/Release/VST3/goatedv2.vst3`

## Installing into FL Studio
1. Copy `goatedv2.vst3` into your system VST3 folder:
   - **Windows:** `C:\Program Files\Common Files\VST3\`
   - **macOS:** `/Library/Audio/Plug-Ins/VST3/`
2. Open **FL Studio** → **Options** → **Manage plugins** → click **Find installed plugins**.
3. Star `goatedv2` in the list so it appears in your Channel Rack **Add (+)** menu.
