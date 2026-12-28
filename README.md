# Dilla Chopper — Vibe Audio

A real-time, tempo-synced **16-step MPC3000-style sample micro-chopper** plugin (VST3 & AU) built with JUCE, styled as a vintage brushed-silver desktop DJ mixer & drum machine.

![Vibe Audio Dilla Chopper UI](docs/dilla-chopper-ui.png)

## Features
- **16-Step Backlit Pad Sequencer (`01`–`16`)**: Click any pad to engage or choke/mute that 16th-note step. Each engaged pad displays the exact slice number (`1`–`16`) mapped to it in real time (e.g. `9 - 2 - 12 - 1...`), with a live playhead LED strip synced to your DAW transport.
- **`RANDOMNESS` DJ Mixer Fader (`0%–100%`)**: Deterministically rearranges the active steps across only the engaged pads. Locks cleanly to a repeatable groove until you move or automate the fader.
- **`LOOP WINDOW` (`1 BAR` / `2 BAR` / `4 BAR`)**: Pulls the 16 slices from the last 1, 2, or 4 bars of incoming audio with zero latency and click-free 3 ms crossfades.
- **MPC3000 Groove & Coloration**:
  - **`SWING` (`DILLA`)**: Pushes odd 16th-note chop boundaries late for unquantized MPC3000 pocket.
  - **`CHOKE` (`GATE`)**: Trims slice tails for abrupt MPC mute-group breathing room.
  - **`MPC` (`WARMTH`)**: 200 Hz punch, vintage low-pass roll-off, subtle 12-bit / 26 kHz grit, and soft analog saturation.
  - **`DRY/WET`**, **`INPUT` / `OUTPUT`** (`-12 to +12 dB`), warm backlit **Output VU Meter**, and red **`CLIP`** LEDs.

## Installing Pre-Built Plugins (Releases)
Download the latest release `.zip` from the **Releases** tab on GitHub:

### macOS (Apple Silicon & Intel Universal)
1. Copy `Dilla Chopper.vst3` to `~/Library/Audio/Plug-Ins/VST3/`
2. Copy `Dilla Chopper.component` to `~/Library/Audio/Plug-Ins/Components/`
3. If macOS Gatekeeper flags the downloaded plugin, clear the quarantine attribute:
   ```bash
   xattr -cr ~/Library/Audio/Plug-Ins/VST3/"Dilla Chopper.vst3" ~/Library/Audio/Plug-Ins/Components/"Dilla Chopper.component"
   ```
4. Rescan plugins in your DAW.

### Windows
1. Copy `Dilla Chopper.vst3` to `C:\Program Files\Common Files\VST3\`
2. Rescan plugins in your DAW.

## Building from Source
Requires **CMake 3.22+** and a C++17 compiler (Xcode Command Line Tools on macOS, or Visual Studio 2022 on Windows). JUCE 8.0.4 is fetched automatically via CMake `FetchContent`.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target DillaChopper_VST3 DillaChopper_AU -j8
```
*(On Windows, omit `DillaChopper_AU`.)*

## License
Licensed under **AGPLv3** — see [LICENSE](LICENSE).
