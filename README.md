# NeoST

**An Atari ST, STE, Mega STE, TT030 and Falcon030 emulator built to be opened up — and
honest about what is measured and what is guessed.**

**[Try it in your browser](https://habib256.github.io/neost/)** ·
**[Download 0.7.2](https://github.com/habib256/neost/releases/latest)** (macOS, Windows, Linux, Raspberry Pi, Android) ·
[Build it](#build-from-source) · [Documentation](#documentation)

![NeoST running a Spectrum 512 picture, with the configuration panel and live 68000 registers](docs/img/neost-gui.png)

*A real Atari ST screen: 512 colours from a machine that officially shows 16, by rewriting
the palette mid-scanline. NeoST renders it pixel-for-pixel identical to the
[Hatari](https://www.hatari-emu.org/) reference.*

| | |
|---|---|
| **Machines** | 520/1040 ST, Mega ST, 520/1040 STE, Mega STE, TT030, Falcon030 — plus a Falcon with a generic 68040 |
| **Runs on** | macOS (Apple Silicon + Intel), Windows 10/11 x64, Linux x86-64 and ARM64, Raspberry Pi 3 → 5, Android arm64, any modern browser, and as a libretro core |
| **Out of the box** | EmuTOS, a formatted floppy and three demoscene productions. No Atari ROM needed, none shipped |
| **Open by design** | every chip is a separate model on a `Bus` that *is* the memory map; debugger, memory heatmap, deterministic headless runs |
| **Evidence first** | every hardware claim in the code carries a grade, from **A** (measured on a real machine) to **F** (assumed), and its source |

## Try it

### In your browser — nothing to install

**[habib256.github.io/neost](https://habib256.github.io/neost/)** runs the same core,
compiled to WebAssembly. Pick a model, mount a floppy, run one of the bundled demos in the
machine it was made for, or drag your own `.st` or TOS image onto the screen. Save the
whole machine to a file and drop it back later. On a phone or tablet the screen becomes a
touchpad, with a touch joystick and an Atari ST keyboard. The page follows the current
sources. More: [the web page in detail](#the-web-page-in-detail).

### Download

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

Every package carries EmuTOS, a formatted floppy and three freely distributable demos —
*The Cuddly Demos*, *No Cooper* and *Closure* — so there is something to watch at the
first launch.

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

### Build from source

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
cmake -B build-libretro -DCMAKE_BUILD_TYPE=Release -DNEOST_PIC=ON -DNEOST_BUILD_LIBRETRO=ON
cmake --build build-libretro -j --target neost_libretro
```

## The machines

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
  Closure. Floppies: `.st`, `.msa`, `.dim`, and `.stx` (Pasti) and `.ipf` (SPS/CAPS) for
  copy-protected originals.
- **TT030.** Unmodified UK and German TOS 3.06 boot to GEM. ST-RAM of 2, 4 or 10 MB,
  TT-RAM from Atari's 4 and 16 MB boards up to third-party sizes.
  [TT030 guide](docs/TT_BRINGUP.md)
- **Falcon030.** Unmodified TOS 4.02 and 4.04 boot to the desktop with 1, 4 or 14 MB.
  TOS loads its DSP kernel at startup; programs driving the DSP, the sound matrix, IDE,
  SCSI and CD-ROM are part of the test suite. [Falcon030 guide](docs/FALCON_BRINGUP.md)
- **Falcon + 68040** is a *generic* processor swap. It models neither the Afterburner040
  nor the CT60: no card registers, no card ROM, no card timing, and this 68040 is not
  cycle-exact. [What it is and is not](docs/FALCON_BRINGUP.md#falcon-à-68040-générique)
- **Real operating systems are the judges** on the TT and the Falcon: FreeMiNT 1.19 with
  memory protection, XaAES and TeraDesk on both; the HDDRIVER 13.02 demo scanning SCSI
  and IDE; NetBSD 11.1 up to its installer and a shell on the TT.
  [Recipes](docs/TEST_SOFTWARE.md)

**In the 0.7.2 downloads:** all of the above; the machine is chosen in
**Configuration**, and the 68040 by `falcon_cpu=68040` and `falcon_cpu_mhz=32` in
`neost.cfg` (`--falcon-cpu`, `--falcon-cpu-mhz` in `neost-headless`).

**In the current sources only** (build from source, or the web page):

- **A model menu** in the toolbar and in the web page — 520 ST, 1040 ST, Mega ST, 520 STE,
  1040 STE, Mega STE, TT030, Falcon 030, Falcon 040. One click sets the machine, RAM, fast
  RAM, CPU, the monitor it shipped with and a matching ROM, then restarts. In a link:
  `?profile=falcon040`. "Falcon 040" is the generic 68040 at 32 MHz with 64 MB of fast
  RAM, EmuTOS only.
- **Falcon boot resolution** (*Configuration → Screen*): the real modes of the chosen
  monitor, PAL and overscan on RGB/TV, written to NVRAM as *Set Video* does.
- **Linux/m68k** boots to a BusyBox shell on the Falcon030, the Falcon with 68040 and the
  TT030, with SSH into the guest — kernel, initramfs and sources are in
  [`linux/`](linux/README.md):

  ```sh
  python3 tools/run_linux.py falcon030     # or falcon040, tt
  ```
- **Epson 9-pin printers** on the parallel port (FX-80 and six more models): each printed
  sheet becomes a PNG.

## What makes it different

**Real hardware is the reference, and the code says what it knows.** Datasheets,
Atari schematics and ROM disassembly come before any emulator; Hatari and MAME are read
and run as witnesses, not as truth. Each hardware claim is tagged with its grade and a
reference you can reopen. [How that works](#real-hardware-is-the-reference).

**You can see everything.** Breakpoints, memory watchpoints, cycle-accurate
single-stepping, symbols (`.sym` or straight out of a TOS executable), annotated
disassembly, live registers and chip state, and a **memory heatmap** of what the CPU
reads, writes and runs and what the blitter and DMA touch.

**Deterministic and scriptable.** `neost-headless` replays a boot identically, with
traces and screenshots. Its `--server` mode lets an external program — a test harness, an
MCP server — drive the machine over stdin/stdout, with memory probes
([`docs/SERVER.md`](docs/SERVER.md)). A tiered regression suite ends in a pixel-exact
comparison against the Hatari oracle:

```sh
./build/neost-headless roms/etos256us.img --frames 120 --screenshot s.ppm
python3 tools/run_all.py --tier fast       # seconds; --tier full for every reference
```

**Save states that really restore.** The whole machine — CPU, RAM, every chip — to the
byte, and the restored run is bit-for-bit identical. Optional one-second rewind.

**Timing taken seriously.** The 68000 is [Moira](https://github.com/dirkwhoffmann/Moira),
cycle-exact, with the IPL sampled per cycle and bus contention; borders, Spectrum 512 and
sync-scrolling depend on it.

**Sound all the way down.** YM2149 with noise and envelopes, STE DMA sound, Microwire
filters, the Falcon's DSP and sound matrix — and the clatter of the floppy drive.

**A real studio on the MIDI ports.** USB keyboards and synths reach the ST's MIDI ports
on macOS, Linux and Windows: several inputs merged, per-channel routing, a built-in
General MIDI synth, and a Roland MT-32 / CM-32L if you bring its ROMs. Cubase Lite has
been checked note for note, and the Steinberg dongle is emulated.

**Hardware people really plugged in.** UltraSatan SD on ACSI; NetUSBee / EtherNEC with a
NE2000 and a built-in NAT — the CAB browser loads [theoldnet.com](https://theoldnet.com)
— plus USB keyboards, mice and disk images through the original USB4TOS drivers; a Hayes
modem; a MIDI ring between machines; copy-protection dongles. All off by default.
[`docs/EXTENSIONS.md`](docs/EXTENSIONS.md) · [`docs/NETUSBEE.md`](docs/NETUSBEE.md)

**Arcade cabinet mode.** `--kiosk`: exclusive full screen, frozen configuration, a
gamepad-driven menu to swap games and remap pads. Point it at a Raspberry Pi and you have
a machine for the living room. [`docs/KIOSK.md`](docs/KIOSK.md)

## Using it

Everything — model, memory, ROM, floppies, hard disks, sound, MIDI, CRT look — lives in
one **Configuration** window, and the status bar always tells you which machine you are
running. Menus: **File** (media, states), **Machine**, **Devices**, **Display**, **View**,
**Tools** (debugger, inspectors), **Help**.

**Mouse.** Middle click, or <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>G</kbd>, captures and
releases the mouse. For desktop work, **Configuration → Input → Desktop mouse (GEM, no
capture)** lets you point and click straight inside the ST image.

**Keyboard.** It goes straight to the IKBD; **F1–F10 belong to the Atari** when its
screen has the focus.

| Key | Action |
|-----|--------|
| <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>G</kbd>, middle mouse button | Capture / release the mouse |
| <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>P</kbd> | Pause / resume |
| <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>N</kbd> | Step one instruction while paused |
| <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>F5</kbd> / <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>F7</kbd> | Save / load state |
| <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>R</kbd> | Rewind one second, when enabled in Configuration (floppy files included). Web: *Rewind* and *Back*; Android: *REWIND* |
| <kbd>Alt</kbd>+<kbd>Enter</kbd> | Full screen and mouse capture; in the kiosk menu, back to the Atari |
| <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>F</kbd> | Toggle kiosk (cabinet) mode |
| <kbd>F11</kbd> | Keyboard joystick (arrows + right Alt/Option = fire) |
| <kbd>F12</kbd> | Kiosk: keyboard and mouse overlay |
| *Devices → Keyboard* | On-screen ST keyboard, sticky Shift/Control/Alternate |
| *Devices → MIDI* | Real MIDI devices, built-in GM synth, MT-32/CM-32L (Munt, ROMs in `roms/mt32/`), or a virtual port (macOS/Linux; on Windows install loopMIDI) |

**Floppies.** Drop a `.st`, `.msa`, `.dim`, `.stx` or `.ipf` on the window, or use the
**Floppies** window: it searches your disk library by game title, compilation, team or
file name (titles come from a built-in catalogue of compilation disks), and warns when
a known edition needs other settings. Writes go back to the image — to a `.wd1772` side
file for `.stx` and `.ipf`, which are never modified. A `.zip`, `.7z` or `.st.gz` works
too: its images are unpacked once into `archives/` next to `neost.cfg`, the first in A,
a second in B. IPF uses NeoST's own decoder, no libcapsimage.

**Hard disks.** Drop a *folder* on the window and it becomes **C:** through GEMDOS
redirection — your real files, no controller involved. Or mount a disk image: ACSI on the
ST family, SCSI on the TT, IDE or SCSI on the Falcon, with `.iso`/`.cue` CD-ROMs on the
last two. To boot a floppy-only demo such as *Closure* or *No Cooper* with a hard disk
mounted, press **Alt** on the EmuTOS startup screen after **Machine → Hard Reset**.

**Network.** `--ethernec --nat`, or the Network page, gives the ST a NE2000 behind
NeoST's own user-mode NAT (`extern/nat`; no libslirp to install). The guest is
10.0.2.15/24, gateway 10.0.2.2, DNS 10.0.2.3, and needs an ST TCP/IP stack such as
STinG. `--nat-forwards 'tcp:0.0.0.0:6502:23'` publishes guest port 23 on host port 6502;
`--net-allow-domains example.org,10.1.2.3` restricts what the NAT and the modem may
reach. [Network extensions](docs/EXTENSIONS.md)

**CRT look.** `--crt`, or *Display → CRT effects*: barrel geometry, scanlines, shadow
mask, phosphor persistence; presets `light`, `arcade`, `phosphor`, every slider live.

**Terminal output** stays short: version, a one-line machine summary, one line per mount,
real warnings. `neost --verbose` (or `NEOST_VERBOSE=1`) gives the full log.

## The web page in detail

**Hard disks (C:, D:).** The **Hard disk (GEMDOS)** box turns folders of your computer
into ST drives: **Folder as C:…** and **Folder as D:…** copy a folder into the page,
**Empty D:** gives a blank work drive, **Start at boot** names a program the desktop
launches (`C:\DEVPAC\DEVPAC.PRG`). Nothing is uploaded: the files live in the page only.
**⤓ Download C:/D: (.zip)** saves them with everything the ST wrote, and **Load .zip…**
brings that archive back. On the TT030 and Falcon030, the page also mounts a hard disk
image and a CD image.

<details>
<summary><b>A course link, without writing code</b></summary>

Serve the [WebAssembly ZIP](https://habib256.github.io/neost/NeoST-web-wasm.zip) from your
web server, put your course archive next to `index.html`, and give students a link:

```
index.html?machine=st&mem=1m&mono=1&hd=course.zip&boot=C:\DEVPAC\DEVPAC.PRG
```

`hd=` loads a `.zip` (from the same site, or from one that allows it through CORS). An
archive made of `C/`, `D/`… folders fills those drives; any other archive becomes C:; a
single top folder around them (`Course/C/…`) is dropped. `boot=` starts a program at each
boot, and `mono=1` selects the monochrome monitor. Students save their D: with
**⤓ Download C:/D:** and load it back with **Load .zip…** at the next session.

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

## ROMs

NeoST boots **[EmuTOS](https://emutos.sourceforge.io/)** (GPL) out of the box, and the
packages and the web page carry nothing else: **no Atari TOS and no commercial game ships
with NeoST**. Bring your own TOS dump if you own one — TOS 1.02 to 2.06 on the ST family,
3.06 on the TT030, 4.02 and 4.04 on the Falcon030 — and NeoST picks the machine profile
that fits the ROM.

The EmuTOS build depends on the machine: 192K for the ST and Mega ST, 256K for the STE
and Mega STE, 512K for the TT030 and the Falcon. All are bundled.

On a colour ST, the TOS header gives the default scan rate: US images normally start at
**60 Hz NTSC**, European ones at **50 Hz PAL**. The status bar shows the current rate —
check it if a European demo looks torn.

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
claims are grade A, and the code says which.

If you just want a long-proven emulator to *use*, Hatari is excellent. NeoST exists to
be opened up.

## Where it stands

**NeoST 0.7.2** (8 December 2026) —
[release notes and downloads](https://github.com/habib256/neost/releases/tag/0.7.2) ·
[`CHANGELOG.md`](CHANGELOG.md)

- The ST, Mega ST, STE and Mega STE run on Dirk W. Hoffmann's Moira 6.0b1 68000
  interpreter; the TT030 and Falcon030 on its 68030.
  [Migration and verification results](docs/MIGRATION_MOIRA_070.md)
- 0.7.2 writes **v89 save states**. To resume an older state, open it with the build that
  created it.
- macOS and Linux are the development platforms; the Windows package is verified in CI
  only, the Android package under QEMU only.
- What is open is listed, not hidden: [`TODO.md`](TODO.md) and
  [`docs/CYCLE_ACCURACY.md`](docs/CYCLE_ACCURACY.md).

The interface and log messages are in English; code comments and documentation are in
French.

## Documentation

| File | What's in it |
|------|--------------|
| [`docs/IMPLEMENTED.md`](docs/IMPLEMENTED.md) | What is implemented, chip by chip — "does NeoST do X?" |
| [`CHANGELOG.md`](CHANGELOG.md) | Release history and dated work |
| [`TODO.md`](TODO.md) | What is open, per subsystem |
| [`DEV.md`](DEV.md) | Architecture, clock model, headless debugging, hardware gotchas, how to add a chip |
| [`docs/TT_BRINGUP.md`](docs/TT_BRINGUP.md) · [`docs/FALCON_BRINGUP.md`](docs/FALCON_BRINGUP.md) | TT030 and Falcon030: recipes, sources, hardware limits |
| [`linux/README.md`](linux/README.md) | Linux/m68k on the Falcon030, the Falcon with 68040 and the TT030 |
| [`docs/EXTENSIONS.md`](docs/EXTENSIONS.md) · [`docs/NETUSBEE.md`](docs/NETUSBEE.md) | Storage, network, USB, MIDI and dongle hardware you can plug in |
| [`docs/KIOSK.md`](docs/KIOSK.md) | Arcade cabinet mode, gamepad menu, Raspberry Pi |
| [`docs/LIBRETRO.md`](docs/LIBRETRO.md) | The libretro core |
| [`docs/SERVER.md`](docs/SERVER.md) | `--server`: driving `neost-headless` from another program — protocol, determinism contract, memory probes |
| [`docs/REFERENCE_LADDER.md`](docs/REFERENCE_LADDER.md) | What each test verdict is checked against |
| [`docs/CASE_STUDIES.md`](docs/CASE_STUDIES.md) | Games and demos investigated — fixed or judged faithful — with the recipe |
| [`docs/TEST_SOFTWARE.md`](docs/TEST_SOFTWARE.md) | Reference software per subsystem |
| [`CLAUDE.md`](CLAUDE.md) | Working method and sources of truth; the map to every other document |
| [`docs/`](docs/) | Deep dives: cycle accuracy, Hatari and MAME divergences, silicon benches |

## Licence

**GNU GPL v3** (see [`LICENSE`](LICENSE)) — (c) 2026 VERHILLE Arnaud. Hardware behaviour
is largely ported from [Hatari](https://www.hatari-emu.org/) (GPLv2+), to which NeoST
owes a great deal; GPLv3 is compatible with that port.

Bundled third-party components, with thanks:

| Component | Role | Licence |
|-----------|------|---------|
| [Moira](https://github.com/dirkwhoffmann/Moira) (vendored) | cycle-exact 68000 core | MIT — © Dirk W. Hoffmann |
| [Dear ImGui](https://github.com/ocornut/imgui) (submodule) | interface | MIT |
| [miniaudio](https://miniaud.io/) (submodule) | audio output | MIT-0 / public domain |
| [GLFW](https://www.glfw.org/) 3.x (built in, statically on macOS/Windows) | window, input, GL context | zlib/libpng |
| [libmt32emu](https://github.com/munt/munt) 2.8.3 (Munt, vendored, **statically linked**) | Roland MT-32 / CM-32L on MIDI OUT | **LGPL 2.1+** — see note below |
| [stb_image](https://github.com/nothings/stb) v2.30 | inflates `.zip`/`.gz` | MIT **or** public domain (Unlicense) |
| [LZMA SDK](https://www.7-zip.org/sdk.html) 7z decoder, from 7-Zip 24.09 (`extern/lzma`, vendored) | opens `.7z` archives | public domain — Igor Pavlov |
| [TinySoundFont](https://github.com/schellingb/TinySoundFont) v0.9 (`extern/tsf`, vendored) | built-in General MIDI synth outside macOS | MIT |
| TimGM6mb (`roms/gm/TimGM6mb.sf2`, by Tim Brechbill) | General MIDI SoundFont for the built-in synth | GPLv2 (data, aggregated) |
| Built-in user-mode NAT (`extern/nat`, derived from [POM2](https://github.com/habib256/POM2)) | network for the NE2000 and the modem | GPL-3.0-or-later — © 2026 VERHILLE Arnaud |
| [SDL2](https://libsdl.org/) 2.30.9 (**Android package only**) | window, GLES, audio, life cycle | zlib |
| [EmuTOS](https://emutos.sourceforge.io/) (`roms/etos*`) | free TOS, the default | GPLv2 |
| IPF decoder adapted from [MAME](https://github.com/mamedev/mame) `ipf_dsk.cpp` (`src/io/IpfImage.cpp`) | reads SPS/CAPS floppy images | BSD-3-Clause — © Olivier Galibert |
| DSP56001 core adapted from [Hatari](https://www.hatari-emu.org/) `dsp_cpu.c` / `dsp_core.c` (`src/io/Dsp56001*.cpp`) | Falcon030 DSP | GPLv2+ — © 2003-2008 ARAnyM developer team |
| Falcon Crossbar parts adapted from [Hatari](https://www.hatari-emu.org/) `crossbar.c` (`src/core/Crossbar.cpp`) | Falcon030 sound matrix | GPLv2+ — © the Hatari developers |
| Falcon VIDEL parts adapted from [Hatari](https://www.hatari-emu.org/) `videl.c` (`src/core/Videl.cpp`) | Falcon030 video | GPLv2+ — © the Hatari developers |
| DejaVu / Font Awesome | UI fonts | respective free licences |

The bundled demos — *The Cuddly Demos*, *No Cooper* and *Closure* — are demoscene
productions, distributed by the scene's own long-standing practice.

**No proprietary ROM is distributed.** The packages carry EmuTOS only, and the
repository's history has been rewritten so that it never served an Atari TOS, a
commercial game or a diagnostic cartridge either. Bring your own dumps of anything you
own; NeoST needs none of them to run.

**libmt32emu and the LGPL.** It is linked *statically*, which LGPL 2.1 allows as long as
the recipient can rebuild against a modified library. NeoST ships its complete source —
this copy of Munt included, unmodified apart from its CMake file — under GPL 3, which
satisfies that; § 3 of the LGPL also permits the switch to the GPL, settling
compatibility. The Roland ROMs are **not** included: you provide them (`roms/mt32/`).

Every package carries the full text of these licences in its `licenses/` directory —
`GPL-3.0.txt`, `GPL-2.0.txt` and [`THIRD-PARTY.txt`](packaging/licenses/THIRD-PARTY.txt),
which is the authoritative list.

> (c) 2026 VERHILLE Arnaud · C++17 · Linux / macOS Silicon / Windows · **and in your browser**
