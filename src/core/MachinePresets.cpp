// =============================================================================
//  MachinePresets.cpp — Table des modèles (cf. MachinePresets.hpp).
//
//  Mémoires et moniteurs :
//  [B] Atari 520ST/1040ST Field Service Manual, janv. 1987, p. PDF 5 (impr. 1.1) : 520ST
//      512 Ko, 1040ST 1 Mo ; STe Field Service Manual rév. A § 2.0, p. 5 : idem 520/1040 STE.
//  [B] Schéma Atari Mega ST4 C100166 rév. 9, feuille 6 (p. PDF 8) : 32 puces de 1 Mbit, 4 Mo.
//  [B] Mega STE Owner's Manual rév. B, 1991, p. PDF 4 (impr. 1-1) : 2 ou 4 Mo selon le modèle.
//      NeoST prend la plus grande version de ces deux machines (choix du profil).
//  [B] TT030 Field Service Manual § 2.2.4 : ST-RAM de 2, 4 ou 10 Mo (repris de
//      web/shell.html). TT-RAM de 16 Mo : même §, p. PDF 7 (impr. 6), carte de 4 ou 16 Mo.
//  [B] Falcon030 Service Guide C303062-001 § 1.0-1.1 : 1, 4 ou 14 Mo (idem).
//  Choix du profil NeoST. SC1224 couleur pour les ST/STE et VGA pour
//  le TT et le Falcon030. Les autres sorties restent dans la page Screen.
//  Coprocesseurs, tels que livrés :
//  [B] TT030 Field Service Manual rév. B § 2.2.2 : MC68882 de série (docs/TT_BRINGUP.md).
//  [B] Atari Falcon030 Service Guide C303062-001 § 1.0-1.1 : FPU optionnelle, support PLCC
//      vide à la livraison (docs/FALCON_BRINGUP.md) ; le DSP56001 est de série.
//  [B] Mega STE : FPU 68881/68882 en option (Owner's Manual rév. B, p. PDF 77, impr. E-1),
//      vendue en kit avec sa PAL C301903-001 (Coprocessor Installation Kit, 1991, p. PDF 3,
//      impr. 1). Une nomenclature Atari (Techpubs, MSTEADDE.BOM, fichier du 29 juin 1992)
//      liste aussi des cartes mères avec coprocesseur : le support vide du profil est le cas de base.
//  [B] Mega ST : carte SFP004 (68881 à 16 MHz) sur le connecteur d'extension interne, posée
//      par un revendeur (feuille SFP004, 1988, p. PDF 9) : en option (fpu=), absente du profil livré.
//  [B] ST et STE : aucun coprocesseur ni support dans le « Main System » (520ST/1040ST Service
//      Manual, § 2, p. PDF 11 ; STe Field Service Manual C302481-001 rév. A, § 2.1, p. 5).
//  [B] M68040 User's Manual : FPU intégrée au 68040.
//  Résolution de démarrage du Falcon sur VGA : 640 × 480 en 16 couleurs, mot $001A
//  ([C] EmuTOS desk/deskrez.c:60-81 @ 05285e51, VIDEL_80COL|VIDEL_4BPP, plus VGA). Le profil
//  choisit ce mode pour le confort de lecture, indépendamment de la NVRAM d'usine.
//  Choix de NeoST, Falcon030 à 68040 : 68040 générique à 32 MHz, 14 Mo + 64 Mo de RAM rapide, ce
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
     PresetMonitor::Color, 0, false, "68000 8 MHz, 512 KB, no FPU, colour monitor"},
    {"1040st", "1040 ST", MachineType::St, "1m", 0, FalconCpu::Mc68030, 16, false, "68882",
     PresetMonitor::Color, 0, false, "68000 8 MHz, 1 MB, no FPU, colour monitor"},
    {"megast", "Mega ST", MachineType::MegaSt, "4m", 0, FalconCpu::Mc68030, 16, false, "68882",
     PresetMonitor::Color, 0, false, "68000 8 MHz, 4 MB, blitter, no FPU, colour monitor"},
    {"520ste", "520 STE", MachineType::Ste, "512k", 0, FalconCpu::Mc68030, 16, false, "68882",
     PresetMonitor::Color, 0, false, "68000 8 MHz, 512 KB, blitter, DMA sound, no FPU, colour monitor"},
    {"1040ste", "1040 STE", MachineType::Ste, "1m", 0, FalconCpu::Mc68030, 16, false, "68882",
     PresetMonitor::Color, 0, false, "68000 8 MHz, 1 MB, blitter, DMA sound, no FPU, colour monitor"},
    {"megaste", "Mega STE", MachineType::MegaSte, "4m", 0, FalconCpu::Mc68030, 16, false, "68882",
     PresetMonitor::Color, 0, false, "68000 16 MHz + cache, 4 MB, FPU socket empty, colour monitor"},
    {"tt", "TT030", MachineType::Tt, "4m", 16, FalconCpu::Mc68030, 16, true, "68882",
     PresetMonitor::Color, 0, false, "68030 32 MHz, 68882 FPU, 4 MB + 16 MB TT-RAM, VGA"},
    {"falcon", "Falcon 030", MachineType::Falcon, "4m", 0, FalconCpu::Mc68030, 16, false, "68882",
     PresetMonitor::Vga, 0x001A, false, "68030 16 MHz, DSP56001, FPU socket empty, 4 MB, VGA 640 x 480"},
    {"dfb1", "Falcon030 + DFB1 50 MHz", MachineType::Falcon, "14m", 64, FalconCpu::Dfb1, 50, false, "68882",
     PresetMonitor::Vga, 0x001A, false, "68030 50 MHz, 14 MB + 64 MB local SDRAM, DSP56001, VGA"},
    {"falcon040", "Falcon 040", MachineType::Falcon, "14m", 64, FalconCpu::Mc68040, 32, false, "68882",
     PresetMonitor::Vga, 0x001A, true, "68040 32 MHz with its FPU, DSP56001, 14 MB + 64 MB fast RAM, VGA 640 x 480, EmuTOS"},
    {"ws-ocean", "NeoST Workstation 1440x900 Ocean", MachineType::Falcon, "14m", 64, FalconCpu::Mc68040, 32, false, "68882",
     PresetMonitor::Vga, 0x001A, true, "FreeMiNT, XaAES and TeraDesk, fVDI 1440 x 900, 32-bit", "Ocean"},
    {"ws-graphite", "NeoST Workstation 1920x1080 Graphite", MachineType::Falcon, "14m", 64, FalconCpu::Mc68040, 32, false, "68882",
     PresetMonitor::Vga, 0x001A, true, "FreeMiNT, XaAES and TeraDesk, fVDI 1920 x 1080, 32-bit", "Graphite"},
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
        // La RAM et le processeur ne permettent pas d'identifier un disque personnel.
        if (isWorkstationPreset(p) || p.machine != m || ramOf(p) != ramBytes) continue;
        if (presetHasFpuSocket(p) && p.fpu != socketFpu) continue;
        if ((m == MachineType::Tt || m == MachineType::Falcon) && p.fastRamMiB != fastRamMiB) continue;
        if (m == MachineType::Falcon && (p.falconCpu != falconCpu || p.falconMhz != falconMhz)) continue;
        return &p;
    }
    return nullptr;
}

