// =============================================================================
//  DmaSound.cpp — Implémentation du son DMA STE.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/Pacing.hpp"
#include "util/Env.hpp"
#include "util/Unknowns.hpp"   // NEOST_F : passages dans les chemins [F]
#include "util/Log.hpp"
#include "core/DmaSound.hpp"
#include "core/Bus.hpp"
#include "core/Scheduler.hpp"
#include "io/Mfp.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>

// Fréquences d'échantillonnage STE, bits 0-1 de $FF8921 : SCLK / 1280, 640, 320, 160.
// [B] Atari, schéma STE C300780-001 rév. A, f. 3 et 4 (SHA-256 408a1394…) : SCLK = oscillateur
//     U303 à 8,010613 MHz, distinct du quartz vidéo, br. 33 du GST Shifter.
// [D] Hatari clocks_timings.c @ f0736b24, pour les diviseurs : 8 010 613 / 160 = 50 066,3 Hz.
// [A] Relevés HWTST de tiers (atari-forum t=24862, relu par web.archive.org, 2013) : son
//     DMA à 50 065-50 068 Hz (±4 Hz) sur un 1040 STE (Jungsi), un STE et un Mega STE PAL
//     (Cyprian), un Mega STE NTSC (bullis1) et un Mega STE PAL (AtariZoll). La même cadence en
//     PAL et en NTSC confirme l'oscillateur séparé.
static const double kRate[4] = { 6258.0, 12517.0, 25033.0, 50066.0 };

// TT030 : le shifter son tire sa cadence du quartz maître, pas d'un oscillateur à part.
// [B] Atari, schéma TT030/32 C301762-001 (cartouche du 7 mai 1990, SHA-256 e9c28f0e…),
//     feuille 8 : le SNDSHIFTR U800 ne reçoit que CLK16F (br. 16, lecture incertaine entre
//     16 et 18 au scan de 66 ppp) et CLK2 ; feuille 2 : CLK16F sort du tampon U210
//     (74AC244), qui recopie CLK16 de TTVIDEO, lui-même cadencé par l'oscillateur unique
//     U203 de 32,215905 MHz. Aucun autre oscillateur n'alimente le son. Les fréquences du
//     *TT030 Hardware Reference Manual* (juin 1990) p. 26, 6258…50066 Hz, sont celles du STE :
//     aucune n'est une division
//     entière de CLK16F (16 107 952 / 50 066 = 321,7), le manuel recopie donc le STE.
// [D] Hatari dmaSnd.c:219-222 @ a03cd7c3 : 6292, 12584, 25168, 50337 Hz, soit
//     32 215 905 / 640 et ses divisions par 2, 4 et 8. Le schéma ne montre pas le diviseur
//     interne du shifter : ces rapports restent [D] Hatari dmaSnd.c:219-222 @ a03cd7c3.
// Avec le quartz du TT (Machine::resolveQuartz), un échantillon à 50 kHz dure exactement
// 160 cycles de l'ordonnanceur (32 215 905 / 4 / 160 = 50 337,35 Hz).
static constexpr int64_t kTtCyclesPerSample50k = 160;

// Cadence en échantillons par cycle d'ordonnanceur, sous forme de fraction num/den :
// STE kRate / cpuHz (oscillateur séparé), TT 1 / (160 << (3 - mode)) (quartz maître).
static void dacRatio(const Bus& bus, uint8_t mode, int64_t& num, int64_t& den) {
    if (bus.machine == MachineType::Tt) {
        num = 1;
        den = kTtCyclesPerSample50k << (3 - (mode & 0x03));
    } else {
        num = int64_t(kRate[mode & 0x03]);
        den = neost::pacing::cpuHzInt();
    }
}
static double dacHz(const Bus& bus, uint8_t mode) {
    int64_t num, den;
    dacRatio(bus, mode, num, den);
    return bus.machine == MachineType::Tt ? neost::pacing::cpuHz() * double(num) / double(den)
                                          : kRate[mode & 0x03];
}

// Gain du canal numérique AVANT les gains LMC : ¼ × rapport DMA/YM. Le ¼ vient de l'échelle DEMI du YM
// (outScale_ 0.5, marge anti-saturation) et des gains LMC DOUBLÉS en compensation (cf. gainLeft/gainRight),
// appliqués ensuite au MIX ENTIER, DMA compris.
// NÉGATIF : le DMA et le YM sortent en opposition. [B] déduit du schéma STE C300780-001 rév. A,
// f. 5 : le sommateur U507 inverse les deux, et le DMA a déjà été inversé une fois avant lui
// (étage R503/R501) ; le LMC1992, commun aux deux, n'y est pour rien.
// Rapport, YM à TROIS voies. [B] déduit : DMA/YM = 0,55 à 0,77 pour UNE voie (cf. YM2149::setOutputScale), or une voie
// vaut 0,529 des trois (table de P. Simoes) : 0,29 à 0,40, soit un gain de −0,073 à −0,101. Milieu retenu : 0,348.
// Les trois cartes donnent le même rapport : [B] STE f. 5 et TT030/32 C301762-001 f. 8, YM par 1,8 kΩ, DMA par 10 kΩ,
// DAC0802 chargé par 8,2 kΩ ; Mega STE rév. 2 f. 6, YM par 1,5 kΩ (R611), DAC chargé par 10 kΩ (R602), 2 % de plus.
// [A] rapporté, même sens : P. Putnik, atari.8bitchip.info/STEamFix.html (2021), YM « about 6x louder than DMA ».
// Hatari compte ¾ (−0,1875 ; [D] dmaSnd.c:520-535 @ f0736b24), 6,7 dB de plus : écart voulu depuis le 2026-12-27.
// [F] Valeur exacte dans la fourchette, et écrêtage possible de U507 à trois voies. Tranché par une capture d'un STE,
// YM et DMA à pleine échelle (TODO § 3.4).
static constexpr float kDmaGain = -0.087f;

// Horloge CPU (Hz) pour dater la consommation DAC en cycles (cf. Mfp / Scheduler) : le
// quartz EN SERVICE, car SCLK est un oscillateur à part (cf. kRate) — un autre quartz CPU
// change le nombre de cycles par échantillon, pas la cadence du son. Sur TT, l'inverse :
// le nombre de cycles par échantillon est fixe et la cadence suit le quartz (dacRatio).

// Câble le MFP et lui annonce que cette machine possède le son DMA (STE/Mega STE) :
// seul ce signal autorise le MFP à XOR la ligne XSINT dans GPIP7 (cf. Hatari
// MFP_Main_Compute_GPIP7). Sur un ST sans son DMA, le composant n'est pas câblé ici.
void DmaSound::setMfp(Mfp* m) {
    mfp_ = m;
    if (mfp_) mfp_->setHasDmaSound(true);
}

// [B] Atari, SMOD.TXT (4 avril 1988, § « Three new signal pins ») spécifie une
// impulsion SINT haute de 480 ns à la frontière. ST-4081 rév. A, feuille 20
// (8 novembre 1988), distingue le PAD SINT (PK001–004) de SFRAME (PK054–056).
// [B] Même feuille, calcul : PK054 abaisse SINTSB à la demi-période 9 de 16 MHz et force PK001 ; PK027 l'efface à 7 du
// créneau suivant. SINT est donc haut 14 demi-périodes, 437,5 ns hors délais de porte, et haut en continu
// quand SNDON vaut 0 (PK032). Plus d'une période du MFP à 4 MHz (250 ns) : le front est vu. Une largeur nulle suffit ici.
// Ici xsint_ suit la sortie normalisée de l'inverseur : haute pendant la trame.
// [B] Atari STE C300780-001 rév. A (3 oct. 1989, extern/mistery/doc, SHA-256 408a1394…), f. 2 :
// U211A inverse XSINT. Sa sortie rejoint le XOR du moniteur pour GPIP7 et A, B et /CLR
// du 74LS164 U900 (broches 1, 2 et 9). CLK2 cadence la broche 8 et QH (13) rejoint
// TAI (MFP, broche 19). Le niveau bas efface QH sans délai d'horloge et déclenche
// le comptage sur le front descendant lorsque AER bit 4 vaut 0.
// [B] Atari Mega STE rév. 2 (20 avr. 1990), f. 3, copie Wizztronics SHA-256 eda181ef… :
// U309A inverse XSINT et alimente A, B et /CLR de U307 (74LS164), ainsi que le XOR U308D
// pour GPIP7. CLK2 cadence U307, QH rejoint TAI (U306, broche 22), quelle que soit la vitesse
// du CPU du Mega STE.
// ⚠ [B] STE, f. 3 : CLK2 = SCLK / 4 (oscillateur U303), donc asynchrone du bus. Le délai est
// compté ici sur la grille du bus à 8 MHz : même durée à 0,13 % près, phase arbitraire.
// TT : le TAI du MFP-ST ne reçoit pas XSINT directement.
// [B] Schéma TT030/32 C301762-001 (cartouche du 7 mai 1990, SHA-256 e9c28f0e…), feuille 3 :
//     registre à décalage U309 (74LS164),
//     horloge (broche 8) = CLK2, la même ligne que l'horloge du YM, soit 32 215 905 / 16 Hz,
//     un front toutes les 4 unités de la grille. QH (broche 13) va au TAI (broche 22) du
//     MFP-ST. GPIP7 reçoit XMONO ⊕ la sortie de U907C (74LS86 ; entrées SINT et RP908
//     broche 3, feuille 9), par U907D, sans retard.
// [B] Même feuille relue à 300 dpi le 2026-12-04 (lot videl2) : A (broche 1), B (broche 2)
//     et CLR (broche 9) de U309 sont reliés ensemble à la sortie de U907C. Une descente de
//     XSINT vide le registre par CLR, asynchrone : TAI tombe aussitôt, et le décompte des fins
//     de trame (AER bit 4 = 0) n'est pas retardé. Une montée entre des 1 en A·B : QH monte au
//     8ᵉ front de CLK2, 7 à 8 périodes plus tard (28 à 32 unités). Une impulsion basse de
//     XSINT (trame en boucle) donne sur TAI une impulsion d'au moins 7 périodes.
// [D] Hatari dmaSnd.c:497-506 @ a03cd7c3 : huit décalages à 2 MHz, non modélisés chez lui.
// [B] Même schéma, f. 9 : la broche 3 de RP908 (4,7 k × 8, br. 1 au +5 V) ne va qu'à U907B
//     br. 5 et à U907C br. 9 (renvoi « RP9083 ») : U907B et U907C sont des inverseurs, la
//     sortie de U907C vaut ¬SINT. [C] TOS 3.06 UK $E005A6 : btst #7,$FFFFFA01, bit à 0 →
//     mode 6 (TT-haute, moniteur mono). Un moniteur mono tire XMONO à 0 (R312 au +5 V) :
//     pour que GPIP7 = XMONO ⊕ ¬SINT vaille 0 au démarrage, ¬SINT est bas au repos. Déduction :
//     la sortie de U907C suit la convention XSINT du STE (haute pendant une trame), notée
//     XSINT ici.
// [F] Phase de CLK2 contre la grille (fronts pris aux multiples de 4 de l'horloge absolue).
bool DmaSound::hasTaiShiftRegister() const {
    return machineIsSte(bus_.machine) || bus_.machine == MachineType::Tt;
}

