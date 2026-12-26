"""Sound banks of both games, and the one of the Switch Axe for ours.

A bank is three files. Head: "Head", 0x20, 2, -, size of the recordings, places of Prog, Smpl, Vagi. Prog: number of the last
program, then the place of each (-1: none): 8 bytes, number of splits, -, volume, side, and 14 bytes for each split: -, -, first
and last note, .., volume +8, side +9, number of the sample at +12. Smpl: 12 bytes each, at +5 the note at
which it sounds as recorded (always the one of its split), volume +6, number of the recording at +10. Vagi: 20 bytes each:
place, size, loop, rate, -. The second file is the recordings (ADPCM of the PSP), the third, "dbsT", says what a number plays:
32 bytes each: type (1 play, 2 and 3 stop), .., program at +6, note at +7, volume +12, side +13, next number +22 (-1: none).

FU loads two banks for a hunter, one of the weapon MODEL (D_089A989C: Head, recordings) and one of the voice, and one table for
all (file 0x1257: 1-31 weapon, 32-47 voice). P3 has a bank for the weapon type and a small one for each model."""
import re, struct
TABLE, OURS = 0x1257, 0x30 # file of FU's table; what P3 calls n is n + OURS for us
AXE_TYPE, AXE_MODEL, AXE_TABLE = (2329, 2328), (2331, 2330), 2327 # files of P3: Head and recordings
MARK, SHORT, OWN = 0x53455841, 0x800, 1 << 30 # the last two are also in mod/src/sounds.c

def parse(head):
    """programs {n: (8 bytes, [splits])}, samples, recordings"""
    prog, smpl, vagi = struct.unpack_from("<3I", head, 0x14); last = lambda o: struct.unpack_from("<I", head, o + 8)[0]; P = {}
    for n in range(last(prog) + 1):
        o, = struct.unpack_from("<I", head, prog + 16 + 4 * n)
        if o != 0xFFFFFFFF: o += prog; P[n] = head[o:o + 8], [head[o + 8 + 14 * k:][:14] for k in range(head[o])]
    return P, [head[smpl + 16 + 12 * k:][:12] for k in range(last(smpl) + 1)], [struct.unpack_from("<5I", head, vagi + 16 + 20 * k) for k in range(last(vagi) + 1)]

def merge(banks, keep):
    """[(Head, recordings)]: one Head and the recordings of all; keep: the programs to take"""
    P, S, V, data = {}, [], [], bytearray()
    for head, raw in banks:
        p, s, v = parse(head); at = {}
        for n, (h, splits) in p.items():
            if n not in keep: continue
            assert n not in P; new = []
            for x in splits:
                sm = s[struct.unpack_from("<H", x, 12)[0]]; r, = struct.unpack_from("<H", sm, 10)
                if r not in at:
                    o, size, *rest = v[r]; at[r] = len(V); V.append((len(data), size, *rest)); data += raw[o:o + size] + bytes(-size % 64)
                new.append(x[:12] + struct.pack("<H", len(S))); S.append(sm[:10] + struct.pack("<H", at[r]))
            P[n] = h, new
    def chunk(tag, last, body): body += b"\xff" * (-len(body) % 16); return tag + struct.pack("<3I", len(body) + 16, last, 0xFFFFFFFF) + body
    n = max(P) + 1; places, body = [], b""
    for k in range(n):
        places.append(16 + 4 * n + len(body) if k in P else 0xFFFFFFFF)
        if k in P: body += P[k][0] + b"".join(P[k][1])
    c = [chunk(b"Prog", n - 1, struct.pack(f"<{n}I", *places) + body), chunk(b"Smpl", len(S) - 1, b"".join(S)), chunk(b"Vagi", len(V) - 1, b"".join(struct.pack("<5I", *v) for v in V))]
    head = b"Head" + struct.pack("<7I", 32, 2, MARK, SHORT, 32, 32 + len(c[0]), 32 + len(c[0]) + len(c[1])) + b"".join(c)
    assert len(head) <= SHORT; return head + bytes(SHORT - len(head)), bytes(data)

def table(fu, p3):
    """FU's table with the voices, then the entries of P3 from OURS on; there is room for 127, P3's moves use up to 74"""
    none = bytes(22) + b"\xff\xff" + bytes(8)
    e = [none] * 32 + [fu[16 + 32 * n:][:32] for n in range(32, OURS)] + [p3[16 + 32 * n:][:32] for n in range(75)]
    b = b"dbsT" + struct.pack("<3I", 16, 32 * len(e), len(e)) + b"".join(e); assert len(b) <= 0x1000
    return b + bytes(0x1000 - len(b))

