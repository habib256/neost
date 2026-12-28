// =============================================================================
//  AppConfig.cpp — implémentation. Voir AppConfig.hpp pour la raison d'être.
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/MachineType.hpp"  // parseTtRamMiB
#include "util/ConfigPath.hpp"
#include "util/Utf8Io.hpp"
#include "util/HostFile.hpp"
#include "util/Log.hpp"
#include "util/MouseScale.hpp"   // bornes partagées avec le curseur
#include "gui/AppConfig.hpp"
#include "gui/UiScale.hpp"

#include <iomanip>
#include <iterator>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <limits>
#include <ostream>
#include <sstream>

namespace fs = std::filesystem;

namespace neost::appconfig {

// A36 : la règle vit dans util/ConfigPath.hpp (pure et testable). Ici on la branche
// sur le vrai disque. Résolue UNE FOIS par exécution : la réponse ne peut pas changer
// en cours de session, et la sonde d'inscriptibilité écrit un fichier de test.
std::string cfgPath(const std::string& exeDir) {
    static const std::string resolved =
        neost::cfgpath::resolve(exeDir, neost::cfgpath::systemProbe());
    return resolved;
}

std::string stateFilePath(const std::string& exeDir) {
    // Résolu une fois (appelé à chaque tour de boucle) ; le dossier utilisateur peut ne
    // pas exister encore si aucun neost.cfg n'y a été écrit.
    static const std::string resolved = [&] {
        const std::filesystem::path dir = std::filesystem::path(cfgPath(exeDir)).parent_path();
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        // Pas de reprise de l'ancien neost.state : ce changement d'emplacement arrive
        // avec le format v60, qui refuse de toute façon les états antérieurs.
        return (dir / "neost.state").string();
    }();
    return resolved;
}

// Les espaces autour d'un nombre sont permis. Un préfixe suivi d'un suffixe
// inconnu ou une valeur absente garde le défaut du champ.
static bool completeNumber(const std::string& s, const char* end) {
    if (end == s.c_str()) return false;
    while (std::isspace(static_cast<unsigned char>(*end))) ++end;
    return end == s.c_str() + s.size();
}

static float configFloat(const std::string& s, float dflt) {
    char* end = nullptr;
    const float v = std::strtof(s.c_str(), &end);
    return completeNumber(s, end) && !std::isnan(v) ? v : dflt;
}

static long long configDecimal(const std::string& s, long long dflt) {
    char* end = nullptr;
    // strtoll sature un entier hors plage avant le bornage propre à chaque champ.
    const long long v = std::strtoll(s.c_str(), &end, 10);
    return completeNumber(s, end) ? v : dflt;
}

static int configInt(const std::string& s, int dflt = 0) {
    return int(std::clamp<long long>(configDecimal(s, dflt),
                                   std::numeric_limits<int>::min(), std::numeric_limits<int>::max()));
}

static float mixGain(const std::string& s) {
    return std::clamp(configFloat(s, 1.0f), 0.0f, 2.0f);
}

static float mouseSpeedOf(const std::string& s) {
    namespace ms = neost::mousescale;
    return std::clamp(configFloat(s, ms::kDefault), ms::kMin, ms::kMax);
}

// A24 (audit 2026-08-27) : les 14 clés crt_* étaient des strtof NUS — la leçon NaN
// payée sur volume=/mix_* (ci-dessus) n'avait pas été appliquée au bloc voisin du
// même parseur, alors que CrtParams.h documente la plage attendue de chaque champ.
// Même règle : NaN → défaut, sinon bornage au plus proche. Impact d'une valeur
// folle : des uniformes GL absurdes (écran illisible), pas de corruption — mais
// l'incohérence de validation était le vrai défaut.
// Listes d'appareils MIDI : UNE clé, UNE ligne, une AFFECTATION — comme toutes les
// autres clés du format. La première version utilisait des clés RÉPÉTABLES
// (midi_out_device= une fois par appareil) et c'était un piège : parseConfigLine est
// partagé avec les PROFILS nommés, qui s'appliquent PAR-DESSUS la config courante
// (loadProfileInto). Là où une clé scalaire remplace, un push_back AJOUTE — charger
// un profil dupliquait donc chaque appareil, et deux lignes de même nom se partagent
// le même ImGui::PushID, donc leurs cases se pilotaient l'une l'autre.
//
// Encodage : enregistrements séparés par « ; », champs par « | », et les trois
// caractères spéciaux (antislash, ; et |) sont échappés par un antislash DANS LE
// NOM. Un nom d'appareil peut contenir n'importe quoi — c'est ce qui avait fait
// écarter un séparateur au départ ; l'échappement lève l'objection sans ramener la
// répétition.
std::string escapeField(const std::string& s) {
    std::string out;
    for (char ch : s) {
        if (ch == '\\' || ch == ';' || ch == '|') out += '\\';
        out += ch;
    }
    return out;
}

std::vector<std::vector<std::string>> decodeRecords(const std::string& s) {
    std::vector<std::vector<std::string>> recs;
    std::vector<std::string> cur{std::string()};
    bool esc = false, any = false;
    for (char ch : s) {
        any = true;
        if (esc)              { cur.back() += ch; esc = false; }
        else if (ch == '\\')  { esc = true; }
        else if (ch == '|')   { cur.emplace_back(); }
        else if (ch == ';')   { recs.push_back(cur); cur.assign(1, std::string()); }
        else                  { cur.back() += ch; }
    }
    if (any) recs.push_back(cur);
    // Un enregistrement sans nom n'est pas un appareil : on le jette plutôt que de
    // faire apparaître une ligne vide dans l'interface.
    recs.erase(std::remove_if(recs.begin(), recs.end(),
                              [](const std::vector<std::string>& r) { return r.empty() || r[0].empty(); }),
               recs.end());
    return recs;
}

// Masque de canaux MIDI ↔ texte. « 1-16 » (tous), « 2 », « 1,3,10-12 ». Format
// compact à l'écriture : les suites consécutives sont repliées en intervalle, ce qui
// rend neost.cfg lisible et modifiable à la main.
uint16_t parseChannelMask(const std::string& s) {
    // « none » : masque VIDE explicite, c'est-à-dire l'appareil coupé. Il faut un jeton
    // pour ça, sinon un masque vide ne peut pas se distinguer d'une ligne illisible —
    // et c'est ce qui faisait qu'un appareil dont on coupait TOUS les canaux (bouton
    // `none` de la page MIDI) revenait « 1-16 » au redémarrage, donc grand ouvert.
    if (s == "none") return 0;
    uint16_t m = 0;
    std::size_t i = 0;
    // Nombre saturé à 999 : une ligne éditée à la main (« 1-99999999999 ») débordait l'int
    // (comportement indéfini), et la boucle des canaux tournait jusqu'à INT_MAX.
    auto number = [&](int& v) {
        bool got = false;
        for (v = 0; i < s.size() && s[i] >= '0' && s[i] <= '9'; ++i, got = true)
            v = std::min(999, v * 10 + (s[i] - '0'));
        return got;
    };
    while (i < s.size()) {
        while (i < s.size() && (s[i] == ',' || s[i] == ' ')) ++i;
        int a = 0;
        if (!number(a)) break;
        int b = a;
        if (i < s.size() && s[i] == '-') { ++i; number(b); }
        for (int c = std::max(a, 1); c <= std::min(b, 16); ++c)
            m = uint16_t(m | (1u << (c - 1)));
    }
    // Une ligne ILLISIBLE vaut « tous les canaux » plutôt qu'un appareil sourd dont
    // l'utilisateur chercherait la panne. Le masque vide VOULU, lui, s'écrit « none »
    // et est traité tout en haut : les deux cas ne se confondent plus.
    return m ? m : uint16_t(0xFFFF);
}

std::string formatChannelMask(uint16_t m) {
    std::string out;
    for (int c = 1; c <= 16; ) {
        if (!((m >> (c - 1)) & 1)) { ++c; continue; }
        int e = c;
        while (e < 16 && ((m >> e) & 1)) ++e;
        if (!out.empty()) out += ',';
        out += std::to_string(c);
        if (e > c) { out += '-'; out += std::to_string(e); }
        c = e + 1;
    }
    // Symétrique de parseChannelMask : un masque vide s'écrit « none », pas « 1-16 »
    // — écrire « tous » pour dire « aucun » inversait le réglage au rechargement.
    return out.empty() ? std::string("none") : out;
}

static float crtF(const std::string& s, float lo, float hi, float dflt) {
    return std::clamp(configFloat(s, dflt), lo, hi);
}

bool parseRtcConfig(const std::string& s, Rtc::DateTime& dt) {
    Rtc::DateTime parsed;
    struct Field { int& value; int min, max; };
    const Field fields[] = {{parsed.sec, 0, 59}, {parsed.min, 0, 59}, {parsed.hour, 0, 23},
                            {parsed.wday, 0, 6}, {parsed.day, 1, 31}, {parsed.month, 1, 12},
                            {parsed.year, 0, 99}};
    const char* start = s.c_str();
    for (const Field& field : fields) {
        if (&field != fields) {
            if (*start != ',') return false;
            ++start;
        }
        char* end = nullptr;
        const long long v = std::strtoll(start, &end, 10);
        if (end == start || v < field.min || v > field.max) return false;
        field.value = int(v);
        start = end;
    }
    if (!completeNumber(s, start)) return false;
    dt = parsed;
    return true;
}

// Applique UNE ligne « clé=valeur » à `c`. Extrait de loadConfig pour être partagé
// avec les PROFILS nommés (profiles/*.cfg, même format) : un profil n'écrit qu'un
// sous-ensemble des clés, et tout ce qu'il omet garde donc la valeur déjà présente
// dans `c`. C'est ce qui permet de charger un profil PAR-DESSUS la configuration
// courante sans tenir à jour une liste de recopie champ par champ.
// Fin de ligne CRLF (fichier passé par Windows, un éditeur, un partage réseau) :
// getline ne retire que le \n, et TOUTES les valeurs sont comparées EXACTEMENT
// (parseMachine, parseRamBytes, == "1"). Un \r collé faisait donc tomber chaque
// clé sur son défaut SILENCIEUX — machine ST demandée, STE démarrée ; 4 Mo
// demandés, 512 Ko alloués — et rendait tout chemin introuvable. Pire : saveConfig
// réécrivait ensuite le fichier avec les \r intacts, donc la panne était définitive.
// Même rognage que SymbolTable (Symbols.cpp). On retire aussi les espaces de fin —
// SAUF sur les clés de CHEMIN (2026-11-12) : un dossier « /Users/me/Games  » est un
// nom légal sous macOS et Linux, et le rognage le changeait en un dossier absent ;
// au démarrage suivant, setDirectory échouait et gemdos= était vidé en silence.
// Le '\r' reste retiré partout : aucun nom de fichier n'en finit par un, et
// writeConfigKeys refuse d'écrire une valeur qui contient '\r' ou '\n'.
static bool isPathKey(const std::string& line) {
    if (line.size() > 6 && line.rfind("scsi", 0) == 0 && line[4] >= '1' && line[4] <= '6' && line[5] == '=')
        return true;
    static const char* const keys[] = {
        "rom=", "disk=", "diskb=", "cart=", "gemdos=", "acsi=", "scsi=", "ide=", "ide2=", "gm_soundfont=",
        "ide_cd=", "ide2_cd=", "scsi_cd=", "library_favorite=", "library_recent=", "library_boot=",
        "mt32_roms=", "usb1=", "usb2=", "sd2=", "kiosk_romdir=" };
    for (const char* k : keys)
        if (line.rfind(k, 0) == 0) return true;
    return false;
}

bool parseModemListen(const std::string& spec, int& port, bool& loopbackOnly) {
    std::string addr = "127.0.0.1", text = spec;
    if (const auto colon = spec.rfind(':'); colon != std::string::npos) {
        addr = spec.substr(0, colon);
        text = spec.substr(colon + 1);
    }
    if (text.empty() || text.size() > 5 || text.find_first_not_of("0123456789") != std::string::npos)
        return false;
    const int p = std::atoi(text.c_str());
    if (p > 65535 || (addr != "127.0.0.1" && addr != "0.0.0.0")) return false;
    port = p;
    loopbackOnly = addr == "127.0.0.1";
    return true;
}

void trimConfigLine(std::string& line) {
    if (line.rfind("\xef\xbb\xbf", 0) == 0) line.erase(0, 3);
    while (!line.empty() && line.back() == '\r') line.pop_back();
    if (isPathKey(line)) return;
    while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t'))
        line.pop_back();
}

void parseConfigLine(Config& c, std::string line) {
    trimConfigLine(line);
    if      (line.rfind("rom=", 0)  == 0) c.rom  = line.substr(4);
    else if (line.rfind("disk=", 0) == 0) c.disk = line.substr(5);
    else if (line.rfind("cart=", 0) == 0) c.cart = line.substr(5);
    else if (line.rfind("library_boot=", 0) == 0) {
        std::istringstream input(line.substr(13));
        std::string disk, rom;
        if (input >> std::quoted(disk) >> std::quoted(rom) && !disk.empty() && !rom.empty())
            c.libraryBootRom[disk] = rom;
    }
    else if (line.rfind("watch=", 0) == 0 && line.size() > 6 && c.watches.size() < 256)
        c.watches.push_back(line.substr(6));
    else if (line.rfind("library_favorite=", 0) == 0 && line.size() > 17)
        c.libraryFavorites.push_back(line.substr(17));
    else if (line.rfind("library_recent=", 0) == 0 && line.size() > 15
             && c.libraryRecent.size() < Config::kLibraryRecentLimit)
        c.libraryRecent.push_back(line.substr(15));
    else if (line.rfind("gemdos=", 0) == 0) c.gemdos = line.substr(7);
    else if (line.rfind("gemdos_ro=", 0) == 0) c.gemdosRo = (line.substr(10) == "1");
    else if (line.rfind("scsi=", 0) == 0) c.scsi = line.substr(5);
    else if (line.size() >= 6 && line.rfind("scsi", 0) == 0 && line[4] >= '1' && line[4] <= '6' && line[5] == '=')
        c.scsiIds[size_t(line[4] - '0')] = line.substr(6);
    else if (line.rfind("acsi=", 0) == 0) c.acsi = line.substr(5);
    else if (line.rfind("ide=", 0) == 0) c.ide = line.substr(4);
    else if (line.rfind("ide2=", 0) == 0) c.ide2 = line.substr(5);
    else if (line.rfind("ide_order=", 0) == 0 || line.rfind("ide2_order=", 0) == 0) {
        const bool slave = line[3] == '2';
        const auto v = line.substr(slave ? 11 : 10);
        (slave ? c.ide2Order : c.ideOrder) = (v == "ata" || v == "cpu") ? v : "auto";
    }
    else if (line.rfind("ide_cd=", 0) == 0 || line.rfind("ide2_cd=", 0) == 0) {
        const size_t unit = line[3] == '2' ? 1 : 0;
        c.ideCd[unit] = true;
        c.ideCdIso[unit] = line.substr(unit ? 8 : 7);
    }
    else if (line == "ide_cd_off=1" || line == "ide2_cd_off=1") {
        const size_t unit = line[3] == '2' ? 1 : 0;
        c.ideCd[unit] = false;
        c.ideCdIso[unit].clear();
    }
    else if (line.rfind("scsi_cd=", 0) == 0) {
        // « ID:ISO » ; un ID hors de 0-6 débranche le lecteur (7 est l'ordinateur).
        const auto v = line.substr(8);
        const bool ok = v.size() >= 2 && v[0] >= '0' && v[0] <= '6' && v[1] == ':';
        c.scsiCdId = ok ? v[0] - '0' : -1;
        c.scsiCdIso = ok ? v.substr(2) : std::string();
    }
    else if (line.rfind("cd_audio=", 0) == 0) {
        const auto v = line.substr(9);
        c.cdAudio = (v == "mic" || v == "off" || v == "audioin") ? v : "line";
    }
    else if (line.rfind("workstation_natfeats=", 0) == 0) c.workstationNatFeats = line.substr(21) == "1";
    else if (line.rfind("workstation_fvdi=", 0) == 0) c.workstationVdi = line.substr(17) == "1";
    else if (line.rfind("workstation_nova=", 0) == 0) c.workstationNova = line.substr(17) == "1";
    else if (line.rfind("workstation_hostfs=", 0) == 0) c.workstationHostFs = line.substr(19);
    else if (line.rfind("workstation_fast_boot=", 0) == 0) c.workstationFastBoot = line.substr(22) != "0";
    else if (line.rfind("workstation_help_shown=", 0) == 0) c.workstationHelpShown = line.substr(23) == "1";
    else if (line.rfind("workstation_dir_", 0) == 0) {
        const std::size_t eq = line.find('=');
        const std::string id = eq == std::string::npos ? std::string() : line.substr(16, eq - 16);
        if (!id.empty() && eq + 1 < line.size()) c.workstationDirs[id] = line.substr(eq + 1);
    }
    else if (line.rfind("modem=", 0) == 0) c.modem = (line.substr(6) == "1");
    else if (line.rfind("modem_port=", 0) == 0) {
        const auto v = line.substr(11);
        c.modemPort = (v == "serial1" || v == "modem2") ? v : "st";
    }
    else if (line.rfind("modem_listen=", 0) == 0) {
        int port = 0; bool lo = true;
        const auto v = line.substr(13);
        c.modemListen = parseModemListen(v, port, lo) ? v : std::string();
    }
    else if (line.rfind("midi_loopback=", 0) == 0) c.midiLoopback = (line.substr(14) == "1");
    else if (line.rfind("midi_net=", 0) == 0) c.midiNet = line.substr(9);
    else if (line.rfind("midi_out_gm=", 0) == 0) c.midiOutGm = (line.substr(12) == "1");
    else if (line.rfind("gm_soundfont=", 0) == 0) c.gmSoundFont = line.substr(13);
    else if (line.rfind("midi_out_port=", 0) == 0) c.midiOutPort = (line.substr(14) == "1");
    else if (line.rfind("midi_out_devices=", 0) == 0) {
        c.midiOutDevices.clear();
        for (const auto& r : decodeRecords(line.substr(17)))
            c.midiOutDevices.push_back({r[0], r.size() > 1 ? parseChannelMask(r[1]) : uint16_t(0xFFFF),
                                        r.size() > 2 ? r[2] : std::string()});
    }
    else if (line.rfind("midi_in_devices=", 0) == 0) {
        c.midiInDevices.clear();
        for (const auto& r : decodeRecords(line.substr(16))) {
            const int ch = r.size() > 1 ? configInt(r[1]) : 0;
            Config::MidiInDev d{r[0], (ch >= 1 && ch <= 16) ? ch : 0,
                                r.size() > 2 ? r[2] : std::string(), {}};
            // 4e champ (splitter), absent des neost.cfg d'avant : aucune zone. Une
            // chaîne illisible est IGNORÉE plutôt qu'à moitié appliquée — parseZones
            // rend alors une liste vide (cf. MidiZones.hpp).
            if (r.size() > 3 && !neost::midi::parseZones(r[3], d.zones))
                neost::log::err("[config] midi_in_devices: zones \"%s\" of \"%s\" "
                                "unreadable - ignored\n", r[3].c_str(), r[0].c_str());
            c.midiInDevices.push_back(std::move(d));
        }
    }
    // HÉRITÉ (clés répétables, format du 2026-08-29 au matin) : encore LU pour qu'un
    // neost.cfg d'avant ne perde pas son studio en silence, jamais ÉCRIT — la
    // première sauvegarde le convertit. Ces clés portent le défaut décrit plus haut ;
    // c'est sans conséquence sur un neost.cfg, lu dans une Config NEUVE.
    else if (line.rfind("midi_out_device=", 0) == 0) {
            // uid VIDE à dessein : ce format est d'ANTÉRIEUR aux identifiants uniques,
            // il ne peut donc pas en porter. App::midiLearnUids() le renseigne à la
            // première ouverture réussie de l'appareil, et la sauvegarde suivante
            // convertit la ligne au format courant. Les autres champs gardent leur
            // défaut de structure (cf. Config::MidiOutDev) — les nommer ici les
            // recopierait, et un champ ajouté demain serait oublié en silence.
        Config::MidiOutDev d;
        d.name = line.substr(16);
        c.midiOutDevices.push_back(std::move(d));
    }
    else if (line.rfind("midi_out_channels=", 0) == 0) {
        if (!c.midiOutDevices.empty()) c.midiOutDevices.back().channels = parseChannelMask(line.substr(18));
    }
    else if (line.rfind("midi_mtc=", 0) == 0) {
        const int v = configInt(line.substr(9));
        c.midiMtc = neost::midi::mtc::validRate(v) ? v : 0;
    }
    else if (line.rfind("midi_lead_ms=", 0) == 0) {
        const int v = configInt(line.substr(13), Config{}.midiLeadMs);
        c.midiLeadMs = (v < 0) ? 0 : (v > 200 ? 200 : v);
    }
    else if (line.rfind("midi_in_device=", 0) == 0) {
        Config::MidiInDev d;      // uid vide : même raison qu'en sortie, ci-dessus
        d.name = line.substr(15);
        c.midiInDevices.push_back(std::move(d));
    }
    else if (line.rfind("midi_in_channel=", 0) == 0) {
        if (!c.midiInDevices.empty()) {
            const int ch = configInt(line.substr(16));
            c.midiInDevices.back().channel = (ch >= 1 && ch <= 16) ? ch : 0;
        }
    }
    else if (line.rfind("midi_out_mt32=", 0) == 0) c.midiOutMt32 = (line.substr(14) == "1");
    else if (line.rfind("mt32_roms=", 0) == 0) c.mt32Roms = line.substr(10);
    else if (line.rfind("mt32_model=", 0) == 0) c.mt32Model = line.substr(11);
    else if (line.rfind("mix_ym=", 0) == 0) c.mixYm = mixGain(line.substr(7));
    else if (line.rfind("mix_dma=", 0) == 0) c.mixDma = mixGain(line.substr(8));
    else if (line.rfind("mix_drive=", 0) == 0) c.mixDrive = mixGain(line.substr(10));
    else if (line.rfind("mix_mt32=", 0) == 0) c.mixMt32 = mixGain(line.substr(9));
    else if (line.rfind("mix_gm=", 0) == 0) c.mixGm = mixGain(line.substr(7));
    else if (line.rfind("dongle=", 0) == 0) c.dongle = line.substr(7);
    else if (line.rfind("joy0=", 0) == 0) c.joy0 = line.substr(5);
    else if (line.rfind("joy1=", 0) == 0) c.joy1 = line.substr(5);
    else if (line.rfind("rs232=", 0) == 0) c.rs232 = line.substr(6);
    else if (line.rfind("printer=", 0) == 0) c.printer = line.substr(8);
    else if (line.rfind("cartbutton=", 0) == 0) c.cartbutton = line.substr(11);
    else if (line.rfind("mix_dac=", 0) == 0) c.mixDac = mixGain(line.substr(8));
    else if (line.rfind("auto_dongle=", 0) == 0) c.autoDongle = (line.substr(12) != "0");
    else if (line.rfind("adapter=", 0) == 0) {           // ancien format : un seul adaptateur
        const std::string a = line.substr(8);
        static const char* const joy1[] = { "leaderboard", "10thframe", "rugby" };
        static const char* const joy0[] = { "cricket", "soccer" };
        static const char* const ser[]  = { "bat2", "musicmaster", "jeannedarc" };
        static const char* const btn[]  = { "multiface", "urc" };
        auto in = [&](const char* const* t, size_t n) { for (size_t i = 0; i < n; ++i) if (a == t[i]) return true; return false; };
        if      (in(joy1, 3)) c.joy1 = a;
        else if (in(joy0, 2)) c.joy0 = a;
        else if (in(ser, 3))  c.rs232 = a;
        else if (in(btn, 2))  c.cartbutton = a;
        else if (a == "prosound") c.printer = a;
    }
    else if (line.rfind("ethernec=", 0) == 0) c.ethernec = (line.substr(9) == "1");
    else if (line.rfind("netusbee=", 0) == 0) c.netusbee = (line.substr(9) == "1");
    else if (line.rfind("usb1=", 0) == 0) c.usb1 = line.substr(5);
    else if (line.rfind("usb2=", 0) == 0) c.usb2 = line.substr(5);
    else if (line.rfind("nat=", 0) == 0) c.slirp = (line.substr(4) == "1");
    else if (line.rfind("nat_restricted=", 0) == 0) c.natRestricted = (line.substr(15) == "1");
    else if (line.rfind("nat_allow_loopback=", 0) == 0) c.natAllowLoopback = (line.substr(19) == "1");
    else if (line.rfind("nat_forwards=", 0) == 0) c.natForwards = line.substr(13);
    else if (line.rfind("net_allow_domains=", 0) == 0) c.netAllowDomains = line.substr(18);
    else if (line.rfind("slirp=", 0) == 0)    c.slirp    = (line.substr(6) == "1");
    else if (line.rfind("ultrasatan=", 0) == 0) c.ultrasatan = (line.substr(11) == "1");
    else if (line.rfind("sd2=", 0) == 0) c.sd2 = line.substr(4);
    else if (line.rfind("mono=", 0) == 0) c.mono = (line.substr(5) == "1");
    else if (line.rfind("cpu=", 0)  == 0) c.cpu  = line.substr(4);
    else if (line.rfind("machine=", 0) == 0) c.machine = line.substr(8);
    else if (line.rfind("mem=", 0)  == 0) c.mem  = line.substr(4);
    else if (line.rfind("tt_floppy=", 0) == 0) c.ttFloppyDd = line.substr(10) == "dd";
    else if (line.rfind("tt_ram=", 0) == 0) {
        // 4m, 16m (cartes d'Atari) ; tout multiple de 4 Mio jusqu'à 1024m (cartes de tiers,
        // cf. Machine::setTtRamSize), comme --tt-ram. Valeur invalide → pas de TT-RAM, annoncé.
        const int mib = parseTtRamMiB(line.substr(7));
        if (mib < 0)
            neost::log::err("[config] unknown tt_ram \"%s\" → 0 (valid: 0, or a multiple of 4m up to 1024m)\n",
                            line.substr(7).c_str());
        c.ttRamMiB = mib < 0 ? 0 : mib;
    }
    else if (line.rfind("fpu=", 0)  == 0) c.fpu  = (line.substr(4) == "1");
    else if (line.rfind("fpu_model=", 0) == 0) c.fpuModel = line.substr(10) == "68881" ? "68881" : "68882";
    else if (line.rfind("falcon_cpu=", 0) == 0) {
        FalconCpu fc;
        const auto v = line.substr(11);
        if (parseFalconCpu(v, fc)) c.falconCpu = falconCpuName(fc);
        else {
            neost::log::err("[config] unknown falcon_cpu \"%s\" → 68030 (valid: 68030, dfb1, 68040, 68lc040)\n",
                            v.c_str());
            c.falconCpu = "68030";
        }
    }
    else if (line.rfind("falcon_cpu_mhz=", 0) == 0) c.falconCpuMhz = line.substr(15) == "50" ? 50 : line.substr(15) == "32" ? 32 : 16;
    else if (line.rfind("falcon_monitor=", 0) == 0) {
        const auto v = line.substr(15);
        c.falconMonitor = (v == "rgb" || v == "tv") ? v : "vga";
    }
    else if (line.rfind("falcon_output=", 0) == 0) {
        const auto v = line.substr(14);
        c.falconOutput = (v == "monitor" || v == "speaker") ? v : "headphone";
    }
    else if (line.rfind("tt_output=", 0) == 0) c.ttOutput = line.substr(10) == "speaker" ? "speaker" : "line";
    else if (line.rfind("quartz=", 0) == 0) c.quartz = line.substr(7);
    else if (line.rfind("wakestate=", 0) == 0) {
        const std::string v = line.substr(10);
        c.wakeState = (v.size() == 1 && v[0] >= '1' && v[0] <= '4') ? v[0] - '0' : 3;   // absent ou invalide : WS3
    }
    else if (line.rfind("joyport=", 0) == 0) c.joyport = (line.substr(8) == "0") ? 0 : 1;
    else if (line.rfind("joymap=", 0) == 0) c.joymap = line.substr(7);
    else if (line.rfind("port0=", 0) == 0) c.port0 = (line.substr(6) == "auto") ? "auto" : "mouse";
    else if (line.rfind("joydeadzone=", 0) == 0) {
        // Bornée comme volume= : négative, > 0.95 ou NaN (fichier hostile/corrompu),
        // la valeur brute rendait le menu kiosque incontrôlable (padAxis compare
        // fabs(v) > deadzone sans re-borner).
        c.joydeadzone = configFloat(line.substr(12), Config{}.joydeadzone);
        if (!(c.joydeadzone >= 0.0f && c.joydeadzone <= 0.95f)) c.joydeadzone = 0.30f;
    }
    else if (line.rfind("fastfdc=", 0) == 0) c.fastfdc = (line.substr(8) == "1");
    else if (line.rfind("real_keyboard=", 0) == 0) c.realKeyboard = (line.substr(14) == "1");
    else if (line.rfind("ste_pads=", 0) == 0) c.stePads = (line.substr(9) == "1");
    else if (line.rfind("volume=", 0) == 0)
        c.volume = std::clamp(configFloat(line.substr(7), 1.0f), 0.0f, 1.0f);
    // Borné à la LECTURE comme Audio::setLatencyMs ([20, 250] ms, audio/Audio.hpp) :
    // sans ça, « audio_latency_ms=99999 » (ou négatif) restait affiché et réécrit tel
    // quel, alors que le son tournait sur une autre valeur.
    else if (line.rfind("audio_latency_ms=", 0) == 0)
        c.audioLatencyMs = clampAudioLatencyMs(configInt(line.substr(17), Config{}.audioLatencyMs));
    else if (line.rfind("drivesound=", 0) == 0) c.driveSound = (line.substr(11) == "1");
    else if (line.rfind("drivesound_set=", 0) == 0) c.driveSoundSet = line.substr(15) == "mame" ? "mame" : "steem";
    else if (line.rfind("rewind=", 0) == 0) c.rewind = (line.substr(7) == "1");
    // showCart=/showHd= : clés d'anciennes fenêtres devenues des pages de la
    // Configuration. showDisk= reste accepté comme ancien nom de showFloppy=.
    else if (line.rfind("showDisk=", 0) == 0) c.showFloppy = (line.substr(9) == "1");
    else if (line.rfind("showHex=", 0) == 0) c.showHex = (line.substr(8) == "1");
    else if (line.rfind("showCpu=", 0) == 0) c.showCpu = (line.substr(8) == "1");
    else if (line.rfind("showBitmap=", 0) == 0) c.showBitmap = (line.substr(11) == "1");
    else if (line.rfind("showPaint=", 0) == 0) c.showPaint = (line.substr(10) == "1");
    else if (line.rfind("paint_zoom=", 0) == 0) c.paintZoom = std::clamp(configInt(line.substr(11), 0), 0, 32);
    else if (line.rfind("paint_grid=", 0) == 0) c.paintGrid = (line.substr(11) == "1");
    else if (line.rfind("showChips=", 0) == 0) c.showChips = (line.substr(10) == "1");
    else if (line.rfind("showHeat=", 0) == 0) c.showHeat = (line.substr(9) == "1");
    else if (line.rfind("showWatch=", 0) == 0) c.showWatch = (line.substr(10) == "1");
    else if (line.rfind("heatmap=", 0) == 0) c.heatOpts = line.substr(8);
    else if (line.rfind("showJoy=", 0) == 0) c.showJoy = (line.substr(8) == "1");
    else if (line.rfind("showKbd=", 0) == 0) c.showKbd = (line.substr(8) == "1");
    else if (line.rfind("showPrinter=", 0) == 0) c.showPrinter = (line.substr(12) == "1");
    else if (line.rfind("printer_fx80=", 0) == 0) c.printerFx80 = (line.substr(13) == "1");
    else if (line.rfind("printer_model=", 0) == 0) c.printerModel = line.substr(14);
    else if (line.rfind("showCfg=", 0) == 0) c.showCfg = (line.substr(8) == "1");
    else if (line.rfind("showFloppy=", 0) == 0) c.showFloppy = (line.substr(11) == "1");
    else if (line.rfind("uiVersion=", 0) == 0) c.uiVersion = configInt(line.substr(10));
    else if (line.rfind("diskb=", 0)  == 0) c.diskb   = line.substr(6);
    else if (line.rfind("ui_welcome=", 0) == 0) c.uiWelcomeAlways = configInt(line.substr(11)) != 0;
    else if (line.rfind("ui_accent=", 0) == 0) c.uiAccent = line.substr(10);
    else if (line.rfind("ui_scale=", 0) == 0) c.uiScale = std::clamp(configFloat(line.substr(9), 1.0f), uiScale::kMin, uiScale::kMax);
    else if (line.rfind("dock=", 0) == 0) c.dock = (line.substr(5) == "1");
    else if (line.rfind("autozoom=", 0) == 0) c.autoZoom = (line.substr(9) == "1");
    else if (line.rfind("picture_ratio=", 0) == 0)
        c.pictureRatio = std::clamp(configFloat(line.substr(14), neost::kSc1224Ratio), neost::kRatioMin, neost::kRatioMax);
    else if (line.rfind("mousespeed=", 0) == 0) c.mouseSpeed = mouseSpeedOf(line.substr(11));
    else if (line.rfind("mouse_click_capture=", 0) == 0) c.clickCapture = line.substr(20) != "0";
    else if (line.rfind("desktop_mouse=", 0) == 0) c.desktopMouse = line.substr(14) == "1";
    else if (line.rfind("rtc_saved=", 0) == 0) c.rtcSaved = configDecimal(line.substr(10), 0);
    else if (line.rfind("rtc=", 0) == 0) c.rtc = line.substr(4);
    else if (line.rfind("tt_nvram=", 0) == 0) c.ttNvram = line.substr(9);
    else if (line.rfind("falcon_nvram=", 0) == 0) c.falconNvram = line.substr(13);
    else if (line.rfind("kiosk_romdir=", 0) == 0) { const std::string d = line.substr(13); if (!d.empty()) c.romDirs.push_back(d); }
    // Effets CRT (cf. gui/CrtParams.h). Un preset (--crt-preset / applyCrtPreset)
    // n'est qu'un raccourci qui écrit ces mêmes clés numériques.
    else if (line.rfind("crt=", 0) == 0) { c.crt = (line.substr(4) == "1"); c.crtSet = true; }
    else if (line.rfind("crt_bright=", 0)  == 0) c.crtParams.brightness  = crtF(line.substr(11), -0.5f, 0.5f, 0.0f);
    else if (line.rfind("crt_contrast=", 0) == 0) c.crtParams.contrast   = crtF(line.substr(13), 0.5f, 1.5f, 1.0f);
    else if (line.rfind("crt_sat=", 0)     == 0) c.crtParams.saturation  = crtF(line.substr(8), 0.0f, 2.0f, 1.0f);
    else if (line.rfind("crt_hue=", 0)     == 0) c.crtParams.hue         = crtF(line.substr(8), -0.5f, 0.5f, 0.0f);
    else if (line.rfind("crt_sharp=", 0)   == 0) c.crtParams.sharpness   = crtF(line.substr(10), 0.0f, 1.0f, 0.5f);
    else if (line.rfind("crt_persist=", 0) == 0) c.crtParams.persistence = crtF(line.substr(12), 0.0f, 0.98f, 0.4f);
    else if (line.rfind("crt_scanlines=", 0) == 0) c.crtParams.scanlines = crtF(line.substr(14), 0.0f, 1.0f, 0.25f);
    else if (line.rfind("crt_barrel=", 0)  == 0) c.crtParams.barrel      = crtF(line.substr(11), 0.0f, 0.30f, 0.025f);
    else if (line.rfind("crt_mask=", 0)    == 0) c.crtParams.shadowMask  = static_cast<neost::CrtParams::ShadowMask>(
                              std::clamp(configInt(line.substr(9)), 0, 3));
    else if (line.rfind("crt_maskstr=", 0) == 0) c.crtParams.shadowMaskStrength = crtF(line.substr(12), 0.0f, 1.0f, 0.5f);
    else if (line.rfind("crt_lumgain=", 0) == 0) c.crtParams.luminanceGain = crtF(line.substr(12), 1.0f, 2.0f, 1.0f);
    else if (line.rfind("crt_center=", 0)  == 0) c.crtParams.centerLighting = crtF(line.substr(11), 0.5f, 1.0f, 1.0f);
    else if (line.rfind("crt_gamma=", 0)   == 0) c.crtParams.phosphorGamma  = crtF(line.substr(10), 0.6f, 2.6f, 1.0f);
}
Config loadConfig(const std::string& exeDir) {
    Config c;
    const std::string path = cfgPath(exeDir);
    std::error_code ec;
    std::ifstream f;
    if (fs::is_regular_file(path, ec)) f.open(neost::u8::path(path));
    if (!f.is_open() && fs::is_regular_file("neost.cfg", ec)) f.open("neost.cfg");
    std::string line;
    while (std::getline(f, line)) parseConfigLine(c, line);
    return c;
}

// Sérialise `w` en « clé=valeur ». `full` = le neost.cfg complet ; false = un PROFIL
// nommé, qui laisse dehors ce qui n'appartient pas à un jeu de réglages :
//   · rtc= / rtc_saved=  → état de la machine, pas un réglage ;
//   · kiosk_romdir=      → déploiement de la borne, propre à l'installation ;
//   · showXxx= / dock= / uiVersion= → disposition de l'interface (cousins d'imgui.ini) :
//     charger un profil ne doit pas déplacer les fenêtres de l'utilisateur.
// Tout ce qui n'est PAS écrit ici reste donc inchangé au chargement d'un profil
// (cf. parseConfigLine) — les deux fonctions se répondent, ne toucher qu'ensemble.
// Une valeur s'écrit sur UNE ligne (2026-11-12). Un nom de fichier peut légalement
// contenir '\n' sous macOS et Linux : écrit tel quel, « disk=/tmp/x.st\nmachine=megaste »
// INJECTAIT des clés au relu (la disquette perdue, la machine changée). Une telle
// valeur est refusée — écrite VIDE, et dite — plutôt qu'échappée : aucun lecteur
// (GUI, headless --from-cfg, profils) n'aurait su la relire.
static std::string oneLine(const std::string& v) {
    if (v.find_first_of("\r\n") == std::string::npos) return v;
    neost::log::err("[cfg] value with a line break not saved: \"%s\"\n", v.c_str());
    return std::string();
}

void writeConfigKeys(std::ostream& f, const Config& w, bool full) {
    f << "rom=" << oneLine(w.rom) << "\ndisk=" << oneLine(w.disk) << "\ndiskb=" << oneLine(w.diskb)
      << "\ncart=" << oneLine(w.cart)
      << "\ngemdos=" << oneLine(w.gemdos) << "\ngemdos_ro=" << (w.gemdosRo ? 1 : 0) << "\nacsi=" << oneLine(w.acsi) << "\nscsi=" << oneLine(w.scsi)
      << "\nide=" << oneLine(w.ide) << "\nide2=" << oneLine(w.ide2)
      << "\nide_order=" << oneLine(w.ideOrder) << "\nide2_order=" << oneLine(w.ide2Order);
    // Un profil s'applique à une session déjà ouverte : signaler les lecteurs et
    // les cibles absents pour qu'ils remplacent la configuration de cette session.
    for (size_t id = 1; id < w.scsiIds.size(); ++id)
        if (!full || !w.scsiIds[id].empty()) f << "\nscsi" << id << "=" << oneLine(w.scsiIds[id]);
    for (size_t unit = 0; unit < w.ideCd.size(); ++unit) {
        if (w.ideCd[unit]) f << (unit ? "\nide2_cd=" : "\nide_cd=") << oneLine(w.ideCdIso[unit]);
        else if (!full) f << (unit ? "\nide2_cd_off=1" : "\nide_cd_off=1");
    }
    if (w.scsiCdId >= 0 && w.scsiCdId <= 6) f << "\nscsi_cd=" << w.scsiCdId << ":" << oneLine(w.scsiCdIso);
    else if (!full) f << "\nscsi_cd=";
    if (w.cdAudio == "mic" || w.cdAudio == "off" || w.cdAudio == "audioin") f << "\ncd_audio=" << w.cdAudio;
    else if (!full) f << "\ncd_audio=line";
    f
      << "\nmodem=" << (w.modem ? 1 : 0)
      << "\nmodem_port=" << oneLine(w.modemPort)
      << "\nmodem_listen=" << oneLine(w.modemListen)
      << "\nmidi_loopback=" << (w.midiLoopback ? 1 : 0)
      << "\nmidi_net=" << oneLine(w.midiNet)
      << "\nmidi_out_gm=" << (w.midiOutGm ? 1 : 0)
      << "\ngm_soundfont=" << oneLine(w.gmSoundFont)
      << "\nmidi_out_port=" << (w.midiOutPort ? 1 : 0)
      << "\nmidi_lead_ms=" << w.midiLeadMs
      << "\nmidi_mtc=" << w.midiMtc

      << "\nmidi_out_mt32=" << (w.midiOutMt32 ? 1 : 0)
      << "\nmt32_roms=" << oneLine(w.mt32Roms)
      << "\nmt32_model=" << oneLine(w.mt32Model)
      << "\nmix_ym=" << w.mixYm << "\nmix_dma=" << w.mixDma
      << "\nmix_drive=" << w.mixDrive << "\nmix_mt32=" << w.mixMt32
      << "\nmix_gm=" << w.mixGm
      << "\ndongle=" << oneLine(w.dongle)
      << "\njoy0=" << oneLine(w.joy0) << "\njoy1=" << oneLine(w.joy1) << "\nrs232=" << oneLine(w.rs232)
      << "\nprinter=" << oneLine(w.printer) << "\ncartbutton=" << oneLine(w.cartbutton)
      << "\nmix_dac=" << w.mixDac
      << "\nauto_dongle=" << (w.autoDongle ? 1 : 0)
      << "\nethernec=" << (w.ethernec ? 1 : 0)
      << "\nnetusbee=" << (w.netusbee ? 1 : 0)
      << "\nusb1=" << oneLine(w.usb1) << "\nusb2=" << oneLine(w.usb2)
      << "\nnat=" << (w.slirp ? 1 : 0)
      << "\nnat_restricted=" << (w.natRestricted ? 1 : 0)
      << "\nnat_allow_loopback=" << (w.natAllowLoopback ? 1 : 0)
      << "\nnat_forwards=" << oneLine(w.natForwards)
      << "\nnet_allow_domains=" << oneLine(w.netAllowDomains)
      << "\nultrasatan=" << (w.ultrasatan ? 1 : 0)
      << "\nsd2=" << oneLine(w.sd2)
      << "\nmono=" << (w.mono ? 1 : 0)
      << "\ncpu=" << oneLine(w.cpu) << "\nmachine=" << oneLine(w.machine) << "\nmem=" << oneLine(w.mem)
      << "\ntt_ram=" << (w.ttRamMiB > 0 ? std::to_string(w.ttRamMiB) + "m" : std::string("0"))
      << "\ntt_floppy=" << (w.ttFloppyDd ? "dd" : "hd")
      << "\nfpu=" << (w.fpu ? 1 : 0)
      << "\nfpu_model=" << (w.fpuModel == "68881" ? "68881" : "68882")
      << "\nfalcon_cpu=" << oneLine(w.falconCpu)
      << "\nfalcon_cpu_mhz=" << w.falconCpuMhz
      << "\nfalcon_monitor=" << oneLine(w.falconMonitor)
      << "\nfalcon_output=" << oneLine(w.falconOutput)
      << "\ntt_output=" << oneLine(w.ttOutput)
      << "\nquartz=" << oneLine(w.quartz)
      << "\nwakestate=" << w.wakeState
      << "\njoyport=" << w.joyport
      << "\njoymap=" << oneLine(w.joymap)
      << "\nport0=" << oneLine(w.port0)
      << "\njoydeadzone=" << w.joydeadzone << "\nfastfdc=" << (w.fastfdc ? 1 : 0)
      << "\nreal_keyboard=" << (w.realKeyboard ? 1 : 0)
      << "\nste_pads=" << (w.stePads ? 1 : 0)
      << "\nvolume=" << w.volume
      << "\naudio_latency_ms=" << w.audioLatencyMs
      << "\ndrivesound=" << (w.driveSound ? 1 : 0)
      << "\ndrivesound_set=" << (w.driveSoundSet == "mame" ? "mame" : "steem")
      << "\nrewind=" << (w.rewind ? 1 : 0) << "\n";
    // Appareils MIDI hôtes : UNE ligne par liste. Toujours écrites, même vides —
    // c'est ce qui permet à un profil d'EFFACER le studio, là où une clé absente
    // laisserait en place celui d'avant.
    f << "midi_out_devices=";
    for (std::size_t i = 0; i < w.midiOutDevices.size(); ++i)
        f << (i ? ";" : "") << escapeField(w.midiOutDevices[i].name) << '|'
          << formatChannelMask(w.midiOutDevices[i].channels) << '|'
          << escapeField(w.midiOutDevices[i].uid);
    f << "\nmidi_in_devices=";
    for (std::size_t i = 0; i < w.midiInDevices.size(); ++i) {
        f << (i ? ";" : "") << escapeField(w.midiInDevices[i].name) << '|'
          << w.midiInDevices[i].channel << '|' << escapeField(w.midiInDevices[i].uid);
        // Le 4e champ n'est écrit QUE s'il porte des zones : un studio sans splitter
        // garde, octet pour octet, la ligne qu'il avait avant son introduction.
        if (!w.midiInDevices[i].zones.empty())
            f << '|' << escapeField(neost::midi::formatZones(w.midiInDevices[i].zones));
    }
    f << "\n";
    if (full) {
        for (const auto& [disk, rom] : w.libraryBootRom)
            f << "library_boot=" << std::quoted(oneLine(disk)) << ' ' << std::quoted(oneLine(rom)) << "\n";
        for (const auto& path : w.libraryFavorites) f << "library_favorite=" << oneLine(path) << "\n";
        for (const auto& path : w.libraryRecent) f << "library_recent=" << oneLine(path) << "\n";
        for (const auto& item : w.watches) f << "watch=" << oneLine(item) << "\n";
        f << "showHex=" << (w.showHex ? 1 : 0)
          << "\nshowCpu=" << (w.showCpu ? 1 : 0)
          << "\nshowBitmap=" << (w.showBitmap ? 1 : 0)
          << "\nshowPaint=" << (w.showPaint ? 1 : 0)
          << "\npaint_zoom=" << w.paintZoom
          << "\npaint_grid=" << (w.paintGrid ? 1 : 0)
          << "\nshowChips=" << (w.showChips ? 1 : 0)
          << "\nshowHeat=" << (w.showHeat ? 1 : 0)
          << "\nshowWatch=" << (w.showWatch ? 1 : 0)
          << "\nheatmap=" << w.heatOpts
          << "\nshowJoy=" << (w.showJoy ? 1 : 0)
          << "\nshowKbd=" << (w.showKbd ? 1 : 0)
          << "\nshowPrinter=" << (w.showPrinter ? 1 : 0)
          << "\nprinter_fx80=" << (w.printerFx80 ? 1 : 0)
          << "\nprinter_model=" << oneLine(w.printerModel)
          << "\nshowCfg=" << (w.showCfg ? 1 : 0)
          << "\nshowFloppy=" << (w.showFloppy ? 1 : 0)
          << "\nuiVersion=" << w.uiVersion
          << "\nui_welcome=" << (w.uiWelcomeAlways ? 1 : 0)
          << "\nui_accent=" << oneLine(w.uiAccent);
        if (w.uiScale > 0.0f) f << "\nui_scale=" << w.uiScale;
        f << "\ndock=" << (w.dock ? 1 : 0) << "\n";
    }
    f << "mousespeed=" << w.mouseSpeed << "\n";
    f << "mouse_click_capture=" << (w.clickCapture ? 1 : 0) << "\n";
    f << "desktop_mouse=" << (w.desktopMouse ? 1 : 0) << "\n";
    f << "autozoom=" << (w.autoZoom ? 1 : 0)
      << "\npicture_ratio=" << w.pictureRatio
      << "\ncrt=" << (w.crt ? 1 : 0)
      << "\ncrt_bright=" << w.crtParams.brightness
      << "\ncrt_contrast=" << w.crtParams.contrast
      << "\ncrt_sat=" << w.crtParams.saturation
      << "\ncrt_hue=" << w.crtParams.hue
      << "\ncrt_sharp=" << w.crtParams.sharpness
      << "\ncrt_persist=" << w.crtParams.persistence
      << "\ncrt_scanlines=" << w.crtParams.scanlines
      << "\ncrt_barrel=" << w.crtParams.barrel
      << "\ncrt_mask=" << static_cast<int>(w.crtParams.shadowMask)
      << "\ncrt_maskstr=" << w.crtParams.shadowMaskStrength
      << "\ncrt_lumgain=" << w.crtParams.luminanceGain
      << "\ncrt_center=" << w.crtParams.centerLighting
      << "\ncrt_gamma=" << w.crtParams.phosphorGamma << "\n";
    if (full) {
        f << "workstation_natfeats=" << (w.workstationNatFeats ? 1 : 0)
          << "\nworkstation_fvdi=" << (w.workstationVdi ? 1 : 0)
          << "\nworkstation_nova=" << (w.workstationNova ? 1 : 0)
          << "\nworkstation_hostfs=" << oneLine(w.workstationHostFs)
          << "\nworkstation_fast_boot=" << (w.workstationFastBoot ? 1 : 0)
          << "\nworkstation_help_shown=" << (w.workstationHelpShown ? 1 : 0) << "\n";
        for (const auto& [id, dir] : w.workstationDirs)
            if (!dir.empty()) f << "workstation_dir_" << oneLine(id) << "=" << oneLine(dir) << "\n";
        f << "rtc=" << oneLine(w.rtc) << "\nrtc_saved=" << w.rtcSaved << "\n";
        if (!w.ttNvram.empty()) f << "tt_nvram=" << oneLine(w.ttNvram) << "\n";
        if (!w.falconNvram.empty()) f << "falcon_nvram=" << oneLine(w.falconNvram) << "\n";
        // Dossiers ROM additionnels (0..N) : une ligne kiosk_romdir= par dossier.
        for (const auto& d : w.romDirs) f << "kiosk_romdir=" << oneLine(d) << "\n";
    }
}

Config persistableConfig(const Config& c, const EnvOverrides& o) {
    Config w = c;
    if (!o.gemdos.empty() && w.gemdos == o.gemdos) {
        w.gemdos = o.savedGemdos;
        // Cartouche système du HD → cart= lu vide en séance : rendre celle du fichier.
        // (Tant que la surcharge GEMDOS tient, aucune cartouche ne peut avoir été
        // montée — le montage d'une cartouche démonte le HD et change gemdos=.)
        if (w.cart.empty()) w.cart = o.savedCart;
    }
    if (!o.acsi.empty() && w.acsi == o.acsi) w.acsi = o.savedAcsi;
    return w;
}

// A12 : créer le dossier utilisateur au premier enregistrement. L'écriture et le
// remplacement partagent le temporaire exclusif des images et des états NeoST.
bool writeConfigAtomic(const std::string& finalPath, const Config& w, bool full,
                       bool cwdFallback, std::string& err) {
    err.clear();
    const fs::path parent = fs::path(finalPath).parent_path();
    std::error_code ec;
    if (!parent.empty()) fs::create_directories(parent, ec);
    std::ostringstream stream;
    writeConfigKeys(stream, w, full);
    if (!stream) { err = "cannot encode (" + finalPath + ")"; return false; }
    const std::string contents = stream.str();
    const auto* data = reinterpret_cast<const uint8_t*>(contents.data());
    if (hostfile::replaceContents(finalPath, data, contents.size(), err)) return true;
    err = "cannot save (" + finalPath + "): " + err;

    // Un fichier déjà présent serait relu en priorité au prochain lancement.
    // Garder le repli historique uniquement en l'absence de la destination.
    if (cwdFallback && !hostfile::sameFile(finalPath, "neost.cfg")) {
        const auto status = fs::symlink_status(finalPath, ec);
        if (status.type() == fs::file_type::not_found || ec == std::errc::not_a_directory) {
            std::string fallbackError;
            if (hostfile::replaceContents("neost.cfg", data, contents.size(), fallbackError)) {
                err.clear();
                return true;
            }
            err += "; cannot save (neost.cfg): " + fallbackError;
        }
    }
    return false;
}

// ─────────────────────────────────────────────────────────────────────────────
// PROFILS DE RÉGLAGES NOMMÉS — dossier profiles/, un fichier .cfg par profil, au
// MÊME format que neost.cfg (cf. writeConfigKeys/parseConfigLine). neost.cfg reste
// la configuration COURANTE, écrite automatiquement à chaque changement ; un profil
// est une photo nommée qu'on rappelle plus tard (« 520 ST + TOS 1.02 + ma démo »).
// Charger un profil = repartir de la config courante et lui appliquer les lignes du
// fichier : ce qu'un profil ne dit pas ne change pas. Réservé à l'interface (le
// headless n'a pas de notion de profil) → sous garde ImGui pour ne pas laisser de
// fonctions inutilisées dans une compilation sans GUI.
// ─────────────────────────────────────────────────────────────────────────────
// Dossier des profils : à côté du chemin de configuration choisi au démarrage.
// Seul l'enregistrement d'un profil crée le dossier.
std::string profilesDir(const std::string& exeDir) {
    // A36 : les profils suivent le neost.cfg RETENU — sinon on écrirait des profils
    // que la config ne retrouverait pas (config utilisateur d'un côté, profils à
    // côté du binaire de l'autre). Un dossier `profiles` déjà utilisé à côté du
    // binaire garde la priorité : on ne déplace pas les profils de quelqu'un.
    const std::string legacy = exeDir + "/../profiles";
    std::error_code ec;
    if (fs::is_directory(legacy, ec)) return legacy;
    return neost::cfgpath::profilesDirFor(cfgPath(exeDir));
}

// Nom saisi → nom de FICHIER sûr. Le champ est libre : sans ce filtre, « ../neost.cfg »
// ou un nom contenant « / » écrirait HORS du dossier des profils. On ne garde donc pas
// une liste blanche de lettres (elle mangerait les accents, « Démos » → « Dmos ») : on
// retire les séparateurs de chemin, les caractères de contrôle et les réservés Windows,
// puis les points et espaces de bord (« .. », fichiers cachés, noms refusés par Windows).
// Renvoie "" si rien d'utilisable ne reste — l'appelant refuse alors d'écrire.
std::string profileFileName(const std::string& in) {
    static const std::string kBanned = "/\\:*?\"<>|";
    std::string out;
    for (unsigned char ch : in) {
        if (ch < 0x20 || ch == 0x7f) continue;
        if (kBanned.find(char(ch)) != std::string::npos) continue;
        out += char(ch);
    }
    while (!out.empty() && (out.front() == ' ' || out.front() == '.')) out.erase(out.begin());
    if (out.size() > 64) {
        // ImGui fournit de l'UTF-8 : si le premier octet exclu est une suite,
        // retirer aussi le début du caractère, sinon le nom devient illisible.
        std::size_t end = 64;
        while (end > 0 && (static_cast<unsigned char>(out[end]) & 0xc0) == 0x80) --end;
        out.resize(end);
    }
    while (!out.empty() && (out.back()  == ' ' || out.back()  == '.')) out.pop_back();
    return out;
}

// Profils présents, triés sans tenir compte de la casse. Itération MANUELLE comme les
// pages Disquettes/Cartouche : l'incrément d'un range-for LANCE filesystem_error si le
// dossier devient illisible en cours de parcours, et rien ne l'attrape ici.
std::vector<std::string> listProfiles(const std::string& dir) {
    std::vector<std::string> names;
    std::error_code ec;
    fs::directory_iterator it(dir, fs::directory_options::skip_permission_denied, ec), end;
    while (!ec && it != end) {
        std::error_code ec2;
        if (it->is_regular_file(ec2) && it->path().extension() == ".cfg")
            names.push_back(it->path().stem().string());
        it.increment(ec);
    }
    std::sort(names.begin(), names.end(), [](const std::string& a, const std::string& b) {
        return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end(),
                                            [](unsigned char x, unsigned char y) {
                                                return std::tolower(x) < std::tolower(y);
                                            });
    });
    return names;
}

