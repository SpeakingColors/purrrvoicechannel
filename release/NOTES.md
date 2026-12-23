**Test build.** Checked in a small VST3 host and with pluginval; not yet checked in a real DAW and not judged by ear. Please report anything odd.

One zip: Windows installer (.exe), macOS installer (.pkg, not notarized), Linux Flatpak extension and plain .vst3, the PDF manual, INSTALL.txt and SHA-256 sums. Everything works offline; the plugin collects nothing and makes no network calls.

**New in v0.1.4**
- **Level match** (new light in the Preamp, on by default): Colour, Voicing and tube changes no longer just get louder, so you hear the tone. The Gain knob is still a real gain.
- **Everything opens inside the plugin window:** Guide, Settings, About, preset names, menus and info bubbles are drawn in the plugin itself, so a DAW cannot hide them behind its own windows.
- **Three colour looks** in Settings: PurrOne (default), Neon Navy, Purple Soda Pop. Plus eco mode and window size. These settings are shared by every instance.
- **15 factory presets**, set again for the new Colour, Voicing and filters, with levels evened out. New: Airy Vocal, Phone Call, Acid 303, Supersaw Lead, Drum Bus.
- **Cleaner highs:** the weak low tone on very high notes is gone at normal settings (from -54 dB to -99 dB on a 12 kHz tone).
- **Faster knobs:** a move is 90 % done in about 6 to 22 ms (it was 9 to 54 ms).
- **Fixed:** Release really reaches 3 s (it stopped at 1 s unless HW range was on); the HW range switch changes the Release scale; the gate dot in the Dynamics view sits where the gate really works; a new instance starts with Colour at 0 like the Init preset; small minus signs on the panel are visible.
- The cat head sits in a studio microphone, in the window and in the icon.

Projects saved with v0.1.3 or older open with Level match on, so a heavy Colour or Voicing setting can come out quieter than before. Turn the light off to get the old level.

Known: on pure tones of 12 kHz and up, extreme settings (Colour 100 with Gain above 40 dB) still add weak extra tones.
