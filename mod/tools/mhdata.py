# /// script
# requires-python = ">=3.10"
# dependencies = ["numpy"]
# ///
"""List, extract and verify files in MHFU's encrypted DATA.BIN (ULES01213), read straight from the ISO.

Derived from the game's own loader in BOOT.BIN: seed 0x0884ec3c, keystream 0x0884ecac, decrypt 0x0884ea1c.
Each file is encrypted separately, seeded with its start sector. The file table uses seed 0.

  uv run tools/mhdata.py list    <iso>
  uv run tools/mhdata.py extract <iso> <outdir> [index ...]   (no index = everything)
  uv run tools/mhdata.py verify  <iso>

Portable 3rd (ULJM05800) uses the same cipher with another substitution table. Its program is encrypted on the disc, so
the table is read from build/p3rd/ram.bin: the memory 0x08800000-0x0A000000 of the running game, from PPSSPP.
"""
import collections, pathlib, struct, sys
import numpy as np

SECTOR = 2048
SBOX_ADDR, LOAD_ADDR, LOAD_OFF = 0x0899A018, 0x08804000, 0x25B4
SIZE_BYTES = 0x1968 # FU: pairs {file, exact size} behind the table

def iso_find(f, path):
    f.seek(16 * SECTOR); pvd = f.read(SECTOR)
    lba, size = struct.unpack_from("<I", pvd, 158)[0], struct.unpack_from("<I", pvd, 166)[0]
    for part in path.split("/"):
        f.seek(lba * SECTOR); d = f.read(size); i = 0
        while i < len(d):
            n = d[i]
            if n == 0:
                i = (i // SECTOR + 1) * SECTOR; continue
            if d[i + 33:i + 33 + d[i + 32]].split(b";")[0] == part.encode():
                lba, size = struct.unpack_from("<I", d, i + 2)[0], struct.unpack_from("<I", d, i + 10)[0]
                break
            i += n
        else:
            raise SystemExit(f"{path} not found in ISO")
    return lba * SECTOR, size

def _powers(mult, mod):
    out, x = [], 1
    while True:
        x = x * mult % mod
        out.append(x)
        if x == 1:
            return np.array(out, dtype=np.uint64)

LO, HI = _powers(0x7F8D, 0xFFF1), _powers(0x2345, 0xFFD9)

def keystream(seed, words):
    lo, hi = (seed & 0xFFFF) or 0x7F8D, (seed >> 16) or 0x2345
    a = np.resize(LO, words) * np.uint64(lo) % np.uint64(0xFFF1)
    b = np.resize(HI, words) * np.uint64(hi) % np.uint64(0xFFD9)
    return ((b << np.uint64(16)) + a).astype("<u4")

class Data:
    def __init__(self, iso):
        self.f = open(iso, "rb")
        self.f.seek(16 * SECTOR + 883)
        if self.f.read(7) == b"ULJM-05": # Portable 3rd
            ram = pathlib.Path(__file__).resolve().parents[2] / "build/p3rd/ram.bin"
            self.sbox = np.frombuffer(ram.read_bytes()[0x1A9A48:0x1A9B48], np.uint8)
        else:
            boot, _ = iso_find(self.f, "PSP_GAME/SYSDIR/BOOT.BIN")
            self.f.seek(boot + LOAD_OFF + SBOX_ADDR - LOAD_ADDR)
            self.sbox = np.frombuffer(self.f.read(256), np.uint8)
        assert len(set(self.sbox.tolist())) == 256, "substitution table not found: different game version?"
        self.inv = np.argsort(self.sbox).astype(np.uint8)
        self.base, self.size = iso_find(self.f, "PSP_GAME/USRDIR/DATA.BIN")
        head = np.frombuffer(self.decrypt(self.raw(0, 0x10000), 0), "<u4").tolist()
        self.count = head.index(self.size // SECTOR)
        self.toc = head[:self.count + 1]; k = self.count + 1
        while self.count > 0x1A00 and head[k] == self.toc[-1]: k += 1 # our longer table is filled up with its end
        self.sizes = head[k:k + SIZE_BYTES // 4]

    def raw(self, off, n):
        self.f.seek(self.base + off); return self.f.read(n)

    def decrypt(self, b, seed):
        return (self.sbox[np.frombuffer(b, np.uint8)].view("<u4") ^ keystream(seed, len(b) // 4)).tobytes()

    def encrypt(self, b, seed):
        x = (np.frombuffer(b, "<u4") ^ keystream(seed, len(b) // 4))
        return self.inv[x.view(np.uint8)].tobytes()

    def read(self, i):
        s, e = self.toc[i], self.toc[i + 1]
        return self.decrypt(self.raw(s * SECTOR, (e - s) * SECTOR), s)

def main():
    if len(sys.argv) < 3: raise SystemExit(__doc__)
    cmd, d = sys.argv[1], Data(sys.argv[2])
    if cmd == "list":
        for i in range(d.count):
            print(f"{i:5} sector {d.toc[i]:7} size {(d.toc[i+1]-d.toc[i])*SECTOR:9} {d.read(i)[:8].hex()}")
    elif cmd == "extract":
        out = pathlib.Path(sys.argv[3]); out.mkdir(parents=True, exist_ok=True)
        for i in map(int, sys.argv[4:]) if len(sys.argv) > 4 else range(d.count):
            (out / f"{i:04}.bin").write_bytes(d.read(i))
        print("extracted to", out)
    elif cmd == "verify":
        t = d.toc[:d.count + 1]
        assert all(a <= b for a, b in zip(t, t[1:])), "file table is not ordered"
        magic = collections.Counter()
        for i in range(d.count):
            s, n = t[i], (t[i+1] - t[i]) * SECTOR
            raw = d.raw(s * SECTOR, n); plain = d.decrypt(raw, s)
            assert d.encrypt(plain, s) == raw, f"round trip failed for {i}"
            magic[plain[:4]] += 1
        print(f"{d.count} files, table ordered and ends at DATA.BIN size, all re-encrypt to the original bytes")
        print("first words after table:", d.sizes[:8])
        for m, c in magic.most_common(25): print(f"{c:6} {m.hex()} {m!r}")
    else: raise SystemExit(__doc__)

if __name__ == "__main__": main()
