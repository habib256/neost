// =============================================================================
//  YM2149.hpp — PSG (Programmable Sound Generator) de l'Atari ST.
//
//  RÉFÉRENCES. « YM2149 » dans un crochet désigne la fiche YM2149 (Yamaha, catalogue
//  LSI-2121492, sept. 1992), extern/datasheets/YM2149_199209.pdf, sha256
//  a4b946bf525fc1a7c6dec9e7662ce2342d3a3c627f980c7c3b1a396df7e91d20. « Broches § n » renvoie
//  à DESCRIPTION OF PINS, « § (n) » à DESCRIPTION OF FUNCTIONS § 1 (Register Array), « § 2 » à
//  son D-A Convertor. La page 8 est mal numérisée : lue sur l'image, pas sur le texte extrait.
//
//  [B] YM2149 p. 1 et p. 4 : 3 voies carrées + bruit + enveloppe, pilotés par 16 registres ;
//  brochage compatible AY-3-8910.
//  [D] psg.c:103-104 @ f0736b24 : l'accès CPU se fait en 2 temps via $FF8800 (sélection
//  registre) puis $FF8802 (donnée). Horloge du PSG : cf. CLOCK_HZ et ym250Hz().
//
//  Synthèse : la classe produit directement des échantillons (synthesize) que
//  le backend miniaudio tire depuis le thread audio. Le mixage des 3 voies passe
//  par la table DAC non linéaire de dacTable() ([B] schéma 1040ST C070787
//  rév. C, f. 1 : ANALOG A, B et C reliées, R8 1 kΩ à la masse), suivie des
//  filtres de sortie du ST (passe-haut anti-DC + passe-bas selon la machine, cf.
//  setStfLowPass). Ton et bruit sont combinés par ET logique (porte), pas en somme
//  ([D] sound.c:1100-1111 @ f0736b24 ; [B] YM2149 § (3) p. 6 écrit « combined » sans nommer
//  l'opération).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>
#include <array>
#include <functional>
#include <vector>
#include "core/Pacing.hpp"
#include "util/Unknowns.hpp"   // NEOST_F : passages dans les chemins [F]
#include "core/StateArchive.hpp"

class YM2149 {
public:
    // Horloge nominale du PSG sur Atari ST : 2 MHz, constante que rien ne lit (fréquence
    // réelle : cf. ym250Hz()). [B] Schéma 1040ST C070787 rév. C, f. 1 : CLOCK = net « 2MHZ »,
    // broche SEL non dessinée.
    // [B] YM2149 Broches § 5 p. 3 : SEL a un pull-up, et SEL haut prend l'horloge d'entrée
    // comme horloge maître, sans la diviser.
    // [B] YM2149 § (1) p. 5 : la fréquence d'une voie vaut fMaster / (16·TP).
    static constexpr double CLOCK_HZ = 2'000'000.0;

    // Grille interne du générateur (pas de ton, de bruit et d'enveloppe) : cf. le long
    // commentaire « Cadence du compteur YM » plus bas. Falcon030 : CLK2 = 2,000 MHz, d'où
    // 250 000 pas par seconde ; STE et Mega STE : CLK2 = SCLK / 4 ; ST, Mega ST et TT : bus ÷ 32.
    static constexpr int kFalconClk2Hz = 2'000'000;
    static constexpr int kFalconYm250Hz = kFalconClk2Hz / 8;
    static constexpr int kSteSclkHz = 8'010'613;
    static constexpr int kSteClk2Hz = kSteSclkHz / 4;
    void setClk2Hz(int hz) { clk2Hz_ = hz; }       // 0 : CLK2 suit le quartz de la machine
    int ym250Hz() const { return clk2Hz_ ? clk2Hz_ / 8 : int(neost::pacing::busHzExact() / 32); }

