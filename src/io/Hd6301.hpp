#pragma once
// =============================================================================
//  Hd6301 — le microcontrôleur du clavier : cœur, minuterie, liaison série et ports.
//
//  Exécute la ROM de 4 Ko du clavier de l'Atari ST, et les programmes que certains jeux y envoient ($20, $22).
//  Mode 7 (puce seule) : registres $00-$1F, RAM $80-$FF, ROM $F000-$FFFF.
//
//  [B] HD6301/HD6303 Series Handbook (Hitachi, 1989), sha256 dbee534e… : instructions et cycles, tables 3-2-1 à
//      3-2-5 p. 171-175 ; erreurs de code et d'adresse, § 2.13 p. 167 ; SCI, p. 151-155.
//  [D-RTL] HD63701.v (T. Hasegawa, MiSTery @ a00deb5) : bits de la SCI alignés sur un diviseur libre.
//  [B] Durée de l'entrée en interruption : 12 cycles, comptés sur la figure 2-7-1 p. 159 (deux lectures d'opcode, une
//      lecture nulle, sept empilements, deux lectures du vecteur).
//  [B] CLI et TAP n'ouvrent la porte aux interruptions que deux cycles machine plus tard : p. 241, question posée sur
//      le HD6301V1 (« two machine cycles are necessary between CLI and SEI ») ; fig. 3-12 p. 417 pour le HD6301X0 :
//      CLI-NOP-SEI n'en laisse passer aucune, CLI-NOP-NOP-SEI si. Déduit : RTI, qui dépile CC bien avant sa fin,
//      n'a pas ce retard.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST. GPL v3.
// =============================================================================
#include <array>
#include <cstddef>
#include <cstdint>

class Hd6301 {
public:
    // Ce que la carte du clavier présente au 6301.
    struct Board {
        virtual ~Board() = default;
        virtual uint8_t port1(uint16_t columns) = 0;         // colonnes actives (P3 poids faible, P4 poids fort), à 0
        virtual uint8_t port2() = 0;                         // bits 1 et 2 : boutons, actifs à 0
        virtual uint8_t port4(bool gated) = 0;               // directions, actives à 0 ; `gated` : 74LS244 coupé
        virtual void    txStart(uint8_t v, int64_t cycle, int64_t end) = 0; // début et fin en cycles E
    };
    static constexpr std::size_t kRomSize = 4096;
    // [B] Hitachi, tables 2-6-1 et 2-6-2 p. 153-154. CC=00 coupe la SCI.
    // CC=11 attend huit fronts externes par bit, non fournis par la carte émulée.
    int bitCycles() const {
        constexpr int rates[] = {16, 128, 1024, 4096};
        const int cc = (rmcr_ >> 2) & 3;
        return cc == 1 || cc == 2 ? rates[rmcr_ & 3] : 0;
    }

    explicit Hd6301(Board& board) : board_(board) {}
    void setRom(const uint8_t* rom) { for (std::size_t i = 0; i < kRomSize; ++i) rom_[i] = rom[i]; }
    const uint8_t* rom() const { return rom_.data(); }

    void    powerOn(int64_t cycle);                          // RAM effacée, puis reset
    void    reset();                                         // broche RES : la RAM est gardée
    void    run(int64_t until);                              // en cycles E
    int64_t cycle() const { return cycle_; }

    void receive(uint8_t v, bool stopBit);                   // caractère complet sur la ligne
    void lineLow() { lastLow_ = cycle_; }                    // la ligne est à 0 : WU repart pour dix bits
    bool asleepOnLine() const { return trcsr_ & 0x01; }      // WU armé

    uint8_t  ram(uint8_t a) const { return a >= 0x80 ? ram_[a - 0x80] : 0; }
    void     setRam(uint8_t a, uint8_t v) { if (a >= 0x80) ram_[a - 0x80] = v; }
    uint16_t pc() const { return pc_; }
    uint32_t traps() const { return traps_; }

