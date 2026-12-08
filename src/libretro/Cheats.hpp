// =============================================================================
//  Cheats.hpp — Codes de triche du cœur libretro (retro_cheat_set / retro_cheat_reset).
//
//  Une triche est une écriture en RAM répétée avant chaque trame émulée, comme une
//  cartouche « Action Replay » qui reposerait sa valeur à chaque VBL. Le module ne
//  dépend ni de libretro.h ni de Machine : il reçoit des banques de RAM (pointeur,
//  taille, adresse 68000 de leur premier octet) et les écrit directement, sans passer
//  par le Bus (aucun effet de bord MMIO, aucun cycle consommé).
//
//  Formats acceptés (hexadécimal, `$` ou `0x` permis devant chaque nombre) :
//    AAAAAA:VV          un octet          AAAAAA:VVVV      un mot (grand-boutiste)
//    AAAAAA:VVVVVVVV    un long mot       AAAAAA=VV        idem avec `=`
//    AAAAAA VV          adresse et valeur séparées par une espace
//    AAAAAA?CC:VV       écrit VV seulement si la RAM vaut CC (même taille que VV)
//  La taille vient du nombre de chiffres de la valeur : 1-2 → octet, 3-4 → mot,
//  5-8 → long mot. Plusieurs codes dans une entrée : séparés par une espace, `+`,
//  `;`, `,` ou une fin de ligne (forme des fichiers .cht de RetroArch).
//
//  Déterminisme : l'ensemble actif est ordonné par index, appliqué à l'identique sur
//  les trames montrées et cachées (anticipation, netplay). Les triches ne sont PAS dans
//  l'état : une reprise d'état rend la RAM de l'état, puis la trame suivante réécrit
//  les valeurs des triches actives.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace neost::lr {

// Une écriture élémentaire, décodée d'un code.
struct CheatWrite {
    uint32_t addr = 0;          // adresse 68000 du premier octet
    uint8_t  bytes = 1;         // 1, 2 ou 4
    uint32_t value = 0;
    bool     conditional = false;
    uint32_t compare = 0;       // valeur attendue en RAM (forme AAAAAA?CC:VV)
};

// Une banque de RAM vue par les triches : la ST-RAM à 0, la TT-RAM à $01000000.
struct CheatBank {
    uint8_t*    data = nullptr;
    std::size_t size = 0;
    uint32_t    base = 0;
};

// Décode `code` en écritures. Faux, et `err` dit pourquoi (en anglais), si UN des codes
// de l'entrée est illisible : une entrée à moitié appliquée tromperait le joueur.
bool parseCheat(const std::string& code, std::vector<CheatWrite>& out, std::string& err);

class Cheats {
public:
    void reset() { entries_.clear(); }
    // Pose ou retire l'entrée `index`. Faux si le code est refusé (`err` renseigné) ;
    // l'entrée précédente de même index est alors retirée. Les adresses sont vérifiées
    // contre `banks` (la RAM de la machine courante).
    bool set(unsigned index, bool enabled, const std::string& code,
             const std::vector<CheatBank>& banks, std::string& err);
    // Écrit les valeurs actives. Une écriture hors des banques (machine redémarrée avec
    // moins de RAM) est ignorée.
    void apply(const std::vector<CheatBank>& banks) const;
    std::size_t activeCount() const { return entries_.size(); }

private:
    std::map<unsigned, std::vector<CheatWrite>> entries_;
};

}  // namespace neost::lr
