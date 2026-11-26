"""The silly mode's sounds for the device (ADR 0027): mono, 16 kHz, trimmed, faded, peak at
-12 dBFS, 16-bit WAV.

Input: Freesound's high-quality MP3 previews of the sounds listed in ASSETS.md, named by face
(tongue.mp3, pirate.mp3, ...). Output: OUT_DIR/silly_<face>.wav, the files in assets/sounds/.
Needs numpy, soundfile and scipy (not pinned: run by hand only when a sound changes, the output
is kept in the repository and checked by tools/assets/build_sounds.py).

Usage: python -I tools/assets/prep_sounds.py IN_DIR OUT_DIR"""
import os
import sys

import numpy as np
import soundfile as sf
from scipy.signal import resample_poly

RATE = 16000
PEAK = 8192 / 32768  # -12 dBFS, exactly the limit of tools/assets/build_sounds.py
CUT = {"pirate": 1.4}  # seconds from the start (the user's choice)
SILENCE = 10 ** (-40 / 20)


def prep(path: str, key: str) -> np.ndarray:
    x, sr = sf.read(path, always_2d=True)
    x = x.mean(axis=1)
    if key in CUT:
        x = x[: int(CUT[key] * sr)]
    loud = np.nonzero(np.abs(x) > SILENCE * np.abs(x).max())[0]
    x = x[max(0, loud[0] - int(0.01 * sr)): loud[-1] + int(0.03 * sr)]
    g = np.gcd(RATE, sr)
    x = resample_poly(x, RATE // g, sr // g)
    fi, fo = int(0.005 * RATE), int(0.02 * RATE)
    x[:fi] *= np.linspace(0, 1, fi)
    x[-fo:] *= np.linspace(1, 0, fo)
    return x * PEAK / np.abs(x).max()


def main() -> int:
    src, dst = sys.argv[1], sys.argv[2]
    for name in sorted(os.listdir(src)):
        key = os.path.splitext(name)[0]
        y = prep(os.path.join(src, name), key)
        sf.write(os.path.join(dst, "silly_" + key + ".wav"), y, RATE, subtype="PCM_16")
        print(f"{key}: {len(y) / RATE:.2f} s, {len(y) * 2 // 1024} KB")
    return 0


if __name__ == "__main__":
    sys.exit(main())
