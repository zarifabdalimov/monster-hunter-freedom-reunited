# /// script
# requires-python = ">=3.10"
# dependencies = ["numpy"]
# ///
"""Put the rebuilt BOOT.BIN and overlays into a copy of the ISO. The original ISO is only read.

  uv run mod/tools/make_iso.py <original.iso> <build dir> <output.iso>

The disc boots EBOOT.BIN, an encrypted copy of BOOT.BIN. PPSSPP also accepts a plain
executable there, so a changed BOOT.BIN is written over both. (A real PSP needs custom firmware.)
Files keep their place on the disc: one that outgrows its sectors is refused. So is a file whose
code has moved: BOOT.BIN and the overlays call each other at fixed addresses, so a function
that is replaced must keep its size (put longer code elsewhere and call it).
"""
import pathlib, shutil, struct, subprocess, sys
import numpy as np
from mhdata import Data, SECTOR, SIZE_BYTES, iso_find

def built(build, name):
    """the module with the hooks of extra.py if it has any"""
    p = build / "hooked" / name; return p if p.exists() else build / name

def check_moved(name, old, new):
    """A few edits change few bytes; code that moved changes a large part of everything after it."""
    if name == "BOOT.BIN": new = new[:len(old)] # behind it: our own segment
    n = min(len(old), len(new)); a, b = (np.frombuffer(x[:n], np.uint8) for x in (old, new))
    changed = int((a != b).sum())
    if len(old) != len(new) or changed > n // 20:
        raise SystemExit(f"{name}: {changed} of {n} bytes changed, size {len(old)} -> {len(new)}: "
                         "the code after a changed function has probably moved")
    print(f"{name}: {changed} bytes changed")

