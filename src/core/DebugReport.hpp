// =============================================================================
//  DebugReport.hpp — Vues texte du débogueur : 68030 (registres de contrôle, PMMU,
//  coprocesseur) et puces propres au TT et au Falcon (DSP56001, VIDEL, Crossbar,
//  second MFP, SCU, SCC, NCR 5380 et DMAC, IDE, horloge et NVRAM).
//
//  Une vue = un texte en anglais, rendu par des accesseurs SANS effet de bord : la même
//  chaîne alimente la fenêtre « Chips » du GUI et `--inspect-at` du headless, ce qui rend
//  chaque vue vérifiable par tools/check_headless_options.py. Rien ici n'écrit dans la
//  machine, sauf nvramStore (éditeur des réglages, action explicite de l'utilisateur).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

class Machine;

namespace neost::debugreport {

// Vues proposées pour ce modèle, dans l'ordre d'affichage : cpu, mmu, fpu (68030),
// dsp, videl, crossbar, ide (Falcon), mfp, mfp2 (TT), scu (Mega STE, TT), scc, scsi, rtc.
std::vector<std::string> views(const Machine& m);
// Vrai si `view` existe sur ce modèle.
bool available(const Machine& m, const std::string& view);
// Texte de la vue (lignes terminées par '\n'). Vue inconnue ou absente : une ligne qui
// le dit. `translate` : adresses logiques à traduire dans la vue « mmu ».
std::string report(Machine& m, const std::string& view, const std::vector<uint32_t>& translate = {});

// Traduction d'une adresse logique par la PMMU, pour les codes de fonction données et
// programme, utilisateur et superviseur ; une ligne par adresse.
std::string translationLine(Machine& m, uint32_t logical);

// --- NVRAM (octets 14-63 de l'horloge : MC146818 du TT, NVRAM du Falcon) -----------------
// Indices dans le tableau = adresse de l'horloge − 14 ; la somme de contrôle est aux
// indices 48 (complément) et 49 (somme des indices 0-47).
using NvramImage = std::array<uint8_t, 50>;
bool nvramLoad(Machine& m, NvramImage& out);
// Écrit l'image après avoir refait la somme de contrôle (sinon TOS la jugerait fausse et
// reprendrait ses valeurs d'usine). Faux si la machine n'a pas de NVRAM.
bool nvramStore(Machine& m, NvramImage img);
bool nvramChecksumOk(const NvramImage& img);
void nvramFixChecksum(NvramImage& img);
// Noms des langues de TOS (code pays) ; "?" hors table.
const char* tosLanguageName(unsigned code);
// Décodage du mot de mode vidéo (Vsetmode) de la NVRAM du Falcon.
std::string falconModeText(uint16_t mode);

}  // namespace neost::debugreport