void DmaSound::setXsint(bool level) {
    if (level == xsint_) return;                  // pas de transition → rien à faire
    xsint_ = level;
    if (!mfp_) return;
    mfp_->setXsintLine(xsint_);                   // → GPIP7
    if (!hasTaiShiftRegister() || !sched_) {
        mfp_->timerA_setLineInput(xsint_);        // → TAI (Timer A event-count, polarité AER)
        return;
    }
    if (!xsint_) {                                // CLR : TAI tombe tout de suite
        taiRiseAt_ = -1;
        sched_->cancel(Scheduler::DMA_TAI);
        mfp_->timerA_setLineInput(false);
        return;
    }
    const int64_t now = sched_->liveNow();
    taiRiseAt_ = (now / 4 + 1) * 4 + 7 * 4;       // 8ᵉ front de CLK2 après la montée
    sched_->schedule(Scheduler::DMA_TAI, taiRiseAt_);
}

void DmaSound::onTaiRise() {
    taiRiseAt_ = -1;
    if (xsint_ && mfp_) mfp_->timerA_setLineInput(true);
}

// [B] Atari, SMOD.TXT, 4 avril 1988, paragraphes FF8903–FF8913 : base et fin
// inscriptibles à tout moment, prises en compte à la frontière ; fin exclusive.
// (Re)démarre une trame DMA : recale le fetch sur l'adresse de début et latche
// début/fin. Port de Hatari DmaSnd_StartNewFrame ([D] dmaSnd.c:456-479 @ f0736b24) : si début ==
// fin (égalité STRICTE, comparateur du HW) ET repeat OFF, la trame est VIDE → on
// coupe la lecture SANS lever XSINT (sinon GPIP7 resterait figé HAUT, faussant la
// détection moniteur ; bug des demos start==end comme l'Amberstar cracktro).
// Repeat ON, ou fin < début → on ne coupe pas : le fetch avance avec wrap 24 bits
// (début == fin, repeat ON → trame 2^22 octets, cf. fifoRefill).
void DmaSound::startNewFrame() {
    curAddr_ = startAddr_;
    // ⚠ NE PAS remettre phase_/haveCur_ ici : DmaSnd_StartNewFrame ([D] dmaSnd.c:456-479 @ f0736b24)
    // ne touche PAS l'état de rééchantillonnage (DmaInitSample/frameCounter_float),
    // remis au SEUL front PLAY 0→1 (DmaSnd_SoundControl_WriteWord, [D] dmaSnd.c:806-812 @ f0736b24).
    // startNewFrame tourne AUSSI à chaque relatch repeat (fifoRefill) : y forcer
    // haveCur_=false consommait un octet du flux mono hors comptabilité de phase et
    // effaçait le reste fractionnaire → click/dérive d'un octet par boucle de sample.
    if (endAddr_ == startAddr_ && !(ctrl_ & 0x02)) {   // trame vide, pas de repeat → arrêt sec
        playing_ = false;
        ctrl_   &= ~0x01;
        setXsint(false);                               // surtout PAS de XSINT HAUT
        return;
    }
    frameStartAddr_ = startAddr_;                      // latch de la trame (le HW fige début/fin)
    frameEndAddr_   = endAddr_;
    playing_ = true;
    setXsint(true);                                    // début de trame : XSINT → HAUT (→ GPIP7)
}

// Remplit la FIFO par MOTS tant qu'il y a au moins 2 places — port exact de
// DmaSnd_FIFO_Refill ([D] dmaSnd.c:342-368 @ f0736b24). C'est ICI que la fin de trame est
// détectée : au FETCH du dernier mot (le vrai DMA fetche en avance de la FIFO
// sur le DAC) → XSINT bas (event Timer A), puis relatch si repeat, sinon le
// MATÉRIEL auto-efface le bit PLAY ($FF8901 relit 0 — démo STE « Faster »).
// Le fetch est un cycle RAM du MCU : compteur de 22 bits posé sur le bus RAM et
// décodé par le seul MMU (traduction, aliasing de banques), jamais la ROM ni la
// cartouche — Bus::ramCycleRead8.
// [B] ST-4081 (ST4081S.PDF, sha256 935c4dd9), feuille 13 : SFB<21:1> ; feuilles 23 à 25 :
//     SND 1 à 21 posé sur le bus RAM en cycle son. Une fin de trame inférieure
//     au début fait donc boucler le compteur de $3FFFFE à $000000.
// [D] Hatari dmaSnd.c:353-361 @ f0736b24 lit par STMemory_DMA_ReadByte sur 32 bits :
//     la même trame y traverse ROM et cartouche. Ne pas réaligner.
void DmaSound::fifoRefill() {
    if (!playing_) return;                             // PLAY off : pas de fetch
    // Trace du fetch (NEOST_DMASND_TRACE=1) : même format que le LOG_TRACE
    // « DMA snd fifo refill » d'Hatari → diff direct des séquences adr/contenu.
    static const bool trace = neost::env::get("NEOST_DMASND_TRACE") != nullptr;
    while (8 - fifoNb_ >= 2) {
        // Carte de chaleur : Master/son (ramCycleRead8 n'enregistre rien lui-même).
        if (bus_.heatSink()) bus_.heatNoteRamCycle(curAddr_, 2, false, HeatMap::Source::Sound, true);
        fifo_[(fifoPos_ + fifoNb_ + 0) & 7] = int8_t(bus_.ramCycleRead8(curAddr_));
        fifo_[(fifoPos_ + fifoNb_ + 1) & 7] = int8_t(bus_.ramCycleRead8(curAddr_ + 1));
        if (trace)
            neost::log::err("DMA snd fifo refill adr=%x pos %d nb %d %x %x\n",
                            curAddr_, fifoPos_, fifoNb_,
                            uint8_t(fifo_[(fifoPos_ + fifoNb_ + 0) & 7]),
                            uint8_t(fifo_[(fifoPos_ + fifoNb_ + 1) & 7]));
        fifoNb_ += 2;
        curAddr_ = (curAddr_ + 2) & bus_.ramCycleMask();
        if (curAddr_ == frameEndAddr_) {               // fin de trame atteinte AU FETCH
            // Cas « début == fin, repeat ON » (trame 2^22 octets) : sur STE réel
            // AUCUNE interruption de fin de trame n'est générée ([A] rapporté : Hatari
            // dmaSnd.c:341-345 @ 36a8acf0, « verified on real STE »)
            // — le fetch vient de wrapper sur début, on continue SANS pulser XSINT.
            if ((ctrl_ & 0x02) && frameEndAddr_ == frameStartAddr_) continue;
            static const bool traceEvents = neost::env::get("NEOST_DMASND_EVENTS") != nullptr;
            if (traceEvents && sched_)
                neost::log::err("[dma-audio] end cycle=%lld mode=%02x start=%06x end=%06x repeat=%u\n",
                               (long long)sched_->liveNow(), unsigned(mode_), frameStartAddr_,
                               frameEndAddr_, unsigned((ctrl_ >> 1) & 1));
            setXsint(false);                           // XSINT → BAS (compte Timer A si AER bit4=0)
            if (ctrl_ & 0x02) {
                startNewFrame();                       // repeat : relatch depuis les registres → XSINT HAUT
            } else {
                NEOST_F("dmasnd.idle_dac_a");
                ctrl_   &= ~0x01;                      // one-shot : le HW auto-efface PLAY
                playing_ = false;
                recordEvent(1);                        // STOP daté, comme l'arrêt CPU — sinon
                                                       // le rendu push garde aPlaying_ vrai et
                                                       // tient la sortie DMA (YM muet) à jamais
                break;
            }
        }
    }
}

// Tire l'octet le plus ancien de la FIFO (refill à la volée si elle est vide et
// que le DMA joue encore) — port de DmaSnd_FIFO_PullByte ([D] dmaSnd.c:387-409 @ f0736b24).
int8_t DmaSound::fifoPull() {
    if (fifoNb_ == 0) {
        fifoRefill();
        if (fifoNb_ == 0) return 0;                    // FIFO vide et DMA arrêté
    }
    const int8_t s = fifo_[fifoPos_ & 7];
    fifoPos_ = (fifoPos_ + 1) & 7;
    --fifoNb_;
    return s;
}

// Passage mono → stéréo : réaligne la position de lecture de la FIFO sur une
// frontière PAIRE (octet pair = gauche, impair = droite), en sautant un octet si
// besoin — port de DmaSnd_FIFO_SetStereo ([D] dmaSnd.c:419-438 @ f0736b24).
void DmaSound::fifoSetStereo() {
    if (fifoPos_ & 1) {
        fifoPos_ = (fifoPos_ + 1) & 7;
        if (fifoNb_ > 0) --fifoNb_;
    }
}

// Pousse un octet consommé par le DAC dans l'anneau de capture (→ rendu audio).
// Anneau plein (aucun consommateur branché) : jette le plus vieux — taille fixe,
// jamais de réallocation (le chemin WASM consomme depuis le thread audio).
void DmaSound::capPush(int8_t b) {
    if (capAvail() >= kCapSize) ++capR_;
    cap_[capW_++ & (kCapSize - 1)] = b;
}

// Tire le prochain échantillon L/R du flux capturé (stéréo : 2 octets pair/impair,
// mono : 1 octet dupliqué). false = flux épuisé (rien n'est consommé).
// Lecture bornée par capRenderAvail (repère du prochain événement de trame).
bool DmaSound::capPullLR(bool stereo, int& l, int& r) {
    if (stereo) {
        if (capRenderAvail() < 2) return false;
        l = cap_[capR_++ & (kCapSize - 1)];
        r = cap_[capR_++ & (kCapSize - 1)];
    } else {
        if (capRenderAvail() < 1) return false;
        l = r = cap_[capR_++ & (kCapSize - 1)];
    }
    return true;
}