    template <class Archive> void serialize(Archive& ar, bool withMaskDelay = true, bool withTimerRam = true) {
        ar(ram_);
        ar(a_); ar(b_); ar(x_); ar(sp_); ar(pc_); ar(cc_); ar(cycle_); ar(halted_); ar(stacked_);
        ar.arr(ddr_); ar.arr(latch_);
        ar(tcsr_); ar(ocr_); ar(icr_); ar(frcBase_); ar(frcLow_); ar(tcsrRead_);
        ar(rmcr_); ar(trcsr_); ar(rdr_); ar(tdr_); ar(trcsrRead_); ar(txEnd_); ar(lastLow_); ar(traps_);
        ar.check(cycle_ >= 0 && txEnd_ >= 0 && txEnd_ - cycle_ <= 20 * 4096 + 64 &&
                 lastLow_ >= 0 && lastLow_ <= cycle_ && rmcr_ <= 15,
                 "Hd6301: dates");
        if (withMaskDelay) {                                 // v102
            ar(maskUntil_);
            ar.check(maskUntil_ >= 0 && maskUntil_ <= cycle_ + 2, "Hd6301: interrupt mask delay");
        } else maskUntil_ = 0;
        if (withTimerRam) {                                  // v107
            ar(ramControl_); ar(frcHigh_); ar(frcPending_); ar(compareHold_);
            ar.check(!(ramControl_ & 0x3F) && compareHold_ <= 2, "Hd6301: RAM and timer control");
        } else {
            ramControl_ = 0x40; frcHigh_ = compareHold_ = 0; frcPending_ = false;
        }
    }

private:
    enum : uint8_t { C = 1, V = 2, Z = 4, N = 8, I = 16, H = 32 };
    uint8_t  read(uint16_t a);
    void     write(uint16_t a, uint8_t v);
    uint16_t read16(uint16_t a) { const uint8_t h = read(a); return uint16_t(h << 8 | read(uint16_t(a + 1))); }
    void     write16(uint16_t a, uint16_t v) { write(a, uint8_t(v >> 8)); write(uint16_t(a + 1), uint8_t(v)); }
    uint8_t  fetch() { return read(pc_++); }
    uint16_t fetch16() { const uint16_t v = read16(pc_); pc_ = uint16_t(pc_ + 2); return v; }
    void     push(uint8_t v) { write(sp_--, v); }
    uint8_t  pull() { return read(++sp_); }
    void     push16(uint16_t v) { push(uint8_t(v)); push(uint8_t(v >> 8)); }
    uint16_t pull16() { const uint8_t h = pull(); return uint16_t(h << 8 | pull()); }
    void     stackAll();
    void     enter(uint16_t vector);
    int      step();
    int      execute(uint8_t op);
    void     advance(int n);
    bool     serveInterrupt();
    uint16_t frc() const { return uint16_t(cycle_ - frcBase_); }
    void     startTx();
    uint8_t  ioRead(uint8_t a);
    void     ioWrite(uint8_t a, uint8_t v);

    void    flag(uint8_t f, bool on) { cc_ = on ? uint8_t(cc_ | f) : uint8_t(cc_ & ~f); }
    void    nz8(uint8_t v) { flag(N, v & 0x80); flag(Z, v == 0); }
    void    nz16(uint16_t v) { flag(N, v & 0x8000); flag(Z, v == 0); }
    uint8_t add8(uint8_t a, uint8_t m, int c);
    uint8_t sub8(uint8_t a, uint8_t m, int c);
    uint8_t unary(int op, uint8_t v, bool& store);
    bool    condition(int op) const;

    Board& board_;
    std::array<uint8_t, kRomSize> rom_{};
    std::array<uint8_t, 128> ram_{};
    uint8_t  a_ = 0, b_ = 0, cc_ = 0xD0;
    uint16_t x_ = 0, sp_ = 0, pc_ = 0;
    int64_t  cycle_ = 0;
    bool     halted_ = false, stacked_ = false;              // SLP ou WAI ; WAI a déjà empilé les registres
    uint8_t  ddr_[4] = {}, latch_[4] = {};
    uint8_t  tcsr_ = 0;
    uint16_t ocr_ = 0xFFFF, icr_ = 0;
    int64_t  frcBase_ = 0;
    uint8_t  ramControl_ = 0x40;                            // STBY et RAME
    uint8_t  frcHigh_ = 0;                                   // écriture en attente, distincte de la lecture
    bool     frcPending_ = false;
    uint8_t  compareHold_ = 0;
    uint8_t  frcLow_ = 0;
    uint8_t  tcsrRead_ = 0;                                  // drapeaux vus par la dernière lecture de TCSR
    uint8_t  rmcr_ = 0, trcsr_ = 0x20, rdr_ = 0, tdr_ = 0;
    uint8_t  trcsrRead_ = 0;                                 // idem pour TRCSR
    int64_t  txEnd_ = 0;                                     // fin de l'octet en cours d'émission
    int64_t  lastLow_ = 0;
    int64_t  maskUntil_ = 0;                                 // aucune interruption masquable avant ce cycle (CLI, TAP)
    uint32_t traps_ = 0;
};
