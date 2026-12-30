// =============================================================================
//  StePads.hpp — Joypads / paddles / lightpen STE et Mega STE ($FF9200-$FF9222).
//
//  Port fidèle de Hatari `joy.c` (Joy_StePadButtons_DIPSwitches_ReadWord,
//  Joy_StePadMulti_ReadWord, Joy_StePadAnalogX/Y, Joy_SteLightpenX/Y) et de la
//  table de routage `ioMemTabSTE.c`. Présent UNIQUEMENT sur STE / Mega STE (le ST
//  d'origine faute en $FF9200).
//
//  Le STE expose deux connecteurs « enhanced joypad » (A et B), chacun derrière le
//  même MULTIPLEXEUR : le programme écrit un masque de sélection de lignes dans
//  $FF9202 (latch `select_`), puis lit l'état correspondant en $FF9200 (boutons
//  feu) et $FF9202 (directions + boutons numérotés). Un JOYPAD complet a un pavé
//  directionnel (4 directions), un bouton FEU et des boutons A/B/C/OPTION/PAUSE +
//  un pavé numérique 0-9/#/*. NeoST ne reçoit qu'un joystick ST simple par port
//  (directions + 1 feu), comme Hatari quand une manette « ordinaire » est branchée
//  sur le port STE → seules les lignes « directions » et le bouton FEU/A sont
//  alimentées ; les boutons B/C/OPTION/pavé restent au repos (relâchés).
//
//  Repère des octets ST d'une manette (cf. Hatari joy.h, ATARIJOY_BITMASK_*) :
//    bit0 = HAUT, bit1 = BAS, bit2 = GAUCHE, bit3 = DROITE, bit7 = FEU.
//
//  Manette complète (Jagpad / PowerPad) : `readButtonsDip` et `readDirections`
//  reçoivent en plus les boutons des deux pads (masque JAG_*, rangé comme le
//  `Joy_GetFireButtons` d'Hatari). Ces boutons sont une ENTRÉE posée à chaque trame
//  par le frontend (Bus::setStePadButtons), hors du bloc sérialisé ci-dessous : son
//  format (28 octets) ne change pas. Sans frontend qui les pose, ils valent 0 et le
//  comportement est celui d'un joystick simple.
//
//  Branchement de l'entrée : `setJoystick(joy0, joy1)` reçoit le MÊME état que
//  l'IKBD (Ikbd::setJoystick) — pad A = port « jeux » (1), pad B = port 0 (souris).
//  C'est exactement le mapping d'Hatari, qui alimente JOYID_JOYPADA/B depuis la
//  config manette globale.
//
//  Multiplexage (joy.c) — `select_` = mot écrit en $FF9202 :
//    - nibble bas (bits 0-3) → pad A, nibble haut (bits 4-7) → pad B ;
//    - une ligne est ACTIVE quand son bit de sélection vaut 0 (logique inversée) ;
//    - $FF9202.read : ligne « directions » (bit i = 0) → 4 bits directions inversés ;
//    - $FF9200.read : ligne « directions » → bouton FEU (et PAUSE) ; les lignes
//      B/C/OPTION renvoient leurs boutons respectifs.
//
//  DIP switches Mega STE (octet HAUT de $FF9200, cf. ioMemTabSTE.c) : logique
//  inversée (bit 0 = switch ON). Switch 7 (bit 6) ON = lecteur HD 1.44 monté ;
//  switch 8 (bit 7) ON = son DMA DÉSACTIVÉ. Défaut Hatari = 0xBF (HD monté, son DMA
//  actif, switches 1-6 OFF). Le STE simple n'a pas de DIP → octet haut = 0xFF.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>
#include "core/StateArchive.hpp"

