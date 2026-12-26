# /// script
# requires-python = ">=3.10"
# dependencies = ["pillow", "numpy"]
# ///
"""Larger pictures for the first screens of the game, made from its own: so they go into mod/assets/local, not into git. mod/build.sh iso packs them (assets.py).
    uv run mod/tools/textures.py take <folder>       pictures of any name, 480 x 272 enlarged: finds out which screen each is, writes <screen>.png
    uv run mod/tools/textures.py draw                draws the sheets of letters anew, larger, from build/textures/original
The originals (build/textures/original) come from PPSSPP: SaveNewTextures = True. The names are those of mod/assets/textures/list.txt."""
import pathlib, sys
import numpy as np
from PIL import Image
ROOT = pathlib.Path(__file__).resolve().parents[2]; T = ROOT / "build/textures"; NEW = ROOT / "mod/assets/local/textures"
SCREENS = "language", "title", "capcom", "dolby", "loading_jungle", "loading_pattern"

def larger(a, k=8):
    """one channel, 0-1, k times larger and smooth"""
    return np.clip(np.asarray(Image.fromarray(a.astype(np.float32), "F").resize((a.shape[1] * k, a.shape[0] * k), Image.BICUBIC)), 0, 1)

def outline(a, k=8, soft=.12):
    """a shape with soft edges: its edge runs where half of a pixel is covered, sharp there, whatever the size"""
    from PIL import ImageFilter
    big = Image.fromarray((larger(a, k) * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(k * .3)); t = np.clip((np.asarray(big) / 255 - .5 + soft) / (2 * soft), 0, 1)
    return t * t * (3 - 2 * t)

FONT = "/System/Library/Fonts/HelveticaNeue.ttc", 10 # Medium: of the fonts of macOS the closest to the letters of the menus, when each is stretched into its old box
ROWS = "0123456789AB", "CDEFGHIJKLMN", "OPQRSTUVWXYZ", "abcdefghijkl", "mnopqrstuvwx", "yz!\"#$%&'()*", "+,-./:;<=>?\\" # cells of 20 x 22

def letters(a, k=8):
    """the sheet with each letter drawn anew by a real font, at the place and size of the old one; a sign that looks different keeps its own outline"""
    from PIL import ImageDraw, ImageFont
    out = outline(a, k); own = []
    if not pathlib.Path(FONT[0]).exists(): print("no", FONT[0], "here: outlines only"); return out
    font = ImageFont.truetype(FONT[0], 40 * k, index=FONT[1])
    def ends(v): # where the ink starts and ends: a border pixel that is half covered counts half
        n = np.nonzero(v > .05)[0]; return n[0] + 1 - v[n[0]], n[-1] + v[n[-1]]
    for j, row in enumerate(ROWS):
        for i, c in enumerate(row):
            old = a[22 * j:22 * j + 22, 20 * i:20 * i + 20]
            if old.max() < .1: continue
            im = Image.new("L", (120 * k, 120 * k)); ImageDraw.Draw(im).text((30 * k, 30 * k), c, font=font, fill=255); (x0, x1), (y0, y1) = ends(old.max(0)), ends(old.max(1)); x0, x1, y0, y1 = (round(k * v) for v in (x0, x1, y0, y1))
            new = Image.new("L", (20 * k, 22 * k)); new.paste(im.crop(im.getbbox()).resize((max(x1 - x0, 1), max(y1 - y0, 1)), Image.LANCZOS), (x0, y0)); new = np.asarray(new) / 255
            if not c.isalnum() and np.abs(new.reshape(22, k, 20, k).mean((1, 3)) - old).sum() > .34 * old.sum(): own.append(c); continue
            out[22 * j * k:22 * (j + 1) * k, 20 * i * k:20 * (i + 1) * k] = new
    print("own outline:", *own); return out

def scale2x(a):
    """pixel art twice as large: corners of steps are cut, no new colors"""
    p = np.pad(a, ((1, 1), (1, 1), (0, 0)), "edge"); up, down, left, right = p[:-2, 1:-1], p[2:, 1:-1], p[1:-1, :-2], p[1:-1, 2:]; same = lambda x, y: (x == y).all(2)
    out = a.repeat(2, 0).repeat(2, 1); ok = ~same(up, down) & ~same(left, right)
    for y, x, v, h in ((0, 0, up, left), (0, 1, up, right), (1, 0, down, left), (1, 1, down, right)): out[y::2, x::2] = np.where((ok & same(v, h))[..., None], h, a)
    return out

def pixel_art(a):
    """RGBA, four times larger"""
    a = a.copy(); a[a[..., 3] == 0] = 0; h, w = a.shape[:2]
    for _ in range(3): a = scale2x(a)
    f = a.astype(float); f[..., :3] *= f[..., 3:] / 255; f = f.reshape(4 * h, 2, 4 * w, 2, 4).mean((1, 3)); f[..., :3] = f[..., :3] * 255 / np.maximum(f[..., 3:], 1); return np.clip(f, 0, 255).round().astype(np.uint8)

def draw():
    sheet = lambda n: np.asarray(Image.open(T / f"original/{n}.png").convert("RGBA")); save = lambda n, a: Image.fromarray(np.clip(a, 0, 255).round().astype(np.uint8), "RGBA").save(NEW / f"{n}.png", optimize=True)
    NEW.mkdir(parents=True, exist_ok=True)
    a = letters(sheet("letters")[..., 3] / 255); save("letters", np.dstack([np.full_like(a, 255)] * 3 + [a * 255]))
    s = sheet("highlight") / 255; al = s[..., 3]; w = np.where(al > .5, s[..., 1:3].min(2), 0) # how white: the glow has no green, no blue
    red, known = np.where(w < .15, s[..., 0], 0) * al, np.where(w < .15, al, 0) # the glow under the letters comes from around them
    for _ in range(4):
        q = np.pad(red, 1), np.pad(known, 1); near = [sum(c[1 + y:257 + y, 1 + x:257 + x] for y in (-1, 0, 1) for x in (-1, 0, 1)) for c in q]; hole = known == 0
        red = np.where(hole & (al > 0) & (near[1] > 0), near[0] / np.maximum(near[1], 1e-6), red); known = np.where(hole & (al > 0) & (near[1] > 0), 1, known)
    alpha = larger(al); glow = np.clip(larger(red) / np.maximum(alpha, 1e-3), 0, 1); white = outline(w)
    save("highlight", 255 * np.dstack([glow * (1 - white) + white, white, white, np.maximum(alpha, white)]))
    save("heading", pixel_art(sheet("heading")))
    print("letters, highlight, heading")

def take(folder):
    small = lambda p: np.asarray(p.convert("L").resize((60, 34)), float).ravel(); NEW.mkdir(parents=True, exist_ok=True)
    first = {n: small(Image.open(T / f"original/{n}.png")) for n in SCREENS}; done = {}
    for f in sorted(p for p in pathlib.Path(folder).iterdir() if p.suffix.lower() in (".png", ".jpg", ".jpeg", ".webp")):
        p = Image.open(f).convert("RGB"); s = {n: np.corrcoef(small(p), a)[0, 1] for n, a in first.items()}; n = max(s, key=s.get)
        if s[n] < .95 or n in done: print(f"{f.name}: left out, {'a second ' + n if n in done else 'none of the screens'}"); continue
        if p.size != (1920, 1088): p = p.resize((1920, 1088), Image.LANCZOS)
        if n in ("capcom", "dolby"): a = np.array(p); a[a.max(2) < 12] = 0; p = Image.fromarray(a) # JPEG leaves noise on the black
        if n == "loading_pattern": # its texture goes on with the letters of NOW LOADING
            strip = Image.fromarray(pixel_art(np.asarray(Image.open(T / "original/loading_letters.png").convert("RGBA"))), "RGBA"); q = Image.new("RGBA", (1920, 1184)); q.paste(p, (0, 0)); q.paste(strip, (0, 1088)); p = q
        done[n] = f; p.save(NEW / f"{n}.png", optimize=True); print(f"{f.name}: {n}, {s[n]:.3f}")

if __name__ == "__main__":
    if sys.argv[1:2] == ["take"]: take(sys.argv[2])
    elif sys.argv[1:2] == ["draw"]: draw()
    else: raise SystemExit(__doc__)