// Consomme la FIFO au rythme du DAC depuis la dernière mise à jour jusqu'à
// l'instant émulé courant (reste fractionnaire exact, ≙ frameCounter_float), et
// CAPTURE les octets tirés pour le rendu audio. Équivalent du Sound_Update
// d'Hatari : appelé à chaque HBL (onHbl) et avant chaque accès registre sensible
// (compteur $FF8909+, contrôle, mode) pour dater l'état au cycle près.
void DmaSound::updateDac() {
    if (!sched_) return;
    const int64_t now     = sched_->liveNow();
    const int64_t elapsed = now - dacLast_;
    if (elapsed <= 0) return;
    dacLast_ = now;
    if (!playing_ && fifoNb_ == 0) { dacRem_ = 0; return; }   // DAC inactif
    int64_t rate, cpuHz;                                       // échantillons = cycles × rate / cpuHz
    dacRatio(bus_, mode_, rate, cpuHz);
    const int64_t  num     = elapsed * rate + dacRem_;
    const int64_t  samples = num / cpuHz;
    dacRem_ = num % cpuHz;
    const uint32_t step  = (mode_ & 0x80) ? 1u : 2u;          // octets par échantillon
    // Consommation par ÉCHANTILLON entier (paire L/R en stéréo), jamais par octet
    // isolé : s'arrêter entre le L et le R (fin de flux sur résidu impair) laissait
    // un nombre IMPAIR d'octets dans l'anneau de capture — tous les échantillons
    // suivants décalés d'un octet, canaux inversés jusqu'au drain complet. Hatari
    // ne peut pas le faire : sa boucle stéréo tire toujours les deux octets ensemble.
    for (int64_t s = 0; s < samples; ++s) {
        if (fifoNb_ == 0 && !playing_) break;
        if (step == 2 && fifoNb_ < 2 && !playing_) break;     // paire incomplète : on n'entame pas
        for (uint32_t b = 0; b < step; ++b)
            capPush(fifoPull());
    }
}

// Tic HBL — port de DmaSnd_STE_HBL_Update ([D] dmaSnd.c:727-741 @ f0736b24) : le DMA garde la
// FIFO pleine à chaque ligne (refill), le DAC consomme ce qui est dû (update),
// puis la FIFO est re-remplie derrière. C'est ce grain « par ligne » qui rend
// fidèles les programmes modifiant le tampon PENDANT la lecture (Mental
// Hangover, Power Up Plus) : les octets sont figés au fetch, pas relus après.
void DmaSound::onHbl() {
    if (!playing_ && fifoNb_ == 0) return;             // son DMA totalement inactif
    fifoRefill();
    updateDac();
    fifoRefill();
    armFrameEnd();
}

// Fin de trame datée au fetch du dernier mot (STE).
// [B] ST-4081 feuille 20 (ST4081S.PDF, sha256 935c4dd9) : SNDEN = HDE1 latché bas (PK016) et
//     SREQ (PK024) — le MCU cherche un mot dès que la FIFO du Shifter a de la place, sur les
//     créneaux hors DE horizontal. La fin de trame (STOFF, SINTSB → SFRAME, PK054-PK063) suit le
//     comparateur SND = SFT, donc le fetch du dernier mot.
// [D] Hatari dmaSnd.c:727-741 @ f0736b24 ne refait le plein qu'au HBL (cycle 508) : la fin de
//     trame y arrive jusqu'à 132 cycles (50 Hz, DE fini à 376) ou 136 cycles (60 Hz, 372) trop
//     tard. Non retenu sur STE ; le Mega STE (sans netlist) garde ce modèle.
// Le fetch est glouton : le dernier mot entre dès que la FIFO a, en cumul, la place de tous les
// octets restants. On date donc l'instant où le DAC en aura assez consommé (même arithmétique
// que updateDac), puis on le repousse à la sortie de DE. Profondeur de FIFO : 8 octets, comme Hatari.
// [B] Atari, STE Developer Information Addendum, 25 mai 1989, son DMA, § « Additional Considerations »
// (extern/datasheets/STE_Developer_Addendum_1989.pdf, sha256 e7797ba8…) : « There is a four-word FIFO
// in the chip », soit 8 octets, d'où huit périodes d'échantillon (quatre en stéréo) entre le fetch du
// dernier échantillon et la fin du son.
// [D] MiSTery gstshifter.v:414-419 @ a00deb5 en tient 7 mots, choix d'auteur : non suivi. Avec 7 mots,
// le son de Lethal Xcess, DHS Just Musix 2 et faster_atari_ste se décale (Lethal Xcess : ~1 ms,
// corrélation 0,99 ; tools/sensitivity_unknown.py, 2026-11-27).
void DmaSound::armFrameEnd() {
    if (!sched_ || !fetchWindowFrom) return;
    sched_->cancel(Scheduler::DMASND);
    if (!playing_) return;
    if ((ctrl_ & 0x02) && frameEndAddr_ == frameStartAddr_) return;   // trame 2^22 octets : pas d'IRQ
    uint32_t remain = (frameEndAddr_ - curAddr_) & 0x3FFFFE;           // octets encore à chercher
    if (remain == 0) remain = 0x400000;                                 // fin < début : tour complet
    const int64_t need = int64_t(remain) - (8 - int64_t(fifoNb_));     // à consommer par le DAC d'abord
    const int64_t step = (mode_ & 0x80) ? 1 : 2;                        // octets par échantillon
    const int64_t samples = need > 0 ? (need + step - 1) / step : 0;
    int64_t rate, cpuHz;
    dacRatio(bus_, mode_, rate, cpuHz);
    int64_t t = dacLast_;
    if (samples > 0) t += (samples * cpuHz - dacRem_ + rate - 1) / rate;
    const int64_t now = sched_->liveNow();
    if (t < now) t = now;
    sched_->schedule(Scheduler::DMASND, fetchWindowFrom(t));
}

void DmaSound::onFetchEvent() {
    if (!playing_) return;
    static const bool trace = neost::env::get("NEOST_DMASND_TRACE") != nullptr;
    if (trace && sched_)
        neost::log::err("DMA snd end-of-frame fetch event due=%lld live=%lld adr=%x end=%x nb %d\n",
                        (long long)sched_->firingDue(), (long long)sched_->liveNow(), curAddr_, frameEndAddr_, fifoNb_);
    updateDac();
    fifoRefill();
    armFrameEnd();
}

void DmaSound::reset(bool cold) {
    playing_ = false;
    ctrl_  = 0;
    mode_  = 0;
    phase_ = 0.0;
    haveCur_ = false; dmaCur_ = 0.0f; lpW0_ = lpW1_ = 0.0f;   // FIR anti-repliement à zéro
    dmaCurL_ = dmaCurR_ = 0.0f; lpW0L_ = lpW1L_ = lpW0R_ = lpW1R_ = 0.0f;   // idem chemin stéréo
    bx1_  = bx2_  = by1_  = by2_  = 0; tx1_  = tx2_  = ty1_  = ty2_  = 0;   // filtres tonalité G/mono
    bx1R_ = bx2R_ = by1R_ = by2R_ = 0; tx1R_ = tx2R_ = ty1R_ = ty2R_ = 0;   // filtres tonalité D
    aPlaying_ = false; aMode_ = 0;                 // état audio « push »
    aPhase_ = 0.0; aHaveCur_ = false;
    events_.clear();
    fifoPos_ = fifoNb_ = 0;                        // FIFO vidée (≙ DmaSnd_Reset, [D] dmaSnd.c:240 @ f0736b24)
    dacLast_ = sched_ ? sched_->liveNow() : 0;
    dacRem_  = 0;
    capR_ = capW_;                                 // flux capturé drainé
    // Début, fin et compteur à 0, à chaud comme à froid. [D] Hatari dmaSnd.c:250-256 @ 36a8acf0 le
    // fait « even on warm reset ? (fix 'Brace' by Diamond Design) », sans source. Sur STE, le
    // schéma et la netlist le donnent (relu le 2026-12-05) :
    // [B] Schéma STe C300780-001 rév. A (3 oct. 1989, extern/mistery/doc, SHA-256 408a1394…),
    //     feuille 1 : le bouton S100 déclenche le LM555 U104 (le même qui tient la mise sous
    //     tension, C102), dont la sortie attaque les 7406 U210A/U210B : XRESET et XHALT ;
    //     feuille 4 : XRESET entre sur la broche RESET du GST MCU U400, seule entrée de reset.
    // [B] ST-4081 (ST4081S.PDF, SHA-256 935c4dd9…), feuille 9 : la plage RESET donne RESB ;
    //     feuille 7 : POR3BO (porte P7032 puis I2 P7034) n'a pour entrées que RESB et ITESTB ;
    //     feuille 1 : POR3BO tamponné en PORB. Déduction : PORB est le RESET de la broche (hors
    //     test), pas une mise sous tension interne ; LRESB (feuille 9, bascule P9039 effacée
    //     par PORB, relâchée sur CYCSEL) en est la copie à relâchement synchrone. Le bouton
    //     efface donc SFB, la fin et le compteur SND (feuilles 13, 14, 17, cf. resbReset), et
    //     aussi SNDON et le contrôle (PD109 = AA2(PORB, ITESTB), feuille 13) : ctrl_ et
    //     playing_ ci-dessus. L'instruction RESET fait de même (resbReset).
    // Mega STE : même effet. [B] Schéma rév. 2 du 25 avril 1990 (sha256 db281030…) : f. 1 et 2, le bouton tire
    //     XRESET ; f. 5, XRESET entre sur la broche RESET du GST MCU U501, la puce du STE. [F] Révision de cette
    //     puce non écrite : tranché par $FF8901 et le compteur lus après un appui sur RESET en pleine lecture.
    if (!steNetlist && (startAddr_ | endAddr_ | curAddr_)) NEOST_F("dmasnd.warm_reset_megaste");
    startAddr_ = endAddr_ = curAddr_ = 0;
    mwShift_ = 0; mwSteps_ = 0;                     // transfert série Microwire éventuel annulé
    setXsint(false);                               // son DMA inactif au reset → XSINT BAS
    taiRiseAt_ = -1;
    if (sched_) {
        sched_->cancel(Scheduler::DMA_TAI);
        sched_->cancel(Scheduler::DMASND); // plus de fin de trame à dater
    }
    // [B] LMC1992, National TL/H/10789 (déc. 1994), p. 5 : aucune broche de reset parmi les 28. Ses
    // registres (volumes, basses/aigus, mixage) PERSISTENT donc au reset à chaud (cf. Hatari, bloc
    // `if (bCold)`). On ne les réinitialise qu'à FROID. NeoST garde des défauts à 0 dB, pour rester
    // audible si l'OS ne programme pas le LMC ; [B] même fiche p. 1, à la mise sous tension :
    // « Volume and fader are at minimum and tone controls are flat ».
    if (cold) {
        mwMaster_ = 40; mwLeft_ = 20; mwRight_ = 20;   // LMC1992 à 0 dB
        // Mixage 1 (YM mixé) : ce que les TOS 1.62/2.06 et EmuTOS programment au boot
        // (00 couperait le YM jusque-là, cf. lmcYmFactor).
        mwBass_ = 6; mwTreble_ = 6; mwMixing_ = 1;
    }
}

