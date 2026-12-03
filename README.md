# AnalogHM AutoEQ

**Version:** 0.1.0 prototype  
**Status:** source baseline; Windows VST3 build and DAW validation pending.

AnalogHM AutoEQ is an original four-band EQ prototype for Windows VST3, built with JUCE and CMake. It is inspired by the workflow and publicly documented features of SSL autoEQ / SSL 4K E, while using original AnalogHM code and visual identity.

## Current prototype features
- Four parametric EQ bands.
- High-pass and low-pass controls in the DSP.
- Real-time FFT spectrum display.
- Editable profile-based EQ suggestion (deterministic heuristic, not machine learning).
- VST3 and Standalone CMake targets.
- GitHub Actions workflow for Windows x64 builds.

## Important limitations
This is a development prototype, **not** a verified SSL hardware emulation and not a release-ready product. The current EQ core does not yet implement distinct Brown 02 / Black 242 transfer functions, proper LF/HF shelf-to-bell switching, a measured analog input/output stage, or a trained perceptual assistant. The first priority is a repeatable build and functional validation; subsequent DSP work must be measured, documented, and compared at level-matched settings.

No claim is made that it sounds identical to SSL hardware or universally better than the original. Analog coloration must remain optional and must be validated for THD, IMD, aliasing, and level dependency.

## Build locally
Requirements: Windows 10/11 x64, Visual Studio 2022 Build Tools, CMake 3.22+, Git.

```powershell
cmake -S . -B build -A x64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

The build downloads JUCE 8.0.6 from the official JUCE Git repository during CMake configuration.

## GitHub Actions
Push to `main` or manually run **Actions → Build AnalogHM AutoEQ (Windows VST3)**. Download the artifact named `AnalogHM-AutoEQ-Windows-x64-VST3`.

## Planned engineering milestones
1. Verify Windows CI build and correct any compiler issues.
2. Complete UI parameter attachments and parameter automation checks.
3. Implement independently selectable LF/HF shelf or bell bands and documented HPF/LPF slopes.
4. Develop measured Brown / Black-inspired response variants without conflating different SSL product revisions.
5. Add optional, oversampled nonlinear colour as a separate gain-compensated stage.
6. Develop a transparent analysis assistant that explains recommendations and never applies them without user approval.
7. Run frequency, phase, THD, IMD, aliasing, transient, CPU, pluginval, and FL Studio tests before release.

## Licensing / references
SSL is a trademark of its owner. This project is an independent implementation and does not include SSL source code, graphics, presets, or proprietary algorithms. Refer to the research document for the public manuals and DSP literature used to define targets.