def axe(fu, p3):
    """The recordings of the weapon type, which stay in our code, and for each model of P3 {Head, its own recordings}. The place
    of a recording of the first kind has OWN set. Model 0 has the bank of model 1."""
    keep, kind = (0, 4), (p3.read(AXE_TYPE[0]), p3.read(AXE_TYPE[1])); out, same = [], None # program 2 is used by none of the moves
    for m in range(26):
        k = 2 * max(m - 1, 0); one = (p3.read(AXE_MODEL[0] + k), p3.read(AXE_MODEL[1] + k))
        cut = len(merge([one], keep)[1]); head, data = merge([one, kind], keep); head = bytearray(head); v, = struct.unpack_from("<I", head, 0x1C)
        for i in range(struct.unpack_from("<I", head, v + 8)[0] + 1):
            o, = struct.unpack_from("<I", head, v + 16 + 20 * i)
            if o >= cut: struct.pack_into("<I", head, v + 16 + 20 * i, o - cut | OWN)
        struct.pack_into("<I", head, 16, (cut + SHORT - 1) // SHORT * SHORT) # the voice is loaded behind this
        assert same in (None, data[cut:]); same = data[cut:]; out.append((bytes(head), data[:cut]))
    return same, out, table(fu.read(TABLE), p3.read(AXE_TABLE))

# The other weapons (mod/src/more_sounds.h). Type here: name there, files of P3: table and Head of the type, Head of one model for the
# numbers whose program is 0: they are different for each model (sword and shield: the one that the models of both games have).
WEAPONS = {0: ("GREAT_SWORD", 2031, 2035, 2037), 2: ("HAMMER", 1869, 1873, 1875), 3: ("LANCE", 2173, 2177, 2179), 4: ("SWORD", 1950, 1954, 2008), 6: ("DUAL_BLADES", 2380, 2384, 2386),
           7: ("LONG_SWORD", 2256, 2258, 2260), 8: ("HORN", 2449, 2453, 2455), 9: ("GUNLANCE", 2516, 2520, 2522)}
HUNTER = (2697, 2696, 2698) # table, Head and recordings of the sounds all hunters share
PROGRAM = 2 # ours; the weapons of FU use 0, the voices 1
LOUDER = 1.35 # sounds of the weapons which both games have are so much louder here (table x program x split x sample); those of all hunters are not

def of_p3(p3, kind, number, common):
    """the entry of the table and [(split, sample, recording, bytes)] of a number of P3"""
    _, tab, head, model = WEAPONS[kind]; t = p3.read(HUNTER[0] if common else tab); e = t[16 + 32 * number:][:32]
    assert number < struct.unpack_from("<I", t, 12)[0] and e[0] == 1 and struct.unpack_from("<h", e, 22)[0] == -1, f"{kind}: {number} is no single sound"
    h, r = HUNTER[1:] if common else (head, head - 1) if e[6] else (model, model - 1); P, S, V = parse(p3.read(h)); raw = p3.read(r); out = []; loud = P[e[6]][0][2]
    for x in P[e[6]][1]:
        if x[2] <= e[7] <= x[3]: s = S[struct.unpack_from("<H", x, 12)[0]]; v = V[struct.unpack_from("<H", s, 10)[0]]; out.append((x[:8] + bytes([min(127, round(x[8] * loud / 127 * (1 if common else LOUDER)))]) + x[9:], s, v, raw[v[0]:v[0] + v[1]]))
    assert out, f"{kind}: {number} has no recording"; return e, out

def wanted(header):
    """{type: [(number of P3, one of all hunters)]} from more_sounds.h"""
    names = {w[0]: k for k, w in WEAPONS.items()}; r = {}
    for line in re.findall(r"^enum \{ (.*?_COUNT) \};", header, re.M):
        for n in line.replace("= MORE_SOUNDS", "").split(","):
            m = re.fullmatch(r"([A-Z_]+?)_(HUNTER_)?(\d+)", n.strip())
            if m: r.setdefault(names[m[1]], []).append((int(m[3]), bool(m[2])))
    return r

def more(p3, header):
    """more_sounds.raw for mod/src/sounds.c: 13 x {count, Head, size, entries}, then the Heads, the entries, the recordings"""
    want = wanted(header); body, index, at, data = bytearray(), {}, {}, bytearray()
    for kind, numbers in want.items():
        assert len(numbers) <= 15, "the table of hunters 3 and 4 has room for 63 numbers"; splits, S, V, entries = [], [], [], b""
        for k, (n, common) in enumerate(numbers):
            e, found = of_p3(p3, kind, n, common); entries += e[:6] + bytes([PROGRAM, k]) + e[8:]
            for x, s, v, raw in found:
                if raw not in at: at[raw] = len(data); data += raw + bytes(-len(raw) % 64)
                splits.append(x[:2] + bytes([k, k]) + x[4:12] + struct.pack("<H", len(S))); S.append(s[:5] + bytes([k]) + s[6:10] + struct.pack("<H", len(V))); V.append((raw, *v[1:]))
        index[kind] = (splits, S, V, entries)
    def head(splits, S, V, base):
        chunk = lambda tag, last, b: tag + struct.pack("<3I", len(b) + 16 + -len(b) % 16, last, 0xFFFFFFFF) + b + b"\xff" * (-len(b) % 16)
        n = 0xFFFFFFFF; prog = struct.pack("<3I", n, n, 28) + bytes([len(splits), 0xFF, 127, 0x40, 0, 0, 0xFF, 0xFF]) + b"".join(splits)
        c = [chunk(b"Prog", PROGRAM, prog), chunk(b"Smpl", len(S) - 1, b"".join(S)), chunk(b"Vagi", len(V) - 1, b"".join(struct.pack("<5I", base + at[v[0]] | OWN, *v[1:]) for v in V))]
        return b"Head" + struct.pack("<7I", 32, 2, 0xFFFFFFFF, 0, 32, 32 + len(c[0]), 32 + len(c[0]) + len(c[1])) + b"".join(c)
    size = 13 * 16 + sum(len(head(*x[:3], 0)) + len(x[3]) for x in index.values()); base = size + -size % 64; table = [(0, 0, 0, 0)] * 13; o = 13 * 16
    for kind, x in index.items(): h = head(*x[:3], base); table[kind] = (len(want[kind]), o, len(h), o + len(h)); body += h + x[3]; o += len(h) + len(x[3])
    return b"".join(struct.pack("<4I", *t) for t in table) + body + bytes(base - size) + data
