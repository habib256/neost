// Hd6301 — voir Hd6301.hpp.
#include "io/Hd6301.hpp"
#include <algorithm>

namespace {
// [B] Handbook, tables 3-2-1 à 3-2-4 p. 171-174. 0 : code indéfini (TRAP).
constexpr uint8_t kCycles[256] = {
//  0  1  2  3  4  5  6  7  8  9  A  B  C  D  E  F
    0, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,   // 0
    1, 1, 0, 0, 0, 0, 1, 1, 2, 2, 4, 1, 0, 0, 0, 0,   // 1
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,   // 2
    1, 1, 3, 3, 1, 1, 4, 4, 4, 5, 1,10, 5, 7, 9,12,   // 3
    1, 0, 0, 1, 1, 0, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1,   // 4
    1, 0, 0, 1, 1, 0, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1,   // 5
    6, 7, 7, 6, 6, 7, 6, 6, 6, 6, 6, 5, 6, 4, 3, 5,   // 6
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 4, 6, 4, 3, 5,   // 7
    2, 2, 2, 3, 2, 2, 2, 0, 2, 2, 2, 2, 3, 5, 3, 0,   // 8
    3, 3, 3, 4, 3, 3, 3, 3, 3, 3, 3, 3, 4, 5, 4, 4,   // 9
    4, 4, 4, 5, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5,   // A
    4, 4, 4, 5, 4, 4, 4, 4, 4, 4, 4, 4, 5, 6, 5, 5,   // B
    2, 2, 2, 3, 2, 2, 2, 0, 2, 2, 2, 2, 3, 0, 3, 0,   // C
    3, 3, 3, 4, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4,   // D
    4, 4, 4, 5, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5,   // E
    4, 4, 4, 5, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5,   // F
};
constexpr int kInterruptCycles = 12;
// TRCSR
constexpr uint8_t RDRF = 0x80, ORFE = 0x40, TDRE = 0x20, RIE = 0x10, RE = 0x08, TIE = 0x04, TE = 0x02, WU = 0x01;
// TCSR
constexpr uint8_t ICF = 0x80, OCF = 0x40, TOF = 0x20;
}  // namespace

void Hd6301::powerOn(int64_t cycle) {
    ram_.fill(0);
    ramControl_ = 0; // perte de VCC
    cycle_ = cycle;
    txEnd_ = lastLow_ = cycle;
    traps_ = 0;
    reset();
}

void Hd6301::reset() {
    for (uint8_t& d : ddr_) d = 0;
    for (uint8_t& l : latch_) l = 0;
    // [B] Hitachi HD6301V1, Handbook 1989 § 2.11 p. 162-163 (dbee534e…).
    // RES réactive la RAM. STBY est un témoin logiciel conservé sous tension.
    ramControl_ |= 0x40;
    frcHigh_ = compareHold_ = 0; frcPending_ = false;
    tcsr_ = tcsrRead_ = 0; ocr_ = 0xFFFF; frcBase_ = cycle_; frcLow_ = 0;
    rmcr_ = 0; trcsr_ = TDRE; trcsrRead_ = 0;
    txEnd_ = std::min(txEnd_, cycle_);                       // l'octet en cours d'émission est perdu
    lastLow_ = std::min(lastLow_, cycle_);
    cc_ = 0xD0; halted_ = stacked_ = false; maskUntil_ = 0;
    pc_ = read16(0xFFFE);
}

// --- mémoire et registres ----------------------------------------------------
uint8_t Hd6301::read(uint16_t a) {
    if (a >= 0xF000) return rom_[a & 0x0FFF];
    // [B] Handbook p. 246 : RAME à zéro interdit lecture et écriture internes.
    // [F] Bus absent en mode 7 : $FF à vérifier sur un clavier par lecture de $80, RAME coupé.
    if (a >= 0x80 && a < 0x100) return (ramControl_ & 0x40) ? ram_[a - 0x80] : 0xFF;
    if (a < 0x20) return ioRead(uint8_t(a));
    return 0xFF;
}
void Hd6301::write(uint16_t a, uint8_t v) {
    if (a >= 0x80 && a < 0x100 && (ramControl_ & 0x40)) ram_[a - 0x80] = v;
    else if (a < 0x20) ioWrite(uint8_t(a), v);
}

