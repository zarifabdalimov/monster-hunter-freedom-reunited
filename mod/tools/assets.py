#!/usr/bin/env python3
"""Our pictures become a texture pack of PPSSPP, build/textures/ULES01213. See mod/assets/README.md. The last step of mod/build.sh iso; needs only Python.
    python3 mod/tools/assets.py [profile ..]      also into these profiles in build/ (always: ppsspp-test, ppsspp-axe, if they are there)"""
import re, shutil, struct, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OURS, LOCAL, PACK = ROOT / "mod/assets/textures", ROOT / "mod/assets/local/textures", ROOT / "build/textures/ULES01213"
PROFILES = "ppsspp-test", "ppsspp-axe" # of the tests, of mod/play.sh

def textures():
    """name: (texture, (w, h) of the part, (w, h) of the whole or None)"""
    out = {}
    for n, line in enumerate((OURS / "list.txt").read_text().splitlines(), 1):
        if not line.strip() or line.startswith("#"): continue
        m = re.match(r"(\w+)\s+([0-9a-f]{24})\s+(\d+)x(\d+)(?:\s+of\s+(\d+)x(\d+))?(\s|$)", line)
        if not m or m[1] in out: sys.exit(f"list.txt, line {n}: {'a second ' + m[1] if m else 'not understood'}")
        out[m[1]] = m[2], (int(m[3]), int(m[4])), (int(m[5]), int(m[6])) if m[5] else None
    return out

def png_size(p):
    head = p.read_bytes()[:24]
    if head[:8] != b"\x89PNG\r\n\x1a\n": sys.exit(f"{p.relative_to(ROOT)}: no PNG")
    return struct.unpack(">II", head[16:24])

def chosen():
    """name: file, the local one first"""
    known, out = textures(), {}
    for folder in (OURS, LOCAL):
        for p in sorted(folder.glob("*.png")):
            if p.stem not in known: sys.exit(f"{p.relative_to(ROOT)}: no such name in mod/assets/textures/list.txt")
            (w, h), (x, y) = known[p.stem][1], png_size(p)
            if x * h != y * w or x < w: sys.exit(f"{p.relative_to(ROOT)} is {x}x{y}: it must have the shape of {w}x{h}")
            out[p.stem] = p
    return out

def install(profile):
    psp = ROOT / "build" / profile / ".config/ppsspp/PSP"; ini = psp / "SYSTEM/ppsspp.ini"; to = psp / "TEXTURES/ULES01213"
    if not ini.exists(): return False
    old = to / "textures.ini"
    if old.exists(): # what an older pack had and this one has not
        for name in re.findall(r"^[0-9a-f]{24} = ([\w-]+\.png)$", old.read_text(), re.M):
            if not (PACK / name).exists(): (to / name).unlink(missing_ok=True)
    shutil.copytree(PACK, to, dirs_exist_ok=True)
    if not re.search(r"^ReplaceTextures = True", ini.read_text(), re.M): print(f"{profile}: ReplaceTextures is off, the pictures do not show")
    return True

def pack(profiles=()):
    known, have = textures(), chosen()
    shutil.rmtree(PACK, ignore_errors=True); PACK.mkdir(parents=True)
    for n, p in have.items(): shutil.copy(p, PACK)
    ranges = "".join(f"0x{known[n][0][:8]},{w[0]},{w[1]} = {known[n][1][0]},{known[n][1][1]}\n" for n in have if (w := known[n][2]))
    (PACK / "textures.ini").write_text(f"[options]\nversion = 1\nhash = quick\n\n[hashranges]\n{ranges}\n[hashes]\n" + "".join(f"{known[n][0]} = {n}.png\n" for n in have))
    done = [q for q in dict.fromkeys((*PROFILES, *profiles)) if install(q)]
    if missing := set(profiles) - set(done): sys.exit("no profile " + ", ".join(sorted(missing)))
    local = sum(p.parent == LOCAL for p in have.values())
    print(f"textures: {len(have) - local} of ours, {local} local, {len(known) - len(have)} as in the game; in {', '.join(done) or 'no profile'}")

if __name__ == "__main__": pack(sys.argv[1:])
