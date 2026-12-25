# /// script
# requires-python = ">=3.10"
# dependencies = ["numpy", "pillow"]
# ///
"""Make the Switch Axe of Portable 3rd for our ISO: build/new_files/3915.bin (the weapon), 6657.bin (its moves), 19.bin (its name).

  uv run mod/tools/switch_axe.py [file of the weapon in P3, 1713-1738]     then: mod/build.sh iso

It is weapon type 11 with code of its own (mod/src/axe.c), so the moves keep their speed and their numbers: slot n of table 1 of
the P3 file 1417 is slot n of tables 4 and 5 here, motion 0x578 + n. File 1421, which looks similar, is the hunting horn.
Slots 0x30-0x33 of tables 0 and 1: stance and run of the axe, stance and run of the sword; the code copies them to 1 and 4."""
import pathlib, struct, sys
import numpy as np
import mhdata, model, motion as mo, sound
ROOT = pathlib.Path(__file__).resolve().parents[2]
ICONS, P3_ICONS = 5355, 0x9297C40 # FU: a file; P3: an address in ram.bin
SOUND = 6658 # Head, recordings, table; the recordings themselves go into our code: axe_sound.raw, see mod/src/axe_sound.c
WEAPON, MOVES, LONG_SWORD, SKELETON = 3915, 6657, 3404, 3423 # numbers of files; the last is a long sword for its bones
TEXTS, NAMES, RECORD = 19, 0x23D4B, 733 # the English texts, its list of melee weapons, our record (MOD_AXE_RECORD)
SWITCH_AXE = 1417 # the moves in P3
BASIC = {1: "0:01", 2: "0:02", 3: "0:03", 4: "0:04", 5: "0:09", 6: "0:0c", 7: "0:0d", 0x30: "0:01", 0x31: "0:04", 0x32: "0:14", 0x33: "0:18"}
LOOPS = {1, 4, 0x30, 0x31, 0x32, 0x33} # stances and runs; 2 draw, 3 and 5 sheathe, 6 and 7 side steps

def fit(t, v, tol):
    """Few keys for a sampled channel: split at the worst place until the curve is close enough."""
    t, v = np.asarray(t, float), np.asarray(v, float); g = np.gradient(v, t) if len(t) > 1 else np.zeros(1); keep = {0, len(t) - 1}
    def rec(a, b):
        if b - a < 2: return
        h = t[b] - t[a]; u = (t[a:b + 1] - t[a]) / h
        c = (2*u**3 - 3*u**2 + 1) * v[a] + (u**3 - 2*u**2 + u) * h * g[a] + (3*u**2 - 2*u**3) * v[b] + (u**3 - u**2) * h * g[b]
        e = abs(c - v[a:b + 1]); k = int(e.argmax())
        if e[k] > tol: keep.add(a + k); rec(a, a + k); rec(a + k, b)
    rec(0, len(t) - 1)
    s = lambda x: int(np.clip(round(x), -32768, 32767))
    return [(int(t[k]), s(v[k]), s(g[k]), s(g[k])) for k in sorted(keep)]

def sample(m, times):
    """rotation matrices and places of the 21 bones, relative to their parents"""
    return [mo.local(m, mo.FU_REST, t) for t in times]

def make(poses, times):
    """Motion of FU from poses [(R, place)] of each time. Bone 1 moves the hunter; only bones 1 and 2 have a place."""
    out = []
    for b in range(21):
        ch = {}
        if b != 1 and b != 0:
            r = np.unwrap(np.array([mo.euler(p[b][0]) for p in poses]), axis=0) * 16384 / (2 * np.pi)
            for j, c in enumerate((8, 16, 32)):
                x = r[:, j]; ch[c] = fit(times, x - 16384 * round(x.mean() / 16384), 48)
        if b in (1, 2):
            for j, c in enumerate((64, 128, 256)):
                x = np.array([p[b][1][j] for p in poses]) * 16
                if b == 2 or abs(x).max() > 1: ch[c] = fit(times, x, 2)
        out.append(ch)
    return out

def moves():
    fu = mhdata.Data(next(p for p in ROOT.glob("*.iso") if "Unite" in p.name)); p3 = mhdata.Data(next(p for p in ROOT.glob("*.iso") if "3rd" in p.name))
    old = fu.read(LONG_SWORD); T = [list(t) for t in mo.tables(old, False)]; new = {}
    L = {k: mo.to_fu(m) for k, m in mo.whole(p3.read(SWITCH_AXE), True)}
    def add(table, n, name, loop):
        # the keys of P3 as they are, except the hips (2) and the waist (9), which to_fu calculated for every second frame
        m = [dict(c) for c in L[name]]; t = np.arange(0, mo.length(m) + 1, 2); few = make(sample(m, t), t)
        for b in range(2, 21):
            for c in (8, 16, 32): m[b].setdefault(c, [(0, 0, 0, 0)])
        for b in (2, 9): m[b] = few[b]
        new[table, n] = m, loop
        for k in (table, table + 1): T[k] += [mo.NONE] * (n + 1 - len(T[k])); T[k][n] = 0
    for k in (4, 5): T[k] = [mo.NONE] * len(T[k]) # none of the long sword's attacks
    for n, name in BASIC.items(): add(0, n, name, n in LOOPS)
    for name in L:
        if name[0] == "1": add(4, int(name[2:], 16), name, False)
    add(4, 0x2C, "2:15", False); add(4, 0x2D, "2:17", False) # the blade bounces off: axe, sword
    add(2, 0xB, "2:01", False)
    # a loop flag is a word of the header; take those of the long sword's stance and draw
    flag = {k: struct.unpack_from("<I", old, mo.tables(old, False)[0][1 if k else 2] + 12)[0] for k in (True, False)}
    # the file again: 7 tables, then the motions
    head = 8 * len(T); at = []
    for t in T: at.append(head); head += 4 * len(t)
    body, seen, loops = bytearray(), {}, {}
    def put(raw):
        o = head + len(body); body.extend(raw + bytes(-len(raw) % 4)); return o
    for k, t in enumerate(T):
        for n, o in enumerate(t):
            if o == mo.NONE: continue
            if (k & ~1, n) in new:
                m, loop = new[k & ~1, n]; part = m[9:] if k & 1 else m[:9]
                t[n] = put(mo.write_fu(part, flag[loop]))
            else:
                if o not in seen: seen[o] = put(old[o:o + struct.unpack_from("<I", old, o + 8)[0]])
                t[n] = seen[o]
    return b"".join(struct.pack("<2I", len(t), a) for t, a in zip(T, at)) + b"".join(struct.pack(f"<{len(t)}I", *t) for t in T) + bytes(body), fu, p3

