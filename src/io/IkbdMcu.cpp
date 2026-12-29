// =============================================================================
//  Ikbd — vrai processeur du clavier : la ROM du HD6301 (Hd6301) sur la carte du clavier de l'Atari ST.
//
//  Avec une image de ROM (Ikbd::setMcuRom), elle remplace tout le modèle de commandes d'Ikbd.cpp : la machine
//  n'échange plus que des octets série avec l'ACIA, et les programmes 6301 envoyés par les jeux s'exécutent. La
//  ROM appartient à Atari et reste locale ; sans elle, le modèle d'Ikbd.cpp sert seul.
//
//  Câblage : [B] clavier Mega ST C100264 rév. 2 (Atari_Mega_ST_Schematic.pdf, PDF p. 2, sha256 40e9e827), lu sur
//  image ; ikbd.sv (MiSTery @ a00deb5) et la ROM ([C], adresses citées) concordent :
//    - colonnes 1 à 15 sur P31-P37 et P40-P47, actives à 0 ; rangées sur P10-P17 ($F08C-$F09F) ;
//    - P20 à 1 coupe le 74LS244 qui pose les directions sur P40-P47 ($F1B7) : port 0 (souris) en bits bas, port 1
//      en bits hauts ; P21 et P22 : feu du port 0 ou bouton gauche, feu du port 1 ou bouton droit ($F186) ;
//    - SCI à E/128, 7812,5 bauds avec le quartz Y1 de 4 MHz ($F026).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST. GPL v3.
// =============================================================================
#include "io/Ikbd.hpp"
#include "util/Utf8Io.hpp"
#include "io/Hd6301.hpp"
#include "io/Mfp.hpp"
#include <algorithm>
#include <fstream>
#include <iterator>
#include <vector>

// Tranche d'exécution : bien moins qu'un octet série (10267 cycles), dont la fin se date donc toujours à l'avance.
static constexpr int64_t kMcuSliceCycles = 4096;
static constexpr int64_t kMcuHz = 1000000;                  // E = 4 MHz / 4
static constexpr int32_t kMaxSteps = 400;                   // pas de souris en attente : quelques trames au plus
static constexpr int32_t kMouseFrame = 19000;               // durée sur laquelle s'étale un déplacement, un peu sous 20 ms

struct Ikbd::Mcu final : Hd6301::Board {
    explicit Mcu(Ikbd& o) : owner(o), cpu(*this) {}

    Ikbd&    owner;
    Hd6301   cpu;
    uint8_t  matrix[16][8] = {};          // scancode de chaque croisement, relevé dans la ROM
    struct Sent { uint8_t value; int64_t due; };
    std::array<Sent, 4> sent{};           // octets partis, pas encore arrivés à l'ACIA
    uint32_t sentCount = 0;
    // Souris : deux signaux en quadrature par axe. L'hôte donne un déplacement par trame ; une main l'étale sur toute
    // la trame, et des programmes en dépendent : celui de Froggies efface ses deux compteurs à chaque demande.
    struct Axis { int32_t left = 0; uint8_t phase = 0; int64_t due = 0; int32_t period = 0; };
    Axis     axis[2];                     // X puis Y ; échéance et période en cycles E
    int64_t  lastStep = 0;
    bool     clockPending = true;         // heure réglée (setClock) à poser dès que la ROM a fini son initialisation

    static int64_t toMcu(int64_t bus) {
        const int64_t hz = neost::pacing::busHzExact();
        return bus / hz * kMcuHz + bus % hz * kMcuHz / hz;
    }
    static int64_t toBus(int64_t mcu) {
        const int64_t hz = neost::pacing::busHzExact();
        return mcu / kMcuHz * hz + (mcu % kMcuHz * hz + kMcuHz - 1) / kMcuHz;
    }

