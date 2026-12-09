// =============================================================================
//  MachinePresets.cpp — Table des modèles (cf. MachinePresets.hpp).
//
//  Mémoires et moniteurs :
//  [E] Nom commercial Atari : le nombre donne la RAM livrée (520 = 512 Ko, 1040 =
//      1 Mo) ; Mega ST et Mega STE en 4 Mo, leur plus grande version (Mega ST4, Mega STE 4).
//      Tranché par : un catalogue Atari daté.
//  [B] TT030 Field Service Manual § 2.2.4 : ST-RAM de 2, 4 ou 10 Mo (repris de
//      web/shell.html). TT-RAM de 16 Mo : [E] carte Atari de 4 ou 16 Mo, idem.
//  [B] Falcon030 Service Guide C303062-001 § 1.0-1.1 : 1, 4 ou 14 Mo (idem).
//  [E] Moniteur : SC1224 couleur pour les ST/STE, moniteur couleur VGA pour le TT et le
//      Falcon030 (le plus répandu des deux qu'accepte le Falcon ; RGB et TV restent dans
//      la page Screen).
//  Coprocesseurs, tels que livrés :
//  [B] TT030 Field Service Manual rév. B § 2.2.2 : MC68882 de série (docs/TT_BRINGUP.md).
//  [B] Atari Falcon030 Service Guide C303062-001 § 1.0-1.1 : FPU optionnelle, support PLCC
//      vide à la livraison (docs/FALCON_BRINGUP.md) ; le DSP56001 est de série.
//  [E] Mega STE : support du MC68881/68882 vide, la FPU vendue en option avec sa PAL
//      (Wikipedia « Atari MEGA STE », computinghistory.org.uk, consultés le 2026-12-09).
//      Tranché par : le manuel de l'utilisateur du Mega STE.
//  [E] ST, STE et Mega ST : aucun support ; le Mega ST prenait la carte SFP004 sur son bus
//      d'extension (forum AtariAge t=192508), que NeoST n'émule pas.
//  [B] M68040 User's Manual : FPU intégrée au 68040.
//  [F] Falcon030 à 68040 : 68040 générique à 32 MHz, 14 Mo + 64 Mo de RAM rapide, ce
//      qu'ataboot sonde sur ce profil (linux/README.md) ; ce n'est PAS un modèle de
//      l'Afterburner040 (docs/FALCON_BRINGUP.md). Seul EmuTOS 512 Ko le démarre : un
//      TOS 4 d'Atari attend le pilote de la carte (AB40_*.PRG).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/MachinePresets.hpp"

#include <iterator>

namespace neost {
namespace {

constexpr MachinePreset kPresets[] = {
    {"520st", "520 ST", MachineType::St, "512k", 0, FalconCpu::Mc68030, 16, false, "68882",
     PresetMonitor::Color, false, "68000 8 MHz, 512 KB, no FPU, colour monitor"},
    {"1040st", "1040 ST", MachineType::St, "1m", 0, FalconCpu::Mc68030, 16, false, "68882",
     PresetMonitor::Color, false, "68000 8 MHz, 1 MB, no FPU, colour monitor"},
    {"megast", "Mega ST", MachineType::MegaSt, "4m", 0, FalconCpu::Mc68030, 16, false, "68882",
     PresetMonitor::Color, false, "68000 8 MHz, 4 MB, blitter, no FPU, colour monitor"},
    {"520ste", "520 STE", MachineType::Ste, "512k", 0, FalconCpu::Mc68030, 16, false, "68882",
     PresetMonitor::Color, false, "68000 8 MHz, 512 KB, blitter, DMA sound, no FPU, colour monitor"},
    {"1040ste", "1040 STE", MachineType::Ste, "1m", 0, FalconCpu::Mc68030, 16, false, "68882",
     PresetMonitor::Color, false, "68000 8 MHz, 1 MB, blitter, DMA sound, no FPU, colour monitor"},
    {"megaste", "Mega STE", MachineType::MegaSte, "4m", 0, FalconCpu::Mc68030, 16, false, "68882",
     PresetMonitor::Color, false, "68000 16 MHz + cache, 4 MB, FPU socket empty, colour monitor"},
    {"tt", "TT030", MachineType::Tt, "4m", 16, FalconCpu::Mc68030, 16, true, "68882",
     PresetMonitor::Color, false, "68030 32 MHz, 68882 FPU, 4 MB + 16 MB TT-RAM, VGA"},
    {"falcon", "Falcon 030", MachineType::Falcon, "4m", 0, FalconCpu::Mc68030, 16, false, "68882",
     PresetMonitor::Vga, false, "68030 16 MHz, DSP56001, FPU socket empty, 4 MB, VGA"},
    {"falcon040", "Falcon 040", MachineType::Falcon, "14m", 64, FalconCpu::Mc68040, 32, false, "68882",
     PresetMonitor::Vga, true, "68040 32 MHz with its FPU, DSP56001, 14 MB + 64 MB fast RAM, VGA, EmuTOS"},
};

std::size_t ramOf(const MachinePreset& p) { return machineRamBytes(p.machine, parseRamBytes(p.mem)); }

}  // namespace

const MachinePreset* machinePresets(std::size_t& count) {
    count = std::size(kPresets);
    return kPresets;
}

const MachinePreset* findMachinePreset(const std::string& id) {
    for (const auto& p : kPresets)
        if (id == p.id) return &p;
    return nullptr;
}

const MachinePreset* matchMachinePreset(MachineType m, std::size_t ramBytes, int fastRamMiB,
                                        FalconCpu falconCpu, int falconMhz, bool socketFpu) {
    for (const auto& p : kPresets) {
        if (p.machine != m || ramOf(p) != ramBytes) continue;
        if (presetHasFpuSocket(p) && p.fpu != socketFpu) continue;
        if ((m == MachineType::Tt || m == MachineType::Falcon) && p.fastRamMiB != fastRamMiB) continue;
        if (m == MachineType::Falcon && (p.falconCpu != falconCpu || p.falconMhz != falconMhz)) continue;
        return &p;
    }
    return nullptr;
}

bool presetHasFpuSocket(const MachinePreset& p) {
    return p.machine == MachineType::MegaSte
        || (p.machine == MachineType::Falcon && p.falconCpu == FalconCpu::Mc68030);
}

const char* presetFalconMonitorId(PresetMonitor m) {
    switch (m) {
        case PresetMonitor::Vga: return "vga";
        case PresetMonitor::Rgb: return "rgb";
        case PresetMonitor::Tv:  return "tv";
        default:                 return nullptr;
    }
}

}  // namespace neost
