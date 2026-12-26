# /// script
# requires-python = ">=3.10"
# dependencies = ["numpy", "pillow"]
# ///
"""Make the Switch Axes of Portable 3rd for our ISO, in build/new_files.      Then: mod/build.sh iso

  uv run mod/tools/switch_axe.py

6657.bin the moves, 6658.bin the table of sounds, 19.bin names, 5355.bin icons, more/ models and sounds
of all 26 models (mod/src/files.c), axe_*.raw what mod/src/axe_tables.c takes into our code: the tables of the weapons.

It is weapon type 11 with code of its own (mod/src/axe.c), so the moves keep their speed and their numbers: slot n of table 1 of
the P3 file 1417 is slot n of tables 4 and 5 here, motion 0x578 + n. File 1421, which looks similar, is the hunting horn.
Slots 0x30-0x33 of tables 0 and 1: stance and run of the axe, stance and run of the sword; the code copies them to 1 and 4."""
import pathlib, struct, sys
import numpy as np
import mhdata, model, motion as mo, sound
from axe_recipes import translate
ROOT = pathlib.Path(__file__).resolve().parents[2]
ICONS, P3_ICONS = 5355, 0x9297C40 # FU: a file; P3: an address in ram.bin
SOUND = 6658 # the table; the recordings of the weapon type go into our code: axe_sound.raw, see mod/src/axe_sound.c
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

def converted(m):
    """A motion of P3 for our bones: its keys as they are, except the hips (2) and the waist (9), which to_fu calculates for
    every second frame"""
    m = [dict(c) for c in mo.to_fu(m)]; t = np.arange(0, mo.length(m) + 1, 2); few = make(sample(m, t), t)
    for b in range(2, 21):
        for c in (8, 16, 32): m[b].setdefault(c, [(0, 0, 0, 0)])
    for b in (2, 9): m[b] = few[b]
    return m

def moves():
    fu = mhdata.Data(next(p for p in ROOT.glob("*.iso") if "Unite" in p.name)); p3 = mhdata.Data(next(p for p in ROOT.glob("*.iso") if "3rd" in p.name))
    old = fu.read(LONG_SWORD); T = [list(t) for t in mo.tables(old, False)]; new = {}
    L = dict(mo.whole(p3.read(SWITCH_AXE), True))
    def add(table, n, name, loop):
        new[table, n] = converted(L[name]), loop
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

# The tables of the weapons. FU: addresses in BOOT.BIN. P3: addresses in ram.bin; it has 71 Switch Axes, of 26 models.
FU_BASE, RECORDS, RECIPES, FORGE, TYPES, BANKS, ABOUT = 0x8801A4C, 0x8959FCC, 0x894F9C4, 0x894932C, 0x8978488, 0x89A989C, 0x899A1FC
P3_RECORDS, P3_RECIPES, P3_FORGE, P3_NAMES, P3_SHARP, P3_ITEMS, FU_ITEMS = 0x898D5D4, 0x8996D24, 0x899ECD4, 0x8A6753E, 0x897D728, 0x8A46690, 35993
AXES, MODELS, FORGED, FU_RECORDS, FU_MODELS, FU_FORGED, TYPE, FILES = 71, 26, 19, 1150, 553, 816, 11, 39458 # the last: number of the first file in more/

def texts(b, t, count):
    out = []
    for k in range(count):
        o = t + struct.unpack_from("<I", b, t + 4 * k)[0]; out.append(b[o:b.find(b"\0", o)].decode("utf8", "replace").strip())
    return out

