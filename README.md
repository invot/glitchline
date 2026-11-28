# glitchline

A simple distortion and digital damage effect for Windows 10/11 x64 and macOS 11 or later. Four circuits:
Drive (soft, hard, fuzz), Crush (bit depth and sample rate), Fold (wavefolding
and asymmetry), and Corrupt (stereo-linked digital bit errors). Seven starting
presets, tone, dry/wet, output trim, live output trace, meters, host automation,
state recall, and a resizable interface. Zero reported processing latency.

![Interface](docs/screenshots/glitchline.png)

| Total failure preset | Smallest window |
| --- | --- |
| ![Total failure preset](docs/screenshots/glitchline-total-failure.png) | ![Smallest window](docs/screenshots/glitchline-small.png) |

## Downloads

[Download the latest Windows or macOS release](https://github.com/invot/glitchline/releases/latest).
Every successful push to `main` rebuilds the plugin, runs its checks, and
replaces this single rolling `latest` release and tag. Failed builds leave
the previous release available. You can also start a build from the Actions tab.

After building, `dist` contains the Windows installer, standalone executable,
`glitchline.vst3` bundle, VST3 zip, quick start, and SHA-256 checksums. Use the
installer, or copy the entire VST3 bundle into the system VST3 directory.
See [quick start](docs/QUICKSTART.txt) for routing and controls.

## Build

### Windows

Use PowerShell 7, CMake 3.22+, Git, Visual Studio 2022 with Desktop development
with C++, and Inno Setup 6. JUCE 8.0.6 is fetched automatically if unavailable.
The icon is already committed; regenerating it requires Python and Pillow.

```powershell
./build.ps1 -Toolchain MSVC
./build.ps1 -Target tests -Toolchain MSVC
./build.ps1 -Target smoke -Toolchain MSVC
./build.ps1 -Target package -IsccPath 'C:/Program Files (x86)/Inno Setup 6/ISCC.exe'
```

In this workspace, Auto detects the sibling SightLine MinGW toolchain and
its JUCE checkout, which already contains the family's MinGW compatibility
patches. A clean JUCE download is supported through MSVC. Changing generators
requires a new build directory (or removal of the old build directory).
Pass `-JuceDir` to choose another JUCE tree. The default full build runs DSP
and plugin smoke checks before producing the installer. DSP-only checks need
no JUCE: configure with `-DGLITCHLINE_DSP_ONLY=ON`.

GitHub Actions builds with MSVC, runs the DSP, editor, and VST3 binary checks,
and publishes the Windows installer, VST3 ZIP, matching source ZIP, quick start,
and checksums to the rolling release, along with the macOS ZIP. `Tools/release-latest.sh` handles release
replacement after both platforms build successfully; it also removes old assets when
the version changes. Downloads are retained as workflow artifacts as well.

### macOS

Download `glitchline-macOS.zip` for macOS 11 or later on Apple Silicon or Intel.
It contains the VST3, Audio Unit, and standalone app. The bundles are ad-hoc
signed. [Latest release](https://github.com/invot/glitchline/releases/latest)

- For Logic Pro and GarageBand, copy the complete `glitchline.component` to
  `~/Library/Audio/Plug-Ins/Components/`, then reopen the host. To validate the
  installed Audio Unit in Terminal, run `auval -v aufx Gcln Cdbx`.
- For VST3 hosts, copy `glitchline.vst3` to `~/Library/Audio/Plug-Ins/VST3/` and rescan.
- To run the standalone app, open `glitchline.app` or copy it to `/Applications`.

To build locally, install the Xcode Command Line Tools (`xcode-select --install`),
CMake 3.22 or later, and JUCE 8.0.6. Set `GLITCHLINE_JUCE_DIR` to an existing JUCE
checkout or use `.tools/JUCE-8.0.6`.

```sh
git clone --depth 1 --branch 8.0.6 https://github.com/juce-framework/JUCE.git .tools/JUCE-8.0.6
```

```sh
bash build-macos.sh build       # build and package all three formats
bash build-macos.sh tests       # run the headless checks; JUCE is optional
bash build-macos.sh smoke       # run the editor checks and render screenshots
bash build-macos.sh clean build # remove the macOS build tree before building
```

The bundles are under `build-macos/Glitchline_artefacts/Release/` in `VST3/`, `AU/`,
and `Standalone/`. The script copies the Audio Unit to `dist/glitchline.component`
and writes `dist/glitchline-macOS.zip`. Set `GLITCHLINE_MACOS_ARCHITECTURES=arm64` or
`x86_64` for a single-architecture build. Set `JOBS` or pass a job count as the
second argument to control build parallelism. `MACOSX_DEPLOYMENT_TARGET` defaults
to `11.0`.

## Implementation

The audio callback uses fixed-size state, cached atomic parameter pointers,
and an allocation-free DSP engine. Continuous parameters, module switches,
drive character, and internal bypass transition over 20 ms. Sample-hold and
bit errors deliberately produce digital discontinuities. Corruption uses a
deterministic random stream and shares its error word across stereo channels.
The wet chain removes DC from asymmetric distortion, then applies tone.
The active output has a -0.2 dBFS sample-peak ceiling; it is not a true-peak
limiter. Host bypass is unchanged audio. Mono and stereo layouts are supported.

The standalone uses JUCE's audio-device settings and input-mute protection.
No sample sequencer, retrigger, playback buffer, or time stretching is used.

The supplied Glitch 2 guide informed the effect categories. No decompilation
was necessary and no supplied proprietary assets are distributed. JUCE is an
external dependency; review its AGPL/commercial license for distribution.

The source download includes the exact JUCE tree used for the build. Extract
it and run `./build.ps1 -Toolchain MSVC -JuceDir ./Dependencies/JUCE`.
This project uses JUCE under its AGPLv3 option; see LICENSE and THIRD_PARTY.txt.

## Verification

`GlitchlineTests` checks transparent clean/bypass paths, quantization levels,
sample holding, fold behavior, corruption, block-size independence, stereo
coherence, silence, invalid input containment, automation ramps, and extreme
settings from 22.05 to 192 kHz. `GlitchlineSmoke` checks state recall, all
presets in mono/stereo, host bypass, editor creation, and screenshots.
