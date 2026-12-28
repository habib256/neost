// =============================================================================
//  AppLoop.cpp — la boucle du frontend, et l'arrêt.
//
//  Un tour = entrées hôte → trames émulées dues (rattrapage) → dessin → requêtes
//  posées par les menus → présentation → sommeil jusqu'à l'échéance suivante.
//
//  Découpage (A9) : la vingtaine de variables que les phases se partagent est
//  nommée dans `struct Frame` (un par tour), et chaque phase est une fonction
//  statique `(App& A, Frame& F)`. Déplacements MÉCANIQUES : chaque phase s'ouvre
//  sur des alias (`Machine& machine = *A.machine;`, `int& fbw = F.fbw;`…) et son
//  corps est celui de l'ancienne boucle d'un seul tenant, au caractère près
//  (indentation exceptée). Les `static` de fonction ont suivi la seule phase qui
//  les utilise ; le `static ConfigUi`, partagé, reste dans prepareConfigUi et
//  Frame n'en porte que l'adresse.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/Pacing.hpp"
#include "gui/GlHeaders.hpp"   // GLFW + GL, l'inclusion au même endroit pour tous
#include "gui/CrtEffectStack.h"   // passe d'effets CRT (opt-in, façade moniteur)
#include "core/Symbols.hpp"       // table de symboles du débogueur (noms ↔ adresses)
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <chrono>
#include <thread>
#include <string>
#include <cstdlib>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <cmath>
#include <map>
#include <vector>
#if defined(_WIN32)
// Pas pour une API Windows (la résolution du chemin exécutable vit dans AppInit) :
// pour la GARDE. Si quoi que ce soit tire windows.h ici, ses macros min()/max()
// casseraient tous les std::min / std::max de la boucle.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <timeapi.h>              // timeBeginPeriod (cf. TimerResolution)
#endif

#include "core/Machine.hpp"
#include "core/VideoGlue.hpp"   // glue::envWakeState (NEOST_WS)
#include "net/NetBackend.hpp"
#include "net/NatBackend.hpp"
#ifdef NEOST_WITH_NET
#include "net/HayesModem.hpp"
#include "net/MidiRing.hpp"
#endif
#include "audio/Audio.hpp"
#include "audio/DriveSound.hpp"
#include "io/IkbdHeld.hpp"       // entrée tenue rendue à l'IKBD après une reprise
#include "io/JoystickInput.hpp"
#include "io/MediaScan.hpp"
#include "util/ArchiveDisks.hpp"     // archives déposées : leurs disquettes
#include "util/HostFile.hpp"         // sameFile : une image de disque dur, une seule unité
#include "io/DongleTable.hpp"
#include "core/Framing.hpp"
#include "gui/App.hpp"      // état du frontend (ex-globaux g_*)
#include "gui/CodeWheel.hpp"
#include "gui/LanguageMenu.hpp"
#include "gui/ConfigWindow.hpp"   // fenêtre Configuration + fenêtre Disquettes
#include "gui/CrtUi.hpp"          // presets et réglages des effets CRT
#include "gui/DebugWindows.hpp"   // hexa, CPU, joystick, débogueur
#include "gui/NetDiskNotice.hpp"
#include "gui/TosInstall.hpp"
#include "gui/OpenDocuments.hpp"
#include "gui/PaintEditor.hpp"
#include "gui/PaintFiles.hpp"
#include "gui/DockLayout.hpp"     // ancrage + taille de la fenêtre hôte
#include "gui/PrinterWindow.hpp"  // imprimante FX-80 et sa feuille
#include "gui/InputCallbacks.hpp" // callbacks GLFW clavier/souris
#include "gui/JoyMap.hpp"         // manettes hôte → ports ST, par GUID
#include "gui/KioskMenu.hpp"      // menu plein écran de la borne
#include "gui/MediaPages.hpp"
#include "gui/StScreenView.hpp"   // texture de l'écran ST + cadrages borne/bureau
#include "gui/NavRepeat.hpp"
#include "gui/AppConfig.hpp"
#include "util/MouseScale.hpp"
#include "util/RomProbe.hpp"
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
#include "gui/InfoWindows.hpp"
#include "gui/Panels.hpp"
#include "gui/BeamInspector.hpp"   // fenêtre Beam inspector
#include "gui/StateSlots.hpp"
#include "gui/SettingsIndex.hpp"
#include "gui/FileDialog.hpp"
#include "gui/Theme.hpp"
#include "gui/UiScale.hpp"
#include "gui/UiCommon.hpp"    // pictogrammes Font Awesome + IconButton
#include "gui/MediaPages.hpp"  // pages Disquettes / Cartouche / Disque dur / Réseau

// =============================================================================
//  Frame — l'état d'UN tour de boucle.
//
//  Même geste que `struct App` (gui/App.hpp), à l'échelle d'une itération : les
//  variables que les phases du tour se passent (géométrie du framebuffer, cadrage
//  du zoom, requêtes posées par les menus et consommées en fin de tour). Un `Frame`
//  neuf est construit à CHAQUE tour, exactement comme l'étaient ces locales : rien
//  ne survit d'un tour à l'autre (ce qui doit survivre vit dans App, ou dans les
//  `static` de fonction des phases).
//  Chaque phase s'ouvre sur des alias (`int& fbw = F.fbw;`…) pour que son corps
//  soit resté, au caractère près, celui de l'ancienne boucle.
// =============================================================================
struct Frame {
    // Framebuffer hôte, et région de contenu / cadrage du zoom adaptatif.
    int fbw = 0, fbh = 0;
    neost::ContentRegion screenRegion;
    // Requêtes appliquées en fin de tour, hors rendu ImGui.
    bool reqReset = false, reqHardReset = false, reqRebuild = false;
    // Hard reset demandé par l'UTILISATEUR (menu, barre, borne) — et non conséquence
    // d'un montage : seul moment où l'auto-plug retire ce qu'il avait posé.
    bool userHardReset = false;
    // Profil chargé : réseau, clé et ports à rejouer APRÈS le rebuild (cf. applyRequests).
    bool reqPeripherals = false;
    int  reqMonitor = -1;
    ConfigUi* cfgUi = nullptr;   // le `static ConfigUi` de prepareConfigUi (vit HORS de la trame)
    std::string reqMount, reqMountB; bool reqEject = false, reqEjectB = false;
    std::string reqMountCart; bool reqEjectCart = false;
    std::string reqMountGemdos, reqMountAcsi, reqMountScsi;
    bool reqEjectGemdos = false, reqEjectAcsi = false, reqEjectScsi = false;
    std::array<std::string, 7> reqMountScsiIds;   // cibles SCSI 1 à 6 du TT
    std::array<bool, 7> reqEjectScsiIds{};
    std::array<std::string, 2> reqMountIde;       // Falcon : IDE maître et esclave
    std::array<bool, 2> reqEjectIde{};
    std::array<std::string, 2> reqIdeOrder;       // Falcon : ordre des octets imposé
    std::array<CdRequest, 2> reqIdeCd;            // Falcon : lecteurs ATAPI
    CdRequest reqScsiCd;                          // TT et Falcon : lecteur SCSI
    std::string reqCdAudio;                       // son des lecteurs de CD
    std::string reqFalconMonitor;                 // Falcon : vga, rgb, tv ou mono
    int reqFalconBootMode = -1;                   // Falcon : mot Vsetmode de démarrage (NVRAM)
    int reqMachinePreset = -1;                    // modèle choisi dans la barre d'outils
    int reqLanguage = -1;                         // langue choisie à côté (indice de languageMenu)
    int presetLanguage = -1;                      // pays à écrire dans la NVRAM après la reconstruction
    std::string presetRom;                        // ROM imposée au modèle choisi (démos de l'accueil), vide = choix habituel
    int presetBootMode = -1;                      // Falcon : mot vidéo du modèle, posé après le rebuild
    // Chrome du bureau : posés par une barre, lus par la suivante.
    bool  color = false;
    float menuH = 0.0f, toolPadY = 0.0f, toolH = 0.0f;
};

// Entrées (1/5) : bascules demandées par les callbacks (reprise, plein écran,
// capture souris, GUI ⇄ kiosk), appliquées en tête de tour.
static void applyHostRequests(App& A) {
    using clock = std::chrono::steady_clock;
    Machine& machine = *A.machine;
    GLFWwindow* const window = A.window;
    auto& emuNext = A.emuNext;
    double& lastMx = A.lastMx;
    double& lastMy = A.lastMy;
    if (A.resumeAtariReq) {
        A.resumeAtariReq = false;
        keyboardWindowReleaseAll(machine);
        A.kioskDiskMenu = false;
        A.kioskPage = KIOSK_PAGE_LIST;
        A.kioskZone = KIOSK_ZONE_LIST;
        A.desktopPointer.reset();
        machine.mouseEvent(0, 0, false, false);
        hostCursorPos(window, &lastMx, &lastMy);
        emuNext = clock::now();
    }

    if (A.fullscreenToggleReq) {
        A.fullscreenToggleReq = false;
        A.mouseCaptureToggleReq = false;
        A.toggleFullscreen();
    }

    // Le callback ne touche pas aux coordonnées locales de cette boucle : il
    // pose une requête, puis la bascule est faite ici avant de lire un delta.
    if (A.mouseCaptureToggleReq) {
        A.mouseCaptureToggleReq = false;
        A.mouseCaptured = !A.mouseCaptured;
        A.desktopPointer.reset();
        machine.mouseEvent(0, 0, false, false);
        hostSetCursorMode(window, A.mouseCaptured);
        if (A.mouseCaptured) hostCursorPos(window, &lastMx, &lastMy);
        if (neost::log::verbose()) std::fprintf(stderr, "[mouse] %s\n", A.mouseCaptured ? "captured" : "released");
    }

    // Bascule GUI ⇄ kiosk demandée (Ctrl+Alt+F / menus) : appliquée ICI, en tête de tour,
    // donc entre deux trames émulées — la seule fenêtre où l'instantané se recharge.
    if (A.kioskSwitchReq) {
        const bool on = (A.kioskSwitchReq == 1);
        A.kioskSwitchReq = 0;
        if (A.fullscreen) A.toggleFullscreen();
        A.switchKioskMode(on);
    }
}

// Entrées (2/5) : souris hôte → IKBD (pointeur bureau, ou capture relative).
static void feedMouse(App& A) {
    Machine& machine = *A.machine;
    GLFWwindow* const window = A.window;
    double& lastMx = A.lastMx;
    double& lastMy = A.lastMy;
    if (A.desktopMouse && !A.mouseCaptured && !A.kiosk) {
        auto& pointer = A.desktopPointer;
        if (!mouseReachesSt() || !hostWindowFocused(window)) {
            if (pointer.leftHeld || pointer.rightHeld || !pointer.clicks.empty())
                machine.mouseEvent(0, 0, false, false);
            pointer.reset();
        } else if (!pointer.clicks.empty()) {
            const auto action = pointer.clicks.front();
            if (!action.positioned) {
                machine.mouseEvent(0, 0, action.left, action.right);
                pointer.clicks.pop_front();
            } else if (machine.desktopMouseMove(action.x, action.y, action.left, action.right)) {
                pointer.clicks.pop_front();
            }
        } else if (pointer.hovered || pointer.leftHeld || pointer.rightHeld) {
            double mx, my; hostCursorPos(window, &mx, &my);
            int x, y;
            if (pointer.point(mx, my, x, y, pointer.leftHeld || pointer.rightHeld))
                machine.desktopMouseMove(x, y, pointer.leftHeld, pointer.rightHeld);
        }
    }

    if (A.mouseCaptured) {                  // mouvement relatif → paquet IKBD (boutons inclus)
        double mx, my; hostCursorPos(window, &mx, &my);
        // Sensibilité (A.mouseSpeed, page Input) : le delta HÔTE est mis à l'échelle
        // AVANT d'atteindre l'IKBD. Le brut est consommé en entier et c'est le delta
        // MIS À L'ÉCHELLE qui garde son reste fractionnaire — sinon un facteur < 1
        // perdrait tous les petits mouvements et la souris ST ne bougerait plus du
        // tout sur un déplacement lent.
        const int dx = neost::mousescale::step(mx - lastMx, A.mouseSpeed, A.mouseAccX);
        const int dy = neost::mousescale::step(my - lastMy, A.mouseSpeed, A.mouseAccY);
        lastMx = mx; lastMy = my;             // le delta HÔTE est consommé en entier
        if (dx || dy) {
            // Souris débranchée du ST (joystick sur le port 0, ou overlay borne
            // ouvert) : on CONSOMME quand même le delta, sinon il s'accumule et
            // part en un saut géant au retour.
            if (mouseReachesSt()) {
                const bool l = hostButtonDown(window, GLFW_MOUSE_BUTTON_LEFT);
                const bool r = hostButtonDown(window, GLFW_MOUSE_BUTTON_RIGHT);
                if (A.dbgMouse) std::fprintf(stderr, "[mouse] move dx=%d dy=%d L=%d R=%d\n", dx, dy, l, r);
                machine.mouseEvent(dx * MOUSE_X_SIGN, dy * MOUSE_Y_SIGN, l, r);
            }
        }
    }
}

// Entrées (3/5) : raccourcis de sortie, de zoom et de joystick clavier.
// Même reprise que dans le débogueur, y compris après un arrêt CPU ou DSP.
// Point d'arrêt de la liste à laisser passer (« N fois », condition d'une lecture ou
// d'une écriture, core/BreakList) : compté, puis la trame reprend aussitôt, sans pause.
// La borne laisse tout passer plus bas ; un arrêt provisoire (pas par-dessus, jusqu'au
// curseur) ou du DSP n'est pas à la liste et s'arrête.
static bool passBreak(App& A, Machine& machine) {
    if (A.kiosk || !machine.cpu.breakpointHit() || machine.nf.exiting || machine.nf.debugger) return false;
    const neost::breaklist::Stop s = A.breaks.onStop(machine.cpu, machine.bus.addressMask() > 0xFFFFFFu ? 8 : 6);
    if (!s.resume || (machine.bus.dsp && machine.dsp.breakHit())) return false;
    machine.cpu.clearBreakpointHit();      // arme le passage unique de l'adresse courante
    return true;
}

static void toggleDesktopPause(App& A) {
    if (A.dbgPaused) {
        A.machine->cpu.clearBreakpointHit();
        if (A.machine->bus.dsp) A.machine->dsp.resumeFromBreak();
    }
    A.dbgPaused = !A.dbgPaused;
}

static void pollHotkeys(App& A) {
    if (std::exchange(A.pauseToggleReq, false)) toggleDesktopPause(A);
    // Ralenti : 100 % ↔ la dernière autre vitesse choisie (10 % au départ).
    if (A.machineSpeed != 100) A.lastOtherSpeed = A.machineSpeed;
    if (std::exchange(A.speedToggleReq, false)) {
        A.machineSpeed = A.machineSpeed == 100 ? A.lastOtherSpeed : 100;
        A.emuNext = std::chrono::steady_clock::now();
        char msg[48];
        std::snprintf(msg, sizeof msg, "Speed %d %%", A.machineSpeed);
        A.stateMsg = msg;
        A.stateMsgFrames = 120;
        if (neost::log::verbose()) std::fprintf(stderr, "[speed] %d%%\n", A.machineSpeed);
    }
    Config& cfg = A.cfg;
    GLFWwindow* const window = A.window;
    // Sortie KIOSK. Deux moyens, toujours disponibles (sans menu ni bordure) :
    //  · Alt+F4 : le classique, sortie IMMÉDIATE. Géré explicitement ici car en
    //    plein écran EXCLUSIF le gestionnaire de fenêtres ne relaie pas toujours
    //    l'événement « close » à GLFW.
    //  · Ctrl+Shift+Q maintenu ~0,7 s : chord discret (évite les sorties accidentelles).
    // Le WM (Alt+F4 « normal », bouton fermer) reste actif aussi : on ne bloque
    // jamais glfwWindowShouldClose.
    const bool zoomToggle = std::exchange(A.kioskZoomToggleReq, false);
    if (A.kiosk) {
        const bool alt = hostKeyDown(window, GLFW_KEY_LEFT_ALT) ||
                         hostKeyDown(window, GLFW_KEY_RIGHT_ALT);
        if (alt && hostKeyDown(window, GLFW_KEY_F4))
            glfwSetWindowShouldClose(window, GLFW_TRUE);

        const bool ctrl  = hostKeyDown(window, GLFW_KEY_LEFT_CONTROL) ||
                           hostKeyDown(window, GLFW_KEY_RIGHT_CONTROL);
        const bool shift = hostKeyDown(window, GLFW_KEY_LEFT_SHIFT) ||
                           hostKeyDown(window, GLFW_KEY_RIGHT_SHIFT);
        const bool q     = hostKeyDown(window, GLFW_KEY_Q);
        static int quitHold = 0;
        quitHold = (ctrl && shift && q) ? quitHold + 1 : 0;
        if (quitHold >= 35) glfwSetWindowShouldClose(window, GLFW_TRUE);   // ~0,7 s @ 50 Hz

        if (zoomToggle) {
            A.autoZoom = !A.autoZoom;
            cfg.autoZoom = A.autoZoom;   // sinon un retour au bureau resauverait l'ANCIENNE valeur
            std::fprintf(stderr, "[kiosk] adaptive zoom %s\n", A.autoZoom ? "ON" : "OFF");
        }
    }

    // F11 (front montant) : bascule l'émulation joystick au clavier. Pratique
    // surtout sans ImGui (pas de menu) ; mémorisé en config en fin de boucle.
    {
        static bool f11Prev = false;
        const bool f11 = hostKeyDown(window, GLFW_KEY_F11);
        if (f11 && !f11Prev) {
            A.kbdJoy = !A.kbdJoy;   // bascule de session (jamais persistée)
            A.stateMsg = A.kbdJoy ? "Joystick: the arrows, and right Alt to fire. F11 gives the keys back."
                                  : "The arrows are keys again.";
            A.stateMsgFrames = 200;
            std::fprintf(stderr, "[joystick] keyboard emulation %s (port %d)\n",
                         A.kbdJoy ? "ON" : "OFF", A.kbdJoyPort);
        }
        f11Prev = f11;
    }
}

// Entrées (4/5) : manettes hôte → ports joystick ST, joypads et paddles STE.
static void feedJoysticks(App& A) {
    Machine& machine = *A.machine;
    GLFWwindow* const window = A.window;
    // Joystick hôte → IKBD (manettes USB + émulation clavier). Scruté chaque
    // trame : l'IKBD répond avec cet état aux interrogations $16 / au report
    // auto $14. L'émulation clavier est inhibée si une saisie ImGui a le focus.
    {
        bool kbd = A.kbdJoy;
        if (!A.mouseCaptured && ImGui::GetIO().WantCaptureKeyboard) kbd = false;
        // Pointeur sur la carte de chaleur : ses flèches déplacent la sélection, pas
        // le joystick émulé (heatMapClaimsKey les retient déjà hors du clavier ST).
        if (!A.mouseCaptured && A.heatKeys.mapHovered) kbd = false;
        // Run piloté (--heat-at) : le clavier physique est coupé, l'émulation joystick
        // au clavier aussi (elle lit les touches par glfwGetKey, hors de onKey).
        if (A.heatHarness) kbd = false;
        uint8_t joy0 = 0, joy1 = 0;
        int8_t joyRoles[GLFW_JOYSTICK_LAST + 1];
        joyResolveRoles(A, joyRoles);   // affectation par GUID (menu kiosk « Joysticks »)
        stjoy::compose(window, kbd, A.kbdJoyPort, A.joyDeadzone, joy0, joy1, joyRoles, A.port0Auto);
        const uint8_t pulse = std::exchange(A.kbdJoyPulse, uint8_t(0));
        // Une touche latchée dont l'opposée est tenue maintenant (gauche tapée puis droite) ne
        // s'ajoute pas : un vrai joystick ne ferme jamais deux contacts opposés.
        if (kbd) {
            uint8_t& port = A.kbdJoyPort == 0 ? joy0 : joy1;
            port |= uint8_t(pulse & ~neost::touchhold::JoyHold::opposite(port));
        }
        // Port 0 occupé par un joystick (manette affectée, ou clavier qui le vise) :
        // sur un vrai ST il a pris la place de la souris — on la débranche.
        {
            int8_t asg[GLFW_JOYSTICK_LAST + 1];
            stjoy::resolveAssign(joyRoles, asg, A.port0Auto);
            bool occ = kbd && A.kbdJoyPort == 0;
            for (int jid = GLFW_JOYSTICK_1; jid <= GLFW_JOYSTICK_LAST; ++jid) if (asg[jid] == 0) occ = true;
            A.port0Joystick = occ;
        }
        // Overlay kiosk ouvert : la manette pilote l'overlay → on n'envoie
        // rien au ST (sinon le jeu bougerait pendant la navigation).
        if (A.kioskDiskMenu) { joy0 = 0; joy1 = 0; A.joyHold[0] = A.joyHold[1] = {}; }
        else { joy0 = A.joyHold[0].sample(joy0); joy1 = A.joyHold[1].sample(joy1); }
        machine.setJoysticks(joy0, joy1);        // IKBD + joypads STE ($FF9200/02)
        // Boutons auxiliaires manette → touches ST : X = ESPACE, Y = RETURN
        // (cf. stjoy::readAux — jeux « PRESS SPACE » jouables sans clavier).
        // Make/break IKBD sur les FRONTS ; tout est relâché quand l'overlay
        // kiosk s'ouvre (la manette pilote alors le menu, pas le jeu).
        {
            static uint8_t prevAux = 0;
            uint8_t aux = A.kioskDiskMenu ? 0 : stjoy::composeAux(joyRoles, A.port0Auto);
            const uint8_t delta = aux ^ prevAux;
            if (delta & stjoy::AUX_SPACE)
                machine.keyEvent(0x39, aux & stjoy::AUX_SPACE);   // ESPACE
            if (delta & stjoy::AUX_RETURN)
                machine.keyEvent(0x1C, aux & stjoy::AUX_RETURN);  // RETURN
            prevAux = aux;
        }
        // Paddles / axes analogiques STE ($FF9211-17) : axes BRUTS de la
        // première manette hôte (stick gauche, sans zone morte — la plage
        // $04-$43 du STE est déjà grossière). Pad A = port « jeux ».
        for (int jid = GLFW_JOYSTICK_1; jid <= GLFW_JOYSTICK_LAST; ++jid) {
            GLFWgamepadstate gs;
            if (glfwJoystickPresent(jid) && glfwGetGamepadState(jid, &gs)) {
                machine.setStePadAnalog(0, gs.axes[GLFW_GAMEPAD_AXIS_LEFT_X],
                                                 gs.axes[GLFW_GAMEPAD_AXIS_LEFT_Y]);
                break;
            }
        }
        A.lastJoy0 = joy0; A.lastJoy1 = joy1;   // pour la fenêtre Joystick
        // Diagnostic manette (NEOST_DEBUG_JOY=1) : ~3×/s, état brut des axes.
        if (A.dbgJoy) { static int t = 0; if (++t % 16 == 0) stjoy::debug(window, kbd, A.kbdJoyPort, A.joyDeadzone); }
    }
}

// Entrées (5/5) : IPL réévalué, relâche différée des frappes du menu kiosk.
static void finishInputs(App& A) {
    Machine& machine = *A.machine;
    machine.cpu.updateIpl();               // entrées reçues → réévalue l'IPL

    // Relâche différée de la touche/clic envoyé depuis la page Clavier du menu :
    // l'appui (MAKE) a été posé quand l'utilisateur a validé ; on relâche (BREAK)
    // quelques trames plus tard → frappe brève que le jeu voit passer.
    if (A.kioskInjectHold > 0 && --A.kioskInjectHold == 0) {
        if (A.kioskKeyRelease >= 0) {
            machine.keyEvent((uint8_t)A.kioskKeyRelease, false);
            A.kioskKeyRelease = -1;
        }
        if (A.kioskMouseRelL || A.kioskMouseRelR) {
            machine.mouseEvent(0, 0, false, false);
            A.kioskMouseRelL = A.kioskMouseRelR = false;
        }
    }
}

template <class F> static bool keepingHeldInput(Machine& machine, F&& load);   // plus bas

