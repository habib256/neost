// =============================================================================
//  neost_libretro.cpp — Le cœur libretro de NeoST : un cinquième frontend.
//
//  N'est qu'un ADAPTATEUR : il traduit l'API libretro vers `Machine` et ne touche
//  à rien d'intérieur au cœur (docs/LIBRETRO.md, « Principe »). Les règles qu'il
//  suit sont celles de docs/LIBRETRO.md, « Règles de l'adaptateur » et « L'image :
//  zoom adaptatif et shaders » ; ce fichier les cite par leur titre.
//
//  Ce que l'utilisateur voit :
//   · le zoom adaptatif de la borne, par rognage de la trame et SET_GEOMETRY ;
//   · un TOS choisi seul (TosChoice) parmi ceux du dossier système `neost/` ;
//   · un chargement de disquette accéléré tant que le moteur du lecteur tourne
//     (trames émulées en plus, toutes fidèles : seul le temps de l'hôte change) ;
//   · la souris du ST au stick droit, ses boutons sur L2/R2, la disquette suivante
//     d'une liste sur R3 — liaisons, tir automatique, périphériques par port et
//     profils par jeu dans InputMap ;
//   · des disquettes jamais écrites à leur place : une copie privée par jeu dans le
//     dossier des sauvegardes de RetroArch.
//
//  Interface et journaux en anglais ; commentaires en français (CLAUDE.md).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "libretro/libretro.h"
#include "util/Utf8Io.hpp"
#include "libretro/Cheats.hpp"
#include "libretro/InputMap.hpp"
#include "libretro/LogLevel.hpp"
#include "libretro/Osk.hpp"
#include "libretro/PlayerOptions.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <system_error>
#include <unordered_map>
#include <vector>

#include "audio/DriveSoundMix.hpp"
#include "core/AudioMix.hpp"
#include "core/Framing.hpp"
#include "core/Machine.hpp"
#include "core/MachineType.hpp"
#include "core/Pacing.hpp"
#include "core/TosChoice.hpp"
#include "gui/StKeys.hpp"
#include "io/FloppyCatalog.hpp"
#include "io/MediaScan.hpp"
#include "util/Archive.hpp"
#include "util/ArchiveDisks.hpp"
#include "util/RomProbe.hpp"
#include "util/Crc32.hpp"
#include "util/HostFile.hpp"
#include "io/StJoyBits.hpp"
#include "util/Log.hpp"
#include "util/ImageKey.hpp"

#ifndef NEOST_VERSION_STR
#define NEOST_VERSION_STR "dev"
#endif

namespace fs = std::filesystem;

namespace {

// --- Rappels du frontend ------------------------------------------------------------
retro_environment_t        g_env = nullptr;
retro_video_refresh_t      g_video = nullptr;
retro_audio_sample_t       g_audioSample = nullptr;
retro_audio_sample_batch_t g_audioBatch = nullptr;
retro_input_poll_t         g_inputPoll = nullptr;
retro_input_state_t        g_inputState = nullptr;
retro_log_printf_t         g_log = nullptr;
retro_set_led_state_t      g_led = nullptr;
// Interface MIDI de RetroArch (Paramètres → Audio → MIDI) : nulle si absente.
retro_midi_interface       g_midi{};
bool                       g_canDupe = false;
retro_pixel_format         g_pixelFormat = RETRO_PIXEL_FORMAT_0RGB1555;

constexpr uint32_t kDefaultSampleRate = 48000;
// Le plus grand tampon du Shifter (geometryFor : mono 640 × 400 ; basse résolution
// bordée jusqu’à 416 × 285 ; moyenne 640 × 200). Une géométrie hors de ce cadre forcerait
// SET_SYSTEM_AV_INFO, qui réinitialise le pilote vidéo (docs/LIBRETRO.md, « Zoom
// adaptatif : ce que libretro permet »).
// Tampon ST couleur avec les bordures, doublé sur les deux axes (Shifter.hpp).
constexpr unsigned kMaxWidth = 832, kMaxHeight = 570;
// Trames sans son avant d'accélérer de nouveau (cf. machineSounds) : une seconde, plus que
// les silences d'une musique.
constexpr uint8_t kSoundHoldFrames = 50;

// Classes de caractères ASCII, sans la locale du processus. RetroArch (comme Python)
// peut poser une locale UTF-8 : std::isalnum et std::tolower y classent alors chaque
// OCTET d'un nom UTF-8 comme un caractère Latin-1 (0xC3 → « Ã »), coupant une séquence
// en deux. Un nom d'archive non ASCII donnait ainsi un dossier au nom invalide que macOS
// refuse de créer, et l'ordre des disquettes d'un dossier dépendait de la locale
// (netplay). Les octets non ASCII restent tels quels, comme dans la locale « C ».
bool asciiAlnum(char ch) {
    const auto c = static_cast<unsigned char>(ch);
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}
char asciiLower(char c) { return c >= 'A' && c <= 'Z' ? char(c - 'A' + 'a') : c; }

void logf(retro_log_level lvl, const char* fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (g_log) g_log(lvl, "[NeoST] %s", buf);
    else std::fprintf(stderr, "[NeoST] %s", buf);
}

// Journaux du cœur → retro_log_printf (règle 4). Les lignes du cœur portent déjà leur
// préfixe ([fdc], [state]…) et leur fin de ligne ; leur niveau vient de libretro/LogLevel.hpp.
void coreLogSink(const char* text, void*) {
    static neost::lr::CoreLogLevel previous = neost::lr::CoreLogLevel::Debug;
    previous = neost::lr::coreLogLevel(text, previous);
    if (g_log) g_log(static_cast<retro_log_level>(previous), "%s", text);
    else std::fputs(text, stderr);
}

void notify(const std::string& msg, unsigned ms = 3000, retro_log_level lvl = RETRO_LOG_INFO) {
    logf(lvl, "%s\n", msg.c_str());
    if (!g_env || !neost::lr::osdAllows(lvl)) return;   // option « On-screen messages »
    unsigned ver = 0;
    if (g_env(RETRO_ENVIRONMENT_GET_MESSAGE_INTERFACE_VERSION, &ver) && ver >= 1) {
        retro_message_ext m{};
        m.msg = msg.c_str();
        m.duration = ms;
        m.priority = 1;
        m.level = lvl;
        m.target = RETRO_MESSAGE_TARGET_OSD;
        m.type = RETRO_MESSAGE_TYPE_NOTIFICATION;
        m.progress = -1;
        g_env(RETRO_ENVIRONMENT_SET_MESSAGE_EXT, &m);
    } else {
        retro_message m{msg.c_str(), ms * 60 / 1000};
        g_env(RETRO_ENVIRONMENT_SET_MESSAGE, &m);
    }
}

std::string lower(std::string s) {
    for (char& c : s) c = asciiLower(c);
    return s;
}

std::string extOf(const std::string& path) {
    return lower(fs::path(path).extension().string());
}

// =============================================================================
//  Options du cœur (RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2)
// =============================================================================
// Les fichiers TOS du dossier système `neost/`, relevés une fois : l'option « TOS »
// les propose par leur nom. Chaînes à durée de vie du processus (l'API garde les
// pointeurs).
std::vector<std::string> g_tosFiles;
std::vector<std::string> g_cartFiles;
std::string g_systemDir, g_saveDir;
struct InstalledDisk {
    std::string name, path;
    bool directory;
};
std::vector<InstalledDisk> g_installedDisks;
constexpr const char* kInstalledDiskOptions[] = {"neost_system_disk_1", "neost_system_disk_2"};
bool isHardDiskExt(const std::string& e);
bool isCartridgeExt(const std::string& e) { return e == ".stc" || e == ".cart"; }

#include "libretro_generated/EmuTos.inc"

struct EmbeddedTos {
    const char* key;
    const char* label;
    const uint8_t* bytes;
    std::size_t size;
};
constexpr EmbeddedTos kEmbeddedTos[] = {
    {"builtin:st", "EmuTOS 192 KB UK (ST)", etos192uk, sizeof etos192uk},
    {"builtin:ste", "EmuTOS 256 KB UK (STE)", etos256uk, sizeof etos256uk},
    {"builtin:030", "EmuTOS 512 KB US (TT/Falcon)", etos512us, sizeof etos512us},
};

const EmbeddedTos* embeddedTos(const std::string& key) {
    for (const auto& rom : kEmbeddedTos)
        if (key == rom.key) return &rom;
    return nullptr;
}

bool firmwareInfo(const std::string& path, neost::TosInfo& info) {
    if (const auto* rom = embeddedTos(path)) return neost::readTosInfo(rom->bytes, rom->size, info);
    return neost::readTosInfo(path, info);
}

std::string systemNeostDir() { return g_systemDir.empty() ? std::string() : (fs::path(g_systemDir) / "neost").string(); }

std::string firmwarePath(const std::string& name) {
    if (name == "system:tos.img") return (fs::path(g_systemDir) / "tos.img").string();
    return (fs::path(systemNeostDir()) / name).string();
}

void scanTosFiles() {
    g_tosFiles.clear();
    const std::string dir = systemNeostDir();
    if (dir.empty()) return;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(dir, ec)) {
        if (!e.is_regular_file(ec)) continue;
        const std::string ext = extOf(e.path().string());
        if (ext != ".img" && ext != ".rom" && ext != ".tos" && ext != ".bin") continue;
        neost::TosInfo info;
        if (!neost::readTosInfo(e.path().string(), info)) continue;
        g_tosFiles.push_back(e.path().filename().string());
    }
    std::sort(g_tosFiles.begin(), g_tosFiles.end());
    // RETRO_NUM_CORE_OPTION_VALUES_MAX (128) moins « Automatic » et le terminateur.
    if (g_tosFiles.size() > 120) g_tosFiles.resize(120);
    neost::TosInfo common;
    if (neost::readTosInfo(firmwarePath("system:tos.img"), common)) g_tosFiles.push_back("system:tos.img");
}

void scanInstalledDisks() {
    g_installedDisks.clear();
    if (g_systemDir.empty()) return;
    std::error_code ec;
    const auto root = fs::path(systemNeostDir()) / "harddisks";
    for (const auto& entry : fs::directory_iterator(root, ec)) {
        const auto name = entry.path().filename().string();
        if (name == "none") continue;
        const bool folder = entry.is_directory(ec);
        if (folder || (entry.is_regular_file(ec) && isHardDiskExt(extOf(name))))
            g_installedDisks.push_back({name, entry.path().string(), folder});
    }
    std::sort(g_installedDisks.begin(), g_installedDisks.end(), [](const auto& a, const auto& b) {
        return a.name < b.name;
    });
    if (g_installedDisks.size() > RETRO_NUM_CORE_OPTION_VALUES_MAX - 2)
        g_installedDisks.resize(RETRO_NUM_CORE_OPTION_VALUES_MAX - 2);
}

void scanCartridgeFiles() {
    g_cartFiles.clear();
    if (g_systemDir.empty()) return;
    std::error_code ec;
    const auto root = fs::path(systemNeostDir()) / "cartridges";
    for (const auto& entry : fs::directory_iterator(root, ec)) {
        if (!entry.is_regular_file(ec)) continue;
        const auto name = entry.path().filename().string();
        const auto ext = extOf(name);
        if (isCartridgeExt(ext) || ext == ".rom" || ext == ".bin" || ext == ".img")
            g_cartFiles.push_back(name);
    }
    std::sort(g_cartFiles.begin(), g_cartFiles.end());
    if (g_cartFiles.size() > RETRO_NUM_CORE_OPTION_VALUES_MAX - 2)
        g_cartFiles.resize(RETRO_NUM_CORE_OPTION_VALUES_MAX - 2);
}

// Deux jeux de libellés : l'anglais est la référence (interface en anglais, CLAUDE.md),
// le français s'affiche quand RetroArch est en français (SET_CORE_OPTIONS_V2_INTL), comme
// le cœur de POM2. Clés et valeurs ne changent pas avec la langue.
retro_core_option_v2_category g_categories[2][9] = {
    {
        {"system", "System", "Machine, operating system and memory. Changes apply at the next restart."},
        {"video", "Video", "Framing of the Atari picture."},
        {"audio", "Sound", "Volumes and stereo of the Atari sound."},
        {"input", "Input", "Joypad, mouse and keyboard."},
        {"pad1", "Player 1 buttons", "What each button of player 1's pad does."},
        {"pad2", "Player 2 buttons", "What each button of player 2's pad does."},
        {"directions", "Directional controls", "D-pad and stick mappings for all four players."},
        {"media", "Media", "Floppy disks and archives."},
        {nullptr, nullptr, nullptr},
    },
    {
        {"system", "Système", "Machine, système d'exploitation et mémoire. Pris en compte au prochain redémarrage."},
        {"video", "Image", "Cadrage de l'image de l'Atari."},
        {"audio", "Son", "Volumes et stéréo du son de l'Atari."},
        {"input", "Commandes", "Manette, souris et clavier."},
        {"pad1", "Boutons du joueur 1", "Ce que fait chaque bouton de la manette du joueur 1."},
        {"pad2", "Boutons du joueur 2", "Ce que fait chaque bouton de la manette du joueur 2."},
        {"directions", "Directions des manettes", "Affectation de la croix et des sticks des quatre joueurs."},
        {"media", "Supports", "Disquettes et archives."},
        {nullptr, nullptr, nullptr},
    },
};

std::vector<retro_core_option_v2_definition> g_defs[2];   // [0] anglais, [1] français

// Ordre d'affichage. RetroArch montre les options d'une catégorie dans l'ordre de leur
// définition, et celles-ci viennent de trois fichiers (ici, PlayerOptions, InputMap). On
// place d'abord ce qui sert à tous les modèles et à une partie à la manette, puis les
// réglages d'un seul modèle (Mega STE, TT030, Falcon030) et ceux des cas rares. Les clés
// non citées gardent leur ordre, après celles-ci (tri stable) : rien ne change de catégorie.
void orderOptions(std::vector<retro_core_option_v2_definition>& defs) {
    static constexpr const char* kOrder[] = {
        // System
        "neost_machine", "neost_tos", "neost_ram", "neost_video_standard", "neost_monitor",
        "neost_reset", "neost_clock", "neost_embedded_tos",
        // Input : ports et manette d'abord
        "neost_ports", "neost_left_stick", "neost_autofire_rate", "neost_deadzone", "neost_mouse_stick",
        // Media : disquettes d'abord
        "neost_fast_floppy", "neost_fast_boot", "neost_fast_speed", "neost_drive_a", "neost_drive_b", "neost_disk_control_drive",
        "neost_auto_insert_b", "neost_write_protect", "neost_floppy_writes", "neost_save_floppy",
        "neost_autorun", "neost_gemdos_writes", "neost_drive_sound", "neost_drive_sound_set", "neost_drive_volume",
    };
    const auto rank = [](const char* key) {
        for (std::size_t i = 0; i < std::size(kOrder); ++i)
            if (std::strcmp(kOrder[i], key) == 0) return i;
        return std::size(kOrder);
    };
    // Chaque catégorie est triée dans ses propres places : l'ordre relatif des catégories
    // (et le reste du tableau) ne bouge pas.
    std::vector<bool> done(defs.size());
    for (std::size_t i = 0; i < defs.size(); ++i) {
        if (done[i]) continue;
        std::vector<std::size_t> slots;
        for (std::size_t j = i; j < defs.size(); ++j)
            if (!done[j] && std::strcmp(defs[j].category_key, defs[i].category_key) == 0) { slots.push_back(j); done[j] = true; }
        std::vector<retro_core_option_v2_definition> group;
        for (std::size_t j : slots) group.push_back(defs[j]);
        std::stable_sort(group.begin(), group.end(), [&](const auto& x, const auto& y) { return rank(x.key) < rank(y.key); });
        for (std::size_t k = 0; k < slots.size(); ++k) defs[slots[k]] = group[k];
    }
}

void buildOptions(int lang) {
    const bool fr = lang == 1;
    auto T = [fr](const char* en, const char* f) { return fr ? f : en; };
    std::vector<retro_core_option_v2_definition>& defs = g_defs[lang];
    defs.clear();
    auto def = [](const char* key, const char* desc, const char* info, const char* cat,
                  std::initializer_list<retro_core_option_value> vals, const char* dflt) {
        retro_core_option_v2_definition d{};
        d.key = key; d.desc = desc; d.desc_categorized = nullptr;
        d.info = info; d.info_categorized = nullptr; d.category_key = cat;
        std::size_t i = 0;
        for (const auto& v : vals) { if (i + 1 < RETRO_NUM_CORE_OPTION_VALUES_MAX) d.values[i++] = v; }
        d.values[i] = {nullptr, nullptr};
        d.default_value = dflt;
        return d;
    };
    const char* on = T("Enabled", "Activé");
    const char* off = T("Disabled", "Désactivé");
    defs.push_back(def("neost_machine", T("Machine (restart)", "Machine (redémarrage)"),
        T("Automatic: an STE for content tagged (STE), otherwise the model the chosen TOS runs, an ST by default. "
          "A program that needs STE or Mega STE hardware restarts on it.",
          "Automatique : un STE pour un contenu marqué (STE), sinon le modèle du TOS choisi, un ST par défaut. "
          "Un programme qui a besoin du matériel du STE ou du Mega STE redémarre dessus."),
        "system",
        {{"auto", T("Automatic", "Automatique")}, {"st", "520/1040 ST"}, {"megast", "Mega ST"},
         {"ste", "STE"}, {"megaste", "Mega STE"}, {"tt", "TT030"}, {"falcon", "Falcon030"}}, "auto"));
    {
        retro_core_option_v2_definition d = def("neost_tos", T("TOS (restart)", "TOS (redémarrage)"),
            T("Choose a TOS from the system folder or a built-in EmuTOS. Automatic uses an installed "
              "Atari TOS in English to run games, otherwise EmuTOS in English. If a floppy disk does not start, "
              "another installed TOS is tried.",
              "Choisir un TOS du dossier système ou un EmuTOS embarqué. En automatique, les jeux "
              "prennent un TOS Atari anglais s'il est installé, sinon EmuTOS en anglais. Si une disquette ne "
              "démarre pas, un autre TOS installé est essayé."),
            "system", {{"auto", T("Automatic", "Automatique")}}, "auto");
        std::size_t i = 1;
        for (const auto& f : g_tosFiles) {
            if (i + 1 >= RETRO_NUM_CORE_OPTION_VALUES_MAX) break;
            d.values[i++] = {f.c_str(), f == "system:tos.img" ? "system/tos.img" : nullptr};
        }
        for (const auto& rom : kEmbeddedTos) d.values[i++] = {rom.key, rom.label};
        d.values[i] = {nullptr, nullptr};
        defs.push_back(d);
    }
    defs.push_back(def("neost_embedded_tos", T("Automatic built-in firmware", "Firmware embarqué automatique"),
        T("Allow Automatic TOS selection to use the built-in EmuTOS.",
          "Autorise la sélection automatique du TOS à prendre l'EmuTOS embarqué."),
        "system", {{"enabled", on}, {"disabled", off}}, "enabled"));
    defs.push_back(def("neost_ram", T("Memory (restart)", "Mémoire (redémarrage)"),
        T("ST-RAM size. Automatic: 1 MB (TT and Falcon: 4 MB), and a program that crashes after writing beyond it restarts with more.",
          "Taille de la ST-RAM. Automatique : 1 Mo (TT et Falcon : 4 Mo), et un programme qui plante après avoir écrit au-delà redémarre avec plus."),
        "system", {{"auto", T("Automatic", "Automatique")}, {"256k", T("256 KB", "256 Ko")},
                   {"512k", T("512 KB", "512 Ko")}, {"1m", T("1 MB", "1 Mo")}, {"2m", T("2 MB", "2 Mo")},
                   {"2176k", T("2 MB + 128 KB", "2 Mo + 128 Ko")}, {"2560k", T("2.5 MB", "2,5 Mo")},
                   {"4m", T("4 MB", "4 Mo")}, {"10m", T("10 MB (TT)", "10 Mo (TT)")},
                   {"14m", T("14 MB (Falcon)", "14 Mo (Falcon)")}}, "auto"));
    {
        auto d = def("neost_system_cartridge", T("Installed cartridge (reload)", "Cartouche installée (recharger)"),
            T("Use a cartridge from system/neost/cartridges. A cartridge supplied by the content takes precedence.",
              "Utilise une cartouche de system/neost/cartridges. Une cartouche fournie par le contenu est prioritaire."),
            "media", {{"none", T("None", "Aucune")}}, "none");
        std::size_t n = 1;
        for (const auto& name : g_cartFiles) d.values[n++] = {name.c_str(), nullptr};
        defs.push_back(d);
    }
    defs.push_back(def("neost_megaste_fpu", T("Mega STE coprocessor (reload)", "Coprocesseur du Mega STE (recharger)"),
        T("Fit a Motorola MC68881 in the Mega STE's optional peripheral socket.",
          "Installe un Motorola MC68881 dans le support de périphérique facultatif du Mega STE."),
        "system", {{"disabled", off}, {"enabled", "MC68881"}}, "disabled"));
    defs.push_back(def("neost_tt_ram", T("TT-RAM (restart)", "TT-RAM (redémarrage)"),
        T("Fast RAM on the TT030. Automatic follows the playlist, or leaves the slot empty. "
          "Atari boards: 4 or 16 MiB. Other capacities model third-party boards.",
          "Mémoire rapide du TT030. Automatique suit la liste de lecture, ou laisse le logement vide. "
          "Cartes Atari de 4 ou 16 Mio. Les autres capacités modélisent des cartes de tiers."),
        "system", {{"auto", T("Automatic", "Automatique")}, {"0", off}, {"4m", "4 MiB"}, {"8m", "8 MiB"},
                   {"16m", "16 MiB"}, {"32m", "32 MiB"}, {"64m", "64 MiB"}, {"128m", "128 MiB"},
                   {"256m", "256 MiB"}, {"512m", "512 MiB"}, {"1024m", "1024 MiB"}}, "auto"));
    defs.push_back(def("neost_tt_floppy", T("TT floppy drive (restart)", "Lecteur de disquette du TT (redémarrage)"),
        T("1.44 MB HD drive with the AJAX controller, or the 720 KB DD drive of the first TT030.",
          "Lecteur HD 1,44 Mo avec le contrôleur AJAX, ou le lecteur DD 720 Ko des premiers TT030."),
        "system", {{"hd", T("1.44 MB HD", "1,44 Mo HD")}, {"dd", T("720 KB DD", "720 Ko DD")}}, "hd"));
    defs.push_back(def("neost_falcon_monitor", T("Falcon030 colour monitor (restart)", "Moniteur couleur du Falcon030 (redémarrage)"),
        T("The colour monitor TOS reads on the Falcon030 video connector. Monochrome is the Monitor option.",
          "Le moniteur couleur que TOS lit sur la prise vidéo du Falcon030. Le monochrome est l'option Moniteur."),
        "system", {{"vga", "VGA"}, {"rgb", T("RGB (SC1224 type)", "RVB (type SC1224)")}, {"tv", T("TV", "Téléviseur")}}, "vga"));
    defs.push_back(def("neost_falcon_fpu", T("Falcon030 FPU (restart)", "FPU du Falcon030 (redémarrage)"),
        T("The optional coprocessor socket of the Falcon030.", "Le support de coprocesseur facultatif du Falcon030."),
        "system", {{"off", off}, {"68882", "MC68882"}, {"68881", "MC68881"}}, "off"));
    defs.push_back(def("neost_falcon_output", T("Falcon030 sound heard", "Son écouté du Falcon030"),
        T("Headphone jack (stereo), the monitor's speaker, or the internal speaker (mono, muted while PSG port A bit 6 is high).",
          "Prise casque (stéréo), haut-parleur du moniteur, ou haut-parleur interne (mono, coupé par le bit 6 du port A du PSG)."),
        "system", {{"headphone", T("Headphone", "Casque")}, {"monitor", T("Monitor", "Moniteur")},
                   {"speaker", T("Internal speaker", "Haut-parleur interne")}}, "headphone"));
    defs.push_back(def("neost_ide_order", T("Falcon030 IDE byte order (restart)", "Ordre des octets IDE du Falcon030 (redémarrage)"),
        T("Byte order of the .ide images. Automatic: an image whose partition table reads in 68030 order is "
          "swapped on access, otherwise the bytes are as on the drive.",
          "Ordre des octets des images .ide. Automatique : une image dont la table de partitions se lit dans "
          "l'ordre du 68030 est retournée à l'accès, sinon les octets sont ceux du disque."),
        "system", {{"auto", T("Automatic", "Automatique")}, {"ata", T("Drive (ATA)", "Disque (ATA)")},
                   {"cpu", T("68030", "68030")}}, "auto"));
    defs.push_back(def("neost_cd_drive", T("Falcon030 CD-ROM drive (restart)", "Lecteur de CD-ROM du Falcon030 (redémarrage)"),
        T("Where a .iso or .cue disc goes on the Falcon030: a SCSI drive on ID 6 (MetaDOS and FALCON.BOS), or an "
          "ATAPI drive on the first free IDE unit (needs an ATAPI driver). The TT030 always uses SCSI ID 6.",
          "Où va un disque .iso ou .cue sur le Falcon030 : un lecteur SCSI sur l'ID 6 (MetaDOS et FALCON.BOS), ou "
          "un lecteur ATAPI sur la première unité IDE libre (il faut un pilote ATAPI). Le TT030 prend toujours l'ID 6."),
        "system", {{"scsi", T("SCSI ID 6", "SCSI ID 6")}, {"ide", T("IDE (ATAPI)", "IDE (ATAPI)")}}, "scsi"));
    defs.push_back(def("neost_cd_audio", T("CD audio", "Son du CD"),
        T("Mix the CD into the machine's output, or route it through the Falcon030 codec. Audio In is mono "
          "and follows the PSG selection; the microphone jack follows the microphone selection.",
          "Mélange le CD à la sortie de la machine, ou le fait passer par le codec du Falcon030. Audio In est "
          "mono et suit la sélection du PSG ; la prise micro suit la sélection du micro."),
        "system", {{"line", T("Line out, mixed", "Sortie ligne, mêlée")},
                   {"audioin", T("Falcon030 Audio In (PSG input)", "Audio In du Falcon030 (entrée PSG)")},
                   {"mic", T("Falcon030 microphone jack", "Prise micro du Falcon030")},
                   {"off", T("Not connected", "Non branché")}}, "line"));
    defs.push_back(def("neost_tt_output", T("TT030 sound heard", "Son écouté du TT030"),
        T("The RCA line jacks (stereo) or the internal speaker (mono, muted while PSG port A bit 6 is high).",
          "Les prises ligne RCA (stéréo) ou le haut-parleur interne (mono, coupé par le bit 6 du port A du PSG)."),
        "system", {{"line", T("Line out", "Sortie ligne")}, {"speaker", T("Internal speaker", "Haut-parleur interne")}}, "line"));
    defs.push_back(def("neost_monitor", T("Monitor (restart)", "Moniteur (redémarrage)"),
        T("Colour or monochrome. On the TT030, choose between VGA and 1280×960 ECL.",
          "Couleur ou monochrome. Sur TT030, choix entre VGA et ECL 1280×960."),
        "system", {{"color", T("Colour", "Couleur")}, {"mono", T("Monochrome", "Monochrome")}}, "color"));
    defs.push_back(def("neost_clock", T("Clock (restart)", "Horloge (redémarrage)"),
        T("Host time for the clock chip of a Mega, TT or Falcon (the ST keyboard clock starts at zero, as on the real machine), "
          "or 1 January 2026 at noon for runs that must repeat exactly.",
          "L'heure de l'ordinateur pour la puce d'horloge d'un Mega, d'un TT ou d'un Falcon (l'horloge du clavier du ST part de "
          "zéro, comme sur la vraie machine), ou le 1er janvier 2026 à midi pour des parties qui doivent se rejouer à l'identique."),
        "system", {{"host", T("Host time", "Heure de l'ordinateur")}, {"fixed", T("Fixed", "Figée")}}, "host"));
    defs.push_back(def("neost_reset", T("Restart action", "Action de redémarrage"),
        T("Use the power switch or the Atari's reset button. A warm reset keeps RAM.",
          "Utilise l'interrupteur ou le bouton de réinitialisation de l'Atari. Le reset à chaud conserve la RAM."),
        "system", {{"cold", T("Cold boot", "Démarrage à froid")}, {"warm", T("Warm reset", "Reset à chaud")}}, "cold"));
    auto haltDelay = def("neost_halt_reset_delay", T("Restart after CPU halt (seconds)", "Redémarrage après arrêt CPU (secondes)"),
        T("Cold boot after the processor has halted following a fatal fault. Delay in emulated seconds.",
          "Redémarre à froid après un arrêt du processeur sur faute fatale. Délai en secondes émulées."),
        "system", {{"0", off}}, "0");
    const char* haltSeconds[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10",
                                 "11", "12", "13", "14", "15", "16", "17", "18", "19", "20",
                                 "21", "22", "23", "24", "25", "30", "35", "40", "45", "50", "55", "60"};
    for (std::size_t i = 0; i < std::size(haltSeconds); ++i) haltDelay.values[i + 1] = {haltSeconds[i], nullptr};
    defs.push_back(haltDelay);
    defs.push_back(def("neost_halt_reset_policy", T("CPU halt restart attempts", "Tentatives de redémarrage après arrêt CPU"),
        T("Restart once until you reset or load content, or restart after every halt.",
          "Redémarre une seule fois jusqu'à une réinitialisation manuelle ou un chargement, ou après chaque arrêt."),
        "system", {{"once", T("Once", "Une fois")}, {"repeat", T("Every halt", "À chaque arrêt")}}, "once"));
    defs.push_back(def("neost_framing", T("Framing", "Cadrage"),
        T("Adaptive opens to the borders when a demo draws in them. Fixed crops keep the full width "
          "and cap the height in native ST scanlines.",
          "Le cadrage adaptatif s'ouvre aux bordures quand une démo y dessine. Les recadrages fixes "
          "conservent la largeur et limitent la hauteur en lignes natives du ST."),
        "video", {{"adaptive", T("Adaptive", "Adaptatif")}, {"active", T("Active area", "Zone active")},
                  {"240", T("Crop to 240 lines", "Recadrer à 240 lignes")},
                  {"270", T("Crop to 270 lines", "Recadrer à 270 lignes")},
                  {"full", T("Full frame", "Cadre entier")}}, "adaptive"));
    defs.push_back(def("neost_st_wake", T("ST video wake state (reload)", "État de réveil vidéo ST (recharger)"),
        T("ST and Mega ST only. Automatic uses the playlist or the default WS3. Random draws once "
          "per content load. Use a fixed state to reproduce a demo on the same timing.",
          "ST et Mega ST. Automatique suit la liste de lecture ou le défaut WS3. Aléatoire tire un "
          "état par chargement. Fixez cet état pour rejouer une démo avec les mêmes timings."),
        "video", {{"auto", T("Automatic", "Automatique")}, {"random", T("Random", "Aléatoire")},
                  {"1", "WS1"}, {"2", "WS2"}, {"3", "WS3"}, {"4", "WS4"}}, "auto"));
    defs.push_back(def("neost_overscan_margin", T("Minimum adaptive borders", "Bordures adaptatives minimales"),
        T("Keep a fraction of the available border at all times in Adaptive mode. "
          "The picture still opens farther when a demo draws outside that margin.",
          "Conserve une fraction des bordures disponibles en cadrage adaptatif. "
          "Le cadre s'ouvre davantage quand une démo dessine au-delà de cette marge."),
        "video", {{"0", T("None", "Aucune")}, {"25", "25%"}, {"50", "50%"}, {"75", "75%"}}, "0"));
    defs.push_back(def("neost_video_double", T("ST pixel doubling", "Doublement des pixels ST"),
        T("Duplicate scanlines in medium resolution, or double low resolution on both axes as well. "
          "Low and medium then share a 640 × 400 active picture. Monochrome, TT030 and Falcon030 are unchanged.",
          "Duplique les lignes en moyenne résolution. La basse résolution peut aussi être doublée sur les deux axes. "
          "La zone active des deux modes fait alors 640 × 400. La mono, le TT030 et le Falcon030 gardent leur définition."),
        "video", {{"off", off}, {"medium", T("Medium resolution", "Moyenne résolution")},
                  {"both", T("Low and medium resolution", "Basse et moyenne résolution")}}, "off"));
    defs.push_back(def("neost_floppy_indicators", T("Floppy indicators", "Témoins de disquette"),
        T("Show A and B in the top-right corner. M = motor, R = read, W = write. "
          "Drive status also shows + for a mounted disk, - for an empty drive and X for a disconnected drive.",
          "Affiche A et B en haut à droite. M = moteur, R = lecture, W = écriture. "
          "État des lecteurs affiche aussi + pour une disquette montée, - pour un lecteur vide et X pour un lecteur débranché."),
        "video", {{"off", off}, {"activity", T("Activity only", "Activité seule")},
                  {"status", T("Drive status", "État des lecteurs")}}, "off"));
    defs.push_back(def("neost_performance_counters", T("Performance counters", "Compteurs de performance"),
        T("Measure host time. Open help and press Y for details. Overlay also shows the average time "
          "of displayed calls while playing.",
          "Mesure le temps côté hôte. Dans l'aide, appuyez sur Y pour les détails. Incrustation affiche "
          "aussi la durée moyenne des appels avec image pendant la partie."),
        "video", {{"off", off}, {"details", T("In help", "Dans l'aide")},
                  {"overlay", T("Overlay and help", "Incrustation et aide")}}, "off"));
    defs.push_back(def("neost_mouse_stick", T("Mouse on the right stick", "Souris au stick droit"),
        T("The right analog stick moves the Atari mouse; L2 and R2 are its buttons.",
          "Le stick analogique droit déplace la souris de l'Atari ; L2 et R2 sont ses boutons."),
        "input", {{"enabled", on}, {"disabled", off}}, "enabled"));
    defs.push_back(def("neost_host_mouse", T("Host mouse", "Souris de l’hôte"),
        T("Disable relative mouse input when a touch overlay also sends mouse events. "
          "Gamepad mouse controls and the GEM touch pointer remain available.",
          "Couper les entrées de la souris relative si un overlay tactile envoie aussi des événements souris. "
          "La souris à la manette et le pointeur tactile GEM restent disponibles."),
        "input", {{"enabled", on}, {"disabled", off}}, "enabled"));
    defs.push_back(def("neost_host_keyboard", T("Host keyboard", "Clavier de l’hôte"),
        T("Disable keyboard callbacks from this computer. The virtual keyboard, gamepad bindings "
          "and the keyboard controller port remain available.",
          "Couper les événements clavier de cet ordinateur. Le clavier virtuel, les raccourcis manette "
          "et le port de contrôleur clavier restent disponibles."),
        "input", {{"enabled", on}, {"disabled", off}}, "enabled"));
    defs.push_back(def("neost_ikbd", T("Keyboard processor", "Processeur du clavier"),
        T("Simulated: NeoST answers the keyboard commands itself. Real: runs the ROM of the keyboard's HD6301 "
          "processor, which you supply as system/neost/ikbd.rom (4 KB, not included). Without it the simulated "
          "keyboard stays. Changing it restarts the keyboard; save states keep the processor they were taken with.",
          "Simulé : NeoST répond lui-même aux commandes du clavier. Réel : exécute la ROM du processeur HD6301 du "
          "clavier, à fournir dans system/neost/ikbd.rom (4 Ko, non fournie). Sans elle, le clavier simulé reste. "
          "Changer ce réglage redémarre le clavier ; un état sauvegardé garde le processeur avec lequel il a été pris."),
        "input", {{"simulated", T("Simulated", "Simulé")}, {"real", T("Real (needs ikbd.rom)", "Réel (ikbd.rom requise)")}},
        "simulated"));
    defs.push_back(def("neost_help_pause", T("Pause while help is shown", "Pause pendant l'aide"),
        T("Hold L3 for the help screen: joypad controls, mounted media, machine and TOS.",
          "Maintenir L3 pour l'écran d'aide : commandes de la manette, support monté, machine et TOS."),
        "input", {{"enabled", on}, {"disabled", off}}, "enabled"));
    defs.push_back(def("neost_osk_press", T("Virtual keyboard minimum press", "Appui minimum au clavier virtuel"),
        T("Minimum number of frames for a key typed with the gamepad, including one-shot selection.",
          "Nombre minimal de trames pour une touche frappée à la manette, y compris en frappe unique."),
        "input", {{"1", "1"}, {"2", "2"}, {"3", "3"}, {"4", "4"}, {"5", "5"}, {"6", "6"}, {"7", "7"},
                  {"8", "8"}, {"9", "9"}, {"10", "10"}, {"15", "15"}, {"20", "20"}, {"25", "25"}, {"30", "30"},
                  {"35", "35"}, {"40", "40"}, {"45", "45"}, {"50", "50"}, {"55", "55"}, {"60", "60"},
                  {"65", "65"}, {"70", "70"}, {"71", "71"}}, "1"));
    {
        auto d = def("neost_osk_layout", T("Virtual keyboard legends (reload)", "Légendes du clavier virtuel (recharger)"),
            T("Use the labels from another ROM if the guest uses a different key table at runtime. "
              "The keys still send the scancodes for their Atari keyboard positions.",
              "Affiche les légendes d'une autre ROM si l'Atari utilise une table clavier différente. "
              "Les touches envoient les scancodes de leurs positions sur le clavier Atari."),
            "input", {{"auto", T("Current TOS", "TOS en cours")}, {"builtin:st", T("UK English (built-in)", "Anglais UK (intégré)")},
                      {"builtin:030", T("US English (built-in)", "Anglais US (intégré)")}}, "auto");
        std::size_t n = 3;
        for (const auto& name : g_tosFiles) d.values[n++] = {name.c_str(), name == "system:tos.img" ? "system/tos.img" : nullptr};
        defs.push_back(d);
    }
    defs.push_back(def("neost_osk_repeat_delay", T("Virtual keyboard direction repeat delay", "Délai de répétition du déplacement"),
        T("Frames before a held direction starts repeating.", "Trames avant qu'une direction tenue se répète."),
        "input", {{"0", off}, {"3", "3"}, {"6", "6"}, {"12", "12"}, {"18", "18"}, {"24", "24"},
                  {"30", "30"}, {"60", "60"}, {"90", "90"}, {"120", "120"}, {"180", "180"}}, "18"));
    defs.push_back(def("neost_osk_repeat_period", T("Virtual keyboard direction repeat interval", "Intervalle de répétition du déplacement"),
        T("Frames between repeats while holding a direction.", "Trames entre deux déplacements répétés."),
        "input", {{"1", "1"}, {"2", "2"}, {"3", "3"}, {"4", "4"}, {"6", "6"}, {"12", "12"},
                  {"18", "18"}, {"30", "30"}, {"60", "60"}, {"90", "90"}, {"120", "120"}, {"180", "180"}}, "4"));
    defs.push_back(def("neost_pointer", T("Touch moves the GEM pointer", "Le toucher déplace le pointeur GEM"),
        T("On the GEM desktop and in GEM programs, a touch (or a click on RetroArch's pointer) puts the "
          "mouse pointer there and clicks. Games keep the relative mouse.",
          "Sur le bureau GEM et dans les programmes GEM, un toucher (ou un clic sur le pointeur de RetroArch) "
          "y place le pointeur de la souris et clique. Les jeux gardent la souris relative."),
        "input", {{"enabled", on}, {"disabled", off}},
#if defined(__ANDROID__)
        "enabled"));
#else
        "disabled"));
#endif
    defs.push_back(def("neost_mouse_speed", T("Mouse speed", "Vitesse de la souris"), nullptr, "input",
        {{"50", "50 %"}, {"75", "75 %"}, {"100", "100 %"}, {"150", "150 %"}, {"200", "200 %"}, {"300", "300 %"}},
        "100"));
    const std::initializer_list<retro_core_option_value> mouseSpeeds = {
        {"linked", T("Follow mouse speed", "Suivre la vitesse de la souris")},
        {"25", "25 %"}, {"50", "50 %"}, {"75", "75 %"}, {"100", "100 %"}, {"125", "125 %"},
        {"150", "150 %"}, {"175", "175 %"}, {"200", "200 %"}, {"250", "250 %"}, {"300", "300 %"}, {"400", "400 %"}};
    defs.push_back(def("neost_mouse_host_speed", T("Physical mouse sensitivity", "Sensibilité de la souris physique"),
        T("Applies to relative mouse input from the frontend, including the dedicated netplay mouse port.",
          "S'applique aux déplacements relatifs de la souris du frontend, y compris au port souris du netplay."),
        "input", mouseSpeeds, "linked"));
    defs.push_back(def("neost_mouse_pad_speed", T("Gamepad mouse sensitivity", "Sensibilité de la souris à la manette"),
        T("Applies to stick and D-pad mouse movement. Bind Mouse precision or Mouse fast to a button for temporary control.",
          "S'applique à la souris au stick ou à la croix. Assignez Souris de précision ou Souris rapide pour un réglage temporaire."),
        "input", mouseSpeeds, "linked"));
    defs.push_back(def("neost_drive_sound", T("Drive sounds", "Bruits du lecteur"),
        T("The motor, the head steps and the seeks of a real Epson drive (samples by Stefan jL, from STeem SSE), "
          "in system/neost/drivesound. Silent while the drive is empty.",
          "Le moteur, les pas et les déplacements de tête d'un vrai lecteur Epson (échantillons de Stefan jL, "
          "de STeem SSE), dans system/neost/drivesound. Silencieux lecteur vide."),
        "media", {{"enabled", on}, {"disabled", off}}, "enabled"));
    defs.push_back(def("neost_drive_sound_set", T("Drive sound samples", "Échantillons du lecteur"),
        T("Steem SSE: a real Epson drive (Stefan jL), in system/neost/drivesound/epson_smd480l. "
          "MAME: its 3.5-inch drive (CC0), in system/neost/drivesound/mame_35.",
          "Steem SSE : un vrai lecteur Epson (Stefan jL), dans system/neost/drivesound/epson_smd480l. "
          "MAME : son lecteur 3\"½ (CC0), dans system/neost/drivesound/mame_35."),
        "media", {{"steem", "Steem SSE"}, {"mame", "MAME"}}, "steem"));
    defs.push_back(def("neost_drive_volume", T("Drive sound volume", "Volume des bruits du lecteur"), nullptr, "media",
        {{"25", "25 %"}, {"50", "50 %"}, {"75", "75 %"}, {"100", "100 %"}, {"150", "150 %"}, {"200", "200 %"}}, "75"));
    defs.push_back(def("neost_audio_rate", T("Audio sample rate (reload)", "Débit audio (recharger)"),
        T("Sample rate sent to the frontend, including the floppy drive sounds.",
          "Débit envoyé au frontend, bruits du lecteur de disquettes compris."),
        "audio", {{"11025", "11.025 kHz"}, {"16000", "16 kHz"}, {"22050", "22.05 kHz"},
                  {"32000", "32 kHz"}, {"44100", "44.1 kHz"}, {"48000", "48 kHz"}, {"96000", "96 kHz"}}, "48000"));
    defs.push_back(def("neost_audio_lowpass", T("Output low-pass filter", "Filtre passe-bas de sortie"),
        T("Tame high frequencies in the emulated audio mix.", "Atténue les aigus dans le mixage du son émulé."),
        "audio", {{"0", off}, {"3000", "3 kHz"}, {"6000", "6 kHz"}, {"10000", "10 kHz"}}, "0"));
    defs.push_back(def("neost_audio_highpass", T("Output high-pass filter", "Filtre passe-haut de sortie"),
        T("Remove DC and attenuate low frequencies in the emulated audio mix.",
          "Retire la composante continue et atténue les graves dans le mixage du son émulé."),
        "audio", {{"0", off}, {"20", "20 Hz"}, {"60", "60 Hz"}, {"120", "120 Hz"}}, "0"));
    defs.push_back(def("neost_save_floppy", T("Personal save floppy (reload)", "Disquette de sauvegarde (recharger)"),
        T("Add a formatted 720 KiB save floppy to Disc Control for floppy games, kept in the save directory.",
          "Ajoute dans Disc Control une disquette de sauvegarde formatée de 720 Kio pour les jeux sur disquette."),
        "media", {{"disabled", off}, {"enabled", on}}, "disabled"));
    defs.push_back(def("neost_gemdos_writes", T("Program folder writes (reload)", "Écritures du dossier du programme (recharger)"),
        T("Where a program started as C: (.prg, .tos or a .gem folder) writes its files. Private copy keeps "
          "your folder unchanged: NeoST copies it once to saves/neost/programs. Original folder lets the "
          "program write next to it.",
          "Où écrit un programme lancé en C: (.prg, .tos ou dossier .gem). Copie privée laisse votre dossier "
          "intact : NeoST le copie une fois dans saves/neost/programs. Dossier d'origine laisse le programme "
          "écrire à côté de lui."),
        "media", {{"copy", T("Private copy", "Copie privée")}, {"original", T("Original folder", "Dossier d'origine")}},
        "copy"));
    defs.push_back(def("neost_autorun", T("Start the program (restart)", "Lancer le programme (redémarrage)"),
        T("A floppy that does not boot by itself but holds one game program: start it from the desktop, "
          "as a double-click would.",
          "Une disquette qui ne démarre pas seule mais porte un seul programme de jeu : le lancer depuis le "
          "bureau, comme un double-clic."),
        "media", {{"enabled", on}, {"disabled", off}}, "enabled"));
    defs.push_back(def("neost_midi_in", T("MIDI IN (restart)", "MIDI IN (redémarrage)"),
        T("Frontend reads RetroArch's MIDI input for live playing. Loopback connects the Atari's "
          "MIDI OUT to its MIDI IN and disconnects both host routes.",
          "Frontend lit l'entrée MIDI de RetroArch pour jouer en direct. Le bouclage relie le MIDI OUT "
          "de l'Atari à son MIDI IN et déconnecte les deux routes hôte."),
        "media", {{"disabled", off}, {"enabled", T("Frontend (live)", "Frontend (direct)")},
                  {"loopback", T("Internal loopback", "Bouclage interne")}}, "disabled"));
    defs.push_back(def("neost_midi_out", T("MIDI OUT to frontend", "MIDI OUT vers le frontend"),
        T("Send MIDI to the output selected in RetroArch (Settings > Audio > MIDI). Ignored in internal loopback mode.",
          "Envoie le MIDI à la sortie choisie dans RetroArch (Réglages > Audio > MIDI). Ignoré en mode bouclage interne."),
        "media", {{"enabled", on}, {"disabled", off}}, "enabled"));
    defs.push_back(def("neost_fast_floppy", T("Fast floppy loading", "Chargement accéléré"),
        T("While the Atari reads a floppy in silence, run up to 8 Atari frames per host frame. The emulation stays "
          "exact: only the waiting is shorter. Music playing during a load keeps its speed.",
          "Tant que l'Atari lit une disquette en silence, jusqu'à 8 trames de l'Atari par trame de l'ordinateur. "
          "L'émulation reste exacte : seule l'attente raccourcit. Une musique jouée pendant un chargement garde sa vitesse."),
        "media", {{"enabled", on}, {"disabled", off}}, "enabled"));
    defs.push_back(def("neost_disk_control_drive", T("Disc Control drive", "Lecteur piloté par Disc Control"),
        T("Choose the floppy drive controlled by the Quick Menu and next or previous disk buttons. "
          "CDs are available with drive A selected.",
          "Choisit le lecteur piloté par le menu rapide et les boutons de changement de disque. "
          "Les CD sont accessibles quand le lecteur A est sélectionné."),
        "media", {{"a", "A"}, {"b", "B"}}, "a"));
    for (unsigned i = 0; i < std::size(kInstalledDiskOptions); ++i) {
        const char* label = i == 0 ? T("Installed hard disk 1 (reload)", "Disque dur installé 1 (recharger)")
                                  : T("Installed hard disk 2 (reload)", "Disque dur installé 2 (recharger)");
        auto d = def(kInstalledDiskOptions[i], label,
            T("Disk image or GEMDOS folder in system/neost/harddisks. Used with the desktop, floppies and CDs. "
              "Content that supplies its own hard disk or GEMDOS drive takes precedence.",
              "Image ou dossier GEMDOS dans system/neost/harddisks. Utilisé avec le bureau, les disquettes et "
              "les CD. Un contenu avec son propre disque dur ou lecteur GEMDOS a la priorité."),
            "media", {{"none", T("None", "Aucun")}}, "none");
        std::size_t n = 1;
        for (const auto& disk : g_installedDisks) d.values[n++] = {disk.name.c_str(), nullptr};
        defs.push_back(d);
    }
    defs.push_back(def("neost_system_disk_access", T("Installed hard disk access (reload)", "Accès aux disques durs installés (recharger)"),
        T("Automatic protects GEMDOS folders and lets the Atari write to private disk image copies. "
          "Writable folders receive writes directly. Protection applies when content is reloaded.",
          "Automatique protège les dossiers GEMDOS et permet l'écriture sur les copies privées des images. "
          "Les dossiers inscriptibles reçoivent directement les écritures. Pris en compte au rechargement."),
        "media", {{"auto", T("Automatic", "Automatique")}, {"protected", T("Write protected", "Protégé en écriture")},
                  {"writable", T("Writable", "Inscriptible")}}, "auto"));
    neost::lr::appendPlayerOptions(defs, fr);   // image, son, système, disquettes (PlayerOptions)
    lrinput::appendOptions(defs, fr);   // boutons des joueurs 1 et 2, ports, tir automatique…
    orderOptions(defs);
    retro_core_option_v2_definition end{};
    defs.push_back(end);
}

std::string optionValue(const char* key, const char* dflt) {
    retro_variable v{key, nullptr};
    if (g_env && g_env(RETRO_ENVIRONMENT_GET_VARIABLE, &v) && v.value) return v.value;
    return dflt;
}

uint32_t audioRateOption() {
    constexpr std::array<uint32_t, 7> rates{11025, 16000, 22050, 32000, 44100, 48000, 96000};
    const std::string value = optionValue("neost_audio_rate", "48000");
    const char* end = value.data() + value.size();
    uint32_t rate = 0;
    const auto parsed = std::from_chars(value.data(), end, rate);
    if (parsed.ec == std::errc{} && parsed.ptr == end && std::find(rates.begin(), rates.end(), rate) != rates.end())
        return rate;
    return kDefaultSampleRate;
}

unsigned unsignedOption(const char* key, const char* fallback) {
    const auto value = optionValue(key, fallback);
    unsigned n = 0;
    const auto end = value.data() + value.size();
    const auto parsed = std::from_chars(value.data(), end, n);
    return parsed.ec == std::errc{} && parsed.ptr == end ? n : unsigned(std::atoi(fallback));
}

struct RuntimeOptions {
    enum class Framing { Adaptive, Active, Crop240, Crop270, Full } framing = Framing::Adaptive;
    enum class VideoDouble { Off, Medium, Both } videoDouble = VideoDouble::Off;
    enum class FloppyIndicators { Off, Activity, Status } floppyIndicators = FloppyIndicators::Off;
    enum class Performance { Off, Details, Overlay } performance = Performance::Off;
    unsigned overscanMargin = 0;
    bool mouseStick = true;
    bool hostMouse = true;
    bool hostKeyboard = true;
#if defined(__ANDROID__)
    bool pointer = true;
#else
    bool pointer = false;
#endif
    double mouseHostGain = 1.0, mousePadGain = 1.0;
    bool fastFloppy = true;
    bool midiOut = true;
    bool driveSound = true;
    unsigned lowPass = 0, highPass = 0;
    unsigned haltResetSeconds = 0;
    bool haltResetRepeat = false;
    float driveVolume = 0.75f;
} g_opt;

// Options appliquées à chaud (PlayerOptions) : aspect à réannoncer, protection et
// écritures des disquettes. Définie après la session.
bool g_aspectDirty = false;
void applyLiveOptions();
void updateHostKeyboard();
int diskControlDrive();
// Norme vidéo imposée au dernier chargement (option « Video standard », redémarrage).
neost::lr::PlayerOptions::VideoStd g_videoStd = neost::lr::PlayerOptions::VideoStd::Auto;
// 60 Hz attendus de ce TOS : son en-tête, sauf norme imposée.
bool effectiveNtsc(const neost::TosInfo& t) {
    using VStd = neost::lr::PlayerOptions::VideoStd;
    return g_videoStd == VStd::Auto ? t.ntsc : g_videoStd == VStd::Ntsc;
}

void keyboardOptionRead(const std::string& value);

void readRuntimeOptions() {
    const std::string f = optionValue("neost_framing", "adaptive");
    g_opt.framing = f == "active" ? RuntimeOptions::Framing::Active
                  : f == "240"    ? RuntimeOptions::Framing::Crop240
                  : f == "270"    ? RuntimeOptions::Framing::Crop270
                  : f == "full"   ? RuntimeOptions::Framing::Full
                                  : RuntimeOptions::Framing::Adaptive;
    const std::string doubling = optionValue("neost_video_double", "off");
    const auto videoDouble = doubling == "both" ? RuntimeOptions::VideoDouble::Both
                           : doubling == "medium" ? RuntimeOptions::VideoDouble::Medium : RuntimeOptions::VideoDouble::Off;
    if (videoDouble != g_opt.videoDouble) g_aspectDirty = true;
    g_opt.videoDouble = videoDouble;
    const auto floppyIndicators = optionValue("neost_floppy_indicators", "off");
    g_opt.floppyIndicators = floppyIndicators == "status" ? RuntimeOptions::FloppyIndicators::Status
                          : floppyIndicators == "activity" ? RuntimeOptions::FloppyIndicators::Activity
                                                          : RuntimeOptions::FloppyIndicators::Off;
    const auto performance = optionValue("neost_performance_counters", "off");
    g_opt.performance = performance == "overlay" ? RuntimeOptions::Performance::Overlay
                      : performance == "details" ? RuntimeOptions::Performance::Details
                                                  : RuntimeOptions::Performance::Off;
    g_opt.overscanMargin = std::min(unsignedOption("neost_overscan_margin", "0"), 75u);
    g_opt.mouseStick = optionValue("neost_mouse_stick", "enabled") != "disabled";
    g_opt.hostMouse = optionValue("neost_host_mouse", "enabled") != "disabled";
    updateHostKeyboard();
    lrinput::readOptions(optionValue, g_opt.mouseStick);
    lrinput::publishDescriptors(g_env);
#if defined(__ANDROID__)
    g_opt.pointer = optionValue("neost_pointer", "enabled") != "disabled";
#else
    g_opt.pointer = optionValue("neost_pointer", "disabled") == "enabled";
#endif
    const auto commonSpeed = optionValue("neost_mouse_speed", "100");
    auto mouseGain = [&](const char* key) {
        const auto speed = optionValue(key, "linked");
        return std::clamp(std::atoi((speed == "linked" ? commonSpeed : speed).c_str()), 25, 400) / 100.0;
    };
    g_opt.mouseHostGain = mouseGain("neost_mouse_host_speed");
    g_opt.mousePadGain = mouseGain("neost_mouse_pad_speed");
    g_opt.fastFloppy = optionValue("neost_fast_floppy", "enabled") != "disabled";
    g_opt.midiOut = optionValue("neost_midi_out", "enabled") != "disabled";
    g_opt.driveSound = optionValue("neost_drive_sound", "enabled") != "disabled";
    g_opt.lowPass = std::min(unsignedOption("neost_audio_lowpass", "0"), 10000u);
    g_opt.highPass = std::min(unsignedOption("neost_audio_highpass", "0"), 120u);
    g_opt.haltResetSeconds = std::min(unsignedOption("neost_halt_reset_delay", "0"), 60u);
    g_opt.haltResetRepeat = optionValue("neost_halt_reset_policy", "once") == "repeat";
    g_opt.driveVolume = float(std::atoi(optionValue("neost_drive_volume", "75").c_str())) / 100.0f;
    if (neost::lr::readPlayerOptions(&optionValue)) g_aspectDirty = true;
    applyLiveOptions();
    diskControlDrive();
    keyboardOptionRead(optionValue("neost_ikbd", "simulated"));
    neost::lr::oskSetPauseOnHelp(optionValue("neost_help_pause", "enabled") != "disabled");
    neost::lr::oskSetTiming(unsignedOption("neost_osk_press", "1"),
                           unsignedOption("neost_osk_repeat_delay", "18"),
                           unsignedOption("neost_osk_repeat_period", "4"));
}

// =============================================================================
//  La session
// =============================================================================
struct Disk {
    std::string path, label;
    std::string mountedPath{};   // chemin effectivement ouvert, copie privée comprise
    std::string unpacked{};      // entrée d'archive : la disquette qui en sort, une fois extraite
    bool noFloppy = false;       // archive sans disquette : ne pas la rouvrir à chaque reprise d'état
    bool cd = false;             // disque compact (.iso, .cue) : il va au lecteur de CD-ROM
    bool readOnly = false;       // languette déclarée dans la liste
};

// Chronométrage local : aucune mesure ne participe aux décisions de la machine ou à ses états.
using PerfClock = std::chrono::steady_clock;
using Microseconds = std::chrono::microseconds;

bool performanceEnabled() { return g_opt.performance != RuntimeOptions::Performance::Off; }

struct PerfWindow {
    std::array<int64_t, 120> samples{};
    std::size_t next = 0, count = 0;
    int64_t total = 0;

    void add(int64_t us) {
        total += us - samples[next];
        samples[next] = us;
        next = (next + 1) % samples.size();
        count = std::min(count + 1, samples.size());
    }

    int64_t mean() const { return count ? total / int64_t(count) : 0; }
    int64_t peak() const { return *std::max_element(samples.begin(), samples.end()); }
};

struct PerfCounters {
    PerfWindow displayed, hidden;
    std::optional<int64_t> reset, save, restore;
};

struct MeasureCall {
    explicit MeasureCall(std::optional<int64_t>& result)
        : target(performanceEnabled() ? &result : nullptr), start(target ? PerfClock::now() : PerfClock::time_point{}) {}
    ~MeasureCall() {
        if (target) *target = std::chrono::duration_cast<Microseconds>(PerfClock::now() - start).count();
    }
    std::optional<int64_t>* const target;
    const PerfClock::time_point start;
};

struct Session {
    std::unique_ptr<Machine> machine;
    int stWake = -1;     // -1 : à choisir au chargement ; 0 : défaut du Shifter
    bool randomWake = false;
    uint32_t haltCycles = 0;
    uint8_t soundHold = 0;                 // trames à vitesse exacte après un son (cf. machineSounds)
    bool haltRestarted = false;
    neost::FramingLatch latch;
    neost::pacing::AvTracker av;
    neost::pacing::AudioPacer pacer;
    uint32_t audioRate = kDefaultSampleRate;
    PerfCounters perf;
    struct OutputFilter {
        unsigned lowHz = 0, highHz = 0;
        std::array<float, 2> low{}, dc{};
    } filter;
    uint32_t driveAudioRate = 0;
    neost::DriveSoundMix::Set driveSet = neost::DriveSoundMix::Set::None;
    bool saveFloppy = false;
    bool megaSteFpu = false;
    bool driveDoubleSided[2] = {true, true};
    std::string cartridgeOption;
    std::string oskLayout;
    // Processeur du clavier : réglage lu (option neost_ikbd) et mode voulu pour la Machine.
    // Le mode suit l'option quand elle change, et l'état repris quand il porte l'autre
    // (convertKeyboardForState) : un retour arrière qui traverse le changement le défait.
    std::string ikbdOption;
    bool ikbdReal = false;
    neost::FrameMixBuffers mix;
    std::vector<int16_t> pcm;
    std::vector<uint16_t> video16;
    std::vector<uint32_t> videoDouble;
    float aspect = 4.0f / 3.0f;            // dernier rapport d'aspect annoncé
    int rx = 0, ry = 0, rw = 0, rh = 0;    // dernier cadre envoyé (dans le tampon)
    std::vector<Disk> playlist;
    unsigned diskIndex = 0;
    bool ejected = false;
    unsigned diskIndexB = 0;
    bool ejectedB = true;
    bool diskControlOptionB = false;
    int diskControlOverride = -1;         // -1 : suivre l'option du frontend
    int cdIde = -1;                        // lecteur de CD-ROM : unité IDE (ATAPI), -1 : SCSI ID 6
    std::string tosPath;
    std::size_t stateBound = 0;            // taille annoncée par retro_serialize_size
    bool overlayFullSaid = false;          // calque ACSI trop gros pour l'état : dit une fois
    std::array<bool, 128> padKeys{};       // scancodes tenus par les manettes (InputMap)
    std::array<bool, 128> keyHeld{};       // scancodes tenus par le mode clavier actif
    neost::stkeys::HeldKeys<RETROK_LAST> callbackKeys;  // touches physiques du rappel
    bool mouseL = false, mouseR = false;
    double mouseFracX = 0, mouseFracY = 0;
    bool ledOn = false, ledBOn = false;          // témoins des lecteurs A et B
    std::string driveBLabel;                     // disquette du lecteur B, vide sinon
    bool inputHeld = false;                // une entrée tenue cette trame (cf. retro_run)
    // Pointeur absolu (toucher) : actions en file, servies quand le curseur GEM a atteint
    // leur position (Machine::desktopMouseMove) — un tap plus court que le trajet du
    // curseur garderait sinon son appui sans son clic.
    struct PointerAction { int x, y; bool left; };
    std::vector<PointerAction> pointerQueue;
    bool pointerHeld = false;
    bool pointerSkip = false;   // appui refusé, file pleine : son relâché ne s'enfile pas
    // Bruits du lecteur : événements du FDC recueillis pendant les trames émulées, joués
    // seulement si la trame est entendue (cf. retro_run).
    neost::DriveSoundMix drive;
    std::vector<FdcSound> fdcEvents;
    int pointerX = 0, pointerY = 0;
    bool loaded = false;
    // Cadence annoncée au frontend (cycles par trame). Au démarrage, la Glue tourne à
    // 60 Hz jusqu'à ce que le TOS écrive $FF820A : annoncer ce passage réinitialiserait
    // deux fois le pilote vidéo. Les changements de cadence attendent donc la fin d'une
    // grâce (trames montrées), puis seule la cadence établie est annoncée.
    int64_t announcedFc = 0;
    int timingGrace = 0;
    // Machine automatique : le contenu, et la machine imposée après un arrêt du 68000 sur
    // un périphérique absent (cf. checkMissingHardware). Un seul redémarrage par contenu.
    std::string content;
    uint64_t ioFaultsSeen = 0;                     // Bus::missingIoFaults déjà examinées
    uint64_t voidBase = 0;                         // Bus::voidWrites à la dernière reprise
    // Repli de TOS (cf. checkBootFailed) : la disquette devait démarrer seule, n'offre rien
    // à lancer, et la machine reste au bureau GEM. TOS déjà essayés pour ce contenu, et
    // celui imposé au prochain chargement.
    bool bootExpected = false;
    int64_t framesSinceLoad = 0;
    int desktopSeen = 0;
    std::vector<std::string> triedTos;
    // Point du journal GEMDOS de chaque état produit (identité de l'état → point) : une
    // reprise rend aux fichiers de C: leur contenu d'alors. Borné, les plus anciens oubliés.
    std::unordered_map<uint64_t, uint64_t> journalMarks;
    std::deque<uint64_t> journalOrder;
    // Seconde instance de l'anticipation (RetroArch « second instance ») : elle reçoit les
    // états de l'instance principale, sur le MÊME dossier C:, et n'en produit jamais
    // (reconnue à une reprise en RUNAHEAD_SAME_BINARY sans avoir sauvé elle-même). Rien de
    // ce qu'elle écrit n'atteint l'hôte : disquette et disque dur gardés en calque
    // (applyLiveOptions), et ce qu'elle écrit sur C: pendant ses trames d'avance défait à la
    // fin de chacune (secondaryMark : point du journal de sa dernière reprise, 0 sinon),
    // sinon l'instance principale le lisait à sa trame suivante.
    bool secondary = false;
    uint64_t secondaryMark = 0;
    std::string keptNotified;                    // dossier de copies de secours déjà annoncé
    std::string folderNotified;                  // C: d'un autre contenu déjà annoncé (noteOtherFolder)
    // RAM publiée par SET_MEMORY_MAPS. Un redémarrage automatique remplace la Machine : sa
    // RAM est gardée jusqu'à la fin du contenu, un frontend qui ne relit pas la carte
    // republiée (ou une Machine qui ne se reconstruit pas) ne lit jamais de mémoire libérée.
    const uint8_t* publishedRam = nullptr;
    std::vector<std::vector<uint8_t>> retiredRam;
    bool serializedOnce = false;
    std::string tosOverride;
    MachineType lastMachine = MachineType::St;
    int restarts = 0;                              // redémarrages sur une autre machine
    bool machineForced = false;
    MachineType forcedMachine = MachineType::St;
    std::size_t ramForced = 0;                     // mémoire automatique : RAM imposée, 0 sinon
    bool playlistMachine = false, playlistRam = false;  // réglages explicites du contenu chargé
    // Dernier redémarrage automatique (autre machine, plus de RAM, autre TOS) : réglages
    // d'avant, et la configuration de la Machine d'alors. Une reprise d'état de cette
    // Machine-là le défait (cf. undoRestartFor).
    struct RestartUndo {
        bool valid = false;
        bool machineForced = false;
        MachineType forcedMachine = MachineType::St;
        std::string tosOverride;
        std::size_t ramForced = 0;
        int restarts = 0;
        std::vector<std::string> triedTos;
        bool bootExpected = false;
        uint8_t machine = 0;
        uint32_t ram = 0;
        uint32_t rom = 0;                          // empreinte de la ROM (Machine::romFingerprint)
    } undo;
    std::vector<std::pair<uint8_t, int64_t>> midiOut;   // octets MIDI OUT de la trame, datés
    int64_t midiLastCycle = -1;                    // cycle du dernier octet envoyé
    std::vector<uint8_t> crashRecord;              // $380-$3CF à la 1re écriture perdue
    uint32_t voidAddr = 0;                         // dernière écriture perdue (Bus::lastVoidWrite)
    std::vector<Acsi::BasePtr> hdBases;            // disque dur : bases de la session (Acsi::rememberBases)
} g_s;
constexpr int kTimingGraceFrames = 120;

// =============================================================================
//  Vrai processeur du clavier (HD6301)
// =============================================================================
// La ROM du clavier appartient à Atari : le paquet ne la livre jamais (garde de
// package_libretro.sh). Le joueur pose SON image dans system/neost/ikbd.rom ; elle est
// reconnue comme au bureau, au headless et sur la page web : 4 096 octets et le CRC-32 de
// la seule version connue (Ikbd::isMcuRom). Relue à chaque demande tant qu'elle manque :
// un fichier posé pendant la session sert sans recharger le contenu.
std::vector<uint8_t> g_ikbdRom;

// Rend vrai si l'image est prête ; sinon `why` dit au joueur quoi faire.
bool readIkbdRom(std::string& why) {
    if (!g_ikbdRom.empty()) return true;
    if (g_systemDir.empty()) {
        why = neost::lr::L("Keyboard ROM not found: the frontend gives no system directory; simulated keyboard kept",
                           "ROM du clavier introuvable : le frontend ne donne pas de dossier système ; clavier simulé gardé");
        return false;
    }
    bool seen = false;
    for (const char* name : {"ikbd.rom", "IKBD.ROM"}) {
        std::vector<uint8_t> rom;
        const std::string path = (fs::path(systemNeostDir()) / name).string();
        std::FILE* f = neost::u8::fopen(path, "rb");
        if (!f) continue;
        seen = true;
        rom.resize(8192);
        rom.resize(std::fread(rom.data(), 1, rom.size(), f));
        std::fclose(f);
        if (Ikbd::isMcuRom(rom.data(), rom.size())) {
            g_ikbdRom = std::move(rom);
            return true;
        }
    }
    why = seen ? neost::lr::L("system/neost/ikbd.rom is not the 4 KB HD6301V1 keyboard ROM of the Atari ST; "
                              "simulated keyboard kept",
                              "system/neost/ikbd.rom n'est pas la ROM HD6301V1 de 4 Ko du clavier de l'Atari ST ; "
                              "clavier simulé gardé")
               : neost::lr::L("Keyboard ROM not found: put the 4 KB HD6301V1 image in system/neost/ikbd.rom; "
                              "simulated keyboard kept",
                              "ROM du clavier introuvable : poser l'image HD6301V1 de 4 Ko dans system/neost/ikbd.rom ; "
                              "clavier simulé gardé");
    return false;
}

// Met la Machine dans le mode voulu (g_s.ikbdReal). Changer de mode redémarre le clavier,
// comme au bureau. Sans ROM utilisable, le clavier simulé reste et le joueur le lit.
// `announce` : dire le mode obtenu (chargement du contenu, changement d'option).
void applyKeyboardProcessor(Machine& m, bool announce) {
    if (!g_s.ikbdReal) {
        if (!m.ikbd.hasMcu()) return;
        m.ikbd.removeMcu();
        logf(RETRO_LOG_INFO, "keyboard: simulated (HLE)\n");
        if (announce) notify(neost::lr::L("Keyboard: simulated", "Clavier : simulé"), 2000);
        return;
    }
    if (m.ikbd.hasMcu()) return;
    std::string why;
    if (!readIkbdRom(why) || !m.ikbd.setMcuRom(g_ikbdRom.data(), g_ikbdRom.size())) {
        g_s.ikbdReal = false;
        notify(why.empty() ? std::string("Keyboard processor refused; simulated keyboard kept") : why, 6000,
               RETRO_LOG_WARN);
        return;
    }
    logf(RETRO_LOG_INFO, "keyboard: real HD6301 processor (LLE)\n");
    if (announce) notify(neost::lr::L("Keyboard: real HD6301 processor", "Clavier : vrai processeur HD6301"), 2000);
}

// Option lue (readRuntimeOptions) : appliquée quand elle CHANGE seulement. Un état repris
// avec l'autre mode l'emporte jusqu'au prochain changement de l'option.
void keyboardOptionRead(const std::string& value) {
    if (value == g_s.ikbdOption) return;
    g_s.ikbdOption = value;
    g_s.ikbdReal = value == "real";
    if (g_s.machine) applyKeyboardProcessor(*g_s.machine, true);
}

// État refusé parce qu'il a été pris avec l'autre processeur du clavier (Ikbd::serializeMcu :
// « keyboard processor: same ROM setting required ») : la Machine passe dans le mode de
// l'état, qui se recharge. Refusé encore (ou ROM absente pour un état du vrai processeur),
// la session revient telle qu'elle était : mode et machine.
bool convertKeyboardForState(const uint8_t* data, std::size_t size) {
    if (!g_s.machine || g_s.machine->lastStateError().find("keyboard processor") == std::string::npos) return false;
    Machine& m = *g_s.machine;
    const bool wasReal = m.ikbd.hasMcu();
    std::string why;
    if (!wasReal && !readIkbdRom(why)) {
        logf(RETRO_LOG_WARN, "state taken with the real keyboard processor, whose ROM is missing or refused\n");
        unsigned ctx = RETRO_SAVESTATE_CONTEXT_NORMAL;
        if (!g_env(RETRO_ENVIRONMENT_GET_SAVESTATE_CONTEXT, &ctx) || ctx == RETRO_SAVESTATE_CONTEXT_NORMAL
            || ctx == RETRO_SAVESTATE_CONTEXT_ROLLBACK_NETPLAY)
            notify(neost::lr::L("State refused: it needs the keyboard ROM (system/neost/ikbd.rom)",
                                "État refusé : il demande la ROM du clavier (system/neost/ikbd.rom)"),
                   6000, RETRO_LOG_WARN);
        return false;
    }
    std::vector<uint8_t> before;
    if (!m.saveState(before)) return false;
    g_s.ikbdReal = !wasReal;
    applyKeyboardProcessor(m, false);
    if (m.ikbd.hasMcu() != !wasReal || !m.loadStateWithMedia(data, size)) {
        g_s.ikbdReal = wasReal;
        applyKeyboardProcessor(m, false);
        m.loadState(before.data(), before.size());
        return false;
    }
    logf(RETRO_LOG_INFO, "state taken with the %s keyboard: processor switched\n", wasReal ? "simulated" : "real");
    return true;
}

// Copie privée d'une disquette dans le dossier des sauvegardes : l'original n'est
// jamais écrit (docs/LIBRETRO.md, « Le reste du métier »). Les écritures STX/IPF vont
// dans le `.wd1772` voisin de la copie. Sans dossier de sauvegardes, l'original est
// monté et la recopie vers le fichier hôte coupée.
// Le dossier de NeoST dans les sauvegardes de RetroArch (vide sans dossier de sauvegardes).
// Forme normale : resolveForeignDisk rend lexically_normal, et le FDC compare ce
// chemin au montage en cours CHAÎNE contre chaîne. Un dossier tel que le frontend
// le donne (« D:/x/saves » sous Windows, mêlé ensuite de « \ » ; « …/saves/. »)
// faisait de chaque reprise d'état un remontage du disque, sous un autre nom que
// celui de la liste — index du disque et état suivant changés (CI libretro-windows,
// state_audio_phase et disk_control_state).
fs::path neostSaveDir() {
    return g_saveDir.empty() ? fs::path() : (fs::path(g_saveDir) / "neost").lexically_normal();
}

bool insideSaveDir(const std::string& path) {
    if (g_saveDir.empty()) return false;
    const std::string base = (neostSaveDir() / "").lexically_normal().string();
    const std::string p = fs::path(path).lexically_normal().string();
    return p.compare(0, base.size(), base) == 0;
}

// Identité du support ORIGINAL, commune aux joueurs qui ont rangé la même
// image ailleurs. Les écritures de l'Atari ne modifient que la copie.
using neost::fileImageKey;
using neost::hashImageBytes;
using neost::imageKey;
using neost::imageNameHash;
using neost::kImageHashSeed;

// Dossier de travail « <key>.tmp-N », publié ensuite par un renommage. Ceux qu'une copie
// interrompue (processus tué, panne) a laissés depuis plus d'une heure sont effacés : sans
// cela, chaque échec en laissait un de plus dans les sauvegardes, pour toujours.
fs::path makeStage(const fs::path& parent, const std::string& key, std::error_code& ec) {
    const std::string prefix = key + ".tmp-";
    const auto now = fs::file_time_type::clock::now();
    std::error_code e2;
    for (const auto& d : fs::directory_iterator(parent, e2)) {
        const std::string n = d.path().filename().string();
        if (n.compare(0, prefix.size(), prefix) != 0) continue;
        const auto when = fs::last_write_time(d.path(), e2);
        if (!e2 && now - when > std::chrono::hours(1)) fs::remove_all(d.path(), e2);
    }
    fs::path stage;
    for (unsigned suffix = 0; ; ++suffix) {
        stage = parent / (prefix + std::to_string(suffix));
        ec.clear();
        if (fs::create_directory(stage, ec)) return stage;
        if (ec) return {};
    }
}

std::string privateCopy(const std::string& original, bool hardDisk = false) {
    if (g_saveDir.empty()) return {};
    // Disquette extraite ou copie ouverte explicitement. Les disques durs d'archive
    // gardent une base extraite intacte pour les états autonomes des sessions suivantes.
    if (insideSaveDir(original)) {
        const auto relative = fs::path(original).lexically_normal().lexically_relative(neostSaveDir());
        if (!hardDisk || relative.empty() || *relative.begin() != "archives") return original;
    }
    const auto key = fileImageKey(original);
    if (key.empty()) return {};
    const fs::path name = fs::path(original).filename();
    const fs::path base = neostSaveDir() / (hardDisk ? "harddisks" : "disks");
    // Le disque dur valide son état sur le nom de la copie et sa taille.
    // L'empreinte dans le nom empêche d'appliquer le calque d'un homonyme.
    const fs::path dir = hardDisk ? base / "by-image" / name / key : base / key;
    const fs::path leaf = hardDisk ? fs::path(key + name.extension().string()) : name;
    const fs::path dst = dir / leaf;
    std::error_code ec;
    if (fs::is_regular_file(dst, ec)) return dst.string();
    fs::create_directories(dir.parent_path(), ec);
    if (ec) return {};
    // Publier le répertoire complet en un renommage. Deux instances peuvent
    // copier la même source ; la seconde retrouve le répertoire déjà publié.
    const fs::path stage = makeStage(dir.parent_path(), key, ec);
    if (ec) return {};
    fs::copy_file(original, stage / leaf, ec);
    const fs::path legacy = base / name;
    std::error_code lookup;
    if (!ec && fs::is_regular_file(legacy, lookup)) {
        const auto ext = lower(name.extension().string());
        fs::path sidecar = legacy, newSidecar = stage / leaf;
        sidecar.replace_extension(".wd1772");
        newSidecar.replace_extension(".wd1772");
        if ((ext == ".stx" || ext == ".ipf" || ext == ".ctr") && fs::is_regular_file(sidecar, lookup) && fileImageKey(legacy) == key)
            fs::copy_file(sidecar, newSidecar, ec);
        logf(RETRO_LOG_INFO, "Previous private image remains available at %s\n", legacy.string().c_str());
    }
    if (!ec) fs::rename(stage, dir, ec);
    if (ec) {
        fs::remove_all(stage, lookup);
        if (!fs::is_regular_file(dst, lookup)) {
            logf(RETRO_LOG_WARN, "cannot copy %s to %s: %s\n", original.c_str(), dst.string().c_str(),
                 ec.message().c_str());
            return {};
        }
    }
    return dst.string();
}

// Image FAT12 720 Kio (même BPB que tools/make_floppy.py). Le numéro de série
// déterministe varie avec le jeu pour que TOS puisse détecter l'échange.
bool writeSaveFloppy(const fs::path& path, const std::string& key) {
    std::vector<uint8_t> disk(1440 * 512, 0);
    constexpr uint8_t boot[] = {
        0x60, 0x1C, 'N', 'e', 'o', 'S', 'T', ' ', 0, 0, 0, // saut, OEM, série
        0, 2, 2, 1, 0, 2, 112, 0, 0xA0, 0x05, 0xF9,      // secteur, cluster, FAT, taille
        3, 0, 9, 0, 2, 0, 0, 0                              // FAT, piste, faces, secteurs cachés
    };
    std::copy(std::begin(boot), std::end(boot), disk.begin());
    const uint64_t serial = hashImageBytes(kImageHashSeed, reinterpret_cast<const uint8_t*>(key.data()), key.size());
    for (unsigned i = 0; i < 3; ++i) disk[8 + i] = uint8_t(serial >> (8 * i));
    // Somme de boot Atari différente de $1234, quelle que soit la série.
    uint16_t checksum = 0;
    for (size_t i = 0; i < sizeof boot; i += 2)
        checksum += uint16_t((disk[i] << 8) | disk[i + 1]);
    checksum = uint16_t(~checksum);
    disk[510] = uint8_t(checksum >> 8);
    disk[511] = uint8_t(checksum);
    for (unsigned offset : {512u, 4u * 512u}) {
        disk[offset] = 0xF9;
        disk[offset + 1] = disk[offset + 2] = 0xFF;
    }
    std::ofstream out(neost::u8::path(path), std::ios::binary);
    out.write(reinterpret_cast<const char*>(disk.data()), disk.size());
    out.close();
    return bool(out);
}

std::string provisionSaveFloppy(const std::string& original, const std::string& playlistDisk) {
    if (g_saveDir.empty()) return {};
    auto key = fileImageKey(original);
    if (key.empty()) return {};
    // Deux M3U de même nom et de mêmes lignes peuvent référencer des jeux différents.
    if (!playlistDisk.empty()) {
        const auto diskKey = fileImageKey(playlistDisk);
        if (diskKey.empty()) return {};
        key += "-" + diskKey;
    }
    const auto base = neostSaveDir() / "savefloppies";
    const auto dir = base / key;
    constexpr const char* name = "Save Disk.st";
    const auto path = dir / name;
    std::error_code ec;
    if (fs::is_regular_file(path, ec)) return path.string();
    fs::create_directories(base, ec);
    if (ec) return {};
    // Publier l'image complète en une fois. Si une autre instance gagne, lire sa copie.
    const fs::path stage = makeStage(base, key, ec);
    if (ec) return {};
    if (writeSaveFloppy(stage / name, key)) fs::rename(stage, dir, ec);
    std::error_code cleanup;
    fs::remove_all(stage, cleanup);
    return fs::is_regular_file(path, ec) ? path.string() : std::string{};
}

// Dossier GEMDOS du joueur (programme .prg/.tos, dossier d'un marqueur .gem) : comme les
// disquettes, l'Atari n'écrit jamais à sa place. Le dossier est copié UNE fois dans
// saves/neost/programs/<empreinte>/<nom> et la copie est montée en C: ; elle garde ensuite
// les sauvegardes du jeu. L'empreinte porte sur les chemins relatifs (dossiers vides compris) et le CONTENU de
// l'original (qui ne change plus), comme celle d'une disquette : un dossier déplacé retrouve
// sa copie, un dossier modifié en reçoit une nouvelle. Au-delà de kFolderMaxBytes ou kFolderMaxFiles (un programme lancé
// depuis un dossier de téléchargements), rien n'est copié : rend vide, et l'appelant monte
// l'original en lecture seule.
constexpr uint64_t kFolderMaxBytes = 256u << 20;
constexpr std::size_t kFolderMaxFiles = 4096;

bool contentWritesInPlace() { return optionValue("neost_gemdos_writes", "copy") == "original"; }

// Reprise des sauvegardes d'une copie précédente du MÊME dossier (le joueur l'a mis à
// jour) dans la copie neuve `fresh`, sans jamais écraser ce qui pourrait être plus récent.
// Le manifeste de l'ancienne copie (.neost-source : empreinte de chaque fichier de
// l'original d'alors) dit ce que le jeu a écrit — les dates ne le disent pas : GEMDOS les
// pose à l'heure de l'Atari, souvent fixe. Un fichier écrit par le jeu passe :
//  · s'il manque à la copie neuve (fichier créé par le jeu) ;
//  · s'il y est identique à l'original d'avant (la mise à jour n'y a pas touché).
// Ailleurs (fichier changé des deux côtés, retiré par la mise à jour, même nom à une
// casse près), il reste dans l'ancienne copie, qui n'est jamais modifiée, et le joueur
// en est averti.
struct CarryReport { std::size_t brought = 0, left = 0; };

bool contentHash(const fs::path& file, uint64_t& out) {
    std::ifstream f(neost::u8::path(file), std::ios::binary);
    if (!f) return false;
    std::array<uint8_t, 65536> chunk;
    out = neost::kImageHashSeed;
    do {
        f.read(reinterpret_cast<char*>(chunk.data()), std::streamsize(chunk.size()));
        out = hashImageBytes(out, chunk.data(), static_cast<std::size_t>(f.gcount()));
    } while (f);
    return f.eof() && !f.bad();
}

CarryReport carryGameFiles(const fs::path& previous, const fs::path& fresh) {
    CarryReport r;
    std::map<std::string, uint64_t> manifest;
    {
        std::ifstream mark(neost::u8::path(previous.parent_path() / ".neost-source"), std::ios::binary);
        std::string line;
        std::getline(mark, line);   // chemin de l'original
        while (std::getline(mark, line)) {
            if (line.size() < 18 || line[16] != ' ') continue;
            const std::string hex = line.substr(0, 16);   // `end` pointe dedans : vivante jusqu'au test
            char* end = nullptr;
            const uint64_t h = std::strtoull(hex.c_str(), &end, 16);
            if (end == hex.c_str() + hex.size()) manifest[line.substr(17)] = h;
        }
    }
    // Noms de la copie neuve, à la casse près : GEMDOS ignore la casse, un « SAVE.DAT » posé
    // à côté d'un « save.dat » en ferait deux sur un système de fichiers qui la distingue.
    std::map<std::string, std::string> freshNames;
    std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(fresh, fs::directory_options::skip_permission_denied, ec);
         !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
        const std::string rel = it->path().lexically_relative(fresh).generic_string();
        freshNames[lower(rel)] = rel;
    }
    if (ec) return r;
    std::size_t seen = 0;
    uint64_t bytes = 0;
    for (auto it = fs::recursive_directory_iterator(previous, fs::directory_options::skip_permission_denied, ec);
         !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
        std::error_code e2;
        if (it->is_symlink(e2)) { if (it->is_directory(e2)) it.disable_recursion_pending(); continue; }
        if (!it->is_regular_file(e2)) continue;
        if (++seen > kFolderMaxFiles || (bytes += it->file_size(e2)) > kFolderMaxBytes) { ++r.left; break; }
        const std::string rel = it->path().lexically_relative(previous).generic_string();
        const auto known = manifest.find(rel);
        uint64_t now = 0;
        if (!contentHash(it->path(), now)) { ++r.left; continue; }
        if (known != manifest.end() && known->second == now) continue;     // pas écrit par le jeu
        const auto there = freshNames.find(lower(rel));
        const fs::path to = fresh / neost::u8::path(rel);
        if (there != freshNames.end()) {
            uint64_t target = 0;
            if (there->second != rel || known == manifest.end() || !contentHash(to, target) || target != known->second) {
                ++r.left;   // la mise à jour l'a changé aussi, ou l'a ajouté sous ce nom
                continue;
            }
        } else if (known != manifest.end()) {
            ++r.left;       // retiré par la mise à jour
            continue;
        }
        // Copie à côté puis renommage : jamais un fichier à moitié écrit dans C:.
        fs::path part = to;
        part += ".neost-part";
        fs::create_directories(to.parent_path(), e2);
        if (!e2) fs::copy_file(it->path(), part, fs::copy_options::overwrite_existing, e2);
        if (!e2) {
            std::error_code dated;
            const auto when = fs::last_write_time(it->path(), dated);
            if (!dated) fs::last_write_time(part, when, dated);
            fs::rename(part, to, e2);
        }
        if (e2) { fs::remove(part, e2); ++r.left; continue; }
        ++r.brought;
    }
    if (ec) ++r.left;
    return r;
}

std::string privateFolder(const fs::path& original, std::string& why) {
    if (g_saveDir.empty()) { why = "no save directory"; return {}; }
    if (insideSaveDir(original.string())) return original.string();   // archive extraite, copie déjà faite
    std::error_code ec;
    std::vector<std::pair<std::string, uint64_t>> files;
    // Les dossiers aussi, vides compris : un jeu qui écrit dans « SAVE\ », livré vide,
    // trouvait EPTHNF dans une copie qui ne gardait que les fichiers.
    std::vector<std::string> dirs;
    uint64_t total = 0;
    const auto options = fs::directory_options::skip_permission_denied;
    for (auto it = fs::recursive_directory_iterator(original, options, ec); !ec && it != fs::recursive_directory_iterator();
         it.increment(ec)) {
        std::error_code e2;
        if (it->is_symlink(e2)) { if (it->is_directory(e2)) it.disable_recursion_pending(); continue; }
        const std::string rel = it->path().lexically_relative(original).generic_string();
        if (it->is_directory(e2)) dirs.push_back(rel);
        else if (it->is_regular_file(e2)) {
            const uint64_t size = it->file_size(e2);
            total += size;
            files.push_back({rel, size});
        } else continue;
        if (files.size() + dirs.size() > kFolderMaxFiles || total > kFolderMaxBytes) { why = "folder too large to copy"; return {}; }
    }
    if (ec) { why = ec.message(); return {}; }
    std::sort(files.begin(), files.end());
    std::sort(dirs.begin(), dirs.end());
    uint64_t h = imageNameHash(original.filename());
    for (const auto& rel : dirs) {
        const std::string marked = rel + "/";       // un dossier ne se confond pas avec un fichier vide
        h = hashImageBytes(h, reinterpret_cast<const uint8_t*>(marked.c_str()), marked.size() + 1);
    }
    std::vector<uint8_t> chunk(65536);
    // Empreinte de chaque fichier, inscrite à côté de la copie : elle dira plus tard ce que
    // le jeu y a écrit (cf. carryGameFiles).
    std::vector<uint64_t> fileHashes;
    for (const auto& [rel, size] : files) {
        h = hashImageBytes(h, reinterpret_cast<const uint8_t*>(rel.c_str()), rel.size() + 1);
        std::ifstream f(original / neost::u8::path(rel), std::ios::binary);
        if (!f) { why = "cannot read " + rel; return {}; }
        uint64_t read = 0, own = neost::kImageHashSeed;
        do {
            f.read(reinterpret_cast<char*>(chunk.data()), std::streamsize(chunk.size()));
            const auto n = static_cast<std::size_t>(f.gcount());
            h = hashImageBytes(h, chunk.data(), n);
            own = hashImageBytes(own, chunk.data(), n);
            read += n;
        } while (f);
        if (read != size) { why = "folder changed while reading"; return {}; }
        fileHashes.push_back(own);
    }
    const std::string key = imageKey(h);
    const fs::path base = neostSaveDir() / "programs";
    const fs::path dir = base / key;
    const fs::path dst = dir / original.filename();
    if (fs::is_directory(dst, ec)) return dst.string();
    fs::create_directories(base, ec);
    if (ec) { why = ec.message(); return {}; }
    // Publier la copie complète en un renommage (deux instances, copie interrompue).
    const fs::path stage = makeStage(base, key, ec);
    if (ec) { why = ec.message(); return {}; }
    fs::create_directory(stage / original.filename(), ec);
    // Chemin de l'original, à côté de la copie (hors de C:) : retrouver plus tard la copie
    // précédente du MÊME dossier, et non d'un homonyme (« GAME » de deux jeux).
    std::error_code noted;
    const std::string source = fs::absolute(original, noted).lexically_normal().string();
    // Puis, une ligne par fichier de l'original : empreinte et chemin relatif.
    if (!ec) {
        std::ofstream mark(neost::u8::path(stage / ".neost-source"), std::ios::binary);
        mark << source << '\n';
        for (std::size_t i = 0; i < files.size(); ++i)
            if (files[i].first.find('\n') == std::string::npos)
                mark << imageKey(fileHashes[i]).substr(4) << ' ' << files[i].first << '\n';
    }
    for (const auto& rel : dirs) {
        if (ec) break;
        fs::create_directories(stage / original.filename() / neost::u8::path(rel), ec);
    }
    // Dates d'origine : copy_file date la copie du jour (libc++ et libstdc++), et Fsfirst,
    // Fdatime et le bureau GEM les montrent. Les dossiers après leurs fichiers, du plus
    // profond au plus haut : y créer un fichier change leur date.
    const auto keepDate = [](const fs::path& from, const fs::path& to) {
        std::error_code dated;
        const auto when = fs::last_write_time(from, dated);
        if (!dated) fs::last_write_time(to, when, dated);   // au mieux : une date manquée n'empêche rien
    };
    for (const auto& [rel, size] : files) {
        if (ec) break;
        const fs::path from = original / neost::u8::path(rel), to = stage / original.filename() / neost::u8::path(rel);
        fs::create_directories(to.parent_path(), ec);
        if (!ec) fs::copy_file(from, to, ec);
        if (!ec) keepDate(from, to);
    }
    for (auto rel = dirs.rbegin(); !ec && rel != dirs.rend(); ++rel)
        keepDate(original / neost::u8::path(*rel), stage / original.filename() / neost::u8::path(*rel));
    if (!ec) keepDate(original, stage / original.filename());
    if (!ec) fs::rename(stage, dir, ec);
    std::error_code cleanup;
    if (ec) {
        why = ec.message();
        fs::remove_all(stage, cleanup);
        return fs::is_directory(dst, cleanup) ? dst.string() : std::string{};   // une autre instance a gagné
    }
    logf(RETRO_LOG_INFO, "C: is a private copy of %s in %s\n", original.string().c_str(), dst.string().c_str());
    // Le dossier du joueur a changé (programme mis à jour, fichier ajouté) : nouvelle
    // empreinte, nouvelle copie, et les sauvegardes du jeu restent dans l'ancienne. Le dire,
    // avec la plus récente du même original, plutôt que de les laisser derrière en silence.
    // « La plus récente » se lit d'abord dans un rang écrit à la création (`.neost-gen`), puis
    // dans la date du dossier pour les copies d'avant la 0.7.9 : la date seule a désigné
    // l'avant-dernière copie sur un runner Windows (CI du 2026-12-18, cas
    // content_folder_updated), et les sauvegardes les plus récentes restaient en arrière.
    fs::path previous;
    fs::file_time_type newest{};
    unsigned long long rank = 0, top = 0;
    for (auto it = fs::directory_iterator(base, cleanup); !cleanup && it != fs::directory_iterator(); it.increment(cleanup)) {
        std::error_code e2;
        const fs::path other = it->path() / original.filename();
        const std::string n = it->path().filename().string();
        if (n == key || n.find(".tmp-") != std::string::npos || !fs::is_directory(other, e2)) continue;
        std::ifstream mark(neost::u8::path(it->path() / ".neost-source"), std::ios::binary);
        std::string from;
        if (!std::getline(mark, from) || from != source) continue;
        unsigned long long gen = 0;
        { std::ifstream g(neost::u8::path(it->path() / ".neost-gen"), std::ios::binary); if (!(g >> gen)) gen = 0; }
        top = std::max(top, gen);
        fs::file_time_type when{};
        const auto read = fs::last_write_time(it->path(), e2);
        if (!e2) when = read;
        if (previous.empty() || gen > rank || (gen == rank && when > newest)) { previous = other; newest = when; rank = gen; }
    }
    { std::ofstream g(neost::u8::path(dir / ".neost-gen"), std::ios::binary); g << top + 1 << '\n'; }
    if (previous.empty()) return dst.string();
    const CarryReport carried = carryGameFiles(previous, dst);
    const std::string where = (fs::path("saves/neost") / previous.lexically_relative(neostSaveDir())).generic_string();
    logf(RETRO_LOG_WARN, "%s changed: new private copy; %zu saved files carried over, %zu left in %s\n",
         original.string().c_str(), carried.brought, carried.left, previous.string().c_str());
    if (carried.left)
        notify(neost::lr::L("New copy of the changed folder; files saved before stay in ",
                            "Dossier modifié, nouvelle copie ; les fichiers sauvegardés avant restent dans ") + where,
               8000, RETRO_LOG_WARN);
    else if (carried.brought)
        notify(neost::lr::L("Folder changed: saved files carried over to its new copy",
                            "Dossier modifié : fichiers sauvegardés repris dans sa nouvelle copie"), 6000);
    return dst.string();
}

// Monte un dossier du joueur en C: selon neost_gemdos_writes. `folder` rendu : le dossier monté.
bool mountPlayerFolder(Machine& m, const fs::path& original, std::string& folder) {
    folder = original.string();
    if (!contentWritesInPlace()) {
        std::string why;
        const std::string copy = privateFolder(original, why);
        if (copy.empty()) {
            m.gemdos.setWriteProtect(true);
            notify("C: is read-only (" + why + ")", 5000, RETRO_LOG_WARN);
        } else folder = copy;
    }
    return m.gemdos.setDirectory(folder);
}

// Le fichier disquette d'une entrée de la liste : elle-même, ou celle d'une archive nommée
// par une liste .m3u ou choisie dans Disc Control (la première, si elle en porte plusieurs).
// Vide si l'archive n'a pas de disquette : montée telle quelle, elle passait pour une
// disquette au contenu quelconque, sans erreur.
std::string unpackArchive(const std::string& archive, std::string& note, fs::path& root, bool wholeDrive = false);
struct PlaylistBoot {
    std::optional<unsigned> driveA, driveB;  // 1 = première disquette, 0 = lecteur vide
    std::string program, resolution;
    std::optional<std::string> machine, ram, ttRam;
    std::optional<std::string> wake;
    std::optional<std::string> driveAConnection;
};
std::vector<Disk> readM3u(const std::string& path, const fs::path& archiveRoot, PlaylistBoot* boot = nullptr);
bool isFloppyExt(const std::string& e);
bool isArchiveExt(const std::string& e) { return e == ".zip" || e == ".zst" || e == ".7z" || e == ".gz"; }
bool isPlaylistExt(const std::string& e) { return e == ".m3u" || e == ".m3u8"; }
// Lecteur GEMDOS : `.gem` (marqueur vide à côté du dossier) ou `.gemdos`, l'extension de Batocera
// (es_systems.yml, « atarist » @ fe0c55834 : le DOSSIER `<nom>.gemdos`). NeoST accepte aussi un
// FICHIER `.gemdos`, l'archive ZIP ou 7z d'un disque dur : tout son contenu va sur C:, même
// s'il porte des images de disquettes.
bool isGemdosExt(const std::string& e) { return e == ".gem" || e == ".gemdos"; }
// « Jeux.gemdos/ » : sans la barre finale, extOf rendrait une extension vide.
std::string withoutTrailingSlash(std::string p) {
    while (p.size() > 1 && (p.back() == '/' || p.back() == fs::path::preferred_separator)) p.pop_back();
    return p;
}
std::string floppyFile(Disk& disk) {
    const std::string ext = extOf(disk.path);
    if (!isArchiveExt(ext)) return isFloppyExt(ext) ? disk.path : std::string();
    std::error_code ec;
    if (!disk.unpacked.empty() && fs::is_regular_file(disk.unpacked, ec)) return disk.unpacked;
    if (disk.noFloppy) return {};
    fs::path archiveRoot;
    std::string note, file = unpackArchive(disk.path, note, archiveRoot);
    if (isPlaylistExt(extOf(file))) {
        const auto list = readM3u(file, archiveRoot);
        const auto first = std::find_if(list.begin(), list.end(), [](const Disk& d) {
            return isFloppyExt(extOf(d.path));
        });
        file = first == list.end() ? std::string() : first->path;
    }
    disk.unpacked = isFloppyExt(extOf(file)) ? file : std::string();
    disk.noFloppy = disk.unpacked.empty();
    return disk.unpacked;
}

unsigned& trayIndex(int drive) { return drive ? g_s.diskIndexB : g_s.diskIndex; }
bool& trayOpen(int drive) { return drive ? g_s.ejectedB : g_s.ejected; }
unsigned emptyTrayIndex() { return unsigned(g_s.playlist.size()); }

void protectDrive(Fdc& fdc, int drive, bool readOnly) {
    fdc.setDriveWriteProtect(drive, readOnly || neost::lr::g_player.writeProtectDrive[drive]);
}

bool changeCd(const std::string& path, bool quiet = false);
bool mountDisk(Disk& disk, int drive = 0, bool allowMove = true) {
    Machine& m = *g_s.machine;
    if (disk.cd) return drive == 0 && changeCd(disk.path);
    if (!m.fdc.driveEnabled(drive)) return false;
    disk.noFloppy = false;
    const std::string file = floppyFile(disk);
    if (file.empty()) {
        notify("No floppy in " + fs::path(disk.path).filename().string(), 4000, RETRO_LOG_ERROR);
        return false;
    }
    const std::string copy = privateCopy(file);
    const std::string& path = copy.empty() ? file : copy;
    // Un support physique se déplace d'un lecteur à l'autre.
    const int other = 1 - drive;
    if (m.fdc.inserted(other) && Fdc::sameHostFile(m.fdc.mountedPath(other), path)) {
        if (!allowMove) return false;
        m.fdc.eject(other);
        if (other || trayIndex(other) >= emptyTrayIndex() || !g_s.playlist[trayIndex(other)].cd)
            trayIndex(other) = emptyTrayIndex();
        if (other) g_s.driveBLabel.clear();
        notify(other
            ? neost::lr::L("Drive B: empty (its disk went to drive A)", "Lecteur B : vide (sa disquette est passée en A)")
            : neost::lr::L("Drive A: empty (its disk went to drive B)", "Lecteur A : vide (sa disquette est passée en B)"));
    }
    if (!m.fdc.loadImage(path, drive)) {
        notify("Cannot open floppy " + fs::path(disk.path).filename().string(), 4000, RETRO_LOG_ERROR);
        return false;
    }
    m.fdc.setDiskHostWriteBack(drive, !copy.empty());
    protectDrive(m.fdc, drive, disk.readOnly);
    disk.mountedPath = m.fdc.mountedPath(drive);
    return true;
}

// Lecteur B (option « Drive B », au chargement) : débranché, ou la disquette qui suit
// celle de A dans la liste, en copie privée comme A. Rend le libellé monté, vide sinon.
std::string diskLabel(unsigned i);
void insertCompanionDisk(unsigned indexA);
bool setupDriveB(unsigned indexA, unsigned floppies, std::optional<unsigned> bootB) {
    Machine& m = *g_s.machine;
    const auto mode = neost::lr::g_player.driveB;
    m.fdc.setDriveEnabled(1, bootB.has_value() || mode != neost::lr::PlayerOptions::DriveB::Off);
    g_s.diskIndexB = emptyTrayIndex();
    g_s.ejectedB = true;
    if (!m.fdc.driveEnabled(1) || bootB == 0) return true;
    unsigned i = floppies;
    if (bootB) i = *bootB - 1;
    else if (!m.fdc.driveEnabled(0)) i = indexA;
    else if (mode == neost::lr::PlayerOptions::DriveB::Next && floppies >= 2 && indexA < floppies)
        i = (indexA + 1) % floppies;
    if (i >= floppies) {
        insertCompanionDisk(indexA);
        return true;
    }
    const std::string file = floppyFile(g_s.playlist[i]);
    const std::string copy = file.empty() ? file : privateCopy(file);
    if (file.empty() || !m.fdc.loadImage(copy.empty() ? file : copy, 1)) {
        const bool required = bootB.has_value() || !m.fdc.driveEnabled(0);
        if (required) notify("Cannot mount drive B: " + diskLabel(i), 5000, RETRO_LOG_ERROR);
        return !required;
    }
    m.fdc.setDiskHostWriteBack(1, !copy.empty());   // écritures jetées : réglage global (applyLiveOptions)
    protectDrive(m.fdc, 1, g_s.playlist[i].readOnly);
    g_s.playlist[i].mountedPath = m.fdc.mountedPath(1);
    g_s.diskIndexB = i;
    g_s.ejectedB = false;
    g_s.driveBLabel = diskLabel(i);
    return true;
}

// Options appliquées à chaud : languette de protection, écritures gardées ou jetées.
// Chaque lecteur garde sa règle (copie privée → recopie, original → jamais) ; jetées,
// plus rien ne va au fichier hôte. De nouveau gardées : la disquette entière est recopiée,
// sans quoi la copie recevait les secteurs suivants mais jamais les précédents (FAT d'avant,
// données d'après). Aussi après une reprise d'état : un état pris écritures jetées (ou
// sans dossier de sauvegardes) porte ce réglage pour chaque disquette.
// Sortie écoutée du Falcon (--falcon-output du headless) : hors état, elle change à chaud.
Crossbar::Output falconOutputOption() {
    const std::string out = optionValue("neost_falcon_output", "headphone");
    return out == "monitor" ? Crossbar::Output::Monitor
         : out == "speaker" ? Crossbar::Output::Speaker : Crossbar::Output::Headphone;
}

// Bruits du lecteur : le jeu choisi (neost_drive_sound_set) dans system/neost/drivesound/<dossier>,
// sinon des fichiers posés à plat dans drivesound/ (installations faites à la main).
void loadDriveSounds() {
    if (g_systemDir.empty() || !g_s.audioRate) return;
    const auto set = neost::DriveSoundMix::fromName(optionValue("neost_drive_sound_set", "steem"));
    if (g_s.drive.loaded() && g_s.driveAudioRate == g_s.audioRate && g_s.driveSet == set) return;
    const fs::path root = fs::path(systemNeostDir()) / "drivesound";
    if (!g_s.drive.load((root / neost::DriveSoundMix::folder(set)).string(), g_s.audioRate))
        g_s.drive.load(root.string(), g_s.audioRate);
    g_s.driveAudioRate = g_s.audioRate;
    g_s.driveSet = set;
}

void applyLiveOptions() {
    loadDriveSounds();
    if (!g_s.machine) return;
    g_s.machine->setFalconOutput(falconOutputOption());
    g_s.machine->setTtSpeaker(optionValue("neost_tt_output", "line") == "speaker");
    g_s.machine->setCdAudioRoute(Machine::cdAudioRouteNamed(optionValue("neost_cd_audio", "line")));
    Fdc& f = g_s.machine->fdc;
    // La seconde instance de l'anticipation n'écrit rien sur l'hôte : ses trames sont jetées,
    // et ses disquettes et disques durs sont les copies privées de la première.
    const bool keepWrites = !neost::lr::g_player.discardWrites && !g_s.secondary;
    f.setAcsiWriteOverlay(true, keepWrites);
    auto& scsiDisks = g_s.machine->bus.ttScsi.disks();
    auto& ideDisks = g_s.machine->ide.disks();
    scsiDisks.setWriteOverlay(scsiDisks.writeOverlay(), keepWrites);
    ideDisks.setWriteOverlay(ideDisks.writeOverlay(), keepWrites);
    f.setForceWriteProtect(neost::lr::g_player.writeProtect);
    bool before[2];
    for (int d = 0; d < 2; ++d) before[d] = f.hostWriteBack() && f.diskHostWriteBack(d);
    f.setHostWriteBack(keepWrites);
    for (int d = 0; d < 2; ++d) {
        const unsigned i = trayIndex(d);
        protectDrive(f, d, f.inserted(d) && !trayOpen(d) && i < emptyTrayIndex() && g_s.playlist[i].readOnly);
        if (!f.inserted(d)) continue;
        f.setDiskHostWriteBack(d, insideSaveDir(f.mountedPath(d)));
        if (!before[d] && f.hostWriteBack() && f.diskHostWriteBack(d)) f.persistDisk(d);
    }
}

// Une reprise sur un autre poste retrouve la même copie à partir de sa position
// sous neost/disks, neost/archives ou neost/savefloppies. Le recours au nom seul est réservé aux
// anciens états, et seulement si la liste du jeu fournit une réponse unique.
std::string resolveForeignDisk(const std::string& foreign) {
    std::error_code ec;
    if (insideSaveDir(foreign) && fs::is_regular_file(foreign, ec))
        return fs::path(foreign).lexically_normal().string();
    std::string portable = foreign;
    std::replace(portable.begin(), portable.end(), '\\', '/');
    const fs::path saved = fs::path(portable).lexically_normal();
    const fs::path name = saved.filename();
    if (name.empty()) return {};
    fs::path relative;
    for (auto it = saved.begin(); it != saved.end(); ++it) {
        if (*it != "neost") continue;
        auto child = std::next(it);
        if (child == saved.end() || (*child != "archives" && *child != "disks" && *child != "savefloppies")) continue;
        relative.clear();
        for (; child != saved.end(); ++child) relative /= *child;
        break;
    }
    if (!relative.empty() && !g_saveDir.empty()) {
        const fs::path own = neostSaveDir() / relative;
        if (fs::is_regular_file(own, ec)) return own.string();
    }
    auto dir = relative.begin();
    if (dir != relative.end()) ++dir;
    const bool identified = dir != relative.end() && std::next(dir) != relative.end() && dir->string().rfind("img-", 0) == 0;
    std::string candidate;
    for (Disk& d : g_s.playlist) {
        if (d.cd) continue;
        const std::string file = floppyFile(d);
        if (file.empty() || fs::path(file).filename() != name) continue;
        const std::string copy = privateCopy(file);
        const auto& path = copy.empty() ? file : copy;
        if (identified) {
            if (!copy.empty() && fs::path(copy).lexically_relative(neostSaveDir()) == relative) return copy;
            if (copy.empty() && relative.begin()->string() == "disks" && fileImageKey(file) == dir->string()) return file;
        } else {
            if (!candidate.empty() && candidate != path) return {};
            candidate = path;
        }
    }
    return candidate;
}

std::string diskLabel(unsigned i) {
    if (i >= g_s.playlist.size()) return std::string();
    const Disk& d = g_s.playlist[i];
    std::string label = d.label.empty() ? fs::path(d.path).filename().string() : d.label;
    if (d.readOnly) label += neost::lr::L(" (write-protected)", " (protégée en écriture)");
    return label;
}

bool isFloppyExt(const std::string& e) {
    return neost::romprobe::isFloppyImageExtension(e);
}
// Disque compact : image ISO 9660 ou feuille .cue (pistes de données et audio, io/CdImage).
bool isCdExt(const std::string& e) { return e == ".iso" || e == ".cue"; }
// NVRAM sur pile exposée comme RETRO_MEMORY_SAVE_RAM : les 50 octets du MC146818A du TT, ou
// ceux du DS1287 du Falcon (octets 14 à 63 de l'une comme de l'autre). Le frontend la lit et
// l'écrit dans son fichier de sauvegarde. Le tampon suit la puce à la fin de chaque trame ; ce
// que le frontend y dépose après le chargement entre dans la puce à la première trame, avant
// que le TOS ne la lise. Un redémarrage dans la session garde le contenu, sauf sur un autre
// modèle : l'image d'un TT ne se charge pas dans un Falcon.
std::array<uint8_t, 50> g_ttNvram{};
bool g_ttNvramValid = false, g_ttNvramPending = false;
MachineType g_nvramMachine = MachineType::St;
bool hasBatteryNvram(const Machine& m) {
    return m.bus.machine == MachineType::Tt || m.bus.machine == MachineType::Falcon;
}
void ttNvramFromMachine(Machine& m) {
    const std::string hex = m.bus.machine == MachineType::Falcon ? m.bus.falconNvram().batteryImage()
                                                                 : m.bus.ttRtc().batteryImage();
    for (std::size_t i = 0; i < g_ttNvram.size() && 2 * i + 1 < hex.size(); ++i)
        g_ttNvram[i] = uint8_t(std::stoi(hex.substr(2 * i, 2), nullptr, 16));
}
void ttNvramToMachine(Machine& m) {
    static const char digits[] = "0123456789abcdef";
    std::string hex;
    for (uint8_t v : g_ttNvram) { hex.push_back(digits[v >> 4]); hex.push_back(digits[v & 15]); }
    if (m.bus.machine == MachineType::Falcon) m.bus.falconNvram().loadBatteryImage(hex);
    else m.bus.ttRtc().loadBatteryImage(hex);
}
void ttNvramAttach(Machine& m) {
    if (!g_ttNvramValid || g_nvramMachine != m.bus.machine) { ttNvramFromMachine(m); g_ttNvramValid = true; }
    g_nvramMachine = m.bus.machine;
    g_ttNvramPending = true;
}

// `.ide` : port IDE du Falcon, octets dans l'ordre du disque (ou du 68030, reconnu à sa table
// de partitions : io/FalconIde.hpp). Les autres vont à l'ACSI sur ST, au 5380 sur TT et Falcon.
bool isHardDiskExt(const std::string& e) {
    return e == ".hd" || e == ".vhd" || e == ".raw" || e == ".acsi" || e == ".ahd" || e == ".scsi"
        || e == ".shd" || e == ".ide";
}

// Un programme quelconque (même ambigu ou utilitaire) à la racine ou dans un dossier :
// l'utilisateur a alors de quoi faire au bureau, ce n'est pas un démarrage raté.
bool rootHasProgram(const neost::FloppyCatalog& cat) {
    auto prog = [](const neost::FloppyEntry& e) {
        if (e.attr & 0x10) return false;
        std::string x = e.name.substr(e.name.rfind('.') == std::string::npos ? e.name.size() : e.name.rfind('.'));
        for (char& c : x) c = asciiLower(c);
        return x == ".prg" || x == ".tos" || x == ".app" || x == ".ttp" || x == ".gtp";
    };
    for (const auto& e : cat.root) if (prog(e)) return true;
    for (const auto& [name, entries] : cat.folders) for (const auto& e : entries) if (prog(e)) return true;
    return false;
}
bool isProgramExt(const std::string& e) {
    return e == ".prg" || e == ".tos" || e == ".ttp" || e == ".app" || e == ".gtp";
}

using neost::sameGameOtherDisk;   // io/MediaScan

// Une seule lettre ou un seul chiffre avance d'un cran. Les marques d'édition
// qui précèdent ou suivent l'indice doivent coïncider exactement.
bool nextCompanionName(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    const auto [it, other] = std::mismatch(a.begin(), a.end(), b.begin());
    if (it == a.end() || *other != *it + 1) return false;
    const char digit = *it;
    if (!((digit >= '0' && digit < '9') || (digit >= 'a' && digit < 'h'))) return false;
    return std::equal(it + 1, a.end(), other + 1) && sameGameOtherDisk(a, b);
}

void insertCompanionDisk(unsigned indexA) {
    Fdc& fdc = g_s.machine->fdc;
    if (!neost::lr::g_player.autoInsertB || !fdc.driveEnabled(1) || fdc.inserted(1)
        || trayIndex(1) < emptyTrayIndex() || indexA >= emptyTrayIndex() || !fdc.inserted(0))
        return;
    const auto stem = [](const Disk& disk) { return lower(fs::path(disk.path).stem().string()); };
    const std::string name = stem(g_s.playlist[indexA]);
    unsigned match = emptyTrayIndex();
    for (unsigned i = 0; i < emptyTrayIndex(); ++i) {
        const auto& disk = g_s.playlist[i];
        if (disk.cd || disk.noFloppy || !nextCompanionName(name, stem(disk))) continue;
        if (match != emptyTrayIndex()) return;   // deux éditions au même indice : choix manuel
        match = i;
    }
    if (match == emptyTrayIndex()) return;
    const std::string source = floppyFile(g_s.playlist[match]);
    if (source.empty() || Fdc::sameHostFile(source, floppyFile(g_s.playlist[indexA]))
        || !mountDisk(g_s.playlist[match], 1, false)) return;
    trayIndex(1) = match;
    trayOpen(1) = false;
    g_s.driveBLabel = diskLabel(match);
}

// Les autres disquettes du même jeu, dans le même dossier (sameGameOtherDisk), triées par
// nom : R3 et Disc Control les trouvent sans liste .m3u. La disquette chargée garde sa
// place dans l'ordre.
std::vector<Disk> siblingDisks(const std::string& path, unsigned& index) {
    std::vector<std::string> names;
    const fs::path p(path);
    const std::string self = lower(p.filename().string());
    std::error_code ec;
    // La disquette demandée d'abord : la borne de la liste ne doit pas l'écarter (une
    // autre était alors montée à sa place).
    names.push_back(path);
    const fs::path directory = p.has_parent_path() ? p.parent_path() : fs::path(".");
    for (const auto& e : fs::directory_iterator(directory, ec)) {
        if (names.size() > 16) break;
        if (!e.is_regular_file(ec)) continue;
        const std::string n = lower(e.path().filename().string());
        if (n == self || !isFloppyExt(extOf(n))) continue;
        if (sameGameOtherDisk(fs::path(self).stem().string(), fs::path(n).stem().string()))
            names.push_back(e.path().string());
    }
    std::sort(names.begin(), names.end(), [](const std::string& a, const std::string& b) {
        return lower(a) < lower(b);
    });
    std::vector<Disk> out;
    index = 0;
    for (const auto& n : names) {
        if (n == path) index = unsigned(out.size());
        out.push_back(Disk{n, std::string()});
    }
    return out;
}

// Un chemin par ligne, relatif au dossier de la liste ; « chemin|nom » donne un libellé.
std::vector<Disk> readM3u(const std::string& path, const fs::path& archiveRoot, PlaylistBoot* boot) {
    std::vector<Disk> out;
    std::ifstream in(neost::u8::path(path));
    std::string line;
    const fs::path base = fs::path(path).parent_path();
    std::error_code archiveError;
    const auto root = archiveRoot.empty() ? fs::path() : fs::weakly_canonical(archiveRoot, archiveError);
    if (archiveError) return out;
    bool first = true, readOnly = false;
    while (std::getline(in, line)) {
        if (first && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);
        first = false;
        const auto trimEnd = [](std::string& value) {
            const auto last = value.find_last_not_of(" \t\r");
            value.resize(last == std::string::npos ? 0 : last + 1);
        };
        trimEnd(line);
        const auto start = line.find_first_not_of(" \t");
        if (start == std::string::npos) continue;
        if (line[start] == '#') {
            if (lower(line.substr(start)) == "#neost-readonly") {
                readOnly = true;
                continue;
            }
            if (!boot) continue;
            const auto colon = line.find(':', start);
            if (colon == std::string::npos) continue;
            const std::string key = lower(line.substr(start + 1, colon - start - 1));
            const auto val = line.find_first_not_of(" \t", colon + 1);
            if (key == "neost-drive-a") {
                boot->driveAConnection = val == std::string::npos ? std::string() : lower(line.substr(val));
                continue;
            }
            if (key == "neost-wakestate") {
                boot->wake = val == std::string::npos ? std::string() : line.substr(val);
                continue;
            }
            if (key == "neost-machine" || key == "neost-st-ram" || key == "neost-tt-ram") {
                auto& setting = key == "neost-machine" ? boot->machine : key == "neost-st-ram" ? boot->ram : boot->ttRam;
                setting = val == std::string::npos ? std::string() : lower(line.substr(val));
                continue;
            }
            if (val == std::string::npos) continue;
            if (key == "auto") boot->program = line.substr(val);
            else if (key == "res") boot->resolution = lower(line.substr(val));
            else if (key == "boota" || key == "bootb") {
                unsigned index = 0;
                const char* end = line.data() + line.size();
                const auto parsed = std::from_chars(line.data() + val, end, index);
                if (parsed.ec == std::errc{} && parsed.ptr == end)
                    (key == "boota" ? boot->driveA : boot->driveB) = index;
                else
                    logf(RETRO_LOG_WARN, "invalid %s playlist index\n", key.c_str());
            }
            continue;
        }
        // Sous Windows, un nom qui n'est pas de l'UTF-8 (liste écrite en Latin-1) lance une
        // exception à la conversion en chemin : cette ligne seule est écartée.
        const bool protect = readOnly;
        readOnly = false;
        try {
            Disk d;
            // « | » sépare le libellé, sauf dans un nom de fichier qui existe tel quel.
            std::error_code lookup;
            if (fs::is_regular_file(base / line, lookup)) {
                d.path = line;
            } else {
                const auto bar = line.find('|', start);
                d.path = line.substr(start, bar == std::string::npos ? bar : bar - start);
                trimEnd(d.path);
                if (bar != std::string::npos) {
                    d.label = line.substr(bar + 1);
                    d.label.erase(0, d.label.find_first_not_of(" \t"));
                }
            }
            if (d.path.empty()) continue;
            fs::path p = base / d.path;
            // Une liste écrite sous Windows peut voyager avec ses disquettes. Sur Unix
            // une barre inverse fait aussi partie d'un nom légal : essayer ce nom d'abord.
            if (fs::path::preferred_separator != '\\' && d.path.find('\\') != std::string::npos) {
                std::error_code ec;
                if (!fs::exists(p, ec)) {
                    std::replace(d.path.begin(), d.path.end(), '\\', '/');
                    p = base / d.path;
                }
            }
            if (!root.empty()) {
                // Une liste livrée dans l'archive décrit ses fichiers. Un marqueur GEMDOS
                // ne doit pas ouvrir en écriture un dossier situé en dehors de ce lot.
                auto check = p;
                if (extOf(check.string()) == ".gem") check.replace_extension();
                std::error_code ec;
                const auto target = fs::weakly_canonical(check, ec);
                if (ec) continue;
                const auto rel = target.lexically_relative(root);
                if (rel.empty() || rel == "." || rel.is_absolute() || *rel.begin() == "..") {
                    logf(RETRO_LOG_WARN, "archive playlist entry is outside the extracted folder\n");
                    continue;
                }
            }
            d.path = withoutTrailingSlash(p.lexically_normal().string());
            const auto ext = extOf(d.path);
            d.readOnly = protect && (isFloppyExt(ext) || isArchiveExt(ext));
            out.push_back(d);
        } catch (const std::system_error&) {
            logf(RETRO_LOG_WARN, "playlist entry ignored: not a UTF-8 file name\n");
        }
    }
    return out;
}

// --- Choix de la machine et du TOS -------------------------------------------------------
const char* machineLabel(MachineType t);
bool parseMachine(const std::string& v, MachineType& out) {
    if (v == "st") { out = MachineType::St; return true; }
    if (v == "megast") { out = MachineType::MegaSt; return true; }
    if (v == "ste") { out = MachineType::Ste; return true; }
    if (v == "tt") { out = MachineType::Tt; return true; }
    if (v == "megaste") { out = MachineType::MegaSte; return true; }
    if (v == "falcon") { out = MachineType::Falcon; return true; }
    return false;
}

// Les noms marquent les titres STE : « (STe) », « [STE] » chez TOSEC, ou le mot STE isolé
// (« faster_atari_ste_v_1_0.st », « Demo STE.st ») — pas « Stellar » ni « Steel ».
bool contentWantsSte(const std::string& path) {
    const std::string n = lower(fs::path(path).stem().string());
    for (std::size_t i = n.find("ste"); i != std::string::npos; i = n.find("ste", i + 1)) {
        const bool before = i == 0 || !asciiAlnum(n[i - 1]);
        const bool after = i + 3 >= n.size() || !asciiAlnum(n[i + 3]);
        if (before && after) return true;
    }
    return false;
}

// [B] Atari Falcon030 Service Guide C303062-001, § 1.0-1.1 : livré avec 1, 4 ou 14 Mo. Le choix automatique est 4 Mo,
// comme le préréglage du bureau (MachinePresets.cpp) : Sonolumineszenz et Electric Night ne tiennent pas dans 1 Mo.
// Le TT passe à 4 Mo par machineRamBytes.
std::size_t parseRam(const std::string& v, MachineType machine) {
    const bool automatic = v == "auto" || v.empty();
    if (automatic && g_s.ramForced) return g_s.ramForced;     // mémoire automatique
    return parseRamBytes(automatic ? (machine == MachineType::Falcon ? "4m" : "1m") : v);
}

// Mémoire automatique : un programme dont le texte, les données et le BSS ne tiennent pas dans `ram`
// reçoit 4 Mo. Sinon le TOS le refuse (« not enough memory » sous EmuTOS, rien sous TOS 1.04) et
// le joueur ne voit que le bureau. Le fichier est lu avant le démarrage : même choix à chaque chargement.
// [C] En-tête GEMDOS : $601A, puis trois longs, texte, données et BSS.
// [F] Réserve du TOS, de l'écran et du bureau : 192 Ko ; Malloc(-1) depuis un programme lancé du bureau trancherait.
std::size_t ramForProgram(const std::string& path, std::size_t ram) {
    constexpr std::size_t kReserve = 192u << 10, kLarge = 4u << 20;
    if (ram >= kLarge || !isProgramExt(extOf(path))) return ram;
    std::ifstream in(neost::u8::path(path), std::ios::binary);
    unsigned char h[14];
    if (!in.read(reinterpret_cast<char*>(h), sizeof h) || h[0] != 0x60 || h[1] != 0x1A) return ram;
    uint64_t need = kReserve;
    for (int at : {2, 6, 10}) need += uint64_t(h[at]) << 24 | h[at + 1] << 16 | h[at + 2] << 8 | h[at + 3];
    return need > ram && need <= kLarge ? kLarge : ram;
}

// TOS et machine de la session. Faux (avec un message) si aucun TOS n'est utilisable.
const EmbeddedTos* fallbackFirmware(MachineType machine) {
    if (optionValue("neost_embedded_tos", "enabled") == "disabled") return nullptr;
    return &kEmbeddedTos[machineHas68030(machine) ? 2 : machineIsSte(machine) ? 1 : 0];
}

// Un TOS installé ou embarqué fait-il tourner la machine `m` ?
bool tosAvailableFor(MachineType m) {
    if (fallbackFirmware(m)) return true;
    std::vector<neost::TosInfo> infos;
    for (const auto& f : g_tosFiles) {
        neost::TosInfo t;
        if (neost::readTosInfo(firmwarePath(f), t)) infos.push_back(t);
    }
    return neost::pickTosForMachine(m, nullptr, infos) >= 0;
}

bool chooseTos(const std::string& contentPath, bool wantsSte, const std::vector<Disk>& playlist,
               const std::vector<const InstalledDisk*>& installed, const std::string& mOpt,
               std::string& tosPath, MachineType& machine) {
    std::vector<std::pair<std::string, neost::TosInfo>> found;
    for (const auto& f : g_tosFiles) {
        neost::TosInfo t;
        const std::string p = firmwarePath(f);
        if (neost::readTosInfo(p, t)) found.push_back({p, t});
    }
    // À égalité, pickTosForMachine garde le premier : le TOS britannique (PAL, QWERTY), EmuTOS
    // ou Atari, passe devant les autres pays, comme l'EmuTOS intégré. (Atari : depuis le
    // 2027-01-01 ; un dossier complet donnait le TOS allemand.) L'ordre alphabétique donnait
    // le français, donc un clavier AZERTY, au paquet complet. Partition STABLE : les
    // britanniques gardent entre eux l'ordre des noms. Les insérer chacun en tête
    // l'inversait, et un STE prenait etos512uk avant etos256uk (même version 2.06).
    std::stable_partition(found.begin(), found.end(),
                          [](const auto& f) { return f.second.country == 3; });
    std::vector<std::string> files;
    std::vector<neost::TosInfo> infos;
    for (const auto& [p, t] : found) { files.push_back(p); infos.push_back(t); }
    const std::string tOpt = optionValue("neost_tos", "auto");
    // Un disque `.scsi` demande le TT, un disque `.ide` le Falcon, seuls ou dans une liste .m3u.
    // Un disque compact `.iso` ou `.cue` va au lecteur de l'une ou l'autre (mountCd) : avec un
    // disque dur, la machine de ce disque ; seul, le Falcon030, pour qui les titres sur CD-ROM
    // ont été faits (le TT n'a guère que les utilitaires de MetaDOS).
    bool scsiDisk = false, ideDisk = false, cdDisc = false;
    const auto look = [&](const std::string& e) {
        scsiDisk |= e == ".scsi" || e == ".shd"; ideDisk |= e == ".ide"; cdDisc |= isCdExt(e);
    };
    look(extOf(contentPath));
    for (const auto& d : playlist) look(extOf(d.path));
    for (const auto* d : installed) if (!d->directory) look(extOf(d->path));
    const bool scsi = scsiDisk || ideDisk || cdDisc;   // pas de repli sur un ST
    const auto preferred = ideDisk ? MachineType::Falcon : scsiDisk ? MachineType::Tt
                         : cdDisc ? MachineType::Falcon
                         : wantsSte ? MachineType::Ste : MachineType::St;
    if (tOpt == "auto" && !g_s.tosOverride.empty()) {
        // Repli de TOS en cours (checkBootFailed) : la machine reste celle de l'essai
        // précédent, ou celle que la machine automatique a imposée.
        tosPath = g_s.tosOverride;
        if (!parseMachine(mOpt, machine)) machine = g_s.machineForced ? g_s.forcedMachine : g_s.lastMachine;
        return true;
    }
    bool autoMachine = !parseMachine(mOpt, machine);
    if (autoMachine && g_s.machineForced) { machine = g_s.forcedMachine; autoMachine = false; }

    if (tOpt != "auto") {
        const auto it = std::find(g_tosFiles.begin(), g_tosFiles.end(), tOpt);
        const auto* embedded = embeddedTos(tOpt);
        if (it != g_tosFiles.end() || embedded) {
            tosPath = embedded ? tOpt : firmwarePath(tOpt);
            neost::TosInfo t;
            if (autoMachine && firmwareInfo(tosPath, t))
                machine = neost::pickMachineForTos(preferred, t);
            return true;
        }
        notify("TOS " + tOpt + " not found, choosing one", 4000, RETRO_LOG_WARN);
    }
    if (autoMachine) machine = preferred;
    // Automatique, toujours en anglais (décision de l'auteur, 2027-01-01). Un contenu : le TOS Atari
    // britannique installé, qui fait tourner plus de jeux qu'EmuTOS. Un TOS américain vaut sur TT et
    // Falcon ; sur ST et STE couleur il mettrait les jeux européens à 60 Hz. Sinon, et au bureau :
    // l'EmuTOS britannique installé ou l'embarqué. À défaut, ce qui fait tourner la machine, en PAL.
    // Les autres pays se choisissent par l'option et servent de repli (checkBootFailed).
    neost::TosInfo want;
    want.ntsc = false;
    want.country = 3;
    int i = -1;
    if (!contentPath.empty()) {
        std::vector<neost::TosInfo> english;
        std::vector<int> from;
        for (std::size_t k = 0; k < infos.size(); ++k)
            if (!infos[k].emuTos && (infos[k].country == 3 || (infos[k].country == 0 && machineHas68030(machine)))) {
                english.push_back(infos[k]);
                from.push_back(int(k));
            }
        want.emuTos = false;
        const int best = neost::pickTosForMachine(machine, &want, english);
        if (best >= 0) i = from[std::size_t(best)];
    }
    if (i < 0) {
        want.emuTos = true;
        i = neost::pickTosForMachine(machine, &want, infos);
        const auto english = [&](const neost::TosInfo& t) {
            return t.emuTos && (t.country == 3 || (t.country == 0 && machineHas68030(machine)));
        };
        if (i < 0 || !english(infos[std::size_t(i)])) {
            if (const auto* rom = fallbackFirmware(machine)) {
                tosPath = rom->key;
                return true;
            }
        }
    }
    if (i < 0 && autoMachine && !scsi) {
        // Rien pour un STE : un ST plutôt que rien (le titre le dira s'il exige un STE).
        machine = MachineType::St;
        i = neost::pickTosForMachine(machine, &want, infos);
    }
    if (i < 0) {
        notify(std::string("No installed TOS runs an ") + machineLabel(machine), 8000, RETRO_LOG_ERROR);
        return false;
    }
    tosPath = files[std::size_t(i)];
    return true;
}

const char* machineLabel(MachineType t) {
    switch (t) {
    case MachineType::Falcon: return "Atari Falcon030";
    case MachineType::Tt: return "Atari TT030";
    case MachineType::St: return "Atari ST";
    case MachineType::MegaSt: return "Mega ST";
    case MachineType::Ste: return "Atari STE";
    case MachineType::MegaSte: return "Mega STE";
    }
    return "Atari ST";
}

// « TOS 1.04 UK, 50 Hz », « EmuTOS FR, 50 Hz » : ce qui décide du clavier et de la cadence.
std::string tosLabel(const std::string& path, MachineType machine) {
    neost::TosInfo t;
    if (!firmwareInfo(path, t)) return fs::path(path).filename().string();
    static const char* const kCountry[] = {"US", "DE", "FR", "UK", "ES", "IT", "SE", "CH", "CH", "TR",
                                           "FI", "NO", "DK", "SA", "NL", "CZ", "HU"};
    std::string s;
    if (t.emuTos) s = "EmuTOS";
    else {
        char buf[32];
        std::snprintf(buf, sizeof buf, "TOS %X.%02X", t.ver >> 8, t.ver & 0xFF);
        s = buf;
    }
    if (t.country >= 0 && t.country < int(sizeof kCountry / sizeof kCountry[0])) s += std::string(" ") + kCountry[t.country];
    if (embeddedTos(path)) s += " (built-in)";
    if (machineHas68030(machine)) s += t.ntsc ? ", NTSC ROM" : ", PAL ROM";
    else s += effectiveNtsc(t) ? ", 60 Hz" : ", 50 Hz";
    return s;
}

// =============================================================================
//  Image : cadre, géométrie, aspect
// =============================================================================
using Rect = neost::ContentRegion;

// Cadre de la trame selon l'option « Framing » (docs/LIBRETRO.md, « Zoom adaptatif »).
Rect frameRectFor(const Rect& content) {
    const Shifter& sh = g_s.machine->shifter;
    const int w = sh.width(), h = sh.height();
    Rect r{0, 0, w, h};
    switch (g_opt.framing) {
    case RuntimeOptions::Framing::Full:
        break;
    case RuntimeOptions::Framing::Active:
        r = {sh.activeLeft(), sh.activeTop(), sh.activeWidth(), sh.activeHeight()};
        break;
    case RuntimeOptions::Framing::Crop240:
    case RuntimeOptions::Framing::Crop270:
        if (!machineHas68030(g_s.machine->machineType()) && sh.activeHeight() <= 200) {
            r.h = std::min(h, g_opt.framing == RuntimeOptions::Framing::Crop240 ? 240 : 270);
            r.y = sh.activeTop() - (r.h - sh.activeHeight()) / 2;
        }
        break;
    case RuntimeOptions::Framing::Adaptive: {
        r = content;
        const int margin = int(g_opt.overscanMargin);
        if (margin && !machineHas68030(g_s.machine->machineType())) {
            const int activeTop = sh.activeTop(), activeBottom = activeTop + sh.activeHeight();
            const int top = std::min(r.y, activeTop - activeTop * margin / 100);
            const int bottom = std::max(r.y + r.h, activeBottom + (h - activeBottom) * margin / 100);
            r.w = std::max(r.w, sh.activeWidth() + 2 * ((w - sh.activeWidth()) / 2 * margin / 100));
            r.x = (w - r.w) / 2;
            r.y = top;
            r.h = bottom - top;
        }
        break;
    }
    }
    // Bornage défensif : la région vient du Glue LIVE, une trame de transition peut la
    // donner hors du tampon courant (changement de résolution) — même garde que le bureau.
    r.w = std::max(1, std::min(r.w, w));
    r.h = std::max(1, std::min(r.h, h));
    r.x = std::max(0, std::min(r.x, w - r.w));
    r.y = std::max(0, std::min(r.y, h - r.h));
    return r;
}

// L'hystérésis de stContentRegion se compte en trames : on ne l'appelle QUE sur les
// trames montrées (`shown`), ou pour la première.
Rect frameRect(bool shown) {
    const Shifter& sh = g_s.machine->shifter;
    const bool adaptive = g_opt.framing == RuntimeOptions::Framing::Adaptive;
    Rect content{0, 0, sh.width(), sh.height()};
    if (shown || (adaptive && g_s.rw == 0)) content = neost::stContentRegion(sh, g_s.latch);
    else if (adaptive) {   // trame cachée : le cadre montré ne bouge pas, borné au tampon courant
        const int w = std::max(1, std::min(g_s.rw, sh.width())), h = std::max(1, std::min(g_s.rh, sh.height()));
        return {std::max(0, std::min(g_s.rx, sh.width() - w)), std::max(0, std::min(g_s.ry, sh.height() - h)), w, h};
    }
    return frameRectFor(content);
}

// Cadre qui convertit le toucher : celui d'une trame sans overscan retenu, déduit du seul état
// émulé. Le cadre montré (g_s.rx…rh) dépend de l'hôte : une trame cachée (anticipation, retour en
// arrière du netplay) ne le met pas à jour et l'état ne le porte pas, si bien qu'une trame rejouée
// visait un autre point et que les deux joueurs divergeaient (tools/libretro_fuzz.py, étape osk).
// Le pointeur ne sert qu'au bureau GEM, bordures fermées : les deux cadres n'y diffèrent que
// pendant le maintien du cadre (Framing.cpp, kRelease) qui suit un programme en overscan.
Rect pointerRect() {
    neost::FramingLatch fresh;
    return frameRectFor(neost::stContentRegion(g_s.machine->shifter, fresh));
}

struct FrameScale { unsigned x = 1, y = 1; };

FrameScale frameScale() {
    if (g_opt.videoDouble == RuntimeOptions::VideoDouble::Off ||
        machineHas68030(g_s.machine->machineType())) return {};
    const Shifter& sh = g_s.machine->shifter;
    // Dimensions du tampon de la dernière trame, indépendantes du cadrage et du registre live.
    if (sh.height() > 300) return {};
    if (sh.width() == 640) return {1, 2};
    return g_opt.videoDouble == RuntimeOptions::VideoDouble::Both ? FrameScale{2, 2} : FrameScale{};
}

// Aspect du cadre (option « Aspect ratio », libretro/Aspect.hpp) : « moniteur », la règle
// du bureau (src/gui/StScreenView.cpp : zone active à 1,40 en couleur, comme le SC1224, et à
// 1,60 en mono, comme le SM124) ; « téléviseur », la géométrie
// 4:3 de la norme PAL ou NTSC, choisie ou pilotée par la cadence (50 ou 60 Hz).
float aspectFor(const Rect& r) {
    const Shifter& sh = g_s.machine->shifter;
    neost::lr::AspectInput in;
    in.rectW = r.w;
    in.rectH = r.h;
    in.bufferW = sh.width();
    in.bufferH = sh.height();
    // La cadence ANNONCÉE (celle que le TOS établit), pas celle de la Glue à la mise sous
    // tension : 263 lignes (60 Hz) contre 313 (50 Hz).
    const int64_t fc = g_s.announcedFc > 0 ? g_s.announcedFc : g_s.machine->frameCycles();
    in.sixtyHz = fc < 150000;
    in.stFamily = !machineHas68030(g_s.machine->machineType());
    in.cpuHz = neost::pacing::cpuHz();
    in.crtWidth = neost::lr::g_player.crtWidth;
    neost::displayScale(sh, in.scaleX, in.scaleY);   // lignes doublées du VIDEL comprises
    const auto mode = neost::lr::g_player.aspect;
    const FrameScale scale = frameScale();
    const float aspect = neost::lr::stAspect(in, mode);
    return mode == neost::lr::AspectMode::Square ? aspect * float(scale.x) / float(scale.y) : aspect;
}

retro_game_geometry geometryFor(const Rect& r) {
    const auto model = g_s.machine->machineType();
    const bool falcon = model == MachineType::Falcon;
    const bool tt = model == MachineType::Tt;
    const unsigned maxWidth = falcon ? Shifter::kFalconMaxWidth : tt ? 1280u : kMaxWidth;
    const unsigned maxHeight = falcon ? Shifter::kFalconMaxHeight : tt ? 960u : kMaxHeight;
    const FrameScale scale = frameScale();
    return {unsigned(r.w) * scale.x, unsigned(r.h) * scale.y, maxWidth, maxHeight, aspectFor(r)};
}

void fillAvInfo(retro_system_av_info* info, const Rect& r) {
    info->geometry = geometryFor(r);
    const int64_t fc = g_s.machine->frameCycles();
    info->timing.fps = fc > 0 ? neost::pacing::cpuHz() / double(fc) : 50.0;
    info->timing.sample_rate = double(g_s.audioRate);
}

std::array<char, 2> floppyBadges(const Fdc& fdc) {
    using Mode = RuntimeOptions::FloppyIndicators;
    using Activity = Fdc::FloppyActivity;
    std::array<char, 2> badges{};
    if (g_opt.floppyIndicators == Mode::Off) return badges;
    for (int drive = 0; drive < 2; ++drive) {
        switch (fdc.floppyActivity(drive)) {
        case Activity::Read:  badges[drive] = 'R'; break;
        case Activity::Write: badges[drive] = 'W'; break;
        case Activity::Motor: badges[drive] = 'M'; break;
        case Activity::Idle:
            if (g_opt.floppyIndicators == Mode::Status)
                badges[drive] = !fdc.driveEnabled(drive) ? 'X' : fdc.inserted(drive) ? '+' : '-';
            break;
        }
    }
    return badges;
}

// Sans copie : pointeur dans le tampon du Shifter, pitch du tampon entier. Clavier
// virtuel, aide ou témoins : une copie du cadre avec eux par-dessus (Osk.hpp) ; le
// tampon du Shifter, le cadrage et la géométrie annoncée n'en savent rien.
void sendFrame(const Rect& r, bool overlay = true) {
    const Shifter& sh = g_s.machine->shifter;
    std::size_t stride = sh.width();
    const uint32_t* px = sh.pixels() + std::size_t(r.y) * stride + r.x;
    const FrameScale scale = frameScale();
    const unsigned w = unsigned(r.w) * scale.x, h = unsigned(r.h) * scale.y;
    if (scale.y == 2) {
        g_s.videoDouble.resize(std::size_t(w) * h);
        for (int y = 0; y < r.h; ++y) {
            const auto* src = px + std::size_t(y) * stride;
            auto* dst = g_s.videoDouble.data() + std::size_t(2 * y) * w;
            if (scale.x == 2) {
                for (int x = 0; x < r.w; ++x) dst[2 * x] = dst[2 * x + 1] = src[x];
            } else {
                std::copy_n(src, w, dst);
            }
            std::copy_n(dst, w, dst + w);
        }
        px = g_s.videoDouble.data();
        stride = w;
    }
    if (overlay) {
        std::string timing;
        if (g_opt.performance == RuntimeOptions::Performance::Overlay && g_s.perf.displayed.count)
            timing = std::to_string(g_s.perf.displayed.mean()) + " us / shown call";
        const auto badges = floppyBadges(g_s.machine->fdc);
        if (const auto* composed = neost::lr::composeOverlay(px, stride, w, h, badges, timing)) {
            px = composed;
            stride = w;
        }
    }
    if (g_pixelFormat == RETRO_PIXEL_FORMAT_XRGB8888) {
        g_video(px, w, h, stride * sizeof(*px));
        return;
    }
    const bool rgb565 = g_pixelFormat == RETRO_PIXEL_FORMAT_RGB565;
    const unsigned redShift = rgb565 ? 8 : 9;
    const unsigned greenShift = rgb565 ? 5 : 6;
    const uint32_t greenMask = rgb565 ? 0xFC00 : 0xF800;
    g_s.video16.resize(std::size_t(w) * h);
    uint16_t* dst = g_s.video16.data();
    for (unsigned y = 0; y < h; ++y) {
        const uint32_t* row = px + std::size_t(y) * stride;
        for (unsigned x = 0; x < w; ++x) {
            const uint32_t p = row[x];
            *dst++ = uint16_t(((p & 0xF80000) >> redShift) |
                              ((p & greenMask) >> greenShift) | ((p & 0xF8) >> 3));
        }
    }
    g_video(g_s.video16.data(), w, h, std::size_t(w) * sizeof(*dst));
}

void presentVideo(bool shown) {
    Machine& m = *g_s.machine;
    const Rect r = frameRect(shown);
    const FrameScale scale = frameScale();
    const unsigned w = unsigned(r.w) * scale.x, h = unsigned(r.h) * scale.y;
    if (!shown) {
        if (g_canDupe) g_video(nullptr, w, h, 0);
        else sendFrame(r, false);
        return;
    }
    g_s.rx = r.x; g_s.ry = r.y; g_s.rw = r.w; g_s.rh = r.h;
    // Annonce après trois trames identiques (AvTracker) : un cadre franc par scène.
    // Un changement de cadence (50, 60, 71 Hz) réinitialise le pilote ; un changement de
    // cadre ne fait que recalculer la fenêtre de RetroArch.
    const unsigned change = g_s.av.onFrame(w, h, m.frameCycles());
    if (g_s.timingGrace > 0) --g_s.timingGrace;
    const int64_t settledFc = g_s.av.announced().frameCycles;
    if (g_s.timingGrace == 0 && settledFc > 0 && settledFc != g_s.announcedFc) {
        retro_system_av_info info{};
        g_s.announcedFc = settledFc;           // avant fillAvInfo : l'aspect télé suit la cadence
        fillAvInfo(&info, r);
        info.timing.fps = neost::pacing::cpuHz() / double(settledFc);
        g_s.aspect = info.geometry.aspect_ratio;
        g_env(RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO, &info);
    } else if ((change & neost::pacing::AvTracker::Geometry) || g_aspectDirty) {
        g_aspectDirty = false;
        retro_game_geometry g = geometryFor(r);
        g_s.aspect = g.aspect_ratio;
        g_env(RETRO_ENVIRONMENT_SET_GEOMETRY, &g);
    }
    sendFrame(r);
}

// Pause de l'écran d'aide (Osk.hpp) : la trame précédente, aide par-dessus, sans rien
// émuler ni annoncer ; frameRect(false) ne touche pas à l'hystérésis du cadrage.
void presentPaused() {
    int av = 3;
    const Rect r = frameRect(false);
    const FrameScale scale = frameScale();
    const bool shown = !g_env(RETRO_ENVIRONMENT_GET_AUDIO_VIDEO_ENABLE, &av) || (av & 1);
    if (g_canDupe && !shown)
        g_video(nullptr, unsigned(r.w) * scale.x, unsigned(r.h) * scale.y, 0);
    else sendFrame(r, shown);
}

// =============================================================================
//  Son
// =============================================================================
void drainAudio() {
    Machine& m = *g_s.machine;
    neost::mixEmulatedFrame(m.psg, &m.dmasnd, false, 0, 0, m.frameCycles(), g_s.mix,
                            1.0f, 1.0f, m.falconAudio());
}

void filterAudio(float* stereo, int frames) {
    auto& filter = g_s.filter;
    if (filter.lowHz != g_opt.lowPass || filter.highHz != g_opt.highPass)
        filter = {g_opt.lowPass, g_opt.highPass};
    if (!filter.lowHz && !filter.highHz) return;
    // Filtrage de sortie du frontend, après les circuits émulés. Le pôle est
    // calculé au débit choisi. Limiter la coupure du passe-bas près de Nyquist.
    constexpr float tau = 6.28318530718f;
    const float rate = float(g_s.audioRate);
    const float low = -std::expm1(-tau * std::min(float(filter.lowHz), rate * .45f) / rate);
    const float high = -std::expm1(-tau * float(filter.highHz) / rate);
    for (int i = 0; i < frames; ++i) {
        for (unsigned ch = 0; ch < 2; ++ch) {
            float& sample = stereo[2 * i + ch];
            if (filter.lowHz) {
                filter.low[ch] += low * (sample - filter.low[ch]);
                sample = filter.low[ch];
            }
            if (filter.highHz) {
                filter.dc[ch] += high * (sample - filter.dc[ch]);
                sample -= filter.dc[ch];
            }
        }
    }
}

void presentAudio(bool heard) {
    Machine& m = *g_s.machine;
    const int64_t fc = m.frameCycles();
    // Débit EXACT, sans asservissement : RetroArch rééchantillonne lui-même
    // (docs/LIBRETRO.md : AudioPacer avec coussin et file à 0).
    const int n = g_s.pacer.samplesForFrame(fc, g_s.audioRate, 0, 0);
    if (n <= 0) { drainAudio(); return; }
    const auto& po = neost::lr::g_player;   // volumes du mixeur (options « Sound »)
    float* st = neost::mixEmulatedFrame(m.psg, &m.dmasnd, machineHasDmaSound(m.bus.machine),
                                        uint32_t(n), g_s.audioRate, fc, g_s.mix, po.ymGain, po.dmaGain,
                                        m.falconAudio());
    if (!st) return;
    filterAudio(st, n); // la phase avance aussi pendant les trames non entendues
    if (!heard || (!g_audioBatch && !g_audioSample)) return;
    neost::lr::applyStereoSeparation(st, n, po.stereo);
    if (g_opt.driveSound && g_s.drive.loaded()) g_s.drive.mix(st, n, g_opt.driveVolume);
    g_s.pcm.resize(std::size_t(n) * 2);
    for (std::size_t i = 0; i < g_s.pcm.size(); ++i) {
        const float v = std::max(-1.0f, std::min(1.0f, st[i]));
        g_s.pcm[i] = int16_t(std::lrint(v * 32767.0f));
    }
    if (!g_audioBatch) {
        for (std::size_t i = 0; i < g_s.pcm.size(); i += 2)
            g_audioSample(g_s.pcm[i], g_s.pcm[i + 1]);
        return;
    }
    // Un frontend qui n'accepte rien (0 trame rendue) bouclerait ici sans fin : le reste
    // de la trame est alors jeté (RetroArch rend toujours le compte).
    for (std::size_t done = 0; done < std::size_t(n);) {
        const std::size_t took = g_audioBatch(g_s.pcm.data() + done * 2, std::size_t(n) - done);
        if (took == 0) break;
        done += std::min(took, std::size_t(n) - done);
    }
}

// =============================================================================
//  Entrées
// =============================================================================
// RETROK (positions d'un clavier US, comme les rend RetroArch) → scancode ST. Même
// table que le GUI (src/gui/StKeys.cpp) ; les touches propres au ST suivent Hatari
// (sdl/keymap.c) : Help, Undo et les parenthèses du pavé.
uint8_t scancodeFor(unsigned k) {
    switch (k) {
    case RETROK_ESCAPE: return 0x01;
    case RETROK_1: return 0x02; case RETROK_2: return 0x03; case RETROK_3: return 0x04;
    case RETROK_4: return 0x05; case RETROK_5: return 0x06; case RETROK_6: return 0x07;
    case RETROK_7: return 0x08; case RETROK_8: return 0x09; case RETROK_9: return 0x0A;
    case RETROK_0: return 0x0B; case RETROK_MINUS: return 0x0C; case RETROK_EQUALS: return 0x0D;
    case RETROK_BACKSPACE: return 0x0E; case RETROK_TAB: return 0x0F;
    case RETROK_q: return 0x10; case RETROK_w: return 0x11; case RETROK_e: return 0x12;
    case RETROK_r: return 0x13; case RETROK_t: return 0x14; case RETROK_y: return 0x15;
    case RETROK_u: return 0x16; case RETROK_i: return 0x17; case RETROK_o: return 0x18;
    case RETROK_p: return 0x19; case RETROK_LEFTBRACKET: return 0x1A; case RETROK_RIGHTBRACKET: return 0x1B;
    case RETROK_RETURN: return 0x1C; case RETROK_LCTRL: case RETROK_RCTRL: return 0x1D;
    case RETROK_a: return 0x1E; case RETROK_s: return 0x1F; case RETROK_d: return 0x20;
    case RETROK_f: return 0x21; case RETROK_g: return 0x22; case RETROK_h: return 0x23;
    case RETROK_j: return 0x24; case RETROK_k: return 0x25; case RETROK_l: return 0x26;
    case RETROK_SEMICOLON: return 0x27; case RETROK_QUOTE: return 0x28; case RETROK_BACKQUOTE: return 0x29;
    case RETROK_LSHIFT: return 0x2A; case RETROK_BACKSLASH: return 0x2B;
    case RETROK_z: return 0x2C; case RETROK_x: return 0x2D; case RETROK_c: return 0x2E;
    case RETROK_v: return 0x2F; case RETROK_b: return 0x30; case RETROK_n: return 0x31;
    case RETROK_m: return 0x32; case RETROK_COMMA: return 0x33; case RETROK_PERIOD: return 0x34;
    case RETROK_SLASH: return 0x35; case RETROK_RSHIFT: return 0x36;
    case RETROK_LALT: case RETROK_RALT: return 0x38; case RETROK_SPACE: return 0x39;
    case RETROK_CAPSLOCK: return 0x3A;
    case RETROK_F1: return 0x3B; case RETROK_F2: return 0x3C; case RETROK_F3: return 0x3D;
    case RETROK_F4: return 0x3E; case RETROK_F5: return 0x3F; case RETROK_F6: return 0x40;
    case RETROK_F7: return 0x41; case RETROK_F8: return 0x42; case RETROK_F9: return 0x43;
    case RETROK_F10: return 0x44;
    case RETROK_HOME: return 0x47; case RETROK_UP: return 0x48; case RETROK_LEFT: return 0x4B;
    case RETROK_RIGHT: return 0x4D; case RETROK_DOWN: return 0x50;
    case RETROK_INSERT: return 0x52; case RETROK_DELETE: return 0x53;
    case RETROK_OEM_102: case RETROK_LESS: return 0x60;          // touche ISO < >
    case RETROK_HELP: case RETROK_PRINT: case RETROK_F11: return 0x62;   // Help
    case RETROK_UNDO: case RETROK_END: case RETROK_F12: case RETROK_KP_EQUALS: return 0x61;   // Undo
    case RETROK_PAGEUP: return 0x63; case RETROK_PAGEDOWN: return 0x64;   // ( et ) du pavé ST
    case RETROK_KP0: return 0x70; case RETROK_KP1: return 0x6D; case RETROK_KP2: return 0x6E;
    case RETROK_KP3: return 0x6F; case RETROK_KP4: return 0x6A; case RETROK_KP5: return 0x6B;
    case RETROK_KP6: return 0x6C; case RETROK_KP7: return 0x67; case RETROK_KP8: return 0x68;
    case RETROK_KP9: return 0x69; case RETROK_KP_PERIOD: return 0x71; case RETROK_KP_DIVIDE: return 0x65;
    case RETROK_KP_MULTIPLY: return 0x66; case RETROK_KP_MINUS: return 0x4A; case RETROK_KP_PLUS: return 0x4E;
    case RETROK_KP_ENTER: return 0x72;
    default: return 0;
    }
}

// Ports du netplay (comme le cœur de POM2) : le netplay de RetroArch n'envoie que l'état
// des ports, jamais les touches reçues par rappel. Port 3 réglé sur le clavier : le
// clavier est relu à chaque trame et les rappels sont ignorés ; port 4 sur la souris :
// la souris est lue là. Laissés à « None », clavier et souris viennent de l'hôte.
constexpr unsigned kKeyboardPort = 2, kMousePort = 3;
unsigned g_portDevice[4] = {RETRO_DEVICE_JOYPAD, RETRO_DEVICE_JOYPAD, RETRO_DEVICE_NONE, RETRO_DEVICE_NONE};
bool polledKeyboard() { return (g_portDevice[kKeyboardPort] & RETRO_DEVICE_MASK) == RETRO_DEVICE_KEYBOARD; }

void setKeyboardKey(uint8_t sc, bool down) {
    if (g_s.keyHeld[sc] == down) return;
    g_s.keyHeld[sc] = down;
    if (g_s.machine && !g_s.padKeys[sc] && !neost::lr::oskKeyHeld(sc))
        g_s.machine->keyEvent(sc, down);
}

void RETRO_CALLCONV onKeyboard(bool down, unsigned keycode, uint32_t, uint16_t) {
    if (!g_s.machine || !g_opt.hostKeyboard || polledKeyboard()) return;
    uint8_t sc;
    if (down) {
        sc = scancodeFor(keycode);
        if (!g_s.callbackKeys.press(keycode, sc)) return;
    } else {
        sc = g_s.callbackKeys.release(keycode);
        // Déjà relâchée au ST par une reprise d'état (resyncKeyboard) : rien à relâcher.
        if (!sc || !g_s.keyHeld[sc]) return;
    }
    setKeyboardKey(sc, down);
}

// Clavier relu (port 3) : chaque RETROK de la table, OU par scancode (Ctrl gauche et
// droit, F11/Help…).
std::array<bool, 128> readKeyboard() {
    std::array<bool, 128> now{};
    for (unsigned k = 1; k < RETROK_LAST; ++k) {
        const uint8_t sc = scancodeFor(k);
        if (sc && sc < now.size() && g_inputState(kKeyboardPort, RETRO_DEVICE_KEYBOARD, 0, k)) now[sc] = true;
    }
    return now;
}

void applyPolledKeys(Machine& m, const std::array<bool, 128>& pad) {
    // Clavier relu et manettes sont échantillonnés ensemble : une touche qui passe
    // d'une source à l'autre dans cette trame reste tenue.
    const auto keyboard = polledKeyboard() ? readKeyboard() : g_s.keyHeld;
    for (std::size_t sc = 1; sc < pad.size(); ++sc) {
        const bool before = g_s.padKeys[sc] || g_s.keyHeld[sc];
        const bool after = pad[sc] || keyboard[sc];
        if (after != before && !neost::lr::oskKeyHeld(uint8_t(sc))) m.keyEvent(uint8_t(sc), after);
    }
    g_s.padKeys = pad;
    g_s.keyHeld = keyboard;
}

void releaseKeyboard() {
    for (std::size_t sc = 1; sc < g_s.keyHeld.size(); ++sc) setKeyboardKey(uint8_t(sc), false);
    g_s.callbackKeys = {};
}

void updateHostKeyboard() {
    const bool enabled = optionValue("neost_host_keyboard", "enabled") != "disabled";
    if (g_opt.hostKeyboard && !enabled && !polledKeyboard()) releaseKeyboard();
    g_opt.hostKeyboard = enabled;
}

// Clavier par rappel, après une reprise d'état : `saved`, les touches que le ST de l'état
// tient. Celles que l'hôte ne tient plus sont relâchées (leur relâchement ne viendra
// jamais : touche F2 de la sauvegarde rapide, répétée sans fin par le TOS). Celles qu'il
// tient encore n'envoient rien : une reprise par trame (anticipation) ne change pas la
// partie. Si la manette ou le clavier virtuel tient déjà la touche dans l'état,
// le clavier physique peut la garder lui aussi sans la retaper. Une touche absente
// de l'état n'est pas tapée (F4 de la reprise rapide).
void resyncKeyboard(const std::array<bool, 128>& saved) {
    std::array<bool, 128> host{};
    for (unsigned k = 1; k < RETROK_LAST; ++k)
        if (const uint8_t sc = g_s.callbackKeys.held(int(k))) host[sc & 127] = true;
    for (std::size_t sc = 1; sc < saved.size(); ++sc) {
        const bool shared = g_s.padKeys[sc] || neost::lr::oskKeyHeld(uint8_t(sc));
        g_s.keyHeld[sc] = host[sc] && (saved[sc] || shared);
        if (saved[sc] && !host[sc] && !shared) g_s.machine->keyEvent(uint8_t(sc), false);
    }
    g_s.keyHeld[0] = false;
}

constexpr uint32_t bit(unsigned id) { return 1u << id; }

uint32_t readPad(unsigned port) {
    if (!g_inputState) return 0;
    if (g_env && g_env(RETRO_ENVIRONMENT_GET_INPUT_BITMASKS, nullptr))
        return uint32_t(g_inputState(port, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_MASK)) & 0xFFFFu;
    uint32_t m = 0;
    for (unsigned id = 0; id <= RETRO_DEVICE_ID_JOYPAD_R3; ++id)
        if (g_inputState(port, RETRO_DEVICE_JOYPAD, 0, id)) m |= bit(id);
    return m;
}

void insertNextDisk();
void insertPrevDisk();
void toggleDiskControlDrive();

// Toucher → pointeur GEM (option « Touch moves the GEM pointer »). Coordonnées
// RETRO_DEVICE_POINTER (-0x7FFF..0x7FFF sur l'image montrée) → point du tampon dans le
// cadre du bureau (pointerRect) → point de l'écran ST (zone active). Vrai tant que le pointeur a la main.
constexpr std::size_t kPointerQueueMax = 8;   // file du pointeur, bornée pour l'état (LRHOST1)

bool applyPointer(Machine& m, bool physicalLeft, bool physicalRight) {
    const bool pressed = g_opt.pointer && g_inputState(0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_PRESSED) != 0;
    if (!pressed && !g_s.pointerHeld && g_s.pointerQueue.empty()) return false;
    int x, y, w, h;
    if (!g_opt.pointer || !m.desktopMousePosition(x, y, w, h)) {
        g_s.pointerQueue.clear();
        g_s.pointerHeld = g_s.pointerSkip = false;
        return false;   // hors de GEM ou option coupée : la souris relative reprend dès cette trame
    }
    if (pressed) {
        const int px = g_inputState(0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_X);
        const int py = g_inputState(0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_Y);
        const Shifter& sh = m.shifter;
        const Rect frame = pointerRect();
        const int bx = frame.x + int((int64_t(px) + 0x7FFF) * frame.w / 0xFFFF);
        const int by = frame.y + int((int64_t(py) + 0x7FFF) * frame.h / 0xFFFF);
        g_s.pointerX = bx - (sh.width() - sh.activeWidth()) / 2;
        g_s.pointerY = by - sh.activeTop();
        // Basse résolution : le tampon est à un point par pixel ; la mono et la moyenne
        // aussi (640 de large). Rien à mettre à l'échelle.
    }
    // File bornée (elle est dans l'état, bloc LRHOST1) : un appui n'entre que s'il reste
    // la place de son relâché ; refusé, son relâché ne s'enfile pas non plus. Elle ne se
    // remplit que si le pilote souris du TOS ne suit plus (huit fronts d'avance).
    if (pressed && !g_s.pointerHeld) {
        g_s.pointerSkip = g_s.pointerQueue.size() + 2 > kPointerQueueMax;
        if (!g_s.pointerSkip) g_s.pointerQueue.push_back({g_s.pointerX, g_s.pointerY, true});
    }
    if (!pressed && g_s.pointerHeld) {
        if (!g_s.pointerSkip) g_s.pointerQueue.push_back({g_s.pointerX, g_s.pointerY, false});
        g_s.pointerSkip = false;
    }
    g_s.pointerHeld = pressed;
    const bool queued = !g_s.pointerQueue.empty();
    const auto a = queued ? g_s.pointerQueue.front() : Session::PointerAction{g_s.pointerX, g_s.pointerY, true};
    const bool left = a.left || physicalLeft;
    if (m.desktopMouseMove(a.x, a.y, left, physicalRight)) {
        g_s.mouseL = left;
        g_s.mouseR = physicalRight;
        if (queued) g_s.pointerQueue.erase(g_s.pointerQueue.begin());
    }
    return true;
}

bool loadContent(const char* path);
void publishMemoryMap();
bool readFile(const std::string& path, std::vector<uint8_t>& out);

// MIDI OUT : les octets de la trame, envoyés seulement pour une trame entendue (une fois
// sous anticipation, comme les bruits du lecteur), chacun avec son écart au précédent en
// microsecondes, pris au cycle 68000 où l'ACIA l'a émis. Un écart négatif (état repris)
// ou énorme (pause) vaut 0.
void presentMidi(bool heard) {
    if (!g_opt.midiOut) g_s.midiLastCycle = -1;
    if (heard && !g_s.midiOut.empty() && g_midi.output_enabled()) {
        const double usPerCycle = 1e6 / double(neost::pacing::cpuHzInt());
        for (const auto& [b, cyc] : g_s.midiOut) {
            int64_t us = g_s.midiLastCycle < 0 ? 0 : int64_t(double(cyc - g_s.midiLastCycle) * usPerCycle);
            if (us < 0 || us > 1000000) us = 0;
            g_midi.write(b, uint32_t(us));
            g_s.midiLastCycle = cyc;
        }
        g_midi.flush();
    }
    g_s.midiOut.clear();
}


// Machine automatique : un programme qui lit un périphérique absent du profil (son DMA
// du STE sur un ST…) prend une bus error, que le TOS 1.x double en arrêt du 68000 —
// fidèle, mais un écran noir (cas Stardust, docs/CASE_STUDIES.md). La faute dit ce qui
// manquait (mmioNeedsBetterMachine) : on redémarre une fois sur la machine qui le porte.
// Seulement sur un ARRÊT : un programme qui sonde le STE et rattrape la faute sur un ST
// est dans son droit.
// Redémarrage automatique et reprise d'état. Le redémarrage se décide dans la trame où
// la machine se trahit (faute sur une puce absente, plantage après une écriture hors de
// la RAM, bureau GEM au lieu du jeu) : sous anticipation ou retour en arrière du netplay,
// cette trame peut être une trame anticipée, que le frontend défait aussitôt par une
// reprise d'un état de la machine D'AVANT. Refusé (autre machine, autre RAM), il arrêtait
// l'anticipation et désynchronisait le netplay (campagne du 2026-12-03 : Stardust, qui
// redémarre en STE). La reprise reconstruit alors la machine d'avant (mêmes réglages,
// même contenu) et y charge l'état ; la trame réelle redémarre à son tour, à la même date.
Session::RestartUndo restartSnapshot() {
    Session::RestartUndo u;
    const Machine& m = *g_s.machine;
    u.valid = true;
    u.machineForced = g_s.machineForced;
    u.forcedMachine = g_s.forcedMachine;
    u.tosOverride = g_s.tosOverride;
    u.ramForced = g_s.ramForced;
    u.restarts = g_s.restarts;
    u.triedTos = g_s.triedTos;
    u.bootExpected = g_s.bootExpected;
    u.machine = uint8_t(m.machineType());
    u.ram = uint32_t(m.bus.ram.size());
    u.rom = m.romFingerprint();
    return u;
}

// L'état vient-il de la machine d'avant le dernier redémarrage ? Alors la reconstruire.
// Faux si rien n'est à défaire ; vrai si la machine d'avant est en place (l'état reste à
// charger, et peut encore être refusé pour une autre raison).
bool undoRestartFor(const uint8_t* data, std::size_t size) {
    uint8_t mt;
    uint32_t ram, rom;
    uint16_t tos;
    const Session::RestartUndo& u = g_s.undo;
    if (!u.valid || !Machine::stateWithMediaConfig(data, size, mt, ram, tos, rom)) return false;
    const Machine& m = *g_s.machine;
    // La ROM par son empreinte, pas sa version : le repli de TOS passe d'EmuTOS FR à
    // EmuTOS US, tous deux $0104.
    if (mt == uint8_t(m.machineType()) && ram == m.bus.ram.size() && rom == m.romFingerprint()) return false;
    if (mt != u.machine || ram != u.ram || rom != u.rom) return false;
    Session::RestartUndo back = u;
    g_s.machineForced = back.machineForced;
    g_s.forcedMachine = back.forcedMachine;
    g_s.tosOverride = back.tosOverride;
    g_s.ramForced = back.ramForced;
    g_s.restarts = back.restarts;
    g_s.triedTos = back.triedTos;
    g_s.undo = {};
    const std::string content = g_s.content;
    logf(RETRO_LOG_DEBUG, "state of the machine before the automatic restart: rebuilding it\n");
    if (!loadContent(content.empty() ? nullptr : content.c_str())) { g_s.machine.reset(); return false; }
    g_s.bootExpected = back.bootExpected;
    publishMemoryMap();
    return true;
}

// Un état pris APRÈS un redémarrage automatique vient d'une autre machine que celle du contenu
// chargé de neuf : invité du netplay qui rejoint, joueur qui relance son jeu et recharge aussitôt,
// état automatique de RetroArch à l'ouverture. Ce qui diffère (machine, TOS, RAM) doit être en
// automatique : la machine de l'état est alors reconstruite — type et RAM de son en-tête, la
// même ROM de TOS — puis l'état s'y charge. S'il est refusé quand même, la machine d'avant
// revient avec la partie en cours, mise de côté avant l'essai.
bool adoptStateMachine(const uint8_t* data, std::size_t size) {
    uint8_t mt;
    uint32_t ram, rom;
    uint16_t tos;
    if (!Machine::stateWithMediaConfig(data, size, mt, ram, tos, rom)) return false;
    if (!g_s.machine) return false;              // cf. loadWithListedCd
    const Machine& cur = *g_s.machine;
    if (mt == uint8_t(cur.machineType()) && ram == cur.bus.ram.size() && rom == cur.romFingerprint()) return false;
    // La RAM de l'en-tête vient du réseau, hors CRC : seulement une taille que ce module
    // sait donner à une machine (parseRam).
    if (parseRamBytes(ramLabel(ram)) != ram)
        return false;
    if ((g_s.playlistMachine && mt != uint8_t(cur.machineType())) ||
        (g_s.playlistRam && ram != cur.bus.ram.size()) ||
        mt > uint8_t(MachineType::Falcon) || machineRamBytes(MachineType(mt), ram) != ram
        || (mt != uint8_t(cur.machineType()) && optionValue("neost_machine", "auto") != "auto")
        || (rom != cur.romFingerprint() && optionValue("neost_tos", "auto") != "auto")
        || (ram != cur.bus.ram.size() && optionValue("neost_ram", "auto") != "auto"))
        return false;
    const MachineType want = MachineType(mt);
    std::vector<std::string> candidates;
    for (const auto& f : g_tosFiles) {
        neost::TosInfo t;
        const std::string path = firmwarePath(f);
        if (!neost::readTosInfo(path, t) || t.ver != tos || !neost::tosRunsMachine(t, want)) continue;
        // La ROM même de l'état (le Bus ne garde que les 192 Ko décodés en $FC0000) : une
        // autre de même version serait refusée une fois la session perdue.
        std::vector<uint8_t> image;
        if (!readFile(path, image)) continue;
        if (neost::crc32(image.data(), image.size()) == rom
            || (image.size() > 0x30000u && neost::crc32(image.data(), 0x30000u) == rom))
            candidates.push_back(path);
    }
    if (const auto* embedded = fallbackFirmware(want)) {
        if (neost::crc32(embedded->bytes, embedded->size) == rom) candidates.push_back(embedded->key);
    }
    if (candidates.empty()) return false;
    std::vector<uint8_t> session;                // la partie en cours, rendue si l'état est refusé
    if (!g_s.machine->saveStateWithMedia(session)) return false;
    struct Saved {
        bool machineForced; MachineType forcedMachine; std::string tosOverride; std::size_t ramForced; int restarts;
    } saved{g_s.machineForced, g_s.forcedMachine, g_s.tosOverride, g_s.ramForced, g_s.restarts};
    const std::string content = g_s.content;
    for (const auto& path : candidates) {
        g_s.machineForced = true;
        g_s.forcedMachine = want;
        g_s.tosOverride = path;
        g_s.ramForced = 0;
        g_s.ramForced = ram != parseRam("auto", want) ? ram : 0;
        g_s.restarts = std::max(saved.restarts, 1);
        g_s.undo = {};
        if (!loadContent(content.empty() ? nullptr : content.c_str())) continue;
        if (g_s.machine->loadStateWithMedia(data, size)) {
            publishMemoryMap();
            logf(RETRO_LOG_INFO, "rebuilt the machine of the state (%s, %u KB)\n",
                 machineLabel(want), unsigned(ram >> 10));
            return true;
        }
    }
    g_s.machineForced = saved.machineForced;
    g_s.forcedMachine = saved.forcedMachine;
    g_s.tosOverride = saved.tosOverride;
    g_s.ramForced = saved.ramForced;
    g_s.restarts = saved.restarts;
    if (loadContent(content.empty() ? nullptr : content.c_str())) {
        g_s.machine->loadStateWithMedia(session.data(), session.size());
        publishMemoryMap();
    }
    return false;
}

bool checkMissingHardware() {
    Machine& m = *g_s.machine;
    if (g_s.restarts >= 2) return false;
    // Une NOUVELLE faute sur un registre absent du modèle (Bus::missingIoFaults) : la
    // protection superviseur et les écritures interdites n'en sont pas.
    const uint64_t count = m.bus.missingIoFaults();
    if (count == g_s.ioFaultsSeen) return false;
    g_s.ioFaultsSeen = count;
    const uint32_t addr = m.bus.lastMissingIoFault() & 0xFFFFFFu;
    MissingHw miss{};
    if (!mmioNeedsBetterMachine(addr, m.machineType(), miss)) return false;
    // Deux signatures d'un programme qui ne survivra pas : le 68000 arrêté (double faute,
    // TOS Atari — sa dernière faute est alors l'erreur d'adresse sur la pile, d'où le
    // registre retenu par le Bus), ou une faute prise par une instruction en RAM alors
    // que le vecteur 2 EN VIGUEUR À CET INSTANT pointait dans la ROM : le programme n'a
    // pas posé de gestionnaire, la faute va au TOS (EmuTOS ne s'arrête pas). Les sondes
    // du TOS (PC en ROM) et celles d'un programme qui pose son gestionnaire le temps de
    // sonder (Wings of Death : vecteur en RAM pendant la faute, rendu au TOS ensuite)
    // passent. Le vecteur de FIN de trame trompait : il est déjà rendu au TOS.
    const uint32_t pc = m.bus.lastMissingIoPc(), vec2 = m.bus.lastMissingIoVector();
    const bool inRom = vec2 >= 0xE00000u && vec2 < 0xFF0000u;
    const bool unhandled = pc < m.bus.ram.size() && inRom;
    logf(RETRO_LOG_DEBUG, "fault on the %s at $%06X, PC=$%06X, handler $%06X%s%s\n", miss.chip, unsigned(addr),
         unsigned(pc), unsigned(vec2), m.cpu.halted() ? ", 68000 halted" : "", unhandled ? ", unhandled" : "");
    if (!m.cpu.halted() && !unhandled) return false;
    const bool autoMachine = !g_s.playlistMachine && optionValue("neost_machine", "auto") == "auto";
    MachineType want;
    const std::string needs = miss.needs;
    if (needs == "ste") want = MachineType::Ste;
    else if (needs == "megaste") want = MachineType::MegaSte;
    // Blitter : le STE a priori (décision de l'auteur, 2026-11-26). Un programme qui
    // l'exige date presque toujours de l'ère du STE, bien plus répandu que le Mega ST, et
    // vise souvent sa palette : Vector Rally tourne en Mega ST mais y perd le quatrième
    // bit de chaque composante (238 au lieu de 255). Le Mega ST reste le repli quand le
    // dossier système n'a aucun TOS pour STE (TOS 1.04 seul, sans EmuTOS 256 Ko).
    else if (needs == "megast or ste")
        want = tosAvailableFor(MachineType::Ste) ? MachineType::Ste : MachineType::MegaSt;
    else return false;                                               // FPU absent : rien à choisir
    char where[96];
    std::snprintf(where, sizeof where, "%s at $%06X", miss.chip, unsigned(addr));
    if (!autoMachine) {
        notify(neost::lr::L("The program needs the ", "Le programme a besoin de : ") + where +
               neost::lr::L(". Set Machine to ", ". Réglez Machine sur ") + machineLabel(want), 10000, RETRO_LOG_WARN);
        g_s.restarts = 2;           // dit une fois
        return false;
    }
    logf(RETRO_LOG_INFO, "%s on the %s: restarting as %s\n",
         m.cpu.halted() ? "68000 halted" : "unhandled bus error", where, machineLabel(want));
    g_s.undo = restartSnapshot();
    g_s.machineForced = true;
    g_s.forcedMachine = want;
    g_s.tosOverride.clear();          // le TOS d'un repli ne fait peut-être pas tourner `want`
    ++g_s.restarts;
    const std::string content = g_s.content;
    if (!loadContent(content.empty() ? nullptr : content.c_str())) { g_s.machine.reset(); return false; }
    notify(neost::lr::L("This program needs the ", "Ce programme a besoin de : ") + miss.chip +
           neost::lr::L(": restarted as ", " — redémarré en ") + machineLabel(want), 6000);
    publishMemoryMap();
    return true;
}

// Mémoire automatique : un programme qui écrit au-delà de la RAM (écriture perdue, depuis
// une instruction en RAM : Bus::voidWrites) puis PLANTE réclamait plus de mémoire. Cas New
// Zealand Story de D-Bug (docs/CASE_STUDIES.md) : son dépaqueteur écrit vers $3FFFE9, puis
// le TOS bombe. Le plantage se lit dans la zone de diagnostic du TOS :
// [C] TOS 1.04 et EmuTOS — le gestionnaire des bombes pose proc_lives ($380) = $12345678,
// puis proc_dregs/aregs ($384-$3C3), proc_enum ($3C4, numéro d'exception), proc_usp et la
// pile ($3C8-$3CF) ; relevé le 2026-11-26 sur New Zealand Story sous les deux (exception 3
// sous TOS 1.04, $10 sous EmuTOS). Un 68000 arrêté (double faute) compte aussi. Un
// programme qui sonde la mémoire et vit avec la réponse ne plante pas : il reste tel quel.
// Un seul redémarrage, à 2 Mo si l'écriture tombait sous $200000, sinon à 4 Mo.
bool checkMissingMemory() {
    Machine& m = *g_s.machine;
    // Appelé à chaque trame : les tests sur l'état d'abord, l'option (un appel au
    // frontend, une chaîne) seulement quand un programme a écrit au-delà de la RAM.
    if (g_s.ramForced || g_s.playlistRam) return false;
    // Le compte et l'adresse des écritures perdues sont des diagnostics du Bus, hors de
    // l'état : une Machine reconstruite (reprise d'un état d'avant un redémarrage, cf.
    // undoRestartFor) les reprend à zéro. Le relevé et la dernière adresse voyagent donc
    // dans le bloc LRHOST1 ; un relevé présent dit qu'une écriture perdue a eu lieu.
    // Les compteurs du Bus ne reculent pas à une reprise d'état : ceux des trames
    // anticipées défaites y restent. Seul compte ce qui suit la dernière reprise
    // (voidBase), comme pour les fautes (ioFaultsSeen, cf. retro_unserialize).
    const bool fresh = m.bus.voidWrites() > g_s.voidBase;
    if ((!fresh && g_s.crashRecord.empty()) || m.bus.ram.size() >= (4u << 20) || m.bus.ram.size() < 0x3D0)
        return false;
    if (fresh) g_s.voidAddr = m.bus.lastVoidWrite();
    if (optionValue("neost_ram", "auto") != "auto") return false;
    const auto record = [&] { return std::vector<uint8_t>(m.bus.ram.begin() + 0x380, m.bus.ram.begin() + 0x3D0); };
    if (g_s.crashRecord.empty()) { g_s.crashRecord = record(); return false; }   // avant le plantage
    const std::vector<uint8_t> now = record();
    const bool lives = now[0] == 0x12 && now[1] == 0x34 && now[2] == 0x56 && now[3] == 0x78;
    if (!m.cpu.halted() && !(lives && now != g_s.crashRecord)) return false;
    const uint32_t addr = g_s.voidAddr;
    g_s.undo = restartSnapshot();
    g_s.ramForced = addr < 0x200000u ? (2u << 20) : (4u << 20);
    logf(RETRO_LOG_INFO, "crash after a write beyond RAM at $%06X (PC=$%06X): restarting with %zu MB\n",
         unsigned(addr), unsigned(m.bus.lastVoidWritePc()), g_s.ramForced >> 20);
    g_s.crashRecord.clear();
    const std::string content = g_s.content;
    if (!loadContent(content.empty() ? nullptr : content.c_str())) { g_s.machine.reset(); return false; }
    notify(neost::lr::L("This program needs more memory: restarted with ",
                        "Ce programme a besoin de plus de mémoire : redémarré avec ") +
           std::to_string(g_s.ramForced >> 20) + neost::lr::L(" MB", " Mo"), 6000);
    publishMemoryMap();
    return true;
}

void resetAtari(bool warm) {
    const MeasureCall measure(g_s.perf.reset);
    if (warm) g_s.machine->reset();
    else g_s.machine->hardReset();
    g_s.haltCycles = 0;
    g_s.soundHold = 0;
    g_s.latch.reset();
    neost::lr::oskForgetHeld();
    g_s.padKeys.fill(false);   // l'IKBD a tout oublié : un bouton encore tenu retape sa touche
    g_s.keyHeld.fill(false);
}

void manualReset(bool warm) {
    g_s.haltRestarted = false;
    resetAtari(warm);
}

// Manettes → Machine (liaisons, périphériques, tir automatique : InputMap).
void applyInput() {
    Machine& m = *g_s.machine;
    if (g_inputPoll) g_inputPoll();
    // Clavier virtuel et aide (Osk.hpp) : ils prennent la manette du joueur 1 quand ils
    // sont ouverts, et le pointeur quand il les touche. Le mappage (InputMap) s'applique
    // ensuite à ce qu'ils laissent au jeu ; ses bascules liées passent par oskBindings.
    const uint32_t raw0 = lrinput::readsPad(0) ? readPad(0) : 0;
    const bool kbdBefore = neost::lr::oskOpen(), helpBefore = neost::lr::helpOpen();
    const bool uiBefore = kbdBefore || helpBefore;
    if (kbdBefore) neost::lr::oskFollowTos(m.bus.rom, m.bus.romBase, m.bus.ram);
    const neost::lr::OskFilter osk = neost::lr::oskInput(raw0, g_inputState);
    const bool uiChanged = kbdBefore != neost::lr::oskOpen() || helpBefore != neost::lr::helpOpen();
    lrinput::oskBindings(raw0, uiBefore, uiChanged);
    lrinput::PadState pads[lrinput::kPorts];
    for (unsigned p = 0; p < lrinput::kPorts; ++p) {
        if (!lrinput::readsPad(p)) continue;
        pads[p].buttons = p == 0 ? osk.pad : readPad(p);
        if (p == 0 && (neost::lr::oskOpen() || neost::lr::helpOpen())) continue;   // sticks au clavier
        pads[p].lx = int16_t(g_inputState(p, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_LEFT, RETRO_DEVICE_ID_ANALOG_X));
        pads[p].ly = int16_t(g_inputState(p, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_LEFT, RETRO_DEVICE_ID_ANALOG_Y));
        pads[p].rx = int16_t(g_inputState(p, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_RIGHT, RETRO_DEVICE_ID_ANALOG_X));
        pads[p].ry = int16_t(g_inputState(p, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_RIGHT, RETRO_DEVICE_ID_ANALOG_Y));
    }
    const lrinput::Frame f = lrinput::step(pads);
    if (f.actions & (lrinput::kActWarmReset | lrinput::kActColdReset))
        manualReset(!(f.actions & lrinput::kActColdReset));
    m.setJoysticks(f.ikbd[0], f.ikbd[1]);
    // DB15 du STE : après setJoysticks, qui y recopierait les DB9.
    m.setStePads(f.steWired, f.steDir[0], f.steDir[1], f.steBtn[0], f.steBtn[1]);
    for (int pad = 0; pad < 2; ++pad)
        if (f.steAnalog[pad]) m.bus.setStePadAnalog(pad, f.steAx[pad], f.steAy[pad]);
    m.setParallelJoysticks(f.parallel, f.par[0], f.par[1]);
    applyPolledKeys(m, f.keys);
    if (f.actions & lrinput::kActSwapDiskDrives) toggleDiskControlDrive();
    if (f.actions & lrinput::kActNextDisk) insertNextDisk();
    if (f.actions & lrinput::kActPrevDisk) insertPrevDisk();
    if (f.actions & lrinput::kActSwapPorts)
        notify(lrinput::portsSwapped() ? "Joystick ports swapped: player 1 on port 0"
                                       : "Joystick ports normal: player 1 on port 1", 2000);
    lrinput::applyTurbo(g_env, f.turbo);

    // Souris : celle de l'hôte (ou du port 4 réglé pour le netplay), plus les manettes
    // (stick droit du joueur 1, périphérique « souris Atari », boutons liés).
    const unsigned mp = (g_portDevice[kMousePort] & RETRO_DEVICE_MASK) == RETRO_DEVICE_MOUSE ? kMousePort : 0;
    double hostX = 0, hostY = 0;
    bool l = f.mouseL, r = f.mouseR;
    if (g_opt.hostMouse || mp == kMousePort) {
        hostX = g_inputState(mp, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_X);
        hostY = g_inputState(mp, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_Y);
        l |= g_inputState(mp, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_LEFT) != 0;
        r |= g_inputState(mp, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_RIGHT) != 0;
    }
    if (osk.pointerOwned) {
        l = r = false;
    } else if (g_opt.mouseHostGain == g_opt.mousePadGain) {
        g_s.mouseFracX += (f.mouseDx + hostX) * g_opt.mousePadGain;
        g_s.mouseFracY += (f.mouseDy + hostY) * g_opt.mousePadGain;
    } else {
        g_s.mouseFracX += f.mouseDx * g_opt.mousePadGain + hostX * g_opt.mouseHostGain;
        g_s.mouseFracY += f.mouseDy * g_opt.mousePadGain + hostY * g_opt.mouseHostGain;
    }
    const int ix = int(g_s.mouseFracX), iy = int(g_s.mouseFracY);
    g_s.mouseFracX -= ix;
    g_s.mouseFracY -= iy;
    const bool pointerBusy = !osk.pointerOwned && applyPointer(m, l, r);
    g_s.inputHeld = f.held || raw0 || l || r || pointerBusy || osk.busy ||
                    std::find(g_s.keyHeld.begin(), g_s.keyHeld.end(), true) != g_s.keyHeld.end();
    if (pointerBusy) return;   // le pointeur absolu a la souris cette trame
    // Le TOS peut réinitialiser l’IKBD et lui faire oublier les boutons en plein appui.
    // Rééchantillonner le niveau d’un bouton tenu, même sans déplacement.
    if (ix || iy || l || r || l != g_s.mouseL || r != g_s.mouseR) {
        m.mouseEvent(ix, iy, l, r);
        g_s.mouseL = l;
        g_s.mouseR = r;
    }
}

void setInputDescriptors() { lrinput::publishDescriptors(g_env); }

// =============================================================================
//  Disquettes : interface de changement (RETRO_ENVIRONMENT_SET_DISK_CONTROL_EXT)
// =============================================================================
// Disques compacts dans la même liste que les disquettes (Disk::cd), après elles. Un seul
// tiroir pour le frontend, deux lecteurs dans la machine. Ouvrir retire le support du
// lecteur sélectionné. Un lecteur de CD-ROM verrouillé par l'invité refuse l'ouverture.
bool hasCdDrive() {
    return g_s.machine && (g_s.cdIde >= 0 || g_s.machine->bus.ttScsi.cdRomId() >= 0);
}

bool diskControlAvailable(int drive) {
    return g_s.machine && (g_s.machine->fdc.driveEnabled(drive) || (drive == 0 && hasCdDrive()));
}

bool diskFits(unsigned index, int drive) {
    if (index >= emptyTrayIndex()) return true;
    const Disk& disk = g_s.playlist[index];
    if (disk.path.empty()) return false;
    return disk.cd ? drive == 0 && hasCdDrive() : g_s.machine && g_s.machine->fdc.driveEnabled(drive);
}

int diskControlDrive() {
    const bool configured = optionValue("neost_disk_control_drive", "a") == "b";
    if (configured != g_s.diskControlOptionB) {
        g_s.diskControlOptionB = configured;
        g_s.diskControlOverride = -1;
    }
    const int chosen = g_s.diskControlOverride < 0 ? int(configured) : g_s.diskControlOverride;
    if (diskControlAvailable(chosen)) return chosen;
    return diskControlAvailable(1) ? 1 : 0;
}

void toggleDiskControlDrive() {
    if (!diskControlAvailable(0) || !diskControlAvailable(1)) return;
    g_s.diskControlOverride = 1 - diskControlDrive();
    notify(g_s.diskControlOverride
        ? neost::lr::L("Disc Control: drive B", "Disc Control : lecteur B")
        : neost::lr::L("Disc Control: drive A", "Disc Control : lecteur A"));
}

bool RETRO_CALLCONV diskSetEject(bool ejected) {
    const int drive = diskControlDrive();
    if (!diskControlAvailable(drive)) return false;
    auto& open = trayOpen(drive);
    const unsigned i = trayIndex(drive);
    if (ejected == open) return true;
    const bool cd = drive == 0 && i < emptyTrayIndex() && g_s.playlist[i].cd;
    const bool autoB = !ejected && drive == 0 && !cd && neost::lr::g_player.autoInsertB
        && !g_s.machine->fdc.inserted(1);
    if (ejected) {
        if (cd) {
            if (!changeCd({})) return false;
        } else {
            g_s.machine->fdc.eject(drive);
        }
    } else if (i < emptyTrayIndex() && !mountDisk(g_s.playlist[i], drive)) {
        return false;
    }
    open = ejected;
    if (drive) g_s.driveBLabel = !open && i < emptyTrayIndex() ? diskLabel(i) : std::string();
    if (autoB) insertCompanionDisk(i);
    return true;
}
bool RETRO_CALLCONV diskGetEject() { return trayOpen(diskControlDrive()); }
unsigned RETRO_CALLCONV diskGetIndex() { return trayIndex(diskControlDrive()); }
bool RETRO_CALLCONV diskSetIndex(unsigned i) {
    const int drive = diskControlDrive();
    if (!diskControlAvailable(drive) || !trayOpen(drive) || !diskFits(i, drive)) return false;
    trayIndex(drive) = std::min(i, emptyTrayIndex());   // tout indice hors liste = lecteur vide
    return true;
}
unsigned RETRO_CALLCONV diskCount() { return unsigned(g_s.playlist.size()); }
bool RETRO_CALLCONV diskReplace(unsigned i, const retro_game_info* info) {
    const int drive = diskControlDrive();
    const int other = 1 - drive;
    if (!diskControlAvailable(drive) || !trayOpen(drive) || i >= emptyTrayIndex()
        || (!trayOpen(other) && trayIndex(other) == i)) return false;
    if (!info) {
        g_s.playlist.erase(g_s.playlist.begin() + i);
        for (int d = 0; d < 2; ++d) {
            unsigned& index = trayIndex(d);
            // Le tiroir édité avance comme avant. L’autre perd la sélection supprimée.
            if (index > i) --index;
            else if (index == i && (d != drive || !diskFits(i, d))) index = emptyTrayIndex();
        }
        return true;
    }
    if (!info->path || !*info->path) return false;
    const std::string ext = extOf(info->path);
    if (isCdExt(ext) ? drive != 0 || !hasCdDrive() : !g_s.machine->fdc.driveEnabled(drive)) return false;
    if (!isFloppyExt(ext) && !isArchiveExt(ext) && !isCdExt(ext)) return false;
    g_s.playlist[i] = Disk{info->path, std::string()};
    g_s.playlist[i].cd = isCdExt(ext);
    if (g_s.playlist[i].cd && g_s.diskIndexB == i) g_s.diskIndexB = emptyTrayIndex();
    return true;
}
bool RETRO_CALLCONV diskAdd() {
    if (g_s.diskIndex == g_s.playlist.size()) ++g_s.diskIndex;   // conserver la sélection vide
    if (g_s.diskIndexB == g_s.playlist.size()) ++g_s.diskIndexB;
    g_s.playlist.push_back(Disk{});
    return true;
}
bool copyDiskString(const std::string& value, char* out, size_t len) {
    if (!out || value.empty() || value.size() >= len) return false;
    std::memcpy(out, value.c_str(), value.size() + 1);
    return true;
}

bool RETRO_CALLCONV diskGetPath(unsigned i, char* out, size_t len) {
    return i < emptyTrayIndex() && copyDiskString(g_s.playlist[i].path, out, len);
}
bool RETRO_CALLCONV diskGetLabel(unsigned i, char* out, size_t len) {
    if (i >= emptyTrayIndex() || g_s.playlist[i].path.empty()) return false;
    return copyDiskString((g_s.playlist[i].cd ? "CD-ROM: " : "") + diskLabel(i), out, len);
}

void registerDiskControl() {
    // set_initial_image absent (« Optional, may be NULL ») : un ST démarre sur sa première
    // disquette, pas sur la dernière montée. Présent et refusant, il faisait afficher une
    // erreur à RetroArch au démarrage de tout contenu sans disquette.
    static retro_disk_control_ext_callback ext{diskSetEject, diskGetEject, diskGetIndex, diskSetIndex, diskCount,
                                               diskReplace, diskAdd, nullptr, diskGetPath, diskGetLabel};
    unsigned ver = 0;
    if (g_env(RETRO_ENVIRONMENT_GET_DISK_CONTROL_INTERFACE_VERSION, &ver) && ver >= 1
        && g_env(RETRO_ENVIRONMENT_SET_DISK_CONTROL_EXT_INTERFACE, &ext))
        return;
    static retro_disk_control_callback basic{diskSetEject, diskGetEject, diskGetIndex, diskSetIndex, diskCount,
                                             diskReplace, diskAdd};
    g_env(RETRO_ENVIRONMENT_SET_DISK_CONTROL_INTERFACE, &basic);
}

// R3 : la disquette suivante de la liste, sans passer par le menu (comme sur la borne,
// sans reboot : on glisse une autre disquette dans le lecteur).
void skipDisk(bool next) {
    const unsigned count = emptyTrayIndex();
    if (!count) return;
    const int drive = diskControlDrive();
    const unsigned current = trayIndex(drive);
    unsigned i = current < count ? current : next ? count - 1 : 0;
    for (unsigned tried = 0; tried < count; ++tried) {
        i = next ? (i + 1) % count : (i + count - 1) % count;
        if (i == current) return;
        if (diskFits(i, drive)) break;
    }
    if (!diskFits(i, drive)) return;
    if (diskSetEject(true) && diskSetIndex(i) && diskSetEject(false)) {
        const std::string label = g_s.playlist[i].cd ? "CD-ROM: "
            : drive ? neost::lr::L("Drive B: ", "Lecteur B : ") : neost::lr::L("Drive A: ", "Lecteur A : ");
        notify(label + diskLabel(i) + " (" + std::to_string(i + 1) + "/" + std::to_string(count) + ")");
    }
}
void insertNextDisk() { skipDisk(true); }
void insertPrevDisk() { skipDisk(false); }

// La page Médias sélectionne à tiroir ouvert. Le dernier choix ferme un tiroir vide.
std::optional<unsigned> stepMediaMenu(unsigned current, int drive, bool forward) {
    const unsigned empty = emptyTrayIndex();
    for (unsigned i = current; forward ? i < empty : i > 0;) {
        i = forward ? i + 1 : i - 1;
        if (diskFits(i, drive)) return i;
    }
    return std::nullopt;
}

neost::lr::MediaMenu mediaMenu(unsigned rows) {
    const int drive = diskControlDrive();
    neost::lr::MediaMenu menu;
    menu.drive = char('A' + drive);
    menu.available = diskControlAvailable(drive);
    if (!menu.available) return menu;
    menu.open = trayOpen(drive);
    const unsigned empty = emptyTrayIndex();
    const unsigned selected = std::min(trayIndex(drive), empty);
    unsigned first = selected;
    for (unsigned i = 0; i < rows / 2; ++i) {
        const auto prev = stepMediaMenu(first, drive, false);
        if (!prev) break;
        first = *prev;
    }
    for (auto index = std::optional<unsigned>(first); index && menu.labels.size() < rows;
         index = stepMediaMenu(*index, drive, true)) {
        if (*index == selected) menu.selected = menu.labels.size();
        if (*index == empty) menu.labels.emplace_back("Empty tray");
        else menu.labels.push_back((g_s.playlist[*index].cd ? "CD-ROM: " : "") + diskLabel(*index));
    }
    return menu;
}

void mediaMenuAction(neost::lr::MediaAction action) {
    using Action = neost::lr::MediaAction;
    const int drive = diskControlDrive();
    if (!diskControlAvailable(drive)) return;
    if (action == Action::ToggleDrive) {
        toggleDiskControlDrive();
    } else if (action == Action::ToggleTray) {
        if (!diskSetEject(!trayOpen(drive)))
            notify(neost::lr::L("Could not change the tray state", "Impossible de changer l'état du tiroir"),
                   3000, RETRO_LOG_WARN);
    } else if (trayOpen(drive)) {
        const auto next = stepMediaMenu(std::min(trayIndex(drive), emptyTrayIndex()), drive, action == Action::Next);
        if (next) diskSetIndex(*next);
    }
}

// =============================================================================
//  Chargement d'un contenu
// =============================================================================
// =============================================================================
//  Archives (.zip, .7z, .gz) : décompressées dans saves/neost/archives/<empreinte>/<nom>/
// =============================================================================
// Ce qu'on charge d'une archive (util/Archive) :
//  · sa propre liste .m3u ;
//  · sinon ses disquettes : une seule → elle ; plusieurs → une liste écrite à côté ;
//  · sinon ses programmes (un jeu GEMDOS zippé) : l'arbre entier ; le programme si un
//    seul est sûr, sinon le dossier, monté en C: sans démarrage automatique.
// Un fichier déjà extrait n'est jamais réécrit : les sauvegardes d'un jeu (disquette
// écrite, fichier de scores sur C:) survivent d'une session à l'autre. Faux sans rien
// d'utilisable ; `note` dit ce qui a été trouvé.
constexpr std::size_t kArchiveMaxBytes = 64u << 20;

bool readFile(const std::string& path, std::vector<uint8_t>& out) {
    std::ifstream f(neost::u8::path(path), std::ios::binary);
    if (!f) return false;
    out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    return true;
}

bool writeNew(const fs::path& path, const std::vector<uint8_t>& data) {
    std::error_code ec;
    if (fs::exists(path, ec)) return true;          // déjà là : on n'écrase jamais
    fs::create_directories(path.parent_path(), ec);
    // Publié par un renommage : une extraction interrompue (disque plein, processus tué)
    // laissait un fichier tronqué, que « déjà là » gardait ensuite pour toujours.
    // Nom de travail exclusif : deux instances peuvent extraire la même archive.
    fs::path stage;
    std::FILE* f = nullptr;
    for (unsigned suffix = 0; !f && suffix < 100; ++suffix) {
        stage = path;
        stage += ".part-" + std::to_string(suffix);
        f = neost::u8::fopenNew(neost::u8::string(stage));   // chemin UTF-8, exclusif (cf. Utf8Io.hpp)
    }
    if (!f) return false;
    bool ok = std::fwrite(data.data(), 1, data.size(), f) == data.size();
    ok = std::fclose(f) == 0 && ok;                 // l'erreur du dernier vidage sort ici
    if (ok) {
        fs::rename(stage, path, ec);
        ok = !ec;
    }
    if (!ok) fs::remove(stage, ec);
    return ok;
}

// Fichiers de travail « <nom>.part-N » qu'une extraction interrompue (processus tué, panne)
// a laissés : writeNew ne les revoit plus une fois le fichier publié sous un autre N, et ils
// restaient pour toujours dans le dossier extrait, visibles en C:. Effacés s'ils ont plus
// d'une heure (une autre instance peut être en train d'écrire les siens).
void sweepStaleParts(const fs::path& root) {
    std::error_code ec;
    const auto now = fs::file_time_type::clock::now();
    for (auto it = fs::recursive_directory_iterator(root, fs::directory_options::skip_permission_denied, ec);
         !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
        std::error_code e2;
        if (it->is_symlink(e2) || !it->is_regular_file(e2)) continue;
        const std::string n = it->path().filename().string();
        const std::size_t at = n.rfind(".part-");
        if (at == std::string::npos || at + 6 == n.size() || n.find_first_not_of("0123456789", at + 6) != std::string::npos)
            continue;
        const auto when = fs::last_write_time(it->path(), e2);
        if (!e2 && now - when > std::chrono::hours(1)) fs::remove(it->path(), e2);
    }
}

std::string archiveCacheName(const std::string& archive) {
    std::string n;
    for (char c : fs::path(archive).stem().string())
        n += (asciiAlnum(c) || c == ' ' || c == '-' || c == '_' || c == '(' || c == ')'
              || c == '[' || c == ']' || c == '.') ? c : '_';
    return n.empty() ? std::string("archive") : n;
}

// `wholeDrive` : l'archive EST un lecteur (`.gemdos`) ; rend son dossier, « / » final. Une archive
// dont tout le contenu tient dans un dossier `<nom>.gemdos` rend ce dossier.
std::string unpackArchive(const std::string& archive, std::string& note, fs::path& root, bool wholeDrive) {
    namespace ar = neost::archive;
    std::vector<uint8_t> raw;
    if (!readFile(archive, raw)) { notify("Cannot read " + archive, 5000, RETRO_LOG_ERROR); return {}; }
    std::error_code ec;
    root = (g_saveDir.empty() ? fs::temp_directory_path(ec) / "neost-archives"
                                             : neostSaveDir() / "archives") / imageKey(hashImageBytes(kImageHashSeed, raw.data(), raw.size())) / archiveCacheName(archive);
    const bool freshTree = !fs::exists(root, ec);
    if (fs::is_directory(root, ec)) sweepStaleParts(root);   // déjà extraite : restes d'une extraction interrompue
    std::string err;
    if (ar::isGzip(raw)) {
        std::vector<uint8_t> out;
        std::string name;
        if (!ar::gunzip(raw, out, &name, &err)) { notify("Cannot unpack: " + err, 5000, RETRO_LOG_ERROR); return {}; }
        name = ar::safeMemberPath(fs::path(name).filename().string());
        if (name.empty()) name = fs::path(archive).stem().string();   // « jeu.st.gz » → « jeu.st »
        const fs::path dst = root / name;
        if (!writeNew(dst, out)) { notify("Cannot write " + dst.string(), 5000, RETRO_LOG_ERROR); return {}; }
        return dst.string();
    }
    ar::Reader reader;
    if (!reader.open(raw, &err)) { notify("Cannot open the archive: " + err, 5000, RETRO_LOG_ERROR); return {}; }
    using Member = std::pair<std::string, std::size_t>;
    std::vector<Member> disks, hardDisks, sheets, isos, carts, gemDirs, lists, progs, all;
    std::vector<std::string> folders;   // dossiers de l'archive : un dossier vide (« SAVE/ ») n'a pas d'autre trace
    ar::UnpackedDates dates;            // dates de l'archive, que GEMDOS montre à l'Atari
    for (std::size_t i = 0; i < reader.members().size(); ++i) {
        const auto& m = reader.members()[i];
        if (m.directory) {
            const std::string rel = ar::safeMemberPath(m.name);
            if (!rel.empty() && !ar::isMacMetadata(rel)) {
                folders.push_back(rel);
                dates.folder(root / neost::u8::path(rel), m);
            }
            continue;
        }
        const std::string rel = ar::safeMemberPath(m.name);
        if (rel.empty() || ar::isMacMetadata(rel)) continue;
        const std::string e = extOf(rel);
        all.push_back({rel, i});
        if (isFloppyExt(e)) disks.push_back({rel, i});
        else if (isHardDiskExt(e)) hardDisks.push_back({rel, i});
        else if (e == ".cue") sheets.push_back({rel, i});
        else if (e == ".iso") isos.push_back({rel, i});
        else if (isCartridgeExt(e)) carts.push_back({rel, i});
        else if (e == ".gem") gemDirs.push_back({rel, i});
        else if (isPlaylistExt(e)) lists.push_back({rel, i});
        else if (isProgramExt(e)) progs.push_back({rel, i});
    }
    auto extract = [&](const std::pair<std::string, std::size_t>& it) {
        const fs::path dst = root / it.first;
        if (fs::exists(dst, ec)) return true;
        std::vector<uint8_t> out;
        std::string e2;
        if (!reader.extract(it.second, out, &e2) || !writeNew(dst, out)) {
            logf(RETRO_LOG_WARN, "archive member %s: %s\n", it.first.c_str(), e2.empty() ? "cannot write" : e2.c_str());
            return false;
        }
        dates.file(dst, reader.members()[it.second]);
        return true;
    };
    auto byName = [](const auto& a, const auto& b) { return lower(a.first) < lower(b.first); };
    auto extractAll = [&](const std::vector<Member>& members, uint64_t limit) {
        // Tout le contenu (C:) : ses dossiers vides aussi, où un jeu peut sauvegarder.
        if (&members == &all)
            for (const auto& f : folders) fs::create_directories(root / neost::u8::path(f), ec);
        uint64_t size = 0;
        for (const auto& member : members) {
            size += reader.members()[member.second].size;
            if (size > limit) {
                notify("Archive too large to unpack", 6000, RETRO_LOG_ERROR);
                return false;
            }
        }
        for (const auto& member : members) {
            if (extract(member)) continue;
            notify("Cannot unpack " + member.first, 5000, RETRO_LOG_ERROR);
            return false;
        }
        if (freshTree) dates.folders(root);   // plus tard, ces dates sont celles du jeu
        return true;
    };
    // Racine du lecteur : l'archive, ou le dossier `.gemdos` qui en contient tous les fichiers.
    std::string drive;
    for (const auto& m : all) {
        const std::string first = m.first.substr(0, m.first.find('/'));
        if (first.size() == m.first.size() || extOf(first) != ".gemdos" || (!drive.empty() && drive != first)) {
            drive.clear();
            break;
        }
        drive = first;
    }
    if (wholeDrive || !drive.empty()) {
        if (all.empty()) { notify("Nothing NeoST can open in this archive", 6000, RETRO_LOG_ERROR); return {}; }
        if (!extractAll(all, ar::Reader::kMaxUnpacked)) return {};
        note = std::to_string(all.size()) + " files on C:";
        return (drive.empty() ? root : root / neost::u8::path(drive)).string() + "/";
    }
    std::sort(lists.begin(), lists.end(), byName);
    // Une feuille CUE peut référencer un ISO comme piste de données. Sans liste explicite,
    // les feuilles seules définissent les CD, avec les fichiers de pistes à leurs côtés.
    std::vector<Member> images = disks;
    images.insert(images.end(), hardDisks.begin(), hardDisks.end());
    const auto& cds = sheets.empty() ? isos : sheets;
    images.insert(images.end(), cds.begin(), cds.end());
    if (!lists.empty() || !images.empty()) {
        std::sort(images.begin(), images.end(), byName);
        const auto& toExtract = lists.empty() && sheets.empty() ? images : all;
        if (!extractAll(toExtract, ar::Reader::kMaxUnpacked)) return {};
        if (!images.empty())
            note = std::to_string(images.size()) + (images.size() > 1 ? " disks" : " disk") + " in the archive";
        if (!lists.empty()) return (root / lists.front().first).string();
        if (images.size() == 1) return (root / images.front().first).string();
        // Liste synthétique : l'ordre des noms place « Disk 1 of 3 » avant le suivant.
        const fs::path m3u = root / ".neost-media.m3u";
        std::vector<uint8_t> listing;
        // « ./ » : un nom qui commence par « # » n'est pas un commentaire.
        for (const auto& d : images) {
            const std::string line = "./" + d.first + "\n";
            listing.insert(listing.end(), line.begin(), line.end());
        }
        if (!writeNew(m3u, listing)) {
            notify("Cannot write " + m3u.string(), 5000, RETRO_LOG_ERROR);
            return {};
        }
        return m3u.string();
    }
    if (!carts.empty() && progs.empty()) {
        std::sort(carts.begin(), carts.end(), byName);
        return extract(carts.front()) ? (root / carts.front().first).string() : std::string();
    }
    if (!gemDirs.empty()) {
        std::sort(gemDirs.begin(), gemDirs.end(), byName);
        return extractAll(all, kArchiveMaxBytes) ? (root / gemDirs.front().first).string() : std::string();
    }
    if (progs.empty()) { notify("Nothing NeoST can open in this archive", 6000, RETRO_LOG_ERROR); return {}; }
    if (!extractAll(all, kArchiveMaxBytes)) return {};
    // Le programme : le moins profond ; unique à ce niveau, ou celui dont le nom commence
    // comme l'archive (« CHUCHU_L.ZIP » → CHUCHU.TOS). Sinon le dossier, en C:.
    auto depth = [](const std::string& r) { return std::count(r.begin(), r.end(), '/'); };
    std::sort(progs.begin(), progs.end(), [&](const auto& a, const auto& b) {
        return depth(a.first) != depth(b.first) ? depth(a.first) < depth(b.first) : lower(a.first) < lower(b.first);
    });
    std::vector<std::string> top;
    for (const auto& p : progs)
        if (depth(p.first) == depth(progs.front().first) && !(lower(fs::path(p.first).filename().string()).rfind("install", 0) == 0))
            top.push_back(p.first);
    std::string chosen;
    if (top.size() == 1) chosen = top.front();
    else {
        const std::string stem = lower(fs::path(archive).stem().string());
        for (const auto& t : top) {
            const std::string b = lower(fs::path(t).stem().string());
            if (b.size() >= 3 && stem.compare(0, b.size(), b) == 0) { chosen = t; break; }
        }
    }
    note = std::to_string(all.size()) + " files on C:";
    if (!chosen.empty()) return (root / chosen).string();
    return (root / fs::path(progs.front().first).parent_path()).string() + "/";
}

// Le programme de démarrage est-il toujours sur la disquette du lecteur demandé ?
bool floppyHasFile(Machine& m, const std::string& prg) {
    const int drive = prg[0] == 'B' ? 1 : 0;
    neost::FloppyCatalog cat;
    if (!neost::readFloppyCatalog([&m, drive](int lsn, uint8_t* out) {
            return m.fdc.readLogicalSector(drive, lsn, out);
        }, cat))
        return false;
    const auto in = [](const std::vector<neost::FloppyEntry>& dir, const std::string& name) {
        return std::any_of(dir.begin(), dir.end(), [&](const auto& e) { return !(e.attr & 0x10) && e.name == name; });
    };
    const std::string rel = prg.substr(3);
    const auto slash = rel.find('\\');
    if (slash == std::string::npos) return in(cat.root, rel);
    for (const auto& [name, entries] : cat.folders)
        if (name == rel.substr(0, slash) && in(entries, rel.substr(slash + 1))) return true;
    return false;
}

// Prochaine cible libre de chaque port pour les disques durs d'un contenu (.m3u).
struct HardDiskSlots { int acsi = 0, scsi = 0, ide = 0; };

// `player` : dossier du contenu du joueur (marqueur .gem), copié selon neost_gemdos_writes ;
// faux pour un dossier installé dans system/neost (son option d'accès décide).
bool mountGemDirectory(Machine& m, const fs::path& directory, std::string& what, bool player = true) {
    std::string folder;
    if (!(player ? mountPlayerFolder(m, directory, folder) : m.gemdos.setDirectory(directory.string()))) {
        notify("Cannot mount GEMDOS folder " + directory.filename().string(), 5000, RETRO_LOG_ERROR);
        return false;
    }
    what = "GEMDOS: " + directory.filename().string();
    return true;
}

// Lecteur GEMDOS nommé par un contenu ou une ligne de liste (isGemdosExt).
bool mountGemdosEntry(Machine& m, const std::string& entry, std::string& what) {
    if (extOf(entry) == ".gem") return mountGemDirectory(m, fs::path(entry).replace_extension(), what);
    std::error_code ec;
    if (fs::is_directory(entry, ec)) return mountGemDirectory(m, entry, what);
    std::string note;
    fs::path root;
    const std::string folder = unpackArchive(entry, note, root, true);
    if (folder.empty()) return false;
    // L'extraction est déjà privée : montée telle quelle, elle garde les écritures.
    if (!m.gemdos.setDirectory(folder)) {
        notify("Cannot mount GEMDOS folder " + fs::path(entry).filename().string(), 5000, RETRO_LOG_ERROR);
        return false;
    }
    what = "GEMDOS: " + fs::path(entry).filename().string() + " (" + note + ")";
    return true;
}

unsigned playlistResolution(const std::string& name) {
    if (name == "low" || name == "stlow") return 1;
    if (name == "med" || name == "stmed") return 2;
    if (name == "high" || name == "sthigh") return 3;
    if (name == "ttmed") return 4;
    if (name == "tthigh") return 5;
    if (name == "ttlow") return 6;
    return 0;
}

// Monte un disque dur sur le port que son extension et la machine désignent : `.ide` au port
// IDE du Falcon (maître puis esclave), `.acsi` à l'ACSI, les autres au 5380 sur TT et Falcon,
// à l'ACSI ailleurs. Cibles 0 à 6 en SCSI (7 est l'initiateur), 0 à 7 en ACSI, dans l'ordre.
// EmuTOS le monte seul ; un TOS Atari exige un pilote sur le disque (secteur racine
// amorçable). Copie privée, comme une disquette : l'image d'origine n'est jamais écrite.
bool mountHardDisk(Machine& m, MachineType machine, const std::string& content, HardDiskSlots& slots,
                   std::string& what, bool protect = false) {
    const std::string ext = extOf(content);
    const bool falcon = machine == MachineType::Falcon;
    const bool acsi = ext == ".acsi" || ext == ".ahd";
    if ((ext == ".scsi" || ext == ".shd") && machine != MachineType::Tt && !falcon) {
        notify("SCSI disks require an Atari TT030 or Falcon030", 4000, RETRO_LOG_ERROR);
        return false;
    }
    if (acsi && falcon) {
        notify("The Falcon030 has no ACSI port", 4000, RETRO_LOG_ERROR);
        return false;
    }
    if (ext == ".ide" && !falcon) {
        notify("IDE disks require an Atari Falcon030", 4000, RETRO_LOG_ERROR);
        return false;
    }
    enum class Port { Acsi, Scsi, Ide };
    const Port port = ext == ".ide" ? Port::Ide
                    : (machine == MachineType::Tt || falcon) && !acsi ? Port::Scsi : Port::Acsi;
    int& next = port == Port::Ide ? slots.ide : port == Port::Scsi ? slots.scsi : slots.acsi;
    const int limit = port == Port::Ide ? FalconIde::kUnits : port == Port::Scsi ? TtScsi::kInitiatorId : 8;
    if (next >= limit) {
        notify(std::string("Too many hard disks for the ") + (port == Port::Ide ? "IDE" : port == Port::Scsi ? "SCSI" : "ACSI")
               + " port", 5000, RETRO_LOG_ERROR);
        return false;
    }
    const int target = next++;
    const std::string copy = privateCopy(content, true);
    const auto& path = copy.empty() ? content : copy;
    Acsi& disks = port == Port::Ide ? m.ide.disks() : port == Port::Scsi ? m.bus.ttScsi.disks() : m.fdc.acsi();
    disks.setWriteOverlay(true, !neost::lr::g_player.discardWrites && !g_s.secondary);
    if (port == Port::Ide) {
        // Ordre des octets (--ide-order du headless, ide_order= du GUI), posé au montage
        // seulement : changé à chaud, il retournerait le disque sous le système en marche.
        const std::string order = optionValue("neost_ide_order", "auto");
        m.ide.setByteOrder(target, order == "ata" ? FalconIde::ByteOrder::Ata
                                   : order == "cpu" ? FalconIde::ByteOrder::Cpu : FalconIde::ByteOrder::Auto);
    }
    const bool mounted = port == Port::Ide ? m.ide.mount(target, path)
                       : port == Port::Scsi ? m.bus.ttScsi.mount(path, target) : m.fdc.mountAcsi(path, target);
    if (!mounted) {
        notify("Cannot mount the hard disk image " + fs::path(content).filename().string(), 5000, RETRO_LOG_ERROR);
        return false;
    }
    disks.setDiskOverlayWriteBack(target, !copy.empty());
    disks.setDiskWriteProtect(target, protect);
    // Ce qui distingue la copie de l'original, que les états portent (Acsi.hpp, « BASE »).
    // Image déjà dans le dossier des sauvegardes (écrite à sa place), ou copie d'une autre
    // taille : pas d'original, un état ne vaut que pour ce contenu.
    if (copy == content || !disks.setOverlayOrigin(target, content)) {
        logf(RETRO_LOG_WARN, "hard disk image without its original: save states need the disk unchanged\n");
        disks.setOverlayStandalone(target);
    }
    disks.rememberBases(g_s.hdBases);
    const char* label = port == Port::Ide ? (target ? "IDE slave " : "IDE master ")
                      : port == Port::Scsi ? "SCSI hard disk " : "ACSI hard disk ";
    what = label + fs::path(content).filename().string();
    if (port != Port::Ide && target) what += " (ID " + std::to_string(target) + ")";
    // Ordre retenu (reconnu ou imposé par neost_ide_order) : dit, puisqu'il ne se voit pas.
    if (port == Port::Ide && m.ide.cpuOrder(target)) what += " (68030 byte order)";
    return true;
}

bool contentHasHardDisk(const std::string& ext, const std::vector<Disk>& playlist) {
    if (ext == "/" || isGemdosExt(ext) || isProgramExt(ext) || isHardDiskExt(ext)) return true;
    return std::any_of(playlist.begin(), playlist.end(), [](const Disk& d) {
        const auto entry = extOf(d.path);
        return isGemdosExt(entry) || isHardDiskExt(entry);
    });
}

bool selectCartridge(const std::string& content, const std::string& ext, const std::vector<Disk>& playlist,
                     std::string& path) {
    if (isCartridgeExt(ext)) path = content;
    for (const auto& disk : playlist) {
        if (!isCartridgeExt(extOf(disk.path))) continue;
        if (!path.empty()) {
            notify("Only one cartridge can be installed per playlist", 5000, RETRO_LOG_ERROR);
            return false;
        }
        path = disk.path;
    }
    if (!path.empty() || g_s.cartridgeOption == "none") return true;
    const auto it = std::find(g_cartFiles.begin(), g_cartFiles.end(), g_s.cartridgeOption);
    if (it == g_cartFiles.end()) {
        notify("Installed cartridge not found: " + g_s.cartridgeOption, 5000, RETRO_LOG_ERROR);
        return false;
    }
    path = (fs::path(systemNeostDir()) / "cartridges" / *it).string();
    return true;
}

bool selectInstalledDisks(std::vector<const InstalledDisk*>& selected) {
    bool hasFolder = false;
    for (const char* key : kInstalledDiskOptions) {
        const auto name = optionValue(key, "none");
        if (name == "none") continue;
        const auto it = std::find_if(g_installedDisks.begin(), g_installedDisks.end(),
            [&](const InstalledDisk& d) { return d.name == name; });
        if (it == g_installedDisks.end()) {
            notify("Installed hard disk not found: " + name, 5000, RETRO_LOG_ERROR);
            return false;
        }
        if (std::any_of(selected.begin(), selected.end(), [&](const InstalledDisk* d) {
                return neost::hostfile::sameFile(d->path, it->path);
            })) {
            notify("The same installed hard disk is selected twice: " + name, 5000, RETRO_LOG_ERROR);
            return false;
        }
        if (it->directory && hasFolder) {
            notify("Select one installed GEMDOS folder. A folder may contain several drive letters.",
                   5000, RETRO_LOG_ERROR);
            return false;
        }
        hasFolder |= it->directory;
        selected.push_back(&*it);
    }
    return true;
}

bool mountInstalledDisks(Machine& m, MachineType machine, const std::vector<const InstalledDisk*>& selected,
                         HardDiskSlots& slots, std::string& what) {
    if (selected.empty()) return true;
    const auto access = optionValue("neost_system_disk_access", "auto");
    const InstalledDisk* folder = nullptr;
    for (const auto* disk : selected) {
        if (disk->directory) {
            folder = disk;
            continue;
        }
        std::string label;
        if (!mountHardDisk(m, machine, disk->path, slots, label, access == "protected")) return false;
        what += (what.empty() ? "" : " · ") + label;
    }
    if (folder) {
        std::string label;
        m.gemdos.setWriteProtect(access != "writable");
        if (!mountGemDirectory(m, folder->path, label, false)) return false;
        what += (what.empty() ? "" : " · ") + label;
    }
    return true;
}

// Lecteur de CD-ROM (io/CdRom.hpp) avec l'image `.iso` (ISO 9660, blocs de 2 048 octets) ou
// `.cue` (pistes de données et audio), lue sans copie (le lecteur n'écrit jamais). SCSI ID 6,
// celui que les CONFIG.SYS de MetaDOS donnent en exemple (« Y:14 » = SCSI 6), sauf s'il porte
// un disque dur ; sur le Falcon, l'option neost_cd_drive le met en ATAPI sur la première
// unité IDE libre. Les disques suivants d'une liste attendent dans Disc Control.
constexpr int kCdScsiId = 6;
bool changeCd(const std::string& path, bool quiet) {
    Machine& m = *g_s.machine;
    // Reprise d'état (quiet) : le verrou de l'invité ne compte pas, l'état le rétablit.
    const bool ok = g_s.cdIde >= 0 ? m.changeIdeCdRom(g_s.cdIde, path, quiet) : m.changeScsiCdRom(path, quiet);
    if (!ok && !quiet) {
        const CdRom& cd = g_s.cdIde >= 0 ? m.ide.cdRom(g_s.cdIde) : m.bus.ttScsi.cdRom();
        notify(cd.removalPrevented() ? neost::lr::L("CD-ROM: disc locked by the Atari", "CD-ROM : disque verrouillé par l'Atari")
                                     : "Cannot open the CD-ROM image " + fs::path(path).filename().string(),
               4000, RETRO_LOG_ERROR);
    }
    return ok;
}
bool mountCd(Machine& m, MachineType machine, const std::string& iso, std::string& what) {
    if (machine != MachineType::Tt && machine != MachineType::Falcon) {
        notify("CD-ROM images require an Atari TT030 or Falcon030", 5000, RETRO_LOG_ERROR);
        return false;
    }
    if (m.bus.ttScsi.cdRomId() >= 0 || g_s.cdIde >= 0) return true;   // les suivants : Disc Control
    if (machine == MachineType::Falcon && optionValue("neost_cd_drive", "scsi") == "ide") {
        const int unit = !m.ide.present(0) ? 0 : !m.ide.present(1) ? 1 : -1;
        if (unit < 0) {
            notify("Both IDE units hold a hard disk: no room for the ATAPI CD-ROM drive", 5000, RETRO_LOG_ERROR);
            return false;
        }
        if (!m.connectIdeCdRom(unit, iso)) {
            notify("Cannot open the CD-ROM image " + fs::path(iso).filename().string(), 5000, RETRO_LOG_ERROR);
            return false;
        }
        g_s.cdIde = unit;
        what = "CD-ROM " + fs::path(iso).filename().string() + (unit ? " (IDE slave, ATAPI)" : " (IDE master, ATAPI)");
        return true;
    }
    if (!m.bus.ttScsi.mountedPath(kCdScsiId).empty()) {
        notify("SCSI ID 6 holds a hard disk: no room for the CD-ROM drive", 5000, RETRO_LOG_ERROR);
        return false;
    }
    if (!m.connectScsiCdRom(kCdScsiId, iso)) {
        notify("Cannot open the CD-ROM image " + fs::path(iso).filename().string()
               + " (.iso of 2048-byte blocks, or .cue sheet)", 5000, RETRO_LOG_ERROR);
        return false;
    }
    what = "CD-ROM " + fs::path(iso).filename().string() + " (SCSI ID " + std::to_string(kCdScsiId) + ")";
    return true;
}

bool loadContent(const char* path) {
    readRuntimeOptions();
    const std::string original = withoutTrailingSlash(path ? path : "");
    std::string content = original;
    std::string ext = extOf(content);
    std::string archiveNote;
    fs::path archiveRoot;
    if (isArchiveExt(ext)) {
        content = unpackArchive(original, archiveNote, archiveRoot);
        if (content.empty()) return false;
        ext = content.back() == '/' ? std::string("/") : extOf(content);
    }

    MachineType machine = MachineType::St;
    std::string tos;
    PlaylistBoot boot;
    auto playlist = isPlaylistExt(ext) ? readM3u(content, archiveRoot, &boot) : std::vector<Disk>();
    if (isPlaylistExt(ext) && playlist.empty()) {
        notify("Empty playlist", 4000, RETRO_LOG_ERROR);
        return false;
    }
    auto driveA = optionValue("neost_drive_a", "auto");
    if (driveA == "auto" && boot.driveAConnection) {
        driveA = *boot.driveAConnection;
        if (driveA != "on" && driveA != "off") {
            notify(neost::lr::L("#NEOST-DRIVE-A expects on or off", "#NEOST-DRIVE-A attend on ou off"),
                   5000, RETRO_LOG_ERROR);
            return false;
        }
    }
    std::vector<const InstalledDisk*> installed;
    if (!contentHasHardDisk(ext, playlist) && !selectInstalledDisks(installed)) return false;
    std::string cartridge;
    if (!selectCartridge(content, ext, playlist, cartridge)) return false;
    if (!cartridge.empty()) {
        const bool gemdos = ext == "/" || isGemdosExt(ext) || isProgramExt(ext)
            || std::any_of(playlist.begin(), playlist.end(), [](const Disk& d) { return isGemdosExt(extOf(d.path)); })
            || std::any_of(installed.begin(), installed.end(), [](const InstalledDisk* d) { return d->directory; });
        // Le pilote GEMDOS (dossier, #AUTO et #RES) utilise la même fenêtre cartouche.
        if (gemdos || !boot.program.empty() || !boot.resolution.empty()) {
            notify("The cartridge port is also required by GEMDOS folders, programs loaded directly, #AUTO or #RES",
                   6000, RETRO_LOG_ERROR);
            return false;
        }
    }
    // Le réglage du joueur l'emporte. En automatique, la liste fixe les choix déclarés.
    const auto machineOption = optionValue("neost_machine", "auto");
    const auto ramOption = optionValue("neost_ram", "auto");
    const auto fastOption = optionValue("neost_tt_ram", "auto");
    const bool playlistMachine = machineOption == "auto" && boot.machine.has_value();
    const bool playlistRam = ramOption == "auto" && boot.ram.has_value();
    const bool playlistFast = fastOption == "auto" && boot.ttRam.has_value();
    if (playlistMachine && !parseMachine(*boot.machine, machine)) {
        notify(neost::lr::L("Invalid #NEOST-MACHINE in playlist", "#NEOST-MACHINE invalide dans la liste"), 5000, RETRO_LOG_ERROR);
        return false;
    }
    if (!chooseTos(content, contentWantsSte(original) || contentWantsSte(content), playlist, installed,
                   playlistMachine ? *boot.machine : machineOption, tos, machine))
        return false;
    neost::TosInfo firmware;
    if (!firmwareInfo(tos, firmware)) {
        notify("Cannot read TOS " + fs::path(tos).filename().string(), 6000, RETRO_LOG_ERROR);
        return false;
    }
    const auto romMachine = Machine::adjustMachineForTosVersion(machine, firmware.ver);
    if (playlistMachine && romMachine != machine) {
        notify(neost::lr::L("The selected TOS changes the machine requested by #NEOST-MACHINE",
                           "Le TOS choisi change la machine demandée par #NEOST-MACHINE"), 5000, RETRO_LOG_ERROR);
        return false;
    }
    machine = romMachine;
    std::size_t ram = playlistRam ? parseRamBytesOrZero(*boot.ram) : parseRam(ramOption, machine);
    if (!playlistRam && ramOption == "auto") ram = ramForProgram(content, ram);
    if (playlistRam && (!ram || machineRamBytes(machine, ram) != ram)) {
        notify(neost::lr::L("Invalid #NEOST-ST-RAM for the selected machine",
                           "#NEOST-ST-RAM invalide pour la machine choisie"), 5000, RETRO_LOG_ERROR);
        return false;
    }
    const int fastMiB = playlistFast ? parseTtRamMiB(*boot.ttRam)
                       : fastOption == "auto" ? 0 : parseTtRamMiB(fastOption);
    if (playlistFast && (fastMiB < 0 || (fastMiB > 0 && machine != MachineType::Tt))) {
        notify(neost::lr::L("#NEOST-TT-RAM requires a TT030 and a supported memory size",
                           "#NEOST-TT-RAM requiert un TT030 et une taille de mémoire prise en charge"),
               5000, RETRO_LOG_ERROR);
        return false;
    }
    if (machineHasWakeState(machine) && g_s.stWake < 0) {
        std::string wake = optionValue("neost_st_wake", "auto");
        if (wake == "auto" && boot.wake) {
            wake = *boot.wake;
            if (wake.size() != 1 || wake[0] < '1' || wake[0] > '4') {
                notify(neost::lr::L("#NEOST-WAKESTATE expects 1 to 4",
                                   "#NEOST-WAKESTATE attend une valeur de 1 à 4"), 5000, RETRO_LOG_ERROR);
                return false;
            }
        }
        g_s.randomWake = wake == "random";
        if (g_s.randomWake) {
            std::random_device random;
            g_s.stWake = std::uniform_int_distribution<int>(1, 4)(random);
        } else {
            g_s.stWake = wake.size() == 1 && wake[0] >= '1' && wake[0] <= '4' ? wake[0] - '0' : 0;
        }
    }
    g_s.playlistMachine = playlistMachine;
    g_s.playlistRam = playlistRam;

    // Règle 1 : quartz process-global AVANT la construction, puis horloges de session.
    auto quartz = Machine::quartzForRegion(machine, firmware.ntsc);
    // Norme vidéo imposée (option « Video standard ») : la machine entière change de
    // région — quartz de Machine::resolveQuartz pour cette région, et bit PAL de l'en-tête
    // du TOS posé dans la ROM chargée (plus bas). ST, STE et Mega seulement : le TT garde
    // son oscillateur unique de 32,215905 MHz, que resolveQuartz rend sans lire la région.
    using VStd = neost::lr::PlayerOptions::VideoStd;
    g_videoStd = machineHas68030(machine) ? VStd::Auto : neost::lr::g_player.videoStd;
    if (g_videoStd != VStd::Auto)
        quartz = Machine::quartzForRegion(machine, g_videoStd == VStd::Ntsc);
    neost::pacing::setQuartzGlobal(quartz);
    // Redémarrage dans la session : un état par référence d'avant (anticipation) retrouve sa base.
    if (g_s.machine) {
        g_s.hdBases = g_s.machine->fdc.acsi().bases();
        for (auto& b : g_s.machine->bus.ttScsi.disks().bases()) g_s.hdBases.push_back(std::move(b));
        for (auto& b : g_s.machine->ide.disks().bases()) g_s.hdBases.push_back(std::move(b));
    }
    if (g_s.machine && g_s.publishedRam && g_s.machine->bus.ram.data() == g_s.publishedRam) {
        g_s.retiredRam.push_back(std::move(g_s.machine->bus.ram));
        g_s.retiredRam.push_back(std::move(g_s.machine->bus.ttRam));
        g_s.publishedRam = nullptr;
    }
    auto next = std::make_unique<Machine>(ram, CpuCore::Moira, machine);
    if (g_s.machine) next->continueClocksOf(*g_s.machine);   // redémarrage dans la session
    g_s.machine = std::move(next);
    g_s.haltCycles = 0;
    g_s.soundHold = 0;
    Machine& m = *g_s.machine;
    // Les fichiers du lecteur GEMDOS suivent les reprises d'état de la session (cf.
    // GemdosHd::setHostJournal, et retro_serialize / retro_unserialize).
    m.gemdos.setHostJournal(true);
    {
        const fs::path saves = neostSaveDir();
        m.gemdos.setHostJournalKeep(saves.empty() ? std::string() : neost::u8::string(saves / "undone"));
    }
    g_s.journalMarks.clear();
    g_s.journalOrder.clear();
    g_s.secondaryMark = 0;
    m.fdc.setDriveEnabled(0, driveA != "off");
    if (machineHasWakeState(machine) && g_s.stWake > 0) m.shifter.setWakeState(g_s.stWake);
    // Trame d'un seul tenant, sans coroutine (comme Android, le web et les builds ASan) :
    // un blit HOG à cheval sur la fin de trame finit son instruction avant que runFrame
    // rende la main. Garée, l'instruction rendait l'état impossible à prendre : RetroArch
    // arrête alors l'anticipation, et le netplay perd ses points de reprise (EmuTOS
    // 256 Ko efface l'écran au blitter au démarrage d'un STE ; campagne du 2026-12-03).
    // Même émulation (bd21ddba : empreintes identiques) ; seul un blit de plusieurs
    // trames tient un retro_run plus longtemps.
    // La coroutine n'est même pas créée : retro_init pose Machine::setFrameFiberDefault(false).
    m.setFrameFiber(false);
    g_s.crashRecord.clear();                       // mémoire automatique : relevé de CETTE Machine
    g_s.voidAddr = 0;
    m.setClocks(quartz, 0);
    const auto* embedded = embeddedTos(tos);
    const bool switched = embedded
        ? m.switchTosImage({embedded->bytes, embedded->bytes + embedded->size}, machine, embedded->label)
        : m.switchTos(tos, machine);
    if (!switched) {
        notify("Cannot load TOS " + fs::path(tos).filename().string(), 6000, RETRO_LOG_ERROR);
        g_s.machine.reset();
        return false;
    }
    // [C] En-tête du TOS, mot os_conf à $1C : bit 0 = PAL. Mesuré dans NeoST le
    // 2026-12-02 : TOS 1.02 FR, 1.04 US et UK, 2.06 UK et EmuTOS 192 US établissent 50 Hz
    // ou 60 Hz selon ce seul bit, sans autre contrôle de la ROM. La ROM ainsi modifiée
    // entre dans l'empreinte des états (Machine::saveState) : un état ne se recharge que
    // sous la norme où il a été pris.
    if (g_videoStd != VStd::Auto && m.bus.rom.size() > 0x1D) {
        if (g_videoStd == VStd::Pal) m.bus.rom[0x1D] |= 0x01;
        else m.bus.rom[0x1D] &= uint8_t(~0x01);
    }
    if (machine == MachineType::Tt) {
        // 4m, 16m : cartes d'Atari ; au-delà, cartes de tiers jusqu'à 1024m
        // (Machine::setTtRamSize) ; grammaire commune avec neost.cfg (parseTtRamMiB).
        m.setTtRamSize(fastMiB > 0 ? std::size_t(fastMiB) << 20 : 0);
        m.bus.setTtHdFloppy(optionValue("neost_tt_floppy", "hd") != "dd");
        m.setTtSpeaker(optionValue("neost_tt_output", "line") == "speaker");
        // NVRAM sur pile : le tampon de sauvegarde du frontend (RETRO_MEMORY_SAVE_RAM)
        // passe dans la nouvelle machine à la première trame (cf. retro_run).
        ttNvramAttach(m);
    }
    if (machine == MachineType::MegaSte) m.bus.setFpuPresent(g_s.megaSteFpu);
    if (machine == MachineType::Falcon) {
        // Moniteur (straps M1:M0 de $FF8006, relus par TOS) et coprocesseur facultatif :
        // les --monitor et --fpu du headless. Le monochrome reste l'option neost_monitor.
        const std::string mon = optionValue("neost_falcon_monitor", "vga");
        m.bus.falconMonitor = mon == "rgb" ? Bus::FalconMonitor::Rgb
                            : mon == "tv" ? Bus::FalconMonitor::Tv : Bus::FalconMonitor::Vga;
        const std::string fpu = optionValue("neost_falcon_fpu", "off");
        m.bus.setFpuPresent(fpu != "off");
        m.cpu.setFpu68881(fpu == "68881");
        m.setFalconOutput(falconOutputOption());
        ttNvramAttach(m);   // DS1287 sur pile, comme la NVRAM du TT
    }
    // Un état d'un autre joueur (jeu en réseau) nomme SES copies privées : chercher ici
    // la copie de même nom, sinon la disquette de même nom de la liste (copiée alors).
    m.fdc.setMediaPathResolver([](const std::string& foreign) { return resolveForeignDisk(foreign); });
    m.setStatePathBase(neostSaveDir().string());
    m.fdc.setDriveDoubleSided(0, g_s.driveDoubleSided[0]);
    m.fdc.setDriveDoubleSided(1, g_s.driveDoubleSided[1]);
    // Disque dur : écritures dans un calque porté par l'état (retour arrière, anticipation,
    // netplay), rendues à la copie privée quand la Machine est détruite (fin du contenu,
    // redémarrage sur une autre machine). Cf. Acsi::setWriteOverlay.
    applyLiveOptions();
    m.fdc.setForceWriteProtect(neost::lr::g_player.writeProtect);
    // Le câble de bouclage relie exclusivement les deux prises de l'Atari.
    g_s.midiOut.clear();
    g_s.midiLastCycle = -1;
    const auto midiIn = optionValue("neost_midi_in", "disabled");
    if (midiIn == "loopback") {
        m.midi.setLoopback(true);
    } else {
        if (g_midi.output_enabled && g_midi.write && g_midi.flush)
            m.midi.setMidiSinkTimed([](uint8_t b, int64_t cyc) {
                if (g_opt.midiOut && g_s.midiOut.size() < 4096) g_s.midiOut.push_back({b, cyc});
            });
        if (midiIn == "enabled" && g_midi.input_enabled && g_midi.read)
            m.midi.setRxSource([](uint8_t& b) { return g_midi.input_enabled() && g_midi.read(&b); });
    }
    m.fdc.setSoundSink([](FdcSound e) { if (g_s.fdcEvents.size() < 256) g_s.fdcEvents.push_back(e); });
    g_s.fdcEvents.clear();
    g_s.drive.reset();
    loadDriveSounds();
    m.mfp.setColorMonitor(optionValue("neost_monitor", "color") != "mono");
    if (!boot.resolution.empty()) {
        unsigned res = playlistResolution(boot.resolution);
        if (!res || (!machineHas68030(machine) && res >= 4) || (machine == MachineType::Falcon && res == 5)) {
            notify("Unsupported playlist resolution: " + boot.resolution, 5000, RETRO_LOG_ERROR);
            return false;
        }
        if (res == 5 || (res == 3 && !machineHas68030(machine))) m.mfp.setColorMonitor(false);
        if (!m.mfp.colorMonitor()) res = machine == MachineType::Tt ? 5 : 3;
        m.gemdos.setDeskResolution(res);
    }
    m.armAudioClocks();
    // Vrai processeur du clavier : posé après l'ordonnanceur, avant le démarrage (Ikbd::setMcuRom).
    applyKeyboardProcessor(m, false);
    if (optionValue("neost_clock", "host") == "fixed") m.freezeHostClocks();

    g_s.playlist.clear();
    g_s.diskIndex = 0;
    g_s.ejected = true;
    g_s.cdIde = -1;
    g_s.bootExpected = false;
    g_s.driveBLabel.clear();
    std::string what;
    if (!cartridge.empty()) {
        if (!m.loadCart(cartridge)) {
            notify("Cannot load cartridge " + fs::path(cartridge).filename().string(), 5000, RETRO_LOG_ERROR);
            return false;
        }
        what = "Cartridge " + fs::path(cartridge).filename().string();
    }
    HardDiskSlots slots;
    std::string hdWhat;                    // disques durs d'une liste .m3u
    if (!mountInstalledDisks(m, machine, installed, slots, hdWhat)) return false;
    unsigned floppyCount = 0;
    if (isPlaylistExt(ext)) {
        // Les disques durs d'une liste vont aux cibles, dans l'ordre (mountHardDisk) ; le
        // reste est la liste des disquettes (Disc Control).
        std::vector<Disk> floppies;
        std::vector<std::string> disks;
        std::vector<Disk> discs;
        std::string gem;
        for (auto& d : playlist) {
            const std::string entryExt = extOf(d.path);
            if (isCartridgeExt(entryExt)) continue;
            if (isHardDiskExt(entryExt)) disks.push_back(d.path);
            else if (isGemdosExt(entryExt) && gem.empty()) gem = std::move(d.path);
            else if (isCdExt(entryExt)) {
                d.cd = true;
                discs.push_back(std::move(d));
            } else if (isFloppyExt(entryExt) || isArchiveExt(entryExt)) {
                floppies.push_back(std::move(d));
            } else {
                notify("Unsupported playlist entry: " + fs::path(d.path).filename().string(), 4000, RETRO_LOG_ERROR);
                return false;
            }
        }
        floppyCount = unsigned(floppies.size());
        if ((boot.driveA && *boot.driveA > floppyCount) || (boot.driveB && *boot.driveB > floppyCount)) {
            notify("Playlist boot index does not name a floppy", 5000, RETRO_LOG_ERROR);
            return false;
        }
        for (const auto& d : disks) {
            std::string one;
            if (!mountHardDisk(m, machine, d, slots, one)) return false;
            hdWhat += (hdWhat.empty() ? "" : " · ") + one;
        }
        if (!gem.empty() && !mountGemdosEntry(m, gem, what)) return false;
        // Les disques durs d'abord (cibles 0, 1…), le lecteur de CD-ROM ensuite (ID 6) avec le
        // premier disque compact ; tous rejoignent Disc Control après les disquettes.
        for (const auto& d : discs) {
            std::string one;
            if (!mountCd(m, machine, d.path, one)) return false;
            if (!one.empty()) hdWhat += (hdWhat.empty() ? "" : " · ") + one;
        }
        g_s.playlist = std::move(floppies);
        for (auto& d : discs) g_s.playlist.push_back(std::move(d));
        if (!g_s.playlist.empty() && g_s.playlist.front().cd) g_s.ejected = false;   // CD seuls : en place
        if (boot.driveA && floppyCount)
            g_s.diskIndex = *boot.driveA ? *boot.driveA - 1 : unsigned(g_s.playlist.size());
    } else if (isFloppyExt(ext)) {
        g_s.playlist = siblingDisks(content, g_s.diskIndex);
        floppyCount = unsigned(g_s.playlist.size());
    } else if (isProgramExt(ext)) {
        // Programme : son dossier devient C: (GEMDOS) et il démarre seul.
        const fs::path p(content);
        std::string folder;
        if (!mountPlayerFolder(m, p.parent_path(), folder) || !m.gemdos.setAutoStart(p.filename().string())) {
            notify("Cannot start " + p.filename().string(), 5000, RETRO_LOG_ERROR);
            return false;
        }
        what = p.filename().string() + " on C:";
    } else if (isGemdosExt(ext)) {
        if (!mountGemdosEntry(m, content, what)) return false;
    } else if (isHardDiskExt(ext)) {
        if (!mountHardDisk(m, machine, content, slots, what)) return false;
    } else if (isCdExt(ext)) {
        if (!mountCd(m, machine, content, what)) return false;
        g_s.playlist.push_back(Disk{content, std::string()});
        g_s.playlist.back().cd = true;
        g_s.ejected = false;
    } else if (ext == "/") {
        // Un jeu GEMDOS sans programme évident : son dossier en C:, le bureau ouvert.
        if (!m.gemdos.setDirectory(content)) { notify("Cannot mount the archive as C:", 5000, RETRO_LOG_ERROR); return false; }
        what = "C: " + fs::path(original).filename().string();
    } else if (!content.empty() && !isCartridgeExt(ext)) {
        notify("Unknown content type " + ext, 5000, RETRO_LOG_ERROR);
        return false;
    }
    const unsigned startupFloppy = g_s.diskIndex;
    if (!m.fdc.driveEnabled(0)) {
        // Le même tiroir libretro dessert aussi le CD-ROM, indépendant du WD1772.
        g_s.diskIndex = floppyCount;
        g_s.ejected = g_s.diskIndex == emptyTrayIndex();
    } else if (g_s.diskIndex < floppyCount) {
        const unsigned i = g_s.diskIndex;
        if (!mountDisk(g_s.playlist[i])) return false;
        g_s.ejected = false;
        what += (what.empty() ? "A: " : " · A: ") + diskLabel(i);
        if (g_s.playlist.size() > 1)
            what += " (" + std::to_string(i + 1) + "/" + std::to_string(g_s.playlist.size()) + ", R3: next)";
        // Disquette qui ne s'amorce pas mais porte UN programme de jeu : le lancer depuis
        // le bureau, comme un double-clic (io/FloppyCatalog). TOS ≥ 1.04 ou EmuTOS.
        if (cartridge.empty() && boot.program.empty() && optionValue("neost_autorun", "enabled") != "disabled") {
            neost::FloppyCatalog cat;
            const auto reader = [&m](int lsn, uint8_t* out) { return m.fdc.readLogicalSector(0, lsn, out); };
            const bool read = neost::readFloppyCatalog(reader, cat);
            // Une disquette sans FAT (STX protégée, boot maison) donne des « noms » d'octets
            // quelconques : ils allaient tels quels dans le journal du frontend.
            const auto printable = [](std::string s) {
                for (char& ch : s)
                    if (static_cast<unsigned char>(ch) < 0x20 || static_cast<unsigned char>(ch) >= 0x7F) ch = '?';
                return s;
            };
            std::string list;
            for (const auto& e : cat.root) list += " " + printable(e.name) + ((e.attr & 0x10) ? "\\" : "");
            for (const auto& e : cat.autoFolder) list += " AUTO\\" + printable(e.name);
            logf(RETRO_LOG_DEBUG, "A: %s, %s, root:%s, AUTO: %zu entries\n", read ? "catalogue read" : "no catalogue",
                 cat.bootable ? "boot sector executable" : "boot sector not executable", list.c_str(),
                 cat.autoFolder.size());
            std::string prg;
            if (read) {
                prg = neost::pickAutoStartProgram(cat, fs::path(g_s.playlist[i].path).stem().string());
                if (!prg.empty() && m.gemdos.setAutoStart(prg)) what += " · starts " + prg;
                // « Restart » avec une autre disquette dans A : le programme choisi ici n'y
                // est pas forcément. Le contenu du lecteur est dans l'état : le boot se rejoue.
                m.gemdos.setAutoStartFilter([&m](const std::string& p) { return floppyHasFile(m, p); });
            }
            // Disquette qui devait démarrer seule (boot exécutable ou programme dans \AUTO)
            // et n'offre rien à lancer depuis le bureau : si le bureau apparaît, le
            // démarrage a échoué avec ce TOS (cf. checkBootFailed).
            bool autoPrg = false;
            for (const auto& e : cat.autoFolder) {
                const std::string ext = lower(fs::path(e.name).extension().string());
                autoPrg |= ext == ".prg" || ext == ".tos" || ext == ".app";
            }
            // Seulement la PREMIÈRE disquette d'une liste : « Disk 2 of 2 » chargée seule
            // est une disquette de données, faite pour ne pas démarrer (Maupiti Island).
            g_s.bootExpected = i == 0 && prg.empty() && (cat.bootable || autoPrg) && !rootHasProgram(cat);
        }
    }
    if (!setupDriveB(startupFloppy, floppyCount, boot.driveB)) return false;
    if (!g_s.driveBLabel.empty()) what += (what.empty() ? "B: " : " · B: ") + g_s.driveBLabel;
    if (g_s.saveFloppy && floppyCount) {
        const bool externalList = isPlaylistExt(ext) && archiveRoot.empty();
        const auto save = provisionSaveFloppy(original, externalList ? g_s.playlist.front().path : std::string{});
        if (save.empty()) {
            notify(neost::lr::L("Could not create the save floppy", "Impossible de créer la disquette de sauvegarde"),
                   4000, RETRO_LOG_WARN);
        } else {
            diskAdd(); // conserve la sélection vide et laisse les indices existants en place
            g_s.playlist.back() = Disk{save, neost::lr::L("Save floppy", "Disquette de sauvegarde")};
        }
    }
    if (!boot.program.empty()) {
        const auto prg = GemdosHd::normalizeAutoStartProgram(boot.program);
        if (prg.empty() || !m.gemdos.setAutoStart(prg)) {
            notify("Invalid playlist autostart program", 5000, RETRO_LOG_ERROR);
            return false;
        }
        if (prg[0] == 'A' || prg[0] == 'B')
            m.gemdos.setAutoStartFilter([&m](const std::string& p) { return floppyHasFile(m, p); });
        what += (what.empty() ? "Starts " : " · starts ") + prg;
    }

    if (!hdWhat.empty()) what += (what.empty() ? "" : " · ") + hdWhat;
    m.reset();
    g_s.latch.reset();
    g_s.av.reset();
    g_s.pacer.reset();
    g_s.filter = {};
    g_s.rw = 0;
    g_s.padKeys.fill(false);
    lrinput::resetRuntime();
    // callbackKeys reste : ce que l'hôte tient ne change pas avec la Machine (redémarrage
    // automatique défait puis refait sous anticipation).
    g_s.keyHeld.fill(false);
    neost::lr::oskReset(m.bus.rom);
    if (g_s.oskLayout != "auto") {
        std::vector<uint8_t> legends;
        const auto* embeddedLayout = embeddedTos(g_s.oskLayout);
        if (embeddedLayout) {
            legends.assign(embeddedLayout->bytes, embeddedLayout->bytes + embeddedLayout->size);
        } else if (std::find(g_tosFiles.begin(), g_tosFiles.end(), g_s.oskLayout) != g_tosFiles.end()) {
            const auto path = firmwarePath(g_s.oskLayout);
            neost::TosInfo info;
            if (firmwareInfo(path, info)) readFile(path, legends);
        }
        if (!neost::lr::oskSetLegends(legends))
            notify("Virtual keyboard layout unavailable, using the current TOS", 4000, RETRO_LOG_WARN);
    }
    g_s.mouseL = g_s.mouseR = false;
    g_s.mouseFracX = g_s.mouseFracY = 0;
    g_s.pointerQueue.clear();
    g_s.pointerHeld = g_s.pointerSkip = false;
    g_s.tosPath = tos;
    g_s.lastMachine = m.machineType();
    if (std::find(g_s.triedTos.begin(), g_s.triedTos.end(), tos) == g_s.triedTos.end()) g_s.triedTos.push_back(tos);
    g_s.framesSinceLoad = 0;
    g_s.desktopSeen = 0;
    g_s.timingGrace = kTimingGraceFrames;
    g_s.ioFaultsSeen = 0;
    g_s.voidBase = 0;
    g_s.loaded = true;

    if (!archiveNote.empty()) what += " (" + archiveNote + ")";
    std::string head = std::string(machineLabel(m.machineType())) + " · " + tosLabel(tos, m.machineType()) + " · " +
                       std::to_string(m.bus.ram.size() / 1024) + " KB";
    if (m.machineType() == MachineType::Tt)
        head += " ST + " + std::to_string(m.bus.ttRam.size() >> 20) + " MB TT";
    if (machineHasWakeState(m.machineType()) && g_s.stWake > 0)
        head += " · WS" + std::to_string(m.shifter.wakestate());
    // Premier contenu de la session : rappeler où sont le clavier et l'aide, qu'un joueur à
    // la manette ne peut pas deviner (L3 par défaut, sauf profil ou option qui le remplace).
    static bool controlsHinted = false;
    std::string hint;
    if (!controlsHinted && lrinput::l3IsDefaultOsk()) {
        hint = neost::lr::L(" · L3: keyboard, hold for help", " · L3 : clavier, maintenir pour l'aide");
        controlsHinted = true;
    }
    notify((what.empty() ? head : head + " · " + what) + hint, 5000);
    return true;
}

// Les deux RAM ont des adresses invitées distinctes. Avec select=0, libretro
// demande une puissance de deux par descripteur, y compris pour les 10 Mio du TT.
void publishMemoryMap() {
    if (!g_env || !g_s.machine) return;
    static std::vector<retro_memory_descriptor> descriptors;
    descriptors.clear();
    auto addBank = [&](std::vector<uint8_t>& bank, size_t base) {
        size_t offset = 0;
        while (offset < bank.size()) {
            size_t chunk = 1;
            while (chunk <= (bank.size() - offset) / 2) chunk *= 2;
            retro_memory_descriptor desc{};
            desc.flags = RETRO_MEMDESC_SYSTEM_RAM | RETRO_MEMDESC_BIGENDIAN;
            desc.ptr = bank.data();
            desc.offset = offset;
            desc.start = base + offset;
            desc.len = chunk;
            desc.addrspace = "RAM";
            descriptors.push_back(desc);
            offset += chunk;
        }
    };
    auto& bus = g_s.machine->bus;
    addBank(bus.ram, 0);
    if (bus.machine == MachineType::Tt) addBank(bus.ttRam, Bus::kTtRamBase);
    retro_memory_map map{descriptors.data(), static_cast<unsigned>(descriptors.size())};
    g_env(RETRO_ENVIRONMENT_SET_MEMORY_MAPS, &map);
    g_s.publishedRam = bus.ram.data();
}

// Le programme courant du GEMDOS est-il le bureau ? Son code est en ROM ; celui d'un programme lancé
// par AUTO est en RAM. Le tableau Line-A ne suffit pas : il est déjà valide pendant AUTO, et un jeu
// qui tournait passait pour un échec (Bruce Lee, Pipe Dream, Cybernoid II sous EmuTOS).
// [C] En-tête du TOS, +$28 (≥ 1.02) : adresse du pointeur de page de base ; $602C sous TOS 1.00.
//     Page de base, +8 : début du texte. Relevé le 2027-01-01 au bureau d'EmuTOS 192 et 256 Ko et des
//     TOS 1.00, 1.02, 1.04 et 1.62 UK : toujours en ROM.
bool desktopIsCurrentProcess(const Machine& m) {
    const auto& ram = m.bus.ram;
    const auto& rom = m.bus.rom;
    if (rom.size() < 0x2C || ram.size() < 0x10000) return false;
    const auto be32 = [](const auto& b, std::size_t a) {
        return uint32_t(b[a]) << 24 | uint32_t(b[a + 1]) << 16 | uint32_t(b[a + 2]) << 8 | b[a + 3];
    };
    const uint32_t run = (rom[2] << 8 | rom[3]) < 0x102 ? 0x602C : be32(rom, 0x28);
    if (run < 0x800 || run > ram.size() - 4) return false;
    const uint32_t page = be32(ram, run);
    if (page < 0x800 || page > ram.size() - 256) return false;
    const uint32_t text = be32(ram, page + 8);
    return text >= m.bus.romBase && text < m.bus.romBase + rom.size();
}

// Repli de TOS : une disquette qui devait démarrer seule (boot exécutable ou \AUTO),
// sans rien d'autre à lancer, laisse la machine au bureau GEM — ce TOS ne la fait pas
// démarrer (Vroom de Lankhor sous TOS 1.04, dans NeoST comme dans Hatari, quand 1.00,
// 1.02, 2.06 et EmuTOS la lancent). L'utilisateur n'aurait rien d'autre à faire : on
// redémarre avec un autre TOS de la même machine, deux fois au plus, TOS « Automatic »
// seulement. Le bureau se voit à son tableau Line-A (Machine::desktopMousePosition),
// stable une seconde, au moins 10 s après le démarrage. Ne dépend que de l'état émulé.
//
// Même redémarrage pour un contenu qui PLANTE sous EmuTOS dans sa première minute (Lemmings, Nitro et
// Simulcra en versions pirates) : un TOS Atari installé, quel que soit son pays, le fait souvent tourner. Le
// plantage se lit en $380 (cf. checkMissingMemory, examiné avant) ou au 68000 arrêté.
bool checkBootFailed() {
    constexpr int64_t kCrashFrames = 3000;
    if (g_s.triedTos.size() >= 3 || g_s.content.empty()) return false;
    Machine& m = *g_s.machine;
    const int64_t frame = ++g_s.framesSinceLoad;
    const auto& ram = m.bus.ram;
    const bool crashed = frame <= kCrashFrames && ram.size() > 0x384
        && (m.cpu.halted() || (ram[0x380] == 0x12 && ram[0x381] == 0x34 && ram[0x382] == 0x56 && ram[0x383] == 0x78));
    neost::TosInfo cur;
    bool haveCur = false;
    if (crashed) {
        haveCur = firmwareInfo(g_s.tosPath, cur);
        if (!haveCur || !cur.emuTos) return false;
    } else {
        if (!g_s.bootExpected || frame < 500 || frame % 50) return false;
        int x, y, w, h;
        if (!desktopIsCurrentProcess(m) || !m.desktopMousePosition(x, y, w, h)) { g_s.desktopSeen = 0; return false; }
        if (++g_s.desktopSeen < 2) return false;
        haveCur = firmwareInfo(g_s.tosPath, cur);
    }
    if (optionValue("neost_tos", "auto") != "auto") return false;
    // Un autre TOS pour cette machine, jamais essayé : TosChoice, sur les seuls restants.
    std::vector<std::string> files;
    std::vector<neost::TosInfo> infos;
    for (const auto& f : g_tosFiles) {
        const std::string p = firmwarePath(f);
        neost::TosInfo t;
        if (std::find(g_s.triedTos.begin(), g_s.triedTos.end(), p) != g_s.triedTos.end()) continue;
        if (!neost::readTosInfo(p, t)) continue;
        // Le même EmuTOS dans une autre langue, ou dans sa ROM de 512 Ko (qui se dit 2.06 et non 1.04),
        // ne démarrera pas mieux : un redémarrage pour rien.
        const bool translated = t.emuTos && std::any_of(g_s.triedTos.begin(), g_s.triedTos.end(),
            [&](const std::string& tried) {
                neost::TosInfo old;
                return firmwareInfo(tried, old) && old.emuTos && old.ntsc == t.ntsc;
            });
        if (!translated && !(crashed && t.emuTos)) { files.push_back(p); infos.push_back(t); }
    }
    // Après EmuTOS, un TOS Atari, PAL et britannique de préférence : un autre EmuTOS a peu de chances
    // de faire mieux.
    if (haveCur && cur.emuTos) { cur.emuTos = false; cur.country = 3; cur.ntsc = false; }
    const int i = neost::pickTosForMachine(m.machineType(), haveCur ? &cur : nullptr, infos);
    if (i < 0) {
        g_s.bootExpected = false;               // une décision par chargement
        if (crashed) g_s.framesSinceLoad = kCrashFrames;
        return false;
    }
    Session::RestartUndo undo = restartSnapshot();
    g_s.bootExpected = false;
    g_s.undo = std::move(undo);
    const std::string before = tosLabel(g_s.tosPath, g_s.machine->machineType());
    g_s.tosOverride = files[std::size_t(i)];
    const std::string content = g_s.content;
    logf(RETRO_LOG_INFO, "%s with %s: retrying with %s\n",
         crashed ? "the program crashed" : "the disk left the machine at the desktop", before.c_str(),
         tosLabel(g_s.tosOverride, g_s.machine->machineType()).c_str());
    if (!loadContent(content.empty() ? nullptr : content.c_str())) { g_s.machine.reset(); return false; }
    notify((crashed ? neost::lr::L("The program crashed with ", "Le programme a planté avec ")
                    : neost::lr::L("The disk did not start with ", "La disquette n'a pas démarré avec ")) + before +
           neost::lr::L(": restarted with ", " : redémarré avec ") + tosLabel(g_s.tosPath, g_s.machine->machineType()), 6000);
    publishMemoryMap();
    return true;
}

bool loadContentOrDrop(const char* path) {
    g_s.undo = {};
    g_s.serializedOnce = false;
    g_s.secondary = false;
    g_s.diskControlOverride = -1;
    g_s.machine.reset();   // la Machine d'un contenu précédent rend ses disques avant
    g_s.publishedRam = nullptr;
    g_s.retiredRam.clear();
    g_s.hdBases.clear();
    g_s.callbackKeys = {};
    g_s.content = path ? path : "";
    g_s.triedTos.clear();
    g_s.tosOverride.clear();
    if (loadContent(path)) {
        publishMemoryMap();
        // Profil d'entrée du titre (nom ou empreinte du contenu et de ses disquettes).
        std::vector<std::string> names{g_s.content};
        for (const Disk& d : g_s.playlist) names.push_back(d.path);
        const std::string title = lrinput::selectProfile(names);
        lrinput::readOptions(optionValue, g_opt.mouseStick);   // ports du profil
        lrinput::resetRuntime();
        lrinput::publishDescriptors(g_env);
        if (!title.empty()) notify("Input profile: " + title, 3000);
        return true;
    }
    g_s.machine.reset();
    g_s.playlist.clear();
    return false;
}

// =============================================================================
//  Triches, démarrage accéléré, témoins (lot « joueur »)
// =============================================================================
neost::lr::Cheats g_cheats;

std::vector<neost::lr::CheatBank> cheatBanks() {
    std::vector<neost::lr::CheatBank> banks;
    if (!g_s.machine) return banks;
    Bus& bus = g_s.machine->bus;
    banks.push_back({bus.ram.data(), bus.ram.size(), 0});
    if (!bus.ttRam.empty()) banks.push_back({bus.ttRam.data(), bus.ttRam.size(), uint32_t(Bus::kTtRamBase)});
    return banks;
}

// Avant CHAQUE trame émulée, montrée ou non (anticipation, chargement accéléré) : le
// résultat ne dépend que de la liste des triches et de l'état émulé.
void applyCheats(Machine&) {
    if (g_cheats.activeCount()) g_cheats.apply(cheatBanks());
}

// Le TOS n'a pas encore vu ses lecteurs : variable système _nflops ($4A6) encore nulle
// (RAM effacée à la mise sous tension) et 68000 dans la ROM.
// [C] Variables système du TOS : _nflops, mot à $4A6, nombre de lecteurs de disquette,
//     posé par l'initialisation des lecteurs (ST/STE/Mega, TOS 1.0x à 2.06 et EmuTOS qui
//     tient les mêmes adresses). Mesuré dans NeoST le 2026-12-02 : premier moteur à la
//     trame 233 sous TOS 2.06 UK en STE 1 Mo (312 à 4 Mo), 36 sous TOS 1.04, 19 sous
//     EmuTOS. Ne lit que l'état émulé : rejoué à l'identique (anticipation, netplay).
bool bootPhase(Machine& m) {
    if (m.cpu.halted() || m.bus.ram.size() < 0x4A8) return false;
    if (!m.fdc.driveEnabled(0)) return false;  // _nflops peut rester nul sans lecteur A
    if (m.bus.ram[0x4A6] | m.bus.ram[0x4A7]) return false;
    const uint32_t pc = m.cpu.pc() & 0xFFFFFFu;
    // _nflops suffit : le bureau vient après. (Machine::desktopMousePosition, écarté le
    // 2026-12-02 parce que son cache faisait diverger deux reprises du même état, ne
    // dépend plus que de la RAM depuis le 2026-12-03, mais coûte une recherche par trame.)
    return pc >= m.bus.romBase && pc < m.bus.romBase + m.bus.rom.size();
}

// Le TOS attend-il un lecteur vide ? Sans disquette, il essaie quand même d'amorcer A, puis d'y
// lire son bureau : 35 s d'écran blanc avant un programme de C: sous TOS 1.04, 32 s sous TOS 4.04
// (mesuré dans NeoST le 2027-01-01 ; EmuTOS n'attend pas). 68000 dans la ROM : un jeu qui scrute
// lui-même son lecteur en attendant la disquette suivante garde sa vitesse.
bool tosWaitsEmptyDrive(Machine& m) {
    if (!m.fdc.emptyDriveCommandActive()) return false;
    const uint32_t pc = m.cpu.pc() & 0xFFFFFFu;
    return pc >= m.bus.romBase && pc < m.bus.romBase + m.bus.rom.size();
}

// Le TOS n'a encore lancé aucun programme, lecteur A vide. TOS 2.06 et 3.06 laissent alors au disque
// dur le temps de tourner, barre à l'écran : 84 s sur Mega STE, plus de 100 s sur TT, qu'une touche
// abrège (mesuré dans NeoST le 2027-01-01). Un joueur croirait à un plantage.
// [C] En-tête du TOS, mot long à +$28 (os_run, TOS 1.02 et suivants) : adresse du pointeur sur la page de
//     base du processus courant. TOS 1.04, 2.06, 3.06 et 4.04 : sous _membot ($432) jusqu'au dossier AUTO.
// Lecteur A garni : un jeu lancé par son secteur d'amorce laisse aussi ce pointeur au système.
bool tosBeforeFirstProgram(Machine& m) {
    const auto& ram = m.bus.ram;
    const auto& rom = m.bus.rom;
    if (m.cpu.halted() || m.fdc.inserted(0) || rom.size() < 0x2C || ram.size() < 0x4A8) return false;
    const auto be32 = [](const auto& b, std::size_t a) {
        return uint32_t(b[a]) << 24 | uint32_t(b[a + 1]) << 16 | uint32_t(b[a + 2]) << 8 | b[a + 3];
    };
    if ((rom[2] << 8 | rom[3]) < 0x102) return false;
    const uint32_t run = be32(rom, 0x28);
    if (run < 0x800 || run > ram.size() - 4 || be32(ram, run) >= be32(ram, 0x432)) return false;
    const uint32_t pc = m.cpu.pc() & 0xFFFFFFu;
    return pc >= m.bus.romBase && pc < m.bus.romBase + rom.size();
}

// La machine joue-t-elle un son ? Une démo ou un jeu qui charge derrière sa musique la jouerait
// huit fois trop vite, et son animation avec : le chargement accéléré ne raccourcit que les
// attentes muettes. Ne lit que l'état émulé : rejoué à l'identique (anticipation, netplay).
//  · YM : une voie ouverte au mélangeur (R7, bits 0-2 son et 3-5 bruit, actifs bas) et un volume
//    (R8-R10) non nul. En mode enveloppe (bit 4), seules les formes tenues ou répétées comptent :
//    0-7, 9 et 15 finissent à zéro ([B] fiche YM2149, table 4, p. 8) ; ce
//    sont la cloche et le clic de touche du TOS, qui laissent R8 en mode enveloppe.
//  · DMA son du STE et du TT, lecture par le crossbar du Falcon : trame en cours.
bool machineSounds(const Machine& m) {
    if (m.bus.crossbar ? m.bus.crossbar->playing() : m.dmasnd.playing()) return true;
    const auto& r = m.psg.regs_;
    const unsigned shape = r[13] & 15u;
    const bool envelopeHolds = shape >= 8 && shape != 9 && shape != 15;
    for (unsigned v = 0; v < 3; ++v) {
        if (((r[7] >> v) & 9u) == 9u) continue;
        if (r[8 + v] & 0x10 ? envelopeHolds : (r[8 + v] & 0x0F) != 0) return true;
    }
    return false;
}

// Témoins des lecteurs (GET_LED_INTERFACE) : 0 = A, 1 = B, allumé quand le moteur tourne
// et que le lecteur est sélectionné (port A du PSG, bits 1 et 2, actifs bas).
// [F] Ce témoin approxime l'activité. À vérifier sur ST avec une disquette,
// puis à vide, en comparant la diode aux lignes MOTOR et SELECT.
void updateDriveLeds(Machine& m) {
    if (!g_led) return;
    const uint8_t pa = m.psg.portALines();
    const bool motor = m.fdc.motorOn();
    const bool a = motor && !(pa & 0x02) && m.fdc.inserted(0);
    const bool b = motor && (pa & 0x02) && !(pa & 0x04) && m.fdc.inserted(1);
    if (a != g_s.ledOn) { g_led(0, a ? 1 : 0); g_s.ledOn = a; }
    if (b != g_s.ledBOn) { g_led(1, b ? 1 : 0); g_s.ledBOn = b; }
}

}  // namespace

// =============================================================================
//  API libretro
// =============================================================================
RETRO_API unsigned retro_api_version(void) { return RETRO_API_VERSION; }

RETRO_API void retro_set_environment(retro_environment_t cb) {
    g_env = cb;
    bool noGame = true;
    cb(RETRO_ENVIRONMENT_SET_SUPPORT_NO_GAME, &noGame);
    const char* dir = nullptr;
    if (cb(RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY, &dir) && dir) g_systemDir = dir;
    scanTosFiles();
    scanInstalledDisks();
    scanCartridgeFiles();
    lrinput::loadProfiles(systemNeostDir());
    buildOptions(0);
    buildOptions(1);
    unsigned lang = RETRO_LANGUAGE_ENGLISH;
    cb(RETRO_ENVIRONMENT_GET_LANGUAGE, &lang);
    neost::lr::setFrench(lang == RETRO_LANGUAGE_FRENCH);     // messages à l'écran
    unsigned ver = 0;
    static retro_core_options_v2 us, local;
    us.categories = g_categories[0];
    us.definitions = g_defs[0].data();
    local.categories = g_categories[1];
    local.definitions = g_defs[1].data();
    if (cb(RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION, &ver) && ver >= 2) {
        static retro_core_options_v2_intl intl;
        intl.us = &us;
        intl.local = lang == RETRO_LANGUAGE_FRENCH ? &local : nullptr;
        if (!cb(RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2_INTL, &intl))
            cb(RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2, &us);
    } else {
        // Frontend ancien : les mêmes options, à plat (RETRO_ENVIRONMENT_SET_VARIABLES).
        static std::vector<std::string> texts;
        static std::vector<retro_variable> vars;
        texts.clear(); vars.clear();
        for (const auto& d : g_defs[0]) {
            if (!d.key) break;
            std::string t = std::string(d.desc) + "; ";
            std::string first = d.default_value ? d.default_value : "";
            t += first;
            for (int i = 0; d.values[i].value; ++i)
                if (first != d.values[i].value) t += std::string("|") + d.values[i].value;
            texts.push_back(t);
        }
        for (std::size_t i = 0; i < texts.size(); ++i) vars.push_back({g_defs[0][i].key, texts[i].c_str()});
        vars.push_back({nullptr, nullptr});
        cb(RETRO_ENVIRONMENT_SET_VARIABLES, vars.data());
    }
    cb(RETRO_ENVIRONMENT_SET_CONTROLLER_INFO, const_cast<retro_controller_info*>(lrinput::controllerInfo()));
}

RETRO_API void retro_set_video_refresh(retro_video_refresh_t cb) { g_video = cb; }
RETRO_API void retro_set_audio_sample(retro_audio_sample_t cb) { g_audioSample = cb; }
RETRO_API void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb) { g_audioBatch = cb; }
RETRO_API void retro_set_input_poll(retro_input_poll_t cb) { g_inputPoll = cb; }
RETRO_API void retro_set_input_state(retro_input_state_t cb) { g_inputState = cb; }

RETRO_API void retro_init(void) {
    retro_log_callback lc{};
    if (g_env && g_env(RETRO_ENVIRONMENT_GET_LOG_INTERFACE, &lc)) g_log = lc.log;
    neost::log::setSink(coreLogSink, nullptr);   // règle 4 : avant toute Machine
    // Trame d'un seul tenant (cf. loadContent) : aucune Machine du module ne réserve de
    // coroutine (pile de 16 Mio, fil sous Android) qu'elle couperait aussitôt.
    Machine::setFrameFiberDefault(false);
    const char* dir = nullptr;
    if (g_env && g_env(RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY, &dir) && dir) g_saveDir = dir;
    if (g_env && g_systemDir.empty() && g_env(RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY, &dir) && dir) {
        g_systemDir = dir;
        scanTosFiles();
        scanInstalledDisks();
        scanCartridgeFiles();
    }
    retro_led_interface led{};
    if (g_env && g_env(RETRO_ENVIRONMENT_GET_LED_INTERFACE, &led)) g_led = led.set_led_state;
    retro_midi_interface midi{};
    g_midi = g_env && g_env(RETRO_ENVIRONMENT_GET_MIDI_INTERFACE, &midi) ? midi : retro_midi_interface{};
    g_canDupe = false;
    if (g_env) g_env(RETRO_ENVIRONMENT_GET_CAN_DUPE, &g_canDupe);
    if (g_env) {
        static retro_keyboard_callback kb{onKeyboard};
        g_env(RETRO_ENVIRONMENT_SET_KEYBOARD_CALLBACK, &kb);
        registerDiskControl();
    }
    // Osk ne signale que les fronts de l'ensemble de ses propres sources.
    neost::lr::OskHost osk;
    osk.key = [](uint8_t sc, bool down) {
        if (g_s.machine && !g_s.keyHeld[sc] && !g_s.padKeys[sc]) g_s.machine->keyEvent(sc, down);
    };
    osk.info = [] {
        neost::lr::OskInfo i;
        if (!g_s.machine) return i;
        i.machine = machineLabel(g_s.machine->machineType());
        i.tos = tosLabel(g_s.tosPath, g_s.machine->machineType());
        if (!g_s.playlist.empty()) {
            const bool cd = g_s.diskIndex < g_s.playlist.size() && g_s.playlist[g_s.diskIndex].cd;
            if (g_s.ejected || g_s.diskIndex >= g_s.playlist.size())
                i.media = cd ? "CD-ROM: tray open" : g_s.machine->fdc.driveEnabled(0) ? "A: empty" : "A: disconnected";
            else i.media = (cd ? "CD-ROM: " : "A: ") + diskLabel(g_s.diskIndex);
            if (g_s.playlist.size() > 1)
                i.media += " (" + std::to_string(std::min<std::size_t>(g_s.diskIndex + 1, g_s.playlist.size())) + "/" +
                           std::to_string(g_s.playlist.size()) + ")";
            if (!g_s.driveBLabel.empty() && g_s.machine->fdc.inserted(1)) i.media += " · B: " + g_s.driveBLabel;
        } else if (!g_s.content.empty()) i.media = fs::path(g_s.content).filename().string();
        return i;
    };
    osk.mediaMenu = mediaMenu;
    osk.mediaAction = mediaMenuAction;
    osk.performance = [] {
        neost::lr::PerformanceInfo stats;
        stats.enabled = performanceEnabled();
        if (!stats.enabled) return stats;
        const auto& perf = g_s.perf;
        stats.displayed = {perf.displayed.count, perf.displayed.mean(), perf.displayed.peak()};
        stats.hidden = {perf.hidden.count, perf.hidden.mean(), perf.hidden.peak()};
        stats.reset = perf.reset;
        stats.save = perf.save;
        stats.restore = perf.restore;
        return stats;
    };
    neost::lr::oskSetHost(osk);
}

RETRO_API void retro_deinit(void) {
    g_s = Session{};
    neost::log::setSink(nullptr, nullptr);
    g_log = nullptr;
    g_led = nullptr;
    g_midi = {};
}

RETRO_API void retro_get_system_info(retro_system_info* info) {
    std::memset(info, 0, sizeof *info);
    info->library_name = "NeoST";
    info->library_version = NEOST_VERSION_STR;
    info->valid_extensions = "st|msa|dim|stt|stx|ipf|ctr|m3u|m3u8|prg|tos|ttp|app|gtp|stc|cart|hd|vhd|raw|acsi|ahd|scsi|shd|ide|gem|gemdos|iso|cue|zip|zst|7z|gz";
    info->need_fullpath = true;
    // Les archives sont à nous (util/Archive) : RetroArch n'en extrairait qu'un fichier,
    // et les autres disquettes d'un jeu, ou les données d'un programme, seraient perdues.
    info->block_extract = true;
}

RETRO_API void retro_get_system_av_info(retro_system_av_info* info) {
    std::memset(info, 0, sizeof *info);
    if (!g_s.machine) {
        info->geometry = {320, 200, kMaxWidth, kMaxHeight, 1.6f};
        info->timing = {50.0, double(g_s.audioRate)};
        return;
    }
    const Rect r = frameRect(false);
    if (g_s.announcedFc <= 0) {
        // Avant la première annonce, prévoir la cadence que le TOS va établir.
        // Après un changement dans le jeu, garder la cadence annoncée au frontend.
        int64_t fc = g_s.machine->frameCycles();
        neost::TosInfo t;
        if (!machineHas68030(g_s.machine->machineType()) && g_s.machine->mfp.colorMonitor() && firmwareInfo(g_s.tosPath, t))
            fc = effectiveNtsc(t) ? int64_t(263) * 508 : int64_t(313) * 512;
        g_s.announcedFc = fc;
        const auto geometry = geometryFor(r);
        g_s.av.onFrame(geometry.base_width, geometry.base_height, g_s.machine->frameCycles());
    }
    fillAvInfo(info, r);
    if (g_s.announcedFc > 0) info->timing.fps = neost::pacing::cpuHz() / double(g_s.announcedFc);
    g_s.aspect = info->geometry.aspect_ratio;
}

RETRO_API void retro_set_controller_port_device(unsigned port, unsigned device) {
    if (port >= 4 || g_portDevice[port] == device) return;
    // Le clavier change de main (relu ↔ rappels) : ce que l'autre mode tenait est relâché.
    if (port == kKeyboardPort) releaseKeyboard();
    g_portDevice[port] = device;
    lrinput::setPortDevice(port, device);
    if (g_s.machine) lrinput::publishDescriptors(g_env);
}

RETRO_API void retro_reset(void) {
    if (!g_s.machine) return;
    manualReset(optionValue("neost_reset", "cold") == "warm");
}

RETRO_API bool retro_load_game(const retro_game_info* game) {
    g_pixelFormat = RETRO_PIXEL_FORMAT_0RGB1555;   // valeur implicite de l'API
    for (auto fmt : {RETRO_PIXEL_FORMAT_XRGB8888, RETRO_PIXEL_FORMAT_RGB565}) {
        if (g_env(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &fmt)) {
            g_pixelFormat = fmt;
            break;
        }
    }
    setInputDescriptors();
    // La taille d'un état peut croître dans la session : les redémarrages automatiques
    // (checkMissingMemory : 1 → 2 ou 4 Mo ; checkMissingHardware : autre machine), un
    // GEMDOS qui grandit, une disquette plus grande. La borne de retro_serialize_size
    // ne fait que croître (elle n'est remise à zéro qu'ici, au chargement d'un contenu),
    // mais le contrat (libretro.h, retro_serialize_size) veut une taille jamais dépassée
    // dans la session : on le dit, pour que le frontend la relise au lieu de garder un
    // tampon trop court (run-ahead, rewind et netplay s'arrêtaient sans rien dire).
    uint64_t quirks = RETRO_SERIALIZATION_QUIRK_CORE_VARIABLE_SIZE;
    g_env(RETRO_ENVIRONMENT_SET_SERIALIZATION_QUIRKS, &quirks);
    g_s.stateBound = 0;
    g_s.announcedFc = 0;
    g_s.perf = {};
    g_s.stWake = -1;
    g_s.randomWake = false;
    g_s.haltRestarted = false;
    g_s.audioRate = audioRateOption();
    g_s.saveFloppy = optionValue("neost_save_floppy", "disabled") == "enabled";
    g_s.megaSteFpu = optionValue("neost_megaste_fpu", "disabled") == "enabled";
    g_s.driveDoubleSided[0] = optionValue("neost_drive_a_heads", "2") != "1";
    g_s.driveDoubleSided[1] = optionValue("neost_drive_b_heads", "2") != "1";
    g_s.cartridgeOption = optionValue("neost_system_cartridge", "none");
    g_s.oskLayout = optionValue("neost_osk_layout", "auto");
    g_ikbdRom.clear();   // relue pour chaque contenu : le fichier a pu changer
    g_s.ikbdOption = optionValue("neost_ikbd", "simulated");
    g_s.ikbdReal = g_s.ikbdOption == "real";
    g_cheats.reset();
    if (!loadContentOrDrop(game ? game->path : nullptr)) return false;
    if (g_s.machine && g_s.machine->ikbd.hasMcu())
        notify(neost::lr::L("Keyboard: real HD6301 processor", "Clavier : vrai processeur HD6301"), 2000);
    bool achievements = true;  // la RAM invitée est publiée par loadContentOrDrop
    g_env(RETRO_ENVIRONMENT_SET_SUPPORT_ACHIEVEMENTS, &achievements);
    // La borne se fixe ici, sur la machine qui n'a pas encore tourné : prise à la première
    // demande du frontend, elle suivait l'instant (TT, Falcon), et deux joueurs en réseau
    // n'annonçaient pas la même taille.
    retro_serialize_size();
    return true;
}

RETRO_API bool retro_load_game_special(unsigned, const retro_game_info*, size_t) { return false; }

RETRO_API void retro_unload_game(void) {
    g_s.undo = {};
    if (g_led) { g_led(0, 0); g_led(1, 0); }   // témoins éteints avec le contenu
    g_s.ledOn = false;
    g_s.ledBOn = false;
    g_s.machine.reset();
    g_s.publishedRam = nullptr;
    g_s.retiredRam.clear();
    g_s.machineForced = false;
    g_s.ramForced = 0;
    g_s.playlistMachine = g_s.playlistRam = false;
    g_s.crashRecord.clear();
    g_s.restarts = 0;
    g_s.playlist.clear();
    g_s.loaded = false;
    g_cheats.reset();   // les triches d'un jeu n'écrivent pas dans le suivant
    g_ttNvramValid = g_ttNvramPending = false;   // la NVRAM d'un contenu ne passe pas au suivant
}

RETRO_API unsigned retro_get_region(void) {
    return g_s.machine && g_s.machine->frameCycles() < 150000 ? RETRO_REGION_NTSC : RETRO_REGION_PAL;
}

RETRO_API void retro_run(void) {
    if (!g_s.machine) return;
    bool updated = false;
    if (g_env(RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE, &updated) && updated) readRuntimeOptions();
    const bool measure = performanceEnabled();
    const auto started = measure ? PerfClock::now() : PerfClock::time_point{};
    Machine& m = *g_s.machine;
    if (g_ttNvramPending && hasBatteryNvram(m)) { ttNvramToMachine(m); g_ttNvramPending = false; }
    applyInput();
    // Aide ouverte avec l'option de pause : rien d'émulé, l'image précédente sous l'aide.
    // L'état du clavier virtuel est dans l'état sérialisé : la pause se rejoue aussi.
    // Triches non appliquées pendant la pause : la machine est figée, aucune trame ne
    // s'exécute, et la RAM montrée reste celle de la dernière trame émulée ; la triche
    // reprend à la trame suivante (elle s'applique avant chaque trame émulée, pas par trame
    // de l'hôte).
    if (neost::lr::oskPaused()) { presentPaused(); return; }
    // Règle 2 : une fois les entrées posées, l'IPL une fois, puis la trame.
    m.cpu.updateIpl();
    const uint32_t haltDeadline = g_opt.haltResetSeconds && (g_opt.haltResetRepeat || !g_s.haltRestarted)
        ? uint32_t(g_opt.haltResetSeconds * neost::pacing::cpuHzInt()) : 0;
    bool restartHalted = false;
    bool hurried = false;   // des trames de plus dans cette trame de l'hôte
    auto runFrame = [&] {
        const bool alreadyHalted = haltDeadline && m.cpu.halted();
        const int64_t frameStart = m.sched.now();
        applyCheats(m);
        m.runFrame();
        g_s.soundHold = machineSounds(m) ? kSoundHoldFrames : uint8_t(g_s.soundHold - (g_s.soundHold != 0));
        if (alreadyHalted && m.cpu.halted()) {
            // Seules les trames entièrement passées à l'arrêt comptent.
            g_s.haltCycles = uint32_t(std::min<uint64_t>(haltDeadline,
                uint64_t(g_s.haltCycles) + uint64_t(m.sched.now() - frameStart)));
            restartHalted = g_s.haltCycles >= haltDeadline;
        } else {
            g_s.haltCycles = 0;
        }
    };
    runFrame();
    // Démarrage accéléré : même principe que le chargement accéléré ci-dessous, tant que le
    // TOS n'a pas encore vu ses lecteurs (bootPhase) ou attend un lecteur vide ou le disque
    // dur (tosWaitsEmptyDrive, tosBeforeFirstProgram), lus dans l'état émulé seul.
    if (neost::lr::g_player.fastBoot && !g_s.inputHeld) {
        for (int i = 1; i < neost::lr::g_player.fastSpeed && !restartHalted
                        && (bootPhase(m) || (!g_s.soundHold && (tosWaitsEmptyDrive(m) || tosBeforeFirstProgram(m)))); ++i) {
            drainAudio();
            runFrame();
            hurried = true;
        }
    }
    // Disquette en cours de lecture : des trames de plus, son drainé, image de la dernière
    // seule. Le nombre de trames dépend de l'état émulé et des entrées, donc se rejoue à
    // l'identique (anticipation, jeu en réseau).
    //  · Une COMMANDE en cours, pas le moteur : lecteur vide, le moteur ne s'arrête
    //    jamais (pas d'impulsion d'index), et tout tournait huit fois trop vite.
    //  · Aucune entrée tenue : une touche tenue une trame de l'hôte le serait huit
    //    trames de l'Atari, et le TOS la répéterait.
    //  · Aucun son depuis une seconde (machineSounds).
    if (g_opt.fastFloppy && !g_s.inputHeld) {
        for (int i = 1; i < neost::lr::g_player.fastSpeed && !restartHalted && !g_s.soundHold && m.fdc.floppyCommandActive(); ++i) {
            drainAudio();
            runFrame();
            hurried = true;
        }
    }
    // Redémarrée sur une autre machine : une trame de la nouvelle avant de montrer quoi
    // que ce soit (son tampon d'image n'existe qu'après sa première trame).
    char haltAddress[10]{};
    if (checkMissingHardware() || (g_s.machine && checkMissingMemory()) || (g_s.machine && checkBootFailed())) {
        g_s.machine->cpu.updateIpl();
        g_s.machine->runFrame();
    } else if (restartHalted && g_s.machine) {
        std::snprintf(haltAddress, sizeof haltAddress, "$%06X", unsigned(g_s.machine->cpu.pc()));
        g_s.haltRestarted = true;
        resetAtari(false);
        g_s.machine->cpu.updateIpl();
        g_s.machine->runFrame();
    }
    if (!g_s.machine) { if (g_canDupe) g_video(nullptr, 320, 200, 0); return; }
    int av = 3;
    const bool known = g_env(RETRO_ENVIRONMENT_GET_AUDIO_VIDEO_ENABLE, &av);
    const bool shown = !known || (av & 1);
    const bool heard = !known || (av & 2);
    if (shown && haltAddress[0])
        notify(neost::lr::L("Restarted after CPU halt at ", "Redémarrage après arrêt CPU à ") + haltAddress,
               4000, RETRO_LOG_WARN);
    // Bruits du lecteur : seulement pour une trame entendue (l'exécution anticipée rejoue
    // les trames cachées sans les faire sonner deux fois). Lecteur vide : silence, choix
    // d'agrément — le vrai moteur, lui, tourne faute d'impulsion d'index.
    if (heard && g_opt.driveSound) {
        Machine& mm = *g_s.machine;
        if (hurried) g_s.drive.hurry();
        for (FdcSound e : g_s.fdcEvents) g_s.drive.onEvent(e);
        g_s.drive.setMotor(mm.fdc.motorOn() && (mm.fdc.inserted(0) || mm.fdc.inserted(1)));
    }
    g_s.fdcEvents.clear();
    presentMidi(heard);
    presentVideo(shown);
    presentAudio(heard);
    updateDriveLeds(*g_s.machine);
    if (hasBatteryNvram(*g_s.machine) && !g_ttNvramPending) ttNvramFromMachine(*g_s.machine);
    // Seconde instance : ses écritures sur C: ne survivent pas à sa trame (cf. secondaryMark).
    if (g_s.secondaryMark && g_s.machine->gemdos.hostJournalRollback(g_s.secondaryMark))
        g_s.machine->gemdos.hostJournalSettle(true);
    if (measure) (shown ? g_s.perf.displayed : g_s.perf.hidden)
        .add(std::chrono::duration_cast<Microseconds>(PerfClock::now() - started).count());
}

// --- États (règle 3) -----------------------------------------------------------------
constexpr std::size_t kAcsiOverlayReserve = 4u << 20;
// Le FDC mémorise le support monté. Libretro distingue aussi le tiroir ouvert
// avec une sélection en attente du tiroir fermé sans disque. Ces 12 octets en
// fin de tampon sont dans le remplissage que les lecteurs NSTM ignorent.
constexpr char kTrayTag[] = "LRTRAY1";
constexpr std::size_t kTrayBytes = sizeof(kTrayTag) + sizeof(uint32_t);
// La fraction d'échantillon détermine la taille du prochain bloc et donc l'état
// du synthétiseur. Le bloc précède le tiroir pour que les anciens lecteurs le retrouvent.
constexpr char kPacerTag[] = "LRPACE1";
constexpr std::size_t kPacerBytes = sizeof(kPacerTag) + sizeof(double);
// Entrées (InputMap : échange des ports, boutons de la trame précédente, compteurs du tir
// automatique), avant le bloc de la fraction d'échantillon : rejouées à l'identique sous
// anticipation, retour arrière et netplay. Un ancien état sans ce bloc les remet à zéro.
constexpr std::size_t kInputBytes = lrinput::kStateBytes;
// Le clavier virtuel et l'aide (Osk.hpp, « Pourquoi l'état est sérialisé ») : un bloc
// « LROSK2 » de 32 octets juste avant la fraction d'échantillon. Les lecteurs plus
// anciens, qui ne cherchent que le tiroir et la fraction en fin de tampon, l'ignorent.
constexpr std::size_t kOskBytes = neost::lr::kOskStateBytes;
// Ce que l'adaptateur sait de l'hôte et qu'InputMap ne tient pas : touches du clavier
// relu (port 3), boutons et fraction de la souris, pointeur absolu (toucher : file
// d'actions, appui en cours, dernière position) et compteurs du repli de TOS. Les
// entrées ne passent à la Machine que par leurs FRONTS, et le pointeur décide des
// trames accélérées (g_s.inputHeld) : sans ce bloc, une reprise d'état (retour en
// arrière du netplay, anticipation) rejouait la trame avec ce qu'avait laissé la
// DERNIÈRE trame jouée — un appui perdu ou doublé, un nombre de trames accélérées
// différent, et les deux joueurs divergeaient (tools/libretro_fuzz.py, étape rollback).
// Il porte aussi le relevé de la mémoire automatique ($380-$3CF, cf. checkMissingMemory) :
// hors état, une reprise le vidait, et le plantage rejoué n'était plus vu (pas de
// redémarrage à 2 Mo sous anticipation).
// « LRHOST1 » de taille fixe, avant le bloc d'InputMap ; un ancien état sans lui repart
// de rien de tenu.
constexpr char kHostTag[] = "LRHOST1";
constexpr std::size_t kCrashRecordBytes = 0x3D0 - 0x380;
constexpr std::size_t kHostPayload = 128 / 8 + 4 + 2 * sizeof(double) + 4 * 4 + 4 + kPointerQueueMax * 12
                                     + 8 + kCrashRecordBytes;
constexpr std::size_t kHostBytes = sizeof(kHostTag) + kHostPayload;
// Placé avant LRHOST1, pour conserver les offsets lus par les versions antérieures.
constexpr char kDriveBTag[] = "LRB2";
constexpr char kLegacyDriveBTag[] = "LRB1";
constexpr std::size_t kDriveBBytes = sizeof(kDriveBTag) + 1 + 4;
constexpr uint8_t kDriveAWiringMask = 0x18;
// Le câblage A est neuf. Les anciens états correspondent à A branché, B au choix.
uint8_t driveAWiring(const Fdc& fdc) {
    return fdc.driveEnabled(0) ? 0 : fdc.driveEnabled(1) ? 0x08 : kDriveAWiringMask;
}

void put32le(uint8_t* p, uint32_t v) { for (int i = 0; i < 4; ++i) p[i] = uint8_t(v >> (8 * i)); }
uint32_t get32le(const uint8_t* p) { return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24; }

void writeHostBlock(uint8_t* p) {
    std::memset(p, 0, kHostBytes);
    std::memcpy(p, kHostTag, sizeof(kHostTag));
    p += sizeof(kHostTag);
    for (std::size_t i = 0; i < 128 / 8; ++i) {
        uint8_t b = 0;
        // Touches que le ST tient : clavier relu (port 3) ou rappel de l'hôte, celles-ci
        // relâchées à la reprise si l'hôte ne les tient plus (resyncKeyboard).
        for (std::size_t k = 0; k < 8; ++k) b = uint8_t(b | (g_s.keyHeld[i * 8 + k] ? 1u << k : 0u));
        *p++ = b;
    }
    p[0] = g_s.mouseL;
    p[1] = g_s.mouseR;
    p[2] = g_s.pointerHeld;
    p[3] = g_s.pointerSkip;
    p += 4;
    std::memcpy(p, &g_s.mouseFracX, sizeof(double));
    std::memcpy(p + sizeof(double), &g_s.mouseFracY, sizeof(double));
    p += 2 * sizeof(double);
    put32le(p, uint32_t(g_s.pointerX));
    put32le(p + 4, uint32_t(g_s.pointerY));
    put32le(p + 8, uint32_t(std::min<int64_t>(g_s.framesSinceLoad, INT32_MAX)));
    put32le(p + 12, uint32_t(g_s.desktopSeen));
    p += 16;
    const std::size_t n = std::min(g_s.pointerQueue.size(), kPointerQueueMax);
    put32le(p, uint32_t(n));
    p += 4;
    for (std::size_t i = 0; i < n; ++i, p += 12) {
        put32le(p, uint32_t(g_s.pointerQueue[i].x));
        put32le(p + 4, uint32_t(g_s.pointerQueue[i].y));
        p[8] = g_s.pointerQueue[i].left;
    }
    p += (kPointerQueueMax - n) * 12;
    const bool rec = g_s.crashRecord.size() == kCrashRecordBytes;
    p[0] = rec;
    p[1] = g_s.soundHold;   // octet nul, ignoré, dans les versions d'avant
    put32le(p + 4, g_s.voidAddr);
    if (rec) std::memcpy(p + 8, g_s.crashRecord.data(), kCrashRecordBytes);
}

void readHostBlock(const uint8_t* p) {
    const bool have = p && std::memcmp(p, kHostTag, sizeof(kHostTag)) == 0;
    std::array<bool, 128> keys{};
    g_s.mouseL = g_s.mouseR = g_s.pointerHeld = g_s.pointerSkip = false;
    g_s.mouseFracX = g_s.mouseFracY = 0;
    g_s.pointerQueue.clear();
    // Rien de la session ne reste : deux sessions qui reprennent le même ancien état
    // écrivent ensuite le même (le netplay compare les états des joueurs).
    g_s.pointerX = g_s.pointerY = 0;
    g_s.framesSinceLoad = 0;
    g_s.desktopSeen = 0;
    g_s.crashRecord.clear();
    g_s.voidAddr = 0;
    g_s.soundHold = 0;
    if (!have) {
        if (polledKeyboard()) g_s.keyHeld = keys;
        else resyncKeyboard(keys);
        return;   // ancien état : rien de tenu, comme au chargement du contenu
    }
    p += sizeof(kHostTag);
    for (std::size_t i = 0; i < 128 / 8; ++i)
        for (std::size_t k = 0; k < 8; ++k) keys[i * 8 + k] = (p[i] >> k) & 1u;
    p += 128 / 8;
    if (polledKeyboard()) g_s.keyHeld = keys;
    else resyncKeyboard(keys);
    g_s.mouseL = p[0] != 0;
    g_s.mouseR = p[1] != 0;
    g_s.pointerHeld = p[2] != 0;
    g_s.pointerSkip = p[3] != 0;
    p += 4;
    double fx, fy;
    std::memcpy(&fx, p, sizeof(double));
    std::memcpy(&fy, p + sizeof(double), sizeof(double));
    p += 2 * sizeof(double);
    g_s.mouseFracX = std::isfinite(fx) && std::fabs(fx) < 1.0 ? fx : 0;   // état forgé : fraction bornée
    g_s.mouseFracY = std::isfinite(fy) && std::fabs(fy) < 1.0 ? fy : 0;
    g_s.pointerX = int32_t(get32le(p));
    g_s.pointerY = int32_t(get32le(p + 4));
    g_s.framesSinceLoad = int32_t(get32le(p + 8));
    g_s.desktopSeen = int32_t(get32le(p + 12));
    p += 16;
    const std::size_t n = std::min<std::size_t>(get32le(p), kPointerQueueMax);
    p += 4;
    for (std::size_t i = 0; i < n; ++i, p += 12)
        g_s.pointerQueue.push_back({int32_t(get32le(p)), int32_t(get32le(p + 4)), p[8] != 0});
    p += (kPointerQueueMax - n) * 12;
    g_s.voidAddr = get32le(p + 4);
    g_s.soundHold = std::min(p[1], kSoundHoldFrames);
    if (p[0]) g_s.crashRecord.assign(p + 8, p + 8 + kCrashRecordBytes);
}

void restoreTray(int drive, unsigned selected, bool open) {
    const unsigned count = emptyTrayIndex();
    selected = std::min(selected, count);
    if (!diskFits(selected, drive)) selected = count;
    auto& index = trayIndex(drive);
    auto& ejected = trayOpen(drive);
    // Disque compact choisi : il est dans le lecteur de CD-ROM (identité vérifiée par l'état).
    if (selected < count && g_s.playlist[selected].cd) {
        index = selected;
        ejected = open;
        return;
    }
    const std::string& mounted = g_s.machine->fdc.mountedPath(drive);
    if (mounted.empty()) {
        ejected = open;
        index = open ? selected : count;
        return;
    }
    ejected = false;
    auto matches = [&](Disk& d) {
        if (d.mountedPath == mounted || d.path == mounted) return true;
        // État d'un autre poste : la disquette peut n'avoir jamais été montée
        // dans cette session. Deux originaux de même nom ont des copies distinctes.
        if (!d.mountedPath.empty() || g_saveDir.empty() || !insideSaveDir(mounted)) return false;
        const std::string file = floppyFile(d);
        if (file.empty() || fs::path(file).filename() != fs::path(mounted).filename()) return false;
        if (file != mounted) {
            const auto key = fileImageKey(file);
            if (key.empty() || neostSaveDir() / "disks" / key / fs::path(file).filename() != fs::path(mounted))
                return false;
        }
        d.mountedPath = mounted;
        return true;
    };
    if (selected < count && matches(g_s.playlist[selected])) {
        index = selected;
        return;
    }
    const auto disk = std::find_if(g_s.playlist.begin(), g_s.playlist.end(), matches);
    index = unsigned(disk - g_s.playlist.begin());
    if (disk == g_s.playlist.end()) {
        if (trayIndex(1 - drive) == count) ++trayIndex(1 - drive);
        g_s.playlist.push_back(Disk{mounted, {}, mounted});
    }
}

constexpr std::size_t kFrontendStateBytes = kDriveBBytes + kHostBytes + kInputBytes + kOskBytes + kPacerBytes + kTrayBytes;
// Placé avant tous les blocs historiques afin de garder leurs offsets.
constexpr char kAudioTag[] = "LRAUD1";
constexpr std::size_t kAudioBytes = sizeof(kAudioTag) + 7 * sizeof(uint32_t);
constexpr std::size_t kAudioOffset = kFrontendStateBytes + kAudioBytes;
constexpr char kHaltTag[] = "LRHALT1";
constexpr std::size_t kAdapterBytes = kAudioOffset + sizeof(kHaltTag) + sizeof(uint32_t) + 1;

void writeAudioFilter(uint8_t* out) {
    const auto& f = g_s.filter;
    std::memset(out, 0, kAudioBytes);
    if (!f.lowHz && !f.highHz) return;
    std::memcpy(out, kAudioTag, sizeof(kAudioTag));
    out += sizeof(kAudioTag);
    put32le(out, g_s.audioRate);
    put32le(out + 4, f.lowHz);
    put32le(out + 8, f.highHz);
    out += 12;
    for (float sample : {f.low[0], f.low[1], f.dc[0], f.dc[1]}) {
        uint32_t bits;
        std::memcpy(&bits, &sample, sizeof(bits));
        put32le(out, bits);
        out += 4;
    }
}

void restoreAudioFilter(const uint8_t* in) {
    g_s.filter = {};
    if (!in || std::memcmp(in, kAudioTag, sizeof(kAudioTag)) != 0) return;
    in += sizeof(kAudioTag);
    if (get32le(in) != g_s.audioRate || get32le(in + 4) != g_opt.lowPass || get32le(in + 8) != g_opt.highPass)
        return;
    Session::OutputFilter f{g_opt.lowPass, g_opt.highPass};
    in += 12;
    for (float* sample : {&f.low[0], &f.low[1], &f.dc[0], &f.dc[1]}) {
        const uint32_t bits = get32le(in);
        std::memcpy(sample, &bits, sizeof(bits));
        if (!std::isfinite(*sample) || std::abs(*sample) > 16.f) return;
        in += 4;
    }
    g_s.filter = f;
}

void restoreDiskControl(const uint8_t* data, std::size_t size) {
    unsigned selected = UINT32_MAX;
    bool open = true;   // un ancien état sans support ne précise pas la position du tiroir
    if (size >= kTrayBytes) {
        const uint8_t* tail = data + size - kTrayBytes;
        if (std::memcmp(tail, kTrayTag, sizeof(kTrayTag) - 1) == 0) {
            open = tail[sizeof(kTrayTag) - 1] != 0;
            uint32_t index;
            std::memcpy(&index, tail + sizeof(kTrayTag), sizeof(index));
            selected = index;
        }
    }
    restoreTray(0, selected, open);
    unsigned selectedB = UINT32_MAX;
    bool openB = true;
    g_s.diskControlOptionB = optionValue("neost_disk_control_drive", "a") == "b";
    g_s.diskControlOverride = -1;
    if (size >= kFrontendStateBytes) {
        const uint8_t* b = data + size - kFrontendStateBytes;
        const bool current = std::memcmp(b, kDriveBTag, sizeof(kDriveBTag)) == 0;
        if (current || std::memcmp(b, kLegacyDriveBTag, sizeof(kLegacyDriveBTag)) == 0) {
            const uint8_t flags = b[sizeof(kDriveBTag)];
            openB = (flags & 1) != 0;
            if (current && (flags & 2)) g_s.diskControlOverride = (flags & 4) != 0;
            selectedB = get32le(b + sizeof(kDriveBTag) + 1);
        }
    }
    restoreTray(1, selectedB, openB);
    g_s.driveBLabel = g_s.ejectedB ? std::string() : diskLabel(g_s.diskIndexB);
}

// Le journal GEMDOS (GemdosHd::setHostJournal) : chaque état produit est associé au point
// du journal de son instant, par son identité (CRC inscrits). Un état d'une autre session
// ou d'une autre instance n'y est pas : ses fichiers restent tels quels, comme avant.
constexpr std::size_t kJournalStatesMax = 1u << 16;

void rememberJournalMark(const uint8_t* state, std::size_t size) {
    uint64_t id = 0;
    const uint64_t mark = g_s.machine->gemdos.hostJournalMark();
    if (!mark || !Machine::stateWithMediaIdentity(state, size, id)) return;
    if (g_s.journalMarks.insert_or_assign(id, mark).second) g_s.journalOrder.push_back(id);
    while (g_s.journalOrder.size() > kJournalStatesMax) {
        g_s.journalMarks.erase(g_s.journalOrder.front());
        g_s.journalOrder.pop_front();
    }
}

RETRO_API size_t retro_serialize_size(void) {
    if (!g_s.machine) return 0;
    if (const std::size_t stateBytes = g_s.machine->measureStateWithMedia()) {
        // Borne FIXE pour la session : la taille d'un premier état plus une marge (GEMDOS
        // grandit au boot, une disquette plus grande peut être insérée). Relevée seulement
        // quand un état ne tient plus. Mesuré dans RetroArch 1.22.2 le 2026-12-03 : le retour
        // arrière prend la taille au chargement et n'enregistre plus rien si elle grandit ;
        // une marge reprise à chaque appel sur l'état du moment le tuait dès le boot.
        // Avec un disque dur, la place du calque d'écriture : 4 Mo de secteurs écrits,
        // large pour des sauvegardes de jeu ; au-delà, l'état ne tient plus (dit une fois).
        const bool hardDisk = g_s.machine->fdc.acsiAnyImage() || g_s.machine->bus.ttScsi.disks().anyImage()
                              || g_s.machine->ide.disks().anyImage();
        std::size_t need = stateBytes + kAdapterBytes;
        // Falcon : l'image du VIDEL est dans l'état (Videl::serialize) et sa taille suit le
        // mode vidéo ; un programme qui passe de 640×480 à un mode RGB avec bordures la fait
        // grandir. La borne réserve donc l'image la plus grande que le VIDEL présente.
        if (g_s.machine->machineType() == MachineType::Falcon) {
            Videl& v = g_s.machine->bus.videl();
            const std::size_t shown = std::size_t(v.pictureWidth()) * std::size_t(v.pictureHeight());
            const std::size_t now = shown <= Videl::kMaxStatePicture ? shown * 4 : 0;
            const std::size_t most = Videl::kMaxStatePicture * 4;
            if (most > now) need += most - now;
            // Paires du DAC en attente de rendu (Crossbar::serialize) : vides quand l'audio
            // est lu à chaque trame, jusqu'à l'anneau entier sinon (anticipation, avance
            // rapide sans son). Réservé d'emblée : la borne ne doit pas grandir.
            need += Crossbar::kDacStateMaxBytes - g_s.machine->xbar.pendingDac().size() * 12;
        }
        // TT : l'image présentée est dans l'état (Shifter::serializeTtVideo), vide au chargement.
        // Réserver la plus grande du moniteur choisi : 1280 × 960 en monochrome, 640 × 480 en couleur.
        if (g_s.machine->machineType() == MachineType::Tt) {
            const std::size_t now = g_s.machine->shifter.ttStateImageBytes();
            const std::size_t most = (g_s.machine->mfp.colorMonitor() ? 640u * 480u : 1280u * 960u) * 4u;
            if (most > now) need += most - now;
        }
        if (need > g_s.stateBound) g_s.stateBound = need + 1024u * 1024u + (hardDisk ? kAcsiOverlayReserve : 0);
    }
    return g_s.stateBound;
}

RETRO_API bool retro_serialize(void* data, size_t size) {
    constexpr auto hostBytes = kAdapterBytes;
    if (!g_s.machine || !data || size <= hostBytes) return false;
    const MeasureCall measure(g_s.perf.save);
    if (g_s.secondary) {             // l'instance produit des états : elle est la principale
        g_s.secondary = false;
        applyLiveOptions();
    }
    // Anticipation à une instance : l'état ne quitte pas la session, la base du disque dur
    // (ce que les sessions d'avant y ont installé) n'y est que nommée. Ailleurs (retour
    // arrière, emplacements, netplay) elle suit, copiée droit dans le tampon du frontend.
    unsigned ctx = RETRO_SAVESTATE_CONTEXT_UNKNOWN;
    const bool local = g_env(RETRO_ENVIRONMENT_GET_SAVESTATE_CONTEXT, &ctx)
                       && ctx == RETRO_SAVESTATE_CONTEXT_RUNAHEAD_SAME_INSTANCE;
    auto* bytes = static_cast<uint8_t*>(data);
    const auto bases = local ? Machine::StateBases::Reference : Machine::StateBases::Inline;
    const std::size_t total = g_s.machine->saveStateWithMedia(bytes, size - hostBytes, bases);
    if (!total) {
        if (g_s.machine->fdc.acsiOverlayBytes() + g_s.machine->bus.ttScsi.overlayBytes()
                + g_s.machine->ide.disks().overlayBytes() > kAcsiOverlayReserve && !g_s.overlayFullSaid) {
            g_s.overlayFullSaid = true;
            notify("Too much written to the hard disk for save states; close the content to keep the writes",
                   8000, RETRO_LOG_WARN);
        }
        return false;
    }
    auto* tail = bytes + size - kTrayBytes;
    auto* pacer = tail - kPacerBytes;
    // Remplissage déterministe, inutile à un état qu'on ne compare ni n'écrit.
    if (!local) std::memset(bytes + total, 0, size - total - hostBytes);
    auto* halt = bytes + size - kAdapterBytes;
    std::memcpy(halt, kHaltTag, sizeof(kHaltTag));
    put32le(halt + sizeof(kHaltTag), g_s.haltCycles);
    halt[sizeof(kHaltTag) + sizeof(uint32_t)] = g_s.haltRestarted;
    writeAudioFilter(bytes + size - kAudioOffset);
    neost::lr::oskSave(pacer - kOskBytes);
    lrinput::saveState(pacer - kOskBytes - kInputBytes, g_s.padKeys);
    writeHostBlock(pacer - kOskBytes - kInputBytes - kHostBytes);
    auto* b = bytes + size - kFrontendStateBytes;
    std::memcpy(b, kDriveBTag, sizeof(kDriveBTag));
    b[sizeof(kDriveBTag)] = uint8_t(g_s.ejectedB) | (g_s.diskControlOverride < 0 ? 0 : g_s.diskControlOverride ? 6 : 2)
        | driveAWiring(g_s.machine->fdc);
    put32le(b + sizeof(kDriveBTag) + 1, g_s.diskIndexB < diskCount() ? g_s.diskIndexB : UINT32_MAX);
    const double carry = g_s.pacer.carry();
    std::memcpy(pacer, kPacerTag, sizeof(kPacerTag));
    std::memcpy(pacer + sizeof(kPacerTag), &carry, sizeof(carry));
    std::memcpy(tail, kTrayTag, sizeof(kTrayTag) - 1);
    tail[sizeof(kTrayTag) - 1] = g_s.ejected;
    const uint32_t index = g_s.diskIndex < diskCount() ? g_s.diskIndex : UINT32_MAX;
    std::memcpy(tail + sizeof(kTrayTag), &index, sizeof(index));
    g_s.serializedOnce = true;
    g_s.secondaryMark = 0;
    rememberJournalMark(bytes, total);
    return true;
}

// État pris avec un autre disque compact de la liste (Disc Control) : l'identité du support
// est vérifiée par l'état (CdRom::serializeIdentity), qui refuse un autre disque. Chaque
// disque compact de la liste est essayé ; sans succès, le disque d'avant revient.
bool loadWithListedCd(const uint8_t* raw, std::size_t size) {
    // undoRestartFor détruit la Machine quand le contenu d'avant ne se recharge plus
    // (archive devenue illisible, options changées) : retro_unserialize arrivait ici avec
    // un pointeur nul.
    if (!g_s.machine) return false;
    Machine& m = *g_s.machine;
    const CdRom* cd = g_s.cdIde >= 0 ? &m.ide.cdRom(g_s.cdIde)
                    : m.bus.ttScsi.cdRomId() >= 0 ? &m.bus.ttScsi.cdRom() : nullptr;
    if (!cd) return false;
    const std::string before = cd->path();
    bool tried = false;
    for (const Disk& d : g_s.playlist) {
        if (!d.cd || d.path == before || !changeCd(d.path, true)) continue;
        tried = true;
        if (m.loadStateWithMedia(raw, size)) return true;
    }
    if (!before.empty() && changeCd({}, true)) {
        tried = true;
        if (m.loadStateWithMedia(raw, size)) return true;
    }
    if (tried) changeCd(before, true);
    return false;
}

bool loadWithSavedWakeState(const uint8_t* data, std::size_t size) {
    if (!g_s.randomWake || !g_s.machine || !machineHasWakeState(g_s.machine->machineType())) return false;
    Machine& m = *g_s.machine;
    const int before = m.shifter.wakestate();
    int wake;
    uint8_t machine;
    uint32_t ram, rom;
    uint16_t tos;
    if (!Machine::stateWithMediaConfig(data, size, machine, ram, tos, rom, &wake) || wake == before
        || machine != uint8_t(m.machineType()) || ram != m.bus.ram.size() || tos != m.bus.tosVersion
        || rom != m.romFingerprint()) return false;
    m.shifter.setWakeState(wake);
    if (m.loadStateWithMedia(data, size)) {
        g_s.stWake = wake;
        return true;
    }
    m.shifter.setWakeState(before);
    return false;
}

// État refusé parce qu'il vient d'une autre machine, d'une autre taille de RAM ou d'une autre ROM de TOS (EmuTOS intégré français de la
// 0.7.8, autre pays installé…) : RetroArch ne dit que « échec ». Le dire au joueur, avec le
// fichier installé qui le relirait s'il y en a un — l'option TOS le choisit. Seulement
// pour une reprise demandée par le joueur : ni anticipation ni netplay.
void explainForeignRom(const uint8_t* data, std::size_t size) {
    unsigned ctx = RETRO_SAVESTATE_CONTEXT_NORMAL;
    if (g_env(RETRO_ENVIRONMENT_GET_SAVESTATE_CONTEXT, &ctx) && ctx != RETRO_SAVESTATE_CONTEXT_NORMAL) return;
    uint8_t mt;
    uint32_t ram, rom;
    uint16_t tos;
    if (!Machine::stateWithMediaConfig(data, size, mt, ram, tos, rom)) return;
    const Machine& cur = *g_s.machine;
    const bool otherMachine = mt != uint8_t(cur.machineType()) && mt <= uint8_t(MachineType::Falcon);
    if (otherMachine || ram != cur.bus.ram.size()) {
        std::string need = otherMachine ? machineLabel(MachineType(mt)) : "";
        if (ram != cur.bus.ram.size()) need += (need.empty() ? "" : ", ") + std::to_string(ram >> 10) + neost::lr::L(" KB", " Ko");
        notify(neost::lr::L("State refused: it needs ", "État refusé : il demande ") + need +
                   neost::lr::L(" (Machine and Memory options)", " (options Machine et Mémoire)"), 6000, RETRO_LOG_WARN);
        return;
    }
    if (rom == cur.romFingerprint()) return;
    std::string match;
    for (const auto& f : g_tosFiles) {
        std::vector<uint8_t> image;
        if (!readFile(firmwarePath(f), image)) continue;
        // Même empreinte que Machine::romFingerprint (192 Ko décodés en $FC0000 au plus).
        if (neost::crc32(image.data(), image.size()) == rom
            || (image.size() > 0x30000u && neost::crc32(image.data(), 0x30000u) == rom)) {
            match = f == "system:tos.img" ? "system/tos.img" : f;
            break;
        }
    }
    notify(match.empty()
        ? neost::lr::L("State refused: it was saved with another TOS ROM",
                       "État refusé : il a été pris avec une autre ROM de TOS")
        : neost::lr::L("State saved with ", "État pris avec ") + match +
              neost::lr::L(": choose it in the TOS option", " : le choisir dans l'option TOS"),
        6000, RETRO_LOG_WARN);
}

// Empreinte d'une copie privée de dossier (« …/programs/img-<16 chiffres>/<nom> », cf.
// privateFolder), vide pour un autre chemin. Les deux formes de séparateur : l'état peut
// venir d'un autre système.
std::string privateFolderKey(const std::string& path) {
    std::vector<std::string> parts;
    std::string part;
    for (char ch : path + "/") {
        if (ch != '/' && ch != '\\') { part += ch; continue; }
        if (!part.empty()) parts.push_back(std::move(part));
        part.clear();
    }
    for (std::size_t i = parts.size(); i-- > 0;) {
        const std::string& k = parts[i];
        if (i >= 1 && parts[i - 1] == "programs" && i + 1 < parts.size() && k.size() == 20 && k.compare(0, 4, "img-") == 0
            && k.find_first_not_of("0123456789abcdef", 4) == std::string::npos)
            return k;
    }
    return {};
}

// État repris sur un C: déplacé (GemdosHd::stateRebase) : deux copies privées d'empreintes
// différentes n'ont pas le même contenu (autre version du dossier, un autre joueur qui a
// d'autres fichiers). L'état se reprend, mais les fichiers hors de l'état diffèrent : en
// netplay, les deux machines divergeront dès que le programme les lit. Le dire une fois.
void noteOtherFolder(bool netplay) {
    for (const auto& [from, to] : g_s.machine->gemdos.stateRebase()) {
        const std::string was = privateFolderKey(from), now = privateFolderKey(to);
        if (was.empty() || now.empty() || was == now || g_s.folderNotified == from) continue;
        g_s.folderNotified = from;
        logf(RETRO_LOG_WARN, "state taken with another copy of C: (%s, here %s)\n", from.c_str(), to.c_str());
        notify(netplay ? neost::lr::L("Netplay: this C: folder differs from the host's; the game may desync",
                                      "Netplay : ce dossier C: diffère de celui de l'hôte ; le jeu peut diverger")
                       : neost::lr::L("State saved with other files in C: (folder changed); they stay as they are",
                                      "État pris avec d'autres fichiers dans C: (dossier modifié) ; ils restent tels quels"),
               8000, RETRO_LOG_WARN);
    }
}

RETRO_API bool retro_unserialize(const void* data, size_t size) {
    if (!g_s.machine || !data) return false;
    const MeasureCall measure(g_s.perf.restore);
    const auto* raw = static_cast<const uint8_t*>(data);
    uint8_t wiring = 0;
    if (size >= kFrontendStateBytes) {
        const auto* b = raw + size - kFrontendStateBytes;
        if (std::memcmp(b, kDriveBTag, sizeof(kDriveBTag)) == 0)
            wiring = b[sizeof(kDriveBTag)] & kDriveAWiringMask;
    }
    if (wiring != driveAWiring(g_s.machine->fdc)) {
        logf(RETRO_LOG_WARN, "state refused: different floppy drive connections\n");
        return false;
    }
    // Un état de la session : les fichiers de C: reviennent d'abord à son instant (la
    // reprise vérifie ceux qu'il tient ouverts), puis l'état se charge ; refusé, ils
    // reviennent au présent.
    // Tranché avant les autres essais, qui peuvent reconstruire la Machine.
    // Anticipation et netplay rejouent aussitôt les trames défaites : rien à garder. Une
    // reprise ordinaire (emplacement d'état ou retour arrière, que RetroArch ne distingue
    // pas : tous deux en NORMAL) ou de contexte inconnu peut venir du joueur : ce que le
    // programme a écrit et qu'elle efface est d'abord copié dans saves/neost/undone (cf.
    // GemdosHd::hostJournalRollback) ; sans ce dossier, les fichiers restent tels quels.
    unsigned ctx = RETRO_SAVESTATE_CONTEXT_UNKNOWN;
    const bool knownCtx = g_env(RETRO_ENVIRONMENT_GET_SAVESTATE_CONTEXT, &ctx);
    const bool speculative = knownCtx && (ctx == RETRO_SAVESTATE_CONTEXT_RUNAHEAD_SAME_INSTANCE
                                          || ctx == RETRO_SAVESTATE_CONTEXT_RUNAHEAD_SAME_BINARY
                                          || ctx == RETRO_SAVESTATE_CONTEXT_ROLLBACK_NETPLAY
                                          || ctx == RETRO_SAVESTATE_CONTEXT_SAME_INSTANCE_MANAGED);
    const bool secondary = knownCtx && ctx == RETRO_SAVESTATE_CONTEXT_RUNAHEAD_SAME_BINARY && !g_s.serializedOnce;
    if (secondary != g_s.secondary) {
        // Une instance qui reçoit un état autrement redevient principale : applyLiveOptions
        // rend alors à l'hôte la disquette entière (Fdc::persistDisk) et, à la fin, le calque.
        g_s.secondary = secondary;
        applyLiveOptions();
    }
    bool rolledBack = false;
    {
        uint64_t id = 0;
        const auto known = Machine::stateWithMediaIdentity(raw, size, id) ? g_s.journalMarks.find(id)
                                                                        : g_s.journalMarks.end();
        rolledBack = known != g_s.journalMarks.end()
                     && g_s.machine->gemdos.hostJournalRollback(known->second, !speculative);
    }
    // Un état de l'autre processeur du clavier se reprend en changeant de mode, avant que le
    // journal de C: ne tranche (les fichiers suivent l'état chargé).
    const bool loaded = g_s.machine->loadStateWithMedia(raw, size) || convertKeyboardForState(raw, size);
    if (rolledBack) g_s.machine->gemdos.hostJournalSettle(loaded);
    if (rolledBack && loaded) {
        const std::string kept = g_s.machine->gemdos.takeHostJournalKept();
        if (!kept.empty() && kept != g_s.keptNotified) {
            g_s.keptNotified = kept;
            notify(neost::lr::L("Files the state took back were kept in ", "Fichiers défaits par l'état gardés dans ")
                       + kept, 6000, RETRO_LOG_INFO);
        }
    }
    if (!loaded
        && !loadWithSavedWakeState(raw, size)
        && !(undoRestartFor(raw, size) && g_s.machine->loadStateWithMedia(raw, size))
        && !loadWithListedCd(raw, size)
        && !adoptStateMachine(raw, size)) {
        if (g_s.machine) logf(RETRO_LOG_WARN, "state refused: %s\n", g_s.machine->lastStateError().c_str());
        if (g_s.machine && g_s.machine->lastLoadReset())
            notify(neost::lr::L("State refused; the machine was reset", "État refusé ; la machine a redémarré"), 5000, RETRO_LOG_WARN);
        else if (g_s.machine) explainForeignRom(raw, size);
        return false;
    }
    const auto* bytes = static_cast<const uint8_t*>(data);
    if (g_s.machine->machineType() == MachineType::MegaSte)
        g_s.megaSteFpu = g_s.machine->bus.fpu.present;
    restoreDiskControl(bytes, size);
    applyLiveOptions();
    // Fautes et écritures perdues : diagnostics du Bus, hors état et cumulés. Celles des
    // trames que la reprise défait (anticipation, retour en arrière) ne doivent pas
    // décider d'un redémarrage dans la trame rejouée ; la base repart d'ici.
    g_s.ioFaultsSeen = g_s.machine->bus.missingIoFaults();
    g_s.voidBase = g_s.machine->bus.voidWrites();
    double carry = 0.0;  // anciens états : repartir de la même phase à chaque lecture
    if (size >= kTrayBytes + kPacerBytes) {
        const auto* pacer = bytes + size - kTrayBytes - kPacerBytes;
        if (std::memcmp(pacer, kPacerTag, sizeof(kPacerTag)) == 0)
            std::memcpy(&carry, pacer + sizeof(kPacerTag), sizeof(carry));
    }
    g_s.pacer.reset(carry);
    g_s.haltCycles = 0;
    g_s.haltRestarted = false;
    if (size >= kAdapterBytes) {
        const auto* halt = bytes + size - kAdapterBytes;
        if (std::memcmp(halt, kHaltTag, sizeof(kHaltTag)) == 0) {
            if (g_s.machine->cpu.halted()) g_s.haltCycles = get32le(halt + sizeof(kHaltTag));
            g_s.haltRestarted = halt[sizeof(kHaltTag) + sizeof(uint32_t)] != 0;
        }
    }
    restoreAudioFilter(size >= kAudioOffset ? bytes + size - kAudioOffset : nullptr);
    neost::lr::oskLoad(size >= kTrayBytes + kPacerBytes + kOskBytes ? bytes + size - kTrayBytes - kPacerBytes - kOskBytes
                                                                    : nullptr);
    // Entrées : le bloc d'InputMap s'il est là (avant celui du clavier virtuel) ; les
    // touches que tiennent les boutons restaurés sont déjà tenues dans l'IKBD restauré.
    lrinput::loadState(size >= kTrayBytes + kPacerBytes + kOskBytes + kInputBytes
                           ? bytes + size - kTrayBytes - kPacerBytes - kOskBytes - kInputBytes
                           : nullptr);
    g_s.padKeys = lrinput::keysBefore();
    readHostBlock(size >= kTrayBytes + kPacerBytes + kOskBytes + kInputBytes + kHostBytes
                      ? bytes + size - kTrayBytes - kPacerBytes - kOskBytes - kInputBytes - kHostBytes
                      : nullptr);
    noteOtherFolder(knownCtx && ctx == RETRO_SAVESTATE_CONTEXT_ROLLBACK_NETPLAY);
    // Une seconde instance n'a jamais sauvé : aucun point du journal ne la concerne
    // (journalMarks ne se remplit qu'en sauvant), sa reprise n'a rien défait.
    g_s.secondaryMark = secondary ? g_s.machine->gemdos.hostJournalMark() : 0;
    return true;
}

RETRO_API void retro_cheat_reset(void) { g_cheats.reset(); }

RETRO_API void retro_cheat_set(unsigned index, bool enabled, const char* code) {
    std::string err;
    const std::string text = code ? code : "";
    if (g_cheats.set(index, enabled, text, cheatBanks(), err)) {
        if (enabled) logf(RETRO_LOG_DEBUG, "cheat %u on: %s\n", index, text.c_str());
        return;
    }
    notify(neost::lr::L("Cheat refused: ", "Triche refusée : ") + err, 5000, RETRO_LOG_WARN);
}

RETRO_API void* retro_get_memory_data(unsigned id) {
    if (!g_s.machine) return nullptr;
    if (id == RETRO_MEMORY_SAVE_RAM)
        return hasBatteryNvram(*g_s.machine) ? g_ttNvram.data() : nullptr;
    if (id != RETRO_MEMORY_SYSTEM_RAM) return nullptr;
    return g_s.machine->bus.ram.data();
}

RETRO_API size_t retro_get_memory_size(unsigned id) {
    if (!g_s.machine) return 0;
    if (id == RETRO_MEMORY_SAVE_RAM)
        return hasBatteryNvram(*g_s.machine) ? g_ttNvram.size() : 0;
    if (id != RETRO_MEMORY_SYSTEM_RAM) return 0;
    return g_s.machine->bus.ram.size();
}
