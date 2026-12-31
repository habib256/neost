// =============================================================================
//  Machine.hpp — La carte mère Atari ST assemblée + la boucle d'horloge.
//
//  Regroupe tous les composants (Bus, CPU, Shifter, PSG, MFP, IKBD, GLUE) et
//  encapsule le timing d'une trame. AUCUNE dépendance GUI : c'est ce qui permet
//  d'exécuter exactement la même machine en mode fenêtré (neost) ou en headless
//  (neost-headless), garantissant des traces reproductibles.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "core/BeamPos.hpp"
#include "core/Bus.hpp"
#include "core/Cpu68k.hpp"
#include "core/NatFeats.hpp"
#include "core/Shifter.hpp"
#include "core/YM2149.hpp"
#include "core/DmaSound.hpp"
#include "core/Blitter.hpp"
#include "core/MmuGlue.hpp"
#include "core/Scheduler.hpp"
#include "core/EmuFiber.hpp"
#include "io/Mfp.hpp"
#include "io/EscpPrinter.hpp"
#include "io/Ikbd.hpp"
#include "io/Fdc.hpp"
#include "io/Rtc.hpp"
#include "io/MidiAcia.hpp"
#include "io/GemdosHd.hpp"
#include "io/Scc.hpp"
#include "io/FalconIde.hpp"
#include "io/Dsp56001.hpp"
#include "core/Crossbar.hpp"
#include "core/PsgAdcTap.hpp"
#include "core/AudioMix.hpp"
#include "io/Ne2000.hpp"
#include "io/UltraSatan.hpp"
#include "io/Isp1160.hpp"
#include "io/CartridgeKey.hpp"
#include "io/PortDevices.hpp"

class Machine {
public:
    // Timing PAL basse résolution 50 Hz = valeurs de RÉFÉRENCE (et défaut). La
    // géométrie RÉELLE d'une trame est désormais dynamique (50/60/71 Hz), dérivée
    // de la résolution + $FF820A et verrouillée à beginFrame — cf. Shifter::Geometry
    // et les membres cpl_/lpf_/disp_ ci-dessous.
    static constexpr int CYCLES_PER_LINE = 512;
    static constexpr int LINES_PER_FRAME = 313;
    static constexpr int VISIBLE_LINES   = 200;

    // cpuCore : cœur 68000 (toujours Moira) ; machine : profil matériel (ST/STE/…).
    // Le profil machine est choisi AVANT le démarrage (figé à la construction).
    explicit Machine(std::size_t ramBytes = 512u * 1024u,
                     CpuCore cpuCore = CpuCore::Moira,
                     MachineType machine = MachineType::Ste);
    ~Machine() {
        abortParked_();   // déroule une instruction garée tant que tout est vivant
        closePrinterFile();
    }

    MachineType machineType() const { return machineType_; }

    // --- Horloges de session, EN OPTION (défauts : quartz PAL, grille MFP historique) ----
    // `quartz` : quartz maître (core/Pacing.hpp) — process-global, il recale aussi le
    // rapport CPU/MFP. `mfpPhase64` (0..63) : phase de l'horloge du MFP face au CPU, en
    // 1/64 de cycle MFP (Mfp::setClock). À poser avant le boot ou avant un reset à froid ;
    // les deux entrent dans l'en-tête des états (sessionConfig), qui refuse un état pris
    // sous d'autres horloges. Machine::mfpPhaseForSeed tire la phase d'une graine.
    void setClocks(neost::pacing::Quartz quartz, int mfpPhase64);
    static int mfpPhaseForSeed(uint32_t seed);
    // Option « quartz » : « pal » (défaut), « 32042 », « 32216 » (alias « ntsc-stf »,
    // « ntsc-ste »), ou « auto » = quartz de la machine et de la région de la ROM (en-tête
    // TOS, cf. Machine.cpp). Faux si `spec` est inconnu (`out` intact). Le TT a un seul
    // oscillateur : toute valeur connue y donne « 32216 ».
    static bool resolveQuartz(const std::string& spec, MachineType machine,
                              const std::string& romPath, neost::pacing::Quartz& out);
    static neost::pacing::Quartz quartzForRegion(MachineType machine, bool ntsc);

    // --- Audio « push » (Phase C) : horloge pour dater les écritures registres -----
    // Durée de la trame courante en cycles CPU (lignes × cycles/ligne). Sert à calibrer
    // le nombre d'échantillons produits et à mapper les écritures horodatées.
    int64_t frameCycles() const { return static_cast<int64_t>(lpf_) * cpl_; }
    // Cycle CPU écoulé depuis le début de la trame (horloge LIVE, delta intra-quantum
    // inclus) : c'est l'estampille d'une écriture PSG faite en plein bloc CPU. À câbler
    // sur YM2149::setCycleClock côté frontend audio (cf. main.cpp).
    int64_t frameRelCycle() const { return sched.liveNow() - frameStart_; }
    // Arme ce modèle « push » : les écritures du PSG et les transitions PLAY/STOP du son
    // DMA portent alors leur cycle dans la trame, et neost::mixEmulatedFrame les rejoue à
    // leur instant (digidrums, sync-buzzer, bruitages courts). SANS CET ARMEMENT LA
    // MACHINE EST MUETTE : la synthèse lit un jeu de registres que plus rien ne met à jour.
    // Contrat : une fois armé, l'appelant DRAINE chaque trame par mixEmulatedFrame (zéro
    // échantillon suffit, sortie audio fermée comprise) — sinon les journaux d'écritures
    // croissent sans fin. D'où le headless, qui ne l'arme que pour --sound-dump.
    void armAudioClocks() {
        psg.setCycleClock([this] { return frameRelCycle(); }, [this] {
            return machineType_ == MachineType::St || machineType_ == MachineType::Ste
                ? frameStart_ : int64_t(-1);
        });
        dmasnd.setCycleClock([this] { return frameRelCycle(); });
    }
    // Horloges de DATE figées au jeudi 1er janvier 2026, 12:00:00 : RTC RP5C15 (Mega ST,
    // Mega STE), horloge de l'IKBD (commande $1C), UltraSatan. Sans cet appel la RTC et
    // l'UltraSatan partent de l'heure de l'hôte (Rtc::initFromHostTime, à pile comme la vraie
    // puce) et deux sessions ne partent pas du même état ; l'IKBD part de zéro, à l'arrêt,
    // comme à la mise sous tension d'un vrai ST (Ikbd.hpp, clock_). Mode du headless (pixels et traces comparés à
    // l'octet), et celui du jeu en réseau et des rejeux (libretro, docs/LIBRETRO.md).
    // À poser avant le reset de démarrage.
    void freezeHostClocks();
    // Reprend l'heure des horloges sur pile (RTC, UltraSatan) d'une Machine qu'on remplace en
    // cours de session : un redémarrage ne les touche pas. Relire l'hôte donnait deux heures à
    // deux joueurs en réseau, qui redémarrent à la même trame mais pas au même instant.
    void continueClocksOf(Machine& before) {
        rtc.setDateTime(before.rtc.getDateTime());
        usatan.setDateTime(before.usatan.getDateTime());
    }

    // Abaisse le type machine si le TOS de `romPath` ne le supporte pas — port de
    // Hatari `TOS_CheckSysConfig` : un TOS <= 1.04 (TOS 1.0x, EmuTOS 192 Ko qui se
    // présente en « Atari ST » 1.4) ne tourne qu'en mode ST/68000 → sur STE/Mega STE
    // on bascule en ST (avertissement sur stderr). Le Mega ST, lui, tourne nativement
    // sous TOS 1.0x → conservé. À appeler AVANT de construire la Machine (lit la
    // version dans l'en-tête ROM, mot big-endian à l'offset 2).
    static MachineType adjustMachineForTos(MachineType requested, const std::string& romPath);
    static MachineType adjustMachineForTosVersion(MachineType requested, uint16_t version);

