// =============================================================================
//  AppInit.cpp — tout ce qui se passe AVANT la première trame.
//
//  Ligne de commande, chemins de données, fenêtre GLFW, construction de la
//  Machine, montages (disquettes, cartouche, disques durs), périphériques hôtes
//  (audio, MIDI, réseau), puis Dear ImGui. Rien ici ne se répète : c'est la
//  différence de nature avec AppLoop.cpp, et la raison du découpage.
//
//  Renvoie < 0 pour « la fenêtre est ouverte, on peut boucler », sinon le code de
//  sortie du processus (--help, --version, option inconnue, échec d'ouverture).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/TosChoice.hpp"
#include "core/MachinePresets.hpp"
#include "core/Pacing.hpp"
#include "BuildInfo.hpp"       // commit + horodatage de build (--version, hello)
#include "gui/UiScale.hpp"
#include "gui/GlHeaders.hpp"   // GLFW + GL, l'inclusion au même endroit pour tous
#include "gui/CrtEffectStack.h"   // passe d'effets CRT (opt-in, façade moniteur)
#include "core/Symbols.hpp"       // table de symboles du débogueur (noms ↔ adresses)
#include <cfloat>                 // FLT_MAX (contrainte de ratio fenêtre écran)
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <chrono>
#include <thread>
#include <string>
#include <cstdlib>
#include <cstring>
#include <cctype>
#include <fstream>
#include <iterator>
#include <filesystem>
#include <algorithm>
#include <cmath>
#include <map>
#include <vector>
#if defined(__APPLE__)
#include <CoreFoundation/CoreFoundation.h>   // langue de l'utilisateur
#include <mach-o/dyld.h>       // _NSGetExecutablePath (résolution du chemin exécutable)
#elif defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX               // sinon windows.h définit min()/max() en MACROS et
#endif                         // casse tous les std::min / std::max du fichier
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN    // pas de winsock/ole : rien d'utile ici, des conflits sûrs
#endif
#include <windows.h>           // GetModuleFileNameW (résolution du chemin exécutable)
#endif

#if !defined(_WIN32)
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

#include "core/Machine.hpp"
#include "core/VideoGlue.hpp"   // glue::envWakeState (NEOST_WS)
#include "net/NetBackend.hpp"
#include "net/NatBackend.hpp"
#include "Workstation.hpp"
#ifdef NEOST_WITH_NET
#include "net/HayesModem.hpp"
#endif
#include "audio/Audio.hpp"
#include "audio/DriveSound.hpp"
#include "io/JoystickInput.hpp"
#include "io/MediaScan.hpp"
#include "util/JoyScript.hpp"     // parseHexU32 : même lecture de masque que le headless
#include "io/DongleTable.hpp"
#include "core/Framing.hpp"
#include "util/HostPath.hpp"   // chemins hôte : UNE définition d'« absolu »
#include "util/RomProbe.hpp"   // argument positionnel : TOS, disquette ou refus
#include "gui/App.hpp"
#include "gui/OpenDocuments.hpp"      // état du frontend (ex-globaux g_*)
#include "core/DebugLaunch.hpp"   // --break, --load : adresses, symboles, injection en RAM
#include "core/PaintModel.hpp"    // paint::BusMemory : écriture en RAM seulement, caches vidés
#include "util/Utf8Io.hpp"
#include "gui/ConfigWindow.hpp"   // fenêtre Configuration + fenêtre Disquettes
#include "gui/CrtUi.hpp"          // presets et réglages des effets CRT
#include "gui/DebugWindows.hpp"   // hexa, CPU, joystick, débogueur
#include "gui/DockLayout.hpp"     // ancrage + taille de la fenêtre hôte
#include "gui/PrinterWindow.hpp"
#include "gui/InputCallbacks.hpp" // callbacks GLFW clavier/souris
#include "util/Log.hpp"
#include "gui/MachineSummary.hpp"
#include "gui/JoyMap.hpp"         // manettes hôte → ports ST, par GUID
#include "gui/KioskMenu.hpp"      // menu plein écran de la borne
#include "gui/StScreenView.hpp"   // texture de l'écran ST + cadrages borne/bureau
#include "gui/AppConfig.hpp"
#include "gui/StKeys.hpp"   // neost.cfg : structure, analyse, écriture, profils

namespace fs = std::filesystem;
// Configuration : extraite dans gui/AppConfig (logique pure, donc testable).
// Importée sans qualifier pour que les sites d'appel restent inchangés.
using namespace neost::appconfig;

#include "imgui.h"
#include "imgui_internal.h"   // gestionnaire de réglages personnalisé (ImGuiSettingsHandler)
#include "imgui_impl_glfw.h"
#include "gui/KeyboardWindow.hpp"
#include "audio/MidiDeviceProfiles.hpp"
#include "audio/MidiEndpoint.hpp"
#include "audio/MidiInHost.hpp"
#include "audio/MidiOutHost.hpp"
#include "audio/Mt32Synth.hpp"
#include "audio/GmSynth.hpp"
#include "imgui_impl_opengl2.h"
#include "gui/Panels.hpp"
#include "gui/Theme.hpp"
#include "gui/UiCommon.hpp"    // pictogrammes Font Awesome + IconButton
#include "gui/MediaPages.hpp"  // pages Disquettes / Cartouche / Disque dur / Réseau
















