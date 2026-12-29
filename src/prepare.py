"""Generate Windows SDK resource inputs in the build directory."""
from pathlib import Path
import json
import runpy
import struct

src = Path(__file__).resolve().parent
if Path.cwd() == src:
    raise SystemExit("Run in build/, not in src/")
resources = runpy.run_path(str(src / 'resources.py'))
images = resources["icons"]
sizes = resources["sizes"]
directory = bytearray(struct.pack("<HHH", 0, 1, len(sizes)))
offset = 6 + 16 * len(sizes)
for i, n in enumerate(sizes, 1):
    image = images[i]
    directory += struct.pack("<BBBBHHII", n, n, 0, 0, 1, 32, len(image), offset)
    offset += len(image)
Path("pulse.ico").write_bytes(directory + b"".join(images.values()))
Path("pulse.manifest").write_bytes(resources["manifest"])
Path("app.rc").write_text('1 ICON "pulse.ico"\n1 24 "pulse.manifest"\n', encoding="ascii")
source = (src / "render.hlsl").read_text(encoding="utf-8")
Path("shader.inc").write_text(json.dumps(source), encoding="ascii")