// Versions de TOS livrées par famille, de la plus récente à la plus ancienne (mêmes
// préférences que core/TosChoice.hpp, « TOS d'origine de la machine »). Un autre TOS qui
// démarre le modèle (2.06 sur un STE) vient après.
// [B] Atari TT030 TOS Release Notes, 3e éd., 6 sept. 1991, p. 12 : « Mega TOS 1.02 », « Rainbow
//     TOS 1.04 », « STE TOS 1.06 », « STE TOS 1.62 », « TT TOS 3.01 » (première version du TT).
// [B] Documents de travail Atari (Techpubs) : Mega STE, TOS 2.05 dans MSTEADDE.BOM (fichier du
//     29 juin 1992), 2.06 par l'ECO 1413 (15 janv. 1992, MSTEADDE.ECO) ; TT, 3.05 dans TOS_DIAG.DOC
//     (23 avr. 1991), 3.06 dans TT304.DOC.
// [C] ST 1.00 : en-tête de la ROM, 20 nov. 1985 (« us », « uk »), avant la 1.02 du 22 avr. 1987.
// [B] Falcon : état des ordres de modification d'Atari (ECOSTATX, 1993, sha256 e8ce301f…) : 4.02
//     diffusée le 5 févr. 1993, 4.03 le 1er mars, 4.04 « BUG FIX TOS 4.03 » le 12 mars. [C] En-têtes :
//     4.00 du 11 août 1992, 4.02 du 26 janv. 1993, 4.04 du 8 mars 1993. [F] 4.01 : place déduite
//     de son numéro, ROM non lue ici.
static int atariRank(const MachinePreset& p, const TosInfo& t) {
    if (p.emuTosOnly || t.emuTos || !tosRunsMachine(t, p.machine)) return -1;
    static constexpr uint16_t kSt[] = {0x104, 0x102, 0x100}, kSte[] = {0x162, 0x106},
                              kMegaSte[] = {0x206, 0x205}, kTt[] = {0x306, 0x305, 0x301},
                              kFalcon[] = {0x404, 0x402, 0x401, 0x400};
    const uint16_t* order = kSt;
    std::size_t n = std::size(kSt);
    switch (p.machine) {
        case MachineType::St: case MachineType::MegaSt: break;
        case MachineType::Ste:     order = kSte;     n = std::size(kSte); break;
        case MachineType::MegaSte: order = kMegaSte; n = std::size(kMegaSte); break;
        case MachineType::Tt:      order = kTt;      n = std::size(kTt); break;
        case MachineType::Falcon:  order = kFalcon;  n = std::size(kFalcon); break;
    }
    for (std::size_t r = 0; r < n; ++r)
        if (t.ver == order[r]) return int(r);
    return int(n);   // démarre le modèle, mais n'est pas l'un de ses TOS d'origine
}

