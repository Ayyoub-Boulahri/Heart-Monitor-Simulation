"""Creates several heart monitor beeps in ./beeps, plus a preview of each one at 79 BPM."""
import os
import wave
import numpy as np

rate = 44100
os.makedirs("beeps", exist_ok=True)


def beep(freq, hold, release, overtones, room, room_length, low, high):
    """A tone with soft edges, played through a small speaker in a room."""
    attack = 0.006
    t = np.arange(int(rate * (attack + hold + release))) / rate
    tone = sum(a * np.sin(2 * np.pi * freq * k * t) for k, a in overtones)

    # Soft start, steady middle, soft end
    start = 0.5 - 0.5 * np.cos(np.pi * np.clip(t / attack, 0, 1))
    end = 0.5 + 0.5 * np.cos(np.pi * np.clip((t - attack - hold) / release, 0, 1))
    tone = np.concatenate([tone * start * end, np.zeros(int(rate * room_length))])

    # Room echo: fading noise
    n = int(rate * room_length)
    noise = np.random.default_rng(1).normal(size=n) * np.exp(-5 * np.arange(n) / n)
    noise /= np.sqrt(np.sum(noise ** 2))
    size = len(tone) + n
    echo = np.fft.irfft(np.fft.rfft(tone, size) * np.fft.rfft(noise, size), size)[:len(tone)]
    sound = tone + room * echo

    # Small speaker: remove deep bass and sharp highs
    f = np.fft.rfftfreq(len(sound), 1 / rate)
    f[0] = 1e-6
    speaker = 1 / np.sqrt(1 + (low / f) ** 4) / np.sqrt(1 + (f / high) ** 4)
    sound = np.fft.irfft(np.fft.rfft(sound) * speaker, len(sound))

    fade = int(rate * 0.01)
    sound[:88] *= np.linspace(0, 1, 88)
    sound[-fade:] *= np.linspace(1, 0, fade)
    return 0.6 * sound / np.abs(sound).max()


def save(path, sound):
    with wave.open(path, "wb") as f:
        f.setnchannels(1)
        f.setsampwidth(2)
        f.setframerate(rate)
        f.writeframes((sound * 32767).astype("<i2").tobytes())


styles = {
    #                  freq  hold   release overtones                             room  length low  high
    "1_soft_modern":  (784,  0.055, 0.060, [(1, 1), (2, .06)],                    0.25, 0.25, 250, 3500),
    "2_classic_icu":  (988,  0.080, 0.025, [(1, 1), (2, .10), (3, .22), (5, .06)], 0.20, 0.20, 400, 4500),
    "3_low_warm":     (587,  0.060, 0.080, [(1, 1), (2, .12), (3, .03)],          0.25, 0.30, 180, 2500),
    "4_movie":        (1047, 0.090, 0.060, [(1, 1), (2, .04)],                    0.45, 0.60, 300, 4000),
}

for name, settings in styles.items():
    sound = beep(*settings)
    save(f"beeps/{name}.wav", sound)

    gap = int(rate * 60 / 79)
    preview = np.zeros(gap * 6 + len(sound))
    for i in range(6):
        preview[i * gap:i * gap + len(sound)] += sound
    save(f"beeps/preview_{name}.wav", preview)
    print(name, "saved")