    // --- Interface MMIO (appelée par le Bus) --------------------------------
    uint8_t read8(uint32_t addr) {
        // Décodage partiel du PSG sur le ST ([D] psg.c:108-109 @ f0736b24 : seuls les bits 0 et 1
        // de l'adresse comptent) : $FF8801/03 sont des lectures « void » → 0xFF
        // ([D] psg.c:529-535 @ f0736b24). $FF8800 renvoie le registre sélectionné.
        // ⚠ [D] psg.c:104,529-535 @ f0736b24 : $FF8802 lu renvoie 0xFF. [B] YM2149 Table 2 p. 3 : le
        // mode Read exige BC1 = 1, et hors de ce mode DA passe en haute impédance (Broches § 6 p. 3) ;
        // [B] BC1 ne monte que pour A1 = 0 : schéma 1040ST C070787 rév. C, f. 1 (U32, BC1 = ¬(/SNDCS + A1)) ;
        // sur STE, netlist ST-4081 rév. A, f. 3 (P3017 → SNDCS). Ici $FF8802 relit le registre pour
        // les RMW des cartouches de diagnostic (bclr/bset port A R14) : écart non corrigé, choix
        // délibéré NeoST, cf. docs/IMPLEMENTED.md « $FF8802 relisible ».
        // Sélecteur ≥16 → 0xFF : [D] psg.c:286-287 @ f0736b24 ; [B] YM2149 p. 5 : bus en haute
        // impédance quand l'adresse haute diffère.
        switch (addr & 3) {
            case 1: case 3: return 0xFF;
            case 0:        // $FF8800 : registre de DONNÉE relu via le READ-LATCH ([D] psg.c:283-317 @ f0736b24)
                // [D] psg.c:60-64,260-264,344-346 @ f0736b24 : $FF8800 relit la valeur masquée du
                // registre au moment du choix ($FF8800 write), MAIS la valeur NON masquée après une
                // écriture donnée ($FF8802) — d'où le latch séparé de regs_[] (qui, lui, est masqué).
                // [F] [B] YM2149 Broches § 6 p. 4 dit seulement que le mode Read sort le contenu du
                // registre adressé, sans parler des bits « Not used » ni d'un latch. [A] déduit : D. Curran (Tynemouth
                // Software, 8 janv. 2023), YM2149F sur carte RC2014 : R1 relit 31 juste après l'écriture de 31, mais 15
                // après 255 et une resélection ; un AY-3-8910 relit 15. Tranché sur ST par : $FF dans R1, relu aussitôt.
                if (selected_ < 16 && regReadData_ != regs_[selected_]) NEOST_F("ym.read_latch_unmasked");
                if ((selected_ == 14 || selected_ == 15) && portReadHook_) {
                    // Lignes d'E/S tirées de l'extérieur (adaptateur joystick parallèle).
                    uint8_t v = regReadData_;
                    portReadHook_(selected_, v);
                    return v;
                }
                return (selected_ < 16) ? regReadData_ : uint8_t(0xFF);
            default:       // $FF8802 : relecture du registre (⚠ déviation diagnostic NeoST, cf. en tête de read8)
                return (selected_ < 16) ? regs_[selected_] : uint8_t(0xFF);
        }
    }
    void write8(uint32_t addr, uint8_t v) {
        switch (addr & 3) {
            case 0:                                       // $FF8800 : choix du registre (8 bits NON masqués, [D] psg.c:258 @ f0736b24)
                selected_ = v;
                // [B] YM2149 Broches § 1 p. 3 et p. 5 : DA3-DA0 adressent le registre, DA7-DA4 sont une
                // adresse haute qui doit valoir 0000, sinon le bus DA passe en haute impédance.
                // [B] Écriture ignorée après une adresse refusée : General Instrument, « AY-3-8910/8912 PSG Data Manual »,
                // février 1979, § 2.1.1 (sha256 1a563c12…) : seule une adresse haute valide verrouille le registre ; sinon les
                // tampons du bus restent en haute impédance. C'est la fiche du modèle dont le YM2149 reprend le brochage.
                // Au changement de sélecteur, $FF8800 relira la valeur (masquée) du registre choisi,
                // ou 0xFF si sélecteur invalide ([D] psg.c:260-266 @ f0736b24).
                regReadData_ = (selected_ < 16) ? regs_[selected_] : uint8_t(0xFF);
                break;
            case 2: {                                     // $FF8802 : écriture donnée
                if (selected_ >= 16) break;  // registre invalide (≥16) → écriture ignorée ([D] psg.c:337-339 @ f0736b24)
                regReadData_ = v;                         // read-latch : valeur NON masquée ([D] psg.c:346 @ f0736b24)
                // Masque les bits inutilisés À L'ÉCRITURE ([D] psg.c:354-361 @ f0736b24) → la relecture
                // renvoie la valeur masquée.
                // [B] YM2149 Table 3 p. 5, § (1)-(2) p. 6, § (4) à (6) p. 7 : tons grossiers A/B/C (R1/3/5)
                // et forme d'enveloppe (R13) sur 4 bits ; ampli A/B/C (R8/9/10 : M + L3-L0) et bruit (R6)
                // sur 5 bits. Ports A/B (R14/15, I/O) et autres registres : 8 bits intacts. La fiche
                // marque ces bits « Not used » sans dire ce qu'on y relit.
                if      (selected_ == 1 || selected_ == 3 || selected_ == 5 || selected_ == 13) v &= 0x0F;
                else if (selected_ == 6 || selected_ == 8 || selected_ == 9 || selected_ == 10) v &= 0x1F;
                regs_[selected_] = v;                     // valeur visible CPU (relue par read8)
                if (selected_ == 13) ++shapeWrites_;
                if (selected_ < 14 && regWriteHook_) regWriteHook_(selected_, v);
                // Mode PUSH (horloge câblée par le frontend) : on HORODATE l'écriture des
                // registres sonores (0-13) au cycle CPU dans la trame, pour la rejouer au
                // bon instant lors de la synthèse (cf. synthesizeFrame). C'est ce qui capture
                // les modulations sous-buffer (digidrums, sync-buzzer). Le réarmement R13 est
                // alors géré par le rejeu, PAS ici. Mode LEGACY (pas d'horloge câblée) :
                // on réarme l'enveloppe tout de suite et synthesize lit regs_ en direct.
                if (cycleClock_) {
                    if (selected_ < 14 || (selected_ == 15 && portBDac_))
                        events_.push_back({ uint32_t(cycleClock_()), selected_, v });
                } else if (selected_ == 13) {
                    envReload_ = true;
                }
                // R14 = port A (I/O). [D] psg.c:93-99 @ f0736b24 : pilote sélection lecteur/face, strobe
                // Centronics, et les sorties RS232 RTS (bit3)/DTR (bit4). Notifie l'abonné éventuel.
                // ⚠ L'écriture atteint les lignes quel que soit R7, contre la fiche : [B] YM2149 § (3) p. 6, R7 bit 6 = 0
                // met le port A en entrée, et Broches § 8 p. 4, des résistances de rappel tiennent alors les lignes
                // hautes. Un logiciel écrit pour le fer dit le contraire : what.if.game (Sync, Silly Venture 2022,
                // « does not run in any emulators ») met R7 à 0, puis choisit ses lecteurs par R14 et charge.
                // Avec la règle de la fiche, elle attend le lecteur sans fin (essai du 2026-12-26, étalon whatifgame).
                // [D] Hatari psg.c:370-420 @ f0736b24 ignore R7 aussi. [F] Mécanisme électrique inconnu : tranché
                // par la tension d'IOA1 sur un vrai ST, R7 = 0 et R14 = $FD.
                if (selected_ == 14) {
                    // Strobe Centronics (bit5) : un FRONT DESCENDANT envoie l'octet du port B
                    // (R15) à l'imprimante (port de [D] psg.c:382-397 @ f0736b24 : test LastStrobe → 0). Sans
                    // imprimante câblée (printerSink_ nul) : simple suivi du front, no-op.
                    const bool strobe = v & 0x20;
                    if (lastStrobe_ && !strobe && printerSink_) printerSink_(regs_[15]);
                    lastStrobe_ = strobe;
                    notifyPortA();
                }
                // R15 = port B = données du port parallèle ([D] psg.c:85-92 @ f0736b24). Abonné éventuel
                // (fixture de bouclage parallèle→BUSY/joystick du diagnostic).
                if (selected_ == 15 && portBsink_) portBsink_(v);
                break;
            }
            default: break;
        }
    }

