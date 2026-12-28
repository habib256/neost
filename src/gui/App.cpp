// =============================================================================
//  App.cpp — l'instance unique de l'état du frontend (cf. App.hpp).
//
//  Statique de FONCTION et non objet global : sa construction est alors ordonnée
//  par le premier appel, et non par l'ordre d'initialisation entre unités de
//  compilation — qui n'est pas spécifié. App contient des std::string, des
//  std::vector et une CrtEffectStack : un ordre subi finirait par se voir.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "Workstation.hpp"
#include "gui/NfClipboard.hpp"
#include "gui/App.hpp"
#include "gui/DockLayout.hpp"   // onglets au premier plan à travers le plein écran
#include "util/Log.hpp"
#include "gui/MachineSummary.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <vector>

#include <GLFW/glfw3.h>

#include "audio/Audio.hpp"
#include "audio/DriveSound.hpp"
#include "audio/MidiInHost.hpp"
#include "audio/MidiOutHost.hpp"
#include "audio/Mt32Synth.hpp"
#include "audio/GmSynth.hpp"
#include "core/Machine.hpp"
#include "core/VideoGlue.hpp"   // glue::envWakeState (NEOST_WS)
#include "core/MachinePresets.hpp"
#include "core/TosChoice.hpp"     // pickTosForMachine du cœur (roms/ de l'utilisateur)
#include "gui/InputCallbacks.hpp"
#include "gui/KeyboardWindow.hpp"
#include "gui/StKeys.hpp"
#include "gui/StScreenView.hpp"
#include "net/NetBackend.hpp"
#include "util/HostPath.hpp"   // chemins hôte : UNE définition d'« absolu »
#include "util/RomProbe.hpp"   // en-tête TOS (glisser-déposer, argument positionnel)
#include "util/ArchiveDisks.hpp"   // disquettes d'archive extraites une fois
#include "util/ConfigPath.hpp"     // dossier des bureaux Workstation de l'utilisateur
#include "util/WorkstationStarter.hpp"
#include "gui/FileDialog.hpp"
#include "net/NatBackend.hpp"
#include "net/MidiRing.hpp"    // déclarations seules sans NEOST_WITH_NET (unique_ptr complet)
#ifdef NEOST_WITH_NET
#include "net/HayesModem.hpp"
#endif
#include "imgui.h"

namespace fs = std::filesystem;
using namespace neost::appconfig;

// Les périphériques hôtes sont des types INCOMPLETS dans App.hpp (unique_ptr) :
// leurs destructeurs doivent être instanciés ICI, où ils sont complets.
App::App() = default;
App::~App() = default;

App& app() {
    static App instance;
    return instance;
}

// Identifiants dongle= de neost.cfg, dans l'ordre de CartridgeKey::Model.
static const char* const kDongleIds[] = { "", "cubase2", "cubase3", "auto", "notator" };
static CartridgeKey::Model dongleFromId(const std::string& s) {
    for (int i = 1; i < 5; ++i) if (s == kDongleIds[i]) return CartridgeKey::Model(i);
    return CartridgeKey::Model::None;
}

// Auto-plug accordé à l'image du lecteur A (cf. App.hpp). Deux règles, et leur pourquoi :
//  · Changer de disquette ne déplace JAMAIS une clé. Une vraie clé reste dans son port
//    quand on insère le disque 2 de Cubase ; l'ancienne version la retirait puis la
//    rebranchait à chaque montage — remise à zéro de sa machine d'états en plein
//    programme, bascules désynchronisées de celles que Cubase avait déjà lues.
//  · Le retrait n'a lieu qu'au reset machine explicite : c'est là que l'utilisateur
//    change de programme, et qu'une clé Leader Board oubliée sur le port 1 (HAUT+BAS
//    forcés, cf. PortDevices::joyOverlay) casserait la manette du jeu suivant.
//    On ne retire que ce que l'auto-plug a posé ET qui n'a pas bougé depuis : la page
//    Dongles reste souveraine.
std::string autoDongleSync(App& A, Machine& machine, Config& cfg,
                           const std::string& image, bool atReset, bool& changed) {
    changed = false;
    std::vector<neost::DongleRule> rules;
    if (cfg.autoDongle && !image.empty())
        rules = neost::matchDongleRules(A.loadDongleTable(), image);
    std::string* slots[] = { &cfg.joy0, &cfg.joy1, &cfg.rs232, &cfg.printer, &cfg.cartbutton };
    if (atReset) {
        for (int p = 0; p < int(PortDevices::Port::Count); ++p) {
            const PortDevices::Device d = A.autoPortDev[p];
            if (d == PortDevices::Device::None) continue;
            bool stillWanted = false;
            for (const auto& r : rules)
                if (!r.cart && int(r.port) == p && r.dev == d) stillWanted = true;
            if (stillWanted) continue;                                   // même image, même clé : on n'y touche pas
            A.autoPortDev[p] = PortDevices::Device::None;
            if (machine.ports.at(PortDevices::Port(p)) != d) continue;   // l'utilisateur l'a changé
            machine.plugPort(PortDevices::Port(p), PortDevices::Device::None);
            slots[p]->clear();
            changed = true;
        }
        if (A.autoCartKey != CartridgeKey::Model::None) {
            const CartridgeKey::Model k = A.autoCartKey;
            bool stillWanted = false;
            for (const auto& r : rules) if (r.cart && r.key == k) stillWanted = true;
            if (!stillWanted) {
                A.autoCartKey = CartridgeKey::Model::None;
                if (machine.dongle.model() == k) {
                    machine.setDongle(CartridgeKey::Model::None);
                    cfg.dongle.clear();
                    changed = true;
                }
            }
        }
    }
    // Ce que l'image désigne : les emplacements LIBRES seulement, et rien n'est
    // rebranché s'il est déjà là (setDongle/plugPort remettraient l'appareil à zéro).
    std::string plugged;
    for (const auto& r : rules) {
        if (r.cart) {
            if (machine.dongle.model() == r.key) continue;
            if (machine.dongle.attached() || !machine.setDongle(r.key)) continue;
            cfg.dongle = kDongleIds[int(r.key)]; A.autoCartKey = r.key; changed = true;
            plugged += std::string(plugged.empty() ? "" : ", ") + "cartridge key " + cfg.dongle;
        } else {
            if (machine.ports.at(r.port) == r.dev) continue;
            if (machine.ports.at(r.port) != PortDevices::Device::None || !machine.plugPort(r.port, r.dev)) continue;
            *slots[int(r.port)] = PortDevices::id(r.dev);
            A.autoPortDev[int(r.port)] = r.dev; changed = true;
            plugged += std::string(plugged.empty() ? "" : ", ") + PortDevices::label(r.dev) + " on " + PortDevices::portId(r.port);
        }
    }
    return plugged;
}

// Résout un chemin de données indépendamment du répertoire courant : tel quel,
// puis relatif au répertoire de l'exécutable (utile quand on lance depuis build/).
// std::filesystem et non stat() : <sys/stat.h> n'existe pas partout, et la
// surcharge à error_code ne LANCE jamais (un chemin illisible = « absent »).
bool fileExists(const std::string& p) {
    std::error_code ec;
    return std::filesystem::exists(p, ec) && !ec;
}

// Modèle requis par un TOS incompatible avec le profil demandé, sinon
// nullptr — même règle que Bus::loadTos (tosUnsupportedMachine, MachineType.hpp).
const char* tosFileUnsupportedMachine(const std::string& p, MachineType model) {
    std::error_code ec;
    const std::uintmax_t n = fs::file_size(p, ec);
    if (ec) return nullptr;
    uint8_t h[0x30] = {};
    std::ifstream f(p, std::ios::binary);
    if (!f) return nullptr;
    f.read(reinterpret_cast<char*>(h), sizeof h);
    const std::size_t got = static_cast<std::size_t>(f.gcount());
    if (machineHas68030(model) && (n != 512u * 1024u || got < 12 ||
        h[8] != 0 || h[9] != 0xE0 || h[10] != 0 || h[11] != 0))
        return model == MachineType::Tt ? "512 KB TT ROM at $E00000" : "512 KB Falcon ROM at $E00000";
    return tosUnsupportedMachine(tosHeaderVersion(h, got), tosHeaderIsEmuTos(h, got),
                                 static_cast<std::size_t>(n), model);
}

// Mêmes bornes que Bus::loadTos (1 octet à 1 Mo, la fenêtre ROM à $E00000 ; compatibilité
// avec le modèle demandé) : ce qui passe ici sera chargé, ce qui échoue ici aurait laissé
// l'ancienne ROM en place. Rend "" si chargeable, sinon le message de la barre d'état.
std::string romUnloadableReason(const std::string& p, MachineType model) {
    const std::string name = fs::path(p).filename().string();
    std::error_code ec;
    if (!fs::is_regular_file(p, ec) || ec) return "ROM not found: " + name;
    const std::uintmax_t n = fs::file_size(p, ec);
    if (ec || n == 0 || n > 1024u * 1024u) return "Not a TOS ROM (size): " + name;
    if (const char* m = tosFileUnsupportedMachine(p, model))
        return std::string("Incompatible ROM for ") + machineName(model) + " (" + m + "): " + name;
    return "";
}
bool romLoadable(const std::string& p, MachineType model) { return romUnloadableReason(p, model).empty(); }

// [C] En-tête système du TOS — la règle vit dans util/RomProbe (testée par
// neost-selftest), partagée avec l'argument positionnel du lancement.
bool looksLikeTosHeader(const std::string& path, std::uintmax_t& size) {
    return neost::romprobe::looksLikeTosHeader(path, size);
}
// Un chemin ABSOLU ne se combine avec rien : le préfixer d'un dossier de base est
// exactement ce qui produisait « C:\…\NeoST\C:\Temp\atari » sous Windows (issue #37).
// La règle « absolu » vit dans util/HostPath, seule et testée (tests/selftest_logic.cpp).
std::string resolveData(const std::string& given, const std::string& exeDir) {
    if (neost::hostpath::isAbsolute(given)) return given;
    const std::string cands[] = { given,
                                  neost::hostpath::join(exeDir, given),
                                  neost::hostpath::join(exeDir + "/..", given),
                                  neost::hostpath::join("..", given) };
    for (const auto& c : cands) if (fileExists(c)) return c;
    return given;
}

std::string archiveCacheRoot(const std::string& exeDir) {
    // À côté de neost.cfg (dossier utilisateur), pas sous disks/ : la ludothèque, qui
    // parcourt disks/, ne doit pas lister deux fois les images d'une archive.
    return (std::filesystem::path(cfgPath(exeDir)).parent_path() / "archives").string();
}

