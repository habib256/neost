// =============================================================================
//  Scc.hpp — Contrôleur série SCC Z85C30 du Mega STE (port de Hatari scc.c).
//
//  Références citées ici et dans Scc.cpp (grades : CLAUDE.md, « Les grades de preuve ») :
//   UM0109 = Zilog, SCC/ESCC User Manual, édition UM010902-0609 ; pages IMPRIMÉES
//            (page du PDF = imprimée + 7). extern/datasheets/Zilog_SCC_ESCC_UM.pdf,
//            sha256 2a13683ee0e423ee3cdf2781a4ce6b4df65c1e069a269e4234fa6964b4a3bea0.
//   PS0117 = Zilog, Z80C30/Z85C30 CMOS SCC Product Specification, PS011708-0115.
//            extern/datasheets/Zilog_PS0117.pdf,
//            sha256 feb4b46341bf20cab3ce5e555b02b7c13e1c2422cb12a9ba2dbfa121d0a34faa.
//   Hatari = src/scc.c (sauf mention) @ f0736b24 ; lignes vérifiées à cette révision.
//   MAME   = src/devices/machine/z80scc.cpp @ ce391499d37d (extern/mame, épinglé par
//            tools/setup_silicon_refs.sh) ; lignes vérifiées à cette révision.
//
//   SCH MS = Atari, schéma Mega STE rév. 2 (11 feuilles, avril 1990), lu sur image,
//            sha256 db281030….
//
//  [B] SCH MS f. 10, UA04 : le Mega STE porte ce Z85C30 à deux canaux. Canal A = port LAN JA01
//      ou connecteur série interne JA02 (« Serial 2 »), selon XLAN ; canal B = DB9 JA03 (« Modem 2 »).
//  [B] SCH MS f. 10 : A/B = A2 inversée, D/C = A1, données sur DATA0-7, donc octets impairs :
//      $..81 = ctrl A, $..83 = data A, $..85 = ctrl B, $..87 = data B.
//  [D] Hatari ioMem.c:225 @ f0736b24 — plage $FF8C80-$FF8C87 (décodée par le PAL UA02,
//      équations absentes du schéma).
//  [B] SCH MS f. 10 et 8 : /INT = XSCCIRQ, entrée SIR5 du SCU, rebouclée sur XIRQ5 ; /INTACK =
//      XIACK5. IRQ de niveau 5, vectorisée, gatée par VmeIntMask (cf. Scu.hpp).
//  [B] Sur TT : Atari TT030 Hardware Reference Manual, juin 1990, § V, p. 22 du PDF
//      (« 8C80-8C87 OB SCC ») et p. 29 (niveau 5 : « SCC & IRQ5 ») ; § III.3, p. 13 : canal
//      A = LAN ou RS-232 selon PA7 du PSG, canal B = port RS-232 « Modem 2 ».
//
//  Modèle fonctionnel (périmètre, pas preuve de fidélité) : jeu complet WR0-15 / RR0-15 par canal (pointeur de
//  registre via WR0), commandes WR0/WR9, reset matériel/canal, RR0 (statut TX/RX +
//  lignes), RR2 (vecteur + statut), RR3 (IP), sources d'interruption, IRQ niv5 +
//  IACK vectorisé. TX cadencé (puits série, ou bouclage local interne si WR14 bit4=1,
//  cf. note dans serialWriteByte) ; RX par injection externe mise en file et cadencée.
//  BRG cadencé et interruption Zero Count portés de Hatari. FIFO RX matérielle
//  de trois octets distincte de la file hôte ([B] UM0109 p.97 : trois octets sur
//  NMOS/CMOS). Restent : série hôte réelle, asservissement de la DPLL, émetteur aligné sur le récepteur (WR10 D1 et D4),
//  détection de framing au récepteur.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>
#include <functional>
#include <vector>

#include "core/StateArchive.hpp"
#include "core/Scheduler.hpp"
#include "core/Pacing.hpp"

class Scc {
public:
    Scc() { reset(); }

