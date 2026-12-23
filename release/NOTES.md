**Test build.** Checked in a small VST3 host and with pluginval; not yet checked in a real DAW and not judged by ear. Please report anything odd.

One zip: Windows installer (.exe), macOS installer (.pkg, not notarized; if the zip has no macos folder yet, GitHub's Mac build machines were busy and it is added later), Linux Flatpak extension and plain .vst3, the PDF manual, INSTALL.txt and SHA-256 sums. Everything works offline; the plugin collects nothing and makes no network calls.

**New in v0.1.5**
- **Lift** (new knob in Dynamics, off by default): OTT style. It turns up what is quiet compared with the rest of the sound, in three bands. 20 to 40 % adds detail and tail, more gives the big pumped sound. It follows your sound's own level, and is trimmed so it is not just louder.
- The Dynamics view shows how much each band is lifted, in dB.
- Two new presets: Acid 303, OTT lift and Supersaw, OTT lift (17 in total).
- **Fixed:** the sound changed a little with the DAW's buffer size, most with small or uneven buffers. It is now the same at every size.
- **Fixed:** the curve in the Dynamics view shows the expander or gate at the right level when Gain is up.

Good to know: Lift also brings up room noise. Use the gate with it, or turn it down.

Known: on pure tones of 12 kHz and up, extreme settings (Colour 100 with Gain above 40 dB) still add weak extra tones.