std::vector<std::string> archiveDisks(App& A, const std::string& archive, std::string* gemdosDir) {
    namespace ar = neost::archive;
    const std::string name = std::filesystem::path(archive).filename().string();
    std::vector<std::string> disks;
    std::string err = "cannot read the archive";
    const auto cache = archiveCacheRoot(A.exeDir);
    std::string folder;
    const bool ok = gemdosDir ? ar::unpackMedia(archive, cache, disks, folder, &err)
                              : ar::unpackFloppies(archive, cache, disks, &err);
    if (!ok) {
        A.stateMsg = "Cannot mount " + name + ": " + err;
        A.stateMsgFrames = 300;
        std::fprintf(stderr, "[archive] %s: %s\n", archive.c_str(), err.c_str());
        return {};
    }
    if (!folder.empty()) {
        *gemdosDir = std::move(folder);
        std::fprintf(stderr, "[archive] %s: GEMDOS folder %s\n", archive.c_str(), gemdosDir->c_str());
        return {};
    }
    std::fprintf(stderr, "[archive] %s: %zu floppy image(s), first: %s\n", archive.c_str(), disks.size(), disks.front().c_str());
    return disks;
}

std::string mountableFloppy(App& A, const std::string& path, std::string* gemdosDir) {
    if (!neost::archive::isArchiveName(path)) return path;
    const std::vector<std::string> disks = archiveDisks(A, path, gemdosDir);
    if (disks.empty()) return {};
    if (disks.size() > 1) {
        A.stateMsg = std::filesystem::path(path).filename().string() + ": disk 1 of "
                   + std::to_string(disks.size()) + " inserted, the others are in the Disk Library";
        A.stateMsgFrames = 300;
    }
    return disks.front();
}

// Choisit un TOS compatible avec la MACHINE sélectionnée si le ROM courant ne
// convient pas — pour que « choisir Mega STE » donne un VRAI Mega STE. Seul cas
// géré : le Mega STE exige TOS ≥ 2.0x (lui seul programme cache 16 Ko / SCU / 16 MHz).
// Cherche dans roms/ un tos206<pays> (pays du ROM courant), sinon tos206 / tos206us,
// sinon etos256<pays> / etos256us. Renvoie le chemin LOGIQUE (« roms/tos206fr.img »),
// ou "" si le ROM courant convient déjà (ou aucun candidat trouvé). Chaque nom est cherché
// dans roms/, puis dans le roms/ de l'utilisateur (`userRomsDir`, « Install a TOS ») : là,
// le chemin rendu est absolu.
std::string pickTosForMachine(const std::string& machine,
                                     const std::string& curRomLogical,
                                     const std::string& exeDir,
                                     const std::string& romsDir,
                                     const std::string& userRomsDir) {
    if (machine != "megaste") return "";
    { std::ifstream f(resolveData(curRomLogical, exeDir), std::ios::binary);
      if (f) { uint8_t b[2] = {0, 0}; f.seekg(2); f.read(reinterpret_cast<char*>(b), 2);
               if (((b[0] << 8) | b[1]) >= 0x0200          // déjà compatible…
                   && !tosFileUnsupportedMachine(resolveData(curRomLogical, exeDir)))
                   return ""; } }                           // …sauf TOS TT/Falcon
    std::string cc = fs::path(curRomLogical).stem().string();       // ex. "tos162fr"
    cc = (cc.size() >= 2) ? cc.substr(cc.size() - 2) : std::string();
    if (cc.size() != 2 || !std::isalpha((unsigned char)cc[0]) || !std::isalpha((unsigned char)cc[1]))
        cc.clear();
    auto has = [](const std::string& dir, const std::string& n) {
        std::error_code ec;
        return !dir.empty() && fs::is_regular_file(fs::path(dir) / n, ec);
    };
    auto byName = [&](std::initializer_list<std::string> names) -> std::string {
        for (const std::string& cand : names) {
            if (has(romsDir, cand)) return "roms/" + cand;
            if (has(userRomsDir, cand)) return (fs::path(userRomsDir) / cand).string();
        }
        return "";
    };
    // « Install a TOS » garde le nom du fichier déposé : dans le roms/ de l'utilisateur,
    // l'en-tête tranche (même règle que la page ROM, core/TosChoice.hpp). Un TOS d'Atari qu'il
    // a installé passe avant l'EmuTOS de secours.
    auto byHeader = [&]() -> std::string {
        std::error_code ec;
        if (userRomsDir.empty() || !fs::is_directory(userRomsDir, ec)) return "";
        std::vector<fs::path> paths;
        std::vector<neost::TosInfo> infos;
        for (fs::directory_iterator it(userRomsDir, fs::directory_options::skip_permission_denied, ec), end;
             !ec && it != end; it.increment(ec)) {
            std::string ext = it->path().extension().string();
            for (auto& ch : ext) ch = (char)std::tolower((unsigned char)ch);
            neost::TosInfo t;
            if ((ext == ".img" || ext == ".rom") && neost::readTosInfo(it->path().string(), t)) {
                paths.push_back(it->path());
                infos.push_back(t);
            }
        }
        neost::TosInfo cur;
        const bool haveCur = neost::readTosInfo(resolveData(curRomLogical, exeDir), cur);
        const int i = neost::pickTosForMachine(MachineType::MegaSte, haveCur ? &cur : nullptr, infos);
        return i < 0 ? std::string() : paths[std::size_t(i)].string();
    };
    std::string pick = byName({"tos206" + cc + ".img", "tos206.img", "tos206us.img"});
    if (pick.empty()) pick = byHeader();
    if (pick.empty()) pick = byName({"etos256" + cc + ".img", "etos256us.img"});
    return pick;
}

void loadRtcFromConfig(Machine& m, const Config& c) {
    if (!c.ttNvram.empty() && !m.bus.ttRtc().loadBatteryImage(c.ttNvram))
        std::fprintf(stderr, "[config] Invalid tt_nvram image, keeping power-on defaults\n");
    if (!c.falconNvram.empty() && !m.bus.falconNvram().loadBatteryImage(c.falconNvram))
        std::fprintf(stderr, "[config] Invalid falcon_nvram image, keeping power-on defaults\n");
    Rtc::DateTime dt;
    if (!c.rtc.empty() && parseRtcConfig(c.rtc, dt)) {
        m.rtc.setDateTime(dt);
        if (c.rtcSaved > 0) {
            const std::time_t now = std::time(nullptr);
            if (now > c.rtcSaved) m.rtc.advanceSeconds(now - c.rtcSaved);
        }
    }
}
void snapshotRtc(Machine& m, Config& c) {
    if (m.machineType() == MachineType::Tt)
        c.ttNvram = m.bus.ttRtc().batteryImage();
    if (m.machineType() == MachineType::Falcon)
        c.falconNvram = m.bus.falconNvram().batteryImage();
    const Rtc::DateTime dt = m.rtc.getDateTime();
    char buf[80];
    std::snprintf(buf, sizeof(buf), "%d,%d,%d,%d,%d,%d,%d",
                  dt.sec, dt.min, dt.hour, dt.wday, dt.day, dt.month, dt.year);
    c.rtc = buf;
    c.rtcSaved = std::time(nullptr);
}
// force=true : écrit la config MÊME en kiosk (normalement figé). Utilisé pour le seul
// réglage que la borne a le droit de persister : le dossier ROM additionnel choisi via
// le menu in-game (le reste de la config kiosk reste identique à ce qui a été chargé).
void saveConfig(App& A, const std::string& exeDir, Config& c, Machine* machine, bool force) {
    if (A.workstationLock) return;                        // session Workstation indépendante
    if (A.harnessRun) return;                             // harnais : zéro écriture, quel que soit l'appelant
    if ((A.kiosk || A.kioskLaunched) && !force) return;   // kiosk : configuration figée — la borne repart toujours identique
    if (machine) snapshotRtc(*machine, c);
    // MODE BORNE : la configuration est FIGÉE, et `force` ne lève ce gel que pour deux
    // réglages d'exploitation — les dossiers ROM et l'affectation des manettes. Mais
    // `force` réécrivait TOUT le fichier depuis la structure en mémoire, or celle-ci a
    // été salie entre-temps (Ctrl+Alt+F10 pose cfg.autoZoom sans passer par ici, et un aller-retour
    // par le bureau rend tous les menus atteignables). La borne repartait donc avec les
    // réglages du dernier visiteur — exactement l'invariant que le gel doit garantir.
    // On repart donc de l'image PRISTINE lue au démarrage, en n'y reportant que les deux
    // champs autorisés. Le déclencheur n'a même pas besoin d'être volontaire : un dossier
    // ROM disparu suffit (auto-purge → saveConfig(A, force=true)).
    const Config* src = &c;
    Config kioskOut;
    if ((A.kiosk || A.kioskLaunched) && force) {
        kioskOut         = A.cfgPristine;
        kioskOut.romDirs = c.romDirs;
        kioskOut.joymap  = c.joymap;
        kioskOut.rtc     = c.rtc;          // horloge : état machine, pas un réglage d'expo
        kioskOut.rtcSaved = c.rtcSaved;
        src = &kioskOut;
    }
    // Surcharges d'environnement (NEOST_GEMDOS_DIR, NEOST_ACSI_IMG) : jamais écrites.
    // (La borne repart de cfgPristine, lu AVANT qu'elles ne s'appliquent.)
    Config envOut = persistableConfig(*src, A.envOverrides);
    // Liste blanche illisible : jamais écrite, la dernière acceptée (ou celle que le
    // fichier portait déjà) reste. NAT et modem sont coupés tant qu'elle n'est pas
    // corrigée ; la réécrire VIDE aurait levé toute limite au lancement suivant.
    envOut.netAllowDomains = A.persistedDomains(envOut.netAllowDomains);
    const Config& w = envOut;
    std::string err;
    if (!writeConfigAtomic(cfgPath(exeDir), w, /*full=*/true, /*cwdFallback=*/true, err))
        std::fprintf(stderr, "[cfg] %s — configuration NOT saved\n", err.c_str());
}

// Table disks/dongles.txt : créée avec les titres connus si absente (jamais en
// borne : config figée), relue à chaque montage (on peut l'éditer à chaud).
std::vector<neost::DongleRule> App::loadDongleTable() {
    App& A = *this;
    const std::string& disksDir = A.disksDir;
    const std::string path = disksDir + "/dongles.txt";
    std::string text;
    if (std::ifstream in(path); in) text.assign(std::istreambuf_iterator<char>(in), {});
    else {
        text = neost::defaultDongleTable();
        if (!A.kiosk) if (std::ofstream out(path); out) out << text;
    }
    return neost::parseDongleTable(text);
}

// Résolution de chemin façon resolveData mais tolérante aux DOSSIERS (le HD
// GEMDOS monte un répertoire ; fs::exists accepte fichiers et dossiers).
std::string App::resolvePath(const std::string& given) {
    App& A = *this;
    const std::string& exeDir = A.exeDir;
    // Absolu = déjà résolu (cf. resolveData et util/HostPath) : c'est le cas du
    // dossier glissé-déposé, qui arrive TOUJOURS en absolu depuis GLFW.
    if (neost::hostpath::isAbsolute(given)) return given;
    const std::string cands[] = { given,
                                  neost::hostpath::join(exeDir, given),
                                  neost::hostpath::join(exeDir + "/..", given),
                                  neost::hostpath::join("..", given) };
    std::error_code ec;
    for (const auto& c : cands) if (fs::exists(c, ec)) return c;
    return given;
}