uint8_t Hd6301::ioRead(uint8_t a) {
    const auto port = [&](int n, uint8_t pins) { return uint8_t((latch_[n] & ddr_[n]) | (pins & ~ddr_[n])); };
    switch (a) {
    case 0x02: {
        // Colonnes pilotées à 0 par P31-P37 (bits 1 à 7) et P40-P47 (bits 8 à 15).
        const uint16_t driven = uint16_t((uint8_t(~latch_[3]) & ddr_[3]) << 8 | (uint8_t(~latch_[2]) & ddr_[2]));
        return port(0, board_.port1(driven));
    }
    case 0x03: return uint8_t(port(1, uint8_t(board_.port2() | 0x18)) | 0xE0);       // bits 7-5 : mode 7
    case 0x06: return port(2, 0xFF);
    case 0x07: return port(3, board_.port4((latch_[1] & ddr_[1] & 1) != 0));
    case 0x08: tcsrRead_ = tcsr_ & (ICF | OCF | TOF); return tcsr_;
    case 0x09:
        if (tcsrRead_ & TOF) { tcsr_ &= uint8_t(~TOF); tcsrRead_ &= uint8_t(~TOF); }
        // [B] Handbook p. 237 : $F7FF lu à cheval sur le passage à $F800
        // reste $F7FF grâce au verrou de lecture parallèle.
        frcLow_ = uint8_t(frc());
        return uint8_t(frc() >> 8);
    case 0x0A: return frcLow_;
    case 0x0B: return uint8_t(ocr_ >> 8);
    case 0x0C: return uint8_t(ocr_);
    case 0x0D:
        if (tcsrRead_ & ICF) { tcsr_ &= uint8_t(~ICF); tcsrRead_ &= uint8_t(~ICF); }
        return uint8_t(icr_ >> 8);
    case 0x0E: return uint8_t(icr_);
    case 0x11: trcsrRead_ = trcsr_; return trcsr_;
    case 0x12: {
        const uint8_t seen = trcsrRead_ & (RDRF | ORFE);
        trcsr_ &= uint8_t(~seen); trcsrRead_ &= uint8_t(~seen);
        return rdr_;
    }
    // [B] Bits inutilisés à un : Hitachi, « HD6301/HD6303 Series Handbook », 1989, table 2-2-1, p. 136 (HD6301V1), sha256
    //     dbee534e…. La table donne la valeur initiale, sans parler d'une relecture après écriture de $00.
    case 0x14: return uint8_t(ramControl_ | 0x3F);
    default: return 0xFF;                                    // DDR et registres en écriture seule
    }
}

void Hd6301::ioWrite(uint8_t a, uint8_t v) {
    switch (a) {
    case 0x00: ddr_[0] = v; break;
    case 0x01: ddr_[1] = v & 0x1F; break;
    case 0x02: latch_[0] = v; break;
    // [B] Handbook § 2.4 p. 142-143 : P21 est une entrée ou la sortie du timer.
    case 0x03: latch_[1] = uint8_t((latch_[1] & 2) | (v & 0x1D)); break;
    case 0x04: ddr_[2] = v; break;
    case 0x05: ddr_[3] = v; break;
    case 0x06: latch_[2] = v; break;
    case 0x07: latch_[3] = v; break;
    case 0x08: tcsr_ = uint8_t((tcsr_ & 0xE0) | (v & 0x1F)); break;
    // [B] Fig. 2-5-2 p. 147 : au front E, $09 précharge $FFF8,
    // puis $0A valide la paire. La lecture a son propre verrou de poids faible.
    case 0x09:
        frcHigh_ = v; frcPending_ = true;
        frcBase_ = cycle_ + 1 - 0xFFF8;
        compareHold_ = 2;
        break;
    case 0x0A:
        // [F] À mesurer sur V1 en séparant les deux écritures par des NOP.
        // Seule la paire consécutive est illustrée p. 238.
        if (frcPending_) {
            frcBase_ = cycle_ + 1 - ((frcHigh_ << 8) | v);
            frcPending_ = false;
        }
        break;
    case 0x0B: case 0x0C:
        // [B] p. 148 : inhibition pendant l’écriture haute et le cycle suivant.
        if (a == 0x0B) compareHold_ = 2;
        ocr_ = a == 0x0B ? uint16_t(v << 8 | (ocr_ & 0xFF)) : uint16_t((ocr_ & 0xFF00) | v);
        if (tcsrRead_ & OCF) { tcsr_ &= uint8_t(~OCF); tcsrRead_ &= uint8_t(~OCF); }
        break;
    case 0x14: ramControl_ = v & 0xC0; break;
    case 0x10: {
        const bool stopped = !bitCycles();
        rmcr_ = v & 0x0F;
        if (stopped && bitCycles()) {
            if (trcsr_ & TE) txEnd_ = cycle_ + 10 * bitCycles();
            if (trcsr_ & WU) lastLow_ = cycle_;
        }
        break;
    }
    case 0x11: {
        const bool wasOn = trcsr_ & TE;
        trcsr_ = uint8_t((trcsr_ & 0xE0) | (v & 0x1F));
        if ((v & WU) != 0) lastLow_ = cycle_;                // dix « 1 » à compter d'ici
        // [B] Handbook p. 152 : TE armé émet un préambule de dix « 1 ».
        if (!wasOn && (v & TE)) txEnd_ = cycle_ + 10 * bitCycles();
        break;
    }
    case 0x13:
        tdr_ = v;
        if (trcsrRead_ & TDRE) { trcsr_ &= uint8_t(~TDRE); trcsrRead_ &= uint8_t(~TDRE); }
        break;
    default: break;
    }
}

