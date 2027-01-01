// =============================================================================
//  Crossbar.hpp — Matrice son du Falcon030 : DMA son ($FF8900-$FF8943), Crossbar,
//  codec (DAC/ADC) et liaison SSI avec le DSP56001.
//
//  Objet par instance, sans état global. La classe ne connaît ni le Bus ni la
//  Machine : Machine::wireCrossbar branche l'API ci-dessous (lignes SNDINT/SOUNDINT,
//  source du Scheduler, mémoire, DSP, rendu audio) et le Bus route le MMIO (Bus::rdCrossbar). Entièrement entier côté émulation : le
//  modèle est déterministe.
//
//  Modèle, en bref (le détail et les sources sont dans Crossbar.cpp) :
//   - quatre sources (DMA lecture, émission DSP, entrée externe, ADC) et quatre
//     destinations (DMA enregistrement, réception DSP, sortie externe, DAC) ;
//     chaque destination choisit une source ($FF8932), chaque source une horloge
//     ($FF8930) ;
//   - trois domaines d'horloge (25,175 MHz, 32 MHz, externe). Une trame d'échantillon
//     dure 256·N périodes du maître ; les mots de 16 bits s'y suivent bout à bout,
//     un toutes les 32·N périodes. Chaque fin de mot est un événement daté ;
//   - FIFO de 32 octets par canal DMA ; mémoire par rappels d'octets ;
//   - le DAC reçoit des paires L/R datées, rendues vers l'hôte par `render`, avec le
//     YM2149 entré par l'ADC et l'additionneur ($FF8937-$FF893B).
//
//  Unité de temps : celle du Scheduler NeoST, recalée sur le quartz du bus par la machine
//  (setUnitsPerSecond(busHzExact()) : MCLK / 4, 8,021 MHz en PAL). Hors machine, défaut
//  de 8 000 000 unités par seconde. Les oscillateurs du Crossbar (25,175 et 32 MHz,
//  [B] Service Guide C303062-001, nomenclature) sont convertis dans cette unité.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST. Portions adaptées de Hatari
//  src/falcon/crossbar.c (c) Hatari contributors, GPL v2 ou ultérieure : voir
//  Crossbar.cpp et packaging/licenses/THIRD-PARTY.txt.
// =============================================================================
#pragma once
#include <array>
#include <climits>
#include <cstdint>
#include <functional>
#include <vector>

#include "core/FalconTrace.hpp"
#include "io/Dsp56001.hpp"

class StateArchive;

class Crossbar final : public DspSsiLink {
public:
    // Sources de la matrice (numérotation de devconnect, [B] Toolkit Sound.7).
    enum Source : uint8_t { DmaPlay = 0, DspXmit = 1, ExtIn = 2, Adc = 3 };
    // Destinations (bits de devconnect : DMAREC 1, DSPRECV 2, EXTOUT 4, DAC 8).
    enum Dest : uint8_t { DmaRecord = 0, DspRecv = 1, ExtOut = 2, Dac = 3 };
    // Horloges d'une source (champ de $FF8930, [B] Toolkit Sound.7 : 0 = 25,175 MHz,
    // 1 = externe, 2 = 32 MHz). 3 = « Reserved » ([B] SDMA.TXT l. 588) : aucune horloge.
    enum class Clock : uint8_t { Mhz25 = 0, External = 1, Mhz32 = 2, None = 3 };
    // Sortie analogique rendue vers l'hôte. [B] Service Guide § 2.2.2.2 : les deux voies
    // sont mélangées vers le haut-parleur interne et celui du moniteur ; [B] Toolkit
    // Hardware.13 : la sortie moniteur « cannot be disabled » ; le haut-parleur interne
    // est coupé par le bit 6 du port A du PSG (setSpeakerGate).
    enum class Output : uint8_t { Headphone = 0, Monitor = 1, Speaker = 2 };