std::string App::persistedDomains(const std::string& list) {
    if (NatBackend::validDomains(list)) netDomainsSaved = list;
    return netDomainsSaved;
}

// UltraSatan (ultrasatan=/sd2= dans neost.cfg) : interface SD sur les IDs 0-1 —
// slot 1 = l'image acsi= (ID 0), slot 2 = sd2= (ID 1).
void App::usatanApply() {
    App& A = *this;
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    if (!cfg.ultrasatan) {
        if (machine.ultraSatanEnabled()) {
            if (machine.fdc.unmountAcsi(1)) machine.disableUltraSatan();
            else cfg.ultrasatan = true;
        }
        return;
    }
    if (!machine.ultraSatanEnabled()) machine.enableUltraSatan(0);
    if (cfg.sd2.empty()) {
        if (!machine.fdc.unmountAcsi(1)) cfg.sd2 = machine.fdc.acsiMountedPath(1);
    } else {
        const std::string want = A.resolvePath(cfg.sd2);
        if (machine.fdc.acsiMountedPath(1) != want && !machine.fdc.replaceAcsiImage(want, 1))
            cfg.sd2 = machine.fdc.acsiMountedPath(1);
    }
}

#ifdef NEOST_WITH_NET
void App::modemApply(bool on) {
    App& A = *this;
    Machine& machine = *A.machine;
    auto& hayesModem = A.hayesModem;
    // Liste blanche illisible : le modem reste COUPÉ, comme le NAT. Jusqu'au 2026-12-03
    // il était branché quand même, sans aucune limite.
    const bool listOk = NatBackend::validDomains(A.cfg.netAllowDomains);
    if (on && !listOk) {
        A.stateMsg = "Invalid domain allowlist: the modem stays off (Network page)";
        A.stateMsgFrames = 300;
        std::fprintf(stderr, "[modem] off: invalid net_allow_domains '%s'\n", A.cfg.netAllowDomains.c_str());
        A.cfg.modem = on = false;
    }
    // Port effectif (modem_port=, --modem-port du headless) : la machine doit l'avoir. Sinon
    // l'USART du MFP, sans changer la clé : revenir au TT ou au Falcon retrouve le choix.
    const MachineType t = machine.machineType();
    const std::string port = A.cfg.modemPort == "serial1" && t == MachineType::Tt ? "serial1"
                           : A.cfg.modemPort == "modem2" && machineHasScc(t)    ? "modem2" : "st";
    // Un autre port ou une autre écoute : on débranche, puis on rebranche ci-dessous.
    if (hayesModem && (!on || port != A.modemPortBuilt || A.cfg.modemListen != A.modemListenBuilt)) {
        machine.mfp.setSerialSink({});
        machine.mfpTt.setSerialSink({});
        machine.scc.setSerialSink({});
        machine.setRs232LineSink({});
        hayesModem.reset();
    }
    if (on && hayesModem) hayesModem->setAllowedDomains(A.cfg.netAllowDomains);   // profil : sa liste
    if (!on || hayesModem) return;
    if (port == "modem2") {
        // [B] Atari TT030 Hardware Reference Manual, juin 1990, § III.3 : le canal B du SCC
        // est le port « Modem 2 ». Sonnerie : même câblage que le headless.
        std::function<void(bool)> ring = [&machine](bool r) { machine.setModem2RingIndicator(r); };
        hayesModem = std::make_unique<HayesModem>(makeSccModemPort(machine.scc, 1, std::move(ring)));
        HayesModem* m = hayesModem.get();
        machine.scc.setSerialSink([m](int ch, uint8_t b) { if (ch == 1) m->onTx(b); }, 2);   // voie B
    } else if (port == "serial1") {
        // [B] même manuel, § III.4 : Serial 1 = USART du MFP-2, trois fils (ni DTR ni DCD).
        hayesModem = std::make_unique<HayesModem>(makeMfpModemPort(machine.mfpTt, false));
        HayesModem* m = hayesModem.get();
        machine.mfpTt.setSerialSink([m](uint8_t b) { m->onTx(b); });
    } else {
        hayesModem = std::make_unique<HayesModem>(machine.mfp);
        HayesModem* m = hayesModem.get();
        machine.mfp.setSerialSink([m](uint8_t b) { m->onTx(b); });
        machine.setRs232LineSink([m](uint8_t a) { m->onPortA(a); });   // DTR, reset
    }
    hayesModem->setAllowedDomains(A.cfg.netAllowDomains);
    A.modemPortBuilt = port;
    A.modemListenBuilt = A.cfg.modemListen;
    if (port != A.cfg.modemPort)
        A.addStateMsg("Modem port " + A.cfg.modemPort + " is not on this machine: modem on the MFP serial port", 300);
    std::fprintf(stderr, "[modem] Hayes modem on %s\n", port == "modem2" ? "Modem 2 (SCC channel B)"
                                                         : port == "serial1" ? "TT Serial 1" : "RS-232 (MFP USART)");
    // Appels entrants (modem_listen=) : une connexion TCP fait sonner le modem (RING, RI).
    int listenPort = 0;
    bool loopbackOnly = true;
    if (!A.cfg.modemListen.empty()) {
        std::string err;
        if (!neost::appconfig::parseModemListen(A.cfg.modemListen, listenPort, loopbackOnly)
            || !hayesModem->listen(listenPort, loopbackOnly, err)) {
            A.addStateMsg("Modem: cannot answer calls on " + A.cfg.modemListen + (err.empty() ? "" : " (" + err + ")"), 300);
            std::fprintf(stderr, "[modem] listen %s failed: %s\n", A.cfg.modemListen.c_str(), err.c_str());
        } else {
            std::fprintf(stderr, "[modem] answers calls on %s:%d\n", loopbackOnly ? "127.0.0.1" : "0.0.0.0",
                         hayesModem->listenPort());
        }
    }
}
#endif

NetBackend* App::neBackend() {
    App& A = *this;
    NatBackend& natNet = *A.natNet;
    NetBackendNull& etherNull = *A.etherNull;
    return natNet.isOpen() ? static_cast<NetBackend*>(&natNet) : &etherNull;
}

void App::natApply(bool on) {
    App& A = *this;
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    NatBackend& natNet = *A.natNet;
    if (on) {
        natNet.close();
        if (!NatBackend::available()) {
            A.stateMsg = "Host networking is disabled (NEOST_WITH_NET=OFF)";
            A.stateMsgFrames = 150;
            cfg.slirp = false;
        } else if (!natNet.open(NatBackend::Options{cfg.natRestricted, cfg.natAllowLoopback,
                                                   cfg.natForwards, cfg.netAllowDomains})) {
            // Même cause, un seul message : il dit aussi que le modem reste coupé.
            const bool list = !NatBackend::validDomains(cfg.netAllowDomains);
            A.stateMsg = list ? "Invalid domain allowlist: NAT and modem stay off (Network page)"
                              : "NAT: " + natNet.lastError();
            A.stateMsgFrames = list ? 300 : 150;
            cfg.slirp = false;
        }
    } else if (!on) {
        natNet.close();
    }
    machine.ne2000.setBackend(A.neBackend());
}

// NetUSBee (netusbee=) = la même NE2000 + l'hôte USB ISP1160 ; exclusif d'EtherNEC
// (un seul montage sur le port cartouche) — netusbee= prime sur ethernec=.
void App::etherApply(bool on) {
    App& A = *this;
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    if (on) {
        if (!machine.bus.cart.empty()) {
            A.stateMsg = "EtherNEC needs the cartridge port free";
            A.stateMsgFrames = 150;
            cfg.ethernec = false;
            return;
        }
        if (machine.netUsbeeEnabled()) return;   // la NE2000 est déjà là (NetUSBee)
        // Même pré-test que pour la cartouche : la clé Steinberg est exclusive de
        // l'EtherNEC (enableEtherNec la refuse). Sans ce message, la case restait
        // cochée alors que rien ne s'activait.
        if (machine.dongle.attached()) {
            A.stateMsg = "EtherNEC needs the cartridge port free (a Steinberg key is plugged)";
            A.stateMsgFrames = 150;
            cfg.ethernec = false;
            return;
        }
        machine.ne2000.setBackend(A.neBackend());
        machine.enableEtherNec();
    } else if (!machine.netUsbeeEnabled()) {
        machine.disableEtherNec();
    }
}

void App::netUsbeeApply(bool on) {
    App& A = *this;
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    if (on) {
        if (!machine.bus.cart.empty()) {
            A.stateMsg = "NetUSBee needs the cartridge port free";
            A.stateMsgFrames = 150;
            cfg.netusbee = false;
            return;
        }
        if (machine.dongle.attached()) {           // cf. etherApply : exclusivité clé/réseau
            A.stateMsg = "NetUSBee needs the cartridge port free (a Steinberg key is plugged)";
            A.stateMsgFrames = 150;
            cfg.netusbee = false;
            return;
        }
        if (!machine.netUsbeeEnabled()) {
            machine.disableEtherNec();
            machine.ne2000.setBackend(A.neBackend());
            machine.enableNetUsbee();
        }
        const std::string specs[2] = {cfg.usb1, cfg.usb2};
        for (unsigned i = 0; i < 2; ++i) {
            UsbDevice::Kind kind; std::string path; bool ro;
            const bool valid = UsbDevice::parseSpec(specs[i], kind, path, ro);
            if (!path.empty()) path = resolveData(path, A.exeDir);
            const auto& current = machine.isp1160.device(i);
            if (valid && current.kind() == kind && current.image() == path && current.readOnly() == ro) continue;
            if (!valid || !machine.isp1160.attach(i, kind, path, ro)) {
                A.stateMsg = "USB port " + std::to_string(i + 1) + ": cannot attach " + specs[i];
                A.stateMsgFrames = 200;
            }
        }
    } else if (machine.netUsbeeEnabled()) {
        machine.disableNetUsbee();
        if (cfg.ethernec) A.etherApply(true);        // EtherNEC seul reprend la NE2000
    }
}

// Réseau → clé cartouche → périphériques des ports : l'ordre du démarrage, désormais
// écrit UNE fois. Le chargement d'un profil le refaisait à la main, dans un autre
// ordre et à moitié : le réseau était branché AVANT que le rebuild ne change la
// cartouche (etherApply voyait l'ancienne, refusait et persistait ethernec=0), la clé
// et les ports du profil n'étaient jamais appliqués (page Dongles cochant une clé
// absente). Or depuis le format de save-state v60 la clé et les ports font partie de
// l'en-tête : `cfg` et la machine en désaccord refusaient des états sans raison
// visible. À appeler APRÈS applyConfig (cartouche et disques durs en place).
// La ROM du clavier appartient à Atari : elle se pose à la main dans roms/, comme un TOS.
bool App::keyboardApply() {
    if (!cfg.realKeyboard) { machine->ikbd.removeMcu(); return true; }
    if (machine->ikbd.hasMcu()) return true;
    for (const char* name : {"ikbd.rom", "IKBD.ROM"})
        if (machine->ikbd.loadMcuRom((fs::path(romsDir) / name).string())) return true;
    cfg.realKeyboard = false;
    stateMsg = "Keyboard ROM not found: put the 4 KB HD6301V1 image in " + romsDir + "/ikbd.rom";
    stateMsgFrames = 300;
    return false;
}