// Analyse argv. Renvoie < 0 pour « continuer », sinon le code de sortie : 0 pour
// --help / --version (sortie NORMALE, avant toute fenêtre — c'est ce qui les rend
// testables sans écran, chantier A8), 2 pour une option inconnue. Les arguments
// positionnels restants (ROM, disque) ressortent dans `pos`.
//
// ⚠ Une option inconnue est REFUSÉE, pas ignorée : jusqu'au 2026-08-26 une faute de
// frappe (`--kisok`, `--crt-presets`) partait sans le moindre message et l'utilisateur
// croyait l'avoir activée.
static int parseCommandLine(Workstation& ws, App& A, int argc, char** argv,
                            std::vector<std::string>& pos, std::string& workstationDir) {
    Config& cfg = A.cfg;
    int audioLatencyCli = 0;   // 0 = pas d'override CLI (on garde la valeur du neost.cfg)
    //   --kiosk            : borne en vrai plein écran EXCLUSIF (reste au-dessus de
    //                        tout, ne peut pas être recouvert par une autre fenêtre).
    //   --kiosk-monitor N  : moniteur cible (0 = principal ; défaut 0).
    // Cibles du parseur (--kiosk-monitor, --run-frames, --shot, --scancode-at,
    // --key-hold, --joy-at, --mouse-at) : elles vivent dans App, avec le pourquoi
    // de chacune — cf. gui/App.hpp § « Harnais d'injection ».
    // Terminal SOBRE par défaut (util/Log.hpp) : résumé de la machine, une ligne par
    // action, les vrais avertissements. --verbose ou NEOST_VERBOSE=1 rendent tout.
    neost::log::setVerbose(std::getenv("NEOST_VERBOSE") != nullptr);
    for (int i = 1; i < argc; ++i)
        if (argv[i] && std::string(argv[i]) == "--verbose") neost::log::setVerbose(true);
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i] ? argv[i] : "";
        if (a == "--version") {           // identité de build (release-readiness)
#ifdef NEOST_VERSION
            std::printf("NeoST %s (commit %s, built %s)\n", NEOST_VERSION,
                        neost::build::kCommit, neost::build::kDate);
#else
            std::printf("NeoST (unknown version) (commit %s, built %s)\n",
                        neost::build::kCommit, neost::build::kDate);
#endif
            return 0;
        }
        // --help : sortie AVANT toute création de fenêtre (comme --version), ce qui la
        // rend testable sans écran — c'est la seule surface du GUI que la CI peut
        // exercer aujourd'hui (chantier A8).
        if (a == "--help" || a == "-h") {
            std::printf(
                "NeoST - Atari ST emulator\n"
                "Usage: neost [options] [<rom.img> [<disk.st>]]\n"
                "       neost [options] <disk.st|.msa|.dim|.stt|.stx|.ipf>\n"
                "\n"
                "  --help, -h            this help\n"
                "  --version             build identity\n"
                "  --verbose             detailed terminal log (also NEOST_VERBOSE=1)\n"
                "  --kiosk               kiosk (arcade cabinet) mode\n"
                "  --kiosk-monitor N     monitor index for kiosk mode\n"
                "  --audio-latency MS    audio cushion in ms (default 85, Falcon 240, clamped 20-250;\n"
                "                        raise to 120-150 on a tight machine - an underrun\n"
                "                        costs an audible gap, a little more latency does not)\n"
                "  --crt                 enable CRT effects\n"
                "  --crt-preset NAME     off|light|arcade|phosphor (implies --crt)\n"
                "  --workstation DIR     boot a generated NeoST Workstation on a Falcon 040\n"
                "                        using only the profile files and explicit host access flags\n"
                "  --natfeats            enable native calls (logging, timing, exit, reset, debugger)\n"
                "  --fvdi                virtual fVDI graphics (guest driver required)\n"
                "  --nova                NOVA ET4000 on TT or Mega STE, excludes --fvdi\n"
                "  --hostfs DIR          HostFS on P:, read-only by default (MiNT driver required)\n"
                "  --hostfs-write        allow HostFS writes for this session (requires --hostfs DIR)\n"
                "  --nf-ethernet         virtual Ethernet with built-in NAT (nfeth driver)\n"
                "  --nf-clipboard        share desktop text clipboard with guest (read and write)\n"
                "  --load-state FILE     restore a saved state at startup (same machine setup)\n"
                "  --symbols FILE        debugger symbols (nm-style .sym, a TOS executable, or an ELF with DWARF lines)\n"
                "  --load ADDR:FILE      copy a binary into RAM at ADDR (hex or symbol), after\n"
                "                        --load-state (repeatable)\n"
                "  --break ADDR|SYMBOL|FILE.c:LINE  execution breakpoint (repeatable)\n"
                "  --stop                start paused, debugger open and focused\n"
                "                        e.g. neost --load-state a.state --load 30000:fx.bin\n"
                "                             --break 30000 --stop\n"
                "  --run-frames N        quit after N frames (hidden with --no-config or --heat-at)\n"
                "  --arch-hash-every N   print the neost-headless arch-hash line every N frames\n"
                "                        (host date clocks frozen, as in neost-headless)\n"
                "  --fast-boot 0|1       Workstation: fast boot to the desktop off or on\n"
                "  --printer-fx80        plug the Epson FX-80 printer and open its window; printed\n"
                "                        sheets are saved as PNG in the printouts folder\n"
                "  --printer-model M     same, with another Epson: fx80, rx80, jx80, lx800, ex800,\n"
                "                        lx810, ap2000\n"
                "  --auto PRG            autostart PRG after boot from the GEMDOS drive (e.g.\n"
                "                        C:\\ATABOOT.TTP), like neost-headless --auto\n"
                "  --no-config           built-in defaults: neost.cfg is neither read nor written\n"
                "                        (harness use)\n"
                "  --speed PERCENT       whole-machine pace: 1, 5, 10, 25, 50, 75, 100, 150, 200 or 400\n"
                "  --shot PATH           dump the ST framebuffer as PPM before that exit\n"
                "  --shot-window P N C   dump the RENDERED WINDOW as PPM (P00000.ppm...),\n"
                "                        C frames from emulated frame N (display debugging)\n"
                "  --scancode-at N H     raw ST scancodes (hex, comma-separated) at frame N\n"
                "                        (repeatable; space=39, numeric pad 0-9 =\n"
                "                         70,6d,6e,6f,6a,6b,6c,67,68,69)\n"
                "  --key-hold N          frames a key stays down (default 2)\n"
                "  --joy-at N VAL        HOLD joystick port 1 state VAL from frame N on\n"
                "                        (bits: up$01 down$02 left$04 right$08 fire$80)\n"
                "  --mouse-at N S        mouse script from frame N: L/R/U/D = +/-8 px,\n"
                "                        1/2 = left/right click, . = idle (1 frame each)\n"
                "  --heat-at N CMD       Memory Heatmap window command at frame N (repeatable):\n"
                "                        open, close, collapse, expand, float X Y W H, fit,\n"
                "                        zoom PX, select ADDR, goto ADDR|SYMBOL, mode recent|\n"
                "                        cumulative, opts K=V... (inspector=1, minimap=0...),\n"
                "                        freeze, unfreeze, clear, range A B, jump|memview|\n"
                "                        disasm (open the selection in another view), back,\n"
                "                        forward, watchrange [r|w|rw|off], export PATH.png|.ppm,\n"
                "                        hidpi 0|1|auto, stats (compose time), hot (inspector list);\n"
                "                        gestures: point ADDR, at FX FY, item LABEL, tab NAME,\n"
                "                        inwin NAME, reveal WIN, wheel DY [DX], burst N DY DX K TAG,\n"
                "                        click|dclick [MODS+]BUTTON, drag, menu LABEL[/ENTRY],\n"
                "                        key [MODS+]KEY, layout qwerty|azerty|azerty-pc, type TEXT,\n"
                "                        dock NAME|central, resize W H, appsize W H, noise, wait N,\n"
                "                        state TAG, tip TAG, dockwatch on|off, dump, shot PREFIX.\n"
                "                        A driven run ignores the physical mouse and keyboard.\n"
                "\n"
                "Without a positional argument, the last ROM from neost.cfg is reloaded\n"
                "(or EmuTOS US). A first argument that is a floppy image (not a TOS ROM)\n"
                "boots that floppy on the last ROM. Headless runs: see neost-headless --help.\n");
            return 0;
        }
        if      (a == "--verbose")         { /* lu avant la boucle */ }
        else if (a == "--kiosk")           A.kiosk = A.kioskLaunched = true;
        //   --run-frames N : quitte proprement après N trames ÉMULÉES (pas affichées).
        //   --shot PATH    : dump du framebuffer ST en PPM juste avant cette sortie.
        //   Chantier A8 : c'est la brique qui rend le GUI observable par un harnais —
        //   un job CI sous xvfb peut désormais bâtir la cible `neost`, la faire tourner
        //   N trames et comparer la capture, là où le GUI n'était testable que sur ses
        //   arguments. En interactif, permet aussi de capturer l'état exact d'un rapport
        //   utilisateur (« l'écran est cassé à tel moment ») sans outil externe.
        else if (a == "--workstation") {
            if (i + 1 >= argc || std::string(argv[i + 1]).rfind("--", 0) == 0 || !*argv[i + 1]) {
                std::fprintf(stderr, "--workstation requires a directory\n");
                return 2;
            }
            if (!workstationDir.empty()) {
                std::fprintf(stderr, "--workstation can only be specified once\n");
                return 2;
            }
            workstationDir = argv[++i];
        }
        else if (a == "--natfeats") ws.natfeats = true;
        else if (a == "--fvdi") ws.vdi = true;
        else if (a == "--nova") ws.nova = true;
        else if (a == "--nf-clipboard") ws.clipboard = true;
        else if (a == "--nf-ethernet") ws.ethernet = true;
        else if (a == "--hostfs-write") ws.hostfsWrite = true;
        else if (a == "--hostfs") {
            if (i + 1 >= argc || std::string(argv[i + 1]).rfind("--", 0) == 0 || !*argv[i + 1]) {
                std::fprintf(stderr, "--hostfs requires a directory\n");
                return 2;
            }
            ws.hostfs = argv[++i];
        }
        //   Démarrage en débogage (core/DebugLaunch) : fichiers vérifiés ICI, avant toute
        //   fenêtre (code 2, comme une option inconnue) ; appliqués à la fin d'appInit.
        else if (a == "--load-state" || a == "--symbols" || a == "--break" || a == "--load") {
            if (i + 1 >= argc || !*argv[i + 1] || std::string(argv[i + 1]).rfind("--", 0) == 0) {
                std::fprintf(stderr, "%s requires an argument\n", a.c_str());
                return 2;
            }
            const std::string v = argv[++i];
            std::string file = v;
            if (a == "--load") {
                neost::debuglaunch::LoadSpec spec;
                std::string err;
                if (!neost::debuglaunch::parseLoadSpec(v, spec, err)) { std::fprintf(stderr, "%s\n", err.c_str()); return 2; }
                file = spec.path;
            }
            if (a != "--break" && !fileExists(file)) {
                std::fprintf(stderr, "%s: file not found: %s\n", a.c_str(), file.c_str());
                return 2;
            }
            if      (a == "--load-state") A.dbgCli.loadState = v;
            else if (a == "--symbols")    A.dbgCli.symbols = v;
            else if (a == "--break")      A.dbgCli.breaks.push_back(v);
            else                          A.dbgCli.loads.push_back(v);
        }
        else if (a == "--stop") A.dbgCli.stop = true;
        else if (a == "--run-frames" && i + 1 < argc) { A.runFrames = std::atol(argv[++i]); A.harnessRun = true; }
        else if (a == "--arch-hash-every" && i + 1 < argc) A.archHashEvery = std::max(0L, std::atol(argv[++i]));
        else if (a == "--fast-boot" && i + 1 < argc) A.fastBootOverride = std::string(argv[++i]) != "0" ? 1 : 0;
        //   --no-config : un banc ne doit pas dépendre du neost.cfg de la machine. Le boot
        //   GUI du palier fast montait le dossier GEMDOS de l'utilisateur (C: tiré de son
        //   neost.cfg), après avoir déjà pris un jour sa disquette A (2026-09-23).
        else if (a == "--no-config") { A.noConfig = true; A.harnessRun = true; }
        else if (a == "--speed" && i + 1 < argc) {
            std::string option = argv[++i];
            bool valid = false;
            for (int speed : neost::pacing::kMachineSpeeds) {
                if (option != std::to_string(speed)) continue;
                A.machineSpeed = speed;
                valid = true;
                break;
            }
            if (!valid) { std::fprintf(stderr, "Invalid machine speed: %s\n", option.c_str()); return 2; }
        }
        //   --printer-fx80 : imprimante branchée et fenêtre ouverte, sans passer par le menu.
        else if (a == "--printer-fx80") { A.printerOn = true; A.showPrinter = true; }
        //   --printer-model M : modèle de l'imprimante (io/EscpModels.hpp), la branche aussi.
        else if (a == "--printer-model" && i + 1 < argc) { A.printerModel = argv[++i]; A.printerOn = true; A.showPrinter = true; }
        else if (a == "--rewind-at" && i + 1 < argc) A.rewindAt = std::atol(argv[++i]);   // harnais : même requête que Ctrl+Alt+R
        else if (a == "--shot" && i + 1 < argc)       A.shotPath = argv[++i];
        //   --auto PRG : même autostart que neost-headless (INF virtuel du HD GEMDOS) ;
        //   sert au lanceur de Linux (tools/run_linux.py), dont les TOS d'origine ne
        //   lancent pas le dossier AUTO d'un C: émulé.
        else if (a == "--auto" && i + 1 < argc)       A.autoStart = argv[++i];
        else if (a == "--shot-window" && i + 3 < argc) {   // PREFIX FROM COUNT
            A.shotWinPrefix = argv[++i];
            A.shotWinFrom   = std::atol(argv[++i]);
            A.shotWinMax    = std::atoi(argv[++i]);
        }
        else if (a == "--key-hold" && i + 1 < argc) {
            // Même borne que le headless : 0 ou négatif n'envoyait jamais le relâchement
            // (touche collée), INT_MAX faisait déborder keyHold + 2.
            const char* txt = argv[++i];
            char* end = nullptr;
            const long v = std::strtol(txt, &end, 10);
            if (end == txt || *end || v < 1 || v > 216000) {
                std::fprintf(stderr, "[main] --key-hold expects a frame count in 1..216000 (got '%s')\n", txt);
                return 2;
            }
            A.keyHold = int(v);
        }
        else if (a == "--scancode-at" && i + 2 < argc) {
            const long f = std::atol(argv[++i]);
            std::vector<uint8_t> sc;
            for (const char* t = argv[++i]; *t; ) {
                sc.push_back((uint8_t)std::strtoul(t, nullptr, 16));
                while (*t && *t != ',') ++t;
                if (*t == ',') ++t;
            }
            A.scanAt.emplace_back(f, std::move(sc));
        }
        else if (a == "--joy-at" && i + 2 < argc) {
            const long f = std::atol(argv[++i]);
            // Masque HEXA comme dans le headless et l'aide (« fire$80 ») : strtoul en
            // base 0 lisait « 80 » en décimal et « $80 » comme 0, sans un mot.
            const std::string txt = argv[++i];
            uint32_t v = 0;
            if (!neost::joyscript::parseHexU32(txt, v) || v > 0xFF) {
                std::fprintf(stderr, "[main] --joy-at expects a hex mask (got '%s')\n", txt.c_str());
                return 2;
            }
            A.joyAt.emplace_back(f, uint8_t(v));
        }
        else if (a == "--mouse-at" && i + 2 < argc) {
            const long f = std::atol(argv[++i]);
            A.mouseAt.emplace_back(f, argv[++i]);
        }
        else if (a == "--heat-at" && i + 2 < argc) {
            // Pilotage de la fenêtre Memory Heatmap (harnais, captures --shot-window).
            const long f = std::atol(argv[++i]);
            const char* cmd = argv[++i];
            if (!heatMapScriptCommandValid(cmd)) {
                std::fprintf(stderr, "[main] --heat-at: unknown command '%s'\n", cmd);
                return 2;
            }
            A.heatAt.emplace_back(f, cmd);
            // Run piloté : neost.cfg et imgui.ini restent figés, avec ou sans --run-frames
            // (sans lui, les ancrages et la configuration du script étaient écrits à la
            // sortie, par-dessus ceux de l'utilisateur).
            A.harnessRun = true;
        }
        else if (a == "--kiosk-monitor" && i + 1 < argc) A.kioskMonitor = std::atoi(argv[++i]);
        //   --audio-latency MS : coussin audio visé (défaut 85, borné [20,250] par Audio).
        //   Monter à 120-150 sur une machine juste (borne Raspberry Pi) : un underrun coûte
        //   un trou audible le temps de ré-amorcer, une latence un peu plus haute non.
        else if (a == "--audio-latency" && i + 1 < argc) audioLatencyCli = std::atoi(argv[++i]);
        //   --crt              : active les effets CRT (façade moniteur).
        //   --crt-preset NAME  : preset (off|leger|arcade|phosphor) ; implique --crt.
        else if (a == "--crt")             A.crtOn = true;
        else if (a == "--crt-preset" && i + 1 < argc) {
            const std::string name = argv[++i];
            if (!applyCrtPreset(name, A.crtParams, A.crtOn))
                std::fprintf(stderr, "[main] unknown CRT preset: '%s' "
                             "(off|light|arcade|phosphor)\n", name.c_str());
        }
        else if (!a.empty() && a[0] == '-') {
            // ⚠ AVALÉ EN SILENCE jusqu'au 2026-08-26 (chantier A8) : une faute de frappe
            // (`--kisok`, `--crt-presets`) partait sans le moindre message et l'option
            // était simplement ignorée — l'utilisateur croyait l'avoir activée. On refuse
            // maintenant, AVANT d'ouvrir la moindre fenêtre, et on renvoie 2 pour qu'un
            // script le voie.
            std::fprintf(stderr, "[main] unknown option: '%s'\n"
                                 "Try 'neost --help' for the list of options.\n", a.c_str());
            return 2;
        }
        else if (!a.empty()) pos.push_back(a);
    }
    if (ws.hostfsWrite && ws.hostfs.empty()) {
        std::fprintf(stderr, "--hostfs-write requires --hostfs DIR\n");
        return 2;
    }
    if (ws.vdi && ws.nova) {
        std::fprintf(stderr, "--nova excludes --fvdi\n");
        return 2;
    }
    // Les overrides CLI priment sur le cfg (et resteront cohérents si le panneau
    // déclenche un save ultérieur en mode fenêtré).
    cfg.crt = A.crtOn; cfg.crtParams = A.crtParams;
    if (audioLatencyCli > 0) cfg.audioLatencyMs = clampAudioLatencyMs(audioLatencyCli);
    return -1;
}

