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

def check_moved(name, old, new):
    """A few edits change few bytes; code that moved changes a large part of everything after it."""
    n = min(len(old), len(new)); a, b = (np.frombuffer(x[:n], np.uint8) for x in (old, new))
    changed = int((a != b).sum())
    if len(old) != len(new) or changed > n // 20:
        raise SystemExit(f"{name}: {changed} of {n} bytes changed, size {len(old)} -> {len(new)}: "
                         "the code after a changed function has probably moved")
    print(f"{name}: {changed} bytes changed")

def main():
    if len(sys.argv) != 4: raise SystemExit(__doc__)
    src, build, out = map(pathlib.Path, sys.argv[1:])
    if out.exists() and out.samefile(src): raise SystemExit("output must not be the original ISO")
    d = Data(src); changes = []      # (offset in ISO, bytes, label)
    boot = (build / "BOOT.BIN").read_bytes()
    off, size = iso_find(d.f, "PSP_GAME/SYSDIR/BOOT.BIN"); d.f.seek(off)
    old_boot = d.f.read(size)
    if old_boot != boot:
        check_moved("BOOT.BIN", old_boot, boot)
        for name in ("BOOT.BIN", "EBOOT.BIN"):
            off, size = iso_find(d.f, "PSP_GAME/SYSDIR/" + name)
            if len(boot) > size: raise SystemExit(f"BOOT.BIN is {len(boot)} bytes, {name} has room for {size}")
            changes.append((off, boot.ljust(size, b"\0"), name))
    sizes = list(d.sizes); pairs = {sizes[k]: k + 1 for k in range(0, len(sizes) - 1, 2) if sizes[k + 1]}
    seen = 0
    for i in range(d.count):
        s, room = d.toc[i], (d.toc[i + 1] - d.toc[i]) * SECTOR
        if not room or d.decrypt(d.raw(s * SECTOR, 64), s)[:4] != b"MWo3": continue
        old = d.read(i); name = old[32:64].split(b"\0")[0].decode(); path = build / "overlays" / name
        if not path.exists(): continue
        seen += 1; new = path.read_bytes(); used = sizes[pairs[i]]
        if new == old[:used]: continue
        check_moved(name, old[:used], new)
        if len(new) > room: raise SystemExit(f"{name} is {len(new)} bytes, its place on the disc has {room}")
        sizes[pairs[i]] = len(new)
        plain = new + (old[len(new):] if len(new) >= used else bytes(used - len(new)) + old[used:])
        changes.append((d.base + s * SECTOR, d.encrypt(plain, s), name))
    if sizes != d.sizes:
        head = d.decrypt(d.raw(0, 0x6808 + SIZE_BYTES), 0)[:0x6808] + struct.pack(f"<{len(sizes)}I", *sizes)
        changes.append((d.base, d.encrypt(head, 0), "file table"))
    out.unlink(missing_ok=True)
    pathlib.Path(out).unlink(missing_ok=True)  # a running PPSSPP keeps the old file
    if subprocess.run(["cp", "-c", src, out], capture_output=True).returncode: shutil.copyfile(src, out)
    with open(out, "r+b") as f:
        for off, data, _ in changes: f.seek(off); f.write(data)
    print(f"{seen} overlays compared; changed: {', '.join(c[2] for c in changes) or 'nothing'}\nwrote {out}")

if __name__ == "__main__": main()