void App::applyPeripherals() {
    App& A = *this;
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    // Clé et réseau s'excluent (même fenêtre du port cartouche, cf. Machine::setDongle).
    // Une clé qui doit partir part AVANT le réseau, sinon etherApply la verrait encore
    // et refuserait ; et quand le réseau est voulu, le réseau prime — comme au
    // démarrage, où il est branché le premier. Une clé déjà en place et toujours
    // voulue n'est pas débranchée : la rebrancher la remettrait à zéro.
    const CartridgeKey::Model wantKey = dongleFromId(cfg.dongle);
    if (machine.dongle.model() != wantKey || cfg.ethernec || cfg.netusbee)
        machine.setDongle(CartridgeKey::Model::None);
#ifdef NEOST_WITH_NET
    A.modemApply(cfg.modem);
#endif
    A.natApply(cfg.slirp);                // AVANT : les applicateurs lisent A.neBackend()
    A.netUsbeeApply(cfg.netusbee);
    A.etherApply(cfg.ethernec);
    // Un refus d'etherApply/netUsbeeApply (cartouche ou HD GEMDOS en place) remet le
    // réglage à faux SANS débrancher une carte d'une session précédente : on aligne
    // le matériel sur le réglage, sinon la NE2000 resterait sous la cartouche.
    if (!cfg.netusbee && machine.netUsbeeEnabled()) machine.disableNetUsbee();
    if (!cfg.ethernec && !cfg.netusbee && machine.ne2000.enabled()) machine.disableEtherNec();
    machine.midi.setLoopback(cfg.midiLoopback);   // fiche MIDI OUT→IN (OFF par défaut)
    // Clé Steinberg (dongle= dans neost.cfg) : /ROM3, cohabite avec le HD GEMDOS.
    if (wantKey != CartridgeKey::Model::None && machine.dongle.model() != wantKey
        && !machine.setDongle(wantKey)) {
        A.stateMsg = "Steinberg key needs the cartridge port free (EtherNEC/NetUSBee)";
        A.stateMsgFrames = 150;
        cfg.dongle.clear();
    }
    // Périphériques des ports (joy0= … cartbutton= dans neost.cfg). Un port déjà garni
    // du bon appareil n'est pas rebranché (même raison que la clé).
    std::string* slots[] = { &cfg.joy0, &cfg.joy1, &cfg.rs232, &cfg.printer, &cfg.cartbutton };
    for (int pi = 0; pi < int(PortDevices::Port::Count); ++pi) {
        PortDevices::Device d = PortDevices::Device::None;
        if (!slots[pi]->empty()) {
            d = PortDevices::fromId(slots[pi]->c_str());
            if (d == PortDevices::Device::None) slots[pi]->clear();   // identifiant inconnu : on oublie
        }
        if (machine.ports.at(PortDevices::Port(pi)) == d) continue;
        if (!machine.plugPort(PortDevices::Port(pi), d))
            slots[pi]->clear();               // connecteur inadapté : on oublie
    }
    machine.psg.setPortBDacGain(cfg.mixDac);
}

// Jusqu'au 2026-12-03 l'avis « MT-32: no ROM folder » (tout lancement sans ROM MT-32)
// effaçait au démarrage celui d'une liste blanche illisible : réseau coupé sans un mot.
void App::addStateMsg(const std::string& msg, int frames) {
    if (stateMsgFrames <= 0) stateMsg.clear();
    if (stateMsg.find(msg) == std::string::npos) stateMsg += (stateMsg.empty() ? "" : "\n") + msg;
    stateMsgFrames = std::max(stateMsgFrames, frames);
}

void App::midiOutApply() {
    App& A = *this;
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    const std::string& exeDir = A.exeDir;
    MidiOutHost& midiOut = *A.midiOut;
    Mt32Synth& mt32 = *A.mt32;
    GmSynth& gm = *A.gm;
    uint32_t& audioRate = A.audioRate;
    // Synthé GM intégré : DLSMusicDevice quand l'OS en a un (macOS), sinon le
    // TinySoundFont vendorisé, mixé dans la sortie comme le MT-32 (cf. GmSynth.hpp).
    // Le synthé système et les ports MIDI ont une sortie indépendante de miniaudio.
    // Le harnais conserve les réglages et laisse les synthés mixés en interne alimenter la capture.
    if (cfg.midiOutGm && !(A.silentRun && MidiOutHost::synthAvailable())) {
        if (MidiOutHost::synthAvailable()) { if (!midiOut.openSynth()) cfg.midiOutGm = false; }
        else if (!gm.isOpen() && !gm.open(resolveData(cfg.gmSoundFont, exeDir), audioRate)) {
            A.addStateMsg("GM synth: " + gm.lastError(), 300);
            std::fprintf(stderr, "[gm] %s\n", gm.lastError().c_str());
            cfg.midiOutGm = false;
        }
    } else { midiOut.closeSynth(); gm.close(); }
    if (cfg.midiOutPort && !A.silentRun) {
        if (!midiOut.openVirtualPort()) {
            cfg.midiOutPort = false;
            A.addStateMsg("MIDI OUT: cannot create the CoreMIDI port (see console)", 300);
        }
    } else midiOut.closeVirtualPort();
    // Destinations MATÉRIELLES (aiguillage par canal). L'échec est SILENCIEUX à
    // dessein : un appareil débranché n'est pas une erreur de configuration, et
    // effacer son nom ferait perdre le réglage au premier câble USB retiré. On le
    // garde, la boucle re-tente, la page affiche « (not connected) ».
    {
        std::vector<MidiOutHost::Dest> want;
        want.reserve(cfg.midiOutDevices.size());
        if (!A.silentRun)
            for (const auto& d : cfg.midiOutDevices) want.push_back({d.name, d.channels, d.uid});
        midiOut.setDestinations(want);
    }
    if (cfg.midiOutMt32) {
        if (!mt32.isOpen() && !mt32.open(resolveData(cfg.mt32Roms, exeDir), audioRate, cfg.mt32Model)) {
            A.addStateMsg("MT-32: " + mt32.lastError(), 300);
            std::fprintf(stderr, "[mt32] %s\n", mt32.lastError().c_str());
            cfg.midiOutMt32 = false;
        }
    } else mt32.close();
    // L'anneau MIDI (midiRingApply) reçoit le même flux : le puits daté est
    // exclusif dans MidiAcia (il passe avant le puits simple), il relaie donc aussi.
    MidiRing* ring = A.midiRing.get();
    if (midiOut.anyOpen() || mt32.isOpen() || gm.isOpen() || ring)
        machine.midi.setMidiSinkTimed([&midiOut, &mt32, &gm, ring](uint8_t b, int64_t c) {
            if (midiOut.anyOpen()) midiOut.byteAt(b, c);
            mt32.byteAt(b, c);
            gm.byteAt(b, c);
#ifdef NEOST_WITH_NET
            if (ring) ring->sendByte(b);
#else
            (void)ring;
#endif
        });
    else machine.midi.setMidiSinkTimed({});
}

// Anneau MIDI sur UDP (MIDI Maze en ligne), le --midi-net du headless : MIDI OUT part
// vers le pair aval, MIDI IN vient de l'amont. Un seul câble DIN IN : l'anneau ouvert
// remplace les appareils MIDI IN hôtes (midiInApply). Pas de reset : l'anneau est un
// câble, MIDI Maze le voit dès son prochain octet.
void App::midiRingApply() {
    App& A = *this;
    Machine& machine = *A.machine;
    // Débrancher d'abord les puits qui pointent sur l'ancien anneau.
    machine.midi.setMidiSinkTimed({});
    machine.midi.setRxSource({});
    A.midiRing.reset();
    A.midiRingStatus.clear();
#ifdef NEOST_WITH_NET
    const std::string& spec = A.cfg.midiNet;
    if (!spec.empty()) {
        std::string peer, err;
        int listen = 0;
        if (!MidiRing::parseSpec(spec, peer, listen, &err)) {
            A.midiRingStatus = "Off: " + err;
        } else {
            auto r = std::make_unique<MidiRing>();
            if (r->open(peer, listen)) {
                A.midiRing = std::move(r);
                A.midiRingStatus = "OUT -> " + peer + ", IN <- udp:" + std::to_string(listen);
            } else {
                A.midiRingStatus = "Off: cannot open the UDP ring (unknown host or port "
                                 + std::to_string(listen) + " busy)";
            }
        }
        std::fprintf(stderr, "[midi-ring] %s\n", A.midiRingStatus.c_str());
    }
#else
    if (!A.cfg.midiNet.empty()) A.midiRingStatus = "Off: this build has no network backend";
#endif
    A.midiOutApply();
    A.midiInApply();
}

// Entrée matérielle : même politique que la destination — on garde le nom, on
// re-tente, on ne dit rien tant que l'appareil n'est pas là.
void App::midiInApply() {
    App& A = *this;
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    MidiInHost& midiIn = *A.midiIn;
    std::vector<MidiInHost::Want> want;
    want.reserve(cfg.midiInDevices.size());
    for (const auto& d : cfg.midiInDevices) want.push_back({d.name, d.channel, d.uid, d.zones});
    midiIn.setDevices(want);
    // L'ACIA TIRE les octets sur son horloge série (2560 cycles/octet), au lieu
    // d'une rafale par trame qui plafonnait l'entrée à ~143 o/s. Cf. MidiAcia::
    // setRxSource. La lambda survit à un débranchement : tryPop rend false.
#ifdef NEOST_WITH_NET
    // Un seul câble DIN IN : l'anneau MIDI ouvert passe avant les appareils hôtes
    // (même règle que le headless). La collecte UDP est faite une fois par trame
    // (runDueFrames), MIDI_RX consomme le tampon au débit série.
    if (MidiRing* ring = A.midiRing.get()) {
        machine.midi.setRxSource([ring](uint8_t& b) { return ring->tryPop(b); });
        return;
    }
#endif
    if (midiIn.isOpen()) machine.midi.setRxSource([&midiIn](uint8_t& b) { return midiIn.tryPop(b); });
    else                 machine.midi.setRxSource({});
}

