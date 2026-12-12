#!/usr/bin/env python3
"""
Zip the homebrew NRO together with the files it reads from the SD card.

Unzipped at the root of the SD card, the archive gives:

    switch/hp2/HarryPotter2.nro
    switch/hp2/alsoft.conf      OpenAL settings (the NSP carries them in RomFS)
    switch/hp2/fonts/           fonts for the text renderer and their licenses

No game data goes in: players copy Maps, Music, Sounds, System and Textures
from their own PC copy into switch/hp2/ next to the NRO.

Build the NRO first with ./build_switch.sh.
"""

import argparse
import os
import sys
import zipfile

REPO_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
DEFAULT_NRO = os.path.join(REPO_ROOT, "out", "switch-arm64", "HarryPotter2.nro")
ALSOFT_CONF = os.path.join(REPO_ROOT, "packaging", "nsp", "alsoft.conf")
FONTS_DIR = os.path.join(REPO_ROOT, "ThirdParty", "fonts")
SD_DIR = "switch/hp2"


def main():
    parser = argparse.ArgumentParser(description=__doc__.strip().splitlines()[0])
    parser.add_argument("--version", required=True, help="release version, used in the zip name")
    parser.add_argument("--nro", default=DEFAULT_NRO, help="path to HarryPotter2.nro")
    parser.add_argument("--out-dir", default=os.path.join(REPO_ROOT, "dist"), help="where to write the zip")
    args = parser.parse_args()

    files = [(args.nro, f"{SD_DIR}/HarryPotter2.nro"), (ALSOFT_CONF, f"{SD_DIR}/alsoft.conf")]
    for name in sorted(os.listdir(FONTS_DIR)):
        path = os.path.join(FONTS_DIR, name)
        if os.path.isfile(path) and not name.startswith("."):
            files.append((path, f"{SD_DIR}/fonts/{name}"))

    missing = [src for src, _ in files if not os.path.isfile(src)]
    if missing:
        for src in missing:
            print(f"ERROR: missing {src}", file=sys.stderr)
        return 1

    os.makedirs(args.out_dir, exist_ok=True)
    zip_path = os.path.join(args.out_dir, f"HP2-Switch-{args.version}-NRO.zip")
    with zipfile.ZipFile(zip_path, "w", compression=zipfile.ZIP_DEFLATED) as archive:
        for src, dst in files:
            archive.write(src, dst)
            print(f"  {dst}")
    print(f"Wrote {zip_path} ({os.path.getsize(zip_path) / 1e6:.1f} MB)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
