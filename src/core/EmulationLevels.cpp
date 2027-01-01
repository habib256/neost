// EmulationLevels — voir EmulationLevels.hpp. Référence : docs/LLE_HLE.md.
#include "core/EmulationLevels.hpp"

namespace neost {
const char* levelName(Level l) {
    static const char* const t[] = {"L0", "L1", "L2", "H1", "H2"};
    return t[int(l)];
}
const char* levelTitle(Level l) {
    static const char* const t[] = {"Chip logic", "Chip registers and timing", "Real controller, host device",
                                    "Imitated program", "Host service"};
    return t[int(l)];
}
const char* levelHelp(Level l) {
    static const char* const t[] = {
        "The inside of the chip is modelled, instruction by instruction or clock by clock. The real program runs on it.",
        "Every register, its protocol and its timing. What software cannot see inside the chip is left out.",
        "The controller is a real Atari one and the Atari drivers run unmodified. The device at the end of the cable is "
        "a file or a service of your computer.",
        "NeoST plays the part of a program that runs inside a chip, or of a piece of the operating system. Software gets "
        "the right answers; the program itself does not run.",
        "Your computer does the work. Nothing in an Atari corresponds to it."};
    return t[int(l)];
}

const LevelEntry* levelEntries(std::size_t& count) {
    using L = Level; using P = Presence;
    static constexpr LevelEntry kEntries[] = {
    // --- processeurs et mémoire ---
    {"cpu68000", "Processors", "68000", L::L0, P::StFamily,
     "Moira core: prefetch, bus cycles, interrupts and address errors to the cycle; wait states of the MMU and of each chip.",
     "Checked against a netlist-derived 68000 and against software timed on real machines."},
    {"cpu68030", "Processors", "68030, MMU and caches", L::L1, P::Has68030,
     "All instructions, PMMU, instruction and data caches with bursts, times from Motorola's tables.",
     "Times come from the tables, not from a model of the pipeline."},
    {"fpu", "Processors", "68881 / 68882", L::L1, P::Fpu,
     "Registers, formats, exceptions and Motorola's execution times.",
     "Transcendental functions agree with Hatari to the bit. The chip's own last bits are not documented."},
    {"dsp", "Processors", "DSP56001", L::L0, P::Falcon,
     "Instructions, pipeline, interrupts, host port, SSI and SCI, at the DSP's own clock.",
     "Checked against Falcon demos and Atari's own DSP calls."},
    {"memory", "Processors", "Memory controller", L::L1, P::Always,
     "Bank decoding, bus slots shared with video, bus errors, unconnected addresses.",
     "Bus noise is modelled when the processor reads absent memory during the display."},
    {"blitter", "Processors", "BLiTTER", L::L1, P::Blitter,
     "Every register, halftone and skew, bus sharing with the processor to the cycle.",
     "Checked against photographs of a real STE for four test programs."},
    // --- image ---
    {"glue", "Video", "GLUE and sync", L::L1, P::StFamily,
     "Borders, line lengths and sync pulses for each write date, in the four wake-up states of an STf.",
     "Lines kept in high resolution for more than 24 cycles still follow older rules."},
    {"shifter", "Video", "Shifter", L::L0, P::StFamily,
     "Frames with border or resolution tricks run through the chip's logic at 32 MHz, its state kept from frame to frame.",
     "Plain frames take a faster path that gives the same pixels."},
    {"videl", "Video", "VIDEL", L::L1, P::Falcon,
     "All modes, true colour, line and frame counters, memory taken from the processor.",
     "A few border positions still await a capture from a real Falcon."},
    {"ttvideo", "Video", "TT video", L::L1, P::Tt,
     "The six TT modes, palettes and the ECL high resolution.", "The palette can change within a line. No capture of a real TT has been compared yet."},
    {"nova", "Video", "Nova ET4000AX", L::L1, P::Nova,
     "VME memory, VGA registers, banks, RAMDAC and graphics output.",
     "Approximate retrace. No planar VGA latches, text mode or accelerator."},
    {"crt", "Video", "Monitor look", L::H2, P::Always,
     "Scanlines, mask, curvature and colour, drawn by your graphics card.", "An effect to your taste, not a measured tube."},
    // --- son ---
    {"ym2149", "Sound", "YM2149", L::L1, P::Always,
     "Tone, noise and envelope generators at the chip's clock, with volume tables measured on real machines.",
     "The last analogue stages are reduced to filters."},
    {"dmasound", "Sound", "DMA sound and LMC1992", L::L1, P::Ste,
     "FIFO, frame counters and interrupts, Microwire protocol, volume, balance and tone.",
     "The cut-off frequencies of the tone control still await a primary source."},
    {"crossbar", "Sound", "Crossbar and codec", L::L1, P::Falcon,
     "The sound matrix, its clocks and handshakes, codec, headphone amplifier.",
     "Levels come from the schematic and the service guide."},
    {"mt32", "Sound", "Roland MT-32 / CM-32L", L::L2, P::Mt32,
     "Munt plays the MIDI stream from the module's own ROMs.", "The MIDI cable is real; the module is emulated by Munt."},
    {"gmsynth", "Sound", "General MIDI synth", L::H2, P::GmSynth,
     "A synthesizer of your computer plays the MIDI output.", "No Atari peripheral is modelled."},
    {"drivesound", "Sound", "Floppy drive noise", L::H2, P::Always,
     "Recorded samples follow the motor and the head steps.", "Decoration."},
    // --- clavier et ports ---
    {"keyboard_lle", "Keyboard and ports", "Keyboard processor (real ROM)", L::L0, P::KeyboardRom,
     "The HD6301 runs Atari's 4 KB program: key matrix, mouse signals, joysticks, clock and serial line. Programs that "
     "demos send to the keyboard run too.",
     "Needs the keyboard ROM in roms/ikbd.rom."},
    {"keyboard_hle", "Keyboard and ports", "Keyboard processor (imitated)", L::H1, P::NoKeyboardRom,
     "Every command, report and delay of the keyboard, written from its disassembled ROM.",
     "Programs sent to the keyboard do not run. Five known ones are recognised and answered for."},
    {"acia", "Keyboard and ports", "Keyboard and MIDI 6850", L::L1, P::Always,
     "Status, interrupts, overruns, and each bit on the line.", "Clock dividers other than 64 are simplified."},
    {"mfp", "Keyboard and ports", "MC68901 MFP", L::L1, P::Always,
     "Timers on their own crystal, interrupt priorities and acknowledge dates, serial port.",
     "Checked against programs timed on real machines. The synchronous serial mode is incomplete."},
    {"scc", "Keyboard and ports", "Z85C30 serial controller", L::L1, P::MegaSte,
     "Asynchronous, Monosync, Bisync and external sync modes, CRC, interrupts and baud rate generator.",
     "SDLC frames and status FIFO on TT channel A only. The DPLL uses a fixed rate."},
    {"printer", "Keyboard and ports", "Epson FX-80", L::L2, P::Printer,
     "The parallel port is the Atari's; the printer reads ESC/P and draws the sheet.", "Only the FX-80's commands are known."},
    {"modem", "Keyboard and ports", "Hayes modem", L::L2, P::SerialModem,
     "The serial port is the Atari's; AT commands open TCP connections.", "No telephone line."},
    // --- stockage ---
    {"fdc", "Storage", "WD1772 and floppy DMA", L::L1, P::AccurateFloppy,
     "Commands, head steps, rotation, sync and CRC at the byte; raw tracks of STX, IPF and SCP images.",
     "Weak bits follow what the image records."},
    {"fdc_fast", "Storage", "WD1772, delays divided by ten", L::H1, P::FastFloppy,
     "The same commands and data; motor, rotation and head steps are shortened.",
     "Copy protections and loaders that time the disk may fail."},
    {"gemdos", "Storage", "Host folder as drive C:", L::H1, P::GemdosDrive,
     "NeoST answers the GEMDOS file calls of the Atari from a folder of your computer.",
     "No hard disk exists: drivers, partitions and sector tools see nothing."},
    {"acsi", "Storage", "ACSI hard disk", L::L2, P::AcsiDisk,
     "Commands travel over the DMA chip; hard disk drivers run from the image itself.", "The target answers after a fixed delay, with no seek time."},
    {"scsi", "Storage", "NCR 5380 SCSI", L::L2, P::ScsiDisk,
     "Phases, arbitration and DMA of the controller; disks and CD-ROMs are host files.", "No seek time."},
    {"ide", "Storage", "IDE", L::L2, P::FalconIde,
     "ATA and ATAPI registers; the disk is a host file.", "No seek time."},
    // --- extensions ---
    {"natfeats", "Expansion", "Native Features", L::H2, P::NatFeats,
     "Atari software calls NeoST for diagnostics and optional host services.",
     "Virtual graphics, shared files, clipboard and Ethernet each require explicit activation."},
    {"ne2000", "Expansion", "NE2000 network card", L::L2, P::NetworkCard,
     "The RTL8019AS registers, ring buffer and interrupts; Atari drivers run unmodified.",
     "Packets leave through a built-in address translator, not through your network card."},
    {"usb", "Expansion", "ISP1160 USB host", L::L2, P::UsbHost,
     "The controller of the NetUSBee, its frames and transfers; disk, keyboard and mouse are yours.", "Other kinds of USB devices are not offered."},
    // --- commodités ---
    {"rewind", "Comfort", "Save states, rewind and speed", L::H2, P::Always,
     "The whole machine is stored, restored, slowed down or sped up.", "No Atari could."},
    };
    count = sizeof kEntries / sizeof *kEntries;
    return kEntries;
}
}  // namespace neost