// APPRENTISSAGE des identifiants. Une config qui ne connaît qu'un nom (celle
// d'avant les identifiants, ou une ligne écrite à la main) ne deviendrait jamais
// sûre toute seule : on note l'identifiant du point réellement ouvert. Deux
// appareils du même modèle deviennent ainsi stables dès le premier lancement où
// ils sont tous les deux branchés.
bool App::midiLearnUids() {
    App& A = *this;
    Config& cfg = A.cfg;
    // Toute la logique vit dans neost::midi::learnUids (fonction PURE, testée) —
    // notamment la règle « jamais deux fois le même identifiant », sans laquelle
    // deux homonymes branchés apprenaient tous deux l'identifiant du premier
    // (bug corrigé le 2026-08-30, cf. MidiEndpoint.hpp). Ici : conversion
    // config ↔ Wanted, et le journal de ce qui a été appris.
    const auto learn = [](auto& cfgList, const std::vector<neost::midi::OpenEndpoint>& open,
                          const char* tag) {
        std::vector<neost::midi::Wanted> want;
        want.reserve(cfgList.size());
        for (const auto& d : cfgList) want.push_back({d.name, d.uid});
        if (!neost::midi::learnUids(want, open)) return false;
        for (std::size_t i = 0; i < cfgList.size(); ++i)
            if (cfgList[i].uid.empty() && !want[i].uid.empty()) {
                cfgList[i].uid = want[i].uid;
                std::fprintf(stderr, "[%s] learned unique id %s for \"%s\"\n",
                             tag, want[i].uid.c_str(), want[i].name.c_str());
            }
        return true;
    };
    const bool out = learn(cfg.midiOutDevices, A.midiOut->openEndpoints(), "midi-out");
    const bool in  = learn(cfg.midiInDevices,  A.midiIn->openEndpoints(), "midi-in");
    return out || in;
}

// Applique la config courante (modèle / RAM / cœur / ROM) À CHAUD : reconfigure
// la Machine en place (son adresse ne change pas → les références d'Audio vers
// psg/dmasnd restent valides), recharge la ROM, repose le moniteur, puis reset.
// C'est un hard reset avec les nouveaux paramètres — aucun redémarrage de l'appli.
// Le disque monté est conservé.
// Quartz de session (neost.cfg « quartz= », core/Pacing.hpp), résolu contre le modèle et
// la ROM qui vont tourner. Valeur inconnue : défaut PAL, et le journal le dit.
static neost::pacing::Quartz quartzFromConfig(const std::string& spec, MachineType mt,
                                              const std::string& romP) {
    neost::pacing::Quartz q = neost::pacing::Quartz::Pal;
    if (!spec.empty() && !Machine::resolveQuartz(spec, mt, romP, q))
        std::fprintf(stderr, "[cfg] quartz=%s unknown (pal, 32042, 32216, auto) - using pal\n",
                     spec.c_str());
    return q;
}

void App::hardwareOptionsApply() {
    Machine& m = *machine;
    const MachineType t = m.machineType();
    // Socket MC68881 du Mega STE, carte SFP004 du Mega ST (Fpu.hpp) ; coprocesseur facultatif du Falcon (--fpu du
    // headless) ; le TT a toujours le sien.
    // Le 68040 générique du Falcon n'a pas d'interface coprocesseur (FPU intégrée).
    m.bus.setFpuPresent(cfg.fpu && (t == MachineType::MegaSte || t == MachineType::MegaSt
                                    || (t == MachineType::Falcon && !m.bus.falcon040())));
    m.cpu.setFpu68881(machineHas68030(t) && cfg.fpuModel == "68881");
    m.bus.falconMonitor = cfg.falconMonitor == "rgb" ? Bus::FalconMonitor::Rgb
                        : cfg.falconMonitor == "tv"  ? Bus::FalconMonitor::Tv
                                                     : Bus::FalconMonitor::Vga;
    soundOutputApply();
}

void App::soundOutputApply() {
    Machine& m = *machine;
    // Sortie écoutée (page Sound) : hors état, posée à chaud ; sans effet hors Falcon et TT
    // (Machine::falconAudio() est nul ailleurs).
    m.setFalconOutput(cfg.falconOutput == "monitor" ? Crossbar::Output::Monitor
                      : cfg.falconOutput == "speaker" ? Crossbar::Output::Speaker
                                                      : Crossbar::Output::Headphone);
    m.setTtSpeaker(cfg.ttOutput == "speaker");
}

// Clé ide_order= / ide2_order= → FalconIde::ByteOrder (--ide-order du headless).
FalconIde::ByteOrder ideByteOrder(const std::string& v) {
    return v == "ata" ? FalconIde::ByteOrder::Ata : v == "cpu" ? FalconIde::ByteOrder::Cpu
                                                               : FalconIde::ByteOrder::Auto;
}

void App::falconIdeApply() {
    Machine& m = *machine;
    if (m.machineType() != MachineType::Falcon) return;
    for (int unit = 0; unit < 2; ++unit) {
        std::string& key = unit ? cfg.ide2 : cfg.ide;
        // Ordre des octets AVANT le montage : il est pris au montage suivant, et aussitôt
        // sur une unité déjà montée (FalconIde::setByteOrder, hors état).
        m.ide.setByteOrder(unit, ideByteOrder(unit ? cfg.ide2Order : cfg.ideOrder));
        const std::string cur = m.ide.mountedPath(unit);
        if (key.empty()) {
            if (!cur.empty() && !m.ide.unmount(unit)) key = cur;
            continue;
        }
        const std::string want = resolvePath(key);
        if (want != cur && !m.ide.mount(unit, want)) {
            std::fprintf(stderr, "[main] IDE %s: cannot mount %s\n", unit ? "slave" : "master", want.c_str());
            key = cur;
        }
    }
}

// Lecteurs de CD-ROM de la configuration, après les disques (falconIdeApply) : le lecteur
// d'une unité IDE ou d'un ID SCSI prend la place d'un disque. Une ISO introuvable laisse le
// lecteur branché, sans disque ; un lecteur impossible à brancher sort de `cfg`.
void App::cdRomApply() {
    Machine& m = *machine;
    const MachineType mt = m.machineType();
    m.setCdAudioRoute(Machine::cdAudioRouteNamed(cfg.cdAudio));      // cd_audio= (hors état)
    for (int unit = 0; unit < 2 && mt == MachineType::Falcon; ++unit) {
        const size_t u = size_t(unit);
        if (!cfg.ideCd[u]) {
            if (m.ide.isCdRom(unit)) m.ide.unmount(unit);
            continue;
        }
        (unit ? cfg.ide2 : cfg.ide).clear();
        const std::string iso = cfg.ideCdIso[u].empty() ? std::string() : resolvePath(cfg.ideCdIso[u]);
        if (m.ide.isCdRom(unit) && m.ide.cdRom(unit).path() == iso) continue;
        if (m.connectIdeCdRom(unit, iso)) continue;
        std::fprintf(stderr, "[main] IDE %s CD-ROM: cannot open %s, drive left empty\n",
                     unit ? "slave" : "master", iso.c_str());
        cfg.ideCdIso[u].clear();
        if (!m.connectIdeCdRom(unit, std::string())) cfg.ideCd[u] = false;
    }
    if (mt != MachineType::Tt && !machineHasDmaScsi(mt)) return;
    auto& scsi = m.bus.ttScsi;
    if (cfg.scsiCdId < 0) {
        if (scsi.cdRomId() >= 0) m.disconnectScsiCdRom();
        return;
    }
    const std::string iso = cfg.scsiCdIso.empty() ? std::string() : resolvePath(cfg.scsiCdIso);
    if (scsi.cdRomId() == cfg.scsiCdId && scsi.cdRom().path() == iso) return;
    if (!scsi.mountedPath(cfg.scsiCdId).empty()) {
        std::fprintf(stderr, "[main] SCSI ID %d holds a hard disk: CD-ROM drive not connected\n", cfg.scsiCdId);
        cfg.scsiCdId = -1; cfg.scsiCdIso.clear();
        return;
    }
    if (scsi.cdRomId() >= 0) m.disconnectScsiCdRom();
    if (m.connectScsiCdRom(cfg.scsiCdId, iso)) return;
    std::fprintf(stderr, "[main] SCSI CD-ROM: cannot open %s, drive left empty\n", iso.c_str());
    cfg.scsiCdIso.clear();
    if (!m.connectScsiCdRom(cfg.scsiCdId, std::string())) cfg.scsiCdId = -1;
}

bool readWorkstationManifest(const std::string& path, std::string& theme, std::string& resolution) {
    std::error_code ec;
    const auto file = fs::u8path(path);
    if (!fs::is_regular_file(fs::symlink_status(file, ec)) || fs::file_size(file, ec) > 32768) return false;
    std::ifstream input(file);
    std::string section, format, line;
    if (!std::getline(input, section) || !std::getline(input, format)) return false;
    trimConfigLine(section);
    trimConfigLine(format);
    if (section != "[workstation]" || format != "format=1") return false;
    theme.clear();
    resolution.clear();
    while (std::getline(input, line)) {
        trimConfigLine(line);
        if (!line.empty() && line.front() == '[') break;
        if (line.rfind("theme=", 0) == 0) theme = line.substr(6);
        if (line.rfind("resolution=", 0) == 0) resolution = line.substr(11);
    }
    return true;
}

const char* workstationManifestPreset(const std::string& theme, const std::string& resolution) {
    if (theme == "ocean" && resolution == "1440x900") return "ws-ocean";
    if (theme == "graphite" && resolution == "1920x1080") return "ws-graphite";
    return "";
}

// Un dossier de profil complet, dont le manifeste annonce ce modèle du menu.
static bool workstationProfileMatches(const fs::path& path, const char* id) {
    std::error_code ec;
    const auto regular = [&](const char* name) { return fs::is_regular_file(fs::symlink_status(path / name, ec)); };
    std::string theme, resolution;
    return regular("etos512us.img") && regular("workstation.img") &&
           readWorkstationManifest((path / "workstation.ini").u8string(), theme, resolution) &&
           std::strcmp(workstationManifestPreset(theme, resolution), id) == 0;
}

// « Ocean » → « ocean » : nom du thème dans starter.ini et workstation.ini.
static std::string workstationTheme(const neost::MachinePreset& preset) {
    std::string theme = preset.workstationDir;
    for (char& c : theme) c = char(std::tolower(static_cast<unsigned char>(c)));
    return theme;
}

std::string App::workstationStarterDir() const {
    std::error_code ec;
    const fs::path index = fs::u8path(resolveData("workstation/starter.ini", exeDir));
    if (!fs::is_regular_file(index, ec)) return {};
    return fs::absolute(index, ec).parent_path().u8string();
}