// Broche RESET du GST MCU pendant l'instruction RESET du 68000 (son DMA du STE).
// Chemin : [B] Schéma STe C300780-001 rév. A (3 oct. 1989, extern/mistery/doc, SHA-256
//     408a1394…), feuille 1 : la broche RESET (20) du MC68000 U100 est sur le net XRESET,
//     la sortie à collecteur ouvert du 7406 U210A (tirage R107 1 kΩ) que commande le LM555
//     U104 ; feuille 4 : XRESET entre sur la broche RESET du GST MCU U400. La ligne est
//     bidirectionnelle : l'instruction RESET la tire à 0 ([B] M68000UM rév. 8, 1993, § 5.5
//     p. 5-29, SHA-256 e41cbe7e… : « The RESET instruction causes the processor to assert
//     RESET for 124 clock periods to reset the external devices of the system »), le GST MCU
//     la voit comme le bouton.
// [B] ST-4081 (ST4081S.PDF, SHA-256 935c4dd9…), relu en image le 2026-12-05 : feuille 9,
//     la plage /RESET (IT P9044, I4 P9043, I16 P9045) donne RESB ; feuille 7, la porte NO2
//     P7032 puis l'inverseur I2 P7034 donnent POR3BO à partir de RESB et d'ITESTB seuls ;
//     feuille 1, POR3BO passe par quatre inverseurs (P1046, P1047, P1063, P1064) : PORB.
//     Déduction : hors mode test, PORB suit la broche (aucune cellule de mise sous tension,
//     ni retard) ; LRESB (feuille 9, bascule P9039 sur CYCSEL, effacée par AA2(PORB,
//     ITESTB)) en est la copie synchrone. L'instruction RESET abaisse donc PORB et LRESB :
//  - feuille 13 : SFB<21:1> (XR = NA2(LRESB, PORB), PD085/PD086, PD095/PD096, PD103/PD104)
//    et le contrôle (SNDON PD105, SFREP, bits 2-3 PD106-PD108 : PD109 = AA2(PORB, ITESTB))
//    tombent : la lecture S'ARRÊTE ;
//  - feuille 14 : les deux étages de la fin (NA2(LRESB, PORB) puis PORB seul, PE058/PE059) ;
//  - feuille 17 : le compteur SND (AA2(PORB, LRESB), PH073-PH075).
// Avant le 2026-12-05, NeoST lisait PORB comme une mise sous tension distincte et gardait
// PLAY, REPEAT et la fin latchée (« son DMA non coupé ») ; aucun titre ni étalon ne
// l'appuyait (commit 2bdc23d8 : « Étalons inchangés »).
// [D] MiSTery gstmcu.v:434-447 @ 4a6db7cc coupe aussi le contrôle et SNDON sur resb (que
//     atarist_sdram.sv:200 @ a00deb5 abaisse sur l'instruction RESET) : d'accord. Hatari
//     customreset (cpu/hatari-glue.c:54-77 @ 36a8acf0) ne touche pas au son DMA : écart voulu,
//     grade inférieur.
// La FIFO, le DAC et le registre de mode ($FF8921) sont dans le GST Shifter, sans netlist :
// [F] RESET les touche-t-il ? gstshifter.v:438-462 @ 4a6db7cc vide la FIFO sur resb, mais
// ce Shifter est une conception propre. Gardés. Tranché par : le schéma du GST Shifter.
// Mega STE : même effet. [B] Schéma rév. 2 du 25 avril 1990 (sha256 db281030…) : f. 1, la broche RESET du 68000 (br. 20) rejoint
//     XRESET (jonction sous U003, puis U006 br. 7 et U011 br. 11) ; f. 2, ligne à collecteur ouvert (74LS05) ; f. 5, broche
//     RESET du GST MCU. [F] La netlist de cette révision du GST MCU manque : on lui prête celle du STE. Tranché par un RESET
//     en pleine lecture sur un Mega STE.
void DmaSound::resbReset() {
    if (fifoNb_ > 0 || playing_) NEOST_F("dmasnd.reset_fifo");
    updateDac();                                       // consommation due datée avant l'impulsion
    if (playing_) {
        playing_ = false;                              // SNDON effacé (PD109, feuille 13)
        recordEvent(1);                                // arrêt daté (modèle push audio)
    }
    ctrl_ = 0;                                         // SNDON, SFREP, bits 2-3
    setXsint(false);                                   // son DMA inactif → XSINT BAS
    startAddr_ = 0;                                    // SFB
    endAddr_   = 0;                                    // premier étage SFT
    frameEndAddr_ = 0;                                 // second étage SFT (PORB, PE058/PE059)
    curAddr_   = 0;                                    // compteur SND
    armFrameEnd();                                     // plus de trame en cours
}

// [B] LMC1992, TL/H/10789, p. 10, Table I : adresse 10, trois bits de fonction, six de donnée ;
// 000 entrée, 001 graves, 010 aigus, 011 volume, 100 avant droit, 101 avant gauche, 110 et 111
// faders arrière, ignorés ici. ⚠ L'entrée a trois bits (D2-D0) : le masque 0x03 perd le code 4
// (INPUT 4, non câblée sur STE), rendu comme 0 au lieu du silence.
// [B] Atari STE Developer Addendum, 25 mai 1989, p. PDF 26-27 :
// l'adresse et la donnée doivent chacune être contiguës, mais peuvent
// être séparées. [B] LMC1992 TL/H/10789 p. 9 : les deux premiers bits
// adressent le circuit, les neuf derniers déterminent la commande.
// Ne pas chercher une autre adresse après un intervalle du masque.
void DmaSound::decodeMicrowire() {
    if (!mwMask_) return;
    int first = 15, last = 0;
    while (!(mwMask_ & (1u << first))) --first;
    while (!(mwMask_ & (1u << last))) ++last;
    if (first - last < 10) return;
    const unsigned address = 3u << (first - 1);
    const unsigned payload = 0x1ffu << last;
    if ((mwMask_ & address) != address || (mwMask_ & payload) != payload ||
        (mwData_ & address) != (1u << first)) return;

    const unsigned cmd = 0x400u | ((mwData_ & payload) >> last);
    static const bool mwTrace = neost::env::get("NEOST_MW_TRACE") != nullptr;
    if (mwTrace) {
        int cmdLen = 0;
        for (unsigned m = mwMask_; m; m >>= 1) cmdLen += m & 1;
        neost::log::err("Microwire command=%03x len=%d (data=%04x mask=%04x)\n",
                        cmd, cmdLen, mwData_, mwMask_);
    }
    switch ((cmd >> 6) & 0x07) {
        case 0: mwMixing_ = cmd & 0x07; break;   // [B] LMC1992 TL/H/10789 p. 10, Table I : trois bits
        case 1: mwBass_   = cmd & 0x0F; break;
        case 2: mwTreble_ = cmd & 0x0F; break;
        case 3: mwMaster_ = cmd & 0x3F; break;   // 0..40 → -80..0 dB
        case 4: mwRight_  = cmd & 0x1F; break;   // 0..20 → -40..0 dB
        case 5: mwLeft_   = cmd & 0x1F; break;
        default: break;
    }
}

// [B] Atari, STE Developer Information Addendum, 25 mai 1989, § « Volume and Tone Control »
// (extern/datasheets/STE_Developer_Addendum_1989.pdf, sha256 e7797ba8…) : commande « Set Mix »,
// « 00 -12 dB / 01 Mix GI sound chip output / 10 Do not mix GI sound chip output / 11 reserved ».
// Le LMC1992 est en aval du DAC : la commande vaut que le DMA joue ou non, comme chez [D] Hatari
// dmaSnd.c:557-577 @ 36a8acf0, qui coupe aussi le YM au repos.
// ⚠ 00 coupe le YM : les −12 dB de la note ne sont pas câblés. [B] LMC1992 TL/H/10789 p. 10, Table I :
// code 0 = « OPEN », aucune entrée ; STE C300780-001 rév. A, f. 5 : INPUT 1 = YM, INPUT 2 = Audio In du
// moniteur, 3 et 4 en l'air ; la sortie du sélecteur (br. 8 et 22, GIL/GIR) rejoint le DMA au sommateur U507,
// qui revient en br. 9 et 21. Entrée ouverte : plus de YM, le DMA passe. [A] rapporté sur STE : temlib
// (AtariForumWiki, « Atari STE and Mega STE sound fixes », 7 févr. 2017), « muted output » ; P. Putnik (atari-forum
// t=27452, 26 janv. 2015) de même, mais il écrit l'inverse le 6 févr. 2017. Hatari le coupe aussi (dmaSnd.c:557-577 @ 36a8acf0).
// Le couple masque $C1FF et donnée $8000 transmet bien $400 (OPEN).
// Le masque peut donc changer entre INPUT1 et OPEN sans changer l'adresse.
// [B] Mêmes sources : 010 choisit Audio In, donc YM coupé ; 011 et 100 des entrées en l'air, muettes ;
// 101 à 111 ne sont pas définis (note 3), rendus muets [F]. À mesurer sur STE en
// comparant GIL/GIR pour les trois codes après INPUT1, avec un ton YM constant.
float DmaSound::lmcYmFactor() const {
    switch (mwMixing_ & 7) {
        case 1:  return 1.0f;
        default: return 0.0f;
    }
}

// Valeur relue en $FF8924 : pendant le transfert le masque TOURNE au rythme du
// shift — `(mask << (16 - étapes_restantes)) | (mask >> étapes_restantes)`, port
// exact de Hatari DmaSnd_InterruptHandler_Microwire ([D] dmaSnd.c:1037 @ f0736b24). Après
// les 16 pas la rotation est complète → le masque relu redevient la valeur écrite
// (c'est aussi pourquoi decodeMicrowire peut décoder sur mwMask_ intact).
uint16_t DmaSound::mwMaskRead() const {
    if (mwSteps_ <= 0) return mwMask_;
    return uint16_t((mwMask_ << (16 - mwSteps_)) | (mwMask_ >> mwSteps_));
}

