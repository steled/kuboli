"""The silly mode's sounds for the device (ADR 0027): mono, 16 kHz, trimmed, made about as loud
as Kuboli's tones by a limiter, without the bass the speaker cannot play, faded, peak at most
-12 dBFS, 16-bit WAV.

The tones are a steady sine at -12 dBFS peak (about -15 dBFS loud); a recording levelled only by
its peak was 3 to 10 dB quieter on the device (user, 2026-11-26). So each recording is raised
until its loudest 100 ms reach LOUD, and a look-ahead limiter keeps every sample at or below
-12 dBFS, the level the volume was tuned with (ADR 0014).

Input: Freesound's high-quality MP3 previews of the sounds listed in ASSETS.md, named by face
(tongue.mp3, pirate.mp3, ...). Output: OUT_DIR/silly_<face>.wav, the files in assets/sounds/.
Needs numpy, soundfile and scipy (not pinned: run by hand only when a sound changes, the output
is kept in the repository and checked by tools/assets/build_sounds.py).

Usage: python -I tools/assets/prep_sounds.py IN_DIR OUT_DIR"""
import os
import sys

import numpy as np
import soundfile as sf
from scipy.signal import butter, resample_poly, sosfiltfilt

RATE = 16000
PEAK = 8192 / 32768  # -12 dBFS, exactly the limit of tools/assets/build_sounds.py
CUT = {"pirate": 1.4}  # seconds from the start (the user's choice)
SILENCE = 10 ** (-40 / 20)
LOUD = 10 ** (-17 / 20)  # the loudest 100 ms (RMS), a little below the tones' -15 dBFS
MAX_PUSH = 10 ** (12 / 20)  # at most this much above levelling by the peak (more distorts)
# The raspberry and the fart are trains of short pulses: the limiter pulls every push back, and
# both stayed quiet on the device (user, 2026-11-26; the fart is short, too). Soft clipping
# (tanh, this drive) widens the pulses instead: about +8 and +11 dB, still at most -12 dBFS. They
# are noise anyway, the added roughness does not spoil them.
DRIVE = {"tongue": 4, "fart": 6}
ATTACK = 0.004  # s: the limiter looks this far ahead
RELEASE = 0.06  # s: and lets go this slowly
# below this the board's small speaker gives almost nothing; the tongue's raspberry had 96 % of its
# energy there and stayed quiet (user, 2026-11-26), so it is cut before levelling
HIGHPASS_HZ = 250


def loudest(x: np.ndarray) -> float:
    n = int(0.1 * RATE)
    p = np.convolve(x * x, np.ones(n) / n, mode="valid")
    return float(np.sqrt(p.max())) if len(p) else float(np.sqrt(np.mean(x * x)))


def limit(x: np.ndarray) -> np.ndarray:
    """Gain below 1 wherever a sample would exceed PEAK, reached ATTACK ahead, released slowly."""
    need = np.minimum(1.0, PEAK / np.maximum(np.abs(x), 1e-9))
    a = int(ATTACK * RATE)
    if not (np.abs(x) > PEAK).any():
        return x
    # the smallest gain within the look-ahead window, then smoothed so it ramps down in time
    ahead = np.array([need[i:i + a + 1].min() for i in range(len(need))])
    g = np.empty_like(ahead)
    rel = np.exp(-1.0 / (RELEASE * RATE))
    cur = 1.0
    for i, v in enumerate(ahead):
        cur = v if v < cur else v + (cur - v) * rel
        g[i] = cur
    g = np.convolve(g, np.ones(a) / a, mode="same")
    y = x * np.minimum(g, ahead)
    return np.clip(y, -PEAK, PEAK)  # what the smoothing missed: never above the limit


def prep(path: str, key: str) -> np.ndarray:
    x, sr = sf.read(path, always_2d=True)
    x = x.mean(axis=1)
    if key in CUT:
        x = x[: int(CUT[key] * sr)]
    loud = np.nonzero(np.abs(x) > SILENCE * np.abs(x).max())[0]
    x = x[max(0, loud[0] - int(0.01 * sr)): loud[-1] + int(0.03 * sr)]
    g = np.gcd(RATE, sr)
    x = resample_poly(x, RATE // g, sr // g)
    x = sosfiltfilt(butter(4, HIGHPASS_HZ, "highpass", fs=RATE, output="sos"), x)
    fi, fo = int(0.005 * RATE), int(0.02 * RATE)
    if key in DRIVE:
        d = DRIVE[key]
        x = PEAK * np.tanh(d * x / np.abs(x).max()) / np.tanh(d)
        x[:fi] *= np.linspace(0, 1, fi)
        x[-fo:] *= np.linspace(1, 0, fo)
        return x
    x[:fi] *= np.linspace(0, 1, fi)
    x[-fo:] *= np.linspace(1, 0, fo)
    x = x * PEAK / np.abs(x).max()  # levelled by its peak, as before
    # raised in 1 dB steps until the limited sound is loud enough (the limiter takes some back)
    y, push = x, 1.0
    while loudest(y) < LOUD and push * 10 ** (1 / 20) <= MAX_PUSH:
        push *= 10 ** (1 / 20)
        y = limit(x * push)
    return y


def main() -> int:
    src, dst = sys.argv[1], sys.argv[2]
    for name in sorted(os.listdir(src)):
        key = os.path.splitext(name)[0]
        y = prep(os.path.join(src, name), key)
        sf.write(os.path.join(dst, "silly_" + key + ".wav"), y, RATE, subtype="PCM_16")
        db = 20 * np.log10(loudest(y))
        print(f"{key}: {len(y) / RATE:.2f} s, {len(y) * 2 // 1024} KB, loudest 100 ms {db:.1f} dBFS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
