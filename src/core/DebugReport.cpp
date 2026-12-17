// =============================================================================
//  DebugReport.cpp — cf. DebugReport.hpp.
//
//  Chaque vue lit l'état par des accesseurs const (peek, debugView, read8Const…) : aucun
//  registre n'est lu par le chemin du 68030, aucun effet de bord (acquittement, FIFO,
//  synchronisation d'une puce paresseuse) n'est déclenché. Une vue montre donc l'état tel
//  que le modèle le tient, à la dernière synchronisation de la puce : le DSP et le Crossbar
//  sont menés jusqu'à l'heure par le prochain accès du 68030, pas par le débogueur.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/DebugReport.hpp"

#include <cstdarg>
#include <cstdio>
#include <string>

#include "core/Machine.hpp"
#include "util/Log.hpp"

namespace neost::debugreport {
namespace {

struct Out {
    std::string s;
    void operator()(const char* fmt, ...) NEOST_PRINTF_FMT(2, 3) {   // cf. util/Log.hpp (MinGW)
        char buf[512];
        va_list ap;
        va_start(ap, fmt);
        std::vsnprintf(buf, sizeof buf, fmt, ap);
        va_end(ap);
        s += buf;
    }
};

const char* onOff(bool b) { return b ? "on" : "off"; }

// ---------------------------------------------------------------------------------------
//  68000 / 68030 : registres
// ---------------------------------------------------------------------------------------
void cpuView(Machine& m, Out& o) {
    Cpu68k& c = m.cpu;
    const uint16_t sr = c.sr();
    char dis[256];
    c.disassemble(dis, c.pc());
    o("PC=%08X  %s\n", c.pc(), dis);
    // [B] MC68030 User's Manual (MC68030UM/AD rév. 2) § 1.3 : T1 T0 S M . I2-I0 . . . X N Z V C.
    o("SR=%04X  T=%u S=%u M=%u IPL=%u  X=%u N=%u Z=%u V=%u C=%u\n", sr, (sr >> 14) & 3, (sr >> 13) & 1,
      (sr >> 12) & 1, (sr >> 8) & 7, (sr >> 4) & 1, (sr >> 3) & 1, (sr >> 2) & 1, (sr >> 1) & 1, sr & 1);
    for (int i = 0; i < 8; ++i) o("D%d=%08X  A%d=%08X\n", i, c.reg(i), i, c.reg(8 + i));
    const Cpu68k::Regs030 r = c.regs030();
    if (!r.cpu030) {
        o("USP=%08X\n", c.usp());
        return;
    }
    o("USP=%08X  ISP=%08X  MSP=%08X\n", r.usp, r.isp, r.msp);
    o("VBR=%08X  SFC=%u  DFC=%u  FC=%u\n", r.vbr, r.sfc, r.dfc, r.fc);
    // [B] MC68030UM § 6.4.1, fig. 6-5 : WA DBE CD CED FD ED (13-8), IBE CI CEI FI EI (4-0).
    o("CACR=%08X  I-cache %s%s%s  D-cache %s%s%s%s\n", r.cacr, onOff(r.cacr & 1), (r.cacr & 2) ? " frozen" : "",
      (r.cacr & 0x10) ? " burst" : "", onOff(r.cacr & 0x100), (r.cacr & 0x200) ? " frozen" : "",
      (r.cacr & 0x1000) ? " burst" : "", (r.cacr & 0x2000) ? " write-allocate" : "");
    o("CAAR=%08X\n", r.caar);
}

void rootPointer(Out& o, const char* name, uint64_t rp) {
    // [B] MC68030UM § 9.7.1, fig. 9-25 : L/U (63), LIMIT (62-48), DT (33-32), adresse (31-4).
    static const char* const kDt[] = {"invalid", "page", "short (4 bytes)", "long (8 bytes)"};
    const uint32_t hi = uint32_t(rp >> 32), lo = uint32_t(rp);
    o("%s=%08X_%08X  %s limit %u, DT %s, table $%08X\n", name, hi, lo, (hi >> 31) ? "lower" : "upper",
      (hi >> 16) & 0x7FFF, kDt[hi & 3], lo & ~0xFu);
}

void ttReg(Out& o, const char* name, uint32_t tt) {
    // [B] MC68030UM § 9.7.3, fig. 9-27 : base (31-24), masque (23-16), E (15), CI (10),
    // R/W (9), RWM (8), FC base (6-4), FC masque (2-0).
    o("%s=%08X  %s", name, tt, (tt & 0x8000) ? "enabled" : "disabled");
    if (tt & 0x8000) {
        const uint32_t base = tt >> 24, mask = (tt >> 16) & 0xFF;
        o(": $%02X000000-$%02XFFFFFF%s %s, FC %u mask %u", base & ~mask, base | mask, (tt & 0x400) ? " cache-inhibit" : "",
          (tt & 0x100) ? "read+write" : ((tt & 0x200) ? "read" : "write"), (tt >> 4) & 7, tt & 7);
    }
    o("\n");
}

void mmuView(Machine& m, Out& o, const std::vector<uint32_t>& tr) {
    const Cpu68k::Regs030 r = m.cpu.regs030();
    if (!r.cpu030) { o("No PMMU on the 68000.\n"); return; }
    // [B] MC68030UM § 9.7.2, fig. 9-26 : E (31), SRE (25), FCL (24), PS (23-20), IS (19-16),
    // TIA-TID (15-0).
    const uint32_t tc = r.tc;
    o("TC=%08X  translation %s%s%s, page %u bytes, IS %u, TIA-TID %u/%u/%u/%u\n", tc,
      (tc & 0x80000000u) ? "ENABLED" : "disabled", (tc & 0x02000000) ? ", SRP for supervisor" : "",
      (tc & 0x01000000) ? ", FC lookup" : "", 1u << ((tc >> 20) & 0xF), (tc >> 16) & 0xF, (tc >> 12) & 0xF,
      (tc >> 8) & 0xF, (tc >> 4) & 0xF, tc & 0xF);
    rootPointer(o, "CRP", r.crp);
    rootPointer(o, "SRP", r.srp);
    ttReg(o, "TT0", r.tt0);
    ttReg(o, "TT1", r.tt1);
    // [B] MC68030UM § 9.7.4, fig. 9-28 : B L S . W I M . . T . . . N.
    o("MMUSR=%04X%s%s%s%s%s%s%s levels %u\n", r.mmusr & 0xFFFF, (r.mmusr & 0x8000) ? " bus-error" : "",
      (r.mmusr & 0x4000) ? " limit" : "", (r.mmusr & 0x2000) ? " supervisor-only" : "",
      (r.mmusr & 0x0800) ? " write-protected" : "", (r.mmusr & 0x0400) ? " invalid" : "",
      (r.mmusr & 0x0200) ? " modified" : "", (r.mmusr & 0x0040) ? " transparent" : "", r.mmusr & 7);
    Cpu68k::AtcLine atc[32];
    const int n = m.cpu.atcLines(atc, 32);
    o("ATC: %d valid entr%s\n", n, n == 1 ? "y" : "ies");
    for (int i = 0; i < n && i < 32; ++i)
        o("  FC%u $%08X -> $%08X%s%s%s%s\n", atc[i].fc, atc[i].logical, atc[i].physical,
          atc[i].busError ? " B" : "", atc[i].wp ? " WP" : "", atc[i].modified ? " M" : "", atc[i].ci ? " CI" : "");
    for (uint32_t a : tr) o("%s", translationLine(m, a).c_str());
}

void fpuView(Machine& m, Out& o) {
    const Cpu68k::Regs030 r = m.cpu.regs030();
    if (!r.cpu030 || !r.fpu) { o("No floating-point coprocessor.\n"); return; }
    o("MC6888%c coprocessor\n", r.fpu68881 ? '1' : '2');
    // [B] MC68881/MC68882 User's Manual (MC68881UM/AD rév. 2) § 1.5 : FPCR = activations
    // d'exception (15-8), précision (7-6), arrondi (5-4) ; FPSR = condition (31-24),
    // quotient (23-16), exceptions (15-8), cumul (7-3).
    static const char* const kPrec[] = {"extended", "single", "double", "undefined"};
    static const char* const kRound[] = {"nearest", "zero", "minus infinity", "plus infinity"};
    o("FPCR=%08X  precision %s, round to %s, enables %02X\n", r.fpcr, kPrec[(r.fpcr >> 6) & 3],
      kRound[(r.fpcr >> 4) & 3], (r.fpcr >> 8) & 0xFF);
    o("FPSR=%08X  N=%u Z=%u I=%u NAN=%u  quotient %02X  exc %02X  aexc %02X\n", r.fpsr, (r.fpsr >> 27) & 1,
      (r.fpsr >> 26) & 1, (r.fpsr >> 25) & 1, (r.fpsr >> 24) & 1, (r.fpsr >> 16) & 0xFF, (r.fpsr >> 8) & 0xFF,
      r.fpsr & 0xF8);
    o("FPIAR=%08X\n", r.fpiar);
    for (int i = 0; i < 8; ++i)
        o("FP%d=%04X_%016llX  %.17Lg\n", i, r.fpSignExp[i], (unsigned long long)r.fpMantissa[i], r.fpValue[i]);
}

// ---------------------------------------------------------------------------------------
//  DSP56001
// ---------------------------------------------------------------------------------------
void dspView(Machine& m, Out& o) {
    if (!m.bus.dsp) { o("No DSP56001 on this machine.\n"); return; }
    const Dsp56001& d = *m.bus.dsp;
    static const char* const kRun[] = {"running", "WAIT", "STOP", "RESET"};
    o("State %s  cycles %llu  PC=P:%04X%s\n", kRun[int(d.runState()) & 3], (unsigned long long)d.cycles(), d.pc(),
      d.breakHit() ? "  [stopped on a DSP breakpoint]" : "");
    // Numérotation des registres : Dsp56001Core.hpp (celle de Hatari dsp_cpu.h).
    o("SR=%06X  OMR=%06X  SP=%02X  LA=%04X  LC=%04X  SSH=%04X SSL=%04X\n", d.reg(0x39), d.reg(0x3a), d.reg(0x3b),
      d.reg(0x3e), d.reg(0x3f), d.reg(0x3c), d.reg(0x3d));
    o("X1=%06X X0=%06X  Y1=%06X Y0=%06X\n", d.reg(0x05), d.reg(0x04), d.reg(0x07), d.reg(0x06));
    o("A=%02X:%06X:%06X  B=%02X:%06X:%06X\n", d.reg(0x0a) & 0xFF, d.reg(0x0c), d.reg(0x08), d.reg(0x0b) & 0xFF,
      d.reg(0x0d), d.reg(0x09));
    for (int i = 0; i < 8; ++i)
        o("R%d=%04X N%d=%04X M%d=%04X\n", i, d.reg(0x10 + i), i, d.reg(0x18 + i), i, d.reg(0x20 + i));
    // Port hôte vu du 68030 ($FFA200-$FFA207) et vu du DSP (X:$FFE8 HCR, X:$FFE9 HSR).
    // [B] DSP56000/DSP56001 User's Manual (1990) § 10.2.
    o("Host (68030 side): ICR=%02X CVR=%02X ISR=%02X IVR=%02X  RX=%02X%02X%02X%s\n", d.hostPeek8(0), d.hostPeek8(1),
      d.hostPeek8(2), d.hostPeek8(3), d.hostPeek8(5), d.hostPeek8(6), d.hostPeek8(7), d.hreq() ? "  HREQ" : "");
    o("Host (DSP side):   HCR=%02X HSR=%02X\n", d.peek(Dsp56001::X, 0xFFE8) & 0xFF, d.peek(Dsp56001::X, 0xFFE9) & 0xFF);
    // [B] UM § 11 (SSI) et § 11.2 (SCI) : CRA/CRB/SSISR en X:$FFEC-$FFEE, SCR/SSR/SCCR en X:$FFF0-$FFF2.
    o("SSI: CRA=%06X CRB=%06X SR=%02X  network slots %u\n", d.peek(Dsp56001::X, 0xFFEC), d.peek(Dsp56001::X, 0xFFED),
      d.peek(Dsp56001::X, 0xFFEE) & 0xFF, d.ssiNetworkSlots());
    o("SCI: SCR=%04X SSR=%02X SCCR=%04X\n", d.peek(Dsp56001::X, 0xFFF0) & 0xFFFF, d.peek(Dsp56001::X, 0xFFF1) & 0xFF,
      d.peek(Dsp56001::X, 0xFFF2) & 0xFFFF);
    // [B] UM § 4 et § 8 : PBC/PCC (X:$FFE0-1), IPR (X:$FFFF), BCR (X:$FFFE).
    o("PBC=%04X PCC=%04X  IPR=%04X BCR=%04X  warnings %u\n", d.peek(Dsp56001::X, 0xFFE0) & 0xFFFF,
      d.peek(Dsp56001::X, 0xFFE1) & 0xFFFF, d.peek(Dsp56001::X, 0xFFFF) & 0xFFFF, d.peek(Dsp56001::X, 0xFFFE) & 0xFFFF,
      d.warnings());
    const auto bps = d.breakpoints();
    if (!bps.empty()) {
        o("Breakpoints:");
        for (uint16_t b : bps) o(" P:%04X", b);
        o("\n");
    }
    uint16_t p = d.pc();
    for (int i = 0; i < 8; ++i) {
        unsigned w = 1;
        const std::string s = d.disassemble(p, &w);
        o("%s P:%04X  %s\n", i == 0 ? ">" : " ", p, s.c_str());
        p = uint16_t(p + (w ? w : 1));
    }
}

// ---------------------------------------------------------------------------------------
//  VIDEL
// ---------------------------------------------------------------------------------------
void videlView(Machine& m, Out& o) {
    if (m.machineType() != MachineType::Falcon) { o("No VIDEL on this machine.\n"); return; }
    Videl& v = m.bus.videl();
    static const char* const kMon[] = {"mono", "RGB", "VGA", "TV"};
    o("Monitor %s  %s  %d bpp  base $%06X  counter $%06X\n", kMon[int(v.monitor()) & 3],
      v.stCompatible() ? "ST-compatible (last write: $FF8260)" : "Falcon mode (last write: $FF8266)", v.bpp(), v.base(),
      v.counter());
    // [B] Atari Falcon030 Service Guide C303062-001 et [D] Hatari videl.c @ 36a8acf0 :
    // LOF $FF820E, LWD $FF8210, SPSHIFT $FF8266, HHT-HEE $FF8282-90, VFT-VSS $FF82A2-AC,
    // VCO $FF82C0, VMD $FF82C2.
    o("LOF=%04X LWD=%04X  ST shift $FF8260=%02X  SPSHIFT=%04X  HSCROLL=%02X\n", v.reg16(0x0E), v.reg16(0x10),
      v.reg16(0x60) >> 8, v.reg16(0x66), v.reg16(0x64) & 0xFF);
    o("HHT=%03X HBB=%03X HBE=%03X HDB=%03X HDE=%03X HSS=%03X HFS=%03X HEE=%03X\n", v.reg16(0x82), v.reg16(0x84),
      v.reg16(0x86), v.reg16(0x88), v.reg16(0x8A), v.reg16(0x8C), v.reg16(0x8E), v.reg16(0x90));
    o("VFT=%03X VBB=%03X VBE=%03X VDB=%03X VDE=%03X VSS=%03X\n", v.reg16(0xA2), v.reg16(0xA4), v.reg16(0xA6),
      v.reg16(0xA8), v.reg16(0xAA), v.reg16(0xAC));
    o("VCO=%04X VMD=%04X  clock /%d per pixel, divider %d\n", v.reg16(0xC0), v.reg16(0xC2), v.cyclesPerPixel(),
      v.divider());
    const Videl::Layout L = v.frameLayout();
    if (L.valid)
        o("Picture: %d x %d active, borders L%d R%d T%d B%d, presented %d x %d%s%s\n", L.xsize, L.ysize, L.left, L.right,
          L.top, L.bottom, L.width, L.height, L.dbl > 1 ? ", line-doubled" : "", L.interlace ? ", interlaced" : "");
    else
        o("Picture: no valid layout this frame\n");
    const Videl::Timing& T = v.frameTiming();
    if (T.valid)
        o("Timing: %d bus cycles/line, %d lines/frame, %d displayed from %d, DE %d-%d, %.3f kHz / %.3f Hz\n",
          T.cyclesPerLine, T.linesPerFrame, T.displayLines, T.dispStartLine, T.lineStartCycle, T.lineEndCycle,
          T.lineHz / 1000.0, T.fieldHz);
}

// ---------------------------------------------------------------------------------------
//  Crossbar
// ---------------------------------------------------------------------------------------
void crossbarView(Machine& m, Out& o) {
    if (!m.bus.crossbar) { o("No Crossbar on this machine.\n"); return; }
    const Crossbar& x = m.xbar;
    auto r = [&](unsigned off) { return x.peek8(0xFF8900u + off); };
    o("Registers $FF8900-$FF8943:\n");
    for (unsigned row = 0; row < 0x44; row += 16) {
        o("  %02X:", row);
        for (unsigned i = row; i < row + 16 && i < 0x44; ++i) o(" %02X", r(i));
        o("\n");
    }
    // [B] Falcon030 Toolkit (Atari, 1993) Sound.3-Sound.7 : $8901 contrôle, $8920-21 pistes
    // et mode, $8930 horloges des sources, $8932 matrice des destinations, $8934-35 diviseurs.
    o("DMA play %s, record %s, control $8901=%02X\n", x.playing() ? "RUNNING" : "stopped",
      x.recording() ? "RUNNING" : "stopped", r(0x01));
    static const char* const kSrc[] = {"DMA play", "DSP transmit", "external in", "ADC"};
    static const char* const kDst[] = {"DMA record", "DSP receive", "external out", "DAC"};
    static const char* const kClk[] = {"25.175 MHz", "external", "32 MHz", "none"};
    const uint16_t dst = uint16_t(r(0x32) << 8 | r(0x33));
    for (int d = 0; d < 4; ++d) {
        const unsigned nib = (dst >> (4 * d)) & 0xF;
        o("  %-12s <- %-12s (nibble %X%s)\n", kDst[d], kSrc[(nib >> 1) & 3], nib, (nib & 1) ? ", handshake off" : "");
    }
    for (int s = 0; s < 4; ++s) {
        const Crossbar::RateInfo ri = x.rate(Crossbar::Source(s));
        o("  %-12s clock %-10s divisor %u%s  %.1f Hz\n", kSrc[s], kClk[int(ri.clock) & 3], ri.divisor,
          ri.steCompat ? " (STE compatible)" : "", ri.hz);
    }
    o("Codec %s, DAC L=%d R=%d, GPIO dir %02X data %02X\n", x.codecMuted() ? "muted" : "on", x.dacLeft(), x.dacRight(),
      x.gpioDirection(), x.gpioData());
}

// ---------------------------------------------------------------------------------------
//  MFP 68901 (ST et second MFP du TT), SCU
// ---------------------------------------------------------------------------------------
void mfpView(const Mfp& f, Out& o, uint32_t base) {
    o("Base $%06X  GPIP=%02X AER=%02X DDR=%02X  VR=%02X (vector base $%02X, %s EOI)\n", base, f.gpip, f.aer, f.ddr,
      f.vr, f.vr & 0xF0, (f.vr & 8) ? "software" : "automatic");
    o("IERA=%02X IPRA=%02X ISRA=%02X IMRA=%02X\n", f.iera, f.ipra, f.isra, f.imra);
    o("IERB=%02X IPRB=%02X ISRB=%02X IMRB=%02X\n", f.ierb, f.iprb, f.isrb, f.imrb);
    // [B] MC68901 data sheet § 5 : TxCR 1-7 = délai (prédiviseur 4,10,16,50,64,100,200),
    // 8 = comptage d'événements, 9-15 = largeur d'impulsion.
    static const int kPre[] = {0, 4, 10, 16, 50, 64, 100, 200};
    for (int t = 0; t < 4; ++t) {
        const int c = f.timerCtrl(t);
        char mode[40];
        if (c == 0) std::snprintf(mode, sizeof mode, "stopped");
        else if (c == 8) std::snprintf(mode, sizeof mode, "event count");
        else if (c > 8) std::snprintf(mode, sizeof mode, "pulse width /%d", kPre[c & 7]);
        else std::snprintf(mode, sizeof mode, "delay /%d", kPre[c]);
        o("Timer %c: ctrl %X (%s), data %02X\n", 'A' + t, c, mode, f.readTimerData(t));
    }
}

void scuView(Machine& m, Out& o) {
    const Scu& s = m.bus.scu;
    // [B] TT030 Hardware Reference Manual (juin 1990), SCU $FF8E01-$FF8E0F.
    o("System interrupt mask $FF8E01=%02X  state $FF8E03=%02X\n", s.read8(0x01), s.read8(0x03));
    o("System interrupter $FF8E05=%02X  VME interrupter $FF8E07=%02X\n", s.read8(0x05), s.read8(0x07));
    o("GPR1 $FF8E09=%02X  GPR2 $FF8E0B=%02X\n", s.read8(0x09), s.read8(0x0B));
    o("VME interrupt mask $FF8E0D=%02X  state $FF8E0F=%02X\n", s.read8(0x0D), s.read8(0x0F));
}

// ---------------------------------------------------------------------------------------
//  SCC Z85C30
// ---------------------------------------------------------------------------------------
void sccView(Machine& m, Out& o) {
    if (!m.bus.scc) { o("No SCC on this machine.\n"); return; }
    const Scc& s = m.scc;
    for (int ch = 0; ch < 2; ++ch) {
        o("Channel %c: async %d baud, %d byte(s) queued from the host%s\n", 'A' + ch, s.asyncBaud(ch),
          s.debugRxQueued(ch), s.dtrAsserted(ch) ? ", DTR asserted" : "");
        o("  WR:");
        for (int r = 0; r < 16; ++r) o(" %02X", s.debugWr(ch, r));
        o("\n  RR:");
        for (int r = 0; r < 16; ++r) o(" %02X", s.debugRr(ch, r));
        o("\n");
    }
    o("IRQ %s\n", s.irqActive() ? "asserted" : "idle");
}

// ---------------------------------------------------------------------------------------
//  NCR 5380 (TT : DMAC ; Falcon : par le DMA ST) et IDE du Falcon
// ---------------------------------------------------------------------------------------
void scsiView(Machine& m, Out& o) {
    const bool tt = m.machineType() == MachineType::Tt;
    if (!tt && !machineHasDmaScsi(m.machineType())) { o("No NCR 5380 on this machine.\n"); return; }
    const TtScsi& s = m.bus.ttScsi;
    const Ncr5380::DebugView v = s.debugView();
    static const char* const kPhase[] = {"DATA OUT", "DATA IN", "COMMAND", "STATUS", "?", "?", "MESSAGE OUT", "MESSAGE IN"};
    // [B] NCR 5380 Design Manual : registres 0-7 (ODR, ICR, MR, TCR, SER…).
    o("Phase %s  target %u  initiator mask %02X%s%s%s\n", v.phase < 0 ? "bus free" : kPhase[v.phase & 7], v.target,
      v.initiatorMask, v.arbitration ? "  arbitrating" : "", v.selecting ? "  selecting" : "", v.irq ? "  IRQ" : "");
    o("ODR=%02X ICR=%02X MR=%02X TCR=%02X SER=%02X  input %02X  busy-error %u end-of-DMA %u\n", v.output, v.icr, v.mode,
      v.tcr, v.selectEnable, v.input, v.busyError, v.endOfDma);
    o("Last command %02X, offset %u, CDB:", v.opcode, v.offset);
    for (int i = 0; i < 12; ++i) o(" %02X", v.cdb[size_t(i)]);
    o("\n");
    for (int id = 0; id < 8; ++id)
        if (!s.mountedPath(id).empty()) o("  ID %d: %s\n", id, s.mountedPath(id).c_str());
    if (s.cdRomId() >= 0) o("  ID %d: CD-ROM\n", s.cdRomId());
    if (tt)   // [B] TT030 Hardware Reference Manual : DMAC $FF8701-$FF870F, contrôle $FF8715.
        o("TT DMAC: pointer $%08X  count %u  control %02X\n", s.dmaPointer(), s.dmaCount(), s.dmaControlReg());
}

void ideView(Machine& m, Out& o) {
    if (!m.bus.falconIde) { o("No IDE port on this machine.\n"); return; }
    const FalconIde& ide = m.ide;
    static const char* const kPh[] = {"idle", "busy", "DATA IN", "DATA OUT", "packet"};
    o("Selected unit %d%s\n", ide.selectedUnit(), ide.resetAsserted() ? "  RESET- asserted" : "");
    for (int u = 0; u < 2; ++u) {
        const FalconIde::UnitView v = ide.unitView(u);
        o("Unit %d (%s): %s%s\n", u, u ? "slave" : "master",
          ide.present(u) ? (ide.isCdRom(u) ? "ATAPI CD-ROM" : "ATA disk") : "absent",
          ide.present(u) && !ide.isCdRom(u) ? (" " + ide.mountedPath(u)).c_str() : "");
        if (!ide.present(u)) continue;
        // [B] ATA-1 (X3T10/791D) § 7.2 : Error, Feature, Sector Count, Sector Number, Cylinder
        // Low/High, Drive/Head, Status.
        o("  ERR=%02X FEAT=%02X CNT=%02X SEC=%02X CYL=%02X%02X HEAD=%02X STATUS=%02X  cmd %02X %s%s  LBA %u, %u left\n",
          v.error, v.feature, v.count, v.sector, v.cylHi, v.cylLo, v.head, v.status, v.command, kPh[v.phase % 5],
          v.irq ? " IRQ" : "", v.lba, v.remaining);
    }
}

// ---------------------------------------------------------------------------------------
//  Horloge et NVRAM
// ---------------------------------------------------------------------------------------
void rtcView(Machine& m, Out& o) {
    NvramImage img{};
    if (!nvramLoad(m, img)) { o("No battery-backed NVRAM on this machine.\n"); return; }
    o("%s, RAM bytes 14-63 (checksum %s):\n",
      m.machineType() == MachineType::Tt ? "MC146818A ($FF8961/$FF8963)" : "NVRAM of the Falcon ($FF8961/$FF8963)",
      nvramChecksumOk(img) ? "valid" : "INVALID - TOS will reset to defaults");
    for (unsigned row = 0; row < 50; row += 16) {
        o("  %02u:", row + 14);
        for (unsigned i = row; i < row + 16 && i < 50; ++i) o(" %02X", img[i]);
        o("\n");
    }
    // [D] Disposition : Hatari src/falcon/nvram.h @ 36a8acf0 (NVRAM_OS1 14 … NVRAM_SCSI 30).
    o("Boot OS preference %02X%02X  language %u (%s)  keyboard %u (%s)\n", img[0], img[1], img[6],
      tosLanguageName(img[6]), img[7], tosLanguageName(img[7]));
    o("Date/time format %02X, separator '%c', boot delay %u s\n", img[8], img[9] >= 0x20 && img[9] < 0x7F ? img[9] : '?',
      img[10]);
    if (m.machineType() == MachineType::Falcon) {
        const uint16_t mode = uint16_t(img[14] << 8 | img[15]);
        o("Boot video mode %04X: %s\n", mode, falconModeText(mode).c_str());
        o("SCSI initiator ID %u, arbitration %s\n", img[16] & 7, onOff(img[16] & 0x80));
    }
}

}  // namespace

// =======================================================================================
std::vector<std::string> views(const Machine& m) {
    const MachineType t = m.machineType();
    std::vector<std::string> v{"cpu"};
    if (machineHas68030(t)) { v.push_back("mmu"); v.push_back("fpu"); }
    if (t == MachineType::Falcon) { v.push_back("dsp"); v.push_back("videl"); v.push_back("crossbar"); v.push_back("ide"); }
    v.push_back("mfp");
    if (t == MachineType::Tt) v.push_back("mfp2");
    if (t == MachineType::Tt || t == MachineType::MegaSte) v.push_back("scu");
    if (machineHasScc(t)) v.push_back("scc");
    if (t == MachineType::Tt || machineHasDmaScsi(t)) v.push_back("scsi");
    if (machineHas68030(t)) v.push_back("rtc");
    return v;
}

bool available(const Machine& m, const std::string& view) {
    for (const auto& v : views(m)) if (v == view) return true;
    return false;
}

std::string report(Machine& m, const std::string& view, const std::vector<uint32_t>& translate) {
    Out o;
    if (!available(m, view)) { o("View '%s' does not exist on the %s.\n", view.c_str(), machineName(m.machineType())); return o.s; }
    if (view == "cpu") cpuView(m, o);
    else if (view == "mmu") mmuView(m, o, translate);
    else if (view == "fpu") fpuView(m, o);
    else if (view == "dsp") dspView(m, o);
    else if (view == "videl") videlView(m, o);
    else if (view == "crossbar") crossbarView(m, o);
    else if (view == "ide") ideView(m, o);
    else if (view == "mfp") mfpView(m.mfp, o, 0xFFFA01);
    else if (view == "mfp2") mfpView(m.mfpTt, o, 0xFFFA81);
    else if (view == "scu") scuView(m, o);
    else if (view == "scc") sccView(m, o);
    else if (view == "scsi") scsiView(m, o);
    else if (view == "rtc") rtcView(m, o);
    return o.s;
}

std::string translationLine(Machine& m, uint32_t logical) {
    Out o;
    o("Translate $%08X:", logical);
    // [B] MC68030UM § 4.2, tableau 4-1 : FC 1 données utilisateur, 2 programme utilisateur,
    // 5 données superviseur, 6 programme superviseur.
    static const struct { uint8_t fc; const char* name; } kFc[] = {{1, "UD"}, {2, "UP"}, {5, "SD"}, {6, "SP"}};
    for (const auto& f : kFc) {
        uint32_t phys = 0;
        if (m.cpu.translate(logical, f.fc, false, phys)) o(" %s $%08X", f.name, phys);
        else o(" %s fault", f.name);
    }
    uint32_t wp = 0;
    if (!m.cpu.translate(logical, 5, true, wp)) o("  (supervisor write faults)");
    o("\n");
    return o.s;
}

// =======================================================================================
//  NVRAM
// =======================================================================================
namespace {
bool parseHex(const std::string& hex, NvramImage& out) {
    if (hex.size() != 2 * out.size()) return false;
    for (size_t i = 0; i < out.size(); ++i) {
        unsigned v = 0;
        if (std::sscanf(hex.c_str() + 2 * i, "%2x", &v) != 1) return false;
        out[i] = uint8_t(v);
    }
    return true;
}
std::string toHex(const NvramImage& img) {
    static const char digits[] = "0123456789abcdef";
    std::string s;
    for (uint8_t b : img) { s.push_back(digits[b >> 4]); s.push_back(digits[b & 15]); }
    return s;
}
}  // namespace

bool nvramLoad(Machine& m, NvramImage& out) {
    if (m.machineType() == MachineType::Tt) return parseHex(m.bus.ttRtc().batteryImage(), out);
    if (m.machineType() == MachineType::Falcon) return parseHex(m.bus.falconNvram().batteryImage(), out);
    return false;
}

bool nvramStore(Machine& m, NvramImage img) {
    nvramFixChecksum(img);
    if (m.machineType() == MachineType::Tt) return m.bus.ttRtc().loadBatteryImage(toHex(img));
    if (m.machineType() == MachineType::Falcon) return m.bus.falconNvram().loadBatteryImage(toHex(img));
    return false;
}

// [C] TOS 4.02 $E021F8 additionne les octets $0E-$3D (cf. FalconNvram.cpp) ; octet 62 =
// complément, octet 63 = somme. [D] Hatari nvram.c @ 36a8acf0 (CKS_RANGE_START 14).
bool nvramChecksumOk(const NvramImage& img) {
    uint8_t sum = 0;
    for (size_t i = 0; i < 48; ++i) sum += img[i];
    return img[48] == uint8_t(~sum) && img[49] == sum;
}

void nvramFixChecksum(NvramImage& img) {
    uint8_t sum = 0;
    for (size_t i = 0; i < 48; ++i) sum += img[i];
    img[48] = uint8_t(~sum);
    img[49] = sum;
}

// [D] Codes pays de TOS : Hatari src/includes/tos.h @ 36a8acf0 (TOS_LANG_*).
const char* tosLanguageName(unsigned code) {
    static const char* const kNames[] = {"USA", "Germany", "France", "UK", "Spain", "Italy", "Sweden",
                                         "Switzerland (French)", "Switzerland (German)", "Turkey", "Finland",
                                         "Norway", "Denmark", "Saudi Arabia", "Netherlands", "Czech Republic",
                                         "Hungary", "Poland"};
    if (code < sizeof kNames / sizeof kNames[0]) return kNames[code];
    if (code == 19) return "Russia";
    if (code == 24) return "Romania";
    if (code == 31) return "Greece";
    return "?";
}

// [C] EmuTOS bios/videl.h @ 05285e5 : VERTICAL $100, COMPAT $80, OVERSCAN $40, PAL $20,
// VGA $10, 80COL $08, profondeur bits 0-2 (1, 2, 4, 8, 16 bits par pixel).
std::string falconModeText(uint16_t mode) {
    static const char* const kDepth[] = {"2 colours", "4 colours", "16 colours", "256 colours", "true colour",
                                         "?", "?", "?"};
    std::string s = kDepth[mode & 7];
    s += (mode & 0x08) ? ", 80 columns" : ", 40 columns";
    s += (mode & 0x10) ? ", VGA" : ", TV/RGB";
    s += (mode & 0x20) ? ", PAL" : ", NTSC";
    if (mode & 0x40) s += ", overscan";
    if (mode & 0x80) s += ", ST compatible";
    if (mode & 0x100) s += (mode & 0x10) ? ", line doubling" : ", interlace";
    return s;
}

}  // namespace neost::debugreport
