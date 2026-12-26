# /// script
# requires-python = ">=3.10"
# dependencies = ["numpy"]
# ///
"""Which sounds of a weapon of Portable 3rd are in this game already, and under which number: most are, recorded again at another rate.

  uv run mod/tools/compare_sounds.py <weapon> [number ...]        lance, sword, hammer, horn, .. (WEAPONS in sound.py); half a minute
  uv run mod/tools/compare_sounds.py hunter 8 15 98               the sounds all hunters share, against file 5435 of this game (shout_at)

Prints for each number of P3 the most similar one of any weapon of this type here: 0.9 and more is the same recording, below 0.6 another one.
A number whose program is 0 is different for each weapon model: look at the models that both games have, their other numbers are near 1.0, too.
What is missing goes into mod/src/more_sounds.h."""
import pathlib, struct, sys
import numpy as np
import mhdata, sound
ROOT = pathlib.Path(__file__).resolve().parents[2]
F0, F1 = (0, 60, 115, 98, 122), (0, 0, -52, -55, -60)

def decode(raw, rate, to=8000):
    """the ADPCM of the PSP: 16 bytes are 28 values; at one rate for all"""
    out, a, b = [], 0, 0
    for i in range(0, len(raw) - 15, 16):
        shift, f = raw[i] & 15, min(raw[i] >> 4, 4)
        if raw[i + 1] == 7: break
        for byte in raw[i + 2:i + 16]:
            for d in (byte & 15, byte >> 4): a, b = max(-32768, min(32767, ((d - 16 if d > 7 else d) << 12 >> shift) + (a * F0[f] + b * F1[f] >> 6))), a; out.append(a)
    if len(out) < 200: return None
    n = int(len(out) * to / rate); s = np.fft.rfft(out); k = n // 2 + 1; return np.fft.irfft(np.pad(s, (0, max(0, k - len(s))))[:k], n)

def like(a, b):
    n = 1 << int(np.ceil(np.log2(len(a) + len(b)))); c = np.fft.irfft(np.fft.rfft(a, n) * np.conj(np.fft.rfft(b, n)), n); return c.max() / (np.linalg.norm(a) * np.linalg.norm(b) + 1e-9)

def bank(table, head, raw, numbers):
    """{number: sound}"""
    P, S, V = sound.parse(head); r = {}; done = {}
    for n in numbers:
        e = table[16 + 32 * n:][:32]
        for x in P[e[6]][1] if e[0] == 1 and e[6] in P else ():
            if x[2] <= e[7] <= x[3]:
                k = struct.unpack_from("<H", S[struct.unpack_from("<H", x, 12)[0]], 10)[0]
                if k not in done: done[k] = decode(raw[V[k][0]:V[k][0] + V[k][1]], V[k][3])
                if done[k] is not None: r[n] = done[k]
    return r

if __name__ == "__main__":
    if len(sys.argv) < 2: raise SystemExit(__doc__)
    fu, p3 = (mhdata.Data(next(p for p in ROOT.glob("*.iso") if s in p.name)) for s in ("Unite", "3rd")); name = sys.argv[1].upper(); want = [int(n) for n in sys.argv[2:]]
    count = lambda t: struct.unpack_from("<I", t, 12)[0]
    if name == "HUNTER":
        t, h, r = (p3.read(k) for k in sound.HUNTER); there = {"": bank(t, h, r, want or range(count(t)))}; t = fu.read(5435); here = {5434: bank(t, fu.read(5434), fu.read(5433), range(count(t)))}
    else:
        kind, (_, tab, head, first) = next((k, w) for k, w in sound.WEAPONS.items() if w[0] == name); t = p3.read(tab); ends = [w[1] for w in sound.WEAPONS.values()] + [2114, 2327, 2581]
        want = want or range(count(t)); there = {"": bank(t, p3.read(head), p3.read(head - 1), want)}
        if any(t[16 + 32 * n] == 1 and t[22 + 32 * n] == 0 for n in want): # of the models
            for h in range(head + 2, min(e for e in ends if e > head), 2): there[h] = bank(t, p3.read(h), p3.read(h - 1), want)
        boot = (ROOT / "extracted/BOOT.BIN").read_bytes(); at = lambda a: a - 0x8801A4C; t = fu.read(sound.TABLE); here = {}
        for m in range(553):
            h, r = struct.unpack_from("<2H", boot, at(0x89A989C) + 4 * m)
            if boot[at(0x8978488) + m] == kind and h < 6657 and h not in here and fu.read(h)[:4] == b"Head": here[h] = bank(t, fu.read(h), fu.read(r), range(1, 32))
    for h, b in there.items():
        print(f"model {h}:" if h else "all models:", " ".join("{}={}({:.2f})".format(n, *max(((m, like(a, x)) for q in here.values() for m, x in q.items()), key=lambda y: y[1])) for n, a in b.items()))
