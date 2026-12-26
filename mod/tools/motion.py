# /// script
# requires-python = ">=3.10"
# dependencies = ["numpy", "pillow"]
# ///
"""Animations of the hunter in Freedom Unite (FU) and Portable 3rd (P3): read, draw, convert.

  uv run mod/tools/motion.py list  <iso> <file>                 the tables of a motion file and the length of each motion
  uv run mod/tools/motion.py draw  <iso> <file> <out.png> [n]   stick figures of the first n motions

A motion file is a list of {count, offset} tables of offsets (-1: none). In FU table 0 holds the legs (bones 0-8), table 1
the upper body (bones 9-20), and there is one file for each weapon; in P3 a motion holds all 21 bones.
A motion is a list of bones, a bone a list of channels, a channel a list of keys {s16 value, time, tangent in, out}:
  FU  {0x80000002, bones, size, loop, float start}  {0x80000000|mask, channels, size}  {0x80120000|channel, keys, size}
  P3  {bones, size, loop, float start}              {u16 channels, size}               {u16 channel, keys, u32 size}
Channels: 8 10 20 rotation x y z, 2 pi / 16384; 40 80 100 place, 1/16; 1 2 4 scale. 30 frames a second.
A motion that loops goes back to its frame `start`: what comes before is played only once."""
import glob, pathlib, struct, sys
import numpy as np
sys.path.insert(0, str(pathlib.Path(__file__).parent)); import mhdata
CH = {1: 0, 2: 1, 4: 2, 8: 3, 16: 4, 32: 5, 64: 6, 128: 7, 256: 8}
UNIT = np.array([1 / 16] * 3 + [2 * np.pi / 16384] * 3 + [1 / 16] * 3)
NONE = 0xFFFFFFFF

def tables(b, p3):
    out, k, first = [], 0, struct.unpack_from("<I", b, 4)[0]
    while 8 * k < first:
        n, o = struct.unpack_from("<2I", b, 8 * k); k += 1
        out.append([] if n in (0, NONE) else list(struct.unpack_from(f"<{n}I", b, o)))
    return out

def motion(b, o, p3):
    """[{channel: [(time, value, in, out)]} for each bone], loop"""
    if p3: n, size, loop, _ = struct.unpack_from("<4I", b, o); k = o + 16
    else: _, n, size, loop, _ = struct.unpack_from("<5I", b, o); k = o + 20
    bones = []
    for _ in range(n):
        if p3: c, s = struct.unpack_from("<2H", b, k); j = k + 4
        else: _, c, s = struct.unpack_from("<3I", b, k); j = k + 12
        ch = {}
        for _ in range(c):
            if p3: t, m, z = struct.unpack_from("<2HI", b, j); h = 8
            else: t, m, z = struct.unpack_from("<3I", b, j); t &= 0xFFFF; h = 12
            assert t in CH and z == h + 8 * m, (hex(o), hex(t), m, z)
            ch[t] = [(q[1], q[0], q[2], q[3]) for q in struct.iter_unpack("<4h", b[j + h:j + z])]; j += z
        assert j == k + s; bones.append(ch); k += s
    assert k == o + size, (hex(o), k - o, size)
    return bones, loop

def curve(keys, t):
    if t <= keys[0][0]: return keys[0][1]
    for (t0, v0, _, m0), (t1, v1, m1, _) in zip(keys, keys[1:]):
        if t <= t1:
            d = t1 - t0
            if d == 0: return v1
            u = (t - t0) / d
            return (2*u**3 - 3*u*u + 1) * v0 + (u**3 - 2*u*u + u) * d * m0 + (3*u*u - 2*u**3) * v1 + (u**3 - u*u) * d * m1
    return keys[-1][1]

def length(bones): return max((c[-1][0] for b in bones for c in b.values()), default=0)