    // [C] ROM $F2F7-$F310 : table $F311, conforme aux 95 touches du schéma [B] C100264. Colonnes 5 à 15 :
    // (colonne - 4) * 8 + rangée ; colonnes 2 à 4, rangée 0 : F1
    // à F3 ; colonnes 1 à 4 : Control, Shift gauche, Alternate, Shift droit ($F1FE-$F209, rangées 4 à 7).
    void readMatrix() {
        const uint8_t* rom = cpu.rom();
        for (int c = 1; c <= 4; ++c) {
            matrix[c][0] = rom[0x311 + c];
            matrix[c][3 + c] = rom[0x206 + c - 1];
        }
        for (int c = 5; c <= 15; ++c)
            for (int r = 0; r < 8; ++r) matrix[c][r] = rom[0x311 + (c - 4) * 8 + r];
    }
    uint8_t port1(uint16_t columns) override {
        uint8_t pressed = 0;
        for (int c = 1; c <= 15; ++c) {
            if (!(columns >> c & 1)) continue;
            for (int r = 0; r < 8; ++r)
                if (matrix[c][r] && owner.hostKeys_[matrix[c][r] & 0x7F]) pressed |= uint8_t(1 << r);
        }
        return uint8_t(~pressed);
    }
    void joysticks(uint8_t& j0, uint8_t& j1) const {
        j0 = owner.hostJoy_[0]; j1 = owner.hostJoy_[1];
        if (owner.joyProbe_) owner.joyProbe_(j0, j1);
    }
    uint8_t port2() override {
        uint8_t j0, j1; joysticks(j0, j1);
        const bool fire0 = owner.mouseLeft_ || (j0 & 0x80), fire1 = owner.mouseRight_ || (j1 & 0x80);
        return uint8_t((fire0 ? 0 : 0x02) | (fire1 ? 0 : 0x04));
    }
    uint8_t port4(bool gated) override {
        if (gated) return 0xFF;
        uint8_t j0, j1; joysticks(j0, j1);
        static constexpr uint8_t kGray[4] = {0, 1, 3, 2};
        // Au plus un pas par relevé de la ROM, qui lit deux fois de suite ($F1B0) et compare au relevé précédent : une
        // vraie souris plus rapide que sa boucle perd des pas ; celle de l'hôte n'a pas à en perdre.
        if (const int64_t now = cpu.cycle(); now - lastStep >= 200) {
            for (Axis& a : axis) {
                if (!a.left || now < a.due) continue;
                a.phase = uint8_t((a.phase + (a.left > 0 ? 3 : 1)) & 3);
                a.left += a.left > 0 ? -1 : 1;
                a.due += a.period;
                lastStep = now;
            }
        }
        if (j0 & 0x0F) axis[0].phase = axis[1].phase = 0;    // joystick branché à la place de la souris
        const uint8_t low = (j0 & 0x0F) ? uint8_t(j0 & 0x0F) : uint8_t(kGray[axis[0].phase] | kGray[axis[1].phase] << 2);
        return uint8_t(~(low | (j1 & 0x0F) << 4));
    }
    void txStart(uint8_t v, int64_t /*cycle*/, int64_t end) override {
        if (sentCount == sent.size()) return;                // impossible : une tranche dure moins d'un octet
        sent[sentCount++] = {v, toBus(end)};
        owner.armMcuDelivery();
    }
};

Ikbd::Ikbd(Mfp& mfp) : mfp_(mfp) {}    // ici : Mcu est complet
Ikbd::~Ikbd() = default;

bool Ikbd::setMcuRom(const uint8_t* data, std::size_t size) {
    if (!sched_ || !data || size != Hd6301::kRomSize || !isMcuRom(data, size)) return false;
    mcu_ = std::make_unique<Mcu>(*this);
    mcu_->cpu.setRom(data);
    mcu_->readMatrix();
    resetMcu(/*cold=*/true);
    return true;
}

bool Ikbd::loadMcuRom(const std::string& path) {
    std::ifstream f(neost::u8::path(path), std::ios::binary);
    const std::vector<char> rom((std::istreambuf_iterator<char>(f)), {});
    return setMcuRom(reinterpret_cast<const uint8_t*>(rom.data()), rom.size());
}

void Ikbd::removeMcu() {
    if (!mcu_) return;
    mcuClock(clock_);
    mcu_.reset();
    for (const auto source : {Scheduler::IKBD, Scheduler::IKBD_RX, Scheduler::IKBD_AUTOSEND}) sched_->cancel(source);
    rxPending_ = rxWaitingDelay_ = false;
    responseDelayBits_ = 0;
    bootRom();
}

// CRC-32 (IEEE 802.3) de la seule version connue, HD6301V1 de l'Atari ST.
bool Ikbd::isMcuRom(const uint8_t* data, std::size_t size) {
    if (size != Hd6301::kRomSize) return false;
    uint32_t crc = 0xFFFFFFFFu;
    for (std::size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (int b = 0; b < 8; ++b) crc = (crc >> 1) ^ ((crc & 1) ? 0xEDB88320u : 0u);
    }
    return ~crc == kMcuRomCrc;
}

void Ikbd::resetMcu(bool cold) {
    const int64_t now = sched_->liveNow();
    for (const auto source : {Scheduler::IKBD, Scheduler::IKBD_RX, Scheduler::IKBD_MONITOR}) sched_->cancel(source);
    rxPending_ = rxWaitingDelay_ = false;
    responseDelayBits_ = 0;
    rx_.clear();
    mcu_->sentCount = 0;
    if (cold) {
        mcu_->cpu.powerOn(Mcu::toMcu(now));
        mcu_->clockPending = true;
        mcu_->axis[0] = mcu_->axis[1] = {};
        mcu_->lastStep = mcu_->cpu.cycle();
    } else {
        mcu_->cpu.reset();
    }
    sched_->schedule(Scheduler::IKBD_AUTOSEND, now + kMcuSliceCycles);
}