    bool loadTos(const std::string& path)  { return bus.loadTos(path); }
    // Change de TOS, la recette commune des frontends (bureau, web, Android, libretro) :
    // charger D'ABORD — Bus::loadTos refuse un fichier absent ou de taille invalide sans
    // toucher à la ROM courante, d'où faux et machine INTACTE — puis poser le profil
    // qu'exige ce TOS, calculé depuis la machine DEMANDÉE (adjustMachineForTos : un TOS
    // <= 1.04 sur STE/Mega STE halterait le CPU). reconfigure() (boot à froid, RAM
    // effacée) seulement si le profil change. Ne remet PAS à zéro : l'appelant enchaîne
    // hardReset(), ou le diffère (web : instruction garée). Le pays clavier du TOS
    // (stkeys::setCountryFromTos) reste au frontend, qui possède le clavier hôte.
    bool switchTos(const std::string& path, MachineType requested);
    bool switchTosImage(std::vector<uint8_t> image, MachineType requested, const std::string& label);
    bool loadCart(const std::string& path) { return bus.loadCart(path); }
    void ejectCart() { bus.ejectCart(); }
    bool loadDisk(const std::string& path)  { return fdc.loadImage(path, 0); }   // lecteur A
    bool loadDiskB(const std::string& path) { return fdc.loadImage(path, 1); }   // lecteur B (optionnel)
    // Appareil RS-232 externe (modem Hayes) : reçoit les lignes du port A du PSG — RTS
    // (bit3) et DTR (bit4), actives bas — à chaque écriture de R14 et au reset du PSG
    // (lignes au repos). Appelé aussitôt avec l'état courant. Hors état sauvegardé.
    void setRs232LineSink(std::function<void(uint8_t)> s) {
        psg.setPortALineSink(s);
        if (s) s(psg.portALines());
    }
    // Ring Indicator du port du canal B du SCC. TT (Modem 2) : GPIP3 du MFP2.
    // [B] Atari, TT030 Hardware Reference Manual, juin 1990, § V p. 30 du PDF : « GPIP3 Ring
    //     Indicator (SCC B) ». [B] Schéma TT030/32 C301762-001 (cartouche du 7 mai 1990, SHA-256
    //     e9c28f0e…), feuille 6 : XBRIRQ entre
    //     sur IO3 de U607 (feuille 9 : récepteur 1489, inverseur) ; la sonnerie tire la ligne à 0.
    //     La note du § III.4 (p. 14 du PDF, « bit 6 of the MFP-2 ») contredit la table et le
    //     schéma : IO6 porte XRTCIRQ.
    // Falcon : GPIP6 du MFP. [B] Service Guide C303062-001 (SHA-256 05c2d222…) § 2.3.3, broche 106 : « General
    //     Purpose Input 6 is used as an interrupt input for RS232 Ring Indicator » ; schéma rév. L f. 10 : la
    //     broche 9 de J2 sort en net RI.
    // Mega STE : sans effet. [B] Schéma rév. 2 (sha256 db281030…) f. 10 : la broche 9 du port B entre dans le
    //     récepteur UA10B, dont la sortie n'est reliée à rien.
    void setModem2RingIndicator(bool ringing);
    // Imprimante Centronics : capture les octets du port parallèle (PSG port B, émis sur
    // FRONT de strobe) dans un fichier hôte (ajout binaire). Chemin vide = désactive.
    // Active aussi le handshake BUSY (GPIP0) à la Hatari (cf. ctor). Un refus
    // d'ouverture conserve la capture courante. La fermeture vérifie les écritures.
    bool setPrinterFile(const std::string& path);
    bool closePrinterFile();
    // Imprimante FX-80 (io/EscpPrinter) : les mêmes octets, interprétés, donnent une image
    // PNG par feuille dans `dir` (page-0001.png…). Dossier vide = imprimante débranchée
    // (la feuille en cours est d'abord éjectée). Rend faux si le dossier ne peut pas être
    // créé, ou si une feuille n'a pas pu être écrite depuis le dernier appel.
    // Capture brute et FX-80 peuvent être actives ensemble.
    bool setPrinterPages(const std::string& dir);
    // Modèle de l'imprimante (clé de io/EscpModels.hpp : fx80, rx80, jx80, lx800, ex800,
    // lx810, ap2000). Vaut pour l'imprimante branchée et pour les suivantes. Faux si la
    // clé est inconnue.
    bool setPrinterModel(const std::string& key);
    const std::string& printerModel() const { return printerModel_; }
    EscpPrinter* pagePrinter() { return pagePrinter_.get(); }
    const std::string& printerPagesDir() const { return printerPagesDir_; }
    // À chaud : LMC1992 préservé. Mega STE : $FF8E21 → 0 (8 MHz, cache invalidé,
    // port de Hatari MegaSTE_CPU_Cache_Reset) + FPU au repos. Couverture calquée
    // sur Hatari reset.c : Video_Reset, FDC_Reset, Blitter_Reset (annule un blit
    // en vol — sinon il continuerait de corrompre la RAM PENDANT le boot),
    // IKBD_Reset (→ $F1 différé) et recopie des vecteurs reset $0-$7 en RAM.
    void reset() {
        ++timeline_;
        abortParked_();   // une instruction garée (blit HOG) est coupée par le reset
        nf.reset();
        bus.resetNova(false);
        bus.falconTrace.restart();
        cpu.heatNewEpoch();   // carte de chaleur : une nouvelle chronologie commence
        if (machineType_ == MachineType::Falcon) bus.resetFalconIo(/*cold=*/false);
        if (machineType_ == MachineType::Tt) {
            bus.resetTtIo();
            mfpTt.reset();
        }
        psg.reset(); dmasnd.reset(/*cold=*/false); mfp.reset(); syncPrinterLine_();
        applyDspReset();           // Falcon : port A du PSG au repos → DSP tenu en reset
        if (bus.crossbar) { xbar.reset(); xbar.setSpeakerGate(true); psgTap_.reset(sched.liveNow()); }   // XSPKON = IOA6 au repos
        shifter.reset();           // Video_Reset : scroll/linewidth/offset différé STE, glue
        fdc.reset(/*cold=*/false); // FDC_Reset : commande/DMA en vol annulés
        blitter.reset();           // Blitter_Reset : blit en vol annulé, BUSY retombe
        // IKBD_Reset (chaud) : SCI + modes aux défauts, $F1 différé ; Mega ST, Mega STE et TT : pas de ligne RESET.
        if (machineHasKeyboardReset(machineType_)) ikbd.resetHw();
        else                                       ikbd.republishAcia();
        bus.megaSteReset(); cpu.setMegaSteSpeed(false); bus.fpu.reset(); bus.scu.reset(/*cold=*/false);
        // Port A du PSG au repos ($FF) : IOA7 haut, RESET- des unités IDE tenue.
        if (machineType_ == MachineType::Falcon) ide.setResetLine(true);
        gemdos.reset();    // ferme les fichiers HD GEMDOS ouverts (no-op si inactif)
        scc.reset();       // SCC série (Mega STE) au repos
        midi.warmReset();  // ACIA MIDI : pas de broche de reset ([B] MC6850 p. 1), cf. MidiAcia::warmReset
        // Clé cartouche : PAS remise à zéro. [B] Le port cartouche n'a pas de ligne /RESET :
        // ses 40 broches sont toutes prises (+5 V ×2, D0-D15, A1-A15, /ROM3, /ROM4, /UDS,
        // /LDS, masse ×3) — Atari ST Engineering Hardware Specification, 7 janv. 1986, § 7,
        // p. PDF 26 (impr. 24), et schéma 520ST C070231 rév. M, feuille 2, J1 ;
        // Mega STE, schéma rév. 2 (sha256 db281030…), feuille 2, J202 : de même.
        // La clé garde donc ses bascules ; le TOS qui redémarre les fait
        // évoluer par ses propres cycles (/UDS, lecture $FA0000 qui désarme la Notator),
        // comme sur le fer. Seule la mise sous tension (hardReset) les met à 0.
        bus.refreshUds();
        ports.reset();
        bus.seedResetVectors();    // vecteurs SSP/PC $0-$7 : miroir ROM en RAM (stMemory.c)
        cpu.reset();
        frameStartInit_ = false;   // FIX1 : ré-ancre frameStart_ sur sched.now() à la 1re trame post-reset
        frameInProgress_ = false;  // débogueur : un reset repart sur une trame neuve
        vblDone_ = false;          // Falcon : la 1re trame post-reset donne sa VBL (repli)
    }
    // Reset à FROID (power-cycle) : efface la ST-RAM et la RAM rapide, ce qui invalide le
    // « memvalid » de TOS — il refait alors un boot COMPLET (re-détection mémoire,
    // re-init OS) au lieu du boot à chaud d'un simple reset. Puis reset matériel.
    void hardReset() {
        ++timeline_;
        abortParked_();
        nf.reset();
        bus.resetNova();
        bus.falconTrace.restart();
        cpu.heatNewEpoch();
        bus.ram.assign(bus.ram.size(), 0);
        bus.ttRam.assign(bus.ttRam.size(), 0);
        if (machineType_ == MachineType::Falcon) bus.resetFalconIo();
        if (machineType_ == MachineType::Tt) {
            bus.resetTtIo();
            bus.ttRtc().powerOn();
            mfpTt.reset();
        }
        psg.reset(); dmasnd.reset(/*cold=*/true); mfp.reset(); syncPrinterLine_();
        powerOnDsp();              // Falcon : RAM du DSP effacée, puis reset par le PSG
        if (bus.crossbar) { xbar.reset(); xbar.setSpeakerGate(true); psgTap_.reset(sched.liveNow()); }
        shifter.reset();           // cf. reset() : couverture Hatari reset.c
        fdc.reset(/*cold=*/true);
        blitter.reset(/*cold=*/true); // miroir MMIO brut effacé à la mise sous tension
        ikbd.resetHw(/*cold=*/true);
        bus.megaSteReset(); cpu.setMegaSteSpeed(false); bus.fpu.reset(); bus.scu.reset(/*cold=*/true);
        ide.powerOn();     // unités IDE : valeurs d'usine, RESET- tenue par le PSG au repos
        bus.ttScsi.powerOnTargets();   // lecteur de CD-ROM SCSI : unit attention de mise sous tension
        gemdos.reset();    // ferme les fichiers HD GEMDOS ouverts (no-op si inactif)
        scc.reset();       // SCC série (Mega STE) au repos
        midi.reset();      // ACIA MIDI ([D] reset.c:111 @ f0736b24 ACIA_Reset + :124 Midi_Reset)
        dongle.reset(); bus.refreshUds();   // clé cartouche : registres à 0
        ports.reset();
        // Cartes du port cartouche : un reset à froid est un power-cycle pour elles aussi
        // (anneau DP8390, périphériques USB déjà adressés). Sans effet si désactivées.
        if (ne2000.enabled())  ne2000.powerCycle();
        if (isp1160.enabled()) isp1160.reset();
        // $FF8001 remis à 0 au FROID ([D] stMemory.c:93 @ f0736b24, bCold). ⚠ DIVERGENCE ASSUMÉE : à la
        // CONFIGURATION (constructeur / reconfigure), NeoST le pré-remplit au contraire
        // avec memConfigForBytes() alors qu'Hatari laisse 0 et compte sur le test mémoire
        // du TOS pour le programmer. Visible uniquement pour du code exécuté AVANT le TOS
        // (sonde MMIO : NeoST 0x04 vs Hatari 0x00 sur 1 Mo) ; après boot le TOS l'écrase.
        if (bus.glue) bus.glue->memConfig_ = 0;
        bus.seedResetVectors();    // vecteurs SSP/PC $0-$7 (après l'effacement RAM !)
        cpu.reset();
        frameStartInit_ = false;   // FIX1 : ré-ancre frameStart_ sur sched.now() à la 1re trame post-reset
        frameInProgress_ = false;  // débogueur : un reset repart sur une trame neuve
        vblDone_ = false;          // Falcon : la 1re trame post-reset donne sa VBL (repli)
    }

