**Test build.** Not yet checked in a real DAW and not judged by ear. Please report anything odd.

One zip: Windows installer (.exe), macOS installer (.pkg, not notarized), Linux Flatpak extension and plain .vst3, the PDF manual, INSTALL.txt and SHA-256 sums. Everything works offline; the plugin collects nothing and makes no network calls.

**New in v0.1.3:** the walnut wood cheeks and the hand drawn Studio 87 cat head of the suite; no footer strip (the version is in About & Support), the window is a little less tall.

**From v0.1.2**
- **Voicing does more above 100 %:** besides body and presence it now adds air (9 kHz shelf), sparkle (new high harmonics, made oversampled) and stereo width with a light detune (about 5 cents). The width lives in the sides only, so the mono sum is unchanged, and it is off on mono tracks.
- **High-pass and low-pass filters** in the Output panel: on/off, frequency knob, and a slope button that steps 6, 12, 24, 48, 96 dB per octave. They sit right after the preamp and show in the EQ display.
- **Expander / gate you can reach:** the threshold now compares with the level coming into the plugin (the Gain knob no longer pushes the signal out of its range) and goes up to 0 dB. It only acts on parts quieter than the threshold: raise it until the GR meter moves.
- From v0.1.1: the Colour stage is oversampled (far less harshness at high settings).

Known: a pure 12 kHz tone at extreme settings still makes a weak low tone; Voicing and Colour raise the level (no loudness matching yet); only the default colour look.