    // Reset matériel complet (SCC_Reset). Appelé au reset machine.
    // [B] UM0109 p.34 : le reset matériel de la puce est /WR et /RD bas ensemble.
    // [B] Mega STE : /RD et /WR sortent du PAL UA03 (schéma rév. 2, f. 10), dont les équations portent
    //     toutes deux le terme « + /XRESET » (Atari, SCCCTL C301899, somme $5613) : XRESET bas les met
    //     bas ensemble. Le reset machine est donc le reset matériel ; colonne « Hardware RESET », p. 35.
    //     [D] Hatari scc.c:638-639 @ f0736b24 le dit non câblé : écart voulu.
    // [F] TT : ils sortent du DMAC U900 (schéma f. 9), qui reçoit XRESET mais dont les équations
    //     manquent ; même effet supposé, comme sur Falcon. Tranché par : lecture des registres sur un TT
    //     après RESET, avant que le TOS force WR9=$C0.
    void reset();

    // Horloge bus du Mega STE : callbacks SCC_BRG_A/B branchés par Machine.
    void setTtClock(std::function<int()> timerCOutputDivider) { ttClock_ = std::move(timerCOutputDivider); }
    // Le Timer C du MFP-TT a changé : TCCLK (/RTxCB) cadence le BRG et l'horloge directe.
    void updateTtClock() { if (ttClock_) { updateBrg(1); updateSerial(1); } }
    // PCLK en Hz ; 0 = l'horloge du bus (CLK8 du Mega STE et du TT, cf. updateBrg). Propriété
    // du modèle, hors snapshot. Falcon030 : 8 000 000 Hz.
    // [B] Atari Falcon030 Service Guide C303062-001 (1ᵉʳ oct. 1992), SHA-256 05c2d222…,
    //     schéma C303007-001 rév. L du 8/06/93 — f. 10 (p. PDF 164) : PCLK (br. 23) du 85C30
    //     U13 = CLK8 ; f. 7 (p. 161) : CLK8 = br. 106 du SDMA U36, dont CLK32I (br. 104) =
    //     DSP_32M ; f. 14 (p. 168) : DSP_32M = oscillateur U37 « 32MHZ ». § 2.1.6, tableau du
    //     SDMA (p. 24 imprimée, p. PDF 30) : « 106 CLK8 Output Free running 32 Mhz clock
    //     divided by four ». Déduction : 8,000 MHz, indépendant du quartz vidéo du bus.
    void setPclkHz(int64_t hz) { pclkHz_ = hz; }
    int64_t pclkHz() const { return pclkHz_ ? pclkHz_ : neost::pacing::cpuHzInt(); }
    void setDmaRequestSink(std::function<void()> sink) { dmaRequestSink_ = std::move(sink); }
    bool dmaRequestA(bool transmit) const;
    void setScheduler(Scheduler* scheduler) { sched_ = scheduler; }
    void onBrgEvent(int channel);
    void onSerialEvent(int channel, bool tx);

    // Accès MMIO $FF8C80-$FF8C87 (le 68000 y fait des mots ; seuls les octets
    // IMPAIRS portent un registre, les pairs lisent $FF / ignorent l'écriture).
    // [D] Hatari scc.c:2465-2468,2479-2480 @ f0736b24 — idem. Tranché par : lecture
    //     d'un octet pair sur un Mega STE ; le manuel Zilog ignore ce câblage de bus.
    uint8_t read8(uint32_t addr);
    void    write8(uint32_t addr, uint8_t v);

    // IRQ niveau 5 : actif quand la ligne /INT est tirée bas (IRQ_Line == 0).
    // [B] UM0109 p.40 : le SCC demande en tirant /INT bas depuis son état drain ouvert.
    // Consulté par Cpu68k::neostUpdateIpl (via le SCU) sur Mega STE.
    bool irqActive() const { return irqLine_ == 0; }
    // Cycle IACK niveau 5 : pose l'IUS, renvoie le vecteur (ou -1 si NV/No Vector).
    // [B] UM0109 p.44 (IUS, puis vecteur) ; WR9 D1 p.161 (NV : bus en haute impédance).
    int  processIack();