    // Reconfigure la machine À CHAUD sans recréer l'objet (son adresse reste
    // stable → les références externes, p.ex. Audio→psg/dmasnd, restent valides) :
    // change la taille de ST-RAM, le modèle matériel et le cœur 68000. Efface la
    // RAM (boot à froid). Les composants déjà câblés au bus sont conservés.
    // L'appelant recharge la ROM si besoin, repose le moniteur, puis reset().
    bool setTtRamSize(std::size_t bytes);
    // Processeur du Falcon (MachineType.hpp § FalconCpu) : 68030 d'origine, ou 68040 /
    // 68LC040 générique, expérimental, avec espace de 32 bits et RAM rapide possible
    // (setTtRamSize). Faux hors profil Falcon pour un 68040. Pris au prochain reset ; la
    // RAM rapide est retirée en revenant au 68030.
    bool setFalconCpu(FalconCpu c, int mhz = 16);
    void reconfigure(std::size_t ramBytes, CpuCore cpuCore, MachineType machine) {
        ++timeline_;
        abortParked_();
        cpu.heatNewEpoch();
        ramBytes = machineRamBytes(machine, ramBytes);
        bus.ram.assign(ramBytes, 0);
        rtc.setFalconCalendar(machine == MachineType::Falcon);
        if ((machineType_ == MachineType::Tt) != (machine == MachineType::Tt))
            rtc.rebaseClock(machine == MachineType::Tt ? 0 : sched.liveNow());
        if (machineType_ == MachineType::Tt) {
            mfpTt.reset();
            bus.ttRtc().disconnect();
        }
        bus.mfpTt = machine == MachineType::Tt ? &mfpTt : nullptr;
        if (machine != machineType_) {
            // La RAM rapide et le 68040 appartiennent au profil quitté.
            bus.ttRam.clear();
            cpu.setFalconCpu(FalconCpu::Mc68030, 16);
            bus.setFalcon040(false);
        } else {
            bus.ttRam.assign(bus.ttRam.size(), 0);
        }
        if (machine == MachineType::Tt) {
            bus.resetTtIo();
            bus.ttRtc().powerOn();
        }
        if (machine == MachineType::Falcon) bus.resetFalconIo();
        bus.machine     = machine;
        if (machine != MachineType::Tt && machine != MachineType::MegaSte) bus.setNovaEnabled(false);
        machineType_    = machine;
        configureBlitterPin(machine);
        mfp.setFalconWiring(machine == MachineType::Falcon);
        bus.scc         = machineHasScc(machine) ? &scc : nullptr;
        bus.falconIde   = machineHasFalconIde(machine) ? &ide : nullptr;
        ide.powerOn();
        fdc.attachFalconScsi(machineHasDmaScsi(machine) ? &bus.ttScsi : nullptr);   // 5380 par le DMA ST
        bus.dsp         = machineHasDsp(machine) ? &dsp : nullptr;
        bus.crossbar    = machineHasCrossbar(machine) ? &xbar : nullptr;
        if (!bus.crossbar) sched.cancel(Scheduler::XBAR);
        if (!bus.dsp) sched.cancel(Scheduler::DSP);   // tranche du DSP d'un Falcon quitté
        xbar.reset();
        xbar.setUnitsPerSecond(neost::pacing::busHzExact());   // quartz courant (cf. setClocks)
        powerOnDsp();
        if (machine == MachineType::Tt) scc.setTtClock([this] { return mfpTt.timerCOutputDivider(); });
        else scc.setTtClock({});
        scc.setPclkHz(machine == MachineType::Falcon ? 8000000 : 0);   // CLK8 du SDMA (cf. Scc.hpp)
        scc.setDcdBPullUp(machine != MachineType::Falcon);   // DCD B sans rappel (cf. Scc::getDCD)
        glue.memConfig_ = memConfigForBytes(ramBytes);
        bus.megaSteReset();                // $FF8E21 → 0 (8 MHz, cache invalidé)
        cpu.setMegaSteSpeed(false);
        cpu.setCore(cpuCore);              // bascule de cœur 68000 si nécessaire
        // DIP switches $FF9200 : l'octet haut dépend du modèle (0xBF MegaSTE,
        // 0xFF sinon) — sans cette mise à jour, une bascule STE↔MegaSTE à chaud
        // exposait les DIP de l'ancienne machine (cf. ctor).
        bus.stePads.setMegaSte(machine == MachineType::MegaSte);
        applyAudioPath();                  // suit le modèle : bascule STE↔ST à chaud comprise
        // Reconfigure = boot à FROID (la RAM est effacée) : le LMC1992/Microwire repart
        // aux défauts — le reset() chaud que l'appelant enchaîne les PRÉSERVE, et sans
        // ça l'état microwire d'une session STE (mixing/tonalité) colorait la suivante.
        dmasnd.reset(/*cold=*/true);
        blitter.reset(/*cold=*/true);
        wireDmaFetchWindow();              // suit le modèle, comme bus.machine
    }
    // Chaîne du YM2149, d'après le mélangeur de la machine. STE, Mega STE et TT envoient le PSG dans
    // la puce de volume et de tonalité (LMC1992) avec le son DMA : YM à DEMI-amplitude (marge pour le
    // DMA, rendue par le ×2 des gains LMC, cf. DmaSound.cpp kLmcMakeup), sans passe-haut propre (c'est
    // le MÉLANGE qui est filtré, DmaSound::applyHpfStereo ; [D] dmaSnd.c:699,706 @ f0736b24) et avec le
    // PWM au lieu du C10. ST et Mega ST : pleine amplitude, passe-bas C10 (LPF_STF) et passe-haut dans
    // la chaîne ([D] sound.c:1744 @ f0736b24, Sound_Update_Filters). Le choix doit être celui de
    // neost::mixEmulatedFrame (machineHasDmaSound) : séparés, le TT sortait le YM 6 dB trop fort.
    // [B] Atari TT030 Hardware Reference Manual (sha256 93c17bee) § III.9.1 : « The three sound channel
    //     outputs are mixed together and sent to the volume and tone control chip » ; § III.9.2 : « The
    //     DMA sound subsystem is the same as the one in the STE ».
    // [D] Hatari sound.c:1728-1739 @ 36a8acf0 : « If Ste or TT emulation, DmaSnd does mixing and filtering ».
    // [B] TT : schéma TT030/32 C301762-001. F. 3, les trois voies du YM sont réunies (AUDIOS) ; f. 8, elles
    //     entrent au LMC1992 par C837 et ressortent (GIL, GIR) par 1,8 kΩ (R806, R816) sur le dernier étage du
    //     son DMA (10 kΩ ∥ 1 nF, 15,9 kHz) : mêmes valeurs que le STE (cf. DmaSound.cpp, kDmaGain).
    void applyAudioPath() {
        const bool lmc = machineHasDmaSound(machineType_);
        psg.setOutputScale(lmc ? 0.5f : 1.0f);
        psg.setStfLowPass(!lmc);
        psg.setSteLowPass(machineType_ == MachineType::Ste);
        // CLK2 est aussi une propriété du modèle, y compris après reconfiguration.
        psg.setClk2Hz(machineType_ == MachineType::Falcon ? YM2149::kFalconClk2Hz
                      : machineIsSte(machineType_) ? YM2149::kSteClk2Hz : 0);
        psg.setHpfBypass(lmc);
    }
    // Fenêtre de rechargement de la FIFO son DMA hors DE : netlist du STE seul. Posée au
    // ctor ET à reconfigure — sinon une bascule ST→STE par la config gardait le modèle
    // « remplissage au HBL », et STE→Mega STE gardait celui du STE.
    void wireDmaFetchWindow() {
        if (machineType_ == MachineType::Ste) {
            dmasnd.fetchWindowOpen = [this] { return shifter.outsideHorizontalDe(); };
            // Cycle live ↔ frame-relatif : même ancre que setLiveFrameClock (Machine.cpp).
            dmasnd.fetchWindowFrom = [this](int64_t t) { return frameStart_ + shifter.fetchWindowFrom(t - frameStart_); };
        } else {
            dmasnd.fetchWindowOpen = nullptr;
            dmasnd.fetchWindowFrom = nullptr;
        }
    }

    // Exécute UNE trame complète : 313 lignes de cycles CPU, 4 tics Timer C
    // (≈200 Hz) et un VBL niveau 4. Décode l'image en fin de trame.
    //
    //  Depuis la Phase 1 de cycle-accuracy (cf. docs/CYCLE_ACCURACY.md), la trame
    //  est pilotée par `sched` : on exécute le CPU jusqu'au prochain événement
    //  daté (HBL/Timer C/VBL) puis on déclenche son handler. Le quantum CPU reste
    //  la ligne (512 cycles) → timing IDENTIQUE au modèle « par blocs » d'avant.
    void runFrame();
    // Trames FINALISÉES par le dernier runFrame : 1 d'ordinaire, 0 après un point
    // d'arrêt, davantage quand un blit HOG parti dans une instruction a franchi une ou
    // plusieurs fins de trame (cf. rollFrameInInstruction_).
    int lastRunFrames() const { return lastRunFrames_; }

    // --- Trame garée au milieu d'une instruction (cf. core/EmuFiber.hpp) -----------
    // runFrame tourne sur une coroutine (pile à part) : quand un blit HOG parti dans une
    // instruction franchit la fin de trame, la trame est close à son heure et runFrame
    // rend la main à l'hôte, l'instruction GARÉE ; l'appel suivant la reprend là où
    // elle était. Une trame par appel, comme d'habitude, même pendant un blit de
    // plusieurs secondes. Pendant qu'une instruction est garée, l'état de la machine
    // est celui d'un 68000 au milieu d'un cycle : save-state, retour arrière et
    // pas-à-pas sont refusés (lastStateError dit pourquoi) ; reset, reconfiguration,
    // destruction et chargement d'un état validé (loadState, loadStateWithMedia)
    // abandonnent l'instruction.
    bool parkedInInstruction() const { return fiber_ && fiber_->parked(); }
    static constexpr const char* kParkedReason =
        "The CPU is halted by a blitter transfer that spans frames; try again when it ends";
    // Active ou coupe la coroutine (défaut : active là où elle existe, sauf NEOST_NO_FIBER=1).
    // Coupé, un tel blit rend la main à la fin de l'instruction (cf. lastRunFrames).
    // Sans effet tant qu'une instruction est garée.
    void setFrameFiber(bool on);
    // Valeur prise par les Machine construites ENSUITE (défaut vrai). Un frontend qui
    // coupe toujours la coroutine (libretro) la pose une fois : la Machine ne réserve
    // alors pas une pile qu'elle rendrait aussitôt. Hors état sauvegardé.
    static void setFrameFiberDefault(bool on);
    static bool frameFiberDefault();
    // Abandon d'une instruction garée demandé par l'hôte AVANT un reset, une
    // reconfiguration ou un chargement de ROM. Sur une coroutine synchrone, fait sur
    // place (rend faux). Sur le web (JSPI), la pile garée ne se déroule qu'à sa reprise
    // par la boucle de la page : rend vrai, et l'hôte attend la fin de la trame en cours
    // (runFrame rend la main, parkedInInstruction() faux) pour appliquer son ordre.
    bool requestParkedAbort();
    bool frameFiber() const { return fiber_ != nullptr; }