    // [B] SG C303062-001 schéma rév. L (8/06/93, SHA-256 05c2d222…) f. 2 (p. PDF 156) : U41 « 25.175MHZ » → 25M ;
    //     f. 7 (p. 161) : SMCLK (br. 58) du SDMA ← 25M (« master timing clock for the sound DMA
    //     channel », § 2.1.6) ; CLK32I (br. 104) ← DSP_32M, oscillateur U37 « 32MHZ » (f. 14).
    static constexpr int64_t kOsc25Hz = 25175000;   // [B] SG, nomenclature « OSC 25.175MHZ »
    static constexpr int64_t kOsc32Hz = 32000000;   // [B] SG, nomenclature « OSC 32MHZ »

    // Octet décodé par le Falcon dans $FF8900-$FF8943 (sinon bus error). [D] Hatari
    // ioMemTabFalcon.c:310-347 @ a03cd7c3.
    static bool decodes(uint32_t addr);

    Crossbar();
    ~Crossbar() = default;
    Crossbar(const Crossbar&) = delete;
    Crossbar& operator=(const Crossbar&) = delete;

    // Reset matériel : arrête les deux canaux, remet les registres à leurs valeurs de
    // départ, lignes SNDINT/SOUNDINT au repos (haut). Ne touche pas aux rappels.
    void reset();

    // ---- Temps ---------------------------------------------------------------
    // Unités du Scheduler par seconde (défaut 8 000 000 = 32 MHz / 4).
    void setUnitsPerSecond(int64_t ups);
    int64_t unitsPerSecond() const { return ups_; }
    // Horloge maître externe du connecteur DSP (EX_CLK), en Hz ; 0 = absente (défaut :
    // rien n'est branché, une source sur l'horloge externe ne transfère rien).
    void setExternalClockHz(int64_t hz);
    // Date courante (liveNow du Scheduler). Sans elle, read8/write8 prennent la date
    // du dernier runTo : l'appelant synchronise lui-même.
    void setClock(std::function<int64_t()> liveNow) { clock_ = std::move(liveNow); }
    // Date du prochain événement interne (fin de mot d'un domaine actif), INT64_MAX si
    // aucun. Le socle y arme une source du Scheduler et appelle runTo à l'échéance.
    int64_t nextEvent() const;
    // Traite, dans l'ordre, tous les événements de date ≤ `date`.
    void runTo(int64_t date);
    // Rappelé quand nextEvent() change (après runTo, une écriture MMIO, un reset…) :
    // le socle y réarme sa source du Scheduler (INT64_MAX = la désarmer).
    std::function<void(int64_t next)> onNextEvent;
    int64_t now() const { return now_; }
    // Vrai si un domaine d'horloge sert des créneaux : runTo rattrape alors now_ créneau par créneau.
    bool clocking() const {
        for (const Domain& d : dom_) if (d.n && d.words) return true;
        return false;
    }

    // ---- Mémoire (DMA, ST-RAM) -------------------------------------------------
    std::function<uint8_t(uint32_t addr)> readByte;
    std::function<void(uint32_t addr, uint8_t v)> writeByte;

    // ---- Lignes vers le MFP ----------------------------------------------------
    // SNDINT → GPIP7, SOUNDINT → TAI ([B] SG § 2.3.3.2). Niveau 1 = repos, 0 = DMA actif.
    // Rappelés à chaque changement, avec la date de l'événement.
    std::function<void(bool level, int64_t date)> onSndint;
    std::function<void(bool level, int64_t date)> onSoundint;
    bool sndint() const { return sndint_; }
    bool soundint() const { return soundint_; }

    // ---- DSP -------------------------------------------------------------------
    // `sync(date)` doit amener le DSP à `date` avant chaque échange SSI (le socle :
    // dsp.runUntil(date × 4)). Le Crossbar s'enregistre comme DspSsiLink du DSP.
    void attachDsp(Dsp56001* dsp, std::function<void(int64_t date)> sync);
    void setTrace(neost::FalconTrace* trace) { trace_ = trace; }
    void dspSsiPlayRequest() override;
    void dspSsiRecordFrame(bool frame) override;