static bool isStateSetupKey(const std::string& line) {
    static const char* const kKeys[] = {"rom", "disk", "diskb", "cart", "gemdos", "gemdos_ro", "acsi", "scsi", "scsi1", "scsi2",
        "scsi3", "scsi4", "scsi5", "scsi6", "ide", "ide2", "ide_order", "ide2_order", "ide_cd", "ide2_cd", "ide_cd_off",
        "ide2_cd_off", "scsi_cd", "cd_audio", "dongle", "joy0", "joy1", "rs232", "printer", "cartbutton", "ethernec", "netusbee",
        "usb1", "usb2", "ultrasatan", "sd2", "mono", "cpu", "machine", "mem", "tt_ram", "tt_floppy", "fpu", "fpu_model",
        "falcon_cpu", "falcon_cpu_mhz", "falcon_monitor", "quartz", "wakestate", "fastfdc", "real_keyboard", "ste_pads"};
    const std::string key = line.substr(0, line.find('='));
    return std::find(std::begin(kKeys), std::end(kKeys), key) != std::end(kKeys);
}

std::string stateSetupText(const Config& c) {
    std::ostringstream all;
    writeConfigKeys(all, c, /*full=*/false);
    std::istringstream in(all.str());
    std::string out, line;
    while (std::getline(in, line)) if (isStateSetupKey(line)) out += line + "\n";
    return out;
}