    // Débogueur : avance d'UNE instruction 68000 en gardant l'ordonnanceur EN LOCKSTEP
    // (sync() dispatche les événements au cycle) — pas de ré-ancrage de trame. Si le pas
    // franchit la fin de trame, la trame est finalisée et une nouvelle démarre au pas
    // suivant. S'appuie sur la trame RÉSUMABLE (cf. frameInProgress_).
    // `honourBreakpoints` faux (pas à pas) : l'instruction courante s'exécute toujours,
    // point d'arrêt ou non. Vrai (course vers un point du faisceau) : comme l'exécution
    // continue, un point d'arrêt d'exécution armé (sa condition évaluée par Cpu68k) arrête
    // AVANT l'instruction et un watchpoint après ; l'appelant lit cpu.breakpointHit() et,
    // pour repartir, appelle cpu.clearBreakpointHit() (passage unique), comme « Continue ».
    void stepInstruction(bool honourBreakpoints = false);

    // Save-states CPU/RAM/puces et contexte GEMDOS. saveState échoue sans produire
    // de buffer si un fichier hôte n'est plus accessible, ou si l'état ne passerait pas
    // les contrôles du chargement (lastStateError dit lequel). loadState refuse les
    // fichiers modifiés, sans toucher à la session courante, instruction garée comprise.
    bool saveState(std::vector<uint8_t>& out);
    bool desktopMousePosition(int& x, int& y, int& width, int& height) const;
    bool desktopMouseMove(int x, int y, bool left, bool right);
    bool loadState(const uint8_t* data, std::size_t n);
    // L'en-tête (config, périphériques, cartouche, ROM, CRC) serait-il accepté ? Ne
    // touche pas à la session.
    bool stateHeaderOk(const uint8_t* data, std::size_t n);
    // Configuration de session portée par l'en-tête (v60) : modèle de clé, périphérique
    // de chaque port, FDC rapide. Un état pris sous une autre configuration est refusé.
    // Motif (en anglais, pour l'interface) du dernier refus d'en-tête ; vide si accepté.
    const std::string& lastStateError() const { return lastStateError_; }
    bool frameInProgress() const { return frameInProgress_; }   // trame commencée et pas finie (débogueur)
    // Débogueur : position du faisceau et trames finies, en lecture seule (core/BeamPos.hpp).
    neost::BeamPosition beamPosition() const;
    // Arrêt du débogueur : point d'arrêt ou de surveillance du 68000/68030, ou point
    // d'arrêt du DSP56001 (Falcon). La trame en cours reste résumable dans les deux cas.
    bool debugBreakHit() const { return cpu.breakpointHit() || (bus.dsp && dsp.breakHit()); }
    std::string lastStateError_;
    // Le dernier chargement refusé n'a pas pu rendre la session : machine remise sous tension.
    bool lastLoadReset() const { return lastLoadReset_; }
    // AUTO-TESTS seulement (nul en exploitation) : appelé entre deux composants du flux
    // d'état, il peut lever ou mettre l'archive en échec pour provoquer une reprise ratée.
    std::function<void(StateArchive&, const char* next)> stateProbe;
    static constexpr std::size_t kSessionCfgSize = 8;
    void sessionConfig(uint8_t out[kSessionCfgSize]) const;
    // Empreinte de l'image ACSI de chaque cible (en-tête des états, v64).
    static constexpr std::size_t kAcsiTargets = 8;
    void acsiFingerprints(uint32_t out[kAcsiTargets]) const;
    static constexpr std::size_t kStateHeaderSize = 22 + kSessionCfgSize + 4 * kAcsiTargets + 4;
    // Empreinte INDÉPENDANTE DU CŒUR CPU (porte d'échange, docs/CPU_SWAP_GATE.md) :
    // `machine` hache l'archive du save-state privée de son en-tête (version de format)
    // et de la section CPU ; `cpu` hache Cpu68k::archState(). FNV-1a 64 bits.
    bool archHash(uint64_t& machine, uint64_t& cpu);
    // Change à chaque reset, mise sous tension, reconfiguration et reprise d'état (retour
    // arrière compris) : une mémoire qui n'est plus celle d'avant. L'éditeur de dessin y
    // oublie son historique. Hors état sauvegardé, sans effet sur l'émulation.
    uint64_t timeline() const { return timeline_; }
    // Variantes fichier. readStateFile contrôle l'intégrité avant de rendre le
    // tampon ; la configuration et le corps sont confrontés lors du chargement.
    bool saveStateFile(const std::string& path);
    bool readStateFile(const std::string& path, std::vector<uint8_t>& out);
    bool loadStateFile(const std::string& path);

    // --- États AUTONOMES : le save-state ET le contenu des disquettes --------------------
    // Le .state ne porte pas les disquettes : leur fichier hôte les porte, écrit au fil
    // de l'eau. Un état repris après une écriture disquette mettrait donc la disquette du
    // présent sous la RAM du passé (FAT en cache périmée). Ce conteneur colle les deux en
    // un blob — ce que le retour arrière (core/Rewind) garde côte à côte en mémoire —,
    // pour un frontend qui ne connaît qu'un blob : libretro (retro_serialize, exécution
    // anticipée, jeu en réseau, cf. docs/LIBRETRO.md).
    //   · Format : "NSTM", version, longueurs, l'état .state INTACT (son en-tête et son
    //     CRC), puis les deux lecteurs (Fdc::writeMedia) et un CRC-32 de cette partie.
    //     Des octets AU-DELÀ de la longueur totale sont ignorés à la reprise : un
    //     frontend à taille d'état fixe (libretro) complète par des zéros.
    //   · Reprise : validation de l’en-tête, préparation des deux disquettes, puis
    //     chargement du corps. Les médias et leurs fichiers sont rétablis après acceptation.
    //   · Hors du blob, comme dans le .state : le contenu des disques durs (GEMDOS, ACSI
    //     hors calque d'écriture, UltraSatan, USB) et les écritures d'une image STX (fichier .wd1772).
    //   · Taille constante tant que les médias ne changent pas, SAUF avec un disque dur
    //     GEMDOS, dont l'état grandit au boot (mesuré : +322 octets entre 200 et 400
    //     trames sous EmuTOS) — d'où le remplissage toléré.
    //   · recreateMissing : une disquette dont le fichier n'existe plus est recréée depuis
    //     le blob (Fdc::recreateMediaFile) au lieu de refuser — le web, où la disquette
    //     déposée disparaît avec la page. Faux par défaut : sur un bureau, l'état ne
    //     sème pas de fichiers chez l'utilisateur.
    // Bases des disques durs à calque (Acsi.hpp) : à la fin de l'état ; laissées à l'appelant
    // (l'état en compte la place, à remplir par writeStateBases — une seule copie vers le
    // tampon d'un frontend) ; ou par leur seul nom, pour un état qui ne quitte pas la session
    // (refusé partout où la base nommée n'est plus connue).
    enum class StateBases { Inline, Deferred, Reference };
    bool saveStateWithMedia(std::vector<uint8_t>& out, StateBases bases = StateBases::Inline);
    // Même format, directement dans le tampon de l'appelant. Rend sa taille, ou 0 en cas d'échec.
    std::size_t saveStateWithMedia(uint8_t* out, std::size_t capacity, StateBases bases);
    // Dossier du frontend où sont ses copies privées : les états l'écrivent « /neost », pour
    // que deux joueurs aient les mêmes octets (util/StatePath.hpp). Vide : chemins entiers.
    void setStatePathBase(const std::string& base) { fdc.setStatePathBase(base); gemdos.setStatePathBase(base); }
    // Taille de l'état autonome, bases comprises, sans allocation du tampon ni CRC.
    std::size_t measureStateWithMedia();
    std::size_t stateBasesBytes() const;           // ce que writeStateBases écrit après `out`
    void writeStateBases(uint8_t* out) const;
    bool loadStateWithMedia(const uint8_t* data, std::size_t n, bool recreateMissing = false);
    // Le blob est-il un état autonome (magie "NSTM") ? Pour un frontend qui accepte les
    // deux formats (.state nu et autonome).
    static bool isStateWithMedia(const uint8_t* data, std::size_t n);
    // Configuration qu'exige un état autonome (en-tête de l'état intérieur : machine, RAM,
    // version du TOS et empreinte de sa ROM), sans la comparer à la session. Faux si le
    // blob n'en est pas un, est d'un autre format, ou abîmé (CRC de l'état et des lecteurs).
    // Wakestate (ST, Mega ST) qu'un état porte dans son en-tête, état simple ou avec médias ;
    // faux si ce n'est pas un état NeoST. Sert au bureau à adopter celui d'un état repris.
    static bool stateWakeState(const uint8_t* data, std::size_t n, int& ws);
    static bool stateWithMediaConfig(const uint8_t* data, std::size_t n, uint8_t& machine,
                                     uint32_t& ram, uint16_t& tos, uint32_t& rom, int* wakeState = nullptr);
    // Identité d'un état avec médias, sans le vérifier : les CRC inscrits de l'état et des
    // lecteurs, et sa longueur utile. Lecture des seuls champs, à chaque reprise.
    static bool stateWithMediaIdentity(const uint8_t* data, std::size_t n, uint64_t& id);
    // Empreinte de la ROM en service, telle que l'en-tête d'un état la porte (0 sans ROM).
    uint32_t romFingerprint() const;
    // L'en-tête de l'état intérieur serait-il accepté, et la partie lecteurs intacte
    // (CRC) ? Comme stateHeaderOk, ne touche pas à la session (ni aux lecteurs).
    bool stateWithMediaHeaderOk(const uint8_t* data, std::size_t n);