class StePads {
public:
    // Les booléens de cette classe sont relus EN BLOC (`ar(stePads)` dans Bus) : la
    // normalisation de StateArchive::operator() ne les voit pas — elle ne s'applique
    // qu'aux `bool` passés seuls (cf. sa note de portée). Un octet valant autre chose
    // que 0 ou 1 dans un bool est un COMPORTEMENT INDÉFINI, pas une valeur vraie.
    void fixSerializedBools(StateArchive& ar) { ar.fixBools(megaSte_, hasAnalog_[0], hasAnalog_[1], oe_); }

    // Validation des sorties de sélection ([B] ST-4081 feuille 10,
    // ST4081S.PDF, sha256 935c4dd9, portes PA004, PA007, PA008 et PA012) :
    // bascule JOYWE_N mise à 1 au RESET et par toute LECTURE de l'octet bas $FF9203,
    // remise à 0 seulement par une ÉCRITURE de cet octet. Inactive, aucune rangée
    // n'est sélectionnée : tout se lit au repos. STE seulement (pas de netlist Mega STE).
    void resetSelect() { oe_ = false; }
    void noteLowByteRead() { oe_ = false; }
    // Bits d'un octet joystick ST (cf. Hatari joy.h, ATARIJOY_BITMASK_*).
    enum : uint8_t { UP = 0x01, DOWN = 0x02, LEFT = 0x04, RIGHT = 0x08, FIRE = 0x80 };

    // Boutons d'une manette complète (Jagpad), un bit chacun.
    // [B] STE Developer Addendum, Atari, 25 mai 1989, p. 5 « Joy sticks » (sha256
    //     e7797ba8…, extern/datasheets/STE_Developer_Addendum_1989.pdf) : $FF9200
    //     (boutons) et $FF9202 (lignes) sont lus directement par le 68000, et les lignes
    //     écrites en $FF9202 sont pilotées jusqu'à la lecture suivante. La fiche ne donne
    //     pas la matrice de la manette Jaguar.
    // [D] Hatari src/joy.c @ 36a8acf0 (Joy_KeyToButton, Joy_StePadButtons_DIPSwitches_
    //     ReadWord, Joy_StePadMulti_ReadWord) : rangée 0 = Pause et A sur $FF9201,
    //     directions sur $FF9202 ; rangée 1 = B, puis *, 7, 4, 1 ; rangée 2 = C, puis 0,
    //     8, 5, 2 ; rangée 3 = Option, puis #, 9, 6, 3. L'ordre des bits ci-dessous est
    //     celui d'Hatari, pour que les décalages (>> 13, >> 9, >> 5) restent les siens.
    // [A] Mesure tierce sur un vrai STE (JOYTEST, github.com/stephane-perez/
    //     joystick-tester, docs/fr/NOTES.md, lu le 2026-12-03) : rangée 0 = directions en
    //     bits 8-11 de $FF9202, Pause en bit 0 et A en bit 1 de $FF9200 ; rangées 1, 2, 3 =
    //     B, C, Option en bit 1 ; tout actif à 0. Même relevé : une lecture de $FF9202
    //     masque les boutons à la lecture suivante de $FF9200 (c'est la bascule JOYWE_N
    //     ci-dessus ; Hatari ne le fait pas).
    // [D] Document tiers, pas un émulateur : « The Atari Enhanced Joystick Ports FAQ »
    //     @ v0.90, 24 septembre 1996 (gamesx.com/controldata/ejp_faq.htm), tableau des
    //     groupes 4 à 1 : même matrice, pavé compris (*, 7, 4, 1 / 0, 8, 5, 2 / #, 9, 6, 3
    //     sur les bits 8-11), port B sur les bits 2-3 et 12-15. Le pavé n'a que cette
    //     source et Hatari : pas de mesure.
    enum : uint32_t {
        JAG_A = 1u << 0, JAG_B = 1u << 1, JAG_C = 1u << 2, JAG_OPTION = 1u << 3, JAG_PAUSE = 1u << 4,
        JAG_HASH = 1u << 5, JAG_9 = 1u << 6, JAG_6 = 1u << 7, JAG_3 = 1u << 8,
        JAG_0 = 1u << 9, JAG_8 = 1u << 10, JAG_5 = 1u << 11, JAG_2 = 1u << 12,
        JAG_STAR = 1u << 13, JAG_7 = 1u << 14, JAG_4 = 1u << 15, JAG_1 = 1u << 16,
    };