// Le manifeste identifie le format du profil. Les chemins et les autorisations
// viennent de la ligne de commande et du format, jamais des valeurs de l'INI.
// Un second NeoST ne doit pas écrire sur un disque FAT déjà en service.
// Le système libère le verrou du manifeste même après un arrêt brutal.
static bool lockProfile(const std::filesystem::path& manifest, std::shared_ptr<void>& lock) {
#ifdef _WIN32
    HANDLE file = CreateFileW(manifest.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    lock = std::shared_ptr<void>(file, [](HANDLE handle) { CloseHandle(handle); });
#else
    const int fd = open(manifest.c_str(), O_RDONLY | O_CLOEXEC | O_NOFOLLOW);
    if (fd < 0) return false;
    if (flock(fd, LOCK_EX | LOCK_NB) != 0) {
        close(fd);
        return false;
    }
    lock = std::shared_ptr<int>(new int(fd), [](int* handle) {
        close(*handle);
        delete handle;
    });
#endif
    return true;
}

bool prepareWorkstation(const std::string& directory, Workstation& ws, Config& cfg,
                        std::shared_ptr<void>& lock, std::string& preset) {
    std::error_code ec;
    const auto root = fs::canonical(fs::u8path(directory), ec);
    if (ec || !fs::is_directory(root, ec)) {
        std::fprintf(stderr, "--workstation: directory not found: %s\n", directory.c_str());
        return false;
    }
    const auto manifest = root / "workstation.ini", rom = root / "etos512us.img", disk = root / "workstation.img";
    for (const auto& file : {manifest, rom, disk}) {
        if (!fs::is_regular_file(fs::symlink_status(file, ec))) {
            std::fprintf(stderr, "--workstation: expected a regular file: %s\n", file.u8string().c_str());
            return false;
        }
    }

    std::string theme, resolution;
    if (!readWorkstationManifest(manifest.u8string(), theme, resolution)) {
        std::fprintf(stderr, "--workstation: unsupported workstation.ini (expected format=1)\n");
        return false;
    }

    neost::TosInfo info;
    const std::string romName = rom.u8string();
    if (!neost::romprobe::looksLikeTosRom(romName) || !neost::readTosInfo(romName, info) ||
        !info.emuTos || info.size != 512u * 1024 || info.country != 0) {
        std::fprintf(stderr, "--workstation: expected a 512 KiB US EmuTOS ROM in etos512us.img\n");
        return false;
    }
    const auto diskSize = fs::file_size(disk, ec);
    if (ec || diskSize < 1024 || diskSize % 512 != 0) {
        std::fprintf(stderr, "--workstation: workstation.img is not a sector-aligned disk image\n");
        return false;
    }

    if (!lockProfile(manifest, lock)) {
        std::fprintf(stderr, "--workstation: profile already open or unavailable\n");
        return false;
    }
    preset = workstationManifestPreset(theme, resolution);
    cfg.rom = romName;
    cfg.ide = disk.u8string();
    cfg.machine = "falcon";
    cfg.falconCpu = "68040";
    cfg.falconCpuMhz = 32;
    cfg.mem = "14m";
    cfg.ttRamMiB = 64;
    cfg.falconMonitor = "vga";
    cfg.ideOrder = "auto";
    cfg.fpu = false;
    cfg.mono = false;
    ws.vdi = true;
    return true;
}

// Langue de l'ordinateur : le français seul change quelque chose (menus et clavier d'EmuTOS).
static bool hostSpeaksFrench() {
#if defined(__APPLE__)
    bool french = false;
    if (CFArrayRef all = CFLocaleCopyPreferredLanguages()) {           // une application du Finder n'a pas de LANG
        char tag[32] = "";
        if (CFArrayGetCount(all) > 0)
            CFStringGetCString(static_cast<CFStringRef>(CFArrayGetValueAtIndex(all, 0)), tag, sizeof tag, kCFStringEncodingUTF8);
        french = std::strncmp(tag, "fr", 2) == 0;
        CFRelease(all);
    }
    return french;
#elif defined(_WIN32)
    return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_FRENCH;
#else
    for (const char* name : {"LC_ALL", "LC_MESSAGES", "LANG"})
        if (const char* v = std::getenv(name); v && *v) return std::strncmp(v, "fr", 2) == 0;
    return false;
#endif
}

// Raspberry Pi : son processeur graphique peine sur la passe CRT en plein écran, les effets
// y restent donc éteints tant que l'utilisateur ne les demande pas.
// [B] Documentation Raspberry Pi, « Raspberry Pi OS » : le modèle se lit dans
//     /proc/device-tree/model (« Raspberry Pi 4 Model B Rev 1.4 », par exemple).
static bool hostIsRaspberryPi() {
#ifdef __linux__
    if (std::FILE* f = std::fopen("/proc/device-tree/model", "rb")) {
        char model[128] = {};
        const size_t n = std::fread(model, 1, sizeof model - 1, f);
        std::fclose(f);
        return std::string(model, n).find("Raspberry Pi") != std::string::npos;
    }
#endif
    return false;
}

static std::string defaultEmuTos(bool big, bool french, const std::string& exeDir) {
    const std::string base = big ? "roms/etos512" : "roms/etos192";
    const std::string wanted = base + (french ? "fr.img" : "uk.img");
    return fileExists(resolveData(wanted, exeDir)) ? wanted : base + "us.img";
}

// Démarrage en débogage (--symbols, --load-state, --load, --break, --stop), machine prête :
// symboles d'abord (les adresses peuvent en être), puis l'état, PUIS les binaires (l'état
// remplacerait la RAM), les points d'arrêt et l'arrêt. Un échec se dit sur le terminal et
// dans la barre du bas ; le bureau démarre quand même, rien n'est deviné.
static void applyDebugLaunch(App& A) {
    namespace dl = neost::debuglaunch;
    App::DebugLaunchCli& c = A.dbgCli;
    Machine& m = *A.machine;
    std::string problem;
    auto fail = [&](const std::string& text) {
        std::fprintf(stderr, "[debugger] %s\n", text.c_str());
        if (problem.empty()) problem = text;
    };
    if (!c.symbols.empty()) {
        if (A.symbols.load(c.symbols, 0, m.bus.addressMask()))
            std::fprintf(stderr, "[debugger] symbols: %zu loaded from %s%s\n", A.symbols.count(), c.symbols.c_str(),
                         A.symbols.lineCount() ? (", " + std::to_string(A.symbols.lineCount()) + " source lines").c_str() : "");
        else fail("symbols: failed to load " + c.symbols + (A.symbols.lastError().empty() ? "" : ": " + A.symbols.lastError()));
    }
    if (!c.loadState.empty()) {
        if (loadStateAdopting(A, c.loadState)) std::fprintf(stderr, "[debugger] state restored from %s\n", c.loadState.c_str());
        else fail("state refused: " + (m.lastStateError().empty() ? c.loadState : m.lastStateError()));
    }
    const dl::SymbolLookup lookup = [&A](const std::string& name, uint32_t& out) { return A.symbols.lookup(name, out); };
    for (const std::string& spec : c.loads) {
        dl::LoadSpec ls;
        std::string err;
        uint32_t addr = 0;
        if (!dl::parseLoadSpec(spec, ls, err)) { fail(err); continue; }
        if (!dl::resolveAddress(ls.where, lookup, addr)) { fail("--load: unknown address or symbol '" + ls.where + "'"); continue; }
        std::ifstream f(neost::u8::path(ls.path), std::ios::binary);
        const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        if (!f && !f.eof()) { fail("--load: cannot read " + ls.path); continue; }
        neost::paint::BusMemory mem(m.bus, &m.cpu);
        const std::size_t n = dl::inject(mem, addr & m.bus.addressMask(), bytes);
        if (n != bytes.size()) {
            char t[128];
            std::snprintf(t, sizeof t, "--load: %zu of %zu bytes written, $%06X is not RAM", n, bytes.size(),
                          unsigned((addr + uint32_t(n)) & m.bus.addressMask()));
            fail(t);
        } else {
            std::fprintf(stderr, "[debugger] loaded %zu bytes at $%06X from %s\n", n, unsigned(addr & m.bus.addressMask()),
                         ls.path.c_str());
        }
    }
    for (const std::string& b : c.breaks) {
        uint32_t addr = 0;
        if (!dl::resolveAddress(b, lookup, addr)) { fail("--break: unknown address or symbol '" + b + "'"); continue; }
        addr &= m.bus.addressMask() & ~1u;
        if (A.breaks.add(m.cpu, neost::breaklist::Kind::Exec, addr, addr))
            std::fprintf(stderr, "[debugger] breakpoint at $%06X (%s)\n", unsigned(addr), b.c_str());
        else fail("--break: refused at " + b);
    }
    if (c.stop || !c.breaks.empty() || !c.loads.empty()) A.showDbg = true;
    if (c.stop) {
        A.dbgPaused = true;
        A.dbg.machineStop = true;   // le débogueur prend le focus, PC centré (DebugWindows)
        std::fprintf(stderr, "[debugger] started paused at pc=$%06X\n", unsigned(m.cpu.pc()));
    }
    if (!problem.empty()) { A.stateMsg = problem; A.stateMsgFrames = 600; }
}

int appInit(App& A, int argc, char** argv) {
    // Répertoire de l'exécutable (pour retrouver roms/ et disk/ depuis build/).
    // Lancé via le PATH, argv[0] est NU (« neost ») : l'ancien repli « . » faisait
    // écrire neost.cfg/neost.state dans ../ du cwd courant (config « split-brain »).
    // → on résout le vrai chemin : /proc/self/exe (Linux), _NSGetExecutablePath (macOS).
    A.exeDir = [&] {
        std::error_code ec;
#if defined(__linux__)
        const auto self = std::filesystem::read_symlink("/proc/self/exe", ec);
        if (!ec && self.has_parent_path()) return self.parent_path().string();
#elif defined(__APPLE__)
        char buf[4096]; uint32_t sz = sizeof buf;
        if (_NSGetExecutablePath(buf, &sz) == 0) {
            const auto self = std::filesystem::canonical(buf, ec);
            if (!ec && self.has_parent_path()) return self.parent_path().string();
        }
#elif defined(_WIN32)
        // GetModuleFileNameW et non argv[0] : lancé depuis le menu Démarrer ou par
        // association de fichier, argv[0] peut être nu, et le cwd est alors celui de
        // l'explorateur — roms/ et neost.cfg seraient cherchés n'importe où.
        // La version W (et non A) : un chemin contenant des accents — « C:\\Users\\Frédéric »
        // — ressort en mojibake avec la version ANSI et aucun fichier n'est trouvé.
        {
            std::wstring buf(MAX_PATH, L'\0');
            for (;;) {
                const DWORD n = GetModuleFileNameW(nullptr, buf.data(), (DWORD)buf.size());
                if (n == 0) break;                       // échec : on tombera sur argv[0]
                if (n < buf.size()) { buf.resize(n); break; }
                if (buf.size() >= 32768) break;          // borne NT : on abandonne
                buf.resize(buf.size() * 2);              // tronqué : on réessaie plus grand
            }
            if (!buf.empty()) {
                const auto self = std::filesystem::path(buf).lexically_normal();
                if (self.has_parent_path()) return self.parent_path().string();
            }
        }
#endif
        const std::string a0 = argv[0] ? argv[0] : "";
        const auto i = a0.find_last_of('/');
        return (i == std::string::npos) ? std::string(".") : a0.substr(0, i);
    }();
    const std::string& exeDir = A.exeDir;
    // Bandeau, PREMIÈRES lignes du terminal (demande de l'auteur, 2026-11-13) : nom et
    // version, puis licence et auteur. Toujours affiché — sobre ou --verbose — sauf pour
    // --help et --version, qui ont leur propre sortie.
    {
        bool infoOnly = false;
        for (int i = 1; i < argc; ++i) {
            const std::string a = argv[i] ? argv[i] : "";
            if (a == "--help" || a == "-h" || a == "--version") infoOnly = true;
        }
        if (!infoOnly) {
#ifdef NEOST_VERSION
            std::printf("NeoST %s - Atari ST, STE, TT030 & Falcon030 emulator\n", NEOST_VERSION);
#else
            std::printf("NeoST - Atari ST, STE, TT030 & Falcon030 emulator\n");
#endif
            std::printf("GPL-3.0 - (c) 2026 VERHILLE Arnaud\n");
            std::fflush(stdout);
        }
    }
    // Préférences mémorisées (dernier ROM + type de moniteur).
    // --no-config se lit ICI : la ligne de commande n'est analysée qu'après le chargement
    // des préférences (parseCommandLine, plus bas), où l'option arrivait donc trop tard.
    for (int i = 1; i < argc; ++i) {
        const std::string option = argv[i] ? argv[i] : "";
        if (option == "--no-config" || option == "--workstation") A.noConfig = A.harnessRun = true;
    }
    A.cfg = A.noConfig ? Config{} : loadConfig(exeDir);
    Config& cfg = A.cfg;
    A.netDomainsSaved = cfg.netAllowDomains;
    A.cfgPristine = cfg;      // référence figée pour le mode borne (cf. saveConfig)
    A.showHex = cfg.showHex; A.showCpu = cfg.showCpu; A.showBitmap = cfg.showBitmap; A.showChips = cfg.showChips;
    A.showPaint = cfg.showPaint; A.paintZoom = cfg.paintZoom; A.paintGrid = cfg.paintGrid;
    A.showHeat = cfg.showHeat; A.heatOpts = cfg.heatOpts;
    A.showWatch = cfg.showWatch; A.watches.fromConfig(cfg.watches);
    A.showJoy = cfg.showJoy; A.showCfg = cfg.showCfg; A.showFloppy = cfg.showFloppy;
    A.showKbd = cfg.showKbd;
    A.showPrinter = cfg.showPrinter; A.printerOn = cfg.printerFx80; A.printerModel = cfg.printerModel;
    // Disposition ancrée : un imgui.ini écrit par une version antérieure garde des
    // nœuds pour des fenêtres qui n'existent plus (Disk/Cart Library) et ne connaît
    // pas la fenêtre Configuration — qui flotterait alors au-dessus de l'écran ST.
    // On resème la disposition UNE fois, puis on note la version dans neost.cfg.
    static constexpr int kUiVersion = 5;
    const bool uiLayoutOutdated = (cfg.uiVersion < kUiVersion);
    // Accueil : au tout premier lancement (aucune version notée), puis si l'utilisateur le demande.
    A.showWelcome = !A.harnessRun && (cfg.uiVersion <= 0 || cfg.uiWelcomeAlways);
    cfg.uiVersion = kUiVersion;
    A.dockOn   = cfg.dock;     // mode ancré mémorisé (cf. renderDockSpace)
    A.autoZoom = cfg.autoZoom; // zoom adaptatif de l'écran ST (bureau ET kiosk)
    A.mouseSpeed = cfg.mouseSpeed;   // sensibilité de la souris émulée (page Input)
    A.desktopMouse = cfg.desktopMouse;
    A.crtOn    = cfg.crt;      A.crtParams = cfg.crtParams;   // effets CRT (figés en kiosk)
    A.kioskRomDirs = cfg.romDirs;   // dossiers ROM additionnels du menu kiosk (persistés)
    // Sans rom= : EmuTOS britannique, qui donne le 50 Hz des logiciels européens avec un clavier QWERTY (français sur un
    // ordinateur en français) ; celui de 512 Ko pour un TT ou un Falcon demandé (machine= seule) —
    // le 192 Ko ne fait tourner ni l'un ni l'autre.
    // Ligne de commande : arguments POSITIONNELS (ROM, disque) + DRAPEAUX. Le
    // parseur vit à part — c'est la seule surface du frontend qu'un test peut
    // exercer sans écran (--help / --version sortent AVANT la moindre fenêtre).
    std::vector<std::string> pos;
    Workstation ws;
    std::string workstationDir;
    if (const int rc = parseCommandLine(ws, A, argc, argv, pos, workstationDir); rc >= 0) return rc;
    // Effets CRT sans préférence enregistrée ni option : actifs sur un ordinateur de bureau,
    // éteints sur un Raspberry Pi et dans un run piloté (captures comparées au pixel).
    {
        bool crtAsked = false;
        for (int i = 1; i < argc; ++i) {
            const std::string o = argv[i];
            if (o == "--crt" || o == "--crt-preset") crtAsked = true;
        }
        if (!cfg.crtSet && !crtAsked) cfg.crt = A.crtOn = !A.harnessRun && !hostIsRaspberryPi();
    }
    const bool workstationProfile = !workstationDir.empty();
    if (workstationProfile) {
        if (!pos.empty() || ws.nova) {
            std::fprintf(stderr, "--workstation excludes positional ROM/floppy arguments and --nova\n");
            return 2;
        }
        if (!prepareWorkstation(workstationDir, ws, cfg, A.workstationLock, A.workstationPreset)) return 2;
        A.showCfg = A.showFloppy = false;
    }
    const std::string defRom = !cfg.rom.empty() ? cfg.rom
        : defaultEmuTos(machineHas68030(parseMachine(cfg.machine)), !A.harnessRun && hostSpeaksFrench(), exeDir);
    // Sans argument positionnel, ./neost recharge le dernier ROM (ou EmuTOS).
    // Le premier positionnel est REGARDÉ avant d'être pris pour une ROM (util/RomProbe) :
    // jusqu'au 2026-11-12, `neost jeu.st` chargeait la disquette dans la fenêtre ROM
    // (Bus::loadTos accepte 1 octet à 1 Mo) ET la persistait en rom= — le lancement
    // suivant, sans argument, repartait sur la même ROM absurde. Désormais :
    //  · en-tête TOS + taille de ROM → ROM, comme avant ;
    //  · image disquette existante (seul argument) → lecteur A, sur la ROM mémorisée ;
    //  · autre chose (fichier absent, en-tête faux) → refus explicite, code 2, avant
    //    toute fenêtre — rien n'est chargé ni persisté.
    std::string romArg, floppyArg;
    if (!pos.empty()) {
        using neost::romprobe::Positional;
        switch (neost::romprobe::classifyPositional(resolveData(pos[0], exeDir))) {
            case Positional::Rom:
                romArg = pos[0];
                break;
            case Positional::Floppy:
                if (pos.size() > 1) {
                    std::fprintf(stderr, "[main] '%s' is a floppy image, not a TOS ROM: "
                                         "expected <rom.img> [<disk.st>] or a single <disk.st>\n",
                                 pos[0].c_str());
                    return 2;
                }
                floppyArg = pos[0];
                break;
            case Positional::Invalid:
                std::fprintf(stderr, "[main] '%s' is neither a TOS ROM image ($601E/$602E "
                                     "header, 192/256/512/1024 KB) nor a floppy image "
                                     "(.st .msa .dim .stt .stx .ipf, or .zip .7z .gz): refused\n", pos[0].c_str());
                return 2;
        }
    }
    const std::string romLogical = !romArg.empty() ? romArg : defRom;
    const std::string tosPath  = resolveData(romLogical, exeDir);
    if (!romArg.empty()) {
        // Une ROM TT donnée sur la ligne de commande choisit le même profil
        // que sur la page ROM. Un TOS ST explicite permet aussi de quitter le TT.
        neost::TosInfo tos;
        if (neost::readTosInfo(tosPath, tos)) {
            const MachineType requested = parseMachine(cfg.machine);
            const MachineType picked = neost::pickMachineForTos(requested, tos);
            if (machineHas68030(requested) || machineHas68030(picked))
                cfg.machine = machineName(picked);
        }
    }
    const std::string defDisk  = cfg.disk.empty() ? std::string("disks/diskA.st") : cfg.disk;
    // Une archive de programmes peut fournir le dossier GEMDOS dès le démarrage.
    std::string archiveGemdosDir;
    const std::string diskPath = workstationProfile ? std::string{} :
        mountableFloppy(A, resolveData(!floppyArg.empty() ? floppyArg
                                             : pos.size() > 1 ? pos[1] : defDisk, exeDir),
                                             A.kiosk ? nullptr : &archiveGemdosDir);
    if (!floppyArg.empty() && !diskPath.empty())
        std::fprintf(stderr, "[main] '%s' is a floppy image: inserted in drive A "
                             "(ROM: %s)\n", floppyArg.c_str(), defRom.c_str());
    const std::string cartPath = cfg.cart.empty() ? std::string() : resolveData(cfg.cart, exeDir);
    A.disksDir = resolveData("disks", exeDir);   // dossier pour la Disk Library
    A.compDisks.load(resolveData("data/compdisks/CompDisks.json", exeDir));
    A.compDisks.loadSupplement(resolveData("data/compdisks/SuperGAU.json", exeDir));
    A.compDisks.loadSupplement(resolveData("data/compdisks/AtariPD.json", exeDir));
    A.compDisks.loadSupplement(resolveData("data/compdisks/SidecarTridge.json", exeDir));
    A.compDisks.loadSupplement(resolveData("data/compdisks/FaSTClub.json", exeDir));
    A.compDisks.loadSupplement(resolveData("data/compdisks/Floppyshop.json", exeDir));
    A.compDisks.loadSupplement(resolveData("data/compdisks/STFormat.json", exeDir));
    A.compDisks.loadFingerprints(resolveData("data/compdisks/Fingerprints.tsv", exeDir));
    A.compDisks.loadLgdIndex((std::filesystem::path(A.disksDir) / "LGD" / "index.tsv").string());
    A.compDisks.loadLegendIndex((std::filesystem::path(A.disksDir) / "atari-legend.tsv").string());
    A.loadDongleTable();   // crée disks/dongles.txt (titres connus) dès le premier lancement
    A.cartsDir  = resolveData("carts", exeDir);   // dossier pour la Cart Library
    A.hdDir     = resolveData("hd", exeDir);      // dossier pour la fenêtre Hard Disks
    A.gemdosDir = resolveData("gemdos", exeDir);  // lecteur GEMDOS livré avec le dépôt
    A.romsDir   = resolveData("roms", exeDir);    // dossier pour le sélecteur de ROM

    A.dbgMouse = std::getenv("NEOST_DEBUG_MOUSE") != nullptr;
    A.dbgJoy   = std::getenv("NEOST_DEBUG_JOY")   != nullptr;

    glfwSetErrorCallback(onGlfwError);
    // Aucun passage par une fenêtre visible, même avant le premier rendu.
    // Les parcours de menus gardent le vrai contexte GL et les entrées synthétiques.
    A.offscreen = !A.kiosk && A.runFrames > 0 && (A.noConfig || !A.heatAt.empty());
    // Figé avant le branchement du MIDI. Le compteur runFrames décroît ensuite jusqu'à zéro.
    A.silentRun = A.runFrames > 0 || !A.heatAt.empty();
#if defined(__APPLE__) && defined(GLFW_COCOA_MENUBAR)
    if (A.offscreen) glfwInitHint(GLFW_COCOA_MENUBAR, GLFW_FALSE);
#endif
    // Fichiers ouverts par le Finder (macOS) : le gestionnaire doit précéder glfwInit, qui
    // déroule le lancement de NSApplication et y livre les documents (gui/OpenDocuments.hpp).
    installOpenDocumentsHandler();
    if (!glfwInit()) return 1;
    if (A.offscreen) {
        glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
        glfwWindowHint(GLFW_FOCUSED, GLFW_FALSE);
        std::fprintf(stderr, "[harness] offscreen rendering, virtual audio\n");
    }

    // Pas de hint de profil → contexte legacy compatible (GL 2.1, immediate mode).
    // Fenêtre hôte large : elle héberge la fenêtre ImGui "Atari ST Screen" + le debug.
    GLFWwindow* window = nullptr;
    GLFWmonitor* primary = glfwGetPrimaryMonitor();
    if (cfg.uiScale == 0.0f) {
        const GLFWvidmode* mode = primary ? glfwGetVideoMode(primary) : nullptr;
        cfg.uiScale = mode ? neost::uiScale::initial(mode->width, mode->height) : 1.0f;
    }
    if (A.kiosk) {
        int nmon = 0; GLFWmonitor** mons = glfwGetMonitors(&nmon);
        // Index borné DES DEUX côtés : --kiosk-monitor -1 passerait la borne haute
        // seule et lirait mons[-1] (pointeur poubelle → crash dans glfwGetVideoMode).
        GLFWmonitor* mon = (mons && A.kioskMonitor >= 0 && A.kioskMonitor < nmon)
                               ? mons[A.kioskMonitor] : glfwGetPrimaryMonitor();
        const GLFWvidmode* vm = glfwGetVideoMode(mon);
        // Vrai plein écran EXCLUSIF : la fenêtre appartient au moniteur → reste
        // au-dessus de TOUT (panneaux/dock inclus), impossible à recouvrir. Hints
        // calés sur le mode courant → aucun changement de résolution.
        if (vm) {
            glfwWindowHint(GLFW_RED_BITS,     vm->redBits);
            glfwWindowHint(GLFW_GREEN_BITS,   vm->greenBits);
            glfwWindowHint(GLFW_BLUE_BITS,    vm->blueBits);
            glfwWindowHint(GLFW_REFRESH_RATE, vm->refreshRate);
        }
        glfwWindowHint(GLFW_AUTO_ICONIFY, GLFW_FALSE);
        window = glfwCreateWindow(vm ? vm->width : 1280, vm ? vm->height : 860,
                                  "NeoST", mon, nullptr);
    } else {
        const float windowScale = std::max(1.0f, cfg.uiScale);
        int width = int(1280 * windowScale), height = int(860 * windowScale);
        if (primary) {
            // Le chrome agrandi doit garder de la place, tout en laissant la
            // décoration de la fenêtre dans la zone utile de l'écran hôte.
            int availableW = 0, availableH = 0;
            glfwGetMonitorWorkarea(primary, nullptr, nullptr, &availableW, &availableH);
            if (availableW > 80) width = std::min(width, availableW - 40);
            if (availableH > 80) height = std::min(height, availableH - 48);
        }
#ifdef NEOST_VERSION
        const char* title = workstationProfile ? "NeoST " NEOST_VERSION " — Workstation"
                                               : "NeoST " NEOST_VERSION " — Atari ST";
#else
        const char* title = workstationProfile ? "NeoST — Workstation" : "NeoST — Atari ST";
#endif
        const auto* preset = neost::findMachinePreset(A.workstationPreset);
        window = glfwCreateWindow(width, height, preset ? preset->label : title, nullptr, nullptr);
    }
    if (!window) { glfwTerminate(); return 1; }
    A.window = window;
    glfwMakeContextCurrent(window);
    if (A.kiosk) {
        // Curseur masqué + souris capturée d'emblée : les jeux GEM (souris) comme les
        // jeux joystick sont jouables à la borne, sans curseur hôte visible.
        A.mouseCaptured = true;
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        if (glfwRawMouseMotionSupported())
            glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
    }
    // VSync : évite le tearing hôte (une coupure horizontale rare à une hauteur
    // variable, très visible sur les rasters de Super Hang-On). L'ancien bridage
    // dormait 20 ms APRÈS le swap bloquant et tombait donc à 30-37 fps sur un écran
    // 60 Hz ; ce n'est plus le cas : le sommeil ci-dessous vise une échéance ABSOLUE
    // (`emuNext`) et soustrait implicitement le temps passé dans swapBuffers. Si un
    // écran lent fait malgré tout manquer une échéance, la boucle de rattrapage
    // exécute plusieurs trames avant la présentation suivante, donc le temps émulé
    // et la production audio restent à 50/60/71 Hz.
    glfwSwapInterval(A.offscreen ? 0 : 1);

    // Abaisse la machine si le TOS ne la supporte pas (TOS <= 1.04 → ST), comme Hatari.
    const MachineType machType0 = Machine::adjustMachineForTos(parseMachine(cfg.machine), tosPath);
    // Forme CANONIQUE de mem= (alias « 2.5m » → « 2560k », valeur inconnue → celle
    // retenue) : la page Memory compare ui.pendMem aux identifiants de ses boutons
    // radio, et un alias n'en cochait aucun.
    cfg.mem = ramLabel(machineRamBytes(machType0, parseRamBytes(cfg.mem)));
    // Quartz maître (neost.cfg « quartz= ») posé AVANT la construction, comme le headless.
    {
        neost::pacing::Quartz q = neost::pacing::Quartz::Pal;
        if (!cfg.quartz.empty() && !Machine::resolveQuartz(cfg.quartz, machType0, tosPath, q))
            std::fprintf(stderr, "[main] quartz=%s unknown (pal, 32042, 32216, auto) - using pal\n",
                         cfg.quartz.c_str());
        neost::pacing::setQuartzGlobal(q);
        if (q != neost::pacing::Quartz::Pal)
            std::fprintf(stderr, "[main] quartz: %s (CPU %lld Hz)\n",
                         neost::pacing::quartzInfo(q).label, (long long)neost::pacing::cpuHzInt());
    }
    A.framing.reset();
    A.machine = std::make_unique<Machine>(parseRamBytes(cfg.mem), Cpu68k::parseCore(cfg.cpu),
                                          machType0);   // RAM + cœur + modèle (cfg, ajusté au TOS)
    Machine& machine = *A.machine;
    if (A.archHashEvery > 0) machine.freezeHostClocks();   // empreintes comparables d'une session à l'autre
    // Wakestate du ST (wakestate= de neost.cfg, NEOST_WS prioritaire) : gardé par le Shifter à
    // travers resets et reconfigurations ; App::applyConfig le repose à chaque redémarrage à froid.
    machine.shifter.setWakeState(neost::appconfig::effectiveWakeState(cfg, glue::envWakeState()));
    if (ws.nova && machType0 != MachineType::Tt && machType0 != MachineType::MegaSte) {
        std::fprintf(stderr, "--nova requires TT or Mega STE\n");
        return 2;
    }
    ws.natfeats = ws.natfeats || cfg.workstationNatFeats;
    if (!ws.nova && !ws.vdi) {
        ws.vdi = cfg.workstationVdi;
        ws.nova = !ws.vdi && cfg.workstationNova;
    }
    A.workstation = std::make_unique<Workstation>();
    if (!A.configureWorkstation(ws)) return 2;
    machine.nf.speed = [&A, previous = A.machineSpeed, active = false](bool fast) mutable {
        if (fast == active) return;
        if (fast) previous = A.machineSpeed;
        A.machineSpeed = fast ? 400 : previous;
        active = fast;
    };
    // Falcon à 68040 générique (falcon_cpu= de neost.cfg, expérimental ; pas encore de
    // contrôle dans la page Machine) : même RAM rapide que le TT, en $01000000.
    if (machType0 == MachineType::Falcon) {
        FalconCpu fcpu = FalconCpu::Mc68030;
        parseFalconCpu(cfg.falconCpu, fcpu);
        machine.setFalconCpu(fcpu, fcpu == FalconCpu::Dfb1 ? 50 : cfg.falconCpuMhz);
    }
    if (machType0 == MachineType::Tt || machine.bus.falconFastRam())
        machine.setTtRamSize(std::size_t(cfg.ttRamMiB) << 20);
    machine.bus.setTtHdFloppy(!cfg.ttFloppyDd);
    A.hardwareOptionsApply();   // coprocesseur et moniteur du Falcon, avant le résumé ci-dessous
    A.rewind.setPictures(true);
    A.rewind.setEnabled(cfg.rewind || A.rewindAt > 0);
    if (neost::log::verbose())
        std::fprintf(stderr, "[main] CPU core: %s | machine: %s | RAM: %s\n",
                     Cpu68k::coreName(machine.cpu.core()),
                     machineName(machType0), cfg.mem.c_str());
    if (!machine.loadTos(tosPath)) {
        if (workstationProfile) {
            std::fprintf(stderr, "--workstation: could not load etos512us.img\n");
            return 2;
        }
        std::fprintf(stderr, "[main] Starting without a TOS (the CPU will run on nothing).\n");
    } else {
        // Ce qui TOURNE (cf. App::hwRom) : la référence à laquelle applyConfig revient
        // si une ROM demandée plus tard ne se charge pas.
        A.hwTtRamMiB = cfg.ttRamMiB;
        A.hwRom = romLogical; A.hwMachine = cfg.machine; A.hwMem = cfg.mem; A.hwFpu = cfg.fpu;
        A.hwValid = true;
    }
    neost::stkeys::setCountryFromTos(machine.bus.rom);    // pays du TOS → surcharges keymap (FR/DE/UK…)
    if (!neost::log::verbose()) std::fprintf(stderr, "%s\n", neost::machineSummary(machine, tosPath).c_str());
    if (!workstationProfile && archiveGemdosDir.empty() && !machine.loadDisk(diskPath))
        std::fprintf(stderr, "[main] No floppy mounted (%s).\n", diskPath.c_str());
    // Lecteur B mémorisé (diskb=) : remonté au démarrage comme le A. Silencieux si
    // l'image a disparu — un second lecteur vide est un état parfaitement normal. Un
    // diskb= identique au disk= est refusé par Fdc::loadImage (une image, un lecteur).
    if (!cfg.diskb.empty() && !machine.fdc.loadImage(mountableFloppy(A, resolveData(cfg.diskb, exeDir)), 1)) {
        std::fprintf(stderr, "[main] Drive B: not mounted (%s).\n", cfg.diskb.c_str());
        cfg.diskb.clear();
    }
    if (!cartPath.empty() && !machine.loadCart(cartPath))
        std::fprintf(stderr, "[main] No cartridge mounted (%s).\n", cartPath.c_str());
    // Disque dur GEMDOS : mappe un dossier hôte sur C: en redirigeant les appels
    // GEMDOS (façon Hatari). Installe une cartouche système à $FA0000 → exclusif
    // avec une cartouche externe. Mémorisé dans neost.cfg (gemdos=) et configurable
    // via le menu Machine → Disque dur ; NEOST_GEMDOS_DIR prime. Cf. io/GemdosHd.hpp
    // et l'option --gemdos du headless.
    // Les variables d'environnement sont des surcharges de SÉANCE (A.envOverrides) :
    // elles pilotent la machine, jamais neost.cfg — cf. persistableConfig. Une
    // surcharge invalide (dossier/image absents) est dite et la valeur du fichier
    // reprend la main, au lieu de l'effacer.
    A.envOverrides.savedGemdos = cfg.gemdos;
    A.envOverrides.savedAcsi   = cfg.acsi;
    A.envOverrides.savedCart   = cfg.cart;
    if (const char* gd = std::getenv("NEOST_GEMDOS_DIR"); !workstationProfile && gd && *gd) {
        A.envOverrides.gemdos = gd; cfg.gemdos = gd;
    } else if (!archiveGemdosDir.empty()) {
        cfg.gemdos = archiveGemdosDir;
    }
    if (const char* hd = std::getenv("NEOST_ACSI_IMG"); !workstationProfile && hd && *hd) {
        A.envOverrides.acsi = hd; cfg.acsi = hd;
    }
    // Imprimante FX-80 branchée à la dernière session (printer_fx80=).
    // Modèle inconnu (fichier édité à la main, version future) : retour à l'FX-80.
    if (!machine.setPrinterModel(A.printerModel)) A.printerModel = machine.printerModel();
    if (A.printerOn) printerApply(A, machine);
    if (!cfg.gemdos.empty()) {
        if (!cartPath.empty())
            std::fprintf(stderr, "[main] cartridge ignored: incompatible with GEMDOS HD\n");
        bool ok = machine.gemdos.setDirectory(A.resolvePath(cfg.gemdos));
        if (!ok && !A.envOverrides.gemdos.empty()) {
            std::fprintf(stderr, "[main] NEOST_GEMDOS_DIR ignored (not a usable folder): %s\n",
                         A.envOverrides.gemdos.c_str());
            A.envOverrides.gemdos.clear();
            cfg.gemdos = A.envOverrides.savedGemdos;
            ok = cfg.gemdos.empty() || machine.gemdos.setDirectory(A.resolvePath(cfg.gemdos));
        }
        if (!ok) cfg.gemdos.clear();           // dossier invalide → on ne le mémorise pas
    }
    // Protection en écriture (gemdos_ro=1, pas d'interface : clé de neost.cfg) : réglage
    // du montage, posé même sans dossier pour suivre un montage ultérieur par le menu.
    machine.gemdos.setWriteProtect(cfg.gemdosRo);
    if (!A.autoStart.empty() && !machine.gemdos.setAutoStart(A.autoStart))
        std::fprintf(stderr, "[main] --auto ignored (invalid program path): %s\n", A.autoStart.c_str());
    if (cfg.gemdosRo && !cfg.gemdos.empty())
        std::fprintf(stderr, "[main] GEMDOS HD write-protected (gemdos_ro=1)\n");
    // Deux cibles 0 indépendantes sur le TT.
    if (!cfg.acsi.empty()) {
        bool ok = machine.fdc.mountAcsi(A.resolvePath(cfg.acsi));
        if (!ok && !A.envOverrides.acsi.empty()) {
            std::fprintf(stderr, "[main] NEOST_ACSI_IMG ignored (not a usable image): %s\n",
                         A.envOverrides.acsi.c_str());
            A.envOverrides.acsi.clear();
            cfg.acsi = A.envOverrides.savedAcsi;
            ok = cfg.acsi.empty() || machine.fdc.mountAcsi(A.resolvePath(cfg.acsi));
        }
        if (ok && !cfg.acsi.empty())
            std::fprintf(stderr, "[main] ACSI: %d partition(s)\n", machine.fdc.acsiPartitionCount());
        else if (!ok) cfg.acsi.clear();        // image invalide → idem
    }
    const bool scsiPort = machine.machineType() == MachineType::Tt || machineHasDmaScsi(machine.machineType());
    if (scsiPort && !cfg.scsi.empty()) {
        if (machine.bus.ttScsi.mount(A.resolvePath(cfg.scsi)))
            std::fprintf(stderr, "[main] SCSI: %d partition(s)\n", machine.bus.ttScsi.partitionCount());
        else cfg.scsi.clear();
    }
    for (int id = 1; scsiPort && id < TtScsi::kInitiatorId; ++id) {
        auto& key = cfg.scsiIds[size_t(id)];
        if (!key.empty() && !machine.bus.ttScsi.mount(A.resolvePath(key), id)) key.clear();
    }
    A.falconIdeApply();
    if (workstationProfile) {
        if (machine.ide.mountedPath(0).empty()) {
            std::fprintf(stderr, "--workstation: could not mount workstation.img on IDE\n");
            return 2;
        }
        A.workstationDisk = machine.ide.mountedPath(0);
        std::fprintf(stderr, "[workstation] Falcon %s at %d MHz, %zu MiB ST-RAM, %zu MiB fast RAM, fVDI\n",
                     falconCpuName(machine.cpu.falconCpu()), machine.cpu.falconCpuMhz(),
                     machine.bus.ram.size() >> 20, machine.bus.ttRam.size() >> 20);
    }
    A.cdRomApply();
    A.usatanApply();
    // Modem Hayes (modem= dans neost.cfg) : commandes AT sur l'USART → pont TCP.
    // Branché, comme le reste du réseau, par applyPeripherals ci-dessous.
    // EtherNEC (ethernec= dans neost.cfg) : NE2000 sur le port cartouche. Backend
    // par défaut = boucle locale (NetBackendNull une fois un pont NAT intégré
    // absent) : la carte est DÉTECTÉE par le pilote, sans trafic hôte v1.
    A.etherNull = std::make_unique<NetBackendNull>();
    // NAT (slirp= dans neost.cfg) : la sortie Internet RÉELLE de la NE2000 (NAT
    // mode utilisateur, cf. --nat du headless). Un seul point de vérité pour le
    // backend : NAT ouvert → NAT, sinon boucle locale. La bascule est à chaud —
    // la carte vue par le pilote ST ne change pas, seul son « câble » change.
    A.natNet = std::make_unique<NatBackend>();
    // Réseau (NAT, NetUSBee, EtherNEC), fiche MIDI, clé Steinberg (dongle=) et
    // périphériques des ports (joy0= … cartbutton=) : APRÈS cartouche et disques durs,
    // dans l'ordre unique d'App::applyPeripherals — le chargement d'un profil passe
    // par la même fonction.
    A.applyPeripherals();
    // Un périphérique que dongles.txt EXPLIQUE pour la disquette montée au démarrage
    // est réputé image-dérivé : on le marque comme auto-branché (sans rien brancher ni
    // débrancher ici) pour qu'un montage à chaud ultérieur le retire. Sans ça, la clé
    // qu'un auto-plug d'une session PRÉCÉDENTE a persistée dans neost.cfg est
    // indiscernable d'un choix de l'utilisateur, et resterait collée au jeu suivant.
    if (cfg.autoDongle && !diskPath.empty()) {
        for (const auto& r : neost::matchDongleRules(A.loadDongleTable(), diskPath)) {
            if (r.cart) { if (machine.dongle.model() == r.key) A.autoCartKey = r.key; }
            else if (machine.ports.at(r.port) == r.dev) A.autoPortDev[int(r.port)] = r.dev;
        }
    }
    // Sortie MIDI hôte : synthé GM intégré (DLSMusicDevice macOS) et/ou port virtuel
    // (CoreMIDI/ALSA) et/ou appareils matériels. Dès qu'une sortie est ouverte,
    // l'ACIA y envoie MIDI OUT (au lieu du bouclage).
    A.midiOut = std::make_unique<MidiOutHost>();
    MidiOutHost& midiOut = *A.midiOut;
    // Entrée MIDI hôte : un appareil branché (clavier maître, groovebox) entre dans
    // le MIDI IN du ST. Drainé une fois par trame, cf. la boucle principale.
    A.midiIn = std::make_unique<MidiInHost>();
    // Roland MT-32/CM-32L (Munt) : rendu DANS la sortie audio, daté au cycle (pas de gigue).
    A.mt32 = std::make_unique<Mt32Synth>();
    Mt32Synth& mt32 = *A.mt32;
    // Synthé GM intégré (TinySoundFont) : même chemin de rendu que le MT-32 — c'est lui
    // qui sert la case « Built-in General MIDI synth » là où macOS a le DLSMusicDevice.
    A.gm = std::make_unique<GmSynth>();
    GmSynth& gm = *A.gm;
    // Fréquence de sortie visée. Ce n'est PAS forcément celle qu'on obtiendra : le
    // périphérique en négocie une (cf. Audio::rate()), et cette lambda s'exécute AVANT
    // que l'objet Audio n'existe. On la corrige juste après audio.start().
    uint32_t& audioRate = A.audioRate;   // 48 kHz par défaut (cf. App.hpp)
    midiOut.setLeadMs(cfg.midiLeadMs);
    midiOut.setMtcRate(cfg.midiMtc);
    // midiRingApply ouvre l'anneau MIDI (midi_net=) s'il est demandé, puis câble
    // MIDI OUT et MIDI IN (midiOutApply, midiInApply).
    A.midiRingApply();
    if (A.midiLearnUids()) saveConfig(A, exeDir, cfg, &machine);
    machine.mfp.setColorMonitor(!cfg.mono);   // moniteur mémorisé (avant le reset)
    machine.fdc.setFastFdc(cfg.fastfdc);      // FDC rapide mémorisé (accès disque ÷10)
    machine.bus.stePadsWired = cfg.stePads;   // ports DB15 du STE (repos par défaut)
    // Socket MC68881 du Mega STE (cf. Fpu.hpp), coprocesseur du TT et du Falcon.
    A.hardwareOptionsApply();   // coprocesseur et moniteur du Falcon
    A.keyboardApply();
    machine.reset();
    loadRtcFromConfig(machine, cfg);                 // horloge Mega : reprise neost.cfg + pont hôte
    // rom= ne retient QUE ce qui a été chargé (A.hwValid, posé par le loadTos réussi
    // plus haut) : un chemin de ROM faux ne doit pas remplacer le dernier bon.
    if (A.hwValid) cfg.rom = romLogical;
    saveConfig(A, exeDir, cfg, &machine);

    A.audio = std::make_unique<Audio>(machine.psg, &machine.dmasnd);
    Audio& audio = *A.audio;
    audio.setMt32(&mt32);                // Roland MT-32/CM-32L (Munt) mixé dans la sortie
    audio.setGm(&gm);                    // synthé GM intégré (TSF) mixé dans la sortie
    audio.setMixGains(cfg.mixYm, cfg.mixDma, cfg.mixMt32, cfg.mixGm);   // mixeur (page Sound)
    audio.setLatencyMs(uint32_t(cfg.audioLatencyMs < 0 ? 0 : cfg.audioLatencyMs));  // AVANT start (borné dans Audio)
    audio.start(machine.machineType() == MachineType::Falcon, A.silentRun);
    // Le synthé MIDI suit la fréquence négociée par le périphérique de la machine.
    if (audio.ok() && audio.rate() != audioRate) {
        std::fprintf(stderr, "[Audio] device negotiated %u Hz (not %u) — realigning MIDI synths\n",
                     audio.rate(), audioRate);
        audioRate = audio.rate();
        if (mt32.isOpen() || gm.isOpen()) { mt32.close(); gm.close(); A.midiOutApply(); }
    }
    audio.setMasterVolume(cfg.volume);   // volume maître mémorisé (menu Son, neost.cfg)
    // Effet acoustique hôte. Ouvrir la sortie de la machine d'abord pour les
    // périphériques qui ne peuvent accepter qu'un seul flux de lecture.
    A.drive = std::make_unique<DriveSound>(A.silentRun);
    DriveSound& drive = *A.drive;
    // Jeu d'échantillons choisi (drivesound_set=) : Steem SSE par défaut, MAME au choix.
    A.driveSoundAvail = drive.init(resolveData(std::string("roms/drivesound/") +
                                   neost::DriveSoundMix::folder(neost::DriveSoundMix::fromName(cfg.driveSoundSet)), exeDir));
    A.driveSoundOn = A.driveSoundAvail && cfg.driveSound;
    drive.setEnabled(A.driveSoundOn);
    // Branché même sans échantillons : un autre jeu choisi plus tard les apporte (onEvent
    // ne fait rien tant que la sortie est coupée).
    machine.fdc.setSoundSink([&drive, &machine](FdcSound e) {
        if (e == FdcSound::MotorOff || machine.fdc.selectedFloppyInserted())
            drive.onEvent(e);
    });
    // La chaîne DMA/LMC1992 ne s'applique QUE si la machine courante a le son DMA :
    // sur ST/Mega ST le gain de rattrapage LMC (×2, compensation du ½-YM STE)
    // doublait le YM (clipping) et l'état microwire d'une session STE colorait le ST.
    // Prédicat DYNAMIQUE : suit les reconfigure à chaud (applyConfig).
    audio.setDmaGate([&machine] { return machineHasDmaSound(machine.machineType()); });
    audio.setTap([&A](const float* stereo, int frames) {
        if (!A.recorder.recording()) return;
        const Shifter& sh = A.machine->shifter;
        int sx = 1, sy = 1;
        neost::displayScale(sh, sx, sy);
        A.recorder.frame(sh.pixels(), sh.width(), sh.height(), sx, sy, stereo, frames);
    });
    audio.setFalconSource([&machine] { return machine.falconAudio(); });
    // Modèle « push » (Phase C) : on ARME l'horodatage des écritures PSG et des transitions
    // PLAY/STOP du son DMA (cycle CPU dans la trame) ; produceFrame (après runFrame) les
    // rejoue au bon instant et draine chaque trame — contrat de Machine::armAudioClocks.
    machine.armAudioClocks();

    A.screen = std::make_unique<GlScreen>();
    GlScreen& screen = *A.screen;
    screen.init();


    // Callbacks installés AVANT ImGui : ImGui chaîne les nôtres derrière les siens.
    A.ikbd = &machine.ikbd;
    // Émulation joystick clavier : off en mode normal (elle avale les flèches),
    // mais ON d'emblée en KIOSK — une borne se joue au joystick (flèches + Alt droit
    // = feu), sans menu pour l'activer. F11 la rebascule si besoin (jeu clavier).
    A.kbdJoy     = A.kiosk;
    A.kbdJoyPort = cfg.joyport;
    A.port0Auto  = (cfg.port0 == "auto");
    A.joyDeadzone = cfg.joydeadzone;    // zone morte des sticks (mémorisée)
    joymapParse(A, cfg.joymap);            // affectation manettes→ports (par GUID)
    glfwSetKeyCallback(window, onKey);
    glfwSetWindowCloseCallback(window, onWindowClose);   // Workstation en marche : question avant de fermer
    glfwSetMouseButtonCallback(window, onMouseButton);
    // Glisser-déposer : le seul chemin vers un support qui ne vit PAS dans les dossiers
    // du dépôt, faute de sélecteur de fichiers natif (aucune dépendance à ajouter pour
    // ça). Posé AVANT ImGui_ImplGlfw_InitForOpenGL(.., true) : le backend ImGui chaîne
    // vers le callback déjà installé, alors qu'installer après l'écraserait.
    // Callback GLFW : signature imposée, donc SANS capture (elle doit se convertir
    // en pointeur de fonction) — d'où app() plutôt que le paramètre `A`.
    glfwSetDropCallback(window, [](GLFWwindow*, int count, const char** paths) {
        for (int i = 0; i < count; ++i)
            if (paths[i]) app().dropped.emplace_back(paths[i]);
    });

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    if (A.offscreen) ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    // Harnais (--run-frames) : ni lire ni écrire imgui.ini — le run ne dépend pas de
    // la disposition de fenêtres du poste et n'y laisse rien (même règle que le gel
    // de saveConfig). IniFilename=nullptr coupe le chargement ET l'auto-save d'ImGui.
    if (A.harnessRun) ImGui::GetIO().IniFilename = nullptr;
    else {
        // imgui.ini À CÔTÉ de neost.cfg, pas dans le répertoire courant : il porte la
        // disposition ancrée et la taille de la fenêtre, et le défaut d'ImGui (relatif
        // au cwd) ne retenait rien depuis le Finder (cwd = /) et semait un fichier par
        // dossier de lancement. ImGui garde le pointeur : chaîne statique.
        static std::string iniPath;
        iniPath = (std::filesystem::path(cfgPath(A.exeDir)).parent_path() / "imgui.ini").string();
        // Reprise d'un imgui.ini laissé dans le répertoire courant par une version
        // antérieure : la disposition de l'utilisateur n'est pas perdue au passage.
        std::error_code iec;
        if (!std::filesystem::exists(iniPath, iec) && std::filesystem::exists("imgui.ini", iec))
            std::filesystem::copy_file("imgui.ini", iniPath, iec);
        ImGui::GetIO().IniFilename = iniPath.c_str();
    }
#ifdef IMGUI_HAS_DOCK
    // Ancrage (branche `docking` de Dear ImGui) : les fenêtres de debug deviennent
    // des onglets d'une disposition persistante. Le MULTI-VIEWPORT (l'autre apport
    // de la branche) reste volontairement COUPÉ : il sort les fenêtres du contexte
    // GL de la fenêtre hôte, ce que le backend OpenGL 2 immediate-mode et la passe
    // CRT (FBO liés à ce contexte) ne suivent pas.
    if (A.dockOn) ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
#endif
    // Enregistre la taille de la fenêtre PRINCIPALE dans imgui.ini : gestionnaire de
    // réglages personnalisé, posé AVANT le 1er NewFrame (qui charge imgui.ini et applique
    // la taille relue). Un resize marque les réglages « sales » → ImGui resauvegarde.
    registerWindowSettings(A);
    glfwSetWindowSizeCallback(window, [](GLFWwindow*, int, int) {
        if (ImGui::GetCurrentContext()) ImGui::MarkIniSettingsDirty();
    });
    // Police de l'interface : DejaVu Sans (dossier fonts/), nettement plus lisible que
    // la police bitmap intégrée d'ImGui. Doit être chargée AVANT le 1er rendu (l'atlas
    // est construit à la 1re trame). Repli silencieux sur la police par défaut si absente.
    {
        ImGuiIO& io = ImGui::GetIO();
        const std::string fontPath = resolveData("fonts/DejaVuSans.ttf", exeDir);
        if (fileExists(fontPath)) {
            // ⚠ DejaVu Sans occupe une PARTIE de la zone à usage privé (U+F000-F003 =
            // ses ligatures ff/fi/fl/ffi héritées, plus U+F400+) — la MÊME zone où vit
            // Font Awesome. Or ImFontBaked_BuildLoadGlyph parcourt les sources DANS
            // L'ORDRE et retient la PREMIÈRE qui sait fournir le codepoint
            // (imgui_draw.cpp:4590-4610) : la police de base, chargée en premier,
            // gagnait donc contre l'icône fusionnée. Une seule collision en pratique,
            // mais bien visible — **U+F001 = ICON_FA_MUSIC**, la note de la page MIDI,
            // rendue en ligature « fi » illisible à 15 px, donc « l'icône n'apparaît
            // pas ». On EXCLUT la plage FA de la police de texte : le champ existe pour
            // exactement ce cas (« designed to exclude ranges from a font source, when
            // merging fonts with overlapping glyphs », imgui.h:3728). Statique : ImGui
            // garde le POINTEUR jusqu'à la construction de l'atlas.
            static const ImWchar kNoIconRange[] = { 0xF000, 0xF8FF, 0 };
            ImFontConfig baseCfg;
            baseCfg.GlyphExcludeRanges = kNoIconRange;
            io.Fonts->AddFontFromFileTTF(fontPath.c_str(), 15.0f, &baseCfg);
        } else {
            io.Fonts->AddFontDefault();   // base toujours présente (requis avant la fusion FA)
            std::fprintf(stderr, "[main] font %s not found — falling back to the default ImGui font.\n",
                         fontPath.c_str());
        }
        // Fusionne les pictogrammes Font Awesome dans la police courante (menus/boutons).
        const std::string faPath = resolveData("fonts/fa-solid-900.ttf", exeDir);
        if (fileExists(faPath)) {
            static const ImWchar fa_ranges[] = { 0xf000, 0xf8ff, 0 };
            ImFontConfig fcfg;
            fcfg.MergeMode = true;            // ajoute les glyphes FA à la police de base
            fcfg.PixelSnapH = true;
            fcfg.GlyphMinAdvanceX = 14.0f;    // chasse fixe des icônes (alignement)
            fcfg.GlyphOffset.y = 1.0f;        // léger recentrage vertical sur la ligne de texte
            io.Fonts->AddFontFromFileTTF(faPath.c_str(), 13.0f, &fcfg, fa_ranges);
        } else {
            std::fprintf(stderr, "[main] icon font %s not found — no pictograms.\n",
                         faPath.c_str());
        }
    }
    A.monoFont = ImGui::GetIO().Fonts->AddFontDefaultVector();   // incorporée à ImGui : aucun fichier de plus
    theme::apply(cfg.uiAccent, cfg.uiScale);
    // Captures de l'interface (--shot-window) : ouvre ces fenêtres, « roms,levels ».
    if (const char* open = std::getenv("NEOST_UI_OPEN")) {
        const std::string all(open);
        if (all.find("palette") != std::string::npos) A.showPalette = true;
        std::size_t n = 0;
        for (const Panel* p = panels(n); n--; ++p) if (all.find(p->id) != std::string::npos) showPanel(A, p->id);
        std::size_t k = 0;
        for (const Layout* l = layouts(k); k--; ++l) if (all.find(std::string("layout-") + l->id) != std::string::npos) applyLayout(A, l->id);
    }
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    // Harnais --heat-at : entrées physiques coupées dès maintenant (rappels d'ImGui posés).
    if (!A.heatAt.empty()) heatHarnessInstall(A);
    // Disposition d'une version antérieure → on la resème une fois (cf. kUiVersion).
    if (uiLayoutOutdated) A.dockReset = true;
    ImGui_ImplOpenGL2_Init();

    std::printf("[main] Mouse: middle click or Ctrl+Alt+G | F11: keyboard joystick "
                "(arrows + right Alt) | Ctrl+Alt+R: rewind (when enabled)\n");
    // Manettes RÉELLEMENT présentes, avec le port qu'elles pilotent. La ligne disait
    // « USB pad auto-detected (port 1) » à chaque lancement, manette branchée ou non
    // (texte figé, relevé par l'auteur le 2026-11-13). Une manette branchée plus tard
    // est prise à chaud sans message.
    {
        int8_t roles[GLFW_JOYSTICK_LAST + 1], assign[GLFW_JOYSTICK_LAST + 1];
        joyResolveRoles(A, roles);
        stjoy::resolveAssign(roles, assign, A.port0Auto);
        int n = 0;
        for (int jid = GLFW_JOYSTICK_1; jid <= GLFW_JOYSTICK_LAST; ++jid) {
            if (!glfwJoystickPresent(jid)) continue;
            const char* name = glfwJoystickIsGamepad(jid) ? glfwGetGamepadName(jid) : glfwGetJoystickName(jid);
            if (assign[jid] >= 0)
                std::printf("[main] Joystick: %s -> port %d\n", name ? name : "USB pad", int(assign[jid]));
            else
                std::printf("[main] Joystick: %s (not assigned)\n", name ? name : "USB pad");
            ++n;
        }
        if (n == 0) std::printf("[main] Joystick: no USB pad detected (plug one in any time)\n");
    }

    // Bridage à la durée ÉMULÉE de chaque trame : indispensable pour que le temps
    // émulé colle au temps réel — sinon le compteur 200 Hz d'EmuTOS s'emballe et les
    // écarts de double-clic (mesurés en tics) deviennent trop grands. Le vsync ne
    // suffit pas (60 Hz, voire non limitant). ⚠ La période N'EST PAS fixe : la
    // géométrie vidéo (50/60/71 Hz, cf. Shifter::Geometry) change la durée d'une
    // trame — 313×512 cyc ≈ 19,98 ms (50 Hz), 263×508 ≈ 16,66 ms (60 Hz, le défaut
    // d'EmuTOS US et de beaucoup de jeux NTSC), 501×224 ≈ 13,99 ms (mono 71 Hz).
    // L'ancien bridage FIXE à 20 ms ralentissait un écran 60 Hz de ~17 % : temps
    // émulé < temps réel → musique RALENTIE et anneau audio affamé (son HACHÉ, y
    // compris les bruits du lecteur, mixés dans le même anneau) — produceFrame
    // pousse `frameCycles × rate / 8 MHz` échantillons par trame, le thread audio
    // en draine `rate` par seconde : la cadence trame doit suivre la géométrie.
    using clock = std::chrono::steady_clock;
    auto& emuNext = A.emuNext;
    emuNext = clock::now();   // échéance réelle de la prochaine trame émulée

    double& lastMx = A.lastMx; double& lastMy = A.lastMy;
    if (A.kiosk) glfwGetCursorPos(window, &lastMx, &lastMy);   // évite le saut au 1er delta
    // Géométrie fenêtrée de départ (à retrouver en quittant le kiosk). Lancé en
    // --kiosk, on n'a JAMAIS été fenêtré : A.winX/A.winY resteraient à (0,0) et la
    // première sortie de borne collerait la fenêtre à l'origine de l'écran VIRTUEL
    // (donc sur le mauvais moniteur en bi-écran, barre de titre hors champ sous X11).
    // D'où le drapeau : tant qu'il est faux, la sortie de borne centre la fenêtre.
    if (!A.kiosk) {
        glfwGetWindowPos(window, &A.winX, &A.winY);
        glfwGetWindowSize(window, &A.winW, &A.winH);
        A.winGeomValid = true;
    }

    applyDebugLaunch(A);
    A.workstationBootBegin();     // --workstation DIR : suivi du démarrage (rien sans profil)

    return -1;                    // rien à signaler : la boucle peut commencer
}
