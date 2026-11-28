# Windows verification

Validated locally on November 27, 2026 with the sibling family's MinGW x64
toolchain, JUCE 8.0.6, and Inno Setup 6.7.4.

- DSP checks: passed, including clean and bypass transparency, quantization,
  sample holding, wavefolding, corruption, sample-rate extremes, stereo
  coherence, block-size independence, silence, invalid input, and automation.
- Processor/editor checks: passed. All seven factory presets render in mono
  and stereo, host state recalls settings and starting preset, and the editor
  creates and renders at 1040 x 720 and 884 x 612. Numeric fields display units,
  parse percentages/kHz, and update processor parameters.
- VST3 binary checks: passed. A separate minimal host loads the DLL, enumerates
  its factory, creates and initializes the component, negotiates mono/stereo
  buses, activates it, and processes finite audible audio. Zero latency reported.
- Package checks: app icon and common-controls manifests are embedded; the
  downloadable VST3 ZIP matches the built DLL and metadata. The extracted
  installer contains the identical app and VST3 binaries plus license notices.
- Visual review: full and minimum editor screenshots inspected for layout.

No third-party DAW session, listening session, physical audio-device loopback,
or installation into the system plugin folder was performed. MSVC is provided
as the clean-machine/GitHub Actions build path and was not run locally.
The binaries and installer are unsigned.

The MinGW linker emits a duplicate-manifest resource warning. Resource checks
confirm that the intended common-controls manifests and app icon survive in
the final binaries; the standalone smoke executable and VST3 DLL load normally.

Reproduce checks with `./build.ps1`. `Tools/verify_package.py` checks ZIP and
Windows resources; pass an extracted Inno Setup directory to also compare
installer payloads. Python is only needed for that optional package audit and
icon regeneration, not for the normal build.
