# /// script
# requires-python = ">=3.10"
# dependencies = ["numpy", "pillow"]
# ///
"""All pictures with holes in the models of the areas, to find the plants (for mod/src/wind.c).
    uv run mod/tools/plants.py <iso> <folder> [area ..]
Writes see0.png ..: the number of each picture, the triangles that show it, the areas that have it. With areas: only theirs, and it prints
the groups of the model that show each picture. Area n is file 5808 + n of DATA.BIN; its first large pmo is what stands there."""
import hashlib, pathlib, struct, sys
import numpy as np
from PIL import Image, ImageDraw
sys.path.insert(0, str(pathlib.Path(__file__).parent)); import mhdata
from model import display_list
FIRST, LAST = 5809, 6090

def pictures(t):
    out, o = [], 16
    for _ in range(struct.unpack_from("<I", t, 8)[0]):
        size, = struct.unpack_from("<I", t, o); a, _, fmt, w, h = struct.unpack_from("<3I2H", t, o + 16); q = o + 16 + a
        n, _, kind, _ = struct.unpack_from("<4I", t, q); out.append((w, h, fmt, t[o + 32:q], kind, t[q + 16:q + n])); o += size
    return out

def decode(p):
    """[h, w, 4]; pixels lie in blocks of 16 bytes x 8 rows, 4 or 8 bits, colors of 16 or 32 bits"""
    w, h, fmt, pixels, kind, colors = p; v = np.frombuffer(colors[:len(colors) & ~3], "<u2").astype(int)
    if kind == 3: c = np.frombuffer(colors[:len(colors) & ~3], np.uint8).reshape(-1, 4)
    elif kind == 0: c = np.stack([(v & 31) * 255 // 31, (v >> 5 & 63) * 255 // 63, (v >> 11) * 255 // 31, v * 0 + 255], 1)
    elif kind == 1: c = np.stack([(v & 31) * 255 // 31, (v >> 5 & 31) * 255 // 31, (v >> 10 & 31) * 255 // 31, (v >> 15) * 255], 1)
    else: c = np.stack([(v >> 4 * i & 15) * 17 for i in range(4)], 1)
    W, H = max(w // 2 if fmt == 4 else w, 16), (h + 7) // 8 * 8
    a = np.frombuffer(pixels[:W * H], np.uint8).reshape(H // 8, W // 16, 8, 16).transpose(0, 2, 1, 3).reshape(H, W)
    if fmt == 4: a = np.stack([a & 15, a >> 4], 2).reshape(H, -1)
    return c[np.minimum(a[:h, :w], len(c) - 1)].astype(np.uint8)

def area(b):
    """(model, pictures, [(group, picture, triangles, corner type)]) of the file of an area, or None"""
    n = struct.unpack_from("<I", b)[0]
    if not 1 <= n <= 40: return None
    P = [b[o:o + s] for o, s in (struct.unpack_from("<2I", b, 4 + 8 * k) for k in range(n))]
    m = next((x for x in P if x[:4] == b"pmo\0" and struct.unpack_from("<f", x, 12)[0] > 5000), None); t = next((x for x in P if x[:4] == b".TMH"), None)
    if m is None or t is None: return None
    H = struct.unpack_from("<I4f2H8I", m, 8); G = []
    for j in range(H[5]):
        h = struct.unpack_from("<2f2I4H", m, H[7] + 0x18 * j)
        for q in range(h[7], h[7] + h[6]):
            g = struct.unpack_from("<2BH3I", m, H[8] + 16 * q); d = display_list(m, H[12] + g[3])
            G.append((q, m[H[11] + 16 * m[H[9] + h[5] + g[0]] + 8], sum(max(len(x[3]) - 2, 0) for x in d), d[0][0] if d else 0))
    return m, pictures(t), G

def main():
    if len(sys.argv) < 3: raise SystemExit(__doc__)
    D, out, only, T = mhdata.Data(sys.argv[1]), pathlib.Path(sys.argv[2]), [int(a) for a in sys.argv[3:]], {}
    for i in ([a + FIRST - 1 for a in only] or range(FIRST, LAST + 1)):
        r = area(D.read(i))
        if not r: continue
        for k in {g[1] for g in r[2]}:
            if k >= len(r[1]): continue
            im = decode(r[1][k])
            if (im[..., 3] < 100).mean() < .05: continue
            T.setdefault(hashlib.md5(r[1][k][3] + r[1][k][5]).hexdigest(), (im, {}))[1][i - FIRST + 1] = [g for g in r[2] if g[1] == k]
    L = sorted(T.values(), key=lambda e: (min(e[1]), -len(e[1])))
    for s in range(0, len(L), 70):
        im = Image.new("RGB", (1500, 1155), (255, 0, 255)); d = ImageDraw.Draw(im)
        for j, (p, u) in enumerate(L[s:s + 70]):
            x, y = j % 10 * 150, j // 10 * 165; q = Image.fromarray(p, "RGBA").resize((130, 130), 0); d.rectangle((x, y, x + 149, y + 30), fill=(0, 0, 0)); im.paste(q, (x, y + 30), q)
            d.text((x + 2, y + 1), f"#{s + j} {sum(g[2] for v in u.values() for g in v)}t", fill="yellow"); d.text((x + 2, y + 14), ",".join(map(str, sorted(u)))[:24], fill="white")
            if only: print(f"#{s + j}", {a: [(g[0], g[2], hex(g[3])) for g in v] for a, v in u.items()})
        im.save(out / f"see{s // 70}.png")
    print(len(L), "pictures")
if __name__ == "__main__": main()