def tables(fu):
    """{name: bytes}: the tables of FU, longer. Weapon n of P3 is record FU_RECORDS + n, its model m is FU_MODELS + m"""
    boot = (ROOT / "build/ULES01213/BOOT.BIN").read_bytes(); ram = (ROOT / "build/p3rd/ram.bin").read_bytes()
    f = lambda a, n: boot[a - FU_BASE:][:n]; g = lambda a, form: struct.unpack_from(form, ram, a - 0x8800000)
    item = translate(texts(ram, P3_ITEMS - 0x8800000, 980), texts(fu.read(TEXTS), FU_ITEMS, 1261)); new = lambda n: FU_RECORDS + n if n else 0
    def materials(row):
        m = {}
        for i, n in zip(row[::2], row[1::2]):
            if i: m[item[i]] = m.get(item[i], 0) + n
        assert len(m) <= 4 and all(0 < n < 100 for n in m.values()); m = [x for p in m.items() for x in p]; return m + [0] * (8 - len(m))
    records, recipes, forge = bytearray(f(RECORDS, 24 * FU_RECORDS)), bytearray(f(RECIPES, 28 * FU_RECORDS)), bytearray(f(FORGE, 26 * FU_FORGED))
    for n in range(AXES + 1):
        r = bytes(ram[P3_RECORDS - 0x8800000 + 28 * n:][:28]); model, rarity, price, row, level, attack = struct.unpack_from("<2HI2BH", r)
        # hidden elements (below 0 in P3) need a skill that FU does not have; +0x13 is the phial, +0x15 the place in lists
        element, value, state, power = (x if x < 128 or k % 2 == 0 else 0 for k, x in enumerate(r[14:18])); element, state = element * (value > 0), state * (power > 0)
        records += struct.pack("<H2BI2BH2B4B2B4B", FU_MODELS + model, rarity, 0, price, row, level, attack, r[12], r[13], element, value, state, power, r[18], r[19], 0, r[24], 0, 0)
        recipes += struct.pack("<14H", *materials(g(P3_RECIPES + 36 * n, "<8H")), *map(new, g(P3_RECIPES + 36 * n + 16, "<4H")), 0, 0)
    first = FU_RECORDS + 2 # the axe that was here first is now a copy of the second of P3
    records[24 * RECORD:24 * RECORD + 24] = records[24 * first:24 * first + 24]
    recipes[28 * RECORD + 16:28 * RECORD + 28] = recipes[28 * first + 16:28 * first + 28]
    for n in range(FORGED):
        r = g(P3_FORGE + 36 * n, "<2B17H"); forge += struct.pack("<2B9H4BH", 5, r[1], new(r[2]), *materials(r[3:11]), r[11], r[12], 0, 0, 0xFFFF)
    forge += b"\xff" + bytes(25); names = [x.replace("í", "i").replace("ð", "d").encode("ascii") for x in ["dummy"] + texts(ram, P3_NAMES - 0x8800000, AXES + 1)[1:]] # FU has no letters for í and ð
    banks = b"".join(struct.pack("<2H", FILES + MODELS + m, FILES + 2 * MODELS + m) for m in range(MODELS)); types = bytearray(f(TYPES, FU_MODELS)) + bytes([TYPE] * MODELS); types[WEAPON - 0xD50] = TYPE
    old = bytearray(f(BANKS, 4 * FU_MODELS)); old[4 * (WEAPON - 0xD50):4 * (WEAPON - 0xD50) + 4] = banks[4:8]
    # sharpness: six colours in P3, seven here: the last one stays empty
    sharp = b"".join(struct.pack("<7H", *(g(P3_SHARP + 12 * k, "<5H")), 450, 450) for k in range(40))
    about = f(ABOUT, 2 * FU_RECORDS) + struct.pack("<H", 0xFFF0) * (AXES + 1)
    return {"records": bytes(records), "recipes": bytes(recipes), "forge": bytes(forge), "types": bytes(types), "banks": bytes(old) + banks, "sharp": sharp, "about": about,
            "names": b"".join(x[:23].ljust(24, b"\0") for x in names)}

def main():
    out = ROOT / "build/new_files"; more = out / "more"; more.mkdir(parents=True, exist_ok=True)
    b, fu, p3 = moves(); (out / f"{MOVES}.bin").write_bytes(b); bones = fu.read(SKELETON); models = [model.weapon(p3.read(1713 + m), bones) for m in range(MODELS)]
    (out / f"{TEXTS}.bin").write_bytes(names(fu)); (out / f"{ICONS}.bin").write_bytes(icons(fu))
    recordings, banks, table = sound.axe(fu, p3); (out / f"{SOUND}.bin").write_bytes(table); (out / "axe_sound.raw").write_bytes(recordings)
    for n in (WEAPON, SOUND + 1, SOUND + 2): (out / f"{n}.bin").unlink(missing_ok=True) # from an older version
    files = models + [h for h, _ in banks] + [d for _, d in banks]; at = [0]
    for k, x in enumerate(files): (more / f"{k}.bin").write_bytes(x); at.append(at[-1] + (len(x) + 2047) // 2048)
    (out / "axe_files.raw").write_bytes(struct.pack(f"<{len(at)}I", *at))
    for n, x in tables(fu).items(): (out / f"axe_{n}.raw").write_bytes(x)
    print(f"{len(files)} files of models and sounds, {2 * at[-1]} KB; {len(recordings)} bytes of recordings in our code; moves {len(b)} bytes")
if __name__ == "__main__": main()
