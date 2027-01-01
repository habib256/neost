---
title: "NeoST – Atari ST/STE/TT/Falcon core for RetroArch"
description: "RetroArch NeoST core (Atari ST, STE, Mega ST, Mega STE, TT030, Falcon030): BIOS files, content, core options and controls."
---

<!--
  Draft for libretro/docs (docs/library/neost.md), following docs/meta/core-template.md.
  Kept in the NeoST repository until the core is proposed; not published by NeoST.
  Derived from packaging/libretro/README.md, which is authoritative: sections TOS,
  Content (with "Private copies"), Core options and automatic behaviour (with "States
  and cheats") and Controls (with its "Netplay" paragraph). Resynchronise before sending.
  The relative links (../development/licenses.md, ../guides/softpatching.md) target the
  libretro/docs tree, not this repository: do not "repair" them.
-->

# Atari - ST/STE/TT/Falcon (NeoST)

See the [NeoST core README](https://github.com/habib256/neost/blob/main/packaging/libretro/README.md)
for every content type, playlist directive and control.

## Background

NeoST emulates the Atari ST, STE, Mega ST and Mega STE with a cycle-exact 68000, and
the TT030 and Falcon030 with a 68030. The libretro core is built from the same source
tree as the NeoST desktop emulator. It reads floppy images (ST, MSA, DIM, Pasti STX, IPF,
CT Raw), hard disk and CD-ROM images, and starts GEMDOS programs directly.

The NeoST core has been authored by:

- VERHILLE Arnaud

The NeoST core is licensed under:

- [GPL-3.0-or-later](https://github.com/habib256/neost/blob/main/LICENSE)

It includes Moira by Dirk W. Hoffmann (MIT) and EmuTOS (GPLv2); the full list of
bundled components is in `packaging/licenses/THIRD-PARTY.txt`.

A summary of the licenses behind RetroArch and its cores can be found [here](../development/licenses.md).

## Requirements

- A 64-bit host. The TT030 and Falcon030 profiles need more host CPU than the ST ones.
- macOS 10.15, iOS/tvOS 13, Android 5.0 (API 21), or a GCC 10+ / Clang build elsewhere
  (C++17, with Moira in C++20).

## How to start the NeoST core

- Load an Atari disk image, playlist, hard disk image or program with 'Load Content'.
  A floppy boots as if it were in drive A; other disks of the same game in the same
  folder (`Disk 1 of 3`, `_a`/`_b`) are added to Disc Control.
- Or select 'Load Core', then 'Start Core': the Atari desktop starts with no content.

The first message on screen names the machine, the TOS and the media. **L3** opens the
on-screen keyboard; holding **L3** shows the help screen with the controls in use.

## BIOS

No BIOS file is required: EmuTOS (free) is built into the core. With
**Core Options → System → TOS** on *Automatic*, NeoST runs content with an English Atari TOS from the
system directory when one suits the selected machine, otherwise with EmuTOS in English
(built in: UK, 50 Hz, for the ST and STE models; US for the TT030 and Falcon030).

[Optional firmware files](https://docs.libretro.com/library/bios/) go in the frontend's system directory:

| Filename | Description |
|:--|:--|
| `neost/*.img`, `.rom`, `.tos`, `.bin` | Atari TOS or EmuTOS images, any version - Optional |
| `tos.img` | Atari TOS image (shared with the Hatari core) - Optional |

A real Atari TOS runs more games than EmuTOS. A US TOS starts the colour ST models at
60 Hz, a European one at 50 Hz; most ST games were written for 50 Hz.

## Extensions

Content that can be loaded by the NeoST core have the following file extensions:

- Floppy disks: `.st`, `.msa`, `.dim`, `.stt`, `.stx`, `.ipf`, `.ctr`, `.scp`
- Playlists: `.m3u`, `.m3u8`
- Programs: `.prg`, `.tos`, `.ttp`, `.app`, `.gtp`
- Hard disks: `.hd`, `.vhd`, `.raw`, `.acsi`, `.ahd`, `.scsi`, `.shd`, `.ide`, `.gem` and `.gemdos` (host folder, or the ZIP of a hard disk for `.gemdos`)
- CD-ROM: `.iso`, `.cue`
- Cartridges: `.stc`, `.cart`
- Archives: `.zip`, `.zst`, `.7z`, `.gz`

The core opens archives itself, so every disk of a multi-disk game in a ZIP stays
available.

RetroArch database(s) that are associated with the NeoST core:

- [Atari - ST](https://github.com/libretro/libretro-database/blob/master/rdb/Atari%20-%20ST.rdb)

## Features

Frontend-level settings or features that the NeoST core respects:

| Feature           | Supported |
|-------------------|:---------:|
| Restart           | ✔         |
| Saves             | ✔ (TT030/Falcon030 NVRAM; disk writes go to private copies) |
| States            | ✔         |
| Rewind            | ✔         |
| Netplay           | ✔         |
| Core Options      | ✔         |
| RetroAchievements | -         |
| RetroArch Cheats  | ✔         |
| Native Cheats     | ✕         |
| Controls          | ✔         |
| Remapping         | ✔         |
| Multi-Mouse       | ✕         |
| Rumble            | ✕         |
| Sensors           | ✕         |
| Camera            | ✕         |
| Location          | ✕         |
| Subsystem         | ✕         |
| [Softpatching](../guides/softpatching.md) | ✕ |
| Disk Control      | ✔         |
| Username          | ✕         |
| Language          | ✔ (English, French) |
| Crop Overscan     | ✕ (the core frames the picture itself, see Video → Framing) |
| LEDs              | ✔ (floppy drives) |

Save states are deterministic: run-ahead (same or second instance), rewind and netplay
replay the same frames. The core publishes the ST RAM through the memory map.

Netplay limits: RetroArch does not send core options, so both players need the same
options. A state carries the floppy contents and the sectors written to hard disk
images, not the files of a GEMDOS drive (a program started as C:). Both players need
the same hard disk images and the same C: folder. The core warns when the two private
copies of C: were made from different contents; files the game wrote since the copy are
not compared.

## Directories

The NeoST core's library name is 'NeoST'.

The NeoST core never writes to the content's own folder. It saves/loads to/from these directories.

**Frontend's Save directory**

| File | Description |
|:--|:--|
| `neost/disks/<id>/` | Private copy of each floppy; the Atari writes there |
| `neost/harddisks/` | Private copies of hard disk images |
| `neost/programs/<id>/` | Private copy of the folder of a program started as C: |
| `neost/archives/<id>/` | Unpacked archives |
| `neost/savefloppies/` | Optional personal save floppies |
| `*.srm` | TT030 and Falcon030 NVRAM |

**Frontend's State directory**

| File | Description |
|:--|:--|
| `*.state` | Save states |

**Frontend's System directory**

| File | Description |
|:--|:--|
| `neost/` | TOS images, `cartridges/`, `harddisks/` (installed disks and GEMDOS folders), `drivesound/`, `input_profiles.txt` |
| `tos.img` | Optional TOS image |

## Geometry and timing

- The NeoST core's core provided FPS follows the machine and TOS: 50.05 for a PAL ST (RetroArch 1.22 log), about 60 for NTSC; the TT and Falcon report their own rate
- The NeoST core's core provided sample rate is 48000 Hz (Sound → Audio sample rate)
- The NeoST core's base width is 320
- The NeoST core's base height is 200
- The NeoST core's max width is 832 (1280 on the TT030, 2048 on the Falcon030)
- The NeoST core's max height is 570 (960 on the TT030, 1024 on the Falcon030)
- The NeoST core's core provided aspect ratio is that of the selected monitor (Video → Aspect ratio)

The core changes the geometry within these limits to follow the picture the program
draws (Video → Framing: *Adaptive*), including overscan demos.

## Core options

The full list, with descriptions, is shown in the core options menu, which is translated
into French. Options marked *(restart)* or *(reload)* apply at the next restart or content
load. The main ones:

- **System → Machine** (**Automatic**|520/1040 ST|Mega ST|STE|Mega STE|TT030|Falcon030)
- **System → TOS** (**Automatic**|installed images|built-in EmuTOS)
- **System → Memory** (**Automatic**|256 KB to 14 MB)
- **System → Video standard** (**Automatic**|…)
- **Video → Framing** (**Adaptive**|…)
- **Input → Joystick ports** (**Automatic**|…)
- **Media → Fast floppy loading** (**Enabled**|Disabled)
- **Media → Program folder writes** (**Private copy**|Original folder)

## Controls

| RetroPad | Atari |
|---|---|
| D-pad, left stick | Joystick (port 1) |
| B | Fire |
| A | Joystick up, to jump |
| Y, Start | Space |
| X | Return |
| Select | Esc |
| L, R | F1, F2 |
| Right stick | Mouse |
| L2, R2 | Mouse buttons |
| R3 | Next disk of the playlist |
| L3 | On-screen keyboard (hold: help) |

Every button can be reassigned in **Player 1 buttons** and **Player 2 buttons**. The host
keyboard and mouse work as the Atari's when the frontend passes them through.

## User 1 - 4 device types

- **Joystick** - Joypad
- Atari mouse - Mouse
- STE enhanced joypad - Joypad
- STE paddles - Analog
- Parallel-port joysticks (players 3 and 4) - Joypad

## External Links

- [NeoST on GitHub](https://github.com/habib256/neost)
- [NeoST core README](https://github.com/habib256/neost/blob/main/packaging/libretro/README.md)