def grow(d, data, end, boot=b"", places=()):
    """DATA.BIN is the last file of the disc, with one empty sector after it: write behind it, correct both sizes."""
    both = lambda n: struct.pack("<I", n) + struct.pack(">I", n); f = d.f
    f.seek(0, 2); assert f.tell() == d.base + d.size + SECTOR, "DATA.BIN is not the last file"
    f.seek(0); disc = f.read(1 << 20); key = both(d.base // SECTOR) + both(d.size); at = disc.find(key)
    assert at >= 0 and disc.find(key, at + 1) < 0, "directory entry of DATA.BIN not found"
    boot += bytes(-len(boot) % SECTOR); new, out = d.base + end, []
    for name, off, size in places:
        key = both(off // SECTOR) + both(size); e = disc.find(key); assert e >= 0 and disc.find(key, e + 1) < 0, f"directory entry of {name} not found"
        out.append((e, both(new // SECTOR) + both(len(boot)), f"place of {name}"))
    return out + [(d.base + d.size, data + boot + bytes(SECTOR), "new files"), (at + 8, both(end), "size of DATA.BIN"),
            (16 * SECTOR + 80, both((new + len(boot)) // SECTOR + 1), "size of the disc")]

def main():
    if len(sys.argv) != 4: raise SystemExit(__doc__)
    root = pathlib.Path(__file__).resolve().parents[2]; need = [n for n in (19, 5355, 6657, 6658) if not (root / f"build/new_files/{n}.bin").exists()]
    if need and "#define MOD_SWITCH_AXE 1" in (root / "include/mod_axe.h").read_text():
        raise SystemExit(f"MOD_SWITCH_AXE needs build/new_files/{need[0]}.bin: run mod/tools/switch_axe.py, or set it to 0 in include/mod_axe.h")
    src, build, out = map(pathlib.Path, sys.argv[1:])
    if out.exists() and out.samefile(src): raise SystemExit("output must not be the original ISO")
    d = Data(src); changes = []      # (offset in ISO, bytes, label)
    boot = built(build, "BOOT.BIN").read_bytes(); moved_boot = None
    off, size = iso_find(d.f, "PSP_GAME/SYSDIR/BOOT.BIN"); d.f.seek(off)
    old_boot = d.f.read(size)
    if old_boot != boot:
        check_moved("BOOT.BIN", old_boot, boot)
        places = [(n, *iso_find(d.f, "PSP_GAME/SYSDIR/" + n)) for n in ("BOOT.BIN", "EBOOT.BIN")]
        if len(boot) <= min(size for _, _, size in places): changes += [(off, boot.ljust(size, b"\0"), n) for n, off, size in places]
        else: moved_boot = places # it gets a new place behind DATA.BIN
    sizes = list(d.sizes); pairs = {sizes[k]: k + 1 for k in range(0, len(sizes) - 1, 2) if sizes[k + 1]}
    seen = 0
    for i in range(d.count):
        s, room = d.toc[i], (d.toc[i + 1] - d.toc[i]) * SECTOR
        if not room or d.decrypt(d.raw(s * SECTOR, 64), s)[:4] != b"MWo3": continue
        old = d.read(i); name = old[32:64].split(b"\0")[0].decode(); path = built(build, "overlays/" + name)
        if not path.exists(): continue
        seen += 1; new = path.read_bytes(); used = sizes[pairs[i]]
        if new[used:] == old[used:len(new)]: new = new[:used] # extracted copies have the padding of the disc, too
        if new == old[:used]: continue
        check_moved(name, old[:used], new)
        if len(new) > room: raise SystemExit(f"{name} is {len(new)} bytes, its place on the disc has {room}")
        sizes[pairs[i]] = len(new)
        plain = new + (old[len(new):] if len(new) >= used else bytes(used - len(new)) + old[used:])
        changes.append((d.base + s * SECTOR, d.encrypt(plain, s), name))
    new = []
    if "#define MOD_NEW_FILES 1" in (build.parents[1] / "include/mod.h").read_text():
        toc, folder = d.toc[:d.count + 1], build.parent / "new_files"
        while len(new) < 13 and (folder / f"{d.count + len(new)}.bin").exists():
            b = (folder / f"{d.count + len(new)}.bin").read_bytes(); b += bytes(-len(b) % SECTOR)
            new.append(d.encrypt(b, toc[-1])); toc.append(toc[-1] + len(b) // SECTOR)
        # longer versions of old files go behind them. The size of a file is the distance to the next one, unless the size
        # list names it: list the file and the one before it, in place of entries that say nothing new.
        spare = [k for k in range(0, len(sizes) - 1, 2) if sizes[k] < d.count and sizes[k + 1] == (d.toc[sizes[k] + 1] - d.toc[sizes[k]]) * SECTOR]
        tail, moved = toc[-1], {}
        switches = (build.parents[1] / "include/mod_moves.h").read_text()
        off = [n for n, name in ((3397, "GREAT_SWORD"), (3398, "HEAVY_BOWGUN"), (3399, "HAMMER"), (3400, "LANCE"), (3401, "SWORD_SHIELD"), (3402, "LIGHT_BOWGUN"), (3403, "DUAL_BLADES"), (3404, "LONG_SWORD"), (3405, "HORN"), (3406, "GUNLANCE")) if f"#define MOD_{name} 0" in switches]
        for f in sorted(folder.glob("*.bin"), key=lambda f: int(f.stem)):
            i = int(f.stem)
            if i >= d.count or i in off: continue # a weapon as it was needs its old motions
            b = f.read_bytes(); b += bytes(-len(b) % SECTOR); moved[i] = (tail, len(b))
            new.append(d.encrypt(b, tail)); tail += len(b) // SECTOR
        for i in sorted({j for i in moved for j in (i - 1, i)}):
            size = moved[i][1] if i in moved else (d.toc[i + 1] - d.toc[i]) * SECTOR; k = next((k for k in range(0, len(sizes) - 1, 2) if sizes[k] == i), None)
            if k is None: k = spare.pop(0)
            elif i not in moved: continue
            sizes[k:k + 2] = [i, size]
        for i, (at, _) in moved.items(): toc[i] = at
        toc += toc[-1:] * (0x6840 // 4 - len(toc)); toc[-1] = tail # files beyond the table, see mod/src/files.c: the last word says where they start
        for k in range(len(list((folder / "more").glob("*.bin")))):
            b = (folder / f"more/{k}.bin").read_bytes(); b += bytes(-len(b) % SECTOR); new.append(d.encrypt(b, tail)); tail += len(b) // SECTOR
        end = tail * SECTOR
        head = struct.pack(f"<{len(toc) + len(sizes)}I", *toc, *sizes); assert len(head) == 0x6840 + SIZE_BYTES <= d.toc[0] * SECTOR
        changes.append((d.base, d.encrypt(head, 0), f"file table with {len(new)} new files, {len(moved)} of them in place of old ones"))
        changes += grow(d, b"".join(new), end, *((boot, moved_boot) if moved_boot else ())); moved_boot = None
    elif sizes != d.sizes:
        head = d.decrypt(d.raw(0, 0x6808 + SIZE_BYTES), 0)[:0x6808] + struct.pack(f"<{len(sizes)}I", *sizes)
        changes.append((d.base, d.encrypt(head, 0), "file table"))
    if moved_boot: raise SystemExit("a longer BOOT.BIN needs MOD_NEW_FILES")
    pathlib.Path(out).unlink(missing_ok=True)  # a running PPSSPP keeps the old file
    if subprocess.run(["cp", "-c", src, out], capture_output=True).returncode: shutil.copyfile(src, out)
    with open(out, "r+b") as f:
        for off, data, _ in changes: f.seek(off); f.write(data)
    print(f"{seen} overlays compared; changed: {', '.join(c[2] for c in changes) or 'nothing'}\nwrote {out}")

if __name__ == "__main__": main()