    // ---- Entrées et sorties du codec et du connecteur ----------------------------
    // Entrées analogiques de l'ADC, datées, côté émulation (niveau 1,0 = pleine échelle
    // de l'ADC au gain unité) : la voie du PSG (mono, centrée) et la prise micro. Le
    // Crossbar choisit chaque voie par $FF8938 et applique le gain de $FF8939.
    // Absentes : silence. Le micro est aussi lu au rendu (ADC → additionneur → DAC).
    std::function<float(int64_t date)> psgLevel;
    std::function<void(int64_t date, float& left, float& right)> micLevel;
    // Injection numérique directe (bancs) : si posée, remplace la conversion ci-dessus et
    // rend le mot de l'ADC tel quel.
    std::function<void(int64_t date, int16_t& left, int16_t& right)> adcInput;
    // L'ADC numérise-t-il le PSG en ce moment (une voie sur le PSG et une destination
    // qui consomme l'ADC) ? La machine synchronise alors le Crossbar à chaque écriture
    // d'un registre du PSG.
    bool adcSamplesPsg() const { return (adc38_ & 3) != 0 && sourceNeedsClock(Adc); }
    // Connecteur DSP : entrée série externe (mot du créneau) et sortie externe.
    std::function<uint16_t(int64_t date, unsigned slot)> extInput;
    std::function<void(int64_t date, uint16_t word, bool frame)> extOutput;
    // Port A du PSG, bit 6 (XSPKON) : 1 coupe le haut-parleur interne.
    void setSpeakerGate(bool xspkon) { xspkon_ = xspkon; }

    // ---- MMIO $FF8900-$FF8943 ---------------------------------------------------
    uint8_t read8(uint32_t addr);
    void    write8(uint32_t addr, uint8_t v);
    uint8_t peek8(uint32_t addr) const;          // sans effet de bord ni synchronisation
    // GPIO du connecteur DSP ($FF8941 direction, $FF8943 données) : latches.
    uint8_t gpioDirection() const { return gpio_[1]; }
    uint8_t gpioData() const { return gpio_[3]; }

    // ---- Rendu audio ------------------------------------------------------------
    // Rend `frames` échantillons stéréo entrelacés (2 floats chacun, échelle ±1) couvrant
    // [t0, t1) en unités du Scheduler. `ym` : voie YM2149 mono déjà synthétisée pour le
    // même intervalle (nullptr = silence) ; elle entre par l'ADC si $FF8938 la choisit.
    // Consomme les paires DAC datées < t1. Les registres de l'additionneur, du gain et
    // de l'atténuation sont pris à leur valeur courante pour toute la trame.
    void render(float* st, const float* ym, uint32_t frames, int64_t t0, int64_t t1,
                Output out = Output::Headphone);
    // Étape analogique de la sortie casque d'origine, après le codec.
    void applyHeadphoneResponse(float* st, uint32_t frames, uint32_t sampleRate);
    // Jette les paires DAC datées < upTo sans rendre (audio arrêté).
    void discardAudio(int64_t upTo);

    // ---- Inspection et tests ----------------------------------------------------
    struct RateInfo {
        Clock clock;        // horloge maître effective
        unsigned divisor;   // N : une trame = 256·N périodes du maître (0 = aucune)
        bool steCompat;     // $FF8935 = 0 : diviseurs de compatibilité STE
        double hz;          // cadence d'échantillonnage en Hz (0 si aucune horloge)
    };
    RateInfo rate(Source s) const;
    bool codecMuted() const;
    // Valeur du DAC (dernière paire reçue), avant additionneur et atténuation.
    int16_t dacLeft() const { return dacL_; }
    int16_t dacRight() const { return dacR_; }
    // Paires DAC en attente de rendu (date, gauche, droite), de la plus ancienne.
    struct DacSample { int64_t date; int16_t left, right; };
    std::vector<DacSample> pendingDac() const;
    // Octets que les paires en attente peuvent occuper au plus dans un état (anneau plein).
    static constexpr size_t kDacStateMaxBytes = (size_t(1) << 14) * 12;
    bool playing() const { return play_.running; }
    bool recording() const { return rec_.running; }