    // Puits série en sortie (TX) — optionnel ; ch = 0 (A) / 1 (B). Comme le MFP.
    // `channels` : voies où un appareil est branché (bit 0 = A, bit 1 = B). Un appareil branché
    // tient CTS assertée, comme un modem prêt ; sans lui, la ligne est ouverte (cf. getCTS).
    void setSerialSink(std::function<void(int ch, uint8_t b)> fn, unsigned channels = 3);
    // Falcon : l'entrée DCD de la voie B n'a pas de rappel au +12 V (cf. getDCD). Propriété du
    // modèle, hors snapshot.
    void setDcdBPullUp(bool on) { dcdPullUp_[1] = on; }
    // Injection RX. En asynchrone, l'hôte présente un caractère sans bit de parité physique.
    // En synchrone à caractères, il fournit huit bits du flux, parité comprise, poids faible en premier.
    void receiveByte(int ch, uint8_t b);
    // Canal A du TT : trames SDLC sur le fil logique, bits 0/1 après décodage
    // de ligne. Le vecteur contient drapeaux, bourrage et FCS.
    void setSdlcSink(std::function<void(const std::vector<uint8_t>&)> sink);
    bool receiveSdlcFrame(const std::vector<uint8_t>& bits);
    // [B] Atari Falcon030 Production Diagnostic 1.21, SCC.S (dcb6f01f…), lignes 96-120,
    // 139-175 et 274-412 : TxD→RxD et DTR→DCD sur A et B. Sur B, le diagnostic exige
    // aussi BREAK en retour, RTS→CTS et DTR→DSR (/SYNC). Voir docs/SILICIUM_MESURES.md.
    // [F] Retours supplémentaires sur A et extension au TT et au Mega STE : à vérifier
    // sur les prises Field Service. Le diagnostic Mega STE « I SCC » passe avec ce montage.
    // Débranché par défaut, comme le MFP (--loopback en headless).
    // Propriété de banc (pas de l'état machine) : non sérialisée, comme Mfp::loopback_.
    void setLoopback(bool plugged);
    // Appareil branché sur le connecteur du canal (modem Hayes sur Modem 2) : entrée /DCD
    // pilotée de l'extérieur, sortie DTR (WR5 D7) relevée, débit asynchrone estimé.
    // Propriété du câble, comme extLoopback_ : non sérialisée ; l'appareil la repose à chaque
    // trame. Sans appareil, DCD prend le repos de la carte (cf. getDCD).
    void setDcdInput(int chn, bool asserted);
    // Entrée /SYNC, vrai = basse. [B] C'est la ligne DSR du connecteur : schémas Mega STE rév. 2 f. 10 (DSRA*, DSRB*),
    // TT C301762-001 f. 9 (idem) et Falcon rév. L f. 10 (DSRB* ; voie A : seul rappel R42 au +5 V), derrière un 1489
    // inverseur, dont l'entrée ouverte sort haut. Propriété du câble, comme DCD.
    void setSyncInput(int chn, bool low);
    // [B] UM0109 WR5 D7 p.152 : bit à 1 → /DTR bas (assertée) ; ignoré quand WR14 D2 fait de
    // la broche une /REQ de DMA. [F] Le niveau de /REQ vu par un modem n'est pas modélisé :
    // la ligne compte alors pour retombée.
    bool dtrAsserted(int chn) const {
        return chn >= 0 && chn < 2 && (chn_[chn].WR[5] & 0x80) && !(chn_[chn].WR[14] & 0x04);
    }
    // Bauds du récepteur asynchrone (BRG ou /RTxC) ; 0 = horloge non choisie ou synchrone.
    int  asyncBaud(int chn) const;
    // Place libre dans la file d'octets hôtes du canal (256 octets).
    int  hostRxRoom(int chn) const { return chn >= 0 && chn < 2 ? 256 - chn_[chn].rxCount : 0; }
    // Débogueur : registres d'écriture WR0-15 tels que posés, registres de lecture RR0-15
    // tels que tenus par le modèle (sans l'effet de bord d'une lecture du 68000).
    uint8_t debugWr(int chn, int r) const { return chn_[chn & 1].WR[r & 15]; }
    uint8_t debugRr(int chn, int r) const { return chn_[chn & 1].RR[r & 15]; }
    int     debugRxQueued(int chn) const { return chn_[chn & 1].rxCount; }