// Une étape du transfert série Microwire (datée toutes les 8 cycles par le Scheduler). $FF8922
// lit `data << (16 - étapes_restantes)` et atteint 0 après 16 décalages ; à 0, on décode la
// commande LMC1992. Le masque ($FF8924) tourne et revient identique.
// [B] Atari, STE Developer Information Addendum, 25 mai 1989, § « MICROWIRE Interface »
// (extern/datasheets/STE_Developer_Addendum_1989.pdf, sha256 e7797ba8…) : l'envoi « takes
// approximately 16 µsec » (16 pas de 8 cycles) ; on lit « a snapshot of the shift register », et
// l'envoi est fini quand « these registers (or either one) return to their original state ».
// [C] ROM TOS 1.62 $E002FC-$E00306 : « move.w d0,$8922(a5) » puis « tst.w $8922(a5) / bne » jusqu'à
// 0 (TOS 2.06 et EmuTOS idem) : sur le fer, la donnée revient donc à 0, seul le masque revient à
// sa valeur. Le « (or either one) » de la note se lit ainsi. Comme [D] Hatari dmaSnd.c:1070-1071
// @ 36a8acf0 et MiSTery gstshifter.v:338-347 @ 4a6db7cc.
void DmaSound::onMicrowireShift() {
    const int64_t now = sched_ ? sched_->liveNow() : 0;
    const int64_t due = sched_ ? sched_->firingDue() : -1;
    advanceMicrowire(due >= 0 ? due : now, now);
}

void DmaSound::catchUpMicrowire() {
    if (!sched_ || mwSteps_ <= 0) return;
    const int64_t remaining = sched_->rawCyclesUntil(Scheduler::MICROWIRE);
    if (remaining == INT64_MIN || remaining > 0) return;
    const int64_t now = sched_->liveNow();
    sched_->cancel(Scheduler::MICROWIRE);
    advanceMicrowire(now + remaining, now);
}

// Hatari DmaSnd_InterruptHandler_Microwire conserve PendingCyclesOver : un
// callback tardif consomme tous les fronts à 8 cycles déjà passés, sans dériver.
// La même cascade bornée (16 pas au maximum) sert les accès Data/Mask avant MMIO.
void DmaSound::advanceMicrowire(int64_t nextEdge, int64_t now) {
    if (mwSteps_ <= 0) return;
    while (nextEdge <= now) {
        --mwSteps_;
        mwShift_ = uint16_t(uint32_t(mwData_) << (16 - mwSteps_));
        if (!mwSteps_) {
            if (sched_) sched_->cancel(Scheduler::MICROWIRE);
            decodeMicrowire(); // une seule application au seizième front
            return;
        }
        nextEdge += 8;
    }
    if (sched_) sched_->schedule(Scheduler::MICROWIRE, nextEdge);
}

// Plateaux (shelving) 1er ORDRE du correcteur LMC1992 — forme de Hatari DmaSnd_Bass_Shelf /
// DmaSnd_Treble_Shelf ([D] dmaSnd.c:1366-1404 @ f0736b24, méthode Savinkoff).
// [B] LMC1992 TL/H/10789 p. 8 : points d'inflexion 1/(2π·C·164,1 kΩ) et 1/(2π·C·2,3 kΩ). C = 8,2 nF sur STE
//     et TT (schémas C300780-001 f. 5 et C301762-001 f. 8) : 118 et 8439 Hz. C = 4,7 nF sur Mega STE
//     (schéma rév. 2 du 25 avr. 1990, f. 6) : 206 Hz et 14,7 kHz.
// [B] Même fiche p. 10, note 2 : « 2 dB/step @ 100 Hz and 10 kHz », courbes p. 5 prises avec 8,2 nF. Le code
//     donne donc le niveau À CES DEUX FRÉQUENCES, et le plateau va au-delà : ±14,2 dB pour ±12 (déduit).
//     [D] Hatari arrête le plateau à ±12 dB (dmaSnd.c:82-92 @ 36a8acf0), soit 9,9 dB à 100 Hz : écart voulu.
// À 0 dB (g = 1) : b0 = 1, b1 = a1 → transfert identité, d'où le bypass des appelants à 6/6.
static constexpr double kToneBassHz = 118.2763, kToneTrebleHz = 8438.756;   // avec C = 8,2 nF

// Plateau (dB) d'un étage d'inflexion f0 dont le gain vaut `dB` à la fréquence de référence fRef.
static double shelfPlateauDb(double dB, double fRef, double f0, bool lowShelf) {
    const double r = lowShelf ? fRef / f0 : f0 / fRef, r2 = r * r;
    const double g2 = std::pow(10.0, std::fabs(dB) / 10.0);        // boost ; la coupe est son inverse
    return std::copysign(10.0 * std::log10(g2 * (1.0 + r2) - r2), dB);
}

static void shelf1(bool lowShelf, double dB, double f0, double fs,
                   double& b0, double& b1, double& a1) {
    // M_PI n'est PAS standard (POSIX seulement) : MinGW ne le définit pas sans
    // _USE_MATH_DEFINES, et le build Windows échouait ici. Constante locale plutôt
    // qu'une macro conditionnelle — même valeur, aucune dépendance de plateforme.
    constexpr double kPi = 3.14159265358979323846;
    const double g = std::pow(10.0, dB / 20.0);
    const double t = std::tan(kPi * f0 / fs);
    if (lowShelf) {
        a1 = (g < 1.0) ? (t - g) / (t + g) : (t - 1.0) / (t + 1.0);
        b0 = (1.0 + a1) * (g - 1.0) / 2.0 + 1.0;
        b1 = (1.0 + a1) * (g - 1.0) / 2.0 + a1;
    } else {
        a1 = (g < 1.0) ? (g * t - 1.0) / (g * t + 1.0) : (t - 1.0) / (t + 1.0);
        b0 = 1.0 + (1.0 - a1) * (g - 1.0) / 2.0;
        b1 = a1 + (a1 - 1.0) * (g - 1.0) / 2.0;
    }
}

void DmaSound::applyTone(float* out, uint32_t frames, uint32_t sampleRate) {
    if ((mwBass_ == 6 && mwTreble_ == 6) || sampleRate == 0) return;   // 0/0 dB → bypass
    // Codes 0-12 → -12..+12 dB (pas de 2 dB) ; codes 13-15 SATURENT à +12 dB, comme la
    // table LMC1992_Bass_Treble_Table de Hatari ([D] dmaSnd.c:211-214 @ f0736b24) — sans ça les codes
    // 13-15 donnaient +14/+16/+18 dB. [B] LMC1992 TL/H/10789 p. 10, note 3 : hors table, « may
    // result in erroneous results » ; la fiche ne définit pas ces codes.
    const int bassCode = mwBass_   < 12 ? mwBass_   : 12;
    const int trebCode = mwTreble_ < 12 ? mwTreble_ : 12;
    const double bassDb = shelfPlateauDb((bassCode - 6) * 2.0, 100.0, kToneBassHz, true);
    const double trebDb = shelfPlateauDb((trebCode - 6) * 2.0, 10000.0, kToneTrebleHz, false);
    const double cap = bus_.machine == MachineType::MegaSte ? 8.2 / 4.7 : 1.0;
    double bb0, bb1, ba1, tb0, tb1, ta1;
    shelf1(true,  bassDb, kToneBassHz * cap, sampleRate, bb0, bb1, ba1);   // basses (Savinkoff)
    shelf1(false, trebDb, kToneTrebleHz * cap, sampleRate, tb0, tb1, ta1);    // aigus

    for (uint32_t i = 0; i < frames; ++i) {
        const double x = out[i];
        const double yb = bb0 * x + bb1 * bx1_ - ba1 * by1_;
        bx1_ = x;  by1_ = yb;
        const double yt = tb0 * yb + tb1 * tx1_ - ta1 * ty1_;
        tx1_ = yb; ty1_ = yt;
        out[i] = static_cast<float>(yt);
    }
}

// Idem que applyTone mais sur le tampon ENTRELACÉ L/R : les coefficients sont calculés
// une fois (basses+aigus identiques sur les deux canaux), chaque canal gardant son
// propre état de filtre (G = sans suffixe, D = *R_) pour ne pas mélanger les retards.
void DmaSound::applyToneStereo(float* st, uint32_t frames, uint32_t sampleRate) {
    if ((mwBass_ == 6 && mwTreble_ == 6) || sampleRate == 0) return;   // 0/0 dB → bypass
    const int bassCode = mwBass_   < 12 ? mwBass_   : 12;
    const int trebCode = mwTreble_ < 12 ? mwTreble_ : 12;
    const double bassDb = shelfPlateauDb((bassCode - 6) * 2.0, 100.0, kToneBassHz, true);
    const double trebDb = shelfPlateauDb((trebCode - 6) * 2.0, 10000.0, kToneTrebleHz, false);
    const double cap = bus_.machine == MachineType::MegaSte ? 8.2 / 4.7 : 1.0;
    double bb0, bb1, ba1, tb0, tb1, ta1;
    shelf1(true,  bassDb, kToneBassHz * cap, sampleRate, bb0, bb1, ba1);
    shelf1(false, trebDb, kToneTrebleHz * cap, sampleRate, tb0, tb1, ta1);

    for (uint32_t i = 0; i < frames; ++i) {
        // Canal gauche (état sans suffixe).
        const double xl = st[2 * i];
        const double ybl = bb0 * xl + bb1 * bx1_ - ba1 * by1_;
        bx1_ = xl;  by1_ = ybl;
        const double ytl = tb0 * ybl + tb1 * tx1_ - ta1 * ty1_;
        tx1_ = ybl; ty1_ = ytl;
        st[2 * i] = static_cast<float>(ytl);
        // Canal droit (état *R_).
        const double xr = st[2 * i + 1];
        const double ybr = bb0 * xr + bb1 * bx1R_ - ba1 * by1R_;
        bx1R_ = xr;  by1R_ = ybr;
        const double ytr = tb0 * ybr + tb1 * tx1R_ - ta1 * ty1R_;
        tx1R_ = ybr; ty1R_ = ytr;
        st[2 * i + 1] = static_cast<float>(ytr);
    }
}

// HPF sous-sonique appliqué au MIX YM+DMA (STE) — port de Subsonic_IIR_HPF_Left/Right
// ([D] sound.c:382-399 @ f0736b24, pôle 1 − 64/32768) tel qu'appelé par DmaSnd_Apply_LMC AVANT
// gains + tonalité ([D] dmaSnd.c:699,706 @ f0736b24). Sur ST le HPF reste DANS la chaîne YM
// ([D] sound.c:1744 @ f0736b24) ; sur STE le YM entre BRUT dans le mix (YM2149::setHpfBypass) et
// c'est le MÉLANGE — composante continue du DMA comprise — qui est filtré ici.
// ⚠ [B] Schéma STE C300780-001 rév. A, f. 5 : les vraies liaisons coupent plus bas (déduit : 47 µF
// sur 1,8 kΩ, vers 2 Hz pour le YM ; 47 µF sur 100 kΩ, 0,03 Hz pour le DMA).
// États NON sérialisés : transitoire de rendu (<0,1 s), format save-state inchangé.
void DmaSound::applyHpfStereo(float* st, uint32_t frames) {
    constexpr double pole = 1.0 - 64.0 / 32768.0;
    for (uint32_t i = 0; i < frames; ++i) {
        const double xl = st[2 * i], xr = st[2 * i + 1];
        const double yl = xl - hpfX1L_ + pole * hpfY0L_;
        hpfX1L_ = xl; hpfY0L_ = yl; st[2 * i]     = static_cast<float>(yl);
        const double yr = xr - hpfX1R_ + pole * hpfY0R_;
        hpfX1R_ = xr; hpfY0R_ = yr; st[2 * i + 1] = static_cast<float>(yr);
    }
}