def names(fu):
    """The English texts with the name of the weapon. Three records in a row are called "dummy": together they have the room."""
    b = bytearray(fu.read(TEXTS)); at = lambda n: struct.unpack_from("<I", b, NAMES + 4 * n)[0]
    o = NAMES + at(RECORD); assert b[o:o + 18] == b"dummy\0" * 3
    b[o:o + 12] = b"Switch Axe\0\0"; struct.pack_into("<I", b, NAMES + 4 * (RECORD + 1), at(RECORD + 2)); return bytes(b)

def cell(b, image, x, y):
    """TMH: {place of the byte of a pixel, bits, palette [(r, g, b, a)]} of an image, which is stored in blocks of 16 bytes x 8 rows"""
    p = 16
    for k in range(image + 1):
        more, = struct.unpack_from("<I", b, p + 12); size, _, mode, w, h = struct.unpack_from("<3I2H", b, p + 16); q = p + 16 + size
        if k < image: p = q + (struct.unpack_from("<I", b, q)[0] if more == 1 else 0)
    size, _, kind, _ = struct.unpack_from("<4I", b, q); raw = b[q + 16:q + size]; assert mode in (4, 5) and kind in (1, 2, 3), (mode, kind)
    if kind == 3: pal = [tuple(raw[i:i + 4]) for i in range(0, len(raw), 4)]
    else:
        bits = (5, 5, 5, 1) if kind == 1 else (4, 4, 4, 4); pal = []
        for v, in struct.iter_unpack("<H", raw):
            c = []
            for n in bits: c.append((v & (1 << n) - 1) * 255 // ((1 << n) - 1)); v >>= n
            pal.append(tuple(c))
    s = 2 if mode == 4 else 1; bx, row = x // s, w // s
    return p + 32 + y // 8 * 8 * row + bx // 16 * 128 + y % 8 * 16 + bx % 16, (4 * (x % 2) if mode == 4 else None), pal

def icons(fu):
    """The sheet of icons with those of the Switch Axe of P3 in free places: 24 x 24, 16 x 16, and 12 x 16 for the names of hunters"""
    b = bytearray(fu.read(ICONS)); p3 = (ROOT / "build/p3rd/ram.bin").read_bytes()[P3_ICONS - 0x8800000:][:0x60000]; assert b[:4] == p3[:4] == b".TMH"
    def pixel(image, x, y):
        at, half, pal = cell(p3, image, x, y); v = p3[at]; return pal[v if half is None else v >> half & 15]
    for image, x0, y0, x1, w, h, sw in ((0, 144, 144, 0, 24, 24, 24), (4, 96, 96, 24, 16, 16, 16), (4, 96, 96, 40, 12, 16, 16)):
        for y in range(h):
            for x in range(w):
                c = pixel(image, x0 + (x * sw + sw // 2) // w, y0 + y); at, _, pal = cell(b, 1, x1 + x, 72 + y)
                key = lambda i: (abs(pal[i][3] - c[3]) * 4 + sum(abs(p - q) for p, q in zip(pal[i], c)) * (c[3] > 0), i)
                b[at] = min(range(min(len(pal), 256)), key=key)
    return bytes(b)

def main():
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 1713; out = ROOT / "build/new_files"; out.mkdir(parents=True, exist_ok=True)
    b, fu, p3 = moves(); (out / f"{MOVES}.bin").write_bytes(b); w = model.weapon(p3.read(n), fu.read(SKELETON)); (out / f"{WEAPON}.bin").write_bytes(w)
    (out / f"{TEXTS}.bin").write_bytes(names(fu)); (out / f"{ICONS}.bin").write_bytes(icons(fu))
    head, first, table, recordings = sound.axe(fu, p3)
    for k, x in enumerate((head, first, table)): (out / f"{SOUND + k}.bin").write_bytes(x)
    (out / "axe_sound.raw").write_bytes(recordings); print(f"sound: {len(recordings)} bytes of recordings")
    print(f"moves {len(b)} bytes (long sword {len(fu.read(LONG_SWORD))}), weapon {len(w)} bytes")
    again = dict(mo.whole(b, False)); print("motions", len(again), "bones", {len(m) for m in again.values()})
if __name__ == "__main__": main()
