**Test build.** Checked in a small VST3 host and with pluginval; not yet checked in a real DAW and not judged by ear. Please report anything odd.

**New in 0.1.9:** on Linux there is now one file to double click, `linux/PurrrVoiceChannel-Setup`. It installs the plugin, the app and the manual, also for DAWs from Flathub, without a password. No sound changes.

One zip: Windows installer (.exe), macOS installer (.pkg, not notarized; if the zip has no macos folder yet, GitHub's Mac build machines were busy and it is added later), Linux Flatpak extension and plain .vst3, the PDF manual, INSTALL.txt and SHA-256 sums. Everything works offline; the plugin collects nothing and makes no network calls.

**New in v0.1.8**
- New logo and app icon: a vintage tube amp with the cat glowing inside the big tube. Sound and controls are unchanged.

**New in v0.1.7**
- **Text size: Huge** (Settings). The letters are about 1.4 times larger than in Extra large (17 px high at 100 %, normal reading size). To make room it shows two panels at a time: Preamp + Dynamics, or EQ + Output, with two buttons at the top right.
- In Huge, the EQ, Dynamics and Tube views bring up the panels that belong to them, and the Dynamics curve is wider.
- The window zoom now stays the same when you change the text size.
- The sound is unchanged since v0.1.5.

**New in v0.1.6**
- **Text size** in Settings: Normal, Large (default) and Extra large. Labels, scales, values, displays, menus, cards and info bubbles all grow, and the window gets taller.
- The size and the colour look change in all open windows of the plugin at once.

Good to know: Lift also brings up room noise. Use the gate with it, or turn it down.

Known: on pure tones of 12 kHz and up, extreme settings (Colour 100 with Gain above 40 dB) still add weak extra tones.
