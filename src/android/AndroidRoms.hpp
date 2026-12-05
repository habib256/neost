// =============================================================================
//  AndroidRoms.hpp — Les ROM système que l'APK embarque, et le choix persistant.
//
//  L'APK déballe SIX EmuTOS (packaging/android/stage_assets.sh) ; jusqu'au
//  2026-11-12 le frontend ne démarrait que sur etos192us, les autres dormaient
//  dans le stockage interne. Cette table est l'UNIQUE liste : le déballage
//  (prepareData), la page ROM du menu et la lecture du choix enregistré la
//  parcourent toutes — une ROM ajoutée ici l'est partout.
//
//  Depuis le 2026-12-04, une même ROM peut figurer DEUX fois : l'EmuTOS 512 Ko sert
//  le TT030 et le Falcon030 (décision de l'auteur : ces profils sont proposés sur
//  toutes les plateformes). Une entrée est donc le couple (fichier, machine), et le
//  choix enregistré nomme les deux.
//
//  Logique PURE (ni SDL, ni ImGui, ni E/S) : neost-selftest la verrouille, y
//  compris contre les vraies ROM du dépôt (taille ↔ machine, pays du clavier).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>

#include "core/MachineType.hpp"

namespace neost {

struct AndroidRom {
    const char* file;      // nom PLAT dans les assets et dans le dossier de données
    const char* label;     // libellé du menu (anglais : interface)
    MachineType machine;   // machine demandée pour cette ROM
};

// [C] Les builds EmuTOS 192 Ko se présentent en TOS 1.04 « Atari ST » et ne
//     programment que le matériel ST ; les 256 Ko programment le SCU du STE —
//     c'est pourquoi le bureau rétrograde un TOS <= 1.04 en ST (adjustMachineForTos)
//     et pourquoi un 256 Ko est servi ici sur STE (CLAUDE.md § Disquettes & ROM).
//     Les 512 Ko contiennent le code du 68030 (TT et Falcon) : ce sont les seuls
//     EmuTOS que le Bus accepte sur ces profils (docs/FALCON_BRINGUP.md § EmuTOS 512 Kio).
// [C] Le suffixe fixe la fréquence de balayage : « us » = 60 Hz NTSC, « fr » =
//     50 Hz PAL (en-tête ROM, os_conf bit 0) — et le pays du clavier (os_conf >> 1).
//     Sur TT et Falcon le balayage suit d'abord le moniteur (VGA : 60 Hz) : leurs
//     libellés ne nomment que le pays.
inline constexpr AndroidRom kAndroidRoms[] = {
    {"etos192us.img", "EmuTOS 192K US  -  ST, 60 Hz",  MachineType::St},
    {"etos192fr.img", "EmuTOS 192K FR  -  ST, 50 Hz",  MachineType::St},
    {"etos256us.img", "EmuTOS 256K US  -  STE, 60 Hz", MachineType::Ste},
    {"etos256fr.img", "EmuTOS 256K FR  -  STE, 50 Hz", MachineType::Ste},
    {"etos512us.img", "EmuTOS 512K US  -  TT030 (experimental)",     MachineType::Tt},
    {"etos512fr.img", "EmuTOS 512K FR  -  TT030 (experimental)",     MachineType::Tt},
    {"etos512us.img", "EmuTOS 512K US  -  Falcon030 (experimental)", MachineType::Falcon},
    {"etos512fr.img", "EmuTOS 512K FR  -  Falcon030 (experimental)", MachineType::Falcon},
};
inline constexpr int kAndroidRomCount = int(sizeof kAndroidRoms / sizeof kAndroidRoms[0]);
inline constexpr int kAndroidRomDefault = 0;   // etos192us : la machine de la démo web

// Fichier du choix, dans le dossier de données interne (à côté des ROM).
inline constexpr const char* kAndroidRomChoiceFile = "rom.cfg";

// Index d'une ROM par son nom de fichier (première entrée) ; -1 si elle n'est pas
// dans la table.
inline int androidRomIndex(const std::string& file) {
    for (int i = 0; i < kAndroidRomCount; ++i)
        if (file == kAndroidRoms[i].file) return i;
    return -1;
}

// Vrai si l'entrée `i` est la PREMIÈRE de la table à porter son fichier : le
// déballage ne copie chaque fichier qu'une fois.
inline bool androidRomFirstOfFile(int i) {
    if (i < 0 || i >= kAndroidRomCount) return false;
    return androidRomIndex(kAndroidRoms[i].file) == i;
}

namespace detail {
inline bool androidBlank(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }
inline std::string androidTrim(const std::string& s) {
    std::size_t b = 0, e = s.size();
    while (b < e && androidBlank(s[b])) ++b;
    while (e > b && androidBlank(s[e - 1])) --e;
    return s.substr(b, e - b);
}
}  // namespace detail

// Contenu du fichier de choix → index. Format « fichier machine » (depuis le
// 2026-12-04) ; « fichier » seul (APK antérieur) désigne la première entrée de ce
// fichier. Blancs et fin de ligne (CR/LF) ignorés ; fichier absent, vide, nom ou
// machine inconnus (APK plus ancien, fichier abîmé) → ROM par défaut, JAMAIS un
// chemin arbitraire : seule une ROM de la table est chargée.
inline int parseAndroidRomChoice(const std::string& content) {
    const std::string s = detail::androidTrim(content);
    std::size_t sp = 0;
    while (sp < s.size() && !detail::androidBlank(s[sp])) ++sp;
    const std::string file = s.substr(0, sp);
    const std::string mach = detail::androidTrim(s.substr(sp));
    int i = -1;
    if (mach.empty()) {
        i = androidRomIndex(file);
    } else {
        for (int k = 0; k < kAndroidRomCount; ++k)
            if (file == kAndroidRoms[k].file && mach == machineName(kAndroidRoms[k].machine)) { i = k; break; }
    }
    return i >= 0 ? i : kAndroidRomDefault;
}

// Index → contenu du fichier de choix (relu à l'identique par parseAndroidRomChoice).
inline std::string formatAndroidRomChoice(int index) {
    if (index < 0 || index >= kAndroidRomCount) index = kAndroidRomDefault;
    return std::string(kAndroidRoms[index].file) + " " + machineName(kAndroidRoms[index].machine) + "\n";
}

// =============================================================================
//  Réglages des profils TT030 et Falcon030 (page ROM du menu, fichier machine.cfg).
//
//  Le menu ne porte que ce qu'un téléphone peut régler utilement : la mémoire, le
//  moniteur et la sortie écoutée. Les valeurs reprennent celles de neost.cfg et des
//  options libretro, les clés sont préfixées par le profil, puisqu'un même fichier
//  garde les deux machines.
//    tt_mem=2m|4m|10m                 ST-RAM du TT (défaut 4m)
//    tt_monitor=color|mono            VGA couleur, ou ECL 1280 × 960 monochrome
//    tt_output=line|speaker           sortie ligne ou haut-parleur interne
//    falcon_mem=1m|4m|14m             RAM du Falcon (défaut 4m)
//    falcon_monitor=vga|rgb|tv|mono
//    falcon_output=headphone|monitor|speaker
// [B] Atari TT030 Field Service Manual § 2.2.4 : 2 Mio de base, extension de 2 ou
//     8 Mio — d'où 2, 4 et 10 Mio (machineRamBytes, MachineType.hpp).
// [B] Atari Falcon030 Service Guide C303062-001 § 1.0-1.1 : cartes de 1, 4 et 14 Mio.
// =============================================================================
struct AndroidHw {
    uint8_t ttMem = 1;          // index dans kTtMemMiB
    uint8_t ttMonitor = 0;      // 0 couleur, 1 mono
    uint8_t ttOutput = 0;       // 0 ligne, 1 haut-parleur
    uint8_t falconMem = 1;      // index dans kFalconMemMiB
    uint8_t falconMonitor = 0;  // index dans kFalconMonitorIds
    uint8_t falconOutput = 0;   // index dans kFalconOutputIds (= Crossbar::Output)
    uint8_t ttFastRam = 0;      // index dans kTtFastRamMiB : carte de TT-RAM (0 : aucune)
    // Disques de la page DRIVES (chemins absolus, vides : rien) : disque dur du TT (SCSI ID 0),
    // du Falcon (IDE maître), et disque compact du lecteur SCSI ID 6 (TT et Falcon).
    std::string ttHd, falconHd, cd;
    bool operator==(const AndroidHw& o) const {
        return ttMem == o.ttMem && ttMonitor == o.ttMonitor && ttOutput == o.ttOutput
            && falconMem == o.falconMem && falconMonitor == o.falconMonitor
            && falconOutput == o.falconOutput && ttFastRam == o.ttFastRam
            && ttHd == o.ttHd && falconHd == o.falconHd && cd == o.cd;
    }
    bool operator!=(const AndroidHw& o) const { return !(*this == o); }
};

inline constexpr const char* kAndroidHwFile = "machine.cfg";

// Valeurs, dans l'ordre où un tap les fait défiler. Identifiants = ceux de neost.cfg.
inline constexpr unsigned kTtMemMiB[] = {2, 4, 10};
inline constexpr const char* kTtMemIds[] = {"2m", "4m", "10m"};
inline constexpr const char* kTtMonitorIds[] = {"color", "mono"};
inline constexpr const char* kTtOutputIds[] = {"line", "speaker"};
inline constexpr unsigned kFalconMemMiB[] = {1, 4, 14};
inline constexpr const char* kFalconMemIds[] = {"1m", "4m", "14m"};
// Ordre = Bus::FalconMonitor pour les trois moniteurs couleur ; le mono est posé par
// Mfp::colorMonitor (cf. Bus::falconMonitorType).
inline constexpr const char* kFalconMonitorIds[] = {"vga", "rgb", "tv", "mono"};
// Ordre = Crossbar::Output (Headphone, Monitor, Speaker).
inline constexpr const char* kFalconOutputIds[] = {"headphone", "monitor", "speaker"};
// [B] Atari TT030 Field Service Manual § 2.2.4 : cartes de TT-RAM de 4 ou 16 Mio ; au-delà,
// cartes de tiers jusqu'à 1 024 Mio (Machine::setTtRamSize), comme le GUI, neost.cfg et le
// cœur libretro. machine.cfg suit la grammaire de neost.cfg (parseTtRamMiB).
inline constexpr unsigned kTtFastRamMiB[] = {0, 4, 16, 32, 64, 128, 256, 512, 1024};
inline constexpr const char* kTtFastRamIds[] = {"0", "4m", "16m", "32m", "64m", "128m", "256m", "512m", "1024m"};
inline constexpr int kTtFastRamCount = int(sizeof kTtFastRamMiB / sizeof kTtFastRamMiB[0]);

// Libellés du menu (anglais : interface).
inline constexpr const char* kTtMemLabels[] = {"2 MB", "4 MB", "10 MB"};
inline constexpr const char* kTtMonitorLabels[] = {"VGA colour", "Mono 1280x960"};
inline constexpr const char* kTtOutputLabels[] = {"Line out", "Internal speaker"};
inline constexpr const char* kFalconMemLabels[] = {"1 MB", "4 MB", "14 MB"};
inline constexpr const char* kFalconMonitorLabels[] = {"VGA", "RGB", "TV", "Mono (SM124)"};
inline constexpr const char* kFalconOutputLabels[] = {"Headphone", "Monitor", "Internal speaker"};
inline constexpr const char* kTtFastRamLabels[] = {"None", "4 MB", "16 MB", "32 MB", "64 MB",
                                                   "128 MB", "256 MB", "512 MB", "1024 MB"};

template <std::size_t N>
inline int androidIdIndex(const char* const (&ids)[N], const std::string& v) {
    for (std::size_t i = 0; i < N; ++i)
        if (v == ids[i]) return int(i);
    return -1;
}

// Contenu de machine.cfg → réglages. Clé inconnue, valeur inconnue, ligne abîmée :
// ignorées une à une, la valeur par défaut reste. Jamais d'erreur.
inline AndroidHw parseAndroidHw(const std::string& content) {
    AndroidHw hw;
    std::size_t pos = 0;
    while (pos < content.size()) {
        std::size_t eol = content.find('\n', pos);
        if (eol == std::string::npos) eol = content.size();
        const std::string line = detail::androidTrim(content.substr(pos, eol - pos));
        pos = eol + 1;
        const std::size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string k = detail::androidTrim(line.substr(0, eq));
        const std::string v = detail::androidTrim(line.substr(eq + 1));
        int i = -1;
        if (k == "tt_mem" && (i = androidIdIndex(kTtMemIds, v)) >= 0) hw.ttMem = uint8_t(i);
        else if (k == "tt_monitor" && (i = androidIdIndex(kTtMonitorIds, v)) >= 0) hw.ttMonitor = uint8_t(i);
        else if (k == "tt_output" && (i = androidIdIndex(kTtOutputIds, v)) >= 0) hw.ttOutput = uint8_t(i);
        else if (k == "falcon_mem" && (i = androidIdIndex(kFalconMemIds, v)) >= 0) hw.falconMem = uint8_t(i);
        else if (k == "falcon_monitor" && (i = androidIdIndex(kFalconMonitorIds, v)) >= 0) hw.falconMonitor = uint8_t(i);
        else if (k == "falcon_output" && (i = androidIdIndex(kFalconOutputIds, v)) >= 0) hw.falconOutput = uint8_t(i);
        else if (k == "tt_fast_ram") {
            // Grammaire de neost.cfg (« 16M » vaut « 16m ») ; une taille valide hors de la liste
            // du menu est ignorée comme toute valeur inconnue.
            const int mib = parseTtRamMiB(v);
            for (int j = 0; j < kTtFastRamCount; ++j)
                if (mib >= 0 && unsigned(mib) == kTtFastRamMiB[j]) hw.ttFastRam = uint8_t(j);
        }
        else if (k == "tt_hd") hw.ttHd = v;
        else if (k == "falcon_hd") hw.falconHd = v;
        else if (k == "cd") hw.cd = v;
    }
    return hw;
}

// Réglages → contenu de machine.cfg (relu à l'identique par parseAndroidHw).
inline std::string formatAndroidHw(const AndroidHw& hw) {
    std::string s;
    s += std::string("tt_mem=") + kTtMemIds[hw.ttMem % 3] + "\n";
    s += std::string("tt_monitor=") + kTtMonitorIds[hw.ttMonitor % 2] + "\n";
    s += std::string("tt_output=") + kTtOutputIds[hw.ttOutput % 2] + "\n";
    s += std::string("falcon_mem=") + kFalconMemIds[hw.falconMem % 3] + "\n";
    s += std::string("falcon_monitor=") + kFalconMonitorIds[hw.falconMonitor % 4] + "\n";
    s += std::string("falcon_output=") + kFalconOutputIds[hw.falconOutput % 3] + "\n";
    s += std::string("tt_fast_ram=") + kTtFastRamIds[hw.ttFastRam % kTtFastRamCount] + "\n";
    // Chemins : une ligne chacun, écrits seulement s'ils sont posés (un saut de ligne dans un
    // nom de fichier n'est pas accepté par la page DRIVES).
    if (!hw.ttHd.empty()) s += "tt_hd=" + hw.ttHd + "\n";
    if (!hw.falconHd.empty()) s += "falcon_hd=" + hw.falconHd + "\n";
    if (!hw.cd.empty()) s += "cd=" + hw.cd + "\n";
    return s;
}

// RAM demandée pour un profil : celle des réglages pour le TT et le Falcon, 1 Mio
// pour la famille ST (la machine de la démo web, celle que l'APK a toujours bâtie).
// Toujours une taille que machineRamBytes garde telle quelle.
inline std::size_t androidRamBytes(MachineType m, const AndroidHw& hw) {
    if (m == MachineType::Tt) return std::size_t(kTtMemMiB[hw.ttMem % 3]) << 20;
    if (m == MachineType::Falcon) return std::size_t(kFalconMemMiB[hw.falconMem % 3]) << 20;
    return std::size_t(1) << 20;
}

// Moniteur couleur ? (Mfp::colorMonitor, bit 7 du GPIP.) Le TT et le Falcon en
// monochrome sont les seuls cas « mono » : la famille ST reste en couleur, comme
// avant l'ajout de ces profils.
inline std::size_t androidTtRamBytes(const AndroidHw& hw) {
    return std::size_t(kTtFastRamMiB[hw.ttFastRam % kTtFastRamCount]) << 20;
}

// Images reconnues par la page DRIVES (extension en minuscules).
inline bool androidHardDiskExt(const std::string& e) {
    return e == ".hd" || e == ".scsi" || e == ".ide" || e == ".raw" || e == ".vhd";   // pas .img : les ROM
}
inline bool androidCdExt(const std::string& e) { return e == ".iso" || e == ".cue"; }

inline bool androidColorMonitor(MachineType m, const AndroidHw& hw) {
    if (m == MachineType::Tt) return hw.ttMonitor % 2 == 0;
    if (m == MachineType::Falcon) return hw.falconMonitor % 4 != 3;
    return true;
}

}  // namespace neost
