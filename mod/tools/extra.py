"""Our own code outside the modules of the game (mod/src/*.c): compile it, link it at EXTRA_BASE and hook it in.

build_mod.py calls apply(). It reads the linked modules in build/mod, writes hooked copies to build/mod/hooked and the code to
build/mod/hooked/extra.bin. BOOT.BIN gets the code as a second segment, which the system loads at the start: the file has
more than 300 program headers for the overlays which load nothing, one of them is used for it.

A hook replaces the first two instructions of a function by a jump. They move into a small piece of code that ends with a
jump to the third one: that is what ORIG() calls."""
import pathlib, re, struct, subprocess
ROOT = pathlib.Path(__file__).resolve().parents[2]
BASE, ROOM, BOOT_BASE, BOOT_LOAD, BOOT_OFFSET = 0x09E00000, 0x100000, 0x8801A4C, 0x8804000, 0x25B4
GCC = "~/lbp-gcc4/psp-gcc-4.0.4a-mhfu2/bin/psp-gcc -O2 -G0 -fshort-wchar -fno-builtin -Wall -Werror-implicit-function-declaration -Iinclude -Imod/src"
JUMPS = {1, 2, 3, 4, 5, 6, 7, 20, 21, 22, 23} # first six bits of instructions that jump

def enabled(): return "#define MOD_SWITCH_AXE 1" in (ROOT / "include/mod_axe.h").read_text()

def module_base(name): return BOOT_BASE if name == "BOOT.BIN" else {"game_sub": 0x9C19000}.get(name, 0x9A5F200)

MOVABLE = ("BOOT.BIN", "lobby_task", "edit_task", "game_task", "game_sub") # the modules that use the tables of MOVE

def uses(w):
    """[(place of a lui, [(place of the instruction with the lower half, address)])] of the words w"""
    for i, x in enumerate(w):
        if x >> 26 != 15: continue
        has, found = {x >> 16 & 31}, [] # the registers with the upper half, also after an index was added
        for j in range(i + 1, min(i + 40, len(w))):
            y = w[j]; op, a, t, d = y >> 26, y >> 21 & 31, y >> 16 & 31, y >> 11 & 31
            if a in has and op in (9, 32, 33, 35, 36, 37, 40, 41, 43, 49, 57): found.append((j, ((x & 0xFFFF) << 16) + (y & 0xFFFF) - ((y & 0x8000) << 1)))
            if op == 0 and y & 63 == 0x21 and (a in has) != (t in has): has.add(d)
            elif op == 0 and y: has.discard(d)
            elif op in (8, 9, 10, 11, 12, 13, 14, 15, 32, 33, 35, 36, 37): has.discard(t)
            before = w[j - 1] # j is the slot behind a jump: what follows is other code, or a call has used the registers
            if before >> 26 == 2 or before >> 16 == 0x1000 or (before >> 26 == 0 and before & 63 == 8): break
            if before >> 26 == 3 or (before >> 26 == 0 and before & 63 == 9): has -= {*range(1, 16), 24, 25}
            if not has: break
        if found: yield i, found

def move(image, moves):
    """the addresses in the tables of moves [(from, end, to)] become those of the copies; returns how many"""
    n = len(image) // 4; w = list(struct.unpack_from(f"<{n}I", image)); count = 0; changed = {}
    for i, found in uses(w):
        new = [next((a - f + t for f, e, t in moves if f <= a < e), None) for _, a in found]
        if all(a is None for a in new): continue
        high = {(a + 0x8000) >> 16 for a in new if a is not None}
        if None in new or len(high) > 1: raise SystemExit(f"move: a lui for two places, {[hex(a) for _, a in found]}")
        changed[i] = w[i] & 0xFFFF0000 | high.pop(); count += 1
        for (j, _), a in zip(found, new): v = w[j] & 0xFFFF0000 | a & 0xFFFF; assert changed.setdefault(j, v) == v
    for i, v in changed.items(): struct.pack_into("<I", image, 4 * i, v)
    return count

