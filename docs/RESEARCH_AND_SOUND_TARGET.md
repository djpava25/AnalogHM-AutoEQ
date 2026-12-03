# AnalogHM AutoEQ — DSP Research & Sound Target

## Positioning
An original AnalogHM EQ inspired by the workflow of SSL autoEQ and public technical information about the SSL 4000 E family. It is not an SSL product, does not use SSL source code/assets, and does not claim to be an exact hardware model.

## Public reference material
- SSL autoEQ User Guide: https://support.solidstatelogic.com/hc/en-gb/articles/33072631659677-SSL-autoEQ-User-Guide
- SSL 4K E Channel Strip User Guide: https://support.solidstatelogic.com/hc/en-gb/articles/14959276554525-SSL-4K-E-Channel-Strip-Plug-in-User-Guide
- SSL X-Rack 4000 E Series EQ manual: https://s3.amazonaws.com/sonicc/uploads/SSL-X-Rack-4000-E-Series-EQ-Black-and-Brown-Manual.pdf
- UAD SSL 4000 E Channel Strip manual: https://help.uaudio.com/hc/en-us/articles/30847477384212-SSL-4000-E-Channel-Strip-Manual
- Zavalishin, The Art of VA Filter Design: https://www.native-instruments.com/fileadmin/ni_media/downloads/pdf/VAFilterDesign_2.1.0.pdf
- AES nonlinear transformer modeling: https://aes.org/publications/elibrary-page/?id=21107
- AES antiderivative antialiasing techniques: https://www.aes.org/e-lib/download.cfm?ID=21115

## Current DSP baseline
- LF low-shelf, LMF peak, HMF peak, HF high-shelf.
- Separate high-pass and low-pass filters.
- Stereo processing and host-automatable APVTS parameters.
- This first commit is a clean digital EQ baseline. The current filters are JUCE IIR designs; they are not a measured circuit model and do not implement verified Brown 02 / Black 242 control laws.

## Engineering roadmap
1. Achieve reproducible Windows x64 VST3 CI build.
2. Verify parameter attachment, host automation, mono/stereo, sample rates, block sizes, and state recall.
3. Measure magnitude and phase response using swept sine for every band and combinations.
4. Add selectable HPF/LPF slopes and shelf/bell options with measured targets from a single explicitly identified SSL revision.
5. Develop optional analog colour as a separate stage; do not add generic distortion and call it hardware.
6. Use oversampling/ADAA or a validated nonlinear model to control aliasing.
7. Calibrate with real hardware measurements (frequency response, level-dependent THD, IMD, transient response) before making hardware-emulation claims.
8. Test level-matched A/B and blinded listening on vocal, drums, bass, mix bus. Do not claim universal superiority over SSL.

## Assistant
The initial assistant must be transparent and editable: analyze stable spectral features, report why it recommends a change, show confidence/limitations, allow audition/apply/undo, and never alter parameters without user consent. No pretrained sonible model is included or claimed.

## Release gate
A green GitHub build alone is insufficient. Require successful VST3 validation (pluginval), DAW scan/load, audio processing, automation, state recall, CPU stability, and documented listening/measurement tests before release.
