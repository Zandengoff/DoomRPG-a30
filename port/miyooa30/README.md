# DoomRPG on the Miyoo A30

ARMv7 port of DoomRPG-RE for the Miyoo A30 (Allwinner A33, Mali-400, 480x640
panel, glibc 2.23 / Linux 3.4, spruceOS).

The port keeps the desktop build untouched: everything is behind `MIYOO_A30`.

## Layout

| Path | Purpose |
| --- | --- |
| `toolchain-a30.cmake` | GCC 13.3 ARM hard-float toolchain (static libstdc++/libgcc, `--gc-sections`) |
| `platform.cmake` | SDL2/SDL2_mixer/zlib imported targets and A30 compile defines, included from `cmake/miyooa30-deps.cmake` |
| `include/SDL_mixer.h` | SDL2_mixer 2.0.1 header matching the library on the device |
| `patches/` | (none — A30 source changes live in the normal source tree behind `MIYOO_A30`) |
| `build.sh` | Configures, builds and strips `doomrpg` inside the toolchain image |
| `package.py`, `launcher.sh` | A30PORTS release packaging |
| `README.txt`, `README-nodata.txt` | On-device documentation packaged in release zips |
| `Dockerfile` | Toolchain image definition (build inputs described below) |

## 1. Get the toolchain image

The build runs in `a30-toolchain:latest`, a GCC 13.3 cross compiler targeting
the A30's glibc 2.23. The image definition is in `Dockerfile`; it also needs
an `ubuntu24/` input tree that is **not** part of this repository:

```
ubuntu24/a30rootfs/miyooa30   # target root filesystem (libs, SDL2 backend)
ubuntu24/sdl2-include/include # SDL2 2.26.1 headers
ubuntu24/a30sysroot           # Debian buster armhf sysroot (glibc 2.28)
```

These contain third-party binaries and device system files, so they are not
distributed here. If you already have the image, skip this step:

```sh
cd port/miyooa30
docker build --network=host -f Dockerfile -t a30-toolchain:latest .
```

## 2. Build

```sh
port/miyooa30/build.sh
```

The script configures `build/a30`, builds the `doomrpg` target, strips the
binary and writes `build/a30/doomrpg` and `build/a30/doomrpg.stripped`. Both
`build/` and `*.zip` are git-ignored.

Useful overrides: `A30_IMAGE`, `A30_BUILD_DIR`, `A30_JOBS`.
`--configure-only` stops after the CMake configure step.

## 3. Package

Data-free release zip (the normal release artifact):

```sh
python3 port/miyooa30/package.py build/a30 dist/DoomRPG-A30.zip
```

For personal use you can bundle files you own without committing them:

```sh
python3 port/miyooa30/package.py build/a30 DoomRPG-A30-personal.zip \
    --rom DoomRPG.zip --sf2 gm.sf2
```

The resulting zip uses the A30PORTS layout:

```
DoomRPG.sh
README.txt
DoomRPG/
  doomrpg
  DoomRPG.zip     # only when bundled with --rom
  gm.sf2          # only when bundled with --sf2
  data/
BUILD.txt
```

## 4. Install

Extract the zip into `/mnt/SDCARD/Roms/A30PORTS/` so it looks like:

```
A30PORTS/
  DoomRPG.sh
  DoomRPG/
    doomrpg
    DoomRPG.zip     # supplied by you
    gm.sf2          # supplied by you
    data/
```

Launch it from **Games → Ports**. `DoomRPG.zip` is generated from your own
BREW `doomrpg.bar` with `BarToZip.exe` from the PC release; `gm.sf2` comes
from the PC release. See [`docs/A30.md`](../../docs/A30.md) for technical
notes and `README-nodata.txt` for the on-device instructions.
