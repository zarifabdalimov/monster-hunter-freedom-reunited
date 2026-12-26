#!/usr/bin/env python3
"""With every switch at 0 the build must be the original game, byte by byte.   mod/build.sh original

Works in a clone of the project, build/original, so the headers of the project are never touched, also not when this is stopped.
There every `#define MOD_<NAME> 0|1` of every header becomes 0 (found by pattern: a new switch needs no entry here), the usual
build runs (build_mod.py: compiles what depends on the headers, links on the Mac), and then these are compared:
  - each module that was linked again, with the one of the original game
  - the whole ISO, with the original ISO
Known differences would have to be in ALLOWED, each with its reason. The first run takes about as long as the largest link, the
next ones link only what has other bytes."""
import hashlib, json, os, re, shutil, subprocess, sys
from pathlib import Path
import build_mod

ROOT = Path(__file__).resolve().parents[2]
COPY = ROOT / "build/original"
SOURCES = ("include", "src", "config", "mod", "tools", "orig", "asm", "extracted") # what a build reads
FILES = ("build.ninja", "objdiff.json", "decomp.toml", ".ninja_deps", ".ninja_log")
SWITCH = re.compile(rb"^([ \t]*#[ \t]*define[ \t]+(MOD_\w+)[ \t]+)([01])[ \t]*(?=\r?$|/[*/])", re.M)
ALLOWED = [] # (first byte, end, reason) in the ISO: none, it is equal

def clone(a, b):
    """a copy that shares the blocks on the disk; keeps the times, which ninja compares"""
    b.parent.mkdir(parents=True, exist_ok=True)
    if subprocess.run(["cp", "-cRp", a, b], capture_output=True).returncode: subprocess.run(["cp", "-Rp", a, b], check=True)

def sync():
    base = ROOT / "build" / build_mod.VERSION; mark = COPY / "build/base.json"
    now = {p.name: p.stat().st_mtime for p in sorted(base.glob("*.elf"))} # the verified build that the clone was made from
    if not mark.exists() or json.loads(mark.read_text()) != now:
        if COPY.exists(): shutil.rmtree(COPY)
        for n in FILES:
            if (ROOT / n).exists(): clone(ROOT / n, COPY / n)
        for n in SOURCES: clone(ROOT / n, COPY / n)
        clone(base, COPY / "build" / base.name); clone(ROOT / build_mod.HOST, COPY / build_mod.HOST); mark.write_text(json.dumps(now))
    # the headers of ours are written below, only when they are new: a new time would compile everything again
    keep = [h.relative_to(ROOT / "include") for h in headers(ROOT) if h.is_relative_to(ROOT / "include")]
    for n in SOURCES:
        subprocess.run(["rsync", "-a", "--delete", *(f"--exclude=/{k}" for k in keep if n == "include"), f"{ROOT / n}/", f"{COPY / n}/"], check=True)
    iso = build_mod.game_iso()
    if not (COPY / iso.name).exists(): clone(iso, COPY / iso.name)

def headers(root):
    """every header with a switch"""
    return [h for d in ("include", "mod/src", "src") for h in sorted((root / d).rglob("*.h")) if SWITCH.search(h.read_bytes())]

