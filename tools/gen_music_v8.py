#!/usr/bin/env python3
"""Per-location BGM: 3 towns + 6 dungeons, synthesized composed loops.

Output: romfs/music_town{0,1,2}.pcm, romfs/music_dun{0..5}.pcm
Format matches audio.c: 22050 Hz mono PCM16 raw, looped by streaming.

Each track is a real composition, not a tone loop: a seeded motif
(4-bar phrase, A A' B A'' form, second half re-arranged with a
harmony line and denser percussion), a chord progression, walking/
galloping bass, chord arpeggio, pad, and location-flavoured
percussion (woodblock/shaker in towns, taiko in dungeons).
Scale, tempo, timbre and mood differ per location. Rendering is
circular: note tails, echo and reverb wrap around the loop point,
so the streamed loop is seamless. Deterministic (fixed seeds).
"""
import os
import numpy as np

SR = 22050
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROM = os.path.join(ROOT, "romfs")


def freq(midi):
    return 440.0 * 2.0 ** ((midi - 69) / 12.0)


# ---------------------------------------------------------------- voices
def env_adsr(n, a, d, s_level, r):
    e = np.ones(n)
    na, nd, nr = int(a * SR), int(d * SR), int(r * SR)
    if na > 0:
        e[:na] = np.linspace(0, 1, na) ** 1.5
    if nd > 0 and na + nd < n:
        e[na:na + nd] = np.linspace(1, s_level, nd)
    elif na < n:
        e[na:] = s_level
    if nr > 0 and nr < n:
        e[-nr:] *= np.linspace(1, 0, nr)
    return e


def voice(kind, midi, dur, vel, rng):
    """Render one note; returns float array (may exceed dur for decay)."""
    f = freq(midi)
    if kind == "pluck":            # pipa / guzheng-ish
        n = int(min(dur * 1.6 + 0.35, 2.2) * SR)
        t = np.arange(n) / SR
        y = np.zeros(n)
        for k, amp in [(1, 1.0), (2, 0.55), (3, 0.30), (4, 0.16), (5, 0.08)]:
            y += amp * np.sin(2 * np.pi * f * k * t + 0.3 * k) \
                * np.exp(-t * (3.2 + 1.1 * k))
        y += 0.25 * np.sin(2 * np.pi * f * 1.003 * t) * np.exp(-t * 4.5)
        y *= 1 - np.exp(-t * 220)
    elif kind == "flute":          # dizi-ish: sine + breath + vibrato
        n = int((dur + 0.12) * SR)
        t = np.arange(n) / SR
        vib = 1 + 0.004 * np.sin(2 * np.pi * 5.2 * t) * np.minimum(1, t * 3)
        ph = 2 * np.pi * f * np.cumsum(vib) / SR
        y = np.sin(ph) + 0.28 * np.sin(2 * ph) + 0.07 * np.sin(3 * ph)
        y += 0.05 * rng.standard_normal(n) * np.exp(-t * 6)
        y *= env_adsr(n, 0.045, 0.08, 0.82, 0.10)
    elif kind == "string":         # erhu / bowed string-ish
        n = int((dur + 0.15) * SR)
        t = np.arange(n) / SR
        vib = 1 + 0.005 * np.sin(2 * np.pi * 5.6 * t + 1) * np.minimum(1, t * 2.5)
        ph = 2 * np.pi * f * np.cumsum(vib) / SR
        y = np.zeros(n)
        for k in range(1, 9):
            y += np.sin(k * ph) / (k ** 1.65)
        y *= env_adsr(n, 0.07, 0.10, 0.78, 0.13) * 0.8
    elif kind == "bell":           # piano/bell-ish inharmonic partials
        n = int(min(dur * 2.0 + 0.8, 3.0) * SR)
        t = np.arange(n) / SR
        y = np.zeros(n)
        for ratio, amp, dec in [(1, 1.0, 1.6), (2, 0.5, 2.6), (2.99, 0.28, 3.8),
                                (4.16, 0.14, 5.5), (5.43, 0.07, 7.0)]:
            y += amp * np.sin(2 * np.pi * f * ratio * t) * np.exp(-t * dec)
        y *= 1 - np.exp(-t * 300)
    elif kind == "bass":
        n = int((dur + 0.08) * SR)
        t = np.arange(n) / SR
        y = (np.sin(2 * np.pi * f * t)
             + 0.35 * np.sin(4 * np.pi * f * t)
             + 0.12 * np.sin(6 * np.pi * f * t))
        y *= env_adsr(n, 0.008, 0.10, 0.62, 0.07)
    elif kind == "pad":
        n = int((dur + 0.4) * SR)
        t = np.arange(n) / SR
        y = np.zeros(n)
        for det in (-0.0018, 0.0, 0.0018):
            y += np.sin(2 * np.pi * f * (1 + det) * t)
            y += 0.3 * np.sin(4 * np.pi * f * (1 + det) * t)
        y *= env_adsr(n, 0.45, 0.3, 0.75, 0.45) / 3.0
    else:
        raise ValueError(kind)
    return y * vel


