**Test build.** Not yet checked in a real DAW. Please report anything odd.

One zip: Windows installer (.exe), macOS installer (.pkg, not notarized), Linux Flatpak extension and plain .vst3, the PDF manual, INSTALL.txt and SHA-256 sums. Everything works offline; the plugin collects nothing and makes no network calls.

**New in v0.1.1: cleaner Colour.** The Colour stage now runs inside the 4x oversampled block, so its harmonics no longer fold back as harsh non-musical tones. Measured on the compiled engine: with Colour at 100 % a 5 kHz tone went from about -17 dB of alias energy to about -60 dB, and the level is unchanged (table in docs/alias-audit.md). Not judged by ear.

- The window is the approved mockup; every control is automatable.
- The audio engine is the mockup's engine in C++, checked sample for sample against the mockup.
- Known: a pure 12 kHz tone at extreme settings still makes a weak low tone; only the default colour look; no before/after with level match inside the plugin.