// --- périphériques -----------------------------------------------------------
void Hd6301::startTx() {
    const int bit = bitCycles();
    if (!(trcsr_ & TE) || !bit || cycle_ < txEnd_ || (cycle_ & (bit - 1))) return;
    txEnd_ = cycle_ + 10 * bit;
    trcsr_ |= TDRE;
    board_.txStart(tdr_, cycle_, txEnd_);
}

void Hd6301::receive(uint8_t v, bool stopBit) {
    if (!bitCycles() || !(trcsr_ & RE) || (trcsr_ & WU)) return;
    // [B] Handbook p. 127 : contrairement au HD6303R1, le HD6301V1 ne
    // transfère rien au RDR sans stop. Même conservation en débordement.
    // [B] p. 152-153, 156 : chaque drapeau s’acquitte après sa propre lecture.
    if (!stopBit || (trcsr_ & RDRF)) {
        trcsrRead_ &= uint8_t(~ORFE);
        trcsr_ |= ORFE;
    } else {
        rdr_ = v;
        trcsrRead_ &= uint8_t(~RDRF);
        trcsr_ |= RDRF;
    }
}

void Hd6301::advance(int n) {
    for (int i = 0; i < n; ++i) {
        ++cycle_;
        const uint16_t f = frc();
        if (compareHold_) --compareHold_;
        else if (f == ocr_) {
            // [B] p. 147 et 149 : OLVL transféré à P21 à chaque égalité,
            // indépendamment de la validation de l’IRQ et de la direction.
            latch_[1] = uint8_t((latch_[1] & ~2) | ((tcsr_ & 1) << 1));
            tcsr_ |= OCF;
        }
        if (f == 0) tcsr_ |= TOF;
        if (!(trcsr_ & TDRE)) startTx();
    }
    // [B] p. 152 : dix « 1 » consécutifs, aux périodes choisies par RMCR.
    if ((trcsr_ & WU) && bitCycles() && cycle_ - lastLow_ >= 10 * bitCycles()) trcsr_ &= uint8_t(~WU);
}

// --- interruptions -----------------------------------------------------------
void Hd6301::stackAll() { push16(pc_); push16(x_); push(a_); push(b_); push(cc_); }
void Hd6301::enter(uint16_t vector) {
    if (!stacked_) stackAll();
    halted_ = stacked_ = false;
    cc_ |= I;
    pc_ = read16(vector);
}
bool Hd6301::serveInterrupt() {
    uint16_t vector = 0;
    if ((tcsr_ & ICF) && (tcsr_ & 0x10)) vector = 0xFFF6;
    else if ((tcsr_ & OCF) && (tcsr_ & 0x08)) vector = 0xFFF4;
    else if ((tcsr_ & TOF) && (tcsr_ & 0x04)) vector = 0xFFF2;
    else if (((trcsr_ & (RDRF | ORFE)) && (trcsr_ & RIE)) || ((trcsr_ & TDRE) && (trcsr_ & TIE))) vector = 0xFFF0;
    if (!vector) return false;
    if (cc_ & I) { if (halted_ && !stacked_) halted_ = false; return false; }    // SLP reprend sans service
    if (cycle_ < maskUntil_) return false;                   // CLI ou TAP trop récent (cf. en-tête)
    enter(vector);
    return true;
}