// Trames émulées dues (rattrapage temps réel), ou pas-à-pas du débogueur.
static void runDueFrames(App& A) {
    using clock = std::chrono::steady_clock;
    Machine& machine = *A.machine;
    GLFWwindow* const window = A.window;
    MidiOutHost& midiOut = *A.midiOut;
    MidiInHost& midiIn = *A.midiIn;
    Audio& audio = *A.audio;
    auto& hayesModem = A.hayesModem;
    auto& emuNext = A.emuNext;
    A.drive->setGain(audio.masterVolume() * A.cfg.mixDrive);
    A.drive->setSpeed(A.machineSpeed);
    A.drive->setMotor(machine.fdc.motorOn() && machine.fdc.selectedFloppyInserted());
    // RATTRAPAGE : on émule autant de trames que le temps réel l'exige depuis la
    // dernière itération (pattern émulateur classique). Une itération GUI coûte
    // ce qu'elle coûte (ImGui + GL + granularité de sleep macOS ≈ 22-25 ms,
    // App Nap, fenêtre déplacée…) : si on n'exécutait qu'UNE trame par tour, la
    // boucle plafonnait à ~40 trames/s → temps émulé RALENTI de 20 % et anneau
    // audio affamé (son HACHÉ — le bug « musique lente + hachée »). Ici le temps
    // émulé suit le temps réel quel que soit le débit du GUI : tour lent → 2
    // trames émulées (l'affichage en saute une, inaperçu), tour rapide → 0 ou 1.
    // `emuNext` = échéance réelle de la PROCHAINE trame émulée ; chaque trame la
    // repousse de SA durée émulée (géométrie 50/60/71 Hz).
    // PAUSE KIOSK : menu ouvert (hors page Clavier, qui doit laisser tourner le
    // jeu pour qu'il reçoive les touches envoyées) → on gèle l'émulation. À la
    // reprise on recale l'échéance sur maintenant (aucun rattrapage en rafale).
    const bool kioskPaused = A.kiosk && A.kioskDiskMenu && A.kioskPage != KIOSK_PAGE_KEYS;
    // La borne n'a pas de fenêtre Debugger, donc aucun moyen de reprendre : une pause
    // posée au bureau puis emportée par Ctrl+Alt+F gèlerait la borne pour de bon.
    // Inspecteur du faisceau et éditeur de dessin (adresse lue par chaque ligne, pour l'aperçu à
    // l'arrêt) : journal des écritures attaché fenêtre ouverte seulement (observation).
    machine.shifter.setWriteLog((A.showBeam || A.showPaint) && !A.kiosk ? &A.beamLog : nullptr);
    // Profileur : compteur attaché fenêtre ouverte et mesure en cours seulement (observation).
    if (A.profRunning && (!A.showProfiler || A.kiosk)) profilerStop(A, machine);
    machine.cpu.setProfiler(A.profRunning ? &A.profiler : nullptr);
    if (!A.dbgPaused) A.beamRun.reset();
    if (A.dbgPaused) machine.cpu.cancelStepRun();
    if (A.kiosk && A.dbgPaused) {
        machine.cpu.clearBreakpointHit();   // skip-once : l'instruction du point d'arrêt passe
        if (machine.bus.dsp) machine.dsp.resumeFromBreak();
        A.dbgPaused = false;
        A.dbgStepFrame = A.dbgStepInstr = A.dbgStepOver = A.dbgStepOut = false;
    }
    // Step Back : ancrages débogueur ouvert seulement (un état par sortie de pause).
    const bool stepBackOn = A.showDbg && !A.kiosk;
    // Débogueur fermé : ni ancrage, ni relevé des entrées, ni journal des disques durs.
    if (!stepBackOn && (A.stepBack.depth() || machine.diskUndo())) A.stepBack.detach(machine);
    const bool stepOut = std::exchange(A.dbgStepOut, false);
    const bool stepOver = std::exchange(A.dbgStepOver, false);
    if (A.dbgPaused && (stepOver || stepOut)) {
        if (!machine.parkedInInstruction()
            && (stepOut ? machine.cpu.beginStepOut() : machine.cpu.beginStepOver())) {
            if (machine.bus.dsp) machine.dsp.resumeFromBreak();
            A.dbgPaused = false;
        } else if (stepOut) {
            A.stateMsg = "Step Out is unavailable while the CPU is stopped, halted or held by the blitter";
            A.stateMsgFrames = 180;
        } else {
            A.dbgStepInstr = true;
        }
    }
    // Workstation éteinte proprement : plus aucune trame (panneau « shut down »).
    if (kioskPaused || A.dbgPaused || A.ws.poweredOff) {
        emuNext = clock::now();
        // Harnais (--run-frames) : une machine éteinte ne compte plus de trames ; 300 tours
        // laissent au script le temps de ses dernières captures, puis NeoST se ferme.
        if (A.ws.poweredOff && A.runFrames > 0 && ++A.ws.offTicks == 300) {
            std::fprintf(stderr, "[main] --run-frames: Workstation powered off, quitting\n");
            A.ws.closeConfirmed = true;
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
        // Débogueur en pause : pas-à-pas TRAME (avance une trame puis reste pausé).
        // clearBreakpointHit arme le skip-once → l'instruction du breakpoint passe.
        A.sbWasPaused = A.dbgPaused;
        if (A.dbgPaused && std::exchange(A.dbgStepBack, false)) {
            std::string why;
            uint64_t replayed = 0;
            // Comme après un pas : les écritures PSG et DMA horodatées sont jetées (cf. plus bas).
            const auto settle = [](Machine& m) { m.psg.clearEvents(); m.dmasnd.clearEvents(); };
            // Touches et boutons que l'hôte tient MAINTENANT rendus au point d'arrivée (le passé
            // tenait peut-être Ctrl et Alt de Ctrl+Alt+P) : relevés là, comme toute entrée.
            if (keepingHeldInput(machine, [&] { return A.stepBack.stepBack(machine, &why, &replayed, settle); })) {
                std::fprintf(stderr, "[debugger] step back to pc=$%06X (%llu instructions replayed, %zu pauses left)\n",
                             machine.cpu.pc(), static_cast<unsigned long long>(replayed), A.stepBack.depth());
            } else {
                A.stateMsg = "Step Back: " + why;
                A.stateMsgFrames = 240;
                std::fprintf(stderr, "[debugger] step back refused: %s\n", why.c_str());
            }
        }
        if (A.dbgPaused && stepBackOn && (A.dbgStepFrame || A.dbgStepInstr || A.beamRun)) A.stepBack.anchor(machine);
        if (A.dbgPaused && A.dbgStepFrame) {
            A.dbgStepFrame = false;
            machine.cpu.clearBreakpointHit();
            if (machine.bus.dsp) machine.dsp.resumeFromBreak();
            do machine.runFrame(); while (passBreak(A, machine));
            A.joyHold[0].frameDone(); A.joyHold[1].frameDone();
            audio.produceFrame(machine.frameCycles(), machine.sched.now(), A.machineSpeed);
        }
        // Pas-à-pas INSTRUCTION : une seule instruction, ordonnanceur en lockstep
        // (pas de produceFrame — trop court, le son reste muet en pas-à-pas).
        // Les écritures PSG/DMA du pas restent horodatées sur des trames périmées :
        // on les jette (clearEvents re-synchronise aussi le miroir DMA), sinon la
        // reprise les rejouait toutes en rafale écrêtée sur UNE trame.
        if (A.dbgPaused && A.dbgStepInstr) {
            A.dbgStepInstr = false;
            // Instruction garée au milieu d'un blit HOG : pas de pas-à-pas avant qu'elle
            // se termine (Machine::parkedInInstruction) — « Step frame » l'avance.
            // ⚠ else : jusqu'au 2026-11-12 le refus s'affichait PUIS stepInstruction
            // (qui refuse lui aussi, sans bruit) et surtout clearEvents partaient quand
            // même — les écritures PSG/DMA de la trame garée étaient jetées pour rien.
            if (machine.parkedInInstruction()) {
                A.stateMsg = "Step refused: the CPU is halted by a blitter transfer (use Step frame)";
                A.stateMsgFrames = 180;
            } else {
                machine.stepInstruction();
                if (machine.cpu.breakpointHit()) (void)A.breaks.onStop(machine.cpu, machine.bus.addressMask() > 0xFFFFFFu ? 8 : 6);
                machine.psg.clearEvents();
                machine.dmasnd.clearEvents();
            }
        }
        // Inspecteur du faisceau : course vers un point du faisceau, par pas d'instruction.
        if (A.dbgPaused && A.beamRun) beamRunStep(A, machine);
        // Carte de chaleur : l'émulation est arrêtée (pause, pas, point d'arrêt ou
        // watchpoint) — la dernière instruction exécutée attendait sa retraite (l'annonce
        // de la suivante) pour être marquée Exec. Validée ici, une fois : heatFlush
        // l'oublie ensuite, la reprise ne la compte pas deux fois.
        machine.cpu.heatFlush();
    } else {
        // Six trames au plus avant de rendre la main à l'interface. Démarrage accéléré de la
        // Workstation : autant de trames que l'hôte en joue en 30 ms, puis l'interface ; les
        // mêmes trames qu'à 100 %, seul leur rythme change. Le son est produit comme à 100 %
        // (le chemin muet du ralenti, vitesse < 25 %, change l'état sauvegardé : empreintes
        // machine= différentes dès la trame 100, 2026-12-18), sous un volume maître nul ;
        // l'anneau saturé jette le surplus.
        if (stepBackOn && A.sbWasPaused) A.stepBack.anchor(machine);   // la machine repart d'une pause
        A.sbWasPaused = false;
        const bool fast = workstationFastPacing(A);
        const auto fastUntil = clock::now() + std::chrono::milliseconds(30);
        const float volume = audio.masterVolume();
        if (fast) audio.setMasterVolume(0.0f);
        int ran = 0;
        while (fast ? A.ws.fast && clock::now() < fastUntil : clock::now() >= emuNext && ran < 6) {
#ifdef NEOST_WITH_NET
            if (hayesModem) hayesModem->poll();   // TCP entrant → file RX du MFP
            // Anneau MIDI : émet la trame précédente, collecte l'amont dans le tampon
            // de gigue (MIDI_RX le consomme au débit série), comme le headless.
            if (A.midiRing) A.midiRing->poll([](uint8_t) { return false; });
#endif
            if (machine.ne2000.enabled()) machine.ne2000.poll();   // trames RX → anneau
            // Sortie MIDI horodatée : cette trame DOIT commencer à emuNext (temps réel).
            if (midiOut.anyOpen()) midiOut.anchor(machine.sched.now(), emuNext, A.machineSpeed);
            // Injections datées (harnais A8) — appliquées APRÈS le polling manettes
            // du tour (qui écrase le port 1) et AVANT l'émulation de la trame.
            for (const auto& [jf, jv] : A.joyAt)
                if (A.emuFrame >= jf) {
                    machine.setJoysticks(0, jv);   // IKBD et pads du STE, relevé du Step Back
                }
            // Souris scriptée — port à l'identique du headless (mêmes tokens,
            // même relâche implicite du clic au token suivant).
            for (const auto& [mf, mscript] : A.mouseAt) {
                if (A.emuFrame < mf) continue;
                const long idx = A.emuFrame - mf;
                if (idx < (long)mscript.size()) {
                    static bool mL = false, mR = false;
                    const char t = mscript[idx];
                    int dx = 0, dy = 0; bool l = false, r = false;
                    switch (t) {
                        case 'L': dx = -8; break;
                        case 'R': dx =  8; break;
                        case 'U': dy = -8; break;
                        case 'D': dy =  8; break;
                        case '1': l = true; mL = true; break;
                        case '2': r = true; mR = true; break;
                        case '3': l = r = true; mL = mR = true; break;
                        default: break;                       // '.' = idle
                    }
                    if (t != '1' && t != '3' && mL) { l = false; mL = false; }
                    if (t != '2' && t != '3' && mR) { r = false; mR = false; }
                    machine.mouseEvent(dx, dy, l, r);
                }
            }
            const int stride = (A.keyHold + 2 > 4) ? A.keyHold + 2 : 4;
            for (const auto& [sf, sl] : A.scanAt) {
                if (A.emuFrame < sf) continue;
                const long rel = A.emuFrame - sf;
                const long idx = rel / stride;
                if (idx < (long)sl.size()) {
                    const int ph = int(rel % stride);
                    if      (ph == 0)         machine.keyEvent(sl[idx], true);
                    else if (ph == A.keyHold) machine.keyEvent(sl[idx], false);
                }
            }
            workstationBeforeFrame(A);
            do machine.runFrame(); while (passBreak(A, machine));   // une trame (timing + décodage)
            A.joyHold[0].frameDone(); A.joyHold[1].frameDone();
            workstationAfterFrame(A);
            if (machine.nf.exiting || machine.nf.debugger) break;
            audio.produceFrame(machine.frameCycles(), machine.sched.now(), A.machineSpeed);
            if (!audio.ok() && A.recorder.recording()) {   // sans périphérique, pas de prise (Audio::setTap) : image et silence
                int sx = 1, sy = 1;
                neost::displayScale(machine.shifter, sx, sy);
                A.recorder.frame(machine.shifter.pixels(), machine.shifter.width(), machine.shifter.height(), sx, sy, nullptr,
                                 int(neost::pacing::frameNanos(machine.frameCycles(), A.machineSpeed) * 48000 / 1000000000));
            }
            A.rewind.onFrame(machine);
            ++A.emuFrame;
            if (A.profRunning && A.profFramesLeft > 0 && --A.profFramesLeft == 0) profilerStop(A, machine);
            if (A.archHashEvery > 0 && A.emuFrame % A.archHashEvery == 0) {
                // --arch-hash-every : même ligne que neost-headless (preuve d'équivalence d'un rythme).
                uint64_t hm = 0, hc = 0;
                if (machine.archHash(hm, hc))
                    std::printf("arch-hash frame=%ld machine=%016llx cpu=%016llx\n", A.emuFrame,
                                static_cast<unsigned long long>(hm), static_cast<unsigned long long>(hc));
                std::fflush(stdout);
            }
            if (A.rewindAt > 0 && A.emuFrame == A.rewindAt) A.rewindReq = true;
            // --run-frames : sortie AUTOMATIQUE après N trames émulées (chantier A8).
            // Le décompte est fait ICI, au site d'émulation nominal — le pas-à-pas du
            // débogueur (sites runFrame du mode pausé) ne compte pas, c'est voulu :
            // l'option sert un harnais, pas une session de débogage.
            if (A.runFrames > 0 && --A.runFrames == 0) {
                // Bilan de l'entrée MIDI hôte, comme le headless. Le GUI est le SEUL
                // à tourner en temps réel : le headless émule ~19x plus vite, donc
                // une source MIDI réelle y est toujours le facteur limitant et n'y
                // mesure jamais le débit de l'ACIA. C'est donc ici, et nulle part
                // ailleurs, qu'on peut vérifier les 3125 o/s du câble.
                if (midiOut.anyOpen())
                    std::fprintf(stderr, "[main] MIDI OUT: lead %d ms, %llu byte(s) sent late\n",
                                 midiOut.leadMs(), (unsigned long long)midiOut.lateBytes());
                if (midiIn.isOpen())
                    std::fprintf(stderr, "[main] MIDI IN: %llu bytes into the ACIA from \"%s\""
                                 " (%llu dropped)\n",
                                 (unsigned long long)midiIn.delivered(),
                                 midiIn.isOpen() ? midiIn.openNames().front().c_str() : "",
                                 (unsigned long long)midiIn.dropped());
                if (!A.shotPath.empty()) {
                    int w = 0, h = 0;
                    const uint32_t* px = machine.nf.display(w, h);
                    if (!px) {
                        px = machine.shifter.pixels();
                        w = machine.shifter.width();
                        h = machine.shifter.height();
                    }
                    std::FILE* f = std::fopen(A.shotPath.c_str(), "wb");
                    bool ok = f != nullptr;
                    if (f) {
                        ok = std::fprintf(f, "P6\n%d %d\n255\n", w, h) > 0;
                        for (int k = 0; k < w * h && ok; ++k) {
                            const uint32_t c = px[k];               // ARGB8888
                            const unsigned char rgb[3] = {
                                (unsigned char)((c >> 16) & 0xFF),
                                (unsigned char)((c >> 8)  & 0xFF),
                                (unsigned char)( c        & 0xFF) };
                            ok = std::fwrite(rgb, 1, 3, f) == 3;
                        }
                        if (std::fclose(f) != 0) ok = false;   // disque plein : échec au flush
                    }
                    std::fprintf(stderr, ok ? "[main] shot -> %s (%dx%d)\n"
                                            : "[main] FAILED shot %s (%dx%d)\n",
                                 A.shotPath.c_str(), w, h);
                    if (!ok) A.captureFailed = true;
                }
                glfwSetWindowShouldClose(window, GLFW_TRUE);
            }
            emuNext += std::chrono::nanoseconds(
                neost::pacing::frameNanos(machine.frameCycles(), A.machineSpeed));
            ++ran;
            if (machine.debugBreakHit()) {   // 68000/68030, ou DSP56001 (Falcon)
                if (A.kiosk) {
                    // Borne : les points d'arrêt sont ignorés (cf. ci-dessus) — on
                    // repart aussitôt, la trame interrompue reprend à l'appel suivant.
                    machine.cpu.clearBreakpointHit();
                    if (machine.bus.dsp) machine.dsp.resumeFromBreak();
                } else {
                    // Débogueur : auto-pause, et la fenêtre qui permet de reprendre
                    // revient au premier plan — fermée, la pause était un écran figé
                    // et muet sans explication.
                    machine.cpu.cancelStepRun();
                    A.dbgPaused = true;
                    A.showDbg = true;
                    A.dbg.machineStop = true;            // le débogueur prend le focus (DebugWindows)
                    if (machine.bus.dsp && machine.dsp.breakHit()) A.showChips = true;   // onglet DSP56001
                    break;
                }
            }
        }
        if (fast) {
            audio.setMasterVolume(volume);
            emuNext = clock::now();                    // rien à rattraper après une rafale
        }
        else if (ran == 6) {
            // Après un à-coup, garder les trames que le coussin du Falcon peut
            // encore couvrir. Les tours suivants les produiront : effacer déjà
            // leur échéance faisait perdre de la réserve à chaque à-coup.
            const auto backlog = audio.ok() && machine.machineType() == MachineType::Falcon
                ? std::chrono::milliseconds(Audio::effectiveLatencyMs(uint32_t(A.cfg.audioLatencyMs), true))
                : std::chrono::milliseconds(0);
            emuNext = std::max(emuNext, clock::now() - backlog);
        }
    }
}

// Reprise d'un état ou retour arrière : ce que l'hôte tient (bouton, touche, joystick, et la
// frappe de la borne dont la relâche est en attente) est rendu à l'IKBD (io/IkbdHeld.hpp).
// La relâche en attente garde donc son MAKE : elle n'est plus annulée ici.
template <class F> static bool keepingHeldInput(Machine& machine, F&& load) {
    const auto held = neost::ikbdheld::captureFrom(machine);
    const bool ok = load();
    neost::ikbdheld::restoreTo(machine, held);
    return ok;
}

// Un état pris sous un autre wakestate (ST, Mega ST) l'impose pour la session, comme libretro
// (loadWithSavedWakeState), au lieu d'être refusé ; neost.cfg n'est pas récrit. Les
// instantanés du retour arrière, pris sous l'ancien, sont vidés. Refusé, l'ancien revient.
static bool loadAdoptingWakeState(App& A, const std::string& path) {
    Machine& m = *A.machine;
    const int before = m.shifter.wakestate();
    int ws = before;
    std::vector<uint8_t> buf;
    if (!machineHasWakeState(m.machineType()) || !m.readStateFile(path, buf)
        || !Machine::stateWakeState(buf.data(), buf.size(), ws) || ws == before)
        return m.loadStateFile(path);
    m.shifter.setWakeState(ws);
    if (!m.loadState(buf.data(), buf.size())) { m.shifter.setWakeState(before); return false; }
    A.rewind.clear();
    std::fprintf(stderr, "[state] wake state WS%d taken from the state (was WS%d)\n", ws, before);
    return true;
}

bool loadStateAdopting(App& A, const std::string& path) {
    A.machine->lastStateError_.clear();
    return loadAdoptingWakeState(A, path);
}

// Rechargement du slot de save-state (Ctrl+Alt+F7, menu Machine, page Emulation), avec la
// RAISON d'un échec. Les trois sites affichaient « No state / failed » : depuis que
// l'en-tête porte la clé, les ports et le FDC rapide (v60), un état se refuse pour bien
// des raisons, et l'utilisateur ne pouvait pas savoir laquelle corriger.
static bool loadQuickState(App& A, const char* okText, int slot = 0) {
    // Workstation en marche : la question d'abord (arrêt propre, extinction, annulation) ; la
    // reprise retenue revient ici après l'arrêt ou l'extinction, sans la reposer.
    if (workstationHold(A, App::WorkstationRun::Then::State,
                        [&A, text = std::string(okText), slot] { loadQuickState(A, text.c_str(), slot); }))
        return false;
    Machine& machine = *A.machine;
    const std::string path = stateSlotPath(A, slot);
    // loadStateFile ne touche pas au motif quand le fichier manque ou ne se lit pas :
    // sans cette remise à zéro, l'échec suivant afficherait le motif du précédent.
    machine.lastStateError_.clear();
    bool ok = false;
    if (!fileExists(path)) {
        A.stateMsg = slot ? "This slot is empty" : "No saved state yet (Ctrl+Alt+F5 saves one)";
    } else {
        ok = keepingHeldInput(machine, [&] { return loadAdoptingWakeState(A, path); });
        const bool retried = std::exchange(A.stateAfterSwitch, false);
        if (!ok && !retried && !A.kiosk && !A.fullscreen && stateNeedsOtherSetup(A, slot)) {
            std::fprintf(stderr, "[state] slot %d needs another setup : %s\n", slot, machine.lastStateError().c_str());
            A.stateSwitchSlot = slot;
            return false;
        }
        if (ok)                                    A.stateMsg = okText;
        if (ok) A.ws.poweredOff = false;          // Workstation éteinte : l'état repris tourne
        else if (!machine.lastStateError().empty()) A.stateMsg = "State refused: " + machine.lastStateError();
        else                                       A.stateMsg = "State file unreadable";
    }
    A.stateMsgFrames = ok ? 120 : 300;            // un refus se lit plus lentement
    std::fprintf(stderr, "[state] load %s <- %s%s%s\n", ok ? "OK" : "FAILED", path.c_str(),
                 ok ? "" : " : ", ok ? "" : A.stateMsg.c_str());
    return ok;
}

// Sauvegarde dans le slot (Ctrl+Alt+F5, menu Machine, page Emulation), avec la RAISON d'un
// échec — pendant de loadQuickState. Le menu et la page Configuration affichaient
// « Save failed » nu (sans même remettre lastStateError à zéro), alors que le raccourci disait
// déjà pourquoi l'état était refusé (blit en vol, invariant…) : un seul chemin.
static bool saveQuickState(App& A, const char* okText, int slot = 0) {
    Machine& machine = *A.machine;
    const std::string path = stateSlotPath(A, slot);
    machine.lastStateError_.clear();
    const bool ok = machine.saveStateFile(path);
    if (ok) noteStateSaved(A, slot);
    A.stateMsg = ok ? std::string(okText)
               : machine.lastStateError().empty() ? "Save failed (" + path + ")"
               : "Save refused: " + machine.lastStateError();
    A.stateMsgFrames = ok ? 120 : 300;            // un refus se lit plus lentement
    std::fprintf(stderr, "[state] save %s -> %s%s%s\n", ok ? "OK" : "FAILED", path.c_str(),
                 ok ? "" : " : ", ok ? "" : A.stateMsg.c_str());
    return ok;
}

static void toggleRecording(App& A) {
    if (A.recorder.recording()) {
        const double seconds = A.recorder.seconds();
        const bool ok = A.recorder.stop();
        char text[64];
        std::snprintf(text, sizeof text, " (%d:%02d)", int(seconds) / 60, int(seconds) % 60);
        A.stateMsg = ok ? "Video: " + A.recorder.file() + text : "Recording failed: is the disk full? " + A.recorder.file();
        A.stateMsgFrames = ok ? 240 : 300;
        std::fprintf(stderr, "[rec] %s %s, %.2f s, %ld repeated\n", ok ? "saved" : "FAILED", A.recorder.file().c_str(), seconds,
                     A.recorder.repeated());
        return;
    }
    Machine& m = *A.machine;
    int sx = 1, sy = 1;
    neost::displayScale(m.shifter, sx, sy);
    const double fps = 1e9 / double(std::max<int64_t>(1, neost::pacing::frameNanos(m.frameCycles(), A.machineSpeed)));
    const std::string base = userFileBase(A, "recordings");
    const bool ok = A.recorder.start(base, m.shifter.width() * sx, m.shifter.height() * sy, fps,
                                     A.audio->ok() ? A.audio->rate() : 48000u);
    A.stateMsg = ok ? "Recording. Ctrl+Alt+V stops." : "Cannot record to " + base + ".avi";
    A.stateMsgFrames = ok ? 120 : 300;
    if (!ok) std::fprintf(stderr, "[rec] FAILED to open %s.avi\n", base.c_str());
}

// Save-state rapide, à la frontière de trame.
static void handleQuickState(App& A) {
    Machine& machine = *A.machine;
    // Save-state rapide (Ctrl+Alt+F5 pour sauver, Ctrl+Alt+F7 pour charger) — slot fichier unique neost.state, à
    // la frontière de trame. En kiosk la config est figée mais l'état de jeu, lui, se
    // sauve/charge (ce n'est pas la config). Fronts montants.
    {
        // Demandes latchées dans onKey (cf. le commentaire Alt+Entrée : la scrutation
        // glfwGetKey ratait un appui bref posé/relâché entre deux tours).
        if (A.saveStateReq) {
            A.saveStateReq = false;
            saveQuickState(A, "\xef\x83\x87 State saved (Ctrl+Alt+F5)");
        }
        if (A.loadStateReq) {
            A.loadStateReq = false;
            loadQuickState(A, "\xef\x80\x9e State restored (Ctrl+Alt+F7)");
        }
        if (A.saveSlotReq >= 0) {
            const int slot = std::exchange(A.saveSlotReq, -1);
            saveQuickState(A, (slot ? "State saved in slot " + std::to_string(slot) : std::string("State saved")).c_str(), slot);
        }
        if (A.loadSlotReq >= 0) {
            const int slot = std::exchange(A.loadSlotReq, -1);
            loadQuickState(A, (slot ? "Back to slot " + std::to_string(slot) : std::string("State restored")).c_str(), slot);
        }
        if (std::exchange(A.recordReq, false)) toggleRecording(A);
        if (A.recorder.recording() && A.recorder.failed()) toggleRecording(A);      // disque plein : on s'arrête et on le dit
        autoMediaPicture(A);
        if (std::exchange(A.screenshotReq, false)) {
            const std::string path = takeScreenshot(A);
            A.stateMsg = path.empty() ? "Screenshot failed" : "Screenshot: " + path;
            A.stateMsgFrames = 240;
            std::fprintf(stderr, "[shot] %s\n", path.empty() ? "FAILED" : path.c_str());
        }
        if (A.rewindTo >= 0) {
            const std::size_t index = std::size_t(std::exchange(A.rewindTo, -1));
            const int seconds = int(A.rewind.secondsAgo(index) + 0.5);
            std::string why = "Not while debugging";
            const bool ok = !A.dbgPaused && keepingHeldInput(machine, [&] { return A.rewind.stepTo(machine, index, &why); });
            A.stateMsg = ok ? "Back " + std::to_string(seconds) + " seconds" : why;
            A.stateMsgFrames = ok ? 120 : 300;
            std::fprintf(stderr, "[rewind] %s (%zu in ring)\n", ok ? A.stateMsg.c_str() : ("FAILED: " + why).c_str(), A.rewind.count());
        }
        if (A.rewindReq) {
            A.rewindReq = false;
            std::string why = "Not while debugging";     // le pas-à-pas s'arrête en milieu de trame
            const bool ok = !A.dbgPaused && keepingHeldInput(machine, [&] { return A.rewind.stepBack(machine, &why); });
            A.stateMsg = ok ? "\xef\x80\x9e Rewind" : why;
            A.stateMsgFrames = 120;
            std::fprintf(stderr, "[rewind] %s (%zu in ring)\n", ok ? "OK" : why.c_str(), A.rewind.count());
        }
    }
}

// Dessin : texture de l'écran ST, effacement, région de contenu du zoom.
static void beginDraw(App& A, Frame& F) {
    Machine& machine = *A.machine;
    GLFWwindow* const window = A.window;
    GlScreen& screen = *A.screen;
    int& fbw = F.fbw;
    int& fbh = F.fbh;
    int width = 0, height = 0;
    const auto* pixels = machine.nf.display(width, height);
    if (pixels) {
        screen.update(pixels, width, height);
        screen.sx = screen.sy = 1;
        screen.stretch = 1.f;
    } else if (const uint32_t* painted = paintScreenPreview(A, machine, width, height)) {
        // À l'arrêt, les traits de l'éditeur de dessin sur la dernière trame (gui/PaintEditor).
        screen.update(painted, width, height);
        neost::displayScale(machine.shifter, screen.sx, screen.sy);
        screen.stretch = neost::lineStretch(machine.shifter, machine.machineType(), A.cfg.pictureRatio);
    } else {
        // Arrêt du débogueur en milieu de trame (pas à pas, point d'arrêt) : beginFrame a
        // rempli le tampon du fond de bordure, et seules les lignes déjà passées sous le
        // faisceau sont retracées. On montre ces lignes par-dessus la dernière trame
        // complète, gardée tant que le débogueur est ouvert, au lieu d'un écran uni.
        static std::vector<uint32_t> last, shown;
        static uint64_t lastFrames = ~uint64_t(0);
        const uint32_t* px = machine.shifter.pixels();
        const int w = machine.shifter.width(), h = machine.shifter.height();
        const std::size_t n = std::size_t(std::max(w, 0)) * std::size_t(std::max(h, 0));
        const neost::BeamPosition beam = machine.beamPosition();
        const bool keep = A.showDbg || A.showBeam;   // débogueur ou inspecteur du faisceau ouvert
        if (keep && !machine.frameInProgress() && (beam.frames != lastFrames || last.size() != n)) {
            last.assign(px, px + n);
            lastFrames = beam.frames;
        }
        // Trame à bordures ouvertes (la précédente l'était), ou palette changée au milieu
        // d'une ligne affichée (Spectrum 512) : ses lignes ne sont justes qu'après le rejeu de
        // la GLUE ou le re-rendu de la palette en fin de trame ; en cours, le tampon n'en a
        // qu'une ébauche. On montre alors la dernière trame complète (vu dans l'inspecteur du
        // faisceau, 2026-12-18). Rien ne change en marche normale ni dans le timing.
        if (A.dbgPaused && machine.frameInProgress() && last.size() == n
            && (machine.shifter.snapBordersOpen() || machine.shifter.paletteChangedMidLine()))
            px = last.data();
        else if (A.dbgPaused && machine.frameInProgress() && last.size() == n
            && (shown.resize(n), neost::composeInProgress(px, last.data(), w, h, beam.drawnRows, shown.data())))
            px = shown.data();
        if (!keep && !last.empty()) { last.clear(); last.shrink_to_fit(); lastFrames = ~uint64_t(0); }
        screen.update(px, w, h);
        neost::displayScale(machine.shifter, screen.sx, screen.sy);
        screen.stretch = neost::lineStretch(machine.shifter, machine.machineType(), A.cfg.pictureRatio);
    }

    // Session Workstation : FreeMiNT s'éteint (NF_SHUTDOWN) ; la machine reste là, éteinte,
    // ou NeoST se ferme si c'était la suite demandée. Ailleurs, la sortie ferme NeoST.
    if (machine.nf.exiting && !workstationGuestExited(A)) {
        A.nfStatus = machine.nf.exitCode;
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
    if (machine.nf.debugger) {
        machine.nf.debugger = false;
        if (!A.kiosk) {
            machine.cpu.cancelStepRun();
            A.dbgPaused = true;
            A.showDbg = true;
            A.dbg.machineStop = true;
        }
    }
    glfwGetFramebufferSize(window, &fbw, &fbh);
    glViewport(0, 0, fbw, fbh);
    if (A.kiosk || A.fullscreen) glClearColor(0.f, 0.f, 0.f, 1.f);
    else         glClearColor(0.10f, 0.10f, 0.12f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT);

    // Suivre l'hystérésis de l'overscan même quand le zoom est coupé.
    const auto content = neost::stContentRegion(machine.shifter, A.framing);
    F.screenRegion = A.autoZoom && !pixels ? content : neost::ContentRegion{0, 0, screen.w, screen.h};
}

// Dessin : dossiers et profils dans le `static ConfigUi` (un seul pour la vie
// du programme ; Frame n'en porte que l'adresse).
static void prepareConfigUi(App& A, Frame& F) {
    const std::string& exeDir = A.exeDir;
    const std::string& disksDir = A.disksDir;
    const std::string& cartsDir = A.cartsDir;
    const std::string& hdDir = A.hdDir;
    const std::string& gemdosDir = A.gemdosDir;
    const std::string& romsDir = A.romsDir;
    // Vit HORS de la trame : porte les réglages matériels en attente entre deux
    // ouvertures de la fenêtre.
    static ConfigUi cfgUi;
    cfgUi.disksDir = disksDir; cfgUi.cartsDir = cartsDir; cfgUi.romsDir = romsDir;
    // roms/ de l'utilisateur (« Install a TOS ») : chemin seulement, rien n'est créé ici.
    static const std::string userRoms = userRomsDirPath(A);
    cfgUi.userRomsDir = userRoms;
    cfgUi.compDisks = &A.compDisks;
    cfgUi.hdDir    = hdDir;    cfgUi.gemdosDir = gemdosDir;
    // Résolu à la PREMIÈRE trame, donc après le saveConfig de démarrage : c'est lui
    // qui a tranché où vit neost.cfg, et les profils le suivent (cf. profilesDir).
    static const std::string profDirResolved = profilesDir(exeDir);
    cfgUi.profDir = profDirResolved;        // créé à la 1re sauvegarde de profil
    // cfg.rom/machine/mem changés HORS de la fenêtre (dépôt d'un TOS, repli
    // d'applyConfig) : ressemer les champs « en attente », sinon « Apply and restart »
    // remettrait l'ancienne valeur par-dessus.
    if (A.cfgUiResync) { cfgUi.pendInit = false; A.cfgUiResync = false; }
    F.cfgUi = &cfgUi;
}

// Dessin, chrome du bureau : barre de menus.
static void drawMenuBar(App& A, Frame& F) {
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    const std::string& exeDir = A.exeDir;
    bool& reqReset = F.reqReset;
    bool& reqHardReset = F.reqHardReset;
    int& reqMonitor = F.reqMonitor;
    const bool& color = F.color;
    // --- Menu (haut) -----------------------------------------------------
    // Menus par tâche ; les réglages détaillés ouvrent leur page de Configuration.
    float menuH = 0.0f;
    if (ImGui::BeginMainMenuBar()) {
        menuH = ImGui::GetWindowSize().y;
        auto settings = [&](const char* label, int page) {
            if (ImGui::MenuItem(label)) { A.showCfg = true; A.cfgPage = page; A.cfgFocusReq = true; }
        };
        auto panel = [&](const char* id, const char* keys = nullptr) {
            const Panel* w = findPanel(id);
            const bool open = A.*(w->open);
            if (ImGui::MenuItem((std::string(w->icon) + " " + w->label).c_str(), keys, open)) {
                if (open) A.*(w->open) = false; else showPanel(A, id);
            }
            theme::tooltip(w->tip);
        };
        if (ImGui::BeginMenu("File")) {
            panel("library");
            if (ImGui::MenuItem(ICON_FA_FOLDER_OPEN " Open and start...", "Ctrl+Alt+O")) A.openFileReq = 1;
            theme::tooltip("A floppy starts at once; a cartridge, a hard disk or a TOS is plugged in");
            if (ImGui::MenuItem(ICON_FA_PLUS " Insert without restarting...")) A.openFileReq = 2;
            theme::tooltip("It goes in drive A while the program runs");
            if (ImGui::MenuItem(ICON_FA_STEP_FORWARD " Next disk of this game", "Ctrl+Alt+D", false, A.gameSet.size() > 1)) A.nextDiskReq = true;
            settings(ICON_FA_HDD " Hard disks and folders...", kCfgHd);
            theme::heading("State of the machine");
            if (ImGui::MenuItem(ICON_FA_SAVE " Save state", "Ctrl+Alt+F5"))
                saveQuickState(A, "State saved");
            if (ImGui::MenuItem(ICON_FA_FOLDER_OPEN " Load state", "Ctrl+Alt+F7"))
                loadQuickState(A, "State restored");
            panel("states");
            theme::heading("Picture");
            if (ImGui::MenuItem(ICON_FA_CAMERA " Screenshot", "Ctrl+Alt+S")) A.screenshotReq = true;
            if (ImGui::MenuItem(A.recorder.recording() ? ICON_FA_STOP " Stop recording" : ICON_FA_VIDEO " Record a video",
                                "Ctrl+Alt+V")) A.recordReq = true;
            theme::tooltip("Screen and sound, in an AVI file any video editor can read");
            theme::heading("Settings");
            settings(ICON_FA_STAR " Settings profiles...", kCfgProfiles);
            ImGui::Separator();
            if (ImGui::MenuItem(ICON_FA_SIGN_OUT_ALT " Quit")) A.requestQuit();
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Machine")) {
            if (ImGui::MenuItem(A.dbgPaused ? ICON_FA_PLAY " Resume" : ICON_FA_PAUSE " Pause", "Ctrl+Alt+P"))
                toggleDesktopPause(A);
            panel("rewind");
            if (ImGui::MenuItem("Back one second", "Ctrl+Alt+R", false, A.rewind.count() > 0))
                A.rewindReq = true;
            if (A.rewind.count() == 0) theme::tooltip("Turn it on in Configuration, Emulation.");
            theme::heading("Restart");
            if (ImGui::MenuItem(ICON_FA_REDO " Reset button (keeps memory)")) reqReset = true;
            if (ImGui::MenuItem(ICON_FA_POWER_OFF " Off and on again (clears memory)"))
                reqHardReset = F.userHardReset = true;
            if (A.workstationLock) {
                if (ImGui::MenuItem(ICON_FA_POWER_OFF " Shut down Workstation", nullptr, false,
                                    A.workstationGuestUp() && !A.ws.shutdown.active()))
                    A.workstationShutDown(App::WorkstationRun::Then::Stay);
                theme::tooltip("FreeMiNT closes its programs and writes its disk, then the machine turns off.");
            }
            theme::heading("Hardware");
            if (ImGui::BeginMenu(ICON_FA_DESKTOP " Atari model")) {
                std::size_t n = 0;
                const neost::MachinePreset* all = neost::machinePresets(n);
                const MachineType mt = machine.machineType();
                const neost::MachinePreset* cur = A.workstationPreset.empty() ? neost::matchMachinePreset(
                    mt, machine.bus.ram.size(), mt == MachineType::Tt || machine.bus.falconFastRam() ? int(machine.bus.ttRam.size() >> 20) : 0,
                    machine.cpu.falconCpu(), machine.cpu.falconCpuMhz(), machine.bus.fpu.present)
                    : neost::findMachinePreset(A.workstationPreset);
                for (std::size_t i = 0; i < n; ++i) {
                    const bool workstation = neost::isWorkstationPreset(all[i]);
                    if (i && workstation && !neost::isWorkstationPreset(all[i - 1])) ImGui::Separator();
                    if (ImGui::MenuItem(all[i].label, nullptr, &all[i] == cur))
                        F.reqMachinePreset = int(i);
                    theme::tooltip(all[i].note);
                }
                ImGui::Separator();
                ImGui::TextDisabled("Selecting a model restarts the machine.");
                ImGui::EndMenu();
            }
            settings(ICON_FA_MEMORY " Memory...", kCfgMem);
            panel("roms");
            panel("levels");
            settings(ICON_FA_BOLT " Emulation and rewind...", kCfgEmul);
            settings(ICON_FA_DESKTOP " Workstation...", kCfgWorkstation);
            ImGui::Separator();
            panel("config");
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Devices")) {
            panel("keyboard");
            panel("joysticks");
            panel("printer");
            settings("Mouse and joystick settings...", kCfgInput);
            theme::heading("Sound and music");
            settings(ICON_FA_VOLUME_UP " Sound...", kCfgSound);
            if (ImGui::BeginMenu(ICON_FA_MUSIC " MIDI")) {
                // Fiche de bouclage MIDI OUT→IN : débranchée par défaut (un vrai ST n'a
                // rien de branché ; branchée, Cubase/MROS avec MIDI Thru part en larsen).
                if (ImGui::MenuItem("MIDI loopback cable (OUT" "\xe2\x86\x92" "IN)", nullptr, &cfg.midiLoopback)) {
                    machine.midi.setLoopback(cfg.midiLoopback);
                    saveConfig(A, exeDir, cfg, &machine);
                }
                // Synthé GM : DLSMusicDevice (macOS) ou TinySoundFont (partout) — la case
                // vit donc sur toutes les plateformes ; le port virtuel suit son backend.
                if (MidiOutHost::synthAvailable() || GmSynth::available()) {
                    if (ImGui::MenuItem("MIDI OUT " "\xe2\x86\x92" " built-in General MIDI synth", nullptr, &cfg.midiOutGm)) {
                        A.midiOutApply(); saveConfig(A, exeDir, cfg, &machine);
                    }
                }
                if (MidiOutHost::portAvailable()) {
                    // « CoreMIDI » ou « ALSA » selon l'hôte — le libellé en dur mentait sous Linux.
                    const std::string portLabel = std::string("MIDI OUT " "\xe2\x86\x92" " ")
                        + MidiOutHost::portKindName() + " port \"NeoST MIDI OUT\"";
                    if (ImGui::MenuItem(portLabel.c_str(), nullptr, &cfg.midiOutPort)) {
                        A.midiOutApply(); saveConfig(A, exeDir, cfg, &machine);
                    }
                }
                if (Mt32Synth::available()) {
                    if (ImGui::MenuItem("MIDI OUT " "\xe2\x86\x92" " Roland MT-32 / CM-32L (Munt, roms/mt32/)", nullptr, &cfg.midiOutMt32)) {
                        A.midiOutApply(); saveConfig(A, exeDir, cfg, &machine);
                    }
                } else {
                    ImGui::MenuItem("MIDI OUT " "\xe2\x86\x92" " Roland MT-32 (needs libmt32emu at build)", nullptr, false, false);
                }
                ImGui::Separator();
                settings("MIDI settings...", kCfgMidi);
                ImGui::EndMenu();
            }
            theme::heading("Ports and expansion");
            settings("Cartridge...", kCfgCart);
            settings(ICON_FA_WIFI " Network and expansion...", kCfgNet);
            settings(ICON_FA_KEY " Dongles and port adapters...", kCfgDongle);
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Display")) {
            if (ImGui::BeginMenu("Interface")) {
                theme::heading("Zoom");
                const auto setZoom = [&](float scale) {
                    cfg.uiScale = std::clamp(scale, neost::uiScale::kMin, neost::uiScale::kMax);
                    A.themeDirty = true;
                };
                ImGui::SetNextItemWidth(ImGui::GetFontSize() * 12.0f);
                if (const float scale = theme::zoomSlider(cfg.uiScale); scale > 0.0f) {
                    setZoom(scale);
                    ImGui::CloseCurrentPopup();
                }
                if (ImGui::MenuItem("Zoom in", nullptr, false, cfg.uiScale < neost::uiScale::kMax))
                    setZoom(cfg.uiScale + 0.10f);
                if (ImGui::MenuItem("Zoom out", nullptr, false, cfg.uiScale > neost::uiScale::kMin))
                    setZoom(cfg.uiScale - 0.10f);
                if (ImGui::MenuItem("Reset to 100 %", "Ctrl+Alt+0")) setZoom(1.0f);
                ImGui::EndMenu();
            }
            ImGui::Separator();
            const bool tt = A.machine->machineType() == MachineType::Tt;
            if (ImGui::MenuItem(tt ? ICON_FA_PALETTE " VGA (color)" : ICON_FA_PALETTE " Color (low res)",
                                nullptr, color)) reqMonitor = 1;
            if (ImGui::MenuItem(tt ? ICON_FA_ADJUST " ECL (TT high)" : ICON_FA_ADJUST " Mono (high res)",
                                nullptr, !color)) reqMonitor = 0;
            ImGui::Separator();
            // Même cadrage adaptatif que la borne : l'écran cale sa zone de contenu
            // sur la hauteur disponible, les bordures inutilisées sortent du cadre,
            // et une ouverture de bordure (démo overscan) rend le cadre entier.
            // Décoché = cadre complet fixe. En borne, Ctrl+Alt+F10 bascule la même chose.
            if (ImGui::MenuItem(ICON_FA_EXPAND " Auto zoom (adaptive framing)",
                                nullptr, &A.autoZoom)) {
                cfg.autoZoom = A.autoZoom; saveConfig(A, exeDir, cfg, &machine);
            }
            // La forme est comprise dans le calcul du zoom (fitScreen) : l'image reprend toute la place à chaque choix.
            if (ImGui::BeginMenu(ICON_FA_DESKTOP " Picture shape")) {
                if (drawPictureShape(A)) saveConfig(A, exeDir, cfg, &machine);
                ImGui::EndMenu();
            }
            panel("crt");
            settings("Display settings...", kCfgScreen);
            theme::heading("Full screen");
            if (ImGui::MenuItem(ICON_FA_EXPAND " Full screen", "Alt+Enter", A.fullscreen))
                A.fullscreenToggleReq = true;
            if (ImGui::MenuItem(ICON_FA_DESKTOP " Kiosk mode", "Ctrl+Alt+F")) A.kioskSwitchReq = 1;
            settings("Kiosk settings...", kCfgKiosk);
            if (ImGui::MenuItem("Capture mouse", "Ctrl+Alt+G", A.mouseCaptured))
                A.mouseCaptureToggleReq = true;
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Tools")) {
            panel("debugger");
            if (ImGui::MenuItem(ICON_FA_STEP_FORWARD " Step instruction", "Ctrl+Alt+N", false, A.dbgPaused))
                A.dbgStepInstr = true;
            if (ImGui::MenuItem("Step Back", "Shift+F7", false, A.dbgPaused && A.stepBack.depth() > 0))
                A.dbgStepBack = true;
            if (ImGui::MenuItem("Step Over", nullptr, false, A.dbgPaused)) A.dbgStepOver = true;
            if (ImGui::MenuItem("Step Out", nullptr, false, A.dbgPaused)) A.dbgStepOut = true;
            if (ImGui::MenuItem("Step frame", nullptr, false, A.dbgPaused)) A.dbgStepFrame = true;
            ImGui::Separator();
            for (const char* id : {"cpu", "memory", "profiler", "bitmap", "paint", "chips", "beam", "heatmap"}) panel(id);
            ImGui::Separator();
            if (ImGui::MenuItem(ICON_FA_MEMORY " New memory view")) openExtraView(A, false);
            theme::tooltip("Another memory window, with its own address or followed expression (a7, [sp]...)");
            if (ImGui::MenuItem(ICON_FA_BUG " New disassembly view")) openExtraView(A, true);
            theme::tooltip("Another disassembly window, with its own address or followed expression");
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Cheats")) {
            panel("codewheel");
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Window")) {
#ifdef IMGUI_HAS_DOCK
            theme::heading("Layout");
            std::size_t k = 0;
            for (const Layout* l = layouts(k); k--; ++l) {
                if (ImGui::MenuItem((std::string(l->icon) + " " + l->label).c_str())) applyLayout(A, l->id);
                theme::tooltip(l->tip);
            }
            layoutMenuItems(A);   // Previous layout, dispositions personnelles (gui/Panels)
            ImGui::Separator();
            // Mode ancré : les fenêtres deviennent des onglets d'une disposition
            // persistante (imgui.ini). Décoché → ImGui DÉTRUIT ses nœuds (elles
            // redeviennent flottantes) ; recoché → on resème la disposition par
            // défaut, la personnalisation précédente est perdue.
            if (ImGui::MenuItem(ICON_FA_CLONE " Docked mode", nullptr, &A.dockOn)) {
                ImGuiIO& dio = ImGui::GetIO();
                if (A.dockOn) { dio.ConfigFlags |=  ImGuiConfigFlags_DockingEnable; A.dockReset = true; }
                else            dio.ConfigFlags &= ~ImGuiConfigFlags_DockingEnable;
                cfg.dock = A.dockOn; saveConfig(A, exeDir, cfg, &machine);
            }
            if (ImGui::MenuItem(ICON_FA_REDO " Default layout", nullptr, false, A.dockOn))
                A.dockReset = true;
#endif
            theme::heading("Look");
            if (ImGui::BeginMenu(ICON_FA_BRUSH " Accent")) {
                std::size_t n = 0;
                for (const theme::Accent* a = theme::accents(n); n--; ++a)
                    if (ImGui::MenuItem(a->label, nullptr, cfg.uiAccent == a->id)) { cfg.uiAccent = a->id; A.themeDirty = true; }
                ImGui::EndMenu();
            }
            std::size_t n = 0;
            const Panel* w = panels(n);
            const char* group = "";
            for (std::size_t i = 0; i < n; ++i) {
                if (std::strcmp(group, w[i].group)) { group = w[i].group; theme::heading(group); }
                panel(w[i].id);
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Help")) {
            if (ImGui::MenuItem(ICON_FA_SEARCH " Find a command...", "Ctrl+Alt+K")) A.showPalette = true;
            panel("shortcuts");
            ImGui::Separator();
            if (ImGui::MenuItem(ICON_FA_LINK " Website")) ImGui::GetPlatformIO().Platform_OpenInShellFn(
                ImGui::GetCurrentContext(), "https://github.com/habib256/neost");
            if (ImGui::MenuItem(ICON_FA_LINK " Report a problem")) ImGui::GetPlatformIO().Platform_OpenInShellFn(
                ImGui::GetCurrentContext(), "https://github.com/habib256/neost/issues/new");
            ImGui::Separator();
            panel("thanks");
            panel("about");
            ImGui::EndMenu();
        }
        ImGui::EndMainMenuBar();
    }
    F.menuH = menuH;
}

// Dessin, chrome du bureau : barre de boutons.
// Les disquettes du jeu en A : relues quand le lecteur change. Le contenu extrait d'une archive forme un lot à lui seul ;
// s'il est seul, ce sont les archives voisines qui comptent.
static void refreshGameSet(App& A) {
    static std::string seen = "?";
    const std::string mounted = A.machine->fdc.mountedPath(0);
    if (mounted == seen) return;
    seen = mounted;
    A.gameSet.clear();
    A.gameSetIndex = 0;
    A.arrowPresses = 0;
    A.machine->ikbd.clearJoystickAsked();
    if (mounted.empty()) { A.diskSource.clear(); return; }
    std::error_code ec;
    const fs::path root = fs::weakly_canonical(archiveCacheRoot(A.exeDir), ec), self = fs::weakly_canonical(mounted, ec);
    const fs::path inside = self.lexically_relative(root);
    if (!inside.empty() && *inside.begin() != "..") {
        // racine/v2/nom/taille/empreinte/image (util/ArchiveDisks)
        fs::path dir = root;
        int depth = 0;
        for (const fs::path& part : inside) { if (++depth > 4) break; dir /= part; }
        A.gameSet = neost::archive::unpackedFloppies(dir.string());
        for (std::size_t i = 0; i < A.gameSet.size(); ++i) if (Fdc::sameHostFile(A.gameSet[i], mounted)) A.gameSetIndex = i;
        if (A.gameSet.size() < 2 && neost::archive::isArchiveName(A.diskSource))
            A.gameSet = neost::gameDisks(A.diskSource, A.gameSetIndex);
    } else {
        A.gameSet = neost::gameDisks(mounted, A.gameSetIndex);
    }
    if (A.gameSet.size() > 1)
        std::fprintf(stderr, "[disks] %zu of %zu: %s\n", A.gameSetIndex + 1, A.gameSet.size(), fs::path(mounted).filename().string().c_str());
}

// Ctrl+Alt+D, menu File, barre d'état : la suivante du jeu en A, sans redémarrer ; la première après la dernière.
static void handleNextDisk(App& A, Frame& F) {
    refreshGameSet(A);
    if (!std::exchange(A.nextDiskReq, false) || A.kiosk) return;
    if (A.gameSet.size() < 2) {
        A.stateMsg = A.machine->fdc.mountedPath(0).empty() ? "No floppy in drive A." : "This game has no other disk next to this one.";
        A.stateMsgFrames = 200;
        return;
    }
    const std::size_t next = (A.gameSetIndex + 1) % A.gameSet.size();
    const std::string path = A.gameSet[next];
    if (Fdc::sameHostFile(path, A.machine->fdc.mountedPath(1))) F.reqEjectB = true;   // confirmation commune aux deux lecteurs
    F.reqMount = path;
    F.reqEject = false;
    F.cfgUi->reqLibraryFloppyOnly = true;
    A.stateMsg = "Drive A: disk " + std::to_string(next + 1) + " of " + std::to_string(A.gameSet.size()) + ", "
               + fs::path(path).filename().string();
    A.stateMsgFrames = 200;
}

// Sans manette, un jeu de joystick semble mort. Une fois par disquette, quand le programme réclame le joystick ou que le
// joueur insiste sur les flèches : dire que F11 existe.
static void offerKeyboardJoystick(App& A) {
    static std::string offered = "?";
    if (A.kbdJoy || A.kiosk || A.dbgPaused) return;
    const std::string disk = A.machine->fdc.mountedPath(0);
    if (disk.empty() || disk == offered) return;
    if (!A.machine->ikbd.joystickAsked() && A.arrowPresses < 4) return;
    for (int jid = GLFW_JOYSTICK_1; jid <= GLFW_JOYSTICK_LAST; ++jid) if (glfwJoystickPresent(jid)) return;
    offered = disk;
    A.stateMsg = "No gamepad? Press F11 to play with the arrows, and right Alt to fire.";
    A.stateMsgFrames = 500;
    std::fprintf(stderr, "[joystick] offered the arrows (%s)\n", A.machine->ikbd.joystickAsked() ? "asked by the program" : "arrow keys");
}

static void drawToolbar(App& A, Frame& F) {
    Machine& machine = *A.machine;
    Audio& audio = *A.audio;
    const auto& style = ImGui::GetStyle();
    F.toolPadY = style.WindowPadding.y;

    // Une seule bande réservée au-dessus de l'espace de travail.
    const float h = ImGui::GetFrameHeight();
    const float buttonWidth = h + 5.0f;
    const float gap = 4.0f;
    const float pad = 5.0f;
    F.toolH = h + pad * 2;
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const float width = viewport->Size.x;
    const ImVec4 activeText = theme::palette().accent;
    const ImVec4 powerText = theme::palette().danger;
    const ImVec4 pauseText = theme::palette().warn;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(pad, pad));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(gap, style.ItemSpacing.y));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
    ImGui::BeginViewportSideBar("##toolbar", ImGui::GetMainViewport(), ImGuiDir_Up, F.toolH,
                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
                 ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking |
                 ImGuiWindowFlags_NoBringToFrontOnFocus);

    auto button = [&](const char* icon, const char* tip, const ImVec4* tint = nullptr) {
        ImGui::PushID(tip);
        if (tint) ImGui::PushStyleColor(ImGuiCol_Text, *tint);
        const bool clicked = ImGui::Button(icon, ImVec2(buttonWidth, h));
        if (tint) ImGui::PopStyleColor();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("%s", tip);
        ImGui::PopID();
        return clicked;
    };
    auto panel = [&](const char* icon, const char* tip, bool& open) {
        if (button(icon, tip, open ? &activeText : nullptr)) open = !open;
    };

    const char* model = machineLabel(machine.machineType());
    const float pitch = buttonWidth + gap;
    const float speedWidth = ImGui::CalcTextSize("400%").x + h + 2 * style.FramePadding.x;
    const float transportWidth = 10 * pitch + speedWidth;
    // Menu des modèles (core/MachinePresets.hpp) : le bouton porte le nom court, à la
    // largeur du plus long (la barre ne bouge pas d'un modèle à l'autre) ; le menu ouvert,
    // plus large, donne le nom et la configuration de chaque modèle sur deux colonnes.
    std::size_t presetCount = 0;
    const neost::MachinePreset* presets = neost::machinePresets(presetCount);
    float nameW = 0.0f, noteW = 0.0f;
    for (std::size_t i = 0; i < presetCount; ++i) {
        nameW = std::max(nameW, ImGui::CalcTextSize(presets[i].label).x);
        noteW = std::max(noteW, ImGui::CalcTextSize(presets[i].note).x);
    }
    const float iconW = ImGui::CalcTextSize(ICON_FA_DESKTOP "  ").x;
    const float modelWidth = iconW + std::max(nameW, ImGui::CalcTextSize(model).x)
                           + h + style.FramePadding.x * 2;
    const float langWidth = languageComboWidth();
    const bool showModel = width >= pad * 2 + modelWidth + gap + langWidth + 4 * pitch + transportWidth + 2 * gap;
    // Fenêtre étroite : le menu des langues se réduit à sa flèche, comme celui des modèles, puis s'efface.
    const bool showLang = showModel || width >= pad * 2 + 5 * pitch + transportWidth + 2 * gap;

    // À gauche, le modèle et les périphériques les plus utilisés. Choisir un modèle
    // reconstruit la machine et la relance ; la dernière entrée ouvre la page Machine.
    const MachineType mt = machine.machineType();
    const int fastMiB = (mt == MachineType::Tt || machine.bus.falconFastRam()) ? int(machine.bus.ttRam.size() >> 20) : 0;
    const neost::MachinePreset* curPreset = A.workstationPreset.empty() ? neost::matchMachinePreset(
        mt, machine.bus.ram.size(), fastMiB, machine.cpu.falconCpu(), machine.cpu.falconCpuMhz(),
        machine.bus.fpu.present) : neost::findMachinePreset(A.workstationPreset);
    const std::string presetLabel = std::string(ICON_FA_DESKTOP "  ")
                                  + (curPreset ? curPreset->label : model);
    bool machineClicked = false;
    const float colGap = style.ItemSpacing.x * 4;
    ImGui::SetNextWindowSizeConstraints(ImVec2(nameW + colGap + noteW + style.WindowPadding.x * 2, 0.0f),
                                        ImVec2(FLT_MAX, FLT_MAX));
    ImGui::SetNextItemWidth(showModel ? modelWidth : buttonWidth);
    if (ImGui::BeginCombo("##machinePreset", presetLabel.c_str(),
                          ImGuiComboFlags_HeightLarge | (showModel ? 0 : ImGuiComboFlags_NoPreview))) {
        ImGui::TextDisabled("Selecting a model restarts the machine.");
        ImGui::Separator();
        for (std::size_t i = 0; i < presetCount; ++i) {
            const bool workstation = neost::isWorkstationPreset(presets[i]);
            if (i && workstation && !neost::isWorkstationPreset(presets[i - 1])) ImGui::Separator();
            if (ImGui::Selectable(presets[i].label, &presets[i] == curPreset)) F.reqMachinePreset = int(i);
            ImGui::SameLine(nameW + colGap);
            ImGui::TextDisabled("%s", presets[i].note);
        }
        ImGui::Separator();
        if (ImGui::Selectable(ICON_FA_COG "  Machine settings...")) machineClicked = true;
        ImGui::EndCombo();
    }
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
        ImGui::SetTooltip(curPreset ? "%s" : "%s (custom settings)", curPreset ? curPreset->note : model);
    if (machineClicked) { A.showCfg = true; A.cfgPage = kCfgMachine; A.cfgFocusReq = true; }
    ImGui::SameLine();
    if (showLang) {
        bool openRoms = false;
        if (const int picked = drawLanguageCombo(A, showModel ? langWidth : buttonWidth, showModel, openRoms); picked >= 0)
            F.reqLanguage = picked;
        if (openRoms) { A.showCfg = true; A.cfgPage = kCfgRom; A.cfgFocusReq = true; }
        ImGui::SameLine();
    }
    panel(ICON_FA_COMPACT_DISC, "Disk Library", A.showFloppy);
    if (showModel) {
        ImGui::SameLine();
        panel(ICON_FA_KEYBOARD, "Atari keyboard", A.showKbd);
        ImGui::SameLine();
        panel(ICON_FA_GAMEPAD, "Joysticks", A.showJoy);
    }
    const float leftEnd = ImGui::GetItemRectMax().x - ImGui::GetWindowPos().x;
    const float rightStart = width - pad - 2 * buttonWidth - gap;
    const float centerStart = std::clamp((width - transportWidth) * 0.5f,
                                         leftEnd + gap,
                                         std::max(leftEnd + gap, rightStart - transportWidth - gap));
    ImGui::SameLine(centerStart);
    if (button(ICON_FA_POWER_OFF, "Hard reset: cold boot, clears RAM", &powerText))
        F.reqHardReset = F.userHardReset = true;
    ImGui::SameLine();
    if (button(ICON_FA_REDO, "Warm reset: keeps RAM")) F.reqReset = true;
    ImGui::SameLine();
    if (button(ICON_FA_HISTORY, "Rewind: choose a moment (Ctrl+Alt+R: one second back)", A.showRewind ? &activeText : nullptr)) {
        if (A.showRewind) A.showRewind = false; else showPanel(A, "rewind");
    }
    ImGui::SameLine();
    if (button(A.dbgPaused ? ICON_FA_PLAY : ICON_FA_PAUSE,
               A.dbgPaused ? "Resume (Ctrl+Alt+P)" : "Pause (Ctrl+Alt+P)",
               A.dbgPaused ? &activeText : &pauseText))
        toggleDesktopPause(A);
    ImGui::SameLine();
    if (button(ICON_FA_SAVE, "Save state (Ctrl+Alt+F5)")) saveQuickState(A, "State saved");
    ImGui::SameLine();
    if (button(ICON_FA_FOLDER_OPEN, "Load state (Ctrl+Alt+F7)")) loadQuickState(A, "State restored");
    ImGui::SameLine();

    char speedLabel[12];
    std::snprintf(speedLabel, sizeof speedLabel, "%d%%", A.machineSpeed);
    ImGui::SetNextItemWidth(speedWidth);
    if (ImGui::BeginCombo("##machineSpeed", speedLabel)) {
        for (int percent : neost::pacing::kMachineSpeeds) {
            char label[20];
            std::snprintf(label, sizeof label, percent == 100 ? "%d%% (real time)" : "%d%%", percent);
            const bool selected = A.machineSpeed == percent;
            if (ImGui::Selectable(label, selected) && !selected) {
                A.machineSpeed = percent;
                A.emuNext = std::chrono::steady_clock::now();
            }
            if (selected) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
        ImGui::SetTooltip("Speed of the whole machine, including peripherals.\n"
                          "Below 25%% the sound is muted. Ctrl+Alt+L: 100%% or the last other speed.");
    ImGui::SameLine();

    static float volBeforeMute = 1.0f;
    const float volume = audio.masterVolume();
    const bool muted = volume <= 0.0f;
    if (button(muted ? ICON_FA_VOLUME_MUTE : ICON_FA_VOLUME_UP, "Sound", muted ? &activeText : nullptr))
        ImGui::OpenPopup("##toolbar-sound");
    if (ImGui::BeginPopup("##toolbar-sound")) {
        int percent = int(volume * 100.0f + 0.5f);
        ImGui::SetNextItemWidth(h * 8);
        if (ImGui::SliderInt("##volume", &percent, 0, 100, "%d %%"))
            audio.setMasterVolume(float(percent) / 100.0f);
        if (ImGui::IsItemDeactivatedAfterEdit()) {
            A.cfg.volume = audio.masterVolume();
            saveConfig(A, A.exeDir, A.cfg, &machine);
        }
        if (ImGui::MenuItem(muted ? "Unmute" : "Mute")) {
            if (!muted) volBeforeMute = volume;
            audio.setMasterVolume(muted ? volBeforeMute : 0.0f);
            A.cfg.volume = audio.masterVolume();
            saveConfig(A, A.exeDir, A.cfg, &machine);
        }
        ImGui::EndPopup();
    }
    ImGui::SameLine();
    const bool tt = machine.machineType() == MachineType::Tt;
    if (button(ICON_FA_ADJUST, F.color ? (tt ? "Switch to ECL" : "Switch to monochrome")
                                     : (tt ? "Switch to VGA" : "Switch to color"),
               F.color ? nullptr : &activeText))
        F.reqMonitor = F.color ? 0 : 1;
    ImGui::SameLine();
    if (button(ICON_FA_EXPAND, "Full screen (Alt+Enter)")) A.fullscreenToggleReq = true;

    ImGui::SameLine();
    if (button(ICON_FA_DESKTOP, "Kiosk mode (Ctrl+Alt+F)")) A.kioskSwitchReq = 1;

    const float currentEnd = ImGui::GetItemRectMax().x - ImGui::GetWindowPos().x;
    ImGui::SameLine(std::max(rightStart, currentEnd + gap));
    if (button(ICON_FA_SEARCH, "Find a command (Ctrl+Alt+K)", A.showPalette ? &activeText : nullptr)) A.showPalette = true;
    ImGui::SameLine();
    panel(ICON_FA_COG, "Configuration", A.showCfg);
    ImGui::End();
    ImGui::PopStyleVar(3);
}

// Dessin, chrome du bureau : barre d'état.
static void drawStatusBar(App& A, Frame& F) {
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    const float& toolPadY = F.toolPadY;
    // --- Barre d'état (bas) : l'identité de la machine, en permanence -----
    // C'est ce qui manquait le plus. Deux « bugs » sur trois venaient d'une
    // configuration INVISIBLE : une ROM « us » (60 Hz NTSC) qui déchire une démo
    // calculée pour le 50 Hz, ou 512 Ko là où le jeu en veut 1 Mo. Rien dans
    // l'interface ne le disait. Chaque segment est cliquable et ouvre SA page.
    const float statH = ImGui::GetFrameHeight() + toolPadY * 2.0f;
    ImGui::BeginViewportSideBar("##statusbar", ImGui::GetMainViewport(), ImGuiDir_Down, statH,
                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
                 ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking |
                 ImGuiWindowFlags_NoBringToFrontOnFocus);
    {
        bool first = true;
        // page == -1 ouvre la bibliothèque. Les autres valeurs ouvrent
        // la page correspondante de Configuration.
        // `led` : activité du lecteur de disquette, voyant vert en lecture, rouge en écriture, orange moteur seul.
        using Act = Fdc::FloppyActivity;
        // Segment du wakestate tel que seg() l'a tracé : le journal --verbose le lit ici, pas
        // dans la valeur de la machine, pour qu'un segment retiré du dessin se voie au banc.
        std::string drawnWs;
        auto seg = [&](const std::string& text, int page, const char* tip, bool warn = false, const Act* led = nullptr) {
            if (!first) { ImGui::SameLine(); ImGui::TextDisabled("|"); ImGui::SameLine(); }
            first = false;
            if (page == kCfgMachine && text.size() == 3 && text.rfind("WS", 0) == 0) drawnWs = text;
            if (led) theme::led(*led != Act::Idle, *led == Act::Write ? theme::palette().danger
                                                 : *led == Act::Read ? theme::palette().ok : theme::palette().warn);
            if (warn) ImGui::TextColored(theme::palette().warn, "%s", text.c_str());
            else      ImGui::TextUnformatted(text.c_str());
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("%s\n(click: open %s)", tip,
                                  page < 0 ? "the Disk Library" : "the configuration");
                if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
                    if (page < 0) A.showFloppy = true;
                    else { A.showCfg = true; A.cfgPage = page; A.cfgFocusReq = true; }
                }
            }
        };
        auto shortName = [](const std::string& p) {
            return p.empty() ? std::string("—") : fs::path(p).filename().string();
        };
        // Modèle + RAM : les deux réglages qui décident si un jeu démarre.
        // Le modèle RÉEL (après adjustMachineForTos), pas cfg.machine : la ROM a le
        // dernier mot, et afficher le modèle demandé mentait — « STE » en barre pour
        // une machine qui tournait en ST sous etos192us. L'écart est signalé en orange,
        // avec sa raison.
        const MachineType realMdl = machine.machineType();
        std::string mdl = machineLabel(realMdl), mdlWhy, mdlAdvice;
        const bool mdlForced = machineForcedByTos(cfg.machine, realMdl, mdlWhy, mdlAdvice);
        if (mdlForced) mdl += " (" + mdlWhy + ")";
        const std::string mdlTip = mdlForced
            ? "Emulated machine model - not the one requested.\n" + mdlAdvice
            : std::string("Emulated machine model");
        // RAM : la taille RÉELLEMENT installée (pas une liste de noms de cfg.mem,
        // qui retombait sur « 4 MB » pour toute valeur inconnue — 2176k, 2560k).
        // TT : la TT-RAM s'y ajoute (« 2 MB + 32 MB TT ») ; la barre ne disait que la ST-RAM.
        std::string ram = ramDisplayName(machine.bus.ram.size());
        if (!machine.bus.ttRam.empty())
            ram += " + " + std::to_string(machine.bus.ttRam.size() >> 20) + " MB TT";
        seg(mdl, kCfgMachine, mdlTip.c_str(), mdlForced);
        seg(ram, kCfgMem,     machine.bus.ttRam.empty() ? "Installed ST-RAM" : "Installed ST-RAM + TT-RAM");
        seg(fs::path(cfg.rom).stem().string(), kCfgRom, "TOS image in ROM");
        // Le balayage est DÉDUIT de la ROM ; on le signale en orange en 60 Hz, la
        // configuration qui déchire les démos européennes.
        const int hz = machine.shifter.refreshHz();
        char hzbuf[32];
        // 71 Hz = mono haute résolution, ni NTSC ni un problème : l'avertissement
        // orange ne vise que le 60 Hz (déchirement des démos européennes).
        std::snprintf(hzbuf, sizeof hzbuf, "%d Hz %s",
                      hz, hz == 60 ? "NTSC" : hz >= 70 ? "mono" : "PAL");
        if (machine.machineType() == MachineType::Tt)
            std::snprintf(hzbuf, sizeof hzbuf, "%d Hz %s", hz, machine.mfp.colorMonitor() ? "VGA" : "ECL");
        // Falcon : la cadence est celle du VIDEL (Shifter::refreshHz rend la fréquence de
        // trame qu'il a verrouillée), le moniteur celui des straps M1:M0 de $FF8006. « NTSC »
        // n'avait pas de sens sur un écran VGA à 60 Hz.
        if (machine.machineType() == MachineType::Falcon) {
            static const char* const kMon[] = { "Mono", "RGB", "VGA", "TV" };
            std::snprintf(hzbuf, sizeof hzbuf, "%d Hz %s", hz,
                          kMon[unsigned(machine.bus.falconMonitorType()) & 3u]);
        }
        // TT et Falcon : la cadence suit le mode vidéo et le moniteur, pas la ROM.
        if (machineHas68030(machine.machineType())) seg(hzbuf, kCfgScreen, "Frame rate and monitor");
        else seg(hzbuf, kCfgRom, "Scan rate", hz == 60);
        // Wakestate du ST et du Mega ST, comme Hatari : valeur de l'instance (machine
        // changée, état repris, NEOST_WS compris), aucun segment sur les autres modèles.
        {
            static std::string shownWs;
            if (machineHasWakeState(machine.machineType()))
                seg("WS" + std::to_string(machine.shifter.wakestate()), kCfgMachine,
                    "Wakestate: the MMU/GLUE clock alignment taken at power-on (1 to 4).\n"
                    "It changes what overscan and sync-switch screens show, as on a real ST.\n"
                    "Set on the Machine page (NEOST_WS overrides it).");
            if (drawnWs != shownWs && neost::log::verbose())
                std::fprintf(stderr, "[statusbar] wakestate %s\n", drawnWs.empty() ? "hidden" : drawnWs.c_str());
            shownWs = drawnWs;
        }
        const Act driveA = machine.fdc.floppyActivity(0), driveB = machine.fdc.floppyActivity(1);
        seg("A: " + shortName(machine.fdc.mountedPath(0)), -1, "Floppy drive A", false, &driveA);
        if (A.gameSet.size() > 1) {
            ImGui::SameLine();
            char disk[32];
            std::snprintf(disk, sizeof disk, "%zu/%zu " ICON_FA_STEP_FORWARD "##nextdisk", A.gameSetIndex + 1, A.gameSet.size());
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, 0));
            if (ImGui::SmallButton(disk)) A.nextDiskReq = true;
            ImGui::PopStyleVar();
            theme::tooltip("Insert the next disk of this game (Ctrl+Alt+D)");
        }
        seg("B: " + shortName(machine.fdc.mountedPath(1)), -1, "Floppy drive B", false, &driveB);
        // La barre ne relit pas les tables de partitions à chaque image.
        // La page Disques durs vérifie les chevauchements lorsqu’elle est ouverte.
        const auto& scsiPath = machine.bus.ttScsi.mountedPath();
        if ((machine.machineType() == MachineType::Tt || machineHasDmaScsi(machine.machineType()))
            && !scsiPath.empty())
            seg("SCSI: " + shortName(scsiPath), kCfgHd,
                machine.machineType() == MachineType::Tt ? "TT SCSI hard disk" : "Falcon030 SCSI hard disk");
        const bool falconIde = machine.machineType() == MachineType::Falcon && !machine.ide.mountedPath(0).empty();
        if (falconIde) seg("IDE: " + shortName(machine.ide.mountedPath(0)), kCfgHd, "Falcon030 IDE master");
        if (machine.fdc.acsiActive()) {
            const std::string image = !cfg.acsi.empty() ? cfg.acsi : cfg.sd2;
            seg("ACSI: " + shortName(image), kCfgHd, "ACSI hard disk");
        }
        if (machine.gemdos.active()) {
            const std::string letters = hardDiskDriveLetters(machine.gemdos.driveMask());
            seg((letters.empty() ? "GEMDOS (no free letters)" : letters) + " " + shortName(cfg.gemdos) + "/",
                kCfgHd, "GEMDOS host folder");
        }
        if (!machine.gemdos.active() && !machine.fdc.acsiActive() && scsiPath.empty() && !falconIde)
            seg("HD: —", kCfgHd, "Hard disks");
        char fps[32];
        std::snprintf(fps, sizeof fps, "%.1f fps", double(ImGui::GetIO().Framerate));
        seg(fps, kCfgEmul, "Host loop frame rate");
        if (A.recorder.recording()) {
            char rec[48];
            const int s = int(A.recorder.seconds());
            std::snprintf(rec, sizeof rec, "REC %d:%02d, %.0f MB", s / 60, s % 60, double(A.recorder.bytes()) / 1e6);
            seg(rec, kCfgScreen, "Recording the screen and the sound. Ctrl+Alt+V stops.", true);
        }
        if (A.dbgPaused || A.machineSpeed != 100) {
            char state[32];
            if (A.dbgPaused) std::snprintf(state, sizeof state, "PAUSED");
            else std::snprintf(state, sizeof state, "speed %d%%", A.machineSpeed);
            seg(state, kCfgEmul, A.dbgPaused ? "Ctrl+Alt+P resumes" : "Not real time", true);
        }
    }
    ImGui::End();
}