void App::openWorkstationPreset(const neost::MachinePreset& preset) {
    if (workstationPreset == preset.id) {
        stateMsg = std::string(preset.label) + " is already open";
        stateMsgFrames = 240;
        std::fprintf(stderr, "[workstation] %s is already open\n", preset.id);
        return;
    }
    if (workstationInstall) return;                       // une installation à la fois
    // Ordre de recherche : le dossier désigné par « Open existing... », le dossier de
    // données de l'utilisateur (à côté de neost.cfg), puis workstations/ auprès de
    // l'application (profils fabriqués par tools/workstation.py dans l'arbre des sources).
    std::error_code ec;
    std::vector<fs::path> candidates;
    if (const auto it = cfg.workstationDirs.find(preset.id); it != cfg.workstationDirs.end() && !it->second.empty())
        candidates.push_back(fs::absolute(fs::u8path(it->second), ec).lexically_normal());
    const fs::path user = fs::absolute(fs::u8path(neost::cfgpath::workstationsDirFor(cfgPath(exeDir))), ec)
                              .lexically_normal() / preset.workstationDir;
    candidates.push_back(user);
    candidates.push_back(fs::absolute(fs::u8path(resolveData(std::string("workstations/") + preset.workstationDir,
                                                             exeDir)), ec).lexically_normal());
    for (const auto& path : candidates) {
        if (!workstationProfileMatches(path, preset.id)) continue;
        startWorkstationProfile(preset, path);
        return;
    }

    // Rien d'ouvrable. Un dossier qui existe sans correspondre n'est jamais remplacé.
    workstationHelpExisting = false;
    for (const auto& path : candidates)
        if (fs::exists(fs::symlink_status(path, ec))) workstationHelpExisting = true;
    const std::string starter = workstationStarterDir();
    if (workstationHelpExisting || starter.empty()) {
        workstationHelpPreset = preset.id;
        std::fprintf(stderr, "[workstation] %s: %s\n", preset.id,
                     workstationHelpExisting ? "profile incomplete or does not match" : "not installed");
        return;
    }
    // Disque de départ du paquet : installation sans terminal, puis démarrage.
    auto job = std::make_unique<WorkstationInstallJob>();
    job->preset = preset.id;
    job->destination = user.u8string();
    const std::string theme = workstationTheme(preset);
    const std::string rom = resolveData("roms/etos512us.img", exeDir);
    WorkstationInstallJob* raw = job.get();
    std::fprintf(stderr, "[workstation] %s: installing into %s\n", preset.id, job->destination.c_str());
    job->worker = std::thread([raw, starter, theme, rom] {
        raw->ok = neost::wsstarter::install(starter, theme, rom, raw->destination, &raw->error);
        raw->done = true;
    });
    workstationInstall = std::move(job);
    workstationHelpPreset.clear();
    workstationHelpError.clear();
}

void App::pollWorkstationInstall() {
    if (!workstationInstall || !workstationInstall->done) return;
    std::unique_ptr<WorkstationInstallJob> job = std::move(workstationInstall);
    job->worker.join();
    const auto* preset = neost::findMachinePreset(job->preset);
    if (!preset) return;
    if (!job->ok) {
        std::fprintf(stderr, "[workstation] %s: install failed: %s\n", preset->id, job->error.c_str());
        workstationHelpPreset = preset->id;
        workstationHelpExisting = false;
        workstationHelpError = job->error;
        return;
    }
    std::fprintf(stderr, "[workstation] %s installed in %s\n", preset->id, job->destination.c_str());
    openWorkstationPreset(*preset);
}

void App::chooseExistingWorkstation(const neost::MachinePreset& preset) {
    std::error_code ec;
    std::string chosen;
    const auto answer = neost::filedialog::open("Select workstation.ini of an installed Workstation", "ini",
                                                neost::cfgpath::workstationsDirFor(cfgPath(exeDir)), chosen);
    emuNext = std::chrono::steady_clock::now();          // la boîte a duré : ne rien rattraper
    if (answer == neost::filedialog::Result::Unavailable) {
        stateMsg = "No file chooser on this system. Start NeoST with --workstation DIR instead.";
        stateMsgFrames = 300;
        return;
    }
    if (answer != neost::filedialog::Result::Selected) return;
    fs::path dir = fs::u8path(chosen);
    if (!fs::is_directory(dir, ec)) dir = dir.parent_path();
    dir = fs::absolute(dir, ec).lexically_normal();
    if (!workstationProfileMatches(dir, preset.id)) {
        workstationHelpError = "This folder is not a " + std::string(preset.label) + " Workstation.";
        std::fprintf(stderr, "[workstation] %s: %s does not match\n", preset.id, dir.u8string().c_str());
        return;
    }
    // Mémorisé dans neost.cfg. Pendant une autre session Workstation, la configuration de
    // retour reçoit aussi le choix, et on l'écrit tout de suite.
    cfg.workstationDirs[preset.id] = dir.u8string();
    if (beforeWorkstation) {
        beforeWorkstation->workstationDirs[preset.id] = dir.u8string();
        auto lock = std::move(workstationLock);
        saveConfig(*this, exeDir, *beforeWorkstation);
        workstationLock = std::move(lock);
    } else {
        saveConfig(*this, exeDir, cfg);
    }
    std::fprintf(stderr, "[workstation] %s: using %s\n", preset.id, dir.u8string().c_str());
    workstationHelpPreset.clear();
    workstationHelpError.clear();
    openWorkstationPreset(preset);
}

void App::startWorkstationProfile(const neost::MachinePreset& preset, const fs::path& path) {
    if (!confirmTrackLoss(true, true)) return;
    Config next = cfg;
    next.disk.clear();
    next.diskb.clear();
    next.cart.clear();
    next.gemdos.clear();
    next.acsi.clear();
    next.scsi.clear();
    next.scsiIds = {};
    next.scsiCdId = -1;
    next.ide2.clear();
    next.ideCd = {};
    next.ultrasatan = next.ethernec = next.netusbee = next.modem = next.slirp = false;
    next.dongle.clear();
    next.workstationNatFeats = next.workstationNova = false;
    next.workstationVdi = true;
    // MIDI de l'hôte : le port du Falcon suit les sorties réglées dans NeoST ; sans
    // aucune, le synthé General MIDI intégré joue ce que l'invité envoie. La configuration
    // d'avant la session revient intacte à la sortie (beforeWorkstation).
    if (!next.midiOutPort && !next.midiOutGm && !next.midiOutMt32 && next.midiOutDevices.empty())
        next.midiOutGm = true;

    Workstation options;
    std::shared_ptr<void> lock;
    std::string id;
    if (!prepareWorkstation(path.u8string(), options, next, lock, id) || id != preset.id ||
        !machine->ide.mount(0, next.ide)) {
        stateMsg = std::string("Could not open ") + preset.label + ". Check the terminal log.";
        stateMsgFrames = 300;
        return;
    }
    // Choisi dans le menu, le bureau s'ouvre avec tous ses services : NatFeats, presse-papiers
    // texte, Ethernet par le NAT intégré et le dossier Shared du profil sur P:, en écriture.
    // Shared est un dossier créé pour ce bureau, rien d'autre de l'utilisateur n'y est
    // exposé. Computer → Workstation les retire pour la session.
    options.natfeats = options.clipboard = options.ethernet = true;
    std::error_code ec;
    if (fs::is_directory(path / "Shared", ec)) {
        options.hostfs = (path / "Shared").u8string();
        options.hostfsWrite = true;
    }
    if (!workstationLock) {
        beforeWorkstation = std::make_unique<Config>(cfg);
        beforeWorkstation->disk = machine->fdc.mountedPath();
        beforeWorkstation->diskb = machine->fdc.mountedPath(1);
        beforeWorkstationOptions = std::make_unique<Workstation>(*workstation);
    }
    workstationLock = std::move(lock);
    workstationDisk = next.ide;
    workstationPreset = id;
    workstationHelpPreset.clear();
    workstationHelpError.clear();

    machine->fdc.eject(0);
    machine->fdc.eject(1);
    cfg = std::move(next);
    // Un service indisponible (port du NAT, dossier) ne bloque pas le bureau : on le retire.
    if (!configureWorkstation(options)) {
        options.ethernet = false;
        if (!configureWorkstation(options)) {
            options.hostfs.clear();
            options.hostfsWrite = false;
            configureWorkstation(options);
        }
    }
    applyConfig();
    applyPeripherals();
    midiOutApply();
    cfgUiResync = true;
    glfwSetWindowTitle(window, preset.label);
    stateMsg = preset.label;
    stateMsgFrames = 240;
    std::fprintf(stderr, "[workstation] %s started in the current window\n", preset.id);
    workstationBootBegin();
    std::fprintf(stderr, "[workstation] services: NatFeats%s%s%s%s\n", workstation->clipboard ? ", clipboard" : "",
                 workstation->ethernet ? ", Ethernet (NAT)" : "",
                 workstation->hostfs.empty() ? "" : (workstation->hostfsWrite ? ", HostFS P: (read/write)" : ", HostFS P:"),
                 cfg.midiOutGm ? ", MIDI (built-in GM synth)" : ", MIDI (configured outputs)");
}

bool App::leaveWorkstationPreset() {
    if (!workstationLock) return true;
    if (beforeWorkstation && !confirmTrackLoss(true, true)) return false;
    if (machine->ide.mountedPath(0) == workstationDisk && !machine->ide.unmount(0)) {
        stateMsg = "Could not close the Workstation disk. Model unchanged.";
        stateMsgFrames = 300;
        return false;
    }
    if (cfg.ide == workstationDisk) cfg.ide.clear();
    if (beforeWorkstation) {
        cfg = std::move(*beforeWorkstation);
        beforeWorkstation.reset();
        machine->fdc.eject(0);
        machine->fdc.eject(1);
        if (!cfg.disk.empty()) machine->fdc.loadImage(resolvePath(cfg.disk), 0);
        if (!cfg.diskb.empty()) machine->fdc.loadImage(resolvePath(cfg.diskb), 1);
    } else {
        cfg.workstationVdi = false;
    }
    const Workstation options = beforeWorkstationOptions ? *beforeWorkstationOptions : Workstation{};
    beforeWorkstationOptions.reset();
    configureWorkstation(options);
    workstationDisk.clear();
    workstationPreset.clear();
    workstationLock.reset();
    ws.boot.stop();
    ws.shutdown.cancel();
    ws.fast = ws.help = ws.poweredOff = ws.closeConfirmed = false;
    ws.ask = ws.then = WorkstationRun::Then::None;
    ws.resume = nullptr;
    ws.passOnce = false;
    glfwSetWindowTitle(window, "NeoST");
    return true;
}

bool App::configureWorkstation(const Workstation& next) {
    Workstation effective = next;
    const auto model = machine->machineType();
    effective.nova = next.nova && (model == MachineType::Tt || model == MachineType::MegaSte);
    // Un port hôte ne se publie qu'une fois : le NAT de la NE2000, s'il est actif, garde les publications.
    if (!effective.configure(*machine, {cfg.natRestricted, false, cfg.slirp ? std::string() : cfg.natForwards,
                                        cfg.netAllowDomains})) return false;
    if (next.clipboard && (runFrames > 0 || !heatAt.empty())) {
        // Parcours pilotés : un presse-papiers privé, jamais celui du bureau de l'utilisateur.
        auto text = std::make_shared<std::string>();
        machine->nf.getText = [text] { return *text; };
        machine->nf.putText = [text](const std::string& t) { *text = t; };
    } else if (next.clipboard) {
        connectNfClipboard(machine->nf, window);
    }
    *workstation = next;
    return true;
}