def rot(x, y, z):
    cx, sx, cy, sy, cz, sz = np.cos(x), np.sin(x), np.cos(y), np.sin(y), np.cos(z), np.sin(z)
    X = np.array([[1, 0, 0], [0, cx, -sx], [0, sx, cx]]); Y = np.array([[cy, 0, sy], [0, 1, 0], [-sy, 0, cy]])
    return np.array([[cz, -sz, 0], [sz, cz, 0], [0, 0, 1]]) @ Y @ X

FU_PARENT = [-1, 0, 1, 2, 3, 4, 2, 6, 7, 2, 9, 10, 11, 12, 13, 10, 15, 16, 17, 10, 19]
P3_PARENT = [-1, 0, 1, 2, 3, 4, 5, 6, 3, 8, 9, 10, 3, 12, 1, 14, 15, 16, 14, 18, 19]
FU_REST = [(0,0,0)]*3 + [(10,-18.6,0),(0,-40,0),(0,-36,0),(-10,-18.6,0),(0,-40,0),(0,-36,0),(0,0,0),(0,14.4,0),(3,19.6,-2),(13.5,2,0),(27.5,0,0),(26,0,0),(-3,19.6,-2),(-13.5,2,0),(-27.5,0,0),(-26,0,0),(0,22.7,-5.5),(0,12.3,3.5)]
P3_REST = [(0,0,0)]*3 + [(0,15.4,0),(4,19.6,-2),(14.5,2,0),(27.5,0,0),(26,0,0),(-4,19.6,-2),(-14.5,2,0),(-27.5,0,0),(-26,0,0),(0,22.7,-5.5),(0,12.8,3.5),(0,0,0),(10,-18.6,0),(0,-40,0),(0,-36,0),(-10,-18.6,0),(0,-40,0),(0,-36,0)]

def local(bones, rest, t):
    out = []
    for i, r in enumerate(rest):
        v = [0, 0, 0, 0, 0, 0, *[x * 16 for x in r]]
        for c, k in (bones[i] if i < len(bones) else {}).items(): v[CH[c]] = curve(k, t)
        v = np.array(v) * UNIT; out.append((rot(*v[3:6]), v[6:9]))
    return out

def pose(bones, p3, t):
    par, rest = (P3_PARENT, P3_REST) if p3 else (FU_PARENT, FU_REST); W = []
    for i, (R, T) in enumerate(local(bones, rest, t)):
        W.append((R, T) if par[i] < 0 else (W[par[i]][0] @ R, W[par[i]][0] @ T + W[par[i]][1]))
    return W

def figure(d, W, p3, x, y, s, ang):
    par = P3_PARENT if p3 else FU_PARENT; hands = (7, 11) if p3 else (14, 18); c, q = np.cos(ang), np.sin(ang)
    P = [(x + s * (c * w[1][0] + q * w[1][2]), y - s * w[1][1]) for w in W]
    for i in range(2, len(P)):
        if par[i] >= 0: d.line([P[par[i]], P[i]], fill=("#ff9040" if i in (hands[0], hands[0]-1, hands[0]-2) else "#50a0ff" if i in (hands[1], hands[1]-1, hands[1]-2) else "white"), width=2)
    h = P[13 if p3 else 20]; d.ellipse([h[0]-4, h[1]-4, h[0]+4, h[1]+4], outline="white")

# Bone 1 of FU moves the hunter through the world, in P3 it is bone 0; bone 0 of FU stays empty.
MAP = {1: 0, 3: 15, 4: 16, 5: 17, 6: 18, 7: 19, 8: 20, 10: 3, 11: 4, 12: 5, 13: 6, 14: 7, 15: 8, 16: 9, 17: 10, 18: 11, 19: 12, 20: 13}

def euler(R): # of rot()
    return np.array([np.arctan2(R[2, 1], R[2, 2]), np.arcsin(np.clip(-R[2, 0], -1, 1)), np.arctan2(R[1, 0], R[0, 0])])

