# /// script
# requires-python = ">=3.10"
# dependencies = ["numpy", "pillow"]
# ///
"""The effects of the Switch Axe of Portable 3rd (sparks, glow, blast) for mod/src/effects.c.

  uv run mod/tools/axe_effects.py        makes build/new_files/axe_effects.raw from the ISO of P3 in the project folder

A set of P3 is one file: {count, size, offsets} of effects; an effect {n, offset of its emitters, n - 1 offsets of particles}, see
mod/src/effects.c for both. It stays as it is. A particle shows a group of a model of a bank, a file {-, pmo, TMH}. Of the
banks only the groups that the set uses are taken, as triangles of points {s16 u, v, x, y, z}, and the pictures of these.

The result: {offset of the set, offsets of 8 banks (0: not used)}; a bank {groups, offset of each group (0: not used)}; a group
{scale x y z, scale and place of u, v; count, then {u16 corners, u16 1: numbers of 16 bits, picture, points, numbers of the points}};
a picture {width, height, format, kind of colors, pixels, colors}. All places are offsets in the whole."""
import pathlib, struct, sys
sys.path.insert(0, str(pathlib.Path(__file__).parent))
import mhdata, model

ROOT = pathlib.Path(__file__).resolve().parents[2]
SET, BANKS = 5128, [5103, 5104, 5105, 5106, 5107, 5108, None, 5127]
NEAR = 7 # bank 6 means "as the kind of the emitter says", which is 7 for all in this set

def used(s):
    """{bank: groups} of a set"""
    n, = struct.unpack_from("<I", s); out = {}
    for o in struct.unpack_from(f"<{n}I", s, 8):
        c, = struct.unpack_from("<I", s, o)
        for e in struct.unpack_from(f"<{c - 1}I", s, o + 8):
            p = o + e; size = struct.unpack_from("<8i", s, p + 0x14); at = p + 0x120 + size[0] + size[1]
            g = {x for x in struct.unpack_from("<4i", s, p + 0xBC) if x >= 0}
            for k in range(at, at + size[2] - 7, 8):
                t, v = struct.unpack_from("<2I", s, k)
                if t >= 0xFFFFFFFE: break
                g.add(v)
            bank = s[p + 0x42]; out.setdefault(NEAR if bank == 6 else bank, set()).update(g)
    return out

def pictures(t):
    """[(width, height, format, pixels, kind of colors, colors)] of a TMH"""
    assert t[:4] == b".TMH"; out, o = [], 16
    for _ in range(struct.unpack_from("<I", t, 8)[0]):
        size, = struct.unpack_from("<I", t, o); a, _, fmt, w, h = struct.unpack_from("<3I2H", t, o + 16); q = o + 16 + a
        b, _, kind, _ = struct.unpack_from("<4I", t, q); out.append((w, h, fmt, t[o + 32:q], kind, t[q + 16:q + b])); o += size
    return out

def groups(m, want):
    """{group: (scale, uv, [(picture, [vertex])])} of a pmo of version 102"""
    H = struct.unpack_from("<I4f2H8I", m, 8); assert m[4:7] == b"102"; out = {}
    for i in want:
        h = struct.unpack_from("<8f2I4H", m, H[7] + 0x30 * i); draws = []
        for j in range(h[13], h[13] + h[12]):
            g = struct.unpack_from("<2BH3I", m, H[8] + 16 * j); mat = m[H[11] + 16 * (h[11] + g[0]):][:16]; tri = []
            for vt, prim, va, idx, _ in model.display_list(m, H[12] + g[3]):
                size, lay = model.layout(vt); assert lay["uv"][1] == "<2H" and lay["p"][1] == "<3h", (vt, lay)
                V = [struct.pack("<2H3h", *struct.unpack_from("<2H", m, va + size * q + lay["uv"][0]), *struct.unpack_from("<3h", m, va + size * q + lay["p"][0])) for q in idx]
                for q in (range(0, len(V) - 2, 3) if prim == 3 else range(len(V) - 2)):
                    if len({V[q], V[q + 1], V[q + 2]}) == 3: tri += V[q:q + 3]
            draws.append((mat[8], tri))
        out[i] = h[:3], h[4:8], draws
    return out

def convert(p3):
    s = p3.read(SET); s = s[:struct.unpack_from("<I", s, 4)[0]]; body = bytearray(0x40); at = [0] * (1 + len(BANKS))
    def put(x, to=16): body.extend(bytes(-len(body) % to)); o = len(body); body.extend(x); return o
    at[0] = put(s)
    for bank, want in sorted(used(s).items()):
        b = p3.read(BANKS[bank]); (_, (o, n), (t, k)) = (struct.unpack_from("<2I", b, 4 + 8 * i) for i in range(3)); G = groups(b[o:o + n], sorted(want)); P = pictures(b[t:t + k]); pic = {}
        for n in sorted({d[0] for g in G.values() for d in g[2]}):
            w, h, fmt, pixels, kind, colors = P[n]; pic[n] = put(struct.pack("<4H2I", w, h, fmt, kind, put(pixels), put(colors)))
        table = [0] * (max(G) + 1)
        for i, (scale, uv, draws) in G.items():
            rows = b""
            for n, v in draws:
                own = sorted(set(v)); wide = len(own) > 256; at_v = put(b"".join(own))
                rows += struct.pack("<2H3I", len(v), wide, pic[n], at_v, put(struct.pack(f"<{len(v)}{'BH'[wide]}", *map({x: k for k, x in enumerate(own)}.get, v))))
            table[i] = put(struct.pack("<7fI", *scale, *uv, len(draws)) + rows)
        at[1 + bank] = put(struct.pack(f"<{1 + len(table)}I", len(table), *table))
    struct.pack_into(f"<{len(at)}I", body, 0, *at); return bytes(body)

def main():
    b = convert(mhdata.Data(next(p for p in ROOT.glob("*.iso") if "3rd" in p.name))); (ROOT / "build/new_files").mkdir(parents=True, exist_ok=True)
    (ROOT / "build/new_files/axe_effects.raw").write_bytes(b); print(len(b), "bytes of effects in our code")
if __name__ == "__main__": main()
