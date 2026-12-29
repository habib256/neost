// =============================================================================
//  main_headless.cpp — NeoST sans interface : exécution déterministe + traces.
//
//  But : produire des journaux d'exécution très précis (trace d'instructions
//  façon MAME, registres, interruptions) pour diff avec une trace MAME, et
//  pouvoir tourner en CI / sans serveur graphique. Aucune dépendance GL/GLFW.
//
//  Exemples :
//    neost-headless --frames 50 --trace trace.txt
//    neost-headless --frames 50 --trace trace.txt --regs --irq
//    neost-headless --until-pc FC0030 --trace -        (trace vers stdout)
//    neost-headless --frames 50 --screenshot screen.ppm
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/Pacing.hpp"
#include "BuildInfo.hpp"       // commit + horodatage de build (--version, hello)
#include "core/Framing.hpp"   // stContentRegion (diagnostic NEOST_FRAMING_DIAG)
#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <vector>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <fstream>
#include <iterator>
#include <thread>

// Sockets du répondeur loopback de --nat-selftest (point 4).
#ifdef NEOST_WITH_NET
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif
#endif

#include "core/Machine.hpp"
#include "core/VideoGlue.hpp"   // glue::envWakeState (NEOST_WS)
#include "core/EmuFiber.hpp"
#include "core/Rewind.hpp"
#include "util/HostPath.hpp"   // chemins hôte : UNE définition d'« absolu »
#include "util/HostFile.hpp"
#include "util/ArchiveDisks.hpp"
#include "util/ConfigPath.hpp"
#include "gui/AppConfig.hpp"   // neost.cfg : UNE définition du rognage de ligne
#include "net/NetBackend.hpp"
#include "net/NatBackend.hpp"
#include "Workstation.hpp"
#include "audio/MidiInHost.hpp"   // hors NEOST_WITH_NET : utilisé sans condition (--midi-in-device)
#ifdef NEOST_WITH_NET
#include "net/HayesModem.hpp"
#include "net/MidiRing.hpp"
#include "headless/TtLan.hpp"
#endif
#include "core/Tracer.hpp"
#include "core/DebugReport.hpp"
#include "io/CartridgeKey.hpp"
#include "io/PortDevices.hpp"
#include "io/DongleTable.hpp"
#include "core/Symbols.hpp"
#include "YmDump.hpp"
#include "core/AudioMix.hpp"   // chaîne de mixage partagée (--sound-dump)
#include "util/JoyScript.hpp"  // grammaire des scripts joystick (logique pure)
#include "util/Unknowns.hpp"   // --unknowns : passages dans les chemins [F]
#include "headless/Observe.hpp" // sondes, hachages de cellule, capture PPM
#include "headless/Server.hpp"  // --server : boucle de commandes stdin/stdout
#include "core/WatchSpec.hpp"   // --watch : octet ou plage typée
#include "headless/HeatReport.hpp" // --heatmap / --heatmap-top : carte de chaleur

// Machine et consorts vivent dans l'espace global ; l'outillage récent est rangé
// sous neost::. Deux alias pour ne pas alourdir chaque appel.
namespace observe = neost::observe;
namespace server  = neost::server;

namespace {
void usage() {
    std::printf(
        "Usage: neost-headless [options] [rom]\n"
        "  --frames N        number of frames to run (default 200, ~4 s of ST time)\n"
        "  --ym-dump F       YM6 PSG registers once per video frame (no DMA or subframe effects)\n"
        "  --sound-dump F    WAV audio dump (48 kHz stereo s16): YM2149 + STE DMA + LMC,\n"
        "                    same chain as the GUI (--frames loop only)\n"
        "  --trace FILE      write the instruction trace ('-' = stdout)\n"
        "  --trace-from N    only enable the trace from frame N onwards\n"
        "  --regs            append the register state to every instruction\n"
        "  --regs030         --regs, plus the 68030 control registers at the END of the\n"
        "                    line (USP ISP MSP VBR CACR SFC DFC TC MMUSR; TT and Falcon only):\n"
        "                    the MAME-comparable prefix is unchanged\n"
        "  --irq             also trace the interrupts taken\n"
        "  --until-pc HEX    stop as soon as PC reaches this address (hex; instruction-exact,\n"
        "                    BEFORE executing it - a temporary --break without the dump).\n"
        "                    Exits with code 1 if the address is not reached\n"
        "  --break HEX       PC breakpoint (instruction-exact, repeatable): stops BEFORE\n"
        "                    executing the instruction, dumps the registers, exits\n"
        "  --symbols FILE    symbol table (nm-style .sym, a TOS $601A executable, or an ELF with DWARF lines)\n"
        "  --symbols-base HEX  relocation base added to the symbols of a TOS executable\n"
        "  --break-sym NAME  breakpoint on a symbol or FILE.c:LINE (requires --symbols; repeatable)\n"
        "  --watch SPEC      memory watchpoint, break-after, repeatable. HEX: any access to that\n"
        "                    byte; LO-HI[:r|w|rw]: a read, a write or either (default) in the\n"
        "                    range, bounds included, any size at the cost of one\n"
        "  --save-state FILE write the full state (save-state) at the end of the run\n"
        "                    (after --keys / --walk-mouse, like --screenshot)\n"
        "  --load-state FILE restore a state BEFORE running (same machine config required)\n"
        "  --save-state-test DETERMINISM self-test: run --frames → save → load → re-run,\n"
        "                    the re-serialized state AND the screen must match, then exits\n"
        "  --state-test-steps N  with --save-state-test: step N more CPU instructions before\n"
        "                    the save, so that it falls inside a frame (and inside a transfer)\n"
        "  --state-test-when WHAT  Falcon030, with --save-state-test: then keep stepping (at most\n"
        "                    20 million instructions) until WHAT is in progress: ide, scsi,\n"
        "                    sound, dsp or cdaudio (a CD drive playing audio; tt too).\n"
        "                    Fails if it never happens\n"
        "  --cpu CORE        68000 core: moira (the only one, cycle-exact)\n"
        "  --machine TYPE    profile: st, megast, ste (default), megaste, tt or falcon\n"
        "  --mono            monochrome monitor (TT: 1280x960 ECL; Falcon030: --monitor mono)\n"
        "  --monitor TYPE    Falcon030 monitor: vga (default), rgb, tv or mono\n"
        "  --falcon-output O Falcon030 sound heard: headphone (stereo, default), monitor\n"
        "                    or speaker (mono internal speaker, muted while PSG port A bit 6 is high)\n"
        "  --falcon-ext-clock HZ  Falcon030: master clock on the DSP connector (EXCLK), in Hz\n"
        "                    (e.g. 22579200 for 44.1 kHz; default: nothing plugged)\n"
        "  --falcon-mic WAV  Falcon030: play a PCM WAV (8/16-bit, mono or stereo) into the\n"
        "                    microphone jack, from power-on (default: nothing plugged, silence)\n"
        "  --falcon-audio-in WAV  Falcon030: play a PCM WAV (mono; stereo is mixed down) into\n"
        "                    \"Audio In\", mixed with the PSG before the codec (default: silence)\n"
        "  --tt-output O     TT030 sound heard: line (RCA jacks, stereo, default) or\n"
        "                    speaker (mono internal speaker, muted while PSG port A bit 6 is high)\n"
        "  --fpu [MODEL]     fit the Mega ST SFP004 card or the Mega STE MC68881 ($FFFA40, functional\n"
        "                    emulation — absent by default: Hatari-faithful \"not found\")\n"
        "                    or the Falcon030 coprocessor socket. MODEL 68881 or 68882\n"
        "                    (default) picks the TT or Falcon030 coprocessor\n"
        "  --falcon-cpu CPU  Falcon030 processor: 68030 (default), dfb1 (50 MHz), or a generic 68040 or\n"
        "                    68lc040 (not an Afterburner040 or CT60 model:\n"
        "                    bare CPU, 32-bit address space, fast RAM with --tt-ram)\n"
        "  --falcon-cpu-mhz N  CPU clock: generic 040 16/32 MHz, DFB1 50 MHz\n"
        "  --tt-ram SIZE     TT fast RAM: 0 (default), 4m or 16m (Atari boards), or any\n"
        "                    multiple of 4m up to 1024m (third-party boards); also the\n"
        "                    fast RAM at $01000000 of a Falcon030 with --falcon-cpu 68040\n"
        "  --tt-floppy TYPE  TT floppy hardware: hd (default, AJAX) or dd\n"
        "  --mem SIZE        ST-RAM: 256k, 512k (default), 1m, 2m, 2176k, 2560k, 4m, 10m (TT), 14m (Falcon)\n"
        "  --walk-mouse      after --frames, inject a mouse move + click (diagnostic)\n"
        "  --keys STR        after --frames, type STR on the keyboard (4 frames per char),\n"
        "                    then run --frames more (e.g. diag menus). Every end-of-run\n"
        "                    output (state, sound, probe, screenshot) comes after them\n"
        "  --azerty          type --keys* for a French TOS (AZERTY scancodes: A/Q, Z/W, M)\n"
        "  --key-down N C    press key C at frame N and HOLD it (make code only)\n"
        "  --key-up N C      release key C at frame N (break code only)\n"
        "  --keys-at N STR   type STR from frame N on (repeatable): 4 frames per char,\n"
        "                    extended scancodes arrows <>[], Esc =, F1-F5 !@#$%%\n"
        "  --key-hold N      frames a key stays down for --keys-at / --scancode-at (N >= 1)\n"
        "                    (default 2 = ~40 ms; raise it to match Hatari --cmd-fifo,\n"
        "                     which holds ~600 ms - otherwise the A/B is invalid)\n"
        "  --scancode-at N H raw ST scancodes (hex, comma-separated) at frame N\n"
        "                    (repeatable; reaches the numeric keypad: 0-9 =\n"
        "                     70,6d,6e,6f,6a,6b,6c,67,68,69, Enter 72, dot 71)\n"
        "  --ikbd-rom FILE   run the real keyboard processor (HD6301) from its 4 KB ROM image\n"
        "  --joy-at N VAL    set the port 1 joystick to VAL at frame N (same bits as --joy)\n"
        "                    (repeatable)\n"
        "  --joy-script N S  joystick script from frame N, one token per frame:\n"
        "                    U/D/L/R/F = direction or fire, . = neutral,\n"
        "                    [UF]/[DL] = COMBINATION (fire+direction, diagonals),\n"
        "                    [$88] = raw hex mask, TOKEN*N = repeat N times.\n"
        "                    (repeatable; while a script runs it drives port 1 every frame,\n"
        "                     so a static --joy cannot hold during that window)\n"
        "  --joy-script-file N F  same, read from file F: whitespace and # comments\n"
        "                    are ignored — long rollouts no longer fit on argv\n"
        "  --joy-script-compile F  write the COMPILED script (one mask byte per frame)\n"
        "                    to F and exit: feeds the same input to the Hatari oracle\n"
        "  --mouse-at N S    mouse script from frame N: L/R/U/D = +/-8 px, l/r/u/d = the same\n"
        "                    move with the left button held (drag), 1/2 = left/\n"
        "                    right click, 3 = both buttons, . = idle (one frame each)\n"
        "                    (repeatable)\n"
        "  --mouse-step N    displacement per L/R/U/D token (1..127, default 8)\n"
        "  --joy P1[,P0]     hold a joystick state (bits up$01 down$02 l$04 r$08 fire$80)\n"
        "  --disk FILE       mount an image in drive A (default disks/diskA.st, relative to\n"
        "                    the current directory, writes kept in RAM; drive A stays\n"
        "                    empty if it is absent)\n"
        "  --no-disk         leave drive A empty (no default floppy)\n"
        "  --disk-at N FILE  swap the disk in drive A at frame N (repeatable)\n"
        "  --diskb FILE      mount an image in drive B (second drive)\n"
        "  --drive-b on|off  connect drive B (default on). off = single-drive ST:\n"
        "                    TOS finds one drive (_nflops = 1) and asks to swap\n"
        "                    disks in A for B: (as hatari --drive-b off)\n"
        "  --fastfdc         fast FDC (delays /10) — speeds up disk access\n"
        "  --ste-pads        STE joypad ports (DB15) follow the ST joysticks\n"
        "                    (default: idle, no joypad plugged in)\n"
        "  --fdc-seed N      seed of the disk angle drawn at first spin-up (default: fixed)\n"
        "  --mfp-phase-seed N  seed of the MFP timer clock phase against the CPU clock\n"
        "                    (64 steps of 1/64 MFP cycle; 0 = default: MFP edge 0 at CPU\n"
        "                    cycle 0). On real hardware the two oscillators are free.\n"
        "  --wakestate N     ST/Mega ST video wake state 1-4 (default: NEOST_WS, else the\n"
        "                    wakestate= key of --from-cfg, else 3)\n"
        "  --quartz Q        master quartz: pal (32.084988 MHz, default), 32042\n"
        "                    (32.0424 MHz: NTSC STF, some PAL STF/Mega ST), 32216\n"
        "                    (32.215905 MHz: NTSC STE/Mega STE), or auto (from the\n"
        "                    machine and the ROM region). Changes the CPU/MFP ratio,\n"
        "                    audio and real-time pacing; cycle counts stay the same.\n"
        "                    The TT has a single 32.215905 MHz oscillator: ignored\n"
        "  --disk-ro         floppy writes stay in RAM: the host .st/.msa/.dim file\n"
        "                    (and the .wd1772 STX overlay) is never modified. The\n"
        "                    guest still reads back what it wrote — this protects the\n"
        "                    FILE, not the disk, so emulation is unchanged\n"
        "  --loopback        \"plug in\" the RS232 and MIDI OUT->IN loopback connectors\n"
        "  --reset-at N      warm reset (reset button) before frame N (repeatable)\n"
        "  --loopback-at N   same, plugged at frame N exactly (recipes with dated key\n"
        "                    injections: the automatic plug waits for the LAST injection,\n"
        "                    which can be too late for a test that starts on Return)\n"
        "  --dma-fixture     plug the Field Service DMA test box on the ACSI port\n"
        "                    (diagnostic test D; excludes a real disk on target 0)\n"
        "                    (diagnostic serial S / MIDI M tests; MIDI is unplugged by default)\n"
        "  --cart FILE       mount a cartridge ($FA0000): diagnostic Test Kit, etc.\n"
        "  --gemdos DIR      GEMDOS hard disk: map DIR onto C: (GEMDOS calls redirected\n"
        "                    to the host, Hatari-style; exclusive with --cart)\n"
        "  --gemdos-ro       with --gemdos: write-protect the drive (writes return EWRPRO,\n"
        "                    the host folder is left untouched; neost.cfg gemdos_ro=1)\n"
        "  --auto PRG        autostart PRG after boot (e.g. A:\\EMAIL.PRG; no drive = C:\\),\n"
        "                    through a virtual DESKTOP/NEWDESK/EMUDESK.INF, like Hatari --auto;\n"
        "                    TOS 1.04+ or EmuTOS; installs the GEMDOS system cartridge\n"
        "                    (exclusive with --cart). The INF base is the host folder's\n"
        "                    own INF when the program's drive holds one\n"
        "  --desk-mode HEX   Falcon030, TOS 4: Vsetmode word (e.g. 0022, 0082) written to\n"
        "                    the NVRAM boot mode AND the #E line of the --auto INF\n"
        "  --console-log FILE  with --gemdos: copy the text a program writes to the console\n"
        "                    (Cconout, Cconws, Fwrite to handle 1, Bconout to CON) into\n"
        "                    FILE, like Hatari's --tos none console; calls from ROM ignored\n"
        "  --printer FILE    Centronics printer: capture the printed bytes into FILE\n"
        "  --printer-pages DIR  Epson 9-pin printer: one PNG per printed sheet in DIR\n"
        "  --printer-model M    its model: fx80 (default), rx80, jx80, lx800, ex800, lx810,\n"
        "                       ap2000. Each accepts only the ESC/P commands it really had\n"
        "                    (page-0001.png...), the sheet in progress is ejected at exit\n"
#ifdef NEOST_WITH_NET
        "  --tt-lan LOCAL PEER  connect TT SDLC over UDP loopback ports LOCAL and PEER\n"
#endif
        "  --scsi [N:]IMG    TT or Falcon SCSI raw disk image on target N (0-6, default 0;\n"
        "                    ID 7 is the computer itself). Repeat for several targets\n"
        "  --ide IMG         Falcon IDE master: raw ATA image, bytes in drive order (a\n"
        "                    disk written by a Falcon is byte-swapped seen from a PC)\n"
        "  --ide2 IMG        Falcon IDE slave (same format)\n"
        "  --ide-order ID=O  byte order of the IDE image ID (0 master, 1 slave): auto\n"
        "                    (default: 68030 order recognised by its AHDI table), ata\n"
        "                    (drive order) or cpu (68030 order, words swapped on access)\n"
        "  --ide-cd ID=IMG   Falcon IDE unit ID (0 master, 1 slave) is an ATAPI CD-ROM\n"
        "                    drive holding the disc image: .iso (ISO 9660, 2048-byte\n"
        "                    blocks) or .cue sheet (data and audio tracks, .bin/.wav),\n"
        "                    read only; ID= alone: drive without a disc\n"
        "  --scsi-cd ID=IMG  TT or Falcon SCSI target ID (0-6) is a CD-ROM drive (same\n"
        "                    image formats); ID= alone: drive without a disc\n"
        "  --cd-audio R      where the CD drives' analog audio goes: line (default; line\n"
        "                    out mixed into the machine's line/headphone output), mic\n"
        "                    (Falcon microphone jack, through the codec ADC), audioin\n"
        "                    (Falcon \"Audio In\", mixed with the PSG before the codec), off\n"
        "  --acsi IMG        ACSI hard disk image (target 0): TOS reads the partition\n"
        "                    table and mounts C:/D:… (alias --hd; port of hdc.c).\n"
        "                    Not on the Falcon030, which has no ACSI port (--ide, --scsi)\n"
        "  --modem-port P    port of the Hayes modem: st (MFP USART, default), serial1\n"
        "                    (TT: USART of the second MFP, three wires) or modem2 (SCC\n"
        "                    channel B: Mega STE, TT, Falcon; DCD, DTR, and RI on the TT)\n"
        "  --modem           Hayes modem on the MFP USART: AT commands bridge the\n"
        "                    serial port to real TCP (ATDT host:port -> CONNECT)\n"
        "  --modem-listen [ADDR:]PORT  incoming calls: a TCP connection to PORT rings the\n"
        "                    modem (RING, RI); ATA or ATS0=n answers. ADDR 127.0.0.1\n"
        "                    (default) or 0.0.0.0; PORT 0 picks a free port\n"
        "  --ethernec        NE2000/EtherNEC on the cartridge port (loopback backend;\n"
        "                    for STinG/MiNTnet drivers — exclusive with --cart)\n"
        "  --natfeats        enable native calls (logging, timing, exit, reset, debugger)\n"
        "  --fvdi            virtual fVDI graphics (guest driver required)\n"
        "  --nova            Nova ET4000 on TT or Mega STE, excludes --fvdi\n"
        "  --hostfs DIR      HostFS on P:, read-only by default (MiNT driver required)\n"
#ifndef __EMSCRIPTEN__
        "  --hostfs-write    allow guest writes in the selected HostFS directory\n"
#endif
        "  --nf-clipboard-text TEXT  private test clipboard, no access to the desktop\n"
        "  --nf-ethernet     virtual Ethernet with built-in NAT (nfeth driver)\n"
        "  --netusbee        NetUSBee on the cartridge port: NE2000 (as EtherNEC) +\n"
        "                    ISP1160 USB host controller (exclusive with --cart)\n"
        "  --usb1 SPEC       NetUSBee port 1: none, keyboard, mouse, disk:IMAGE, disk-ro:IMAGE\n"
        "  --usb2 SPEC       NetUSBee port 2 (same choices; requires --netusbee)\n"
        "  --nat             REAL Internet for the NE2000 (--ethernec/--netusbee): user-mode\n"
        "                    Built-in NAT. The ST gets 10.0.2.15/24, gateway 10.0.2.2,\n"
        "                    DNS 10.0.2.3 (DHCP served) — needs a TCP/IP stack on the ST side\n"
        "                    (STinG + ENEC.STX). --nat-restricted = virtual services only\n"
        "  --nat-allow-loopback  allow connections to host loopback (off by default)\n"
        "  --nat-forwards F  publish TCP/UDP ports: tcp:127.0.0.1:6502:23;udp:0.0.0.0:6503:6502\n"
        "                    (also with --nf-ethernet when no NE2000 is plugged)\n"
        "  --net-allow-domains L  outbound allowlist for --nat and --modem (off by default):\n"
        "                    domains (subdomains included) or IPv4 addresses, comma-separated;\n"
        "                    other names get DNS REFUSED / NO CARRIER, other addresses are dropped\n"
        "                    --slirp/--slirp-restricted remain aliases for --nat/--nat-restricted\n"
        "  --ultrasatan      UltraSatan SD interface on the ACSI bus: 2 slots on targets\n"
        "                    N and N+1 (default 0-1), JOOKIE INQUIRY, RTC, 'US' commands\n"
        "  --ultrasatan-id N first ACSI ID of the UltraSatan (0-6, default 0)\n"
        "  --sd1 IMG, --sd2 IMG  raw image in UltraSatan slot 1 / slot 2 (--acsi IMG\n"
        "                    also lands in slot 1 when the UltraSatan sits on ID 0)\n"
        "  --midi-net H:P[:L]  MIDI ring over UDP (MIDI Maze online): send MIDI OUT to\n"
        "                    peer H:P, receive MIDI IN on local port L (default 6820)\n"
        "  --midi-in-device NAME  feed MIDI IN from a HOST device (master keyboard,\n"
        "                    groovebox...). REPEATABLE: several devices are MERGED at\n"
        "                    message boundaries, like a hardware merge box. Exact name\n"
        "                    from --midi-list. MIDI OUT routing is a GUI setting: here\n"
        "                    --midi-dump logs what the ST sends\n"
        "  --midi-in-channel N  force the PREVIOUS --midi-in-device onto channel N\n"
        "                    (1-16). Without it two keyboards both sending on channel 1\n"
        "                    are indistinguishable to the sequencer\n"
        "  --midi-in-zones SPEC  split the PREVIOUS --midi-in-device into key zones:\n"
        "                    low-high:channel[+/-semitones],... (60 = middle C,\n"
        "                    channel 0 = the device's own). E.g. 0-59:2,60-127:1+12\n"
        "  --midi-list       list the host MIDI input devices then exit\n"
        "  --dongle MODEL    Steinberg key on the cartridge port (/ROM3, $FB0000):\n"
        "                    cubase3 (red key: Cubase 3.10/Score/Audio), cubase2 (black\n"
        "                    key: Cubase 2.01, needs a 68000-exact bus pattern), auto,\n"
        "                    notator (C-Lab Notator/Creator key, EP600, $FA00EA arms it)\n"
        "  --key-log FILE    log every cartridge-key access (R3/R4/U lines, the reference\n"
        "                    trace format - docs/EXTENSIONS.md) for replay against a capture\n"
        "  --key-replay FILE replay a trace (hardware capture or --key-log) against the\n"
        "                    --dongle model and exit: 0 = identical, 1 = first mismatch shown\n"
        "  --plug PORT=DEV   device on a port (repeatable). PORT: joy0, joy1, rs232, printer,\n"
        "                    cartbutton. DEV: leaderboard, 10thframe, cricket, rugby, soccer\n"
        "                    (joystick keys), bat2, musicmaster, jeannedarc (RS-232 keys),\n"
        "                    prosound (8-bit DAC, printer), multiface, urc (cartridge button)\n"
        "  --adapter DEV     same, on the port the software probes (e.g. leaderboard->joy1)\n"
        "  --button-at N     press the Multiface/Ultimate Ripper button at frame N\n"
        "  --no-auto-dongle  do not plug keys from disks/dongles.txt for the --disk image\n"
        "  --midi-dump FILE  log every MIDI OUT byte as '<cpu cycle> <hex>' (one per\n"
        "                    line) — tools/midi_compare.py turns it into an SMF or\n"
        "                    checks it against the song a sequencer was asked to play\n"
        "  --glue-selftest   self-test of the Glue machine (borders) then exit\n"
        "  --spec512-selftest self-test of the Spectrum 512 re-render (palette/pixel) then exit\n"
        "  --bus-selftest    self-test of the bus error model (whitelist) then exit\n"
        "  --mfp-selftest    self-test of the MFP (GPIP/edges/Timer B) then exit\n"
        "  --serloop-selftest self-test of the RS232 loopback line polarity then exit\n"
        "  --msa-selftest    self-test of the .msa re-encoding (round-trip) then exit\n"
        "  --gemdos-selftest self-test of the GEMDOS hard-disk SANDBOX: mounts a temp\n"
        "                    folder and checks hostile GEMDOS names cannot escape it\n"
        "  --enec-selftest   self-test of the NE2000/EtherNEC (cartridge-port wire\n"
        "                    protocol, loopback backend) then exit\n"
        "  --usatan-selftest self-test of the UltraSatan (ACSI wire protocol: INQUIRY,\n"
        "                    ICD 'US' packets, RTC, empty slot) then exit\n"
        "  --netusbee-selftest self-test of the NetUSBee ISP1160 (cartridge-port wire\n"
        "                    protocol, chip ID, registers, ATL) + NE2000 coexistence, then exit\n"
        "  --nat-selftest    self-test through the NE2000: ARP, DHCP and\n"
        "                    a loopback UDP round-trip through the emulated NE2000 — no\n"
        "                    outbound traffic needed (NEOST_SLIRP_ONLINE=1 adds a real DNS\n"
        "                    query; NEOST_SLIRP_DNS=a.b.c.d[:port] picks the resolver), then exit\n"
        "  --serial-dump F   write the raw RS-232 serial bytes into F (NEOST-TEST verdicts)\n"
        "  --scc-dump F      write the raw bytes sent on SCC channel B into F (Mega STE;\n"
        "                    Modem 2 on the TT)\n"
        "  --scc-a-dump F    TT: bytes sent by SCC channel A while PA7 selects the\n"
        "                    Serial 2 connector (the LAN connector stays out)\n"
        "  --serial1-dump F  TT: bytes sent by the USART of the second MFP (Serial 1)\n"
        "  --from-cfg F      replay the GUI config (neost.cfg); later options override it\n"
        "                    (Falcon030: falcon_monitor=, fpu=/fpu_model=, ide=, ide2=, scsi=,\n"
        "                    ide_order=, ide2_order=, falcon_output=; TT030: tt_output=;\n"
        "                    modem: modem_port=, modem_listen=)\n"
        "  --dump-at N A L F raw dump of L bytes of RAM from $A (hex) after frame N → F (repeatable)\n"
        "  --inspect-at N V  after frame N, print debugger views to stdout (repeatable).\n"
        "                    V = comma list or 'all': cpu, mmu, fpu (68030), dsp, videl,\n"
        "                    crossbar, ide (Falcon), mfp, mfp2 (TT), scu, scc, scsi, rtc.\n"
        "                    Side-effect free, same text as the GUI 'Chips' window\n"
        "  --translate HEX   with --inspect-at ...mmu: translate this logical address\n"
        "                    through the 68030 PMMU (repeatable)\n"
        "  --dsp-break HEX   Falcon: DSP56001 breakpoint at P:HEX (repeatable): the DSP\n"
        "                    stops BEFORE that instruction, the 68030 where the DSP was\n"
        "                    last caught up (host port access, DSP slice or VBL: up to a\n"
        "                    frame later); dumps both and exits\n"
        "  --probe NAME=A:L  sample L bytes (1/2/4) at hex address A, repeatable.\n"
        "                    Side-effect free (debugger read): I/O registers read $FF\n"
        "  --rewind-test     rewind self-test: floppy media, snapshot ring, identical replay\n"
        "  --state-hash-every N  print a hash of the full machine state every N frames:\n"
        "                    the first differing line dates a loss of determinism\n"
        "  --probe-every N   emit one sample line on STDOUT every N frames:\n"
        "                    'probe frame=.. screen=<hash> [ram=<hash>] NAME=0x..'\n"
        "  --arch-hash-every N  print a CPU-core-independent hash every N frames: the machine\n"
        "                    state minus the CPU section, and the 68000 architectural state\n"
        "                    (registers, SR, prefetch, bus clock) - the CPU swap gate\n"
        "  --hash-ram A:L    add ram=<hash> over L bytes at $A (both hex): a cheap\n"
        "                    cell key for an external state-space explorer\n"
        "  --server          command loop on stdin/stdout instead of --frames:\n"
        "                    run/play/save/load/peek/observe with IN-MEMORY state\n"
        "                    slots, plus a debugger (break/watch/cont/step/regs/\n"
        "                    disasm/symbols/heat), for an external driver (see docs/SERVER.md)\n"
        "  --server-slots N  number of in-memory state slots (default 64, max 4096)\n"
        "  --screenshot PPM  dump the final framebuffer in PPM format\n"
        "  --heatmap FILE    record memory accesses from the start and write a heat map of\n"
        "                    all memory at the end, PNG if FILE ends in .png, else PPM\n"
        "                    (1024 px wide): one tile per MiB of ST-RAM and TT-RAM, then\n"
        "                    ROM | cartridge + I/O, 16-bit cells, 512 per row, address 0 at\n"
        "                    the bottom of each tile; red = written, blue = read, green = executed, amber\n"
        "                    = other bus master (blitter, DMA), mixed when combined; grey\n"
        "                    background = bits set in the word; left rails = named regions\n"
        "                    and, white, the memory the video shows\n"
        "  --heatmap-mode M  recent (default: fade over --heatmap-fade frames, dim trail of\n"
        "                    everything touched) or cumulative (log of access counts)\n"
        "  --heatmap-fade N  recent mode: fade horizon in frames, 1..1500 (default 25)\n"
        "  --heatmap-top N   print, per access type, the N most used cells on stdout:\n"
        "                    'heat: R|W|X|M $ADDR count=.. pc=$..|src=..' (implies a map;\n"
        "                    same ranking as the GUI inspector: count, then address)\n"
        "  --unknowns JSON   write the [F] unknown sites reached (NEOST_F) and their hit counts\n"
        "  --shot-every N P  dump a PPM every N frames, named P<frame>.ppm (P00060.ppm,\n"
        "                    P00120.ppm... for N=60); P<F>.ppm shows the screen after F\n"
        "                    frames, i.e. exactly what --frames F --screenshot shows.\n"
        "                    For N > 0, fails if no capture frame is reached\n"
        "  --shot-from N     only start the --shot-every dumps at frame N (P<N> onwards)\n"
        "  --version         print the build version and exit\n"
        "  rom               TOS image (default roms/etos192us.img)\n");
}

// =============================================================================
//  --enec-selftest — auto-test DÉTERMINISTE de la NE2000/EtherNEC au niveau FIL.
//  On pilote la carte EXACTEMENT comme le pilote ST : écritures registre par
//  fausses lectures ($FA0000 + reg*512 + data*2), lectures par $FB0000 + reg*512,
//  le tout à travers le VRAI plan mémoire (Bus). Backend en boucle locale : une
//  trame émise revient en réception → on la relit via Remote DMA. Aucune E/S
//  réseau. Cf. docs/EXTENSIONS.md § EtherNEC.
// =============================================================================
// =============================================================================
//  Connecteur de bouclage RS-232 : les lignes de contrôle doivent RECOPIER les
//  sorties RTS/DTR du PSG, qui sont ACTIVES BAS ([D] Hatari psg.c:223 @ f0736b24 — port A à $ff
//  au reset, « no drive selected » ; sélection lecteur testée par
//  « (PORTA & (1<<1)) == 0 », [D] psg.c:400 @ f0736b24). Le câblage vit dans une lambda de
//  Machine, donc il faut une Machine : pas testable depuis neost-selftest.
// =============================================================================
int serialLoopbackSelfTest(Machine& machine) {
    int passed = 0, failed = 0;
    auto check = [&](bool ok, const char* what) {
        std::fprintf(stderr, "[serloop-selftest] %-42s %s\n", what, ok ? "OK" : "FAIL");
        (ok ? passed : failed)++;
    };
    machine.mfp.setLoopback(true);
    auto portA = [&](uint8_t v) {
        machine.psg.write8(0xFF8800, 7); machine.psg.write8(0xFF8802, 0xC0); machine.psg.write8(0xFF8800, 14);
        machine.psg.write8(0xFF8802, v);
        return machine.bus.read8(0xFFFA01);          // GPIP : CTS=bit2, DCD=bit1 (0 = assertée)
    };
    // ⚠ Régression : la polarité était inversée (« bit != 0 » au lieu de « == 0 »).
    // Au repos ($ff) le bouclage assertait CTS/DCD, et toute bascule les faisait
    // bouger À L'ENVERS — les deux cartouches Field Service (test S) concluaient
    // « No loopback connector ».
    uint8_t g = portA(0xFF);
    check((g & 0x04) && (g & 0x02), "repos $ff : CTS et DCD inactives");
    g = portA(0xF7);
    check(!(g & 0x04) && (g & 0x02), "bit3=0 : RTS assertee -> CTS seule");
    g = portA(0xEF);
    check((g & 0x04) && !(g & 0x02), "bit4=0 : DTR assertee -> DCD seule");
    g = portA(0xE7);
    check(!(g & 0x04) && !(g & 0x02), "bit3=0 et bit4=0 : les deux assertees");
    // RI (GPIP6) suit DTR comme DCD : la cartouche Atari Field Service teste
    // « RI-DTR » (S9) et « DCD-DTR » (SA) comme le MÊME signal. Active BASSE.
    check(!(portA(0xEF) & 0x40), "bit4=0 : DTR assertee -> RI assertee aussi");
    check( (portA(0xFF) & 0x40), "repos $ff : RI desassertee");
    std::fprintf(stderr, "[serloop-selftest] %d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}

int enecSelfTest(Machine& machine) {
    int passed = 0, failed = 0;
    auto check = [&](bool ok, const char* what) {
        std::fprintf(stderr, "[enec-selftest] %-34s %s\n", what, ok ? "OK" : "FAIL");
        (ok ? passed : failed)++;
    };

    NetBackendLoop loop;
    machine.ne2000.setBackend(&loop);

    // Exclusivité clé Steinberg / EtherNEC, dans LES DEUX SENS. setDongle refusait
    // bien la clé quand le réseau est là, mais enableEtherNec ne testait pas la clé :
    // brancher la clé d'abord (ce que faisait l'auto-plug de dongles.txt, exécuté
    // avant --ethernec) laissait les DEUX décoder le port cartouche.
    check(machine.setDongle(CartridgeKey::Model::Cubase2), "cle seule : acceptee");
    check(!machine.enableEtherNec(), "EtherNEC refuse tant que la cle est la");
    check(machine.setDongle(CartridgeKey::Model::None), "cle debranchee");

    if (!machine.enableEtherNec()) { std::fprintf(stderr, "[enec-selftest] enable failed\n"); return 1; }
    check(!machine.setDongle(CartridgeKey::Model::Cubase2), "cle refusee tant que l'EtherNEC est la");

    Bus& bus = machine.bus;
    // Accès EtherNEC : tout est une LECTURE dans la fenêtre cartouche.
    auto wr = [&](uint8_t reg, uint8_t data) {
        (void)bus.read8(Ne2000::WRITE_BASE + uint32_t(reg) * 512u + uint32_t(data) * 2u);
    };
    auto rd = [&](uint8_t reg) -> uint8_t {
        return bus.read8(Ne2000::READ_BASE + uint32_t(reg) * 512u);
    };

    // Configuration standard de l'anneau : TX en pages 0x40-0x45, anneau RX
    // 0x46-0x80. (PSTART/PSTOP sont WRITE-ONLY sur le DP8390 — on ne les relit
    // pas ; le décodage registre est prouvé par le round-trip BNRY et la MAC.)
    const uint8_t kTxPage = 0x40, kRxStart = 0x46, kRxStop = 0x80;
    wr(0x00, 0x21);                  // CR : page 0, stop
    wr(0x01, kRxStart);              // PSTART
    wr(0x02, kRxStop);               // PSTOP
    wr(0x03, kRxStart);              // BNRY (dernière page LUE)

    // --- 1. Décodage registre : BNRY est lisible (round-trip) -----------------
    check(rd(0x03) == kRxStart, "register decode (BNRY round-trip)");

    // --- 1 bis. PROM d'adresse station : 32 octets à RSAR=0 (sonde ne.c) -----
    // MAC doublée en 0-11, « WW » ($57) en 28-31. Elle n'était pas modélisée : un
    // pilote qui y prend sa MAC lisait 32 zéros (MAC nulle, signature absente).
    // Une écriture Remote DMA dans la PROM doit rester sans effet (ROM).
    auto promRead = [&](uint8_t* out) {
        wr(0x08, 0); wr(0x09, 0);                     // RSAR = 0
        wr(0x0A, Ne2000::kPromSize); wr(0x0B, 0);     // RBCR = 32
        wr(0x00, 0x0A);                               // Remote Read + STA
        for (int i = 0; i < Ne2000::kPromSize; ++i) out[i] = rd(0x10);
    };
    uint8_t prom[Ne2000::kPromSize];
    promRead(prom);
    bool promOk = prom[28] == 0x57 && prom[29] == 0x57 && prom[30] == 0x57 && prom[31] == 0x57;
    for (int i = 0; i < 6; ++i)
        promOk = promOk && prom[2 * i] == Ne2000::kDefaultMac[i] && prom[2 * i + 1] == Ne2000::kDefaultMac[i];
    check(promOk, "station-address PROM (doubled MAC + WW)");
    wr(0x08, 0); wr(0x09, 0); wr(0x0A, 2); wr(0x0B, 0);
    wr(0x00, 0x12);                                   // Remote Write
    wr(0x10, 0xAA); wr(0x10, 0xAA);
    promRead(prom);
    check(prom[0] == Ne2000::kDefaultMac[0] && prom[1] == Ne2000::kDefaultMac[0],
          "station-address PROM is read-only");
    wr(0x00, 0x21);                                   // CR : page 0, stop

    // --- 2. MAC + CURR en page 1 ----------------------------------------------
    const uint8_t mac[6] = {0x02, 0x4E, 0x53, 0x54, 0x12, 0x34};
    wr(0x00, 0x61);                  // CR : page 1
    for (int i = 0; i < 6; ++i) wr(uint8_t(0x01 + i), mac[i]);
    wr(0x07, kRxStart);              // CURR = 1re page d'écriture de l'anneau
    bool macOk = true;
    for (int i = 0; i < 6; ++i) macOk = macOk && rd(uint8_t(0x01 + i)) == mac[i];
    check(macOk && rd(0x07) == kRxStart, "MAC + CURR in page 1");
    wr(0x00, 0x21);                  // retour page 0

    // --- 3. Remote DMA : écrire une trame dans la RAM NIC, la relire ----------
    // Trame Ethernet : dst=broadcast, src=MAC, type=0x0800, payload court.
    uint8_t frame[32];
    memset(frame, 0xFF, 6);          // dst broadcast
    memcpy(frame + 6, mac, 6);       // src
    frame[12] = 0x08; frame[13] = 0x00;
    for (int i = 14; i < 32; ++i) frame[i] = uint8_t(0xA0 + i);
    const uint16_t txaddr = uint16_t(kTxPage) * 256u;
    wr(0x08, uint8_t(txaddr)); wr(0x09, uint8_t(txaddr >> 8));   // RSAR
    wr(0x0A, uint8_t(sizeof frame)); wr(0x0B, 0);               // RBCR
    wr(0x00, 0x12);                  // CR : Remote Write (RD1) + STA
    for (uint8_t b : frame) wr(0x10, b);
    // Relecture par Remote Read.
    wr(0x08, uint8_t(txaddr)); wr(0x09, uint8_t(txaddr >> 8));
    wr(0x0A, uint8_t(sizeof frame)); wr(0x0B, 0);
    wr(0x00, 0x0A);                  // CR : Remote Read (RD0) + STA
    bool dmaOk = true;
    for (uint8_t b : frame) dmaOk = dmaOk && rd(0x10) == b;
    check(dmaOk, "remote DMA read-back (RAM NIC)");

    // --- 4. Transmission → backend boucle → réception dans l'anneau -----------
    wr(0x04, kTxPage);                        // TPSR = page de départ TX
    wr(0x05, uint8_t(sizeof frame)); wr(0x06, 0);   // TBCR
    // RCR : broadcast (AB) + AR — la trame de test (32 octets) est un « runt » que
    // la RTL8019AS rejette sans AR ([B] LS003.8 RCR, p. 14 ; cf. contrôle 13).
    wr(0x0C, 0x06);
    wr(0x00, 0x26);                           // CR : TXP + STA (page 0)
    machine.ne2000.poll();                    // la trame émise revient en réception
    const uint8_t isr = rd(0x07);
    check((isr & 0x02) && (isr & 0x01), "TX done + RX into ring (ISR PTX|PRX)");

    // --- 5. Lecture de l'en-tête de la trame reçue (page CURR init = kRxStart) -
    const uint16_t hdrAddr = uint16_t(kRxStart) * 256u;
    wr(0x08, uint8_t(hdrAddr)); wr(0x09, uint8_t(hdrAddr >> 8));
    wr(0x0A, 4); wr(0x0B, 0);
    wr(0x00, 0x0A);                           // Remote Read
    // ⚠ UN port, QUATRE lectures : chaque rd(0x10) fait AVANCER le Remote DMA. Il faut
    // donc une lecture par instruction. « rd(0x10) | (rd(0x10) << 8) » ne convient PAS :
    // l'ordre d'évaluation des opérandes de « | » n'est pas séquencé (C++17), si bien que
    // les deux octets de longueur pouvaient être pris à l'envers — l'auto-test lisait
    // alors 0x2400 au lieu de 36 et TOMBAIT, sur le seul choix du compilateur. Constaté :
    // vert en Release, ROUGE sur la même source compilée avec sanitizers.
    const uint8_t rsr  = rd(0x10);
    const uint8_t next = rd(0x10);
    const uint8_t lenL = rd(0x10);
    const uint8_t lenH = rd(0x10);
    const uint16_t rlen = uint16_t(lenL | (lenH << 8));
    (void)next;
    check((rsr & 0x01) && rlen == sizeof frame + 4, "RX ring packet header (status/len)");

    // --- 6. Remote DMA à cheval sur PSTOP : le pointeur repart à PSTART -------
    // [B] DP8390D § 9.0, p. 15 (cf. Ne2000::advanceRemoteDma).
    const uint16_t edge = uint16_t(kRxStop) * 256u - 2u;
    const uint8_t wrap[4] = {0x5A, 0xA5, 0x3C, 0xC3};
    wr(0x08, uint8_t(edge)); wr(0x09, uint8_t(edge >> 8));
    wr(0x0A, 4); wr(0x0B, 0);
    wr(0x00, 0x12);                           // Remote Write
    for (uint8_t b : wrap) wr(0x10, b);
    const bool rsarWrapped = rd(0x08) == uint8_t(kRxStart * 256u + 2u)
                          && rd(0x09) == uint8_t((kRxStart * 256u + 2u) >> 8);
    wr(0x08, uint8_t(edge)); wr(0x09, uint8_t(edge >> 8));
    wr(0x0A, 4); wr(0x0B, 0);
    wr(0x00, 0x0A);                           // Remote Read
    bool wrapOk = rsarWrapped;
    for (uint8_t b : wrap) wrapOk = wrapOk && rd(0x10) == b;
    check(wrapOk, "remote DMA wraps PSTOP -> PSTART");

    // --- 7. Un accès MOT n'est qu'UN cycle /ROM (2026-11-12) -------------------
    // Chaque octet rejouait l'effet de bord : un move.w au port données mangeait
    // 2 octets de Remote DMA, un move.w de CR=$26 émettait la trame deux fois.
    // L'octet impair rend $FF (D8-D15 seuls pilotés, cf. Ne2000::cartRead).
    struct CountLoop final : NetBackend {
        int sent = 0;
        std::deque<std::vector<uint8_t>> q;
        const char* name() const override { return "count"; }
        void send(const uint8_t* f, int n) override { ++sent; q.emplace_back(f, f + n); }
        bool recv(std::vector<uint8_t>& o) override {
            if (q.empty()) return false;
            o = std::move(q.front()); q.pop_front(); return true;
        }
    } cnt;
    machine.ne2000.setBackend(&cnt);
    wr(0x08, 0); wr(0x09, 0); wr(0x0A, 4); wr(0x0B, 0);
    wr(0x00, 0x0A);                                   // Remote Read de la PROM
    const uint16_t w = bus.read16(Ne2000::READ_BASE + 0x10u * 512u);
    check(w == uint16_t((Ne2000::kDefaultMac[0] << 8) | 0xFF) && rd(0x08) == 1,
          "word read of data port = 1 byte");
    wr(0x04, kTxPage); wr(0x05, uint8_t(sizeof frame)); wr(0x06, 0);
    (void)bus.read16(Ne2000::WRITE_BASE + 0x26u * 2u);   // move.w : CR <- $26 (TXP)
    check(cnt.sent == 1, "word write of CR=TXP sends once");

    // --- 8. Registres d'état de la page 0 ([B] DP8390D p. 17, 24, 26, 29) ------
    // TSR rendait TBCR0 ($20 = FU pour 32 octets), $0C-$0F rendaient RCR/TCR/DCR/IMR.
    // [B] RTL8019AS LS003.8 § 6.6.2 p. 47 : TSR lu $03 après une émission réussie (la DP8390 lit $01).
    check(rd(0x04) == 0x03 && rd(0x05) == 0, "TSR = PTX (RTL8019AS: $03), NCR = 0 after TX");
    wr(0x07, 0xFF);
    machine.ne2000.poll();                            // la trame broadcast revient
    check(rd(0x0C) == 0x21, "RSR = PRX|PHY (broadcast)");
    check(rd(0x0D) == 0 && rd(0x0E) == 0 && rd(0x0F) == 0, "tally counters read 0");

    // --- 9. Pages 2 et 3 n'écrivent plus dans la page 0 -----------------------
    const uint8_t bnry0 = rd(0x03);
    wr(0x00, 0xA2);                                   // page 2
    wr(0x03, 0x77);                                   // Remote Next Packet Pointer
    // RCR relu avec ses bits 7-6 « Always 1 » ([B] RTL8019AS LS003.8 p. 14).
    const bool p2read = rd(0x01) == kRxStart && rd(0x02) == kRxStop && rd(0x0C) == 0xC6;
    wr(0x00, 0xE2);                                   // page 3
    wr(0x03, 0x78);
    wr(0x00, 0x22);                                   // retour page 0
    check(p2read && rd(0x03) == bnry0, "page 2/3 writes leave BNRY, page 2 reads config");

    // --- 10. Carte stoppée : ni réception ni émission ([B] CR p. 19) ----------
    uint8_t bc[60] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 1, 2, 3, 4, 5, 6, 0x08, 0x06};
    wr(0x00, 0x21); wr(0x07, 0xFF);
    cnt.q.clear(); cnt.send(bc, sizeof bc); cnt.sent = 0;
    machine.ne2000.poll();
    wr(0x00, 0x25);                                   // TXP sous STP
    check(!(rd(0x07) & 0x03) && cnt.sent == 0, "stopped NIC: no RX, no TX");

    // --- 11. Filtres RCR : AB, AM + hachage MAR, MON ([B] RCR p. 25) ----------
    auto rxOne = [&](const uint8_t* f) {
        wr(0x07, 0xFF);
        cnt.send(f, 60); machine.ne2000.poll();
        return (rd(0x07) & 0x01) != 0;
    };
    wr(0x00, 0x22); wr(0x0C, 0x00);                   // started, RCR = 0
    const bool abOff = !rxOne(bc);
    wr(0x0C, 0x04);
    const bool abOn = rxOne(bc);
    check(abOff && abOn, "RCR.AB gates broadcast");
    uint8_t mc[60] = {0x01, 0x00, 0x5E, 0x00, 0x00, 0x01, 1, 2, 3, 4, 5, 6, 0x08, 0x00};
    wr(0x0C, 0x08);                                   // AM, MAR à 0 (reset)
    const bool mcHashMiss = !rxOne(mc);
    wr(0x00, 0x62);
    for (uint8_t r = 0x08; r <= 0x0F; ++r) wr(r, 0xFF);
    wr(0x00, 0x22);
    const bool mcHashHit = rxOne(mc);
    wr(0x0C, 0x00);
    const bool amOff = !rxOne(mc);
    check(mcHashMiss && mcHashHit && amOff, "RCR.AM + MAR hash gate multicast");
    wr(0x0C, 0x24);                                   // MON | AB
    const bool monNoBuf = !rxOne(bc);
    const uint8_t rsrMon = rd(0x0C);
    const uint8_t c2a = rd(0x0F), c2b = rd(0x0F);
    check(monNoBuf && (rsrMon & 0x50) == 0x50 && c2a == 1 && c2b == 0,
          "monitor mode: not buffered, CNTR2 counts");
    wr(0x0C, 0x04);

    // --- 12. Identifiants RTL8019AS et relectures de la page 2 ----------------
    // [B] RTL8019AS LS003.8 p. 10 et 16 : « P » / « p » en $0A/$0B de la page 0
    // (lus 0 avant le 2026-11-12). Page 2 : TCR bits 7-5 et DCR bit 7 « Always 1 »,
    // DCR.LAS à 1 à la mise sous tension (p. 13), le test n'écrit jamais DCR.
    const bool ids = rd(0x0A) == 0x50 && rd(0x0B) == 0x70;
    wr(0x00, 0xA2);
    const bool p2ones = rd(0x0D) == 0xE0 && rd(0x0E) == 0x84;
    wr(0x00, 0x22);
    check(ids && p2ones, "RTL8019AS ID P/p, page-2 always-1 bits");

    // --- 13. CLDA et paquets courts (AR) --------------------------------------
    // CLDA ($01/$02 de la page 0) rendait 0. Après émission : fin de la trame lue
    // (TPSR·256 + TBCR) ; après réception : en-tête écrit à CURR·256 (+4) ; un runt
    // rejeté (AR=0) ramène la DMA à CURR·256 sans rien ranger ([B] DP8390D § 7.0).
    auto clda = [&]() { const uint8_t lo = rd(0x01); const uint8_t hi = rd(0x02);
                        return uint16_t(lo | (hi << 8)); };
    auto curr = [&]() { wr(0x00, 0x62); const uint8_t c = rd(0x07); wr(0x00, 0x22); return c; };
    cnt.q.clear(); cnt.sent = 0;
    wr(0x07, 0xFF);
    wr(0x04, kTxPage); wr(0x05, uint8_t(sizeof frame)); wr(0x06, 0);
    wr(0x00, 0x26);                                   // TXP : la trame de 32 octets part
    const bool cldaTx = clda() == uint16_t(kTxPage * 256u + sizeof frame) && cnt.sent == 1;
    const uint8_t curr0 = curr();
    machine.ne2000.poll();                            // AR=0 : runt rejeté
    const bool runtDropped = !(rd(0x07) & 0x01) && curr() == curr0
                          && clda() == uint16_t(curr0 << 8);
    wr(0x0C, 0x06);                                   // AB | AR
    cnt.send(frame, sizeof frame); machine.ne2000.poll();
    const bool runtKept = (rd(0x07) & 0x01) && clda() == uint16_t((curr0 << 8) + 4);
    wr(0x0C, 0x04);
    check(cldaTx && runtDropped && runtKept, "CLDA after TX/RX, RCR.AR gates runts");

    // --- 14. Page 3 RTL8019AS ([B] LS003.8 p. 11, 16-23) ----------------------
    // Lue 0 et écritures ignorées avant le 2026-11-12. Mise sous tension : 9346CR=0,
    // CONFIG0=0 (VERID 00), CONFIG1=$80 (IRQEN), CSNSAV=0. Les CONFIG ne s'écrivent
    // qu'en mode « config write enable » (EEM=11) ; VERID écrivable = RTL8019AS.
    wr(0x00, 0xE2);                                   // page 3
    const bool p3up = rd(0x01) == 0x00 && rd(0x03) == 0x00 && rd(0x04) == 0x80
                   && rd(0x08) == 0x00;
    wr(0x04, 0x00);                                   // EEM=00 : ignoré
    const bool cfgLocked = rd(0x04) == 0x80;
    wr(0x01, 0xC0);                                   // EEM=11
    wr(0x03, 0xC0); wr(0x04, 0x00);
    const bool cfgOpen = rd(0x01) == 0xC0 && rd(0x03) == 0xC0 && rd(0x04) == 0x00;
    wr(0x02, 0x5A);
    const bool bpage = rd(0x02) == 0x5A;
    check(p3up && cfgLocked && cfgOpen && bpage, "page 3: power-up, W* only under EEM=11");
    // INTR suit la ligne choisie par IRQS (INT0 ici) si IRQEN.
    wr(0x00, 0x22); wr(0x0F, 0x01); wr(0x07, 0xFF);
    cnt.send(bc, sizeof bc); machine.ne2000.poll();   // PRX levé, masqué par IMR
    wr(0x00, 0xE2);
    const bool intrOff = rd(0x0B) == 0x00 && !machine.ne2000.irqAsserted();   // IRQEN=0
    wr(0x04, 0x80);
    const bool intrOn = rd(0x0B) == 0x01 && machine.ne2000.irqAsserted();
    wr(0x00, 0x22); wr(0x07, 0xFF); wr(0x0F, 0x00);
    check(intrOff && intrOn, "page 3: INTR and IRQ follow CONFIG1.IRQEN");
    // PWRDN : ni émission ni réception ; le port reset ne touche pas la page 3 ;
    // l'auto-load (EEM=01) recharge CONFIG1-3, remet EEM à 00 et CR à $21.
    wr(0x00, 0xE2); wr(0x06, 0x02); wr(0x04, 0x00);   // PWRDN, IRQEN=0
    wr(0x00, 0x22);
    cnt.q.clear(); cnt.sent = 0;
    cnt.send(bc, sizeof bc); cnt.sent = 0;
    machine.ne2000.poll();
    wr(0x04, kTxPage); wr(0x05, 60); wr(0x06, 0);
    wr(0x00, 0x26);
    const bool pwrdn = !(rd(0x07) & 0x01) && cnt.sent == 0;
    wr(0x1F, 0);                                      // port reset
    wr(0x00, 0xE1);
    const bool survives = rd(0x06) == 0x02 && rd(0x04) == 0x00 && rd(0x01) == 0xC0;
    wr(0x01, 0x40);                                   // auto-load
    const bool crBack = rd(0x00) == 0x21;             // CR = $21 : retour en page 0
    wr(0x00, 0xE1);
    const bool autoload = crBack && rd(0x01) == 0x00 && rd(0x04) == 0x80 && rd(0x06) == 0x00;
    check(pwrdn && survives && autoload, "page 3: PWRDN, reset port, auto-load");
    // EEM=10 (programmation de la 9346) : DMA locale et distante coupées.
    wr(0x00, 0xE1); wr(0x01, 0x80); wr(0x00, 0x21);
    wr(0x08, 0); wr(0x09, 0); wr(0x0A, 2); wr(0x0B, 0);
    wr(0x00, 0x0A);
    const uint8_t eemByte = rd(0x10);
    const bool eemDma = eemByte == 0 && rd(0x08) == 0;
    wr(0x00, 0xE1); wr(0x01, 0x00); wr(0x00, 0x21);
    check(eemDma, "9346 programming mode disables remote DMA");

    // --- 15. Diagnostics Realtek LS003.8 § 6.6.1–2, p. 44–47 -----------
    // La carte ne voit qu'un câble fictif (cnt). Le CRC témoin a été
    // calculé indépendamment avec zlib.crc32 sur les 60 premiers octets.
    cnt.q.clear(); cnt.sent = 0;
    wr(0, 0x62);
    for (int i = 0; i < 6; ++i) wr(1 + i, uint8_t(2 * i + 2));
    wr(7, kRxStart + 1);
    wr(0, 0x22);
    wr(1, kRxStart); wr(2, kRxStop); wr(3, kRxStart);
    wr(0x0C, 0); wr(0x0E, 0x40); wr(0x0F, 4);
    std::vector<uint8_t> packet(60);
    for (int i = 0; i < 60; ++i) packet[i] = uint8_t(i < 6 ? 2 * i + 2 : i);
    auto diagnostic = [&](uint8_t tcr) {
        const auto n = packet.size();
        wr(0x0D, 0); wr(0, 0x21);
        wr(8, 0); wr(9, kTxPage); wr(10, uint8_t(n)); wr(11, uint8_t(n >> 8));
        wr(0, 0x12);
        for (auto v : packet) wr(0x10, v);
        wr(4, kTxPage); wr(5, uint8_t(n)); wr(6, uint8_t(n >> 8));
        wr(0x0D, tcr); wr(7, 0xFF); wr(0, 0x26);
    };
    auto fifoIs = [&](std::initializer_list<uint8_t> expected) {
        bool ok = true;
        for (uint8_t v : expected) if (rd(6) != v) ok = false;
        return ok;
    };
    diagnostic(0x02);
    check(cnt.sent == 0 && rd(7) == 6 && rd(12) == 2 && machine.ne2000.irqAsserted(),
          "mode 1: generated FCS, RXE and PTX");
    wr(15, 0);
    check(!machine.ne2000.irqAsserted() && rd(7) == 6, "IMR masks pending RXE without clearing it");
    wr(15, 6); wr(7, 4);
    check(machine.ne2000.irqAsserted() && rd(7) == 2, "PTX holds IRQ after RXE acknowledgement");
    wr(7, 2);
    check(!machine.ne2000.irqAsserted(), "last source acknowledged releases IRQ");
    check(bus.read16(Ne2000::READ_BASE + 6 * 512) == 0x40FF && fifoIs({0,0,59}),
          "64-byte FIFO alignment, one byte per bus cycle");
    {
        std::vector<uint8_t> saved;
        auto out = StateArchive::saver(saved);
        machine.ne2000.serialize(out);
        const bool crcOk = fifoIs({0xDF,0x76,0x4A,0xBD});
        auto in = StateArchive::loader(saved.data(), saved.size());
        machine.ne2000.serialize(in);
        check(out.ok() && in.ok() && crcOk && fifoIs({0xDF,0x76,0x4A,0xBD}),
              "FIFO saved mid-read, Ethernet FCS low byte first");
    }
    const auto ringBefore = curr();
    cnt.q.push_back(packet);
    machine.ne2000.poll();
    check(curr() == ringBefore && rd(7) == 0, "mode 1 ignores cable input");
    diagnostic(0x04);
    check(cnt.sent == 0 && rd(7) == 6 && rd(12) == 2 && rd(14) == 2 && rd(14) == 0,
          "mode 2: matching address, CRC counter clears on read");
    packet.insert(packet.end(), {0xDF,0x76,0x4A,0xBD});
    diagnostic(0x05);
    check(rd(7) == 2 && rd(12) == 1 && curr() == ringBefore &&
          fifoIs({64,0,0,59,0xDF,0x76,0x4A,0xBD}), "valid software FCS: RSR.PRX without ISR.PRX");
    packet.back() ^= 1;
    diagnostic(0x05);
    check(rd(7) == 6 && rd(12) == 2 && rd(14) == 1 && fifoIs({64,0,0,59,0xDF,0x76,0x4A,0xBC}),
          "bad software FCS: RXE, original bytes retained");
    packet[0] = 4;
    diagnostic(0x03);
    check(rd(7) == 2 && rd(12) == 1 && rd(14) == 0, "address mismatch suppresses CRC error");
    packet[0] = 2;
    packet.resize(60);
    diagnostic(0x06);
    machine.ne2000.poll();
    check(cnt.sent == 1 && cnt.q.empty() && rd(4) == 3 && rd(7) == 6 && curr() == ringBefore,
          "mode 3: cable echo reaches FIFO, not SRAM");
    packet.resize(257);
    for (int i = 60; i <= 256; ++i) packet[i] = uint8_t(i);
    diagnostic(0x04);
    check(fifoIs({0,0x94,0x77,0x76,0x16,5,1,1}), "261 bytes: duplicate high count");
    packet.resize(2045);
    for (int i = 257; i < 2045; ++i) packet[i] = uint8_t(i);
    diagnostic(0x04);
    check(fifoIs({0x18,1,0,0,0xFC,0x4A,0x63,0x25}), "11-bit loopback byte count wraps");
    packet.resize(60);
    wr(14, 0x48);
    diagnostic(0x04);
    check(cnt.sent == 2 && rd(7) == 2, "DCR.LS selects normal transmission");
    cnt.q.clear();

    packet.insert(packet.end(), {0xDF,0x76,0x4A,0xBD});
    diagnostic(0x01);
    check(cnt.q.size() == 1 && cnt.q.front().size() == 60 &&
          cnt.q.front().back() == 59, "software FCS stripped at virtual cable boundary");
    cnt.q.clear();
    wr(0, 0xE2); wr(1, 0x80); wr(0, 0x22);
    wr(7, 0xFF); wr(0, 0x26);
    check(cnt.q.empty() && rd(7) == 0, "EEPROM programming blocks local TX DMA");
    wr(0, 0xE2); wr(1, 0); wr(0, 0x22);

    // [B] DP8390D p. 10–11. 250 octets + en-tête + FCS : deux octets
    // du FCS passent à PSTART, le pointeur suivant saute deux pages.
    packet.resize(250);
    for (int i = 60; i < 250; ++i) packet[i] = uint8_t(i);
    wr(0x0D, 0); wr(0x03, kRxStart + 2);
    wr(0, 0x62); wr(7, kRxStop - 1); wr(0, 0x22);
    wr(7, 0xFF);
    cnt.q.push_back(packet);
    machine.ne2000.poll();
    check(rd(7) == 1 && curr() == kRxStart + 1, "RX pages include both header and FCS");
    auto readRam = [&](uint8_t page, uint8_t offset, std::initializer_list<uint8_t> expected) {
        wr(8, offset); wr(9, page); wr(10, uint8_t(expected.size())); wr(11, 0);
        wr(0, 0x0A);
        bool ok = true;
        for (auto v : expected) if (rd(0x10) != v) ok = false;
        return ok;
    };
    check(readRam(kRxStop - 1, 0, {1, kRxStart + 1, 254, 0}) &&
          readRam(kRxStop - 1, 254, {0xB0,0x32}) && readRam(kRxStart, 0, {0x12,0xB4}),
          "RX count excludes header, FCS wraps to PSTART");
    // [B] LS003.8 p. 12–14 : épuisement, acquittement, libération.
    wr(7, 0xFF);
    cnt.q.push_back(packet);
    machine.ne2000.poll();
    check(rd(7) == 0x94 && rd(12) == 0x10 && rd(15) == 1, "overflow: RST, OVW, RXE and missed packet");
    wr(7, 0xFF);
    check(rd(7) == 0x80 && !machine.ne2000.irqAsserted(), "RST is status only, not W1C");
    wr(3, kRxStart + 3);
    check(rd(7) == 0, "advancing BNRY releases overflow reset");
    wr(0, 0x21); wr(7, 0xFF);
    const bool resetHeld = rd(7) == 0x80;
    wr(0, 0x22);
    check(resetHeld && rd(7) == 0, "STOP holds RST until START");
    // [B] DP8390D § 10.9 et § 12. L'index de groupe est 31 (six bits
    // bas du complément de zlib.crc32 sur les six octets, en ordre inverse).
    wr(0x0C, 8); wr(0, 0x62);
    for (int r = 8; r < 16; ++r) wr(r, 0);
    wr(11, 0x40); wr(0, 0x22);
    packet.assign(mc, mc + 60);
    wr(14, 0x40);
    diagnostic(0x04);
    const bool neighbor = rd(7) == 2;
    wr(0, 0x62); wr(11, 0x80); wr(0, 0x22);
    diagnostic(0x04);
    check(neighbor && rd(7) == 6 && rd(12) == 0x22, "multicast selects FB31, not FB30");
    (void)rd(14);
    for (int n = 1; n <= 193; ++n) {
        diagnostic(0x02);
        if (n == 127) check(rd(7) == 6, "CRC counter below threshold");
        if (n == 128) check(rd(7) == 0x26, "CRC counter sets CNT on bit 7");
    }
    check(rd(14) == 192 && rd(14) == 0, "CRC counter saturates at 192");

    machine.ne2000.setBackend(nullptr);

    std::fprintf(stderr, "[enec-selftest] %d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}

// =============================================================================
//  --usatan-selftest — auto-test DÉTERMINISTE de l'UltraSatan au niveau FIL : on
//  pilote $FF8604/06 comme l'outil US_CONF (marqueur ICD, paquet $20 'US…', un
//  secteur DMA) à travers le VRAI plan mémoire (Bus → Fdc → Acsi → UltraSatan),
//  plus les commandes SCSI que le TOS envoie au boot (INQUIRY, TEST UNIT READY,
//  READ CAPACITY, READ(6)) sur un slot vide puis sur un slot avec carte.
// =============================================================================
int usatanSelfTest(Machine& machine) {
    namespace fs = std::filesystem;
    int passed = 0, failed = 0;
    auto check = [&](bool ok, const char* what) {
        std::fprintf(stderr, "[usatan-selftest] %-36s %s\n", what, ok ? "OK" : "FAIL");
        (ok ? passed : failed)++;
    };

    // Carte SD synthétique pour le slot 2 : 300 secteurs, motif reconnaissable.
    std::error_code ec;
    const fs::path dir = fs::temp_directory_path(ec) / "neost-usatan-selftest";
    fs::create_directories(dir, ec);
    const fs::path sdPath = dir / "sd2.img";
    {
        std::ofstream f(sdPath, std::ios::binary | std::ios::trunc);
        std::vector<char> sec(512, 0);
        for (int s = 0; s < 300; ++s) {
            for (int i = 0; i < 512; ++i) sec[std::size_t(i)] = char((s * 7 + i) & 0xFF);
            f.write(sec.data(), 512);
        }
    }

    machine.enableUltraSatan(2);                            // IDs 2 et 3 (cas non trivial)
    const bool mounted = machine.fdc.mountAcsi(sdPath.string(), 3);
    UltraSatan::DateTime fixed; fixed.year = 2026; fixed.month = 8; fixed.day = 21;
    fixed.hour = 10; fixed.min = 30; fixed.sec = 15;
    machine.usatan.setDateTime(fixed);

    Bus& bus = machine.bus;
    constexpr uint32_t kDmaBuf = 0x8000;
    auto w16 = [&](uint32_t a, uint16_t v) { bus.write16(a, v); };
    auto setDmaAddr = [&](uint32_t addr) {
        w16(0xFF8608, uint16_t((addr >> 16) & 0xFF));
        w16(0xFF860A, uint16_t((addr >> 8) & 0xFF));
        w16(0xFF860C, uint16_t(addr & 0xFF));
    };
    // Séquence EXACTE de LongRW (outil US_CONF, dma.h) : 1er octet A1 bas, octets
    // suivants A1 haut, puis — AVANT le dernier octet — bascule du bit R/W (reset
    // DMA), compteur de secteurs = 1, dernier octet, MODE=0/$100 (transfert), et
    // lecture du statut en mode $8A/$18A. `pkt` = octets du paquet, marqueur
    // ICD compris pour les commandes de 10 octets ; le statut est RENVOYÉ.
    auto longRw = [&](int id, std::vector<uint8_t> pkt, bool write) -> uint8_t {
        setDmaAddr(kDmaBuf);
        const uint16_t wr = write ? 0x0100 : 0x0000;
        w16(0xFF8606, 0x0088);
        w16(0xFF8604, uint16_t((id << 5) | pkt[0]));
        w16(0xFF8606, 0x008A);
        for (std::size_t i = 1; i + 1 < pkt.size(); ++i) { w16(0xFF8604, pkt[i]); w16(0xFF8606, 0x008A); }
        w16(0xFF8606, uint16_t(0x0090 ^ 0x0100 ^ wr));      // bascule R/W → reset DMA
        w16(0xFF8606, uint16_t(0x0090 | wr));               // sélection compteur de secteurs
        w16(0xFF8604, 1);                                   // 1 secteur
        w16(0xFF8606, uint16_t(0x008A | wr));
        w16(0xFF8604, pkt.back());                          // dernier octet → la commande part
        w16(0xFF8606, wr);                                  // démarre le DMA
        w16(0xFF8606, uint16_t(0x008A | wr));               // endcmd : statut
        return uint8_t(bus.read16(0xFF8604) & 0xFF);
    };
    // Paquet 'US' (marqueur ICD, $20 'US', code, 3 paramètres). Un secteur DMA.
    auto sendUs = [&](int id, const char* code7, uint8_t p0, uint8_t p1, uint8_t p2, bool write) -> uint8_t {
        std::vector<uint8_t> pkt = {0x1F, 0x20, 'U', 'S', ' ', ' ', ' ', ' ', p0, p1, p2};
        for (int i = 0; i < 7 && code7[i]; ++i) pkt[std::size_t(4 + i)] = uint8_t(code7[i]);
        return longRw(id, pkt, write);
    };
    // Commande SCSI classe 0 (6 octets : opcode dans le 1er octet) ou classe 1
    // (10 octets derrière le marqueur ICD), comme le ferait un pilote.
    auto sendScsi = [&](int id, std::initializer_list<uint8_t> cdb, bool write = false) -> uint8_t {
        std::vector<uint8_t> pkt(cdb);
        if (pkt.size() > 6) pkt.insert(pkt.begin(), 0x1F);
        return longRw(id, pkt, write);
    };
    auto ramStr = [&](uint32_t at, const char* s) {
        for (std::size_t i = 0; s[i]; ++i) if (bus.ram[at + i] != uint8_t(s[i])) return false;
        return true;
    };

    // --- 1. INQUIRY des deux slots : « JOOKIE  UltraSatan », n° de slot, RMB -----
    // La RAM ne reçoit que des blocs de 16 octets ([B] ACSI/DMA Integration Guide, 1991, p. 14 et 18) et
    // le firmware ne complète pas ([C] atarijookie/us_fw1 @ 1ae221b8, scsi6.c, SCSI_Inquiry : boucle
    // jusqu'à cmd[4]) : demander 48 octets pour lire les 44 utiles.
    uint8_t st = sendScsi(2, {0x12, 0, 0, 0, 48, 0});
    check(st == 0 && ramStr(kDmaBuf + 8, "JOOKIE  UltraSatan")
          && bus.ram[kDmaBuf + 27] == '1' && bus.ram[kDmaBuf + 1] == 0x80
          && ramStr(kDmaBuf + 32, "1.20") && ramStr(kDmaBuf + 36, "01/28/14"),
          "INQUIRY slot 1 (JOOKIE/UltraSatan/RMB/date)");
    st = sendScsi(3, {0x12, 0, 0, 0, 44, 0});
    check(st == 0 && ramStr(kDmaBuf + 8, "JOOKIE  UltraSatan")
          && bus.ram[kDmaBuf + 27] == '2', "INQUIRY slot 2 (slot digit)");

    // --- 2. Slot vide : TEST UNIT READY / READ(6) → NOT READY, medium not present -
    const bool turEmpty = sendScsi(2, {0x00, 0, 0, 0, 0, 0}) == 2;
    st = sendScsi(2, {0x03, 0, 0, 0, 22, 0});                  // REQUEST SENSE étendu
    check(turEmpty && st == 0 && (bus.ram[kDmaBuf + 2] & 0x0F) == 2
          && bus.ram[kDmaBuf + 12] == 0x3A, "empty slot: NOT READY / medium not present");
    check(sendScsi(2, {0x08, 0, 0, 0, 1, 0}) == 2, "empty slot: READ(6) fails");

    // --- 3. Slot avec carte : TEST UNIT READY, READ CAPACITY, READ(6) -------------
    const bool turOk = sendScsi(3, {0x00, 0, 0, 0, 0, 0}) == 0;
    st = sendScsi(3, {0x25, 0, 0, 0, 0, 0, 0, 0, 0, 0});       // READ CAPACITY (classe 1, ICD)
    // Réponse de 8 octets, sans complément ([C] scsi_icd.c, SCSI_ReadCapacity @ 1ae221b8) : elle reste
    // dans la FIFO, et une seconde commande sans bascule du sens la pousse en RAM.
    const bool held = !(bus.ram[kDmaBuf + 2] == 1 && bus.ram[kDmaBuf + 3] == 0x2B);
    w16(0xFF8606, 0x0088); w16(0xFF8604, uint16_t((3 << 5) | 0x1F)); w16(0xFF8606, 0x008A);
    for (uint8_t b : {0x25, 0, 0, 0, 0, 0, 0, 0, 0}) { w16(0xFF8604, b); w16(0xFF8606, 0x008A); }
    w16(0xFF8604, 0); w16(0xFF8606, 0); w16(0xFF8606, 0x008A);
    const uint32_t last = (uint32_t(bus.ram[kDmaBuf]) << 24) | (uint32_t(bus.ram[kDmaBuf + 1]) << 16)
                        | (uint32_t(bus.ram[kDmaBuf + 2]) << 8) | bus.ram[kDmaBuf + 3];
    check(mounted && turOk && st == 0 && held && last == 299, "SD slot: TEST UNIT READY + READ CAPACITY");
    st = sendScsi(3, {0x08, 0, 0, 5, 1, 0});                   // READ(6) secteur 5
    bool pat = st == 0;
    for (int i = 0; pat && i < 512; ++i) pat = bus.ram[kDmaBuf + i] == uint8_t((5 * 7 + i) & 0xFF);
    check(pat, "SD slot: READ(6) sector contents");

    // --- 4. 'USCurntFW' : nom du firmware, un secteur --------------------------
    st = sendUs(2, "CurntFW", 0, 0, 0, false);
    check(st == 0 && ramStr(kDmaBuf, "UltraSatan v1.20"), "USCurntFW (firmware name)");

    // --- 5. 'USRdClRTC' : 'RTC' + {année-2000, mois, jour, h, min, s} ----------
    st = sendUs(3, "RdClRTC", 0, 0, 0, false);                 // répond sur les DEUX slots
    check(st == 0 && ramStr(kDmaBuf, "RTC") && bus.ram[kDmaBuf + 3] == 26
          && bus.ram[kDmaBuf + 4] == 8 && bus.ram[kDmaBuf + 5] == 21 && bus.ram[kDmaBuf + 6] == 10
          && bus.ram[kDmaBuf + 7] == 30 && bus.ram[kDmaBuf + 8] == 15, "USRdClRTC (deterministic clock)");

    // --- 6. 'USWrClRTC' : magie 'RTC' dans le paquet ET le secteur ---------------
    for (int i = 0; i < 512; ++i) bus.ram[kDmaBuf + i] = 0;
    bus.ram[kDmaBuf] = 'R'; bus.ram[kDmaBuf + 1] = 'T'; bus.ram[kDmaBuf + 2] = 'C';
    bus.ram[kDmaBuf + 3] = 30; bus.ram[kDmaBuf + 4] = 12; bus.ram[kDmaBuf + 5] = 31;
    bus.ram[kDmaBuf + 6] = 23; bus.ram[kDmaBuf + 7] = 59; bus.ram[kDmaBuf + 8] = 58;
    const bool wrOk = sendUs(2, "WrCl", 'R', 'T', 'C', true) == 0;
    st = sendUs(2, "RdClRTC", 0, 0, 0, false);
    check(wrOk && st == 0 && bus.ram[kDmaBuf + 3] == 30 && bus.ram[kDmaBuf + 4] == 12
          && bus.ram[kDmaBuf + 5] == 31 && bus.ram[kDmaBuf + 8] == 58, "USWrClRTC round-trip");
    check(sendUs(2, "WrCl", 0, 0, 0, true) == 2, "USWrClRTC without 'RTC' magic refused");

    // --- 7. Nom INQUIRY : 'USWrINQRN' puis INQUIRY + 'USRdINQRN' ----------------
    for (int i = 0; i < 512; ++i) bus.ram[kDmaBuf + i] = 0;
    std::memcpy(&bus.ram[kDmaBuf], "NeoST-SD  ", 10);
    const bool nmOk = sendUs(2, "WrINQRN", 0, 0, 0, true) == 0;
    st = sendScsi(3, {0x12, 0, 0, 0, 44, 0});
    const bool inqNew = st == 0 && ramStr(kDmaBuf + 16, "NeoST-SD");
    st = sendUs(3, "RdINQRN", 0, 0, 0, false);
    check(nmOk && inqNew && st == 0 && ramStr(kDmaBuf, "NeoST-SD"),
          "USWrINQRN/USRdINQRN + INQUIRY updated");
    for (int i = 0; i < 512; ++i) bus.ram[kDmaBuf + i] = 0;
    bus.ram[kDmaBuf] = 0xFF;                                   // $FF en tête = nom d'usine
    st = sendUs(2, "WrINQRN", 0, 0, 0, true);
    check(st == 0 && machine.usatan.inquiryName() == "UltraSatan", "USWrINQRN $FF restores default");

    // --- 8. Réglages : 'USWrSt' exige la magie $83 $03 $17, 'USRdSt' relit ------
    for (int i = 0; i < 512; ++i) bus.ram[kDmaBuf + i] = uint8_t(i);
    const bool noMagic = sendUs(2, "WrSt", 0, 0, 0, true) == 2;
    for (int i = 0; i < 512; ++i) bus.ram[kDmaBuf + i] = uint8_t(i);
    const bool stOk = sendUs(2, "WrSt", 0x83, 0x03, 0x17, true) == 0;
    st = sendUs(2, "RdSt", 0, 0, 0, false);
    check(noMagic && stOk && st == 0 && bus.ram[kDmaBuf + 5] == 5
          && bus.ram[kDmaBuf + 1] == 0 && bus.ram[kDmaBuf + 300] == 0, "USWrSt magic + USRdSt round-trip");

    // --- 9. Flash refusée, 'US' inconnu refusé, 'RdLog' vide ---------------------
    const bool fwRefused  = sendUs(2, "RdFW", 1, 0, 0, false) == 2;
    const bool unkRefused = sendUs(2, "Zzzz", 0, 0, 0, false) == 2;
    check(fwRefused && unkRefused && sendUs(2, "RdLog", 0, 0, 0, false) == 0,
          "RdFW/unknown refused, RdLog answers");

    // --- 10. Un paquet $20 'US' vers une cible NON UltraSatan reste rejeté ------
    machine.fdc.mountAcsi(sdPath.string(), 6);                 // cible peuplée, non UltraSatan
    st = sendUs(6, "CurntFW", 0, 0, 0, false);
    check(st == 2 && !ramStr(kDmaBuf, "UltraSatan v1.20"), "'US' packet gated to UltraSatan targets");

    machine.fdc.unmountAcsi();
    machine.disableUltraSatan();
    fs::remove(sdPath, ec);
    std::fprintf(stderr, "[usatan-selftest] %d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}

// =============================================================================
//  --netusbee-selftest — auto-test DÉTERMINISTE de l'ISP1160 du NetUSBee au niveau
//  FIL : séquences d'accès EXACTES du pilote FreeMiNT (isp116x.h — LSB latch,
//  MSB data/cmd, DATA_READ en mot 16 bits) à travers le VRAI plan mémoire, puis
//  coexistence avec la NE2000 (registres EtherNEC toujours décodés).
// =============================================================================
int netusbeeSelfTest(Machine& machine) {
    int passed = 0, failed = 0;
    auto check = [&](bool ok, const char* what) {
        std::fprintf(stderr, "[netusbee-selftest] %-36s %s\n", what, ok ? "OK" : "FAIL");
        (ok ? passed : failed)++;
    };
    NetBackendLoop loop;
    machine.ne2000.setBackend(&loop);
    if (!machine.enableNetUsbee()) { std::fprintf(stderr, "[netusbee-selftest] enable failed\n"); return 1; }

    Bus& bus = machine.bus;
    // Primitives du pilote (isp116x.h), en LECTURES MOT comme raw_readw.
    auto rawReadw = [&](uint32_t a) -> uint16_t { return bus.read16(a); };
    auto writeAddr = [&](uint8_t reg) {
        (void)rawReadw(Isp1160::LSB_WRITE + (uint32_t(reg) << 1));
        (void)rawReadw(Isp1160::MSB_CMD_WRITE);
    };
    // isp116x_raw_write_data16 / raw_read_data16 — CE SONT les primitives des
    // accès registre du pilote NetUSBee (isp116x_read/write_reg16/32 n'utilisent
    // que les variantes raw) : LSB ← octet bas, MSB ← octet haut, lecture telle quelle.
    auto writeData16 = [&](uint16_t v) {
        (void)rawReadw(Isp1160::LSB_WRITE + (uint32_t(v & 0xFF) << 1));
        (void)rawReadw(Isp1160::MSB_DATA_WRITE + ((uint32_t(v) >> 8) << 1));
    };
    auto readData16 = [&]() -> uint16_t { return rawReadw(Isp1160::DATA_READ); };
    // raw_write_data32 / raw_read_data32 (registres 32 bits, sans swap).
    auto writeData32 = [&](uint32_t v) {
        (void)rawReadw(Isp1160::LSB_WRITE + ((v & 0xFF) << 1));
        (void)rawReadw(Isp1160::MSB_DATA_WRITE + (((v >> 8) & 0xFF) << 1));
        (void)rawReadw(Isp1160::LSB_WRITE + (((v >> 16) & 0xFF) << 1));
        (void)rawReadw(Isp1160::MSB_DATA_WRITE + (((v >> 24) & 0xFF) << 1));
    };
    auto readData32 = [&]() -> uint32_t {
        const uint32_t lo = rawReadw(Isp1160::DATA_READ);
        const uint32_t hi = rawReadw(Isp1160::DATA_READ);
        return lo | (hi << 16);
    };
    auto rd16 = [&](uint8_t reg) { writeAddr(reg); return readData16(); };
    auto wr16 = [&](uint8_t reg, uint16_t v) { writeAddr(uint8_t(reg | 0x80)); writeData16(v); };
    auto rd32 = [&](uint8_t reg) { writeAddr(reg); return readData32(); };
    auto wr32 = [&](uint8_t reg, uint32_t v) { writeAddr(uint8_t(reg | 0x80)); writeData32(v); };

    // --- 1. ID de puce (isp116x_check_id) ----------------------------------------
    check((rd16(Isp1160::HCCHIPID) & 0xFF00) == 0x6100, "chip ID $61xx (ISP1160)");
    // --- 2. Scratch 16 bits : round-trip avec la convention d'octets du pilote ----
    wr16(Isp1160::HCSCRATCH, 0xA55A);
    check(rd16(Isp1160::HCSCRATCH) == 0xA55A, "HcScratch 16-bit round-trip");
    wr16(Isp1160::HCSCRATCH, 0x1234);
    check(rd16(Isp1160::HCSCRATCH) == 0x1234, "HcScratch asymmetric value (byte order)");
    // --- 3. Reset logiciel : HCSWRES $F6 + HCR auto-effacé -----------------------
    wr16(Isp1160::HCSWRES, 0x00F6);
    wr32(Isp1160::HCCMDSTAT, 1);
    // [B] ISP1160 Rev. 07 : $F6 remet tous les registres à leur valeur de reset (§ 10.5.3, p. 61),
    // dont HcHardwareConfiguration = 0028h (table 36, p. 56).
    check((rd32(Isp1160::HCCMDSTAT) & 1) == 0 && rd16(Isp1160::HCSCRATCH) == 0
          && rd16(Isp1160::HCHWCFG) == 0x0028, "sw reset: HCR self-clears, ISP registers reset");
    // Largeur du bus figée à 01 (table 37, p. 56).
    wr16(Isp1160::HCHWCFG, 0x0010);
    check(rd16(Isp1160::HCHWCFG) == 0x0008, "HcHardwareConfiguration: bus width fixed at 16 bits");
    // Hub racine en écriture seulement en USBOperational (§ 10.3, p. 47).
    wr32(Isp1160::HCRHSTATUS, 0x8000);
    wr32(Isp1160::HCRHPORT1, 0x10);
    check(rd32(Isp1160::HCRHSTATUS) == 0 && rd32(Isp1160::HCRHPORT1) == 0,
          "root hub status ignored outside USBOperational");
    // --- 4. Registres 32 bits : HcRhDescriptorA (NDP=2 figé), HcControl ----------
    wr32(Isp1160::HCRHDESCA, 0x19000000u | 0x200u | 0x1000u);
    const uint32_t desca = rd32(Isp1160::HCRHDESCA);
    check((desca & 0xFF) == 2 && (desca & 0x19001200u) == 0x19001200u, "HcRhDescriptorA 32-bit + NDP=2");
    wr32(Isp1160::HCCONTROL, 0x80);                            // USB_OPER
    check((rd32(Isp1160::HCCONTROL) & 0xC0) == 0x80, "HcControl operational");
    // --- 5. Hub racine vide : CCS=0 sur les deux ports, RHSC sur PRS ----------
    wr32(Isp1160::HCRHPORT1, 0x100);                           // SetPortPower
    const uint32_t p1 = rd32(Isp1160::HCRHPORT1);
    check((p1 & 1) == 0 && (p1 & 0x100) != 0 && (rd32(Isp1160::HCRHPORT2) & 1) == 0,
          "root hub: no device, port power");
    // HCR remet HcControl et garde le hub racine et HcScratch (table 13, p. 39).
    wr16(Isp1160::HCSCRATCH, 0x1234);
    wr32(Isp1160::HCCMDSTAT, 1);
    check(rd32(Isp1160::HCCONTROL) == 0 && rd32(Isp1160::HCRHPORT1) == p1
          && rd32(Isp1160::HCRHDESCA) == desca && rd16(Isp1160::HCSCRATCH) == 0x1234,
          "HCR: controller reset, root hub untouched");
    wr32(Isp1160::HCCONTROL, 0x80);
    // --- 6. ATL : écrire un PTD, poll → ATL_DONE, CC = DeviceNotResponding -------
    wr16(Isp1160::HCATLBUFLEN, 16);
    wr16(Isp1160::HCXFERCTR, 16);
    writeAddr(uint8_t(Isp1160::HCATLPORT | 0x80));
    // PTD : w0 Active=1, w1 MPS=8, w2 total=8 (SETUP), w3 addr 0 ; puis 8 octets
    for (uint16_t w : {uint16_t(0x0800), uint16_t(0x0008), uint16_t(0x0008), uint16_t(0x0000),
                       uint16_t(0x0680), uint16_t(0x0100), uint16_t(0x0000), uint16_t(0x0008)})
        writeData16(w);
    const bool full = (rd16(Isp1160::HCBUFSTAT) & 0x04) != 0;
    machine.isp1160.poll();
    const uint16_t bs = rd16(Isp1160::HCBUFSTAT);
    wr16(Isp1160::HCXFERCTR, 16);
    writeAddr(Isp1160::HCATLPORT);
    const uint16_t w0 = rawReadw(Isp1160::DATA_READ);          // mot 0 du PTD
    for (int i = 0; i < 7; ++i) (void)readData16();
    check(full && (bs & 0x20) && ((w0 >> 12) & 0xF) == 5 && !(w0 & 0x800),
          "ATL: done after poll, CC=5, inactive");
    // --- 7. IRQ : OPR via HcInterrupt RHSC + HWCFG INT_ENABLE --------------------
    wr32(Isp1160::HCINTENB, 0x80000040u);                      // MIE | RHSC
    wr16(Isp1160::HCuPINTENB, 0x10);                           // OPR
    wr16(Isp1160::HCHWCFG, 0x0009);                            // DBWIDTH(1) | INT_ENABLE
    wr32(Isp1160::HCRHPORT1, 0x10);                            // SetPortReset sans device → CSC → RHSC
    check(machine.isp1160.irqAsserted() && (rd32(Isp1160::HCRHPORT1) & 0x10000),
          "IRQ line on RHSC (port reset w/o device = CSC)");
    // --- 8. NE2000 toujours décodée (registres EtherNEC, page 0) ------------------
    (void)bus.read8(Ne2000::WRITE_BASE + 0u * 512u + 0x21u * 2u);   // CR = page 0, stop
    (void)bus.read8(Ne2000::WRITE_BASE + 3u * 512u + 0x46u * 2u);   // BNRY = $46
    check(bus.read8(Ne2000::READ_BASE + 3u * 512u) == 0x46, "NE2000 BNRY round-trip in NetUSBee mode");
    check(bus.read8(Ne2000::READ_BASE) == 0x21, "USB latch leaves Ethernet CR readable");
    // [B] ISP1160 Rev.05 §9.3-9.4, USB 2.0 chap.9, HID 1.11 annexe B,
    // BOT 1.0 §5-6 : transactions au FIL, y compris le FIFO IN écrit sans payload
    // (comme pack_fifo FreeMiNT), adresses et descripteurs USB little-endian.
    wr32(Isp1160::HCRHDESCA, 0x1200); // NPS, sans protection OC comme le pilote TOS
    wr16(Isp1160::HCATLBUFLEN, 4096);
    auto transfer = [&](unsigned address, unsigned ep, unsigned pid, unsigned length,
                        const std::vector<uint8_t>& payload = {}) {
        wr16(Isp1160::HCXFERCTR, uint16_t(8 + (pid == 2 ? 0 : length)));
        writeAddr(uint8_t(Isp1160::HCATLPORT | 0x80));
        writeData16(0xF800);
        writeData16(uint16_t(0x840 | (ep << 12))); // Last, MPS=64
        writeData16(uint16_t(length | (pid << 10)));
        writeData16(uint16_t(address));
        if (pid != 2) for (unsigned j = 0; j < length; j += 2)
            writeData16(uint16_t((j < payload.size() ? payload[j] : 0) |
                                ((j + 1 < payload.size() ? payload[j + 1] : 0) << 8)));
        machine.isp1160.poll();
        wr16(Isp1160::HCXFERCTR, uint16_t(8 + length));
        writeAddr(Isp1160::HCATLPORT);
        std::vector<uint8_t> result;
        for (unsigned j = 0; j < 8 + length; j += 2) {
            const uint16_t word = readData16(); result.push_back(uint8_t(word)); result.push_back(uint8_t(word >> 8));
        }
        return result;
    };
    auto success = [](const std::vector<uint8_t>& r) { return (r[1] & 0xF8) == 0; };
    auto setup = [&](unsigned addr, uint8_t type, uint8_t request, uint16_t value, uint16_t length) {
        return transfer(addr,0,0,8,{type,request,uint8_t(value),uint8_t(value >> 8),0,0,uint8_t(length),uint8_t(length >> 8)});
    };
    auto configure = [&](unsigned addr) {
        setup(0,0,5,uint16_t(addr),0); transfer(0,0,2,0); // SET_ADDRESS + status IN à l'ancienne adresse
        setup(addr,0,9,1,0); transfer(addr,0,2,0);         // SET_CONFIGURATION
    };
    auto resetPort = [&](unsigned port) {
        wr32(port ? Isp1160::HCRHPORT2 : Isp1160::HCRHPORT1,0x10);
        for (int j = 0; j < 10; ++j) machine.isp1160.poll();
    };
    check(machine.isp1160.attach(0,UsbDevice::Kind::Keyboard), "attach keyboard");
    resetPort(0);
    check((rd32(Isp1160::HCRHPORT1) & 0x113) == 0x103, "port reset completes, device enabled");
    setup(0,0x80,6,0x100,18);
    const auto descriptor = transfer(0,0,2,18);
    check(success(descriptor) && descriptor[0] == 18 && descriptor[8] == 18 && descriptor[9] == 1 && descriptor[15] == 8,
          "device descriptor through IN header-only FIFO");
    configure(3);
    setup(3,0x80,8,0,1);
    check(transfer(3,0,2,1)[8] == 1, "SET_ADDRESS status, SET_CONFIGURATION");
    transfer(3,0,1,0);
    machine.keyEvent(0x1E,true); machine.keyEvent(0x2A,true); // A + Shift
    const auto keys = transfer(3,1,2,8);
    check(success(keys) && keys[8] == 2 && keys[10] == 4, "USB keyboard modifiers and key usage");
    check((transfer(3,1,2,8)[1] & 0xF8) == 0xF8, "unchanged HID report NAKs (active PTD)");
    machine.keyEvent(0x1E,false); machine.keyEvent(0x2A,false);
    check(transfer(3,1,2,8)[10] == 0, "USB keyboard release");
    setup(3,0x80,6,0x9900,8);
    check((transfer(3,0,2,8)[1] >> 4) == 4, "unknown descriptor STALLs");
    setup(3,0x80,8,0,1);
    check(transfer(3,0,2,1)[8] == 1, "new SETUP recovers control STALL");
    transfer(3,0,1,0);

    check(machine.isp1160.attach(1,UsbDevice::Kind::Mouse), "attach mouse on second port");
    resetPort(1); configure(4);
    machine.mouseEvent(200,-150,true,false);
    const auto mouse = transfer(4,1,2,3);
    const auto remainder = transfer(4,1,2,3);
    check(success(mouse) && mouse[8] == 1 && mouse[9] == 127 && mouse[10] == 129 &&
          remainder[9] == 73 && remainder[10] == 233, "USB mouse signed motion, buttons, remainder");
    check(machine.isp1160.attach(1,UsbDevice::Kind::None) && (rd32(Isp1160::HCRHPORT2) & 0x10001) == 0x10000,
          "hot unplug clears CCS and raises CSC");

    const auto diskPath = std::filesystem::temp_directory_path() /
        ("neost-usb-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".img");
    {
        std::ofstream image(diskPath, std::ios::binary);
        std::vector<uint8_t> sectors(2048,0); sectors[512] = 0xA5; sectors[513] = 0x5A;
        image.write(reinterpret_cast<const char*>(sectors.data()), std::streamsize(sectors.size()));
    }
    check(machine.isp1160.attach(1,UsbDevice::Kind::Storage,diskPath.string()), "mount USB disk image");
    resetPort(1); configure(5);
    auto cbw = [&](std::vector<uint8_t> cdb, unsigned length, bool in) {
        std::vector<uint8_t> cb(31,0); cb[0] = 0x55; cb[1] = 0x53; cb[2] = 0x42; cb[3] = 0x43; cb[4] = 0x73;
        for (unsigned j = 0; j < 4; ++j) cb[8+j] = uint8_t(length >> (8*j));
        cb[12] = in ? 0x80 : 0; cb[14] = uint8_t(cdb.size()); std::copy(cdb.begin(), cdb.end(), cb.begin()+15);
        return transfer(5,2,1,31,cb);
    };
    cbw({0x12,0,0,0,36,0},36,true);
    const auto inquiry = transfer(5,1,2,36), csw = transfer(5,1,2,13);
    check(success(inquiry) && inquiry[8] == 0 && inquiry[9] == 0x80 && inquiry[16] == 'N' &&
          csw[8] == 0x55 && csw[11] == 0x53 && csw[12] == 0x73 && csw[20] == 0,
          "BOT INQUIRY and CSW tag/signature/status");
    cbw({0x25,0,0,0,0,0,0,0,0,0},8,true);
    const auto capacity = transfer(5,1,2,8); transfer(5,1,2,13);
    check(capacity[11] == 3 && capacity[14] == 2 && capacity[15] == 0, "READ CAPACITY: four 512-byte blocks");
    cbw({0x28,0,0,0,0,1,0,0,1,0},512,true);
    const auto sector = transfer(5,1,2,512); transfer(5,1,2,13);
    check(sector[8] == 0xA5 && sector[9] == 0x5A, "READ(10) from USB image");
    cbw({0x2A,0,0,0,0,2,0,0,1,0},512,false);
    std::vector<uint8_t> writeSector(512,0xC3);
    transfer(5,2,1,512,writeSector);
    check(transfer(5,1,2,13)[20] == 0, "WRITE(10) successful CSW");
    {
        std::ifstream image(diskPath,std::ios::binary); image.seekg(1024);
        check(image.get() == 0xC3, "USB write persisted in host image");
    }
    cbw({0x28,0,0,0,0,4,0,0,1,0},512,true);
    const auto emptyRead = transfer(5,1,2,512);
    check((emptyRead[1] >> 4) == 9 && emptyRead[0] == 0, "failed SCSI IN ends data with short packet");
    check(transfer(5,1,2,13)[20] == 1, "out-of-range LBA fails SCSI command");
    cbw({3,0,0,0,18,0},18,true);
    const auto sense = transfer(5,1,2,18); transfer(5,1,2,13);
    check(sense[10] == 5 && sense[20] == 0x21, "REQUEST SENSE reports LBA out of range");
    transfer(5,2,1,31,std::vector<uint8_t>(31,0));
    check((transfer(5,1,2,13)[1] >> 4) == 4, "invalid CBW halts BOT endpoints");
    setup(5,0x21,0xFF,0,0); transfer(5,0,2,0);
    // CLEAR_FEATURE endpoint recipient demande wIndex ; primitives explicites.
    for (uint8_t endpoint : {uint8_t(0x81),uint8_t(2)}) {
        transfer(5,0,0,8,{2,1,0,0,endpoint,0,0,0}); transfer(5,0,2,0);
    }
    cbw({0,0,0,0,0,0},0,false);
    check(transfer(5,1,2,13)[20] == 0, "BOT reset and clear-halt recovery");
    // Sauvegarde au milieu d'une réponse (image remontée, pas ouverte par l'état).
    cbw({0x28,0,0,0,0,1,0,0,1,0},512,true);
    transfer(5,1,2,64);

    // --- 9. Save-state round-trip de l'ISP1160 (registres + FIFO + USB) ----------
    {
        std::vector<uint8_t> blob;
        StateArchive out = StateArchive::saver(blob);
        machine.isp1160.serialize(out);
        Isp1160 copy;
        copy.setEnabled(true);   // même carte que la session : l'état ne change pas sa présence
        copy.attach(0,UsbDevice::Kind::Keyboard);
        copy.attach(1,UsbDevice::Kind::Storage,diskPath.string());
        StateArchive in = StateArchive::loader(blob.data(), blob.size());
        copy.serialize(in);
        std::vector<uint8_t> blob2;
        StateArchive out2 = StateArchive::saver(blob2);
        copy.serialize(out2);
        check(!blob.empty() && in.ok() && blob == blob2, "ISP1160 serialize round-trip");
    }

    check(machine.isp1160.attach(1,UsbDevice::Kind::Storage,diskPath.string(),true), "mount read-only USB image");
    resetPort(1); configure(5);
    cbw({0x2A,0,0,0,0,2,0,0,1,0},512,false); transfer(5,2,1,512,writeSector);
    check(transfer(5,1,2,13)[20] == 1, "read-only WRITE rejected");
    machine.isp1160.attach(1,UsbDevice::Kind::None);
    std::error_code removeError; std::filesystem::remove(diskPath,removeError);

    int64_t usbCycles = 0;
    machine.isp1160.setClock([&] { return usbCycles; });
    machine.isp1160.reset();
    wr32(Isp1160::HCCONTROL,0x80);
    usbCycles = neost::pacing::cpuHzInt();
    check(rd32(Isp1160::HCFMNUM) == 1000, "USB clock: 1000 frames per emulated second");
    wr32(Isp1160::HCCONTROL,0);
    usbCycles += neost::pacing::cpuHzInt();
    check(rd32(Isp1160::HCFMNUM) == 1000, "USB clock stops outside operational state");
    machine.isp1160.setClock([&machine] { return machine.sched.liveNow(); });

    machine.disableNetUsbee();
    std::fprintf(stderr, "[netusbee-selftest] %d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}

// =============================================================================
//  --nat-selftest — auto-test du NAT intégré AU NIVEAU FIL.
//
//  On pilote la NE2000 exactement comme le pilote ST (écritures par fausses
//  lectures $FA0000+reg*512+data*2, lectures $FB0000+reg*512, Remote DMA), on
//  émet une trame construite à la main, et on vérifie que NAT répond — donc
//  que TOUT le chemin ST → carte → NAT → carte → ST fonctionne :
//
//    1. ARP « qui a 10.0.2.2 ? » → réponse ARP de la passerelle ;
//    2. DHCP DISCOVER → OFFER attribuant 10.0.2.15 (adresse, masque, routeur, DNS).
//
//  AUCUN accès à Internet n'est requis : les deux réponses viennent de NAT
//  lui-même (serveur ARP/DHCP internes) — l'auto-test est donc DÉTERMINISTE et
//  utilisable en CI hors ligne, contrairement à un vrai GET HTTP.
// =============================================================================
int natSelfTest(Machine& machine) {
    int passed = 0, failed = 0;
    auto check = [&](bool ok, const char* what) {
        std::fprintf(stderr, "[nat-selftest] %-40s %s\n", what, ok ? "OK" : "FAIL");
        (ok ? passed : failed)++;
    };
    if (!NatBackend::available()) {
        std::fprintf(stderr, "[nat-selftest] Host networking disabled — test skipped\n");
        return 0;                                    // pas un échec : dépendance optionnelle
    }
    NatBackend net;
    NatBackend::Options testOptions;
    testOptions.allowHostLoopback = true; // seulement le répondeur local du test
    if (!net.open(testOptions)) {
        std::fprintf(stderr, "[nat-selftest] open: %s\n", net.lastError().c_str());
        return 1;
    }
    machine.ne2000.setBackend(&net);
    if (!machine.enableNetUsbee()) { std::fprintf(stderr, "[nat-selftest] enable failed\n"); return 1; }

    Bus& bus = machine.bus;
    auto wr = [&](uint8_t reg, uint8_t data) {
        (void)bus.read8(Ne2000::WRITE_BASE + uint32_t(reg) * 512u + uint32_t(data) * 2u);
    };
    auto rd = [&](uint8_t reg) -> uint8_t { return bus.read8(Ne2000::READ_BASE + uint32_t(reg) * 512u); };

    const uint8_t mac[6] = {0x02, 0x4E, 0x53, 0x54, 0x00, 0x01};
    const uint8_t kTxPage = 0x40, kRxStart = 0x46, kRxStop = 0x80;
    wr(0x00, 0x21); wr(0x01, kRxStart); wr(0x02, kRxStop); wr(0x03, kRxStart);
    wr(0x00, 0x61);                                   // page 1 : MAC + CURR
    for (int i = 0; i < 6; ++i) wr(uint8_t(0x01 + i), mac[i]);
    wr(0x07, kRxStart);
    wr(0x00, 0x21);
    wr(0x0C, 0x04);                                   // RCR : accepte le broadcast

    // Émet `frame` par la carte, puis laisse NAT travailler quelques tours.
    auto transmit = [&](const std::vector<uint8_t>& frame) {
        const uint16_t addr = uint16_t(kTxPage) * 256u;
        wr(0x08, uint8_t(addr)); wr(0x09, uint8_t(addr >> 8));
        wr(0x0A, uint8_t(frame.size())); wr(0x0B, uint8_t(frame.size() >> 8));
        wr(0x00, 0x12);                               // Remote Write
        for (uint8_t b : frame) wr(0x10, b);
        wr(0x04, kTxPage);
        wr(0x05, uint8_t(frame.size())); wr(0x06, uint8_t(frame.size() >> 8));
        wr(0x00, 0x26);                               // TXP + STA
        for (int i = 0; i < 200; ++i) machine.ne2000.poll();
    };
    // Relit la trame déposée dans l'anneau à la page `page` (en-tête 4 octets).
    auto readRing = [&](uint8_t page, std::vector<uint8_t>& out) -> bool {
        const uint16_t hdr = uint16_t(page) * 256u;
        wr(0x08, uint8_t(hdr)); wr(0x09, uint8_t(hdr >> 8));
        wr(0x0A, 4); wr(0x0B, 0);
        wr(0x00, 0x0A);                               // Remote Read
        const uint8_t rsr = rd(0x10); const uint8_t next = rd(0x10);
        const uint8_t lo = rd(0x10);  const uint8_t hi = rd(0x10);
        (void)next;
        const int len = int(lo | (hi << 8)) - 4;      // l'en-tête compte dans la longueur
        if (!(rsr & 0x01) || len <= 0 || len > 1600) return false;
        wr(0x08, uint8_t(hdr + 4)); wr(0x09, uint8_t((hdr + 4) >> 8));
        wr(0x0A, uint8_t(len)); wr(0x0B, uint8_t(len >> 8));
        wr(0x00, 0x0A);
        out.clear();
        for (int i = 0; i < len; ++i) out.push_back(rd(0x10));
        return true;
    };

    // --- 1. ARP : « qui a 10.0.2.2 ? » ---------------------------------------
    std::vector<uint8_t> arp = {
        0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,                // dst broadcast
        mac[0],mac[1],mac[2],mac[3],mac[4],mac[5],    // src
        0x08,0x06,                                    // EtherType ARP
        0x00,0x01, 0x08,0x00, 0x06,0x04, 0x00,0x01,   // Ethernet/IPv4, requête
        mac[0],mac[1],mac[2],mac[3],mac[4],mac[5],    // expéditeur MAC
        10,0,2,15,                                    // expéditeur IP
        0,0,0,0,0,0,                                  // cible MAC (inconnue)
        10,0,2,2,                                     // cible IP = passerelle
    };
    arp.resize(60, 0);                                // padding Ethernet minimal
    transmit(arp);
    std::vector<uint8_t> reply;
    const bool gotArp = readRing(kRxStart, reply);
    const bool arpOk = gotArp && reply.size() >= 42
                    && reply[12] == 0x08 && reply[13] == 0x06        // ARP
                    && reply[20] == 0x00 && reply[21] == 0x02        // opcode = réponse
                    && reply[28] == 10 && reply[29] == 0 && reply[30] == 2 && reply[31] == 2;
    check(arpOk, "ARP: la passerelle 10.0.2.2 repond");

    // --- 2. DHCP DISCOVER → OFFER --------------------------------------------
    // Trame complète construite à la main : Ethernet + IPv4 + UDP + BOOTP/DHCP.
    std::vector<uint8_t> dhcp;
    auto put  = [&](std::initializer_list<uint8_t> b) { for (uint8_t x : b) dhcp.push_back(x); };
    auto put16 = [&](uint16_t v) { dhcp.push_back(uint8_t(v >> 8)); dhcp.push_back(uint8_t(v)); };
    put({0xFF,0xFF,0xFF,0xFF,0xFF,0xFF});
    put({mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]});
    put({0x08,0x00});                                  // IPv4
    const std::size_t ipOff = dhcp.size();
    put({0x45,0x00}); put16(0);                        // ver/IHL, TOS, longueur (patchée)
    put16(0); put16(0);                                // id, flags
    put({0x40,0x11}); put16(0);                        // TTL, UDP, somme (0 = tolérée)
    put({0,0,0,0});                                    // src 0.0.0.0
    put({255,255,255,255});                            // dst broadcast
    const std::size_t udpOff = dhcp.size();
    put16(68); put16(67); put16(0); put16(0);          // ports client/serveur, longueur, somme
    const std::size_t bootpOff = dhcp.size();
    put({0x01,0x01,0x06,0x00});                        // BOOTREQUEST, Ethernet, hlen 6
    put({0x12,0x34,0x56,0x78});                        // xid
    put16(0); put16(0);                                // secs, flags
    for (int i = 0; i < 16; ++i) dhcp.push_back(0);    // ciaddr/yiaddr/siaddr/giaddr
    put({mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]});
    for (int i = 0; i < 10; ++i) dhcp.push_back(0);    // reste de chaddr
    for (int i = 0; i < 192; ++i) dhcp.push_back(0);   // sname + file
    put({0x63,0x82,0x53,0x63});                        // cookie magique DHCP
    put({53,1,1});                                     // option 53 : DISCOVER
    put({55,3,1,3,6});                                 // option 55 : masque, routeur, DNS
    dhcp.push_back(0xFF);                              // fin des options
    // Longueurs : UDP puis IPv4 (le tout après le padding minimal).
    const uint16_t udpLen = uint16_t(dhcp.size() - udpOff);
    dhcp[udpOff + 4] = uint8_t(udpLen >> 8); dhcp[udpOff + 5] = uint8_t(udpLen);
    const uint16_t ipLen = uint16_t(dhcp.size() - ipOff);
    dhcp[ipOff + 2] = uint8_t(ipLen >> 8); dhcp[ipOff + 3] = uint8_t(ipLen);
    // Somme de contrôle IPv4 (obligatoire, NAT la vérifie).
    uint32_t sum = 0;
    for (std::size_t i = ipOff; i < ipOff + 20; i += 2)
        sum += (uint32_t(dhcp[i]) << 8) | dhcp[i + 1];
    while (sum >> 16) sum = (sum & 0xFFFF) + (sum >> 16);
    const uint16_t ck = uint16_t(~sum);
    dhcp[ipOff + 10] = uint8_t(ck >> 8); dhcp[ipOff + 11] = uint8_t(ck);
    (void)bootpOff;
    transmit(dhcp);
    // La réponse arrive à la page suivante : l'ARP a consommé la première.
    const uint8_t nextPage = uint8_t(kRxStart + 1);
    std::vector<uint8_t> off;
    bool gotOffer = readRing(nextPage, off);
    if (!gotOffer) gotOffer = readRing(kRxStart, off);       // si l'ARP n'avait rien laissé
    // yiaddr (adresse offerte) est à l'octet 16 du BOOTP = 14 (Eth) + 20 (IP) + 8 (UDP) + 16.
    const std::size_t yi = 14 + 20 + 8 + 16;
    const bool dhcpOk = gotOffer && off.size() > yi + 4
                     && off[yi] == 10 && off[yi + 1] == 0 && off[yi + 2] == 2 && off[yi + 3] == 15;
    check(dhcpOk, "DHCP: OFFER attribue 10.0.2.15");

    // --- 3. Les compteurs voient passer le trafic ------------------------------
    check(net.txFrames() >= 2 && net.rxFrames() >= 1, "compteurs TX/RX du backend");

    // --- Requête DNS + boucle d'attente, partagées par les points 4 et 5 --------
    // MAC de la passerelle, apprise de la réponse ARP (octets 22-27).
    uint8_t gw[6] = {0x52,0x55,0x0A,0x00,0x02,0x02};
    if (arpOk && reply.size() >= 28) std::memcpy(gw, reply.data() + 22, 6);
    // Trame complète Ethernet+IPv4+UDP+DNS « A theoldnet.com » vers ip:port.
    // Le xid distingue les réponses des points 4 et 5 : BNRY n'avance jamais ici,
    // la réponse loopback RESTE dans l'anneau — sans discriminant, le point 5 la
    // relirait et rendrait un faux vert.
    auto buildDns = [&](const uint8_t ip[4], uint16_t port, uint16_t xid) {
        std::vector<uint8_t> dns;
        auto d  = [&](std::initializer_list<uint8_t> b) { for (uint8_t x : b) dns.push_back(x); };
        auto d16 = [&](uint16_t v) { dns.push_back(uint8_t(v >> 8)); dns.push_back(uint8_t(v)); };
        d({gw[0],gw[1],gw[2],gw[3],gw[4],gw[5]});
        d({mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]});
        d({0x08,0x00});
        const std::size_t ip2 = dns.size();
        d({0x45,0x00}); d16(0); d16(0x1234); d16(0);
        d({0x40,0x11}); d16(0);
        d({10,0,2,15}); d({ip[0],ip[1],ip[2],ip[3]});
        const std::size_t udp2 = dns.size();
        d16(5300); d16(port); d16(0); d16(0);
        d16(xid); d16(0x0100); d16(1); d16(0); d16(0); d16(0);      // en-tête DNS
        for (const char* lbl : {"theoldnet", "com"}) {              // question, en labels
            dns.push_back(uint8_t(std::strlen(lbl)));
            for (const char* c = lbl; *c; ++c) dns.push_back(uint8_t(*c));
        }
        dns.push_back(0); d16(1); d16(1);                            // A, IN
        const uint16_t ul = uint16_t(dns.size() - udp2);
        dns[udp2 + 4] = uint8_t(ul >> 8); dns[udp2 + 5] = uint8_t(ul);
        const uint16_t il = uint16_t(dns.size() - ip2);
        dns[ip2 + 2] = uint8_t(il >> 8); dns[ip2 + 3] = uint8_t(il);
        uint32_t s2 = 0;
        for (std::size_t i = ip2; i < ip2 + 20; i += 2) s2 += (uint32_t(dns[i]) << 8) | dns[i + 1];
        while (s2 >> 16) s2 = (s2 & 0xFFFF) + (s2 >> 16);
        const uint16_t c2 = uint16_t(~s2);
        dns[ip2 + 10] = uint8_t(c2 >> 8); dns[ip2 + 11] = uint8_t(c2);
        if (std::getenv("NEOST_SLIRP_TRACE")) {
            std::fprintf(stderr, "[nat-selftest] trame DNS (%zu o) : ", dns.size());
            for (uint8_t b : dns) std::fprintf(stderr, "%02x", b);
            std::fprintf(stderr, "\n");
        }
        return dns;
    };
    // Scrute l'anneau jusqu'à lire une réponse DNS portant `xid` (ancount >= 1) ;
    // `service` est appelé à chaque tour (répondeur local du point 4).
    // ⚠ Attendre du TEMPS RÉEL, pas des tours de boucle : un aller-retour DNS
    // prend des dizaines de MILLISECONDES, alors que des poll() non bloquants
    // s'exécutent en microsecondes — la première version concluait « pas de
    // réponse » avant même que le paquet n'ait quitté la machine.
    auto awaitDnsAnswer = [&](uint16_t xid, int iters, const std::function<void()>& service) {
        for (int i = 0; i < iters; ++i) {
            machine.ne2000.poll();
            if (service) service();
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            // On balaie l'anneau : la réponse peut atterrir sur n'importe quelle page.
            for (uint8_t pg = kRxStart; pg < kRxStop; ++pg) {
                std::vector<uint8_t> r;
                if (!readRing(pg, r) || r.size() < 28) continue;
                // ⚠ NAT nous ARPe AVANT de livrer : il lui faut la MAC de 10.0.2.15.
                // Sur un vrai ST c'est la pile TCP/IP (STinG) qui répond ; ici c'est à
                // l'auto-test de le faire, sinon la réponse DNS n'est jamais remise et
                // le test conclut à tort « rien ne revient » (diagnostiqué le 2026-08-22).
                if (r[12] == 0x08 && r[13] == 0x06 && r.size() >= 42
                    && r[20] == 0x00 && r[21] == 0x01                       // requête ARP
                    && r[38] == 10 && r[39] == 0 && r[40] == 2 && r[41] == 15) {
                    std::vector<uint8_t> ar(r.begin() + 22, r.begin() + 28); // MAC du demandeur
                    std::vector<uint8_t> rep;
                    rep.insert(rep.end(), ar.begin(), ar.end());             // dst = demandeur
                    rep.insert(rep.end(), mac, mac + 6);                     // src = nous
                    for (uint8_t b : {0x08,0x06, 0x00,0x01, 0x08,0x00, 0x06,0x04, 0x00,0x02})
                        rep.push_back(b);                                    // ARP, RÉPONSE
                    rep.insert(rep.end(), mac, mac + 6);
                    for (uint8_t b : {10,0,2,15}) rep.push_back(b);          // nous
                    rep.insert(rep.end(), ar.begin(), ar.end());
                    rep.insert(rep.end(), r.begin() + 28, r.begin() + 32);   // IP du demandeur
                    rep.resize(60, 0);
                    transmit(rep);
                    continue;
                }
                if (r.size() < 14 + 20 + 8 + 12) continue;
                if (r[12] != 0x08 || r[13] != 0x00 || r[23] != 0x11) continue;  // IPv4/UDP
                const std::size_t h = 14 + 20 + 8;
                if (r[h] != uint8_t(xid >> 8) || r[h + 1] != uint8_t(xid)) continue;
                if (((r[h + 6] << 8) | r[h + 7]) >= 1) return true;             // ancount
            }
        }
        return false;
    };

#ifdef NEOST_WITH_NET
    // --- 4. BOUCLE RETOUR loopback : une VRAIE socket hôte, aller-retour --------
    // Les points 1-2 sont servis par NAT en interne : aucun octet n'y traverse
    // de socket hôte. Ici, un répondeur UDP local éphémère joue le résolveur, visé
    // À TRAVERS le NAT (10.0.2.2:port → 127.0.0.1:port) : la requête sort par une
    // socket hôte et la réponse refait tout le chemin inverse (socket → NAT →
    // ARP → anneau RX). Déterministe et HORS LIGNE — donc CI-compatible — et
    // insensible aux filtres applicatifs : Little Snitch ne filtre pas le
    // loopback, alors qu'il jette silencieusement l'UDP externe des binaires non
    // signés (c'est LUI qui faisait échouer la « sortie réelle » sur le poste de
    // dev — diagnostic du 2026-08-27, sendto() OK mais poll() à jamais muet).
    {
#ifdef _WIN32
        WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);    // idempotent, jamais défait ici
        SOCKET resp = ::socket(AF_INET, SOCK_DGRAM, 0);
        const bool respOk = resp != INVALID_SOCKET;
#else
        int resp = ::socket(AF_INET, SOCK_DGRAM, 0);
        const bool respOk = resp >= 0;
#endif
        bool loopOk = false;
        sockaddr_in in{};
        in.sin_family = AF_INET;
        in.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        in.sin_port = 0;                                   // port éphémère
        #ifdef _WIN32
        int sl = sizeof in;
#else
        socklen_t sl = sizeof in;
#endif
        if (respOk && ::bind(resp, reinterpret_cast<sockaddr*>(&in), sizeof in) == 0
                   && ::getsockname(resp, reinterpret_cast<sockaddr*>(&in), &sl) == 0) {
#ifdef _WIN32
            u_long nb = 1; ioctlsocket(resp, FIONBIO, &nb);
#else
            ::fcntl(resp, F_SETFL, O_NONBLOCK);
#endif
            const uint8_t vhost[4] = {10, 0, 2, 2};
            transmit(buildDns(vhost, ntohs(in.sin_port), 0xB00C));
            auto service = [&]() {
                uint8_t q[512]; sockaddr_in peer{}; decltype(sl) pl = sizeof peer;
                const long n = long(::recvfrom(resp, reinterpret_cast<char*>(q), sizeof q, 0,
                                               reinterpret_cast<sockaddr*>(&peer), &pl));
                if (n < 12) return;
                // Réponse minimale : xid et question recopiés, QR=1, ancount=1,
                // une RR A bidon (nom compressé → offset 12 de l'en-tête).
                std::vector<uint8_t> a(q, q + n);
                a[2] = 0x81; a[3] = 0x80; a[6] = 0x00; a[7] = 0x01;
                for (uint8_t b : {0xC0,0x0C, 0x00,0x01, 0x00,0x01, 0x00,0x00,0x00,0x3C,
                                  0x00,0x04, 0x01,0x02,0x03,0x04})
                    a.push_back(b);
                ::sendto(resp, reinterpret_cast<const char*>(a.data()), int(a.size()), 0,
                         reinterpret_cast<sockaddr*>(&peer), pl);
            };
            loopOk = awaitDnsAnswer(0xB00C, 300, service);
        }
#ifdef _WIN32
        if (respOk) closesocket(resp);
#else
        if (respOk) ::close(resp);
#endif
        check(loopOk, "BOUCLE RETOUR: reponse UDP loopback via NAT");
    }
#endif // NEOST_WITH_NAT

    // --- 5. SORTIE RÉELLE (opt-in) : requête DNS vers l'extérieur ---------------
    // Hors CI par défaut : les auto-tests du projet ne doivent JAMAIS dépendre du
    // réseau (règle de tools/run_all.py). NEOST_SLIRP_ONLINE=1 l'active pour
    // vérifier une vraie installation — c'est le seul contrôle qui prouve que les
    // paquets QUITTENT la machine. ⚠ Un pare-feu applicatif (Little Snitch…) peut
    // le faire échouer alors que NeoST est correct : le point 4 tranche.
    if (std::getenv("NEOST_SLIRP_ONLINE")) {
        // Cible du DNS : par défaut le relais interne de NAT (10.0.2.3), qui
        // réexpédie vers le résolveur de l'hôte. NEOST_SLIRP_DNS=a.b.c.d[:port]
        // vise un résolveur PUBLIC à la place — utile pour distinguer « le relais
        // ne marche pas » de « rien ne sort du tout ».
        uint8_t dnsIp[4] = {10, 0, 2, 3};
        unsigned dnsPort = 53;
        if (const char* e = std::getenv("NEOST_SLIRP_DNS")) {
            unsigned a, b, c2, d2, p2;
            const int n = std::sscanf(e, "%u.%u.%u.%u:%u", &a, &b, &c2, &d2, &p2);
            if (n >= 4)
                { dnsIp[0] = uint8_t(a); dnsIp[1] = uint8_t(b); dnsIp[2] = uint8_t(c2); dnsIp[3] = uint8_t(d2); }
            if (n == 5 && p2 > 0 && p2 < 65536) dnsPort = p2;
        }
        transmit(buildDns(dnsIp, uint16_t(dnsPort), 0xBEEF));
        check(awaitDnsAnswer(0xBEEF, 300, nullptr), "SORTIE REELLE : DNS resout theoldnet.com");
    } else {
        std::fprintf(stderr, "[nat-selftest] (sortie reelle non testee — NEOST_SLIRP_ONLINE=1 pour l'activer)\n");
    }

    machine.disableNetUsbee();
    net.close();
    std::fprintf(stderr, "[nat-selftest] %d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}


// --azerty : les TOS français lisent un clavier AZERTY ; A/Q, Z/W et M n'ont pas le même
// scancode qu'en QWERTY. Sans ce drapeau, « M » tapé dans un sélecteur de fichier GEM
// arrive en virgule et disparaît du nom (observé avec tos104fr + Cubase Lite).
bool g_azerty = false;

uint8_t stScancode(char c) {
    if (g_azerty) {
        switch (c) {
            case 'a': case 'A': return 0x10;   // position Q QWERTY
            case 'q': case 'Q': return 0x1E;   // position A QWERTY
            case 'z': case 'Z': return 0x11;   // position W QWERTY
            case 'w': case 'W': return 0x2C;   // position Z QWERTY
            case 'm': case 'M': return 0x27;   // position ; QWERTY
            default: break;
        }
    }
    switch (c) {
        case '1': return 0x02; case '2': return 0x03;
        case '3': return 0x04; case '4': return 0x05;
        case '5': return 0x06; case '6': return 0x07;
        case '7': return 0x08; case '8': return 0x09;
        case '9': return 0x0A; case '0': return 0x0B;
        case '\n': case '\r': return 0x1C;
        case 'a': case 'A': return 0x1E;
        case 's': case 'S': return 0x1F;
        case 'd': case 'D': return 0x20;
        case 'f': case 'F': return 0x21;
        case 'g': case 'G': return 0x22;
        case 'h': case 'H': return 0x23;
        case 'j': case 'J': return 0x24;
        case 'k': case 'K': return 0x25;
        case 'l': case 'L': return 0x26;
        case 'z': case 'Z': return 0x2C;
        case 'x': case 'X': return 0x2D;
        case 'c': case 'C': return 0x2E;
        case 'v': case 'V': return 0x2F;
        case 'b': case 'B': return 0x30;
        case 'n': case 'N': return 0x31;
        case 'm': case 'M': return 0x32;
        case ' ': return 0x39;
        // Touches spéciales pour piloter des menus (scancodes ST) : flèches, Esc,
        // F1-F3, Tab, Backspace, Delete. Conventions ASCII libres choisies ici.
        case '<': return 0x48;   // flèche HAUT
        case '>': return 0x50;   // flèche BAS
        case '[': return 0x4B;   // flèche GAUCHE
        case ']': return 0x4D;   // flèche DROITE
        case '=': return 0x01;   // Esc
        case '!': return 0x3B;   // F1
        case '@': return 0x3C;   // F2
        case '#': return 0x3D;   // F3
        case '$': return 0x3E;   // F4
        case '%': return 0x3F;   // F5
        case '|': return 0x72;   // Enter du PAVÉ NUMÉRIQUE (≠ Return) : Play dans Cubase
        case '.': return 0x71;   // '.' du PAVÉ NUMÉRIQUE : même caractère sur tous les
                                 // TOS (sur la rangée principale, FR = Shift+;) — noms
                                 // de fichiers 8.3 dans un sélecteur GEM
        case '\t': return 0x0F;  // Tab
        case '^': return 0x0E;   // Backspace
        case '~': return 0x53;   // Delete
        case 'q': case 'Q': return 0x10;
        case 'w': case 'W': return 0x11;
        case 'e': case 'E': return 0x12;
        case 'r': case 'R': return 0x13;
        case 't': case 'T': return 0x14;
        case 'y': case 'Y': return 0x15;
        case 'u': case 'U': return 0x16;
        case 'i': case 'I': return 0x17;
        case 'o': case 'O': return 0x18;
        case 'p': case 'P': return 0x19;
        default: return 0x00;
    }
}

// Texte à taper (--keys, --keys-at, --key-down, --key-up) : un caractère sans touche
// était sauté en silence, et le run rendait 0 sans la frappe demandée.
[[noreturn]] void badKeyChar(const char* opt, char c) {
    std::fprintf(stderr, "%s: no ST key for character '%c' ($%02X); see --scancode-at for raw keys\n",
                 opt, c >= 0x20 && c < 0x7F ? c : '?', static_cast<unsigned char>(c));
    std::exit(2);
}
std::string argKeys(const char* opt, const char* txt) {
    for (const char* t = txt; *t; ++t)
        if (!stScancode(*t)) badKeyChar(opt, *t);
    return txt;
}
char argKey(const char* opt, const char* txt) {
    if (!*txt || txt[1]) {
        std::fprintf(stderr, "%s expects exactly one character (got '%s')\n", opt, txt);
        std::exit(2);
    }
    return argKeys(opt, txt)[0];
}

// --- Analyse STRICTE des valeurs d'options (2026-11-12) -----------------------
// atoi rendait 0 pour « abc » et strtoul(…, 16) 0 pour « $FC0052 » : un --break posé
// en $000000, un --reset-at à la trame 0, un --trace-from qui tracait tout — chacun
// en silence, code 0. strtoul en base 0 lisait en plus « 010 » en OCTAL (8 octets).
// Toute valeur se lit désormais en entier : le jeton est consommé jusqu'au bout,
// sinon message clair et code 2 (erreur d'usage, comme une option inconnue).
[[noreturn]] void badArg(const char* opt, const char* txt, const char* expect) {
    std::fprintf(stderr, "%s expects %s (got '%s')\n", opt, expect, txt);
    std::exit(2);
}
// Entier DÉCIMAL dans [lo, hi]. long long : `long` n'a que 32 bits sous Windows.
long long argInt(const char* opt, const char* txt, long long lo, long long hi) {
    char* end = nullptr;
    errno = 0;
    const long long v = std::strtoll(txt, &end, 10);
    if (end == txt || *end || errno == ERANGE || v < lo || v > hi) {
        char want[96];
        std::snprintf(want, sizeof want, "a decimal integer in %lld..%lld", lo, hi);
        badArg(opt, txt, want);
    }
    return v;
}
// Numéro de trame : même borne que --frames.
int argFrame(const char* opt, const char* txt) { return int(argInt(opt, txt, 0, 100000000LL)); }
// Adresse ou valeur HEXA : « FC0052 », « $FC0052 » ou « 0xFC0052 » (la grammaire de
// --joy, --hash-ram et du serveur, util/JoyScript.hpp).
uint32_t argHex(const char* opt, const char* txt) {
    uint32_t v = 0;
    if (!neost::joyscript::parseHexU32(txt, v))
        badArg(opt, txt, "a hex value (FC0052, $FC0052 or 0xFC0052)");
    return v;
}
// Nombre non signé 32 bits : décimal, ou hexa préfixé ($ / 0x). Jamais d'octal.
uint32_t argU32(const char* opt, const char* txt) {
    if (txt[0] == '$' || (txt[0] == '0' && (txt[1] == 'x' || txt[1] == 'X'))) return argHex(opt, txt);
    return uint32_t(argInt(opt, txt, 0, 0xFFFFFFFFLL));
}
} // namespace

int main(int argc, char** argv) {
    int         frames     = 200;
    std::string tracePath;
    int         traceFrom  = -1;      // --trace-from N : ouvre et branche la trace à la trame N
                                      // (fenêtrer un diff oracle sur une scène tardive — menu
                                      // de démo — sans traîner des Go de boot)
    std::string shotPath;
    std::string unknownsPath;       // --unknowns : rapport des sites NEOST_F atteints
    // Sans --disk, « disks/diskA.st » est montée d'office (décision d'auteur, rétablie
    // le 2026-11-12 après un jour de lecteur vide) : lecteur vide, EmuTOS attend le
    // délai de la disquette absente et n'atteint le bureau que vers la trame ~900 au
    // lieu de ~400. Résolue par rapport au RÉPERTOIRE COURANT ; absente, le lecteur
    // reste vide sans échec. Ses écritures restent en RAM (fichier suivi par git) ;
    // --no-disk laisse le lecteur vide.
    std::string diskPath = "disks/diskA.st";
    std::string configFile;
    bool        diskRequested = false;   // --disk explicite (ou neost.cfg) : son absence est alors fatale
    std::string diskBPath;                       // lecteur B (optionnel, --diskb)
    bool        driveB     = true;    // --drive-b off : lecteur B débranché (_nflops = 1)
    bool        fastFdc    = false;   // FDC rapide (--fastfdc) : délais commande/transfert ÷10
    bool        stePads    = false;   // --ste-pads : ports DB15 du STE branchés sur les joysticks
    uint32_t    fdcSeed    = 0;       // --fdc-seed : angle de la disquette au premier tour moteur
    bool        haveFdcSeed = false;
    uint32_t    mfpPhaseSeed = 0;     // --mfp-phase-seed : phase de l'horloge MFP (0 = historique)
    std::string quartzSpec = "pal";   // --quartz : quartz maître (core/Pacing.hpp)
    int wakeStateOpt = 0;             // --wakestate N (ST, Mega ST) ; 0 = NEOST_WS, sinon wakestate= de --from-cfg, sinon 3
    int wakeStateCfg = 0;             // wakestate= lu par --from-cfg
    bool        diskRo     = false;   // A14 (--disk-ro) : les écritures ne touchent PAS le fichier hôte
    std::string romPath    = "roms/etos192us.img";
    std::string cartPath;
    std::string consoleLogPath;                  // --console-log FILE : texte console (GEMDOS)
    std::string autoStart;                       // --auto PRG : démarrage automatique (INF virtuel)
    int deskMode = -1;                           // --desk-mode HEX : mode du bureau de TOS 4 (Falcon)
    std::string printerPath;                     // --printer FILE : capture Centronics (port parallèle)
    std::string printerPagesDir;                 // --printer-pages DIR : FX-80, une image par feuille
    std::string printerModel;                    // --printer-model M : modèle (io/EscpModels.hpp)
    Workstation ws;
    std::string nfText;
    std::string gemdosDir;                       // --gemdos DIR : disque dur GEMDOS (dossier hôte)
    bool        gemdosRo = false;                // --gemdos-ro : lecteur GEMDOS protégé en écriture
    std::string configuredScsi;                 // image mémorisée pour le profil TT ou Falcon
    std::string scsiImg;                         // --scsi IMG : image SCSI TT
    std::array<std::string, 7> scsiMore;         // --scsi N:IMG, cibles 1 à 6 (scsiN= du cfg)
    std::array<std::string, 7> configuredScsiMore;
    std::string ikbdRom;                         // --ikbd-rom : ROM du vrai processeur du clavier
    std::string acsiImg;                         // --acsi IMG : image disque dur ACSI (cible 0)
    std::array<std::string, 2> ideImg;           // --ide / --ide2 IMG : unités IDE du Falcon
    std::array<FalconIde::ByteOrder, 2> ideOrder{};   // --ide-order ID=auto|ata|cpu
    std::array<std::string, 2> ideCd;            // --ide-cd ID=ISO : lecteur ATAPI du Falcon
    std::array<bool, 2> ideCdSet{};
    int scsiCdId = -1;                           // --scsi-cd ID=ISO : lecteur SCSI (TT, Falcon)
    std::string scsiCdIso;
    std::string cdAudioArg;                      // --cd-audio line|mic|audioin|off (cd_audio= du cfg)
    bool        modemFlag      = false;          // --modem : modem Hayes sur l'USART
    bool        ethernecFlag   = false;          // --ethernec : NE2000 port cartouche
    bool        netusbeeFlag   = false;          // --netusbee : NE2000 + ISP1160 port cartouche
    std::string usbSpecs[2];
    bool        slirpFlag      = false;          // --slirp : NAT user-mode (Internet réel)
    bool        slirpRestricted = false;
    bool        natAllowLoopback = false;
    std::string natForwards;         // publications explicites de ports hôte
    std::string netAllowDomains;     // liste blanche de domaines (NAT et modem ; vide = OFF)
    bool        ultrasatan     = false;          // --ultrasatan : interface SD sur le bus ACSI
    int         ultrasatanId   = 0;              // --ultrasatan-id N : première cible (0-6)
    std::string sd1Img, sd2Img;                  // --sd1/--sd2 IMG : images des slots SD
    int ttLanLocal = 0, ttLanPeer = 0;           // --tt-lan LOCAL PEER
    std::string midiNetPeer;                     // --midi-net host:port[:listen] : anneau MIDI UDP
    std::string dongleModel;                     // --dongle cubase2|cubase3|auto
    std::vector<std::pair<std::string, std::string>> plugs;   // --plug PORT=DEV / --adapter DEV
    std::string keyLogPath, keyReplayPath;       // --key-log / --key-replay
    bool        noAutoDongle = false;            // --no-auto-dongle
    int         buttonAtFrame = -1;              // --button-at N : bouton Multiface/URC
    std::string midiDumpPath;                    // --midi-dump FILE : journal « cycle octet » du MIDI OUT
    int         midiNetListen  = 6820;           // port d'écoute par défaut
    std::vector<MidiInHost::Want> midiInDevices; // --midi-in-device (répétable) : appareils hôtes → MIDI IN
    bool        midiList = false;                // --midi-list : énumère puis sort
    std::string ymDumpPath;
    std::string soundDumpPath;                   // --sound-dump F : WAV 48 kHz de la boucle --frames
    std::string serialDumpPath;                  // --serial-dump F : octets série RS-232 bruts (verdicts)
    std::string sccDumpPath;                     // --scc-dump F : octets émis sur le canal B du SCC
    std::string sccADumpPath;                    // --scc-a-dump F : canal A sur la prise Serial 2 (TT)
    std::string serial1DumpPath;                 // --serial1-dump F : USART du MFP2 (Serial 1, TT)
    bool        modemSerial1 = false;            // --modem-port serial1 : modem sur le MFP2
    bool        modemScc     = false;            // --modem-port modem2 : canal B du SCC
    std::string modemListen;                     // --modem-listen [ADDR:]PORT : appels entrants
    bool        outFail    = false;   // une SORTIE fichier a échoué → exit ≠ 0 (jamais silencieux)
    bool        regs       = false;
    bool        regs030    = false;
    bool        irq        = false;
    bool        haveUntil  = false;
    uint32_t    untilPc    = 0;
    std::vector<uint32_t> breakAddrs;            // --break HEX : breakpoints PC (répétable)
    // --inspect-at N VUES : vues du débogueur (core/DebugReport) après la trame N ;
    // --translate HEX : adresses logiques traduites dans la vue mmu ; --dsp-break HEX :
    // points d'arrêt du DSP56001 (Falcon).
    std::vector<std::pair<int, std::vector<std::string>>> inspectAt;
    std::vector<bool> inspectDone;
    std::vector<uint32_t> inspectTranslate;
    std::vector<uint16_t> dspBreaks;
    std::vector<neost::watchspec::Spec> watchSpecs;   // --watch SPEC : octet ou plage typée (répétable)
    long        stateTestSteps = 0;               // --state-test-steps : instructions après --frames, avant la sauvegarde
    std::string stateTestWhen;                    // --state-test-when : activité Falcon attendue au pas près
    bool        saveStateTest = false;            // --save-state-test : run N → save → modif → load → re-save == save
    std::string saveStatePath;                    // --save-state FILE : écrit l'état à la fin de la boucle
    std::string loadStatePath;                    // --load-state FILE : restaure l'état AVANT de tourner
    std::vector<std::string> breakSyms;          // --break-sym NAME : breakpoints par symbole
    std::string symbolsPath;                     // --symbols FILE (.sym nm-style ou exécutable TOS)
    uint32_t    symBase = 0;                      // --symbols-base HEX (relocation d'un exécutable TOS)
    SymbolTable symbols;
    bool        walkMouse  = false;
    std::string keys;                 // touches à injecter après le boot (ex. "Z\n")
    bool        haveJoy    = false;   // --joy : maintient un état joystick pendant le run
    uint8_t     joy0Hold   = 0, joy1Hold = 0;  // bits ST (haut$01 bas$02 gauche$04 droite$08 feu$80)
    bool        loopback   = false;   // « branche » le connecteur de bouclage RS232 (test S)
    bool        midiLoopbackCfg = false;  // midi_loopback= de neost.cfg : fiche MIDI seule, dès le boot
    int         loopbackAt = -1;      // --loopback-at N : trame de branchement EXPLICITE (sinon auto)
    std::vector<int> resetFrames;     // --reset-at N : reset à chaud (bouton) avant la trame N
    bool        dmaFixture = false;   // boîtier de test DMA du kit Field Service (test D)
    bool        machineMono = false;
    int         falconMonitorArg = -1;  // --monitor (Falcon) : 0 mono, 1 RGB, 2 VGA, 3 TV
    int         falconOutputArg = 0;   // --falcon-output : casque, moniteur, haut-parleur
    std::string falconMicWav;          // --falcon-mic : enregistrement injecté au micro
    std::string falconAudioInWav;      // --falcon-audio-in : enregistrement injecté à « Audio In »
    long long   falconExtClock = 0;    // --falcon-ext-clock : horloge du connecteur DSP (Hz)
    bool        ttSpeakerArg = false;  // --tt-output speaker : haut-parleur interne du TT
    int         cfgFalconMonitor = -1;  // falcon_monitor= de --from-cfg (Falcon seulement, cède à --monitor)
    bool        glueSelfTest = false; // auto-test déterministe de la machine Glue (bordures)
    bool        spec512SelfTest = false; // auto-test déterministe du re-rendu Spectrum 512
    bool        busSelfTest  = false;  // auto-test déterministe du modèle de bus error
    bool        serLoopSelfTest = false;  // auto-test polarité des lignes du bouclage RS-232
    bool        mfpSelfTest  = false;  // auto-test déterministe du MFP (GPIP/fronts/Timer B)
    bool        msaSelfTest  = false;  // auto-test déterministe du ré-encodage .msa
    bool        rewindTest   = false;  // retour arrière : média, anneau, reprise à l'identique
    bool        gemdosSelfTest = false; // A39 : bac à sable du disque dur GEMDOS
    bool        enecSelfTestFlag = false; // auto-test déterministe NE2000/EtherNEC (fil)
    bool        usatanSelfTestFlag = false;   // auto-test déterministe UltraSatan (fil ACSI)
    bool        netusbeeSelfTestFlag = false; // auto-test déterministe NetUSBee/ISP1160 (fil)
    bool        slirpSelfTestFlag = false;    // auto-test du backend Internet (ARP + DHCP)
    int         shotEvery   = 0;      // --shot-every N : dump une capture toutes les N trames
    std::string shotPrefix;           // --shot-every PREFIX : préfixe des captures périodiques
    int         shotFrom    = -1;      // --shot-from N : ne capture qu'à partir de la trame N
    // Injections DATÉES dans la boucle principale (≠ --keys/--joy qui agissent après/avant) :
    // indispensables pour piloter un menu de démo (intro → menu → déplacement) tout en
    // gardant --shot-every actif (calibration d'étalons, diagnostic scrolling).
    // --keys-at N STR : tape STR à partir de la trame N. RÉPÉTABLE : plusieurs
    // occurrences = plusieurs frappes datées (menus en cascade — cracktro D-BUG
    // « Y/N » PUIS « press any key », etc.).
    std::vector<std::pair<int, std::string>> keysAtList;
    // --disk-at N FILE : change la disquette du lecteur A à la trame N, comme le menu de la
    // GUI (Machine::loadDisk). Pour les titres sur plusieurs disquettes.
    std::vector<std::pair<int, std::string>> diskAtList;
    // --key-down N C / --key-up N C : make SEUL à la trame N (resp. break seul) —
    // reproduit une touche TENUE comme en GUI (≠ --keys-at qui pulse make/break
    // toutes les 4 trames). C = caractère de la table stScancode ('[' ']' '<' '>'…).
    // RÉPÉTABLES (paires down/up successives).
    std::vector<std::pair<int, char>> keyDownList, keyUpList;
    // --joy-at N P1 : pose l'état joystick port 1 à la trame N.
    // ⚠ RÉPÉTABLE depuis le 2026-08-25 (chantier OUTIL-1). C'était un SCALAIRE : la dernière
    // occurrence de la ligne de commande écrasait les précédentes SANS AUCUN avertissement,
    // et le balayage du catalogue a montré que ce piège fabriquait à lui seul des « bugs »
    // qui n'existaient pas (Xenon 2, Flood, Dynamite Dux — tous jouables une fois la repro
    // corrigée). Même correction pour --mouse-at et --joy-script ci-dessous.
    // --key-hold N : nombre de trames pendant lesquelles --keys-at / --scancode-at
    // TIENNENT la touche (make à +0, break à +N). Défaut 2, soit ~40 ms.
    // ⚠ C'est le piège qui a rendu FAUX un verdict « confirmé à l'oracle » le
    // 2026-08-25 : `--cmd-fifo keydown/keyup` d'Hatari tient ~600 ms, et comparer
    // 40 ms à 600 ms n'est pas une A/B. TOUTE comparaison à l'oracle doit égaliser
    // la durée. Le défaut reste 2 pour ne pas déplacer les recettes existantes.
    int keyHold = 2;
    // --scancode-at N HEX[,HEX…] : envoie des scancodes ST BRUTS. Générique, là où
    // --keys-at passe par stScancode() et ne peut donc atteindre que les touches
    // qui y ont un caractère. C'est ce qui rendait le PAVÉ NUMÉRIQUE inatteignable
    // (menus de compilation Automation, cf. Pipe Dream) : plutôt que d'inventer un
    // mappage de caractères pour dix touches de plus, on expose le scancode.
    // Repérage : pavé 0-9 = $70,$6D,$6E,$6F,$6A,$6B,$6C,$67,$68,$69 ; . = $71 ;
    // Entrée = $72 ; ( ) / * = $63,$64,$65,$66 ; - + = $4A,$4E.
    std::vector<std::pair<int, std::vector<uint8_t>>> scanAtList;
    std::vector<std::pair<int, uint8_t>> joyAtList;
    // --mouse-at N "SCRIPT" : pilote la souris (mode REL) à partir de la trame N pour
    // naviguer un menu souris (ex. Vroom). Un token = une trame ; L/R/U/D = déplacement
    // (±8 px), '1' = clic gauche, '2' = clic droit (appui+relâche sur 2 trames), '.' = idle.
    // RÉPÉTABLE. Si deux scripts se CHEVAUCHENT sur une trame, le DERNIER de la ligne de
    // commande gagne ; s'ils ne se chevauchent pas, ils
    // jouent tous les deux.
    std::vector<std::pair<int, std::string>> mouseAtList;
    int mouseStep = 8;
    // --joy-script N "SCRIPT" : pose l'état joystick port 1 trame par trame à partir de N.
    // Tokens : U/D/L/R = direction, F = feu, '.' = neutre. Permet de PULSER (presser puis
    // relâcher) le feu et de bouger une sélection dans un menu joystick (ex. Vroom).
    // RÉPÉTABLE (même règle de chevauchement que --mouse-at).
    // ⚠ Tant qu'un script est ACTIF il écrit l'état du port 1 à CHAQUE trame, y compris
    // l'état neutre pour un '.' : un `--joy` statique ne peut donc pas « tenir » pendant
    // cette fenêtre. C'est voulu (un script décrit l'état complet, trame par trame).
    // Chaque script est COMPILÉ dès l'analyse des options (un masque par trame,
    // util/JoyScript.hpp) : combinaisons [UF], masque brut [$88], répétition
    // TOKEN*N — et un script fautif échoue AVANT le boot au lieu d'être traduit
    // en « neutre ». Cf. docs/SERVER.md.
    std::vector<std::pair<int, std::vector<uint8_t>>> joyScrList;
    std::string joyScrCompile;        // --joy-script-compile F : écrit le script compilé
    // Sondes mémoire (--probe/--probe-every/--hash-ram) : observation périodique bon
    // marché pour un pilote externe. Cf. headless/Observe.hpp.
    observe::ProbeSet probeSet;
    int         probeEvery  = 0;      // 0 = pas d'échantillonnage
    int         archHashEvery = 0;    // --arch-hash-every : empreinte indépendante du cœur CPU
    int         stateHashEvery = 0;   // --state-hash-every : empreinte de l'état complet (StateArchive)
    // Carte de chaleur des accès mémoire (core/HeatMap.hpp) : attachée dès le départ,
    // rendue en fin de run. Observation pure, sans effet sur l'émulation.
    std::string heatmapPath;          // --heatmap FICHIER (.png ou PPM)
    int         heatmapTop = 0;       // --heatmap-top N (active la couche détail)
    neost::heatview::Options heatmapOpt;  // --heatmap-mode / --heatmap-fade
    bool        heatmapShaped = false; // --heatmap-mode ou --heatmap-fade donné
    // --server : la même machine, conduite au tuyau au lieu d'être rejouée en entier
    // à chaque itération. Cf. headless/Server.cpp et docs/SERVER.md.
    bool        serverMode  = false;
    int         serverSlots = 64;
    // --dump-at N ADDR LEN FILE : dump brut de LEN octets de RAM à partir d'ADDR
    // (hex) après la trame N — diff de buffers contre l'oracle Hatari (débogueur
    // « m addr len »). Lectures via bus.read8 (RAM : sans effet de bord).
    struct RamDump {
        int frame;
        uint32_t addr, len;
        std::string path;
        bool attempted = false;
    };
    std::vector<RamDump> ramDumps;
    CpuCore     cpuCore    = CpuCore::Moira;   // seul cœur disponible (cycle-exact)
    MachineType machType   = MachineType::Ste;
    std::string falconNvram, ttNvram;
    std::size_t ramBytes   = 512u * 1024u;
    bool        ramSpecified = false;
    std::size_t ttRamBytes = 0;
    bool ttFloppySpecified = false;
    bool ttHdFloppy = true;
    bool ttRamFromCfg = false;
    bool ttRamExplicit = false;
    bool        fpuPresent = false;     // --fpu : MC68881 Mega STE (cf. Fpu.hpp)
    std::string fpuModel;               // --fpu 68881|68882 : coprocesseur TT/Falcon
    FalconCpu   falconCpu = FalconCpu::Mc68030;   // --falcon-cpu / falcon_cpu=
    bool        falconCpuFromCfg = false;
    bool falconMhzExplicit = false;
    int         falconCpuMhz = 16;                // --falcon-cpu-mhz / falcon_cpu_mhz=

    for (int i = 1; i < argc; ++i) {
        const char* a = argv[i];
        auto next = [&](const char* opt) -> const char* {
            if (i + 1 >= argc) { std::fprintf(stderr, "%s expects an argument\n", opt); std::exit(2); }
            return argv[++i];
        };
        if (!std::strcmp(a, "--version")) {       // identité de build
            // Version + commit + horodatage (cf. src/BuildInfo.hpp) : c'est ce qui permet
            // à un banc externe de refuser un binaire plus vieux que les sources.
#ifdef NEOST_VERSION
            std::printf("neost-headless %s (commit %s, built %s)\n", NEOST_VERSION,
                        neost::build::kCommit, neost::build::kDate);
#else
            std::printf("neost-headless (unknown version) (commit %s, built %s)\n",
                        neost::build::kCommit, neost::build::kDate);
#endif
            // Deuxième ligne (la première est lue par check_release / run_perfbench) : un
            // banc qui exige une instruction garée (check_hog_park) sait si ce build le peut
            // — NEOST_NO_FIBER=1 la coupe (cf. core/EmuFiber.cpp pour les dorsaux).
            std::printf("emulation fiber: %s\n", EmuFiber::supported() ? "yes" : "no");
            return 0;
        }
        // Clamp ≥ 0 : une valeur négative signée se propagerait aux calculs de
        // tailles size_t (--sound-dump réserve frames × 48 kHz) → allocation géante.
        if      (!std::strcmp(a, "--frames")) {
            // Refus explicite : atoi rendait 0 trame, sans un mot, pour « -1 » comme pour un
            // nombre hors plage (comportement indéfini en C) — un run vide qui sort en 0.
            const char* txt = next(a);
            char* end = nullptr;
            errno = 0;
            const long v = std::strtol(txt, &end, 10);
            if (end == txt || *end || errno == ERANGE || v < 0 || v > 100000000L) {
                std::fprintf(stderr, "--frames expects a frame count in 0..100000000 (got '%s')\n", txt);
                return 2;
            }
            frames = int(v);
        }
        else if (!std::strcmp(a, "--ym-dump")) ymDumpPath = next(a);
        else if (!std::strcmp(a, "--sound-dump")) soundDumpPath = next(a);
        else if (!std::strcmp(a, "--serial-dump")) serialDumpPath = next(a);
        else if (!std::strcmp(a, "--scc-dump")) sccDumpPath = next(a);
        else if (!std::strcmp(a, "--scc-a-dump")) sccADumpPath = next(a);
        else if (!std::strcmp(a, "--serial1-dump")) serial1DumpPath = next(a);
        else if (!std::strcmp(a, "--modem-port")) {
            const char* v = next(a);
            modemSerial1 = !std::strcmp(v, "serial1");
            modemScc = !std::strcmp(v, "modem2");
            if (!modemSerial1 && !modemScc && std::strcmp(v, "st")) badArg(a, v, "st, serial1 or modem2");
        }
        else if (!std::strcmp(a, "--trace"))      tracePath = next(a);
        else if (!std::strcmp(a, "--trace-from")) traceFrom = argFrame(a, next(a));
        else if (!std::strcmp(a, "--regs"))       regs      = true;
        else if (!std::strcmp(a, "--regs030"))    regs      = regs030 = true;
        else if (!std::strcmp(a, "--irq"))        irq       = true;
        else if (!std::strcmp(a, "--screenshot")) shotPath  = next(a);
        else if (!std::strcmp(a, "--heatmap"))    heatmapPath = next(a);
        else if (!std::strcmp(a, "--heatmap-top")) heatmapTop = int(argInt(a, next(a), 1, 1000000LL));
        else if (!std::strcmp(a, "--heatmap-fade")) { heatmapOpt.fadeFrames = int(argInt(a, next(a), 1, 1500LL)); heatmapShaped = true; }
        else if (!std::strcmp(a, "--heatmap-mode")) {
            heatmapShaped = true;
            const char* m = next(a);
            if (!std::strcmp(m, "recent")) heatmapOpt.cumulative = false;
            else if (!std::strcmp(m, "cumulative")) heatmapOpt.cumulative = true;
            else {
                std::fprintf(stderr, "--heatmap-mode expects recent or cumulative (got '%s')\n", m);
                return 2;
            }
        }
        else if (!std::strcmp(a, "--unknowns"))   unknownsPath = next(a);
        else if (!std::strcmp(a, "--disk"))       { diskPath  = next(a); diskRequested = true; }
        else if (!std::strcmp(a, "--no-disk"))    { diskPath.clear(); diskRequested = false; }
        else if (!std::strcmp(a, "--diskb"))      diskBPath = next(a);
        else if (!std::strcmp(a, "--drive-b")) {
            const char* v = next(a);
            if (!std::strcmp(v, "on")) driveB = true;
            else if (!std::strcmp(v, "off")) driveB = false;
            else { std::fprintf(stderr, "--drive-b expects 'on' or 'off'\n"); return 2; }
        }
        else if (!std::strcmp(a, "--fastfdc"))    fastFdc   = true;
        else if (!std::strcmp(a, "--ste-pads"))   stePads   = true;
        else if (!std::strcmp(a, "--fdc-seed"))   { fdcSeed = argU32(a, next(a)); haveFdcSeed = true; }
        else if (!std::strcmp(a, "--mfp-phase-seed")) mfpPhaseSeed = argU32(a, next(a));
        else if (!std::strcmp(a, "--quartz"))     quartzSpec = next(a);
        else if (!std::strcmp(a, "--wakestate")) {
            const char* v = next(a);
            if (!v || std::strlen(v) != 1 || v[0] < '1' || v[0] > '4') {
                std::fprintf(stderr, "[headless] --wakestate: expected 1, 2, 3 or 4\n");
                return 2;
            }
            wakeStateOpt = v[0] - '0';
        }
        else if (!std::strcmp(a, "--disk-ro"))    diskRo    = true;
        else if (!std::strcmp(a, "--cart"))       cartPath  = next(a);
        else if (!std::strcmp(a, "--natfeats")) ws.natfeats = true;
        else if (!std::strcmp(a, "--fvdi")) ws.vdi = true;
        else if (!std::strcmp(a, "--nova")) ws.nova = true;
        else if (!std::strcmp(a, "--nf-clipboard-text")) {
            nfText = next(a);
            ws.clipboard = true;
        }
        else if (!std::strcmp(a, "--nf-ethernet")) ws.ethernet = true;
        else if (!std::strcmp(a, "--hostfs-write")) ws.hostfsWrite = true;
        else if (!std::strcmp(a, "--hostfs")) {
            ws.hostfs = next(a);
            if (ws.hostfs.empty()) return 2;
        }
        else if (!std::strcmp(a, "--gemdos"))     gemdosDir = next(a);
        else if (!std::strcmp(a, "--gemdos-ro"))  gemdosRo = true;
        else if (!std::strcmp(a, "--printer"))    printerPath = next(a);
        else if (!std::strcmp(a, "--printer-pages")) printerPagesDir = next(a);
        else if (!std::strcmp(a, "--printer-model")) printerModel = next(a);
        else if (!std::strcmp(a, "--console-log")) consoleLogPath = next(a);
        else if (!std::strcmp(a, "--auto"))       autoStart = next(a);
        else if (!std::strcmp(a, "--desk-mode")) {
            const char* v = next(a);
            const uint32_t mode = argHex(a, v);
            if (mode > 0x1FF) badArg(a, v, "a Vsetmode word in hex, 0 to 1FF");
            deskMode = int(mode);
        }
        else if (!std::strcmp(a, "--scsi")) {
            // « N:chemin » choisit la cible ; un chemin Windows « C:\… » n'a pas de chiffre.
            const std::string v = next(a);
            if (v.size() > 2 && v[0] >= '0' && v[0] <= '9' && v[1] == ':') {
                const int id = v[0] - '0';
                if (id >= TtScsi::kInitiatorId) badArg(a, v.c_str(), "target 0-6 (7 is the TT initiator)");
                else if (id == 0) scsiImg = v.substr(2);
                else scsiMore[id] = v.substr(2);
            } else {
                scsiImg = v;
            }
        }
        else if (!std::strcmp(a, "--acsi") || !std::strcmp(a, "--hd")) acsiImg = next(a);
        else if (!std::strcmp(a, "--ikbd-rom")) ikbdRom = next(a);
        else if (!std::strcmp(a, "--ide"))  ideImg[0] = next(a);
        else if (!std::strcmp(a, "--ide2")) ideImg[1] = next(a);
        else if (!std::strcmp(a, "--ide-order")) {
            const std::string v = next(a);
            const bool idOk = v.size() > 2 && (v[0] == '0' || v[0] == '1') && v[1] == '=';
            const std::string o = idOk ? v.substr(2) : std::string();
            if (!idOk || (o != "auto" && o != "ata" && o != "cpu")) badArg(a, v.c_str(), "0=|1= then auto, ata or cpu");
            ideOrder[size_t(v[0] - '0')] = o == "ata" ? FalconIde::ByteOrder::Ata
                                         : o == "cpu" ? FalconIde::ByteOrder::Cpu : FalconIde::ByteOrder::Auto;
        }
        else if (!std::strcmp(a, "--ide-cd")) {
            const std::string v = next(a);
            if (v.size() < 2 || (v[0] != '0' && v[0] != '1') || v[1] != '=')
                badArg(a, v.c_str(), "0= or 1= then an ISO image (nothing: drive without a disc)");
            ideCd[size_t(v[0] - '0')] = v.substr(2);
            ideCdSet[size_t(v[0] - '0')] = true;
        }
        else if (!std::strcmp(a, "--scsi-cd")) {
            const std::string v = next(a);
            if (v.size() < 2 || v[0] < '0' || v[0] >= char('0' + TtScsi::kInitiatorId) || v[1] != '=')
                badArg(a, v.c_str(), "0= to 6= then an ISO image (nothing: drive without a disc; 7 is the computer)");
            scsiCdId = v[0] - '0';
            scsiCdIso = v.substr(2);
        }
        else if (!std::strcmp(a, "--cd-audio")) {
            cdAudioArg = next(a);
            if (cdAudioArg != "line" && cdAudioArg != "mic" && cdAudioArg != "off" && cdAudioArg != "audioin")
                badArg(a, cdAudioArg.c_str(), "line, mic, audioin or off");
        }
        else if (!std::strcmp(a, "--modem"))           modemFlag = true;
        else if (!std::strcmp(a, "--modem-listen"))    modemListen = next(a);
        else if (!std::strcmp(a, "--ethernec"))        ethernecFlag = true;
        else if (!std::strcmp(a, "--netusbee"))        netusbeeFlag = true;
        else if ((!std::strcmp(a, "--usb1") || !std::strcmp(a, "--usb2")) && i + 1 < argc) {
            const unsigned port = a[5] == '2' ? 1u : 0u;
            usbSpecs[port] = argv[++i];
        }
        else if (!std::strcmp(a, "--nat") || !std::strcmp(a, "--slirp"))           slirpFlag = true;
        else if (!std::strcmp(a, "--nat-restricted") || !std::strcmp(a, "--slirp-restricted")) { slirpFlag = true; slirpRestricted = true; }
        else if (!std::strcmp(a, "--nat-allow-loopback")) { slirpFlag = true; natAllowLoopback = true; }
        else if (!std::strcmp(a, "--nat-forwards")) { slirpFlag = true; natForwards = next(a); }
        else if (!std::strcmp(a, "--net-allow-domains")) netAllowDomains = next(a);
        else if (!std::strcmp(a, "--ultrasatan"))      ultrasatan = true;
        else if (!std::strcmp(a, "--ultrasatan-id"))   { ultrasatan = true; ultrasatanId = int(argInt(a, next(a), 0, 6)); }
        else if (!std::strcmp(a, "--sd1"))             { ultrasatan = true; sd1Img = next(a); }
        else if (!std::strcmp(a, "--sd2"))             { ultrasatan = true; sd2Img = next(a); }
        else if (!std::strcmp(a, "--midi-dump")) midiDumpPath = next(a);
        else if (!std::strcmp(a, "--midi-in-device")) {
            // uid vide : la ligne de commande désigne un appareil par son NOM.
            // forceChannel garde son défaut — --midi-in-channel le pose ensuite.
            MidiInHost::Want w;
            w.name = next(a);
            midiInDevices.push_back(std::move(w));
        }
        // Le canal s'applique au dernier appareil déclaré : un séparateur DANS la
        // valeur aurait buté sur les noms ALSA, qui contiennent déjà « : ».
        else if (!std::strcmp(a, "--midi-in-channel")) {
            const int ch = int(argInt(a, next(a), 1, 16));
            if (midiInDevices.empty()) {
                std::fprintf(stderr, "--midi-in-channel applies to the previous --midi-in-device "
                                     "(none given yet)\n");
                return 2;
            }
            midiInDevices.back().forceChannel = ch;
        }
        // Splitter clavier du dernier appareil déclaré (grammaire : audio/MidiZones.hpp).
        else if (!std::strcmp(a, "--midi-in-zones")) {
            const char* spec = next(a);
            if (midiInDevices.empty()) {
                std::fprintf(stderr, "--midi-in-zones applies to the previous --midi-in-device "
                                     "(none given yet)\n");
                return 2;
            }
            if (!neost::midi::parseZones(spec, midiInDevices.back().zones)) {
                std::fprintf(stderr, "--midi-in-zones: cannot read \"%s\" "
                                     "(expected e.g. 0-59:2,60-127:1+12)\n", spec);
                return 2;
            }
        }
        else if (!std::strcmp(a, "--midi-list")) midiList = true;
        else if (!std::strcmp(a, "--dongle"))    dongleModel  = next(a);
        else if (!std::strcmp(a, "--adapter"))   plugs.emplace_back("", next(a));
        else if (!std::strcmp(a, "--plug"))      { const std::string v = next(a); const auto eq = v.find('=');
                                                   plugs.emplace_back(v.substr(0, eq), eq == std::string::npos ? "" : v.substr(eq + 1)); }
        else if (!std::strcmp(a, "--no-auto-dongle")) noAutoDongle = true;
        else if (!std::strcmp(a, "--key-log"))   keyLogPath   = next(a);
        else if (!std::strcmp(a, "--key-replay")) keyReplayPath = next(a);
        else if (!std::strcmp(a, "--button-at")) buttonAtFrame = argFrame(a, next(a));
        else if (!std::strcmp(a, "--azerty"))   g_azerty = true;
        else if (!std::strcmp(a, "--tt-lan")) {
            ttLanLocal = int(argInt(a, next(a), 1, 65535));
            ttLanPeer = int(argInt(a, next(a), 1, 65535));
        }
        else if (!std::strcmp(a, "--midi-net")) {
            // "host:port" ou "host:port:listen" (le port d'écoute par défaut est 6820).
            // Une seule analyse, celle de la page MIDI et de midi_net= (MidiRing::parseSpec).
            midiNetPeer = next(a);
#ifdef NEOST_WITH_NET
            const std::string spec = midiNetPeer;
            std::string why;
            if (!MidiRing::parseSpec(spec, midiNetPeer, midiNetListen, &why)) {
                std::fprintf(stderr, "--midi-net: %s (got '%s')\n", why.c_str(), spec.c_str());
                return 2;
            }
#endif
        }
        else if (!std::strcmp(a, "--walk-mouse")) walkMouse = true;
        else if (!std::strcmp(a, "--keys"))       keys      = argKeys(a, next(a));
        else if (!std::strcmp(a, "--joy")) {      // état joystick maintenu : "P1" ou "P1,P0"
            // HEXA, comme l'aide l'écrit (« fire$80 ») et comme le serveur (« joy 80 ») :
            // strtoul en base 0 lisait « 80 » comme 80 DÉCIMAL ($50 : bas+droite) et « $80 »
            // comme 0 — trois notations, trois masques, aucun message. Le bit FEU, le plus
            // utilisé, était précisément celui qui cassait. Aucune recette du dépôt
            // n'écrit --joy en décimal nu (vérifié) ; « 0x80 » reste valide.
            const std::string txt = next(a);
            const std::size_t comma = txt.find(',');
            uint32_t p1 = 0, p0 = 0;
            if (!neost::joyscript::parseHexU32(txt.substr(0, comma), p1) || p1 > 0xFF
                || (comma != std::string::npos
                    && (!neost::joyscript::parseHexU32(txt.substr(comma + 1), p0) || p0 > 0xFF))) {
                std::fprintf(stderr, "--joy expects P1[,P0] as hex masks, e.g. 80 or 0x80,0 (got '%s')\n",
                             txt.c_str());
                return 2;
            }
            joy1Hold = uint8_t(p1);   // port 1 (jeux) en premier
            joy0Hold = uint8_t(p0);   // port 0 optionnel
            haveJoy = true;
        }
        else if (!std::strcmp(a, "--loopback"))   loopback  = true;
        else if (!std::strcmp(a, "--loopback-at")) { loopback = true; loopbackAt = argFrame(a, next(a)); }
        else if (!std::strcmp(a, "--reset-at"))    resetFrames.push_back(argFrame(a, next(a)));
        else if (!std::strcmp(a, "--dma-fixture")) dmaFixture = true;
        else if (!std::strcmp(a, "--mono"))       machineMono = true;
        else if (!std::strcmp(a, "--monitor")) {
            const char* v = next(a);
            if (!std::strcmp(v, "mono")) { machineMono = true; falconMonitorArg = 0; }
            else if (!std::strcmp(v, "rgb")) falconMonitorArg = 1;
            else if (!std::strcmp(v, "vga")) falconMonitorArg = 2;
            else if (!std::strcmp(v, "tv"))  falconMonitorArg = 3;
            else badArg(a, v, "mono, rgb, vga or tv");
        }
        else if (!std::strcmp(a, "--falcon-output")) {
            const char* v = next(a);
            if (!std::strcmp(v, "headphone")) falconOutputArg = 0;
            else if (!std::strcmp(v, "monitor")) falconOutputArg = 1;
            else if (!std::strcmp(v, "speaker")) falconOutputArg = 2;
            else badArg(a, v, "headphone, monitor or speaker");
        }
        else if (!std::strcmp(a, "--falcon-mic")) falconMicWav = next(a);
        else if (!std::strcmp(a, "--falcon-audio-in")) falconAudioInWav = next(a);
        else if (!std::strcmp(a, "--falcon-ext-clock")) {
            const char* v = next(a);
            char* end = nullptr;
            falconExtClock = std::strtoll(v, &end, 10);
            if (!end || *end || falconExtClock <= 0 || falconExtClock > 100000000)
                badArg(a, v, "a frequency in Hz, 1 to 100000000");
        }
        else if (!std::strcmp(a, "--tt-output")) {
            const char* v = next(a);
            if (!std::strcmp(v, "line")) ttSpeakerArg = false;
            else if (!std::strcmp(v, "speaker")) ttSpeakerArg = true;
            else badArg(a, v, "line or speaker");
        }
        else if (!std::strcmp(a, "--glue-selftest")) glueSelfTest = true;
        else if (!std::strcmp(a, "--spec512-selftest")) spec512SelfTest = true;
        else if (!std::strcmp(a, "--bus-selftest")) busSelfTest = true;
        else if (!std::strcmp(a, "--mfp-selftest")) mfpSelfTest = true;
        else if (!std::strcmp(a, "--serloop-selftest")) serLoopSelfTest = true;
        else if (!std::strcmp(a, "--msa-selftest")) msaSelfTest = true;
        else if (!std::strcmp(a, "--rewind-test")) rewindTest = true;
        else if (!std::strcmp(a, "--gemdos-selftest")) gemdosSelfTest = true;
        else if (!std::strcmp(a, "--enec-selftest")) enecSelfTestFlag = true;
        else if (!std::strcmp(a, "--usatan-selftest")) usatanSelfTestFlag = true;
        else if (!std::strcmp(a, "--netusbee-selftest")) netusbeeSelfTestFlag = true;
        else if (!std::strcmp(a, "--nat-selftest") || !std::strcmp(a, "--slirp-selftest")) slirpSelfTestFlag = true;
        else if (!std::strcmp(a, "--shot-every"))  {
            shotEvery = int(argInt(a, next(a), 0, 100000000LL)); shotPrefix = next(a);
            if (shotEvery <= 0)             // le préfixe a été consommé pour rien : le dire
                std::fprintf(stderr, "[headless] --shot-every %d: no periodic capture "
                             "will be taken\n", shotEvery);
        }
        else if (!std::strcmp(a, "--shot-from"))   shotFrom = argFrame(a, next(a));
        else if (!std::strcmp(a, "--keys-at"))     { const int f = argFrame(a, next(a)); keysAtList.emplace_back(f, argKeys(a, next(a))); }
        else if (!std::strcmp(a, "--disk-at"))     { const int f = argFrame(a, next(a)); diskAtList.emplace_back(f, next(a)); }
        else if (!std::strcmp(a, "--key-down"))    { const int f = argFrame(a, next(a)); keyDownList.emplace_back(f, argKey(a, next(a))); }
        else if (!std::strcmp(a, "--key-up"))      { const int f = argFrame(a, next(a)); keyUpList.emplace_back(f, argKey(a, next(a))); }
        // ⚠ --joy-at prend DEUX arguments : les temporaires sont OBLIGATOIRES. Un
        // emplace_back(next(a), next(a)) aurait un ordre d'évaluation NON SPÉCIFIÉ, et
        // inverserait la trame et la valeur au gré du compilateur.
        else if (!std::strcmp(a, "--key-hold"))    {
            // ≥ 1 : à 0, appui et relâche tombaient sur la même phase (ph == 0) et le
            // « else if » ne relâchait JAMAIS ; < 0, ph ne l'atteignait pas — touches
            // collées jusqu'à la fin du run (auto-répétition TOS). Borne haute : une
            // heure à 60 Hz, pour que keyHold + 2 ne déborde pas.
            const char* txt = next(a);
            char* end = nullptr;
            errno = 0;
            const long long v = std::strtoll(txt, &end, 10);
            if (end == txt || *end || errno == ERANGE || v < 1 || v > 216000) {
                std::fprintf(stderr, "--key-hold must be between 1 and 216000 frames (got '%s')\n", txt);
                return 2;
            }
            keyHold = int(v);
        }
        else if (!std::strcmp(a, "--scancode-at")) {
            const int f = argFrame(a, next(a));
            const char* const list = next(a);
            std::vector<uint8_t> codes;
            for (const char* token = list;;) {
                int value = neost::joyscript::hexDigit(*token);
                if (value < 0) badArg(a, list, "hex scancodes separated by commas");
                ++token;
                const int nextDigit = neost::joyscript::hexDigit(*token);
                if (nextDigit >= 0) {
                    value = value * 16 + nextDigit;
                    ++token;
                }
                codes.push_back(uint8_t(value));
                if (!*token) break;
                if (*token++ != ',') badArg(a, list, "hex scancodes separated by commas");
            }
            scanAtList.emplace_back(f, std::move(codes));
        }
        else if (!std::strcmp(a, "--joy-at")) {
            const int f = argFrame(a, next(a));
            const std::string txt = next(a);
            uint32_t v = 0;
            if (!neost::joyscript::parseHexU32(txt, v) || v > 0xFF) {   // hexa, comme --joy et « joy »
                std::fprintf(stderr, "--joy-at expects a hex mask (got '%s')\n", txt.c_str());
                return 2;
            }
            joyAtList.emplace_back(f, uint8_t(v));
        }
        else if (!std::strcmp(a, "--mouse-at")) {
            const int f = argFrame(a, next(a));
            const std::string script = next(a);
            if (script.empty()) badArg(a, script.c_str(), "a non-empty mouse script");
            const auto bad = script.find_first_not_of(".LRUDlrud123");
            if (bad != std::string::npos) {
                std::fprintf(stderr, "--mouse-at: unknown mouse token '%c' at frame offset %zu\n",
                             script[bad], bad);
                return 2;
            }
            mouseAtList.emplace_back(f, script);
        }
        else if (!std::strcmp(a, "--mouse-step")) {
            const char* value = next(a);
            char* end = nullptr;
            const long step = std::strtol(value, &end, 10);
            if (end == value || *end || step < 1 || step > 127) {
                std::fprintf(stderr, "--mouse-step expects an integer from 1 to 127\n");
                return 2;
            }
            mouseStep = int(step);
        }
        else if (!std::strcmp(a, "--joy-script")) {
            const int f = argFrame(a, next(a));
            const char* txt = next(a);
            std::vector<uint8_t> masks; std::string jerr;
            if (!neost::joyscript::parse(txt, masks, jerr)) {
                std::fprintf(stderr, "--joy-script: %s\n", jerr.c_str());
                return 2;
            }
            joyScrList.emplace_back(f, std::move(masks));
        }
        else if (!std::strcmp(a, "--joy-script-file")) {
            const int f = argFrame(a, next(a));
            const char* path = next(a);
            // is_regular_file AVANT d'ouvrir : sous Linux, ouvrir un RÉPERTOIRE réussit
            // et c'est la lecture qui lève une ios_failure non rattrapée — « --joy-script-file
            // 0 /tmp » terminait le processus (core dump) au lieu du message promis.
            std::error_code fec;
            if (!std::filesystem::is_regular_file(path, fec)) {
                std::fprintf(stderr, "cannot read joystick script %s (not a regular file)\n", path);
                return 2;
            }
            std::ifstream jf(path);
            if (!jf) { std::fprintf(stderr, "cannot read joystick script %s\n", path); return 2; }
            const std::string all((std::istreambuf_iterator<char>(jf)),
                                  std::istreambuf_iterator<char>());
            std::vector<uint8_t> masks; std::string jerr;
            if (!neost::joyscript::parse(all, masks, jerr)) {
                std::fprintf(stderr, "--joy-script-file: %s\n", jerr.c_str());
                return 2;
            }
            joyScrList.emplace_back(f, std::move(masks));
        }
        else if (!std::strcmp(a, "--joy-script-compile")) joyScrCompile = next(a);
        else if (!std::strcmp(a, "--probe")) {
            observe::ProbeSpec p; std::string e;
            if (!observe::parseProbeSpec(next(a), p, e)) {
                std::fprintf(stderr, "--probe: %s\n", e.c_str());
                return 2;
            }
            if (!observe::addProbe(probeSet, p, e)) { std::fprintf(stderr, "--probe: %s\n", e.c_str()); return 2; }
        }
        else if (!std::strcmp(a, "--state-hash-every")) stateHashEvery = int(argInt(a, next(a), 0, 1000000000LL));
        else if (!std::strcmp(a, "--arch-hash-every")) archHashEvery = int(argInt(a, next(a), 0, 1000000000LL));
        else if (!std::strcmp(a, "--probe-every")) {
            // Strict : « abc » et « 0 » devenaient 1 en silence, à rebours de la rigueur
            // affichée pour --probe et --server-slots.
            const char* txt = next(a);
            char* end = nullptr;
            const long v = std::strtol(txt, &end, 10);
            if (*end || end == txt || v < 1 || v > 1000000000L) {
                std::fprintf(stderr, "--probe-every expects a positive integer (got '%s')\n", txt);
                return 2;
            }
            probeEvery = int(v);
        }
        else if (!std::strcmp(a, "--hash-ram")) {
            // LEN borné à la plus grande ST-RAM (4 Mo) : « 0:FFFFFFFF » faisait
            // boucler quatre milliards de lectures À CHAQUE échantillon.
            const std::string t = next(a);
            const std::size_t c = t.find(':');
            if (c == std::string::npos || !neost::joyscript::parseHexU32(t.substr(0, c), probeSet.hashRamAddr)
                                       || !neost::joyscript::parseHexU32(t.substr(c + 1), probeSet.hashRamLen)
                                       || probeSet.hashRamLen == 0
                                       || probeSet.hashRamLen > 0x400000u) {
                std::fprintf(stderr, "--hash-ram expects ADDR:LEN, both hex, LEN in $1..$400000 (4 MB)\n");
                return 2;
            }
            probeSet.hashRam = true;
        }
        else if (!std::strcmp(a, "--server"))      serverMode = true;
        else if (!std::strcmp(a, "--server-slots")) {
            // Borné : « 2000000000 » allouait le vecteur d'emplacements d'un coup et
            // tuait le processus sur un bad_alloc non rattrapé. Analysé STRICTEMENT
            // (std::atoi est UB hors plage int) et le rabotage se DIT.
            const char* txt = next(a);
            char* end = nullptr;
            errno = 0;
            const long v = std::strtol(txt, &end, 10);
            if (*end || end == txt || errno == ERANGE || v < 1) {
                std::fprintf(stderr, "--server-slots expects a positive integer (got '%s')\n", txt);
                return 2;
            }
            serverSlots = int(std::min<long>(v, 4096));
            if (v > 4096)
                std::fprintf(stderr, "[headless] --server-slots %ld clamped to %d\n", v, serverSlots);
        }
        else if (!std::strcmp(a, "--dump-at")) {
            const int frame = argFrame(a, next(a));
            const uint32_t addr = argHex(a, next(a));
            const uint32_t len = argU32(a, next(a));
            const char* path = next(a);
            if (len > 0x1000000u) {
                std::fprintf(stderr, "--dump-at: LEN must be at most $1000000 (16 MB)\n");
                return 2;
            }
            ramDumps.push_back({frame, addr, len, path});
        }
        else if (!std::strcmp(a, "--from-cfg")) {
            // P3 — pont GUI↔headless : rejoue la config exacte de neost.cfg — machine,
            // TOS, mem, cpu, mono, fastfdc, fpu, supports (disk, diskb, cart, gemdos,
            // acsi) ET réseau (modem, ethernec). La liste des clés relues est
            // celle de la boucle ci-dessous : la tenir à jour avec le lecteur du GUI.
            // Les options CLI placées APRÈS --from-cfg surchargent (le cfg sert de base).
            const char* p = next(a);
            std::ifstream cf(p);
            // peek() en plus de l'ouverture : sous Linux, ouvrir un RÉPERTOIRE réussit,
            // et la boucle de lecture qui suit tournait alors à vide — NeoST annonçait
            // « config reprise de … » puis démarrait sur ses valeurs par défaut.
            if (!cf || cf.peek() == std::ifstream::traits_type::eof()) {
                std::fprintf(stderr, "[headless] --from-cfg: %s not found or unreadable\n", p);
                return 2;
            }
            // Les chemins de neost.cfg sont relatifs à exeDir (= <racine>/build) : le GUI
            // les écrit préfixés « ./../ » (build → racine). On résout relativement au
            // DOSSIER du cfg après avoir collapsé ce préfixe, pour retomber sur la racine.
            // ⚠ La règle « absolu » vient de util/HostPath : écrite ici à la main
            // (« s[0] == '/' »), elle traitait tout chemin Windows comme relatif et
            // reproduisait, dans --from-cfg, le défaut qui a tué le lecteur GEMDOS de
            // tous les paquets Windows (issue #37). Même remarque pour le séparateur :
            // un neost.cfg écrit sous Windows contient des « \\ ».
            const std::string cfgp = neost::hostpath::normalizeSeparators(p);
            configFile = cfgp;
            const std::size_t slash = cfgp.find_last_of(neost::hostpath::SEP);
            const std::string cfgDir = (slash == std::string::npos) ? "" : cfgp.substr(0, slash);
            auto resolve = [&](std::string s) -> std::string {
                if (s.empty()) return s;
                s = neost::hostpath::normalizeSeparators(s);
                if (neost::hostpath::isAbsolute(s)) return s;
                while (s.rfind("./", 0) == 0) s = s.substr(2);     // ./ répétés
                if (s.rfind("../", 0) == 0)   s = s.substr(3);     // build → racine
                return neost::hostpath::join(cfgDir, s);
            };
            // A22 (audit 2026-08-27) : ce bloc était un DEUXIÈME lecteur de neost.cfg
            // (chaîne de rfind("clé=") recopiée du GUI) et la copie a divergé DEUX fois
            // — le rognage '\r' seul, puis netusbee=/slirp= oubliées. Désormais chaque
            // ligne passe par appconfig::parseConfigLine — LE lecteur du GUI — et seul
            // le mappage vers les variables locales (+ la résolution de chemins
            // relative au cfg, spécifique au headless) reste ici. ⚠ Le LECTEUR est
            // partagé, pas le MAPPAGE : une clé ajoutée au GUI est lue d'office mais
            // reste ignorée tant qu'elle n'est pas recopiée ci-dessous vers l'option
            // headless homologue — ultrasatan=/sd2=/dongle=/ports l'avaient été
            // (audit 2026-10). Toute nouvelle clé de Config doit y trouver sa place
            // ou y être déclarée sciemment ignorée (réglages d'interface, MIDI hôte…).
            neost::appconfig::Config fc;
            // Sentinelles : les clés CHAÎNE à défaut non vide (machine=st, mem=512k,
            // cpu=moira) sont vidées avant lecture — « restée vide » = « clé absente
            // du fichier », et on garde alors la valeur headless (défaut Ste ≠ st !)
            // ou l'option CLI déjà lue. Les booléens n'ont pas ce problème : leurs
            // défauts Config et headless coïncident (false), et le GUI écrit toutes
            // les clés de toute façon (writeConfigKeys full=true).
            fc.machine.clear(); fc.mem.clear(); fc.cpu.clear(); fc.quartz.clear();
            fc.ttRamMiB = -1;
            bool diskADeclared = false, diskBDeclared = false, scsiCdDeclared = false;
            std::array<bool, TtScsi::kInitiatorId> scsiDeclared{};
            std::array<bool, 2> ideCdCleared{};
            std::string ln;
            while (std::getline(cf, ln)) {
                neost::appconfig::trimConfigLine(ln);
                const auto eq = ln.find('=');
                if (eq == std::string::npos) continue;
                const auto key = std::string_view(ln).substr(0, eq);
                diskADeclared |= key == "disk";
                diskBDeclared |= key == "diskb";
                scsiCdDeclared |= key == "scsi_cd";
                scsiDeclared[0] |= key == "scsi";
                if (key.size() == 5 && key.substr(0, 4) == "scsi" && key[4] >= '1' && key[4] <= '6')
                    scsiDeclared[size_t(key[4] - '0')] = true;
                ideCdCleared[0] |= ln == "ide_cd_off=1";
                ideCdCleared[1] |= ln == "ide2_cd_off=1";
                neost::appconfig::parseConfigLine(fc, std::move(ln));
            }
            if (!fc.rom.empty())    romPath   = resolve(fc.rom);
            if (diskADeclared) { diskPath = resolve(fc.disk); diskRequested = !diskPath.empty(); }
            if (diskBDeclared) diskBPath = resolve(fc.diskb);
            if (!fc.cart.empty())   cartPath  = resolve(fc.cart);
            if (!fc.gemdos.empty()) gemdosDir = resolve(fc.gemdos);
            if (fc.gemdosRo)        gemdosRo = true;
            if (!fc.acsi.empty())   acsiImg = resolve(fc.acsi);
            if (scsiDeclared[0]) { configuredScsi = resolve(fc.scsi); scsiImg.clear(); }
            for (int id = 1; id < TtScsi::kInitiatorId; ++id)
                if (scsiDeclared[id]) { configuredScsiMore[id] = resolve(fc.scsiIds[id]); scsiMore[id].clear(); }
            modemFlag    = fc.modem;
            // Port et écoute du modem (page Network du GUI, App::modemApply). Le GUI branche
            // l'USART du MFP quand la machine n'a pas le port choisi ; ici aussi, avec un
            // avertissement, au lieu du refus de --modem-port (code 2).
            if (fc.modem) {
                const MachineType cm = fc.machine.empty() ? machType : parseMachine(fc.machine.c_str());
                modemSerial1 = fc.modemPort == "serial1" && cm == MachineType::Tt;
                modemScc = fc.modemPort == "modem2" && machineHasScc(cm);
                if (fc.modemPort != "st" && !modemSerial1 && !modemScc)
                    std::fprintf(stderr, "[headless] %s: modem_port=%s not on this machine, MFP USART used\n",
                                 p, fc.modemPort.c_str());
                modemListen = fc.modemListen;
            }
            ethernecFlag = fc.ethernec;
            netusbeeFlag = fc.netusbee;
            usbSpecs[0] = fc.usb1; usbSpecs[1] = fc.usb2;
            for (auto& spec : usbSpecs) {
                if (spec.rfind("disk:",0) == 0) spec = "disk:" + resolve(spec.substr(5));
                else if (spec.rfind("disk-ro:",0) == 0) spec = "disk-ro:" + resolve(spec.substr(8));
            }
            slirpFlag    = fc.slirp;
            slirpRestricted = fc.natRestricted;
            natAllowLoopback = fc.natAllowLoopback;
            natForwards = fc.natForwards;
            netAllowDomains = fc.netAllowDomains;
            if (!fc.machine.empty()) machType = parseMachine(fc.machine.c_str());
            if (!fc.mem.empty()) { ramBytes = parseRamBytes(fc.mem); ramSpecified = true; }
            if (fc.ttRamMiB >= 0) ttRamBytes = std::size_t(fc.ttRamMiB) << 20;
            if (!ttFloppySpecified) ttHdFloppy = !fc.ttFloppyDd;
            ttRamFromCfg = true;
            falconNvram = fc.falconNvram;
            ttNvram = fc.ttNvram;
            if (!fc.cpu.empty())     cpuCore  = Cpu68k::parseCore(fc.cpu.c_str());
            if (!fc.quartz.empty())  quartzSpec = fc.quartz;
            wakeStateCfg = fc.wakeState;
            machineMono  = fc.mono;
            fastFdc      = fc.fastfdc;
            stePads      = fc.stePads;
            fpuPresent   = fc.fpu;
            // Coprocesseur du TT et du Falcon, moniteur et disques IDE du Falcon (lot L) :
            // les mêmes clés que le GUI (App::hardwareOptionsApply, falconIdeApply).
            if (fc.fpuModel == "68881") fpuModel = "68881";
            parseFalconCpu(fc.falconCpu, falconCpu);
            falconCpuFromCfg = true;
            falconCpuMhz = fc.falconCpuMhz;
            cfgFalconMonitor = fc.falconMonitor == "rgb" ? 1 : fc.falconMonitor == "tv" ? 3 : 2;
            // Sortie écoutée (page Sound du GUI, App::soundOutputApply) : --falcon-output et
            // --tt-output placés après --from-cfg la remplacent.
            falconOutputArg = fc.falconOutput == "monitor" ? 1 : fc.falconOutput == "speaker" ? 2 : 0;
            ttSpeakerArg = fc.ttOutput == "speaker";
            if (!fc.ide.empty())  ideImg[0] = resolve(fc.ide);
            if (!fc.ide2.empty()) ideImg[1] = resolve(fc.ide2);
            // ide_order= / ide2_order= (page Hard disks du GUI) : --ide-order placé après les remplace.
            for (int unit = 0; unit < 2; ++unit) {
                const std::string& o = unit ? fc.ide2Order : fc.ideOrder;
                ideOrder[size_t(unit)] = o == "ata" ? FalconIde::ByteOrder::Ata
                                       : o == "cpu" ? FalconIde::ByteOrder::Cpu : FalconIde::ByteOrder::Auto;
            }
            // Lecteurs de CD-ROM (page Hard disks) : ide_cd= / ide2_cd= → --ide-cd, scsi_cd= →
            // --scsi-cd. Le GUI n'écrit pas un disque et un lecteur sur la même unité ; un cfg
            // édité à la main qui le fait garde le lecteur, comme le GUI au démarrage.
            for (int unit = 0; unit < 2; ++unit) {
                if (!fc.ideCd[size_t(unit)]) {
                    if (ideCdCleared[size_t(unit)]) {
                        ideCdSet[size_t(unit)] = false;
                        ideCd[size_t(unit)].clear();
                    }
                    continue;
                }
                ideCd[size_t(unit)] = resolve(fc.ideCdIso[size_t(unit)]);
                ideCdSet[size_t(unit)] = true;
                if (!ideImg[size_t(unit)].empty()) {
                    std::fprintf(stderr, "[headless] %s: IDE %s holds a CD-ROM drive, disk %s ignored\n",
                                 p, unit ? "slave" : "master", ideImg[size_t(unit)].c_str());
                    ideImg[size_t(unit)].clear();
                }
            }
            if (scsiCdDeclared) {
                scsiCdId = fc.scsiCdId;
                scsiCdIso = resolve(fc.scsiCdIso);
            }
            if (cdAudioArg.empty()) cdAudioArg = fc.cdAudio;
            // Fiche MIDI OUT→IN du GUI (menu Machine) : branchée dès le boot, comme
            // App::applyConfig. Oubliée jusqu'au 2026-11-12 — un rejeu de séquenceur
            // configuré en boucle MIDI tournait câble débranché.
            midiLoopbackCfg = fc.midiLoopback;
            if (fc.realKeyboard && ikbdRom.empty()) ikbdRom = resolve("roms/ikbd.rom");   // App::keyboardApply
            // UltraSatan comme App::usatanApply : cibles 0-1, slot 1 = l'image acsi=
            // (déjà montée sur la cible 0 ci-dessus, laissée en place par
            // l'activation), slot 2 = sd2=, lu seulement quand l'interface est cochée.
            if (fc.ultrasatan) {
                ultrasatan = true;
                ultrasatanId = 0;
                if (!fc.sd2.empty()) sd2Img = resolve(fc.sd2);
            }
            // Clé Steinberg et périphériques des ports : passés aux MÊMES chemins
            // que --dongle / --plug PORT=DEV (application plus bas). Le GUI oublie un
            // identifiant inconnu (AppInit) ; ici aussi — avec un avertissement, pour
            // qu'un cfg abîmé ne fasse pas échouer le rejeu.
            if (!fc.dongle.empty()) {
                if (fc.dongle == "cubase2" || fc.dongle == "cubase3" || fc.dongle == "auto"
                    || fc.dongle == "notator") dongleModel = fc.dongle;
                else std::fprintf(stderr, "[headless] %s: unknown dongle=%s ignored\n", p, fc.dongle.c_str());
            }
            if (!fc.autoDongle) noAutoDongle = true;
            const std::pair<const char*, const std::string*> cfgPorts[] = {
                { "joy0", &fc.joy0 }, { "joy1", &fc.joy1 }, { "rs232", &fc.rs232 },
                { "printer", &fc.printer }, { "cartbutton", &fc.cartbutton } };
            for (const auto& [port, dev] : cfgPorts) {
                if (dev->empty()) continue;
                if (PortDevices::fromId(dev->c_str()) == PortDevices::Device::None)
                    std::fprintf(stderr, "[headless] %s: unknown %s=%s ignored\n", p, port, dev->c_str());
                else plugs.emplace_back(port, *dev);
            }
            std::fprintf(stderr, "[headless] config taken from %s\n", p);
        }
        else if (!std::strcmp(a, "--cpu"))        cpuCore   = Cpu68k::parseCore(next(a));
        // --machine / --mem : une valeur inconnue tombait sur STE / 512k avec un simple
        // avertissement et le run rendait 0 — un « --machine mega-ste » mesurait un autre
        // matériel en vert. La ligne de commande refuse (code 2) ; neost.cfg (--from-cfg),
        // écrit par le GUI, garde la politique tolérante du GUI.
        else if (!std::strcmp(a, "--machine")) {
            const char* v = next(a);
            if (std::strcmp(v, "st") && std::strcmp(v, "megast") && std::strcmp(v, "ste")
                && std::strcmp(v, "megaste") && std::strcmp(v, "tt") && std::strcmp(v, "falcon"))
                badArg(a, v, "st, megast, ste, megaste, tt or falcon");
            machType = parseMachine(v);
        }
        else if (!std::strcmp(a, "--fpu")) {
            fpuPresent = true;
            if (i + 1 < argc && (!std::strcmp(argv[i + 1], "68881") || !std::strcmp(argv[i + 1], "68882")))
                fpuModel = argv[++i];
        }
        else if (!std::strcmp(a, "--mem")) {
            const char* v = next(a);
            ramSpecified = true;
            ramBytes = parseRamBytes(v);
            if (std::strcmp(ramLabel(ramBytes), v) && std::strcmp(v, "2.5m"))
                badArg(a, v, "256k, 512k, 1m, 2m, 2176k, 2560k, 4m, 10m (TT) or 14m (Falcon)");
        }
        else if (!std::strcmp(a, "--tt-ram")) {
            const char* v = next(a);
            ttRamFromCfg = false;
            ttRamExplicit = true;
            // Atari : 4m ou 16m ; cartes tierces : tout multiple de 4 Mio jusqu'à 1024m
            // (cf. Machine::setTtRamSize) ; grammaire commune avec neost.cfg (parseTtRamMiB).
            const int mb = parseTtRamMiB(v);
            if (mb >= 0) ttRamBytes = std::size_t(mb) << 20;
            else badArg(a, v, "0, 4m, 16m, or a multiple of 4m up to 1024m (third-party cards)");
        }
        else if (!std::strcmp(a, "--falcon-cpu")) {
            const char* v = next(a);
            const FalconCpu previousCpu = falconCpu;
            if (!parseFalconCpu(v, falconCpu)) badArg(a, v, "68030, dfb1, 68040 or 68lc040");
            if (!falconMhzExplicit && previousCpu != falconCpu)
                falconCpuMhz = falconCpu == FalconCpu::Dfb1 ? 50 : 16;
            falconCpuFromCfg = false;
        }
        else if (!std::strcmp(a, "--falcon-cpu-mhz")) {
            const char* v = next(a);
            if (std::strcmp(v, "16") && std::strcmp(v, "32") && std::strcmp(v, "50")) badArg(a, v, "16, 32 or 50");
            falconMhzExplicit = true;
            falconCpuMhz = std::atoi(v);
        }
        else if (!std::strcmp(a, "--tt-floppy")) {
            const char* v = next(a);
            ttFloppySpecified = true;
            if (!std::strcmp(v, "hd")) ttHdFloppy = true;
            else if (!std::strcmp(v, "dd")) ttHdFloppy = false;
            else badArg(a, v, "hd or dd");
        }
        else if (!std::strcmp(a, "--until-pc"))   { untilPc = argHex(a, next(a)); haveUntil = true; }
        else if (!std::strcmp(a, "--break"))      breakAddrs.push_back(argHex(a, next(a)));
        else if (!std::strcmp(a, "--inspect-at")) {
            const int f = argFrame(a, next(a));
            const std::string views = next(a);
            std::vector<std::string> list;
            for (std::size_t start = 0;;) {
                const auto comma = views.find(',', start);
                std::string view = views.substr(start, comma - start);
                if (view.empty()) badArg(a, views.c_str(), "a comma-separated list of non-empty views");
                list.push_back(std::move(view));
                if (comma == std::string::npos) break;
                start = comma + 1;
            }
            inspectAt.emplace_back(f, std::move(list));
        }
        else if (!std::strcmp(a, "--translate"))  inspectTranslate.push_back(argHex(a, next(a)));
        else if (!std::strcmp(a, "--dsp-break")) {
            const uint32_t v = argHex(a, next(a));
            if (v > 0xFFFF) { std::fprintf(stderr, "--dsp-break: P: address must be at most $FFFF\n"); return 2; }
            dspBreaks.push_back(uint16_t(v));
        }
        else if (!std::strcmp(a, "--watch")) {
            const char* t = next(a);
            neost::watchspec::Spec s;
            if (!neost::watchspec::parse(t, s)) badArg(a, t, "HEX, LO-HI or LO-HI:r|w|rw (hex addresses)");
            watchSpecs.push_back(s);
        }
        else if (!std::strcmp(a, "--save-state-test")) saveStateTest = true;
        else if (!std::strcmp(a, "--state-test-steps")) stateTestSteps = long(argInt(a, next(a), 1, 100000000LL));
        else if (!std::strcmp(a, "--state-test-when")) {
            const char* v = next(a);
            if (std::strcmp(v, "ide") && std::strcmp(v, "scsi") && std::strcmp(v, "sound") && std::strcmp(v, "dsp")
                && std::strcmp(v, "cdaudio"))
                badArg(a, v, "ide, scsi, sound, dsp or cdaudio");
            stateTestWhen = v;
        }
        else if (!std::strcmp(a, "--save-state")) saveStatePath = next(a);
        else if (!std::strcmp(a, "--load-state")) loadStatePath = next(a);
        else if (!std::strcmp(a, "--break-sym"))  breakSyms.emplace_back(next(a));
        else if (!std::strcmp(a, "--symbols"))    symbolsPath = next(a);
        else if (!std::strcmp(a, "--symbols-base")) symBase = argHex(a, next(a));
        else if (!std::strcmp(a, "-h") || !std::strcmp(a, "--help")) { usage(); return 0; }
        else if (a[0] == '-')                     { std::fprintf(stderr, "unknown option: %s\n", a); usage(); return 2; }
        else                                      romPath   = a;
    }

    // --midi-list : ce qui est branché MAINTENANT, aux noms exacts attendus par
    // --midi-in-device (et par midi_in_device / midi_out_device de neost.cfg).
    // AVANT toute machine : énumérer les appareils de l'hôte n'a rien à voir avec une
    // ROM, et l'exiger ferait échouer la commande là où l'on cherche justement à
    // savoir comment s'appelle le clavier qu'on vient de brancher.
    if (midiList) {
        const auto ins = MidiInHost::sources();
        std::printf("MIDI input devices (%zu):\n", ins.size());
        // L'étiquette suffixe « #n » les HOMONYMES : deux claviers du même modèle
        // portent le même nom, et une liste qui les affiche à l'identique ne sert à
        // rien. L'identifiant unique, lui, est ce que la config mémorise.
        for (std::size_t i = 0; i < ins.size(); ++i)
            std::printf("  %-40s uid %s\n",
                        neost::midi::displayLabel(ins, i).c_str(),
                        ins[i].uid.empty() ? "(none)" : ins[i].uid.c_str());
        if (ins.empty()) std::printf("  (none plugged in)\n");
        return 0;
    }
    if (traceFrom >= 0 && tracePath.empty()) {
        std::fprintf(stderr, "[headless] --trace-from requires --trace FILE\n");
        return 2;
    }

    if (shotFrom >= 0 && shotEvery <= 0) {
        std::fprintf(stderr, "[headless] --shot-from requires --shot-every with a positive period\n");
        return 2;
    }
    if (!saveStateTest && (stateTestSteps > 0 || !stateTestWhen.empty())) {
        std::fprintf(stderr, "[headless] --state-test-steps/--state-test-when require --save-state-test\n");
        return 2;
    }

    // Une trace envoyée à un outil externe doit garder son flux sans autre format.
    if (!serverMode && tracePath == "-" &&
        (probeEvery > 0 || stateHashEvery > 0 || archHashEvery > 0 || heatmapTop > 0 || !inspectAt.empty())) {
        std::fprintf(stderr, "[headless] --trace - shares stdout with the requested report; trace to a file instead\n");
        return 2;
    }

    // --server : la boucle de commandes REMPLACE la boucle --frames, seul lecteur des
    // entrées datées, des arrêts et des empreintes périodiques. Ces options étaient
    // ignorées EN SILENCE (« --server --keys-at 50 X » : aucune touche, code 0 ;
    // « --trace-from » : trace vide en vert). Refus d'usage (code 2), comme --break —
    // AVANT de bâtir la machine : une faute de recette ne coûte pas un boot.
    if (serverMode) {
        if (tracePath == "-") {
            std::fprintf(stderr, "[server] --trace - would corrupt the protocol on stdout; "
                                 "trace to a file instead\n");
            return 2;
        }
        // Points d'arrêt : leur unique lecteur est la boucle --frames. En serveur, un
        // hit GELAIT le CPU et le protocole continuait de répondre « ok frame=… » sur
        // une machine figée — mesuré : compteur 200 Hz arrêté à la trame 10, RC=0.
        // --until-pc pose le même point d'arrêt temporaire. Le serveur a ses propres
        // commandes (break, watch, cont), qui savent rendre la main au client.
        if (!breakAddrs.empty() || !watchSpecs.empty() || !breakSyms.empty() || haveUntil || !dspBreaks.empty()
            || !inspectAt.empty()) {
            std::fprintf(stderr, "[server] --break/--watch/--break-sym/--until-pc/--dsp-break/--inspect-at are not "
                                 "supported in server mode; use the server's break, watch and "
                                 "cont commands (docs/SERVER.md)\n");
            return 2;
        }
        // Pompes hôte (modem, anneau MIDI, NE2000) : appelées UNIQUEMENT par la boucle
        // --frames — en serveur elles étaient annoncées puis jamais servies (file UDP
        // jamais drainée, mesuré). Et elles cassent le déterminisme que le serveur
        // vend (docs/SERVER.md § 1) : refus, pas avertissement.
        if (modemFlag || !midiNetPeer.empty() || ethernecFlag || netusbeeFlag || slirpFlag || ttLanLocal) {
            std::fprintf(stderr, "[server] --modem/--midi-net/--ethernec/--netusbee/--nat/--tt-lan are "
                                 "not supported in server mode: their host pumps only run in the "
                                 "--frames loop, and they break determinism\n");
            return 2;
        }
        // Entrées datées et séquences post-boucle : le client les envoie par commande.
        std::string refused;
        auto refuse = [&](bool used, const char* opt) { if (used) refused += refused.empty() ? opt : std::string(", ") + opt; };
        refuse(!keys.empty(), "--keys");
        refuse(!keysAtList.empty(), "--keys-at");
        refuse(!scanAtList.empty(), "--scancode-at");
        refuse(!keyDownList.empty(), "--key-down");
        refuse(!keyUpList.empty(), "--key-up");
        refuse(!joyAtList.empty(), "--joy-at");
        refuse(!joyScrList.empty(), "--joy-script/--joy-script-file");
        refuse(!mouseAtList.empty(), "--mouse-at");
        refuse(!diskAtList.empty(), "--disk-at");
        refuse(!resetFrames.empty(), "--reset-at");
        refuse(buttonAtFrame >= 0, "--button-at");
        refuse(loopback, "--loopback/--loopback-at");
        refuse(walkMouse, "--walk-mouse");
        refuse(stateHashEvery > 0, "--state-hash-every");
        refuse(archHashEvery > 0, "--arch-hash-every");
        refuse(!heatmapPath.empty() || heatmapTop > 0, "--heatmap/--heatmap-top");
        refuse(traceFrom > 0, "--trace-from");
        refuse(!ymDumpPath.empty(), "--ym-dump");
        refuse(!sccDumpPath.empty(), "--scc-dump");
        refuse(!sccADumpPath.empty(), "--scc-a-dump");
        refuse(!serial1DumpPath.empty(), "--serial1-dump");
        refuse(!unknownsPath.empty(), "--unknowns");
        if (!refused.empty()) {
            std::fprintf(stderr, "[server] %s: not supported in server mode — only the --frames "
                                 "loop applies them (use the joy/play/key/mouse/insert/observe "
                                 "commands)\n", refused.c_str());
            return 2;
        }
    }

    // Carte de chaleur : --heatmap-mode et --heatmap-fade ne règlent que l'image de
    // --heatmap ; sans elle, ils étaient ignorés en silence. Les bancs d'état
    // (--save-state-test, --rewind-test) sortent avant la boucle de trames qui écrit
    // la carte : la combinaison rendait 0 sans fichier.
    if (heatmapShaped && heatmapPath.empty()) {
        std::fprintf(stderr, "[headless] --heatmap-mode/--heatmap-fade shape the --heatmap image: "
                             "give --heatmap FILE\n");
        return 2;
    }
    if ((!heatmapPath.empty() || heatmapTop > 0) && (saveStateTest || rewindTest)) {
        std::fprintf(stderr, "[headless] --heatmap/--heatmap-top: not supported with %s (the state "
                             "test ends before the frame loop that writes the map)\n",
                     saveStateTest ? "--save-state-test" : "--rewind-test");
        return 2;
    }

    // Les bancs d'état sortent avant la boucle de trames : entrées datées, arrêts,
    // captures et sorties de fin de run y étaient ignorés en silence, code 0.
    if (saveStateTest || rewindTest) {
        std::string refused;
        auto refuse = [&](bool used, const char* opt) { if (used) refused += refused.empty() ? opt : std::string(", ") + opt; };
        refuse(serverMode, "--server");
        refuse(saveStateTest && rewindTest, "the other state test");
        refuse(!shotPath.empty(), "--screenshot");
        refuse(shotEvery > 0, "--shot-every");
        refuse(!soundDumpPath.empty(), "--sound-dump");
        refuse(!saveStatePath.empty(), "--save-state");
        refuse(!serialDumpPath.empty(), "--serial-dump");
        refuse(!ymDumpPath.empty(), "--ym-dump");
        refuse(!sccDumpPath.empty(), "--scc-dump");
        refuse(!sccADumpPath.empty(), "--scc-a-dump");
        refuse(!serial1DumpPath.empty(), "--serial1-dump");
        refuse(!midiDumpPath.empty(), "--midi-dump");
        refuse(!unknownsPath.empty(), "--unknowns");
        refuse(!ramDumps.empty(), "--dump-at");
        refuse(!inspectAt.empty(), "--inspect-at");
        refuse(!dspBreaks.empty(), "--dsp-break");
        refuse(probeEvery > 0, "--probe-every");
        refuse(stateHashEvery > 0, "--state-hash-every");
        refuse(archHashEvery > 0, "--arch-hash-every");
        refuse(!keys.empty(), "--keys");
        refuse(!keysAtList.empty(), "--keys-at");
        refuse(!scanAtList.empty(), "--scancode-at");
        refuse(!keyDownList.empty(), "--key-down");
        refuse(!keyUpList.empty(), "--key-up");
        refuse(!joyAtList.empty(), "--joy-at");
        refuse(!joyScrList.empty(), "--joy-script/--joy-script-file");
        refuse(!mouseAtList.empty(), "--mouse-at");
        refuse(!diskAtList.empty(), "--disk-at");
        refuse(!resetFrames.empty(), "--reset-at");
        refuse(buttonAtFrame >= 0, "--button-at");
        refuse(loopback, "--loopback/--loopback-at");
        refuse(walkMouse, "--walk-mouse");
        refuse(traceFrom > 0, "--trace-from");
        refuse(!breakAddrs.empty() || !breakSyms.empty() || !watchSpecs.empty() || haveUntil,
               "--break/--break-sym/--watch/--until-pc");
        refuse(modemFlag || !midiNetPeer.empty(), "--modem/--midi-net");
        if (!refused.empty()) {
            std::fprintf(stderr, "[headless] %s: not supported with %s (the state test ends before the "
                                 "frame loop that applies them)\n", refused.c_str(),
                         saveStateTest ? "--save-state-test" : "--rewind-test");
            return 2;
        }
    }

    // --joy-script-compile : écrit le script COMPILÉ (un masque par trame) et sort.
    // C'est ainsi que l'oracle différentiel donne le MÊME script à Hatari sans
    // réimplémenter la grammaire ailleurs (cf. tools/hatari_neost_oracle.patch).
    if (!joyScrCompile.empty()) {
        if (joyScrList.size() != 1) {
            std::fprintf(stderr, "[headless] --joy-script-compile needs exactly one "
                                 "--joy-script/--joy-script-file (got %zu)\n", joyScrList.size());
            return 2;
        }
        const std::vector<uint8_t>& masks = joyScrList.front().second;
        std::ofstream cf(joyScrCompile, std::ios::binary);
        cf.write(reinterpret_cast<const char*>(masks.data()), std::streamsize(masks.size()));
        cf.close();
        if (!cf) {
            std::fprintf(stderr, "[headless] cannot write %s\n", joyScrCompile.c_str());
            return 2;
        }
        std::fprintf(stderr, "[headless] compiled script → %s (%zu frames)\n",
                     joyScrCompile.c_str(), masks.size());
        return 0;
    }

    // Abaisse la machine si le TOS ne la supporte pas (TOS <= 1.04 → ST), comme Hatari.
    machType = Machine::adjustMachineForTos(machType, romPath);
    // Résoudre les images SCSI du profil avant de vérifier les chemins hôte.
    const bool scsiPort = machType == MachineType::Tt || machineHasDmaScsi(machType);
    if (scsiPort && scsiImg.empty()) scsiImg = configuredScsi;
    for (int id = 1; id < TtScsi::kInitiatorId; ++id)
        if (scsiPort && scsiMore[id].empty()) scsiMore[id] = configuredScsiMore[id];
    scsiMore[0] = scsiImg;

    // Vérifier les destinations avant que la trace ou un autre fichier ne soit
    // ouvert en troncature. Le rechargement suivi d'une sauvegarde au même endroit
    // reste permis : la lecture de l'état précède le remplacement atomique.
    std::vector<std::pair<const char*, std::string>> outputs = {
        {"--printer", printerPath}, {"--console-log", consoleLogPath}, {"--key-log", keyLogPath},
    };
    if (tracePath != "-") outputs.emplace_back("--trace", tracePath);
    if (!serverMode)
        outputs.insert(outputs.end(), {
            {"--save-state", saveStatePath}, {"--screenshot", shotPath},
            {"--heatmap", heatmapPath}, {"--unknowns", unknownsPath},
            {"--ym-dump", ymDumpPath}, {"--sound-dump", soundDumpPath}, {"--serial-dump", serialDumpPath},
            {"--serial1-dump", serial1DumpPath}, {"--scc-dump", sccDumpPath},
            {"--scc-a-dump", sccADumpPath}, {"--midi-dump", midiDumpPath},
        });
    if (!serverMode)
        for (const auto& dump : ramDumps) outputs.emplace_back("--dump-at", dump.path);
    auto archiveCache = [&] {
        namespace fs = std::filesystem;
        if (configFile.empty()) {
            const auto exeDir = fs::path(neost::hostpath::makeAbsolute(argv[0])).parent_path();
            configFile = neost::cfgpath::resolve(exeDir.string(), neost::cfgpath::systemProbe());
        }
        return (fs::path(configFile).parent_path() / "archives").string();
    };
    std::vector<std::pair<const char*, std::string>> media = {
        {"TOS ROM", romPath}, {"--cart", cartPath}, {"--ikbd-rom", ikbdRom},
        {"--acsi", acsiImg}, {"--sd1", sd1Img}, {"--sd2", sd2Img},
        {"--ide", ideImg[0]}, {"--ide2", ideImg[1]},
        {"--ide-cd", ideCd[0]}, {"--ide-cd", ideCd[1]}, {"--scsi-cd", scsiCdIso},
    };
    auto declareFloppyImage = [&](const char* source, const std::string& image) {
        media.emplace_back(source, image);
        const auto companion = Fdc::imageCompanionPath(image);
        if (!companion.empty()) media.emplace_back("floppy companion", companion);
    };
    auto declareFloppy = [&](const char* opt, const std::string& path) {
        namespace ar = neost::archive;
        if (!ar::isArchiveName(path)) {
            declareFloppyImage(opt, path);
            return;
        }
        media.emplace_back(opt, path);
        const auto directory = ar::cachedUnpackDir(path, archiveCache());
        for (const auto& image : ar::unpackedFloppies(directory))
            declareFloppyImage("cached floppy image", image);
    };
    declareFloppy("--disk", diskPath);
    if (driveB) declareFloppy("--diskb", diskBPath);
    for (const auto& entry : diskAtList) declareFloppy("--disk-at", entry.second);
    for (const auto& image : scsiMore) media.emplace_back("--scsi", image);
    for (const auto& spec : usbSpecs) {
        UsbDevice::Kind kind;
        std::string image;
        bool readOnly;
        if (UsbDevice::parseSpec(spec, kind, image, readOnly) && kind == UsbDevice::Kind::Storage)
            media.emplace_back("USB disk image", std::move(image));
    }

    auto reservedOutput = [&](const std::string& path, std::size_t prior) -> const char* {
        for (std::size_t i = 0; i < prior; ++i) {
            const auto& [otherOpt, otherPath] = outputs[i];
            if (neost::hostfile::sameFile(path, otherPath)) return otherOpt;
        }
        return nullptr;
    };
    auto destinationConflict = [&](const std::string& path, std::size_t prior, bool replacesState)
        -> const char* {
        if (path.empty()) return nullptr;
        for (const auto& [source, image] : media)
            if (neost::hostfile::sameFile(path, image)) return source;
        if (!replacesState && neost::hostfile::sameFile(path, loadStatePath)) return "--load-state";
        return reservedOutput(path, prior);
    };
    for (std::size_t i = 0; i < outputs.size(); ++i) {
        const auto& [opt, path] = outputs[i];
        if (const char* conflict = destinationConflict(path, i, std::strcmp(opt, "--save-state") == 0)) {
            std::fprintf(stderr, "[headless] %s conflicts with %s: %s\n", opt, conflict, path.c_str());
            return 2;
        }
    }

    // Horloges de session AVANT la construction : tout ce qui convertit du temps réel en
    // cycles (IKBD, RTC, USB, son) part ainsi du bon quartz dès le premier événement.
    neost::pacing::Quartz quartz = neost::pacing::Quartz::Pal;
    if (!Machine::resolveQuartz(quartzSpec, machType, romPath, quartz)) {
        std::fprintf(stderr, "[headless] --quartz: unknown value '%s' "
                             "(pal, 32042, 32216, auto)\n", quartzSpec.c_str());
        return 2;
    }
    neost::pacing::setQuartzGlobal(quartz);
    if (machineHas68030(machType)) {
        if (!ramSpecified) ramBytes = 4u << 20;
    }
    if (ramBytes != machineRamBytes(machType, ramBytes)) {
        std::fprintf(stderr, "[headless] Invalid ST-RAM size for %s: %s\n", machineName(machType), ramLabel(ramBytes));
        return 2;
    }
    if (ttLanLocal && (machType != MachineType::Tt || ttLanLocal == ttLanPeer || saveStateTest || rewindTest)) {
        std::fprintf(stderr, "[headless] --tt-lan requires a TT, distinct ports and the normal frame loop\n");
        return 2;
    }
#ifndef NEOST_WITH_NET
    if (ttLanLocal) {
        std::fprintf(stderr, "[headless] --tt-lan: networking is disabled in this build\n");
        return 2;
    }
#endif
    // Falcon à 68040 générique (expérimental) : même RAM rapide que le TT, en $01000000.
    const bool falcon040 = machType == MachineType::Falcon && falconCpuIs040(falconCpu);
    const bool dfb1 = machType == MachineType::Falcon && falconCpu == FalconCpu::Dfb1;
    if (dfb1 && ttRamExplicit && ttRamBytes != (64u << 20) && ttRamBytes != (128u << 20)) {
        std::fprintf(stderr, "[headless] DFB1 requires 64m or 128m of local SDRAM\n");
        return 2;
    }
    if (dfb1 && !falconMhzExplicit) falconCpuMhz = 50;
    if (falconCpu != FalconCpu::Mc68030 && machType != MachineType::Falcon) {
        if (falconCpuFromCfg) falconCpu = FalconCpu::Mc68030;   // clé de neost.cfg : tolérée
        else {
            std::fprintf(stderr, "[headless] --falcon-cpu %s requires --machine falcon\n",
                         falconCpuName(falconCpu));
            return 2;
        }
    }
    if (ttRamFromCfg && machType != MachineType::Tt && !falcon040 && !dfb1) ttRamBytes = 0;
    if (ttRamBytes && machType != MachineType::Tt && !falcon040 && !dfb1) {
        std::fprintf(stderr, "[headless] --tt-ram requires --machine tt (or falcon with --falcon-cpu 68040)\n");
        return 2;
    }
    if (ttFloppySpecified && machType != MachineType::Tt) {
        std::fprintf(stderr, "[headless] --tt-floppy requires --machine tt\n");
        return 2;
    }
    Machine machine(ramBytes, cpuCore, machType);
    // Wakestate : --wakestate, sinon NEOST_WS (déjà pris par le Shifter), sinon wakestate= du cfg.
    if (const int ws = wakeStateOpt ? wakeStateOpt : glue::envWakeState() ? 0 : wakeStateCfg; ws >= 1 && ws <= 4) {
        machine.shifter.setWakeState(ws);
        if (machineHasWakeState(machType) && ws != 3) std::fprintf(stderr, "[headless] video wake state WS%d\n", ws);
    }
    // Un port hôte ne se publie qu'une fois : la NE2000, si elle est branchée, garde les publications.
    if (!ws.configure(machine, {slirpRestricted, natAllowLoopback,
                                ethernecFlag || netusbeeFlag ? std::string() : natForwards, netAllowDomains})) return 2;
    if (ws.clipboard) {
        machine.nf.getText = [&nfText] { return nfText; };
        machine.nf.putText = [&nfText](const std::string& text) {
            nfText = text;
            std::fprintf(stderr, "[natfeats] private clipboard updated (%zu bytes)\n", text.size());
        };
    }
    machine.bus.setTtHdFloppy(ttHdFloppy);
    if (machType == MachineType::Tt && !ttNvram.empty() &&
        !machine.bus.ttRtc().loadBatteryImage(ttNvram)) {
        std::fprintf(stderr, "[headless] Invalid tt_nvram image in configuration\n");
    }
    if (machType == MachineType::Falcon && !falconNvram.empty() &&
        !machine.bus.falconNvram().loadBatteryImage(falconNvram)) {
        std::fprintf(stderr, "[headless] Invalid falcon_nvram image in configuration\n");
        return 2;
    }
    if (deskMode >= 0) {
        // Mode de démarrage (NVRAM) ET mode du bureau (#E de l'INF virtuel) : TOS 4.04 démarre
        // dans le premier puis ouvre le bureau dans le second (docs/FALCON_BRINGUP.md).
        if (machType != MachineType::Falcon) {
            std::fprintf(stderr, "[headless] --desk-mode requires --machine falcon\n");
            return 2;
        }
        machine.bus.falconNvram().setBootVideoMode(uint16_t(deskMode));
        machine.gemdos.setDeskModeOverride(deskMode);
    }
    if (machType == MachineType::Falcon && !machine.setFalconCpu(falconCpu, falconCpuMhz)) {
        std::fprintf(stderr, "[headless] unsupported frequency %d MHz for %s\n", falconCpuMhz, falconCpuName(falconCpu));
        return 2;
    }
    if (ttRamBytes && !machine.setTtRamSize(ttRamBytes)) return 2;
    const int mfpPhase = Machine::mfpPhaseForSeed(mfpPhaseSeed);
    machine.setClocks(quartz, mfpPhase);
    if (quartz != neost::pacing::Quartz::Pal || mfpPhase != 0)
        std::fprintf(stderr, "[headless] clocks: quartz %s (%s, CPU %lld Hz) | MFP phase %d/64\n",
                     neost::pacing::quartzInfo(quartz).name, neost::pacing::quartzInfo(quartz).label,
                     (long long)neost::pacing::cpuHzInt(), mfpPhase);
    if (fpuPresent && falcon040) {
        // [B] M68040UM/AD Rév. 1, § 1 et annexe A : FPU intégrée au 68040, absente du LC040 ;
        // le support de la 68882 de la carte mère n'a plus d'interface coprocesseur.
        std::fprintf(stderr, "[headless] --fpu ignored: the %s has no coprocessor interface\n",
                     falconCpuName(falconCpu));
        fpuPresent = false;
        fpuModel.clear();
    }
    if (fpuPresent) {
        if (machType == MachineType::MegaSt || machType == MachineType::MegaSte || machType == MachineType::Falcon) machine.bus.setFpuPresent(true);
        else if (machType != MachineType::Tt)
            std::fprintf(stderr, "[headless] --fpu ignored: the FPU socket only exists "
                                 "on the Mega ST (SFP004 card), the Mega STE and the Falcon030\n");
    }
    // Modèle du coprocesseur : celui du TT est toujours là ; celui du Falcon seulement
    // avec --fpu (ou fpu=1 dans neost.cfg).
    if (!fpuModel.empty()) {
        if (machType == MachineType::Tt || (machType == MachineType::Falcon && fpuPresent)) {
            machine.cpu.setFpu68881(fpuModel == "68881");
            std::fprintf(stderr, "[headless] coprocessor: MC%s\n", fpuModel.c_str());
        } else if (machType != MachineType::Falcon) {
            std::fprintf(stderr, "[headless] --fpu %s ignored: the model applies to the TT and "
                                 "the Falcon030 coprocessor\n", fpuModel.c_str());
        }
    }
    if (falconMonitorArg >= 0 && machType != MachineType::Falcon && falconMonitorArg != 0) {
        std::fprintf(stderr, "[headless] --monitor rgb|vga|tv needs --machine falcon (use --mono elsewhere)\n");
        return 2;
    }
    if (falconMonitorArg < 0 && machType == MachineType::Falcon && !machineMono) falconMonitorArg = cfgFalconMonitor;
    if (falconMonitorArg > 0) machine.bus.falconMonitor = Bus::FalconMonitor(falconMonitorArg);
    machine.setFalconOutput(Crossbar::Output(falconOutputArg));
    machine.setTtSpeaker(ttSpeakerArg);
    if (falconExtClock) {
        // [B] Toolkit Hardware.21 et Hardware.26 : EXCLK, « External master clock », broche 26
        // du connecteur DSP ; 22,5792 MHz donne les 44,1 kHz du CD.
        if (machType != MachineType::Falcon) {
            std::fprintf(stderr, "[headless] --falcon-ext-clock needs --machine falcon\n");
            return 2;
        }
        machine.xbar.setExternalClockHz(falconExtClock);
        std::fprintf(stderr, "[headless] Falcon030 external clock: %lld Hz\n", falconExtClock);
    }
    // WAV PCM injecté (micro, « Audio In ») : paires G/D de 16 bits. [B] RIFF WAVE (Microsoft,
    // Multimedia Programming Interface and Data Specifications 1.0) : bloc « fmt » PCM, bloc
    // « data » ; 8 bits non signé, 16 bits signé petit-boutiste. Mono : la même voie à gauche
    // et à droite.
    auto loadPcmWav = [&](const std::string& path, const char* opt, std::vector<int16_t>& lr,
                          uint32_t& rate) -> bool {
        if (machType != MachineType::Falcon) {
            std::fprintf(stderr, "[headless] %s needs --machine falcon\n", opt);
            return false;
        }
        std::ifstream f(path, std::ios::binary);
        const std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        auto le16 = [&](size_t p) { return uint32_t(d[p] | d[p + 1] << 8); };
        auto le32 = [&](size_t p) { return le16(p) | le16(p + 2) << 16; };
        uint32_t fmt = 0, ch = 0, bits = 0;
        rate = 0;
        size_t data = 0, len = 0;
        if (d.size() >= 12 && !std::memcmp(d.data(), "RIFF", 4) && !std::memcmp(d.data() + 8, "WAVE", 4)) {
            for (size_t p = 12; p + 8 <= d.size();) {
                const uint32_t n = le32(p + 4);
                if (p + 8 + n > d.size()) break;
                if (!std::memcmp(d.data() + p, "fmt ", 4) && n >= 16) {
                    fmt = le16(p + 8); ch = le16(p + 10); rate = le32(p + 12); bits = le16(p + 22);
                } else if (!std::memcmp(d.data() + p, "data", 4)) { data = p + 8; len = n; }
                p += 8 + n + (n & 1);
            }
        }
        if (fmt != 1 || !data || ch < 1 || ch > 2 || (bits != 8 && bits != 16) || !rate) {
            std::fprintf(stderr, "[headless] %s: %s is not a PCM WAV (8/16-bit, mono/stereo)\n", opt, path.c_str());
            return false;
        }
        const size_t frame = ch * bits / 8, frames = len / frame;
        lr.assign(2 * frames, 0);
        for (size_t i = 0; i < frames; ++i)
            for (uint32_t c = 0; c < 2; ++c) {
                const size_t at = data + i * frame + (ch == 2 ? c : 0) * (bits / 8);
                lr[2 * i + c] = bits == 8 ? int16_t((int(d[at]) - 128) << 8) : int16_t(le16(at));
            }
        return true;
    };
    if (!falconMicWav.empty()) {
        // Prise micro du Falcon : un enregistrement lu à la date d'émulation (aucune capture
        // de l'hôte).
        std::vector<int16_t> lr;
        uint32_t rate = 0;
        if (!loadPcmWav(falconMicWav, "--falcon-mic", lr, rate)) return 2;
        const size_t frames = lr.size() / 2;
        machine.setFalconMic(std::move(lr), rate);
        std::fprintf(stderr, "[headless] Falcon030 microphone: %s (%zu frames at %u Hz)\n",
                     falconMicWav.c_str(), frames, rate);
    }
    if (!falconAudioInWav.empty()) {
        // Entrée « Audio In » du Falcon (Machine::falconAudioIn) : une seule voie, un WAV
        // stéréo y arrive mêlé.
        std::vector<int16_t> lr;
        uint32_t rate = 0;
        if (!loadPcmWav(falconAudioInWav, "--falcon-audio-in", lr, rate)) return 2;
        std::vector<int16_t> mono(lr.size() / 2);
        for (size_t i = 0; i < mono.size(); ++i) mono[i] = int16_t((int(lr[2 * i]) + lr[2 * i + 1]) / 2);
        std::fprintf(stderr, "[headless] Falcon030 Audio In: %s (%zu frames at %u Hz)\n",
                     falconAudioInWav.c_str(), mono.size(), rate);
        machine.setFalconAudioIn(std::move(mono), rate);
    }
    // Une sortie autre que celle par défaut se dit : le rejeu d'un neost.cfg (--from-cfg) se
    // vérifie ainsi (tools/check_headless_options.py).
    if (machType == MachineType::Falcon && falconOutputArg)
        std::fprintf(stderr, "[headless] Falcon030 sound heard: %s\n",
                     falconOutputArg == 1 ? "monitor" : "internal speaker");
    if (machType == MachineType::Tt && ttSpeakerArg)
        std::fprintf(stderr, "[headless] TT030 sound heard: internal speaker\n");
    // Auto-test de la machine Glue (bordures) : pas besoin de ROM/boot, on teste
    // directement la logique du Shifter contre les valeurs documentées d'Hatari.
    if (glueSelfTest) return machine.shifter.glueSelfTest() ? 0 : 1;
    if (spec512SelfTest) return machine.shifter.spec512SelfTest() ? 0 : 1;
    if (busSelfTest) return machine.bus.busSelfTest() ? 0 : 1;
    if (mfpSelfTest) return machine.mfp.mfpSelfTest() ? 0 : 1;
    if (serLoopSelfTest) return serialLoopbackSelfTest(machine);
    if (msaSelfTest) return machine.fdc.msaSelfTest() ? 0 : 1;
    if (rewindTest && !machine.fdc.mediaSelfTest()) return 1;
    // A39 : monte un dossier temporaire et jette des noms GEMDOS hostiles dessus.
    if (gemdosSelfTest) return machine.gemdos.sandboxSelfTest() ? 0 : 1;
    if (enecSelfTestFlag) return enecSelfTest(machine);
    if (usatanSelfTestFlag) return usatanSelfTest(machine);
    if (netusbeeSelfTestFlag) return netusbeeSelfTest(machine);
    if (slirpSelfTestFlag) return natSelfTest(machine);
    std::fprintf(stderr, "[headless] CPU core: %s | machine: %s | RAM: %s\n",
                 Cpu68k::coreName(machine.cpu.core()), machineName(machType), ramLabel(ramBytes));
    if (machType == MachineType::Tt)
        std::fprintf(stderr, "[headless] TT030: MC68030 + %s, %zu MiB TT-RAM\n",
                     machine.cpu.fpu68881() ? "MC68881" : "MC68882", ttRamBytes >> 20);
    if (falcon040)
        std::fprintf(stderr, "[headless] Falcon030 + generic %s at %d MHz (not a real card), %s, "
                     "%zu MiB fast RAM\n",
                     falconCpu == FalconCpu::Mc68LC040 ? "68LC040" : "68040", falconCpuMhz,
                     falconCpu == FalconCpu::Mc68LC040 ? "no FPU" : "on-chip FPU", ttRamBytes >> 20);
    else if (dfb1)
        std::fprintf(stderr, "[headless] Falcon030 + DFB1: MC68030 at 50 MHz, %zu MiB local SDRAM\n",
                     machine.bus.ttRam.size() >> 20);
    else if (machType == MachineType::Falcon)
        std::fprintf(stderr, "[headless] Falcon030: MC68030, 16-bit data bus, %s\n",
                     !fpuPresent ? "no FPU" : machine.cpu.fpu68881() ? "MC68881" : "MC68882");
    if (!machine.loadTos(romPath)) {
        std::fprintf(stderr, "[headless] cannot load %s\n", romPath.c_str());
        return 1;
    }
    // En mode serveur, « hello » ANNONCE les médias : démarrer sans la disquette
    // demandée servirait au pilote un bureau nu en lui affirmant qu'il a le jeu.
    // Sans --disk, la disquette par défaut est un confort : son absence (binaire installé,
    // autre répertoire, borne) laisse le lecteur vide sans faire échouer le run.
    // Lecteur B débranché (--drive-b off) : posé AVANT le boot, le TOS ne compte qu'un
    // lecteur. Une image --diskb n'y aurait aucun sens : refusée, et dit.
    machine.fdc.setDriveEnabled(1, driveB);
    if (!driveB && !diskBPath.empty()) {
        std::fprintf(stderr, "[headless] --diskb ignored: drive B is disconnected (--drive-b off)\n");
        diskBPath.clear();
    }
    if (diskPath.empty()) {
        std::fprintf(stderr, "[headless] drive A: empty (--no-disk)\n");
    } else if (std::error_code ec; !diskRequested && !std::filesystem::is_regular_file(diskPath, ec)) {
        std::fprintf(stderr, "[headless] drive A: empty (default %s not found)\n", diskPath.c_str());
        diskPath.clear();
    }
    // Le cache voisin de neost.cfg contient aussi les sauvegardes écrites
    // dans les disquettes extraites par le GUI. Le ZIP reste le support source.
    std::array<std::string, 2> floppySources;
    bool floppyOutputConflict = false;
    auto mountFloppy = [&](int drive, const std::string& path) {
        namespace ar = neost::archive;
        auto checkPath = [&](const char* role, const std::string& image) {
            if (const char* conflict = reservedOutput(image, outputs.size())) {
                floppyOutputConflict = true;
                std::fprintf(stderr, "[headless] %s conflicts with %s: %s\n",
                             role, conflict, image.c_str());
                return false;
            }
            return true;
        };
        if (!checkPath("floppy image", path)) return false;
        std::string image = path;
        if (ar::isArchiveName(path)) {
            std::vector<std::string> images;
            std::string error = "cannot read the archive";
            if (!ar::unpackFloppies(path, archiveCache(), images, &error)) {
                std::fprintf(stderr, "[headless] %s: %s\n", path.c_str(), error.c_str());
                return false;
            }
            image = std::move(images.front());
            if (!checkPath("floppy image", image)) return false;
        }
        if (!checkPath("floppy companion", Fdc::imageCompanionPath(image))) return false;
        if (!machine.fdc.loadImage(image, drive)) return false;
        floppySources[drive] = path;
        return true;
    };
    auto mountedFloppyConflict = [&](const std::string& path) -> const char* {
        for (int drive = 0; drive < 2; ++drive) {
            const auto& image = machine.fdc.mountedPath(drive);
            if (image.empty()) continue;
            if (neost::hostfile::sameFile(path, image)
                || (floppySources[drive] != image && neost::hostfile::sameFile(path, floppySources[drive])))
                return drive == 0 ? "mounted floppy A" : "mounted floppy B";
            if (neost::hostfile::sameFile(path, machine.fdc.mountedCompanionPath(drive)))
                return drive == 0 ? "floppy A companion" : "floppy B companion";
        }
        return nullptr;
    };
    const bool diskAOk = diskPath.empty() || mountFloppy(0, diskPath);
    // La disquette par défaut est suivie par git (issue #38 : écrasée par un test
    // d'écriture et livrée illisible) : ses écritures restent en RAM, l'invité n'y voit
    // aucune différence. Une disquette NOMMÉE (--disk) garde le write-through.
    if (diskAOk && !diskPath.empty() && !diskRequested) {
        machine.fdc.setDiskHostWriteBack(0, false);
        std::fprintf(stderr, "[headless] drive A: default %s, writes stay in RAM\n", diskPath.c_str());
    }
    const bool diskBOk = diskBPath.empty() || mountFloppy(1, diskBPath);
    if (floppyOutputConflict) return 2;
    // Un média DEMANDÉ et introuvable fait échouer le run dans TOUS les modes : sinon la
    // machine démarrait sans lui et rendait une capture « valide », code 0 — faux vert
    // pour tout outil qui ne vérifie pas le fichier avant de lancer.
    if ((diskRequested && !diskAOk) || !diskBOk) outFail = true;
    machine.fdc.setFastFdc(fastFdc);   // FDC rapide (--fastfdc) : accès disque ÷10
    machine.bus.stePadsWired = stePads;   // DB15 du STE : au repos sauf --ste-pads
    if (haveFdcSeed) machine.fdc.setIndexSeed(fdcSeed);
    // A14 : --disk-ro protège le FICHIER, pas la disquette. Les écritures continuent
    // d'aller dans l'image en RAM (le programme invité relit ce qu'il a écrit, rien
    // ne change pour lui) ; seul le write-through vers le fichier hôte est coupé.
    // Une protection en écriture, elle, changerait ce que le programme observe — et
    // donc la mesure. Le message est imprimé pour qu'un run archivé dise ce qu'il a fait.
    if (diskRo) {
        machine.fdc.setHostWriteBack(false);
        std::fprintf(stderr, "[headless] --disk-ro: floppy writes stay in RAM, "
                             "host image files are left untouched\n");
    }
    machine.fdc.setDmaFixture(dmaFixture);   // boîtier de test DMA (--dma-fixture, test D)
    // Disque dur GEMDOS (--gemdos) : installe la cartouche système à $FA0000 →
    // exclusif avec une cartouche externe (--cart), comme Hatari.
    if (!gemdosDir.empty()) {
        if (!cartPath.empty())
            std::fprintf(stderr, "[headless] --cart ignored: incompatible with --gemdos\n");
        // Dossier introuvable : la machine démarrait sans C:, code 0 (et --server
        // annonçait la session). Un média demandé et absent fait échouer le run.
        if (!machine.gemdos.setDirectory(gemdosDir)) outFail = true;
        machine.gemdos.setWriteProtect(gemdosRo);
        if (gemdosRo) std::fprintf(stderr, "[headless] GEMDOS drive write-protected (--gemdos-ro)\n");
    } else if (!cartPath.empty() && autoStart.empty()) {
        if (!machine.loadCart(cartPath)) outFail = true;   // cartouche $FA0000 demandée, introuvable
    }
    if (gemdosRo && gemdosDir.empty())
        std::fprintf(stderr, "[headless] --gemdos-ro ignored: requires --gemdos\n");
    // Démarrage automatique (--auto) : INF virtuel servi par la cartouche système.
    if (!autoStart.empty()) {
        if (!cartPath.empty() && gemdosDir.empty())
            std::fprintf(stderr, "[headless] --cart ignored: incompatible with --auto\n");
        if (!machine.gemdos.setAutoStart(autoStart)) return 2;
    }
    // Console GEMDOS (--console-log FILE) : le relevé passe par le trap #1 de la
    // cartouche système, donc n'existe qu'avec --gemdos.
    static FILE* consoleLog = nullptr;
    if (!consoleLogPath.empty()) {
        // Sortie demandée et non produite : code ≠ 0 (le relevé est LU par un runner).
        if (gemdosDir.empty()) {
            std::fprintf(stderr, "[headless] --console-log ignored: requires --gemdos\n");
            outFail = true;
        } else if (!(consoleLog = std::fopen(consoleLogPath.c_str(), "wb"))) {
            std::fprintf(stderr, "[headless] cannot open %s for the console\n", consoleLogPath.c_str());
            outFail = true;
        } else
            machine.gemdos.setConsoleSink([](const std::string& t) {
                std::fwrite(t.data(), 1, t.size(), consoleLog);
                std::fflush(consoleLog);
            });
    }
    // Imprimante Centronics (--printer FILE) : capture les octets imprimés dans FILE.
    if (!printerPath.empty()) {
        if (machine.setPrinterFile(printerPath))
            std::fprintf(stderr, "[headless] Centronics printer → %s\n", printerPath.c_str());
        else {
            std::fprintf(stderr, "[headless] cannot open %s for the printer\n", printerPath.c_str());
            outFail = true;
        }
    }
    // Imprimante FX-80 (--printer-pages DIR) : les octets imprimés deviennent des feuilles.
    if (!printerModel.empty() && !machine.setPrinterModel(printerModel)) {
        std::fprintf(stderr, "[headless] --printer-model %s: unknown model (fx80, rx80, jx80, lx800, "
                             "ex800, lx810, ap2000)\n", printerModel.c_str());
        return 2;
    }
    if (!printerPagesDir.empty()) {
        if (machine.setPrinterPages(printerPagesDir))
            std::fprintf(stderr, "[headless] %s printer → %s\n",
                         EscpPrinter::findModel(machine.printerModel().c_str())->name, printerPagesDir.c_str());
        else {
            std::fprintf(stderr, "[headless] cannot use %s for the printed pages\n", printerPagesDir.c_str());
            outFail = true;
        }
    }
    auto finishPrinter = [&](int rc) {
        if (!machine.closePrinterFile()) {
            std::fprintf(stderr, "[headless] FAILED printer capture %s (disk full?)\n", printerPath.c_str());
            rc = 1;
        }
        // La feuille en cours est éjectée ; une feuille non écrite est un échec.
        if (!machine.setPrinterPages(std::string())) {
            std::fprintf(stderr, "[headless] FAILED printed pages in %s (disk full?)\n", printerPagesDir.c_str());
            rc = 1;
        }
        return rc;
    };
    bool scsiMounted = false;
    for (int id = 0; id < TtScsi::kInitiatorId; ++id) {
        if (scsiMore[id].empty()) continue;
        if (machine.bus.machine != MachineType::Tt && !machineHasDmaScsi(machine.bus.machine)) {
            std::fprintf(stderr, "[headless] --scsi requires --machine tt or falcon\n");
            outFail = true;
            break;
        }
        if (!machine.bus.ttScsi.mount(scsiMore[id], id)) {
            std::fprintf(stderr, "[headless] --scsi: cannot mount %s on SCSI target %d\n",
                         scsiMore[id].c_str(), id);
            outFail = true;
        } else {
            scsiMounted = true;
        }
    }
    // Lecteur de CD-ROM SCSI (--scsi-cd) : une cible de plus, jamais sur l'ID d'un disque.
    if (scsiCdId >= 0) {
        if (machine.bus.machine != MachineType::Tt && !machineHasDmaScsi(machine.bus.machine)) {
            std::fprintf(stderr, "[headless] --scsi-cd requires --machine tt or falcon\n");
            outFail = true;
        } else if (!scsiMore[size_t(scsiCdId)].empty()) {
            std::fprintf(stderr, "[headless] --scsi-cd: SCSI target %d already holds a hard disk\n", scsiCdId);
            outFail = true;
        } else if (!machine.connectScsiCdRom(scsiCdId, scsiCdIso)) {
            std::fprintf(stderr, "[headless] --scsi-cd: cannot connect a CD-ROM drive on SCSI target %d%s%s\n",
                         scsiCdId, scsiCdIso.empty() ? "" : " with ", scsiCdIso.c_str());
            outFail = true;
        } else {
            std::fprintf(stderr, "[headless] SCSI target %d: CD-ROM drive%s\n", scsiCdId,
                         scsiCdIso.empty() ? " without a disc" : "");
        }
    }
    if (scsiMounted)
        std::fprintf(stderr, "[headless] %s SCSI: %d partition(s) detected\n",
                     machine.bus.machine == MachineType::Tt ? "TT" : "Falcon",
                     machine.bus.ttScsi.partitionCount());
    // Unités IDE du Falcon (--ide maître, --ide2 esclave) : images brutes dans l'ordre des
    // octets du disque (cf. io/FalconIde.hpp). Même règle que --disk si l'image manque.
    for (int unit = 0; unit < FalconIde::kUnits; ++unit) {
        if (ideImg[unit].empty()) continue;
        const char* opt = unit ? "--ide2" : "--ide";
        if (machine.bus.machine != MachineType::Falcon) {
            std::fprintf(stderr, "[headless] %s requires --machine falcon\n", opt);
            outFail = true;
        } else if (machine.ide.setByteOrder(unit, ideOrder[unit]), !machine.ide.mount(unit, ideImg[unit])) {
            std::fprintf(stderr, "[headless] %s: cannot mount %s\n", opt, ideImg[unit].c_str());
            outFail = true;
        }
    }
    // Lecteurs de CD-ROM ATAPI (--ide-cd), à la place d'un disque de la même unité.
    for (int unit = 0; unit < FalconIde::kUnits; ++unit) {
        if (!ideCdSet[size_t(unit)]) continue;
        if (machine.bus.machine != MachineType::Falcon) {
            std::fprintf(stderr, "[headless] --ide-cd requires --machine falcon\n");
            outFail = true;
        } else if (!ideImg[size_t(unit)].empty()) {
            std::fprintf(stderr, "[headless] --ide-cd: IDE unit %d already holds a hard disk\n", unit);
            outFail = true;
        } else if (!machine.connectIdeCdRom(unit, ideCd[size_t(unit)])) {
            std::fprintf(stderr, "[headless] --ide-cd: cannot connect a CD-ROM drive on IDE unit %d\n", unit);
            outFail = true;
        } else {
            std::fprintf(stderr, "[headless] Falcon IDE unit %d: ATAPI CD-ROM drive%s\n", unit,
                         ideCd[size_t(unit)].empty() ? " without a disc" : "");
        }
    }
    if (machine.bus.machine == MachineType::Falcon && (machine.ide.present(0) || machine.ide.present(1)))
        std::fprintf(stderr, "[headless] Falcon IDE: %d partition(s) detected\n", machine.ide.partitionCount());
    // Son des lecteurs de CD (--cd-audio, cd_audio= du cfg) : configuration, hors état.
    // Le cfg est commun aux machines : « mic » choisi sur le Falcon reste écrit pour le TT, où
    // il ne mène nulle part (pas d'entrée audio) — un avertissement, pas un échec.
    if (!cdAudioArg.empty()) {
        if ((cdAudioArg == "mic" || cdAudioArg == "audioin") && machine.bus.machine != MachineType::Falcon)
            std::fprintf(stderr, "[headless] WARNING: CD drive audio on a Falcon030 audio input: this machine has "
                                 "none, the CD is not heard\n");
        machine.setCdAudioRoute(Machine::cdAudioRouteNamed(cdAudioArg));
        std::fprintf(stderr, "[headless] CD drive audio: %s\n", cdAudioArg.c_str());
    }
    // Disque dur ACSI (--acsi/--hd) : le TOS détecte le périphérique, lit la table de
    // partitions et monte les partitions FAT (C:, D:…). Indépendant du GEMDOS HD.
    // Image introuvable : même règle que --disk — le run échoue au lieu de démarrer
    // sans disque dur en rendant 0 (et --server refuse de démarrer).
    auto acsiMount = [&](const std::string& img, int target, const char* opt) {
        if (img.empty()) return false;
        // [B] SG C303062-001 § 2.1.6 : le DMA du Falcon sert le 5380 et l'AJAX ; pas de
        // port ACSI (HCS sélectionne le 5380, cf. Fdc.cpp « SCSI du Falcon030 »).
        if (machine.bus.machine == MachineType::Falcon) {
            std::fprintf(stderr, "[headless] %s: the Falcon030 has no ACSI port (use --scsi or --ide)\n", opt);
            outFail = true;
            return false;
        }
        if (machine.fdc.mountAcsi(img, target)) return true;
        std::fprintf(stderr, "[headless] %s: cannot mount %s on ACSI target %d\n",
                     opt, img.c_str(), target);
        outFail = true;
        return false;
    };
    if (acsiMount(acsiImg, 0, "--acsi"))
        std::fprintf(stderr, "[headless] ACSI: %d partition(s) detected\n",
                     machine.fdc.acsiPartitionCount());
    // UltraSatan (--ultrasatan…) : 2 slots SD sur les cibles N/N+1. Une image --acsi
    // déjà montée sur la cible 0 reste en place (= slot 1 quand N = 0).
    if (ultrasatan) {
        if (ultrasatanId < 0 || ultrasatanId > 6) {
            std::fprintf(stderr, "[headless] --ultrasatan-id must be 0-6\n");
            return 2;
        }
        machine.enableUltraSatan(ultrasatanId);
        if (acsiMount(sd1Img, ultrasatanId, "--sd1"))
            std::fprintf(stderr, "[headless] UltraSatan slot 1: %s\n", sd1Img.c_str());
        if (acsiMount(sd2Img, ultrasatanId + 1, "--sd2"))
            std::fprintf(stderr, "[headless] UltraSatan slot 2: %s\n", sd2Img.c_str());
        std::fprintf(stderr, "[headless] UltraSatan on ACSI targets %d-%d (%d partition(s))\n",
                     ultrasatanId, ultrasatanId + 1, machine.fdc.acsiPartitionCount());
    }
    machine.mfp.setColorMonitor(!machineMono);   // --mono → moniteur mono (haute rés)

    // Capture du port série (RS-232) : les ROMs de diagnostic y impriment leur
    // rapport. On l'affiche sur stderr en fin d'exécution.
    std::string serialOut;
    machine.mfp.setSerialSink([&serialOut](uint8_t b) { serialOut.push_back(char(b)); });
#ifdef NEOST_WITH_NET
    // Modem Hayes (--modem) : commandes AT sur l'USART → pont TCP réel. Le sink
    // série CHAÎNE la capture de verdicts (inchangée) et le modem.
    std::unique_ptr<HayesModem> modem;
    // Détruit avant modem : la machine ne garde pas l'adresse du modem libéré.
    struct ModemWiring {
        Machine& m;
        const std::unique_ptr<HayesModem>& modem;
        ~ModemWiring() {
            if (modem) { m.setRs232LineSink({}); m.mfp.setSerialSink({}); m.mfpTt.setSerialSink({}); m.scc.setSerialSink({}); }
        }
    } modemWiring{machine, modem};
    if (!modemListen.empty() && !modemFlag) {
        std::fprintf(stderr, "[headless] --modem-listen requires --modem\n");
        return 2;
    }
    if (modemFlag && modemScc && machine.bus.machine != MachineType::MegaSte
        && machine.bus.machine != MachineType::Tt && machine.bus.machine != MachineType::Falcon) {
        std::fprintf(stderr, "[headless] --modem-port modem2 requires a machine with an SCC "
                             "(Mega STE, TT or Falcon)\n");
        return 2;
    }
    if (modemFlag && modemSerial1 && machine.bus.machine != MachineType::Tt) {
        std::fprintf(stderr, "[headless] --modem-port serial1 requires --machine tt\n");
        return 2;
    }
    if (modemFlag && modemScc) {
        // [B] Atari TT030 Hardware Reference Manual, juin 1990, § III.3, p. 13 du PDF : le
        //     canal B du SCC est le port RS-232 « Modem 2 ». La sonnerie va au MFP2 du TT ou au MFP du
        //     Falcon ; sur Mega STE elle n'est reliée à rien (Machine::setModem2RingIndicator).
        std::function<void(bool)> ring = [&machine](bool on) { machine.setModem2RingIndicator(on); };
        modem = std::make_unique<HayesModem>(makeSccModemPort(machine.scc, 1, std::move(ring)));
        HayesModem* m = modem.get();
        // Le puits du SCC chaîne les captures --scc-dump/--scc-a-dump (posées plus bas).
        machine.scc.setSerialSink([m](int ch, uint8_t b) { if (ch == 1) m->onTx(b); }, 2);   // voie B
        if (!m->setAllowedDomains(netAllowDomains)) {
            std::fprintf(stderr, "[headless] --net-allow-domains: invalid list '%s'\n",
                         netAllowDomains.c_str());
            return 1;
        }
        std::fprintf(stderr, "[headless] Hayes modem on Modem 2 (SCC channel B, ATDT host:port)%s\n",
                     netAllowDomains.empty() ? "" : ", domain allowlist on");
    } else if (modemFlag && modemSerial1) {
        // [B] Atari TT030 Hardware Reference Manual, juin 1990, § III.4 (p. 15 du PDF) :
        //     Serial 1 est l'USART du MFP-2, en trois fils ; ni DTR ni DCD n'y sont câblés,
        //     le modem ne voit donc pas le port A du PSG et ne pilote aucune ligne GPIP.
        modem = std::make_unique<HayesModem>(makeMfpModemPort(machine.mfpTt, false));
        HayesModem* m = modem.get();
        machine.mfpTt.setSerialSink([m](uint8_t b) { m->onTx(b); });
        if (!m->setAllowedDomains(netAllowDomains)) {
            std::fprintf(stderr, "[headless] --net-allow-domains: invalid list '%s'\n",
                         netAllowDomains.c_str());
            return 1;
        }
        std::fprintf(stderr, "[headless] Hayes modem on TT Serial 1 (ATDT host:port)%s\n",
                     netAllowDomains.empty() ? "" : ", domain allowlist on");
    } else if (modemFlag) {
        modem = std::make_unique<HayesModem>(machine.mfp);
        HayesModem* m = modem.get();
        machine.mfp.setSerialSink([&serialOut, m](uint8_t b) {
            serialOut.push_back(char(b));
            m->onTx(b);
        });
        machine.setRs232LineSink([m](uint8_t a) { m->onPortA(a); });   // DTR, reset
        if (!m->setAllowedDomains(netAllowDomains)) {
            std::fprintf(stderr, "[headless] --net-allow-domains: invalid list '%s'\n",
                         netAllowDomains.c_str());
            return 1;
        }
        std::fprintf(stderr, "[headless] Hayes modem on RS-232 (ATDT host:port)%s\n",
                     netAllowDomains.empty() ? "" : ", domain allowlist on");
    }
    if (modem && !modemListen.empty()) {
        // Écoute locale par défaut : 0.0.0.0 doit être demandé, l'émulateur n'ouvre pas
        // de port au réseau sans qu'on le lui dise.
        std::string addr = "127.0.0.1", portText = modemListen;
        if (const auto colon = modemListen.rfind(':'); colon != std::string::npos) {
            addr = modemListen.substr(0, colon);
            portText = modemListen.substr(colon + 1);
        }
        const bool portOk = !portText.empty() && portText.size() <= 5
            && portText.find_first_not_of("0123456789") == std::string::npos
            && std::stoi(portText) <= 65535;
        if (!portOk || (addr != "127.0.0.1" && addr != "0.0.0.0")) {
            std::fprintf(stderr, "[headless] --modem-listen: expected [127.0.0.1:|0.0.0.0:]PORT, got '%s'\n",
                         modemListen.c_str());
            return 2;
        }
        std::string err;
        if (!modem->listen(std::stoi(portText), addr == "127.0.0.1", err)) {
            std::fprintf(stderr, "[headless] --modem-listen: %s\n", err.c_str());
            return 1;
        }
        std::fprintf(stderr, "[headless] Hayes modem answers calls on %s:%d\n", addr.c_str(),
                     modem->listenPort());
    }
#else
    if (modemFlag)
        std::fprintf(stderr, "[headless] --modem ignored: no network backend in this build\n");
#endif
    // EtherNEC (--ethernec) : NE2000 sur le port cartouche, backend boucle locale
    // (aucune E/S réseau). Exclusif d'une cartouche montée.
    NetBackendLoop enecLoop;
    NatBackend   natNet;
    if ((ethernecFlag || netusbeeFlag) && slirpFlag) {
        if (natNet.open(NatBackend::Options{slirpRestricted, natAllowLoopback, natForwards,
                                            netAllowDomains})) {
            machine.ne2000.setBackend(&natNet);
        } else {
            std::fprintf(stderr, "[headless] --nat: %s\n",
                         natNet.lastError().c_str());
            return 1;
        }
    }
    if (ethernecFlag || netusbeeFlag) {
        if (!slirpFlag) machine.ne2000.setBackend(&enecLoop);
        const bool ok = netusbeeFlag ? machine.enableNetUsbee() : machine.enableEtherNec();
        if (ok)
            std::fprintf(stderr, "[headless] %s on the cartridge port\n",
                         netusbeeFlag ? "NetUSBee (NE2000 + ISP1160 USB)" : "EtherNEC (NE2000)");
        else {
            // Matériel demandé et absent : même règle qu'un média (--disk, --cart).
            std::fprintf(stderr, "[headless] --%s refused: the cartridge port is in use\n",
                         netusbeeFlag ? "netusbee" : "ethernec");
            outFail = true;
        }
    } else if (slirpFlag && !ws.ethernet) {
        std::fprintf(stderr, "[headless] --nat ignored: needs --ethernec or --netusbee\n");
    }
    for (unsigned port = 0; port < 2; ++port) if (!usbSpecs[port].empty()) {
        UsbDevice::Kind kind; std::string path; bool ro;
        if (!machine.netUsbeeEnabled() || !UsbDevice::parseSpec(usbSpecs[port], kind, path, ro) ||
            !machine.isp1160.attach(port, kind, path, ro)) {
            std::fprintf(stderr, "[headless] USB port %u: cannot attach '%s' (requires --netusbee and a valid device/image)\n", port + 1, usbSpecs[port].c_str());
            return 1;
        }
    }
    // Clé du jeu (disks/dongles.txt à côté de l'image, sinon table livrée) : comme le
    // GUI, seulement les emplacements vides — --dongle / --plug explicites priment.
    // ⚠ APRÈS l'activation réseau : la clé cartouche est exclusive de l'EtherNEC, et
    // brancher la table AVANT laissait les deux cohabiter (setDongle n'avait alors
    // rien à refuser). Un drapeau explicite doit primer sur un branchement déduit
    // d'un NOM DE FICHIER — ici setDongle refuse, et --ethernec l'emporte.
    if (!noAutoDongle && !diskPath.empty()) {
        std::string text;
        const std::string tbl = (std::filesystem::path(diskPath).parent_path() / "dongles.txt").string();
        if (std::ifstream in(tbl); in) text.assign(std::istreambuf_iterator<char>(in), {});
        else text = neost::defaultDongleTable();
        for (const auto& r : neost::matchDongleRules(neost::parseDongleTable(text), diskPath)) {
            if (r.cart) { if (!machine.dongle.attached() && machine.setDongle(r.key)) std::fprintf(stderr, "[headless] auto-plug: cartridge key %d (dongles.txt)\n", int(r.key)); }
            else if (machine.ports.at(r.port) == PortDevices::Device::None && machine.plugPort(r.port, r.dev))
                std::fprintf(stderr, "[headless] auto-plug: %s on %s (dongles.txt)\n", PortDevices::label(r.dev), PortDevices::portId(r.port));
        }
    }
    // Clé Steinberg (--dongle) : répond dans $FB0000-$FBFFFF, invisible du TOS.
    if (!dongleModel.empty()) {
        CartridgeKey::Model m = CartridgeKey::Model::None;
        if      (dongleModel == "cubase3") m = CartridgeKey::Model::Cubase3;
        else if (dongleModel == "cubase2") m = CartridgeKey::Model::Cubase2;
        else if (dongleModel == "auto")    m = CartridgeKey::Model::Auto;
        else if (dongleModel == "notator") m = CartridgeKey::Model::Notator;
        else { std::fprintf(stderr, "[headless] --dongle %s: unknown model (cubase2, cubase3, auto, notator)\n", dongleModel.c_str()); return 2; }
        if (machine.setDongle(m))
            std::fprintf(stderr, "[headless] cartridge key (%s) on /ROM3 $FB0000\n", dongleModel.c_str());
        else {
            std::fprintf(stderr, "[headless] --dongle refused: EtherNEC/NetUSBee decode the whole cartridge window\n");
            outFail = true;
        }
    }
    // Oracle de rejeu (--key-replay) : la trace est confrontée à la machine d'état de
    // la clé, sans machine — on sort aussitôt. Cf. CartridgeKey::replay.
    static FILE* keyLog = nullptr;
    if (!keyReplayPath.empty()) {
        if (!machine.dongle.attached()) { std::fprintf(stderr, "[headless] --key-replay needs --dongle MODEL\n"); return 2; }
        char err[160];
        const int n = machine.dongle.replay(keyReplayPath.c_str(), err, sizeof err);
        if (n < 0) { std::fprintf(stderr, "[headless] --key-replay: cannot read %s\n", keyReplayPath.c_str()); return 2; }
        std::fprintf(stderr, "[headless] key replay %s: %d mismatch(es)%s%s\n", keyReplayPath.c_str(), n,
                     n ? " - first: " : "", n ? err : "");
        return n ? 1 : 0;
    }
    if (!keyLogPath.empty()) {
        keyLog = std::fopen(keyLogPath.c_str(), "w");
        if (!keyLog) { std::fprintf(stderr, "[headless] --key-log: cannot write %s\n", keyLogPath.c_str()); return 2; }
        machine.dongle.setLog(keyLog);
    }
    // Périphériques des ports (--plug / --adapter) : cf. io/PortDevices.hpp.
    for (const auto& [portId, devId] : plugs) {
        const PortDevices::Device d = PortDevices::fromId(devId.c_str());
        if (d == PortDevices::Device::None) {
            std::fprintf(stderr, "[headless] --plug %s: unknown device (", devId.c_str());
            for (int i = 1; i < int(PortDevices::Device::Count); ++i)
                std::fprintf(stderr, "%s%s", i > 1 ? ", " : "", PortDevices::id(PortDevices::Device(i)));
            std::fprintf(stderr, ")\n");
            return 2;
        }
        bool ok = true;
        const PortDevices::Port p = portId.empty() ? PortDevices::defaultPort(d) : PortDevices::portFromId(portId.c_str(), &ok);
        if (!ok) { std::fprintf(stderr, "[headless] --plug %s: unknown port (joy0, joy1, rs232, printer, cartbutton)\n", portId.c_str()); return 2; }
        if (!machine.plugPort(p, d)) { std::fprintf(stderr, "[headless] --plug: %s does not fit the %s port\n", devId.c_str(), PortDevices::portId(p)); return 2; }
        std::fprintf(stderr, "[headless] %s: %s\n", PortDevices::portId(p), PortDevices::label(d));
    }
    // Anneau MIDI réseau (--midi-net) : MIDI OUT → UDP → pair aval ; datagrammes
    // de l'amont → MIDI IN. Débranche le bouclage interne de l'ACIA MIDI.
    //
    // --midi-in-device : un appareil RÉEL de la machine hôte entre dans le MIDI IN du
    // ST. Le pendant sortant n'est PAS ici : côté OUT, le headless a déjà --midi-dump,
    // qui capture ce que le ST envoie sans dépendre du matériel branché — c'est ce
    // qu'un test veut. Choisir une destination matérielle reste un réglage du GUI.
    MidiInHost midiIn;
    if (!midiInDevices.empty()) {
        const std::size_t n = midiIn.setDevices(midiInDevices);
        if (n) {
            // L'ACIA tire les octets à 31250 bauds (Scheduler::MIDI_RX), pas une
            // rafale par trame : cf. MidiAcia::setRxSource. Plusieurs appareils sont
            // FUSIONNÉS aux frontières de messages (cf. MidiInHost).
            machine.midi.setRxSource([&midiIn](uint8_t& b) { return midiIn.tryPop(b); });
            std::fprintf(stderr, "[headless] MIDI IN <- %zu device(s) merged\n", n);
        }
        if (n != midiInDevices.size())
            std::fprintf(stderr, "[headless] --midi-in-device: %zu of %zu not found "
                         "(--midi-list to see what is plugged in)\n",
                         midiInDevices.size() - n, midiInDevices.size());

    }
#ifdef NEOST_WITH_NET
    TtLan ttLan(machine.scc, machine.psg);
    if (ttLanLocal) {
        if (!ttLan.open(ttLanLocal, ttLanPeer)) {
            std::fprintf(stderr, "[headless] --tt-lan: cannot bind local UDP port %d\n", ttLanLocal);
            return 2;
        }
        std::fprintf(stderr, "[headless] TT LAN: UDP 127.0.0.1:%d <-> 127.0.0.1:%d\n",
                     ttLanLocal, ttLanPeer);
    }
    std::unique_ptr<MidiRing> midiRing;
    // Détruit avant midiRing : aucun callback de la machine ne doit conserver
    // l'adresse de l'anneau une fois son socket et son tampon libérés.
    struct MidiRingWiring {
        MidiAcia& acia;
        const std::unique_ptr<MidiRing>& ring;
        ~MidiRingWiring() {
            if (!ring) return;
            acia.setRxSource({});
            acia.setMidiSink({});
            acia.setMidiSinkTimed({});
        }
    } midiRingWiring{machine.midi, midiRing};
    if (!midiNetPeer.empty()) {
        midiRing = std::make_unique<MidiRing>();
        if (midiRing->open(midiNetPeer, midiNetListen)) {
            MidiRing* r = midiRing.get();
            machine.midi.setMidiSink([r](uint8_t b) { r->sendByte(b); });
            // Un seul câble DIN IN : l'anneau remplace l'appareil hôte lorsqu'il
            // est réellement ouvert. La collecte UDP reste à la trame ; MIDI_RX
            // consomme le tampon au débit série, sans syscall par octet.
            if (midiIn.isOpen())
                std::fprintf(stderr, "[headless] MIDI ring overrides host MIDI IN device(s)\n");
            machine.midi.setRxSource([r](uint8_t& b) { return r->tryPop(b); });
            std::fprintf(stderr, "[headless] MIDI ring: OUT->%s, IN<-udp:%d\n",
                         midiNetPeer.c_str(), midiNetListen);
        } else {
            std::fprintf(stderr, "[headless] --midi-net: cannot open the UDP ring (unknown host or "
                                 "port %d busy)\n", midiNetListen);
            midiRing.reset();
            return 1;
        }
    }
#else
    if (!midiNetPeer.empty())
        std::fprintf(stderr, "[headless] --midi-net ignored: no network backend in this build\n");
#endif
    // --midi-dump : chaque octet émis par l'ACIA MIDI, daté de son cycle 68000 (horloge
    // continue du Scheduler, 8 021 248 Hz). C'est la vérité terrain d'un séquenceur : ce
    // que Cubase a réellement envoyé et QUAND — à comparer au morceau qu'on lui a donné.
    // Journal texte volontairement brut (un outil Python en fait un SMF) pour rester
    // lisible au `diff` et indépendant de tout parseur MIDI côté C++.
    std::string sccDump, sccADump, serial1Dump;
    if (!sccDumpPath.empty() || !sccADumpPath.empty()) {
        // [B] Atari TT030 Hardware Reference Manual, § III.3 (p. 13 du PDF) : PA7 du PSG à 0
        //     route le canal A vers la prise LAN, les broches de la prise non choisie restent
        //     inactives. La capture Serial 2 ne garde donc que ce qui sort avec PA7 haut.
        const bool tt = machine.bus.machine == MachineType::Tt;
        // Le modem n'existe que dans un build avec réseau hôte (NEOST_WITH_NET) : il se
        // branche par une fonction, pour que ce bloc compile sans son type.
        std::function<void(uint8_t)> sccModemTx;
#ifdef NEOST_WITH_NET
        if (modemFlag && modemScc)
            sccModemTx = [m = modem.get()](uint8_t b) { m->onTx(b); };
#endif
        machine.scc.setSerialSink([&sccDump, &sccADump, &machine, tt, sccModemTx](int ch, uint8_t b) {
            if (ch == 1) {
                sccDump.push_back(char(b));
                if (sccModemTx) sccModemTx(b);
            } else if (tt && !((machine.psg.regs_[7] & 0x40) && (machine.psg.portALines() & 0x80) == 0)) {
                sccADump.push_back(char(b));
            }
        }, (sccADumpPath.empty() ? 0u : 1u) | (sccDumpPath.empty() && !sccModemTx ? 0u : 2u));   // voies capturées
    }
    if (!serial1DumpPath.empty()) {
        if (machine.bus.machine != MachineType::Tt) {
            std::fprintf(stderr, "[headless] --serial1-dump requires --machine tt\n");
            return 2;
        }
        if (modemFlag && modemSerial1) {
            std::fprintf(stderr, "[headless] --serial1-dump and --modem-port serial1 share the port\n");
            return 2;
        }
        machine.mfpTt.setSerialSink([&serial1Dump](uint8_t b) { serial1Dump.push_back(char(b)); });
    }
    std::vector<std::pair<int64_t, uint8_t>> midiDump;
    if (!midiDumpPath.empty()) {
        // Le puits daté a priorité sur le puits simple (MidiAcia::write) : on relaie
        // donc nous-mêmes vers l'anneau MIDI s'il est branché.
        std::function<void(uint8_t)> relay;
#ifdef NEOST_WITH_NET
        if (midiRing) relay = [r = midiRing.get()](uint8_t b) { r->sendByte(b); };
#endif
        machine.midi.setMidiSinkTimed([&midiDump, relay](uint8_t b, int64_t cyc) {
            midiDump.emplace_back(cyc, b);
            if (relay) relay(b);
        });
    }

    Tracer tracer;
    auto attachTrace = [&] {
        if (!tracer.open(tracePath)) {
            std::fprintf(stderr, "[headless] cannot open the trace %s\n", tracePath.c_str());
            return false;
        }
        tracer.setLogRegs(regs);
        tracer.setLogRegs030(regs030);
        tracer.setLogInterrupts(irq);
        machine.cpu.setTracer(&tracer);
        return true;
    };
    if (!tracePath.empty() && (traceFrom < 0 || serverMode || rewindTest || saveStateTest)
        && !attachTrace()) return finishPrinter(1);

    // --heatmap / --heatmap-top : carte attachée avant le reset, pour voir le boot
    // entier. Le garde la détache avant sa destruction (sorties anticipées comprises).
    HeatMap heatMap;
    struct HeatDetach { Machine& m; bool on; ~HeatDetach() { if (on) m.attachHeatMap(nullptr); } }
        heatDetach{machine, !heatmapPath.empty() || heatmapTop > 0};
    if (heatDetach.on) {
        heatMap.setDetail(heatmapTop > 0 || heatmapOpt.cumulative);   // comptes : top N, mode cumulé
        machine.attachHeatMap(&heatMap);
    }

    if (!ikbdRom.empty() && !machine.ikbd.loadMcuRom(ikbdRom)) {
        std::fprintf(stderr, "--ikbd-rom: %s is not the 4 KB HD6301V1 keyboard ROM of the Atari ST\n", ikbdRom.c_str());
        return 2;
    }

    // Mode déterministe absolu : les horloges de date (RTC Mega ST(E), IKBD, UltraSatan)
    // doivent être constantes. Sinon EmuTOS STE affiche l'heure système réelle sur le
    // bureau, ce qui casse la comparaison pixel au pixel (test `etos_ste_boot`).
    machine.freezeHostClocks();

    machine.reset();
    if (midiLoopbackCfg) {   // --from-cfg midi_loopback=1 : la fiche MIDI OUT→IN du GUI
        machine.midi.setLoopback(true);
        std::fprintf(stderr, "[headless] MIDI loopback cable plugged (midi_loopback=1)\n");
    }

    // Joystick maintenu (--joy) : pose l'état hôte sur l'IKBD (lu aux interrogations
    // $16 et au report auto $14). Constant pour tout le run — utile pour piloter un
    // jeu (« tient le feu/une direction ») ou valider le chemin de report joystick.
    if (haveJoy) {
        machine.ikbd.setJoystick(joy0Hold, joy1Hold);
        machine.bus.setStePadInput(joy0Hold, joy1Hold);   // joypads STE ($FF9200/02)
        std::fprintf(stderr, "[headless] joystick held: port1=$%02X port0=$%02X\n",
                     joy1Hold, joy0Hold);
    }

    // Dump audio (--sound-dump) : LA chaîne de mixage du projet (core/AudioMix.cpp,
    // partagée avec le GUI et le frontend web) — YM2149 horodaté (modèle push) +
    // DMA STE + gains/tonalité LMC1992 — mais débit EXACT (frameCycles × 48 kHz /
    // CPU_HZ, report fractionnaire) sans asservissement d'anneau (pas de
    // périphérique). Couvre la boucle --frames.
    constexpr uint32_t kDumpRate = 48000;
    std::vector<int16_t> dumpPcm;                 // stéréo entrelacé s16
    neost::FrameMixBuffers dumpBuf;
    int64_t dumpCarry = -1;
    YmDump ymDump(machine.psg);
    const bool soundDump = !soundDumpPath.empty();
    if (soundDump) {
        machine.armAudioClocks();
        // Plafonné : reserve() n'est qu'une optimisation, et --frames n'est borné que
        // par le bas — « --frames 90000000 --sound-dump » demandait 320 Go et mourait
        // sur std::bad_alloc (SIGABRT + core) avant d'émuler la moindre trame.
        dumpPcm.reserve(std::min<std::size_t>(std::size_t(frames) * kDumpRate / 50 * 2,
                                              64u << 20));
    }
    auto dumpFrame = [&]() {
        const int64_t fc = machine.frameCycles();
        const int64_t hz = neost::pacing::cpuHzInt();
        if (dumpCarry < 0) {
            // Le premier bloc peut suivre un chargement d’état. Reprendre la
            // fraction à la date théorique de début de trame, sans le dépassement
            // de la dernière instruction. Réduire avant de multiplier par 48 kHz.
            const int64_t start = machine.sched.liveNow() - machine.frameRelCycle();
            dumpCarry = (start % hz) * kDumpRate % hz;
        }
        dumpCarry += fc * kDumpRate;
        const int n = int(dumpCarry / hz);
        dumpCarry %= hz;
        if (n <= 0) return;
        float* st = neost::mixEmulatedFrame(machine.psg, &machine.dmasnd,
                                            machineHasDmaSound(machine.bus.machine),
                                            uint32_t(n), kDumpRate, fc, dumpBuf,
                                            1.0f, 1.0f, machine.falconAudio());
        if (!st) return;
        for (int i = 0; i < 2 * n; ++i) {         // clamp → s16 (comme l'anneau GUI)
            float s = st[i];
            if (s >  1.0f) s =  1.0f;
            if (s < -1.0f) s = -1.0f;
            dumpPcm.push_back(int16_t(std::lround(s * 32767.0f)));
        }
    };

    // Sans --sound-dump, personne ne lit les paires du DAC du Falcon : les jeter à chaque
    // trame, comme le fait le mélange du GUI, sinon l'anneau (16 384 paires) se remplit et
    // voyage dans chaque état (196 Ko ; relecture du 2026-12-04). Le PSG et le son DMA du
    // ST gardent leur chemin d'avant.
    auto drainFalconAudio = [&]() {
        if (const neost::FalconAudio* fa = machine.falconAudio(); fa && fa->crossbar) fa->crossbar->discardAudio(fa->t1);
    };

    // Exécution déterministe : nombre fixe de trames (pas de Date/random/sleep).
    // Symboles (débogueur) : charge la table puis résout les breakpoints par nom.
    if (!symbolsPath.empty()) {
        if (symbols.load(symbolsPath, symBase, machine.bus.addressMask()))
            std::fprintf(stderr, "[headless] symbols: %zu loaded from %s\n",
                         symbols.count(), symbolsPath.c_str());
        else {
            std::fprintf(stderr, "[headless] symbols: failed to load %s\n", symbolsPath.c_str());
            outFail = true;
        }
    }
    // Restaure un état AVANT de tourner (config machine identique requise). Placé
    // AVANT les auto-tests --save-state-test / --rewind-test : ils l'ignoraient, et
    // « --load-state scène.state --save-state-test » testait le boot à froid en vert.
    if (!loadStatePath.empty()) {
        // Un échec DOIT teinter le code de sortie, comme toutes les autres E/S fichier :
        // sinon un runner d'oracle « restaurer l'état → tourner N trames → diffier »
        // repart d'un boot à froid et rend un vert silencieux sur la mauvaise scène.
        if (!machine.loadStateFile(loadStatePath)) {
            std::fprintf(stderr, "[headless] FAILED to restore state %s\n", loadStatePath.c_str());
            if (!machine.lastStateError().empty())
                std::fprintf(stderr, "[headless] reason: %s\n", machine.lastStateError().c_str());
            outFail = true;
        } else {
            std::fprintf(stderr, "[headless] state restored from %s\n", loadStatePath.c_str());
            // --joy est posé AVANT ce point (après reset) mais l'état restauré
            // rétablit hostJoy_/stePads sauvegardés (généralement neutres) : sans
            // cette repose, « --load-state titre.state --joy 0x80 » n'appuyait
            // jamais le feu, silencieusement.
            if (haveJoy) {
                machine.ikbd.setJoystick(joy0Hold, joy1Hold);
                machine.bus.setStePadInput(joy0Hold, joy1Hold);
                std::fprintf(stderr, "[headless] joystick re-applied after restore: port1=$%02X port0=$%02X\n",
                             joy1Hold, joy0Hold);
            }
        }
    }
    // Les deux auto-tests sortent AVANT le bilan de fin de run : un média demandé et
    // introuvable (--disk, --acsi, --gemdos…) ou un --load-state refusé y rendait 0 —
    // le test passait sur une autre machine que celle demandée. Refus explicite.
    if ((rewindTest || saveStateTest) && outFail) {
        std::fprintf(stderr, "[headless] %s refused: a startup step failed (see above) — "
                             "the test would not run on the machine you asked for\n",
                     rewindTest ? "--rewind-test" : "--save-state-test");
        return 1;
    }
    // Retour arrière : on reprend un instantané de l'anneau, l'état doit être celui de
    // l'instant visé à l'octet, et la partie rejouée depuis là doit retomber au même point.
    if (rewindTest) {
        constexpr int kInterval = 10, kRun = 35;
        Rewind rewind;
        rewind.setInterval(kInterval);
        auto step = [&] { machine.runFrame(); rewind.onFrame(machine); };
        for (int i = 0; i < frames; ++i) machine.runFrame();
        rewind.setEnabled(true);                            // l'instant visé sera le premier de l'anneau
        // Compté par taken() : à budget plein, count() ne bouge plus. Un chargement continu
        // peut retarder l'instantané (aucun pendant une commande FDC), d'où la marge.
        const uint64_t before = rewind.taken();
        for (int guard = 0; rewind.taken() == before && guard < 3000; ++guard) step();
        std::vector<uint8_t> target, direct, back, replay;
        if (rewind.taken() == before || !machine.saveState(target)) {
            std::fprintf(stderr, "[rewind-test] FAIL: no snapshot taken\n");
            return 1;
        }
        for (int i = 0; i < kRun; ++i) step();              // d'autres instantanés, leur nombre selon le FDC
        if (!machine.saveState(direct)) return 1;
        const uint64_t directScreen = observe::screenHash(machine);
        std::string why;
        // Jusqu'au premier instantané : une commande STX retarde les autres, leur nombre varie.
        do {
            if (!rewind.stepBack(machine, &why)) {
                std::fprintf(stderr, "[rewind-test] FAIL: step: %s\n", why.c_str());
                return 1;
            }
        } while (rewind.count() > 1);
        if (!machine.saveState(back)) return 1;
        const bool sameState = back == target;
        for (int i = 0; i < kRun; ++i) machine.runFrame();  // la même partie, sans l'anneau
        if (!machine.saveState(replay)) return 1;
        const bool sameReplay = replay == direct && observe::screenHash(machine) == directScreen;
        // Une disquette éjectée après l'instantané revient avec lui.
        rewind.clear();
        auto waitSnapshots = [&](std::size_t n) {
            for (int guard = 0; rewind.count() < n && guard < 3000; ++guard) step();
            return rewind.count() >= n;
        };
        bool media = true;
        const std::string mounted = machine.fdc.mountedPath(0);
        if (!mounted.empty()) {
            media = waitSnapshots(1);
            machine.fdc.eject(0);
            for (int i = 0; i < kInterval / 2 - 1; ++i) machine.runFrame();
            media = media && rewind.stepBack(machine, &why) && machine.fdc.mountedPath(0) == mounted
                          && machine.fdc.inserted(0);
        }
        // Le budget évince les plus anciens et garde au moins le dernier.
        const bool filled = waitSnapshots(3);
        rewind.setBudget(1);
        const bool budget = filled && rewind.count() == 1;
        // Une écriture STX n'est pas réversible : ce qui la précède n'est plus accessible,
        // mais un instantané pris après reste bon.
        rewind.setBudget(Rewind::kDefaultBudget);
        bool stx = waitSnapshots(1);
        machine.fdc.noteStxWriteForTest();
        stx = stx && !rewind.stepBack(machine, &why) && rewind.count() == 0;
        stx = stx && waitSnapshots(1) && rewind.stepBack(machine, &why);
        rewind.setEnabled(false);
        const bool off = rewind.count() == 0 && !rewind.stepBack(machine, &why);
        std::fprintf(stderr, "[rewind-test] state %s | replay %s | media %s | budget %s | stx %s | off %s\n",
                     sameState ? "OK" : "DIFF", sameReplay ? "OK" : "DIFF", media ? "OK" : "FAIL",
                     budget ? "OK" : "FAIL", stx ? "OK" : "FAIL", off ? "OK" : "FAIL");
        return finishPrinter((sameState && sameReplay && media && budget && stx && off) ? 0 : 1);
    }

    // Save-state — test de DÉTERMINISME (le vrai) : run N trames → save A → passe DIRECTE
    // (200 trames, capture état+écran) → load(A) → RE-JOUE 200 trames → capture état+écran.
    // Si la restauration est complète, l'état re-sérialisé ET l'écran sont byte-identiques.
    // Une divergence d'état affiche le 1ᵉʳ offset qui diffère → localise le champ oublié
    // (l'ordre de sérialisation est connu : Machine::serializeState).
    if (saveStateTest) {
        auto screenHash = [&]() -> uint64_t { return observe::screenHash(machine); };
        const int runLen = 200;
        for (int i = 0; i < frames; ++i) machine.runFrame();       // → point de sauvegarde
        // --state-test-steps : la sauvegarde tombe en pleine trame, au pas d'instruction près
        // (débogueur), et peut ainsi tomber en plein transfert.
        if (stateTestSteps > 0) {
            const int64_t from = machine.sched.now();
            long i = 0;
            for (; i < stateTestSteps && !machine.parkedInInstruction(); ++i) machine.stepInstruction();
            std::fprintf(stderr, "[save-state-det] %ld instructions stepped (%.2f emulated frames)\n", i,
                         double(machine.sched.now() - from) / double(machine.frameCycles()));
        }
        // --state-test-when : au pas d'instruction près, jusqu'à ce que l'activité visée soit
        // en cours (la sauvegarde tombe alors au milieu d'une commande ou d'un transfert).
        auto busy = [&]() {
            if (stateTestWhen == "ide")   return machine.ide.transferring();
            if (stateTestWhen == "scsi")  return machine.bus.ttScsi.dmaBytesLeft() != 0;
            if (stateTestWhen == "sound") return machine.xbar.playing() || machine.xbar.recording();
            if (stateTestWhen == "cdaudio") return machine.cdAudioPlaying();
            return machine.dsp.runState() == Dsp56001::Run::Normal;
        };
        if (!stateTestWhen.empty()) {
            if (machType != MachineType::Falcon
                && !(machType == MachineType::Tt && (stateTestWhen == "scsi" || stateTestWhen == "cdaudio"))) {
                std::fprintf(stderr, "[save-state-det] --state-test-when needs --machine falcon (scsi, cdaudio: tt too)\n");
                return 2;
            }
            long n = 0;
            const int64_t from = machine.sched.now();
            for (; n < 20000000L && !busy() && !machine.parkedInInstruction(); ++n) machine.stepInstruction();
            if (!busy()) {
                // Le temps émulé écoulé distingue une activité qui ne vient pas (lecteur vide,
                // pas de disque) d'un pas-à-pas qui n'avancerait plus l'horloge.
                std::fprintf(stderr, "[save-state-det] FAIL: %s never in progress within %ld instructions"
                             " (%.1f emulated frames)\n", stateTestWhen.c_str(), n,
                             double(machine.sched.now() - from) / double(machine.frameCycles()));
                return 1;
            }
            std::fprintf(stderr, "[save-state-det] %s in progress after %ld more instructions\n",
                         stateTestWhen.c_str(), n);
        }
        if (machType == MachineType::Falcon)
            std::fprintf(stderr, "[save-state-det] Falcon at save: IDE %s | SCSI %s | "
                         "DSP %s | sound DMA %s | frame %s\n",
                         machine.ide.transferring() ? "transferring" : "idle",
                         machine.bus.ttScsi.dmaBytesLeft() ? "DMA in progress" : "idle",
                         machine.dsp.runState() == Dsp56001::Run::Normal ? "running"
                         : machine.dsp.runState() == Dsp56001::Run::Reset ? "reset" : "waiting",
                         machine.xbar.playing() || machine.xbar.recording() ? "running" : "idle",
                         machine.frameInProgress() ? "in progress" : "boundary");
        std::vector<uint8_t> A;
        if (!machine.saveState(A)) {
            std::fprintf(stderr, "[save-state-det] FAIL: saveState: %s\n", machine.lastStateError().c_str());
            return 1;
        }
        // Image affichée au point de sauvegarde : la reprise doit montrer la même, même en
        // pleine trame (débogueur).
        const uint64_t hS = screenHash();
        for (int i = 0; i < runLen; ++i) machine.runFrame();       // passe DIRECTE
        std::vector<uint8_t> stD;
        if (!machine.saveState(stD)) return 1;
        const uint64_t hD = screenHash();
        if (!machine.loadState(A.data(), A.size())) {
            std::fprintf(stderr, "[save-state-det] FAIL: loadState failed\n");
            return 1;
        }
        const bool resumeEq = screenHash() == hS;
        for (int i = 0; i < runLen; ++i) machine.runFrame();       // RE-JOUE depuis A
        std::vector<uint8_t> stR;
        if (!machine.saveState(stR)) return 1;
        const uint64_t hR = screenHash();
        const bool stateEq = (stD == stR), screenEq = (hD == hR);
        if (!stateEq) {
            // Le CRC d’en-tête diverge dès que le payload diverge.
            size_t off = Machine::kStateHeaderSize; const size_t m = std::min(stD.size(), stR.size());
            while (off < m && stD[off] == stR[off]) ++off;
            std::fprintf(stderr, "[save-state-det] STATE DIVERGENCE @ offset %zu / %zu "
                         "(dir[%zu]=%02X res=%02X)\n", off, stD.size(), off,
                         off < m ? stD[off] : 0, off < m ? stR[off] : 0);
        }
        std::fprintf(stderr, "[save-state-det] screen at resume %s | screen %s | re-serialized state %s\n",
                     resumeEq ? "OK (identical)" : "DIFF",
                     screenEq ? "OK (identical)" : "DIFF", stateEq ? "OK (identical)" : "DIFF");
        return finishPrinter((stateEq && screenEq && resumeEq) ? 0 : 1);
    }
    for (uint32_t a : breakAddrs) machine.cpu.setBreakpoint(a);   // débogueur : breakpoints PC
    if (!dspBreaks.empty() && !machine.bus.dsp) {
        std::fprintf(stderr, "--dsp-break: this machine has no DSP56001 (Falcon030 only)\n");
        return 2;
    }
    for (uint16_t a : dspBreaks) machine.dsp.setBreakpoint(a, true);
    inspectDone.assign(inspectAt.size(), false);
    for (const auto& w : watchSpecs) {                            // débogueur : watchpoints mémoire
        if (!w.range) { machine.cpu.setWatchpoint(w.lo); continue; }
        // Une plage qui reboucle ou sort de l'espace d'adressage de la machine est
        // refusée (Cpu68k::normalizeWatchRange) : même règle que le débogueur du GUI.
        if (!machine.cpu.setWatchRange(w.lo, w.hi, w.kind)) {
            std::fprintf(stderr, "[headless] --watch: range $%X-$%X wraps around or leaves the "
                         "machine's address space; split it\n", w.lo, w.hi);
            return finishPrinter(2);
        }
    }
    for (const std::string& s : breakSyms) {
        uint32_t a = 0;
        if (symbols.lookup(s, a)) { machine.cpu.setBreakpoint(a);
            std::fprintf(stderr, "[headless] symbol breakpoint '%s' → $%06X\n", s.c_str(), a); }
        else {
            // Point d'arrêt demandé et jamais posé : le run filait jusqu'au bout et
            // rendait 0 — l'arrêt attendu n'avait simplement pas lieu.
            std::fprintf(stderr, "[headless] unknown symbol: '%s'\n", s.c_str());
            outFail = true;
        }
    }
    // La comparaison doit utiliser le même masque que Cpu68k::setBreakpoint,
    // y compris si un point numérique ou symbolique était déjà posé à cette adresse.
    const uint32_t untilTarget = untilPc & machine.bus.addressMask();
    const bool untilIsBreak = haveUntil && machine.cpu.hasBreakpoint(untilTarget);
    if (haveUntil && !untilIsBreak) machine.cpu.setBreakpoint(untilTarget);
    // Mode serveur : la boucle de commandes REMPLACE la boucle --frames. Tout ce qui
    // précède — machine, médias, éventuel --load-state — est le point de départ commun
    // aux deux modes, et c'est ce qui garantit qu'un rejeu au tuyau vaut le rejeu en
    // ligne de commande (vérifié au palier fast : tools/run_server_equiv.py).
    if (serverMode) {
        if (outFail) {
            std::fprintf(stderr, "[server] refusing to start: a startup step failed "
                                 "(see above) — the session would not begin where asked, "
                                 "and 'hello' would advertise media it never had\n");
            return 1;
        }
        // (Options d'entrée, d'arrêt et de pompe hôte : refusées dès l'analyse, plus haut.)
        if (!shotPath.empty() || !soundDumpPath.empty() || !saveStatePath.empty()
            || !serialDumpPath.empty() || !midiDumpPath.empty()
            || shotEvery > 0 || !ramDumps.empty() || probeEvery > 0)
            std::fprintf(stderr, "[server] ignoring end-of-run options (--screenshot, "
                                 "--sound-dump, --save-state, --serial-dump, --midi-dump, "
                                 "--shot-every, --dump-at, --probe-every): use the "
                                 "shot/save/observe commands\n");
        server::Options so;
        so.mountFloppy = mountFloppy;
        so.destinationConflict = [&](const std::string& path, bool replacesState) {
            if (const char* conflict = mountedFloppyConflict(path)) return conflict;
            return destinationConflict(path, outputs.size(), replacesState);
        };
        so.probes = probeSet;
        so.slots  = serverSlots;
        so.symbols = symbols;   // --symbols : point de départ de « break SYMBOLE »
        // Les médias (disk=, diskb=) sont composés par le serveur À CHAQUE « hello » :
        // insert/eject les changent en cours de session.
        so.identityHead = std::string("neost=") +
#ifdef NEOST_VERSION
                      NEOST_VERSION
#else
                      "unknown"
#endif
                      + " machine=" + machineName(machType) + " ram=" + ramLabel(ramBytes)
                      + " tos=" + romPath;
        // Décrire le matériel effectivement configuré, y compris les FPU du TT
        // et du 68040 qui ne dépendent pas de l'option --fpu.
        auto orDash = [](const std::string& s) { return s.empty() ? std::string("-") : s; };
        const bool cpu040 = machine.cpu.is040();
        const bool fpuOn = cpu040 ? machine.cpu.falconCpu() == FalconCpu::Mc68040
                                  : machType == MachineType::Tt || machine.bus.fpu.present;
        const char* fpuModelName = "-";
        if (fpuOn) {
            if (cpu040) fpuModelName = "68040";
            else if (machType == MachineType::MegaSte) fpuModelName = "68881";
            else fpuModelName = machine.cpu.fpu68881() ? "68881" : "68882";
        }
        so.identityTail = std::string(" driveb=") + (driveB ? "on" : "off")
                      + " fastfdc=" + (fastFdc ? "1" : "0")    // plus de tampon fixe : un chemin
                                                              // long coupait la ligne au milieu
                      + " mono=" + (machineMono ? "1" : "0")
                      + " fpu=" + (fpuOn ? "1" : "0")
                      + " fpu_model=" + fpuModelName
                      + " cpu=" + machine.cpu.modelName()
                      + " fast_ram_mib=" + std::to_string(machine.bus.ttRam.size() >> 20)
                      + ((cpu040 || dfb1) ? " cpu_mhz=" + std::to_string(machine.cpu.falconCpuMhz()) : std::string())
                      + (machType == MachineType::Falcon
                             ? std::string(" monitor=") + (machineMono ? "mono" : falconMonitorArg == 1 ? "rgb"
                                                           : falconMonitorArg == 3 ? "tv" : "vga")
                             : std::string())
                      + " cart=" + orDash(gemdosDir.empty() && autoStart.empty() ? cartPath : std::string())
                      + " gemdos=" + orDash(gemdosDir)
                      + " acsi=" + orDash(acsiImg)
                      + (machType == MachineType::Tt ? " scsi=" + orDash(scsiImg) : std::string())
                      + [&] {                              // cibles SCSI 1 à 6 montées
                            std::string more;
                            for (int id = 1; machType == MachineType::Tt && id < TtScsi::kInitiatorId; ++id)
                                if (!scsiMore[id].empty()) more += " scsi" + std::to_string(id) + "=" + scsiMore[id];
                            return more;
                        }()
                      + (machType == MachineType::Tt ? (ttHdFloppy ? " ttfloppy=hd" : " ttfloppy=dd") : "")
                      + " fdcseed=" + (haveFdcSeed ? std::to_string(fdcSeed) : std::string("-"))
                      + " quartz=" + neost::pacing::quartzInfo(neost::pacing::quartz()).name
                      + " mfpphase=" + std::to_string(machine.mfp.clockPhase64())
                      + " commit=" + neost::build::kCommit     // identité de build : un client
                      + " built="  + neost::build::kDate;      // refuse un binaire périmé
        const int rc = server::run(machine, so);
        // La trace se ferme ICI aussi : le serveur sort par `return`, donc la garde
        // de fin de programme ne le voyait pas passer — un « --server --trace f »
        // dont l'écriture échouait (disque plein) rendait 0 avec un fichier tronqué.
        if (!tracer.close() && !tracePath.empty()) {
            std::fprintf(stderr, "[headless] FAILED to finish the trace %s — it is "
                         "TRUNCATED (disk full?)\n", tracePath.c_str());
            return 1;
        }
        return finishPrinter(rc);
    }

    bool traceWindowReached = false;
    auto startTraceWindow = [&](int frame) {
        if (frame != traceFrom) return;
        traceWindowReached = true;
        if (!attachTrace()) outFail = true;
    };
    // --loopback × injections DATÉES (--keys-at / --scancode-at / --key-down) : le
    // branchement du connecteur ne vivait que dans le chemin --keys (post-boucle) —
    // avec les formes datées, --loopback était IGNORÉ en silence et les tests S/M/P
    // des cartouches Field Service concluaient « No loopback connector » (faux
    // positif d'outillage, classe OUTIL-1). Même règle que le chemin --keys : on
    // branche APRÈS la dernière injection (l'écho série du rapport console ne doit
    // pas être relu comme entrée clavier pendant la navigation) ; sans injection
    // datée, à la trame 0.
    int loopbackAtFrame = -1;
    if (loopback && keys.empty()) {
        const int stride = (keyHold + 2 > 4) ? keyHold + 2 : 4;
        int last = -1;
        for (const auto& [kf, ks] : keysAtList) last = std::max(last, kf + (int)ks.size() * stride);
        for (const auto& [sf, sl] : scanAtList) last = std::max(last, sf + (int)sl.size() * stride);
        for (const auto& [kf, kc] : keyDownList) { (void)kc; last = std::max(last, kf + 1); }
        for (const auto& [kf, kc] : keyUpList)   { (void)kc; last = std::max(last, kf + 1); }
        loopbackAtFrame = (last < 0) ? 0 : last + 8;
    }
    if (loopbackAt >= 0) loopbackAtFrame = loopbackAt;   // --loopback-at N : la recette décide
    int  framesRun = 0;           // trames RÉELLEMENT exécutées (un break peut écourter)
    bool stoppedEarly = false;    // arrêt sur --break/--watch/--until-pc (CPU figé)
    // Instruments de fin de trame, partagés par la boucle principale et par les
    // séquences post-boucle (--keys, --walk-mouse). `done` = trames exécutées
    // jusqu'ici, touches comprises : P<done>.ppm, « state-hash frame=<done> » et
    // « --frames <done> --screenshot » décrivent le MÊME instant.
    auto hashLines = [&](int done) {
        if (stateHashEvery > 0 && done % stateHashEvery == 0) {
            // Empreinte de l'état complet : FNV-1a 64 bits de l'archive du save-state.
            std::vector<uint8_t> st;
            if (machine.saveState(st)) {
                uint64_t h = 14695981039346656037ull;
                for (uint8_t b : st) { h ^= b; h *= 1099511628211ull; }
                std::printf("state-hash frame=%d %016llx\n", done, static_cast<unsigned long long>(h));
            } else if (machine.parkedInInstruction()) {
                // Instruction garée au milieu d'un blit HOG : pas d'état sérialisable.
                std::printf("state-hash frame=%d parked\n", done);
            }
        }
        if (archHashEvery > 0 && done % archHashEvery == 0) {
            uint64_t hm = 0, hc = 0;
            if (machine.archHash(hm, hc))
                std::printf("arch-hash frame=%d machine=%016llx cpu=%016llx\n", done,
                            static_cast<unsigned long long>(hm), static_cast<unsigned long long>(hc));
            else if (machine.parkedInInstruction())
                std::printf("arch-hash frame=%d parked\n", done);
        }
    };
    // --shot-every : P<done>.ppm est l'écran après `done` trames, soit exactement ce
    // que « --frames <done> --screenshot » écrit. Jusqu'au 2026-11-11 l'index valait
    // `done - 1` (P00000.ppm après une trame) : une trame d'écart avec --screenshot.
    bool periodicShotAttempted = false;
    auto periodicShot = [&](int done) {
        if (shotEvery <= 0 || done < shotFrom || (done % shotEvery) != 0) return;
        periodicShotAttempted = true;
        char suffix[16];
        std::snprintf(suffix, sizeof suffix, "%05d.ppm", done);
        const std::string path = shotPrefix + suffix;
        const char* conflict = mountedFloppyConflict(path);
        if (!conflict) conflict = destinationConflict(path, outputs.size(), false);
        if (conflict) {
            std::fprintf(stderr, "[headless] --shot-every conflicts with %s: %s\n",
                         conflict, path.c_str());
            outFail = true;
            return;
        }
        if (!observe::writePpm(path.c_str(), machine.shifter.pixels(),
                      machine.shifter.width(), machine.shifter.height())) {
            std::fprintf(stderr, "[headless] FAILED periodic screenshot %s\n", path.c_str());
            outFail = true;
        }
    };
    bool untilReached = false;
    auto reportStop = [&](int frame) {
        // Point d'arrêt du DSP56001 (--dsp-break) : le DSP est figé AVANT l'instruction, le
        // 68030 là où le DSP a été rattrapé (cf. Dsp56001.hpp). Les deux états, puis sortie.
        if (machine.bus.dsp && machine.dsp.breakHit() && !machine.cpu.breakpointHit()) {
            std::fprintf(stderr, "[headless] DSP BREAK P:%04X (frame %d)\n%s", machine.dsp.breakHitPc(), frame,
                         neost::debugreport::report(machine, "dsp").c_str());
            std::fprintf(stderr, "68030:\n%s", neost::debugreport::report(machine, "cpu").c_str());
            return true;
        }
        if (!machine.cpu.breakpointHit()) return false;
        const uint32_t bpa = machine.cpu.breakpointHitAddr();
        const bool     isW = machine.cpu.breakpointHitIsWatch();
        if (!isW && haveUntil && (bpa & machine.bus.addressMask()) == untilTarget) {
            untilReached = true;
            std::fprintf(stderr, "[headless] PC=$%06X reached at frame %d\n", untilTarget, frame);
            if (!untilIsBreak) return true;
        }
        const uint32_t pc  = machine.cpu.pc();
        char dis[256]; machine.cpu.disassemble(dis, pc);   // toujours l'instruction au PC
        uint32_t off = 0;
        const std::string sym = symbols.nameFor(bpa, &off);
        char label[128] = "";
        if (!sym.empty()) std::snprintf(label, sizeof label, " <%s+%u>", sym.c_str(), off);
        uint32_t wLo = 0, wHi = 0;
        uint8_t wKind = 0, wAccess = 0;
        if (isW && machine.cpu.watchRangeHit(wLo, wHi, wKind, &wAccess))   // plage typée
            std::fprintf(stderr, "[headless] WATCH %s $%06X%s in $%06X-$%06X:%s (frame %d) \xe2\x80\x94 PC=$%06X: %s\n",
                         wAccess == Cpu68k::WatchWrite ? "write" : "read", bpa, label, wLo, wHi,
                         wKind == 1 ? "r" : wKind == 2 ? "w" : "rw", frame, pc, dis);
        else if (isW)   // break-after : bpa = adresse DONNÉE accédée, PC = instruction suivante
            std::fprintf(stderr, "[headless] WATCH access $%06X%s (frame %d) \xe2\x80\x94 PC=$%06X: %s\n",
                         bpa, label, frame, pc, dis);
        else
            std::fprintf(stderr, "[headless] BREAK $%06X%s (frame %d): %s\n", bpa, label, frame, dis);
        std::fprintf(stderr, "  PC=%06X SR=%04X\n", pc, machine.cpu.sr());
        for (int r = 0; r < 8; ++r) std::fprintf(stderr, "  D%d=%08X A%d=%08X\n",
                                                 r, machine.cpu.reg(r), r, machine.cpu.reg(8 + r));
        // 68030 : piles, registres de contrôle et PMMU (le détail : --inspect-at N cpu,mmu,fpu).
        if (const Cpu68k::Regs030 r3 = machine.cpu.regs030(); r3.cpu030) {
            std::fprintf(stderr, "  USP=%08X ISP=%08X MSP=%08X VBR=%08X CACR=%08X SFC=%u DFC=%u\n",
                         r3.usp, r3.isp, r3.msp, r3.vbr, r3.cacr, r3.sfc, r3.dfc);
            std::fprintf(stderr, "  TC=%08X TT0=%08X TT1=%08X MMUSR=%04X%s\n", r3.tc, r3.tt0, r3.tt1,
                         r3.mmusr & 0xFFFF, r3.fpu ? "" : " (no FPU)");
            if (r3.fpu)
                std::fprintf(stderr, "  FPCR=%08X FPSR=%08X FPIAR=%08X\n", r3.fpcr, r3.fpsr, r3.fpiar);
        }
        // Falcon : où en est le DSP à l'arrêt (attente d'un drapeau hôte côté 68030).
        if (machine.bus.dsp) {
            const Dsp56001& d = *machine.bus.dsp;
            std::fprintf(stderr, "  DSP run=%d PC=%04X SR=%06X HCR=%02X HSR=%02X cycles=%llu warnings=%u\n",
                         int(d.runState()), d.pc(), d.reg(0x39), d.peek(Dsp56001::X, 0xFFE8) & 0xFF,
                         d.peek(Dsp56001::X, 0xFFE9) & 0xFF, (unsigned long long)d.cycles(), d.warnings());
            uint16_t p = d.pc();
            for (int i = 0; i < 8; ++i) {
                unsigned w = 1;
                const std::string s = d.disassemble(p, &w);
                std::fprintf(stderr, "    p:%04X  %s\n", p, s.c_str());
                p = uint16_t(p + w);
            }
        }
        return true;
    };

    // Une trame des séquences post-boucle, avec les mêmes instruments que la boucle :
    // sonde avant, puis empreintes, son et capture périodique après.
    auto extraFrame = [&]() {
        startTraceWindow(framesRun);
        // Mêmes pompes hôte que la boucle : le réseau ne s'arrête pas aux touches.
        if (machine.ne2000.enabled()) machine.ne2000.poll();
#ifdef NEOST_WITH_NET
        if (modem) { modem->poll(); machine.cpu.updateIpl(); }
        if (midiRing) midiRing->poll([](uint8_t) { return false; });
        if (ttLanLocal) { ttLan.poll(); machine.cpu.updateIpl(); }
#endif
        if (probeEvery > 0 && (framesRun % probeEvery) == 0)
            observe::emitProbeLine(framesRun, machine, probeSet);
        machine.runFrame();
        ++framesRun;
        hashLines(framesRun);
        if (!ymDumpPath.empty()) ymDump.capture(machine.psg, machine.shifter.refreshHz());
        if (soundDump) dumpFrame(); else drainFalconAudio();
        periodicShot(framesRun);
        stoppedEarly = reportStop(framesRun - 1);
    };
    bool mouseButtonHeld = false;
    bool joyScriptWasActive = false;
    // Un --joy-at ultérieur ne change que le port 1, même après --load-state.
    if (!haveJoy) machine.ikbd.hostJoystick(joy0Hold, joy1Hold);
    for (int frame = 0; frame < frames; ++frame) {
        // Sonde périodique : l'état publié est celui qui SUIT `frame` trames exécutées
        // (même convention que --dump-at) et PRÉCÈDE les injections de la trame
        // courante — ce que « voyait » la machine quand le pilote a décidé l'entrée.
        if (probeEvery > 0 && (frame % probeEvery) == 0)
            observe::emitProbeLine(frame, machine, probeSet);
        if (std::find(resetFrames.begin(), resetFrames.end(), frame) != resetFrames.end()) {
            // Bouton reset : coupe aussi une instruction garée (blit HOG, cf.
            // Machine::parkedInInstruction).
            machine.reset();
            std::fprintf(stderr, "[headless] warm reset at frame %d\n", frame);
        }
        if (frame == loopbackAtFrame) {
            machine.mfp.setLoopback(true); machine.midi.setLoopback(true); machine.scc.setLoopback(true);
            std::fprintf(stderr, "[headless] loopback connectors plugged at frame %d\n", frame);
        }
        startTraceWindow(frame);
#ifdef NEOST_WITH_NET
        if (modem) { modem->poll(); machine.cpu.updateIpl(); }   // TCP entrant, DCD, RI
#endif
        if (machine.ne2000.enabled()) machine.ne2000.poll();   // trames RX → anneau
#ifdef NEOST_WITH_NET
        if (midiRing) midiRing->poll([](uint8_t) { return false; });
        if (ttLanLocal) { ttLan.poll(); machine.cpu.updateIpl(); }
#endif
        for (const auto& [df, dp] : diskAtList)
            if (frame == df && !mountFloppy(0, dp)) {
                std::fprintf(stderr, "[headless] --disk-at: cannot load %s\n", dp.c_str());
                if (floppyOutputConflict) return finishPrinter(1);
                outFail = true;
            }
        // Injections datées (--keys-at / --joy-at) : pilotage d'un menu de démo en
        // PLEINE boucle (l'intro Cuddly attend espace ; le robot du menu, le stick),
        // sans perdre --shot-every. Une touche = make à +0, break à +2, 4 trames/char.
        // Touche tenue (--key-down / --key-up) : make ou break isolé à la trame dite.
        for (const auto& [kf, kc] : keyDownList)
            if (frame == kf) { const uint8_t sc = stScancode(kc);
                               if (sc) { machine.keyEvent(sc, true);  machine.cpu.updateIpl(); } }
        for (const auto& [kf, kc] : keyUpList)
            if (frame == kf) { const uint8_t sc = stScancode(kc);
                               if (sc) { machine.keyEvent(sc, false); machine.cpu.updateIpl(); } }
        // Pas par caractère : appui (keyHold trames) + 2 trames de relâche, au moins 4
        // pour ne pas déplacer les recettes existantes (défaut keyHold=2 → pas de 4).
        const int keyStride = (keyHold + 2 > 4) ? keyHold + 2 : 4;
        for (const auto& [kf, ks] : keysAtList) {
            if (frame < kf) continue;
            const int rel = frame - kf;
            const int idx = rel / keyStride;
            if (idx < (int)ks.size()) {
                const uint8_t sc = stScancode(ks[idx]);
                if (sc) {
                    const int ph = rel % keyStride;
                    if      (ph == 0)       { machine.keyEvent(sc, true);  machine.cpu.updateIpl(); }
                    else if (ph == keyHold) { machine.keyEvent(sc, false); machine.cpu.updateIpl(); }
                }
            }
        }
        // Scancodes ST BRUTS (--scancode-at) : même cadence que --keys-at, mais sans
        // passer par stScancode() — donc pavé numérique, touches mortes, tout le clavier.
        for (const auto& [sf, sl] : scanAtList) {
            if (frame < sf) continue;
            const int rel = frame - sf;
            const int idx = rel / keyStride;
            if (idx < (int)sl.size()) {
                const int ph = rel % keyStride;
                if      (ph == 0)       { machine.keyEvent(sl[idx], true);  machine.cpu.updateIpl(); }
                else if (ph == keyHold) { machine.keyEvent(sl[idx], false); machine.cpu.updateIpl(); }
            }
        }
        for (auto& dump : ramDumps) {
            if (dump.frame != frame || !dump.len) continue;
            dump.attempted = true;
            std::FILE* df = std::fopen(dump.path.c_str(), "wb");
            if (df) {
                // Écriture VÉRIFIÉE, comme writePpm : un disque plein n'échoue souvent
                // qu'au flush final, et un dump tronqué porte le même nom qu'un dump
                // complet — il se diffe ensuite comme si c'était la mémoire.
                // Lecture par bus.read8, PAS peek8 : peek8 rend $FF sur toute la MMIO,
                // or les recettes de diagnostic relisent les puces (palette $FF8240,
                // cf. docs/CASE_STUDIES.md). Les effets de bord d'une lecture MMIO
                // (registres FDC/ACIA/MFP…) s'appliquent donc, comme sur un vrai bus.
                // Une faute de bus hors instruction ($FF8604 en octet, pads STE
                // $FF9200) ne lance plus moira::BusError : Cpu68k::triggerBusError
                // l'abandonne hors de execute() (bug hunt 11).
                uint32_t written = 0;
                Bus::HeatPause heatPause(machine.bus);   // observation : hors carte de chaleur
                for (uint32_t k = 0; k < dump.len; ++k) {
                    const uint8_t b = machine.bus.read8(dump.addr + k);
                    written += uint32_t(std::fwrite(&b, 1, 1, df));
                }
                const bool closed = std::fclose(df) == 0;
                const bool dumpOk = written == dump.len && closed;
                if (dumpOk) {
                    std::fprintf(stderr, "[headless] RAM dump frame %d: $%06X+%u → %s\n",
                                 frame, dump.addr, dump.len, dump.path.c_str());
                } else {
                    std::fprintf(stderr, "[headless] FAILED RAM dump %s — %u/%u bytes "
                                 "written (disk full?)\n", dump.path.c_str(), written, dump.len);
                    outFail = true;
                }
            } else {
                std::fprintf(stderr, "[headless] FAILED to open RAM dump %s\n", dump.path.c_str());
                outFail = true;
            }
        }
        for (size_t k = 0; k < inspectAt.size(); ++k) {
            if (inspectAt[k].first != frame) continue;
            inspectDone[k] = true;
            std::vector<std::string> list = inspectAt[k].second;
            if (list.size() == 1 && list[0] == "all") list = neost::debugreport::views(machine);
            for (const auto& v : list) {
                if (!neost::debugreport::available(machine, v)) {
                    std::fprintf(stderr, "[headless] --inspect-at: no '%s' view on the %s\n", v.c_str(),
                                 machineName(machine.machineType()));
                    outFail = true;
                    continue;
                }
                std::printf("=== %s (frame %d) ===\n%s", v.c_str(), frame,
                            neost::debugreport::report(machine, v, inspectTranslate).c_str());
            }
            std::fflush(stdout);
        }
        if (buttonAtFrame >= 0 && frame == buttonAtFrame) {
            machine.pressPortButton();
            std::fprintf(stderr, "[headless] cartridge button pressed at frame %d\n", frame);
        }
        // Une seule entrée souris par trame. Les déplacements sont RELATIFS et
        // s'additionneraient si l'on envoyait aussi les scripts masqués.
        char mouseToken = 0;
        for (auto it = mouseAtList.rbegin(); it != mouseAtList.rend(); ++it) {
            if (frame < it->first) continue;
            const auto idx = std::size_t(frame - it->first);
            if (idx < it->second.size()) { mouseToken = it->second[idx]; break; }
        }
        if (mouseToken || mouseButtonHeld) {
            int dx = 0, dy = 0;
            bool left = false, right = false;
            switch (mouseToken) {
                case 'l': left = true; [[fallthrough]];
                case 'L': dx = -mouseStep; break;
                case 'r': left = true; [[fallthrough]];
                case 'R': dx = mouseStep; break;
                case 'u': left = true; [[fallthrough]];
                case 'U': dy = -mouseStep; break;
                case 'd': left = true; [[fallthrough]];
                case 'D': dy = mouseStep; break;
                case '1': left = true; break;
                case '2': right = true; break;
                case '3': left = right = true; break;
                default: break;  // '.' ou fin d'un appui : relâchement.
            }
            machine.mouseEvent(dx, dy, left, right);
            machine.cpu.updateIpl();
            mouseButtonHeld = left || right;
        }

        // --joy-at change l'état tenu, y compris pendant une fenêtre de script.
        bool joyChanged = false;
        for (const auto& ja : joyAtList) {
            if (frame != ja.first) continue;
            joy1Hold = ja.second;
            joyChanged = true;
            haveJoy = true;
            std::fprintf(stderr, "[headless] joystick applied at frame %d: port1=$%02X\n", frame, ja.second);
        }
        const uint8_t* joyMask = nullptr;
        for (auto it = joyScrList.rbegin(); it != joyScrList.rend(); ++it) {
            if (frame < it->first) continue;
            const auto idx = std::size_t(frame - it->first);
            if (idx < it->second.size()) { joyMask = &it->second[idx]; break; }
        }
        if (joyMask || joyChanged || (joyScriptWasActive && haveJoy)) {
            const uint8_t p0 = joyMask ? 0 : joy0Hold;
            const uint8_t p1 = joyMask ? *joyMask : joy1Hold;
            machine.setJoysticks(p0, p1);
            machine.cpu.updateIpl();
            if (joyScriptWasActive && !joyMask)
                std::fprintf(stderr, "[headless] joystick script ended at frame %d: held --joy "
                                     "restored (port1=$%02X port0=$%02X)\n", frame, p1, p0);
        }
        joyScriptWasActive = joyMask != nullptr;
        machine.runFrame();
        if (machine.nf.debugger) {
            std::fprintf(stderr, "[natfeats] debugger requested at frame %d, continuing headless\n", frame);
            machine.nf.debugger = false;
        }
        if (machine.nf.exiting) {
            framesRun = frame + 1;
            std::fprintf(stderr, "[natfeats] exit(%d)\n", machine.nf.exitCode);
            break;
        }
        hashLines(frame + 1);
        framesRun = frame + 1;
        // NEOST_BAND_DIAG=1 : signale l'APPARITION d'une bande pleine largeur d'une
        // seule couleur dans l'aire active — le symptôme rapporté sur Super Hang-On
        // (« des bandes sur toute la largeur, à n'importe quelle hauteur, de temps en
        // temps, souvent noires ou blanches »). On ne rapporte que la TRANSITION
        // « ligne bariolée → ligne unie » : les bandeaux légitimes, unis à chaque
        // trame, ne produisent donc rien, et le diagnostic reste lisible sur des
        // dizaines de milliers de trames sans vider une seule image sur le disque.
        // NEOST_BAND_DIAG=1 : bandes pleine largeur d'une seule couleur dans l'aire
        // active. ⚠ On raisonne par PLAGE de lignes unies consécutives, pas ligne à
        // ligne : une bande de 3 px de haut a des voisines IDENTIQUES en son milieu,
        // et un test « diffère de ses deux voisines » la manque entièrement. C'était
        // l'angle mort de la première version (2026-09-02) — elle rendait 0 sur
        // 18 000 trames alors que l'utilisateur voyait bien des bandes.
        // Une plage est SIGNALÉE si sa couleur tranche sur la ligne juste au-dessus
        // ET juste en dessous de la PLAGE (un palier de dégradé de ciel, lui, partage
        // sa couleur avec ce qui l'entoure).
        { static const bool dz = std::getenv("NEOST_BAND_DIAG") != nullptr;
          if (dz) {
            const uint32_t* px = machine.shifter.pixels();
            const int fw = machine.shifter.width();
            const int x0 = machine.shifter.activeLeft();
            const int x1 = x0 + machine.shifter.activeWidth();
            const int y0 = machine.shifter.activeTop();
            const int y1 = y0 + machine.shifter.activeHeight();
            const int wA = x1 - x0;
            auto uniColour = [&](int y, uint32_t& c) {
                const uint32_t* row = px + size_t(y) * fw;
                c = row[x0];
                for (int x = x0 + 1; x < x1; ++x) if (row[x] != c) return false;
                return true;
            };
            for (int y = y0; y < y1; ) {
                uint32_t c = 0;
                if (!uniColour(y, c)) { ++y; continue; }
                int e = y + 1; uint32_t c2 = 0;
                while (e < y1 && uniColour(e, c2) && c2 == c) ++e;   // plage [y, e)
                const int above = y - 1, below = e;
                if (above >= y0 && below < y1) {
                    const uint32_t* ra = px + size_t(above) * fw;
                    const uint32_t* rb = px + size_t(below) * fw;
                    int da = 0, db = 0;
                    for (int x = x0; x < x1; ++x) { if (ra[x] != c) ++da; if (rb[x] != c) ++db; }
                    if (da > wA / 2 && db > wA / 2)
                        std::fprintf(stderr, "[band] f=%d lignes=%d..%d (%d px) couleur=%06X\n",
                                     frame, y, e - 1, e - y, c & 0xFFFFFFu);
                }
                y = e;
            }
          } }

        // NEOST_FRAMING_DIAG=1 : cadrage adaptatif (autozoom) de la trame, en clair.
        // C'est l'INSTRUMENT du chantier « autozoom Enchanted Land » (2026-09-02) — il
        // rend visible, sans lancer l'interface, ce que stContentRegion décide et sur
        // quels signaux Glue. Sans lui, la seule façon de juger le cadrage était de
        // regarder une fenêtre à l'œil, donc de ne rien pouvoir mesurer ni comparer.
        // Trace pure : n'influe sur AUCUN calcul d'émulation.
        { static const bool dz = std::getenv("NEOST_FRAMING_DIAG") != nullptr;
          static neost::FramingLatch framing;
          if (dz) {
            const auto view = neost::stContentRegion(machine.shifter, framing);
            int sx = 0, sy = 0;
            neost::displayScale(machine.shifter, sx, sy);
            std::fprintf(stderr,
                "[frm] f=%d act=%d+%d live=%d+%d open=%d(side=%d/%d) buf=%dx%d"
                " -> top=%d h=%d w=%d x=%d scale=%dx%d activeX=%d activeW=%d\n",
                frame, machine.shifter.activeTop(), machine.shifter.activeHeight(),
                machine.shifter.snapLiveTop(), machine.shifter.snapLiveHeight(),
                machine.shifter.snapBordersOpen() ? 1 : 0,
                machine.shifter.snapSideTrickLines(), machine.shifter.snapLiveHeight(),
                machine.shifter.width(), machine.shifter.height(),
                view.y, view.h, view.w, view.x, sx, sy,
                machine.shifter.activeLeft(), machine.shifter.activeWidth());
          } }
        // Son et capture périodique de la trame AVANT les arrêts : la trame d'un --break
        // a bien été jouée (le CPU s'est figé en cours de route, les puces ont fini la
        // trame) — elle sortait sans son ni P<F>.ppm, le WAV et la série d'images
        // s'arrêtant une trame avant l'arrêt annoncé.
        if (!ymDumpPath.empty()) ymDump.capture(machine.psg, machine.shifter.refreshHz());
        if (soundDump) dumpFrame(); else drainFalconAudio();
        periodicShot(frame + 1);
        stoppedEarly = reportStop(frame);
        if (stoppedEarly) break;
    }
    // Les événements datés ne passent que dans la boucle principale. Le seuil
    // observé est le nombre de trames jouées, même après un arrêt anticipé.
    auto late = [&](const char* opt, int f) {
        if (f >= framesRun)
            std::fprintf(stderr, "[headless] WARNING: %s at frame %d is never applied "
                                 "(%d main-loop frames ran, --frames %d)\n", opt, f, framesRun, frames);
    };
    for (const auto& e : keysAtList)  late("--keys-at", e.first);
    for (const auto& e : scanAtList)  late("--scancode-at", e.first);
    for (const auto& e : joyAtList)   late("--joy-at", e.first);
    for (const auto& e : mouseAtList) late("--mouse-at", e.first);
    for (const auto& e : diskAtList)  late("--disk-at", e.first);
    for (const auto& e : keyDownList) late("--key-down", e.first);
    for (const auto& e : keyUpList)   late("--key-up", e.first);
    for (const auto& e : joyScrList)  late("--joy-script", e.first);
    for (const int f : resetFrames) late("--reset-at", f);
    late("--button-at", buttonAtFrame);
    late(loopbackAt >= 0 ? "--loopback-at" : "--loopback", loopbackAtFrame);

    // Arrêt sur --break / --watch / --until-pc : le CPU est FIGÉ sur le point d'arrêt.
    // --walk-mouse et --keys tournaient quand même — des trames sur un CPU gelé, puis
    // « keys injected » — et l'état final n'était plus celui de l'arrêt. On les saute,
    // et on le dit ; les sorties de fin de run décrivent l'instant de l'arrêt.
    if (stoppedEarly && (walkMouse || !keys.empty())) {
        std::fprintf(stderr, "[headless] --keys/--walk-mouse skipped: the run stopped on a "
                             "breakpoint (the CPU is frozen there)\n");
        walkMouse = false;
        keys.clear();
    }
    // Séquences post-boucle (--walk-mouse, --keys) : elles tournent AVANT les
    // instruments de fin de run. Jusqu'au 2026-11-11 elles venaient après : la
    // sonde finale, --save-state et --sound-dump décrivaient l'instant d'avant les
    // touches, la capture celui d'après. Leurs trames passent par extraFrame(),
    // donc par les mêmes empreintes, le même son et les mêmes captures périodiques.
    auto idle = [&](int n) {
        for (int i = 0; i < n && !stoppedEarly; ++i) extraFrame();
    };
    // Diagnostic souris : après boot, on déplace le pointeur en diagonale et on
    // clique au milieu du parcours, pour voir si le curseur GEM apparaît/bouge.
    if (walkMouse) {
        auto packet = [&](int dx, int dy, bool l) {
            if (stoppedEarly) return;
            machine.mouseEvent(dx, dy, l, false);
            machine.cpu.updateIpl();
            extraFrame();
        };
        // CLIC-GLISSÉ : prendre l'icône Disque A (haut-gauche) et la traîner au centre.
        for (int i = 0; i < 58; ++i) packet(-5, -3, false);  // 1) aller sur Disque A
        idle(5);
        packet(0, 0, true);                                  // 2) appui (bouton bas)
        idle(3);
        for (int i = 0; i < 45; ++i) packet(4, 4, true);     // 3) glisser bouton TENU
        idle(3);
        packet(0, 0, false);                                 // 4) relâcher
        idle(40);
        if (!stoppedEarly)
            std::fprintf(stderr, "[headless] sequence: click-drag from Disk A to the centre\n");
    }

    // Injection de touches (pilotage des menus de diagnostic). Table de scancodes
    // ST (jeu « PC/AT » du clavier ST) pour A-Z, 0-9 et Entrée ; on envoie make
    // puis break, avec quelques trames de battement, puis on laisse tourner.
    if (!stoppedEarly && !keys.empty()) {
        for (char c : keys) {
            if (stoppedEarly) break;
            const uint8_t sc = stScancode(c);
            if (!sc) continue;
            machine.keyEvent(sc, true);  machine.cpu.updateIpl(); idle(2);
            if (stoppedEarly) break;
            machine.keyEvent(sc, false); machine.cpu.updateIpl(); idle(2);
        }
        // « Branche » le connecteur de bouclage RS232 APRÈS la navigation clavier :
        // s'il était branché plus tôt, l'écho du rapport série imprimé en console au
        // boot reviendrait en réception et serait lu comme entrée terminal → le test
        // clavier échouerait. Le technicien le branche juste avant de lancer le test S.
        if (loopback && !stoppedEarly) {
            machine.mfp.setLoopback(true); machine.midi.setLoopback(true); machine.scc.setLoopback(true);
        }
        idle(frames);   // laisse les tests déclenchés s'exécuter
        if (!stoppedEarly) std::fprintf(stderr, "[headless] keys injected: \"%s\"\n", keys.c_str());
    }

    if (haveUntil && !untilReached) {
        std::fprintf(stderr, "[headless] --until-pc target $%06X not reached (%d frames run)\n",
                     untilTarget, framesRun);
        outFail = true;
    }

    if (shotEvery > 0 && !periodicShotAttempted) {
        std::fprintf(stderr, "[headless] --shot-every: no capture frame reached "
                             "(%d frames run, period %d, start %d)\n", framesRun, shotEvery, std::max(0, shotFrom));
        outFail = true;
    }

    // Dernier échantillon : sans lui, l'état FINAL — celui que --save-state grave et
    // sur lequel le pilote va rebondir — ne serait jamais publié.
    if (probeEvery > 0)
        observe::emitProbeLine(framesRun, machine, probeSet);

    if (!saveStatePath.empty()) {   // sauvegarde l'état à la fin de la boucle
        const bool ok = machine.saveStateFile(saveStatePath);
        std::fprintf(stderr, ok ? "[headless] state saved \xe2\x86\x92 %s\n"
                                : "[headless] FAILED to save state %s\n", saveStatePath.c_str());
        if (!ok && !machine.lastStateError().empty())
            std::fprintf(stderr, "[headless] reason: %s\n", machine.lastStateError().c_str());
        if (!ok) outFail = true;
    }

    if (!ymDumpPath.empty() && !ymDump.save(ymDumpPath.c_str())) {
        std::fprintf(stderr, "[headless] --ym-dump failed (empty capture or write error): %s\n", ymDumpPath.c_str());
        outFail = true;
    }

    // Écriture du WAV (--sound-dump) : PCM 16 bits stéréo 48 kHz, en-tête RIFF canonique.
    if (soundDump && dumpPcm.empty()) {
        // Zéro échantillon → AUCUN fichier écrit : le dire et échouer, sinon un WAV
        // périmé d'un run précédent serait ré-analysé comme s'il venait d'être produit.
        std::fprintf(stderr, "[headless] --sound-dump produced 0 samples — no WAV written\n");
        outFail = true;
    }
    if (soundDump && !dumpPcm.empty()) {
        std::FILE* wf = std::fopen(soundDumpPath.c_str(), "wb");
        if (wf) {
            const uint32_t dataLen = uint32_t(dumpPcm.size() * 2);
            auto w32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, wf); };
            auto w16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, wf); };
            std::fwrite("RIFF", 4, 1, wf); w32(36 + dataLen); std::fwrite("WAVE", 4, 1, wf);
            std::fwrite("fmt ", 4, 1, wf); w32(16); w16(1); w16(2);
            w32(kDumpRate); w32(kDumpRate * 4); w16(4); w16(16);
            std::fwrite("data", 4, 1, wf); w32(dataLen);
            const size_t put = std::fwrite(dumpPcm.data(), 2, dumpPcm.size(), wf);
            const bool wavOk = (put == dumpPcm.size()) && !std::ferror(wf)
                             && (std::fclose(wf) == 0);
            if (wavOk) {
                std::fprintf(stderr, "[headless] audio dump → %s (%.1f s at %u Hz)\n",
                             soundDumpPath.c_str(), double(dumpPcm.size() / 2) / kDumpRate, kDumpRate);
            } else {
                // Un WAV tronqué est PIRE qu'absent : son en-tête RIFF annonce une
                // longueur que le fichier n'a pas, et un lecteur y croit.
                std::fprintf(stderr, "[headless] FAILED audio dump %s — %zu/%zu samples "
                             "written (disk full?)\n", soundDumpPath.c_str(), put, dumpPcm.size());
                outFail = true;
            }
        } else {
            std::fprintf(stderr, "[headless] FAILED to open audio dump %s\n", soundDumpPath.c_str());
            outFail = true;
        }
    }

    std::fprintf(stderr, "[headless] %llu instructions traced\n",
                 (unsigned long long)tracer.instructionCount());
    // CPU halté (double faute de bus/adresse) : le reste du run n'a exécuté AUCUNE
    // instruction, l'écran capturé est celui du gel. Sans cette ligne, un harnais ne
    // distingue pas un gel d'un run normal (Hatari, lui, sort en erreur sous
    // --run-vbls — gui-sdl/dlgHalt.c:66-71). Rien n'est imprimé sur un run sain.
    if (machine.cpu.halted())
        std::fprintf(stderr, "[headless] CPU halted (double bus/address error) — "
                             "the machine was frozen before the end of the run\n");
    // Métrique précision cycle : pire retard d'IRQ timer MFP + préemptions du
    // timeslice CPU (cf. Scheduler). Retard faible = quantum « sous la ligne ».
    std::fprintf(stderr, "[headless] timer IRQ max lateness = %lld cyc | preemptions = %ld\n",
                 (long long)machine.sched.timerMaxLate, machine.sched.preemptions);
    if (!unknownsPath.empty()) {
        if (neost::unknowns::writeReport(unknownsPath.c_str()))
            std::fprintf(stderr, "[headless] unknowns: %zu [F] site(s) reached → %s\n",
                         neost::unknowns::registry().size(), unknownsPath.c_str());
        else {
            std::fprintf(stderr, "[headless] unknowns: cannot write %s\n", unknownsPath.c_str());
            outFail = true;
        }
    }
    std::fprintf(stderr, "[headless] video: %dx%d @ %d Hz\n",
                 machine.shifter.width(), machine.shifter.height(), machine.shifter.refreshHz());
    // Durée de la trame courante (cycles de l'ordonnanceur à 8 MHz) : les bancs de boucles
    // chronométrées par VBL (tools/run_bus030_bench.py) en tirent les horloges par tour.
    std::fprintf(stderr, "[headless] frame length: %lld cycles\n",
                 (long long)machine.frameCycles());

    if (!shotPath.empty()) {
        int w = machine.shifter.width(), h = machine.shifter.height();
        const auto* pixels = machine.nf.display(w, h);
        if (!pixels) { pixels = machine.shifter.pixels(); w = machine.shifter.width(); h = machine.shifter.height(); }
        if (observe::writePpm(shotPath.c_str(), pixels, w, h))
            std::fprintf(stderr, "[headless] screenshot → %s (%dx%d)\n",
                         shotPath.c_str(), w, h);
        else {
            std::fprintf(stderr, "[headless] FAILED screenshot %s\n", shotPath.c_str());
            outFail = true;
        }
    }

    if (heatDetach.on) {
        machine.cpu.heatFlush();                 // dernière instruction retirée
        std::fprintf(stderr, "[headless] heatmap: %zu page(s) of 4 KB touched, %llu clear(s)\n",
                     heatMap.allocatedPages(), static_cast<unsigned long long>(heatMap.epoch()));
        if (!heatmapPath.empty()) {
            if (neost::heatreport::writeHeatImage(heatMap, machine, heatmapPath.c_str(), heatmapOpt,
                                                machine.frameCycles()))
                std::fprintf(stderr, "[headless] heatmap → %s\n", heatmapPath.c_str());
            else {
                std::fprintf(stderr, "[headless] FAILED heatmap %s\n", heatmapPath.c_str());
                outFail = true;
            }
        }
        if (heatmapTop > 0) neost::heatreport::printTop(heatMap, machine.bus, symbols, heatmapTop);
    }

    // --disasm ADDR,LEN : désassemble LEN octets à partir de ADDR (hexa) via Moira.
    if (const char* da = std::getenv("NEOST_DISASM")) {
        uint32_t addr = 0, len = 0;
        std::sscanf(da, "%x,%x", &addr, &len);
        char buf[256];
        uint32_t pc = addr;
        while (pc < addr + len) {
            int n = machine.cpu.disassemble(buf, pc);
            std::fprintf(stderr, "%06X: %s\n", pc, buf);
            pc += n > 0 ? (uint32_t)n : 2u;
        }
    }

    if (!serialOut.empty())
        std::fprintf(stderr, "[headless] RS-232 serial port (%zu bytes):\n%s\n",
                     serialOut.size(), serialOut.c_str());
    // Vérifiées comme --serial-dump : ouverture, écriture et fermeture étaient
    // ignorées, et un dossier inexistant rendait 0 sans fichier.
    auto writeDump = [&outFail](const std::string& path, const std::string& bytes, const char* what) {
        if (path.empty()) return;
        if (FILE* sf = std::fopen(path.c_str(), "wb")) {
            const size_t put = std::fwrite(bytes.data(), 1, bytes.size(), sf);
            if (put != bytes.size() || std::fclose(sf) != 0) {
                std::fprintf(stderr, "[headless] FAILED %s dump %s — %zu/%zu bytes "
                             "written (disk full?)\n", what, path.c_str(), put, bytes.size());
                outFail = true;
            }
        } else {
            std::fprintf(stderr, "[headless] cannot write the %s dump %s\n", what, path.c_str());
            outFail = true;
        }
    };
    writeDump(sccDumpPath, sccDump, "SCC");
    writeDump(sccADumpPath, sccADump, "SCC A");
    writeDump(serial1DumpPath, serial1Dump, "Serial 1");
    if (!midiDumpPath.empty()) {
        if (FILE* mf = std::fopen(midiDumpPath.c_str(), "w")) {
            // L'horloge vient de Pacing (A28) : cet en-tête est LU par
            // tools/midi_compare.py, qui convertit les cycles en secondes avec.
            // Un littéral ici aurait pu mentir sur les cycles du fichier lui-même.
            std::fprintf(mf, "# NeoST MIDI OUT dump — cpu_hz=%lld — '<cycle> <byte hex>'\n",
                         (long long)neost::pacing::cpuHzInt());
            for (const auto& [cyc, b] : midiDump)
                std::fprintf(mf, "%lld %02X\n", (long long)cyc, b);
            const bool midiOk = !std::ferror(mf) && (std::fclose(mf) == 0);
            if (midiOk) {
                std::fprintf(stderr, "[headless] MIDI OUT: %zu bytes -> %s\n",
                             midiDump.size(), midiDumpPath.c_str());
            } else {
                std::fprintf(stderr, "[headless] FAILED MIDI dump %s (disk full?)\n",
                             midiDumpPath.c_str());
                outFail = true;
            }
        } else {
            std::fprintf(stderr, "[headless] cannot write the MIDI dump %s\n", midiDumpPath.c_str());
            outFail = true;
        }
    }
    // Bilan de l'ENTRÉE, symétrique de celui du --midi-dump. C'est la seule preuve
    // DÉTERMINISTE que l'appareil hôte a bien alimenté l'ACIA : ce qu'un programme ST
    // fait ensuite des octets (les rejouer, les ignorer) dépend de LUI, pas de nous,
    // et ne peut donc pas servir de mesure du pont d'entrée.
    if (midiIn.isOpen())
        std::fprintf(stderr, "[headless] MIDI IN: %llu bytes into the ACIA from \"%s\""
                     " (%llu dropped, host buffer full)\n",
                     (unsigned long long)midiIn.delivered(), midiIn.openNames().front().c_str(),
                     (unsigned long long)midiIn.dropped());
    // --serial-dump FILE : écrit les octets série bruts dans FILE (capture propre pour
    // les runners de verdict, ex. tools/run_selftests.py qui y cherche NEOST-TEST: … PASS).
    if (!serialDumpPath.empty()) {
        if (FILE* sf = std::fopen(serialDumpPath.c_str(), "wb")) {
            // Capture LUE par les runners de verdict : une troncature ampute la fin,
            // donc le verdict, et le test rougit — mais sans dire pourquoi. On le dit.
            const size_t put = std::fwrite(serialOut.data(), 1, serialOut.size(), sf);
            if (put != serialOut.size() || std::fclose(sf) != 0) {
                std::fprintf(stderr, "[headless] FAILED serial dump %s — %zu/%zu bytes "
                             "written (disk full?)\n", serialDumpPath.c_str(),
                             put, serialOut.size());
                outFail = true;
            }
        } else {
            std::fprintf(stderr, "[headless] cannot write the serial dump %s\n",
                         serialDumpPath.c_str());
            outFail = true;
        }
    }

    // --dump-at demandé mais jamais atteint (N >= --frames, ou boucle sortie plus tôt
    // sur --break/--until-pc, ou LEN=0) : sans ce contrôle, aucun fichier n'était écrit,
    // rien n'était dit, et le runner diffiait un dump PÉRIMÉ en croyant l'avoir refait.
    for (size_t k = 0; k < inspectAt.size(); ++k)
        if (!inspectDone[k]) {
            std::fprintf(stderr, "[headless] --inspect-at frame %d never reached\n", inspectAt[k].first);
            outFail = true;
        }
    for (const auto& dump : ramDumps) {
        if (dump.attempted) continue;
        std::fprintf(stderr, "[headless] --dump-at frame %d never reached (LEN=%u) — "
                     "no dump written to %s\n", dump.frame, dump.len, dump.path.c_str());
        outFail = true;
    }
    // Une fenêtre non atteinte n'a jamais ouvert sa destination.
    if (traceFrom >= 0 && !traceWindowReached) {
        std::fprintf(stderr, "[headless] --trace-from frame %d never reached "
                     "(%d frames run) — no trace written\n", traceFrom, framesRun);
        outFail = true;
    }

    // La trace aussi : `fclose` peut échouer alors qu'aucun `fprintf` n'avait rien dit.
    if (!tracer.close() && !tracePath.empty()) {
        std::fprintf(stderr, "[headless] FAILED to finish the trace %s — it is TRUNCATED "
                     "(disk full?)\n", tracePath.c_str());
        outFail = true;
    }
    if (keyLog) { machine.dongle.setLog(nullptr); std::fclose(keyLog); }
    // Relevé console (--console-log) : les écritures du puits n'étaient jamais
    // vérifiées — un disque plein laissait un relevé tronqué en vert.
    if (consoleLog) {
        machine.gemdos.setConsoleSink({});
        const bool bad = std::ferror(consoleLog) != 0;
        if (std::fclose(consoleLog) != 0 || bad) {
            std::fprintf(stderr, "[headless] FAILED console log %s (disk full?)\n",
                         consoleLogPath.c_str());
            outFail = true;
        }
        consoleLog = nullptr;
    }
    if (std::fflush(stdout) != 0 || std::ferror(stdout)) {
        std::fprintf(stderr, "[headless] FAILED to write stdout — output is incomplete\n");
        outFail = true;
    }
    return finishPrinter(outFail ? 1 : machine.nf.exitCode);   // une sortie fichier a échoué → visible du runner
}