void Hd6301::run(int64_t until) {
    while (cycle_ < until) advance(step());
}

int Hd6301::step() {
    if (serveInterrupt()) return kInterruptCycles;
    if (halted_) return 1;
    // [B] Handbook § 2.13, table 2-13-1 : en mode 7, lire une instruction hors RAM et ROM est une erreur d'adresse.
    if (pc_ < 0x80 || (pc_ >= 0x100 && pc_ < 0xF000)) { ++traps_; enter(0xFFEE); return kInterruptCycles; }
    const uint16_t at = pc_;
    const uint8_t op = fetch();
    if (!kCycles[op]) { pc_ = at; ++traps_; enter(0xFFEE); return kInterruptCycles; }
    return execute(op);
}

// --- arithmétique ------------------------------------------------------------
uint8_t Hd6301::add8(uint8_t a, uint8_t m, int c) {
    const int r = a + m + c;
    flag(H, ((a ^ m ^ r) & 0x10) != 0);
    flag(V, (~(a ^ m) & (a ^ r) & 0x80) != 0);
    flag(C, r > 0xFF); nz8(uint8_t(r));
    return uint8_t(r);
}
uint8_t Hd6301::sub8(uint8_t a, uint8_t m, int c) {
    const int r = a - m - c;
    flag(V, ((a ^ m) & (a ^ r) & 0x80) != 0);
    flag(C, r < 0); nz8(uint8_t(r));
    return uint8_t(r);
}
uint8_t Hd6301::unary(int op, uint8_t v, bool& store) {
    uint8_t r = v;
    const int c = cc_ & C;
    const auto shifted = [&](uint8_t out, bool carry) {
        flag(C, carry); nz8(out); flag(V, ((cc_ & N) != 0) != carry); return out;
    };
    switch (op) {
    case 0x0: r = uint8_t(-v); flag(V, r == 0x80); flag(C, r != 0); nz8(r); break;
    case 0x3: r = uint8_t(~v); flag(V, false); flag(C, true); nz8(r); break;
    case 0x4: r = shifted(uint8_t(v >> 1), v & 1); break;
    case 0x6: r = shifted(uint8_t(v >> 1 | c << 7), v & 1); break;
    case 0x7: r = shifted(uint8_t(v >> 1 | (v & 0x80)), v & 1); break;
    case 0x8: r = shifted(uint8_t(v << 1), v & 0x80); break;
    case 0x9: r = shifted(uint8_t(v << 1 | c), v & 0x80); break;
    case 0xA: r = uint8_t(v - 1); flag(V, v == 0x80); nz8(r); break;
    case 0xC: r = uint8_t(v + 1); flag(V, v == 0x7F); nz8(r); break;
    case 0xD: flag(V, false); flag(C, false); nz8(v); store = false; break;
    case 0xF: r = 0; flag(V, false); flag(C, false); nz8(0); break;
    default: break;
    }
    return r;
}
bool Hd6301::condition(int op) const {
    const bool c = cc_ & C, v = cc_ & V, z = cc_ & Z, n = cc_ & N;
    bool r = true;
    switch (op >> 1) {
    case 0: r = true; break;
    case 1: r = !c && !z; break;
    case 2: r = !c; break;
    case 3: r = !z; break;
    case 4: r = !v; break;
    case 5: r = !n; break;
    case 6: r = n == v; break;
    case 7: r = !z && n == v; break;
    }
    return (op & 1) ? !r : r;
}