def perc(kind, vel, rng):
    if kind == "taiko":
        n = int(0.55 * SR); t = np.arange(n) / SR
        f = 92 * np.exp(-t * 7) + 48
        y = np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-t * 6.5)
        y += 0.35 * rng.standard_normal(n) * np.exp(-t * 45)
    elif kind == "kick":
        n = int(0.30 * SR); t = np.arange(n) / SR
        f = 120 * np.exp(-t * 16) + 44
        y = np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-t * 11)
    elif kind == "snare":
        n = int(0.22 * SR); t = np.arange(n) / SR
        nz = rng.standard_normal(n)
        nz = np.convolve(nz, np.ones(6) / 6, mode="same")  # darken
        y = nz * np.exp(-t * 26) + 0.4 * np.sin(2 * np.pi * 190 * t) * np.exp(-t * 30)
    elif kind == "hat":
        n = int(0.07 * SR); t = np.arange(n) / SR
        y = np.diff(rng.standard_normal(n + 1)) * np.exp(-t * 90) * 0.55
    elif kind == "shaker":
        n = int(0.16 * SR); t = np.arange(n) / SR
        y = np.diff(rng.standard_normal(n + 1)) * np.sin(np.pi * t / 0.16) ** 2
        y *= 0.34
    elif kind == "wood":
        n = int(0.12 * SR); t = np.arange(n) / SR
        y = (np.sin(2 * np.pi * 840 * t) + 0.5 * np.sin(2 * np.pi * 1320 * t)) \
            * np.exp(-t * 55)
    elif kind == "tom":
        n = int(0.4 * SR); t = np.arange(n) / SR
        f = 150 * np.exp(-t * 6) + 70
        y = np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-t * 9)
    elif kind == "swell":          # water / wind / fire bed, one bar long
        n = int(2.6 * SR); t = np.arange(n) / SR
        nz = rng.standard_normal(n + 240)
        nz = np.convolve(nz, np.ones(240) / 240, mode="valid")[:n]
        y = nz * np.sin(np.pi * t / 2.6) ** 2 * 2.2
    else:
        raise ValueError(kind)
    return y * vel


# ---------------------------------------------------------------- composition
# scale: semitone offsets; prog: 4 chords (pitch-class sets rel. tonic),
# each held 2 bars -> 8-bar cycle. lead/arp/perc select the arrangement.
TRACKS = [
    # file,        place,    bpm, bars, root, scale,                prog, lead,     density, perc_style, seed
    ("town0", "洛阳",     92, 32, 62, [0, 2, 4, 7, 9],
     [[0, 4, 7], [7, 11, 2], [9, 0, 4], [5, 9, 0]], "flute", 0.55, "town", 101),
    ("town1", "成都",    102, 32, 67, [0, 2, 4, 7, 9],
     [[0, 4, 7], [9, 0, 4], [5, 9, 0], [7, 11, 2]], "pluck", 0.75, "town_lively", 202),
    ("town2", "建业",     84, 28, 69, [0, 2, 4, 7, 9],
     [[0, 4, 7], [5, 9, 0], [9, 0, 4], [7, 11, 2]], "flute", 0.45, "water", 303),
    ("dun0", "黄巾寨",   112, 32, 62, [0, 3, 5, 7, 10],
     [[0, 3, 7], [8, 0, 3], [3, 7, 10], [10, 2, 5]], "string", 0.65, "taiko", 404),
    ("dun1", "虎牢关",   122, 32, 64, [0, 1, 3, 5, 7, 8, 10],
     [[0, 3, 7], [0, 3, 7], [1, 5, 8], [10, 2, 5]], "string", 0.70, "heavy", 505),
    ("dun2", "长坂坡",   134, 36, 69, [0, 2, 3, 5, 7, 8, 10],
     [[0, 3, 7], [8, 0, 3], [3, 7, 10], [10, 2, 5]], "pluck", 0.85, "gallop", 606),
    ("dun3", "赤壁水寨", 104, 32, 60, [0, 3, 5, 7, 10],
     [[0, 3, 7], [5, 8, 0], [8, 0, 3], [7, 11, 2]], "bell", 0.55, "fire", 707),
    ("dun4", "定军山",   116, 32, 66, [0, 3, 5, 7, 10],
     [[0, 3, 7], [10, 2, 5], [8, 0, 3], [7, 11, 2]], "string", 0.70, "taiko", 808),
    ("dun5", "五丈原",    94, 32, 71, [0, 2, 3, 5, 7, 8, 11],
     [[0, 3, 7], [8, 0, 3], [5, 8, 0], [7, 11, 2]], "bell", 0.42, "sparse", 909),
]