    // Abonné aux écritures du port A (R14) : reçoit la valeur écrite. Sert à câbler
    // les sorties RS232 RTS (bit3)/DTR (bit4) ([D] psg.c:96-97 @ f0736b24) sur les entrées de contrôle du MFP via
    // un connecteur de bouclage (cf. Machine).
    void setPortASink(std::function<void(uint8_t)> s) { portAsink_ = std::move(s); }
    void notifyPortA() {
        if (portAsink_) portAsink_(portALines());
        if (portALineSink_) portALineSink_(portALines());
    }
    void setPortBSink(std::function<void(uint8_t)> s) { portBsink_ = std::move(s); }
    // Lecture de R14/R15 par $FF8800 : un appareil branché sur les ports peut y imposer
    // ses lignes (cf. Machine::parallelPortRead). Sans effet tant qu'il n'y touche pas.
    void setPortReadHook(std::function<void(uint8_t, uint8_t&)> h) { portReadHook_ = std::move(h); }
    // Lignes du port A vues d'un appareil EXTERNE (modem sur la prise RS-232) : chaque
    // écriture de R14, et $FF au reset — lignes au repos, cf. reset(). Distinct de
    // portAsink_, que le reset ne notifie pas (lecteur, bouclage, adaptateurs : inchangés).
    void setPortALineSink(std::function<void(uint8_t)> s) { portALineSink_ = std::move(s); }
    // Niveau des broches IOA : le registre, même avec R7 bit 6 à 0 (cf. write8).
    uint8_t portALines() const { return regs_[14]; }
    // Abonné « imprimante Centronics » : reçoit l'octet du port B sur chaque FRONT DESCENDANT
    // du strobe (R14 bit5), cf. write8. Optionnel. [D] psg.c:372-385 @ f0736b24, qu'Hatari qualifie
    // lui-même de « prelimary dirty hack » : l'instant réel de prise de l'octet n'est pas établi.
    void setPrinterSink(std::function<void(uint8_t)> s) { printerSink_ = std::move(s); }

