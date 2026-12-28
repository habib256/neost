// =============================================================================
//  MachinePresets.hpp — Les modèles d'Atari tels qu'ils ont été vendus.
//
//  Demande de l'auteur (2026-12-09) : choisir en un clic « 520 ST », « Mega STE »,
//  « Falcon030 à 68040 »… depuis la barre d'outils du GUI, et le même choix complet
//  dans la page web. Une table unique, ici, dans le cœur (sans GUI, sans E/S) : le GUI,
//  la page web (exportée par main_web.cpp) et le selftest la lisent.
//
//  Un profil fixe le modèle, la ST-RAM, la RAM rapide, le processeur du Falcon, le
//  moniteur livré avec la machine et la famille de TOS. Le TOS exact est choisi par le
//  frontal parmi ses ROM (core/TosChoice.hpp, pickTosForMachine).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "core/MachineType.hpp"
#include "core/TosChoice.hpp"

namespace neost {

// Moniteur branché par le profil. Color = SC1224 sur ST/STE, moniteur couleur VGA
// (PTC1426) sur TT ; Vga/Rgb/Tv = moniteurs du Falcon ; Mono = SM124 ou ECL du TT.
enum class PresetMonitor { Color, Mono, Vga, Rgb, Tv };

struct MachinePreset {
    const char*   id;          // identifiant stable : neost.cfg, ?profile= de la page web
    const char*   label;       // libellé de l'interface (anglais)
    MachineType   machine;
    const char*   mem;         // ST-RAM, au format de parseRamBytes (« 512k », « 4m »)
    int           fastRamMiB;  // TT-RAM du TT, RAM rapide du Falcon accéléré ; 0 = aucune
    FalconCpu     falconCpu;   // Falcon seulement
    int           falconMhz;   // Falcon seulement : 16 ou 32
    // Coprocesseur flottant tel que livré : support du Mega STE et du Falcon030 peuplé ou
    // vide (fpu=), modèle de la FPU des 68030 (fpu_model=). Le TT a toujours la sienne,
    // le 68040 l'a dans la puce : seul le modèle compte pour eux.
    bool          fpu;
    const char*   fpuModel;    // « 68882 » ou « 68881 »
    PresetMonitor monitor;
    // Falcon : mot Vsetmode de démarrage écrit dans la NVRAM (octets 28-29), 0 = celui du
    // TOS. Les ST, STE et TT n'ont pas de mot vidéo en NVRAM : leur TOS choisit d'après
    // le moniteur, puis le bureau suit son INF.
    uint16_t      falconBootMode;
    bool          emuTosOnly;  // aucun TOS Atari ne démarre ce profil tel quel
    const char*   note;        // une ligne pour l'infobulle (anglais)
    const char* workstationDir = nullptr;  // dossier du bureau FreeMiNT sous workstations/
};

inline bool isWorkstationPreset(const MachinePreset& p) { return p.workstationDir != nullptr; }

// Les profils, dans l'ordre du menu.
const MachinePreset* machinePresets(std::size_t& count);

// Profil d'identifiant `id`, ou nullptr.
const MachinePreset* findMachinePreset(const std::string& id);

// Profil qui décrit la machine courante, ou nullptr (réglage manuel). `fastRamMiB` est
// la TT-RAM ou la RAM rapide du Falcon, `falconCpu` n'est lu que sur Falcon, `socketFpu`
// (support peuplé) sur le Mega STE et le Falcon030 seulement.
const MachinePreset* matchMachinePreset(MachineType m, std::size_t ramBytes, int fastRamMiB,
                                        FalconCpu falconCpu, int falconMhz, bool socketFpu);

// TOS à démarrer pour le modèle `p` parmi `cands` (indice, -1 si aucun) :
//  1. le TOS d'Atari d'origine du modèle, dans l'ordre de préférence de sa famille
//     (le plus récent d'abord : 1.04 pour les ST, 1.62 pour les STE, 2.06 pour le Mega
//     STE, 3.06 pour le TT, 4.04 pour le Falcon) ;
//  2. à défaut, l'EmuTOS de la taille du modèle (192 Ko ST, 256 Ko STE, 512 Ko TT/Falcon).
// À version égale : le pays de `cur` (la ROM courante, nullptr si inconnue), puis sa
// fréquence (PAL/NTSC), puis l'ordre de `cands`. Le Falcon 040 ne prend qu'EmuTOS.
int pickTosForPreset(const MachinePreset& p, const TosInfo* cur, const std::vector<TosInfo>& cands);

// Le modèle a-t-il un support ou une carte de FPU à peupler (Mega ST, Mega STE, Falcon030 à 68030) ?
bool presetHasFpuSocket(const MachinePreset& p);

// Identifiant du moniteur pour falcon_monitor= et ?monitor= (« vga », « rgb », « tv »),
// nullptr hors Falcon. Mono se règle par mono= (GUI) ou le bouton Screen (web).
const char* presetFalconMonitorId(PresetMonitor m);

}  // namespace neost