def apply(out, binutils):
    out = pathlib.Path(out); done = out / "hooked"; done.mkdir(parents=True, exist_ok=True)
    for f in done.rglob("*"):
        if f.is_file(): f.unlink()
    if not enabled(): return
    tool = lambda n, *a: subprocess.run([str(ROOT / binutils / f"mips-ps2-decompals-{n}"), *map(str, a)], check=True, capture_output=True, text=True).stdout
    src = sorted((ROOT / "mod/src").glob("*.c")); rel = out.relative_to(ROOT) if out.is_absolute() else out
    subprocess.run([str(ROOT / "mod/build.sh"), "sh", "-c", " && ".join(f"{GCC} -c -o {rel}/hooked/{s.stem}.o mod/src/{s.name}" for s in src)], check=True)
    objs = [done / f"{s.stem}.o" for s in src]; names = set()
    for o in objs: names |= set(re.findall(r"^\s+U (\S+)$", tool("nm", o), re.M))
    lines = []
    for n in sorted(names):
        m = re.fullmatch(r"(?:func|D)_([0-9A-F]{8})(_\w+)?", n)
        if m: lines.append(f"{n} = 0x{m[1]};")
    lines.append(f"""SECTIONS {{ . = 0x{BASE:X}; .text : {{ *(.text .text.*) }} . = ALIGN(16); .rodata : {{ *(.rodata .rodata.* .lit*) }}
 . = ALIGN(16); .data : {{ *(.data .data.*) }} . = ALIGN(16); .hooks : {{ hooks_start = .; *(.hooks) hooks_end = .; }} .patches : {{ patches_start = .; *(.patches) patches_end = .; }} .moves : {{ moves_start = .; *(.moves) moves_end = .; }}
 . = ALIGN(16); .bss : {{ *(.bss .bss.* .sbss .sbss.* .scommon COMMON) }} end = .; /DISCARD/ : {{ *(.reginfo .mdebug* .comment .pdr .gnu.attributes .eh_frame .note*) }} }}""")
    ld = done / "extra.ld"; ld.write_text("\n".join(lines)); elf = done / "extra.elf"
    r = subprocess.run([str(ROOT / binutils / "mips-ps2-decompals-ld"), "-EL", "--no-check-sections", "--no-warn-mismatch", "-T", str(ld), "-o", str(elf), *map(str, objs)], capture_output=True, text=True)
    if r.returncode: raise SystemExit(r.stderr[:3000])
    tool("objcopy", "-O", "binary", elf, done / "extra.bin"); b = bytearray((done / "extra.bin").read_bytes())
    sym = {n: int(a, 16) for a, n in re.findall(r"^([0-9a-f]+) \w (\S+)$", tool("nm", elf), re.M)}; at = lambda a: a & 0x1FFFFFFF
    late = [n for n, a in sym.items() if at(sym["end"]) <= at(a) < BASE + ROOM and n != "end"] # the starts of the hooked functions go there
    if late: raise SystemExit(f"behind the end of our code, a section that extra.ld does not name: {late}")
    b += bytes(at(sym["end"]) - BASE - len(b) if at(sym["end"]) - BASE > len(b) else 0); b += bytes(-len(b) % 16); images = {}
    def text(p): p -= BASE; return bytes(b[p:b.index(0, p)]).decode()
    def image(m):
        if m not in images:
            f = "BOOT.BIN" if m == "BOOT.BIN" else f"overlays/{m}.ovl"; g = out / f
            images[m] = [f, bytearray((g if g.exists() else ROOT / "extracted" / f).read_bytes())]
        return images[m][1]
    moves = [struct.unpack_from("<3I", b, k) for k in range(at(sym["moves_start"]) - BASE, at(sym["moves_end"]) - BASE, 16)]
    if moves: print("tables moved:", ", ".join(f"{m} {move(image(m), moves)}" for m in MOVABLE))
    for k in range(at(sym["hooks_start"]) - BASE, at(sym["hooks_end"]) - BASE, 16):
        m, a, to, _ = struct.unpack_from("<4I", b, k); m = text(m); im = image(m); o = a - module_base(m); w = struct.unpack_from("<2I", im, o)
        if any(x >> 26 in JUMPS or (x >> 26 == 0 and x & 0x3F in (8, 9)) for x in w): raise SystemExit(f"hook {m} {a:08X}: a jump in the first two instructions")
        struct.pack_into("<I", b, k + 12, BASE + len(b)); b += struct.pack("<4I", *w, 2 << 26 | (a + 8) >> 2 & 0x3FFFFFF, 0)
        struct.pack_into("<2I", im, o, 2 << 26 | to >> 2 & 0x3FFFFFF, 0)
    for k in range(at(sym["patches_start"]) - BASE, at(sym["patches_end"]) - BASE, 16):
        m, a, n, v = struct.unpack_from("<4I", b, k); m = text(m); im = image(m); o = a - module_base(m); im[o:o + n] = v.to_bytes(n, "little")
    if len(b) > ROOM: raise SystemExit(f"our code has {len(b)} bytes, there is room for {ROOM}")
    (done / "extra.bin").write_bytes(b); boot = image("BOOT.BIN"); boot += bytes(-len(boot) % 16)
    ph, = struct.unpack_from("<I", boot, 28); old = struct.unpack_from("<8I", boot, ph + 32); assert old[0] == 0, "program header 1 is in use"
    struct.pack_into("<8I", boot, ph + 32, 1, len(boot), BASE, BASE, len(b), ROOM, 7, 16); boot += b
    for f, im in images.values(): p = done / f; p.parent.mkdir(exist_ok=True); p.write_bytes(im)
    print(f"our code: {len(b)} bytes, hooks in {', '.join(images)}")