    // Accès direct aux composants (frontend, débogueur, headless).
    Bus       bus;
    Shifter   shifter{bus};
    YM2149    psg;
    DmaSound  dmasnd{bus};
    Blitter   blitter{bus};
    MmuGlue   glue;
    Mfp       mfp;
    Mfp       mfpTt;
    Ikbd      ikbd{mfp};
    Fdc       fdc{bus, psg, mfp};
    Rtc       rtc;
    MidiAcia  midi{mfp};
    Cpu68k    cpu{bus};
    NatFeats  nf{bus, cpu};
    // Émulation disque dur GEMDOS (redirection vers un dossier hôte). Inactive tant
    // que le frontend n'a pas appelé gemdos.setDirectory(...) — cf. io/GemdosHd.hpp.
    GemdosHd  gemdos{bus, cpu};
    Scc       scc;     // SCC série Z85C30 ($FF8C80) — Mega STE, TT et Falcon (cf. ctor/reconfigure)
    // DSP56001 du Falcon (bus.dsp posé sur Falcon seulement). Il avance par rattrapage :
    // à chaque accès au port hôte, à chaque VBL et, tant qu'une interruption hôte peut
    // monter, par tranches de la source Scheduler::DSP (cf. Machine.cpp, syncDsp).
    Dsp56001  dsp;
    // Amène le DSP à l'instant présent (horloge live). Sans effet hors Falcon.
    void syncDsp();
    // Crossbar du Falcon : matrice son, DMA lecture/enregistrement, codec, liaison SSI du
    // DSP (bus.crossbar posé sur Falcon seulement). Cf. core/Crossbar.hpp.
    Crossbar  xbar;
    // Prise micro du Falcon : rien de branché par défaut (silence ; aucune capture de
    // l'hôte). Le headless y injecte un enregistrement (--falcon-mic) : paires G/D de
    // 16 bits à `rate` Hz, lues à la date d'émulation depuis la mise sous tension,
    // silence après la fin. Configuration, hors état.
    void setFalconMic(std::vector<int16_t> lr, uint32_t rate) {
        micLr_ = std::move(lr); micRate_ = rate;
    }
    // Entrée « Audio In » du Falcon (cf. falconAudioIn) : rien de branché par défaut. Le
    // headless y injecte un enregistrement mono (--falcon-audio-in) : échantillons de 16 bits
    // à `rate` Hz, lus à la date d'émulation depuis la mise sous tension. Hors état.
    void setFalconAudioIn(std::vector<int16_t> mono, uint32_t rate) {
        audioIn_ = std::move(mono); audioInRate_ = rate;
    }
    // Niveau de l'entrée « Audio In » à `date` (pleine échelle du PSG = 1), mêlé au PSG avant
    // le codec : enregistrement injecté et lecteur de CD routé là. Sans effet sur l'état.
    float falconAudioIn(int64_t date);
    // Fenêtre audio de la dernière trame finalisée, pour neost::mixEmulatedFrame : nul
    // hors Falcon (le chemin YM + DMA STE reste celui des autres profils).
    // Sur TT, une fenêtre sans Crossbar qui porte le choix du haut-parleur (setTtSpeaker).
    const neost::FalconAudio* falconAudio() const {
        return bus.crossbar ? &falconAudio_ : machineType_ == MachineType::Tt ? &ttAudio_ : nullptr;
    }
    // Sortie du Falcon rendue vers l'hôte : casque (défaut), moniteur ou haut-parleur interne,
    // que coupe XSPKON (IOA6 du PSG). Sans cela, la coupure du haut-parleur n'était jamais
    // audible (relecture du 2026-12-04).
    void setFalconOutput(Crossbar::Output o) { falconAudio_.output = uint8_t(o); }
    // Sortie du TT rendue vers l'hôte : prises RCA (défaut) ou haut-parleur interne, mono,
    // que coupe le bit 6 du port A du PSG (cf. neost::mixEmulatedFrame). Hors état.
    void setTtSpeaker(bool speaker) { ttAudio_.output = speaker ? 2 : 0; }
    // Oscillateur du DSP. [B] Schéma Falcon030 rév. A (Atari Microsystems Dallas,
    // 28-06-1992, sha256 4b376495…) feuille 13, lu sur image : U37 « OSC » → net DSP_32M →
    // EXTAL (broche 74) de U38, distinct de l'horloge 32MHZ de la région (feuille 1 : Y3
    // 32,084988 MHz en PAL, U65 32,215905 en NTSC) qui pilote le COMBEL (feuille 3, CLK32).
    // [B] Service Guide C303062-001, nomenclature commune : « OSC 32MHZ 8P W/DIS » ;
    // § 2.3.11.1 : EXTAL « External 32 MHz clock input ».
    // [B] SG C303062-001 schéma rév. L (8/06/93, SHA-256 05c2d222…) f. 14 (p. PDF 168) : U37 « 32MHZ » → DSP_32M →
    //     EXTAL (br. 74) ; f. 7 (p. 161) : DSP_32M est aussi CLK32I (br. 104) du SDMA, d'où
    //     CLK8 (PCLK du SCC), CLK2 (PSG) et FCCLK (AJAX) ; f. 2 (p. 156) : le 32MHZ vidéo vient
    //     de Y3/U65, distinct.
    static constexpr int64_t kDspOscHz = 32000000;
    // Tranche d'exécution du DSP quand HREQ peut monter (ICR : RREQ ou TREQ), en unités
    // du Scheduler. [F] Choisie au coût mesuré (docs/FALCON_BRINGUP.md) : la date d'un
    // front de HREQ peut retarder d'autant (8 µs) sur le fer.
    static constexpr int64_t kDspSliceUnits = 64;
    // Carte réseau NE2000 sur le port cartouche (EtherNEC, extension NeoST,
    // INACTIVE par défaut). Le backend physique (NetBackend) est posé par le
    // frontend. Exclusive d'une cartouche montée (mêmes adresses $FA0000).
    Ne2000    ne2000;
    // Interface SD UltraSatan sur le bus ACSI (extension NeoST, INACTIVE par
    // défaut) : 2 slots = 2 cibles, horloge propre, paquets ICD 'US…'. Cf. io/UltraSatan.hpp.
    UltraSatan usatan;
    // Contrôleur hôte USB ISP1160 du NetUSBee (extension NeoST, INACTIF par défaut).
    // NetUSBee = ne2000 (RTL8019AS, câblage EtherNEC) + isp1160, même port cartouche.
    Isp1160   isp1160;
    // Clé Steinberg (Cubase 2/3) sur /ROM3 — OFF par défaut. Cf. io/CartridgeKey.hpp.
    CartridgeKey dongle;
    // Périphériques des ports joystick 0/1, RS-232, imprimante, bouton de cartouche
    // (Leader Board, B.A.T. II, Music Master, Pro Sound Designer, Multiface…) — OFF par
    // défaut, un par port, coexistants. Cf. io/PortDevices.hpp.
    PortDevices ports;
    // Port IDE du Falcon030 ($F00000-$F0003F) : deux unités ATA sur images brutes,
    // bus.falconIde posé sur Falcon seulement ; RESET- = IOA7 du PSG. Cf. io/FalconIde.hpp.
    FalconIde ide;
    Scheduler sched;

    // --- Lecteur de CD-ROM (image ISO 9660, blocs de 2 048 octets, lecture seule) ----------
    // Deux branchements, le même jeu de commandes MMC (io/CdRom.hpp) :
    //   - ATAPI, unité 0 (maître) ou 1 (esclave) du port IDE du Falcon030 ;
    //   - SCSI, ID 0 à 6 du 5380 du TT030 ou du Falcon030 (bus.ttScsi).
    // Brancher (connect…) met le lecteur sous tension à la place d'un disque de même unité ou
    // ID : à faire machine arrêtée, puis reset, comme un disque dur. `iso` vide : lecteur sans
    // disque. Changer de disque (change…) se fait à chaud ; `iso` vide éjecte, ce que l'invité
    // peut refuser (PREVENT ALLOW MEDIUM REMOVAL) sauf `force`. Les images ne sont jamais
    // écrites. Faux : machine sans ce port, unité ou ID invalide, image refusée.
    bool connectIdeCdRom(int unit, const std::string& iso) {
        return machineType_ == MachineType::Falcon && ide.mountCdRom(unit, iso);
    }
    bool changeIdeCdRom(int unit, const std::string& iso, bool force = false) {
        return machineType_ == MachineType::Falcon && ide.changeCdRom(unit, iso, force);
    }
    bool connectScsiCdRom(int id, const std::string& iso) {
        return (machineType_ == MachineType::Tt || machineType_ == MachineType::Falcon)
               && bus.ttScsi.mountCdRom(id, iso);
    }
    bool changeScsiCdRom(const std::string& iso, bool force = false) {
        if (!bus.ttScsi.changeCdRom(iso, force)) return false;
        if (machineType_ == MachineType::Tt) bus.ttScsi.syncIrq(bus);
        if (machineType_ == MachineType::Falcon) fdc.syncFalconScsiIrq();
        return true;
    }
    bool disconnectScsiCdRom() { return bus.ttScsi.unmountCdRom(); }