void App::applyConfig() {
    App& A = *this;
    A.desktopPointer.reset();
    A.rewind.clear();        // les instantanés décrivent l'ancienne machine
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    const std::string& exeDir = A.exeDir;
    // Retour à la configuration qui tournait : un modèle n'est JAMAIS appliqué sans
    // sa ROM. Avant, reconfigure() posait le nouveau modèle, loadTos échouait, l'ancienne
    // ROM restait — machine hybride — et le rom= manquant, déjà persisté, valait
    // « Starting without a TOS » au lancement suivant. Les appelants vérifient la ROM
    // avant de demander le rebuild ; ceci est le filet du dernier recours.
    auto revertToApplied = [&](const std::string& badRom) {
        std::fprintf(stderr, "[main] WARNING ROM not loadable: %s — keeping the previous "
                             "machine (%s, %s)\n", badRom.c_str(),
                     A.hwMachine.c_str(), A.hwRom.c_str());
        A.stateMsg = romUnloadableReason(badRom, parseMachine(cfg.machine));
        if (A.stateMsg.empty()) A.stateMsg = "ROM not loadable: " + fs::path(badRom).filename().string();
        A.stateMsg += " - previous machine kept";
        A.stateMsgFrames = 300;
        cfg.rom = A.hwRom; cfg.machine = A.hwMachine; cfg.mem = A.hwMem; cfg.ttRamMiB = A.hwTtRamMiB; cfg.fpu = A.hwFpu;
        saveConfig(A, exeDir, cfg, &machine);
        A.cfgUiResync = true;
    };
    std::string romP = resolveData(cfg.rom, exeDir);
    if (!romLoadable(romP, parseMachine(cfg.machine)) && A.hwValid) {
        revertToApplied(romP);
        romP = resolveData(cfg.rom, exeDir);
    }
    // Abaisse la machine si le TOS ne la supporte pas (TOS <= 1.04 → ST), comme Hatari.
    MachineType machTypeR = Machine::adjustMachineForTos(parseMachine(cfg.machine), romP);
    if (machine.machineType() == MachineType::Tt && machTypeR != MachineType::Tt)
        cfg.ttNvram = machine.bus.ttRtc().batteryImage();
    if (machine.machineType() == MachineType::Falcon && machTypeR != MachineType::Falcon)
        cfg.falconNvram = machine.bus.falconNvram().batteryImage();
    // Horloges AVANT la reconfiguration, qui est un boot à froid : la phase MFP reste celle
    // de la session (0 dans le GUI), le quartz suit la config.
    machine.setClocks(quartzFromConfig(cfg.quartz, machTypeR, romP), machine.mfp.clockPhase64());
    // Wakestate (wakestate=, NEOST_WS prioritaire) posé avant le boot à froid, comme le fer à l'allumage.
    machine.shifter.setWakeState(neost::appconfig::effectiveWakeState(cfg, glue::envWakeState()));
    cfg.mem = ramLabel(machineRamBytes(machTypeR, parseRamBytes(cfg.mem)));
    machine.reconfigure(parseRamBytes(cfg.mem), Cpu68k::parseCore(cfg.cpu), machTypeR);
    bool romOk = machine.loadTos(romP);
    if (!romOk && A.hwValid && resolveData(A.hwRom, exeDir) != romP) {
        // La ROM a passé le premier test puis échoué (fichier retiré entre-temps) :
        // même retour, cette fois après coup.
        revertToApplied(romP);
        romP = resolveData(cfg.rom, exeDir);
        machTypeR = Machine::adjustMachineForTos(parseMachine(cfg.machine), romP);
        machine.setClocks(quartzFromConfig(cfg.quartz, machTypeR, romP), machine.mfp.clockPhase64());
        machine.reconfigure(parseRamBytes(cfg.mem), Cpu68k::parseCore(cfg.cpu), machTypeR);
        romOk = machine.loadTos(romP);
    }
    // La carte NOVA ne se raccorde qu'aux deux machines compatibles.
    if (A.workstation && A.workstation->nova &&
        (machTypeR == MachineType::Tt || machTypeR == MachineType::MegaSte))
        machine.bus.setNovaEnabled(true);
    // Falcon à 68040 générique (falcon_cpu= de neost.cfg, expérimental ; pas encore de
    // contrôle dans la page Machine) : même RAM rapide que le TT, en $01000000.
    if (machTypeR == MachineType::Falcon) {
        FalconCpu fcpu = FalconCpu::Mc68030;
        parseFalconCpu(cfg.falconCpu, fcpu);
        machine.setFalconCpu(fcpu, fcpu == FalconCpu::Dfb1 ? 50 : cfg.falconCpuMhz);
    }
    if (machTypeR == MachineType::Tt || machine.bus.falconFastRam())
        machine.setTtRamSize(std::size_t(cfg.ttRamMiB) << 20);
    machine.bus.setTtHdFloppy(!cfg.ttFloppyDd);
    if (romOk) {
        A.hwTtRamMiB = cfg.ttRamMiB;
        A.hwRom = cfg.rom; A.hwMachine = cfg.machine; A.hwMem = cfg.mem; A.hwFpu = cfg.fpu;
        A.hwValid = true;
    } else {
        std::fprintf(stderr, "[main] WARNING ROM not found: %s — the previous ROM stays active\n",
                     romP.c_str());
    }
    neost::stkeys::setCountryFromTos(machine.bus.rom);   // la nouvelle ROM peut changer de pays clavier
    if (cfg.cart.empty()) machine.ejectCart();
    else                  machine.loadCart(resolveData(cfg.cart, exeDir));
    // L'eject/loadCart ci-dessus a écrasé la cartouche système du HD GEMDOS →
    // réaligne les montages disque dur sur la config : réinstalle le HD GEMDOS
    // s'il est configuré (exclusif avec cfg.cart), le démonte sinon — un profil
    // peut monter OU démonter, et reconfigure() ne touche pas à ces montages.
    // Idem ACSI (le montage survit à reconfigure, on ne remonte que si absent).
    if (cfg.gemdos.empty()) machine.gemdos.unmount();
    else if (!machine.gemdos.setDirectory(A.resolvePath(cfg.gemdos))) {
        // Dossier disparu (clé USB retirée, profil périmé) : setDirectory garde alors
        // « le montage précédent » — mais l'eject ci-dessus vient d'en retirer la
        // cartouche système. Restait un HD actif sans son pilote : C: ne revenait
        // jamais, et rien ne le disait. On démonte PROPREMENT et on le dit ; gemdos=
        // est vidé comme au démarrage (même règle : un dossier invalide ne se mémorise
        // pas), et le message nomme le dossier pour qu'on puisse le remonter.
        // Exception : si c'était la surcharge NEOST_GEMDOS_DIR, la valeur du fichier
        // reprend la main (même règle qu'au démarrage, AppInit) au lieu d'être perdue.
        const std::string lost = cfg.gemdos;
        bool ok = false;
        if (!A.envOverrides.gemdos.empty() && cfg.gemdos == A.envOverrides.gemdos) {
            A.envOverrides.gemdos.clear();
            cfg.gemdos = A.envOverrides.savedGemdos;
            ok = !cfg.gemdos.empty() && machine.gemdos.setDirectory(A.resolvePath(cfg.gemdos));
        }
        if (!ok) {
            machine.gemdos.unmount();
            cfg.gemdos.clear();
        }
        A.stateMsg = "GEMDOS folder not found: " + lost
                   + (ok ? " - using " + cfg.gemdos : std::string(" - hard disk unmounted"));
        A.stateMsgFrames = 300;
        std::fprintf(stderr, "[main] GEMDOS folder not found: %s — %s\n", lost.c_str(),
                     ok ? "back to the configured folder" : "GEMDOS HD unmounted");
        A.cfgUiResync = true;
    }
    machine.gemdos.setWriteProtect(cfg.gemdosRo);   // un profil peut aussi la changer
    if (cfg.acsi.empty()) {
        if (!machine.fdc.unmountAcsi(0)) cfg.acsi = machine.fdc.acsiMountedPath();
    } else {
        const auto want = A.resolvePath(cfg.acsi);
        if (want != machine.fdc.acsiMountedPath() && !machine.fdc.replaceAcsiImage(want))
            cfg.acsi = machine.fdc.acsiMountedPath();
    }
    // Le 5380 du TT, ou celui du Falcon derrière le DMA ST : mêmes cibles, mêmes clés.
    if (machine.machineType() == MachineType::Tt || machineHasDmaScsi(machine.machineType())) {
        auto& scsi = machine.bus.ttScsi;
        if (cfg.scsi.empty()) {
            if (!scsi.unmount()) cfg.scsi = scsi.mountedPath();
        } else {
            const auto want = A.resolvePath(cfg.scsi);
            if (want != scsi.mountedPath() && !scsi.mount(want)) cfg.scsi = scsi.mountedPath();
        }
        for (int id = 1; id < TtScsi::kInitiatorId; ++id) {
            auto& key = cfg.scsiIds[size_t(id)];
            if (key.empty()) {
                if (!scsi.unmount(id)) key = scsi.mountedPath(id);
            } else {
                const auto want = A.resolvePath(key);
                if (want != scsi.mountedPath(id) && !scsi.mount(want, id)) key = scsi.mountedPath(id);
            }
        }
    }
    A.falconIdeApply();
    A.cdRomApply();
    A.usatanApply();
    machine.mfp.setColorMonitor(!cfg.mono);
    machine.fdc.setFastFdc(cfg.fastfdc);   // ré-applique le FDC rapide après reconfig
    machine.bus.stePadsWired = cfg.stePads;
    A.hardwareOptionsApply();
    A.keyboardApply();
    machine.reset();
    if (neost::log::verbose())
        std::fprintf(stderr, "[main] live reconfigure: core %s | machine %s | RAM %s\n",
                     Cpu68k::coreName(machine.cpu.core()),
                     machineName(machTypeR), cfg.mem.c_str());
    else std::fprintf(stderr, "%s\n", neost::machineSummary(machine, romP).c_str());
}