# rhythm templates per bar: (beat offset, length in beats)
RHYTHMS = {
    "sparse": [[(0, 2), (2, 1.5), (3.5, 0.5)], [(0, 1), (1.5, 1.5), (3, 1)],
               [(0, 3), (3, 1)], [(0, 1.5), (2, 2)]],
    "mid":    [[(0, 1), (1, 0.5), (1.5, 0.5), (2, 1.5), (3.5, 0.5)],
               [(0, 0.5), (0.5, 0.5), (1, 1), (2, 1), (3, 1)],
               [(0, 1.5), (1.5, 0.5), (2, 1), (3, 0.5), (3.5, 0.5)],
               [(0, 2), (2, 0.5), (2.5, 0.5), (3, 1)]],
    "busy":   [[(0, 0.5), (0.5, 0.5), (1, 0.5), (1.5, 0.5), (2, 1), (3, 0.5), (3.5, 0.5)],
               [(0, 1), (1, 0.5), (1.5, 0.5), (2, 0.5), (2.5, 0.5), (3, 1)],
               [(0, 0.5), (0.5, 1), (1.5, 0.5), (2, 0.5), (2.5, 0.5), (3, 0.5), (3.5, 0.5)],
               [(0, 1.5), (1.5, 0.5), (2, 0.5), (2.5, 0.5), (3, 0.5), (3.5, 0.5)]],
}


def deg_to_midi(root, scale, deg):
    octv, idx = divmod(deg, len(scale))
    return root + 12 * octv + scale[idx]


