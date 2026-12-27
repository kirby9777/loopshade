# Loopshade

Loopshade is a VST3 plugin for FL Studio. Load a sample, slice it into pieces, play those pieces as a loop that follows FL Studio's tempo, then generate variations of that loop.

This first version is aimed at **Windows + FL Studio**. The same source also builds on macOS.

## What you can do

- Load one or more samples with **Load Sample**, or drag audio files onto the plugin window.
- Slice the selected sample by **Transient** hits or an **even Grid**.
- Play the loop in sync with FL Studio's BPM, play/stop, and bar position.
- Click **Generate Variation** to make a new loop from the same slices. Knobs control shuffle, stutter, reverse, pitch, dropped hits, ghost notes, swing, density, and overall amount.
- Keep variations in slots **A–H**. Lock slices with the padlock on the waveform or the **Lock** button; locked slices stay unchanged when you generate.
- Choose a loop length of **1, 2, 4, or 8 bars**, edit the selected slice volume and pitch, reverse a slice, and set overall output gain.
- **Save WAV** writes the current loop. **Drag WAV** tries to start a drag from the plugin; if FL Studio does not accept it, use Save WAV.
- Plugin state, including the loaded audio, is stored with the FL Studio project.

Loopshade is a **generator** (instrument). Add it from the Channel Rack, not as a mixer insert.

The interface uses the Shade family look: Michroma for the wordmark, Inter for labels and buttons, and JetBrains Mono for numbers. Those fonts are bundled under the SIL Open Font License in `Resources/Fonts`.

## Install a Windows build in FL Studio

A ready-made Windows build is in this repository:

`dist/Loopshade-Windows-VST3.zip`

Download that zip, extract it, and you should see a `Loopshade.vst3` folder. On Windows a VST3 plugin is a folder, even though the name ends in `.vst3`.

SHA256 of the zip committed with this version:

`61deebbd8faaa354a7a4548c96d4df2d5b70a0de6ee91f37bc1ea80d06bb14ad`

1. Close FL Studio.
2. Copy the whole `Loopshade.vst3` folder to:

   `C:\Program Files\Common Files\VST3\`

   Windows will ask for administrator permission. That is normal.
3. Open FL Studio.
4. Go to **Options → Manage plugins** (some versions call this **Options → File settings**, then the plugin manager).
5. Under plugin search paths, confirm `C:\Program Files\Common Files\VST3` is listed and ticked.
6. Turn on **Verify plugins**.
7. Turn on **Rescan previously verified plugins**.
8. Click **Find installed plugins** (or **Find more plugins**).
9. When the scan finishes, open the Channel Rack, click **+**, and add **Loopshade**. It should also appear in the Browser under **Plugin database → Installed → Generators**.

If FL Studio does not list it:

- Make sure you copied the `.vst3` **folder**, not a file from inside it.
- Do **not** put it in `...\Image-Line\FL Studio\Plugins\VST`. That folder is for older native FL plugins.
- If an older LoopLab build is still installed, remove `LoopLab.vst3` and rescan.
- Rescan again with **Verify plugins** enabled.

### Use it

1. Add Loopshade to the Channel Rack.
2. Load a drum break, vocal chop, or any short sample.
3. Leave **Always play** on, then press Play in FL Studio. The loop follows the song tempo.
4. If you turn Always play off, hold a MIDI note to hear the loop. Middle C keeps the original pitch; other keys transpose it.
5. Click a slice on the waveform to select it. Click its padlock to keep that slice when you generate.
6. Click **Generate Variation**, then flip between slots A–H.
7. Click **Save WAV** and drop the file on the playlist if you want a rendered clip.

## Build on Windows with Visual Studio

These steps assume you have never built a C++ plugin before.

### 1. Install the tools

1. Install **Visual Studio 2022 Community** from [https://visualstudio.microsoft.com/](https://visualstudio.microsoft.com/).
2. In the installer, select the workload **Desktop development with C++**.
3. Install **CMake** from [https://cmake.org/download/](https://cmake.org/download/). During setup, choose **Add CMake to the system PATH**.
4. Install **Git** from [https://git-scm.com/download/win](https://git-scm.com/download/win).

Restart the computer after installing these, so PATH updates apply.

### 2. Get the source

Open **PowerShell** and run:

```powershell
git clone <this-repository-url> Loopshade
cd Loopshade
```

If you downloaded a ZIP instead, extract it and `cd` into the extracted folder.

### 3. Configure and build

Still in PowerShell, from the Loopshade folder:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target Loopshade_VST3
```