    // Reset matériel du PSG. [B] YM2149 Broches § 3 p. 3 : le contenu de tous les registres revient
    // à 0 → volumes 0 = SILENCE immédiat ([B] § (4) p. 7, Fig. 1 p. 8 : niveau minimal). Ton et bruit
    // restent validés par R7 = 0, mais à niveau nul. Réarme l'état de synthèse.
    // [F] La fiche ne dit rien des compteurs internes ni du LFSR au reset ; le code les remet à zéro
    // (LFSR à 1 : [D] sound.c:948-957 @ f0736b24 ; puce voisine, même effet : [D] netlist de l'AY-3-8910,
    // lvd2 et deathsoft @ cf8d14db, ay_model.v:614-652). Tranché par : une capture de la sortie après RESET.
    // Indispensable pour que le son ne PERSISTE PAS après un reset (soft/hard, [D] reset.c:109 @ f0736b24) :
    // un YM2149 laissé en tonalité continue de « biper » sinon (cf. retour utilisateur).
    // regs_ est lu par le thread audio ; le mettre à 0 le rend silencieux aussitôt.
    void reset() {
        regs_.fill(0);
        // [B] YM2149 Broches § 3 p. 3 et [D] psg.c:222 @ f0736b24 : R7 vaut zéro comme les autres
        // registres sonores ([D] MAME ay8910.cpp:1321-1322 @ ce391499d37d, ay8910_reset_ym, de même). Les
        // volumes R8–R10 à zéro assurent le silence sans altérer le registre mixeur visible
        // par le processeur.
        // ⚠ [B] YM2149 Broches § 3 p. 3 : R14 revient à 0 lui aussi. Le $FF ci-dessous représente les lignes au repos,
        // tenues hautes par les rappels (Broches § 8 p. 4), pas le registre : écart gardé, faute de savoir
        // comment les broches suivent R7 (cf. write8). R15, ici à 0, a les mêmes rappels.
        regs_[14]   = 0xFF;     // aucun lecteur choisi, comme [D] psg.c:223 @ f0736b24
        selected_   = 0;
        tonePer_.fill(0); toneCnt_.fill(0); toneVal_.fill(0);
        noisePer_ = noiseCnt_ = 0; noiseVal_ = 0;
        envPer_ = envCnt_ = 0; envPos_ = 0; envShape_ = 0;
        mixerT_.fill(0); mixerN_.fill(0);
        envMask3_ = vol3_ = 0;
        rndLfsr_ = 1; freqDiv2_ = 0;
        buf250_.fill(0.0f); buf250Wr_ = buf250Rd_ = 0;
        resampleFracN_ = 0;
        envReload_  = false;
        regReadData_ = 0;        // read-latch remis à 0 ([D] psg.c:221 @ f0736b24)
        lastStrobe_  = false;    // strobe Centronics au repos ([D] psg.c:229 @ f0736b24) — pas de transfert parasite au boot
        lpf250X1_ = lpf250Y0_ = 0.0f;
        hpfX1_ = hpfY0_ = 0.0;
        updateFromRegs(regs_.data());
        audioRegs_ = regs_;               // resynchronise l'ombre audio (rejeu) sur les registres
        events_.clear();                  // jette les écritures horodatées en attente
        // Les lignes repassent au repos ($FF) : un appareil branché sur la prise RS-232 voit
        // DTR et RTS retomber ([B] YM2149 Broches § 8 p. 4, pull-ups, cf. ci-dessus).
        if (portALineSink_) portALineSink_(portALines());
    }

    // Branche l'horloge frame-relative (cycles CPU depuis le début de la trame), posée
    // par le frontend qui utilise le modèle « push » (cf. synthesizeFrame). Tant qu'elle
    // n'est PAS posée, aucun événement n'est enregistré et la synthèse reste l'ancienne
    // (synthesize, lecture directe des registres) — ce qui APLATIT les digidrums.
    // ⚠ Les QUATRE frontends livrés la posent : GUI (AppInit.cpp), headless
    // (main_headless.cpp), WASM (main_web.cpp) et Android (main_android.cpp). Le
    // commentaire disait le contraire pour le headless et le WASM, et c'était FAUX
    // depuis leur passage au push — de quoi lancer un diagnostic « digidrums aplatis »
    // droit sur une piste morte. Mode legacy = aucun frontend livré aujourd'hui.
    void setCycleClock(std::function<int64_t()> c, std::function<int64_t()> origin = {}) {
        frameClock_ = std::move(origin);
        cycleClock_ = std::move(c);
        events_.reserve(8192);            // évite les réallocations dans write8 (chemin chaud)
    }

    // Jette les événements de la trame sans synthétiser (frontend audio non démarré) :
    // resynchronise l'ombre audio pour ne pas dériver, et borne la mémoire.
    void clearEvents() {
        // Une écriture de R13 jetée redéclenche quand même l'enveloppe : sans cela la
        // note suivante sortait sans redémarrage (pas-à-pas du débogueur).
        for (const RegEvent& e : events_)
            if (e.reg == 13) envReload_ = true;
        audioRegs_ = regs_;
        events_.clear();
    }

    // Synthèse d'UNE trame en mode « push » : rejoue les écritures de registres
    // horodatées à leur position exacte (cycle → échantillon via frameCycles), en
    // synthétisant par segments entre deux écritures. `frameCycles` = durée de la
    // trame en cycles CPU. Vide les événements à la fin.
    void synthesizeFrame(float* out, uint32_t frames, uint32_t sampleRate, int64_t frameCycles);

