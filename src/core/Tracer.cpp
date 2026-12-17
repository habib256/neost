// =============================================================================
//  Tracer.cpp — Désassemblage + dump registres via le cœur Moira.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/Tracer.hpp"
#include "util/Env.hpp"
#include "util/Utf8Io.hpp"
#include "core/Cpu68k.hpp"
#include <cstdlib>                      // std::getenv (cycle column opt-in)

bool Tracer::open(const std::string& path) {
    close();
    if (path.empty() || path == "-") {
        f_ = stdout;
        ownsFile_ = false;
    } else {
        f_ = neost::u8::fopen(path.c_str(), "w");
        ownsFile_ = (f_ != nullptr);
    }
    count_ = 0;
    return f_ != nullptr;
}

// Rend true si TOUT est parti sur le disque. Un `fclose` peut échouer alors qu'aucun
// `fprintf` n'avait rien signalé : la libc bufferise, et un disque plein n'échoue
// souvent qu'au flush final. Sans ce retour, une trace TRONQUÉE se présentait comme
// une trace complète — et un diff contre l'oracle rapporte alors une « divergence »
// qui commence pile à l'octet de troncature.
bool Tracer::close() {
    bool ok = true;
    if (f_) {
        if (std::ferror(f_)) ok = false;               // erreur survenue en cours d'écriture
        if (ownsFile_ && std::fclose(f_) != 0) ok = false;
    }
    f_ = nullptr;
    ownsFile_ = false;
    return ok;
}

void Tracer::onInstruction(uint32_t pc) {
    if (!f_) return;
    ++count_;
    if (!cpu_) {                       // pas de CPU câblé (ne devrait pas arriver)
        std::fprintf(f_, "%08X: <cpu absent>\n", pc);
        return;
    }
    // Horloge de l'ordonnanceur (analogue de CyclesGlobalClockCounter d'Hatari), opt-in
    // NEOST_TRACE_CYC=1 pour le harnais de timing différentiel. Émise en TÊTE de
    // ligne pour ne pas perturber les diffs PC↔PC existants quand absente (étalons
    // byte-identiques). Appelé par willExecute AVANT l'instruction réelle : une
    // IRQ ou une attente STOP ne produit plus de fausse entrée de continuation.
    // Le compteur CPU brut contient les 40 cycles de reset,
    // absorbés au premier IACK : ne pas mélanger ces deux origines temporelles.
    static const bool traceCyc = [] {
        const char* s = neost::env::get("NEOST_TRACE_CYC"); return s && *s && *s != '0';
    }();
    if (traceCyc) std::fprintf(f_, "cyc=%lld ",
                               static_cast<long long>(cpu_->traceClockNow()));
    char dis[256];
    cpu_->disassemble(dis, pc);        // désassemblage Moira (syntaxe Musashi), sans effet de bord
    if (logRegs_) {
        uint32_t d[8], a[8];
        for (int i = 0; i < 8; ++i) { d[i] = cpu_->reg(i); a[i] = cpu_->reg(8 + i); }
        const uint16_t sr = cpu_->sr();
        std::fprintf(f_, "%08X: %-38s "
            "D0=%08X D1=%08X D2=%08X D3=%08X D4=%08X D5=%08X D6=%08X D7=%08X "
            "A0=%08X A1=%08X A2=%08X A3=%08X A4=%08X A5=%08X A6=%08X A7=%08X SR=%04X",
            pc, dis,
            d[0], d[1], d[2], d[3], d[4], d[5], d[6], d[7],
            a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], sr);
        if (logRegs030_) {
            const Cpu68k::Regs030 r = cpu_->regs030();
            if (r.cpu030)
                std::fprintf(f_, " USP=%08X ISP=%08X MSP=%08X VBR=%08X CACR=%08X SFC=%X DFC=%X"
                             " TC=%08X MMUSR=%04X", r.usp, r.isp, r.msp, r.vbr, r.cacr,
                             r.sfc, r.dfc, r.tc, r.mmusr & 0xFFFF);
        }
        std::fputc('\n', f_);
    } else {
        std::fprintf(f_, "%08X: %s\n", pc, dis);
    }
}

void Tracer::onInterrupt(int level, int vector) {
    if (!f_ || !logIrq_) return;
    std::fprintf(f_, ">>> IRQ niveau %d, vecteur $%02X\n", level, vector & 0xFF);
}
