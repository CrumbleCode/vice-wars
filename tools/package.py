"""Make the release zip: python tools/package.py  ->  dist/ViceWars-<version>.zip

Layout (as mod managers expect): mods/TurfWar.asi, mods/TurfWar/logo.png, README.md, LICENSE, NOTICE.md.
The version is read from src/turfwar.cpp (kVersion). Run build.bat first.
"""
import pathlib
import re
import zipfile

root = pathlib.Path(__file__).resolve().parent.parent
version = re.search(r'kVersion = "([^"]+)"', (root / "src" / "turfwar.cpp").read_text(encoding="utf-8")).group(1)
files = {
    "mods/TurfWar.asi": root / "build" / "TurfWar.asi",
    "mods/TurfWar/logo.png": root / "assets" / "logo.png",
    "README.md": root / "README.md",
    "LICENSE": root / "LICENSE",
    "NOTICE.md": root / "NOTICE.md",
}
dist = root / "dist"
dist.mkdir(exist_ok=True)
out = dist / f"ViceWars-{version}.zip"
with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
    for name, path in files.items():
        z.write(path, name)
print(out)
