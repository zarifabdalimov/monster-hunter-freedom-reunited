# /// script
# requires-python = ">=3.10"
# dependencies = ["numpy", "pillow"]
# ///
"""Put the new motions of Portable 3rd into the motion files of this game's weapons.      Then: mod/build.sh iso

  uv run mod/tools/new_moves.py

Writes build/new_files/<motion file>.bin. The old motions keep their places; the new ones lie behind them, in slots of
tables 4 and 5 (motion 0x578 + slot) which the game leaves empty, or behind the last slot. The code is mod/src/<weapon>.c.
Writes more_sounds.raw, too: the sounds of mod/src/more_sounds.h, for mod/src/sounds.c."""
import pathlib, struct
import mhdata, motion as mo, sound
from switch_axe import converted
ROOT = pathlib.Path(__file__).resolve().parents[2]
# weapon: (file here, file of P3, {slot here: motion of P3})
WEAPONS = {"great sword": (3397, 1410, {0x9: "1:0b", 0x20: "1:20", 0x21: "1:21", 0x22: "1:22", 0x23: "1:23", 0x24: "1:24", 0x25: "1:25", 0x26: "1:26", 0x27: "1:27", 0x28: "1:28"}),
           "lance": (3400, 1413, {0x20 + k: f"1:{k:02x}" for k in (7, 8, 9, 0xD, *range(0x11, 0x13), *range(0x14, 0x1C))}),
           "dual blades": (3403, 1420, {**{0x1F + k: f"1:{k:02x}" for k in range(1, 0x14)}, 0x33: "0:14", 0x34: "0:15", 0x35: "0:16"}),
           "hunting horn": (3405, 1421, {2: "1:02", 3: "1:03", 5: "1:08", 6: "1:09", 0x106: "0:06", # in the places of the old ones, which sound the same
               **{0x20 + k: f"1:{k:02x}" for k in (6, 7, 0xD, 0xE, 0xF, 0x10, 0x14, 0x15, 0x16, 0x17, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x28, 0x29, 0x2A)}}),
           "sword and shield": (3401, 1411, {0x12: "1:12", 0x13: "1:13", 0x14: "1:14", 0x15: "1:15", 0x18: "1:18", 0x19: "1:04", 0x1A: "1:01", 0x1B: "1:02", 0x1C: "1:06", 0x1D: "2:0d", 0x1E: "1:1e"}),
           "hammer": (3399, 1412, {0x20 + k: f"1:{k:02x}" for k in (1, 3, 5, 9, 0xA, 0xB, 0x1E, 0x22, 0x23, 0x24, 0x28, 0x29, 0x2A, 0x2B, 0x2C)}),
           "long sword": (3404, 1416, {0x9: "1:1b", 0xB: "1:1c", 0xC: "1:1d"}),
           "gunlance": (3406, 1418, {**{k: f"1:{k:02x}" for k in range(0x1B, 0x26)}, 0x26: "0:13", 0x27: "0:14", 0x28: "0:15"}),
           "bow": (3407, 1419, {0x15: "1:16"}),
           "heavy bowgun": (3398, 1414, {0x10B: "0:0b", 0x10C: "0:0c", 0x10D: "0:0d", 0x22: "1:22",
                                         **{n: f"1:{n:02x}" for n in range(0x24, 0x30)}}),
           "light bowgun": (3402, 1415, {0x10B: "0:0b", 0x10C: "0:0c", 0x10D: "0:0d", 0x10E: "0:0e", 0x22: "1:22", 0x23: "1:23"})}

# the attacks of the game that nothing uses any more: new motions take their place in the file
UNUSED = {"hammer": [1, 3, 5, 7, 9, 0xA, 0xB], "dual blades": [1, 2, 3, 4, 5, 6, 7, 9, 0xA, 0xB, 0xD],
          "hunting horn": [2, 3, 5, 6, 8, 0xB, 0x10, 0x11, 0x15, 0x1B, 0x1C, 0x1F, 0x20, 0x106]}