    // --- Son des lecteurs de CD (PLAY AUDIO) -----------------------------------------------
    // Où va la sortie analogique des lecteurs branchés (configuration, hors état) :
    //   Line : sortie ligne du lecteur mêlée côté hôte à la sortie écoutée (prises RCA du TT,
    //          casque du Falcon) — un lecteur externe branché au même amplificateur. Le TT
    //          n'a aucune entrée audio ([B] TT030 Field Service Manual C302483-001 § 2.3.2 :
    //          PSG et son DMA seuls vers le LMC1992) : c'est son seul chemin. Défaut.
    //   Mic  : Falcon030, prise micro de l'ADC du codec, le branchement que décrit Atari :
    //          [B] Toolkit Falcon030 Hardware.33 (2/1/93) : « A 200k Ohm resistor should be used
    //          in series on each microphone input when connected to a 1V RMS "Line" level
    //          signal (such as the Line Out signals from a CD player) ». Le son passe alors par
    //          $FF8938 (voie micro), le gain de l'ADC et l'additionneur : TOS choisit le PSG
    //          sur les deux voies, le CD n'est entendu que si le logiciel choisit le micro.
    //          Le Falcon n'a pas de baie de CD interne.
    //   AudioIn : Falcon030, entrée « Audio In » mêlée au PSG avant le codec (cf.
    //          falconAudioIn), mono. Sur option seulement : le schéma rév. A ne lui donne
    //          aucune broche d'entrée (cf. falconAudioIn), Line reste le défaut [F].
    //   Off  : non branchée.
    enum class CdAudioRoute : uint8_t { Line = 0, Mic = 1, Off = 2, AudioIn = 3 };
    void setCdAudioRoute(CdAudioRoute r) { cdRoute_ = r; }
    // « line », « mic », « audioin », « off » (neost.cfg cd_audio=, --cd-audio) ; inconnu : Line.
    static CdAudioRoute cdAudioRouteNamed(const std::string& n) {
        return n == "mic" ? CdAudioRoute::Mic : n == "off" ? CdAudioRoute::Off
             : n == "audioin" ? CdAudioRoute::AudioIn : CdAudioRoute::Line;
    }
    CdAudioRoute cdAudioRoute() const { return cdRoute_; }
    // Somme des sorties analogiques des lecteurs branchés à la date `date` (unités du
    // Scheduler), pleine échelle ±1 par lecteur. Sans effet sur l'état.
    void cdAnalogOut(int64_t date, float& left, float& right);
    bool cdAudioPlaying() const;

    // Active la NE2000/EtherNEC. Refuse si une cartouche est montée (conflit de
    // fenêtre $FA0000) — renvoie false et n'active rien. N'est PAS remise à zéro
    // par reset() (une carte réseau survit au reboot de l'ST) ; hardReset() la
    // reset comme un power-cycle de la carte.
    bool enableEtherNec() {
        if (!bus.cart.empty()) return false;   // cartouche présente : conflit
        // Clé Steinberg déjà branchée : MÊME exclusivité que dans setDongle, mais dans
        // l'autre sens. Ne la tester que là-bas rendait l'interdit dépendant de l'ORDRE
        // (clé d'abord → les deux cohabitaient sur le port cartouche, alors que réseau
        // d'abord était refusé). L'EtherNEC décode toute la fenêtre : c'est exclusif.
        if (dongle.attached()) return false;
        ne2000.setEnabled(true);
        ne2000.powerCycle();
        bus.ne2000 = &ne2000;
        return true;
    }
    void disableEtherNec() { bus.ne2000 = nullptr; ne2000.setEnabled(false); }

    // Carte de chaleur des accès mémoire (core/HeatMap.hpp) : outil d'observation,
    // hors état et sans effet sur l'émulation. Branche l'horloge du faisceau, les
    // accès du Bus et la retraite des instructions ; nullptr détache (l'instruction
    // en attente est d'abord validée). La carte appartient à l'appelant.
    void attachHeatMap(HeatMap* h) {
        if (h) h->setScheduler(&sched);
        cpu.setHeatMap(h);
        bus.setHeatSink(h);
    }

    // Active le NetUSBee : la NE2000 (exactement l'EtherNEC) + l'ISP1160 USB, sur
    // le port cartouche. Même exclusivité qu'EtherNEC vis-à-vis d'une cartouche.
    bool enableNetUsbee() {
        if (!enableEtherNec()) return false;
        isp1160.setEnabled(true);
        isp1160.reset();
        bus.isp1160 = &isp1160;
        return true;
    }
    void disableNetUsbee() { bus.isp1160 = nullptr; isp1160.setEnabled(false); disableEtherNec(); }

    // Branche une clé Steinberg sur /ROM3 (None = débranche). Pas d'exclusivité avec
    // le GEMDOS HD ($FA0000 = /ROM4) ; incompatible avec EtherNEC/NetUSBee qui
    // décodent toute la fenêtre — refusé dans ce cas.
    bool setDongle(CartridgeKey::Model m) {
        if (m != CartridgeKey::Model::None && (ne2000.enabled() || isp1160.enabled())) return false;
        dongle.setModel(m);
        if (dongle.attached()) bus.addCartDevice(&dongle); else bus.removeCartDevice(&dongle);
        return true;
    }
    bool netUsbeeEnabled() const { return isp1160.enabled(); }
    // Entrées de l'hôte (clavier, souris, manettes) : un relevé, pour le Step Back du débogueur
    // (core/StepBack), qui les rejoue à la même position. Le crochet regarde seulement : rien
    // dans l'état sauvegardé, aucun effet sur l'émulation. applyHostInput rejoue une entrée
    // relevée, sans repasser par le crochet.
    struct HostInput {
        enum class Kind : uint8_t { Key, Mouse, Joysticks, StePads, ParallelJoysticks, StePadAnalog };
        Kind kind = Kind::Key;
        bool on = false, left = false, right = false;   // touche enfoncée, pads branchés, adaptateur
        uint8_t a = 0, b = 0;                           // scancode ; joysticks ou pads (A, B)
        int dx = 0, dy = 0;                             // souris ; StePadAnalog : dx = pad
        uint32_t btnA = 0, btnB = 0;
        float x = 0.0f, y = 0.0f;
    };
    void setInputTap(std::function<void(const HostInput&)> tap) { inputTap_ = std::move(tap); }
    void applyHostInput(const HostInput& in);
    void keyEvent(uint8_t scancode, bool down) {
        if (inputTap_) { HostInput in; in.kind = HostInput::Kind::Key; in.a = scancode; in.on = down; inputTap_(in); }
        keyEvent_(scancode, down);
    }
    // État des deux ports joystick (bits stjoy::, io/StJoyBits.hpp), vu à la fois par
    // l'IKBD et par les ports manette du STE ($FF9200/02, s'ils sont câblés) : chaque
    // frontend posait les deux à la main. L'appelant réévalue l'IPL (cpu.updateIpl)
    // une fois TOUTES ses entrées de la trame posées.
    void setJoysticks(uint8_t joy0, uint8_t joy1) {
        if (inputTap_) { HostInput in; in.kind = HostInput::Kind::Joysticks; in.a = joy0; in.b = joy1; inputTap_(in); }
        ikbd.setJoystick(joy0, joy1);
        bus.setStePadInput(joy0, joy1);
    }
    // Manettes complètes (Jagpad) sur les DB15 du STE, indépendamment des DB9 de l'IKBD :
    // `padA` = port A (« joystick 1 »), `padB` = port B ; directions et feu en bits stjoy::,
    // autres boutons en StePads::JAG_*. Branche les DB15 (bus.stePadsWired) tant que
    // `wired` ; à appeler APRÈS setJoysticks, qui recopierait sinon les DB9 dans les pads.
    void setStePads(bool wired, uint8_t padA, uint8_t padB, uint32_t btnA, uint32_t btnB) {
        if (inputTap_) {
            HostInput in;
            in.kind = HostInput::Kind::StePads; in.on = wired; in.a = padA; in.b = padB; in.btnA = btnA; in.btnB = btnB;
            inputTap_(in);
        }
        bus.stePadsWired = wired;
        bus.setStePadInput(padB, padA);
        bus.setStePadButtons(btnA, btnB);
    }
    // Adaptateur joystick du port parallèle (« 4 joueurs », Gauntlet II) : deux joysticks
    // ST de plus, lus par le 68000 sur le port B du YM2149 et deux lignes de contrôle.
    // `joyA` (joueur 3) : directions sur les bits 4-7 du port B, feu sur BUSY (GPIP0) ;
    // `joyB` (joueur 4) : directions sur les bits 0-3, feu sur STROBE (port A, bit 5).
    // [D] Hatari src/psg.c PSG_Get_DataRegister et src/mfp.c MFP_GPIP_Update_Lines
    //     @ 36a8acf0 (JOYID_PARPORT1/2) ; doc/manual.html @ 36a8acf0 cite « Gauntlet 2 ».
    // [A] Mesure tierce sur machine réelle, adaptateur du type Gauntlet II / Leatherneck
    //     (JOYTEST, github.com/stephane-perez/joystick-tester, docs/fr/NOTES.md, lu le
    //     2026-12-03) : joystick 3 = D4-D7 + BUSY, joystick 4 = D0-D3 + STROBE, lignes
    //     actives à 0 ; le port B ne rend les joysticks que si le bit 7 du registre 7 est
    //     à 0 (port B en entrée), sinon le verrou de sortie — Hatari ignore ce bit, pas
    //     NeoST (parallelPortRead).
    // ENTRÉE posée par le frontend à chaque trame, hors save-state (pas de format changé).
    void setParallelJoysticks(bool attached, uint8_t joyA, uint8_t joyB) {
        if (inputTap_) {
            HostInput in;
            in.kind = HostInput::Kind::ParallelJoysticks; in.on = attached; in.a = joyA; in.b = joyB;
            inputTap_(in);
        }
        parJoy_[0] = joyA;
        parJoy_[1] = joyB;
        if (attached != parJoyAttached_) { parJoyAttached_ = attached; installGpipHook(); }
    }
    bool parallelJoysticksAttached() const { return parJoyAttached_; }
    // Recouvrement des lectures du YM2149 (R14, R15) par l'adaptateur parallèle.
    void parallelPortRead(uint8_t reg, uint8_t& v) const;
    bool    parJoyAttached_ = false;
    uint8_t parJoy_[2] = {0, 0};
    void mouseEvent(int dx, int dy, bool left, bool right) {
        if (inputTap_) {
            HostInput in;
            in.kind = HostInput::Kind::Mouse; in.dx = dx; in.dy = dy; in.left = left; in.right = right;
            inputTap_(in);
        }
        mouseEvent_(dx, dy, left, right);
    }
    // Axes analogiques des pads du STE (Bus::setStePadAnalog), par la machine pour le relevé.
    void setStePadAnalog(int pad, float x, float y) {
        if (inputTap_) {
            HostInput in;
            in.kind = HostInput::Kind::StePadAnalog; in.dx = pad; in.x = x; in.y = y;
            inputTap_(in);
        }
        bus.setStePadAnalog(pad, x, y);
    }
    uint8_t keyRoute_[128] = {};           // destination du MAKE, pour router aussi son BREAK