    // États d'avant la version 101 : RR0 y portait CTS assertée sans appareil. L'aligner sur le
    // câblage, en silence.
    void alignModemInputs();
    // Sérialisation save-state (SYMÉTRIQUE). `Chn` est POD (trivially-copyable) →
    // copie brute. On saute `sink_` (callback re-lié à la construction) et `trace_`
    // (drapeau de débogage, pas de l'état machine).
    void serialize(StateArchive& ar, bool withSync = true) {
        ar(chn_[0]); ar(chn_[1]);
        // `Chn` est copié EN BLOC : ses booléens échappent à la normalisation de
        // `operator()`, qui ne voit que le type de la struct. Relus dans les DEUX
        // polarités (`if (!ch.rr0Latched)`, `if (!ch.tsrFull)` puis `if (ch.tsrFull)`),
        // un octet valant 63 ferait prendre les deux branches — l'UB même que la
        // normalisation existe pour fermer.
        for (auto& ch : chn_) {
            ar.fixBools(ch.rr0Latched, ch.breakRaw, ch.txIpLatched, ch.tsrFull, ch.txActive, ch.txInterrupted, ch.rtsAsserted, ch.rxFirstArmed, ch.rxFirstPending, ch.rxLocked, ch.rxEchoStarted, ch.rxEchoEligible, ch.rxReceiveEligible);
            // Sur le TT, /RTxCB = TCCLK peut être très lent : un caractère y dure jusqu'à
            // 2^46 cycles (borne de Scc::serialPeriod). Ailleurs, 64 secondes.
            ar.check(ch.txRemaining >= 0
                         && ch.txRemaining <= (ttClock_ ? (int64_t(1) << 46) : 64 * neost::pacing::cpuHzInt()),
                     "Scc::BREAK TX remainder out of range");
            ar.check(!ch.txInterrupted || ch.txActive, "Scc::interrupted TX without active frame");
            ar.check(!ch.txRemaining || (ch.txInterrupted && ch.txActive), "Scc::BREAK remainder without active frame");
            ar.check(ch.breakPending <= 3, "Scc::invalid BREAK edge mask");
            ar.check(!ch.txActive || ch.tsrFull, "Scc::active TX without TSR");
            // /RTxC B du TT = TCCLK : base BCLK de 2,4576 MHz divisée par la période de sortie du
            // Timer C du MFP-TT (2 × prédiviseur × donnée, au plus 2 × 200 × 256) ; ailleurs 1.
            ar.check(ch.brgSource == 0 || ch.brgSource == 3672000 || (ttClock_ && ch.brgSource == 2457600)
                     || ch.brgSource == pclkHz(),
                     "Scc::invalid BRG source");
            ar.check(ch.brgSource ? (ch.brgSourceDiv == 1
                                     || (ttClock_ && ch.brgSource == 2457600
                                         && ch.brgSourceDiv >= 2 && ch.brgSourceDiv <= 2 * 200 * 256))
                                  : ch.brgSourceDiv == 0,
                     "Scc::invalid BRG source divider");
            ar.check(ch.brgSource ? ch.brgFraction < ch.brgSource : ch.brgFraction == 0,
                     "Scc::invalid BRG fraction");
            // Une période de la source, arrondie au-dessus (cf. onBrgEvent) : 1 cycle CPU sur PCLK,
            // 3 sur les 3,672 MHz, ceil(cpuHz × diviseur / 2 457 600) sur TCCLK (/RTxC B du TT).
            const int64_t pulseMax = ch.brgSource
                ? (neost::pacing::cpuHzInt() * int64_t(ch.brgSourceDiv) + ch.brgSource - 1) / ch.brgSource : 0;
            ar.check((ch.brgPulseStart == -1 && ch.brgPulseEnd == -1)
                     || (ch.brgPulseStart >= 0 && ch.brgPulseEnd > ch.brgPulseStart
                         && ch.brgPulseEnd - ch.brgPulseStart <= pulseMax), "Scc::invalid BRG pulse");
            for (int i = 0; i < 2; ++i) {
                ar.check(ch.serialDivisor[i] == 0 || ch.serialDivisor[i] == 2*3672000
                         || ch.serialDivisor[i] == 2*2457600
                         || ch.serialDivisor[i] == 2*pclkHz(), "Scc::invalid serial clock divisor");
                ar.check(ch.serialDivisor[i] ? ch.serialFraction[i] < ch.serialDivisor[i]
                         : ch.serialFraction[i] == 0, "Scc::invalid serial clock fraction");
            }
            ar.check(!ch.rxEchoEligible || ch.rxEchoStarted, "Scc::echo eligible without RX frame");
            ar.check(ch.rxFifoHead < 3 && ch.rxFifoCount <= 3);
            ar.check(ch.rxHead < 256 && ch.rxCount <= 256);
            ar.check(ch.txBits >= 5 && ch.txBits <= 8 && ch.rxBits >= 5 && ch.rxBits <= 8
                     && ch.tsrParity <= 2 && ch.tsrBits >= 1 && ch.tsrBits <= 8 && ch.parityBits <= 1, "Scc::invalid character format");
        }
        ar(irqLine_); ar(ius_); ar(activeReg_);
        for (int64_t& period : brgPeriod_) {
            ar(period);
            // [B] UM0109 p.72-73 : un chargement de plus, d'où l'intervalle ZC de TC+2.
            // La borne « au moins deux cycles, au plus une seconde » est une garde de NeoST.
            // Sur le TT elle refusait un état légitime : TCCLK (Timer C du MFP-TT en /200,
            // donnée 0) porte la période du BRG à 2 × 65 537 × 102 400 / 2 457 600 s, environ
            // 5 462 s, et toute sauvegarde échouait. Borne du TT : 8 192 s.
            ar.check((period == 0 || period >= 2)
                         && period <= (ttClock_ ? 8192 : 1) * neost::pacing::cpuHzInt(),
                     "Scc::BRG period out of range");
        }
        // writeControl fait « ch.WR[activeReg_] = value » : un état forgé passant le CRC
        // écrirait hors du tableau WR[16] (même convention de garde qu'Acsi::serialize).
        ar.check(activeReg_ >= 0 && activeReg_ <= 15);
        if (ttClock_) serializeSdlc(ar);
        if (withSync || ar.loading()) serializeSync(ar, withSync);
    }

private:
    struct Chn {
        uint8_t  WR[16] = {0};
        uint8_t  WR7p   = 0;
        uint8_t  RR[16] = {0};
        bool     rr0Latched = false;
        bool     breakRaw = false;
        uint8_t  breakPending = 0; // D0=front montant, D1=descendant ; répétitions coalescées.
        uint8_t  rr0NoLatch = 0;
        bool     txIpLatched = false; // [B] UM0109 p.49-50 : le tampon s'est vidé sous TxIE, ni donnée écrite ni Reset Tx Int depuis.
        uint8_t  tsr        = 0;
        uint8_t  tsrParity  = 2; // 0/1 = bit émis connu ; 2 = parité absente.
        uint8_t  tsrBits    = 8; // Format du caractère chargé, distinct du WR5 courant.
        bool     tsrFull    = false;
        bool     txActive   = false; // [B] UM0109 WR5 D3 p.153 : trame partie, à terminer même si TX Enable tombe.
        bool     txInterrupted = false; // Un BREAK a coupé ce caractère : aucun octet intact à livrer.
        int64_t  txRemaining = 0; // Cycles TSR suspendus par BREAK (approximation au caractère).
        bool     rtsAsserted = false; // [B] UM0109 WR5 D1 p.154 : état réel /RTS, distinct du bit WR5.
        uint32_t intSources = 0;
        uint32_t brgFraction = 0, brgSource = 0;
        uint32_t brgSourceDiv = 0;  // horloge du BRG = brgSource / brgSourceDiv (0 = BRG arrêté)
        int64_t brgPulseStart = -1, brgPulseEnd = -1;
        uint32_t serialFraction[2] = {}; // Restes RX/TX des horloges directes.
        uint32_t serialDivisor[2] = {}; // Dénominateurs associés, zéro = nouveau flux.
        uint8_t  txBits = 8, rxBits = 8, parityBits = 0;
        uint8_t rxFifo[3] = {}, rxErrors[3] = {};
        uint8_t rxFifoHead = 0, rxFifoCount = 0;
        bool rxEchoStarted = false, rxEchoEligible = false, rxReceiveEligible = false;
        bool rxFirstArmed = true, rxFirstPending = false, rxLocked = false;
        uint8_t rxQueue[256] = {};
        uint16_t rxHead = 0, rxCount = 0;
    };
    Chn     chn_[2];
    uint8_t irqLine_  = 1;     // 1 = OFF (haut), 0 = ON (bas)
    uint8_t ius_      = 0;     // [B] UM0109 p.40 : IUS invisibles du CPU. Ici, mêmes bits que RR3 0-5.
    int     activeReg_ = 0;
    int64_t brgPeriod_[2] = {0, 0};
    Scheduler* sched_ = nullptr;  // câblage hôte, non sérialisé
    std::function<void(int, uint8_t)> sink_;
    bool    trace_ = false;
    bool    extLoopback_ = false;   // prises de bouclage Field Service branchées (cf. setLoopback)
    bool    dcdIn_[2] = {true, true};   // /DCD du connecteur (cf. setDcdInput), câblage hôte
    bool    syncIn_[2] = {false, false};    // /SYNC basse (cf. setSyncInput), câblage hôte
    bool    hunt_[2] = {true, true};        // le récepteur chasse (modes à caractères, et SDLC par /SYNC)
    // Modes synchrones à caractères : récepteur bit à bit, CRC, remplissage (cf. receiveSyncBits, loadSyncFill).
    enum : uint8_t { TX_IDLE, TX_DATA, TX_CRC_LOW, TX_CRC_HIGH, TX_SYNC_LOW, TX_SYNC_HIGH };
    struct SyncChn {
        uint16_t shift = 0;             // registre de réception, bit le plus récent en D15
        uint8_t  bits = 0;              // bits reçus depuis le début du caractère, ou de la chasse
        uint8_t  pinBits = 0xff;        // bits déjà échantillonnés au front de /SYNC ; $FF = aucun front en attente
        uint16_t rxCrc = 0, txCrc = 0;
        uint8_t  crcChar[2] = {};       // les deux derniers caractères, le plus ancien en tête
        uint8_t  crcChars = 0;
        bool     crcOn = false;         // WR3 D3 au dernier chargement de la FIFO
        uint8_t  tx = TX_IDLE;          // contenu du TSR
        uint8_t  fills = 0;             // synchronisations émises de suite
    } sync_[2];
    // Avant la version 104, les modes à caractères recevaient tout. Une ancienne sauvegarde
    // avec récepteur en marche est donc tenue pour synchronisée.
    void serializeSync(StateArchive& ar, bool present);
    bool charSync(int channel) const {
        return !(chn_[channel].WR[4] & 0x0c) && (chn_[channel].WR[4] & 0x30) != 0x20 && !sdlcMode(channel);
    }
    bool bisync(int channel) const { return (chn_[channel].WR[4] & 0x3c) == 0x10; }
    // [B] UM0109 RR0 D2 p.177 : tampon dit plein tant que le CRC part.
    bool sendingCrc(int channel) const {
        return charSync(channel) && (sync_[channel].tx == TX_CRC_LOW || sync_[channel].tx == TX_CRC_HIGH);
    }
    // [B] UM0109 p.59 et RR0 D4 p.176 : en asynchrone et en synchro externe, D4 suit la broche /SYNC, 1 = basse. Sinon, il
    // suit la chasse.
    bool syncHuntLevel(int channel) const {
        return (chn_[channel].WR[4] & 0x0c) || externalSync(channel) ? syncPinLow(channel) : hunt_[channel];
    }
    void endSdlcFrameAtPin();
    void enterHunt(int channel);
    void leaveHunt(int channel);
    bool syncMatch(int channel) const;
    bool syncInhibited(int channel, uint8_t byte) const;
    void receiveSyncBits(int channel, unsigned value, int count);
    void receiveLine(int channel, uint8_t byte);
    int  bitsInProgress(int channel);
    void loadSyncFill(int channel);
    bool fillUnfinished(int channel) const {
        return sync_[channel].tx == TX_CRC_LOW || (sync_[channel].tx == TX_SYNC_LOW && bisync(channel));
    }
    uint8_t specialMask(int channel) const;
    bool    dcdPullUp_[2] = {true, true};   // rappel de l'entrée DCD au +12 V (cf. getDCD)
    bool    plugged_[2] = {false, false};   // appareil branché sur la voie (cf. setSerialSink)
    bool    cablePlugged(int c) const { return plugged_[c] || (c == 0 && sdlcSink_); }
    void    refreshModemInputs(int c);