bool loadStateSetup(const std::string& path, Config& c) {
    std::ifstream f(neost::u8::path(path));
    if (!f) return false;
    Config next = c;
    bool any = false;
    std::string line;
    while (std::getline(f, line)) {
        trimConfigLine(line);
        if (!isStateSetupKey(line)) continue;
        parseConfigLine(next, line);
        any = true;
    }
    if (any) c = next;
    return any;
}

bool saveProfile(const std::string& dir, const std::string& name,
                        const Config& c, std::string& err) {
    std::error_code ec;
    fs::create_directories(dir, ec);
    if (!fs::is_directory(dir, ec)) { err = "cannot create " + dir; return false; }
    return writeConfigAtomic(dir + "/" + name + ".cfg", c, /*full=*/false, /*cwdFallback=*/false, err);
}

// Applique le profil PAR-DESSUS `c` (déjà rempli avec la config courante) : les clés
// qu'un profil n'écrit pas (horloge, disposition de l'interface) restent telles quelles.
bool loadProfileInto(const std::string& dir, const std::string& name, Config& c) {
    const fs::path path = dir + "/" + name + ".cfg";
    std::error_code ec;
    if (!fs::is_regular_file(path, ec)) return false;
    std::ifstream f(neost::u8::path(path));
    if (!f) return false;
    Config next = c;
    std::string line;
    bool inputDeclared = false, outputDeclared = false;
    while (std::getline(f, line)) {
        trimConfigLine(line);
        if (line.rfind("library_favorite=", 0) == 0 || line.rfind("library_recent=", 0) == 0 ||
            line.rfind("library_boot=", 0) == 0 || line.rfind("workstation_", 0) == 0) continue;
        // Les clés MIDI historiques sont répétables dans le fichier, mais le
        // premier appareil d'un profil inaugure une nouvelle liste.
        if (line.rfind("midi_in_devices=", 0) == 0) inputDeclared = true;
        if (line.rfind("midi_out_devices=", 0) == 0) outputDeclared = true;
        if (!inputDeclared && line.rfind("midi_in_device=", 0) == 0) {
            next.midiInDevices.clear();
            inputDeclared = true;
        }
        if (!outputDeclared && line.rfind("midi_out_device=", 0) == 0) {
            next.midiOutDevices.clear();
            outputDeclared = true;
        }
        if ((!inputDeclared && line.rfind("midi_in_channel=", 0) == 0) ||
            (!outputDeclared && line.rfind("midi_out_channels=", 0) == 0)) continue;
        parseConfigLine(next, std::move(line));
    }
    if (!f.eof() || f.bad()) return false;
    c = std::move(next);
    return true;
}

bool deleteProfile(const std::string& dir, const std::string& name) {
    std::error_code ec;
    return fs::remove(fs::path(dir) / (name + ".cfg"), ec) && !ec;
}

}  // namespace neost::appconfig
