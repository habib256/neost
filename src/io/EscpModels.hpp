// =============================================================================
//  EscpModels.hpp — ce que chaque imprimante Epson 9 aiguilles sait faire.
//
//  Une FX-80 ne connaît pas ESC $ ; une RX-80 n'a pas de taquets réglables ; seules la
//  JX-80 et l'EX-800 ont un ruban de couleur. Le jeu de commandes de chaque modèle vient
//  d'un tableau, recopié par un outil et non à la main :
//  [B] Epson, « ESC/P Reference Manual », éd. de décembre 1997, « Command Table »,
//      « 9-Pin Printers », p. T-22 à T-37 — une colonne par imprimante. Dépouillé par
//      tools/escp_model_table.py, dont la sortie est le bloc `kEscpModels` ci-dessous.
//  [B] Même manuel, « Feature Summary », fiches des modèles EX-800 (F-88), FX-80 (F-90),
//      JX-80 (F-112), LX-800, LX-810 (F-120), ActionPrinter 2000 et RX-80 (F-138) :
//      année, vitesse, qualité courrier (NLQ), couleur.
//  [B] FX-80 : ESC !, ESC #, ESC % et ESC & manquent à ce tableau, mais son propre manuel les
//      documente (Epson, « FX-80/FX-100 User's Manual, Volume 1 », © 1984, p. PDF 90 (73),
//      259 (242), 222 (205) et 217 (200)). Le manuel de la machine l'emporte ; l'outil les
//      ajoute. Il peut décrire une révision postérieure à 1983.
//  [B] Deux cases corrigées, où le tableau se contredit (ESC H et ESC Z) : LX-800 User's Manual,
//      1987, p. A-24 et A-31 (p. PDF 100 et 107). [F] De même pour les LX-810 et ActionPrinter 2000,
//      dont le manuel n'a pas été lu : cf. tools/escp_model_table.py.
//
//  Ce sont les modèles dont MAME décrit le firmware (src/devices/bus/centronics/
//  epson_*.cpp). NeoST n'exécute pas ces firmwares : il interprète le flux ESC/P.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>

struct EscpModel {
    const char* key;                       // nom en ligne de commande et dans neost.cfg
    uint64_t escLow, escHigh;              // bit c : la commande ESC c existe (c < 64, puis c − 64)
    uint8_t densities;                     // bit m : la densité m de ESC * existe (C-179)
    uint16_t countries;                    // bit n : le jeu international n de ESC R existe (C-82)
    const char* name;
    uint16_t year;
    uint16_t draftCps;                     // vitesse en brouillon à 10 cpi (fiche du modèle)
    bool nlq;                              // qualité courrier (ESC x)
    bool color;                            // ruban de couleur (ESC r)
    bool fx80Manual;                       // règles propres au manuel FX-80 de 1984 (EscpPrinter.cpp)

    constexpr bool hasEsc(uint8_t c) const {
        return c < 64 ? (escLow >> c & 1) != 0 : c < 128 ? (escHigh >> (c - 64) & 1) != 0 : false;
    }
};

// Sortie de tools/escp_model_table.py (clé, commandes ESC, densités, jeux), complétée
// des dernières colonnes, relevées sur la fiche de chaque modèle. Le premier est
// le modèle par défaut.
inline constexpr EscpModel kEscpModels[] = {
    {"fx80", 0xF7FFA46A0000C000ull, 0x0009160446BFFFFFull, 0x7F, 0x01FF, "Epson FX-80", 1983, 160, false, false, true},   // 56 commandes ESC
    {"rx80", 0x133F24000000C000ull, 0x0008306006BFFDEBull, 0x7F, 0x07FF, "Epson RX-80", 1983, 100, false, false, false},   // 40 commandes ESC
    {"jx80", 0xF7FFA4000000C000ull, 0x000D160446BFFFFFull, 0x7F, 0x07FF, "Epson JX-80", 1983, 160, false, true, false},   // 53 commandes ESC
    {"lx800", 0x97FFA4220200C000ull, 0x0118382656BFFFFFull, 0x7F, 0x1FFF, "Epson LX-800", 1987, 150, true, false, false},   // 57 commandes ESC
    {"ex800", 0xF7FFA47B0200C000ull, 0x011D1E0256BFFFFFull, 0xFF, 0x1FFF, "Epson EX-800", 1987, 250, true, true, false},   // 64 commandes ESC
    {"lx810", 0x97FFA4220200C000ull, 0x0118182656BFFFFFull, 0x7F, 0x1FFF, "Epson LX-810", 1990, 150, true, false, false},   // 56 commandes ESC
    {"ap2000", 0x97FFA4220200C000ull, 0x0118382656BFFFFFull, 0x7F, 0x1FFF, "Epson ActionPrinter 2000", 1990, 150, true, false, false},   // 57 commandes ESC
};
inline constexpr int kEscpModelCount = int(sizeof kEscpModels / sizeof kEscpModels[0]);