// ─── Bascule GUI ⇄ kiosk à chaud ────────────────────────────────────────
// Le kiosk n'est plus seulement un drapeau de lancement : Ctrl+Alt+F (ou le menu
// « Machine », ou l'action DESKTOP MODE du menu borne) fait l'aller-retour sans
// relancer l'application. La MACHINE traverse la bascule intacte :
// 1. instantané mémoire (Machine::saveState) AVANT de toucher à quoi que ce soit ;
// 2. la fenêtre GLFW change de moniteur (plein écran exclusif ⇄ fenêtré) — le
// contexte GL, ses textures et la passe CRT survivent, on ne recrée rien ;
// 3. l'instantané est rechargé derrière (Machine::loadState).
// L'étape 3 est la ceinture de sécurité de l'étape 2 : le ST repart exactement
// dans l'état quitté (jeu en cours compris) quoi que la bascule remue côté hôte
// — reconfiguration d'entrée, recalage de cadence, anneau audio.
// ⚠ À n'appeler qu'entre deux runFrame (loadState refuse le milieu de trame).
// kbdJoyDesk : réglage « joystick au clavier » à rendre au bureau. Initialisé à
// false et NON à A.kbdJoy — à ce point A.kbdJoy vaut A.kiosk, donc lancé en borne
// on capturerait true et la sortie vers le bureau avalerait les flèches + Alt droit
// droit du ST sans rien afficher. La branche GUI→KIOSK le rafraîchit ensuite.
void App::toggleFullscreen() {
    if (kiosk) { if (!offscreen) switchKioskMode(false); return; }
    if (offscreen) {
        // Parcours piloté : aucune fenêtre visible, donc pas de moniteur à prendre. L'état
        // « plein écran » de l'interface bascule quand même, pour que le rendu de ce mode
        // (image seule, onglets remis au retour) reste essayé par les bancs. Depuis le
        // passage hors écran des parcours (2026-12-15), la bascule ne faisait plus rien et
        // le contrôle « image non noire en plein écran » du banc des gestes échouait.
        if (!fullscreen) { rememberFrontTabs(*this); fullscreen = true; }
        else { fullscreen = false; frontTabsFrames = 8; }
        if (neost::log::verbose()) std::fprintf(stderr, "[display] full screen %s\n", fullscreen ? "on" : "off");
        return;
    }
    if (!fullscreen) {
        GLFWmonitor* mon = glfwGetPrimaryMonitor();
        glfwGetWindowPos(window, &winX, &winY);
        glfwGetWindowSize(window, &winW, &winH);
        // Choisir le moniteur qui contient le centre de la fenêtre.
        int count = 0;
        GLFWmonitor** monitors = glfwGetMonitors(&count);
        for (int i = 0; i < count; ++i) {
            int x, y; glfwGetMonitorPos(monitors[i], &x, &y);
            const GLFWvidmode* mode = glfwGetVideoMode(monitors[i]);
            if (mode && winX + winW / 2 >= x && winX + winW / 2 < x + mode->width
                     && winY + winH / 2 >= y && winY + winH / 2 < y + mode->height) {
                mon = monitors[i]; break;
            }
        }
        const GLFWvidmode* mode = mon ? glfwGetVideoMode(mon) : nullptr;
        if (!mode) return;
        winGeomValid = true;
        glfwSetWindowAttrib(window, GLFW_AUTO_ICONIFY, GLFW_FALSE);
        glfwSetWindowMonitor(window, mon, 0, 0, mode->width, mode->height, mode->refreshRate);
        rememberFrontTabs(*this);                // les fenêtres ne sont plus soumises ensuite
        fullscreen = true;
    } else {
        glfwSetWindowMonitor(window, nullptr, winX, winY, winW, winH, GLFW_DONT_CARE);
        glfwSetWindowAttrib(window, GLFW_AUTO_ICONIFY, GLFW_TRUE);
        fullscreen = false;
        frontTabsFrames = 8;                     // remise des onglets, cf. restoreFrontTabs
    }
    if (neost::log::verbose()) std::fprintf(stderr, "[display] full screen %s\n", fullscreen ? "on" : "off");
    mouseCaptured = fullscreen;
    hostSetCursorMode(window, fullscreen);   // run piloté : le vrai pointeur reste libre
    if (machine) machine->mouseEvent(0, 0, false, false);
    desktopPointer.reset();
    mouseAccX = mouseAccY = 0;
    hostCursorPos(window, &lastMx, &lastMy);
    emuNext = std::chrono::steady_clock::now();
}

void App::switchKioskMode(bool on) {
    App& A = *this;
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    const std::string& exeDir = A.exeDir;
    GLFWwindow* const window = A.window;
    auto& emuNext = A.emuNext;
    double& lastMx = A.lastMx;
    double& lastMy = A.lastMy;
    bool& kbdJoyDesk = A.kbdJoyDesk;
    keyboardWindowReleaseAll(machine);   // rien ne reste enfoncé à travers la bascule
    if (on == A.kiosk) return;
    A.desktopPointer.reset();
    machine.mouseEvent(0, 0, false, false);
    std::vector<uint8_t> snap;
    if (!machine.saveState(snap)) {          // (1) instantané, avant toute destruction GUI
        // Refus motivé (instruction garée par un blit HOG, fichier hôte perdu) : dit, pas muet.
        if (!machine.lastStateError().empty()) {
            A.stateMsg = "Mode switch refused: " + machine.lastStateError();
            A.stateMsgFrames = 240;
        }
        return;
    }
    // Touches reçues pendant le changement de fenêtre : rejouées APRÈS la reprise de
    // l'instantané, qui les effacerait (cf. stkeys::KeyGate).
    holdKeys();

    if (on) {
        // GUI → KIOSK. La config est GELÉE en kiosk : on persiste d'abord l'état
        // courant, sinon les préférences de la session seraient perdues.
        cfg.disk = machine.fdc.mountedPath();
        cfg.diskb = machine.fdc.mountedPath(1);   // le lecteur B se persiste comme le A
        cfg.cart = machine.bus.mountedCartPath();
        cfg.mono = !machine.mfp.colorMonitor();
        cfg.showHex  = A.showHex;  cfg.showBitmap = A.showBitmap;  cfg.showChips = A.showChips;
        cfg.showPaint = A.showPaint; cfg.paintZoom = A.paintZoom; cfg.paintGrid = A.paintGrid;
        cfg.showHeat = A.showHeat; cfg.heatOpts = A.heatOpts;
        cfg.showWatch = A.showWatch; cfg.watches = A.watches.toConfig();
        cfg.showCpu  = A.showCpu;  cfg.showJoy  = A.showJoy;  cfg.dock = A.dockOn;
        cfg.showKbd  = A.showKbd;
        cfg.showPrinter = A.showPrinter; cfg.printerFx80 = A.printerOn; cfg.printerModel = A.printerModel;
        cfg.showCfg  = A.showCfg;  cfg.showFloppy = A.showFloppy;
        saveConfig(A, exeDir, cfg, &machine);
        // ⚠ La référence PRISTINE doit devenir CE qui vient d'être persisté, pas la
        // config lue au démarrage. Sinon le gel kiosk se retourne contre la ligne
        // ci-dessus : plus tard, n'importe quel saveConfig(A, force=true) de la borne
        // (ajout/retrait d'un dossier ROM, réaffectation manette, ou simple
        // auto-purge d'un dossier ROM disparu) reconstruit le fichier depuis
        // A.cfgPristine et RÉÉCRIT par-dessus machine/mem/rom/disk/crt/dock/show*
        // avec les valeurs du lancement — les préférences de la séance, que ce
        // saveConfig venait d'enregistrer, sont perdues sans le moindre message.
        // ⚠ MAIS seulement si le saveConfig ci-dessus a réellement écrit : lancé
        // en --kiosk (A.kioskLaunched), il est un no-op — remplacer quand même la
        // référence pristine par la cfg salie pendant l'excursion bureau (Ctrl+Alt+F)
        // ferait persister la machine du visiteur au premier save forcé
        // (auto-purge ROM, réaffectation manette) : l'exact contraire du gel.
        if (!A.kioskLaunched) A.cfgPristine = cfg;
        // Disposition des fenêtres écrite MAINTENANT : en kiosk plus aucune n'est
        // soumise, une sauvegarde automatique plus tard n'aurait rien à dire d'elles.
        if (ImGui::GetIO().IniFilename)
            ImGui::SaveIniSettingsToDisk(ImGui::GetIO().IniFilename);
        glfwGetWindowPos(window, &A.winX, &A.winY);
        glfwGetWindowSize(window, &A.winW, &A.winH);
        A.winGeomValid = true;
        A.kiosk = true;                      // AVANT saveConfig suivant : config figée

        // (2) Plein écran EXCLUSIF sur le moniteur choisi (--kiosk-monitor).
        // Même borne que la création : un index hors plage lirait mons[-1].
        int nmon = 0; GLFWmonitor** mons = glfwGetMonitors(&nmon);
        GLFWmonitor* mon = (mons && A.kioskMonitor >= 0 && A.kioskMonitor < nmon)
                               ? mons[A.kioskMonitor] : glfwGetPrimaryMonitor();
        const GLFWvidmode* vm = mon ? glfwGetVideoMode(mon) : nullptr;
        glfwSetWindowAttrib(window, GLFW_AUTO_ICONIFY, GLFW_FALSE);
        glfwSetWindowMonitor(window, mon, 0, 0,
                             vm ? vm->width : A.winW, vm ? vm->height : A.winH,
                             vm ? vm->refreshRate : GLFW_DONT_CARE);
        // Borne : curseur masqué, souris capturée, joystick clavier armé (une
        // borne se joue au joystick — flèches + Alt droit, sans menu pour l'activer).
        A.mouseCaptured = true;
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        if (glfwRawMouseMotionSupported())
            glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
        kbdJoyDesk = A.kbdJoy;               // à rendre en revenant au bureau
        A.kbdJoy   = true;
    } else {
        // KIOSK → GUI. Retour à la géométrie fenêtrée mémorisée + chrome rendu.
        A.kiosk = false;
        A.kioskDiskMenu = false;             // aucun overlay borne ne survit à la bascule
        A.kioskPage = KIOSK_PAGE_LIST; A.kioskZone = KIOSK_ZONE_LIST;
        // Jamais été fenêtré (session lancée en --kiosk) : centrer sur la zone de
        // travail du moniteur COURANT plutôt que d'atterrir en (0,0). Le moniteur
        // se lit AVANT glfwSetWindowMonitor(…, nullptr, …), qui le remet à null.
        if (!A.winGeomValid) {
            GLFWmonitor* m = glfwGetWindowMonitor(window);
            if (!m) m = glfwGetPrimaryMonitor();
            int mx = 0, my = 0, mw = 0, mh = 0;
            if (m) glfwGetMonitorWorkarea(m, &mx, &my, &mw, &mh);
            if (mw > 0 && mh > 0) {
                A.winX = mx + (mw - A.winW) / 2;
                A.winY = my + (mh - A.winH) / 2;
            }
            A.winGeomValid = true;
        }
        glfwSetWindowMonitor(window, nullptr, A.winX, A.winY, A.winW, A.winH,
                             GLFW_DONT_CARE);
        glfwSetWindowAttrib(window, GLFW_AUTO_ICONIFY, GLFW_TRUE);
        A.mouseCaptured = false;             // le curseur hôte revient (clic écran = recapture)
        if (glfwRawMouseMotionSupported())
            glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_FALSE);
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        // Émulation joystick clavier : on REND le réglage d'avant la borne (par
        // défaut OFF au bureau — sinon les flèches n'atteindraient plus le ST).
        A.kbdJoy = kbdJoyDesk;
    }

    // (3) Restaure l'instantané : le ST reprend EXACTEMENT où il en était.
    if (!snap.empty() && !machine.loadState(snap.data(), snap.size()))
        std::fprintf(stderr, "[kiosk] WARNING state restore failed — %s\n",
                     machine.lastLoadReset() ? "the machine was reset" : "the machine carries on as is");
    releaseHeldKeys();
    // Recale l'horloge et le delta souris : la bascule a pris du temps réel et
    // déplacé le curseur (changement de mode). Sans ça : rafale de rattrapage
    // de trames + saut de souris d'un demi-écran à la reprise.
    emuNext = std::chrono::steady_clock::now();
    glfwGetCursorPos(window, &lastMx, &lastMy);
    A.stateMsg = A.kiosk ? "\xef\x84\x88 Kiosk mode (Alt+Enter to go back)"
                         : "\xef\x84\x88 Desktop mode (Alt+Enter for full screen)";
    A.stateMsgFrames = 120;
    if (neost::log::verbose()) std::fprintf(stderr, "[kiosk] switched → %s\n", A.kiosk ? "KIOSK" : "DESKTOP");
}
