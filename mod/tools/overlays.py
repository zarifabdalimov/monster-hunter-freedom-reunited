# /// script
# requires-python = ">=3.10"
# dependencies = ["numpy"]
# ///
"""Extract every MWo3 code overlay under its own name, with an index.   uv run tools/overlays.py <iso> <outdir>"""
import pathlib, struct, sys
from mhdata import Data
d, out = Data(sys.argv[1]), pathlib.Path(sys.argv[2]); out.mkdir(parents=True, exist_ok=True)
rows = []
for i in range(d.count):
    s = d.toc[i]
    if d.toc[i + 1] == s or d.decrypt(d.raw(s * 2048, 64), s)[:4] != b"MWo3": continue
    b = d.read(i); h = struct.unpack_from("<7I", b, 4); name = b[32:64].split(b"\0")[0].decode()
    (out / name).write_bytes(b)
    rows.append((i, name, len(b), *h))
(out / "index.tsv").write_text("file\tname\tsize\tid\taddr\ttext\tdata\tbss\tinit_start\tinit_end\n" + "".join("\t".join([str(r[0]), r[1], str(r[2])] + [hex(x) for x in r[3:]]) + "\n" for r in rows))
print(len(rows), "overlays")
