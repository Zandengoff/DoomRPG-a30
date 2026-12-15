# DoomRPG — Miyoo A30

A Miyoo A30 port of [DoomRPG-RE](https://github.com/Erick194/DoomRPG-RE),
the reverse-engineered native PC port of Doom RPG by Erick Vásquez García
(GEC).

This repository is the A30 fork. The upstream project, its original
documentation and its desktop releases live here:
**https://github.com/Erick194/DoomRPG-RE**

> [!IMPORTANT]
> **AI Disclosure — this is a heavily AI-assisted fork.**
>
> The A30 platform integration, the build system and toolchain plumbing, the
> device video/input/audio layers, the in-game A30 menu changes, the number-pad
> overlay, the launcher and packaging scripts, and this documentation were
> produced largely with AI coding agents under human direction, review, and
> hardware testing.
>
> AI-generated code can be incorrect, insecure, incomplete, or incompatible
> with your device or setup. Treat this port as experimental. The human
> maintainer is responsible for what is published here, but no warranty of any
> kind is provided. Review the code before relying on it.
>
> This fork is **not** endorsed by, affiliated with, or supported by Erick
> Vásquez García, GEC, EA, id Software, or the upstream DoomRPG-RE maintainers.
> If you are not comfortable with AI-generated code, use the upstream project
> instead.

## What this is

- A port of DoomRPG-RE to the **Miyoo A30** (ARMv7, Mali-400, 480×640 panel,
  glibc 2.23 / Linux 3.4, spruceOS).
- Desktop builds are left untouched; all A30 work is behind `MIYOO_A30`.
- **No game data, ROM, or copyrighted files are included.** You must supply
  your own converted `DoomRPG.zip` and a `gm.sf2` soundfont.
- Not affiliated with EA, id Software, or the upstream DoomRPG-RE project.

## A30 port features

- 320×240 game screen rotated and scaled 2× into the A30's portrait 480×640
  panel through SDL2's `mali` backend, with an optional bilinear presenter
  filter.
- The A30's pad events are translated into the game's existing key-binding
  system, so the in-game **Options → Input → Bindings** menu can remap every
  button.
- In-game mapping tailored to the A30: D-pad/stick movement, A action, B back,
  X/Y weapon switch, L1/R1 strafe, R2 pass turn, START menu, SELECT automap,
  and HOME exits to the ports menu.
- **L2 number pad**: the A30 has no number keys, so a Doom RPG-styled modal
  pad types digits for cheat codes, keypad puzzles and passwords.
- **Rumble** menu option (Off / Weak / Medium / Strong) using the A30's timed
  vibrator with duty-cycle intensity levels.
- Built-in MIDI playback through TinySoundFont + TinyMidiLoader mixed through
  SDL_mixer, replacing FluidSynth on the device.
- On-device paths and A30PORTS layout: assets stay beside the binary, saves go
  to `data/`, and logs rotate in `data/console*.log`.
- Missing-asset handling: optional audio entries are skipped, and a missing
  `DoomRPG.zip` shows an on-screen error instead of failing silently.
- First-run Ports menu artwork: writes `Imgs/DoomRPG.png` from the archive's
  logo when no custom image exists.
- A30 menu simplifications for the fixed panel: Softkeys, Floor/Ceil
  textures, Bilinear filter, and Rumble intensity.

Technical notes and verified results: [`docs/A30.md`](docs/A30.md)

## Install

### Requirements

| | |
| --- | --- |
| Game data | `DoomRPG.zip`, converted from your own BREW `doomrpg.bar` with `BarToZip.exe` from the PC release |
| Soundfont | `gm.sf2` from the PC release |
| System | Miyoo A30 running spruceOS (or another A30PORTS-compatible frontend) |

### Set up game data

The port does not include any game files. You need to provide two files
yourself:

1. **`DoomRPG.zip`** — the game assets, generated from your own copy of the
   BREW game file `doomrpg.bar`:
   - Locate `doomrpg.bar` from your Doom RPG BREW installation.
   - Run `BarToZip.exe` (from the PC release) on `doomrpg.bar` to produce
     `DoomRPG.zip`.
2. **`gm.sf2`** — the General MIDI soundfont used for music. Copy it from
   the PC release.

Keep the exact filenames `DoomRPG.zip` and `gm.sf2`; the port looks for
these names. After extracting the release archive, place both files in the
`DoomRPG/` folder on your SD card:

```
/mnt/SDCARD/Roms/A30PORTS/DoomRPG/DoomRPG.zip
/mnt/SDCARD/Roms/A30PORTS/DoomRPG/gm.sf2
```

You can also place `DoomRPG.zip` in `DoomRPG/data/` or next to
`DoomRPG.sh`. Without `DoomRPG.zip` the game shows an error screen and exits;
without `gm.sf2` it still runs, but music is disabled.

1. Download `DoomRPG-A30.zip` from this repository's
   [Releases](https://github.com/Zandengoff/DoomRPG-a30/releases).
2. Extract it into `/mnt/SDCARD/Roms/A30PORTS/`.
3. Put your `DoomRPG.zip` and `gm.sf2` in the `DoomRPG/` directory.
4. Launch **Doom RPG** from **Games → Ports**.

Expected layout:

```
A30PORTS/
  DoomRPG.sh
  DoomRPG/
    doomrpg
    DoomRPG.zip        # supplied by you
    gm.sf2             # supplied by you
    data/              # saves and console logs
```

See the bundled `README.txt` for the full on-device instructions.

## Controls

| Action | A30 control |
| --- | --- |
| Move / turn | D-pad / analog stick |
| Attack, talk, use, select | A |
| Back, close menu / number pad | B |
| Next weapon | X |
| Previous weapon | Y |
| Strafe left / right | L1 / R1 |
| Number pad | L2 |
| Pass turn | R2 |
| Open menu / back | Start |
| Automap | Select |
| Exit to ports menu | HOME (MENU) |

In menus, up/down picks an entry, left/right changes pages, A selects and B
goes back. The game's own **Options → Input → Bindings** screen can remap
every button, including the number-pad key. The number pad also documents
itself on screen: D-pad selects, A types, B/Start/L2 closes.

## Build from source

The A30 build needs a GCC 13.3 ARM cross toolchain and the A30 root
filesystem, packaged as the `a30-toolchain` Docker image.

```sh
port/miyooa30/build.sh
python3 port/miyooa30/package.py build/a30 dist/DoomRPG-A30.zip
```

Full requirements, toolchain layout and troubleshooting:
[`port/miyooa30/README.md`](port/miyooa30/README.md)

The A30 changes are guarded by `MIYOO_A30`; the normal desktop build still
uses SDL2, SDL2_mixer, zlib and FluidSynth as upstream documents.

## Known limitations

- The A30 has no keyboard or number row; cheat codes and numeric passwords
  require the L2 number-pad overlay.
- `DoomRPG.zip` and `gm.sf2` are not included. Without `DoomRPG.zip` the game
  shows an error screen and exits; without `gm.sf2` music is disabled.
- The port is tuned for the A30's 480×640 panel and Mali-400; desktop video
  options such as resolution, fullscreen, VSync and integer scaling are not
  exposed on the device.
- This is a work-in-progress port; expect rough edges and verify behaviour on
  your own device.

## Upstream and credits

- [Erick194/DoomRPG-RE](https://github.com/Erick194/DoomRPG-RE) — upstream
  reverse-engineering project by Erick Vásquez García (GEC)
- [schellingb/TinySoundFont](https://github.com/schellingb/TinySoundFont) —
  TinySoundFont (MIT) and TinyMidiLoader (zlib)
- [SDL2_mixer](https://github.com/libsdl-org/SDL_mixer) — vendored 2.0.1 header
  for the A30 ABI (zlib)
- The shared `a30-toolchain` build image and A30 porting patterns used by the
  other Miyoo A30 ports

See [`LICENSE`](LICENSE) for the upstream license.