    // Valeur des DIP switches Mega STE (octet haut de $FF9200). 0xBF = HD monté +
    // son DMA actif (logique inversée, switch 7/bit6 = 0 → HD ; switch 8/bit7 = 1
    // → son DMA actif). Fidèle à IoMemTabMegaSTE_DIPSwitches_Read d'Hatari.
    static constexpr uint8_t MEGASTE_DIP = 0xBF;

    // État joystick hôte → pads STE. `joy0` = port 0 (souris) → pad B,
    // `joy1` = port 1 (« jeux ») → pad A. Octets ST (UP/DOWN/LEFT/RIGHT/FIRE).
    // `megaSte` indique si la machine possède les DIP switches.
    void setMegaSte(bool v) { megaSte_ = v; }
    void setJoystick(uint8_t joy0, uint8_t joy1) { padA_ = joy1; padB_ = joy0; }

    // --- $FF9202 : latch de sélection des lignes du multiplexeur (mot) ----------
    // Écrit par le programme avant de lire $FF9200/$FF9202. Hatari latche le MOT
    // entier (nSteJoySelect = IoMem_ReadWord(0xff9202)) ; les bits de sélection
    // utiles sont dans l'octet BAS ($FF9203) : `& 0x0f` (pad A), `& 0xf0` (pad B).
    void writeSelectWord(uint16_t v) { select_ = v; }
    void writeSelectByte(uint32_t addr, uint8_t v) {
        if (addr & 1) { select_ = uint16_t((select_ & 0xFF00) | v); oe_ = true; }   // $FF9203 (octet bas)
        else          select_ = uint16_t((select_ & 0x00FF) | (v << 8));   // $FF9202 (octet haut)
    }
    uint16_t select() const { return select_; }
    // Sélection vue par le multiplexeur : sorties invalides → aucune rangée ($FF).
    uint16_t sel() const { return (oe_ || megaSte_) ? select_ : uint16_t(select_ | 0x00FF); }

    // --- Lectures (renvoient le MOT entier, comme Hatari IoMem_WriteWord) -------
    // L'appelant (Bus) extrait l'octet voulu selon l'adresse (big-endian).

    // $FF9200.w : boutons feu (octet bas) + DIP switches Mega STE (octet haut).
    // `btnA`/`btnB` : boutons JAG_* tenus sur les pads A et B (0 = joystick simple).
    // Plusieurs rangées sélectionnées ensemble mettent leurs interrupteurs en parallèle :
    // un bit tombe si un bouton de l'UNE des rangées est tenu.
    // [D] Document tiers : Enhanced Joystick Ports FAQ v0.90 (cf. JAG_*), « Xav's Hint
    //     #2 » — écrire $FFF8 puis lire $FF9200 : le bit 1 tombe pour A, B OU C. Hatari
    //     (joy.c @ 36a8acf0, chaîne else-if) ne garde que la première rangée : NeoST s'en
    //     écarte ici, à dessein. Non mesuré ; faux avec un Team Tap, non émulé.
    uint16_t readButtonsDip(uint32_t btnA = 0, uint32_t btnB = 0) const {
        uint16_t nData = 0xFF;                       // boutons relâchés (actif bas)

        // Pad A (port 1). Une ligne est active quand son bit de sélection = 0.
        if ((sel() & 0x0F) != 0x0F) {
            const uint32_t b = fireButtons(padA_) | btnA;   // bit0 = bouton A (= FEU ST)
            if (!(sel() & 0x1)) {                  // ligne « directions/A »
                if (b & JAG_A) nData &= ~2;          // bouton A pressé → bit1 bas
                if (b & JAG_PAUSE) nData &= ~1;      // PAUSE → bit0 bas
            }
            if (!(sel() & 0x2) && (b & JAG_B)) nData &= ~2;
            if (!(sel() & 0x4) && (b & JAG_C)) nData &= ~2;
            if (!(sel() & 0x8) && (b & JAG_OPTION)) nData &= ~2;
        }

        // Pad B (port 0). Bits de sélection dans le nibble haut.
        if ((sel() & 0xF0) != 0xF0) {
            const uint32_t b = fireButtons(padB_) | btnB;
            if (!(sel() & 0x10)) {                 // ligne « directions/A »
                if (b & JAG_A) nData &= ~8;          // bouton A pad B → bit3 bas
                if (b & JAG_PAUSE) nData &= ~4;
            }
            if (!(sel() & 0x20) && (b & JAG_B)) nData &= ~8;
            if (!(sel() & 0x40) && (b & JAG_C)) nData &= ~8;
            if (!(sel() & 0x80) && (b & JAG_OPTION)) nData &= ~8;
        }

        // Octet haut : DIP switches Mega STE, sinon 0xFF (STE simple, pas de DIP).
        const uint8_t dip = megaSte_ ? MEGASTE_DIP : 0xFF;
        return uint16_t((dip << 8) | (nData & 0xFF));
    }

