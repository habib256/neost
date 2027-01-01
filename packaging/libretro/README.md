# NeoST for RetroArch

This file is the RetroArch user guide shipped in the core zip: installation and
build, TOS images, the keyboard processor ROM, drive sounds, content formats and
playlist directives, core options, controls and shaders. For the code of the libretro adapter, open `docs/LIBRETRO.md` in the
NeoST repository.

NeoST emulates the Atari ST, STE, Mega ST and Mega STE with a cycle-exact 68000,
and the TT030 and Falcon030 with a 68030. NeoST's CI builds and tests the core.

## Install

NeoST's CI builds a zip for Linux x86_64 and arm64, macOS universal,
Windows x86_64 and Android ARM64. Its folders match RetroArch's (**Settings → Directory**): copy
`cores/` into **Cores**, `info/` into **Core Info**, `shaders/` into **Video
Shaders** and `system/neost/` into **System/BIOS**. EmuTOS and the drive sounds
come with it.

On Android, use 64-bit RetroArch. Extract `cores/neost_libretro.so` into
RetroArch's **Downloads** folder and choose **Load Core → Install or Restore
a Core**. [RetroArch core installation guide](https://docs.libretro.com/guides/download-cores/)

## Build

```sh
cmake -B build-libretro -DCMAKE_BUILD_TYPE=Release -DNEOST_LIBRETRO_ONLY=ON
cmake --build build-libretro --target neost_libretro -j
```

`NEOST_LIBRETRO_ONLY` configures the core alone (no SDL2, GLFW or network code); the
libretro buildbot uses the same option through `.gitlab-ci.yml`.

Copy the built `neost_libretro.dylib` (macOS), `.so` (Linux or Android) or `.dll`
(Windows) and `neost_libretro.info` into the **Cores** and **Core Info**
directories, as under [Install](#install).

## TOS

The core boots with built-in EmuTOS when the system directory has no compatible
ROM: the UK version (50 Hz, QWERTY keyboard) for the ST and STE models, the US
version for the TT030 and Falcon030. To use your own TOS images, place them in the **System/BIOS** directory
under `neost/`. EmuTOS is free: `etos192uk.img` or `etos192us.img` for
an ST, `etos256uk.img` for an STE, `etos512us.img` or `etos512uk.img` for a
TT030 or a Falcon030. Any Atari TOS image you own works too. With
**Core Options → System → TOS** on *Automatic*, NeoST runs games with an Atari TOS in
English when you have one for the machine (the UK version on an ST or STE: on the
colour ST models a US TOS starts at 60 Hz and a European one at 50 Hz, and most ST
games were written for 50 Hz), otherwise with EmuTOS in English. Without content,
it starts EmuTOS.
For an AZERTY keyboard, choose `etos192fr.img` or `etos256fr.img` there. A real TOS
runs more games than EmuTOS: Stunt Car Racer, for one, needs it.

NeoST also accepts an existing `tos.img` at the root of **System/BIOS**.
**System → Restart action** selects a cold boot or a warm reset that retains RAM.

For the TT030, select **Atari TT030** under **Machine**. The built-in 512 KiB
EmuTOS works with this profile, and you can also supply TOS 3.06.
Select **Monochrome** for the 1280 × 960 ECL display. ST-RAM and TT-RAM
are separate options. With 10 MiB of ST-RAM and 16 MiB of TT-RAM,
TOS reports 26 MiB in total.

For the Falcon030, select **Atari Falcon030** under **Machine**.
It can use built-in EmuTOS, TOS 4.02 or TOS 4.04. **Falcon030 colour monitor** chooses VGA, RGB or TV,
**Monitor** still selects monochrome, and **Falcon030 sound heard** picks
the headphone jack, the monitor or the internal speaker. Hard disk images
go to the SCSI port; `.ide` images go to the IDE port.

## Keyboard processor

By default NeoST answers the keyboard's commands itself. **Input → Keyboard
processor → Real** runs the program of the keyboard's own HD6301 processor
instead, as on the machine: a few demos and games send it code of their own.
It needs that processor's 4 KB ROM, which is not included: put your copy in
`system/neost/ikbd.rom`. A missing or unknown file is reported on screen and the
simulated keyboard stays. Changing the option restarts the keyboard. A save
state keeps the keyboard it was taken with: loading it switches the keyboard to
match, and a state of the real processor is refused when the ROM is missing.
Both netplay players need the same setting and the same ROM.

## Drive sounds

The zip puts the drive sounds in `system/neost/drivesound/epson_smd480l`: motor,
head steps and seeks, recorded from a real Epson SMD-480L drive by Stefan jL and
taken from Steem SSE (freeware). No licence is written for the samples
themselves; keep this credit when you pass them on. If you build the core
yourself, copy NeoST's `roms/drivesound/epson_smd480l` folder there. **Media → Drive
sound samples** switches to MAME's 3.5-inch drive samples (CC0), in
`system/neost/drivesound/mame_35` (NeoST's `roms/drivesound/mame_35`); they add the motor
stopping. Sounds placed directly in `system/neost/drivesound/` are still read when the
chosen folder is missing.
**Media → Drive sounds** turns them off and
**Drive sound volume** sets their level. The drive stays silent while it is
empty, and with run-ahead each step is heard once.

## Content

| File | What happens |
|---|---|
| `.st`, `.msa`, `.dim`, `.stt`, `.stx` (Pasti), `.ipf`, `.ctr` (CT Raw), `.scp` (SuperCard Pro) | Inserted in drive A. Other disks of the same game in the same folder (`Disk 1 of 3`, `_a`/`_b`) join a playlist. |
| `.m3u`, `.m3u8` | A playlist, one media entry per line. Use `disk.st | Label` to name a floppy or CD in Disc Control. Hard disks mount on successive targets of their bus. |
| `.prg`, `.tos`, `.app`, `.gtp`, `.ttp` | Its folder becomes drive C:, and the program starts by itself. NeoST copies the folder once to `saves/neost/programs/` and mounts the copy, so your folder is never written; **Media → Program folder writes** can use the original folder instead. A folder over 256 MiB or 4096 files is not copied and C: is read-only. |
| `.hd`, `.vhd`, `.raw`, `.acsi`, `.ahd`, `.scsi`, `.shd`, `.ide` | A raw sector image. TT and Falcon use SCSI by default, and the ST models use ACSI. The extensions `.acsi` or `.ahd` (ACSI images), `.scsi` or `.shd` (SCSI images) and `.ide` select the bus explicitly. Automatic machine selection chooses a TT for `.scsi` and a Falcon for `.ide`. Writes stay in save states and reach the private copy in `saves/neost/harddisks/` when you close the content. |
| `.iso`, `.cue` | A CD on SCSI ID 6 of the TT or Falcon. **System → Falcon030 CD-ROM drive** can use ATAPI instead. A standalone CD selects the Falcon automatically. Disc Control ejects and inserts CDs unless the Atari has locked the drive. |
| `.stc`, `.cart` | A cartridge. |
| `.gem` | An empty marker file next to a folder of the same name. The folder becomes an Atari GEMDOS drive, copied like a program folder (see above). |
| `.gemdos` | A folder named `<drive name>.gemdos`, as in Batocera, becomes drive C: and is copied like a program folder. A ZIP or 7z of a hard disk renamed to `.gemdos` works too: all its files go on C:, even when it contains floppy images. The desktop opens; use `#AUTO` in a playlist to start a program. RetroArch's file browser enters folders instead of loading them, so name the folder in an `.m3u`. |
| `.zip`, `.zst`, `.7z`, `.gz` | Unpacked into `saves/neost/archives/`. ZST is the Atari convention for a renamed ZIP. ZIP and 7z can contain a playlist, disk images, a cartridge or a GEMDOS game. With a CUE, include its track files in the archive and use a playlist to list any additional ISO discs. Already unpacked files keep their game saves. The archive reader accepts up to 256 MiB of unpacked disk media. |

NeoST decodes IPF and CT Raw without an external library. CT Raw cycles through
up to five captured revolutions per track and preserves the timing and recorded
bit variations. Save states retain the rotation phase and pending reads.

### Playlist directives

An existing hatariB playlist can use `#BOOTA:2` and `#BOOTB:1` to select
the second and first floppy images, or `0` to leave a drive empty.
`#AUTO:C:\GAMES\START.PRG` selects a boot program and `#RES:med` selects
the desktop resolution. The boot directives work inside ZIP and ZST files.

Set `#NEOST-MACHINE:tt`, `#NEOST-ST-RAM:10m` and `#NEOST-TT-RAM:12m`
above the media entries to ship a TT030 configuration with a playlist.
Each directive applies while its matching **System** option is on
**Automatic**. The selected computer determines the supported ST-RAM sizes.
TT-RAM accepts `0` or multiples of 4 MiB up to 1024 MiB on the TT030.

On ST and Mega ST, `#NEOST-WAKESTATE:2` selects video wake state 2 for a
demo when **Video → ST video wake state** is on **Automatic**. Choose a fixed
state in the menu to override the playlist. **Random** draws once per content
load and restores the saved timing when you load a state.

Add one `.stc` or `.cart` line to a playlist to insert a cartridge alongside
the disks. You can package the playlist and its files in a ZIP. For example,
a list containing `diagnostic.stc` and `tests.st` boots with both devices
connected. Only the floppy appears in Disc Control. A cartridge also takes
the port used by host-directory GEMDOS, `#AUTO`, and `#RES`.

The floppy directives `#NEOST-READONLY` and `#NEOST-DRIVE-A` are described
under [Drives A/B and Disc Control](#drives-ab-and-disc-control).

### Drives A/B and Disc Control

Put `#NEOST-READONLY` immediately before a floppy entry to protect that disk
in either drive. For example, put the directive before `Original.st` and leave
`Scores.st` unmarked to let the game write only to the score disk.
Use **Media → Drive A** to connect or disconnect the first floppy drive.
When the option is on **Automatic**, `#NEOST-DRIVE-A:off` disconnects A for
that playlist. The initial floppy goes to B if it is connected.
`#BOOTB` can select a different floppy or leave B empty. Disc Control
falls back to B when A is disconnected and the playlist has no CDs.
**Media → Auto-insert companion disk in B** finds the unique successor of
the floppy inserted in A, such as `game_a` → `game_b` or `Disk 1` → `Disk 2`,
among the loaded images. B must be empty and have no pending selection.
An explicit `#BOOTB` or the **Second disk of the list** option takes priority
at startup.
**Media → Disc Control drive** selects A or B for the Quick Menu and the
next/previous disk buttons. Bind **Select drive A/B** to a controller button
to toggle that target during play. A also gives access to CDs. Save states
retain both drive selections and the target chosen with the controller.

**Drive B, write protection.** **Media → Drive B** leaves it empty, puts the
second disk of the list in it (a two-disk game then reads both without a
swap) or disconnects it. **Write-protect floppies** slides the tab of every
disk; **Disk writes → Discarded** lets a program write and forgets it at the
end. Your original files are never written either way
([Private copies](#private-copies)).

**Heads and write protection per drive.** Choose single-sided or double-sided
under **Drive A/B heads**, then reload. Use **Write-protect drive A/B** to
protect whichever disk is in that drive. This applies immediately and combines
with the global option and with any protection declared in the playlist.

To change media with the controller, hold **L3** for help and press **X**.
The emulation pauses on the media page. Use **Y** to choose a drive,
**A** to open or close its tray, and **Up/Down** to select a disc or the
empty tray while it is open. **X** returns to help. **B** resumes the game.
The page uses playlist labels and lists CD images only on drive A.

### Installed hard disks

For storage that follows you between games, place hard disk images or a
GEMDOS folder in `system/neost/harddisks/`. Restart RetroArch to scan the
folder, then select entries in **Media → Installed hard disk 1/2** and reload
the content. Use two images, or an image and a GEMDOS folder. A playlist,
program or archive that supplies its own hard disk or GEMDOS folder takes
priority. **Installed hard disk access** defaults to writing disk images via private
copies in `saves/neost/harddisks/` and protecting the GEMDOS folder. Choose
**Write protected** to block guest writes to both, or **Writable** to allow guest
writes directly to the host GEMDOS folder as well.

### Private copies

**Your disks are never written.** Each floppy is copied once to
`saves/neost/disks/` in RetroArch's save directory, and the game saves there.
Copies are grouped by the original image's name and contents, so two different
images named `Disk 1.st` keep their own saves. To resume a modified copy from
an earlier version, open that copy directly in RetroArch. Delete a private
copy to start afresh from its original.

## Core options and automatic behaviour

### System

- **The right machine.** With **System → Machine** on *Automatic*, content
  whose name says STE (`(STE)`, `_ste_`) starts on an STE. A program that touches STE or Mega STE
  hardware on an ST without expecting it to be missing restarts on the machine
  it needs, and a notification says so. A program that needs the blitter
  restarts on an STE (a Mega ST if you have no TOS for the STE). TT and Falcon
  software is not detected: set **Machine** to *TT030* or *Falcon030* yourself.
- **Enough memory.** With **System → Memory** on *Automatic*, the ST has 1 MB
  (the TT and the Falcon, 4 MB), and a program that crashes after writing beyond it
  restarts with 2 or 4 MB (New Zealand Story needs 4 MB).
- **Machine options.** **System → Memory** includes 256 KiB and mixed-bank
  2 MiB + 128 KiB and 2.5 MiB ST configurations. **Mega STE coprocessor** fits
  a Motorola MC68881 in the optional socket.
- **PAL or NTSC.** **System → Video standard** forces 50 or 60 Hz on an ST, STE
  or Mega machine whatever the TOS says (after a restart; a state only loads
  under the standard it was made with).
- **CD audio.** Under **System → CD audio**, choose the CD drive's line out,
  the Falcon's microphone jack, or the Falcon's **Audio In**. Audio In mixes
  the CD's two channels to mono and feeds the codec's PSG selection. The
  microphone jack follows the codec's microphone selection.

### Video

- **Adaptive framing.** The picture shows the active screen, without the
  borders a game never draws in, and opens to the borders as soon as a demo
  draws there. The aspect ratio stays the same when the resolution changes.
  **Video → Framing** also offers the active area alone, the full frame, or a
  crop to 240 or 270 native ST lines. **Minimum adaptive borders** keeps a
  visible margin even before a demo opens the borders.
- **ST pixel doubling.** **Video → ST pixel doubling** can double medium
  resolution's scanlines or also double both axes in low resolution. The low
  and medium active pictures then both use 640 × 400. This is a presentation
  setting and is off by default.
- **A TV or a monitor.** In **Video → Aspect ratio**, *Monitor* shows the active
  ST image like Atari's own screens: 1.40 for the color SC1224, 1.60 for the monochrome SM124 ([B] Atari, "Atari Monitor Summary Specifications", May 14, 1986, PDF p. 2, sha256 b543f7c7…: display area 210 × 150 mm and 210 × 131 mm). *Television (automatic)* follows the emulated refresh rate.
  *PAL television* and *NTSC television* select a display shape independently of
  that rate. **CRT width** fine-tunes the monitor or television modes from
  80% to 120% while playing, including with adaptive framing.
  *Square pixels* follow the dimensions supplied by the core. *Fixed 4:3*
  keeps the same aspect through all resolutions.
- **Floppy indicators.** **Video → Floppy indicators** shows A and B in the top-right corner.
  *Activity only* shows motor (`M`), read (`R`) and write (`W`).
  *Drive status* also shows a mounted disk (`+`), an empty drive (`-`) or a
  disconnected drive (`X`). The indicators are off by default and can be
  enabled while playing.
- **Drive lights.** RetroArch's LED interface gets the lights of drives A and B.
- **Performance counters.** **Video → Performance counters** measures host time. Hold **L3** and press
  **Y** from help to view separate averages and peaks for displayed and hidden
  calls, plus the latest reset, state save and state restore times. Choose
  **Overlay and help** to see the displayed-call average during play. The
  counters are off by default.

### Media

- **MIDI.** Pick a device in RetroArch (**Settings → Audio → MIDI**). In **Media**,
  you can mute MIDI OUT at any time. Set **MIDI IN** to **Frontend (live)** for
  live input, or **Internal loopback** to connect MIDI OUT to MIDI IN inside the
  Atari and disconnect both host routes. Reload the content after changing MIDI IN.
  Internal loopback can replay from a save state with the same wiring. Live host
  input is for sessions without run-ahead, rewind or netplay.
- **Programs on floppies start by themselves.** Many game disks do not boot a
  game: you double-click it on the desktop, sometimes after a cracker's boot
  screen. When a disk holds a single game program (at its root, or alone in a
  folder), NeoST starts it from the desktop for you; a disk whose boot sector
  launches the game never reaches the desktop, so nothing starts twice
  (**Media → Start the program**).
- **Fast floppy loading.** While the floppy controller is busy with a disk,
  and no key or button is held, NeoST runs up to eight Atari frames per host
  frame. The emulation stays exact; only the waiting is shorter (a 330 KB
  program loads about twice as fast).
- **Fast boot.** From power-on until the TOS first looks at the floppy drives
  (the memory test of TOS 2.06), NeoST also runs up to eight Atari frames per
  host frame (**Media → Fast boot**).
- **Personal save floppy.** Enable it under **Media** and reload your floppy
  game. Select **Save floppy** under **Disc Control** when the game requests a
  save disk. NeoST creates a formatted 720 KiB disk and stores it in
  `saves/neost/savefloppies/`. Leave **Disk writes** on **Saved** to keep it.
- **Installed cartridge.** Put the ROM in `system/neost/cartridges/`, choose it
  under **Media**, then reload. A cartridge supplied by the content takes
  precedence over your installed selection.

### Sound

- **Sound.** **Sound** sets the volume of the YM2149 and of the STE's DMA sound
  separately, and the stereo separation of the STE (lower it for headphones).
  **Audio sample rate** offers 11.025, 16, 22.05, 32, 44.1, 48 and 96 kHz.
  Reload the content to apply it. The default is 48 kHz.
  **Output low-pass filter** and **Output high-pass filter** each have three
  cutoff frequencies and can be changed while playing.

### States and cheats

- **Exact states.** A save state weighs 2 to 4 MB with its floppies, takes
  under a millisecond on a recent computer, and replays exactly: run-ahead,
  rewind and netplay work. It also carries what a game wrote on a protected
  (STX or IPF) floppy, so a high score saved on the disk rewinds with the game.
  Files a program wrote on C: are outside the state: loading a state of the
  same session takes them back to that moment, and what it removes is first
  copied to `saves/neost/undone/` (a message says so).
- **Cheats and memory tools** see the ST-RAM at address 0, big-endian as on the
  68000, even after an automatic restart on another machine. Cheat codes write
  memory before every emulated frame: `AAAAAA:VV` (byte), `AAAAAA:VVVV` (word),
  `AAAAAA:VVVVVVVV` (long), `AAAAAA?CC:VV` (only while the byte there is `CC`),
  several codes joined by `+`, `;`, `,` or a new line. A refused code is named
  in a notification.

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

**Every button can be changed** in the core options (**Player 1 buttons** and
**Player 2 buttons**): fire, autofire (**Input → Autofire rate**), joystick up, any useful ST
key, a mouse button, the on-screen keyboard, the help screen, next or previous
disk, swapping the joystick ports, or fast-forward while held. A button left on
*Automatic* takes the game's profile if there is one, else the table above.

**Directional controls.** Assign the D-pad and each stick separately for
each of the four players. Choose joystick, mouse, cursor keys, the physical
WASD positions, numeric keypad or disabled. *Automatic* uses the game profile
or the controller's default. To assign them in an input profile, use keys
such as `p1.dpad = cursor`, `p1.left_stick = joystick` and
`p2.right_stick = keypad`.

**Mouse sensitivity.** Under **Input**, tune **Physical mouse sensitivity**
and **Gamepad mouse sensitivity** independently, or keep them linked to
**Mouse speed**. **Mouse stick dead zone** can be tuned separately from the
joystick. **Mouse stick response → Radial** keeps the stick angle and gives
diagonal moves the same speed limit as moves along one axis. Hold an assigned
**Mouse precision** or **Mouse fast** button to halve or double that pad's
mouse motion.

**On-screen keyboard.** L3, or a two-finger tap on a touch screen, opens the
ST keyboard over the picture, with the legends of your TOS's country. D-pad to
move, A or B to type (hold to keep the key down), Y Space, X Return, L sticky
Shift, R moves the keyboard to the top or the bottom, Start shows the help,
Select or L3 closes. You can also touch or click a key. While it is open the
first pad no longer moves the joystick. Holding L3 shows the help screen: the
controls in force, the machine, the TOS and the disk; **Input → Pause while
help is shown** freezes the Atari meanwhile. What you type replays exactly
under run-ahead, rewind and netplay; touches are local, so use the pad to type
in netplay.

Bind **Virtual keyboard (one key)** under **Player 1 buttons** or **Player 2
buttons** to pause while choosing a key. Confirm to type once and resume or
press Select to cancel. You can use sticky Shift before typing.
Use **Virtual keyboard minimum press** to hold short gamepad taps for more
frames. The directional repeat delay and interval can be set independently.
**Virtual keyboard legends** can follow the running TOS or use labels from
another installed ROM or built-in UK or US EmuTOS. Reload the content to
apply the choice. Choose the labels that match the key table used by the guest.

**Devices.** Each port can be set in **Quick Menu → Controls**: joystick, Atari
mouse, the STE's enhanced joypad (Jaguar pad: A/B/C, Pause, Option and the
keypad) or its paddles; players 3 and 4 can be the joysticks of the
parallel-port adapter. **Input → Joystick ports** swaps ports 0 and 1, and a
button can do it while playing. The enhanced joypad, the paddles and the
adapter have not been checked against a game yet.

**Game profiles.** A recognised game gets its own bindings and button names
(`input_profiles.txt`, built into the core). Add yours, in the same format, in
`system/neost/input_profiles.txt`; an option you set by hand always wins, and
**Input → Game input profiles** turns them all off.

The second RetroPad is joystick port 0. The keyboard and the host mouse work
too; turn on **Game Focus** (Scroll Lock) if RetroArch's hotkeys take your keys.
Help is F11 or Print Screen, Undo is F12 or End. Keys follow their position, as on a real ST:
pick the TOS of your keyboard's country (EmuTOS FR for an AZERTY keyboard) and the
letters and digits type what they show.
Disable **Input → Host mouse** if your touch overlay also sends relative mouse
events. **Input → Host keyboard** controls physical keyboard callbacks. The
virtual keyboard, gamepad bindings, GEM touch pointer and dedicated netplay
ports remain available.

**Netplay.** RetroArch's netplay sends the state of controller ports, never
typed keys. Set **Port 3 → Keyboard (for netplay)** for games played at the
keyboard and **Port 4 → Mouse (for netplay)** for the mouse; both players need
the same content and the same core options.

A player who joins takes the host's state and stays in step, even though each
keeps the floppies in their own save folder: NeoST finds its own copy of a disk
by its name. Both need the same disk image under the same file name.

A program started as C: is not in the state: its files stay on each player's
computer. Both players need the same folder. NeoST warns when the two copies of
C: were made from different contents ("this C: folder differs from the host's");
it does not see files the game saved since the copy, so the game can still
desync if one player has saves the other does not.

**Touch screens.** With **Input → Touch moves the GEM pointer** (on by default
on Android), a tap on the GEM desktop or in a GEM program puts the mouse pointer
there and clicks; a double tap opens. Games keep the relative mouse.

**Language.** The core options and the on-screen messages appear in French when
RetroArch is in French. **Video → On-screen messages** keeps only the errors.

## Shaders

The `shaders` folder carries the CRT pass of the NeoST desktop as RetroArch
slang shaders: scanlines, slight curvature, phosphor persistence, shadow mask,
glow and analog RGB cable.

1. Copy `shaders` into RetroArch's **Shaders** directory. This adds
   `shaders_slang/neost/` and `presets/NeoST/NeoST.slangp`.
2. Turn on **Settings → Video → Shaders → Video Shaders** once.

RetroArch then loads `presets/NeoST/NeoST.slangp` by itself for NeoST. It
follows the picture: the SC1224 colour monitor for colour modes, the SM124 for
monochrome. Other presets in `shaders_slang/neost`:

| Preset | Look |
|---|---|
| `neost-auto.slangp` | The monitor follows the picture (the default) |
| `neost-sc1224.slangp` | SC1224 colour monitor, dot mask and scanlines |
| `neost-sm124.slangp` | SM124 monochrome monitor, white text with a slight glow |
| `neost-peritel.slangp` | A colour TV fed RGB through a Péritel (SCART) lead |
| `neost-rf.slangp` | A PAL TV on the RF lead of an STFM: composite colour |

**`neost-rf`** encodes the picture as PAL composite and decodes it again: luma
and colour share one signal, so medium resolution goes soft, thin lines grow
colour fringes and colour is averaged over two lines by the PAL delay line. Use
it with **Aspect ratio: Television (automatic)**. Settings: `NeoST RF luma bandwidth`
(5 MHz, PAL B/G), `NeoST PAL chroma bandwidth` (1.3 MHz), `NeoST PAL delay
line`. It needs a GPU with full-precision fragment shaders. ([E] The two
bandwidths are the shader's defaults; its header cites Rec. ITU-R BT.470-6,
tables 1 and 2, which was not reread for this guide: checking them against that
text would settle it.)

**The "gl" driver (GLES on a Raspberry Pi or Android)** reads GLSL only: the
same presets come as `shaders_glsl/neost/*.glslp`, with the core preset
`presets/NeoST/NeoST.glslp`. They are generated from the slang passes and
render the same picture; they have not been tried on a real GLES device yet.

Every setting can be changed in **Quick Menu → Shaders → Shader Parameters**.
The slang shaders need the Vulkan, Metal, Direct3D 11/12 or GL core video driver.
On macOS, install RetroArch's Metal build (`brew install --cask retroarch-metal`:
the plain `retroarch` cask is Intel-only and OpenGL-only, without slang shaders)
and keep its default **Vulkan** video driver: with the **Metal** driver, RetroArch
1.22.2 runs very slowly unless the trackpad button is held, whatever the core.
The persistence counts presented frames: for a 50 Hz game on a 60 Hz screen,
turn on **Sync to Exact Content Framerate** or use a variable refresh display.

## Licence

The module uses the MIT-licensed `libretro.h` from libretro-common.