// Dessin, chrome du bureau : état partagé par Floppies et Configuration.
static void syncConfigUi(App& A, Frame& F) {
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    MidiOutHost& midiOut = *A.midiOut;
    MidiInHost& midiIn = *A.midiIn;
    Mt32Synth& mt32 = *A.mt32;
    GmSynth& gm = *A.gm;
    Audio& audio = *A.audio;
    const bool driveSoundAvail = A.driveSoundAvail;
    bool& driveSoundOn = A.driveSoundOn;
    ConfigUi& cfgUi = *F.cfgUi;
    const bool& color = F.color;
    // État commun aux deux fenêtres. Floppies reste pleinement fonctionnelle
    // lorsque Configuration est fermée.
    cfgUi.cfg     = &cfg;
    cfgUi.machine = &machine;
    cfgUi.color   = color;
    cfgUi.volume  = audio.masterVolume();
    cfgUi.driveSound = driveSoundOn;
    cfgUi.driveSoundAvail = driveSoundAvail;
    cfgUi.driveSoundMame = cfg.driveSoundSet == "mame";
    cfgUi.rewind = A.rewind.enabled();
    cfgUi.modemListenPort = A.hayesModem ? A.hayesModem->listenPort() : 0;
    cfgUi.curGemdos = cfg.gemdos.empty() ? std::string() : A.resolvePath(cfg.gemdos);
    cfgUi.curSd2    = cfg.sd2.empty()    ? std::string() : A.resolvePath(cfg.sd2);
    cfgUi.mt32Status = mt32.isOpen() ? (mt32.model() + " running") : mt32.lastError();
    cfgUi.gmStatus = gm.isOpen() ? (gm.soundFont() + " running") : gm.lastError();
    // (L'énumération et la reconnexion des appareils MIDI vivent dans pollMidiDevices,
    // appelée dans TOUS les modes — cf. là-bas.)
    cfgUi.midiOutOpen   = midiOut.openEndpoints();
    cfgUi.midiInOpen    = midiIn.openEndpoints();
    cfgUi.midiInBytes   = midiIn.delivered();
    cfgUi.midiLateBytes = midiOut.lateBytes();
    // Anneau MIDI : état et preuve de vie (datagrammes reçus et perdus).
    cfgUi.midiNetStatus = A.midiRingStatus;
    cfgUi.midiNetOpen = false;
    cfgUi.midiNetRx = cfgUi.midiNetLost = 0;
#ifdef NEOST_WITH_NET
    if (A.midiRing) {
        cfgUi.midiNetOpen = true;
        cfgUi.midiNetRx   = A.midiRing->stats().accepted;
        cfgUi.midiNetLost = A.midiRing->stats().lost;
    }
#endif
    if (!cfgUi.midiNetInit) {        // sème le champ depuis la config (une fois)
        std::snprintf(cfgUi.midiNetEdit, sizeof cfgUi.midiNetEdit, "%s", cfg.midiNet.c_str());
        cfgUi.midiNetInit = true;
    }
    if (!cfgUi.mixInit) {            // sème les faders depuis la config (une fois)
        cfgUi.mixYm = cfg.mixYm; cfgUi.mixDma = cfg.mixDma; cfgUi.mixDac = cfg.mixDac;
        cfgUi.mixDrive = cfg.mixDrive; cfgUi.mixMt32 = cfg.mixMt32; cfgUi.mixGm = cfg.mixGm;
        cfgUi.mixInit = true;
    }
}

