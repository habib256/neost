# NeoST

**An Atari ST you can open up, understand, and tinker with — chip by chip.**

Most emulators are black boxes: they run the games and hide the machine. NeoST is the
opposite. Every chip — the Shifter, the YM2149, the MFP 68901, the WD1772 floppy
controller, the MMU/GLUE, the blitter — is modelled separately and wired onto a `Bus`
that **is** the memory map, exactly the way the real silicon sits on the real board. You
watch RAM, the 68000 registers and the chip state live while your game runs.

![NeoST running a Spectrum 512 picture, with the configuration panel and live 68000 registers](docs/img/neost-gui.png)

*That planet is a real Atari ST screen: 512 colours out of a machine that officially does
16, by rewriting the palette mid-scanline. NeoST renders it pixel-for-pixel identical to
the [Hatari](https://www.hatari-emu.org/) reference.*

## Try it right now — nothing to install

### 👉 **[habib256.github.io/neost](https://habib256.github.io/neost/)**

The same emulation core, compiled to WebAssembly. Pick a ROM, mount a floppy, flip
between colour and mono, **run one of the bundled demos** in the machine it was made for, or
**drag your own `.st` onto the screen** — or your own TOS image.
Save the whole machine to a file and drop it back later. On a phone or a tablet, the screen
becomes a touchpad, with a touch joystick and an Atari ST keyboard. No download, no account, no build.

#### Hard disks in the browser (C:, D:)

The page's **Hard disk (GEMDOS)** box turns folders of your computer into ST hard disks:
**Folder as C:…** and **Folder as D:…** copy a folder into the page, **Empty D:** gives a
blank work drive, **Start at boot** names a program the desktop launches
(`C:\DEVPAC\DEVPAC.PRG`). Nothing is uploaded. The files live in the page only:
**⤓ Download C:/D: (.zip)** saves them with everything the ST wrote, and **Load .zip…**
brings that archive back next time.

#### A course link, without writing code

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

#### GEMDOS drives for pages embedding NeoST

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

## Why you might like it

🔬 **You can see everything.** The `Bus` routes every access to the right chip and hides
nothing. If you have ever wanted to *learn* how a 16-bit machine actually works, this is
a machine with the lid off.

⚙️ **It is honest about timing — and about its evidence.** The 68000 core is
[Moira](https://github.com/dirkwhoffmann/Moira), cycle-exact down to inter-instruction timing,
IPL sampled per cycle and bus contention. Chip behaviour follows the datasheets, the ROMs and
models derived from the real schematics first; [Hatari](https://www.hatari-emu.org/) and MAME
are read and run as witnesses. Every hardware claim in the code says what backs it.
See [how that works](#real-hardware-is-the-reference).

🖥️ **Four real machines.** ST, Mega ST, STE, Mega STE, chosen before boot, with the
optional hardware correctly present or absent per model. The Mega STE gets its 8/16 MHz
68000, its cache, and an **emulated MC68881 FPU** — which even Hatari does not do. Its
period **Field Service diagnostic cartridge passes 12 of its 12 tests**, and that run is
replayed on every full test pass.

The experimental **TT030** profile boots unmodified UK and German TOS 3.06 to GEM. It supports
the 68030 PMMU and caches, the 68882, optional 4 or 16 MiB TT-RAM, and
the six TT video modes including 1280 × 960 monochrome. The desktop
configuration and libretro expose both monitor types. The headless tests
exercise SCSI sector transfers, interrupts, and save-state replay under TOS.
[Atari TT030 bring-up guide](docs/TT_BRINGUP.md)

The **Falcon030** alpha boots unmodified Atari TOS 4.02 and 4.04
to the GEM desktop without a disk. It supports 1, 4 or 14 MiB of ST-RAM.
TOS 4.04 also loads floppy AUTO programs with 14 MiB installed.
On a VGA monitor, the VIDEL displays
the Atari logo at 640 × 480 and the desktop at 320 × 200. Mouse input
opens the Desk menu. DSP execution, Crossbar audio and hard disk transfers
are still pending.
[Falcon030 bring-up guide](docs/FALCON_BRINGUP.md)

🐞 **A debugger that earns its keep.** Breakpoints, memory watchpoints, cycle-accurate
single-stepping, symbols (`.sym` or straight out of a TOS executable), annotated
disassembly, live hex and registers, and a **memory heatmap** of what the CPU reads,
writes and runs and what the blitter and DMA touch, zoomable down to the values. All of
it also available **headless and deterministic** — which is how you find out why that
one demo hangs.

💾 **Save-states that really restore.** The complete machine — CPU, RAM, every chip — to
the byte. <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>F5</kbd> saves,
<kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>F7</kbd> loads, and the restored run is
bit-for-bit identical.

🔊 **Sound all the way down.** YM2149 with noise and envelopes, STE DMA sound,
Microwire/LMC1992 filters — and the mechanical clatter of the floppy drive, because of
course.

🎹 **Your ST can drive a real studio.** Plug in USB keyboards and synths and the ST's MIDI
ports reach them for real, on **macOS, Linux and Windows** alike: several keyboards
merged into the one ACIA, per-channel routing on the way out, a built-in General MIDI
synth, and a Roland MT-32 / CM-32L if you bring its ROMs. Cubase Lite has been checked
note for note playing a standard MIDI file, and the Steinberg dongle is emulated too.

🔌 **The odd hardware, too.** An UltraSatan SD card on the ACSI bus, a NetUSBee /
EtherNEC giving the ST a NE2000 and **real Internet access** — the CAB browser loads
[theoldnet.com](https://theoldnet.com) — a Hayes modem, a MIDI ring between machines, and
the copy-protection dongles. NetUSBee also supports **USB keyboards, mice and disk
images**, with hot-plugging and the original USB4TOS drivers. All of it existed on real STs. See [`docs/EXTENSIONS.md`](docs/EXTENSIONS.md).

🕹️ **Arcade cabinet mode.** Full screen, no chrome, frozen config, entirely
gamepad-driven. Point it at a Raspberry Pi and you have a machine for the living room.

## Get it

Grab the packages from the [latest release](https://github.com/habib256/neost/releases/latest).
Every release ships **8 packages** with SHA-256 sums:

| Package | For |
|---------|-----|
| `NeoST-<ver>-x86_64.AppImage` | Linux Intel/AMD — glibc ≥ 2.27, so old distros too |
| `NeoST-<ver>-aarch64.AppImage` | Linux ARM64, generic |
| `NeoST-<ver>-raspberry-aarch64.AppImage` | **Raspberry Pi 3 → Pi 5.** When in doubt, this one |
| `NeoST-<ver>-pi400-aarch64.AppImage` | **Pi 4 / Pi 400 only** — `-mcpu=cortex-a72`, ~10-20 % faster, won't start on older cores |
| `NeoST-<ver>-macOS-universal2.dmg` | macOS **Universal 2** (Apple Silicon + Intel) |
| `NeoST-<ver>-windows-x86_64.zip` | **Windows 10/11 x64** — unzip and run, everything is linked statically |
| `NeoST-<ver>-web-wasm.zip` | WebAssembly, to serve from any web server |
| `NeoST-<ver>-android-arm64-debug.apk` | **Android 5.0+ arm64** — debug-signed, so it installs as is. Boots, plays sound and has a touch menu, but has **never been run on a real device** (QEMU only) |

**Nothing to hunt for before the first launch.** Every package carries EmuTOS, a formatted
floppy, and three freely distributable demoscene productions — *The Cuddly Demos*,
*No Cooper* and *Closure* — so it has something worth looking at out of the box.

⚠️ **The packages are not notarised**, so both systems will stop you the first time.

On **macOS**, the app carries an ad-hoc signature — enough to be a sealed, intact bundle,
but there is no paid Apple Developer ID behind it, so macOS asks. Right-click (or
Control-click) NeoST.app → **Open** → **Open**, once. If it still refuses, clear the
quarantine flag yourself:

```sh
xattr -dr com.apple.quarantine /Applications/NeoST.app
```

On **Windows**, SmartScreen warns on first launch (*More info* → *Run anyway*).

### Build from source

You need **GLFW3** (`brew install glfw`, `pacman -S glfw`, `apt install libglfw3-dev`)
and OpenGL from your system. The 68000 core is vendored — nothing to fetch.

```sh
git submodule update --init --recursive
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/neost                                    # picks up your last ROM, or EmuTOS
./build/neost roms/etos192fr.img disks/diskA.st  # or be explicit
```

`roms/` and `disks/` are resolved both from the current directory and from the
executable, so running from the repository root or from `build/` both work.

## Using it

Click the middle mouse button (usually the wheel), or press <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>G</kbd>,
to capture or release the mouse. The keyboard shortcut also works with trackpads and
two-button mice.
For GEM desktop use, enable **Desktop mouse (GEM, no capture)** under
**Configuration → Input**. Point and click inside the ST image; the cursor aligns
automatically when you return to it. The setting is saved between sessions.
When captured, you are driving the GEM cursor. The keyboard goes straight to the IKBD. Everything else —
machine model, memory, ROM, floppies, hard disks, sound, MIDI, CRT look — lives in one
**Configuration** window, and the status bar at the bottom always tells you what machine
you are actually running.

The menu bar groups **File** (media and saved states), **Machine** (execution and
hardware), **Devices** (input, sound and extensions), **Display** (Atari image),
**View** (full screen and workspace), **Tools** (debugger and inspectors), and **Help**. The compact toolbar groups the machine and media on the left, transport and
sound in the middle, and settings on the right. Hover an icon for its label.
Highlighted icons indicate open windows. **F1–F10 belong to the Atari** when its screen has
keyboard focus or the mouse is captured.

| Key | Action |
|-----|--------|
| <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>P</kbd> | Pause / resume |
| <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>N</kbd> | Step one instruction while paused |
| <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>F5</kbd> / <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>F7</kbd> | Save / load state |
| <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>R</kbd> | Rewind one second, when enabled in Configuration (also restores floppy files). The web page has a *Rewind* switch and a *Back* button; the Android menu has *REWIND* |
| <kbd>Alt</kbd>+<kbd>Enter</kbd> | Resume Atari from the kiosk menu; otherwise toggle full screen and mouse capture |
| <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>F</kbd> | Toggle kiosk (cabinet) mode |
| *Devices → Keyboard* | On-screen ST keyboard (photo): click any key, sticky Shift/Control/Alternate |
| *Devices → MIDI* | Real MIDI devices in and out, built-in GM synth, Roland MT-32/CM-32L (Munt, ROMs in `roms/mt32/`), or a virtual port (macOS/Linux; on Windows install loopMIDI) |
| <kbd>F11</kbd> | Keyboard joystick (arrows + right Alt/Option = fire) |
| <kbd>F12</kbd> | Kiosk: keyboard & mouse overlay |
| <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>G</kbd> | Capture / release the mouse |
| Middle mouse button | Capture / release the mouse |

**Floppies** — drop a `.st`, `.msa`, `.dim`, `.stx` (Pasti) or `.ipf` (SPS/CAPS) — the
last two for copy-protected games — onto the window, or mount it from the **Floppies**
window. Search the local disk library by game title, compilation, team, or filename,
then click **A** or **B** to insert the image in that drive. Game titles come from the
built-in catalogue of compilation disks. **Compatibility** appears for known
editions when the current settings match a documented problem or display recommendation. You can mount
the image as usual or restart with the tested settings. Writes are persisted
back to the image (to a `.wd1772` side file for `.stx` and
`.ipf`, which are never modified). IPF support uses NeoST's own decoder, no libcapsimage.
A `.zip`, `.7z` or `.st.gz` works too: its floppy images are unpacked once next to
`neost.cfg` (in `archives/`) and mounted from there — the first in drive A, a second
one in B — so the game's saves survive and the archive itself is never modified.

**Hard disks** — two ways. Drop a *folder* on the window and it becomes drive **C:** via
GEMDOS redirection (Hatari's trick: no controller emulation, your real files). Or mount a
real ACSI disk image and let TOS read its partition table.

For floppy-only boot demos such as **Closure** or **No Cooper**, press **Alt**
during the EmuTOS startup screen after **Machine → Hard Reset** to boot **A:**
while keeping the hard disk mounted. These demo disks do not contain a normal
GEMDOS directory; opening them from the desktop can show meaningless filenames.

**Network** — the NE2000 (EtherNEC/NetUSBee) uses NeoST's built-in user-mode NAT
(`extern/nat`, GPL-3.0-or-later, derived from POM2); no libslirp or GLib installation is needed. Enable it
with `--ethernec --nat` or the Network page. The guest keeps 10.0.2.15/24, gateway 10.0.2.2
and DNS 10.0.2.3; it needs STinG/ENEC or another ST TCP/IP stack. TCP/UDP port forwards,
IPv6 and IP fragments are supported: `--nat-forwards 'tcp:0.0.0.0:6502:23'` publishes guest
TCP port 23 on host port 6502. Ethernet broadcasts and non-IP protocols stay on the virtual
network. An optional domain allowlist (`--net-allow-domains example.org,10.1.2.3`, off by
default) limits what the NAT and the Hayes modem may reach. See
[network extensions](docs/EXTENSIONS.md).

**Cabinet mode** (`--kiosk`, or <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>F</kbd>) — exclusive full screen, no window
chrome, configuration frozen so the cabinet always restarts identical, and an in-game
menu on **START** to swap games, remap pads or send keystrokes without ever leaving full
screen. The whole thing is drivable from a gamepad. Details, including the Raspberry Pi
cabinet build: [`docs/KIOSK.md`](docs/KIOSK.md).

**Terminal output** is kept short: the version and licence, a one-line summary of the
machine, one line per disk you mount or config you apply, and real warnings. Run
`neost --verbose` (or set `NEOST_VERBOSE=1`) for the full technical log.

**CRT look** (`--crt`, or *Display → CRT effects*) — an opt-in shader pass that puts the
glass of an old monitor back in front of the pixels: barrel geometry, scanlines, shadow
mask, phosphor persistence. Presets `light`, `arcade`, `phosphor`, then tweak every
slider live. If the shader can't compile, you simply get the raw screen.

## ROMs

NeoST boots **[EmuTOS](https://emutos.sourceforge.io/)** (GPL) out of the box, and the
packages carry nothing else: **no proprietary ROM ships with NeoST** (the release
packages are built with `NEOST_PACKAGE_NO_ATARI_TOS=ON`, the default; turning it off only
bundles TOS copies you already have locally). Point it at your own
TOS dump if you own one — TOS 1.02 through 2.06 are supported, and NeoST picks the right
machine profile for the ROM you give it.

On a colour ST, the TOS header gives the default scan rate. US images normally
start at **60 Hz NTSC** and European images at **50 Hz PAL**. The status bar
shows the current rate. Check it if a European demo looks torn at 60 Hz.

## Real hardware is the reference

The goal is what a real Atari ST does — not what another emulator does. In practice:

1. **Primary sources first.** Chip datasheets (MC68901, WD1772, MC6850, YM2149, Z85C30…),
   TOS and EmuTOS disassembly, and cycle-exact hardware models derived from the original
   schematics ([fx68k](https://github.com/ijor/fx68k), the MiSTery ST core) come before any
   emulator. Every hardware claim in the source carries a **grade**, from A (measured on a
   real machine) down to F (assumed), with the reference that backs it.
2. **[Hatari](https://www.hatari-emu.org/) is the experienced witness.** Its sources are read
   chip by chip, and it is run headless as an **oracle**: it boots the same disk with the
   same keyboard, joystick and mouse input, and NeoST's frames are diffed against it pixel by
   pixel — Spectrum 512 pictures and No Cooper's med-res overscan come out **0 pixels
   different**, and whole game sessions are replayed against it.
3. **Disagreements are written down both ways** — file and line on both sides — in
   [`docs/HATARI_DIVERGENCES.md`](docs/HATARI_DIVERGENCES.md). Where a datasheet says
   otherwise, NeoST follows the datasheet and says so; where only a game can decide, the
   game wins. Each test verdict states what it was checked against:
   [`docs/REFERENCE_LADDER.md`](docs/REFERENCE_LADDER.md).

If you want an emulator to *use*, use Hatari — it is excellent, and its TT and Falcon
hardware support is more extensive. NeoST exists to be opened up.

## Where it stands

**NeoST 0.7.2** adds an experimental generic 68040 to the Falcon030 and hardens the emulator against forged inputs. The TT030 and Falcon030 profiles remain experimental.
[Release notes and downloads](https://github.com/habib256/neost/releases/tag/0.7.2)

On the ST and STE families, EmuTOS and TOS 1.02/1.06/1.62/2.06 boot. All three Field Service diagnostic
cartridges pass their internal tests, the Mega STE's Q suite 12/12. Demanding games and
demos run: Enchanted Land, Super Hang-On, Lethal Xcess, The Cuddly Demos, No Cooper,
Closure. The whole thing is validated by a tiered regression suite ending in a
pixel-exact comparison against the Hatari oracle (`tools/run_all.py --tier full`).

The ST, Mega ST, STE and Mega STE use Dirk W. Hoffmann’s Moira 6.0b1
68000 interpreter. Version 0.7.2 writes v89 save states. To resume an older
state, open it with the build that created it.
[Migration and verification results](docs/MIGRATION_MOIRA_070.md)

The long game is **cycle accuracy** — borders and the fine timing of games and demos.
What is left, honestly listed: [`TODO.md`](TODO.md) and
[`docs/CYCLE_ACCURACY.md`](docs/CYCLE_ACCURACY.md).

The interface and log messages are in English; code comments and documentation are in
French.

## Documentation

| File | What's in it |
|------|--------------|
| [`DEV.md`](DEV.md) | Architecture, clock model, headless debugging, hardware gotchas, how to add a chip |
| [Atari TT030 bring-up](docs/TT_BRINGUP.md) | Boot milestone, ROM and hardware references |
| [`CHANGELOG.md`](CHANGELOG.md) | Release history and dated work |
| [`docs/IMPLEMENTED.md`](docs/IMPLEMENTED.md) | What is implemented, chip by chip — "does NeoST do X?" |
| [`docs/EXTENSIONS.md`](docs/EXTENSIONS.md) | Storage, network, MIDI and dongle hardware you can plug in |
| [`docs/KIOSK.md`](docs/KIOSK.md) | Arcade cabinet mode, gamepad menu, Raspberry Pi |
| [`docs/REFERENCE_LADDER.md`](docs/REFERENCE_LADDER.md) | What each test verdict is checked against, from real hardware down to self-snapshots |
| [`docs/CASE_STUDIES.md`](docs/CASE_STUDIES.md) | Games and demos investigated — fixed or judged faithful — with the recipe |
| [`docs/SERVER.md`](docs/SERVER.md) | The `--server` mode: driving `neost-headless` from an external program (MCP server, test harness) over stdin/stdout — protocol, determinism contract, memory probes; state-space exploration and a differential oracle against Hatari |
| [`TODO.md`](TODO.md) | What is left — game catalogue and per-subsystem roadmap |
| [`CLAUDE.md`](CLAUDE.md) | Working method and sources of truth (also the map to everything else) |
| [`docs/`](docs/) | Deep dives: cycle accuracy, Hatari divergences, headless oracle, reference software |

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
| [stb_image](https://github.com/nothings/stb) v2.30 | decodes the keyboard photo in the GUI, inflates `.zip`/`.gz` | MIT **or** public domain (Unlicense) |
| [LZMA SDK](https://www.7-zip.org/sdk.html) 7z decoder, from 7-Zip 24.09 (`extern/lzma`, vendored) | opens `.7z` archives | public domain — Igor Pavlov |
| [TinySoundFont](https://github.com/schellingb/TinySoundFont) v0.9 (`extern/tsf`, vendored) | built-in General MIDI synth outside macOS | MIT |
| TimGM6mb (`roms/gm/TimGM6mb.sf2`, by Tim Brechbill) | General MIDI SoundFont for the built-in synth | GPLv2 (data, aggregated) |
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