    // $FF9202.w : directions + boutons numérotés des deux pads (multiplexés).
    // Hatari renvoie (nData << 8) | 0x00FF : l'info utile est dans l'octet HAUT
    // ($FF9202), l'octet bas ($FF9203) reste à 0xFF.
    // Rangées 1-3 : le pavé de la manette (cf. JAG_*), un quartet par rangée. Rangées
    // sélectionnées ensemble : interrupteurs en parallèle (cf. readButtonsDip).
    uint16_t readDirections(uint32_t btnA = 0, uint32_t btnB = 0) const {
        uint16_t nData = 0xFF;

        // Pad A → nibble bas de nData (lignes sélectionnées par bits 0-3).
        if ((sel() & 0x0F) != 0x0F) {
            unsigned held = 0;                     // interrupteurs fermés, actif haut
            if (!(sel() & 0x1)) held |= stickData(padA_);   // ligne « directions »
            if (!(sel() & 0x2)) held |= btnA >> 13;         // *, 7, 4, 1
            if (!(sel() & 0x4)) held |= btnA >> 9;          // 0, 8, 5, 2
            if (!(sel() & 0x8)) held |= btnA >> 5;          // #, 9, 6, 3
            nData = uint16_t((nData & 0xF0) | (~held & 0x0F));
        }

        // Pad B → nibble haut de nData.
        if ((sel() & 0xF0) != 0xF0) {
            unsigned held = 0;
            if (!(sel() & 0x10)) held |= stickData(padB_);  // ligne « directions »
            if (!(sel() & 0x20)) held |= btnB >> 13;
            if (!(sel() & 0x40)) held |= btnB >> 9;
            if (!(sel() & 0x80)) held |= btnB >> 5;
            nData = uint16_t((nData & 0x0F) | ((~held & 0x0F) << 4));
        }

        return uint16_t((nData << 8) | 0x00FF);
    }

    // $FF9211/13/15/17 : paddles / axes analogiques STE (octet) — port de
    // Joy_GetStickAnalogData : plage $04 (butée min) .. $43 (butée max), neutre
    // $24. [B] Sur la carte (schéma STE C300780-001 rév. A f. 5 ; ST-4081 f. 31-32), chaque axe est un LM556 mesuré par
    // un compteur de 8 bits à 500 kHz : un joystick numérique n'y agit pas. [F] Valeur à vide : cf. TODO « Paddles du STE ».
    // Deux sources, comme Hatari :
    //  - axes ANALOGIQUES hôte (manette, cf. setAnalog) si le frontend en fournit
    //    (mode JOYSTICK_REALSTICK : val = MIN + (upos>>8)/4 sur l'axe 16 bits) ;
    //  - sinon, dérivés du joystick NUMÉRIQUE du pad (gauche/haut → MIN,
    //    droite/bas → MAX, repos → MID), comme le mode clavier d'Hatari.
    static constexpr uint8_t ANALOG_MIN = 0x04;
    static constexpr uint8_t ANALOG_MID = 0x24;
    static constexpr uint8_t ANALOG_MAX = 0x43;