    void serialize(StateArchive& ar, bool hasHeadphone);

private:
    // Canal DMA (lecture ou enregistrement). Adresses sur 24 bits.
    struct Channel {
        uint32_t regStart = 0, regEnd = 0;   // registres $8903-07 / $890F-13 (pairs)
        uint32_t frameStart = 0, frameEnd = 0;  // trame en cours (figée au départ)
        uint32_t addr = 0;                   // adresse mémoire courante (fetch ou écriture)
        bool running = false;                // trame active (bit 0 / 4 de $8901)
        bool loop = false;                   // boucle figée au départ
        bool active = false;                 // ligne SNDINT de ce canal : trame en cours
        uint8_t fifo[32] = {};
        uint8_t fifoRd = 0, fifoCount = 0;
    };

    struct Domain {
        uint8_t clock = 0;       // Clock
        uint16_t n = 0;          // diviseur N (0 = arrêté)
        uint8_t words = 0;       // créneaux servis par trame (≤ 8)
        uint8_t slot = 0;        // prochaine frontière de mot (0 = début de trame … words)
        int64_t epoch = 0;       // date du début du repère
        int64_t ticks = 0;       // périodes du maître entre epoch et le début de la trame
        int64_t num = 1, den = 1;   // unités par période du maître = num / den
    };

    // Registres et dérivés.
    bool steCompat() const { return (div35_ & 0x0f) == 0; }
    Clock sourceClock(Source s) const;
    Source destSource(Dest d) const { return Source((dst_ >> (4 * d + 1)) & 3); }
    unsigned playTracks() const { return (trk20_ & 3) + 1; }
    unsigned recTracks() const { return (rec36_ & 3) + 1; }
    unsigned monitorTrack() const { return (trk20_ >> 4) & 3; }
    bool mode16() const { return (mode21_ & 0x40) != 0; }
    bool modeMono() const { return (mode21_ & 0x80) != 0 && !mode16(); }
    bool dspXmitConnected() const { return (src_ & 0x0080) != 0; }
    bool dspRecvConnected() const { return (dst_ & 0x0080) != 0; }
    bool playHandshakeToDsp() const { return ((dst_ >> 4) & 7) == 0; }
    // Liaison DMA lecture → réception DSP en handshake, horloge de la lecture à 32 MHz : le
    // DSP reçoit les mots décalés de deux bits (cf. Crossbar::slotDmaPlay).
    bool hsDspShift() const { return playHandshakeToDsp() && dspRecvConnected() && ((src_ >> 1) & 3) == 2; }
    bool recordHandshakeFromDsp() const { return (dst_ & 0x0f) == 2; }
    unsigned divisorFor(Clock c) const;

    // Domaines et événements.
    void reconfigure();
    bool sourceNeedsClock(Source s) const;
    unsigned sourceWords(Source s) const;
    unsigned dspSlots() const;
    int64_t slotDate(const Domain& d) const;
    void processSlot(unsigned domain, unsigned edge, int64_t date);

    // Sources.
    void slotDmaPlay(unsigned slot, int64_t date);
    void slotDspXmit(unsigned slot, int64_t date);
    void dspRecvStart(Clock c, unsigned slot, int64_t date);
    void dspXmitLoad(unsigned slot, int64_t date);
    void slotExtIn(unsigned slot, int64_t date);
    void slotAdc(unsigned slot, int64_t date);
    void adcConvert(int64_t date, int16_t& l, int16_t& r);
    void deliver(Source s, uint16_t word, unsigned slot, bool frame, int64_t date);

    // Destinations.
    void toDspRecv(uint16_t word, bool frame, int64_t date);
    void toDac(uint16_t word, unsigned slot, Source s, int64_t date);
    void toRecord(uint16_t word, unsigned slot, int64_t date);
    void recordWord(uint16_t word, int64_t date);
    void dacPush(int64_t date, int16_t l, int16_t r);