def switches_off():
    off, on = {}, []
    for h in headers(ROOT):
        text = h.read_bytes(); new = SWITCH.sub(rb"\g<1>0 ", text); rel = h.relative_to(ROOT); to = COPY / rel
        for _, n, v in SWITCH.findall(text): off[n.decode()] = rel; on += [n.decode()] if v == b"1" else []
        if not to.exists() or to.read_bytes() != new: to.write_bytes(new)
    # a switch written in another way (1u, (1), defined in a .c) would stay on: every name in an #if must be one of ours, or made of them
    made = {}
    for h in sorted((ROOT / "include").rglob("*.h")) + sorted((ROOT / "mod/src").glob("*.h")):
        for n, v in re.findall(r"^[ \t]*#[ \t]*define[ \t]+(MOD_\w+)[ \t]+(.*)", h.read_text(errors="replace"), re.M): made[n] = v
    used = set()
    for d in ("include", "src", "mod/src"):
        for f in (ROOT / d).rglob("*.[ch]*"):
            t = f.read_bytes()
            if b"MOD_" in t:
                for line in re.findall(rb"^[ \t]*#[ \t]*(?:el)?if\b.*", t, re.M): used |= set(re.findall(r"\bMOD_\w+", line.decode()))
    def zero(n, depth=0):
        parts = re.findall(r"\bMOD_\w+", made.get(n, "")); return n in off or (depth < 9 and bool(parts) and all(zero(p, depth + 1) for p in parts))
    bad = sorted(n for n in used if not zero(n))
    if bad: sys.exit(f"cannot turn off {', '.join(bad)}: write it as `#define {bad[0]} 0` or `1` in a header")
    print(f"{len(off)} switches at 0: {', '.join(sorted(off))}\n  ({len(on)} of them are 1 in the project)", flush=True)

def ranges(a, b, step=1 << 22):
    """[(first, end)] of what differs between two files; gaps below 16 bytes count as one place"""
    import itertools
    out = []
    with open(a, "rb") as f, open(b, "rb") as g:
        for at in itertools.count(0, step):
            x, y = f.read(step), g.read(step)
            if not x and not y: return out
            if x == y: continue
            n = min(len(x), len(y)); d = [i for i in range(n) if x[i] != y[i]] + ([n, max(len(x), len(y)) - 1] if len(x) != len(y) else [])
            for i in d:
                if out and at + i - out[-1][1] < 16: out[-1][1] = at + i + 1
                else: out.append([at + i, at + i + 1])

def main():
    os.chdir(ROOT)
    if not (ROOT / "build" / build_mod.VERSION / "BOOT.BIN").exists(): sys.exit("build the unmodified game first: mod/build.sh setup && mod/build.sh")
    sync(); switches_off(); out = COPY / "build/mhfu-mod.iso"; out.unlink(missing_ok=True)
    subprocess.run([sys.executable, COPY / "mod/tools/build_mod.py"], check=True, cwd=COPY)
    bad = 0; mods = COPY / "build/mod"; hooked = [p for p in (mods / "hooked").rglob("*") if p.is_file()]
    if hooked: bad += 1; print("DIFFERENT our own code is still built:", ", ".join(p.name for p in hooked))
    for p in sorted([*mods.glob("BOOT.BIN"), *(mods / "overlays").glob("*.ovl")]):
        old = (ROOT / "extracted" / p.relative_to(mods)).read_bytes(); new = p.read_bytes()
        # behind an extracted module lies what fills its sectors on the disc; the verified build says where it ends
        size = (ROOT / "build" / build_mod.VERSION / p.relative_to(mods)).stat().st_size; old = old[:size]
        same = new == old; d = [i for i in range(min(len(old), len(new))) if old[i] != new[i]]
        print("equal    " if same else "DIFFERENT", p.name, f"{len(new)} bytes" if same else f"{len(d)} bytes, size {len(old)} -> {len(new)}, first at {d[0] if d else len(new):#x}"); bad += not same
    iso = build_mod.game_iso(); diff = ranges(iso, out)
    for a, b in diff:
        why = next((r for x, y, r in ALLOWED if x <= a and b <= y), None); bad += why is None
        print("allowed  " if why else "DIFFERENT", f"ISO {a:#x}-{b:#x}", why or "")
    if not diff: print("equal     ISO", out.stat().st_size, "bytes, SHA-1", hashlib.file_digest(open(out, "rb"), "sha1").hexdigest())
    print("NOT the original game" if bad else "with all switches at 0 the build is the original game"); return bad > 0

if __name__ == "__main__": sys.exit(main())