    // Échelle de sortie selon la machine : 0.5 sur STE/Mega STE, 1.0 sur ST/Mega ST (pas de son DMA).
    // [D] sound.c:782-786 @ f0736b24 : `YM_OUTPUT_LEVEL>>1`, « to avoid overflow with DMA sound », soit
    // une marge de mixage d'émulateur, pas la description d'un mixeur.
    // [B] Schéma STE C300780-001 rév. A, f. 5 : au sommateur U507, le YM entre par 1,8 kΩ (gain 5,6)
    // et le DMA par 10 kΩ (gain 1) ; YM2149 p. 9 : 0,96 à 1,35 Vcc par voie sous 1 kΩ. Déduit :
    // DMA/YM entre 0,55 et 0,77 pour UNE voie. Le ¾ d'Hatari, lui, porte sur trois : NeoST suit le schéma, cf. kDmaGain.
    // [F] Le rapport réel à trois voies n'est pas établi. Tranché par : une capture de la sortie
    // d'un STE, YM et DMA à pleine échelle. Posée par `Machine` selon le type machine ;
    // NON remise à zéro par reset() (c'est une propriété figée du matériel, pas de l'état).
    void setOutputScale(float s) { outScale_ = s; }
    // STE : bypass du HPF interne — le mix YM+DMA est filtré en aval (DmaSound, [D] sound.c:1729-1737 @ f0736b24).
    void setHpfBypass(bool b) { hpfBypass_ = b; }
    // DAC 8 bits sur le port parallèle (Pro Sound Designer, cf. io/PortDevices.hpp) :
    // les écritures de R15 sont horodatées et rejouées comme un niveau continu ajouté
    // à la voie YM. [F] Échelle non signée, 0 à 255 : déduite de sorties TTL, sans schéma du boîtier (tranché par lui), ici comme dans
    // io/PortDevices.hpp. Le HPF aval ôte la composante continue.
    void setPortBDac(bool on, bool fromLoad = false) {
        const bool wasOn = portBDac_;
        portBDac_ = on;
        // Au chargement, R15 avant rejeu et l'historique du filtre viennent de l'état.
        // Un changement de connecteur en cours de session amorce le filtre au niveau courant.
        if (fromLoad || (on && wasOn)) return;
        audioRegs_[15] = regs_[15];
        // Bloc DC PROPRE au DAC, amorcé au branchement : entrée précédente = niveau courant,
        // SORTIE précédente = 0. Avec y[n] = x[n] − x[n−1] + p·y[n−1], un niveau constant sort
        // alors à 0 dès le 1er échantillon. L'ancien amorçage y = x sortait p·x ≈ x : le clic
        // plein niveau (R15 = 0 ou $FF) que ce bloc devait justement éviter.
        dacHpX1_ = on ? dacRaw(audioRegs_[15]) : 0.0f;
        dacHpY0_ = 0.0f;
    }
    bool portBDac() const { return portBDac_; }
    void setPortBDacGain(float g) { dacGain_ = g; }   // fader page Sound (1 = neutre)

    // Choix du filtre de sortie selon la machine (port Hatari [D] sound.c:1945-1952 @ f0736b24) :
    //  • STF/Mega ST  → LowPassFilter (condensateur C10, [D] sound.c:419,432-452 @ f0736b24, d'après
    //    le schéma STF de déc. 1986 qu'Hatari cite : filtre LES DEUX fronts),
    //  • STE → étage sommateur U507, cf. applySteLowPass250.
    //  • Mega STE/TT → PWMaliasFilter (front montant passe-tout, [D] sound.c:468-494 @ f0736b24 :
    //    anti-repliement d'émulateur).
    // Hatari retient PWMaliasFilter sous 40 kHz de sortie ([D] sound.c:1948 @ f0736b24), pas NeoST.
    // Le STF doit utiliser le passe-bas C10, sinon le contenu HF des carrés se replie
    // (aliasing) au rééchantillonnage → « bruit blanc » audible (ex. Super Hang-On).
    // Propriété figée du matériel : NON remise à zéro par reset().
    void setSteLowPass(bool b) { useSteLpf_ = b; }
    void setStfLowPass(bool b) { useStfLpf_ = b; }

    // --- Synthèse (appelée par le thread audio miniaudio) -------------------
    // Remplit `out` (mono, float -1..+1) à la fréquence sampleRate.
    void synthesize(float* out, uint32_t frames, uint32_t sampleRate);

    // Compteur d’observation hors état émulé. Même une réécriture identique relance R13.
    uint64_t shapeWrites() const { return shapeWrites_; }

    // Registres bruts exposés au débogueur.
    std::array<uint8_t, 16> regs_{};
    uint8_t selected_ = 0;

    // Écriture de registre horodatée (cycle CPU dans la trame). Rejouée par
    // synthesizeFrame pour appliquer la modulation au bon instant (digidrums…).
    struct RegEvent { uint32_t cycle; uint8_t reg; uint8_t val; };

    // Sérialisation save-state SYMÉTRIQUE (save et load par le même code, cf.
    // StateArchive). Transfère chaque champ d'état d'exécution UNE fois. Les membres
    // de configuration/câblage (std::function : horloge, sinks) sont exclus : ils sont
    // reposés par le frontend au chargement, pas par l'état.
    void serialize(StateArchive& ar) {
        // Registres CPU + sélecteur
        ar(regs_);
        ar(selected_);
        // Générateurs de ton / bruit / enveloppe
        ar(tonePer_); ar(toneCnt_); ar(toneVal_);
        ar(noisePer_); ar(noiseCnt_); ar(noiseVal_);
        ar(envPer_); ar(envCnt_); ar(envPos_); ar(envShape_);
        ar.check(envPos_ < 96);     // indexe envW[..][96] ; le repli -=64 ne rattrape pas une valeur folle
        ar.check(envShape_ >= 0 && envShape_ < 16);   // indexe envW[16] avec la valeur BRUTE
        ar(mixerT_); ar(mixerN_);
        ar(envMask3_); ar(vol3_);
        ar(rndLfsr_); ar(freqDiv2_);
        // Moteur 250 kHz + rééchantillonnage
        ar(buf250_);
        ar(buf250Wr_); ar(buf250Rd_);
        // Le PREMIER accès de chaque fonction indexe buf250_ avec la valeur BRUTE (le
        // masque n'est appliqué qu'à l'incrément) : un état forgé passant le CRC
        // écrirait hors du std::array dès la trame audio suivante.
        ar.check(buf250Wr_ >= 0 && buf250Wr_ < YM_BUF_250_SIZE);
        ar.check(buf250Rd_ >= 0 && buf250Rd_ < YM_BUF_250_SIZE);
        ar(resampleFracN_);
        ar(envReload_);
        // Filtres de sortie + propriétés machine
        ar(lpf250X1_); ar(lpf250Y0_);
        ar(hpfX1_); ar(hpfY0_);
        ar(useStfLpf_);
        ar(outScale_);
        // Modèle push horodaté — RegEvent a du padding interne → champ par champ
        // (objVec), cf. StateArchive.
        ar(audioRegs_);
        ar.objVec(events_, 6, [](StateArchive& a, RegEvent& e) {
            a(e.cycle); a(e.reg); a(e.val);
            // Domaine EXACT de write8 : 0-13, PLUS R15 quand le DAC Pro Sound est
            // branché (cf. le push conditionnel plus haut). La garde était restée à
            // « < 14 » quand le DAC a élargi la borne côté écriture : un save-state
            // parfaitement légitime, pris avec une écriture R15 encore en file, était
            // alors REFUSÉ au chargement. R14 (port A) n'est jamais empilé.
            a.check(e.reg < 14 || e.reg == 15,
                    "YM2149::events_ : registre hors du domaine de write8 (0-13, ou 15 sous DAC Pro Sound)");
        });
        // Latches MMIO
        ar(regReadData_);
        ar(lastStrobe_);
    }