void Ikbd::runMcu(int64_t busCycle) {
    Mcu& m = *mcu_;
    m.cpu.run(Mcu::toMcu(busCycle));
    // L'horloge du clavier part de zéro sur un vrai ST, comme celle du modèle (Ikbd.hpp, clock_). Une heure
    // réglée par l'hôte (setClock : headless, rejeux) est posée une fois la RAM effacée ; mois 0 = jamais
    // réglée, la RAM effacée par la ROM est gardée telle quelle.
    // [C] ROM : $88 = $AA une fois la RAM effacée ($F0F9) ; année à seconde en $82-$87.
    if (m.clockPending && m.cpu.ram(0x88) == 0xAA) {
        m.clockPending = false;
        if (clock_[1] == 0) return;
        for (int i = 0; i < 6; ++i) m.cpu.setRam(uint8_t(0x82 + i), clock_[i]);
        m.cpu.setRam(0x80, 0x03); m.cpu.setRam(0x81, 0xE8);  // décompte de 1000 ms ($FDBD-$FDC7)
    }
}

void Ikbd::onMcuSlice() {
    const int64_t due = sched_->firingDue();
    const int64_t at = due >= 0 ? due : sched_->liveNow();
    catchUpCpuTx(at);                                        // octets du 68000 arrivés avant cette date
    runMcu(at);
    sched_->schedule(Scheduler::IKBD_AUTOSEND, at + kMcuSliceCycles);
}

void Ikbd::receiveMcu(uint8_t v, bool stopBit) {
    runMcu(firmwareEventTime());
    mcu_->cpu.receive(v, stopBit);
}
void Ikbd::mcuLineLow() {
    runMcu(firmwareEventTime());
    mcu_->cpu.lineLow();
}

void Ikbd::armMcuDelivery() {
    if (rxPending_ || !mcu_->sentCount) return;
    rxPending_ = true;
    rxShiftData_ = mcu_->sent[0].value;
    sched_->schedule(Scheduler::IKBD_RX, mcu_->sent[0].due);
}
void Ikbd::mcuDelivered() {
    Mcu& m = *mcu_;
    if (m.sentCount) {
        for (uint32_t i = 1; i < m.sentCount; ++i) m.sent[i - 1] = m.sent[i];
        --m.sentCount;
    }
    armMcuDelivery();
}

void Ikbd::mcuMouse(int dx, int dy, bool left, bool right) {
    runMcu(sched_->liveNow());
    mouseLeft_ = left; mouseRight_ = right;
    const int moved[2] = {dx, dy};
    for (int i = 0; i < 2; ++i) {
        if (!moved[i]) continue;
        Mcu::Axis& a = mcu_->axis[i];
        a.left   = std::clamp(a.left + moved[i], -kMaxSteps, kMaxSteps);
        a.period = a.left ? kMouseFrame / std::abs(a.left) : 0;
        a.due    = mcu_->cpu.cycle() + a.period / 2;
    }
}

// Le pointeur du bureau se suit par paquets relatifs : il faut les réglages de démarrage et une ligne au repos.
// [C] ROM $F106-$F111 : seuils et échelles $B0-$B3 à 1, mode $C9 = $98.
bool Ikbd::mcuMouseReady() const {
    const Mcu& m = *mcu_;
    if (m.cpu.ram(0x88) != 0xAA || m.cpu.ram(0xC9) != 0x98) return false;
    for (uint8_t a = 0xB0; a <= 0xB3; ++a) if (m.cpu.ram(a) != 1) return false;
    return !m.axis[0].left && !m.axis[1].left && !m.sentCount && !rxPending_ && !rdrf_ && !rxOverrun_ && aciaClockInitialized_
        && m.cpu.cycle() - m.lastStep > 2000;
}
void Ikbd::mcuClock(uint8_t out[6]) const {
    const bool set = !mcu_->clockPending;
    for (int i = 0; i < 6; ++i) out[i] = set ? mcu_->cpu.ram(uint8_t(0x82 + i)) : clock_[i];
}

void Ikbd::serializeMcu(StateArchive& ar, bool stored, bool withMaskDelay, bool withTimerRam) {
    bool present = stored && mcu_ != nullptr;               // avant la v96 : toujours le modèle de commandes
    if (stored) ar(present);
    ar.check(present == (mcu_ != nullptr), "keyboard processor: same ROM setting required");
    if (!present || !mcu_ || !ar.ok()) return;
    Mcu& m = *mcu_;
    m.cpu.serialize(ar, withMaskDelay, withTimerRam);
    ar(m.sentCount);
    ar.check(m.sentCount <= m.sent.size(), "Ikbd::Mcu::sentCount");
    for (Mcu::Sent& s : m.sent) { ar(s.value); ar(s.due); }
    for (Mcu::Axis& a : m.axis) {
        ar(a.left); ar(a.phase); ar(a.due); ar(a.period);
        ar.check(a.phase < 4 && a.left >= -kMaxSteps && a.left <= kMaxSteps && a.period >= 0 && a.period <= kMouseFrame,
                 "Ikbd::Mcu mouse");
    }
    ar(m.lastStep); ar(m.clockPending);
}

void Ikbd::rearmMcuClock() { mcu_->clockPending = true; }
