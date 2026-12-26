// =============================================================================
//  Dsp56001.hpp — DSP56001 du Falcon030 : cœur, mémoires, port hôte, SSI.
//
//  Objet par instance, sans état global (le selftest crée plusieurs machines dans
//  le même processus). Entièrement entier, donc déterministe. Le câblage au Bus, au
//  Scheduler, au MFP et au Crossbar n'est PAS fait ici (lot B2/B3) : la classe offre
//  l'interface que ces lots utiliseront.
//
//  Horloge : [B] Atari Falcon030 Service Guide C303062-001 (1er oct. 1992) § 2.3.11.1,
//  broche 127 EXTAL : « External 32 MHz clock input ». Les durées du UM sont en cycles
//  de cet oscillateur ([B] DSP56000/DSP56001 User's Manual, Motorola 1990, annexe A :
//  « Timing: 2 + mv oscillator clock cycles »), comme le compteur instr_cycle de
//  Hatari. La machine date ces cycles sur l'horloge exacte du bus (Machine::dspCycleAt,
//  ≈ 3,989 cycles DSP par unité du Scheduler en PAL) ; kCyclesPerBusUnit ne sert qu'aux
//  bancs nus.
//
//  Port hôte, côté 68030 : registres 0-7 = ICR, CVR, ISR, IVR, (inutilisé), RXH/TXH,
//  RXM/TXM, RXL/TXL ([B] UM § 10.2.3, p. 10-16 à 10-25). Sur le Falcon ils sont à
//  $FFA200-$FFA207, en octets ([D] Hatari ioMemTabFalcon.c:41-48 et dsp.c:48
//  @ a03cd7c3).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST, GPL v3. L'interface DspSsiLink et les noms
//  des registres viennent de Hatari src/falcon/dsp_core.h @ a03cd7c3 (C) 2003-2008
//  ARAnyM developer team, GPL v2 ou ultérieure, sans garantie : voir Dsp56001.cpp et
//  packaging/licenses/THIRD-PARTY.txt.
// =============================================================================
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

class StateArchive;

// Côté Crossbar du lien SSI. Les deux signaux sont ceux que le DSP émet vers la
// matrice en mode « handshake » du Falcon (Hatari dsp_core.c:673, 688 et 708 @ a03cd7c3 :
// DSP_SsiTransmit_SC1 et DSP_SsiTransmit_SC2). Le Crossbar (lot C) l'implémente.
class DspSsiLink {
public:
    // Port C bit 4 (SC1) passé à 1 en mode handshake : le DSP demande un mot
    // au DMA de lecture.
    virtual void dspSsiPlayRequest() = 0;
    // Port C bit 5 (SC2) ou écriture de TX en mode handshake : synchro de trame
    // vers le DMA d'enregistrement.
    virtual void dspSsiRecordFrame(bool frame) = 0;

protected:
    ~DspSsiLink() = default;
};

class Dsp56001 {
public:
    // Rapport rond (4 Tc par unité) des bancs nus seulement (tests, Crossbar hors machine).
    // La machine ne s'en sert pas : son DSP a un oscillateur de 32 MHz séparé du quartz du
    // bus (Machine::kDspOscHz, [B] schéma rév. A feuille 13), et Machine::dspCycleAt date
    // ses cycles sur busHzExact() (≈ 3,989 Tc par unité en PAL, 3,973 en NTSC).
    static constexpr int kCyclesPerBusUnit = 4;

    // Registres du port hôte vus par le 68030 (index 0-7).
    enum HostReg : unsigned { ICR = 0, CVR = 1, ISR = 2, IVR = 3, RXH = 5, RXM = 6, RXL = 7,
                              TXH = 5, TXM = 6, TXL = 7 };

    // Espaces mémoire.
    enum Space : int { X = 0, Y = 1, P = 2 };

    // État d'exécution.
    enum class Run : uint8_t { Normal = 0, Wait = 1, Stop = 2, Reset = 3 };

    Dsp56001();
    ~Dsp56001();
    Dsp56001(const Dsp56001&) = delete;
    Dsp56001& operator=(const Dsp56001&) = delete;

    // Mise sous tension : RAM effacée (contenu réel indéterminé, voir Dsp56001.cpp),
    // puis impulsion RESET.
    void powerOn();
    // Impulsion RESET complète (entrée puis sortie de l'état reset).
    void reset();
    // Niveau de la broche RESET (actif = maintenu en reset). Sur le Falcon : PSG
    // port A bit 4 (lot B2). La sortie de reset relit le mode (mode 1 sur Falcon).
    void setResetLine(bool asserted);
    Run runState() const;

    // Exécute des instructions jusqu'à ce que cycles() >= dspCycle. La dernière
    // instruction peut déborder : le surplus reste dans cycles(). En WAIT, STOP ou
    // RESET, le temps passe sans instruction.
    void runUntil(uint64_t dspCycle);
    // Exécute une seule instruction (ou un pas d'attente). Rend les Tc consommés.
    unsigned step();
    uint64_t cycles() const;

    // ---- Port hôte, côté 68030 -------------------------------------------------
    uint8_t hostRead8(unsigned reg);          // effets de bord (RXL vide RXDF)
    void hostWrite8(unsigned reg, uint8_t v);
    uint8_t hostPeek8(unsigned reg) const;    // sans effet de bord (débogueur)
    bool hreq() const;                        // broche HREQ (ISR bit 7)
    uint8_t interruptVector() const;          // IVR, lu à l'IACK
    // Rappel sur front de HREQ (nullptr pour détacher). Non sérialisé.
    void setHreqListener(void (*fn)(void* ctx, bool level), void* ctx);