// Variante MONO (chemin WASM legacy) : même pôle, état gauche seul.
void DmaSound::applyHpfMono(float* out, uint32_t frames) {
    constexpr double pole = 1.0 - 64.0 / 32768.0;
    for (uint32_t i = 0; i < frames; ++i) {
        const double x = out[i];
        const double y = x - hpfX1L_ + pole * hpfY0L_;
        hpfX1L_ = x; hpfY0L_ = y; out[i] = static_cast<float>(y);
    }
}

// Facteur ×2 des gains LMC — port de Hatari [D] dmaSnd.c:1152-1153/1460-1461 @ f0736b24 :
// « lmc1992.left_gain = leftVolume × masterVolume × 2/(65536²) ». Le ×2 compense
// la DEMI-amplitude du YM en STE (table `YM_OUTPUT_LEVEL>>1` chez Hatari ≙
// outScale_ 0.5 ici, marge anti-saturation pour le DMA) : à volume LMC plein
// (init TOS), le YM STE ressort à PLEINE amplitude, identique au YM ST. Sans ce
// ×2, le YM STE jouait 6 dB sous le ST (S3, cf. docs/HATARI_DIVERGENCES.md).
static constexpr double kLmcMakeup = 2.0;

// [B] LMC1992 TL/H/10789 p. 10, Table I : volume 000000 = −80 dB, 10100X = 0 dB ; faders X00000 =
// −40 dB, X1010X = 0 dB ; 2 dB par pas. Ordre des étages (Fig. 3) : sélecteur, tonalité, volume,
// faders ; au-delà de 41 et de 21, codes non définis, rendus à 0 dB.
float DmaSound::masterGain() const {
    // Pas de 2 dB ; valeurs au-delà du max = 0 dB. Sortie mono → moyenne G/D.
    const double mdB = (mwMaster_ >= 40 ? 0 : (mwMaster_ - 40) * 2);
    const double ldB = (mwLeft_   >= 20 ? 0 : (mwLeft_   - 20) * 2);
    const double rdB = (mwRight_  >= 20 ? 0 : (mwRight_  - 20) * 2);
    const double gL = std::pow(10.0, (mdB + ldB) / 20.0) * kLmcMakeup;
    const double gR = std::pow(10.0, (mdB + rdB) / 20.0) * kLmcMakeup;
    return static_cast<float>((gL + gR) * 0.5);
}

// Gains linéaires par canal (volume maître × gauche / × droite) — réalisent le
// panoramique STE. Réf. Hatari : lmc1992.left_gain = leftVolume × masterVolume × 2.
float DmaSound::gainLeft() const {
    const double mdB = (mwMaster_ >= 40 ? 0 : (mwMaster_ - 40) * 2);
    const double ldB = (mwLeft_   >= 20 ? 0 : (mwLeft_   - 20) * 2);
    return static_cast<float>(std::pow(10.0, (mdB + ldB) / 20.0) * kLmcMakeup);
}
float DmaSound::gainRight() const {
    const double mdB = (mwMaster_ >= 40 ? 0 : (mwMaster_ - 40) * 2);
    const double rdB = (mwRight_  >= 20 ? 0 : (mwRight_  - 20) * 2);
    return static_cast<float>(std::pow(10.0, (mdB + rdB) / 20.0) * kLmcMakeup);
}

// FIR anti-repliement (1,2,1)/4 à état EXTERNE (cf. lowPassPull) — partagé par les
// deux canaux du chemin stéréo, chacun avec ses propres retards w0/w1.
static inline float fir121(float& w0, float& w1, int in, bool enabled) {
    const float x = float(in);
    const float y = enabled ? (w0 + 2.0f * w1 + x) : (w1 * 4.0f);
    w0 = w1; w1 = x;
    return y;
}

// Enregistre une transition de trame DMA datée au cycle frame-relatif courant (modèle
// push, cf. mixStereo). PLAY start (kind 0) latche start/end/mode/repeat ; STOP (kind 1)
// = effacement CPU du bit PLAY. Sans horloge câblée (headless/WASM) : no-op.
void DmaSound::recordEvent(uint8_t kind) {
    if (!cycleClock_) return;
    int64_t c = cycleClock_();
    if (c < 0) c = 0;
    events_.push_back({ uint32_t(c), kind, startAddr_, endAddr_, mode_, bool(ctrl_ & 0x02), uint64_t(capW_) });
}

// Repli SANS horloge push : aligne l'état audio sur l'état CPU live au début de trame.
// Reproduit l'ancien rendu « échantillonné par trame » (le bit PLAY pilote tout).
void DmaSound::syncAudioFromCpu() {
    if (playing_ && !aPlaying_) {                  // démarrage vu côté CPU → (re)cale l'audio
        aMode_ = mode_; aPhase_ = 0.0; aHaveCur_ = false;
    }
    aPlaying_ = playing_;
}

// Compteur de trame $FF8909/0B/0D — port exact de DmaSnd_GetFrameCount : on
// synchronise d'abord la consommation DAC + le fetch à l'instant émulé courant
// (≙ le Sound_Update en tête), puis on rend l'adresse de FETCH (le compteur
// matériel montre où le DMA LIT, en avance de la FIFO — ≤ 8 octets — sur le
// DAC). À l'ARRÊT, le vrai HW renvoie l'adresse de DÉBUT ([D] dmaSnd.c:756-759 @ f0736b24).
uint32_t DmaSound::liveCounter() {
    // Le compteur montre le fetch, et le fetch n'attend pas le HBL : il suit la FIFO dès que DE est fini.
    // [B] ST-4081 feuille 20 (ST4081S.PDF, sha256 935c4dd9) : SNDEN = HDE1 latché bas et SREQ, sur les
    // créneaux que le CPU n'a pas. [D] mcucontrol.v et sndcnt.v @ 4a6db7cc : tools/make_stcpu_snd.py, marches
    // de $FF890D dès le cycle 380, plus aucune entre DE-start et DE-end.
    // [D] Hatari DmaSnd_GetFrameCount @ f0736b24 ne refait le plein qu'au HBL : non retenu sur STE.
    // Profondeur de la FIFO : 4 mots, cf. armFrameEnd ([B] STE Developer Information Addendum 1989).
    if (playing_ && sched_) {
        updateDac();
        if (fetchWindowOpen && fetchWindowOpen()) fifoRefill();
    }
    if (!playing_) return startAddr_;                  // à l'arrêt : adresse de DÉBUT
    return curAddr_;
}

uint8_t DmaSound::read8(uint32_t addr) {
    if ((addr & 0xFF) >= 0x22 && (addr & 0xFF) <= 0x25) catchUpMicrowire();
    switch (addr & 0xFF) {
        // $FF8900 : registre MOT chez Hatari ([D] ioMemTabSTE.c:142 @ f0736b24) — la lecture pose
        // nDmaSoundControl en 16 bits, l'octet PAIR relit donc 0x00 (pas 0xFF) :
        // « move.w $FF8900,d0 » doit rendre $000x, pas $FF0x.
        case 0x00: return 0x00;
        case 0x01: return ctrl_;
        // $FF8920 : octet PAIR du registre Sound Mode Control, relu à ZÉRO.
        // [B] Atari, STE Developer Information Addendum, 25 mai 1989 (scan archive.org
        //     « STE_Developer_Addendum_May_25_1989 », table des registres) : « FF8920 0000
        //     0000 m000 00rr RW Sound Mode Control », quand les octets inutilisés voisins
        //     portent « ---- » (« do not contain anything useful »). Source STE.
        // [B] Atari TT030 Hardware Reference Manual, page « DMA SOUND SUBSYSTEM » (p. 26 du
        //     PDF, sha256 93c17bee) : « 8920 RW 0000 0000 a000 00bb » — l'octet haut est écrit
        //     en zéros explicites, là où les registres voisins portent « ---- ---- ».
        // [D] MiSTery gstshifter.v:96,125 @ 4a6db7c (sous-module gstmcu) : s_dout part de 0 et
        //     seul s_dout[7:0] est posé pour A=$10 → l'octet pair relit 0.
        // [D] Hatari ioMemTabSTE.c:162 @ f0736b24 ne l'intercepte pas (octet scratch relisible) :
        //     grade inférieur, non retenu. L'addendum ne donne pas de légende (« 0 » vaut-il
        //     « relu 0 » ou « écrire 0 » ?) : une lecture sur le fer reste le dernier mot.
        case 0x20: return 0x00;
        case 0x03: return uint8_t(startAddr_ >> 16);
        case 0x05: return uint8_t(startAddr_ >> 8);
        case 0x07: return uint8_t(startAddr_);
        // Compteur courant (position de lecture) : position LIVE cycle-exacte
        // dérivée de l'horloge émulée (cf. liveCounter — port DmaSnd_GetFrameCount
        // qui appelle Sound_Update en tête). À l'ARRÊT, le vrai HW renvoie
        // l'adresse de DÉBUT, pas la dernière position ([D] dmaSnd.c:756-759 @ f0736b24).
        case 0x09: return uint8_t(liveCounter() >> 16);
        case 0x0B: return uint8_t(liveCounter() >> 8);
        case 0x0D: return uint8_t(liveCounter());
        // Fin : la relecture passe par le second étage SFT (netlist 4081P14), verrou
        // transparent tant que SFRAME est bas (son arrêté) et figé à chaque début de
        // trame — pendant la lecture, une nouvelle fin écrite n'est visible qu'à la
        // trame suivante.
        // STE seulement (netlist) ; Mega STE : valeur écrite, comme Hatari.
        case 0x0F: return uint8_t((playing_ && steNetlist ? frameEndAddr_ : endAddr_) >> 16);
        case 0x11: return uint8_t((playing_ && steNetlist ? frameEndAddr_ : endAddr_) >> 8);
        case 0x13: return uint8_t(playing_ && steNetlist ? frameEndAddr_ : endAddr_);
        case 0x21: return mode_;
        case 0x22: return uint8_t(mwShift_ >> 8);     // microwire data : valeur EN COURS de shift
        case 0x23: return uint8_t(mwShift_);          // (→ 0 quand le transfert est fini)
        // Masque microwire : en ROTATION pendant le shift (cf. mwMaskRead) — un
        // programme qui polle $FF8924 voit le masque tourner puis revenir.
        case 0x24: return uint8_t(mwMaskRead() >> 8);
        case 0x25: return uint8_t(mwMaskRead());
        default:   return 0xFF;
    }
}