    // --- Cœur (port des SCC_*) -------------------------------------------------
    uint8_t handleRead(uint32_t addr);
    void    handleWrite(uint32_t addr, uint8_t v);
    uint8_t readControl(int chn);
    void    writeControl(int chn, uint8_t v);
    uint8_t readDataReg(int chn);
    void    writeDataReg(int chn, uint8_t v);

    void    resetChannel(int chn, bool hwReset);
    void    resetFull(bool hwReset);

    uint8_t getVectorStatus();
    void    updateRR0(int chn);
    bool    breakStatusAllowed(int chn) const;
    void    updateRR0Clear(int chn, int bits) { chn_[chn].rr0NoLatch &= ~bits; }
    void    updateRR0Set(int chn, int bits)   { chn_[chn].rr0NoLatch |= bits; }
    void    updateRR0LatchOff(int chn);
    void    updateRR2();
    void    updateRR3Bit(bool set, uint8_t bit);
    void    updateRR3(int chn);

    void    setLineIRQ(int bit) { irqLine_ = uint8_t(bit); }
    void    updateIRQ();
    void    intSourcesChange(int chn, uint32_t src, bool set);
    void    intSourcesSet(int chn, uint32_t src)   { intSourcesChange(chn, src, true); }
    void    intSourcesClear(int chn, uint32_t src) { intSourcesChange(chn, src, false); }