    // ---- SSI, côté Crossbar ----------------------------------------------------
    void attachSsi(DspSsiLink* link);         // non sérialisé
    void ssiRxFrameSync(bool frame);          // SC1 entrant (synchro trame réception)
    void ssiTxFrameSync(bool frame);          // SC2 entrant (synchro trame émission)
    void ssiReceive(uint32_t word);           // horloge réception : un mot arrive
    // Début d'un mot reçu en flux continu (`frame` : synchro de trame sur ce mot) : RE est
    // échantillonné ici ([B] UM § 11.3.2.2.13). Sans cet appel (horloge gatée du handshake),
    // RE est lu à la fin du mot.
    void ssiRxWordStart(bool frame);
    // La matrice pilote-t-elle les broches d'horloge et de synchro du SSI ? `tx` : SCK et
    // SC2 (émission du DSP branchée, $FF8930 bit 7) ; `rx` : SC0 et SC1 (réception branchée,
    // $FF8932 bit 7). [B] Toolkit Sound.6 (dsptristate) et Hardware.28 : sinon les sorties de
    // la matrice vers le DSP sont en haute impédance, le SSI peut fournir sa propre horloge.
    void ssiMatrixDrives(bool tx, bool rx);
    uint32_t ssiTransmit();                   // horloge émission : rend le mot émis
    // Bit posé dans le mot rendu par ssiTransmit quand le créneau est désactivé (TSR écrit) :
    // la broche STD est en haute impédance, ce qu'elle porte dépend de la carte.
    static constexpr uint32_t kSsiHighZ = 0x80000000u;
    // Créneaux par trame du SSI en mode réseau (CRB MOD = 1) : DC + 1 de CRA ; 0 en mode
    // normal. Le Crossbar y lit combien de créneaux d'émission le DSP voit passer.
    unsigned ssiNetworkSlots() const;
    // Demande de handshake de la réception (lecture DMA → DSP) tenue : PC4 en sortie
    // (PCDDR bit 4) et à 1 (PCD bit 4). Le Crossbar la relit à la fin de chaque mot.
    bool ssiPlayRequestHeld() const;

    // ---- Accès débogueur et tests ----------------------------------------------
    // Index de registre : numérotation Hatari (dsp_cpu.h), voir Dsp56001Core.hpp.
    uint32_t reg(unsigned index) const;
    void setReg(unsigned index, uint32_t value);
    uint16_t pc() const;
    void setPc(uint16_t pc);
    uint32_t peek(Space space, uint16_t address) const;   // sans effet de bord
    void poke(Space space, uint16_t address, uint32_t value);
    // Lève la ROM de bootstrap et passe en mode 2, comme après un chargement
    // complet ; pour les tests qui posent un programme en RAM sans passer par le
    // port hôte.
    void skipBootstrap();
    unsigned warnings() const;                // avertissements journalisés
    // Saut des boucles d'attente dans runUntil (défaut : actif ; cf. Dsp56001.cpp).
    // Le résultat est identique à l'exécution pas à pas ; le coupure sert aux A/B.
    void setSpinSkip(bool on);
    uint64_t spinSkips() const;               // boucles sautées depuis la création
    // Désassemble l'instruction en P:pc (syntaxe Motorola, minuscules) ; *words reçoit
    // sa longueur (1 ou 2 mots). Sans effet de bord.
    std::string disassemble(uint16_t pc, unsigned* words = nullptr) const;

    // ---- Débogueur : points d'arrêt sur P: (hors état, non sérialisés) ----------
    // Sémantique « break-before » : runUntil s'arrête AVANT d'exécuter l'instruction en
    // P:pc (cycles() reste en deçà de la date demandée) et le DSP reste figé tant que
    // l'arrêt n'est pas levé. La machine coupe alors le bloc du 68030 (Machine::syncDsp) :
    // le 68030 s'arrête à la fin de l'instruction pendant laquelle le DSP a été RATTRAPÉ
    // (accès au port hôte, tranche du DSP, VBL), pas à la date de l'arrêt. Mesuré
    // (relecture du 2026-12-04, --dsp-break 51) : 4 009 cycles DSP d'écart sous EmuTOS,
    // 92 728 (~2,9 ms) sous TOS 4.04, dont le port hôte est sans interruption (ICR=0) et
    // le DSP rattrapé hors du bloc du 68030. À la reprise, le DSP rattrape son
    // retard au rendez-vous suivant : un point d'arrêt atteint perturbe donc la datation
    // relative 68030/DSP à cet endroit, ce qu'aucune exécution sans point d'arrêt ne voit.
    void setBreakpoint(uint16_t pc, bool on);
    bool hasBreakpoint(uint16_t pc) const;
    void clearBreakpoints();
    std::vector<uint16_t> breakpoints() const;
    bool breakHit() const;
    uint16_t breakHitPc() const;
    // Lève l'arrêt ; l'instruction au PC courant s'exécutera une fois sans redéclencher.
    void resumeFromBreak();

    void serialize(StateArchive& ar, bool withSramOff = true);   // withSramOff : états v101 et plus

    // État interne (src/io/Dsp56001Core.hpp) : débogueur et banc tools/dsp_lockstep.
    struct Core;
    Core& core() { return *core_; }
    const Core& core() const { return *core_; }

private:
    std::unique_ptr<Core> core_;
};
