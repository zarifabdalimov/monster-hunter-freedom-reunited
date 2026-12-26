# /// script
# requires-python = ">=3.10"
# dependencies = ["numpy", "pillow"]
# ///
"""The plants for mod/src/wind.c: mod/wind/*.txt become mod/src/wind_pictures.h.
    uv run mod/tools/wind.py                                  writes the header
    uv run mod/tools/wind.py sheet <iso> <folder> area ..     draws what the areas show: each picture with holes, large, with its name, a grid of 1/64 x 8,
                                                              the parts that the model uses (white) and those described (green stiff, blue tree, yellow leaf, red crown)
                                                              and prints for the parts used how large they are and which edge of the picture is up in the world
    uv run mod/tools/wind.py areas <iso>                      each area: corners that move, pictures described

A line of the text: <name of the picture>[=<another that looks the same> ..] <part>; <part>; ..      # comment
A part: u0 v0 u1 v1 type root [strength]. Places in 1/64 of the picture from its upper left corner. What a strip of the model shows is decided by its middle,
the first part that has it counts, what no part has stays still. type: stiff (grass), tree (bends more and more to the tip), leaf (the same, also up and down),
crown (all of it moves a little: balls of leaves). root: b t l r (bottom, top, left, right) or two of them for a corner, - for crown. strength: 1 is normal, 13 units at the tip.
WIND=snow,forest in the environment: only these texts."""
import functools, os, pathlib, struct, sys
import numpy as np
ROOT = pathlib.Path(__file__).resolve().parents[2]; sys.path.insert(0, str(ROOT / "mod/tools"))
TYPES = ("stiff", "tree", "leaf", "crown"); EDGE = {"l": 1, "r": 2, "t": 4, "b": 8}

@functools.cache
def name(pixels):
    """the sum that wind.c makes"""
    s = 0
    for w, in struct.iter_unpack("<I", pixels[:len(pixels) & ~3]): s = ((s << 5 | s >> 27) + w) & 0xFFFFFFFF
    return f"{s:08x}"

def read():
    """{name: [(u0, v0, u1, v1, type, root, strength in tenths)]}"""
    out = {}
    for f in sorted((ROOT / "mod/wind").glob("*.txt")):
        if "WIND" in os.environ and f.stem not in os.environ["WIND"].split(","): continue
        for n, line in enumerate(f.read_text().splitlines(), 1):
            line = line.split("#")[0].strip()
            if not line: continue
            names, _, rest = line.partition(" "); parts = []
            for p in filter(None, map(str.strip, rest.split(";"))):
                w = p.split(); q = [*map(int, w[:4])]
                if not (len(w) in (6, 7) and 0 <= q[0] < q[2] <= 64 and 0 <= q[1] < q[3] <= 64 and w[4] in TYPES and (w[5] == "-") == (w[4] == "crown")): raise SystemExit(f"{f.name}:{n}: {p}")
                s = round(10 * float(w[6])) if len(w) == 7 else 10; assert 0 < s < 100, f"{f.name}:{n}"
                parts.append((*q, TYPES.index(w[4]), sum(EDGE[c] for c in w[5].strip("-")), s))
            for x in names.split("="):
                if len(x) != 8 or int(x, 16) < 0: raise SystemExit(f"{f.name}:{n}: {x}")
                if out.setdefault(x, parts) != parts: raise SystemExit(f"{f.name}:{n}: {x} is described twice, differently")
    return out

def table(D):
    """the two tables of wind.c as bytes: pictures {sum, first, count}, kinds"""
    P, K, at = b"", [], {}
    for x, parts in sorted(D.items()):
        if not parts: continue
        k = tuple(parts)
        if k not in at: at[k] = len(K); K += k
        P += struct.pack("<I2H", int(x, 16), at[k], len(k))
    return P, b"".join(struct.pack("<8B", *k, 0) for k in K)