def places(slot): return ((0, slot - 0x100), (1, slot - 0x100)) if slot >= 0x100 else ((4, slot), (5, slot)) # legs, body; 0x106: motion 0x3E8 + 6

LIMIT = 347572 # the largest motion file that is known to work, the one of the Switch Axe
THIN = {"gunlance": 4, "heavy bowgun": 5} # its motions are too long for that: keys that change the curve by no more than this are left out (4: 0.09 degrees)

def thin(m, most):
    for v in (v for b in m for v in b.values()):
        j = 1
        while j < len(v) - 1:
            (a, *_), (t, *_), (e, *_) = v[j - 1:j + 2]
            if a < t < e and all(abs(mo.curve([v[j - 1], v[j + 1]], x) - mo.curve(v[j - 1:j + 2], x)) <= most for x in ((a + t) / 2, t, (t + e) / 2)): del v[j]
            else: j += 1
    return m

def extend(old, p3, new, unused=(), most=0):
    b = bytearray(old + bytes(-len(old) % 4)); T = mo.tables(old, False); L = dict(mo.whole(p3, True)); free = []
    starts = sorted({a for t in T for a in t if a != mo.NONE} | {len(old)} | {struct.unpack_from("<I", old, 8 * k + 4)[0] for k in range(7)})
    for k, slot in (x for s in unused for x in places(s)):
        a = T[k][slot]; assert sum(t.count(a) for t in T) == 1; free.append([a, starts[starts.index(a) + 1]]); T[k][slot] = mo.NONE
    def put(d):
        d += bytes(-len(d) % 4)
        for r in sorted(free, key=lambda r: r[1] - r[0]):
            if r[1] - r[0] >= len(d): a = r[0]; b[a:a + len(d)] = d; r[0] += len(d); return a
        b.extend(d); return len(b) - len(d)
    loops = mo.loops(p3); data = {}
    for slot, name in new.items():
        m = converted(L[name]); m = thin(m, most) if most else m
        for (k, n), half in zip(places(slot), (m[:9], m[9:])): data[k, n] = mo.write_fu(half, *loops[name])
    at = {x: put(data[x]) for x in sorted(data, key=lambda x: -len(data[x]))} # the large ones first: less room is lost
    for k in sorted({k for k, _ in data}):
        mine = {n: a for (j, n), a in at.items() if j == k}; t = T[k] + [mo.NONE] * (max(mine) + 1 - len(T[k])); table, = struct.unpack_from("<I", b, 8 * k + 4)
        for n, a in mine.items(): assert t[n] == mo.NONE, f"slot {n:x} of table {k} is in use"; t[n] = a
        if len(t) > len(T[k]): table = len(b); b += bytes(4 * len(t))
        struct.pack_into("<2I", b, 8 * k, len(t), table); struct.pack_into(f"<{len(t)}I", b, table, *t)
    return bytes(b)

if __name__ == "__main__":
    find = lambda s: mhdata.Data(next(p for p in ROOT.glob("*.iso") if s in p.name)); fu, p3 = find("Unite"), find("3rd")
    out = ROOT / "build/new_files"; out.mkdir(parents=True, exist_ok=True)
    for name, (here, there, new) in WEAPONS.items():
        old = fu.read(here); b = extend(old, p3.read(there), new, UNUSED.get(name, ()), THIN.get(name, 0)); assert len(b) <= LIMIT; (out / f"{here}.bin").write_bytes(b)
        got = dict(mo.whole(b, False)); print(f"{name}: file {here}, {len(old)} -> {len(b)} bytes,", ", ".join(f"{(0x578 if s < 0x100 else 0x2E8) + s:x} = {n} ({mo.length(got['%d:%02x' % places(s)[0]])} frames)" for s, n in new.items()))
    b = sound.more(p3, (ROOT / "mod/src/more_sounds.h").read_text()); (out / "more_sounds.raw").write_bytes(b); print(f"sounds that this game does not have (mod/src/more_sounds.h): {len(b)} bytes")
