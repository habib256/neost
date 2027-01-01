// =============================================================================
//  PlayerOptions.cpp — cf. PlayerOptions.hpp.
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "libretro/PlayerOptions.hpp"

#include <algorithm>
#include <cstdlib>
#include <initializer_list>

namespace neost::lr {

PlayerOptions g_player;

namespace {
bool g_french = false;

retro_core_option_v2_definition def(const char* key, const char* desc, const char* info, const char* cat,
                                    std::initializer_list<retro_core_option_value> vals, const char* dflt) {
    retro_core_option_v2_definition d{};
    d.key = key;
    d.desc = desc;
    d.info = info;
    d.category_key = cat;
    std::size_t i = 0;
    for (const auto& v : vals)
        if (i + 1 < RETRO_NUM_CORE_OPTION_VALUES_MAX) d.values[i++] = v;
    d.values[i] = {nullptr, nullptr};
    d.default_value = dflt;
    return d;
}

float percent(const std::string& v, float dflt) {
    char* end = nullptr;
    const long p = std::strtol(v.c_str(), &end, 10);
    if (end == v.c_str()) return dflt;
    return float(std::clamp(p, 0L, 200L)) / 100.0f;
}
}  // namespace

void setFrench(bool on) { g_french = on; }
bool french() { return g_french; }

bool osdAllows(retro_log_level lvl) { return g_player.osdAll || lvl >= RETRO_LOG_WARN; }

void applyStereoSeparation(float* st, int frames, float s) {
    if (s >= 1.0f || frames <= 0) return;
    const float same = 0.5f * (1.0f + s), cross = 0.5f * (1.0f - s);
    for (int i = 0; i < frames; ++i) {
        const float l = st[2 * i], r = st[2 * i + 1];
        st[2 * i] = l * same + r * cross;
        st[2 * i + 1] = r * same + l * cross;
    }
}

void appendPlayerOptions(std::vector<retro_core_option_v2_definition>& defs, bool fr) {
    auto T = [fr](const char* en, const char* f) { return fr ? f : en; };
    const char* on = T("Enabled", "Activé");
    const char* off = T("Disabled", "Désactivé");
    // --- Image ------------------------------------------------------------------------
    defs.push_back(def("neost_aspect", T("Aspect ratio", "Rapport d'aspect"),
        T("Monitor follows Atari's own screens: 1.40 for the color SC1224, 1.60 for the monochrome SM124. Television (automatic) follows the ST's refresh rate. "
          "PAL and NTSC choose a TV shape independently of the refresh rate. "
          "Square pixels follow the cropped image dimensions. Fixed 4:3 always fills a 4:3 frame.",
          "Moniteur suit les écrans d'Atari : 1,40 pour le SC1224 couleur, 1,60 pour le SM124 monochrome. Téléviseur (automatique) suit la fréquence du ST. "
          "PAL et NTSC choisissent une géométrie de téléviseur indépendamment de la fréquence. "
          "En pixels carrés, le rapport suit les dimensions de l'image cadrée. "
          "Le mode 4:3 fixe conserve ce rapport quel que soit le cadrage."),
        "video", {{"monitor", T("Monitor", "Moniteur")},
                  {"tv", T("Television (automatic)", "Téléviseur (automatique)")},
                  {"tv_pal", T("PAL television", "Téléviseur PAL")},
                  {"tv_ntsc", T("NTSC television", "Téléviseur NTSC")},
                  {"square", T("Square pixels", "Pixels carrés")}, {"4:3", T("Fixed 4:3", "4:3 fixe")}}, "monitor"));
    defs.push_back(def("neost_crt_width", T("CRT width", "Largeur CRT"),
        T("Adjust the displayed width in monitor and television modes. 100% uses the selected preset's proportions.",
          "Règle la largeur affichée dans les modes moniteur et téléviseur. À 100 %, les proportions suivent le préréglage."),
        "video", {{"80", "80 %"}, {"85", "85 %"}, {"90", "90 %"}, {"95", "95 %"}, {"100", "100 %"},
                  {"105", "105 %"}, {"110", "110 %"}, {"115", "115 %"}, {"120", "120 %"}}, "100"));
    defs.push_back(def("neost_osd", T("On-screen messages", "Messages à l'écran"),
        T("Start-up summary, disk changes and automatic restarts. Errors and warnings are always shown; "
          "everything stays in the log.",
          "Résumé du démarrage, changements de disquette et redémarrages automatiques. Les erreurs et "
          "avertissements s'affichent toujours ; tout reste dans le journal."),
        "video", {{"all", T("All", "Tous")}, {"errors", T("Errors only", "Erreurs seulement")}}, "all"));
    // --- Son --------------------------------------------------------------------------
    static const retro_core_option_value kGain[] = {
        {"0", "0 %"}, {"25", "25 %"}, {"50", "50 %"}, {"75", "75 %"}, {"100", "100 %"},
        {"125", "125 %"}, {"150", "150 %"}, {"200", "200 %"}};
    auto gain = [&](const char* key, const char* desc, const char* info) {
        retro_core_option_v2_definition d = def(key, desc, info, "audio", {}, "100");
        std::size_t i = 0;
        for (const auto& v : kGain) d.values[i++] = v;
        d.values[i] = {nullptr, nullptr};
        defs.push_back(d);
    };
    gain("neost_ym_volume", T("YM2149 volume", "Volume du YM2149"),
         T("The sound chip of every ST: music and effects of most games.",
           "La puce sonore de tous les ST : musique et bruitages de la plupart des jeux."));
    gain("neost_dma_volume", T("DMA sound volume (STE)", "Volume du son DMA (STE)"),
         T("The digital sound of the STE and Mega STE, before its Microwire mixer.",
           "Le son numérique du STE et du Mega STE, avant son mélangeur Microwire."));
    defs.push_back(def("neost_stereo", T("Stereo separation", "Séparation stéréo"),
        T("The STE plays its DMA sound in stereo, often with channels hard left and right (tracker music). "
          "Lower values blend the channels for headphones; 0 % is mono.",
          "Le STE joue son son DMA en stéréo, souvent avec des voies tout à gauche et tout à droite (musique de "
          "tracker). Une valeur plus basse les mêle pour le casque ; 0 % donne du mono."),
        "audio", {{"100", "100 %"}, {"75", "75 %"}, {"50", "50 %"}, {"25", "25 %"}, {"0", "0 %"}}, "100"));
    // --- Système ----------------------------------------------------------------------
    defs.push_back(def("neost_video_standard", T("Video standard (restart)", "Norme vidéo (redémarrage)"),
        T("Automatic: the one the TOS was built for (its header). PAL makes the machine European (50 Hz, PAL "
          "crystal), NTSC American (60 Hz, NTSC crystal), whatever the TOS. Most ST games and demos were made "
          "for 50 Hz. Save states only load under the standard they were made with.",
          "Automatique : celle pour laquelle le TOS a été construit (son en-tête). PAL rend la machine "
          "européenne (50 Hz, quartz PAL), NTSC américaine (60 Hz, quartz NTSC), quel que soit le TOS. La "
          "plupart des jeux et démos ST visent le 50 Hz. Un état ne se recharge que sous la norme où il a été pris."),
        "system", {{"auto", T("Automatic", "Automatique")}, {"pal", "PAL 50 Hz"}, {"ntsc", "NTSC 60 Hz"}}, "auto"));
    // --- Disquettes -------------------------------------------------------------------
    defs.push_back(def("neost_fast_boot", T("Fast boot", "Démarrage accéléré"),
        T("From power-on until the TOS first looks at the floppy drives (the memory test of TOS 2.06), run up "
          "to 8 Atari frames per host frame. The emulation stays exact: only the waiting is shorter.",
          "De la mise sous tension jusqu'au premier accès du TOS aux lecteurs (le test mémoire du TOS 2.06), "
          "jusqu'à 8 trames de l'Atari par trame de l'ordinateur. L'émulation reste exacte : seule l'attente "
          "raccourcit."),
        "media", {{"enabled", on}, {"disabled", off}}, "enabled"));
    defs.push_back(def("neost_fast_speed", T("Fast boot and loading speed", "Vitesse de l'accélération"),
        T("Atari frames run per host frame at most, for Fast boot and Fast floppy loading. Choose a lower speed if "
          "the picture stutters or the sound crackles while loading: a slow computer may not run 8 frames in time.",
          "Trames de l'Atari par trame de l'ordinateur, au plus, pour le démarrage et le chargement accélérés. "
          "Choisir moins si l'image saccade ou si le son craque pendant un chargement : un ordinateur lent "
          "peut ne pas tenir 8 trames à temps."),
        "media", {{"2", "2x"}, {"4", "4x"}, {"8", "8x"}}, "8"));
    defs.push_back(def("neost_drive_a", T("Drive A (reload)", "Lecteur A (recharger)"),
        T("Automatic follows the playlist, or connects drive A. If A is disconnected and B is connected, "
          "the startup floppy goes to B unless the playlist selects a disk or an empty drive for B.",
          "Automatique suit la liste de lecture, ou branche A. Si A est débranché et B branché, "
          "la disquette de démarrage passe en B sauf si la liste choisit une disquette ou demande B vide."),
        "media", {{"auto", T("Automatic", "Automatique")}, {"on", T("Connected", "Branché")},
                  {"off", T("Disconnected", "Débranché")}}, "auto"));
    defs.push_back(def("neost_drive_b", T("Drive B (restart)", "Lecteur B (redémarrage)"),
        T("Empty: connected, no disk. Second disk of the list: a game with two disks reads both without "
          "swapping (when it knows drive B). Disconnected removes the drive.",
          "Vide : branché, sans disquette. Deuxième disquette de la liste : un jeu en deux disquettes les lit "
          "sans échange (s'il connaît le lecteur B). Débranché retire le lecteur."),
        "media", {{"empty", T("Empty", "Vide")}, {"next", T("Second disk of the list", "Deuxième disquette de la liste")},
                  {"off", T("Disconnected", "Débranché")}}, "empty"));
    defs.push_back(def("neost_auto_insert_b", T("Auto-insert companion disk in B", "Insérer la disquette suivante en B"),
        T("When a disk is inserted in A, look for its immediate successor among the loaded images "
          "(game_a to game_b, or Disk 1 to Disk 2). B must be empty and have no pending selection.",
          "Quand une disquette est insérée dans A, cherche la suivante parmi les images chargées "
          "(game_a vers game_b ou Disk 1 vers Disk 2). B doit être vide et sans sélection en attente."),
        "media", {{"disabled", off}, {"enabled", on}}, "disabled"));
    defs.push_back(def("neost_write_protect", T("Write-protect floppies", "Disquettes protégées en écriture"),
        T("Slide the write-protect tab of every floppy: the program sees it and cannot write (some protections "
          "check it; high scores are not saved).",
          "Pousse la languette de protection de chaque disquette : le programme le voit et ne peut pas écrire "
          "(certaines protections la testent ; les meilleurs scores ne sont pas gardés)."),
        "media", {{"disabled", off}, {"enabled", on}}, "disabled"));
    for (unsigned drive = 0; drive < 2; ++drive) {
        defs.push_back(def(drive ? "neost_drive_b_heads" : "neost_drive_a_heads",
            drive ? T("Drive B heads (reload)", "Têtes du lecteur B (recharger)")
                  : T("Drive A heads (reload)", "Têtes du lecteur A (recharger)"),
            T("Use a single-sided drive such as the Atari SF354, or a double-sided drive.",
              "Utilise un lecteur simple face comme l'Atari SF354, ou un lecteur double face."),
            "media", {{"2", T("Double-sided", "Double face")}, {"1", T("Single-sided", "Simple face")}}, "2"));
        defs.push_back(def(drive ? "neost_write_protect_b" : "neost_write_protect_a",
            drive ? T("Write-protect drive B", "Protéger le lecteur B en écriture")
                  : T("Write-protect drive A", "Protéger le lecteur A en écriture"),
            T("Write-protect any floppy mounted in this drive.", "Protège toute disquette montée dans ce lecteur."),
            "media", {{"disabled", off}, {"enabled", on}}, "disabled"));
    }
    defs.push_back(def("neost_floppy_writes", T("Disk writes", "Écritures sur disque"),
        T("Saved: what the Atari writes goes to the private copy in saves/neost and is there next time. "
          "Discarded: writes last until the content is closed (floppies at once, hard disks at the next restart). "
          "The original image is never written either way.",
          "Gardées : ce que l'Atari écrit va dans la copie privée de saves/neost et s'y retrouve la fois suivante. "
          "Jetées : les écritures durent jusqu'à la fermeture du contenu (disquettes aussitôt, disques durs au "
          "prochain redémarrage). L'image d'origine n'est jamais écrite."),
        "media", {{"save", T("Saved", "Gardées")}, {"discard", T("Discarded", "Jetées")}}, "save"));
}

bool readPlayerOptions(OptionGetter get) {
    PlayerOptions& o = g_player;
    const AspectMode before = o.aspect;
    const float previousWidth = o.crtWidth;
    const auto aspect = get("neost_aspect", "monitor");
    o.aspect = aspect == "tv"      ? AspectMode::Tv
             : aspect == "tv_pal"  ? AspectMode::TvPal
             : aspect == "tv_ntsc" ? AspectMode::TvNtsc
             : aspect == "square"  ? AspectMode::Square
             : aspect == "4:3"     ? AspectMode::FourThree : AspectMode::Monitor;
    o.crtWidth = std::clamp(percent(get("neost_crt_width", "100"), 1.0f), 0.8f, 1.2f);
    o.osdAll = get("neost_osd", "all") != "errors";
    o.ymGain = percent(get("neost_ym_volume", "100"), 1.0f);
    o.dmaGain = percent(get("neost_dma_volume", "100"), 1.0f);
    o.stereo = std::min(1.0f, percent(get("neost_stereo", "100"), 1.0f));
    const std::string v = get("neost_video_standard", "auto");
    o.videoStd = v == "pal" ? PlayerOptions::VideoStd::Pal : v == "ntsc" ? PlayerOptions::VideoStd::Ntsc
                                                                         : PlayerOptions::VideoStd::Auto;
    o.fastBoot = get("neost_fast_boot", "enabled") != "disabled";
    const std::string speed = get("neost_fast_speed", "8");
    o.fastSpeed = speed == "2" ? 2 : speed == "4" ? 4 : 8;
    const std::string b = get("neost_drive_b", "empty");
    o.driveB = b == "off" ? PlayerOptions::DriveB::Off : b == "next" ? PlayerOptions::DriveB::Next
                                                                     : PlayerOptions::DriveB::Empty;
    o.autoInsertB = get("neost_auto_insert_b", "disabled") == "enabled";
    o.writeProtect = get("neost_write_protect", "disabled") == "enabled";
    o.writeProtectDrive[0] = get("neost_write_protect_a", "disabled") == "enabled";
    o.writeProtectDrive[1] = get("neost_write_protect_b", "disabled") == "enabled";
    o.discardWrites = get("neost_floppy_writes", "save") == "discard";
    return o.aspect != before || o.crtWidth != previousWidth;
}

}  // namespace neost::lr