def areas(iso, only=()):
    """(area, [its models: the ground, what stands on it], pictures, names) of each area that is there"""
    import mhdata, plants
    D = mhdata.Data(iso)
    for a in only or range(1, plants.LAST - plants.FIRST + 2):
        b = D.read(a + plants.FIRST - 1); r = plants.area(b)
        if not r: continue
        both = [b[o:o + s] for o, s in (struct.unpack_from("<2I", b, 4 + 8 * k) for k in range(struct.unpack_from("<I", b)[0])) if b[o:o + 4] == b"pmo\0"]
        yield a, both[:2], r[1], [name(p[3]) for p in r[1]]

def all_strips(both, picture):
    a = [strips(m, picture) for m in both]; return sum((x[0] for x in a), []), sum(x[1] for x in a)

def strips(m, picture):
    """[(uv [n, 2] in 1/64, places [n, 3])] of all strips of the model that show this picture; and how many corners those groups have"""
    from model import display_list, layout
    H = struct.unpack_from("<I4f2H8I", m, 8); out = []; corners = 0
    for j in range(H[5]):
        h = struct.unpack_from("<2f2I4H", m, H[7] + 0x18 * j)
        for q in range(h[7], h[7] + h[6]):
            g = struct.unpack_from("<2BH3I", m, H[8] + 16 * q)
            if m[H[11] + 16 * m[H[9] + h[5] + g[0]] + 8] != picture: continue
            d = display_list(m, H[12] + g[3])
            if not d or d[0][0] & ~0x1800 != 0x11A: continue
            size, lay = layout(d[0][0]); n = max(max(x[3]) for x in d) + 1; corners += n; raw = np.frombuffer(m, np.uint8, size * n, d[0][2]).reshape(n, size)
            uv = raw[:, :4].copy().view("<u2") / 512 * h[:2]; p = raw[:, 6:12].copy().view("<i2") / 32768 * np.array(H[2:5])
            out += [(uv[x[3]], p[x[3]]) for x in d]
    return out, corners

def part_of(parts, uv):
    m = uv.mean(0); m = m - np.floor(m / 64) * 64
    return next((k for k in parts if k[0] < m[0] < k[2] and k[1] < m[1] < k[3]), None)