The first configure downloads JUCE, the audio framework Loopshade is built with. That needs an internet connection and can take several minutes.

When the build finishes, the plugin is here:

```text
build\Loopshade_artefacts\Release\VST3\Loopshade.vst3
```

Copy that folder to `C:\Program Files\Common Files\VST3\` and rescan FL Studio as described above.

Optional: build and run the unit tests:

```powershell
cmake --build build --config Release --target LoopshadeTests
.\build\Release\LoopshadeTests.exe
```

Optional: build the standalone app, which opens Loopshade without FL Studio:

```powershell
cmake --build build --config Release --target Loopshade_Standalone
```

The standalone program is under `build\Loopshade_artefacts\Release\Standalone\`.

## Build on macOS (secondary)

1. Install Xcode from the Mac App Store and open it once.
2. Install CMake, for example with Homebrew: `brew install cmake`.
3. In Terminal, from the Loopshade folder:

```bash
cmake -S . -B build -G Xcode
cmake --build build --config Release --target Loopshade_VST3
```

The plugin is at `build/Loopshade_artefacts/Release/VST3/Loopshade.vst3`. Copy it to:

```text
/Library/Audio/Plug-Ins/VST3/
```

Then rescan in FL Studio. FL Studio on Mac also looks in `~/Library/Audio/Plug-Ins/VST3/`.

## Why JUCE and CMake

Loopshade is a real-time audio plugin with a custom editor, sample loading, and host tempo sync. JUCE already handles VST3, Windows and macOS audio/MIDI, file dialogs, and plugin state. CMake is the supported way to build a JUCE plugin on both Visual Studio and Xcode from one project file, which keeps the Windows and Mac builds on the same source.

JUCE is downloaded automatically at configure time and pinned to version 9.0.7. JUCE is dual-licensed (AGPL / commercial). Building Loopshade for your own use is fine; distributing a closed-source binary needs a JUCE licence that allows that.

## CI and ready-made downloads

This repository includes:

- `origin.ci.ts` — Origin CI jobs that compile the Linux VST3 and run the slicing / variation / loop tests.
- `.github/workflows/build-vst3.yml` — a GitHub Actions workflow that builds the Windows `.vst3` with MSVC on `windows-latest` (Visual Studio 2026) and uploads `Loopshade-Windows-VST3.zip` as a downloadable artifact on every push to `main`. Pushing a tag such as `v0.1.0` attaches that zip to a GitHub Release. The same workflow also runs the Linux tests. macOS is still a local Xcode build; GitHub-hosted macOS runners are currently cancelling jobs before they start.

The Windows zip in `dist/` was built with Visual Studio 2022 Build Tools on Windows Server 2022, and the unit tests passed on that build (`33 checks, 0 failures`). GitHub Actions rebuilds the same plugin on each push to `main`.

## Project layout

- `Source/Engine` — slicing, variation generation, and loop playback. This code has unit tests and does not need a DAW.
- `Source/PluginProcessor.*` — VST3 audio/MIDI, host tempo, project save/restore.
- `Source/PluginEditor.*` — the plugin window.
- `Resources/Fonts` — bundled Michroma, Orbitron, Inter, and JetBrains Mono files.
- `Tests` — unit tests for slicing, variations, and offline loop rendering.

## Known limits of v1

- One selected sample is sliced at a time. Extra loaded samples stay in the list so you can switch between them.
- Playback uses simple pitch shifting, not formant-preserving time-stretch.
- Drag-out of a WAV depends on the host. Save WAV is the reliable export path.
- The Windows VST3 was compiled and the unit tests passed, but the plugin has not been scanned or played inside FL Studio. Host-specific behaviour (plugin scan, transport sync, project recall, drag-out) still needs a check in FL Studio on Windows.
- If the standalone app has no audio device, Preview still moves the waveform playhead so the loop position stays visible.