def to_fu(m, step=2):
    """P3 motion to the bones of FU. Only two bones need a calculation: P3 hangs the hips (14) and the waist (2) both on
    bone 1, FU hangs the waist (9) on the hips (2)."""
    out = [{} for _ in range(21)]
    for fu, p in MAP.items(): out[fu] = m[p]
    T = length(m); times = sorted({*range(0, T, step), T}); rows = {2: [], 9: []}
    for t in times:
        L = local(m, P3_REST, t); (R1, T1), (Rh, Th), (Rw, Tw) = L[1], L[14], L[2]
        hip = R1 @ Rh; place = T1 + R1 @ Th
        rows[2].append([*euler(hip), *place]); rows[9].append([*euler(Rh.T @ Rw), *(Rh.T @ (Tw - Th))])
    for bone, r in rows.items():
        r = np.array(r); r[:, :3] = np.unwrap(r[:, :3], axis=0) if len(r) > 1 else r[:, :3]
        v = np.round(r / np.array([2 * np.pi / 16384] * 3 + [1 / 16] * 3)).astype(int)
        for j, c in enumerate((8, 16, 32, 64, 128, 256)):
            x = v[:, j]
            if j >= 3 and not x.any(): continue
            if (abs(x) > 32767).any(): x = x - 16384 * round(x.mean() / 16384)
            g = np.gradient(x.astype(float), times) if len(x) > 1 else [0]
            out[bone][c] = [(t, int(a), int(round(q)), int(round(q))) for t, a, q in zip(times, x, g)]
    return out

def loops(b):
    """{name: (loops, frame it goes back to)} of a file of P3, names as in whole()"""
    return {f"{k}:{n:02x}": struct.unpack_from("<If", b, o + 8) for k, t in enumerate(tables(b, True)) for n, o in enumerate(t) if o != NONE}

def write_fu(bones, loop=1, start=0.0):
    body = b""
    for ch in bones:
        c = b"".join(struct.pack("<3I", 0x80120000 | k, len(v), 12 + 8 * len(v)) + b"".join(struct.pack("<4h", a, t, i, o) for t, a, i, o in v) for k, v in sorted(ch.items()))
        body += struct.pack("<3I", 0x80000000 | sum(ch), len(ch), 12 + len(c)) + c
    return struct.pack("<4If", 0x80000002, len(bones), 20 + len(body), loop, start) + body

def load(iso, i):
    D = mhdata.Data(iso); D.f.seek(16 * 2048 + 883); p3 = D.f.read(7) == b"ULJM-05"; return D.read(i), p3

def whole(b, p3):
    """[(name, bones)] of the motions of the whole body"""
    T = tables(b, p3)
    for k, t in enumerate(T):
        for n, o in enumerate(t):
            if o == NONE: continue
            try: m = motion(b, o, p3)[0]
            except (AssertionError, struct.error): continue
            if not p3:
                if k not in (0, 2, 4) or n >= len(T[k + 1]) or T[k + 1][n] == NONE: continue
                m = m + motion(b, T[k + 1][n], p3)[0]
            if len(m) == 21: yield f"{k}:{n:02x}", m

def main():
    if len(sys.argv) < 4: raise SystemExit(__doc__)
    b, p3 = load(sys.argv[2], int(sys.argv[3])); L = list(whole(b, p3))
    if sys.argv[1] == "list":
        print("tables", [len(t) for t in tables(b, p3)]); print(" ".join(f"{n}({length(m)})" for n, m in L))
    else:
        from PIL import Image, ImageDraw
        L = L[:int(sys.argv[5]) if len(sys.argv) > 5 else 24]; im = Image.new("RGB", (8 * 110, 120 * len(L)), "#202020"); d = ImageDraw.Draw(im)
        for r, (n, m) in enumerate(L):
            for c in range(8): figure(d, pose(m, p3, length(m) * c / 7), p3, 55 + 110 * c, 120 * r + 62, .55, .6)
            d.text((3, 120 * r + 3), f"{n} {length(m)}", fill="yellow")
        im.save(sys.argv[4])
if __name__ == "__main__": main()