// Appareils MIDI hôtes : énumération et RECONNEXION à 1 Hz. Le débranchement d'un
// câble USB ne doit pas demander de rouvrir la configuration, et 60 énumérations
// CoreMIDI par seconde pour deux menus seraient du gaspillage.
// Appelée à CHAQUE tour, quel que soit le mode : elle vivait dans syncConfigUi, que
// seul le chrome du BUREAU appelle — en plein écran et en borne, un clavier USB-MIDI
// rebranché restait muet jusqu'au retour au bureau.
static void pollMidiDevices(App& A, Frame& F) {
    using clock = std::chrono::steady_clock;
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    const std::string& exeDir = A.exeDir;
    MidiOutHost& midiOut = *A.midiOut;
    MidiInHost& midiIn = *A.midiIn;
    ConfigUi& cfgUi = *F.cfgUi;
    {
        static auto lastMidiScan = clock::now() - std::chrono::seconds(2);
        if (clock::now() - lastMidiScan >= std::chrono::seconds(1)) {
            lastMidiScan = clock::now();
            cfgUi.midiOutDevs = MidiOutHost::destinations();
            cfgUi.midiInDevs  = MidiInHost::sources();
            // On ne re-tente que si l'énumération FRAÎCHE promet un résultat
            // différent de ce qui est ouvert. ⚠ Pas « différent du CONFIGURÉ » :
            // une re-tentative ferme tout d'abord — panique (All Notes Off) des
            // appareils branchés en sortie, purge du tampon en entrée — et un
            // appareil configuré durablement absent rendait l'ancienne garde
            // vraie À CHAQUE SECONDE. Les notes tenues du synthé restant
            // tombaient au rythme de la re-tentative (cf. needsReconnect).
            const auto wanted = [](const auto& cfgList) {
                std::vector<neost::midi::Wanted> w;
                w.reserve(cfgList.size());
                for (const auto& d : cfgList) w.push_back({d.name, d.uid});
                return w;
            };
            if (neost::midi::needsReconnect(wanted(cfg.midiOutDevices), cfgUi.midiOutDevs, midiOut.openEndpoints())) A.midiOutApply();
            if (neost::midi::needsReconnect(wanted(cfg.midiInDevices), cfgUi.midiInDevs, midiIn.openEndpoints())) A.midiInApply();
            // Un appareil qui vient d'être rebranché peut enfin livrer son
            // identifiant : on le retient, et on ne persiste que si on a appris.
            if (A.midiLearnUids()) saveConfig(A, exeDir, cfg, &machine);
        }
    }
}

// Cartouche, disques durs GEMDOS/ACSI et UltraSatan.
static void consumeStorageRequests(App& A, Frame& F) {
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    const std::string& exeDir = A.exeDir;
    bool& reqHardReset = F.reqHardReset;
    ConfigUi& cfgUi = *F.cfgUi;
    std::string& reqMountCart = F.reqMountCart;
    bool& reqEjectCart = F.reqEjectCart;
    std::string& reqMountGemdos = F.reqMountGemdos;
    std::string& reqMountAcsi = F.reqMountAcsi;
    bool& reqEjectGemdos = F.reqEjectGemdos;
    bool& reqEjectAcsi = F.reqEjectAcsi;
    // Déversement des requêtes de la fenêtre dans celles de la boucle.
    if (!cfgUi.reqMountCart.empty())   { reqMountCart   = cfgUi.reqMountCart;   cfgUi.reqMountCart.clear(); }
    if (!cfgUi.reqMountGemdos.empty()) { reqMountGemdos = cfgUi.reqMountGemdos; cfgUi.reqMountGemdos.clear(); }
    if (!cfgUi.reqMountAcsi.empty())   { reqMountAcsi   = cfgUi.reqMountAcsi;   cfgUi.reqMountAcsi.clear(); }
    if (!cfgUi.reqMountScsi.empty()) F.reqMountScsi.swap(cfgUi.reqMountScsi);
    if (cfgUi.reqEjectScsi) { F.reqEjectScsi = true; cfgUi.reqEjectScsi = false; }
    for (size_t id = 1; id < F.reqMountScsiIds.size(); ++id) {
        if (!cfgUi.reqMountScsiIds[id].empty()) F.reqMountScsiIds[id].swap(cfgUi.reqMountScsiIds[id]);
        if (cfgUi.reqEjectScsiIds[id]) { F.reqEjectScsiIds[id] = true; cfgUi.reqEjectScsiIds[id] = false; }
    }
    for (size_t unit = 0; unit < F.reqMountIde.size(); ++unit) {
        if (!cfgUi.reqMountIde[unit].empty()) F.reqMountIde[unit].swap(cfgUi.reqMountIde[unit]);
        if (cfgUi.reqEjectIde[unit]) { F.reqEjectIde[unit] = true; cfgUi.reqEjectIde[unit] = false; }
        if (!cfgUi.reqIdeOrder[unit].empty()) F.reqIdeOrder[unit].swap(cfgUi.reqIdeOrder[unit]);
        if (cfgUi.reqIdeCd[unit].pending()) { F.reqIdeCd[unit] = cfgUi.reqIdeCd[unit]; cfgUi.reqIdeCd[unit] = {}; }
    }
    if (cfgUi.reqScsiCd.pending()) { F.reqScsiCd = cfgUi.reqScsiCd; cfgUi.reqScsiCd = {}; }
    if (!cfgUi.reqCdAudio.empty()) F.reqCdAudio.swap(cfgUi.reqCdAudio);
    if (!cfgUi.reqFalconMonitor.empty()) F.reqFalconMonitor.swap(cfgUi.reqFalconMonitor);
    if (cfgUi.reqFalconBootMode >= 0) { F.reqFalconBootMode = cfgUi.reqFalconBootMode; cfgUi.reqFalconBootMode = -1; }
    if (cfgUi.reqEjectCart)   { reqEjectCart   = true; cfgUi.reqEjectCart = false; }
    if (cfgUi.reqEjectGemdos) { reqEjectGemdos = true; cfgUi.reqEjectGemdos = false; }
    if (cfgUi.reqEjectAcsi)   { reqEjectAcsi   = true; cfgUi.reqEjectAcsi = false; }
    // UltraSatan : bascule + slot 2, appliqués ici (même discipline qu'EtherNEC :
    // le TOS ne sonde le bus ACSI qu'au boot → hard reset).
    if (cfgUi.reqUltraSatan >= 0) {
        const bool enable = cfgUi.reqUltraSatan == 1;
        cfg.ultrasatan = enable;
        A.usatanApply();
        if (machine.ultraSatanEnabled() == enable) {
            saveConfig(A, exeDir, cfg, &machine);
            reqHardReset = true;
        } else {
            A.stateMsg = "Could not save SD image"; A.stateMsgFrames = 120;
        }
        cfgUi.reqUltraSatan = -1;
    }
    if (!cfgUi.reqMountSd2.empty()) {
        // Même image que le slot 1 : deux unités écriraient les mêmes secteurs (cf.
        // hdMountedElsewhere dans consumeMediaRequests).
        if (neost::hostfile::sameFile(A.resolvePath(cfgUi.reqMountSd2), machine.fdc.acsiMountedPath(0))) {
            A.stateMsg = "This image is already mounted on another unit"; A.stateMsgFrames = 180;
        } else if (machine.fdc.replaceAcsiImage(A.resolvePath(cfgUi.reqMountSd2), 1)) {
            cfg.sd2 = cfgUi.reqMountSd2; saveConfig(A, exeDir, cfg, &machine);
            reqHardReset = true;
        } else {
            A.stateMsg = "Unreadable SD image"; A.stateMsgFrames = 120;
        }
        cfgUi.reqMountSd2.clear();
    }
    if (cfgUi.reqEjectSd2) {
        if (machine.fdc.unmountAcsi(1)) {
            cfg.sd2.clear();
            saveConfig(A, exeDir, cfg, &machine);
            reqHardReset = true;
        } else {
            A.stateMsg = "Could not save SD image"; A.stateMsgFrames = 120;
        }
        cfgUi.reqEjectSd2 = false;
    }
}

// Moniteur, borne, volume, FDC rapide, ports manette du STE.
static void consumeMachineRequests(App& A, Frame& F) {
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    const std::string& exeDir = A.exeDir;
    Audio& audio = *A.audio;
    int& reqMonitor = F.reqMonitor;
    ConfigUi& cfgUi = *F.cfgUi;
    if (cfgUi.reqMonitor >= 0) { reqMonitor = cfgUi.reqMonitor; cfgUi.reqMonitor = -1; }
    if (cfgUi.reqKiosk)       { A.kioskSwitchReq = 1; cfgUi.reqKiosk = false; }
    if (cfgUi.reqVolume >= 0.0f) {
        audio.setMasterVolume(cfgUi.reqVolume); cfgUi.reqVolume = -1.0f;
    }
    if (cfgUi.volumeDone) {
        cfg.volume = audio.masterVolume(); saveConfig(A, exeDir, cfg, &machine);
        cfgUi.volumeDone = false;
    }
    if (cfgUi.reqFastFdc >= 0) {
        cfg.fastfdc = (cfgUi.reqFastFdc != 0);
        machine.fdc.setFastFdc(cfg.fastfdc);
        saveConfig(A, exeDir, cfg, &machine);
        cfgUi.reqFastFdc = -1;
    }
    if (!cfgUi.reqUiAccent.empty()) { cfg.uiAccent = std::exchange(cfgUi.reqUiAccent, {}); A.themeDirty = true; }
    if (std::exchange(A.uiZoomResetReq, false)) cfgUi.reqUiScale = 1.0f;
    if (cfgUi.reqUiScale > 0.0f) { cfg.uiScale = std::exchange(cfgUi.reqUiScale, 0.0f); A.themeDirty = true; }
    if (!cfgUi.reqLayout.empty()) {
        std::size_t k = 0;
        for (const Layout* l = layouts(k); k--; ++l) if (cfgUi.reqLayout == l->id) applyLayout(A, l->id);
        cfgUi.reqLayout.clear();
    }
    if (cfgUi.reqRealKeyboard >= 0) {
        cfg.realKeyboard = (cfgUi.reqRealKeyboard != 0);
        A.keyboardApply();
        saveConfig(A, exeDir, cfg, &machine);
        cfgUi.reqRealKeyboard = -1;
    }
    if (cfgUi.reqStePads >= 0) {
        cfg.stePads = (cfgUi.reqStePads != 0);
        machine.bus.stePadsWired = cfg.stePads;
        machine.bus.setStePadInput(0, 0);   // relâche tout ; le polling suivant ré-alimente
        saveConfig(A, exeDir, cfg, &machine);
        cfgUi.reqStePads = -1;
    }
    // Sortie écoutée du Falcon ou du TT (page Sound) : à chaud, hors état.
    if (!cfgUi.reqFalconOutput.empty() || !cfgUi.reqTtOutput.empty()) {
        if (!cfgUi.reqFalconOutput.empty()) cfg.falconOutput = cfgUi.reqFalconOutput;
        if (!cfgUi.reqTtOutput.empty()) cfg.ttOutput = cfgUi.reqTtOutput;
        cfgUi.reqFalconOutput.clear();
        cfgUi.reqTtOutput.clear();
        A.soundOutputApply();
        std::fprintf(stderr, "[audio] sound heard: Falcon030 %s, TT030 %s\n",
                     cfg.falconOutput.c_str(), cfg.ttOutput.c_str());
        saveConfig(A, exeDir, cfg, &machine);
    }
}

// Modem Hayes et EtherNEC.
static void consumeSerialNetRequests(App& A, Frame& F) {
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    const std::string& exeDir = A.exeDir;
    bool& reqHardReset = F.reqHardReset;
    ConfigUi& cfgUi = *F.cfgUi;
    if (cfgUi.reqModem >= 0) {
        cfg.modem = (cfgUi.reqModem == 1);
#ifdef NEOST_WITH_NET
        A.modemApply(cfg.modem);
#else
        A.stateMsg = "This build has no network backend";
        A.stateMsgFrames = 120;
        cfg.modem = false;
#endif
        saveConfig(A, exeDir, cfg, &machine);
        cfgUi.reqModem = -1;
    }
    // Port du modem et écoute des appels (page Network) : rebranché à chaud s'il est actif.
    if (!cfgUi.reqModemPort.empty() || cfgUi.reqModemListen) {
        bool ok = true;
        if (!cfgUi.reqModemPort.empty()) cfg.modemPort = cfgUi.reqModemPort;
        if (cfgUi.reqModemListen) {
            const std::string spec = cfgUi.modemListenEdit;
            int port = 0; bool lo = true;
            if (spec.empty() || neost::appconfig::parseModemListen(spec, port, lo)) cfg.modemListen = spec;
            else {
                ok = false;
                A.stateMsg = "Incoming calls: expected [127.0.0.1:|0.0.0.0:]PORT";
                A.stateMsgFrames = 200;
            }
        }
        cfgUi.reqModemPort.clear();
        cfgUi.reqModemListen = false;
        if (ok) {
#ifdef NEOST_WITH_NET
            if (cfg.modem) A.modemApply(true);
#endif
            saveConfig(A, exeDir, cfg, &machine);
        }
    }
    if (cfgUi.reqEther >= 0) {
        cfg.ethernec = (cfgUi.reqEther == 1);
        const bool before = machine.ne2000.enabled();
        A.etherApply(cfg.ethernec);        // etherApply peut refuser (cartouche)
        saveConfig(A, exeDir, cfg, &machine);
        // Le pilote sonde la carte au boot. Refus : rien n'a changé, pas de reset (la
        // session était effacée quand même jusqu'au 2026-12-03).
        if (machine.ne2000.enabled() != before) reqHardReset = true;
        cfgUi.reqEther = -1;
    }
}

// Mélangeur et destinations/sources MIDI.
static void consumeMixMidiRequests(App& A, Frame& F) {
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    const std::string& exeDir = A.exeDir;
    MidiOutHost& midiOut = *A.midiOut;
    Audio& audio = *A.audio;
    ConfigUi& cfgUi = *F.cfgUi;
    if (cfgUi.mixDirty) {
        cfg.mixYm = cfgUi.mixYm; cfg.mixDma = cfgUi.mixDma; cfg.mixDac = cfgUi.mixDac;
        cfg.mixDrive = cfgUi.mixDrive; cfg.mixMt32 = cfgUi.mixMt32; cfg.mixGm = cfgUi.mixGm;
        audio.setMixGains(cfg.mixYm, cfg.mixDma, cfg.mixMt32, cfg.mixGm);
        machine.psg.setPortBDacGain(cfg.mixDac);
        cfgUi.mixDirty = false;
    }
    if (cfgUi.mixDone) { saveConfig(A, exeDir, cfg, &machine); cfgUi.mixDone = false; }
    if (cfgUi.reqMidiOutGm >= 0)   { cfg.midiOutGm   = cfgUi.reqMidiOutGm   == 1; cfgUi.reqMidiOutGm   = -1; A.midiOutApply(); saveConfig(A, exeDir, cfg, &machine); }
    if (cfgUi.reqMidiOutPort >= 0) { cfg.midiOutPort = cfgUi.reqMidiOutPort == 1; cfgUi.reqMidiOutPort = -1; A.midiOutApply(); saveConfig(A, exeDir, cfg, &machine); }
    // La ligne MT-32 manquait, entre ses deux voisines : la case de la page MIDI
    // posait sa requête et RIEN ne la consommait — contrôle mort, qui se recochait
    // seul à la trame suivante puisque la case relit `cfg` à chaque passage. Le
    // réglage n'était atteignable que par le menu Machine, hors de la page dont
    // c'est pourtant le sujet.
    if (cfgUi.reqMidiOutMt32 >= 0) { cfg.midiOutMt32 = cfgUi.reqMidiOutMt32 == 1; cfgUi.reqMidiOutMt32 = -1; A.midiOutApply(); saveConfig(A, exeDir, cfg, &machine); }
    if (cfgUi.reqMidiLead >= 0) {
        cfg.midiLeadMs = cfgUi.reqMidiLead; cfgUi.reqMidiLead = -1;
        midiOut.setLeadMs(cfg.midiLeadMs);
        saveConfig(A, exeDir, cfg, &machine);
    }
    if (cfgUi.reqMidiMtc >= 0) {
        cfg.midiMtc = cfgUi.reqMidiMtc; cfgUi.reqMidiMtc = -1;
        midiOut.setMtcRate(cfg.midiMtc);
        saveConfig(A, exeDir, cfg, &machine);
    }
    if (cfgUi.midiDevsDirty) {
        cfgUi.midiDevsDirty = false;
        cfg.midiOutDevices = cfgUi.reqMidiOut;
        cfg.midiInDevices  = cfgUi.reqMidiIn;
        A.midiOutApply(); A.midiInApply();
        saveConfig(A, exeDir, cfg, &machine);
    }
    if (cfgUi.reqMidiLoopback >= 0) { cfg.midiLoopback = cfgUi.reqMidiLoopback == 1;
                                      cfgUi.reqMidiLoopback = -1;
                                      machine.midi.setLoopback(cfg.midiLoopback);
                                      saveConfig(A, exeDir, cfg, &machine); }
    // Anneau MIDI (page MIDI) : la saisie est gardée telle quelle, comme le nom d'un
    // appareil MIDI débranché. Illisible, pair inconnu ou port d'écoute occupé :
    // l'état de la page le dit, et « Connect » re-tente.
    if (cfgUi.reqMidiNet) {
        cfgUi.reqMidiNet = false;
        cfg.midiNet = cfgUi.reqMidiNetSpec;
        A.midiRingApply();
        saveConfig(A, exeDir, cfg, &machine);
    }
}

// Page Dongles : périphériques des ports et clé cartouche.
static void consumeDongleRequests(App& A, Frame& F) {
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    const std::string& exeDir = A.exeDir;
    ConfigUi& cfgUi = *F.cfgUi;
    if (cfgUi.reqPlugPort >= 0) {
        const auto p = PortDevices::Port(cfgUi.reqPlugPort);
        const auto d = PortDevices::Device(cfgUi.reqPlugDev);
        cfgUi.reqPlugPort = cfgUi.reqPlugDev = -1;
        if (machine.plugPort(p, d)) {
            std::string* slots[] = { &cfg.joy0, &cfg.joy1, &cfg.rs232, &cfg.printer, &cfg.cartbutton };
            *slots[int(p)] = d == PortDevices::Device::None ? "" : PortDevices::id(d);
            saveConfig(A, exeDir, cfg, &machine);
        }
    }
    if (cfgUi.reqPortButton) { cfgUi.reqPortButton = false; machine.pressPortButton(); }
    if (cfgUi.reqDongle >= 0) {
        static const char* const names[] = { "", "cubase2", "cubase3", "auto", "notator" };
        const int d = std::min(cfgUi.reqDongle, 4); cfgUi.reqDongle = -1;
        if (machine.setDongle(CartridgeKey::Model(d))) {
            cfg.dongle = names[d];
            saveConfig(A, exeDir, cfg, &machine);
        } else {
            A.stateMsg = "Steinberg key needs the cartridge port free (EtherNEC/NetUSBee)";
            A.stateMsgFrames = 150;
        }
    }
}

// Panique MIDI et modèle du MT-32.
static void consumeSynthRequests(App& A, Frame& F) {
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    const std::string& exeDir = A.exeDir;
    MidiOutHost& midiOut = *A.midiOut;
    Mt32Synth& mt32 = *A.mt32;
    GmSynth& gm = *A.gm;
    ConfigUi& cfgUi = *F.cfgUi;
    // Panique : on la passe À TOUTES les destinations. Le MT-32 et le synthé GM
    // intégré sont des synthés à part (ils ne voient pas le flux de MidiOutHost) :
    // leur panic() agit sur le moteur lui-même. Les contrôleurs étaient autrefois
    // injectés par byteAt, dans le parseur du flux de l'ACIA — running status laissé
    // sur $BF (la note suivante du programme devenait un contrôleur) et SysEx en
    // cours coupé.
    if (cfgUi.reqMidiPanic) {
        cfgUi.reqMidiPanic = false;
        midiOut.panic();
        mt32.panic();
        gm.panic();
        A.stateMsg = "MIDI panic: all notes off"; A.stateMsgFrames = 120;
    }
    if (cfgUi.reqMt32Model >= 0) {
        cfg.mt32Model = cfgUi.reqMt32Model == 1 ? "mt32" : cfgUi.reqMt32Model == 2 ? "cm32l" : "auto";
        cfgUi.reqMt32Model = -1;
        mt32.close();                    // rouvre avec le modèle demandé
        A.midiOutApply(); saveConfig(A, exeDir, cfg, &machine);
    }
}

// NetUSBee (carte et ports USB) et NAT.
static void consumeUsbNatRequests(App& A, Frame& F) {
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    const std::string& exeDir = A.exeDir;
    bool& reqHardReset = F.reqHardReset;
    ConfigUi& cfgUi = *F.cfgUi;
    if (cfgUi.reqNetUsbee >= 0) {
        cfg.netusbee = (cfgUi.reqNetUsbee == 1);
        const bool before = machine.netUsbeeEnabled();
        A.netUsbeeApply(cfg.netusbee);     // peut refuser (cartouche) : pas de reset alors
        saveConfig(A, exeDir, cfg, &machine);
        if (machine.netUsbeeEnabled() != before) reqHardReset = true;
        cfgUi.reqNetUsbee = -1;
    }
    if (cfgUi.reqUsbPort >= 0) {
        const unsigned port = unsigned(cfgUi.reqUsbPort);
        UsbDevice::Kind kind; std::string path; bool ro;
        if (machine.netUsbeeEnabled() && UsbDevice::parseSpec(cfgUi.reqUsbSpec, kind, path, ro) &&
            machine.isp1160.attach(port, kind, path.empty() ? path : resolveData(path, exeDir), ro)) {
            (port ? cfg.usb2 : cfg.usb1) = cfgUi.reqUsbSpec;
            saveConfig(A, exeDir, cfg, &machine);
        } else { A.stateMsg = "Cannot attach USB device: " + cfgUi.reqUsbSpec; A.stateMsgFrames = 200; }
        cfgUi.reqUsbPort = -1;
    }
    if (cfgUi.reqNat >= 0 || cfgUi.reqNatOptions) {
        if (cfgUi.reqNatOptions) {
            cfg.natRestricted = cfgUi.natRestricted;
            cfg.natAllowLoopback = cfgUi.natAllowLoopback;
            cfg.natForwards = cfgUi.natForwards;
            cfg.netAllowDomains = cfgUi.netAllowDomains;
#ifdef NEOST_WITH_NET
            // Le modem suit la même liste, sans attendre de le rallumer ; illisible,
            // elle le coupe.
            A.modemApply(cfg.modem);
#endif
            cfgUi.reqNatOptions = false;
        }
        if (cfgUi.reqNat >= 0) cfg.slirp = (cfgUi.reqNat == 1);
        A.natApply(cfg.slirp);           // peut refuser (options invalides ou port occupé)
        saveConfig(A, exeDir, cfg, &machine);
        // Pas de reset : la carte vue par le pilote ne change pas, seul son
        // « câble » change — la bascule boucle locale ↔ Internet est à chaud.
        cfgUi.reqNat = -1;
    }
}

// Bruits du lecteur, retour arrière, sauvegarde rapide.
static void consumeSessionRequests(App& A, Frame& F) {
    Config& cfg = A.cfg;
    DriveSound& drive = *A.drive;
    bool& driveSoundOn = A.driveSoundOn;
    ConfigUi& cfgUi = *F.cfgUi;
    if (cfgUi.reqDriveSoundSet >= 0) {
        // Autre jeu d'échantillons : la sortie des bruits est rouverte sur son dossier.
        const auto set = cfgUi.reqDriveSoundSet == 1 ? neost::DriveSoundMix::Set::Mame : neost::DriveSoundMix::Set::Steem;
        cfg.driveSoundSet = neost::DriveSoundMix::name(set);
        A.driveSoundAvail = drive.init(resolveData(std::string("roms/drivesound/") + neost::DriveSoundMix::folder(set),
                                                   A.exeDir));
        driveSoundOn = A.driveSoundAvail && cfg.driveSound;
        cfgUi.driveSound = driveSoundOn;
        drive.setEnabled(driveSoundOn);
        if (neost::log::verbose())
            std::fprintf(stderr, "[DriveSound] set %s %s\n", cfg.driveSoundSet.c_str(), A.driveSoundAvail ? "loaded" : "unavailable");
        cfgUi.reqDriveSoundSet = -1;
        cfgUi.cfgDirty = true;           // drivesound_set= persisté
    }
    if (cfgUi.driveSound != driveSoundOn) {
        driveSoundOn = cfgUi.driveSound; drive.setEnabled(driveSoundOn);
        cfg.driveSound = driveSoundOn;   // persisté par cfgDirty (la case l'a levé)
    }
    if (cfgUi.rewind != A.rewind.enabled()) {
        A.rewind.setEnabled(cfgUi.rewind);
        cfg.rewind = cfgUi.rewind;       // persisté par cfgDirty (la case l'a levé)
    }
    if (cfgUi.reqSaveState) {
        saveQuickState(A, "\xef\x83\x87 State saved");
        cfgUi.reqSaveState = false;
    }
    if (cfgUi.reqLoadState) {
        loadQuickState(A, "\xef\x80\x9e State restored");
        cfgUi.reqLoadState = false;
    }
}

