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

## Version 0.2

The default setting passes audio at unity. The four bands allow ±15 dB with low/high shelf or bell and variable mid-band Q. Brown and Black are original digital voicings. Their high-pass filters have 12 and 18 dB/octave slopes respectively. The low-pass has a 12 dB/octave slope in both modes. Filters and gain trims operate independently of the four-band EQ switch. Bypass skips the entire signal path.

## Listening workflow

1. Play a representative passage and press **Learn**. The analyser collects ten seconds of active audio in 28 fractional-octave bands. Stereo power is measured independently. Silence pauses the capture.
2. Choose **Universal, Kick, Snare, Vocal, Bass, Guitar, Keys, or Drum bus**, then **Neutral, Warm, or Bright**. The assistant fits four editable filters to the captured spectrum. It uses deterministic spectral analysis and original target curves. Changing target reuses the capture.
3. Hold **Audition** to preview. **Set** applies the suggestion and **Auto** applies it after learning or changing target. The cream curve shows the manual response, the green curve the recommendation. Knob arcs and switch markers point back to the suggested settings. The help menu toggles the guides.
4. **Intensity** scales band gain from 0 to 200%. **Level match** uses stereo-linked RMS tracking, bounded to ±9 dB. Allow a moment to settle when comparing. Identical loudness perception varies with programme material.
5. Use **A/B**, **Copy**, **Undo/Redo**, or the preset menu to compare and store settings. DAW state saves both comparison slots and captured analysis. Old sessions retain their original trim and cutoff automation ranges.

## Verification and scope

The DSP regression executable covers signal levels, both high-pass slopes, the low-pass slope, wide stereo, rate changes, stability, capture gating, bounded suggestions and resonance correction. The Windows workflow builds the VST3, runs the DSP tests, then runs pluginval at strictness 5. Run the same signal tests without JUCE using `c++ -std=c++17 -O2 Tests/DspTests.cpp -o dsp-tests`.

The curves and recommendations are original AnalogHM designs. Hardware accuracy, identical behaviour to sonible, and subjective preference require separate measurements and level-matched listening comparisons. No commercial reference recordings or measured console transfer curves are included.
