**Test build.** Checked in a small VST3 host and with pluginval; not yet checked in a real DAW and not judged by ear. Please report anything odd.

One zip: Windows installer (.exe), macOS installer (.pkg, not notarized; if the zip has no macos folder yet, GitHub's Mac build machines were busy and it is added later), Linux Flatpak extension and plain .vst3, the PDF manual, INSTALL.txt and SHA-256 sums. Everything works offline; the plugin collects nothing and makes no network calls.

**New in v0.1.6**
- **Text size** in Settings: Normal, Large and Extra large. Labels, scales, values, displays, meters, menus, cards and info bubbles all grow. The window keeps its width and gets taller to make room.
- **Large is now the default.** Normal is the old look; its value texts are a little bigger too, as in the design.
- The size and the colour look now change in all open windows of the plugin at once.
- The sound is unchanged since v0.1.5.

Good to know: Lift also brings up room noise. Use the gate with it, or turn it down.

Known: on pure tones of 12 kHz and up, extreme settings (Colour 100 with Gain above 40 dB) still add weak extra tones.