int Hd6301::execute(uint8_t op) {
    int cycles = kCycles[op];
    // [B] Handbook p. 176-178 : les écritures précèdent la lecture du prochain
    // opcode. Séparer les deux fronts de STD/STS/STX pour le compteur et OCR.
    // Le reste de l'instruction est toujours avancé une seule fois par run().
    const auto timeTimerRead = [&](uint16_t ea, int remaining) {
        if (ea >= 8 && ea <= 0x0D) {
            advance(cycles - remaining);
            cycles = remaining;
        }
    };
    const auto storeTimer = [&](uint16_t ea, uint16_t value, bool word) {
        if (ea > 0x0C || ea < (word ? 0x07 : 0x08)) {
            if (word) write16(ea, value);
            else write(ea, uint8_t(value));
            return;
        }
        advance(cycles - (word ? 3 : 2));
        if (word) { write(ea++, uint8_t(value >> 8)); advance(1); }
        write(ea, uint8_t(value));
        cycles = 2;
    };
    const auto d = [&] { return uint16_t(a_ << 8 | b_); };
    const auto setD = [&](uint16_t v) { a_ = uint8_t(v >> 8); b_ = uint8_t(v); };
    if (op >= 0x80) {
        const int mode = (op >> 4) & 3;                      // 0 immédiat, 1 direct, 2 indexé, 3 étendu
        uint8_t& acc = (op & 0x40) ? b_ : a_;
        const int lo = op & 0x0F;
        const bool wide = lo == 0x3 || lo >= 0xC;
        if (op == 0x8D) { const int8_t r = int8_t(fetch()); push16(pc_); pc_ = uint16_t(pc_ + r); return cycles; }
        uint16_t ea = 0;
        switch (mode) {
        case 0: ea = pc_; pc_ = uint16_t(pc_ + (wide ? 2 : 1)); break;
        case 1: ea = fetch(); break;
        case 2: ea = uint16_t(x_ + fetch()); break;
        default: ea = fetch16(); break;
        }
        // L’échantillon de lecture est pris au front E de l’accès haut.
        const bool storing = lo == 7 || lo == 0xF || lo == 0xD;
        if (!storing) timeTimerRead(ea, wide ? 2 : 1);
        switch (lo) {
        case 0x0: acc = sub8(acc, read(ea), 0); break;
        case 0x1: sub8(acc, read(ea), 0); break;
        case 0x2: acc = sub8(acc, read(ea), cc_ & C); break;
        case 0x3: {
            const uint16_t m = read16(ea), v = d();
            const int r = (op & 0x40) ? v + m : v - m;
            flag(V, (((op & 0x40) ? ~(v ^ m) : (v ^ m)) & (v ^ r) & 0x8000) != 0);
            flag(C, r < 0 || r > 0xFFFF); nz16(uint16_t(r)); setD(uint16_t(r));
            break;
        }
        case 0x4: acc &= read(ea); nz8(acc); flag(V, false); break;
        case 0x5: nz8(acc & read(ea)); flag(V, false); break;
        case 0x6: acc = read(ea); nz8(acc); flag(V, false); break;
        case 0x7: storeTimer(ea, acc, false); nz8(acc); flag(V, false); break;
        case 0x8: acc ^= read(ea); nz8(acc); flag(V, false); break;
        case 0x9: acc = add8(acc, read(ea), cc_ & C); break;
        case 0xA: acc |= read(ea); nz8(acc); flag(V, false); break;
        case 0xB: acc = add8(acc, read(ea), 0); break;
        case 0xC:
            if (op & 0x40) { const uint16_t m = read16(ea); setD(m); nz16(m); flag(V, false); }
            else {
                const uint16_t m = read16(ea); const int r = x_ - m;
                flag(V, ((x_ ^ m) & (x_ ^ r) & 0x8000) != 0); flag(C, r < 0); nz16(uint16_t(r));
            }
            break;
        case 0xD:
            if (op & 0x40) { storeTimer(ea, d(), true); nz16(d()); flag(V, false); }
            else { push16(pc_); pc_ = ea; }
            break;
        case 0xE: {
            uint16_t& r = (op & 0x40) ? x_ : sp_;
            r = read16(ea); nz16(r); flag(V, false);
            break;
        }
        default: {
            const uint16_t r = (op & 0x40) ? x_ : sp_;
            storeTimer(ea, r, true); nz16(r); flag(V, false);
            break;
        }
        }
        return cycles;
    }
    if (op >= 0x60) {
        const int lo = op & 0x0F;
        const bool direct = op >= 0x70;
        if (lo == 0x1 || lo == 0x2 || lo == 0x5 || lo == 0xB) {        // AIM, OIM, EIM, TIM
            const uint8_t imm = fetch();
            const uint16_t ea = direct ? uint16_t(fetch()) : uint16_t(x_ + fetch());
            timeTimerRead(ea, lo == 0xB ? 1 : 3);  // TIM ne réécrit pas
            const uint8_t m = read(ea);
            const uint8_t r = lo == 0x2 ? uint8_t(m | imm) : lo == 0x5 ? uint8_t(m ^ imm) : uint8_t(m & imm);
            if (lo != 0xB) storeTimer(ea, r, false);
            nz8(r); flag(V, false);
            return cycles;
        }
        const uint16_t ea = direct ? fetch16() : uint16_t(x_ + fetch());
        if (lo == 0xE) { pc_ = ea; return cycles; }
        bool store = true;
        // [B] p. 177-178 : CLR lit également sa destination avant d’écrire zéro.
        timeTimerRead(ea, lo == 0xD ? 1 : lo == 0xF ? 2 : 3);
        const uint8_t r = unary(lo, read(ea), store);
        if (store) storeTimer(ea, r, false);
        return cycles;
    }
    if (op >= 0x40) {
        bool store = true;
        uint8_t& acc = op >= 0x50 ? b_ : a_;
        const uint8_t r = unary(op & 0x0F, acc, store);
        if (store) acc = r;
        return cycles;
    }
    if (op >= 0x20 && op < 0x30) {
        const int8_t r = int8_t(fetch());
        if (condition(op & 0x0F)) pc_ = uint16_t(pc_ + r);
        return cycles;
    }
    switch (op) {
    case 0x01: break;
    case 0x04: { const uint16_t v = d(); setD(uint16_t(v >> 1)); flag(C, v & 1); nz16(d()); flag(V, v & 1); break; }
    case 0x05: { const uint16_t v = d(); setD(uint16_t(v << 1)); flag(C, v & 0x8000); nz16(d());
                 flag(V, ((cc_ & N) != 0) != ((cc_ & C) != 0)); break; }
    case 0x06:                                               // TAP
        if ((cc_ & I) && !(a_ & I)) maskUntil_ = cycle_ + cycles + 2;
        cc_ = uint8_t(a_ | 0xC0);
        break;
    case 0x07: a_ = uint8_t(cc_ | 0xC0); break;
    case 0x08: ++x_; flag(Z, x_ == 0); break;
    case 0x09: --x_; flag(Z, x_ == 0); break;
    case 0x0A: flag(V, false); break;
    case 0x0B: flag(V, true); break;
    case 0x0C: flag(C, false); break;
    case 0x0D: flag(C, true); break;
    case 0x0E:                                               // CLI
        if (cc_ & I) maskUntil_ = cycle_ + cycles + 2;
        flag(I, false);
        break;
    case 0x0F: flag(I, true); break;
    case 0x10: a_ = sub8(a_, b_, 0); break;
    case 0x11: sub8(a_, b_, 0); break;
    case 0x16: b_ = a_; nz8(b_); flag(V, false); break;
    case 0x17: a_ = b_; nz8(a_); flag(V, false); break;
    case 0x18: { const uint16_t v = x_; x_ = d(); setD(v); break; }
    case 0x19: {
        const uint8_t hi = a_ & 0xF0, lo = a_ & 0x0F;
        int fix = 0;
        if (lo > 9 || (cc_ & H)) fix |= 0x06;
        if (hi > 0x90 || (cc_ & C) || (hi > 0x80 && lo > 9)) fix |= 0x60;
        const bool carry = (cc_ & C) || a_ + fix > 0xFF;
        a_ = uint8_t(a_ + fix); nz8(a_); flag(C, carry);
        break;
    }
    case 0x1A: halted_ = true; break;
    case 0x1B: a_ = add8(a_, b_, 0); break;
    case 0x30: x_ = uint16_t(sp_ + 1); break;
    case 0x31: ++sp_; break;
    case 0x32: a_ = pull(); break;
    case 0x33: b_ = pull(); break;
    case 0x34: --sp_; break;
    case 0x35: sp_ = uint16_t(x_ - 1); break;
    case 0x36: push(a_); break;
    case 0x37: push(b_); break;
    case 0x38: x_ = pull16(); break;
    case 0x39: pc_ = pull16(); break;
    case 0x3A: x_ = uint16_t(x_ + b_); break;
    case 0x3B: cc_ = uint8_t(pull() | 0xC0); b_ = pull(); a_ = pull(); x_ = pull16(); pc_ = pull16(); break;
    case 0x3C: push16(x_); break;
    case 0x3D: { const uint16_t v = uint16_t(a_ * b_); setD(v); flag(C, v & 0x80); break; }
    case 0x3E: stackAll(); halted_ = stacked_ = true; break;
    case 0x3F: enter(0xFFFA); break;
    default: break;
    }
    return cycles;
}