    // Journal d'annulation des disques durs, pour le Step Back du débogueur : secteurs écrits
    // dans les images (ACSI, SCSI du TT et du Falcon, IDE, UltraSatan, clé USB : io/ImageUndo)
    // et fichiers du dossier GEMDOS (GemdosHd::setHostJournal). Hors état sauvegardé, sans
    // effet sur l'émulation ; éteint par défaut.
    struct DiskMark { uint64_t images = 0, gemdos = 0; };
    struct DiskKeep {                      // de quoi rendre le présent (diskRestore)
        Acsi::UndoKeep acsi, scsi, ide;
        ImageUndo::Keep usb[2];
        bool gemdos = false;               // reprise GEMDOS en suspens (hostJournalSettle)
    };
    void setDiskUndo(bool on);
    bool diskUndo() const { return diskUndo_; }
    DiskMark diskUndoMark();
    // Disques remis au point `mark`. `keep` non nul : rejeu de contrôle, le présent sera rendu
    // par diskRestore ; nul : définitif, à clore par diskSettle une fois l'état du point chargé.
    // Faux, avec la raison en anglais, et rien de changé, si un disque ne peut pas y revenir.
    bool diskRollback(const DiskMark& mark, DiskKeep* keep, std::string* why);
    void diskRestore(DiskKeep& keep);
    void diskSettle();

    // Branche `d` sur le port `p` (None = débranche). Faux si le connecteur ne convient
    // pas. Pas de conflit possible avec le reste : rien ici ne décode d'adresse.
    bool plugPort(PortDevices::Port p, PortDevices::Device d) {
        if (!ports.plug(p, d)) return false;
        portsApply();
        return true;
    }
    // Re-câble les crochets selon les périphériques branchés (après plug, load d'état).
    // `fromLoad` : au PLUG, on remet au repos les lignes qu'un périphérique précédent
    // a pu laisser hors repos ; au LOAD, ces lignes (cts/dcd/riLine_) viennent d'être
    // RESTAURÉES par mfp.serialize — les forcer ici écraserait l'état restauré (Jeanne
    // d'Arc mi-protection, bouclage DTR) et gpipSetLine pourrait lever une IRQ GPIP
    // fantôme au chargement. Seule GPIP7 (monButton_, hors snapshot) est re-dérivée.
    void portsApply(bool fromLoad = false) {
        psg.setPortBDac(ports.usesPortBDac(), fromLoad);
        if (fromLoad) {
            mfp.setMonitorButton(ports.buttonPressed() &&
                ports.at(PortDevices::Port::CartButton) == PortDevices::Device::Multiface);
        } else {
            // Lignes qu'un périphérique précédent a pu laisser hors repos : bouton (GPIP7),
            // RI (GPIP6), DCD (Jeanne d'Arc — repos ACTIF, cf. Mfp::reset).
            mfp.setMonitorButton(false); mfp.setRs232Ri(false); mfp.setRs232Dcd(true);
        }
        installGpipHook();
    }
    // Crochet de lecture du GPIP : clé série (PortDevices) et/ou feu du joueur 3 de
    // l'adaptateur parallèle (BUSY, GPIP0). Aucun crochet quand rien n'est branché.
    void installGpipHook() {
        if (!ports.hasSerial() && !parJoyAttached_) { mfp.setGpipReadHook(nullptr); return; }
        mfp.setGpipReadHook([this](uint8_t& v) {
            if (ports.hasSerial()) ports.gpipRead(v, sched.now());
            // [D] Hatari src/mfp.c MFP_GPIP_Update_Lines @ 36a8acf0 : BUSY relâché à 1,
            //     tiré à 0 par le feu du joystick de l'adaptateur. Ligne en entrée seulement.
            // [F] Lu seulement : pas de front sur le canal GPIP0 (le jeu sonde-t-il ou
            //     arme-t-il l'interruption ?). Tranché par : le code de Gauntlet II.
            if (parJoyAttached_ && !(mfp.ddr & 0x01)) {
                if (parJoy_[0] & 0x80) v &= uint8_t(~0x01); else v |= 0x01;
            }
        });
    }
    // Bouton du Multiface / Ultimate Ripper (sans effet si aucun n'est branché).
    void pressPortButton() { ports.pressButton(mfp); cpu.updateIpl(); }

    // Active l'UltraSatan sur les cibles ACSI `firstTarget` et `firstTarget+1`
    // (défaut 0-1 : c'est l'ID d'usine, le TOS y boote). Les images SD se montent
    // ensuite avec fdc.mountAcsi(path, firstTarget + slot). Survit au reset/hardReset.
    void enableUltraSatan(int firstTarget = 0) {
        fdc.attachUltraSatan(&usatan, firstTarget);
        usatanOn_ = true;
    }
    void disableUltraSatan() { fdc.detachUltraSatan(); usatanOn_ = false; }
    bool ultraSatanEnabled() const { return usatanOn_; }

private:
    std::function<void(const HostInput&)> inputTap_;   // cf. setInputTap
    void keyEvent_(uint8_t scancode, bool down);
    void mouseEvent_(int dx, int dy, bool left, bool right);
    bool diskUndo_ = false;
    uint64_t diskMarks_ = 0;
    bool usatanOn_ = false;    // UltraSatan attaché (config, hors snapshot — cf. flags d'état)
    // Câble les callbacks de l'ordonnanceur (appelé une fois, au constructeur).
    void installSchedulerCallbacks();
    // --- DSP56001 (Falcon) ---------------------------------------------------------
    int64_t dspEpoch_ = 0;            // date Scheduler du cycle DSP 0 (mise sous tension)
    neost::FalconAudio falconAudio_;  // [t0, t1) de la dernière trame (hors état)
    PsgAdcTap psgTap_;                // Falcon : PSG daté pour l'ADC du codec (dans l'état)
    std::vector<int16_t> micLr_;      // Falcon : enregistrement injecté au micro (hors état)
    uint32_t micRate_ = 0;
    std::vector<int16_t> audioIn_;    // Falcon : enregistrement injecté à « Audio In » (hors état)
    uint32_t audioInRate_ = 0;
    neost::FalconAudio ttAudio_;      // TT : choix du haut-parleur et fenêtre audio (hors état)
    CdAudioRoute cdRoute_ = CdAudioRoute::Line;   // son des lecteurs de CD (hors état)
    void wireCdRoms();                // horloge des lecteurs de CD (ctor, setClocks)
    // Octet de configuration du Falcon dans l'en-tête d'état : coprocesseur (0 aucun,
    // 1 MC68881, 2 MC68882) dans le quartet bas, FalconCpu aux bits 4-5, et 32 MHz
    // au bit 6 pour le 68040 générique.
    uint8_t falconCpuConfig_() const {
        const uint8_t fpu = bus.fpu.present ? (cpu.fpu68881() ? 1 : 2) : 0;
        const uint8_t speed = bus.falcon040() && cpu.falconCpuMhz() == 32 ? 0x40 : 0;
        return uint8_t(fpu | (uint8_t(cpu.falconCpu()) << 4) | speed);
    }
    void wireCrossbar();              // rappels du Crossbar (ctor)
    void armCrossbar(int64_t next);   // Scheduler::XBAR sur l'échéance annoncée
    uint64_t dspCycleAt(int64_t t) const;
    // Cache de dspCycleAt (hors état, fonction pure de u et de la fréquence) : quotient et
    // reste de la dernière date, et inverse de la fréquence pour la dernière division.
    // Appelé à chaque accès du 68030 au port hôte du DSP (des dizaines de milliers de
    // fois par trame quand il l'interroge en boucle).
    mutable int64_t  dspAtHz_ = 0, dspAtU_ = 0, dspAtQ_ = 0, dspAtR_ = 0;
    mutable uint64_t dspAtInv_ = 0;
    void powerOnDsp();                // mise sous tension : RAM effacée, horloge ancrée
    void applyDspReset();             // RESET du DSP = /IOA4 du PSG
    void armDspSlice();               // (dés)arme Scheduler::DSP selon ICR et l'état du DSP
    static void onDspHreq(void* ctx, bool level);
    // Arme le premier événement de chaque source pour la trame courante.
    void scheduleFrameEvents(bool scheduleVbl = true);
    void beginFrame_();
    int64_t rtcSecondCycles_() const;   // seconde du calendrier (cf. Machine.cpp)     // amorce une trame (ancre + événements) — cf. runFrame/stepInstruction
    void finalizeFrame_();  // finalise une trame (rattrapage + décodage lignes + spec512)
    void rollFrameInInstruction_();  // fin de trame franchie en cours d'instruction (blit HOG)
    void runFrameBody_();            // corps de runFrame (sur la coroutine si elle existe)
    void abortParked_();             // abandonne une instruction garée (cf. parkedInInstruction)
    struct SessionConfig {
        std::vector<uint8_t> cart; bool fpu = false, colorMonitor = true; std::string ttBattery;
        // Falcon : DS1287 sur pile, moniteur branché et modèle du coprocesseur.
        std::string falconBattery; Bus::FalconMonitor falconMonitor = Bus::FalconMonitor::Vga;
        bool fpu68881 = false;
    };
    void restartLostSession_(const SessionConfig& keep);   // cf. loadStateBody_
    bool lastLoadReset_ = false;
    bool hostClocksFrozen_ = false;   // freezeHostClocks (hors état)
    bool canLoadNow_();              // faux : garée sans abandon sur place (web, cf. loadState)
    int  rolledFrames_  = 0;  // trames closes en cours d'instruction pendant ce runFrame (hors état)
    int  lastRunFrames_ = 0;  // cf. lastRunFrames() (hors état)
    uint64_t framesDone_ = 0; // trames finalisées depuis la création (débogueur, hors état)
    void serializeState(StateArchive& ar, bool hostFiles = true);
    bool stateFormatOk_(const uint8_t* data, std::size_t n);
    bool stateMatchesSession_(const uint8_t* data, std::size_t n);
    bool loadStateBody_(const uint8_t* data, std::size_t n);   // en-tête déjà validé
    // saveState à la suite de `out` (offsets de l'état comptés depuis sa taille d'entrée) :
    // saveStateWithMedia y écrit l'état intérieur en place, sans le recopier.
    bool appendState_(StateArchive& ar);
    bool appendMediaState_(StateArchive& ar, StateBases bases);
    void finishTosSwitch_(MachineType requested);
    std::size_t cpuSectionBegin_ = 0, cpuSectionEnd_ = 0;  // relevés au dernier save (archHash)
    std::size_t lastStateBytes_ = 0;      // taille du dernier saveState (réserve du suivant, hors état)
    const char* lastSaveReject_ = nullptr;   // dernier contrôle qui a refusé une sauvegarde (hors état)
    std::vector<uint8_t> loadBackup_;     // filet de loadState, capacité réutilisée (hors état)
    uint32_t desktopLineABase_(int width, int height) const;   // cf. Machine.cpp
    bool desktopMouse_(uint32_t& base, int& x, int& y, int& width, int& height) const;
    // Handlers des événements datés vidéo (positions au cycle dans la ligne).
    // Les Timers A/C/D (mode délai) sont datés par le MFP lui-même.
    void onRender();        // décode la scanline (≈ fin Display-Enable, cycle 376)
    void retargetTimerB(bool startOfLine); // AER3 : ancien front servi avant mutation
    // TBI (= DE) pendant le mode pulse du Timer B : un événement à chaque front de DE.
    int64_t timerBEdgeCycle(int line, bool startOfLine);
    // Début (cycle absolu) de la ligne `line` de la trame : grille ligne à ligne du VIDEL sur
    // Falcon (Videl::startLine), sinon grille de la trame décalée des lignes raccourcies.
    int64_t lineStartAt_(int line);
    void retimeVidelLine_();       // Falcon : événements de la ligne qui commence
    void armTbiEdge(int64_t after);
    void onTbiEdge();
    void onTbiPulseMode(bool on);
    bool tbiLevelAt(int64_t now);          // niveau de DE (TBI) à cette date
    int  tbiLine_ = 0;          // ligne du prochain front de TBI
    bool tbiNextHigh_ = false;  // vrai : le prochain front est le début de DE
    void onTimerB();        // Timer B event-count sur DE (position DE-dépendante)
    void onHbl();           // HBL niveau 2 (cycle 508)
    void onVbl();