    void serializePortBDac(StateArchive& ar, bool hasFilterHistory) {
        if (hasFilterHistory) {
            ar(dacHpX1_);
            ar(dacHpY0_);
            ar.check(dacHpX1_ >= -0.5f && dacHpX1_ <= 0.5f);
            ar.check(dacHpY0_ >= -1.0f && dacHpY0_ <= 1.0f);
        } else if (ar.loading()) {
            // Les anciens états reprennent au niveau maintenu avant les écritures en file.
            dacHpX1_ = dacRaw(audioRegs_[15]);
            dacHpY0_ = 0.0f;
        }
    }

    // --- Sonde d'émulation (instance séparée, thread d'émulation seul) ----------
    // Le Falcon numérise le PSG par l'ADC du codec PENDANT l'émulation (enregistrement
    // par le DMA, traitement par le DSP) : il faut sa sortie datée, que la synthèse de
    // rendu (thread audio, buf250_) ne donne pas. Une seconde instance, alimentée des
    // mêmes écritures, sert de sonde (cf. core/PsgAdcTap.hpp). Mode legacy : pas
    // d'horloge de cycles, write8 met regs_ à jour, tapApplyRegs() pose l'état dérivé.
    void tapApplyRegs();
    // Avance de `n` pas 250 kHz ; rend la somme des niveaux du DAC (table normalisée,
    // sans filtre de sortie).
    double tapRaw(int n);
    // État du générateur seul (sans buf250_ ni filtres de rendu) : ce que la sonde
    // porte dans un état sauvegardé.
    void serializeGenerator(StateArchive& ar) {
        ar(regs_); ar(selected_);
        ar(tonePer_); ar(toneCnt_); ar(toneVal_);
        ar(noisePer_); ar(noiseCnt_); ar(noiseVal_);
        ar(envPer_); ar(envCnt_); ar(envPos_); ar(envShape_);
        ar.check(envPos_ < 96 && envShape_ >= 0 && envShape_ < 16, "YM2149 tap: envelope");
        ar(mixerT_); ar(mixerN_); ar(envMask3_); ar(vol3_);
        ar(rndLfsr_); ar(freqDiv2_); ar(envReload_); ar(regReadData_);
    }
    // Rappel sur chaque écriture d'un registre sonore (R0-R13), valeur masquée, après
    // la mise à jour de regs_ : la machine Falcon y alimente sa sonde. Non sérialisé.
    void setRegWriteHook(std::function<void(uint8_t reg, uint8_t v)> h) { regWriteHook_ = std::move(h); }

private:
    uint64_t shapeWrites_ = 0;
    std::function<void(uint8_t, uint8_t)> regWriteHook_;
    // Synthétise un BLOC de `frames` échantillons depuis la source de registres `r`
    // (16 octets). Mutualisé entre synthesize (legacy, r=regs_) et synthesizeFrame
    // (push, r=audioRegs_, appelé par segments entre deux écritures rejouées).
    void synthBlock(const uint8_t* r, float* out, uint32_t frames, uint32_t sampleRate);
    void applyRegs(const uint8_t* r);      // état dérivé + rechargement d'enveloppe
    void renderHost(float* out, uint32_t frames, uint32_t sampleRate,
                    float dacLevel, int64_t frameCycles = 0, uint32_t ticks = 0);

    // Met à jour périodes/mixeurs/volumes depuis les registres (port Sound_WriteReg).
    void updateFromRegs(const uint8_t* r);
    // Génère `n` échantillons internes à 250 kHz (YM2149_DoSamples_250).
    void doSamples250(int n);
    // Un pas 250 kHz du générateur ; rend l'index du DAC (3 voies × 5 bits).
    uint16_t tick250();
    // Assure assez d'échantillons 250 kHz pour le prochain resample (marge Hatari).
    void ensureMargin(uint32_t sampleRate);
    // Rééchantillonnage pondéré N (YM2149_Next_Resample_Weighted_Average_N).
    float nextResampleWeightedN(uint32_t intervalFract);
    // Passe-bas PWM appliqué à 250 kHz (PWMaliasFilter, [D] sound.c:481 @ f0736b24).
    float applySteLowPass250(float x0);
    float applyPwm250(float x0);
    // Passe-bas C10 du STF (LowPassFilter, [D] sound.c:453 @ f0736b24) : filtre les DEUX fronts.
    float applyLpfStf250(float x0);
    // Table des 16 formes d'enveloppe (YmEnvWaves, construite une fois). [B] YM2149 Table 4 p. 8.
    static const std::array<std::array<uint16_t, 96>, 16>& envWaves();