static bool nativeEmuTos(const MachinePreset& p, const TosInfo& t) {
    if (!t.emuTos || !tosRunsMachine(t, p.machine)) return false;
    const std::size_t kb = machineHas68030(p.machine) ? 512 : machineIsSte(p.machine) ? 256 : 192;
    return t.size == kb * 1024;
}

int pickTosForPreset(const MachinePreset& p, const TosInfo* cur, const std::vector<TosInfo>& cands) {
    // Clé de tri croissante : (famille, rang de version, pays, fréquence, ordre).
    auto key = [&](const TosInfo& t, int& fam, int& rank) {
        const int a = atariRank(p, t);
        if (a >= 0) { fam = 0; rank = a; return true; }
        if (nativeEmuTos(p, t)) { fam = p.falconCpu == FalconCpu::Dfb1 ? -1 : 1; rank = 0; return true; }
        return false;
    };
    int best = -1, bf = 0, br = 0, bc = 0, bn = 0;
    for (std::size_t i = 0; i < cands.size(); ++i) {
        int f = 0, r = 0;
        if (!key(cands[i], f, r)) continue;
        const int c = (cur && cands[i].country == cur->country) ? 0 : 1;
        const int n = (cur && cands[i].ntsc == cur->ntsc) ? 0 : 1;
        if (best < 0 || f < bf || (f == bf && (r < br || (r == br && (c < bc || (c == bc && n < bn)))))) {
            best = int(i); bf = f; br = r; bc = c; bn = n;
        }
    }
    return best;
}

bool presetHasFpuSocket(const MachinePreset& p) {
    return p.machine == MachineType::MegaSte || p.machine == MachineType::MegaSt   // SFP004 sur Mega ST
        || (p.machine == MachineType::Falcon && !falconCpuIs040(p.falconCpu));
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