void DmaSound::write8(uint32_t addr, uint8_t v) {
    if ((addr & 0xFF) >= 0x22 && (addr & 0xFF) <= 0x25) {
        catchUpMicrowire();
        // Trace Microwire (NEOST_MW_TRACE=1) : chaque écriture data/mask, avec le
        // nombre de décalages restants (≠ 0 = écriture pendant un transfert).
        static const bool mwTrace = neost::env::get("NEOST_MW_TRACE") != nullptr;
        if (mwTrace)
            neost::log::err("Microwire write $FF89%02X=%02x width=%d steps=%d data=%04x mask=%04x cyc=%lld\n",
                            unsigned(addr & 0xFF), v, bus_.ioAccessWidth(), mwSteps_, mwData_, mwMask_,
                            (long long)(sched_ ? sched_->liveNow() : 0));
    }
    switch (addr & 0xFF) {
        case 0x01: {                                  // contrôle : play / repeat
            updateDac();                               // date l'état AVANT le changement (≙ Sound_Update
                                                       // en tête de DmaSnd_SoundControl_WriteWord)
            const bool wasPlaying = ctrl_ & 0x01;
            ctrl_ = v & (steNetlist ? 0x0F : 0x03);    // STE : 4 verrous ID0-3 relus (REGISTER.PIN) ;
                                                       // seuls play/repeat pilotent quelque chose
            if ((ctrl_ & 0x01) && !wasPlaying) {       // 0→1 : (re)démarre la trame
                dacLast_ = sched_ ? sched_->liveNow() : 0;
                dacRem_  = 0;                          // ≙ frameCounter_float = 0 au start
                phase_   = 0.0;                        // ≙ DmaInitSample : état de rééchantillonnage
                haveCur_ = false;                      // mono remis au SEUL front PLAY 0→1 (pas au relatch)
                startNewFrame();                       // latch + XSINT haut (gère start==end)
                if (playing_) recordEvent(0);          // PLAY daté (≙ DmaInitSample — pas au relatch repeat)
            } else if (!(ctrl_ & 0x01) && wasPlaying) { // bit play à 0 : arrêt
                NEOST_F("dmasnd.idle_dac_b");
                playing_ = false;
                recordEvent(1);                        // STOP daté (modèle push audio)
                setXsint(false);                       // arrêt : XSINT → BAS (la FIFO finit de se vider)
            }
            armFrameEnd();                             // trame (re)partie ou close : fin à redater
            break;
        }
        // [B] TT030 Hardware Reference Manual §V, DMA sound subsystem :
        // huit bits de poids fort sur TT. Le MCU STE en décode six.
        case 0x03: startAddr_ = (startAddr_ & 0x00FFFF) | ((uint32_t(v) << 16) & bus_.ramCycleMask()); break;
        case 0x05: startAddr_ = (startAddr_ & 0xFF00FF) | (uint32_t(v) << 8);  break;
        case 0x07: startAddr_ = (startAddr_ & 0xFFFF00) | (uint32_t(v) & 0xFE); break;
        case 0x0F: endAddr_   = (endAddr_   & 0x00FFFF) | ((uint32_t(v) << 16) & bus_.ramCycleMask()); break;
        case 0x11: endAddr_   = (endAddr_   & 0xFF00FF) | (uint32_t(v) << 8);  break;
        case 0x13: endAddr_   = (endAddr_   & 0xFFFF00) | (uint32_t(v) & 0xFE); break;
        // $FF8920 : octet pair sans bit écrivable, l'écriture est ignorée (cf. read8, [B] STE Developer Addendum 1989, manuel TT p. 26).
        case 0x20: break;
        // Mode : bit7 mono + bits0-1 fréquence, masque de relecture 0x83.
        // [B] Atari TT030 Hardware Reference Manual, page « DMA SOUND SUBSYSTEM »
        //     (p. 26 du PDF, sha256 93c17bee…) : « 8920 RW 0000 0000 a000 00bb Sound
        //     Mode Control » — bits 2-6 à zéro. Le son DMA du TT est celui du STE ;
        //     la transcription du STE Developer Addendum (« STe Programming info »,
        //     comp.sys.atari.st.tech, 13 fév. 1991) donne le même « m000 00rr ».
        // [D] MAME atarist.cpp:589 @ ce391499 et MiSTery gstshifter.v:125,159 @ 4a6db7cc
        //     concordent (0x83).
        // [D] Hatari dmaSnd.c:1017 @ f0736b24 garde les bits 2-3 (0x8F, « only bits
        //     that exist on a real STE », sans source) : écart assumé, grade inférieur.
        // La consommation due est datée à l'ANCIENNE cadence avant le changement, et
        // le passage mono → stéréo réaligne la FIFO sur frontière paire.
        case 0x21: {
            updateDac();
            const uint8_t newMode = v & 0x83;
            if ((mode_ & 0x80) && !(newMode & 0x80)) fifoSetStereo();
            if (newMode != mode_) { mode_ = newMode; recordEvent(2); armFrameEnd(); }   // MODE daté ; cadence DAC changée
            break;
        }
        // Microwire : mots 16 bits ($FF8922 data, $FF8924 mask). Pendant un
        // transfert EN COURS (shift), les écritures data/mask sont IGNORÉES.
        // [D] Hatari dmaSnd.c:1195-1206 et 1238-1244 @ f0736b24 : « Only update, if no
        //     shift is in progress ».
        // [D] MiSTery gstshifter.v:332-367 @ gstmcu 4a6db7cc : une écriture data relance le
        //     transfert avec la nouvelle donnée ; une écriture mask l'ARRÊTE (commits gstmcu
        //     d90a1dca puis 05cf1df0 du 2020-01-21, « Systematic Error does it »).
        // [A] Systematic Error (Imagina, 1993, STE), logiciel réel validé sur matériel — cas
        //     tranché dans docs/CASE_STUDIES.md. Sa routine d'init ($F1AC) envoie trois
        //     commandes par « move.w #$7ff,$ff8924 / cmpi.w #$7ff,$ff8924 / bne / move.w
        //     (a0)+,$ff8922 » : l'écriture du masque tombe 28 cycles après la donnée
        //     précédente, en plein décalage. Ce qu'elle prouve : après cette écriture, le
        //     masque finit par relire la valeur écrite, sinon la démo reste bloquée. Une
        //     puce qui prendrait le masque sans arrêter ni relancer le transfert le
        //     laisserait tourné de 13 crans : exclu. Ignorer (Hatari, ici) et arrêter
        //     (MiSTery) passent tous deux ; ils ne diffèrent que par la commande
        //     interrompue ($048C, aigus +12 dB) : appliquée ici, perdue sous MiSTery.
        // [B] Atari, STE Developer Information Addendum, 25 mai 1989, § « MICROWIRE Interface » :
        //     « Subsequent writes to the data and mask registers are blocked until sending is
        //     complete. » Ignorer, donc, pour la donnée comme pour le masque : l'arrêt de MiSTery
        //     n'est pas suivi.
        case 0x22:
            if (mwSteps_ == 0) {
                // L'autre octet vient du registre visible, déjà décalé à zéro
                // après la commande précédente (Hatari : IoMem_ReadWord).
                mwData_ = uint16_t((mwShift_ & 0x00FF) | (v << 8));
                // Accès OCTET isolé (move.b $FF8922) : Hatari intercepte la donnée
                // Microwire en SIZE_WORD ([D] ioMemTabSTE.c:164 @ f0736b24) — TOUT accès écriture,
                // même octet, déclenche le transfert avec (octet haut neuf | octet
                // bas ancien) ([D] dmaSnd.c:1195-1204 @ f0736b24). L'accès MOT (write16 → 2 write8)
                // ne démarre que sur l'octet BAS (case 0x23), mot complet posé.
                if (bus_.ioAccessWidth() == 1) {
                    mwShift_ = mwData_;
                    if (sched_) { mwSteps_ = 16; sched_->schedule(Scheduler::MICROWIRE, sched_->liveNow() + 8); }
                    else        { mwShift_ = 0; decodeMicrowire(); }
                }
            }
            break;
        case 0x23:
            // Écriture de l'octet bas de la donnée (mot complet) → démarre un
            // transfert série Microwire (16 décalages de 8 cycles, cf. Hatari
            // DmaSnd_MicrowireData_WriteWord). $FF8922 lira la valeur décalée
            // jusqu'à 0, puis decodeMicrowire(). Sans scheduler → décodage immédiat.
            if (mwSteps_ == 0) {
                // En accès mot, le haut vient d'être posé sans déclenchement.
                // En accès octet, reprendre le haut visible après les shifts.
                const uint16_t previous = bus_.ioAccessWidth() == 1 ? mwShift_ : mwData_;
                mwData_ = uint16_t((previous & 0xFF00) | v);
                mwShift_ = mwData_;
                if (sched_) { mwSteps_ = 16; sched_->schedule(Scheduler::MICROWIRE, sched_->liveNow() + 8); }
                else        { mwShift_ = 0; decodeMicrowire(); }
            }
            break;
        case 0x24: if (mwSteps_ == 0) mwMask_ = uint16_t((mwMask_ & 0x00FF) | (v << 8)); break;
        case 0x25: if (mwSteps_ == 0) mwMask_ = uint16_t((mwMask_ & 0xFF00) | v); break;
        default: break;                                // compteur courant : lecture seule
    }
}