    int     doIACK(bool soft);

    void    copyTdrTsr(int chn, uint8_t tdr);
    void    processTX(int chn);
    void    updateBrg(int channel);
    int64_t nextBrgPeriod(int channel, int startDelay = 0);
    std::function<int()> ttClock_;
    int64_t pclkHz_ = 0;
    std::function<void()> dmaRequestSink_;
    std::function<void(const std::vector<uint8_t>&)> sdlcSink_;
    struct Sdlc {
        std::vector<uint8_t> txBits;
        std::vector<uint16_t> rxBytes; // données avec RR1, ou transitions du fil SDLC
        uint32_t rxOffset = 0;
        uint16_t txCrc = 0, rxCount = 0;
        uint32_t status[10] = {};     // compteur 14 bits + cinq bits RR1
        uint8_t statusHead = 0, statusCount = 0;
        bool statusRead = false, statusOverrun = false, rxOverrun = false, txOverrun = false;
        bool dpllEnabled = false, dpllBrg = false, dpllFm = false;
    } sdlc_;
    bool sdlcMode(int channel) const;
    // WR4 D5-D2 = 1100 : synchro externe ([B] UM0109 WR4 p.150-152).
    bool externalSync(int channel) const { return (chn_[channel].WR[4] & 0x3c) == 0x30; }
    bool syncPinLow(int channel) const { return extLoopback_ ? (chn_[channel].WR[5] & 0x80) != 0 : syncIn_[channel]; }
    void syncPinFell(int channel);
    bool sdlcRxPending() const { return sdlc_.rxOffset < sdlc_.rxBytes.size(); }
    void sendSdlcByte();
    void finishSdlcFrame(bool explicitAbort);
    bool queueSdlcFrame(const std::vector<uint8_t>& bits, bool local);
    void advanceSdlcRx();
    void finishSdlcRxCount(uint8_t status);
    void sdlcDpllCommand(uint8_t command);
    void serializeSdlc(StateArchive& ar);
    // Horloge d'une broche d'entrée = hz / div ; div = 0 : aucune horloge (Timer C arrêté).
    struct PinClock { uint32_t hz; int div; };
    // /RTxC. Mega STE : [B] SCH MS f. 10 — RTxCA (br. 13) et RTxCB (br. 32) réunies sur PCLK4,
    //     oscillateur UA12 « 3.672MHZ ».
    // Falcon : [B] schéma rév. L f. 10, cf. updateBrg — 3,672 MHz sur les deux voies.
    // TT : [B] Atari, schéma TT030/32 C301762-001 (cartouche REV « 1 », 7 mai 1990),
    //     SHA-256 e9c28f0e…, f. 9 : RTxCA (br. 13) = PCLK4, oscillateur Y900 « 3,672MHZ » ;
    //     **RTxCB (br. 32) = TCCLK** ; f. 6 : TCCLK = TCO (br. 17) du MFP-TT U607, dont XTAL1
    //     est le quartz Y600 de 2,4576 MHz (BCLK). TCO bascule à chaque passage à zéro du
    //     Timer C ([B] MC68901 § 5.1.1) : /RTxCB = 2 457 600 / (2 × prédiviseur × donnée).
    //     [C] Pilote Linux/m68k drivers/char/atari_SCC.c (linux-2.2.26, SHA-256 e2efcbc2…),
    //     l. 114-118 et 183-206 : « 307.2 kHz at RTxC and 2.4576 MHz at TRxC » pour la voie B
    //     du TT, Timer C en /4, donnée 1 (l. 1013-1021) ; 19200 bauds = RTxC ×16 direct. Seul
    //     ce câblage rend ses débits. Le TT030 Hardware Reference Manual (juin 1990) § III.3
    //     dit l'inverse (RTxCB à 2,4576 MHz, TRxCB sur le Timer C) : écarté. Le Field Service
    //     Manual rév. B § 2.4 (RTxCB à 3,672 MHz) aussi. TOS 3.06 ne tranche pas : il n'emploie
    //     que le BRG sur PCLK ([C] ROM 3.06 UK $E02CFE : WR11 = $50, WR14 = $03).
    PinClock rtxcClock(int channel) const {
        if (ttClock_ && channel == 1) return {2457600, ttClock_()};
        return {3672000, 1};
    }
    // /TRxC. /TRxCB = BCLK, /TRxCA = horloge du LAN, sans rien de branché ici → 0, sur les trois
    //     machines. [B] SCH TT f. 9 : TRxCB (br. 30) = BCLK, 2,4576 MHz ; TRxCA (br. 15) = LCLK,
    //     sortie du PAL U702 (f. 7).
    //     [B] Mega STE, SCH MS f. 10 et 3 : TRxCB (br. 30) = BCLK, quartz Y301 de 2,4576 MHz ;
    //     f. 9 et 10 : TRxCA (br. 15) = LCLK, rappel RA04 au +5 V, horloge du LAN ou du PAL U903,
    //     qui ne reçoit pas BCLK. Falcon : cf. serialPeriod.
    //     [D] Hatari scc.c:52-53, 993-1009 @ 36a8acf0 replie TRxCA sur BCLK hors TT : écart voulu.
    PinClock trxcClock(int channel) const { return {2457600, channel == 0 ? 0 : 1}; }
    int64_t serialPeriod(int channel, bool tx, bool advance = false);
    int     lineBits(int channel, bool tx) const;
    void updateSerial(int channel);
    bool receiveAllowed(int channel) const;
    bool localLoopbackOnly(int channel) const;
    bool echoByteAllowed(int channel) const;
    void startRxFrame(int channel);
    bool transmitAllowed(int channel) const;
    void updateRts(int channel);
    void deliverByte(int channel, uint8_t byte, int parity = -1, uint8_t errors = 0);
    void refreshRx(int channel);
    void popRx(int channel);

    uint16_t getCTS(int chn) const;
    uint16_t getDCD(int chn) const;
    void    serialWriteByte(int chn, uint8_t v);
};