    // Axes hôte du pad (`pad` 0 = A/$9211-13, 1 = B/$9215-17), valeurs −1..+1.
    void setAnalog(int pad, float x, float y) {
        analog_[pad & 1][0] = x;
        analog_[pad & 1][1] = y;
        hasAnalog_[pad & 1] = true;
    }

    uint8_t readAnalog(uint32_t addr) const {
        const int  pad   = ((addr & 0x0F) >= 0x5) ? 1 : 0;   // $9211/13 = A, $9215/17 = B
        const bool xAxis = ((addr & 0x3) == 0x1);             // $..1/..5 = X, $..3/..7 = Y
        if (hasAnalog_[pad]) {
            // Port exact de la conversion REALSTICK d'Hatari : axe −32768..32767
            // → MIN + (octet haut de l'axe non signé) / 4 → $04..$43.
            float f = analog_[pad][xAxis ? 0 : 1];
            if (f < -1.f) f = -1.f; else if (f > 1.f) f = 1.f;
            int pos = static_cast<int>(f * 32767.f);
            const unsigned upos = static_cast<unsigned>(32768 + pos);
            return uint8_t(ANALOG_MIN + ((upos & 0xFF00) >> 8) / ANALOG_MIN);
        }
        const uint8_t st = pad ? padB_ : padA_;               // repli numérique
        if (st & (xAxis ? LEFT : UP))    return ANALOG_MIN;
        if (st & (xAxis ? RIGHT : DOWN)) return ANALOG_MAX;
        return ANALOG_MID;
    }

    // $FF9220/22 : lightpen X/Y (mot). Non supporté (comme Hatari) → 0.
    uint16_t readLightpen() const { return 0x0000; }

private:
    // Octet directions+feu d'un pad au format ST (cf. Joy_GetStickData). NeoST
    // fournit déjà cet octet (UP/DOWN/LEFT/RIGHT/FIRE) → renvoyé tel quel.
    static uint8_t stickData(uint8_t st) { return st; }

    // Boutons feu façon Joy_GetFireButtons : bit0 = bouton A (= FEU d'un joystick
    // simple). Les boutons B/C/OPTION/PAUSE n'existent pas sur un joystick simple.
    static uint32_t fireButtons(uint8_t st) { return (st & FIRE) ? JAG_A : 0u; }

    uint16_t select_ = 0;        // latch $FF9202 (masque de sélection des lignes)
    uint8_t  padA_   = 0;        // pad A = port 1 (« jeux »)
    uint8_t  padB_   = 0;        // pad B = port 0 (souris)
    bool     megaSte_ = false;   // possède les DIP switches motherboard
    // Bourrage EXPLICITE et initialisé : StePads est sérialisée d'un bloc (ar(stePads)),
    // et 5 octets de bourrage implicite partaient non initialisés dans chaque save-state
    // (même raison et même méthode que Fpu::pad0_). Offsets et sizeof inchangés.
    bool     oe_ = false;        // v54 : JOYWE (validation de la sélection), cf. resetSelect
    [[maybe_unused]] uint8_t pad0_[2] = {};   // 6..7 : bool → float aligné sur 4
    float    analog_[2][2] = {{0.f, 0.f}, {0.f, 0.f}};   // axes hôte X/Y par pad (−1..+1)
    bool     hasAnalog_[2] = {false, false};             // setAnalog appelé → mode réel
    [[maybe_unused]] uint8_t pad1_[2] = {};                        // 26..27 : queue, alignement 4 (cf. pad0_)
};
static_assert(sizeof(StePads) == 28, "StePads : format de save-state (bloc de 28 octets, bourrage explicite)");