def compose(spec):
    name, place, bpm, bars, root, scale, prog, lead, density, pstyle, seed = spec
    rng = np.random.default_rng(seed)
    spb = 60.0 / bpm                       # seconds per beat
    total_beats = bars * 4
    n_total = int(round(total_beats * spb * SR))
    mix = np.zeros(n_total)
    mel_bus = np.zeros(n_total)

    def add(buf, start_beat, y):
        i = int(round(start_beat * spb * SR)) % n_total
        end = i + len(y)
        if end <= n_total:
            buf[i:end] += y
        else:                              # wrap tail over the loop point
            buf[i:] += y[:n_total - i]
            rest = y[n_total - i:]
            while len(rest) > n_total:
                buf += rest[:n_total]
                rest = rest[n_total:]
            buf[:len(rest)] += rest

    def chord_at(bar):
        return prog[(bar // 2) % len(prog)]

    # ---- motif: 4 bars of (rhythm, scale degrees), random walk biased
    # to chord tones on strong beats; A' / B / A'' derive from it.
    rkey = "busy" if density > 0.72 else ("mid" if density > 0.5 else "sparse")
    motif = []
    deg = len(scale)                       # start on the octave tonic area
    for bar in range(4):
        rhythm = RHYTHMS[rkey][rng.integers(len(RHYTHMS[rkey]))]
        notes = []
        for off, dur in rhythm:
            step = int(rng.choice([-2, -1, -1, 0, 1, 1, 2, 3, -3]))
            deg = int(np.clip(deg + step, 1, 2 * len(scale) + 2))
            if off in (0, 2):              # strong beat: snap to chord tone
                chord = chord_at(bar)
                for cand in range(deg - 2, deg + 3):
                    if (deg_to_midi(root, scale, cand) - root) % 12 in chord:
                        deg = cand
                        break
            notes.append((off, dur, deg))
        motif.append(notes)
    motif[3][-1] = (motif[3][-1][0], motif[3][-1][1], len(scale))  # resolve

    for bar in range(bars):
        chord = chord_at(bar)
        phrase = (bar // 4) % 4            # 0=A 1=A' 2=B 3=A''
        half = bar // 16                   # second half: fuller arrangement
        mbar = motif[bar % 4]
        # --- lead melody
        for off, dur, d in mbar:
            dd = d + (2 if phrase == 2 else 0)          # B section lifts
            if phrase == 1 and bar % 4 == 3:
                dd = d - 1                              # A' ending turns down
            vel = 0.42 + 0.08 * (off in (0, 2))
            y = voice(lead, deg_to_midi(root, scale, dd), dur * spb, vel, rng)
            add(mel_bus, bar * 4 + off, y)
            if half and phrase in (2, 3):               # harmony a third up
                yh = voice(lead, deg_to_midi(root, scale, dd + 2),
                           dur * spb, vel * 0.42, rng)
                add(mel_bus, bar * 4 + off, yh)
            if lead == "pluck" and dur >= 1.5:          # pipa tremolo repeat
                for k in range(1, int(dur * 4)):
                    yt = voice("pluck", deg_to_midi(root, scale, dd),
                               0.25 * spb, vel * 0.35, rng)
                    add(mel_bus, bar * 4 + off + k * 0.25, yt)
        # --- bass: root / fifth / octave pattern by style
        broot = root - 24 + chord[0]
        if broot > root - 14:
            broot -= 12
        if pstyle == "gallop":
            pat = [(0, 0, .46), (0.5, 0, .30), (1, 0, .38), (1.5, 0, .30),
                   (2, 7, .42), (2.5, 0, .30), (3, 12, .38), (3.5, 7, .32)]
        elif pstyle in ("sparse", "water"):
            pat = [(0, 0, .44), (2, 7, .34)]
        elif pstyle.startswith("town"):
            pat = [(0, 0, .44), (1.5, 7, .30), (2, 0, .38), (3, 12, .32)]
        else:
            pat = [(0, 0, .48), (1, 0, .32), (2, 7, .42), (3, 0, .36),
                   (3.5, 10, .28)]
        for off, iv, vel in pat:
            add(mix, bar * 4 + off,
                voice("bass", broot + iv, 0.9 * spb, vel, rng))
        # --- pad (towns / sparse / fire) + arpeggio (elsewhere / 2nd half)
        if pstyle in ("town", "water", "sparse", "fire") or half:
            for pc in chord:
                m = root - 12 + pc
                if m < root - 12:
                    m += 12
                add(mix, bar * 4, voice("pad", m, 4 * spb, 0.075, rng))
        if pstyle not in ("sparse", "water") or half:
            arp_notes = [root - 12 + pc for pc in chord] + [root + chord[0]]
            steps = 8 if density > 0.6 else 4
            for s in range(steps):
                idx = [0, 1, 2, 3, 2, 1, 2, 3][s % 8]
                vel = 0.095 if s % 2 == 0 else 0.06
                add(mix, bar * 4 + s * 4 / steps,
                    voice("pluck", arp_notes[idx % len(arp_notes)],
                          0.5 * spb, vel, rng))
        # --- percussion
        def hit(kind, off, vel):
            add(mix, bar * 4 + off, perc(kind, vel * 0.62, rng))
        fill = (bar % 8 == 7)
        if pstyle == "town":
            hit("wood", 0, .30); hit("wood", 2, .24)
            for s in range(8):
                hit("shaker", s * 0.5, .10 if s % 2 else .16)
            if half:
                hit("kick", 0, .30); hit("kick", 2, .24)
        elif pstyle == "town_lively":
            hit("wood", 0, .34); hit("wood", 1.5, .22)
            hit("wood", 2, .30); hit("wood", 3.5, .22)
            for s in range(8):
                hit("shaker", s * 0.5, .12 if s % 2 else .18)
            hit("kick", 0, .34); hit("kick", 2, .28)
            if fill:
                for k in range(4):
                    hit("tom", 3 + k * 0.25, .3 + .08 * k)
        elif pstyle == "water":
            hit("swell", 0, .20)
            hit("wood", 0, .22); hit("wood", 2.5, .16)
            for s in range(4):
                hit("shaker", s + 0.5, .07)
        elif pstyle == "sparse":
            hit("taiko", 0, .42)
            if bar % 2 == 1:
                hit("taiko", 3, .26)
            hit("swell", 0, .10)
        elif pstyle == "fire":
            hit("swell", 0, .16)
            hit("taiko", 0, .55); hit("taiko", 2, .42)
            for s in range(8):
                hit("hat", s * 0.5, .08 if s % 2 else .13)
            if half:
                hit("snare", 1, .30); hit("snare", 3, .30)
        elif pstyle == "gallop":
            for s in range(8):
                hit("kick", s * 0.5, .42 if s % 2 == 0 else .26)
            hit("snare", 1, .34); hit("snare", 3, .34)
            hit("taiko", 0, .5)
            if fill:
                for k in range(4):
                    hit("tom", 3 + k * 0.25, .34 + .08 * k)
        elif pstyle == "heavy":
            hit("taiko", 0, .68); hit("taiko", 1.5, .4)
            hit("taiko", 2, .58); hit("taiko", 3.5, .44)
            hit("snare", 1, .36); hit("snare", 3, .36)
            for s in range(8):
                hit("hat", s * 0.5, .09 if s % 2 else .14)
            if fill:
                for k in range(4):
                    hit("taiko", 3 + k * 0.25, .4 + .1 * k)
        else:  # taiko
            hit("taiko", 0, .62); hit("taiko", 2, .5)
            if half:
                hit("taiko", 3.5, .36)
            hit("snare", 1, .30); hit("snare", 3, .30)
            for s in range(8):
                hit("hat", s * 0.5, .08 if s % 2 else .12)
            if fill:
                for k in range(4):
                    hit("tom", 3 + k * 0.25, .32 + .08 * k)

    # dotted-eighth echo on the melody bus (circular -> seamless)
    echo = np.zeros(n_total)
    delay = int(0.75 * spb * SR)
    for k in range(1, 5):
        echo += np.roll(mel_bus, delay * k) * (0.20 ** k)
    mix += mel_bus + echo

    # gentle generated-IR reverb, tail wrapped for a seamless loop
    ir_len = int(1.1 * SR)
    ir = rng.standard_normal(ir_len) * np.exp(-np.arange(ir_len) / (0.28 * SR))
    ir = np.convolve(ir, np.ones(24) / 24, mode="same")     # darken
    ir /= np.sqrt(np.sum(ir ** 2))          # unit energy: sane wet gain
    nfft = 1 << int(np.ceil(np.log2(n_total + ir_len)))
    wet = np.fft.irfft(np.fft.rfft(mix, nfft)
                       * np.fft.rfft(ir * 0.32, nfft), nfft)
    out = mix.copy()
    out += wet[:n_total]
    tail = wet[n_total:n_total + ir_len]
    out[:len(tail)] += tail

    # gentle lowpass (~5.5kHz one-pole, run over a doubled buffer so
    # the filter state is periodic and the loop seam stays clean)
    from scipy.signal import lfilter
    alpha = 1 - np.exp(-2 * np.pi * 5500 / SR)
    out = lfilter([alpha], [1, -(1 - alpha)],
                  np.concatenate([out, out]))[n_total:]
    # mastering: RMS in line with the existing town/field/boss tracks
    # (~0.17), soft-clipped peaks, final peak 0.88
    out *= 0.145 / np.sqrt(np.mean(out ** 2))
    out = np.tanh(out * 1.35) / np.tanh(1.35)
    peak = np.max(np.abs(out))
    if peak > 0.88:
        out *= 0.88 / peak
    pcm = np.clip(np.round(out * 32767), -32768, 32767).astype("<i2")
    path = os.path.join(ROM, f"music_{name}.pcm")
    pcm.tofile(path)
    secs = n_total / SR
    rms = float(np.sqrt(np.mean(out ** 2)))
    print(f"music_{name}.pcm {place} {bpm}bpm {bars}bars "
          f"{secs:.1f}s {os.path.getsize(path)} bytes rms={rms:.3f}")
    assert 60 <= secs <= 90
    return path


if __name__ == "__main__":
    for spec in TRACKS:
        compose(spec)
    print("done: 9 tracks")