// « Appliquer et redémarrer » et réglages d'affichage modifiés.
static void consumeApplyRequests(App& A, Frame& F) {
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    const std::string& exeDir = A.exeDir;
    const std::string& romsDir = A.romsDir;
    bool& reqRebuild = F.reqRebuild;
    ConfigUi& cfgUi = *F.cfgUi;
    // Workstation en marche : réglages et TOS passent par la question (arrêt propre,
    // extinction, annulation) ; la demande retenue revient après l'arrêt, sans la reposer.
    // Un TOS déposé sur la fenêtre arrive ici par « Install a TOS » (reqApply).
    if (cfgUi.reqWorkstation
        && workstationHold(A, App::WorkstationRun::Then::Apply, [&cfgUi] { cfgUi.reqWorkstation = true; }))
        cfgUi.reqWorkstation = false;
    if (cfgUi.reqApply) {
        const bool otherRom = !sameRom(cfgUi.pendRom, cfg.rom, exeDir);
        if (workstationHold(A, otherRom ? App::WorkstationRun::Then::Rom : App::WorkstationRun::Then::Apply,
                            [&cfgUi] { cfgUi.reqApply = true; }))
            cfgUi.reqApply = false;
    }
    if (cfgUi.reqWorkstation) {
        cfgUi.reqWorkstation = false;
        auto next = cfgUi.pendWorkstation;
        const auto previous = *A.workstation;
        if (!next.hostfs.empty()) {
            // Le chemin est résolu au moment de donner accès à ce dossier.
            std::error_code ec;
            const auto absolute = fs::canonical(fs::u8path(next.hostfs), ec);
            if (!ec) next.hostfs = absolute.u8string();
            else next.hostfs.clear();
        }
        if (cfgUi.mountWorkstationFolder && next.hostfs.empty()) {
            cfgUi.workstationError = "HostFS directory could not be opened.";
        } else if (A.configureWorkstation(next)) {
            if (next.natfeats != previous.natfeats) cfg.workstationNatFeats = next.natfeats;
            if (next.vdi != previous.vdi) cfg.workstationVdi = next.vdi;
            if (next.nova != previous.nova) cfg.workstationNova = next.nova;
            if (next.vdi && next.vdi != previous.vdi) cfg.workstationNova = false;
            if (next.nova && next.nova != previous.nova) cfg.workstationVdi = false;
            const std::string& previousFolder = previous.hostfs.empty() ? cfg.workstationHostFs : previous.hostfs;
            if (cfgUi.workstationFolder.data() != previousFolder)
                cfg.workstationHostFs = next.hostfs.empty() ? cfgUi.workstationFolder.data() : next.hostfs;
            cfgUi.workstationError.clear();
            cfgUi.workstationInit = false;
            A.rewind.clear();
            F.reqHardReset = true;
            saveConfig(A, exeDir, cfg, &machine);
            if (!next.hostfs.empty())
                std::fprintf(stderr, "[workstation] HostFS on P: (%s)\n", next.hostfsWrite ? "read/write" : "read-only");
            std::fprintf(stderr, "[workstation] settings applied; restarting machine\n");
        } else {
            cfgUi.workstationError = "Could not apply workstation settings. Check the directory and device settings.";
        }
    }
    // « Appliquer et redémarrer » : les quatre réglages matériels d'un coup,
    // UN seul rebuild. Mega STE + TOS trop ancien → on remonte un TOS ≥ 2.06,
    // sinon « choisir Mega STE » redonnait un simple STE (cf. pickTosForMachine).
    if (cfgUi.reqApply) {
        cfgUi.reqApply = false;
        std::string rom = cfgUi.pendRom;
        const std::string autoRom = pickTosForMachine(cfgUi.pendMachine, rom, exeDir, romsDir, cfgUi.userRomsDir);
        if (!autoRom.empty()) rom = autoRom;
        // ROM vérifiée AVANT de toucher à cfg : un préréglage dont aucun candidat n'est
        // installé (pickPresetRom rend alors le premier) ou une ROM retirée depuis la
        // sélection laissaient le modèle appliqué sans sa ROM, et le rom= fantôme était
        // déjà persisté. Refus : rien ne change, les champs en attente restent affichés.
        if (!romLoadable(resolveData(rom, exeDir), parseMachine(cfgUi.pendMachine))) {
            A.stateMsg = romUnloadableReason(resolveData(rom, exeDir), parseMachine(cfgUi.pendMachine)) + " - machine unchanged";
            A.stateMsgFrames = 300;
            std::fprintf(stderr, "[cfg] apply refused: ROM %s not loadable\n", rom.c_str());
        } else {
            cfg.machine = cfgUi.pendMachine;
            cfg.mem     = cfgUi.pendMem;
            cfg.ttRamMiB = cfgUi.pendTtRamMiB;
            cfg.ttFloppyDd = cfgUi.pendTtFloppyDd;
            cfg.fpu     = cfgUi.pendFpu;
            cfg.fpuModel = cfgUi.pendFpuModel;
            cfg.quartz  = cfgUi.pendQuartz;
            cfg.wakeState = cfgUi.pendWakeState;
            cfg.rom     = rom;
            saveConfig(A, exeDir, cfg, &machine);
            reqRebuild = true;
            cfgUi.pendInit = false;      // resème depuis la config appliquée
        }
    }
    if (cfgUi.cfgDirty) {
        cfg.autoZoom = A.autoZoom;
        cfg.mouseSpeed = A.mouseSpeed;
        cfg.desktopMouse = A.desktopMouse;
        cfg.crt = A.crtOn; cfg.crtParams = A.crtParams;
        saveConfig(A, exeDir, cfg, &machine);
        cfgUi.cfgDirty = false;
    }
}

// Requêtes de la fenêtre Configuration (hors profils). A9 : un groupe par
// fonction, appelés dans l'ordre où ils étaient traités d'un seul tenant.
static void consumeConfigRequests(App& A, Frame& F) {
    consumeMachineRequests(A, F);
    consumeSerialNetRequests(A, F);
    consumeMixMidiRequests(A, F);
    consumeDongleRequests(A, F);
    consumeSynthRequests(A, F);
    consumeUsbNatRequests(A, F);
    consumeSessionRequests(A, F);
    consumeApplyRequests(A, F);
}

// Requêtes de la page Profiles de la fenêtre Configuration.
static void consumeProfileRequests(App& A, Frame& F) {
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    const std::string& exeDir = A.exeDir;
    Mt32Synth& mt32 = *A.mt32;
    GmSynth& gm = *A.gm;
    Audio& audio = *A.audio;
    DriveSound& drive = *A.drive;
    const bool driveSoundAvail = A.driveSoundAvail;
    bool& driveSoundOn = A.driveSoundOn;
    bool& reqRebuild = F.reqRebuild;
    ConfigUi& cfgUi = *F.cfgUi;
    std::string& reqMount = F.reqMount;
    std::string& reqMountB = F.reqMountB;
    bool& reqEject = F.reqEject;
    bool& reqEjectB = F.reqEjectB;
    // ── Profils nommés (page « Profiles ») ─────────────────────────────
    // Borne : rien ne s'écrit sur le disque (invariant « la borne repart
    // identique »). La page grise déjà les boutons ; on double la garde ici,
    // seul endroit qui touche réellement au système de fichiers.
    if ((A.kiosk || A.kioskLaunched)
        && (!cfgUi.reqSaveProfile.empty() || !cfgUi.reqDeleteProfile.empty())) {
        cfgUi.reqSaveProfile.clear(); cfgUi.reqDeleteProfile.clear();
        A.stateMsg = "Kiosk mode: configuration frozen"; A.stateMsgFrames = 150;
    }
    if (!cfgUi.reqSaveProfile.empty()) {
        // On fige les réglages EN VIGUEUR, pas les champs « en attente » : un
        // profil décrit une machine qui tourne, pas un formulaire à moitié rempli.
        // Realignement préalable sur les globals d'interface — plusieurs chemins
        // les changent sans repasser par saveConfig (Ctrl+Alt+F10 en borne, panneau CRT,
        // fenêtre Joysticks), et le profil hériterait sinon de valeurs périmées.
        cfg.autoZoom = A.autoZoom;
        cfg.crt      = A.crtOn; cfg.crtParams = A.crtParams;
        cfg.desktopMouse = A.desktopMouse; cfg.mouseSpeed = A.mouseSpeed;
        cfg.volume   = audio.masterVolume();
        cfg.joyport  = A.kbdJoyPort; cfg.joydeadzone = A.joyDeadzone;
        cfg.joymap   = joymapSerialize(A); cfg.port0 = A.port0Auto ? "auto" : "mouse";
        cfg.driveSound = driveSoundOn;
        std::string err;
        Config snap = cfg;
        snap.netAllowDomains = A.persistedDomains(cfg.netAllowDomains);   // cf. saveConfig
        if (saveProfile(cfgUi.profDir, cfgUi.reqSaveProfile, snap, err)) {
            A.stateMsg = "\xef\x83\x87 Profile saved: " + cfgUi.reqSaveProfile;
        } else {
            A.stateMsg = "Profile NOT saved";
            std::fprintf(stderr, "[cfg] profile: %s\n", err.c_str());
        }
        A.stateMsgFrames = 150; A.profilesDirty = true;
        cfgUi.reqSaveProfile.clear();
    }
    const int stateSetup = std::exchange(cfgUi.reqStateSetup, -1);
    if (stateSetup >= 0) cfgUi.reqLoadProfile = "saved state";
    if (!cfgUi.reqLoadProfile.empty()) {
        // On part de la config COURANTE : un profil n'écrit qu'un sous-ensemble
        // de clés, et tout ce qu'il tait (horloge, disposition, dossiers ROM de
        // la borne) doit rester en place.
        Config p = cfg;
        if (stateSetup >= 0 ? loadStateSetup(stateSetupPath(A, stateSetup), p)
                            : loadProfileInto(cfgUi.profDir, cfgUi.reqLoadProfile, p)) {
            if (stateSetup >= 0) { A.loadSlotReq = stateSetup; A.stateAfterSwitch = true; }   // au tour suivant, machine refaite
            // Le wakestate du réglage d'accompagnement n'est pas repris : c'est celui qui était
            // configuré à la sauvegarde, pas forcément celui de l'état (adopté à la reprise par
            // loadAdoptingWakeState, sans récrire neost.cfg). Repris, il remplaçait en silence
            // le réglage de l'utilisateur dans neost.cfg.
            if (stateSetup >= 0) p.wakeState = cfg.wakeState;
            // Tout ce que le profil désigne sur le disque est vérifié AVANT d'être
            // appliqué. L'invariant des montages vaut ici aussi : on ne persiste QU'un
            // support présent, sinon le fantôme est retenté à chaque démarrage. Ce qui
            // manque garde la valeur en place, et on le dit.
            std::vector<std::string> missing;
            auto note = [&](const char* what, const std::string& path) {
                missing.push_back(std::string(what) + " " + fs::path(path).filename().string());
            };
            // ROM absente : la BASCULE MATÉRIELLE est refusée en bloc (modèle, RAM, FPU,
            // ROM restent ceux qui tournent). Appliquer le modèle sans sa ROM laissait
            // une machine hybride, puis « Starting without a TOS » au lancement suivant.
            if ((p.rom != cfg.rom || p.machine != cfg.machine) && !romLoadable(resolveData(p.rom, exeDir), parseMachine(p.machine))) {
                note(tosFileUnsupportedMachine(resolveData(p.rom, exeDir), parseMachine(p.machine))
                         ? "Incompatible ROM" : "ROM", p.rom);
                p.rom = cfg.rom; p.machine = cfg.machine; p.mem = cfg.mem; p.ttRamMiB = cfg.ttRamMiB; p.fpu = cfg.fpu;
                p.fpuModel = cfg.fpuModel;
            }
            if (!p.cart.empty() && p.cart != cfg.cart && !fileExists(resolveData(p.cart, exeDir))) {
                note("cartridge", p.cart);
                p.cart = cfg.cart;
            }
            if (!p.gemdos.empty() && p.gemdos != cfg.gemdos) {
                std::error_code gec;
                if (!fs::is_directory(A.resolvePath(p.gemdos), gec)) { note("GEMDOS folder", p.gemdos); p.gemdos = cfg.gemdos; }
            }
            if (!p.acsi.empty() && p.acsi != cfg.acsi && !fileExists(A.resolvePath(p.acsi))) {
                note("ACSI image", p.acsi);
                p.acsi = cfg.acsi;
            }
            if (!p.scsi.empty() && p.scsi != cfg.scsi && !fileExists(A.resolvePath(p.scsi))) {
                note("SCSI image", p.scsi);
                p.scsi = cfg.scsi;
            }
            for (std::string Config::*ide : {&Config::ide, &Config::ide2})
                if (!(p.*ide).empty() && p.*ide != cfg.*ide && !fileExists(A.resolvePath(p.*ide))) {
                    note("IDE image", p.*ide);
                    p.*ide = cfg.*ide;
                }
            // Cartouche et HD GEMDOS s'excluent ($FA0000) : si l'un des deux a été gardé
            // de l'ancienne config, le HD GEMDOS prime, comme au démarrage (AppInit).
            if (!p.gemdos.empty() && !p.cart.empty()) p.cart.clear();
            const std::string prevA = cfg.disk, prevB = cfg.diskb;
            cfg = p;
            // Réglages à effet immédiat (le matériel, lui, part au rebuild ci-dessous).
            A.autoZoom = cfg.autoZoom;
            A.desktopMouse = cfg.desktopMouse; A.mouseSpeed = cfg.mouseSpeed;
            A.desktopPointer.reset();
            machine.mouseEvent(0, 0, false, false);
            A.crtOn    = cfg.crt; A.crtParams = cfg.crtParams;
            A.kbdJoyPort  = cfg.joyport;
            A.port0Auto   = (cfg.port0 == "auto");   // cf. init au démarrage
            A.joyDeadzone = cfg.joydeadzone;
            joymapParse(A, cfg.joymap);
            audio.setMasterVolume(cfg.volume);
            driveSoundOn = driveSoundAvail && cfg.driveSound;
            drive.setEnabled(driveSoundOn);
            // Retour arrière et avance MIDI : rejoués ici comme au démarrage — le
            // profil les portait, la session gardait les anciens.
            A.rewind.setEnabled(cfg.rewind || A.rewindAt > 0);
            A.midiOut->setLeadMs(cfg.midiLeadMs);
            A.midiOut->setMtcRate(cfg.midiMtc);
            // Disquettes : A.applyConfig() ne touche PAS aux lecteurs (« le disque
            // monté est conservé ») → on monte/éjecte explicitement ce que dit le
            // profil, par les requêtes normales de montage.
            auto wantDisk = [&](std::string& want, const std::string& prev,
                                std::string& reqMountSlot, bool& reqEjectSlot) {
                if (want == prev) return;
                if (want.empty()) { reqEjectSlot = true; return; }
                const std::string img = resolveData(want, exeDir);
                if (fileExists(img)) { reqMountSlot = img; return; }
                note("floppy", want);
                want = prev;
            };
            wantDisk(cfg.disk,  prevA, reqMount,  reqEject);
            wantDisk(cfg.diskb, prevB, reqMountB, reqEjectB);
            // Le profil est un choix EXPLICITE de clé et de périphériques : ce que
            // l'auto-plug avait posé n'est plus « à lui » (il ne le retirera pas au
            // prochain reset). Le montage du profil, plus bas dans la trame, remarque
            // ce que dongles.txt explique pour la nouvelle disquette.
            A.autoCartKey = CartridgeKey::Model::None;
            for (auto& d : A.autoPortDev) d = PortDevices::Device::None;
            // Réseau, clé cartouche, périphériques des ports : APRÈS le rebuild, qui
            // pose la cartouche et les disques durs du profil (cf. applyRequests et
            // App::applyPeripherals). Branché ici, le réseau voyait l'ANCIENNE
            // cartouche, refusait, et persistait ethernec=0.
            F.reqPeripherals = true;
            // Son/MIDI du profil : sorties (GM/CoreMIDI/MT-32 + modèle), faders —
            // rejoués ici, et la page Sound ressème ses faders.
            mt32.close();
            gm.close();
            // L'anneau MIDI du profil (midi_net=) aussi : midiRingApply rouvre ou
            // ferme l'anneau puis rejoue midiOutApply et midiInApply.
            A.midiRingApply();
            audio.setMixGains(cfg.mixYm, cfg.mixDma, cfg.mixMt32, cfg.mixGm);
            machine.psg.setPortBDacGain(cfg.mixDac);
            cfgUi.mixInit = false;
            cfgUi.natInit = false;
            cfgUi.midiNetInit = false;
            cfgUi.modemListenInit = false;
            saveConfig(A, exeDir, cfg, &machine);
            reqRebuild = true;        // modèle/RAM/FPU/ROM/cartouche/HD/moniteur/FDC (+ UltraSatan)
            cfgUi.pendInit = false;   // resème les champs « en attente »
            if (missing.empty()) {
                A.stateMsg = "\xef\x80\x9e Profile loaded: " + cfgUi.reqLoadProfile;
            } else {
                std::string list;
                for (const auto& m : missing) list += (list.empty() ? "" : ", ") + m;
                A.stateMsg = "Profile loaded, kept current settings for missing " + list;
                std::fprintf(stderr, "[cfg] profile %s: missing %s\n",
                             cfgUi.reqLoadProfile.c_str(), list.c_str());
            }
        } else {
            A.stateMsg = "Profile not readable";
            A.profilesDirty = true;   // disparu du dossier ? on relit la liste
        }
        A.stateMsgFrames = 150;
        cfgUi.reqLoadProfile.clear();
    }
    if (!cfgUi.reqDeleteProfile.empty()) {
        const bool okDel = deleteProfile(cfgUi.profDir, cfgUi.reqDeleteProfile);
        A.stateMsg = okDel ? "Profile deleted: " + cfgUi.reqDeleteProfile
                           : "Delete failed";
        A.stateMsgFrames = 150; A.profilesDirty = true;
        cfgUi.reqDeleteProfile.clear();
    }
}

// Dessin, chrome du bureau : requêtes Floppies, fenêtres d'inspection, CRT.
static void drawSideWindows(App& A, Frame& F) {
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    const std::string& exeDir = A.exeDir;
    GLFWwindow* const window = A.window;
    bool& reqReset = F.reqReset;
    ConfigUi& cfgUi = *F.cfgUi;
    std::string& reqMount = F.reqMount;
    std::string& reqMountB = F.reqMountB;
    bool& reqEject = F.reqEject;
    bool& reqEjectB = F.reqEjectB;
    // Requêtes de disquettes consommées indépendamment de
    // l'ouverture de Configuration et avant le traitement des montages ci-dessous.
    if (!cfgUi.reqMountA.empty()) { reqMount  = cfgUi.reqMountA; cfgUi.reqMountA.clear(); }
    if (!cfgUi.reqMountB.empty()) { reqMountB = cfgUi.reqMountB; cfgUi.reqMountB.clear(); }
    if (cfgUi.reqEjectA) { reqEject  = true; cfgUi.reqEjectA = false; }
    if (cfgUi.reqEjectB) { reqEjectB = true; cfgUi.reqEjectB = false; }

    if (A.showHex)  drawHexViewer(A, machine.bus);
    if (A.showWatch) drawWatchWindow(A, machine);
    if (A.showProfiler) drawProfilerWindow(A, machine);
    for (int i = 0; i < App::kExtraViews; ++i) {
        if (A.memViewOpen(i)) drawExtraMemoryView(A, machine, i);
        if (A.dasmViewOpen(i)) drawExtraDisasmView(A, machine, i);
    }
    if (A.showCpu)  drawCpuState(A, machine.cpu, reqReset);
    if (A.showJoy)  drawJoystickWindow(A, window, A.lastJoy0, A.lastJoy1);
    if (A.showPrinter) drawPrinterWindow(A, machine);
    if (A.showKbd)  drawKeyboardWindow(&A.showKbd, machine);
    else            keyboardWindowReleaseAll(machine);   // fenêtre masquée : rien d'enfoncé
    if (A.showDbg)  drawDebugger(A, machine);
    if (A.showBeam) drawBeamInspector(A, machine);
    if (A.showBitmap) drawBitmapExplorer(A, machine);
    if (A.showPaint) drawPaintEditor(A, machine);   // fermée : rien ne tourne
    drawNetDiskNotice(A, machine, cfgUi);           // disquette au pilote EtherNEC, carte absente
    drawTosInstall(A, cfgUi);                       // TOS déposé : rangé, modèles proposés
    if (A.showChips) drawChipsWindow(A, machine);
    drawHeatMapWindow(A, machine);       // rend la main aussitôt si fermée (cf. heatMapWindowSync)
    if (A.showCrt) {                     // fenêtre de réglages CRT
        bool crtChanged = false;
        drawCrtSettings(A, crtChanged);
        if (crtChanged) {                // recopie dans le cfg + resauve (no-op en kiosk)
            cfg.crt = A.crtOn; cfg.crtParams = A.crtParams;
            saveConfig(A, exeDir, cfg, &machine);
        }
    }
    // Un réglage joystick a changé dans la fenêtre → resauve neost.cfg.
    if (A.joyCfgDirty) {
        cfg.joyport = A.kbdJoyPort; cfg.joydeadzone = A.joyDeadzone;
        cfg.port0 = A.port0Auto ? "auto" : "mouse"; cfg.joymap = joymapSerialize(A);
        saveConfig(A, exeDir, cfg, &machine); A.joyCfgDirty = false;
    }
}

// Tout ce que l'interface sait faire, en une liste cherchable. Les actions s'exécutent dans la trame même.
static std::vector<UiCommand> paletteCommands(App& A, Frame& F) {
    std::vector<UiCommand> c;
    auto add = [&](const char* group, std::string label, const char* keys, std::function<void()> run, bool enabled = true,
                   bool checked = false) { c.push_back({group, std::move(label), keys, std::move(run), enabled, checked}); };
    add("Machine", A.dbgPaused ? "Resume" : "Pause", "Ctrl+Alt+P", [&A] { toggleDesktopPause(A); });
    add("Machine", "Reset button (keeps memory)", "", [&F] { F.reqReset = true; });
    add("Machine", "Off and on again (clears memory)", "", [&F] { F.reqHardReset = F.userHardReset = true; });
    if (A.workstationLock)
        add("Machine", "Shut down Workstation", "", [&A] { A.workstationShutDown(App::WorkstationRun::Then::Stay); },
            A.workstationGuestUp() && !A.ws.shutdown.active());
    add("Machine", "Quit NeoST", "", [&A] { A.requestQuit(); });
    add("Machine", "Back one second", "Ctrl+Alt+R", [&A] { A.rewindReq = true; }, A.rewind.count() > 0);
    add("Developer", "New memory view", "", [&A] { openExtraView(A, false); });
    add("Developer", "New disassembly view", "", [&A] { openExtraView(A, true); });
    add("Machine", "Save state", "Ctrl+Alt+F5", [&A] { saveQuickState(A, "State saved"); });
    add("Machine", "Load state", "Ctrl+Alt+F7", [&A] { loadQuickState(A, "State restored"); });
    for (int i = 1; i < kStateSlots; ++i) {
        add("State", "Save state in slot " + std::to_string(i), "", [&A, i] { A.saveSlotReq = i; });
        add("State", "Load state from slot " + std::to_string(i), "", [&A, i] { A.loadSlotReq = i; });
    }
    add("Media", "Open and start a file...", "Ctrl+Alt+O", [&A] { A.openFileReq = 1; });
    add("Media", "Insert a file without restarting...", "", [&A] { A.openFileReq = 2; });
    add("Display", A.recorder.recording() ? "Stop recording" : "Record a video", "Ctrl+Alt+V", [&A] { A.recordReq = true; });
    add("Display", "Screenshot", "Ctrl+Alt+S", [&A] { A.screenshotReq = true; });
    add("Display", "Full screen", "Alt+Enter", [&A] { A.fullscreenToggleReq = true; });
    add("Display", "Kiosk mode", "Ctrl+Alt+F", [&A] { A.kioskSwitchReq = 1; });
    add("Display", A.mouseCaptured ? "Release the mouse" : "Capture the mouse", "Ctrl+Alt+G", [&A] { A.mouseCaptureToggleReq = true; });
    add("Display", F.color ? "Monochrome monitor" : "Colour monitor", "", [&F] { F.reqMonitor = F.color ? 0 : 1; });
    add("Media", "Next disk of this game", "Ctrl+Alt+D", [&A] { A.nextDiskReq = true; }, A.gameSet.size() > 1);
    add("Media", "Eject drive A", "", [&F] { F.reqEject = true; }, !A.machine->fdc.mountedPath(0).empty());
    add("Media", "Eject drive B", "", [&F] { F.reqEjectB = true; }, !A.machine->fdc.mountedPath(1).empty());
    std::size_t n = 0;
    const Panel* w = panels(n);
    for (std::size_t i = 0; i < n; ++i) {
        const Panel* p = &w[i];
        const bool open = A.*(p->open);
        add("Window", std::string(open ? "Close " : "Open ") + p->label, "", [&A, p, open] {
            if (open) A.*(p->open) = false; else showPanel(A, p->id); }, true, open);
    }
    static constexpr struct { int page; const char* label; } kPages[] = {
        {kCfgMachine, "Machine model"}, {kCfgMem, "Memory"}, {kCfgRom, "ROM and TOS"}, {kCfgHd, "Hard disks and folders"},
        {kCfgCart, "Cartridge"}, {kCfgNet, "Network and expansion"}, {kCfgDongle, "Dongles and port adapters"},
        {kCfgScreen, "Screen"}, {kCfgSound, "Sound"}, {kCfgMidi, "MIDI"}, {kCfgInput, "Mouse and joysticks"},
        {kCfgEmul, "Emulation, rewind, fast floppy"}, {kCfgWorkstation, "Workstation"}, {kCfgInterface, "Interface: accent, size, layout"}, {kCfgProfiles, "Settings profiles"}, {kCfgKiosk, "Kiosk"}};
    for (const auto& p : kPages)
        add("Settings", p.label, "", [&A, page = p.page] { A.showCfg = true; A.cfgPage = page; A.cfgFocusReq = true; });
    for (const SettingEntry& s : kSettings)
        add("Settings", s.label, "", [&A, &s] { A.showCfg = true; A.cfgPage = s.page; A.cfgFind = s.label; A.cfgFocusReq = true; });
    const neost::MachinePreset* all = neost::machinePresets(n);
    for (std::size_t i = 0; i < n; ++i) {
        const auto& preset = all[i];
        add("Model", std::string(preset.label) + " (restarts)", "", [&F, i] { F.reqMachinePreset = int(i); },
            true, A.workstationPreset == preset.id);
    }
    if (A.workstationPreset.empty()) {
        const LanguageMenu& languages = languageMenu(A);
        for (std::size_t i = 0; i < languages.choices.size(); ++i) {
            const neost::LanguageChoice& c = languages.choices[i];
            add("Language", std::string(neost::languageName(c.country)) + (c.emuTos ? ", EmuTOS" : ", Atari TOS") + " (restarts)", "",
                [&F, i] { F.reqLanguage = int(i); });
        }
    }
    for (const int percent : neost::pacing::kMachineSpeeds)
        add("Speed", std::to_string(percent) + " %", "", [&A, percent] {
            A.machineSpeed = percent; A.emuNext = std::chrono::steady_clock::now(); }, true, A.machineSpeed == percent);
    for (const Layout* l = layouts(n); n--; ++l)
        add("Layout", std::string(l->label) + " layout", "", [&A, l] { applyLayout(A, l->id); });
    add("Layout", "Previous layout", "", [&A] { previousLayout(A); }, A.layoutUndo.available());
    add("Layout", "Save layout as...", "", [&A] { A.layoutSaveReq = true; });
    for (const std::string& name : userLayoutNames(A))
        add("Layout", name + " (my layout)", "", [&A, name] { applyUserLayout(A, name); });
    for (const theme::Accent* a = theme::accents(n); n--; ++a)
        add("Look", std::string("Accent: ") + a->label, "", [&A, a] { A.cfg.uiAccent = a->id; A.themeDirty = true; },
            true, A.cfg.uiAccent == a->id);
    return c;
}

// Dessin : tout le chrome ImGui du bureau (absent en kiosk et en plein écran).
static void drawDesktopChrome(App& A, Frame& F) {
    Machine& machine = *A.machine;
    GlScreen& screen = *A.screen;
    ConfigUi& cfgUi = *F.cfgUi;
    const float& menuH = F.menuH;
    const float& toolH = F.toolH;
    const bool color = machine.mfp.colorMonitor();
    F.color = color;

    drawMenuBar(A, F);
    drawToolbar(A, F);
    drawStatusBar(A, F);

    // --- Dockspace (après les barres, AVANT toute fenêtre ancrable) ------
    renderDockSpace(A, A.dockOn);

    // --- Fenêtre écran (base) + fenêtres masquables ----------------------
    drawStScreen(A, screen, A.mouseCaptured, menuH + toolH, F.screenRegion);

    syncConfigUi(A, F);
    seedPendingHardware(cfgUi);

    if (A.showFloppy) drawDiskLibraryWindow(A, cfgUi);
    if (A.showCfg) {
        // La fenêtre ne monte/démonte/redémarre rien : elle remplit `cfgUi`, qu'on
        // déverse dans les requêtes de la boucle juste après. Les chemins de disque
        // dur sont lus dans `cfg` (tenu à jour par les montages) — ni GemdosHd ni
        // Acsi n'exposent le leur.
        drawConfigWindow(A, cfgUi);

    }
    // Both the Disk Library and Configuration can queue storage operations.
    consumeStorageRequests(A, F);
    // ROMs et niveaux posent les mêmes requêtes que Configuration, qu'elle soit ouverte ou non.
    if (A.showRoms)   drawRomsWindow(A, cfgUi);
    if (A.showLevels) drawLevelsWindow(A, cfgUi);
    drawWelcomeWindow(A, cfgUi);
    drawRewindWindow(A, cfgUi);
    consumeConfigRequests(A, F);
    consumeProfileRequests(A, F);
    drawSideWindows(A, F);
    if (A.showShortcuts) drawShortcutsWindow(A);
    if (A.showAbout)     drawAboutWindow(A);
    drawCodeWheelWindow(A);
    drawThanksWindow(A);
    drawStatesWindow(A);
    drawStateSwitch(A, cfgUi);
    drawMessagesWindow(A);
    drawCommandPalette(A, A.showPalette ? paletteCommands(A, F) : std::vector<UiCommand>());
    drawLayoutDialogs(A);
    applyPanelFocus(A);
    if (A.themeDirty) saveConfig(A, A.exeDir, A.cfg, &machine);
}

// --- Pages du menu borne (A9 : sorties de runKioskMenu, sans changement) --------
// Ce que runKioskMenu lit des manettes et du clavier pour la page courante : les
// FRONTS de (A) et (B), les directions tenues et le pas de répétition temporelle.
struct KioskNav {
    bool ok, cancel;                       // (A)/Entrée et (B)/Échap, au front montant
    bool up, down, left, right, pgUp, pgDn;
    bool step;                             // pas de navigation (front ou répétition)
};

// « Quitter ? » : A/Entrée confirme, B/Échap revient à la liste.
static void kioskPageQuit(App& A, const KioskNav& nav) {
    if (nav.ok) glfwSetWindowShouldClose(A.window, GLFW_TRUE);
    if (nav.cancel) A.kioskPage = KIOSK_PAGE_LIST;
}

// Grille de touches : navigation 2D. (A) envoie une frappe brève au ST (le jeu
// tourne derrière), (B) revient au menu.
static void kioskPageKeys(App& A, const KioskNav& nav) {
    Machine& machine = *A.machine;
    if (nav.step)
        A.kioskKeySel = kioskMoveKey(A.kioskKeySel, nav.up, nav.down, nav.left, nav.right);
    // On ne pose une nouvelle frappe QUE si la précédente a fini son
    // maintien (A.kioskInjectHold == 0) : sinon un 2ᵉ appui < 4 trames
    // écraserait A.kioskKeyRelease → le MAKE précédent n'aurait jamais
    // son BREAK (touche « collée » côté ST).
    if (nav.ok && A.kioskInjectHold == 0) {
        const KioskKey& k = KIOSK_KEYS[A.kioskKeySel];
        if (k.kind == 0) {                       // touche clavier ST
            machine.keyEvent(k.scancode, true);
            A.kioskKeyRelease = k.scancode;
        } else {                                 // clic souris (G/D)
            const bool L = (k.kind == 1), R = (k.kind == 2);
            machine.mouseEvent(0, 0, L, R);
            A.kioskMouseRelL = L; A.kioskMouseRelR = R;
        }
        A.kioskInjectHold = 4;                   // ~4 trames de maintien
    }
    if (nav.cancel) A.kioskDiskMenu = false;   // (B) ferme → reprise du jeu
}

