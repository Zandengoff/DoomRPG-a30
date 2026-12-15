#!/usr/bin/env python3
"""Package a Miyoo A30 DoomRPG build into a release zip.

The archive uses the A30PORTS layout: the launcher sits next to a
``DoomRPG`` folder containing the stripped binary, a data directory and the
installation notes.  Game data is never included unless explicitly supplied.

By default this creates a data-free package:
    DoomRPG.sh
    README.txt
    DoomRPG/doomrpg
    DoomRPG/data/
    BUILD.txt

Use --rom and/or --sf2 to bundle files you own for personal use:
    DOOMRPG.sh
    README.txt
    DoomRPG/doomrpg
    DoomRPG/DoomRPG.zip   (with --rom)
    DoomRPG/gm.sf2        (with --sf2)
    DoomRPG/data/
    BUILD.txt

Usage:
    package.py <builddir> <out.zip> [--rom PATH] [--sf2 PATH]
"""
import argparse
import hashlib
import os
import sys
import time
import zipfile

GAME_DIR = "DoomRPG"
LAUNCHER_NAME = "DoomRPG.sh"


def add_file(z, arcname, path):
    info = zipfile.ZipInfo.from_file(path, arcname)
    info.compress_type = zipfile.ZIP_DEFLATED
    with open(path, "rb") as fh:
        z.writestr(info, fh.read())


def add_dir(z, arcname):
    info = zipfile.ZipInfo(arcname.rstrip("/") + "/")
    info.external_attr = (0o40755 << 16) | 0x10
    z.writestr(info, "")


def main():
    parser = argparse.ArgumentParser(
        description="Package a Miyoo A30 DoomRPG build.")
    parser.add_argument("builddir", help="CMake build directory (build/a30)")
    parser.add_argument("out", help="output zip path")
    parser.add_argument("--rom", help="optional DoomRPG.zip to bundle")
    parser.add_argument("--sf2", help="optional gm.sf2 to bundle")
    parser.add_argument("--launcher", default=None,
                        help="launcher script (default: launcher.sh beside this script)")
    args = parser.parse_args()

    here = os.path.dirname(os.path.abspath(__file__))
    binary = os.path.join(args.builddir, "doomrpg")
    if not os.path.exists(binary):
        binary = os.path.join(args.builddir, "doomrpg.stripped")
    launcher = args.launcher or os.path.join(here, "launcher.sh")
    full = bool(args.rom or args.sf2)
    readme_name = "README.txt" if full else "README-nodata.txt"
    readme = os.path.join(here, readme_name)

    entries = [
        (LAUNCHER_NAME, launcher),
        ("README.txt", readme),
        (f"{GAME_DIR}/doomrpg", binary),
    ]
    if args.rom:
        entries.append((f"{GAME_DIR}/DoomRPG.zip", args.rom))
    if args.sf2:
        entries.append((f"{GAME_DIR}/gm.sf2", args.sf2))

    missing = [name for name, path in entries if not os.path.exists(path)]
    if missing:
        print("missing files: " + ", ".join(missing), file=sys.stderr)
        return 1

    data = open(binary, "rb").read()
    md5 = hashlib.md5(data).hexdigest()
    size = len(data)

    with zipfile.ZipFile(args.out, "w", zipfile.ZIP_DEFLATED,
                         compresslevel=9) as z:
        for name, path in entries:
            add_file(z, name, path)
        add_dir(z, f"{GAME_DIR}/data")
        z.writestr(
            "BUILD.txt",
            "DoomRPG Miyoo A30 build\n"
            f"binary md5 {md5}\n"
            f"binary size {size}\n"
            f"packed {time.strftime('%Y-%m-%d %H:%M')}\n",
        )

    print(f"packaged {args.out} ({os.path.getsize(args.out)} bytes, "
          f"binary md5 {md5})")
    if not full:
        print("data-free package: DoomRPG.zip and gm.sf2 are not included")
    return 0


if __name__ == "__main__":
    sys.exit(main())