    // Canaux DMA.
    void startPlay(int64_t date);
    void stopPlay(int64_t date);
    void playRefill(int64_t date, bool force);
    bool playPull(uint8_t& b);
    void startRecord(int64_t date);
    void stopRecord(int64_t date);
    void recordFlush(int64_t date, bool all);
    void endOfFrame(Channel& c, int64_t date);
    void frameLines(int64_t date);
    void codecReset();

    int64_t liveDate() const;
    void notifyNext();
    uint8_t regRead(uint32_t addr) const;

    // ---- État sérialisé ----
    uint8_t irq00_ = 0, ctrl01_ = 0;
    uint8_t trk20_ = 0, mode21_ = 0;
    // $8924 inversé à la première lecture qui suit une écriture de $8922 : mwUntil_ = kMwArmed (une date dans
    // les états d'avant le 2026-12-26, lue comme « pas armé »).
    static constexpr int64_t kMwArmed = INT64_MAX;
    uint16_t mwMask_ = 0; int64_t mwUntil_ = 0;
    bool mwInvert_() const { return mwUntil_ == kMwArmed; }
    uint16_t src_ = 0, dst_ = 0;
    uint8_t div34_ = 0, div35_ = 0, rec36_ = 0, adder37_ = 0, adc38_ = 0, gain39_ = 0;
    uint16_t atten3a_ = 0, status3c_ = 0, reg3e_ = 0;
    std::array<uint8_t, 4> gpio_{};
    Channel play_, rec_;
    std::array<Domain, 3> dom_{};
    int64_t now_ = 0;
    int64_t ups_ = 8000000, extHz_ = 0;
    bool sndint_ = true, soundint_ = true;
    // Handshake (noms Hatari : dmaPlay.handshakeMode_masterClk / _Frame, dmaRecord.…).
    bool playHsMaster_ = false, playHsFrame_ = false, recHsFrame_ = false;
    uint16_t hsShift_ = 0;               // save_special_transfer de Hatari
    bool hsPrimed_ = false;              // premier mot de la liaison reçu (cf. slotDmaPlay)
    uint8_t monoByte_ = 0;               // octet mono servi aux deux créneaux
    uint16_t xmitWord_ = 0;              // mot du DSP chargé au début du créneau en cours
    bool xmitLoaded_ = false;            // … et pas encore livré
    bool playIdle_ = true;               // lecture arrêtée et trame de zéros envoyée
    bool playFrameData_ = false;         // la trame en cours a tiré au moins un octet
    int16_t adcL_ = 0, adcR_ = 0;        // échantillon ADC de la trame en cours
    int16_t dacL_ = 0, dacR_ = 0, dacPendL_ = 0;
    bool xspkon_ = false;
    // Anneau DAC daté (émulation → rendu), indices monotones.
    static constexpr size_t kDacRing = 1u << 14;
    static_assert(kDacStateMaxBytes == kDacRing * 12, "taille d'une paire dans l'état : 8 + 2 + 2");
    std::vector<DacSample> ring_ = std::vector<DacSample>(kDacRing);
    uint64_t ringW_ = 0, ringR_ = 0;
    int16_t outL_ = 0, outR_ = 0;        // valeur DAC tenue côté rendu

    // ---- Non sérialisé ----
    std::array<float, 2> headphoneLow_{};   // mémoire du filtre analogique de rendu
    bool dirty_ = false;                 // domaines à recalculer
    int64_t notified_ = INT64_MIN;       // dernière échéance annoncée par onNextEvent
    // Cache de nextEvent() (hors état) : le minimum des dates des domaines, recalculé
    // seulement après un changement de domaine (reconfigure, créneau servi, chargement).
    // runTo est appelé à chaque rattrapage du DSP, des dizaines de milliers de fois par
    // trame, presque toujours sans créneau échu.
    mutable int64_t nextCache_ = 0;
    mutable bool nextValid_ = false;
    std::function<int64_t()> clock_;
    Dsp56001* dsp_ = nullptr;
    std::function<void(int64_t)> dspSync_;
    neost::FalconTrace* trace_ = nullptr;
};