// Navigateur : [0] valider · [1] .. · [2..2+S) raccourcis · [reste] sous-dossiers.
static void kioskPageBrowse(App& A, const KioskNav& nav) {
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    const std::string& exeDir = A.exeDir;
    const std::string& disksDir = A.disksDir;
    const int nShort = (int)A.browseShortcutPaths.size();
    const int total  = 2 + nShort + (int)A.browseSubdirs.size();
    if (nav.step && (nav.up || nav.down)) {
        A.browseSel += nav.down ? 1 : -1;
        A.browseSel = (A.browseSel % total + total) % total;
    }
    if (nav.ok) {
        if (A.browseSel == 0) {                    // valider CE dossier → l'ajoute
            // REFUS de la racine et du dossier personnel : kioskScanDisks
            // les parcourrait RÉCURSIVEMENT, sans limite de profondeur ni
            // de temps, DANS le thread GUI — la borne se figerait plusieurs
            // minutes à chaque ouverture du menu, sans aucun retour.
            // Comparaison CANONIQUE des deux côtés : l'égalité de chemins
            // brute se contournait par une simple barre oblique finale
            // (« /home/x/ » ≠ « /home/x »), et /home — le PARENT de tous
            // les dossiers personnels, donc pire encore — passait tout droit.
            // On refuse donc aussi tout ANCÊTRE du dossier personnel.
            std::error_code cec;
            fs::path bp = fs::weakly_canonical(fs::path(A.browseDir), cec);
            if (cec) bp = fs::path(A.browseDir).lexically_normal();
            const char* home = std::getenv("HOME");
            if (!home || !*home) home = std::getenv("USERPROFILE");
            bool tooBroad = (bp == bp.root_path());
            if (!tooBroad && home && *home) {
                std::error_code hec;
                fs::path hp = fs::weakly_canonical(fs::path(home), hec);
                if (hec) hp = fs::path(home).lexically_normal();
                // bp == hp, ou bp est un ancêtre de hp (/home, /) → refus.
                const std::string relToHome = hp.lexically_relative(bp).generic_string();
                tooBroad = (bp == hp)
                        || (!relToHome.empty() && relToHome.rfind("..", 0) != 0);
            }
            if (tooBroad) {
                A.stateMsg = "Folder too broad (root / home) — refused";
                A.stateMsgFrames = 180;
            } else {
            if (std::find(A.kioskRomDirs.begin(), A.kioskRomDirs.end(), A.browseDir)
                    == A.kioskRomDirs.end())
                A.kioskRomDirs.push_back(A.browseDir);
            cfg.romDirs = A.kioskRomDirs;
            saveConfig(A, exeDir, cfg, &machine, true);   // persiste MÊME en kiosk
            kioskScanDisks(A, disksDir, machine.fdc.mountedPath());
            A.kioskDiskSel = 0; A.romDirSel = 0;
            A.kioskPage = KIOSK_PAGE_ROMDIRS;          // retour au gestionnaire
            }
        } else if (A.browseSel == 1) {             // .. parent
            const fs::path p(A.browseDir);
            if (p.has_parent_path() && p.parent_path() != p)
                A.browseDir = p.parent_path().string();
            kioskScanBrowse(A, A.browseDir);
        } else if (A.browseSel < 2 + nShort) {     // raccourci (racine / volume monté)
            A.browseDir = A.browseShortcutPaths[A.browseSel - 2];
            kioskScanBrowse(A, A.browseDir);
        } else {                                   // descendre dans un sous-dossier
            A.browseDir = A.browseSubdirs[A.browseSel - 2 - nShort];
            kioskScanBrowse(A, A.browseDir);
        }
    }
    if (nav.cancel) A.kioskPage = KIOSK_PAGE_ROMDIRS;   // (B) annuler
}

// Affectation des manettes : haut/bas sélectionne une manette PRÉSENTE, (A) fait
// tourner son rôle AUTO → PORT 1 → PORT 0 → OFF → AUTO (persisté par GUID via
// joymap=), (B) revient.
static void kioskPageJoy(App& A, const KioskNav& nav) {
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    const std::string& exeDir = A.exeDir;
    int jids[GLFW_JOYSTICK_LAST + 1]; int nj = 0;
    for (int j = GLFW_JOYSTICK_1; j <= GLFW_JOYSTICK_LAST; ++j)
        if (glfwJoystickPresent(j)) jids[nj++] = j;
    if (nj > 0) {
        if (A.kioskJoySel >= nj) A.kioskJoySel = nj - 1;
        if (nav.step && (nav.up || nav.down)) {
            A.kioskJoySel += nav.down ? 1 : -1;
            A.kioskJoySel = (A.kioskJoySel % nj + nj) % nj;
        }
        if (nav.ok) {
            const std::string guid = joyGuid(jids[A.kioskJoySel]);
            if (!guid.empty()) {
                const auto it = A.joyRoleByGuid.find(guid);
                const int8_t cur = (it != A.joyRoleByGuid.end())
                                       ? it->second : int8_t(stjoy::ROLE_AUTO);
                int8_t next;
                switch (cur) {                       // AUTO→P1→P0→OFF→AUTO
                    case stjoy::ROLE_AUTO:  next = stjoy::ROLE_PORT1; break;
                    case stjoy::ROLE_PORT1: next = stjoy::ROLE_PORT0; break;
                    case stjoy::ROLE_PORT0: next = stjoy::ROLE_OFF;   break;
                    default:                next = stjoy::ROLE_AUTO;  break;
                }
                if (next == stjoy::ROLE_AUTO) A.joyRoleByGuid.erase(guid);
                else                          A.joyRoleByGuid[guid] = next;
                cfg.joymap = joymapSerialize(A);      // persiste (comme ROM FOLDERS)
                saveConfig(A, exeDir, cfg, &machine, true);
            }
        }
    }
    if (nav.cancel) { A.kioskPage = KIOSK_PAGE_LIST; A.kioskZone = KIOSK_ZONE_ACTIONS; }
}

// Gestion : [0] « + ADD » (→ navigateur), [1..N] dossiers (FEU = retirer).
static void kioskPageRomDirs(App& A, const KioskNav& nav) {
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    const std::string& exeDir = A.exeDir;
    const std::string& disksDir = A.disksDir;
    const int total = 1 + (int)A.kioskRomDirs.size();
    if (nav.step && (nav.up || nav.down)) {
        A.romDirSel += nav.down ? 1 : -1;
        A.romDirSel = (A.romDirSel % total + total) % total;
    }
    if (nav.ok) {
        if (A.romDirSel == 0) {                    // + ADD A FOLDER → navigateur
            std::error_code ec2;
            fs::path start = (!A.kioskRomDirs.empty() &&
                              fs::is_directory(A.kioskRomDirs.back(), ec2))
                                 ? fs::path(A.kioskRomDirs.back()) : fs::path(disksDir);
            fs::path abs = fs::absolute(start, ec2);   // absolu → « .. » remonte jusqu'à /
            A.browseDir = (ec2 ? start : abs).lexically_normal().string();
            kioskComputeShortcuts(A);
            kioskScanBrowse(A, A.browseDir);
            A.kioskPage = KIOSK_PAGE_BROWSE;
        } else {                                   // retirer ce dossier (croix ❌)
            const int idx = A.romDirSel - 1;
            if (idx >= 0 && idx < (int)A.kioskRomDirs.size())
                A.kioskRomDirs.erase(A.kioskRomDirs.begin() + idx);
            cfg.romDirs = A.kioskRomDirs;
            saveConfig(A, exeDir, cfg, &machine, true);
            kioskScanDisks(A, disksDir, machine.fdc.mountedPath());
            A.kioskDiskSel = 0;
            if (A.romDirSel > (int)A.kioskRomDirs.size())
                A.romDirSel = (int)A.kioskRomDirs.size();
        }
    }
    // (B) revient à la liste, focus sur les actions (d'où l'on venait).
    if (nav.cancel) { A.kioskPage = KIOSK_PAGE_LIST; A.kioskZone = KIOSK_ZONE_ACTIONS; }
}

// KIOSK_PAGE_LIST — deux menus (intérieur / extérieur).
static void kioskPageList(App& A, Frame& F, const KioskNav& nav) {
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    const std::string& exeDir = A.exeDir;
    const std::string& disksDir = A.disksDir;
    bool& reqHardReset = F.reqHardReset;
    std::string& reqMount = F.reqMount;
    const int nd = (int)A.kioskDisks.size();
    // GAUCHE/DROITE : bascule d'un menu à l'autre (front, non répété).
    static bool pSwap = false;
    const bool swapNow = nav.left || nav.right;
    if (swapNow && !pSwap)
        A.kioskZone = (A.kioskZone == KIOSK_ZONE_LIST) ? KIOSK_ZONE_ACTIONS
                                                       : KIOSK_ZONE_LIST;
    pSwap = swapNow;
    // HAUT/BAS : navigue DANS le menu focalisé (chacun boucle sur lui-même).
    // L1/R1 (pgUp/pgDn) : saut de PAGE dans la liste des jeux (défilement rapide).
    if (nav.step) {
        if (A.kioskZone == KIOSK_ZONE_LIST) {
            if (nd > 0) {
                const int kPage = 10;   // taille du saut rapide L1/R1
                int delta = 0;
                if      (nav.down) delta =  1;
                else if (nav.up)   delta = -1;
                else if (nav.pgDn) delta =  kPage;
                else if (nav.pgUp) delta = -kPage;
                if (delta != 0) {
                    A.kioskDiskSel += delta;
                    if (delta == 1 || delta == -1)   // pas-à-pas : boucle
                        A.kioskDiskSel = (A.kioskDiskSel % nd + nd) % nd;
                    else                             // saut de page : butée
                        A.kioskDiskSel = std::max(0, std::min(nd - 1, A.kioskDiskSel));
                }
            }
        } else if (nav.up || nav.down) {
            A.kioskActSel += nav.down ? 1 : -1;
            A.kioskActSel = (A.kioskActSel % 6 + 6) % 6;
        }
    }
    // FEU (A/Entrée) : déclenche l'item surligné du menu focalisé.
    if (nav.ok) {
        if (A.kioskZone == KIOSK_ZONE_LIST) {
            // Borne défensive : la liste peut avoir rétréci (dossier ROM
            // débranché) sans que le curseur ait bougé depuis.
            if (nd > 0) reqMount = A.kioskDisks[std::min(std::max(0, A.kioskDiskSel), nd - 1)];  // INSÉRER à chaud
        } else {
            switch (A.kioskActSel) {
                case 0: reqHardReset = F.userHardReset = true;   // Redémarrer
                        A.kioskDiskMenu = false; break;
                case 1: A.kioskPage = KIOSK_PAGE_KEYS;    // Clavier & souris
                        A.kioskKeySel = 0; break;
                case 2: A.kioskPage = KIOSK_PAGE_JOY;     // Joysticks (affectation)
                        A.kioskJoySel = 0; break;
                case 3:                                   // Dossiers ROM (gestion)
                    if (kioskPruneRomDirs(A)) {           // retire les disparus + persiste
                        cfg.romDirs = A.kioskRomDirs;
                        saveConfig(A, exeDir, cfg, &machine, true);
                        kioskScanDisks(A, disksDir, machine.fdc.mountedPath());
                        A.kioskDiskSel = 0;   // la liste vient de rétrécir : l'ancien index pointerait hors du vecteur
                    }
                    A.romDirSel = 0;
                    A.kioskPage = KIOSK_PAGE_ROMDIRS; break;
                case 4:                                   // Mode bureau (GUI)
                        A.kioskSwitchReq = 2;
                        A.kioskDiskMenu = false; break;
                case 5: A.kioskPage = KIOSK_PAGE_QUIT; break;  // Quitter
            }
        }
    }
    // (B) reprendre le jeu : ferme le menu.
    if (nav.cancel) A.kioskDiskMenu = false;
}

// Dessin : menu in-game du kiosk (navigation manette/clavier + rendu).
static void runKioskMenu(App& A, Frame& F) {
    using clock = std::chrono::steady_clock;
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    const std::string& exeDir = A.exeDir;
    const std::string& disksDir = A.disksDir;
    GLFWwindow* const window = A.window;
    // La navigation du menu ne consulte QUE les manettes réellement affectées à
    // un port ST (assign >= 0). Sans ce filtre, une manette explicitement mise
    // sur OFF pilotait quand même le menu : un encodeur arcade dont l'axe Y
    // repose de travers — le défaut même pour lequel la page JOYSTICKS existe —
    // faisait défiler la sélection en continu, rendant le menu (et donc la page
    // qui aurait permis de le corriger) inutilisable.
    int8_t navRoles[GLFW_JOYSTICK_LAST + 1];
    joyResolveRoles(A, navRoles);
    int8_t navAssign[GLFW_JOYSTICK_LAST + 1];
    stjoy::resolveAssign(navRoles, navAssign, A.port0Auto);
    auto navUsable = [&](int j) {
        return j >= 0 && j <= GLFW_JOYSTICK_LAST && navAssign[j] >= 0;
    };
    // Les BOUTONS de N'IMPORTE QUELLE manette naviguent, y compris une manette
    // mise sur OFF. Le filtre par rôle ne s'applique qu'aux AXES (c'est un stick
    // au repos décentré qui rend le menu fou, pas un bouton). Sans cette
    // asymétrie, un opérateur qui passe sa seule manette sur OFF depuis la page
    // JOYSTICKS — page dont c'est précisément la fonction — perdait TOUT contrôle,
    // et le réglage étant persisté, la borne redémarrait verrouillée.
    auto padBtn = [&](int b) {
        if (A.heatHarness) return false;   // run piloté : manettes physiques coupées
        for (int j = GLFW_JOYSTICK_1; j <= GLFW_JOYSTICK_LAST; ++j) {
            GLFWgamepadstate gs;
            if (glfwJoystickPresent(j) && glfwGetGamepadState(j, &gs) && gs.buttons[b])
                return true;
        }
        return false;
    };
    // Ouvrir / fermer : START manette ou Ctrl+Alt+F9. La liste
    // est triée par PROXIMITÉ au disque courant → les phases B/C/D du jeu en
    // cours arrivent en tête, et la sélection démarre sur le disque monté.
    static bool pOpen = false;
    const bool openNow = padBtn(GLFW_GAMEPAD_BUTTON_START);
    const bool menuToggle = std::exchange(A.kioskMenuToggleReq, false);
    if (menuToggle || (openNow && !pOpen)) {
        A.kioskDiskMenu = !A.kioskDiskMenu;
        A.kioskPage = KIOSK_PAGE_LIST;   // ré-ouverture : toujours sur la liste
        A.kioskZone = KIOSK_ZONE_LIST;   // focus par défaut : menu des jeux
        A.kioskActSel = 0;
        if (A.kioskDiskMenu) {
            const std::string m = machine.fdc.mountedPath();
            // Auto-prune : un dossier ROM disparu (débranché) est retiré + persisté.
            if (kioskPruneRomDirs(A)) { cfg.romDirs = A.kioskRomDirs; saveConfig(A, exeDir, cfg, &machine, true); }
            kioskScanDisks(A, disksDir, m);
            A.kioskDiskSel = 0;
            for (int i = 0; i < (int)A.kioskDisks.size(); ++i)
                if (A.kioskDisks[i] == m) { A.kioskDiskSel = i; break; }
        }
    }
    pOpen = openNow;

    // SELECT (Back manette) ou K : ouvre/ferme DIRECTEMENT le bandeau Clavier &
    // souris, même en cours de jeu (sans passer par la liste). Le jeu tourne
    // dessous → la touche envoyée agit tout de suite.
    static bool pSelect = false;
    const bool selNow = padBtn(GLFW_GAMEPAD_BUTTON_BACK) ||
                        hostKeyDown(window, GLFW_KEY_F12);   // F12, pas K (cf. onKey)
    if (selNow && !pSelect) {
        if (A.kioskDiskMenu && A.kioskPage == KIOSK_PAGE_KEYS) {
            A.kioskDiskMenu = false;               // referme le clavier → reprise
        } else {
            A.kioskDiskMenu = true;
            A.kioskPage = KIOSK_PAGE_KEYS;         // ouvre direct le clavier
            A.kioskKeySel = 0;
        }
    }
    pSelect = selNow;

    {
        // Fronts partagés (A / B) : lus une fois, réutilisés selon la page. Relevés à
        // chaque tour, menu ouvert ou non (cf. MenuInputGate).
        static bool pOk = false, pCancel = false;
        static neost::MenuInputGate gate;
        const bool okRaw = padBtn(GLFW_GAMEPAD_BUTTON_A) ||
                           hostKeyDown(window, GLFW_KEY_ENTER);
        const bool caRaw = padBtn(GLFW_GAMEPAD_BUTTON_B) ||
                           hostKeyDown(window, GLFW_KEY_ESCAPE);

        // Directions (D-pad / stick / flèches) avec répétition sur maintien,
        // partagées par toutes les pages (la liste n'utilise que haut/bas).
        // Au-delà de la zone morte choisie, chaque manette émet ses directions.
        // La page d'affectation doit également répondre aux manettes coupées.
        uint8_t analog = 0;
        for (int j = GLFW_JOYSTICK_1; j <= GLFW_JOYSTICK_LAST; ++j) {
            if (!navUsable(j) && A.kioskPage != KIOSK_PAGE_JOY) continue;
            GLFWgamepadstate gs;
            if (glfwGetGamepadState(j, &gs))
                analog |= stjoy::analogDirections(gs.axes[GLFW_GAMEPAD_AXIS_LEFT_X],
                                                  gs.axes[GLFW_GAMEPAD_AXIS_LEFT_Y], A.joyDeadzone);
        }
        const bool upRaw    = padBtn(GLFW_GAMEPAD_BUTTON_DPAD_UP)    ||
                           hostKeyDown(window, GLFW_KEY_UP) || (analog & stjoy::UP);
        const bool downRaw  = padBtn(GLFW_GAMEPAD_BUTTON_DPAD_DOWN)  ||
                           hostKeyDown(window, GLFW_KEY_DOWN) || (analog & stjoy::DOWN);
        const bool leftRaw  = padBtn(GLFW_GAMEPAD_BUTTON_DPAD_LEFT)  ||
                           hostKeyDown(window, GLFW_KEY_LEFT) || (analog & stjoy::LEFT);
        const bool rightRaw = padBtn(GLFW_GAMEPAD_BUTTON_DPAD_RIGHT) ||
                           hostKeyDown(window, GLFW_KEY_RIGHT) || (analog & stjoy::RIGHT);
        // L1 / R1 (gâchettes hautes) ou Page↑/Page↓ : saut de PAGE dans la liste des
        // jeux (défilement rapide). Traités comme des directions (même répétition).
        const bool pgUpRaw = padBtn(GLFW_GAMEPAD_BUTTON_LEFT_BUMPER)  ||
                          hostKeyDown(window, GLFW_KEY_PAGE_UP);
        const bool pgDnRaw = padBtn(GLFW_GAMEPAD_BUTTON_RIGHT_BUMPER) ||
                          hostKeyDown(window, GLFW_KEY_PAGE_DOWN);
        // Répétition TEMPORELLE (pas au nombre d'itérations) : la boucle tourne
        // sans vsync et à vide quand le jeu est en pause → un compteur de trames
        // défilerait à des centaines de pas/s (impossible de viser un item). On
        // se cale donc sur l'horloge : 1 pas au front, puis délai avant répétition,
        // puis un pas toutes les ~150 ms tant que la direction est maintenue.
        static neost::NavRepeat navRepeat;
        const uint32_t seen = gate.filter(A.kioskDiskMenu,
                                          (upRaw ? 1u : 0u) | (downRaw ? 2u : 0u) | (leftRaw ? 4u : 0u)
                                          | (rightRaw ? 8u : 0u) | (pgUpRaw ? 16u : 0u) | (pgDnRaw ? 32u : 0u)
                                          | (okRaw ? 64u : 0u) | (caRaw ? 128u : 0u));
        const bool up = seen & 1u, down = seen & 2u, left = seen & 4u, right = seen & 8u;
        const bool pgUp = seen & 16u, pgDn = seen & 32u, okNow = seen & 64u, caNow = seen & 128u;
        const uint32_t navHeld = seen & 63u;
        const bool step = navRepeat.tick(navHeld, std::chrono::duration_cast<std::chrono::milliseconds>(
                                                      clock::now().time_since_epoch()).count());

        // Une page par fonction (A9) : chacune reçoit les fronts et directions
        // lus ci-dessus. La chaîne reste exclusive : une page qui en ouvre une autre
        // ne la traite qu'au tour suivant, comme avant le découpage.
        const KioskNav nav{ okNow && !pOk, caNow && !pCancel, up, down, left, right, pgUp, pgDn, step };
        const bool open = A.kioskDiskMenu;
        if      (!open)                             { /* fermé : relevé seulement */ }
        else if (A.kioskPage == KIOSK_PAGE_QUIT)    kioskPageQuit(A, nav);
        else if (A.kioskPage == KIOSK_PAGE_KEYS)    kioskPageKeys(A, nav);
        else if (A.kioskPage == KIOSK_PAGE_BROWSE)  kioskPageBrowse(A, nav);
        else if (A.kioskPage == KIOSK_PAGE_JOY)     kioskPageJoy(A, nav);
        else if (A.kioskPage == KIOSK_PAGE_ROMDIRS) kioskPageRomDirs(A, nav);
        else                                        kioskPageList(A, F, nav);
        pOk = okNow; pCancel = caNow;

        if (open) drawKioskDiskMenu(A, disksDir, machine.fdc.mountedPath());
    }
}

// Dessin : bandeau « machine gelée » et message transitoire du save-state.
static void drawOverlays(App& A, Frame& F) {
    Machine& machine = *A.machine;
    // A42 (2026-08-30) — BANDEAU PERMANENT « machine gelée ». Un CPU halté ne se
    // VOIT pas : l'écran garde sa dernière image, le son se tait, et plus rien ne
    // bouge — indiscernable d'un émulateur qui rame ou d'une démo qui attend une
    // touche. Sans ce bandeau, l'utilisateur ne peut que rapporter « ça plante »,
    // ce qui s'est produit sur No Cooper en Mega ST : double faute de bus, et
    // FIDÈLE (Hatari halte sur la MÊME instruction, cf. docs/CASE_STUDIES.md).
    // Affiché aussi en borne. Au bureau, les détails techniques restent repliés
    // sous le conseil et les actions immédiates.
    static std::string faultDisk;
    static const FloppyCompatibility* profile = nullptr;
    if (!machine.cpu.halted()) {
        faultDisk.clear();
        profile = nullptr;
    }
    if (machine.cpu.halted()) {
        const Cpu68k::Fault f = machine.cpu.lastFault();
        const auto& mounted = machine.fdc.mountedPath(0);
        if (faultDisk != mounted) {
            faultDisk = mounted;
            profile = findFloppyCompatibility(mounted);
        }
        const bool advised = profile && floppyProfileAffected(*profile, machine)
            && (!profile->faultPc || (f.valid && f.write && f.pc == profile->faultPc
                                     && (f.addr & 0xFFFFFFu) == profile->faultAddress));
        const bool interactive = !A.kiosk && !A.fullscreen;
        const ImGuiIO& io = ImGui::GetIO();
        // Centré sur l'ÉCRAN ST, pas sur la fenêtre : au bureau l'écran n'occupe
        // qu'une partie de celle-ci, et un bandeau centré sur la fenêtre recouvrait
        // le menu et le panneau des disquettes (retour utilisateur du 2026-09-02).
        // Repli sur le centre de la fenêtre tant qu'aucune trame n'a dessiné l'écran.
        const ImVec2 c = A.stRectValid
            ? ImVec2((A.stRectX0 + A.stRectX1) * 0.5f, (A.stRectY0 + A.stRectY1) * 0.5f)
            : ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f);
        ImGui::SetNextWindowPos(c, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowBgAlpha(0.85f);
        ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings
            | ImGuiWindowFlags_AlwaysAutoResize;
        if (!interactive) flags |= ImGuiWindowFlags_NoInputs;
        ImGui::Begin("##haltmsg", nullptr, flags);
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 33.0f);
        ImGui::TextColored(theme::palette().danger,
                           ICON_FA_WARNING " The Atari program stopped responding.");
        // Diagnostic CIBLÉ quand l'adresse fautive est un périphérique absent du
        // profil courant : dire QUOI manquait et QUOI choisir, au lieu du conseil
        // générique. C'est ce qui manquait au rapport Stardust du 2026-09-02 —
        // l'utilisateur a conclu à un bug de NeoST là où le halt était fidèle.
        MissingHw miss{};
        if (advised) {
            if (drawFloppyCompatibility(*profile, A.romsDir, interactive && !A.kioskLaunched))
                F.cfgUi->reqFloppyProfile = mounted;
        } else if (f.valid && mmioNeedsBetterMachine(f.addr, machine.machineType(), miss)) {
            ImGui::TextColored(theme::palette().warn,
                               "This program tried to use %s, which is unavailable on %s.",
                               miss.chip, machineLabel(machine.machineType()));
            // Le modèle DEMANDÉ porte-t-il déjà la puce ? Alors c'est la ROM qui a
            // abaissé la machine, et conseiller « choisissez STE » à qui l'a déjà
            // choisi tournait en rond : on parle de la ROM.
            std::string why, advice;
            MissingHw missReq{};
            const MachineType reqMdl = A.cfg.machine == "falcon" ? MachineType::Falcon
                                     : A.cfg.machine == "tt" ? MachineType::Tt
                                     : A.cfg.machine == "st"      ? MachineType::St
                                     : A.cfg.machine == "megast"  ? MachineType::MegaSt
                                     : A.cfg.machine == "megaste" ? MachineType::MegaSte
                                                                  : MachineType::Ste;
            if (machineForcedByTos(A.cfg.machine, machine.machineType(), why, advice)
                && !mmioNeedsBetterMachine(f.addr, reqMdl, missReq)) {
                ImGui::TextDisabled("%s is selected, but %s: the machine runs as %s.",
                                    machineLabel(reqMdl), why.c_str(),
                                    machineLabel(machine.machineType()));
                ImGui::TextDisabled("%s Then reset.", advice.c_str());
            } else {
                ImGui::TextDisabled("This program needs machine = %s. Set it in Configuration "
                                    "> Machine, then reset.", miss.needs);
            }
        }
        if (interactive) {
            if (ImGui::Button("Restart Atari")) F.reqHardReset = F.userHardReset = true;
            if (ImGui::CollapsingHeader("Technical details")) {
                ImGui::TextUnformatted("68000 halted after a double bus/address error.");
                if (f.valid)
                    ImGui::Text("%s at $%08X, PC $%06X", f.write ? "Write" : "Read", f.addr, f.pc);
            }
        } else {
            ImGui::TextDisabled("Use Reset to restart the Atari.");
        }
        ImGui::PopTextWrapPos();
        ImGui::End();
    }

    // Pause du DÉBOGUEUR : elle survit à la fermeture de la fenêtre Debugger, qui
    // était seule à afficher « PAUSED » — écran figé et muet, indiscernable d'un
    // plantage. Bandeau en haut de l'écran ST tant que la pause dure, avec la sortie.
    if (A.dbgPaused) {
        const ImGuiIO& io = ImGui::GetIO();
        const ImVec2 at = A.stRectValid
            ? ImVec2((A.stRectX0 + A.stRectX1) * 0.5f, A.stRectY0 + 8.0f)
            : ImVec2(io.DisplaySize.x * 0.5f, 40.0f);
        ImGui::SetNextWindowPos(at, ImGuiCond_Always, ImVec2(0.5f, 0.0f));
        ImGui::SetNextWindowBgAlpha(0.85f);
        // NoFocusOnAppearing : en apparaissant, le bandeau prenait le focus au débogueur
        // qui venait de le prendre pour l'arrêt — le premier Espace n'allait nulle part.
        ImGui::Begin("##dbgpaused", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
                     ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoFocusOnAppearing);
        ImGui::TextColored(theme::palette().warn,
                           ICON_FA_PAUSE " Paused - PC=$%06X", machine.cpu.pc());
        if (A.fullscreen)
            ImGui::TextDisabled("Ctrl+Alt+P resumes; Alt+Enter leaves full screen.");
        else if (A.showDbg)
            ImGui::TextDisabled("Continue or step in the Debugger window.");
        else
            ImGui::TextDisabled("Ctrl+Alt+P or the Play button resumes.");
        ImGui::End();
    }

    // Messages passagers, en bas à gauche, au-dessus de la barre d'état.
    collectMessages(A);
    const bool bar = !A.kiosk && !A.fullscreen;
    drawMessageToasts(A, ImGui::GetIO().DisplaySize.y - (bar ? ImGui::GetFrameHeight() + F.toolPadY * 2.0f : 0.0f) - 12.0f);
}

static void drawWorkstationHelp(App& A) {
    const auto center = ImGui::GetMainViewport()->GetCenter();
    constexpr auto flags = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings;
    if (A.workstationInstall) {
        // Décompression et copie : une à deux secondes, l'émulation continue derrière.
        if (const auto* preset = neost::findMachinePreset(A.workstationInstall->preset)) {
            ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
            if (ImGui::Begin("Installing Workstation", nullptr, flags | ImGuiWindowFlags_NoCollapse)) {
                ImGui::TextUnformatted(preset->label);
                ImGui::TextUnformatted("Copying the starter disk into your user data folder...");
                ImGui::TextDisabled("%s", A.workstationInstall->destination.c_str());
            }
            ImGui::End();
        }
        return;
    }
    if (const auto* preset = neost::findMachinePreset(A.workstationHelpPreset)) {
        ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        bool open = true;
        if (ImGui::Begin("Install Workstation", &open, flags)) {
            const bool ocean = std::strcmp(preset->id, "ws-ocean") == 0;
            const std::string command = std::string("python3 tools/workstation.py install --theme ") +
                                        (ocean ? "ocean" : "graphite") + " --profile workstations/" + preset->workstationDir;
            const bool starter = !A.workstationStarterDir().empty();
            ImGui::TextUnformatted(preset->label);
            ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + ImGui::GetFontSize() * 40.f);
            if (!A.workstationHelpError.empty())
                ImGui::TextColored(theme::palette().warn, "%s", A.workstationHelpError.c_str());
            if (A.workstationHelpExisting) {
                ImGui::TextWrapped("The existing folder does not match this preset. NeoST never replaces it: "
                                   "move it, or open another installed Workstation.");
            } else if (starter) {
                ImGui::TextWrapped("The Workstation could not be installed from the starter disk.");
            } else {
                ImGui::TextWrapped("This NeoST has no starter disk. Open an installed Workstation, or run this "
                                   "command from the NeoST source folder, then select it again.");
            }
            if (!starter) ImGui::TextWrapped("%s", command.c_str());
            ImGui::PopTextWrapPos();
            if (ImGui::Button("Open existing...")) A.workstationChooseReq = preset->id;
            if (!starter) {
                ImGui::SameLine();
                if (ImGui::Button("Copy install command")) ImGui::SetClipboardText(command.c_str());
            }
            ImGui::SameLine();
            if (ImGui::Button("Close")) open = false;
        }
        ImGui::End();
        if (!open) {
            A.workstationHelpPreset.clear();
            A.workstationHelpError.clear();
        }
    }
}

// Dessin : rendu ImGui (et image kiosk/plein écran dessous).
static void renderImGui(App& A, Frame& F) {
    GlScreen& screen = *A.screen;
    int& fbw = F.fbw;
    int& fbh = F.fbh;
    ImGui::Render();
    if (A.kiosk || A.fullscreen) drawStKiosk(A, screen, fbw, fbh, F.screenRegion);
    ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());
}

// Deux chemins désignent-ils le MÊME fichier ? Même règle que la garde du cœur
// (Fdc::loadImage) : la GUI la consulte d'abord pour afficher son message.
static bool sameHostFile(const std::string& a, const std::string& b) {
    return Fdc::sameHostFile(a, b);
}

// Sélecteur de fichiers du système. Le fichier choisi suit le chemin d'un dépôt ; « démarrer » ajoute le redémarrage
// de la bibliothèque, et passe par son avis de compatibilité s'il y en a un.
static void handleOpenFile(App& A, Frame& F) {
    // Fichiers ouverts par le système (Finder, « Ouvrir avec », Dock) : comme « Open a file... »
    // en mode « démarrer » — disquette ou archive démarrée, le reste suit le dépôt sur la fenêtre.
    for (std::string& path : takeOpenedDocuments()) {
        if (A.kiosk) continue;
        std::error_code ec;
        if (!fs::is_directory(path, ec)
            && (neost::romprobe::isFloppyImageName(path) || neost::archive::isArchiveName(path)))
            F.cfgUi->reqStartFloppy = path;
        else
            A.dropped.push_back(std::move(path));
    }
    const int mode = std::exchange(A.openFileReq, 0);
    if (!mode || A.kiosk) return;
    if (A.mouseCaptured) { A.mouseCaptureToggleReq = true; A.openFileReq = mode; return; }   // il faut la souris
    std::error_code ec;
    const std::string mounted = A.machine->fdc.mountedPath(0);
    const std::string start = fs::absolute(mounted.empty() ? fs::path(A.disksDir) : fs::path(mounted).parent_path(), ec).string();
    std::string path;
    const auto answer = neost::filedialog::open(mode == 1 ? "Open and start" : "Insert without restarting",
                                                "st,msa,stx,stt,dim,ipf,ctr,zip,7z,gz,stc,img,rom,bin,hd,acsi,vhd,raw,scsi", start, path);
    A.emuNext = std::chrono::steady_clock::now();        // la boîte a duré : ne rien rattraper
    if (answer == neost::filedialog::Result::Unavailable) {
        A.stateMsg = "No file chooser on this system (install zenity or kdialog). Drop the file on the window instead.";
        A.stateMsgFrames = 300;
    }
    if (answer != neost::filedialog::Result::Selected) return;
    std::fprintf(stderr, "[open] %s\n", path.c_str());
    if (mode == 1 && !fs::is_directory(path, ec)
        && (neost::romprobe::isFloppyImageName(path) || neost::archive::isArchiveName(path))) {
        F.cfgUi->reqStartFloppy = path;
    } else {
        A.dropped.push_back(path);
    }
}

