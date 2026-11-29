#!/usr/bin/env python3
"""Aliasing audit of the compiled engine: pure sines through the render tool, energy that is not on a harmonic
and sits below 20 kHz, in dB below the total. Run: python3 tests/alias.py build/pvc_render   (needs numpy)
Fails if any case up to 9 kHz is worse than -45 dB (12 kHz is reported only: known open item). Table kept in docs/alias-audit.md."""
import numpy as np, subprocess, sys
BIN = sys.argv[1] if len(sys.argv) > 1 else "build/pvc_render"
sr = 48000; t = np.arange(sr * 2) / sr; worst = -999; rows = []
def run(f, args, amp=0.1):
    x = (amp * np.sin(2 * np.pi * f * t)).astype("<f4"); np.stack([x, x], 1).tofile("/tmp/pvc_a_in.f32")
    subprocess.run([BIN, str(sr), "/tmp/pvc_a_in.f32", "/tmp/pvc_a_out.f32"] + args + ["lim=0", "mono=1"], check=True, capture_output=True)
    y = np.fromfile("/tmp/pvc_a_out.f32", "<f4")[0::2][sr // 2: sr // 2 + 65536]
    S = np.abs(np.fft.rfft(y * np.blackman(len(y)))) ** 2; fr = np.fft.rfftfreq(len(y), 1 / sr); harm = np.zeros(len(S), bool)
    for h in range(1, int(sr / 2 / f) + 1): harm |= np.abs(fr - h * f) < 120
    return 10 * np.log10(S[(fr > 40) & (fr < 20000) & ~harm].sum() / S.sum() + 1e-20)
CASES = [("Colour 0", ["tcol=0", "gpos=40"]), ("Colour 50", ["tcol=50", "gpos=40"]), ("Colour 100", ["tcol=100", "gpos=40"]),
         ("Colour 100, Gain 70, Voicing 300", ["tcol=100", "gpos=70", "tvoice=300"]), ("Alley Cat, high voltage, Colour 100", ["tube=9", "tvolt=1", "tcol=100", "gpos=60"]), ("Voicing 300, Colour 50", ["tvoice=300", "tcol=50", "gpos=40"])]
print("| sine | setting | alias below 20 kHz |\n|---|---|---|")
for f0 in (1000, 3000, 5000, 9000, 12000):
    for name, a in CASES:
        d = run(f0 * (1 + 1 / 977), a); worst = max(worst, d) if f0 <= 9000 else worst; print(f"| {f0} Hz | {name} | {d:.1f} dB |")
print("worst up to 9 kHz", round(worst, 1)); sys.exit(0 if worst < -45 else 1)
