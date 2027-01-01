<div align="center">

# NeoST 0.8.0 — Atari ST, STE, TT030 and Falcon030 Emulator

[![Try NeoST in your browser](https://img.shields.io/badge/Try%20NeoST%20in%20your%20browser-Play%20now-blue?style=for-the-badge)](https://habib256.github.io/neost/)
[![Download NeoST](https://img.shields.io/badge/Download-NeoST-2ea44f?style=for-the-badge)](https://github.com/habib256/neost/releases/latest)

### Built to be opened up — and honest about what is measured and what is guessed.

The 520/1040 ST, Mega ST, 520/1040 STE, Mega STE, TT030 and Falcon030, plus a Falcon with
a generic 68040. EmuTOS boots out of the box, on your desktop or in your browser.

![NeoST showing the 153-colour picture of Closure, a demo by Sync, with the disk library open](docs/img/neost-gui.png)

*A real Atari ST screen: 512 colours from a machine that officially shows 16, by rewriting
the palette mid-scanline.*

macOS · Windows · Linux · Raspberry Pi · Android · WebAssembly · libretro · GPL-3.0

</div>

**[Why NeoST](#why-neost) · [Try it](#try-it) · [What's inside](#whats-inside) ·
[Bundled disks](#bundled-disks) · [Controls](#using-it) · [Build it](#build-it) ·
[Documentation](#documentation)**

> Latest release **0.8.0** (30 December 2026): [What's new](docs/release-notes/0.8.0.md) ·
> [Downloads and checksums](https://github.com/habib256/neost/releases/latest) ·
> [`CHANGELOG.md`](CHANGELOG.md)

## Why NeoST

- **Real hardware is the reference, and the code says what it knows.** Every hardware
  claim in the source carries a grade, from **A** (measured on a real machine) to **F**
  (assumed), and a reference you can reopen. Datasheets, Atari schematics and ROM
  disassembly come before any emulator; Hatari and MAME are read and run as witnesses,
  not as truth. [How that works](#real-hardware-is-the-reference).
- **Open by design.** Every chip is a separate model on a `Bus` that *is* the memory map.
  Breakpoints, watchpoints, cycle-accurate stepping, live chip state and a memory heatmap
  show what the machine does. [Looking inside](#looking-inside).
- **Timing taken seriously.** The 68000 is [Moira](https://github.com/dirkwhoffmann/Moira),
  cycle-exact, with the IPL sampled per cycle and bus contention; borders, Spectrum 512
  and sync-scrolling depend on it.
- **Deterministic, with save states that really restore.** A headless run replays a boot
  identically; a save state holds the whole machine to the byte, and the restored run is
  bit-for-bit identical. Optional one-second rewind.
- **No Atari ROM needed, none shipped.** Every package boots EmuTOS; the desktop packages
  add a formatted floppy and four demoscene productions to watch at the first launch.

## Try it

### In your browser — nothing to install

**[habib256.github.io/neost](https://habib256.github.io/neost/)** runs the same core,
compiled to WebAssembly. Pick a model, mount a floppy, run one of the bundled demos in the
machine it was made for — Falcon030 demos included — or drag your own `.st` or TOS image
onto the screen. Save the whole machine to a file and drop it back later. On a phone or
tablet, pick a touchpad mouse, a joystick (pad, FIRE, a second button, SPACE) or an Atari ST
keyboard: the controls sit around the picture, never on it, in portrait and landscape. The
page starts after about 1.5 MB of compressed downloads; demos, other ROMs, the General MIDI
bank and the drive sounds download when first needed, with their progress shown under the
screen. The page follows the current sources, so it may differ from the tagged release.
More: [the web page in detail](#the-web-page-in-detail).

### On your computer

Packages of the [latest release](https://github.com/habib256/neost/releases/latest)
(**8 packages**, with SHA-256 sums):

| Package | For |
|---------|-----|
| `NeoST-<ver>-macOS-universal2.dmg` | macOS **Universal 2** (Apple Silicon + Intel) |
| `NeoST-<ver>-windows-x86_64.zip` | **Windows 10/11 x64** — unzip and run, linked statically |
| `NeoST-<ver>-x86_64.AppImage` | Linux Intel/AMD — glibc ≥ 2.27, so old distros too |
| `NeoST-<ver>-aarch64.AppImage` | Linux ARM64, generic |
| `NeoST-<ver>-raspberry-aarch64.AppImage` | **Raspberry Pi 3 → Pi 5.** When in doubt, this one |
| `NeoST-<ver>-pi400-aarch64.AppImage` | **Pi 4 / Pi 400 only** — `-mcpu=cortex-a72`, ~10-20 % faster, won't start on older cores |
| `NeoST-<ver>-android-arm64-debug.apk` | **Android 5.0+ arm64** — debug-signed, installs as is. Boots, plays sound and has a touch menu, but has **never been run on a real device** (QEMU only) |
| `NeoST-<ver>-web-wasm.zip` | WebAssembly, to serve from any web server |

- **macOS:** open the `.dmg` and drag **NeoST** into *Applications*.
- **Windows:** unzip anywhere and run NeoST.
- **Linux:** make the AppImage executable, then run it. If FUSE is unavailable, add
  `--appimage-extract-and-run`.

  ```sh
  chmod +x NeoST-*-x86_64.AppImage
  ./NeoST-*-x86_64.AppImage
  ```

<details>
<summary><b>First launch on macOS and Windows</b> — the packages are not notarised</summary>

On **macOS**, the app carries an ad-hoc signature, with no paid Apple Developer ID behind
it, so macOS asks. Right-click (or Control-click) NeoST.app → **Open** → **Open**, once.
If it still refuses, clear the quarantine flag yourself:

```sh
xattr -dr com.apple.quarantine /Applications/NeoST.app
```

On **Windows**, SmartScreen warns on first launch (*More info* → *Run anyway*).

</details>

### First steps

1. **Launch NeoST.** It starts EmuTOS, or the last ROM you used.
2. **Pick a model** in the toolbar: 520 ST, 1040 ST, Mega ST, 520 STE, 1040 STE, Mega STE,
   TT030, Falcon 030, Falcon030 + DFB1 or Falcon 040. One click sets the machine, RAM,
   fast RAM, CPU, the monitor it shipped with and a matching ROM, then restarts.
   The menu next to it selects the language of TOS or EmuTOS and its keyboard.
3. **Insert a floppy.** Drop a `.st`, `.msa`, `.dim`, `.stt`, `.stx`, `.ipf` or `.scp` on the window, or
   open **Disk Library** for the [bundled disks](#bundled-disks) and your own
   library.

The **speed selector** in the desktop toolbar and on the web page sets the pace of
the whole machine, from **25%** to **400%**. The CPU, video, audio and peripherals
keep their timing relative to each other. NeoST starts at **100%**. The desktop
also accepts `--speed PERCENT`.

Steem **.STT** images support sector writes and track formatting. NeoST saves changes
in the `.stt` file and preserves the raw data of untouched tracks. If a sector on a raw
track cannot be located unambiguously, its write is refused. In the browser, **Download A:**
exports the updated `.stt`. Keep the image when moving a save state that refers to it.

### ROMs

NeoST boots **[EmuTOS](https://emutos.sourceforge.io/)** (GPL) out of the box, and the
packages and the web page carry nothing else: **no Atari TOS and no commercial game ships
with NeoST**. Bring your own TOS dump if you own one — TOS 1.02 to 2.06 on the ST family,
3.06 on the TT030, 4.02 and 4.04 on the Falcon030 — and NeoST picks the machine profile
that fits the ROM. To install it, drop the image on the NeoST window: it is recognised by
its checksum, kept in the `roms/` folder of your configuration folder (`~/.config/neost/roms`,
`%APPDATA%\neost\roms`), and NeoST offers the models that accept it. A model chosen in the
toolbar uses its original TOS if it is in `roms/`, otherwise the EmuTOS of the right size.

The keyboard has its own processor and ROM. NeoST imitates it by default; with a dump of
that 4 KB ROM in `roms/ikbd.rom`, *Machine → Emulation levels*
runs the real program, and those a few demos send to the keyboard.

The EmuTOS build depends on the machine: 192K for the ST and Mega ST, 256K for the STE
and Mega STE, 512K for the TT030 and the Falcon. All are bundled.

On a colour ST, the TOS header gives the default scan rate: US images normally start at
**60 Hz NTSC**, European ones at **50 Hz PAL**. The status bar shows the current rate —
check it if a European demo looks torn.

## What's inside

| Family | CPU | ROMs that boot | What is modelled |
|---|---|---|---|
| **ST, Mega ST** | 68000, cycle-exact | EmuTOS 192K, TOS 1.02, 1.04 | Shifter, GLUE/MMU, MFP 68901, YM2149, WD1772 + DMA, ACIAs and IKBD, ACSI; Mega: blitter, RTC |
| **STE, Mega STE** | 68000, cycle-exact; 8/16 MHz and cache on the Mega STE | EmuTOS 256K, TOS 1.06, 1.62, 2.06 | the above plus STE palette and scrolling, DMA sound, Microwire/LMC1992, joypads; Mega STE: SCU, SCC, optional MC68881 |
| **TT030** | 68030 with PMMU and caches, 68882 | EmuTOS 512K, TOS 3.06 | six TT video modes including 1280 × 960 monochrome, two MFPs, SCC, SCSI hard disks and CD-ROM, TT-RAM |
| **Falcon030** | 68030, optional 68882; DSP56001 | EmuTOS 512K, TOS 4.02, 4.04 | VIDEL (1 to 8 planes and 16-bit true colour, on VGA, RGB, TV or mono), Crossbar sound matrix with DSP and codec, IDE hard disks and ATAPI CD-ROM, SCSI, NVRAM |
| **Falcon + 68040** | generic 68040 or 68LC040, 16 or 32 MHz, fast RAM | EmuTOS 512K | a Falcon030 with a bare 68040 in place of the 68030 |

- **ST family.** Optional hardware is present or absent per model, as on the real boards.
  The three Atari Field Service diagnostic cartridges pass their internal tests — the
  Mega STE one 12 out of 12 — and that run is replayed on every full test pass. Demanding
  titles run: Enchanted Land, Super Hang-On, Lethal Xcess, The Cuddly Demos, No Cooper,
  Closure.
- **TT030.** Unmodified UK and German TOS 3.06 boot to GEM. ST-RAM of 2, 4 or 10 MB,
  TT-RAM from Atari's 4 and 16 MB boards up to third-party sizes.
  [TT030 guide](docs/TT_BRINGUP.md)
- **Falcon030.** Unmodified TOS 4.02 and 4.04 boot to the desktop with 1, 4 or 14 MB.
  TOS loads its DSP kernel at startup; programs driving the DSP, the sound matrix, IDE,
  SCSI and CD-ROM are part of the test suite. The boot resolution (*Configuration →
  Screen*) offers the real modes of the chosen monitor, PAL and overscan on RGB/TV,
  written to NVRAM as *Set Video* does. [Falcon030 guide](docs/FALCON_BRINGUP.md)
- **Falcon + 68040** is a *generic* processor swap. It models neither the Afterburner040
  nor the CT60: no card registers, no card ROM, no card timing, and this 68040 is not
  cycle-exact. The "Falcon 040" model is this 68040 at 32 MHz with 64 MB of fast RAM,
  EmuTOS only; in a web link, `?profile=falcon040`.
  [What it is and is not](docs/FALCON_BRINGUP.md#falcon-à-68040-générique)
- **[NeoST Workstation](docs/WORKSTATION.md)** boots a personal FreeMiNT disk with
  XaAES, TeraDesk and 32-bit fVDI. The model selector offers Ocean at 1440 × 900
  and Graphite at 1920 × 1080: the first time, NeoST installs it from the starter disk
  of the package into your user data folder (next to `neost.cfg`, kept across updates),
  then starts it with NatFeats, the text clipboard, Ethernet through the built-in NAT,
  the Workstation's own `Shared` folder on P: (read/write) and MIDI. **Open existing...**
  picks a Workstation installed elsewhere. The packaged disk is the full profile, with the
  TOSWIN2 terminal, bash and the FreeMiNT tools, as the web page's FreeMiNT disk;
  `python3 tools/workstation.py install` builds the same disk from the source tree
  (Python 3.10+, mtools). The Web version runs Ocean at 800 × 600 on a temporary disk, with
  the same fast start to the desktop, boot steps under the screen and **Shut down
  Workstation** button.
- **Real operating systems are the judges** on the TT and the Falcon: FreeMiNT 1.19 with
  memory protection, XaAES and TeraDesk on both; the HDDRIVER 13.02 demo scanning SCSI
  and IDE; NetBSD 11.1 up to its installer and a shell on the TT. From the source tree,
  Linux/m68k boots to a BusyBox shell on the Falcon030, the Falcon with 68040 and the
  TT030, with SSH into the guest — kernel, initramfs and sources are in
  [`linux/`](linux/README.md) (`python3 tools/run_linux.py falcon030`, or `falcon040`,
  `tt`). [Recipes](docs/TEST_SOFTWARE.md)

| Area | What you get |
|---|---|
| **Sound** | YM2149 with noise and envelopes, STE DMA sound, Microwire filters, the Falcon's DSP and sound matrix — and the clatter of the floppy drive |
| **Floppies** | `.st`, `.msa`, `.dim`, and `.stx` (Pasti), `.ipf` (SPS/CAPS), `.ctr` and `.scp` (SuperCard Pro flux) for copy-protected originals, with NeoST's own IPF decoder; `.zip`, `.7z` and `.st.gz` archives; a disk library searchable by game, compilation or team |
| **Hard disks** | a host folder as **C:** through GEMDOS; ACSI, SCSI and IDE disk images; `.iso`/`.cue` CD-ROMs on the TT and the Falcon |
| **MIDI** | USB keyboards and synths on the ST's MIDI ports on macOS, Linux and Windows: several inputs merged, per-channel routing, a built-in General MIDI synth, and a Roland MT-32 / CM-32L if you bring its ROMs. Cubase Lite has been checked note for note, and the Steinberg dongle is emulated |
| **Hardware people really plugged in** | UltraSatan SD on ACSI; NetUSBee / EtherNEC with a NE2000 and a built-in NAT — the CAB browser loads [theoldnet.com](https://theoldnet.com) — plus USB keyboards, mice and disk images through the original USB4TOS drivers; a Hayes modem; a MIDI ring between machines; copy-protection dongles. All off by default. [`docs/EXTENSIONS.md`](docs/EXTENSIONS.md) · [`docs/NETUSBEE.md`](docs/NETUSBEE.md) |
| **Printing** | Epson 9-pin printers on the parallel port (FX-80 and six more models): each printed sheet becomes a PNG |
| **Arcade cabinet** | `--kiosk`: exclusive full screen, frozen configuration, a gamepad-driven menu to swap games and remap pads. Point it at a Raspberry Pi and you have a machine for the living room. [`docs/KIOSK.md`](docs/KIOSK.md) |
| **libretro** | a libretro core built from the same tree ([`docs/LIBRETRO.md`](docs/LIBRETRO.md)) |

The detail, chip by chip: [`docs/IMPLEMENTED.md`](docs/IMPLEMENTED.md).

## Looking inside

**You can see everything.** Breakpoints, memory watchpoints, cycle-accurate
single-stepping, symbols (`.sym` or straight out of a TOS executable), annotated
disassembly, live registers and chip state, and a **memory heatmap** of what the CPU
reads, writes and runs and what the blitter and DMA touch.

**Paint editor.** Open *Tools › Paint editor* or drop a PNG, JPEG, BMP, Degas, NEOchrome
or Spectrum 512 picture on NeoST. Crop, zoom and adjust dithering in the preview.
*Apply to RAM* pauses the ST or STE and writes the pixels and palette as one undoable edit.
Use the pencil, shapes, patterned fills, text and rectangular selection to edit in memory.
In Spectrum mode, sample with the right button and paint with the closest available colour.
Save a picture or create a bootable disk in the pictures folder. *Boot picture* asks before
replacing drive A and restarting the emulated machine.

**Deterministic and scriptable.** `neost-headless` replays a boot identically, with
traces and screenshots. Its `--server` mode lets an external program — a test harness, a
fuzzer — drive the machine over stdin/stdout, with memory probes, breakpoints on addresses
or symbols, stepping, registers, disassembly and a memory heat map; `tools/neost_mcp.py`
exposes that debugger to coding agents as an MCP server over stdio
([`docs/SERVER.md`](docs/SERVER.md)). A tiered regression suite judges every reference at
its rung on the [reference ladder](docs/REFERENCE_LADDER.md): real-hardware captures first,
then primary documents, ROM disassembly, RTL models, Hatari, and plain snapshots last:

```sh
./build/neost-headless roms/etos256us.img --frames 120 --screenshot s.ppm
python3 tools/run_all.py --tier fast       # seconds; --tier full for every reference
```

## Bundled disks

The desktop packages (macOS, Windows, Linux, Raspberry Pi) carry these in `disks/`, next
to EmuTOS; the Android package carries EmuTOS and the empty floppy only:

| Disk | By | Try it for |
|---|---|---|
| *The Cuddly Demos* | The Carebears | a demo collection behind a robot menu |
| *No Cooper* | 1984 | medium-resolution overscan |
| *Closure* | Sync | palette rewritten mid-line, up to 153 colours on screen |
| `diskA.st` | — | a formatted, empty floppy |
| `cubase_lite.st` | Steinberg | Cubase Lite, freeware since 1999, on the MIDI ports |
| `sting_ethernec.st` | STinG + EtherNEC driver | the TCP/IP stack for the built-in network |

The web page adds more ST demos and four Falcon030 demos from the scene — Sonolumineszenz
(Avena), Lockup (Mystic Bytes), Electric Night (Dune) and Enraged (Avena & Digital Chaos) — each started in
its own configuration; a demo's archive is downloaded only when you launch it.
[Licences and sources](packaging/licenses/THIRD-PARTY.txt)

## Using it

Everything — model, memory, ROM, floppies, hard disks, sound, MIDI, CRT look — lives in
one **Configuration** window, and the status bar always tells you which machine you are
running. Menus: **File** (media, states), **Machine**, **Devices**, **Display**,
**Tools** (debugger, inspectors), **Window** (layouts, colours, size), **Help**.

**Looking for something?** <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>K</kbd> opens the command
palette: type *mega ste*, *midi* or *full screen* and press <kbd>Enter</kbd>.

**ROMs** (Machine menu) lists your ROM images, says which machine each one runs, and spots
damaged dumps. **Emulation levels** says what runs as a real chip and what NeoST imitates,
and switches the keyboard and the floppy drive from one to the other.

**Saved states** (File menu) keeps ten frozen machines, with a picture and a date for each.
One saved on another model brings that model back. Screenshots and videos go to
`screenshots/` and `recordings/`, next to `neost.cfg`.

**Video wake state** (ST and Mega ST). An STF's video chips power up in one of four phase
relations, and some demos depend on it. **Configuration → Machine → Video
wake state** picks WS1 to WS4 (WS3 by default) for the next cold start; the status bar shows
it. A state saved under another wake state uses that one for the session, without changing
your setting. `neost-headless --wakestate N` does the same from the command line.

**Mouse.** Click the screen to give the mouse to the Atari; middle click, or
<kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>G</kbd>, takes it back. For desktop work,
**Configuration → Mouse, joysticks → Desktop mouse (GEM, no capture)** lets you point and
click straight inside the ST image.

**No gamepad?** <kbd>F11</kbd> turns the arrows and right <kbd>Alt</kbd> into a joystick.
NeoST says so when a game asks for one.

**Keyboard.** It goes straight to the IKBD; **F1–F10 belong to the Atari** when its
screen has the focus.

| Key | Action |
|-----|--------|
| <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>K</kbd> | Find a command, a setting, a window or a model |
| <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>O</kbd> | Open a file and start it |
| <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>D</kbd> | Next disk of the game in drive A |
| <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>S</kbd> | Screenshot |
| <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>V</kbd> | Record a video (AVI, screen and sound); again to stop |
| <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>G</kbd>, middle mouse button | Capture / release the mouse |
| <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>P</kbd> | Pause / resume |
| <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>N</kbd> | Step one instruction while paused |
| <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>F5</kbd> / <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>F7</kbd> | Save / load state |
| <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>R</kbd> | Rewind one second, when enabled (floppy files included); *Machine → Rewind* shows every moment kept. Web: *Rewind* and *Back*; Android: *REWIND* |
| <kbd>Alt</kbd>+<kbd>Enter</kbd> | Full screen and mouse capture; in the kiosk menu, back to the Atari |
| <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>F</kbd> | Toggle kiosk (cabinet) mode |
| <kbd>F11</kbd> | Keyboard joystick (arrows + right Alt/Option = fire) |
| <kbd>F12</kbd> | Kiosk: keyboard and mouse overlay |
| *Devices → Keyboard* | On-screen ST keyboard, sticky Shift/Control/Alternate |
| *Devices → MIDI* | Real MIDI devices, built-in GM synth, MT-32/CM-32L (Munt, ROMs in `roms/mt32/`), or a virtual port (macOS/Linux; on Windows install loopMIDI) |

**Disk Library.** Open it from the toolbar or the File menu. Search by file name,
game title, compilation or team, and filter by medium, favorites or recent mounts.
In the full list, select **+ 2 disks** (or the matching disk count) to expand a
numbered set. The first disk stays on top. Search, favorites and recent mounts
show each disk separately.
Choose **Boot** to insert a floppy in A and restart, or right-click it to insert
in A or B during a session. The library shows compatibility advice for known
editions. It also lists cartridge images in `carts/`, hard disk images and GEMDOS
folders or ZIPs in `hd/`, and `.iso` or `.cue` images in `hd/` and `disks/`.
On a Falcon or TT, select **Insert** to use an existing CD-ROM drive or attach one
to a free target. Right-click a CD to choose the target.

If a game fails to boot, select the floppy and choose **This game won't start**.
Choose a PAL or NTSC setup from your installed ROMs. Each trial restarts the
machine in color and changes the active settings. Save your progress first.
Once the game works, reopen the assistant and choose **Remember current setup**.
The next boot of this disk uses that ROM, model and memory size. **Forget setup**
removes the association.

In **Mounted media**, the padlock beside each floppy's eject button toggles the
write protection seen by the Atari. A floppy mounted read-only stays locked.
The setting lasts until you eject or replace the floppy, and survives **Boot A:**.

**Floppies.** Writes go back to the image — to a `.wd1772` side
file for `.stx`, `.ipf` and `.scp`, which are never modified. A `.zip`, `.7z` or `.st.gz` works
too: its images are unpacked once into `archives/` next to `neost.cfg`, the first in A,
a second in B. Disks named as a set, *(Disk 1 of 2)* or *_a* and *_b*, follow each other
with <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>D</kbd> or the status bar. IPF uses NeoST's own decoder, no libcapsimage.

**KryoFlux STREAM.** On desktop, open the first track (for example, `track00.0.raw`).
Keep all tracks together in the same folder or ZIP, with a common filename prefix.
NeoST reads up to five complete revolutions per track and saves writes to
`track00.0.raw.wd1772`. Other `.raw` hard disk images such as `disk.raw` retain their usual handling.

**Code wheels.** Open **Cheats → Code wheel** to try the example or load a local
UTF-8 TSV file. Enter an outer label, an inner label, and an answer on each row.
Keep the file at or below 256 KiB. Every field must contain text and must be
free of control characters. Each combination can appear once. The rings follow the order in which the labels
first appear. Each selector supports up to 64 positions.

```tsv
outer	inner	answer
North	Copper	14
North	Tin	26
East	Copper	51
East	Tin	63
```

If a wheel gives several answers for the same alignment, use the four columns
`outer`, `inner`, `window`, and `answer` to add a **Window** selector.

For `dial.tsv`, place optional `dial.outer.png`, `dial.inner.png`, and
`dial.background.png` images beside the file. The background stays fixed. Use
square PNGs with transparent corners, up to 1024 × 1024 pixels. Put
each ring's first position at twelve o'clock and space its other positions evenly
clockwise. Use the arrows or selectors to align the rings and copy the answer.

**Local library.** In **Cheats → Code wheel → Library**, NeoST lists local TSV files
and reference cards from the `wheels/` folder next to `neost.cfg`. For scans that
share the same canvas, use `dial.scan.tsv`, `dial.scan.outer.png` and
`dial.scan.inner.png`. Both discs rotate at full size. An optional
`dial.scan.background.png` stays fixed. If the answers are printed on the disc,
use just the `outer` and `inner` columns to list each selector's positions.
For a card or booklet, use `guide.card.png`, `guide.card.2.png`, and so on
(up to 256 pages, 2048 pixels per side). Hover over a scan or card to magnify it.

**Hard disks.** Drop a *folder* on the window and it becomes **C:** through GEMDOS
redirection. A ZIP with a `.prg` or `.tos` and no floppy image is unpacked and
mounted the same way, with its companion files. Open the program from the Atari desktop.
NeoST also accepts ACSI disk images on the ST family, SCSI on the TT, and IDE or
SCSI on the Falcon, with `.iso`/`.cue` CD-ROMs on the TT and Falcon.
To boot a floppy-only demo such as *Closure* or *No Cooper* with a hard disk
mounted, press **Alt** on the EmuTOS startup screen after **Machine → Hard Reset**.

**Network.** `--ethernec --nat`, or the Network page, gives the ST a NE2000 behind
NeoST's own user-mode NAT (`extern/nat`; no libslirp to install). The guest is
10.0.2.15/24, gateway 10.0.2.2, DNS 10.0.2.3, and needs an ST TCP/IP stack such as
STinG — the packages carry a STinG boot floppy. `--nat-forwards 'tcp:0.0.0.0:6502:23'`
publishes guest port 23 on host port 6502; `--net-allow-domains example.org,10.1.2.3`
restricts what the NAT and the modem may reach. [Network extensions](docs/EXTENSIONS.md)

**CRT look.** On by default on a desktop computer, off on a Raspberry Pi; your choice in
*Display → CRT effects* is remembered, and `--crt-preset off` turns it off for one run.
Barrel geometry, scanlines, shadow mask, phosphor persistence; presets `light`, `arcade`,
`phosphor`, every slider live.

**Terminal output** stays short: version, a one-line machine summary, one line per mount,
real warnings. `neost --verbose` (or `NEOST_VERBOSE=1`) gives the full log.

### The web page in detail

**Hard disks (C:, D:).** The **Hard disk (GEMDOS)** box turns folders of your computer
into ST drives: **Folder as C:…** and **Folder as D:…** copy a folder into the page,
**Empty D:** gives a blank work drive, **Start at boot** names a program the desktop
launches (`C:\DEVPAC\DEVPAC.PRG`). Nothing is uploaded. With **Keep C:/D: in this
browser** ticked (the default), the drives and the boot program are saved in the browser's
storage (IndexedDB) and come back at the next visit; untick it on a shared computer, which
also erases them. **⤓ Download C:/D: (.zip)** saves them as a file of your own, with
everything the ST wrote, and **Load .zip…** brings that archive back. Floppies work the same
way: with **Keep my floppies in this browser** ticked (the default), the images you load or
drop, and what the ST writes to them, come back in A: and B: at the next visit; **Forget this
floppy** ejects and erases one, and unticking the box erases them all. **Keyboard
processor** runs the real HD6301 keyboard chip from the 4 KB ROM you supply (Atari's, not
included): pick it with **Keyboard ROM…** or drop it on the screen; a wrong file is refused
and the simulated keyboard stays. On the TT030 and Falcon030, the page also mounts a hard disk
image and a CD image.

Drop a ZIP on the screen to insert its first floppy image in A:, or hold **Shift** to
boot from it. A ZIP with an executable **.PRG** or **.TOS** and no floppy image boots
from GEMDOS, keeping the program and its data together. **Load .zip…** in the GEMDOS
box also starts program archives. When several programs are present, NeoST prefers one
with the same name as the ZIP, then a program closest to the root.

<details>
<summary><b>A course link, without writing code</b></summary>

Serve the [WebAssembly ZIP](https://habib256.github.io/neost/NeoST-web-wasm.zip) from your
web server, put your course archive next to `index.html`, and give students a link:

```
index.html?machine=st&mem=1m&mono=1&hd=course.zip&boot=C:\DEVPAC\DEVPAC.PRG
```

`hd=` loads a `.zip` (from the same site, or from one that allows it through CORS). An
archive made of `C/`, `D/`… folders fills those drives; any other archive becomes C:; a
single top folder around them (`Course/C/…`) is dropped. `boot=` sets the program explicitly.
Omit it to use ZIP program detection, or pass it empty to open the desktop. `mono=1`
selects the monochrome monitor. The browser keeps the students' drives between visits;
when the course archive fills a drive the browser kept, the page asks whether to keep
the student's copy or take the archive's. **⤓ Download C:/D:** still makes a copy to
hand in or move to another computer.

</details>

<details>
<summary><b>A link that boots a floppy</b></summary>

Every title of the demo list has a short address: `https://habib256.github.io/neost/?valbrume`
starts [Valbrume](https://github.com/habib256/neostgames) from its released disk. For any other floppy:

```
https://habib256.github.io/neost/?machine=st&mem=2m&rom=etos192fr.img&disk=https://raw.githubusercontent.com/habib256/neostgames/main/releases/Valbrume.st
```

`disk=` downloads a `.st`, `.msa`, `.dim`, `.stt`, `.stx`, `.ipf` or `.scp` image from the same site,
or from one that allows it through CORS, as raw.githubusercontent.com does, and boots it in A:.
`rom=` picks one of the EmuTOS ROMs of the page: `etos192fr.img` runs an ST at 50 Hz, the
default `etos192us.img` at 60 Hz. Use `etos256fr.img` on an STE. What the ST writes lasts for the
session: **⤓ Download A:** keeps it. Link only to disks you may distribute.

</details>

<details>
<summary><b>GEMDOS drives for pages embedding NeoST</b> (JavaScript)</summary>

Wait until NeoST is running, then populate the WebAssembly file system with `Module.FS`.
For example, with `programBytes` holding a TOS executable:

```js
await window.neostReady;            // or window.addEventListener('neost-ready', …)
Module.FS.mkdir('/hd');
Module.FS.mkdir('/hd/C');
Module.FS.mkdir('/hd/D');
Module.FS.writeFile('/hd/C/START.PRG', programBytes);
Module.ccall('neost_set_autostart', 'number', ['string'], [String.raw`C:\START.PRG`]);
Module.ccall('neost_set_gemdos', 'number', ['string', 'number'], ['/hd', 0]);
```

The page itself uses `window.neostOnReady`: do not replace it, wait for `neostReady`.
GEMDOS maps an ordinary directory to C:. A root containing only C–Z letter
subdirectories maps each subdirectory to its drive. Pass `1` as the second argument
to write-protect the entire mount. Read guest files back with `Module.FS.readFile`.
The page can copy them out before reloading to preserve them.

A successful mount or unmount (`null` directory) cold-boots the machine. The
mount call returns `1` on success or when queued during a suspended JSPI
instruction, and `0` on immediate failure. If a queued mount fails, NeoST logs
the failure and cold-boots with the previous mount. Autostart returns
`1` for an accepted path and `0` for an invalid one. Pass `null` to clear it.
The setting takes effect on the next cold boot and requires EmuTOS or TOS 1.04+.

</details>

## Real hardware is the reference

The goal is what a real Atari does — not what another emulator does.

| Grade | Evidence |
|---|---|
| **A** | Measured on a **real machine** |
| **B** | **Primary document** — chip datasheet, Atari documentation or schematic |
| **C** | **ROM disassembly** — what the software expects, not the silicon |
| **D** | **Another emulator** — Hatari, MAME, or a hardware model such as [fx68k](https://github.com/ijor/fx68k) and the MiSTery core |
| **E** | Stated without a source |
| **F** | **Assumed** — tuned or guessed, with a note on what would settle it |

- **Every hardware claim in the source carries its grade and its reference.** A lower
  grade never overrides a higher one, and an F is kept visible, not hidden.
- **[Hatari](https://www.hatari-emu.org/) is the experienced witness.** Its sources are
  read chip by chip, and it runs headless as an oracle: same disk, same keyboard, joystick
  and mouse input, frames diffed pixel by pixel. Spectrum 512 pictures and No Cooper's
  med-res overscan come out **0 pixels different**; whole game sessions are replayed
  against it. Agreeing with Hatari means just that — it is not proof of fidelity.
- **Disagreements are written down both ways**, file and line on both sides, in
  [`docs/HATARI_DIVERGENCES.md`](docs/HATARI_DIVERGENCES.md) and
  [`docs/MAME_DIVERGENCES.md`](docs/MAME_DIVERGENCES.md). Where a datasheet says otherwise,
  NeoST follows the datasheet; where only a game can decide, the game wins.
- **Each test verdict states what it was checked against**, from real hardware down to
  NeoST's own snapshots: [`docs/REFERENCE_LADDER.md`](docs/REFERENCE_LADDER.md).

Most of NeoST's evidence is grade B to D: documents, ROMs and other emulators. Few
claims are grade A, and the code says which — Cyprian's six BLiTTER timing tests, for
instance, match pixel for pixel, four of them checked against photos of his real STE.

If you just want a long-proven emulator to *use*, Hatari is excellent. NeoST exists to
be opened up.

## Build it

You need **GLFW3** (`brew install glfw`, `pacman -S glfw`, `apt install libglfw3-dev`),
CMake and OpenGL. The CPU core is vendored — nothing else to fetch.

```sh
git submodule update --init --recursive
cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j
./build/neost                                    # your last ROM, or EmuTOS
```

`./build/neost roms/etos192fr.img disks/diskA.st` names the ROM and the floppy.
`./setup.sh` installs the dependencies and builds in one go. `roms/` and `disks/` are
found from the current directory and from the executable.

The **libretro core** is built from the same tree and is not part of the release packages
([`docs/LIBRETRO.md`](docs/LIBRETRO.md)):

```sh
cmake -B build-libretro -DCMAKE_BUILD_TYPE=Release -DNEOST_LIBRETRO_ONLY=ON
cmake --build build-libretro -j --target neost_libretro
```

## Where it stands

- The ST, Mega ST, STE and Mega STE run on Dirk W. Hoffmann's Moira 6.0b1 68000
  interpreter; the TT030 and Falcon030 on its 68030.
  [Migration and verification results](docs/MIGRATION_MOIRA_070.md)
- 0.8.0 writes **v113 save states**. Use the same ROM and media as the original session when loading older states.
- macOS and Linux are the development platforms; the Windows package is verified in CI
  only, the Android package under QEMU only.
- What is open is listed, not hidden: [`TODO.md`](TODO.md) and
  [`docs/CYCLE_ACCURACY.md`](docs/CYCLE_ACCURACY.md).

The interface and log messages are in English; code comments and documentation are in
French.

## Documentation

- **Using NeoST:** [what is implemented, chip by chip](docs/IMPLEMENTED.md) ·
  [TT030 guide](docs/TT_BRINGUP.md) · [Falcon030 guide](docs/FALCON_BRINGUP.md) ·
  [Linux/m68k](linux/README.md) · [extensions](docs/EXTENSIONS.md) ·
  [NetUSBee](docs/NETUSBEE.md) · [kiosk mode](docs/KIOSK.md) ·
  [libretro core](docs/LIBRETRO.md) · [`--server` protocol](docs/SERVER.md)
- **How it works:** [`CLAUDE.md`](CLAUDE.md) (working method and sources of truth; the map
  to every other document) · [developer reference](DEV.md) (architecture, clock model,
  headless debugging, hardware gotchas, how to add a chip) ·
  [cycle accuracy](docs/CYCLE_ACCURACY.md) · [all deep dives](docs/)
- **The evidence:** [reference ladder](docs/REFERENCE_LADDER.md) ·
  [Hatari divergences](docs/HATARI_DIVERGENCES.md) ·
  [MAME divergences](docs/MAME_DIVERGENCES.md) ·
  [case studies](docs/CASE_STUDIES.md) (games and demos investigated, with the recipe) ·
  [reference software](docs/TEST_SOFTWARE.md)
- **Taking part:** [report an issue](https://github.com/habib256/neost/issues) ·
  [what is open](TODO.md) · [changelog](CHANGELOG.md)

## Credits and licence

**GNU GPL v3** (see [`LICENSE`](LICENSE)) — (c) 2026 VERHILLE Arnaud. Hardware behaviour
is largely ported from [Hatari](https://www.hatari-emu.org/) (GPLv2+), to which NeoST
owes a great deal; GPLv3 is compatible with that port.

**No proprietary ROM is distributed.** The packages carry EmuTOS only, and the
repository's history has been rewritten so that it never served an Atari TOS, a
commercial game or a diagnostic cartridge either. Bring your own dumps of anything you
own; NeoST needs none of them to run.

The bundled demos — *The Cuddly Demos*, *No Cooper* and *Closure* — are demoscene
productions, distributed by the scene's own long-standing practice.

The STE BLiTTER tests in [`disks/etalons/cyprian/`](disks/etalons/cyprian/README.txt),
with the photos of their screen on a real STE, are by **Cyprian**
([exxosforum](https://www.exxosforum.co.uk/), "Blitter recreation project", 2019-2022),
redistributed unmodified, with attribution, under the free licence he confirmed. They are
part of the release test suite; they are not shipped in the packages.

<details>
<summary><b>Bundled third-party components</b>, with thanks</summary>

| Component | Role | Licence |
|-----------|------|---------|
| [Moira](https://github.com/dirkwhoffmann/Moira) (vendored) | cycle-exact 68000 core | MIT — © Dirk W. Hoffmann |
| [libretro.h](https://github.com/libretro/libretro-common/blob/master/include/libretro.h) (`src/libretro/`, libretro-common @ 0dba3604, libretro core only) | libretro API header | MIT — © 2010-2024 The RetroArch team |
| [Dear ImGui](https://github.com/ocornut/imgui) (submodule) | interface | MIT |
| [miniaudio](https://miniaud.io/) (submodule) | audio output | MIT-0 / public domain |
| [GLFW](https://www.glfw.org/) 3.x (built in, statically on macOS/Windows) | window, input, GL context | zlib/libpng |
| [libmt32emu](https://github.com/munt/munt) 2.8.3 (Munt, vendored, **statically linked**) | Roland MT-32 / CM-32L on MIDI OUT | **LGPL 2.1+** — see note below |
| [stb_image](https://github.com/nothings/stb) v2.30 | inflates `.zip`/`.gz` | MIT **or** public domain (Unlicense) |
| [stb_image_write](https://github.com/nothings/stb) v1.19 | encodes the frames of recorded videos | MIT **or** public domain (Unlicense) |
| [LZMA SDK](https://www.7-zip.org/sdk.html) 7z decoder, from 7-Zip 24.09 (`extern/lzma`, vendored) | opens `.7z` archives | public domain — Igor Pavlov |
| [TinySoundFont](https://github.com/schellingb/TinySoundFont) v0.9 (`extern/tsf`, vendored) | built-in General MIDI synth outside macOS | MIT |
| TimGM6mb (`roms/gm/TimGM6mb.sf2`, by Tim Brechbill) | General MIDI SoundFont for the built-in synth | GPLv2 (data, aggregated) |
| Built-in user-mode NAT (`extern/nat`, derived from [POM2](https://github.com/habib256/POM2)) | network for the NE2000 and the modem | GPL-3.0-or-later — © 2026 VERHILLE Arnaud |
| [SDL2](https://libsdl.org/) 2.30.9 (**Android package only**) | window, GLES, audio, life cycle | zlib |
| [EmuTOS](https://emutos.sourceforge.io/) (`roms/etos*`) | free TOS, the default | GPLv2 |
| Floppy drive sounds of a real Epson SMD-480L, by Stefan jL, from [Steem SSE](https://sourceforge.net/projects/steemsse/) (`roms/drivesound/epson_smd480l`) | drive sounds, the default set | freeware, credit kept (see `THIRD-PARTY.txt`) |
| 3.5-inch floppy drive samples of [MAME](https://github.com/mamedev/mame) (`roms/drivesound/mame_35`, `samples/floppy` @ a3d8e865c1e0) | drive sounds, the other set | CC0 1.0 |
| IPF decoder adapted from [MAME](https://github.com/mamedev/mame) `ipf_dsk.cpp` (`src/io/IpfImage.cpp`) | reads SPS/CAPS floppy images | BSD-3-Clause — © Olivier Galibert |
| Data separator adapted from [MAME](https://github.com/mamedev/mame) `wd_fdc.cpp` (`src/io/ScpImage.cpp`) | reads SCP flux images | BSD-3-Clause — © Olivier Galibert |
| DSP56001 core adapted from [Hatari](https://www.hatari-emu.org/) `dsp_cpu.c` / `dsp_core.c` (`src/io/Dsp56001*.cpp`) | Falcon030 DSP | GPLv2+ — © 2003-2008 ARAnyM developer team |
| Falcon Crossbar parts adapted from [Hatari](https://www.hatari-emu.org/) `crossbar.c` (`src/core/Crossbar.cpp`) | Falcon030 sound matrix | GPLv2+ — © the Hatari developers |
| Falcon VIDEL parts adapted from [Hatari](https://www.hatari-emu.org/) `videl.c` (`src/core/Videl.cpp`) | Falcon030 video | GPLv2+ — © the Hatari developers |
| DejaVu / Font Awesome | UI fonts | respective free licences |
| Rubik / Nunito | lettering of the NeoST Megademo ([fonts](https://github.com/habib256/neostgames/tree/main/demos/neostmegademo/polices)) | SIL OFL 1.1 |

**libmt32emu and the LGPL.** It is linked *statically*, which LGPL 2.1 allows as long as
the recipient can rebuild against a modified library. NeoST ships its complete source —
this copy of Munt included, unmodified apart from its CMake file — under GPL 3, which
satisfies that; § 3 of the LGPL also permits the switch to the GPL, settling
compatibility. The Roland ROMs are **not** included: you provide them (`roms/mt32/`).

</details>

Every package carries the full text of these licences in its `licenses/` directory —
`GPL-3.0.txt`, `GPL-2.0.txt` and [`THIRD-PARTY.txt`](packaging/licenses/THIRD-PARTY.txt),
which is the authoritative list.

> (c) 2026 VERHILLE Arnaud · C++17 · Linux / macOS Silicon / Windows · **and in your browser**
