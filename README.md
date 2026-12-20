# DSP

**DSP** is a Nintendo DS emulator for the Sony PSP. It is a fork of
[NooDS-PSP](https://github.com/Xiro28/NooDS-PSP), which ports the
[NooDS](https://github.com/Hydr8gon/NooDS) emulator core to the PSP.
This fork is maintained at [guigarcia96/DSP](https://github.com/guigarcia96/DSP).

> **Status:** experimental, work in progress. The 2D renderer and save files
> work, but 3D rendering and audio are not implemented yet. See
> [Known limitations](#known-limitations).

## Features

- Direct boot of Nintendo DS ROMs (`.nds`).
- Software 2D rendering accelerated with the PSP Media Engine.
- ROM chooser with icons extracted from each ROM.
- Persistent `.sav` files written every few seconds and on exit via Home.
- PSP controls mapped to Nintendo DS buttons, plus a touch-screen pointer
  controlled by the analog stick.
- Separate builds for PSP Slim/2000 and newer (64 MB) and PSP Fat/1000 (32 MB).

## Known limitations

- 3D rendering is not hooked up yet; games that use the 3D engine will show
  missing or black 3D layers.
- Sound is disabled.
- The ROM chooser only shows icons, not game names, and there is no settings
  screen.
- GBA mode and Wi-Fi are not available.

## Setup on the PSP

Copy the emulator and its data files to a folder on the Memory Stick, for
example `ms0:/PSP/GAME/DSP/`, with this layout:

```text
EBOOT.PBP
bios9.bin
bios7.bin
firmware.bin
mediaengine.prx
ROMS/
  game.nds
```

| File / folder | Purpose |
| :--- | :--- |
| `EBOOT.PBP` | The built emulator (`psp/EBOOT.PBP`). |
| `bios9.bin` | ARM9 BIOS dump. |
| `bios7.bin` | ARM7 BIOS dump. |
| `firmware.bin` | Nintendo DS firmware dump. |
| `mediaengine.prx` | Media Engine plugin used by the Media Engine library. |
| `ROMS/` | Folder scanned by the ROM chooser; put `.nds` files here. |

You must supply your own legally obtained BIOS, firmware and ROM dumps.

## Building

Install the [pspdev](https://github.com/pspdev/pspdev) toolchain and make sure
`psp-g++` and `psp-config` are in your `PATH`. From the `psp/` folder:

```bash
make                  # PSP Slim/2000+ build (64 MB)
make -f MakefilePhat  # PSP Fat/1000 build (32 MB)
```

The build produces `psp/EBOOT.PBP`. Use `make clean` to remove build artifacts.

With Docker, from the repository root:

```bash
docker run --rm -v "$PWD:/src" -w /src/psp pspdev/pspdev:latest \
  bash -lc 'export PATH=$PATH:/usr/local/pspdev/bin; make'
```

## Controls

| PSP | Nintendo DS |
| :--- | :--- |
| Circle | A |
| Cross | B |
| Triangle | X |
| Square | Y |
| D-pad | D-pad |
| L / R | L / R |
| Start | Start |
| Select | Select |
| Analog stick | Move the touch-screen pointer |
| R + Circle | Touch the screen |
| Home | Exit |

In the ROM chooser, use the D-pad to move the selection, Cross to start the
selected ROM and Home to exit. L and R select the save-file size for the next
launch: 0, 0.5 KB, 8 KB, 32 KB, 64 KB, 128 KB, 256 KB, 512 KB (default),
1024 KB or 8192 KB. The save is stored as a `.sav` file next to the ROM.

## Credits and license

DSP as a whole is distributed under the **GNU General Public License v3.0 or
later**; see [LICENSE](LICENSE) for the full text. Some individual files, such
as `psp/main.cpp`, retain their GPLv2-or-later notices, which are compatible
with GPLv3.

- [NooDS](https://github.com/Hydr8gon/NooDS) by Hydr8gon (GPLv3): emulator core.
- [NooDS-PSP](https://github.com/Xiro28/NooDS-PSP) by Xiro28 / Lorenzo Grillo
  (GPLv3): PSP port and frontend from which DSP is forked.
- [DeSmuME](https://desmume.org/) team and Pascal Giard: `psp/main.cpp` derives
  from DeSmuME code (GPLv2 or later).

Original copyright and license headers in the source files are preserved.