def sheet(iso, folder, only):
    from PIL import Image, ImageDraw
    import plants
    D, S, folder = read(), {}, pathlib.Path(folder); folder.mkdir(parents=True, exist_ok=True)
    for a, m, P, N in areas(iso, only):
        for i, (p, x) in enumerate(zip(P, N)):
            im = plants.decode(p)
            if (im[..., 3] < 100).mean() < .05: continue
            st, _ = all_strips(m, i)
            if not st: continue
            e = S.setdefault(x, (im, [], [])); e[1].append(a)
            if len(e[1]) < 3: e[2].extend(st)
    W, H, Z = 4, 3, 384; L = sorted(S.items(), key=lambda e: (e[0] in D, min(e[1][1]))); color = ("#00ff00", "#40a0ff", "#ffff00", "#ff4040")
    for s in range(0, len(L), W * H):
        im = Image.new("RGB", (W * (Z + 16), H * (Z + 40)), "#000"); d = ImageDraw.Draw(im)
        for j, (x, (p, a, st)) in enumerate(L[s:s + W * H]):
            X, Y = j % W * (Z + 16), j // W * (Z + 40) + 28; im.paste((150, 60, 150), (X, Y, X + Z, Y + Z)); q = Image.fromarray(p, "RGBA").resize((Z, Z), 0); im.paste(q, (X, Y), q)
            for k in range(8, 64, 8): d.line((X + 6 * k, Y, X + 6 * k, Y + Z), fill="#707070"); d.line((X, Y + 6 * k, X + Z, Y + 6 * k), fill="#707070"); d.text((X + 6 * k + 1, Y), str(k), fill="white"); d.text((X, Y + 6 * k), str(k), fill="white")
            boxes = {}
            for uv, pos in st:
                o = np.floor(uv.mean(0) / 64) * 64; lo, hi = (uv - o).min(0), (uv - o).max(0); boxes.setdefault((*lo.round().astype(int), *hi.round().astype(int)), []).append(np.linalg.norm(np.ptp(pos, 0)))
            print(f"{x} sheet {s // (W * H)}, {'described' if x in D else 'NEW'}, areas {','.join(map(str, sorted(a)))}"); ways = {}
            for uv, pos in st: # how it stands in the world: least squares of the height over u, v
                o = np.floor(uv.mean(0) / 64) * 64; b = tuple(int(8 * round(c / 8)) for c in (*(uv - o).min(0), *(uv - o).max(0))); q = np.c_[uv, np.ones(len(uv))]; w = np.linalg.lstsq(q, pos[:, 1], rcond=None)[0]
                ways.setdefault(b, []).append((np.linalg.norm(np.ptp(pos, 0)), np.ptp(pos[:, 1]), w[0] * np.ptp(uv[:, 0]), w[1] * np.ptp(uv[:, 1]), part_of(D.get(x, ()), uv)))
            for b, l in sorted(ways.items(), key=lambda e: -len(e[1]))[:14]:
                z, h, wu, wv = np.median(np.array([k[:4] for k in l]), 0); k = l[0][4]
                print("   ", *b, f": {len(l)} strips, size {z:.0f}, height {h:.0f}, " + (f"upper edge: {('left' if wu < 0 else 'right') if abs(wu) > abs(wv) else ('top' if wv < 0 else 'bottom')}" if h > .3 * z else "lies flat"), "->", f"{TYPES[k[4]]} {k[6] / 10:g}" if k else "still")
            for (u0, v0, u1, v1), l in boxes.items():
                if len(boxes) > 60 and len(l) < 3: continue
                u0, v0 = np.clip((u0, v0), 0, 63); u1, v1 = max(min(u1, 64), u0 + 1), max(min(v1, 64), v0 + 1); d.rectangle((X + 6 * u0, Y + 6 * v0, X + 6 * u1 - 1, Y + 6 * v1 - 1), outline="white")
            for u0, v0, u1, v1, t, r, k in D.get(x, ()): d.rectangle((X + 6 * u0 + 2, Y + 6 * v0 + 2, X + 6 * u1 - 3, Y + 6 * v1 - 3), outline=color[t], width=2); d.text((X + 6 * u0 + 6, Y + 6 * v0 + 6), TYPES[t] + " " + "".join(c for c in EDGE if r & EDGE[c]) + f" {k / 10:g}", fill=color[t], stroke_width=2, stroke_fill="black")
            d.text((X, Y - 27), f"{x} {'described' if x in D else 'NEW'} {len(st)} strips", fill="#0f0" if x in D else "#ff0"); d.text((X, Y - 14), ",".join(map(str, sorted(a)))[:60], fill="white")
        im.save(folder / f"wind{s // (W * H):02}.png")
    print(len(L), "pictures,", sum(x not in D for x, _ in L), "new, on", (len(L) + W * H - 1) // (W * H), "sheets")

def main():
    a = sys.argv[1:]
    if len(a) > 3 and a[0] == "sheet": return sheet(a[1], a[2], [*map(int, a[3:])])
    if len(a) == 2 and a[0] == "areas":
        D = read()
        for n, m, P, N in areas(a[1]):
            c = moving = 0; known = [x for x in set(N) if D.get(x)]
            for i, x in enumerate(N):
                if D.get(x): st, k = all_strips(m, i); c += k; moving += sum(len(uv) for uv, _ in st if part_of(D[x], uv))
            print(n, f"{c} corners in groups with plants, {moving} in strips that move,", len(known), "pictures")
        return
    if a: raise SystemExit(__doc__)
    P, K = table(read()); rows = lambda b, n, f: "".join("    { " + ", ".join(f(x) for x in r) + " },\n" for r in struct.iter_unpack(n, b))
    out = "/* made by mod/tools/wind.py from the texts in mod/wind: change those */\nstatic const Picture pictures[] = {\n" + "".join(f"    {{ 0x{s:08X}, {f}, {n} }},\n" for s, f, n in struct.iter_unpack("<I2H", P)) + "};\nstatic const Kind kinds[] = {\n" + rows(K, "<8B", str) + "};\n"
    (ROOT / "mod/src/wind_pictures.h").write_text(out); print(len(P) // 8, "pictures,", len(K) // 8, "parts")
if __name__ == "__main__": main()
