# /// script
# requires-python = ">=3.10"
# dependencies = ["numpy", "pillow"]
# ///
"""Models (pmo) of Freedom Unite (version 1.0) and Portable 3rd (102): read and draw.

  uv run mod/tools/model.py sheet <iso> <out.png> <file>...     a picture of the model of each package
  uv run mod/tools/model.py weapon <P3 iso> <file> <FU iso> <file> <out.bin>
                                       a weapon of P3 as a package for FU, on the skeleton of a weapon of FU

A package is {count, {offset, size}...}: model, skeleton, textures. A model has a header {magic, version, size, radius,
scale x y z, u16 meshes, u16 materials, 8 offsets}; the lists that the offsets give are: meshes, vertex groups, ?, bones,
materials, display lists. The display lists are commands of the graphics chip, the same in both games."""
import pathlib, struct, sys
import numpy as np
sys.path.insert(0, str(pathlib.Path(__file__).parent))

MARK = 0x41584522 # the same in mod/src/axe.c

def package(b):
    n = struct.unpack_from("<I", b)[0]
    return [b[o:o + s] for o, s in (struct.unpack_from("<2I", b, 4 + 8 * i) for i in range(n))]

def display_list(m, base):
    """[(vertex type, strip?, address of the vertices, [index], front face)]"""
    k, out, va, ia, vt, face = base, [], 0, 0, 0, 0
    while True:
        w = struct.unpack_from("<I", m, k)[0]; c, a = w >> 24, w & 0xFFFFFF; k += 4
        if c == 0x01: va = base + a
        elif c == 0x02: ia = base + a
        elif c == 0x12: vt = a
        elif c == 0x9B: face = a & 1
        elif c == 0x04:
            n, z = a & 0xFFFF, (vt >> 11) & 3
            idx = list(struct.unpack_from(f"<{n}{' BHI'[z]}", m, ia)) if z else list(range(n)); ia += n * z
            out.append((vt, (a >> 16) & 7, va, idx, face))
            if not z: va += n * layout(vt)[0] # without numbers the next strip goes on in memory
        elif c == 0x0B: return out
        elif c not in (0, 0x10, 0x13, 0x14): raise ValueError(f"command {c:02x}")

def layout(vt):
    """size of a vertex, {part: (offset, format)}"""
    o, d, al = 0, {}, 1
    for name, t, n, f in (("w", (vt >> 9) & 3, ((vt >> 14) & 7) + 1, " BHf"), ("uv", vt & 3, 2, " BHf"), ("c", (vt >> 2) & 7, 1, "    HHHI"),
                          ("n", (vt >> 5) & 3, 3, " bhf"), ("p", (vt >> 7) & 3, 3, " bhf")):
        if t:
            s = struct.calcsize(f[t]); o = (o + s - 1) // s * s; d[name] = (o, f"<{n}{f[t]}"); o += n * s; al = max(al, s)
    return (o + al - 1) // al * al, d

def read(m):
    """[(mesh, group, corners of the triangles [n, 3, 3], material)], header"""
    v3 = m[4:7] == b"102"; H = struct.unpack_from("<I4f2H8I", m, 8); out = []
    for i in range(H[5]):
        if v3: h = struct.unpack_from("<8f2I4H", m, H[7] + 0x30 * i); scale, mat, cnt, first = h[:3], h[11], h[12], h[13]
        else: h = struct.unpack_from("<2f2I4H", m, H[7] + 0x18 * i); scale, mat, cnt, first = H[2:5], h[5], h[6], h[7]
        for j in range(first, first + cnt):
            g = struct.unpack_from("<2BH3I", m, H[8] + 16 * j); tri = []
            for vt, prim, va, idx, face in display_list(m, H[12] + g[4 - 1]):
                size, lay = layout(vt); o, f = lay["p"]; div = {"b": 127, "h": 32767, "f": 1}[f[-1]]
                P = {q: np.array(struct.unpack_from(f, m, va + size * q + o)) / div * scale for q in set(idx)}
                for q in (range(0, len(idx) - 2, 3) if prim == 3 else range(len(idx) - 2)): tri.append([P[idx[q]], P[idx[q + 1]], P[idx[q + 2]]])
            out.append((i, g, np.array(tri), mat + g[0]))
    return out, H