// Accueil et « ouvrir et démarrer » → requêtes de la bibliothèque et du choix de modèle.
static void consumeStartRequest(App& A, Frame& F) {
    ConfigUi& ui = *F.cfgUi;
    if (!ui.reqStartPreset.empty()) {
        std::size_t n = 0;
        const neost::MachinePreset* all = neost::machinePresets(n);
        for (std::size_t i = 0; i < n; ++i) if (ui.reqStartPreset == all[i].id) F.reqMachinePreset = int(i);
        F.presetRom = ui.reqStartRom;
    }
    if (!ui.reqStartFloppy.empty()) {
        const FloppyCompatibility* known = ui.reqStartPreset.empty() ? findFloppyCompatibility(ui.reqStartFloppy) : nullptr;
        ui.explicitStartPreset = !ui.reqStartPreset.empty();
        F.reqMount = ui.reqStartFloppy;
        F.reqEject = false;
        ui.reqBootLibraryFloppy = true;
        if (known && floppyProfileAffected(*known, *A.machine)) {
            A.stateMsg = "This disk has a tested setup: see its advice in the Disk library.";
            A.stateMsgFrames = 300;
        }
    }
    ui.reqStartPreset.clear();
    ui.reqStartRom.clear();
    ui.reqStartFloppy.clear();
}

// Glisser-déposer → requêtes de montage.
static void handleDrops(App& A, Frame& F) {
    Machine& machine = *A.machine;
    std::string& reqMount = F.reqMount;
    std::string& reqMountB = F.reqMountB;
    std::string& reqMountCart = F.reqMountCart;
    std::string& reqMountGemdos = F.reqMountGemdos;
    const bool tt = machine.machineType() == MachineType::Tt;
    // Le Falcon n'a pas de port ACSI : son disque par défaut est le maître IDE, et le
    // .scsi va à son 5380 comme sur le TT.
    const bool falcon = machine.machineType() == MachineType::Falcon;
    auto& defaultDisk = tt ? F.reqMountScsi : falcon ? F.reqMountIde[0] : F.reqMountAcsi;
    // --- Glisser-déposer : le TYPE du support décide de la destination ----
    // Un DOSSIER = lecteur GEMDOS (C:), une image disquette = lecteur A (la deuxième
    // = lecteur B), une image de disque dur = ACSI, un TOS = ROM, une petite image =
    // cartouche. Traité ICI, juste avant la consommation des requêtes, pour que le
    // montage prenne effet dans la même trame. Ignoré en BORNE : sa config est figée
    // (cf. saveConfig) et un visiteur n'a de toute façon pas de bureau d'où glisser
    // un fichier.
    if (!A.dropped.empty()) {
        // Plusieurs disquettes d'un coup : la 1re en A, la 2e en B, le reste ignoré
        // ET DIT. Avant, chaque image écrasait la requête de la précédente et seule
        // la dernière était montée, sans un mot sur les autres.
        int floppies = 0;
        std::vector<std::string> ignored;
        auto addFloppy = [&](const std::string& d) {
            if (floppies == 0) {
                reqMount = d;
            } else if (floppies == 1 && !sameHostFile(d, reqMount)) {
                reqMountB = d;
            } else {
                ignored.push_back(fs::path(d).filename().string());
            }
            ++floppies;
        };
        if (!A.kiosk) for (const std::string& d : A.dropped) {
            std::error_code ec;
            if (fs::is_directory(d, ec)) { reqMountGemdos = d; continue; }
            std::string ext = fs::path(d).extension().string();
            for (auto& ch : ext) ch = (char)std::tolower((unsigned char)ch);
            if (paintFileExtension(ext)) {
                requestPaintFile(A, d);
            } else if (neost::romprobe::isFloppyImageExtension(ext)) {
                addFloppy(d);
            } else if (neost::archive::isArchiveName(d)) {
                // Les disquettes passent en A/B. Un ZIP de programmes fournit
                // le même dossier GEMDOS qu'un dépôt direct de ce dossier.
                for (const std::string& f : archiveDisks(A, d, &reqMountGemdos)) addFloppy(f);
            } else if (ext == ".hd" || ext == ".acsi" || ext == ".vhd" || ext == ".raw") {
                (ext == ".acsi" && !falcon ? F.reqMountAcsi : defaultDisk) = d;
            } else if (ext == ".scsi" && (tt || falcon)) {
                F.reqMountScsi = d;
            } else if (ext == ".stc") {
                // Image de cartouche .STC (en-tête factice de 4 octets, cf. Bus::loadCart).
                reqMountCart = d;
            } else if (ext == ".img" || ext == ".rom" || ext == ".bin") {
                // `.img` désigne aussi bien un TOS qu'une cartouche ou un disque dur
                // (roms/, carts/ et hd/ en sont tous pleins) : trancher sur l'en-tête et
                // la TAILLE, pas sur l'extension.
                //  · TOS : en-tête $601E/$602E + version plausible (looksLikeTosHeader)
                //    ET taille de ROM connue — 192, 256, 512 Ko, 1 Mo. Ne tester que
                //    $602E envoyait TOS 1.00 ($601E, 192 Ko = multiple de 512, > 128 Ko)
                //    au montage ACSI INSCRIPTIBLE, suivi d'un hard reset.
                //    Tolérance de 1 Ko : des dumps à un octet près circulent (dans roms/
                //    même : tos104de.img fait 196 607 octets, tos162fr.img 262 145) et
                //    Bus::loadTos les accepte.
                //  · Un fichier qui a l'en-tête d'un TOS sans en avoir la taille est
                //    REFUSÉ : il ne doit jamais atteindre le montage ACSI.
                //  · Sinon : cartouche jusqu'à 128 Ko, disque dur au-delà.
                std::uintmax_t sz = 0;
                const bool tosHdr = looksLikeTosHeader(d, sz);
                const bool romSize = neost::romprobe::tosRomSize(sz);   // règle partagée, testée
                const std::uintmax_t fsz = fs::file_size(d, ec);
                if (tosHdr && romSize) {
                    // Reconnue par son empreinte, rangée dans le roms/ de l'utilisateur ; la
                    // fenêtre « Install a TOS » propose les modèles qui l'acceptent (TosInstall).
                    // Rien ne redémarre sans clic.
                    installDroppedTos(A, d);
                } else if (tosHdr) {
                    A.stateMsg = "Looks like a TOS image but its size (" + std::to_string(sz)
                               + " bytes) is not a ROM size: not mounted ("
                               + fs::path(d).filename().string() + ")";
                    A.stateMsgFrames = 300;
                } else if (!ec && fsz <= 128u * 1024u) {
                    reqMountCart = d;
                } else {
                    defaultDisk = d;
                }
            } else {
                A.stateMsg = "Dropped: unknown type (" +
                             fs::path(d).filename().string() + ")";
                A.stateMsgFrames = 150;
            }
        }
        if (!ignored.empty()) {
            std::string list;
            for (const auto& n : ignored) list += (list.empty() ? "" : ", ") + n;
            A.stateMsg = "Two floppy drives only: ignored " + list;
            A.stateMsgFrames = 300;
            std::fprintf(stderr, "[drop] floppies beyond A and B ignored: %s\n", list.c_str());
        }
        A.dropped.clear();
    }
}

// Dialogue modal entre deux trames, comme le sélecteur de fichiers. Garder la
// requête en attente et l'émulation arrêtée jusqu'à la décision de l'utilisateur.
bool App::confirmTrackLoss(bool driveA, bool driveB) {
    const bool a = driveA && machine->fdc.hasUnsavedTracks(0);
    const bool b = driveB && machine->fdc.hasUnsavedTracks(1);
    if ((!a && !b) || harnessRun) return true;
    const bool closing = glfwWindowShouldClose(window);
    glfwSetWindowShouldClose(window, GLFW_FALSE);
    bool discard = false;
    for (;;) {
        ImGui_ImplOpenGL2_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(.5f, .5f));
        bool cancel = ImGui::IsKeyPressed(ImGuiKey_Escape);
        if (ImGui::Begin("Unsaved floppy tracks", nullptr, ImGuiWindowFlags_AlwaysAutoResize |
                         ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking)) {
            ImGui::Text("%s %s contain%s tracks stored only in memory.",
                        a && b ? "Drives" : "Drive", a && b ? "A and B" : a ? "A" : "B", a && b ? "" : "s");
            ImGui::TextUnformatted("Continuing will discard these tracks and may lose files.");
            cancel |= ImGui::Button("Cancel");
            ImGui::SameLine();
            discard = ImGui::Button("Discard tracks");
        }
        ImGui::End();
        ImGui::Render();
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
        if (cancel || discard || glfwWindowShouldClose(window)) break;
        glfwWaitEventsTimeout(0.05);
    }
    glfwSetWindowShouldClose(window, closing && discard);
    return discard;
}

// Consommation des requêtes de montage / éjection (A, B, cartouche, disques durs).
static void consumeMediaRequests(App& A, Frame& F) {
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    const std::string& exeDir = A.exeDir;
    bool& reqHardReset = F.reqHardReset;
    std::string& reqMount = F.reqMount;
    std::string& reqMountB = F.reqMountB;
    bool& reqEject = F.reqEject;
    bool& reqEjectB = F.reqEjectB;
    std::string& reqMountCart = F.reqMountCart;
    bool& reqEjectCart = F.reqEjectCart;
    std::string& reqMountGemdos = F.reqMountGemdos;
    std::string& reqMountAcsi = F.reqMountAcsi;
    bool& reqEjectGemdos = F.reqEjectGemdos;
    bool& reqEjectAcsi = F.reqEjectAcsi;
    const bool bootFloppy = F.cfgUi->reqBootLibraryFloppy;
    F.cfgUi->reqBootLibraryFloppy = false;
    const bool floppyOnly = F.cfgUi->reqLibraryFloppyOnly;
    F.cfgUi->reqLibraryFloppyOnly = false;
    std::string favorite;
    favorite.swap(F.cfgUi->reqToggleLibraryFavorite);
    const bool trackLibrary = !A.kiosk && !A.kioskLaunched;
    if (trackLibrary && !favorite.empty()) {
        auto& favorites = cfg.libraryFavorites;
        auto found = std::find(favorites.begin(), favorites.end(), favorite);
        if (found != favorites.end()) favorites.erase(found);
        else favorites.push_back(std::move(favorite));
        saveConfig(A, exeDir, cfg, &machine);
    }
    auto remember = [&](const std::string& path) {
        if (!trackLibrary || path.empty()) return;
        std::error_code ec;
        auto absolute = fs::absolute(A.resolvePath(path), ec);
        const auto key = ec ? path : absolute.lexically_normal().string();
        auto& recent = cfg.libraryRecent;
        recent.erase(std::remove(recent.begin(), recent.end(), key), recent.end());
        recent.insert(recent.begin(), key);
        if (recent.size() > Config::kLibraryRecentLimit) recent.resize(Config::kLibraryRecentLimit);
    };
    auto& library = *F.cfgUi;
    auto keep = std::exchange(library.reqRememberDisk, {});
    auto forget = std::exchange(library.reqForgetDisk, {});
    auto trial = std::exchange(library.reqTryRom, {});
    const bool explicitPreset = std::exchange(library.explicitStartPreset, false);
    if (trackLibrary && (!keep.empty() || !forget.empty())) {
        if (!forget.empty()) cfg.libraryBootRom.erase(forget);
        if (!keep.empty() && A.hwValid) cfg.libraryBootRom[keep] = A.resolvePath(A.hwRom);
        saveConfig(A, exeDir, cfg, &machine);
    }
    std::optional<GameSetup> setup;
    if (trackLibrary && bootFloppy && !explicitPreset && !reqMount.empty()) {
        auto saved = cfg.libraryBootRom.find(reqMount);
        if (trial.empty() && saved != cfg.libraryBootRom.end()) trial = saved->second;
        if (!trial.empty()) {
            // Un chemin relatif (dossier roms/ de l'arbre) se résout comme rom= : lancé
            // depuis un autre dossier, le réglage retenu bloquait le démarrage du jeu.
            trial = A.resolvePath(trial);
            setup = gameSetup(trial);
            if (!setup) {
                A.stateMsg = "Setup ROM unavailable. Choose another setup in the Disk Library.";
                A.stateMsgFrames = 300;
                reqMount.clear();
            }
        }
    }
    const FloppyCompatibility* profile = nullptr;
    std::string profileRom;
    std::string profileDisk;
    profileDisk.swap(F.cfgUi->reqFloppyProfile);
    if (!profileDisk.empty() && !A.kiosk && !A.kioskLaunched) {
        profile = findFloppyCompatibility(profileDisk);
        if (profile) profileRom = floppyProfileRom(*profile, A.romsDir);
        if (!profile || !floppyProfileAffected(*profile, machine)
            || (profile->testedRomFile ? profileRom.empty()
                : !romLoadable(resolveData(cfg.rom, exeDir), machine.machineType()))) {
            A.stateMsg = "The tested profile is no longer available for this disk.";
            A.stateMsgFrames = 300;
            profile = nullptr;
        } else {
            reqMount = profileDisk;
            reqEject = false;
        }
    }
    // Une archive (ludothèque, borne, profil) se monte par sa première disquette,
    // extraite une fois : c'est ce chemin qui entre dans le lecteur et dans `cfg`.
    std::string gemdosSource = reqMountGemdos;
    const auto floppyA = reqMount;
    const auto floppyB = reqMountB;
    auto resolveFloppy = [&](std::string& path, bool allowGemdos) {
        if (path.empty()) return;
        std::string folder;
        auto resolved = mountableFloppy(A, path, allowGemdos ? &folder : nullptr);
        if (!folder.empty()) {
            gemdosSource = path;
            reqMountGemdos = std::move(folder);
        }
        path = std::move(resolved);
    };
    resolveFloppy(reqMount, trackLibrary && !floppyOnly && !profile);
    resolveFloppy(reqMountB, trackLibrary && !floppyOnly);
    const bool replaceA = !reqMount.empty() && !(bootFloppy && !reqEject && sameHostFile(reqMount, machine.fdc.mountedPath(0)));
    if (!A.confirmTrackLoss(reqEject || replaceA, reqEjectB || !reqMountB.empty())) {
        cfg.disk = machine.fdc.mountedPath(0);
        cfg.diskb = machine.fdc.mountedPath(1);
        reqMount.clear();
        reqMountB.clear();
        reqEject = reqEjectB = false;
    }
    // UNE image, UN lecteur : Fdc::loadImage le refuse lui-même ([D] Hatari
    // floppy.c:403-408 @ f0736b24) ; la GUI le teste AVANT pour afficher pourquoi.
    // Les deux lecteurs changent dans la même trame (profil, dépôt de deux images) :
    // B est libéré d'abord s'il va être remplacé ou vidé, sinon un échange A↔B serait
    // refusé à tort.
    if (!reqMount.empty() && (reqEjectB || !reqMountB.empty())
        && sameHostFile(reqMount, machine.fdc.mountedPath(1)))
        machine.fdc.eject(1);
    auto inOtherDrive = [&](const std::string& path, int other) {
        if (!sameHostFile(path, machine.fdc.mountedPath(other))) return false;
        A.stateMsg = std::string("Already in drive ") + (other ? "B" : "A") + ": "
                   + fs::path(path).filename().string()
                   + " (one image cannot be in both drives)";
        A.stateMsgFrames = 300;
        std::fprintf(stderr, "[fdc] refused: %s is already in drive %c\n",
                     path.c_str(), other ? 'B' : 'A');
        return true;
    };
    // Un montage refusé ou raté ne doit pas laisser dans `cfg` une disquette que le
    // lecteur n'a pas (un profil chargé l'y a déjà écrite) : on réaligne sur le lecteur.
    auto resyncDisk = [&](int drive) {
        if (A.kiosk || A.kioskLaunched) return;
        (drive ? cfg.diskb : cfg.disk) = machine.fdc.mountedPath(drive);
        saveConfig(A, exeDir, cfg, &machine);
    };
    // Disk Library : montage / éjection à chaud du lecteur A. La config n'est
    // persistée QUE si le montage a réussi — sinon une image corrompue serait
    // écrite dans neost.cfg et retentée à chaque boot.
    // « Boot A: » redémarre avec la disquette en place, donc conserve sa languette.
    if (!reqMount.empty()) {
        if (inOtherDrive(reqMount, 1)) {
            resyncDisk(0);
        } else if ((bootFloppy && !reqEject && sameHostFile(reqMount, machine.fdc.mountedPath(0)))
                   || machine.fdc.loadImage(reqMount)) {
            // Clé du jeu (disks/dongles.txt) : changer de disquette ne déplace AUCUNE
            // clé déjà branchée — on ne remplit que les emplacements VIDES, et on ne
            // rebranche pas ce qui y est déjà (remise à zéro de la clé en plein
            // programme : Cubase lancé depuis le disque 1, le disque 2 inséré
            // désynchronisait ses bascules). Le retrait n'a lieu qu'au reset explicite.
            bool dongleChanged = false;
            const std::string plugged = autoDongleSync(A, machine, cfg, reqMount, false, dongleChanged);
            if (!plugged.empty()) {
                A.stateMsg = "Auto-plugged: " + plugged + " (disks/dongles.txt)"; A.stateMsgFrames = 240;
            }
            if (dongleChanged && !A.kiosk && !A.kioskLaunched) saveConfig(A, exeDir, cfg, &machine);
            // En BORNE, ne pas mémoriser la disquette insérée par un visiteur : même
            // si saveConfig(A, ) refuse d'écrire ici, salir `cfg` suffirait à faire fuir
            // ce disk= lors d'un saveConfig(A, force=true) ultérieur (dossiers ROM,
            // joysticks), qui réécrit TOUT le fichier — et la borne ne repartirait
            // plus sur son jeu d'origine (invariant « config figée », cf. DEV.md).
            if (!A.kiosk && !A.kioskLaunched) {
                cfg.disk = reqMount;
                A.diskSource = floppyA;
                remember(floppyA);
                if (setup) {
                    cfg.machine = machineName(setup->machine);
                    cfg.rom = trial;
                    cfg.mem = setup->mem;
                    cfg.quartz = "auto";
                    cfg.mono = false;
                    F.reqRebuild = true;
                    A.cfgUiResync = true;
                } else if (bootFloppy) reqHardReset = F.userHardReset = true;
                if (profile) {
                    if (profile->testedMachine) cfg.machine = machineName(*profile->testedMachine);
                    if (!profileRom.empty()) cfg.rom = profileRom;
                    if (profile->testedRam) cfg.mem = profile->testedRam;
                    if (profile->testedMono) cfg.mono = true;
                    F.reqRebuild = true;
                    A.cfgUiResync = true;
                }
                saveConfig(A, exeDir, cfg, &machine);
            }
        } else {
            A.stateMsg = "Unreadable floppy image"; A.stateMsgFrames = 120;
            resyncDisk(0);
        }
    }
    if (reqEject) {
        // La clé reste branchée : sur un vrai ST, éjecter la disquette ne touche pas
        // au port cartouche. Elle part au reset explicite (cf. autoDongleSync).
        machine.fdc.eject();
        cfg.disk.clear(); saveConfig(A, exeDir, cfg, &machine);
    }
    // Lecteur B : même discipline que A. Le cœur le gère depuis toujours
    // (Fdc::loadImage(path, 1), option --diskb du headless) ; seule la GUI
    // l'ignorait — or plusieurs jeux ne DÉMARRENT qu'avec leur disque 2 monté
    // (Lethal Xcess) et les jeux 2 disquettes réclament d'en changer.
    if (!reqMountB.empty()) {
        if (inOtherDrive(reqMountB, 0)) {
            resyncDisk(1);
        } else if (machine.fdc.loadImage(reqMountB, 1)) {
            if (!A.kiosk && !A.kioskLaunched) {
                cfg.diskb = reqMountB; remember(floppyB); saveConfig(A, exeDir, cfg, &machine);
            }
        } else {
            A.stateMsg = "Unreadable floppy image (B)"; A.stateMsgFrames = 120;
            resyncDisk(1);
        }
    }
    if (reqEjectB) {
        machine.fdc.eject(1);
        cfg.diskb.clear(); saveConfig(A, exeDir, cfg, &machine);
    }
    // Cart Library : branchement / éjection à chaud du port cartouche.
    // EtherNEC / NetUSBee occupent $FA0000-$FA3FFF : une cartouche (ou la cartouche
    // système du HD GEMDOS) montée par-dessus était MASQUÉE par la NE2000 — C:
    // disparaissait sans un mot, et au lancement suivant c'est le réseau qui était
    // refusé et ethernec=0 persisté. Symétrique exact d'etherApply/netUsbeeApply, qui
    // refusent le réseau quand le port cartouche est occupé.
    const bool netOnCartPort = machine.ne2000.enabled() || machine.isp1160.enabled();
    const char* netName = machine.netUsbeeEnabled() ? "NetUSBee" : "EtherNEC";
    if (!reqMountCart.empty() && netOnCartPort) {
        A.stateMsg = std::string("The cartridge needs the cartridge port free (") + netName
                   + " is on - Network page)";
        A.stateMsgFrames = 300;
        reqMountCart.clear();
    }
    if (!reqMountGemdos.empty() && netOnCartPort) {
        A.stateMsg = std::string("The GEMDOS drive needs the cartridge port free (") + netName
                   + " is on - Network page)";
        A.stateMsgFrames = 300;
        reqMountGemdos.clear();
    }
    if (!reqMountCart.empty()) {
        // VALIDER AVANT de libérer : loadCart échoue sur un fichier illisible ou de
        // plus de 128 Ko (un .img volumineux dans carts/ est banal). Démonter le HD
        // GEMDOS d'abord laissait alors la machine SANS cartouche ET SANS C:, avec
        // cfg.gemdos vidé — donc le disque dur perdu au prochain saveConfig, sans
        // message ni reset pour l'expliquer.
        if (machine.loadCart(reqMountCart)) {
            if (machine.gemdos.active()) {  // $FA0000 occupé par la cartouche système GEMDOS
                machine.gemdos.unmount();
                cfg.gemdos.clear();
            }
            cfg.cart = reqMountCart; remember(reqMountCart); saveConfig(A, exeDir, cfg, &machine);
            reqHardReset = true;       // le TOS sonde le port cartouche au boot
        } else {
            A.stateMsg = "Unreadable cartridge (max 128 KB)"; A.stateMsgFrames = 120;
        }
    }
    if (reqEjectCart) {
        machine.ejectCart();
        cfg.cart.clear(); saveConfig(A, exeDir, cfg, &machine);
        reqHardReset = true;           // relance sans la ROM $FA0000
    }
    // Disque dur (menu Machine → Disque dur) : GEMDOS HD et image ACSI. Chaque
    // opération force un hard reset — le TOS ne (re)sonde les disques qu'au boot.
    if (!reqMountGemdos.empty()) {
        // Même ordre que la cartouche : setDirectory échoue sur une simple faute de
        // frappe, et retirer la cartouche AVANT la sortait du bus SANS reset — un
        // programme qui tournait depuis $FA0000 partait alors dans le décor.
        std::string gemHost = A.resolvePath(reqMountGemdos);
        std::error_code ec;
        const bool zip = neost::archive::isZipArchiveName(gemHost) && !fs::is_directory(gemHost, ec);
        std::string error;
        if (zip) {
            std::string folder;
            if (neost::archive::unpackGemdosZip(gemHost, archiveCacheRoot(exeDir), folder, &error))
                gemHost = std::move(folder);
            else
                gemHost.clear();
        }
        const bool hadCart = !machine.bus.mountedCartPath().empty();
        if (!gemHost.empty() && machine.gemdos.setDirectory(gemHost)) {
            // setDirectory a DÉJÀ remplacé $FA0000 par la cartouche système (même
            // stockage) : appeler ejectCart ici viderait ce qu'on vient d'installer
            // et laisserait le vecteur trap #1 pointer sur un port dépeuplé. On se
            // contente donc d'oublier la cartouche utilisateur côté config.
            if (hadCart) cfg.cart.clear();
            cfg.gemdos = zip ? gemHost : reqMountGemdos;
            remember(gemdosSource);
            saveConfig(A, exeDir, cfg, &machine);
            if (zip) {
                A.stateMsg = "Mounted as GEMDOS: " + fs::path(reqMountGemdos).filename().string();
                A.stateMsgFrames = 180;
            }
            reqHardReset = true;
        } else {
            A.stateMsg = error.empty() ? "GEMDOS folder not found"
                                       : "Cannot mount " + fs::path(reqMountGemdos).filename().string() + ": " + error;
            A.stateMsgFrames = 300;
        }
    }
    if (reqEjectGemdos) {
        machine.gemdos.unmount();
        cfg.gemdos.clear(); saveConfig(A, exeDir, cfg, &machine);
        reqHardReset = true;
    }
    // Une image de disque dur ne se monte que sur UNE unité : ouverte deux fois en écriture
    // (ACSI et SCSI, deux ID SCSI, IDE maître et esclave), les deux unités écrivaient les
    // mêmes secteurs chacune de son côté et l'image finissait corrompue. `self` : chemin
    // déjà monté sur l'unité visée (le remontage de la même image reste permis).
    auto hdMountedElsewhere = [&](const std::string& path, const std::string& self) {
        auto same = [&](const std::string& other) {
            return !other.empty() && &other != &self && neost::hostfile::sameFile(path, other);
        };
        if (same(machine.fdc.acsiMountedPath(0)) || same(machine.fdc.acsiMountedPath(1))) return true;
        for (int id = 0; id < TtScsi::kInitiatorId; ++id)
            if (same(machine.bus.ttScsi.mountedPath(id))) return true;
        return same(machine.ide.mountedPath(0)) || same(machine.ide.mountedPath(1));
    };
    auto refuseBusy = [&] { A.stateMsg = "This image is already mounted on another unit"; A.stateMsgFrames = 180; };
    // Le lecteur de CD occupe un ID SCSI : y monter un disque le retirait sans rien dire et
    // laissait scsi_cd= dans neost.cfg, pour un ID désormais pris par le disque.
    auto scsiIdHoldsCd = [&](int id) {
        if (machine.bus.ttScsi.cdRomId() != id) return false;
        A.stateMsg = "This SCSI ID holds the CD-ROM drive: disconnect it first"; A.stateMsgFrames = 180;
        return true;
    };
    if (!reqMountAcsi.empty()) {
        if (hdMountedElsewhere(A.resolvePath(reqMountAcsi), machine.fdc.acsiMountedPath(0))) {
            refuseBusy();
        } else if (machine.fdc.replaceAcsiImage(A.resolvePath(reqMountAcsi))) {
            cfg.acsi = reqMountAcsi;
            remember(reqMountAcsi);
            saveConfig(A, exeDir, cfg, &machine);
            reqHardReset = true;
        } else {
            A.stateMsg = "Unreadable ACSI image"; A.stateMsgFrames = 120;
        }
    }
    if (reqEjectAcsi) {
        if (machine.fdc.unmountAcsi(0)) {
            cfg.acsi.clear(); saveConfig(A, exeDir, cfg, &machine);
            reqHardReset = true;
        } else {
            A.stateMsg = "Could not save ACSI image"; A.stateMsgFrames = 120;
        }
    }
    const bool scsiPort = machine.machineType() == MachineType::Tt || machineHasDmaScsi(machine.machineType());
    if (!F.reqMountScsi.empty() && scsiPort) {
        if (scsiIdHoldsCd(0)) {
        } else if (hdMountedElsewhere(A.resolvePath(F.reqMountScsi), machine.bus.ttScsi.mountedPath(0))) {
            refuseBusy();
        } else if (machine.bus.ttScsi.mount(A.resolvePath(F.reqMountScsi))) {
            cfg.scsi = F.reqMountScsi;
            remember(F.reqMountScsi);
            saveConfig(A, exeDir, cfg, &machine);
            reqHardReset = true;
        } else {
            A.stateMsg = "Unreadable SCSI image"; A.stateMsgFrames = 120;
        }
    }
    if (F.reqEjectScsi) {
        if (machine.bus.ttScsi.unmount(0)) {
            cfg.scsi.clear(); saveConfig(A, exeDir, cfg, &machine);
            reqHardReset = true;
        } else {
            A.stateMsg = "Could not save SCSI image"; A.stateMsgFrames = 120;
        }
    }
    for (int id = 1; id < TtScsi::kInitiatorId; ++id) {
        auto& want = F.reqMountScsiIds[size_t(id)];
        if (!want.empty() && scsiPort) {
            if (scsiIdHoldsCd(id)) {
            } else if (hdMountedElsewhere(A.resolvePath(want), machine.bus.ttScsi.mountedPath(id))) {
                refuseBusy();
            } else if (machine.bus.ttScsi.mount(A.resolvePath(want), id)) {
                cfg.scsiIds[size_t(id)] = want;
                remember(want);
                saveConfig(A, exeDir, cfg, &machine);
                reqHardReset = true;
            } else {
                A.stateMsg = "Unreadable SCSI image"; A.stateMsgFrames = 120;
            }
        }
        if (F.reqEjectScsiIds[size_t(id)]) {
            if (machine.bus.ttScsi.unmount(id)) {
                cfg.scsiIds[size_t(id)].clear(); saveConfig(A, exeDir, cfg, &machine);
                reqHardReset = true;
            } else {
                A.stateMsg = "Could not save SCSI image"; A.stateMsgFrames = 120;
            }
        }
    }
    // Falcon : unités IDE (le TOS ne les sonde qu'au démarrage → hard reset).
    for (int unit = 0; unit < 2; ++unit) {
        std::string& key = unit ? cfg.ide2 : cfg.ide;
        auto& want = F.reqMountIde[size_t(unit)];
        if (!want.empty() && machine.machineType() == MachineType::Falcon) {
            if (hdMountedElsewhere(A.resolvePath(want), machine.ide.mountedPath(unit))) {
                refuseBusy();
            } else if (machine.ide.mount(unit, A.resolvePath(want))) {
                key = want;
                remember(want);
                saveConfig(A, exeDir, cfg, &machine);
                reqHardReset = true;
            } else {
                A.stateMsg = "Unreadable IDE image"; A.stateMsgFrames = 120;
            }
        }
        // Ordre des octets imposé (ide_order=) : aussitôt sur l'unité montée, qui est alors
        // redémarrée comme un montage (le TOS ne lit la table qu'au démarrage).
        if (auto& order = F.reqIdeOrder[size_t(unit)]; !order.empty()) {
            (unit ? cfg.ide2Order : cfg.ideOrder) = order;
            machine.ide.setByteOrder(unit, ideByteOrder(order));
            std::fprintf(stderr, "[disk] IDE %s byte order: %s\n", unit ? "slave" : "master", order.c_str());
            saveConfig(A, exeDir, cfg, &machine);
            if (machine.ide.present(unit)) reqHardReset = true;
            order.clear();
        }
        if (F.reqEjectIde[size_t(unit)]) {
            if (machine.ide.unmount(unit)) {
                key.clear(); saveConfig(A, exeDir, cfg, &machine);
                reqHardReset = true;
            } else {
                A.stateMsg = "Could not save IDE image"; A.stateMsgFrames = 120;
            }
        }
    }
    // Lecteurs de CD-ROM (page Hard disks) : ATAPI sur une unité IDE du Falcon, SCSI sur le
    // 5380 du TT et du Falcon. Brancher ou débrancher = hard reset, comme un disque (le
    // système ne sonde le bus qu'au démarrage) ; un disque se change à chaud, l'invité voit
    // l'unit attention. Clés ide_cd=, ide2_cd=, scsi_cd= (AppConfig).
    auto cdMsg = [&](const char* text) { A.stateMsg = text; A.stateMsgFrames = 180; };
    // Changer de disque : `iso` vide = éjecter. Faux si l'invité a verrouillé le tiroir
    // (PREVENT ALLOW MEDIUM REMOVAL) et que `force` est faux, ou si l'ISO est refusée.
    auto cdChange = [&](const CdRequest& r, std::string& key, const auto& change, const CdRom& cd) {
        if (!r.insert.empty()) {
            if (cd.hasImage() && cd.removalPrevented())
                cdMsg("Disc locked by the Atari: eject it first");
            else if (change(A.resolvePath(r.insert), false)) {
                key = r.insert; remember(r.insert); saveConfig(A, exeDir, cfg, &machine);
                std::fprintf(stderr, "[disk] CD-ROM disc inserted: %s\n", r.insert.c_str());
            } else cdMsg("Unreadable disc image (.iso of 2048-byte blocks, or .cue sheet)");
        }
        if (r.eject) {
            if (change(std::string(), r.force)) {
                key.clear(); saveConfig(A, exeDir, cfg, &machine);
                std::fprintf(stderr, "[disk] CD-ROM disc ejected%s\n", r.force ? " (forced)" : "");
            } else cdMsg("Disc locked by the Atari: Force eject removes it anyway");
        }
    };
    for (int unit = 0; unit < 2 && machine.machineType() == MachineType::Falcon; ++unit) {
        CdRequest& r = F.reqIdeCd[size_t(unit)];
        if (r.drive == -1 && machine.ide.isCdRom(unit)) {
            if (machine.ide.unmount(unit)) {
                cfg.ideCd[size_t(unit)] = false; cfg.ideCdIso[size_t(unit)].clear();
                saveConfig(A, exeDir, cfg, &machine);
                std::fprintf(stderr, "[disk] IDE %s: CD-ROM drive disconnected\n", unit ? "slave" : "master");
                reqHardReset = true;
            }
        } else if (r.drive >= 0 && !machine.ide.isCdRom(unit)) {
            // Le lecteur prend la place du disque de l'unité.
            const auto iso = r.insert.empty() ? std::string() : A.resolvePath(r.insert);
            if (machine.connectIdeCdRom(unit, iso)) {
                cfg.ideCd[size_t(unit)] = true; cfg.ideCdIso[size_t(unit)] = r.insert;
                (unit ? cfg.ide2 : cfg.ide).clear();
                remember(r.insert);
                r.insert.clear();
                saveConfig(A, exeDir, cfg, &machine);
                std::fprintf(stderr, "[disk] IDE %s: ATAPI CD-ROM drive connected\n", unit ? "slave" : "master");
                reqHardReset = true;
            } else cdMsg(iso.empty() ? "Could not save IDE image" : "Unreadable disc image (.iso or .cue)");
        }
        if (machine.ide.isCdRom(unit))
            cdChange(r, cfg.ideCdIso[size_t(unit)],
                     [&](const std::string& iso, bool force) { return machine.changeIdeCdRom(unit, iso, force); },
                     machine.ide.cdRom(unit));
        r = {};
    }
    if (machine.machineType() == MachineType::Tt || machineHasDmaScsi(machine.machineType())) {
        CdRequest& r = F.reqScsiCd;
        auto& scsi = machine.bus.ttScsi;
        if (r.drive == -1 && scsi.cdRomId() >= 0) {
            machine.disconnectScsiCdRom();
            cfg.scsiCdId = -1; cfg.scsiCdIso.clear();
            saveConfig(A, exeDir, cfg, &machine);
            std::fprintf(stderr, "[disk] SCSI CD-ROM drive disconnected\n");
            reqHardReset = true;
        } else if (r.drive >= 0 && r.drive != scsi.cdRomId()) {
            // Un ID qui porte un disque reste au disque : le lecteur ne l'éjecte pas.
            if (!scsi.mountedPath(r.drive).empty()) {
                r.insert.clear();
                cdMsg("This SCSI ID holds a hard disk: eject it first");
            } else if (!r.insert.empty()) {
                if (machine.connectScsiCdRom(r.drive, A.resolvePath(r.insert))) {
                    cfg.scsiCdId = r.drive;
                    cfg.scsiCdIso = r.insert;
                    remember(r.insert);
                    r.insert.clear();
                    saveConfig(A, exeDir, cfg, &machine);
                    std::fprintf(stderr, "[disk] SCSI ID %d: CD-ROM drive connected\n", r.drive);
                    reqHardReset = true;
                } else {
                    r.insert.clear();
                    cdMsg("Unreadable disc image (.iso or .cue)");
                }
            } else {
                const std::string iso = scsi.cdRomId() >= 0 ? scsi.cdRom().path() : std::string();
                if (scsi.cdRomId() >= 0) machine.disconnectScsiCdRom();
                if (machine.connectScsiCdRom(r.drive, iso) || machine.connectScsiCdRom(r.drive, std::string())) {
                    cfg.scsiCdId = r.drive;
                    if (scsi.cdRom().path().empty()) cfg.scsiCdIso.clear();
                    saveConfig(A, exeDir, cfg, &machine);
                    std::fprintf(stderr, "[disk] SCSI ID %d: CD-ROM drive connected\n", r.drive);
                    reqHardReset = true;
                }
            }
        }
        if (scsi.cdRomId() >= 0)
            cdChange(r, cfg.scsiCdIso,
                     [&](const std::string& iso, bool force) { return machine.changeScsiCdRom(iso, force); },
                     scsi.cdRom());
        r = {};
    }
    // Son des lecteurs (cd_audio=) : configuration de l'hôte, appliquée à chaud.
    if (!F.reqCdAudio.empty()) {
        cfg.cdAudio = F.reqCdAudio;
        machine.setCdAudioRoute(Machine::cdAudioRouteNamed(cfg.cdAudio));
        saveConfig(A, exeDir, cfg, &machine);
        std::fprintf(stderr, "[audio] CD drive audio: %s\n", cfg.cdAudio.c_str());
        F.reqCdAudio.clear();
    }
}


