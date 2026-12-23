# Alias audit (compiled engine, 48 kHz)

Pure sine at -20 dBFS into the engine (tools/render.cpp), limiter off, mono output mode (the Voicing width adds detuned copies on purpose, which are not aliasing). Number = energy that is not on a harmonic and sits below 20 kHz, in dB below the total. Lower is cleaner. Run `python3 tests/alias.py build/pvc_render`.

v0.1.0 had the Colour stage at the base sample rate; v0.1.1 runs it inside the 4x oversampled block. Not judged by ear.

| sine | setting | v0.1.0 | v0.1.1 | v0.1.4 |
|---|---|---|---|---|
| 1000 Hz | Colour 0 | -98.5 dB | -98.5 dB | -136.1 dB |
| 1000 Hz | Colour 50 | -72.5 dB | -94.6 dB | -95.0 dB |
| 1000 Hz | Colour 100 | -76.9 dB | -90.7 dB | -90.9 dB |
| 1000 Hz | Colour 100, Gain 70, Voicing 300 | -67.5 dB | -85.2 dB | -84.8 dB |
| 1000 Hz | Alley Cat, high voltage, Colour 100 | -77.2 dB | -89.9 dB | -90.2 dB |
| 3000 Hz | Colour 0 | -79.4 dB | -79.4 dB | -137.0 dB |
| 3000 Hz | Colour 50 | -51.5 dB | -74.8 dB | -75.3 dB |
| 3000 Hz | Colour 100 | -39.2 dB | -71.5 dB | -71.5 dB |
| 3000 Hz | Colour 100, Gain 70, Voicing 300 | -49.2 dB | -68.3 dB | -68.9 dB |
| 3000 Hz | Alley Cat, high voltage, Colour 100 | -36.4 dB | -67.1 dB | -67.2 dB |
| 5000 Hz | Colour 0 | -100.3 dB | -100.3 dB | -125.7 dB |
| 5000 Hz | Colour 50 | -31.4 dB | -68.6 dB | -68.6 dB |
| 5000 Hz | Colour 100 | -16.6 dB | -59.9 dB | -59.9 dB |
| 5000 Hz | Colour 100, Gain 70, Voicing 300 | -16.8 dB | -58.9 dB | -58.5 dB |
| 5000 Hz | Alley Cat, high voltage, Colour 100 | -21.4 dB | -55.9 dB | -55.9 dB |
| 9000 Hz | Colour 0 | -86.1 dB | -86.1 dB | -102.8 dB |
| 9000 Hz | Colour 50 | -28.2 dB | -65.8 dB | -65.8 dB |
| 9000 Hz | Colour 100 | -13.2 dB | -57.0 dB | -57.0 dB |
| 9000 Hz | Colour 100, Gain 70, Voicing 300 | -13.7 dB | -61.6 dB | -58.9 dB |
| 9000 Hz | Alley Cat, high voltage, Colour 100 | -7.4 dB | -49.5 dB | -49.5 dB |
| 12000 Hz | Colour 0 | -54.2 dB | -54.2 dB | -98.5 dB |
| 12000 Hz | Colour 50 | -29.9 dB | -54.2 dB | -58.9 dB |
| 12000 Hz | Colour 100 | -15.1 dB | -38.0 dB | -38.0 dB |
| 12000 Hz | Colour 100, Gain 70, Voicing 300 | -15.2 dB | -42.8 dB | -41.3 dB |
| 12000 Hz | Alley Cat, high voltage, Colour 100 | -0.7 dB | -27.4 dB | -31.7 dB |

Open: the 12 kHz rows at extreme settings are still weak (a low tone near 49 Hz appears). Cause not found yet; a pure 12 kHz tone at this level is far from voice material, but it should be fixed.