    // Table de conversion DAC 32×32×32 → échantillon float : mesurée par défaut, modèle de circuit
    // Hatari en option ([D] sound.c:505,617 @ f0736b24, cf. .cpp). Index = (idxC<<10)|(idxB<<5)|idxA,
    // valeurs déjà normalisées (+ gain de compensation). Construite une seule fois.
    static const std::array<float, 32768>& dacTable();

    // Conversion volume fixe 4 bits → index 5 bits dans le DAC ([D] sound.c:205-208 @ f0736b24) :
    // volume5 = volume4*2+1, sauf 0 et 1 qui restent 0 et 1 → [0,15] mappé sur [0,31].
    // ⚠ [B] YM2149 § 2 Fig. 1 p. 8 : écart non corrigé sur L1 et L0, détaillé dans le .cpp.
    static const std::array<uint8_t, 16> kVolume4to5;

    // Moteur interne 250 kHz (YM2149_DoSamples_250, port de [D] sound.c:1024 @ f0736b24).
    static constexpr int   YM_BUF_250_SIZE = 32768;
    static constexpr int   YM_BUF_250_MASK = YM_BUF_250_SIZE - 1;
    // Cadence du compteur YM = MCLK 32084988 ÷ 2 ÷ 2 ÷ 4 ÷ 8 = 250 663 Hz
    // ([D] clocks_timings.c:137,143,190-200,211 @ f0736b24 et sound.c:234-235 @ f0736b24 : MÊME MCLK PAL
    // sur ST et STE).
    // [B] YM2149 § (1) p. 5 et § (5) p. 7 : 16·TP pour une période de ton, 256·EP pour 32 pas
    // d'enveloppe, soit une bascule ou un pas tous les 8 coups de fMaster, d'où le ÷ 8.
    // [B] ST et Mega ST : le YM suit le quartz de la machine. Le GLUE divise le 8 MHz du processeur et sort le 2 MHz
    // (br. 54) qui entre dans CLK du 2149 (br. 22) : Mega 2 / Mega 4 Field Service Manual rév. A, p. 2.2 et fig. 16
    // (p. PDF 31, sha256 5be8f5f8…) ; 520/1040 STF Field Service Manual, p. 2.2 et p. PDF 20 (sha256 571a9f50…). Un ST NTSC
    // (32,0424 MHz, schéma 1040ST C070787 rév. C, f. 3) joue donc 2,3 cents plus bas qu'un PAL. Écart avec
    // [D] Hatari, clocks_timings.c:178 @ f0736b24, qui garde le quartz PAL. Sur STE le YM n'en dépend pas (ci-dessous).
    // L'ancien 250 000 rond jouait ~4,6 cents trop bas sur toutes les machines.
    // Le quartz se choisit désormais en option (neost::pacing::Quartz) : la grille suit
    // l'horloge bus exacte (mclk/4) ÷ 32 — 250 663 au défaut, 250 331 à 32,0424 MHz, 251 686 à
    // 32,215905 MHz. Le YM reste ainsi à 32 cycles bus par pas, quel que soit le quartz.
    // ⚠ [B] Schéma STE C300780-001 rév. A (3 oct. 1989, SHA-256 408a1394…), f. 3 : CLK2 sort des
    // bascules U304A/U304B, qui divisent par 4 SCLK, l'oscillateur U303 de 8,010613 MHz ; f. 2 : CLK2
    // cadence le YM U202. La grille du STE est donc SCLK ÷ 32 = 250 331 Hz, en PAL comme en NTSC
    // ([D] Hatari de même, clocks_timings.c:222-223,243 @ f0736b24) : kSteClk2Hz. Jusqu'au 2026-12-26,
    // NeoST suivait le bus, 250 663 Hz en PAL, soit +2,3 cents.
    // [B] Mega STE : son oscillateur U408 donne 16,021226 MHz, le double de SCLK (schéma rév. 2 f. 4). CLK2 sort du
    // PAL U407 (C301909-001), CLK16 ÷ 8 : équations d'Atari, CLKCTL16.DOC (archive.org, atari-hq-archive-1, sha256 5c387199…).
    // Falcon030 : grille propre, 250 000 Hz, indépendante du quartz vidéo.
    // [B] Atari Falcon030 Service Guide C303062-001 (1ᵉʳ oct. 1992), SHA-256 05c2d222…,
    //     schéma C303007-001 rév. L du 8/06/93 — f. 3 (p. PDF 157) : CLK (br. 19) du YM-3439
    //     U17 = CLK2 ; f. 7 (p. 161) : CLK2 = br. 113 du SDMA U36 (ferrite L70), dont CLK32I
    //     (br. 104) = DSP_32M, l'oscillateur U37 « 32MHZ » (f. 14, p. 168). § 2.1.6, tableau
    //     du SDMA (p. 24 imprimée, p. PDF 30, lu sur l'image ; l'OCR l'a perdu) : « 113 CLK2
    //     Output Free running 32 Mhz clock divided by 16 ».
    // Déduction : CLK2 = 32 000 000 / 16 = 2,000 MHz, grille 250 000 Hz (÷ 8 ci-dessus),
    // indépendante du quartz vidéo ; le bus ÷ 32 (250 663 Hz en PAL) jouait +4,6 cents trop haut.
    // [D] Hatari clocks_timings.c:334-354 @ 36a8acf0 : YM_Freq = CLK2 = DSP_Freq / 16, DSP_Freq
    //     pris sur le quartz vidéo : 2,005 MHz, grille 250 663 Hz (sound.c:235-236) : écart
    //     voulu (docs/HATARI_DIVERGENCES.md, FS13).
    // [B] Même f. 3, relue à 300 ppp : SEL (br. 23) du YM-3439 n'a aucun net, comme TEST (br. 37).
    // [B] Yamaha, YM3439 SSGC (1991.06), p. 3 et 9 : /SEL a un rappel interne au niveau haut (60 à 600 kΩ) ;
    //     broche en l'air, donc pas de division par deux.
    // (kFalconClk2Hz, setClk2Hz et ym250Hz sont déclarés dans la partie publique.)
    static constexpr uint32_t YM_SQUARE_UP = 0x1f;
    int  clk2Hz_ = 0;                 // CLK2 indépendant du quartz vidéo, 0 = bus ÷ 4 (configuration, hors état)

