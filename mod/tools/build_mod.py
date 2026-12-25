#!/usr/bin/env python3
"""Build the game with our changes and write build/mhfu-mod.iso.   mod/build.sh iso

Compiles in the container, then links on the Mac: GNU ld takes over 10 minutes for the largest
modules under emulation, 2-3 natively, with the same result. Only modules that have an object
newer than the verified unmodified build are linked. That build (build/ULES01213) is kept as it is.
"""
import hashlib, io, os, re, subprocess, sys, tarfile, urllib.request
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import extra

ROOT = Path(__file__).resolve().parents[2]
VERSION = "ULES01213"
BASE, OUT, HOST = Path("build") / VERSION, Path("build/mod"), Path("build/host-binutils")
URL = "https://github.com/decompals/binutils-mips-ps2-decompals/releases/download/v0.10/binutils-mips-ps2-decompals-macos-arm64.tar.gz"
SHA256 = "948cc736e01b2c135168caabfb616f6ed8efe89f1dad1ed8ef1ca74acb1b742c"
PREFIX = "mips-ps2-decompals-"

def game_iso():
    """The ISO of Freedom Unite: the folder may hold other games."""
    for p in sorted(ROOT.glob("*.iso")):
        with p.open("rb") as f:
            f.seek(16 * 2048)
            if b"ULES-01213" in f.read(2 * 1024 * 1024): return p
    sys.exit("no ISO of ULES01213 in the project folder")

def host_binutils():
    if (HOST / (PREFIX + "ld")).exists(): return
    data = urllib.request.urlopen(URL, timeout=120).read()
    if hashlib.sha256(data).hexdigest() != SHA256: sys.exit("binutils: wrong checksum")
    HOST.mkdir(parents=True, exist_ok=True)
    tarfile.open(fileobj=io.BytesIO(data)).extractall(HOST, filter="data")

def link(module):
    name = "BOOT.BIN" if module == "boot" else f"overlays/{module}.ovl"
    elf, out = OUT / f"{module}.elf", OUT / name
    pre = "" if module == "boot" else module + "."
    scripts = [BASE / f"{pre}undefined_syms_auto.txt", BASE / f"{pre}undefined_funcs_auto.txt",
               Path("config") / VERSION / f"{module}.aliases.ld",
               Path("mod") / f"{module}.symbols.ld"]
    args = [a for s in scripts if s.exists() for a in ("-T", str(s))]
    subprocess.run([sys.executable, "tools/psp/link.py", HOST / (PREFIX + "ld"), BASE / f"{module}.ld",
                    OUT / f"{module}.map", elf, "-EL", "--no-check-sections", *args], check=True)
    subprocess.run([HOST / (PREFIX + "objcopy"), "-O", "binary", elf, out], check=True)
    print("linked", name, flush=True)

def main():
    os.chdir(ROOT)
    if not (BASE / "BOOT.BIN").exists(): sys.exit("build the unmodified game first: mod/build.sh setup && mod/build.sh")
    host_binutils(); (OUT / "overlays").mkdir(parents=True, exist_ok=True)
    objects = {p.stem: re.findall(r"^\s*(build/\S+\.o)\(", p.read_text(), re.M) for p in BASE.glob("*.ld")}
    listing = OUT / "objects.txt"
    listing.write_text("\n".join(sorted({o for v in objects.values() for o in v})))
    subprocess.run(["mod/build.sh", "sh", "-c", f"xargs -n 20000 ninja -j {os.environ.get('JOBS', '10')} < {listing} > build/mod/ninja.log 2>&1 || (tail -40 build/mod/ninja.log; exit 1)"], check=True)
    todo, stamps = [], {}
    for module, objs in objects.items():
        newest = max(os.stat(o).st_mtime for o in set(objs)); base = (BASE / f"{module}.elf").stat().st_mtime
        out = OUT / ("BOOT.BIN" if module == "boot" else f"overlays/{module}.ovl")
        if newest <= base: out.unlink(missing_ok=True); continue
        # a changed header compiles many files again, most to the same bytes: link only for other bytes
        h = hashlib.sha256(); symbols = Path("mod") / f"{module}.symbols.ld"
        for o in sorted(set(objs)):
            if os.stat(o).st_mtime > base: h.update(o.encode() + hashlib.sha256(Path(o).read_bytes()).digest())
        if symbols.exists(): h.update(symbols.read_bytes())
        stamp = OUT / f"{module}.sha256"; stamps[module] = (stamp, h.hexdigest())
        if not out.exists() or not stamp.exists() or stamp.read_text() != h.hexdigest(): stamp.unlink(missing_ok=True); todo.append(module)
    print("to link:", ", ".join(todo) or "nothing", flush=True)
    with ThreadPoolExecutor(6) as pool: list(pool.map(link, todo))
    for m in todo: stamps[m][0].write_text(stamps[m][1])
    if not (OUT / "BOOT.BIN").exists(): (OUT / "BOOT.BIN").write_bytes((BASE / "BOOT.BIN").read_bytes())
    extra.apply(ROOT / OUT, HOST); iso = game_iso()
    subprocess.run(["uv", "run", "-q", "mod/tools/make_iso.py", iso, OUT, "build/mhfu-mod.iso"], check=True)

if __name__ == "__main__": main()