// Filtre anti-repliement du canal DMA — port du DmaSnd_LowPassFilter d'Hatari
// ([D] dmaSnd.c:1316-1349 @ f0736b24) : FIR 3 points (1,2,1)/4 appliqué à CHAQUE octet tiré à la
// cadence DMA quand elle dépasse la fréquence de sortie hôte (50066 Hz → 48 kHz :
// sans lui, le repliement siffle). Filtre coupé : simple retard d'un échantillon
// (×4), pour garder gain et latence constants — le /4 est appliqué au mixage,
// comme le « Divide by 4 to account for DmaSnd_LowPassFilter » d'Hatari.
// ⚠ STE : [B] Addendum STE d'Atari (25 mai 1989), p. PDF 22 : quatre pôles commutés à 40 % de la
//     fréquence d'échantillonnage, puis deux pôles à 16 kHz ; schéma C300780-001 rév. A, f. 5 :
//     MF4, puis deux étages 10 kΩ ∥ 1 nF. Le FIR ne les reproduit pas : écart voulu (TODO).
// TT : [B] Atari, schéma TT030/32 C301762-001 (cartouche REV « 1 », 7 mai 1990), SHA-256
//     e9c28f0e…, f. 8 : chaque voie passe du DAC0802 (U801/U808) au convertisseur courant →
//     tension (LF347 U803A/D), puis par un MF4-100 (U802/U809, filtre passe-bas Butterworth du
//     4ᵉ ordre à capacités commutées) dont l'horloge (br. 2) est FCLK, br. 25 du SNDSHIFTR U800,
//     puis par deux étages LF347 (R804/R802 10 kΩ, C810 1 nF…), une liaison 47 µF et le LMC1992.
//     [B] TT030 Field Service Manual C302483-001 rév. B § 2.3.2.2 : quatre pôles à 40 % de la
//     fréquence d'échantillonnage, puis deux pôles à 15 kHz.
// [F] NeoST garde pour le TT le FIR (1,2,1)/4 d'Hatari, comme pour le STE (TODO « Filtre de
//     sortie du son DMA », non modélisé par décision). La fréquence de FCLK selon le mode n'est
//     écrite nulle part. [B] déduit : MF4-100 = horloge/coupure 100:1 (National, MF4, TL/H/5064, déc. 1994, p. 1),
//     coupure à 40 % de fs, donc FCLK = 40 × fs, soit 2,0135 MHz à 50 337 Hz. Tranché par : FCLK relevée à
//     l'oscilloscope sur un TT à chaque fréquence d'échantillonnage, ou la netlist du SNDSHIFTR.
float DmaSound::lowPassPull(float in, bool enabled) {
    const float x = in;
    const float y = enabled ? (lpW0_ + 2.0f * lpW1_ + x) : (lpW1_ * 4.0f);
    lpW0_ = lpW1_;
    lpW1_ = x;
    return y;
}

void DmaSound::mix(float* out, uint32_t frames, uint32_t sampleRate) {
    const float ymK = lmcYmFactor();
    if ((!playing_ && capAvail() == 0) || sampleRate == 0) {     // DMA au repos : YM seul, via le LMC
        if (ymK != 1.0f) for (uint32_t i = 0; i < frames; ++i) out[i] *= ymK;
        return;
    }
    const double inc    = dacHz(bus_, mode_) / sampleRate;   // pas de rééchantillonnage
    const bool   stereo = !(mode_ & 0x80);                    // bit7=0 → stéréo entrelacé
    const bool lowPass  = dacHz(bus_, mode_) > double(sampleRate);   // anti-repliement

    // Registre de mixage du LMC1992 (commande 0) : part du YM selon lmcYmFactor, DMA ou non.
    for (uint32_t i = 0; i < frames; ++i) {
        if (!haveCur_) {                                      // 1er échantillon de la trame
            int l, r;
            if (capPullLR(stereo, l, r)) {
                // Moyenne en flottant : une paire de somme impaire conserve son
                // demi-échantillon, comme la moyenne des deux voies FIR stéréo.
                dmaCur_  = lowPassPull((l + r) * 0.5f, lowPass);
                haveCur_ = true;
            }
        }
        const float dma = (dmaCur_ / 4.0f / 128.0f) * kDmaGain;   // /4 = gain du FIR
        out[i] = out[i] * ymK + dma;                          // YM2149 (via le LMC) + DMA
        phase_ += inc;
        while (phase_ >= 1.0) {                                // avance dans le flux capturé
            int l, r;
            if (!capPullLR(stereo, l, r)) {
                if (!playing_) {                               // flux drainé, DMA arrêté → reste = YM
                    for (uint32_t j = i + 1; j < frames; ++j) out[j] *= ymK;
                    return;
                }
                // Sous-alimenté transitoire : tient l'échantillon. La dette est
                // PLAFONNÉE à 1 octet — sinon le rattrapage SAUTERAIT des octets
                // en rafale au retour du flux (rendu déformé : octets « mangés »).
                phase_ = 1.0;
                break;
            }
            phase_ -= 1.0;
            // Octet suivant tiré à la cadence DMA → filtré ICI (pas à la cadence
            // hôte) : c'est ce qui fait l'anti-repliement.
            dmaCur_ = lowPassPull((l + r) * 0.5f, lowPass);
        }
    }
}

// Rend `count` échantillons stéréo (entrelacés dans `st`) depuis l'état AUDIO (aXxx_),
// qu'il avance en CONSOMMANT le flux capturé (cap_) — les octets ont été figés au
// fetch par le cœur (FIFO au faisceau), l'audio ne relit plus la RAM. `ym` est aligné
// sur le 1er échantillon du segment. DMA inactif ET flux drainé → YM recopié L=R.
void DmaSound::mixSegment(float* st, const float* ym, uint32_t count, uint32_t sampleRate, float dmaGain) {
    // DMA inactif ET plus rien à drainer AVANT le prochain événement → YM seul (L=R).
    // C'est capRenderAvail (borné) et non capAvail : avant un PLAY de milieu de trame,
    // l'anneau contient déjà les octets que le DAC tirera APRÈS l'écriture PLAY.
    const float ymK = lmcYmFactor();                          // part du YM (LMC1992), DMA ou non
    if ((!aPlaying_ && capRenderAvail() == 0) || sampleRate == 0) {
        for (uint32_t i = 0; i < count; ++i) { st[2 * i] = ym[i] * ymK; st[2 * i + 1] = ym[i] * ymK; }
        return;
    }
    const double inc    = dacHz(bus_, aMode_) / sampleRate;
    const bool   stereo = !(aMode_ & 0x80);
    const bool lowPass  = dacHz(bus_, aMode_) > double(sampleRate);

    for (uint32_t i = 0; i < count; ++i) {
        if (!aHaveCur_) {                                     // 1er octet du flux (≙ DmaInitSample)
            int l, r;
            if (capPullLR(stereo, l, r)) {
                dmaCurL_ = fir121(lpW0L_, lpW1L_, l, lowPass);
                dmaCurR_ = fir121(lpW0R_, lpW1R_, r, lowPass);
                aHaveCur_ = true;
            }
        }
        const float dl = (dmaCurL_ / 4.0f / 128.0f) * kDmaGain * dmaGain;
        const float dr = (dmaCurR_ / 4.0f / 128.0f) * kDmaGain * dmaGain;
        st[2 * i] = ym[i] * ymK + dl; st[2 * i + 1] = ym[i] * ymK + dr;
        aPhase_ += inc;
        while (aPhase_ >= 1.0) {
            int l, r;
            if (!capPullLR(stereo, l, r)) {
                if (!aPlaying_) {                              // flux drainé, DMA arrêté → YM sur le reste
                    aHaveCur_ = false;
                    for (uint32_t j = i + 1; j < count; ++j) { st[2 * j] = ym[j] * ymK; st[2 * j + 1] = ym[j] * ymK; }
                    return;
                }
                // Sous-alimenté transitoire : tient l'échantillon. Dette PLAFONNÉE
                // à 1 octet — sans le plafond, le rattrapage sauterait des octets
                // en rafale au retour du flux (les fins de trame « mangeaient »
                // le début du lot suivant, mesuré sur l'étalon make_dmasnd_test).
                aPhase_ = 1.0;
                break;
            }
            aPhase_ -= 1.0;
            dmaCurL_ = fir121(lpW0L_, lpW1L_, l, lowPass);
            dmaCurR_ = fir121(lpW0R_, lpW1R_, r, lowPass);
        }
    }
}

// Version stéréo « push » : rejoue les transitions PLAY/STOP de la trame à leur cycle
// exact (segments entre événements), comme YM2149::synthesizeFrame. Sans horloge
// câblée : repli sur un segment unique aligné sur l'état CPU live (ancien comportement).
void DmaSound::mixStereo(float* st, const float* ym, uint32_t frames, uint32_t sampleRate, int64_t frameCycles, float dmaGain) {
    if (!cycleClock_) {                                       // repli legacy (pas de timeline)
        syncAudioFromCpu();
        mixSegment(st, ym, frames, sampleRate, dmaGain);
        return;
    }
    if (frameCycles <= 0) frameCycles = 1;
    uint32_t pos = 0;
    for (const DmaEvent& e : events_) {
        uint32_t off = uint32_t(int64_t(e.cycle) * frames / frameCycles);
        if (off > frames) off = frames;
        // Le segment qui PRÉCÈDE l'événement ne consomme que les octets capturés avant
        // lui (e.capW) : pas d'octets post-PLAY rendus en avance, pas d'octets du
        // nouveau MODE lus à l'ancien format. Un reliquat non consommé (rendu un peu
        // plus lent que le DAC) reste dans l'anneau et passe au segment suivant.
        capLimit_ = e.capW;
        if (off > pos) { mixSegment(st + 2 * pos, ym + pos, off - pos, sampleRate, dmaGain); pos = off; }
        // Changement mono ↔ stéréo : le reliquat capturé à l'ANCIEN format (quelques
        // octets, arrondi des offsets de segment) est jeté. En nombre impair, il décalait
        // d'un octet toutes les paires stéréo suivantes — voies gauche et droite
        // inversées jusqu'à la fin de la lecture, rien ne les réalignant.
        if (e.kind != 1 && ((e.mode ^ aMode_) & 0x80)) {
            if (capR_ < e.capW) capR_ = size_t(e.capW < capW_ ? e.capW : uint64_t(capW_));
            aPhase_ = 0.0; aHaveCur_ = false;
        }
        if (e.kind == 0) {                                    // PLAY start (0→1) : recale la cadence
            aPlaying_ = true; aMode_ = e.mode;
            aPhase_ = 0.0; aHaveCur_ = false;                 // ≙ DmaInitSample : 1er octet frais
        } else if (e.kind == 1) {                             // STOP (effacement CPU du bit PLAY) :
            aPlaying_ = false;                                // le flux capturé résiduel se draine
        } else {                                              // MODE : nouvelle cadence / mono-stéréo
            aMode_ = e.mode;
        }
    }
    capLimit_ = UINT64_MAX;                                   // dernier segment : tout le flux
    if (pos < frames) mixSegment(st + 2 * pos, ym + pos, frames - pos, sampleRate, dmaGain);
    events_.clear();
    // Reliquat BORNÉ. Le rendu peut tirer un peu moins que le DAC n'a capturé : dans le
    // GUI le servo AudioPacer retire quelques échantillons hôte par trame pour suivre le
    // quartz de la carte son, et chaque retrait laissait des octets non lus qui
    // s'accumulaient jusqu'à la taille de l'anneau (~650 ms de retard sur le YM et
    // l'image). Au-delà de ~5 ms on jette l'excédent, par paires pour garder la parité
    // stéréo. Sans servo (headless, étalons) le reliquat reste à 0-2 octets : inactif.
    {
        const bool   stereo = !(aMode_ & 0x80);
        const size_t perSec = size_t(dacHz(bus_, aMode_)) * (stereo ? 2u : 1u);
        size_t keep = perSec / 200;
        if (keep < 16) keep = 16;
        const size_t avail = capRenderAvail();
        if (avail > keep) capR_ += (avail - keep) & ~size_t(1);
    }
}