    std::array<uint16_t, 3> tonePer_{}, toneCnt_{};
    std::array<uint16_t, 3> toneVal_{};
    uint16_t noisePer_ = 0, noiseCnt_ = 0;
    uint32_t noiseVal_ = 0;
    uint16_t envPer_ = 0, envCnt_ = 0;
    uint32_t envPos_ = 0;
    int      envShape_ = 0;
    std::array<uint32_t, 3> mixerT_{}, mixerN_{};
    uint16_t envMask3_ = 0, vol3_ = 0;
    uint32_t rndLfsr_ = 1;            // LFSR 17 bits ([D] sound.c:965-966 @ f0736b24 : taps 17,14)
    uint16_t freqDiv2_ = 0;           // [B] YM2149 § (2) p. 6 : NP = 1 → fMaster/16 = 125 kHz, moitié de 250 kHz

    std::array<float, YM_BUF_250_SIZE> buf250_{};
    int      buf250Wr_ = 0, buf250Rd_ = 0;
    uint32_t resampleFracN_ = 0;      // position fractionnelle (16.16) pour Weighted_Average_N

    bool envReload_ = false;          // R13 écrit → réinitialiser Env_pos/Env_count ([D] sound.c:1509-1513 @ f0736b24)

    // Filtres de sortie : PWM à 250 kHz, HPF à la fréquence de sortie (comme Hatari).
    float  lpf250X1_ = 0.0f, lpf250Y0_ = 0.0f;
    double hpfX1_ = 0.0, hpfY0_ = 0.0;
    bool   useStfLpf_ = false;
    bool   useSteLpf_ = false;        // câblage de la machine, hors état sauvegardé

    // Échelle de sortie (1.0 ST, 0.5 STE) — propriété machine, voir setOutputScale().
    float  outScale_ = 1.0f;
    bool   hpfBypass_ = false;   // STE : HPF déplacé sur le mix (non sérialisé, config machine)
    bool   portBDac_  = false;   // Pro Sound Designer : R15 → DAC (config, non sérialisé)
    float  dacGain_   = 1.0f;    // fader utilisateur (config)
    float  dacHpX1_ = 0.0f, dacHpY0_ = 0.0f;   // bloc DC du DAC (amorcé au branchement)
    static float dacRaw(uint8_t r15) { return (float(r15) - 128.0f) / 256.0f; }

    // --- Modèle « push » horodaté (Phase C) ---------------------------------
    // Ombre des registres vue par la SYNTHÈSE (avancée par le rejeu des événements),
    // distincte de regs_ (vue CPU, mise à jour immédiatement par write8 pour read8).
    std::array<uint8_t, 16> audioRegs_{};
    std::vector<RegEvent>   events_;            // écritures horodatées de la trame courante
    std::function<int64_t()> frameClock_; // origine absolue de la trame ST/STE, déjà sauvegardée par Machine
    std::function<int64_t()> cycleClock_;       // cycle CPU frame-relatif (posé par le frontend push)

    std::function<void(uint8_t)> portAsink_;  // abonné aux écritures du port A (R14)
    std::function<void(uint8_t)> portBsink_;  // abonné aux écritures du port B (R15)
    std::function<void(uint8_t, uint8_t&)> portReadHook_;  // lecture R14/R15 (adaptateur parallèle)
    std::function<void(uint8_t)> portALineSink_; // appareil externe : écritures R14 + reset
    std::function<void(uint8_t)> printerSink_; // abonné « imprimante » (octet sur front strobe)

    // Read-latch $FF8800 ([D] psg.c:346 @ f0736b24) : dernière donnée relisible en $FF8800.
    // Distinct de regs_[] (masqué) : après une écriture $FF8802, vaut la valeur NON masquée.
    uint8_t regReadData_ = 0;
    // Dernier état du strobe Centronics (R14 bit5) pour détecter le front descendant ([D] psg.c:385,397 @ f0736b24).
    bool    lastStrobe_  = false;
};