def to_fu(m, bones=None, meshes=0):
    """Model of P3 as version 1.0. bones: {bone of P3: bone of FU}; meshes: at least so many (the rest stay empty)."""
    H = struct.unpack_from("<I4f2H8I", m, 8); assert m[4:7] == b"102" and not H[13] and not H[14]
    old = [struct.unpack_from("<8f2I4H", m, H[7] + 0x30 * i) for i in range(H[5])]; data = bytearray(m[H[12]:])
    for i, h in enumerate(old): # one scale for the whole model
        k = np.array(h[:3]) / H[2:5]
        if abs(k - 1).max() > 1e-4: raise ValueError(f"mesh {i} has its own scale {k}")
    al = lambda b: b + bytes(-len(b) % 16)
    M = b"".join(struct.pack("<2f2I4H", h[4], h[5], h[8], 0, *h[10:14]) for h in old); n = max(meshes, H[5])
    M += struct.pack("<2f2I4H", 1, 1, 0x80000003, 0, 0, 0, 0, 0) * (n - H[5])
    B = bytearray(m[H[10]:H[11]])
    if bones:
        used = max(g[2] + g[1] for g in (struct.unpack_from("<2BH3I", m, H[8] + 16 * j) for j in range(sum(h[12] for h in old))))
        for j in range(used): B[2 * j + 1] = bones.get(B[2 * j + 1], 1)
    parts = [al(x) for x in (M, m[H[8]:H[9] or H[10]], m[H[9]:H[10]] if H[9] else bytes(range(16)), bytes(B), m[H[11]:H[12]], bytes(data))]; o, off = 0x40, []
    for x in parts: off.append(o); o += len(x)
    return struct.pack("<8sI4f2H8I", b"pmo\x001.0\x00", o, *H[1:5], n, H[6], *off, 0, 0).ljust(0x40, b"\0") + b"".join(parts)

def fifth(b):
    """a skeleton of FU for weapons, {grip, shaft, two parts}, with one more bone, next to the last; the code places them all"""
    n, = struct.unpack_from("<I", b, 4); assert n == 5 and len(b) == 28 + 4 * 268; b = bytearray(b); last = len(b) - 268
    new = bytearray(b[last:]); struct.pack_into("<4i", new, 12, 4, 1, -1, -1); struct.pack_into("<i", b, last + 24, 4)
    struct.pack_into("<2I", b, 4, n + 1, len(b) + 268); return bytes(b + new)

def weapon(p3, fu):
    """Both are packages {model, skeleton, texture}. The grip hangs on bone 1 of FU, which the hand holds, the shaft on 0,
    the axe blade on 2, the sword blade on 3. mod/src/axe.c moves them; it knows the model by the mark in its last word."""
    p, f = package(p3), package(fu); meshes = struct.unpack_from("<H", f[0], 0x1C)[0]
    m = bytearray(to_fu(p[0], {1: 0, 2: 2, 3: 3, 4: 4}, meshes)); struct.pack_into("<I", m, 0x3C, MARK); parts = [bytes(m), fifth(f[1]), p[2]]; o, head, body = 0x20, struct.pack("<I", 3), b""
    for x in parts: x += bytes(-len(x) % 16); head += struct.pack("<2I", o, len(x)); body += x; o += len(x)
    return head.ljust(0x20, b"\0") + body

def draw(parts, w, h):
    """the widest view: along the thinnest direction of the model"""
    from PIL import Image, ImageDraw
    im = Image.new("RGB", (w, h), "#202020"); d = ImageDraw.Draw(im); T = np.concatenate([p[2] for p in parts if len(p[2])]); mid = (T.reshape(-1, 3).min(0) + T.reshape(-1, 3).max(0)) / 2
    _, A = np.linalg.eigh(np.cov(T.reshape(-1, 3).T)); R = np.array([A[:, 2], A[:, 1], np.cross(A[:, 2], A[:, 1])]); R[0] *= np.sign(R[0][2]) or 1; T = (T - mid) @ R.T; ext = np.abs(T[..., :2]).reshape(-1, 2).max(0); k = min(w / 2 / ext[0], h / 2 / ext[1]) * .92
    N = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); N /= np.linalg.norm(N, axis=1, keepdims=True) + 1e-9
    for q in np.argsort(T[..., 2].mean(1)):
        g = int(60 + 180 * abs(N[q] @ [.3, .5, .81])); d.polygon([(w / 2 + k * x, h / 2 - k * y) for x, y, _ in T[q]], fill=(g, g, min(255, g + 12)))
    return im

def main():
    import mhdata; from PIL import Image, ImageDraw
    if len(sys.argv) == 7 and sys.argv[1] == "weapon":
        a, i, b, j, out = sys.argv[2:]; w = weapon(mhdata.Data(a).read(int(i)), mhdata.Data(b).read(int(j)))
        pathlib.Path(out).parent.mkdir(parents=True, exist_ok=True); pathlib.Path(out).write_bytes(w); return print(out, len(w), "bytes")
    if len(sys.argv) < 5 or sys.argv[1] != "sheet": raise SystemExit(__doc__)
    D = mhdata.Data(sys.argv[2]); L = [int(x) for a in sys.argv[4:] for x in (range(*map(int, a.split(":"))) if ":" in a else [a])]; n = 14
    S = Image.new("RGB", (n * 120, (len(L) + n - 1) // n * 120))
    for q, i in enumerate(L):
        try: im = draw(read(next(x for x in package(D.read(i)) if x[:3] == b"pmo"))[0], 118, 118)
        except Exception as e: print(i, repr(e)[:80]); continue
        ImageDraw.Draw(im).text((3, 2), str(i), fill="yellow"); S.paste(im, (q % n * 120, q // n * 120))
    S.save(sys.argv[3])
if __name__ == "__main__": main()