// Requêtes : moniteur, rebuild, resets (en fin de tour, hors rendu ImGui).
static void applyRequests(App& A, Frame& F) {
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    const std::string& exeDir = A.exeDir;
    bool& reqReset = F.reqReset;
    bool& reqHardReset = F.reqHardReset;
    bool& reqRebuild = F.reqRebuild;
    int& reqMonitor = F.reqMonitor;
    // Changement de moniteur (couleur/mono) → hard reset pour que TOS
    // re-détecte la résolution au boot.
    if (reqMonitor >= 0 && (reqMonitor == 1) != machine.mfp.colorMonitor()) {
        machine.mfp.setColorMonitor(reqMonitor == 1);
        machine.reset();
        cfg.mono = (reqMonitor == 0);   // mémorise le mode
        saveConfig(A, exeDir, cfg, &machine);
    }
    // Moniteur du Falcon (straps M1:M0 de $FF8006, relus par TOS au démarrage) : même
    // discipline que le couleur/mono ci-dessus.
    if (!F.reqFalconMonitor.empty() && machine.machineType() == MachineType::Falcon) {
        const bool mono = F.reqFalconMonitor == "mono";
        cfg.mono = mono;
        if (!mono) cfg.falconMonitor = F.reqFalconMonitor;
        machine.mfp.setColorMonitor(!mono);
        A.hardwareOptionsApply();
        machine.reset();
        saveConfig(A, exeDir, cfg, &machine);
    }
    // Résolution de démarrage du Falcon (page Screen) : le mot va dans la NVRAM, comme
    // « Set Video » sur la vraie machine, puis reset pour que TOS le pose ; la NVRAM est
    // sauvée dans falcon_nvram= par saveConfig.
    if (F.reqFalconBootMode >= 0 && machine.machineType() == MachineType::Falcon) {
        machine.bus.falconNvram().setBootVideoMode(uint16_t(F.reqFalconBootMode));
        machine.reset();
        saveConfig(A, exeDir, cfg, &machine);
        std::fprintf(stderr, "[video] Falcon boot mode %04X written to NVRAM, machine reset\n",
                     unsigned(F.reqFalconBootMode));
    }
    F.reqFalconBootMode = -1;
    // Modèle choisi dans la barre d'outils : la configuration entière du modèle (RAM,
    // RAM rapide, processeur du Falcon, moniteur livré, TOS assorti), puis le même
    // rebuild que le bouton Apply de la page Machine.
    // Workstation en marche : la question d'abord (arrêt propre, extinction, annulation) ;
    // après l'arrêt ou l'extinction, le modèle retenu revient ici sans la reposer.
    if (F.reqMachinePreset < 0 && A.ws.resumePreset >= 0) F.reqMachinePreset = std::exchange(A.ws.resumePreset, -1);
    else if (F.reqMachinePreset >= 0 && workstationHoldModelChange(A, F.reqMachinePreset)) F.reqMachinePreset = -1;
    if (F.reqMachinePreset >= 0) {
        std::size_t n = 0;
        const neost::MachinePreset* all = neost::machinePresets(n);
        if (std::size_t(F.reqMachinePreset) < n) {
            const neost::MachinePreset& p = all[F.reqMachinePreset];
            if (neost::isWorkstationPreset(p)) {
                F.reqMachinePreset = -1;
                A.openWorkstationPreset(p);
            }
        }
        if (F.reqMachinePreset >= 0 && std::size_t(F.reqMachinePreset) < n) {
            const neost::MachinePreset& p = all[F.reqMachinePreset];
            std::string rom = F.presetRom;
            const int language = currentLanguage(machine);      // le nouveau modèle garde la langue du précédent
            if (rom.empty() || !romLoadable(rom, p.machine))
                rom = pickRomForPreset(F.cfgUi ? F.cfgUi->romsDir : std::string("roms"), resolveData(cfg.rom, exeDir), p,
                                       F.cfgUi ? F.cfgUi->userRomsDir : std::string(), language);
            if (rom.empty()) {
                A.stateMsg = std::string("No TOS for the ") + p.label + " in roms/ or your roms folder"
                           + (p.emuTosOnly ? " (needs EmuTOS 512 KB)" : "");
                std::fprintf(stderr, "[main] model %s: no TOS in roms/ nor in the user roms folder\n", p.id);
                A.stateMsgFrames = 300;
            } else if (const bool fromWorkstation = bool(A.workstationLock); A.leaveWorkstationPreset()) {
                if (fromWorkstation) F.reqPeripherals = true;
                cfg.machine = machineName(p.machine);
                cfg.mem = p.mem;
                cfg.ttRamMiB = p.fastRamMiB;
                cfg.falconCpu = falconCpuName(p.falconCpu);
                cfg.falconCpuMhz = p.falconMhz;
                cfg.fpu = p.fpu;                       // support de FPU tel que livré
                cfg.fpuModel = p.fpuModel;
                cfg.mono = p.monitor == neost::PresetMonitor::Mono;
                if (const char* fm = neost::presetFalconMonitorId(p.monitor)) cfg.falconMonitor = fm;
                cfg.rom = rom;
                saveConfig(A, exeDir, cfg, &machine);
                F.reqRebuild = true;
                if (p.machine == MachineType::Falcon && p.falconBootMode) F.presetBootMode = p.falconBootMode;
                if (neost::TosInfo t; neost::readTosInfo(rom, t) && neost::keyboardInNvram(t, p.machine))
                    F.presetLanguage = language;
                if (F.cfgUi) F.cfgUi->pendInit = false;   // la page Machine se recale
                A.stateMsg = std::string(p.label) + " - " + fs::path(rom).filename().string();
                A.stateMsgFrames = 240;
                std::fprintf(stderr, "[main] model %s: %s, %s, %s\n", p.id, cfg.machine.c_str(),
                             cfg.mem.c_str(), fs::path(rom).filename().string().c_str());
            }
        }
    }
    F.reqMachinePreset = -1;
    // Langue choisie : une autre image de ROM (même reconstruction que la page Machine), ou la NVRAM quand le TOS en
    // service les contient toutes.
    if (F.reqLanguage >= 0 && A.workstationPreset.empty()) {
        const LanguageMenu& menu = languageMenu(A);
        if (std::size_t(F.reqLanguage) < menu.choices.size()) {
            const neost::LanguageChoice c = menu.choices[std::size_t(F.reqLanguage)];
            const std::string rom = menu.paths[std::size_t(F.reqLanguage)];
            std::error_code ec;
            const bool sameImage = fs::equivalent(rom, resolveData(cfg.rom, exeDir), ec);
            if (!sameImage) {
                cfg.rom = rom;
                F.reqRebuild = true;
                if (F.cfgUi) F.cfgUi->pendInit = false;         // la page Machine se recale
            }
            if (c.nvram) F.presetLanguage = c.country;
            else if (sameImage) F.reqReset = true;
            saveConfig(A, exeDir, cfg, &machine);
            A.stateMsg = std::string(neost::languageName(c.country)) + " - " + fs::path(rom).filename().string();
            A.stateMsgFrames = 240;
            std::fprintf(stderr, "[main] language %s: %s\n", neost::languageCode(c.country), fs::path(rom).filename().string().c_str());
        }
    }
    F.reqLanguage = -1;
    // Application des requêtes (en fin de boucle, hors rendu ImGui) :
    if (reqRebuild)   A.applyConfig();       // modèle/RAM/cœur/ROM → reconfig à chaud
    // Résolution du modèle choisi (Falcon) : la reconstruction à froid vient de remettre la
    // NVRAM d'usine (Bus::resetFalconIo) ; le mot vidéo du modèle y est écrit, puis un reset
    // à chaud, qui la garde, le fait prendre par TOS.
    if (F.presetBootMode >= 0 && machine.machineType() == MachineType::Falcon) {
        machine.bus.falconNvram().setBootVideoMode(uint16_t(F.presetBootMode));
        machine.reset();
        saveConfig(A, exeDir, cfg, &machine);
        std::fprintf(stderr, "[video] model boot mode %04X written to NVRAM\n", unsigned(F.presetBootMode));
    }
    F.presetBootMode = -1;
    // Langue de TOS 4 : dans la NVRAM, pour la même raison que le mode vidéo ci-dessus.
    if (F.presetLanguage >= 0 && storeNvramLanguage(machine, F.presetLanguage)) {
        machine.reset();
        saveConfig(A, exeDir, cfg, &machine);
        std::fprintf(stderr, "[main] language %s written to NVRAM\n", neost::languageCode(F.presetLanguage));
    }
    F.presetLanguage = -1;
    // Clavier de l'hôte : TOS 4 annonce le sien au cours du démarrage.
    neost::stkeys::followTos(machine.bus);
    // Profil chargé : réseau, clé et ports APRÈS le rebuild, qui vient de poser la
    // cartouche et les disques durs du profil (cf. App::applyPeripherals). Persisté
    // ensuite : un refus (cartouche contre réseau…) a pu remettre un réglage à faux.
    if (F.reqPeripherals) {
        A.applyPeripherals();
        saveConfig(A, exeDir, cfg, &machine);
    }
    // Reset EXPLICITE (menu, barre, fenêtre CPU, borne) : seul moment où l'auto-plug
    // retire ce qu'il avait posé et que la disquette de A ne désigne plus — c'est là
    // qu'on change de programme. Fait AVANT le reset, pour que la machine reparte
    // avec ses vraies clés.
    if (reqReset || F.userHardReset) {
        bool dongleChanged = false;
        autoDongleSync(A, machine, cfg, machine.fdc.mountedPath(0), true, dongleChanged);
        if (dongleChanged) saveConfig(A, exeDir, cfg, &machine);
    }
    // Mise sous tension : le wakestate redevient celui de la configuration (un état repris
    // avait pu en imposer un autre pour la session).
    if (std::exchange(A.ws.restartReq, false)) reqHardReset = true;   // « Start again » de la Workstation éteinte
    if (reqHardReset) {
        // Les instantanés pris sous le wakestate repris seraient refusés (« State refused ») et
        // bloqueraient le retour arrière : vidés comme à l'adoption (loadAdoptingWakeState).
        const int ws = neost::appconfig::effectiveWakeState(A.cfg, glue::envWakeState());
        if (machineHasWakeState(machine.machineType()) && machine.shifter.wakestate() != ws) A.rewind.clear();
        machine.shifter.setWakeState(ws);
        machine.hardReset();               // power-cycle (RAM effacée, boot à froid)
    }
    if (reqReset)     machine.reset();     // reset « doux » (RAM conservée)
    if ((reqHardReset || reqReset) && A.workstationLock) A.workstationBootBegin();   // FreeMiNT redémarre
    // Pas de BREAK différé (page Clavier de la borne) vers une machine qui redémarre.
    if (reqHardReset || reqReset || reqRebuild || reqMonitor >= 0) A.cancelKioskInject();
}

// Présentation : diagnostic NEOST_WBAND_DIAG (bandes horizontales).
static void diagWideBands(App& A) {
    GLFWwindow* const window = A.window;
    // NEOST_WBAND_DIAG=1 : traque, dans l'image RÉELLEMENT AFFICHÉE, les bandes
    // horizontales qui tranchent sur leurs deux voisines. On ne relit qu'une BANDE
    // VERTICALE ÉTROITE (une bande pleine largeur la traverse forcément) : le coût
    // reste négligeable là où relire toute la fenêtre coûterait 15 Mo par trame.
    // Seules les APPARITIONS sont signalées, pour que les lignes légitimement
    // contrastées (séparateurs du bandeau de jeu) ne noient pas le diagnostic.
    // ⚠ À utiliser CRT ÉTEINT : les scanlines font trancher une ligne sur deux.
    { static const bool dz = std::getenv("NEOST_WBAND_DIAG") != nullptr;
      if (dz) {
        int ww = 0, wh = 0;
        glfwGetFramebufferSize(window, &ww, &wh);
        const int sw = 16;
        if (ww > sw && wh > 4) {
            static std::vector<unsigned char> strip;
            strip.resize(size_t(sw) * wh * 3);
            glPixelStorei(GL_PACK_ALIGNMENT, 1);
            glReadPixels(ww / 2 - sw / 2, 0, sw, wh, GL_RGB, GL_UNSIGNED_BYTE, strip.data());
            static std::vector<uint8_t> prevOdd;
            if ((int)prevOdd.size() != wh) prevOdd.assign(wh, 0);
            auto rowAt = [&](int y) { return strip.data() + size_t(y) * sw * 3; };
            for (int y = 1; y < wh - 1; ++y) {
                const unsigned char* c = rowAt(y);
                const unsigned char* u = rowAt(y - 1);
                const unsigned char* d = rowAt(y + 1);
                int du = 0, dd = 0;
                for (int x = 0; x < sw; ++x) {
                    const int i = x * 3;
                    if (c[i] != u[i] || c[i+1] != u[i+1] || c[i+2] != u[i+2]) ++du;
                    if (c[i] != d[i] || c[i+1] != d[i+1] || c[i+2] != d[i+2]) ++dd;
                }
                const bool odd = (du > sw * 3 / 4) && (dd > sw * 3 / 4);
                if (odd && !prevOdd[y])
                    std::fprintf(stderr, "[wband] f=%ld y=%d (sur %d) rvb=%02X%02X%02X\n",
                                 A.emuFrame, y, wh, c[0], c[1], c[2]);
                prevOdd[y] = odd ? 1 : 0;
            }
        }
      } }
}

// Présentation : capture de la fenêtre composée (--shot-window).
static void captureWindow(App& A) {
    GLFWwindow* const window = A.window;
    // Harnais « lit » : part des pixels non noirs de l'image composée (un plein écran ou
    // une borne restés noirs, cf. le rappel de lueur de la carte de chaleur).
    if (!A.litProbeTag.empty()) {
        int ww = 0, wh = 0;
        glfwGetFramebufferSize(window, &ww, &wh);
        long lit = 0, total = 0;
        if (ww > 0 && wh > 0) {
            std::vector<unsigned char> buf(size_t(ww) * wh * 3);
            glPixelStorei(GL_PACK_ALIGNMENT, 1);
            glReadPixels(0, 0, ww, wh, GL_RGB, GL_UNSIGNED_BYTE, buf.data());
            for (size_t i = 0; i + 2 < buf.size(); i += 3 * 7, ++total)
                lit += (buf[i] > 24 || buf[i + 1] > 24 || buf[i + 2] > 24) ? 1 : 0;
        }
        std::fprintf(stderr, "[heatmap] lit %s: %ld/%ld fullscreen=%d kiosk=%d size=%dx%d\n", A.litProbeTag.c_str(),
                     lit, total, A.fullscreen ? 1 : 0, A.kiosk ? 1 : 0, ww, wh);
        A.litProbeTag.clear();
    }
    // Capture de la FENÊTRE (cf. App::shotWinPrefix) — AVANT le swap, donc sur
    // l'image réellement composée : échelle, filtrage et passe CRT compris.
    if (!A.shotWinPrefix.empty() && A.shotWinDone < A.shotWinMax
        && A.emuFrame >= A.shotWinFrom) {
        int ww = 0, wh = 0;
        glfwGetFramebufferSize(window, &ww, &wh);
        if (ww > 0 && wh > 0) {
            std::vector<unsigned char> buf(size_t(ww) * wh * 3);
            glPixelStorei(GL_PACK_ALIGNMENT, 1);
            glReadPixels(0, 0, ww, wh, GL_RGB, GL_UNSIGNED_BYTE, buf.data());
            char suffix[24];
            std::snprintf(suffix, sizeof suffix, "%05d.ppm", A.shotWinDone);
            const std::string path = A.shotWinPrefix + suffix;
            std::FILE* f = std::fopen(path.c_str(), "wb");
            bool ok = f != nullptr;
            if (f) {
                ok = std::fprintf(f, "P6\n%d %d\n255\n", ww, wh) > 0;
                // glReadPixels rend l'origine EN BAS : on réécrit ligne par ligne
                // de haut en bas pour une PPM lisible par les outils du dépôt.
                const size_t stride = size_t(ww) * 3;
                for (int y = wh - 1; y >= 0 && ok; --y)
                    ok = std::fwrite(buf.data() + size_t(y) * stride, 1, stride, f) == stride;
                if (std::fclose(f) != 0) ok = false;
            }
            if (!ok) {
                A.captureFailed = true;
                std::fprintf(stderr, "[main] FAILED window shot %s (%dx%d)\n", path.c_str(), ww, wh);
            }
            ++A.shotWinDone;
        }
    }
}

// Résolution de 1 ms du minuteur de Windows, tant que la boucle tourne. Par défaut Windows réveille un thread
// endormi par pas d'environ 15,6 ms : sleepUntilNextFrame rentrait trop tard et une image sur deux sautait, environ
// 30 images par seconde au lieu de 50 (issue n° 48). MidiOutHost fait la même demande pour ses sorties ; les demandes
// s'additionnent, chacune rend la sienne.
struct TimerResolution {
#if defined(_WIN32)
    const bool raised = ::timeBeginPeriod(1) == TIMERR_NOERROR;
    TimerResolution() = default;
    ~TimerResolution() { if (raised) ::timeEndPeriod(1); }
    TimerResolution(const TimerResolution&) = delete;
    TimerResolution& operator=(const TimerResolution&) = delete;
#endif
};

// Présentation : sommeil jusqu'à l'échéance de la prochaine trame émulée.
static void sleepUntilNextFrame(App& A) {
    using clock = std::chrono::steady_clock;
    auto& emuNext = A.emuNext;
    // Dort jusqu'à l'échéance de la prochaine trame émulée (posée par la boucle
    // de rattrapage ci-dessus). En retard → pas de sommeil, le rattrapage du
    // prochain tour exécutera les trames dues. Le sommeil est plafonné à une
    // trame : on garde le GUI réactif même si l'horloge dérive.
    const auto now = clock::now();
    if (now < emuNext) {
        auto wake = emuNext;
        const auto cap = now + std::chrono::milliseconds(20);
        if (wake > cap) wake = cap;
        std::this_thread::sleep_until(wake);
    }
}

// Un tour = entrées hôte → trames émulées dues → dessin → requêtes → présentation.
// Chaque phase est une fonction ci-dessus ; l'ordre des appels EST celui de
// l'ancienne boucle d'un seul tenant.
void appLoop(App& A) {
    [[maybe_unused]] const TimerResolution timerResolution;
    GLFWwindow* const window = A.window;
    using FocusClock = std::chrono::steady_clock;
    auto focusDeadline = FocusClock::time_point::max();
    while (!glfwWindowShouldClose(window) || !A.confirmTrackLoss(true, true)) {
        Frame F;                               // état du tour (cf. struct Frame)
        glfwPollEvents();                      // les transitions de boutons → onMouseButton

        // Un changement de moniteur peut faire perdre brièvement le clavier.
        // Après la livraison des événements, confirmer la perte avant de sortir.
        if (!A.fullscreen || A.kiosk || hostWindowFocused(window)) {
            focusDeadline = FocusClock::time_point::max();
        } else if (focusDeadline == FocusClock::time_point::max()) {
            focusDeadline = FocusClock::now() + std::chrono::milliseconds(300);
        } else if (FocusClock::now() >= focusDeadline) {
            A.fullscreenToggleReq = true;
            std::fprintf(stderr, "[display] full screen left: another window took the keyboard\n");
        }
        applyHostRequests(A);
        feedMouse(A);
        pollHotkeys(A);
        feedJoysticks(A);
        finishInputs(A);

        runDueFrames(A);
        handleQuickState(A);

        beginDraw(A, F);
        prepareConfigUi(A, F);
        pollMidiDevices(A, F);                 // tous les modes (bureau, plein écran, borne)
        if (std::exchange(A.themeDirty, false)) theme::apply(A.cfg.uiAccent, A.cfg.uiScale);   // jamais en pleine trame
        applyPendingLayout(A);                 // disposition choisie : entre deux trames (gui/Panels)
        ImGui_ImplOpenGL2_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        // Tab appartient à l'Atari tant qu'aucun champ n'est en saisie : ImGui en ferait
        // un saut vers le premier champ de la fenêtre au premier plan (Watch, débogueur,
        // inspecteur, configuration…) qui garderait ensuite le clavier, touches ordinaires
        // et texte compris. Un champ ne prend le clavier que cliqué ; en saisie, Tab passe
        // toujours au champ suivant. Trouvé par le parcours watch-keyboard (2026-12-18).
        if (!ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Tab, true)) ImGui::NavMoveRequestCancel();
        if (!A.kiosk && !A.fullscreen) {
            drawDesktopChrome(A, F);                               // plein écran : aucun chrome ImGui
            restoreFrontTabs(A);                                   // onglets d'avant le plein écran
        }

        // KIOSK : aucun chrome dessiné, mais on garde le nœud d'ancrage VIVANT
        // (KeepAliveOnly ne soumet rien de visible). Sans ça, un aller-retour
        // GUI → kiosk → GUI rendrait toutes les fenêtres flottantes.
        if (A.kiosk || A.fullscreen) renderDockSpace(A, false);

        // --- Kiosk : menu in-game (START manette ou Ctrl+Alt+F9), jeu en PAUSE ------------
        // Modèle « vraie machine » : (A) INSÈRE la disquette choisie SANS jamais
        // rebooter (le jeu en cours continue) ; (X) REDÉMARRE la machine (bouton
        // reset) → reboot sur la disquette insérée ; (Y) quitte avec confirmation.
        if (A.kiosk) runKioskMenu(A, F);

        drawOverlays(A, F);
        drawWorkstationHelp(A);
        drawWorkstationSession(A);
        // Carte de chaleur : attachée seulement si sa fenêtre vient d'être dessinée —
        // ici, quel que soit le mode (bureau, borne, plein écran), on constate le
        // contraire et on la détache.
        heatMapWindowSync(A);

        renderImGui(A, F);

        handleNextDisk(A, F);
        offerKeyboardJoystick(A);
        // Plein écran du bureau : la fenêtre couvre l'écran au-dessus des autres
        // (GLFW_AUTO_ICONIFY coupé), même quand une autre application, ou une autre
        // instance de NeoST, a pris le clavier. Alt+Entrée partait alors à celle-là, et
        // celle qu'on voyait ne sortait plus du plein écran. Perdre le focus la rend à
        // sa fenêtre : ce qu'on voit est toujours ce qui reçoit les touches.
        {
            const bool focused = hostWindowFocused(window);
            if (focused != A.hadFocus && neost::log::verbose())
                std::fprintf(stderr, "[display] keyboard focus %s%s\n", focused ? "gained" : "lost",
                             A.fullscreen ? " (full screen)" : "");
            A.hadFocus = focused;
        }
        handleOpenFile(A, F);
        if (!A.kiosk) {
            const std::string boot = pollPaintFile(A);
            if (!boot.empty()) {
                if (A.dbgPaused) toggleDesktopPause(A);
                F.cfgUi->reqStartFloppy = boot;
            }
        }
        // Hors du rendu ImGui : le sélecteur de fichiers est modal, et l'ouverture refait la machine.
        if (const auto* preset = neost::findMachinePreset(std::exchange(A.workstationChooseReq, std::string())))
            A.chooseExistingWorkstation(*preset);
        A.pollWorkstationInstall();
        handleCodeWheelFile(A);
        handleDrops(A, F);
        consumeStartRequest(A, F);
        consumeMediaRequests(A, F);
        applyRequests(A, F);
        diagWideBands(A);
        captureWindow(A);
        glfwSwapBuffers(window);

        sleepUntilNextFrame(A);
    }
}

void appShutdown(App& A) {
    if (A.recorder.recording()) toggleRecording(A);
    Machine& machine = *A.machine;
    Config& cfg = A.cfg;
    const std::string& exeDir = A.exeDir;
    GLFWwindow* const window = A.window;
    Mt32Synth& mt32 = *A.mt32;
    Audio& audio = *A.audio;
    // Mémorise le dernier ROM, la disquette/cartouche montée et le moniteur.
    // (En mode harnais, saveConfig est gelé centralement — cf. A.harnessRun.)
    cfg.disk = machine.fdc.mountedPath();
    cfg.diskb = machine.fdc.mountedPath(1);   // le lecteur B se resynchronise comme le A
    cfg.cart = machine.bus.mountedCartPath();
    cfg.mono = !machine.mfp.colorMonitor();
    cfg.showHex = A.showHex; cfg.showCpu = A.showCpu; cfg.showBitmap = A.showBitmap; cfg.showChips = A.showChips;
    cfg.showPaint = A.showPaint; cfg.paintZoom = A.paintZoom; cfg.paintGrid = A.paintGrid;
    cfg.showHeat = A.showHeat; cfg.heatOpts = A.heatOpts;
    cfg.showWatch = A.showWatch; cfg.watches = A.watches.toConfig();
    cfg.showJoy = A.showJoy; cfg.showCfg = A.showCfg; cfg.showFloppy = A.showFloppy;
    cfg.showKbd = A.showKbd;
    cfg.showPrinter = A.showPrinter; cfg.printerFx80 = A.printerOn; cfg.printerModel = A.printerModel;
    // La feuille en cours est éjectée : une impression non terminée par un saut de page
    // serait perdue à la fermeture.
    machine.setPrinterPages(std::string());
    saveConfig(A, exeDir, cfg, &machine);
    // Carte de chaleur : détachée et ses textures libérées tant que GL est vivant.
    heatMapWindowShutdown(A);
    shutdownCodeWheel();

    // Écrit imgui.ini avant l'arrêt → garantit la sauvegarde de la taille de fenêtre
    // (et des positions de sous-fenêtres) même si rien d'autre n'a marqué les réglages.
    // Pas en harnais : même règle que saveConfig, un run de test ne laisse rien.
    if (!A.harnessRun && ImGui::GetIO().IniFilename)
        ImGui::SaveIniSettingsToDisk(ImGui::GetIO().IniFilename);
    ImGui_ImplOpenGL2_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    // Arrêt : plus aucun octet MIDI vers des objets en cours de destruction (sink → midiOut/mt32/gm).
    machine.midi.setMidiSinkTimed({});
    machine.fdc.setSoundSink({});
    A.drive->shutdown();
#ifdef NEOST_WITH_NET
    // Anneau MIDI : la source MIDI IN pointe sur lui ; bilan au journal (le seul
    // témoin hors de la page MIDI de ce qui a traversé l'anneau).
    if (A.midiRing) {
        machine.midi.setRxSource({});
        const MidiRing::Stats& st = A.midiRing->stats();
        std::fprintf(stderr, "[midi-ring] closed: %llu datagrams in, %llu lost, %llu foreign, "
                     "%llu malformed\n", (unsigned long long)st.accepted, (unsigned long long)st.lost,
                     (unsigned long long)st.foreign, (unsigned long long)st.malformed);
        A.midiRing.reset();
    }
#endif
    audio.setMt32(nullptr);
    audio.setGm(nullptr);
    mt32.close();
    A.gm->close();
    glfwDestroyWindow(window);
    glfwTerminate();
}