    // Position (cycle DANS la ligne) du tic Timer B event-count, dérivée du
    // Display-Enable (résolution + 50/60 Hz du Shifter, front début/fin via l'AER du
    // MFP) — cf. Shifter::timerBLinePos / Hatari Video_TimerB_GetDefaultPos.
    int timerBPos() const { return shifter.timerBLinePos(mfp.timerBStartOfLine()); }
    // Position PAR LIGNE (DE réel de la machine Glue — tricks compris), pour le
    // Timer B event-count : cf. Shifter::timerBPosForLine et Machine::onTimerB.
    int timerBPosLine(int line) { return shifter.timerBPosForLine(line, mfp.timerBStartOfLine()); }
    int64_t tbScheduledAt_ = 0;   // échéance PLANIFIÉE du tic Timer B courant (cf. onTimerB)

    void configureBlitterPin(MachineType machine);
    MachineType machineType_ = MachineType::Ste;   // profil matériel (figé au boot)

    int64_t frameStart_ = 0;  // cycle (horloge continue) du début de la trame courante
    uint64_t timeline_ = 0;   // cf. timeline()
    bool    frameStartInit_ = false;  // FIX1 : frameStart_ ancré au VBL THÉORIQUE (avance de
                                      // lpf_*cpl_) après la 1re trame, au lieu de sched.now()
    // Trame RÉSUMABLE (débogueur) : au breakpoint on rend la main SANS finaliser la trame
    // (frameInProgress_ reste vrai) → la reprise/le pas continue la MÊME trame, sans
    // ré-ancrer ni dériver l'horloge. frameEnd_ = cible de fin de trame courante.
    int64_t frameEnd_        = 0;
    bool    frameInProgress_ = false;
    int renderLine_  = 0;     // prochaine scanline à décoder
    int tbLine_      = 0;     // prochaine ligne pour le tic Timer B
    int hblLine_     = 0;     // prochaine ligne pour le HBL niveau 2
    // V2 res-switch (opt-in NEOST_V2) : longueur de ligne VARIABLE. Une impulsion hi-res
    // PRÉCOCE (cyc ≤ 56) raccourcit la ligne à 224 cyc (port Hatari HBL_Pos/nCyclesPerLine,
    // [D] video.c:2249 @ f0736b24) : le HBL est reprogrammé tôt et les lignes SUIVANTES sont décalées de
    // (cpl-224) = lineCarry_. Le HW dérive ainsi la phase du gestionnaire fullscreen.
    int64_t lineCarry_ = 0;   // décalage cumulé (cyc) dû aux lignes raccourcies cette trame
    int     v2ShortLine_ = -1; // dernière ligne déjà raccourcie (évite double-comptage)
    // Falcon : VBL du champ déjà donnée (à VSS, cf. Videl::vblAtLine). Vrai à la fin d'une
    // trame dont la VBL est tombée à VSS : la trame suivante n'en donne pas au repli du
    // compteur vertical. Faux sur ST, STE, TT et trame du VIDEL de repli : VBL au début.
    bool    vblDone_ = false;
    bool    v2_ = false;      // NEOST_V2 actif ?
    // Chantier longueurs de ligne PAR-LIGNE (gated NEOST_LINELEN, port complet
    // HBL_Pos/nCyclesPerLine — cf. setLineGeom dans le ctor + doc maître).
    bool    lineLenOn_  = false;
    int     curLineLen_ = CYCLES_PER_LINE;   // longueur retenue pour la ligne HBL courante
    // frameEnd_ sur la grille RÉELLE : lignes terminées (lineCarry_) + écart de la ligne
    // EN COURS (cpl_ − curLineLen_). À rappeler dès que curLineLen_ change (cf. onHbl).
    void syncFrameEnd_() {
        frameEnd_ = frameStart_ + static_cast<int64_t>(lpf_) * cpl_ - lineCarry_
                  - (cpl_ - curLineLen_);
    }
    // (Le RTC avance en paresseux à la lecture, cf. Rtc::catchUp — plus de compteur ici.)

    // Géométrie de la trame COURANTE (50/60/71 Hz), verrouillée par scheduleFrameEvents
    // depuis Shifter::geometry() juste après beginFrame. Défauts = 50 Hz PAL.
    int cpl_   = CYCLES_PER_LINE;   // cycles par ligne (512/508/224)
    int lpf_   = LINES_PER_FRAME;   // lignes par trame (313/263/501)
    int disp_  = VISIBLE_LINES;     // scanlines affichées = Timer B + rendu (200/400)
    int deEnd_ = DE_END_CYCLE;      // fin Display-Enable dans la ligne (376/372/160)
    // Numéro de la PREMIÈRE scanline affichée (VDE_On : 63/34/34, cf. Shifter::Geometry).
    // L'affichage actif occupe les scanlines [dispStart_, dispStart_+disp_) ; les lignes
    // 0..dispStart_-1 sont la bordure HAUTE, dispStart_+disp_..lpf_-1 la bordure BASSE.
    // Avant, l'affichage commençait à la ligne 0 (pas de bordure haute dans la timeline).
    int dispStart_ = 63;            // VDE_On de la trame courante (verrouillé par scheduleFrameEvents)

    // Positions au cycle DANS la ligne (STF PAL 50 Hz, cf. Hatari video.h).
    static constexpr int DE_END_CYCLE   = 376;   // fin Display-Enable → rendu ligne
    // (Timer B : position dérivée du Display-Enable, cf. timerBPos / Shifter::timerBLinePos.)
    static constexpr int HBL_CYCLE      = 508;   // 512 - 4 (Hbl_Int_Pos_Low_50)

    std::FILE* printerFile_ = nullptr;   // imprimante Centronics : fichier de capture (nul = désactivée)
    std::unique_ptr<EscpPrinter> pagePrinter_;   // FX-80 : feuilles en PNG (nul = débranchée)
    std::string printerPagesDir_;
    std::string printerModel_ = "fx80";
    bool printerPageFailed_ = false;     // une feuille n'a pas pu être écrite
    // Ligne BUSY du port parallèle (GPIP0) selon qu'une imprimante est branchée.
    // [B] Imprimante prête : BUSY bas — Epson ESC/P Reference Manual, 1997, p. PDF 549-550
    //     (impr. A-31 et A-32), interface Centronics commune, pas propre à la FX-80.
    // [B] Sans imprimante, l'entrée reste haute (occupée) : rappel de 1 kΩ au +5 V, Atari ST
    //     Engineering Hardware Specification, 7 janv. 1986, § 5.3, p. PDF 18 (impr. 16), et
    //     schéma 520ST C070231 rév. M, feuille 1, R107.
    // La ligne n'était posée qu'au premier strobe : un système qui la teste AVANT
    // d'émettre (EmuTOS, Bcostat et Bconout sur PRN) attendait sans fin une imprimante
    // pourtant branchée, et rien ne s'imprimait. Reposée après chaque reset du MFP.
    void syncPrinterLine_() {
        mfp.setTaiIsBusy(machineType_ == MachineType::St || machineType_ == MachineType::MegaSt);
        if (mfp.loopback()) return;      // fixture de diagnostic : BUSY suit le port B
        mfp.setBusyLine(printerFile_ != nullptr || pagePrinter_ != nullptr);
    }

    // Coroutine de runFrame (cf. parkedInInstruction). DERNIER membre : détruit le
    // premier, quand tout ce que touche le déroulement d'une instruction garée vit encore.
    std::unique_ptr<EmuFiber> fiber_;
};
