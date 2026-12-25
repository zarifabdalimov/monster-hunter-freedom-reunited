# /// script
# requires-python = ">=3.10"
# dependencies = ["numpy", "pillow"]
# ///
"""Make the Switch Axe of Portable 3rd for our ISO: build/new_files/3915.bin (the weapon) and 6657.bin (its moves).

  uv run mod/tools/switch_axe.py [file of the weapon in P3, 1713-1738]     then: mod/build.sh iso

The game treats it as a long sword (type 7), so the moves lie in the slots of the long sword (file 3404). Its code hits,
moves and joins attacks at fixed frames: each move is stretched so that its swing falls on the swing it replaces.
Slot n of tables 4 and 5 is motion 0x578 + n. Some slots are bridges: short moves that lead into frame F of another one."""
import pathlib, struct, sys
import numpy as np
import mhdata, model, motion as mo
ROOT = pathlib.Path(__file__).resolve().parents[2]
WEAPON, MOVES, LONG_SWORD, SKELETON = 3915, 6657, 3404, 3423 # numbers of files; the last is a long sword for its bones
TEXTS, NAMES, RECORD = 19, 0x23D4B, 733 # the English texts, its list of melee weapons, our record (MOD_AXE_RECORD)
STAND = "0:01"
BASIC = {1: "0:01", 2: "0:02", 3: "0:03", 4: "0:04"} # stand, draw, sheathe, step
# slot: (move of P3, frame of its swing, frame of the swing of the long sword, frame where it starts)
ATTACK = {1: ("1:06", 52, 58), 2: ("1:02", 52, 54), 3: ("1:07", 46, 32), 13: ("1:07", 46, 32), 4: ("1:14", 46, 50), 5: ("1:01", 34, 26),
          6: ("1:0b", 40, 34), 7: ("1:0f", 24, 21), 8: ("1:03", 84, 36, 40)}
# bridge: (slot it leads to, frame)
BRIDGE = {14: (1, 0x26), 15: (1, 0x30), 20: (2, 0x18), 10: (3, 0x12), 17: (3, 0x14), 18: (3, 0x14), 21: (3, 0x10), 22: (3, 0xC), 25: (4, 0x1E),
          26: (4, 0x2C), 23: (5, 0x10), 24: (6, 0x18), 16: (7, 0x14), 19: (8, 0xA)}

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

def slerp(A, B, k):
    """from A to B"""
    D = A.T @ B; a = np.arccos(np.clip((np.trace(D) - 1) / 2, -1, 1))
    if a < 1e-5: return B
    n = np.array([D[2, 1] - D[1, 2], D[0, 2] - D[2, 0], D[1, 0] - D[0, 1]]); n = n / (np.linalg.norm(n) + 1e-12); a *= k
    K = np.array([[0, -n[2], n[1]], [n[2], 0, -n[0]], [-n[1], n[0], 0]])
    return A @ (np.eye(3) + np.sin(a) * K + (1 - np.cos(a)) * K @ K)

def attack(src, swing, goal, first, length, stand, fade=16):
    T = mo.length(src); times = np.arange(0, length + 1, 2)
    P = sample(src, [first + t * (swing - first) / goal if t <= goal else swing + (t - goal) * (T - swing) / (length - goal) for t in times])
    for i, t in enumerate(times): # end in the stance of the axe
        k = (t - (length - fade)) / fade
        if k > 0: P[i] = [(R if b == 1 else slerp(R, stand[b][0], k), p if b == 1 else p + (stand[b][1] - p) * k) for b, (R, p) in enumerate(P[i])]
    return P, times

def moves():
    fu = mhdata.Data(next(p for p in ROOT.glob("*.iso") if "Unite" in p.name)); p3 = mhdata.Data(next(p for p in ROOT.glob("*.iso") if "3rd" in p.name))
    old = fu.read(LONG_SWORD); T = [list(t) for t in mo.tables(old, False)]; new = {}
    L = {k: mo.to_fu(m) for k, m in mo.whole(p3.read(1421), True)}; lengths = {n: mo.length(m) for n, m in mo.whole(old, False)}
    stand = sample(L[STAND], [0])[0]
    for n, name in BASIC.items():
        t = np.arange(0, mo.length(L[name]) + 1, 2); new[0, n] = make(sample(L[name], t), t), n in (1, 4)
    done = {}
    for n, (name, swing, goal, *first) in ATTACK.items():
        done[n] = attack(L[name], swing, goal, first[0] if first else 0, lengths[f"4:{n:02x}"], stand); new[4, n] = make(*done[n]), False
    for n, (to, frame) in BRIDGE.items():
        T_ = lengths[f"4:{n:02x}"]; t = np.arange(0, T_ + 1, 2); P, times = done[to]
        new[4, n] = make([P[int(min(len(P) - 1, round(x * frame / T_ / 2)))] for x in t], t), False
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
                t[n] = put(mo.write_fu(part, struct.unpack_from("<I", old, o + 12)[0]))
            else:
                if o not in seen: seen[o] = put(old[o:o + struct.unpack_from("<I", old, o + 8)[0]])
                t[n] = seen[o]
    return b"".join(struct.pack("<2I", len(t), a) for t, a in zip(T, at)) + b"".join(struct.pack(f"<{len(t)}I", *t) for t in T) + bytes(body), fu, p3

def names(fu):
    """The English texts with the name of the weapon. Three records in a row are called "dummy": together they have the room."""
    b = bytearray(fu.read(TEXTS)); at = lambda n: struct.unpack_from("<I", b, NAMES + 4 * n)[0]
    o = NAMES + at(RECORD); assert b[o:o + 18] == b"dummy\0" * 3
    b[o:o + 12] = b"Switch Axe\0\0"; struct.pack_into("<I", b, NAMES + 4 * (RECORD + 1), at(RECORD + 2)); return bytes(b)

def main():
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 1713; out = ROOT / "build/new_files"; out.mkdir(parents=True, exist_ok=True)
    b, fu, p3 = moves(); (out / f"{MOVES}.bin").write_bytes(b); w = model.weapon(p3.read(n), fu.read(SKELETON)); (out / f"{WEAPON}.bin").write_bytes(w)
    (out / f"{TEXTS}.bin").write_bytes(names(fu))
    print(f"moves {len(b)} bytes (long sword {len(fu.read(LONG_SWORD))}), weapon {len(w)} bytes")
    again = dict(mo.whole(b, False)); print("motions", len(again), "bones", {len(m) for m in again.values()})
if __name__ == "__main__": main()
