// =============================================================================
//  main_web.cpp — Frontend WebAssembly de NeoST (Emscripten + GLFW3 + WebGL).
//
//  Même principe que main.cpp (GUI natif) mais adapté au navigateur :
//    - le cœur (neost_core / Machine) est STRICTEMENT identique ;
//    - la sortie vidéo passe par un shader WebGL (GLES2) au lieu de l'OpenGL
//      immédiat (glBegin/glEnd) et du format BGRA, non supportés par WebGL ;
//    - la boucle est pilotée par emscripten_set_main_loop (requestAnimationFrame)
//      au lieu d'un sleep, car le navigateur cadence lui-même les trames.
//
//  ROM, disquettes, banque MIDI et bruits du lecteur sont des fichiers servis à côté
//  de la page (wasm/data/, manifeste injecté dans index.html, cf. CMakeLists.txt et
//  tools/stage_web_data.py) : la page les télécharge à la demande et les écrit dans le
//  FS virtuel aux mêmes chemins (/roms, /disks) avant de les confier au cœur. Des fonctions C
//  exportées (neost_reset, neost_set_mono, neost_mount_disk) permettent à la
//  page HTML (shell) de piloter la machine.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/Pacing.hpp"
#include <GLFW/glfw3.h>

#include "gui/StKeys.hpp"
#include <GLES2/gl2.h>
#include <emscripten.h>
#include <emscripten/html5.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <functional>
#include <utility>
#include <string>
#include <vector>

#include "audio/GmSynth.hpp"
#include "core/AudioMix.hpp"
#include "core/Framing.hpp"
#include "core/Machine.hpp"
#include "core/MachinePresets.hpp"
#include "core/Rewind.hpp"
#include "io/DongleTable.hpp"
#include "io/IkbdHeld.hpp"
#include "io/JoystickInput.hpp"
#include "util/MouseScale.hpp"
#include "util/TouchHold.hpp"
#include "WorkstationBoot.hpp"

namespace {

Machine* g_machine = nullptr;            // carte mère (allouée dans main)
std::string g_autoStartProgram;           // configuration du prochain démarrage à froid
// Retour arrière, éteint par défaut comme sur le bureau. Budget réduit : l'anneau vit
// dans le tas WebAssembly, qui ne rend jamais la mémoire au navigateur.
Rewind g_rewind;
constexpr std::size_t kWebRewindBudget = 32u << 20;
std::string g_bootRom;   // ROM de démarrage, pour le menu ROM de la page (neost_boot_rom)
const neost::MachinePreset* g_workstation = nullptr;
constexpr const char* kOceanProfile = "ws-ocean";
constexpr const char* kWorkstationImage = "/workstation.img";
constexpr const char* kGmBank = "/roms/gm/TimGM6mb.sf2";   // banque GM, téléchargée au premier octet MIDI
MachineType g_reqMachine = MachineType::St;  // machine DEMANDÉE (?machine=…) — cf. neost_load_tos
GLFWwindow* g_window = nullptr;
bool   g_kbdJoy = false;                 // émulation joystick clavier (flèches + Alt droit)
int    g_kbdJoyPort = 1;                 // port ST visé par l'émulation clavier
float  g_joyDeadzone = 0.30f;            // zone morte centrale des sticks analogiques

// --- État vidéo WebGL --------------------------------------------------------
GLuint g_tex = 0, g_prog = 0, g_vbo = 0;
GLint  g_locPos = -1, g_locUV = -1, g_locTex = -1, g_locRows = -1;
int    g_texW = 0, g_texH = 0;

// --- Sortie audio : modèle « push », comme le frontend natif ------------------
// AVANT : la page tirait des échantillons quand son ScriptProcessorNode le
// demandait (~toutes les 43 ms) et le cœur synthétisait alors en lisant les
// registres du YM EN DIRECT. Tout ce qui module le son SOUS la trame — digidrums
// (volume écrit à plusieurs kHz), sync-buzzer, bruitages DMA courts — était donc
// échantillonné une seule fois par bloc : les samples devenaient inaudibles.
//
// MAINTENANT : le son est produit PAR TRAME ÉMULÉE, juste après runFrame, par la
// chaîne partagée du cœur (core/AudioMix.cpp) qui REJOUE les écritures horodatées
// à leur cycle. La page ne fait plus que mettre en file et sortir — elle nous
// renvoie la profondeur de sa file, dont on asservit le débit.
neost::FrameMixBuffers g_mixBuf;
GmSynth g_midiSynth;
uint32_t g_audioRate     = 0;      // 0 = sortie fermée (rien n'est produit)
neost::pacing::AudioPacer g_pacer;  // A28 : report fractionnaire + servo + rampe anti-clic
int      g_queuedFrames  = 0;      // profondeur de la file de la page (frames)
int      g_cushionFrames = 0;      // coussin visé (frames) — cf. neost_audio_open
bool     g_audioSinkPaces = false; // le lecteur de la page corrige la dérive du débit
bool     g_driveMotorAudible = false;
float    g_masterVol     = 1.0f;   // volume maître utilisateur (0..1)
uint32_t g_audioUnderruns = 0;     // signalés par la page (diagnostic)

// Zoom adaptatif : cadrer sur la ZONE ACTIVE, y compris en fenêtré par défaut.
// Le cadrage évolue aussi quand une démo ouvre les bordures.
bool   g_autoZoom = true;

// --- État souris -------------------------------------------------------------
bool   g_mouseCaptured = false;
double g_lastMx = 0, g_lastMy = 0;
double g_mouseAccX = 0, g_mouseAccY = 0, g_touchAccX = 0, g_touchAccY = 0;
float g_mouseScale = 1.f, g_touchScale = 1.f;

// --- Commandes tactiles (page web) --------------------------------------------
// Même grammaire que l'APK Android (main_android.cpp, handleTouch) : glisser = souris
// relative, tap = clic. Un clic se TIENT quelques trames : Ikbd::mouseEvent écrase
// l'état des boutons et le paquet souris ne part qu'à la VBL, donc un appui relâché
// dans la même trame ne produit aucun clic (constat de l'APK, recette de la borne).
// Boutons tenus (L, R, bouton 2) et joystick : un appui bref est vu au moins deux
// trames, sinon la scrutation de l'IKBD le manque (cf. util/TouchHold.hpp).
neost::touchhold::State g_touch;
int     g_touchJoyPort = 1;
// Manettes (API Gamepad) et joystick au clavier, scrutés par tour de boucle : un appui
// vu une seule fois, ou une touche enfoncée et lâchée entre deux tours (bits latchés
// dans onKey), est tenu deux trames (util/TouchHold.hpp, JoyHold).
neost::touchhold::JoyHold g_padHold[2];
uint8_t g_kbdJoyPulse = 0;

bool touchLeft()  { return g_touch.left(); }
bool touchRight() { return g_touch.right(); }

// Après chaque trame émulée : les appuis brefs et le clic d'un tap se relâchent au
// bout de leur maintien.
void touchFrameDone() {
    if (g_touch.frameDone() && g_machine)
        g_machine->mouseEvent(0, 0, touchLeft(), touchRight());
    g_padHold[0].frameDone();
    g_padHold[1].frameDone();
}

// --- NeoST Workstation dans la page : démarrage accéléré et arrêt propre ----------
// Le suivi (étapes EmuTOS → FreeMiNT → XaAES → bureau) et la séquence d'arrêt sont ceux
// du bureau (src/WorkstationBoot.hpp, sources et grades). Seul le RYTHME change : la page
// enchaîne les trames dues sans attendre l'horloge (neost_jspi_start_loop, Module.neostFast),
// une par tâche, et le son est produit comme à 100 % puis jeté au lieu d'être mis en file.
// La page est prévenue de chaque changement (window.neostWsState) et affiche la progression.
struct WebWorkstation {
    neost::WorkstationBoot boot;
    neost::WorkstationShutdown shutdown;
    bool fastWanted = true;     // réglage « Fast start » de la page (neost_ws_set_fast)
    bool fast = false;          // démarrage accéléré en cours
    bool userInput = false;     // touche ou clic pendant le démarrage : retour au rythme réel
    bool poweredOff = false;    // FreeMiNT a éteint la machine (NF_SHUTDOWN)
    bool clean = false;         // … après une demande de la page
    double t0 = 0.0, shutT0 = 0.0;   // horloge de la page (ms) : début du démarrage, de l'arrêt
} g_ws;

bool wsGuestUp() {
    return g_workstation && !g_ws.poweredOff && g_ws.boot.stage() != neost::WorkstationBoot::Stage::EmuTos;
}
bool wsXaaesUp() { return wsGuestUp() && g_ws.boot.stage() != neost::WorkstationBoot::Stage::FreeMint; }

// Prévient la page : étape (0 = hors démarrage), libellé, accéléré, phase d'arrêt, éteinte.
void wsNotify() {
    if (!g_workstation) return;
    EM_ASM({
        Module.neostFast = !!$2;
        if (window.neostWsState)
            window.neostWsState({ step: $0, stage: UTF8ToString($1), fast: !!$2, shutdown: $3,
                                  poweredOff: !!$4, clean: !!$5, xaaes: !!$6, steps: $7 });
    }, g_ws.boot.step(), neost::WorkstationBoot::label(g_ws.boot.stage()), g_ws.fast ? 1 : 0,
       int(g_ws.shutdown.phase()), g_ws.poweredOff ? 1 : 0, g_ws.clean ? 1 : 0, wsXaaesUp() ? 1 : 0,
       neost::WorkstationBoot::kSteps);
}

void wsSetFast(bool on, const char* why) {
    if (g_ws.fast == on) return;
    g_ws.fast = on;
    if (!on) std::fprintf(stderr, "[workstation] real speed from %.1f s (%s)\n",
                          (emscripten_get_now() - g_ws.t0) / 1000.0, why);
    wsNotify();
}

// Mise sous tension ou reset d'une Workstation : le suivi repart d'EmuTOS.
void wsBootBegin() {
    if (!g_workstation || !g_machine) return;
    g_ws.boot.start(*g_machine);
    g_ws.shutdown.cancel();
    g_ws.poweredOff = g_ws.clean = false;
    g_ws.userInput = false;
    g_ws.fast = g_ws.fastWanted;
    g_ws.t0 = emscripten_get_now();
    std::fprintf(stderr, "[workstation] boot: %s\n",
                 g_ws.fast ? "fast boot to the desktop, sound off until it is ready" : "real speed (fast boot off)");
    wsNotify();
}

// Touche ou clic de l'utilisateur : la main revient au rythme réel tout de suite.
void wsUserInput() {
    if (g_ws.fast) {
        g_ws.userInput = true;
        wsSetFast(false, "key or click");
    }
}

void wsBeforeFrame() {
    if (g_workstation && g_ws.shutdown.active()) g_ws.shutdown.beforeFrame(*g_machine);
}

void wsAfterFrame() {
    if (!g_workstation) return;
    using Stage = neost::WorkstationBoot::Stage;
    using Phase = neost::WorkstationShutdown::Phase;
    const double realS = (emscripten_get_now() - g_ws.t0) / 1000.0;
    if (g_ws.boot.onFrame(*g_machine)) {
        const Stage st = g_ws.boot.stage();
        if (st == Stage::Ready) {
            std::fprintf(stderr, "[workstation] desktop ready at frame %ld: %.1f s emulated, %.1f s real%s\n",
                         g_ws.boot.frames(), g_ws.boot.seconds(), realS, g_ws.fast ? " (fast boot)" : "");
            g_ws.fast = false;
        } else if (st == Stage::GaveUp) {
            std::fprintf(stderr, "[workstation] no desktop seen after %.0f s emulated: real speed\n",
                         g_ws.boot.seconds());
            g_ws.fast = false;
        } else {
            std::fprintf(stderr, "[workstation] boot stage: %s (frame %ld, %.1f s real)\n",
                         neost::WorkstationBoot::label(st), g_ws.boot.frames(), realS);
        }
        wsNotify();
    }
    if (g_ws.shutdown.active()) {
        const Phase before = g_ws.shutdown.phase();
        g_ws.shutdown.afterFrame(*g_machine);
        const Phase now = g_ws.shutdown.phase();
        if (now != before) {
            if (now == Phase::Confirm)
                std::fprintf(stderr, "[workstation] shutdown: XaAES asks to halt, answering OK\n");
            else if (now == Phase::NoAlert)
                std::fprintf(stderr, "[workstation] shutdown: no Halt System alert from XaAES\n");
            else if (now == Phase::NoAnswer)
                std::fprintf(stderr, "[workstation] shutdown: FreeMiNT did not finish in %.0f s\n",
                             neost::WorkstationShutdown::kAnswerSeconds);
            wsNotify();
        }
    }
    // FreeMiNT a fini (NF_SHUTDOWN) : la machine reste là, éteinte ; la boucle ne joue plus
    // de trame jusqu'à « Start again » (neost_ws_restart).
    if (g_machine->nf.exiting) {
        const bool asked = g_ws.shutdown.active() || g_ws.shutdown.stuck();
        g_machine->nf.exiting = false;
        g_ws.poweredOff = true;
        g_ws.clean = asked;
        g_ws.fast = false;
        g_ws.boot.stop();
        g_ws.shutdown.cancel();
        if (asked)
            std::fprintf(stderr, "[workstation] FreeMiNT shut down cleanly in %.1f s; machine powered off\n",
                         (emscripten_get_now() - g_ws.shutT0) / 1000.0);
        else
            std::fprintf(stderr, "[workstation] FreeMiNT powered the machine off\n");
        wsNotify();
    }
}

// Remplace l'état de la machine (état rechargé, retour arrière, reset) sans changer ce que
// l'hôte tient : boutons, touches et joystick sont rendus à l'IKBD (io/IkbdHeld.hpp).
template <class F> auto keepingHeldInput(F&& replace) {
    const auto held = neost::ikbdheld::captureFrom(*g_machine);
    auto result = replace();
    neost::ikbdheld::restoreTo(*g_machine, held);
    return result;
}

// Signe des deltas souris → IKBD (identique au frontend natif, cf. main.cpp).
constexpr int MOUSE_X_SIGN = +1;
constexpr int MOUSE_Y_SIGN = +1;

// Le framebuffer du Shifter est ARGB8888 (0xAARRGGBB). Téléversé en WebGL comme
// GL_RGBA/UNSIGNED_BYTE, les octets little-endian se lisent B,G,R,A : on rétablit
// l'ordre des canaux dans le fragment shader (.bgr) plutôt que de recopier.
const char* kVert =
    "attribute vec2 aPos;\n"
    "attribute vec2 aUV;\n"
    "varying vec2 vUV;\n"
    "void main() {\n"
    "  vUV = aUV;\n"
    "  gl_Position = vec4(aPos, 0.0, 1.0);\n"
    "}\n";

const char* kFrag =
    "#ifdef GL_FRAGMENT_PRECISION_HIGH\n"
    "precision highp float;\n"
    "#else\n"
    "precision mediump float;\n"
    "#endif\n"
    "varying vec2 vUV;\n"
    "uniform sampler2D uTex;\n"
    "uniform vec2 uRows;\n"        // lignes de la texture, rangées de canvas par ligne
    "void main() {\n"
    // Hauteur de ligne non entière (SC1224, 16/7) : la rangée à cheval sur deux lignes les mélange selon la part
    // couverte, sinon une ligne sur 3 ou 4 sortirait plus épaisse. À hauteur entière, chaque rangée reste pure.
    "  float y = vUV.y * uRows.x, edge = floor(y + 0.5);\n"
    "  float k = clamp((y - edge) * uRows.y + 0.5, 0.0, 1.0);\n"
    "  vec4 c = mix(texture2D(uTex, vec2(vUV.x, (edge - 0.5) / uRows.x)),\n"
    "               texture2D(uTex, vec2(vUV.x, (edge + 0.5) / uRows.x)), k);\n"
    "  gl_FragColor = vec4(c.b, c.g, c.r, 1.0);\n"   // BGRA mémoire → RGB écran
    "}\n";

GLuint compileShader(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[512];
        glGetShaderInfoLog(s, sizeof log, nullptr, log);
        std::fprintf(stderr, "[web] shader: %s\n", log);
        glDeleteShader(s);
        return 0;                 // 0, PAS le shader cassé : cf. initGl
    }
    return s;
}

void initGl() {
    // Quad plein écran. Coordonnées de texture : ligne 0 du Shifter (haut) en
    // haut de l'écran → v=0 sur les sommets supérieurs.
    const float quad[] = {
        //  x,    y,    u,   v
        -1.f,  1.f,  0.f, 0.f,   // haut-gauche
        -1.f, -1.f,  0.f, 1.f,   // bas-gauche
         1.f,  1.f,  1.f, 0.f,   // haut-droite
         1.f, -1.f,  1.f, 1.f,   // bas-droite
    };
    glGenBuffers(1, &g_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, g_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof quad, quad, GL_STATIC_DRAW);

    // Statuts VÉRIFIÉS, contrairement à la version d'origine : un shader qui ne
    // compilait pas était quand même attaché, le link échouait, et les
    // glGetAttribLocation rendaient -1 — que drawScreen passait ensuite chaque trame
    // à glEnableVertexAttribArray/glVertexAttribPointer (donc 0xFFFFFFFF) : erreurs GL
    // en boucle, canvas noir, et pour seul indice un log noyé dans la console. Le
    // frontend desktop (gui/OpenGLShader.cpp) faisait déjà tout cela correctement.
    GLuint vs = compileShader(GL_VERTEX_SHADER, kVert);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, kFrag);
    if (!vs || !fs) {
        std::fprintf(stderr, "[web] shaders did not compile — rendering disabled\n");
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        g_prog = 0; g_locPos = g_locUV = -1;
        return;
    }
    g_prog = glCreateProgram();
    glAttachShader(g_prog, vs);
    glAttachShader(g_prog, fs);
    glBindAttribLocation(g_prog, 0, "aPos");
    glBindAttribLocation(g_prog, 1, "aUV");
    glLinkProgram(g_prog);
    GLint linked = 0;
    glGetProgramiv(g_prog, GL_LINK_STATUS, &linked);
    if (!linked) {
        char log[512];
        glGetProgramInfoLog(g_prog, sizeof log, nullptr, log);
        std::fprintf(stderr, "[web] program link: %s\n", log);
        glDeleteProgram(g_prog); g_prog = 0;
    }
    // Les shaders sont référencés par le programme : plus besoin des objets.
    glDeleteShader(vs);
    glDeleteShader(fs);
    if (!g_prog) { g_locPos = g_locUV = -1; return; }
    g_locPos = glGetAttribLocation(g_prog, "aPos");
    g_locUV  = glGetAttribLocation(g_prog, "aUV");
    g_locTex = glGetUniformLocation(g_prog, "uTex");
    g_locRows = glGetUniformLocation(g_prog, "uRows");

    glGenTextures(1, &g_tex);
    glBindTexture(GL_TEXTURE_2D, g_tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

struct VideoFrame {
    const uint32_t* pixels = nullptr;
    int width = 0, height = 0;
    bool native = false;
};

VideoFrame currentVideo() {
    VideoFrame frame;
    frame.pixels = g_machine->nf.display(frame.width, frame.height);
    if (frame.pixels) {
        frame.native = true;
        return frame;
    }
    const auto& shifter = g_machine->shifter;
    return {shifter.pixels(), shifter.width(), shifter.height(), false};
}

// Taille d'AFFICHAGE d'un buffer ST, aspect pixel compris — même règle que le
// frontend bureau (cf. drawStScreen/drawStKiosk dans main.cpp) : les pixels de
// basse résolution sont deux fois plus larges ET deux fois plus hauts que ceux
// de la mono, si bien que 320×200, 640×200 et 640×400 couvrent la MÊME surface
// à l'écran. On classe donc par dimension : ≤ 480 px de large = classe basse
// rés (×2), ≤ 300 lignes = classe 200 lignes (×2).
// Depuis le 2026-12-09 : facteurs de neost::displayScale (core/Framing), qui suit aussi
// les lignes doublées du VIDEL, calculés sur le tampon entier et non sur la vue cadrée.
void displaySize(int w, int h, bool native, int& dw, int& dh) {
    int sx = 1, sy = 1;
    if (!native) neost::displayScale(g_machine->shifter, sx, sy);
    dw = w * sx;
    dh = h * sy;
}

void updateMouseScale(const VideoFrame& frame) {
    g_mouseScale = g_touchScale = 1.f;
    if (!g_workstation || !frame.native) return;
    double cssW = 0, cssH = 0;
    if (emscripten_get_element_css_size("#canvas", &cssW, &cssH) == EMSCRIPTEN_RESULT_SUCCESS
        && cssW > 0 && cssH > 0) {
        // Plein écran : object-fit:contain conserve le ratio, y compris si
        // le rectangle CSS du canvas contient aussi les bandes latérales.
        g_mouseScale = float(std::max(frame.width / cssW, frame.height / cssH));
    }
    // La page normalise le déplacement tactile par largeur (900 pas par
    // écran). Garder la même course quand fVDI passe à 1440 pixels.
    g_touchScale = float(frame.width) / 900.f;
}

void uploadFrame(const uint32_t* px, int w, int h) {
    glBindTexture(GL_TEXTURE_2D, g_tex);
    if (w != g_texW || h != g_texH) {     // la résolution ST a changé → réalloue
        g_texW = w; g_texH = h;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, px);
    } else {
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h,
                        GL_RGBA, GL_UNSIGNED_BYTE, px);
    }
}

// La surface WebGL suit la vue, y compris en plein écran. Le CSS conserve son
// ratio et l'ajuste à l'espace disponible. Passer par GLFW en plein écran
// déclencherait sa propre gestion du redimensionnement à la taille de l'écran.
bool syncCanvasSize(int width, int height) {
    constexpr const char* canvas = "#canvas";
    int cw = 0, ch = 0;
    if (emscripten_get_canvas_element_size(canvas, &cw, &ch) != EMSCRIPTEN_RESULT_SUCCESS)
        return false;
    if (cw == width && ch == height) return true;
    if (emscripten_set_canvas_element_size(canvas, width, height) != EMSCRIPTEN_RESULT_SUCCESS)
        return false;
    std::fprintf(stderr, "[web] canvas %dx%d\n", width, height);
    return true;
}

// [u0,v0]–[u1,v1] = portion du buffer ST affichée dans la surface synchronisée.
void drawScreen(float u0, float v0, float u1, float v1, int width, int height) {
    glViewport(0, 0, width, height);
    glClearColor(0.10f, 0.10f, 0.12f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT);
    // Programme absent (compilation/link en échec, cf. initGl) : on s'arrête après
    // l'effacement plutôt que d'émettre des appels GL avec des locations à -1.
    if (!g_prog || g_locPos < 0 || g_locUV < 0) return;

    glUseProgram(g_prog);
    glBindBuffer(GL_ARRAY_BUFFER, g_vbo);
    // Le quad ne change que si le CADRAGE change (entrée/sortie de plein écran,
    // latch overscan) : on ne réécrit pas 16 floats par trame pour rien.
    static float lu0 = 0.f, lv0 = 0.f, lu1 = 1.f, lv1 = 1.f;
    if (u0 != lu0 || v0 != lv0 || u1 != lu1 || v1 != lv1) {
        const float quad[] = {
            //  x,    y,    u,  v
            -1.f,  1.f,  u0, v0,   // haut-gauche
            -1.f, -1.f,  u0, v1,   // bas-gauche
             1.f,  1.f,  u1, v0,   // haut-droite
             1.f, -1.f,  u1, v1,   // bas-droite
        };
        glBufferData(GL_ARRAY_BUFFER, sizeof quad, quad, GL_DYNAMIC_DRAW);
        lu0 = u0; lv0 = v0; lu1 = u1; lv1 = v1;
    }
    glEnableVertexAttribArray(g_locPos);
    glVertexAttribPointer(g_locPos, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(g_locUV);
    glVertexAttribPointer(g_locUV, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
                          (void*)(2 * sizeof(float)));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, g_tex);
    glUniform1i(g_locTex, 0);
    glUniform2f(g_locRows, float(g_texH), float(height) / std::max(1.f, (v1 - v0) * float(g_texH)));
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

// Clavier : touche GLFW → scancode ST — gui/StKeys, module PARTAGÉ avec le GUI
// (A21, 2026-08-27). La copie locale s'arrêtait avant le pavé numérique, Undo et
// Help, et n'avait pas le keymap international : AZERTY sous TOS FR tapait en
// QWERTY dans le navigateur.

void setMouseCaptured(GLFWwindow* w, bool captured) {
    // Rendre la souris relâche ses boutons : leur relâchement ne sera plus transmis.
    if (g_mouseCaptured && !captured && g_machine) g_machine->mouseEvent(0, 0, false, false);
    g_mouseCaptured = captured;
    // La page lit ce drapeau à pointerlockchange : verrou perdu alors que le cœur tient
    // encore la souris = rendu par le NAVIGATEUR (Échap), et non par Ctrl+Alt+G ou le
    // bouton du milieu (web/shell.html, plein écran dans la fenêtre).
    EM_ASM({ Module.neostMouseCaptured = !!$0; }, captured ? 1 : 0);
    g_mouseAccX = g_mouseAccY = 0;
    glfwSetInputMode(w, GLFW_CURSOR,
                     g_mouseCaptured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    if (g_mouseCaptured) glfwGetCursorPos(w, &g_lastMx, &g_lastMy);
}

// Le NAVIGATEUR peut rendre la souris sans nous : Échap (règle imposée du pointer
// lock, la page ne peut pas l'empêcher), changement d'onglet, alt-tab. Le port GLFW
// d'Emscripten ne le remonte pas : g_mouseCaptured restait vrai, le curseur LIBRE
// continuait de déplacer la souris du ST (positions absolues lues comme des deltas)
// et chaque clic dans le canvas la recapturait en douce (écouteur de clic posé par
// GLFW_CURSOR_DISABLED). On écoute donc pointerlockchange : verrou perdu = capture
// rendue, proprement (GLFW_CURSOR_NORMAL retire aussi l'écouteur de recapture).
// Le verrou ACQUIS ne change rien : c'est setMouseCaptured qui l'a demandé.
EM_BOOL onPointerLockChange(int /*eventType*/, const EmscriptenPointerlockChangeEvent* e,
                            void* /*userData*/) {
    if (e && !e->isActive && g_mouseCaptured && g_window) {
        setMouseCaptured(g_window, false);   // aucun bouton ne reste tenu
    }
    return EM_FALSE;                   // ne rien consommer : d'autres peuvent écouter
}

// Annonce à la page le chemin MEMFS de l'image du lecteur A ("" = vide). C'est elle
// qui exporte la disquette (« Download A: ») et qui prévient avant un rechargement :
// elle doit donc savoir ce qui est RÉELLEMENT monté — un retour arrière peut avoir
// remis une autre disquette dans le lecteur, sans que la page l'ait demandé.
void announceDriveA() {
    if (!g_machine) return;
    EM_ASM({ if (window.neostOnDriveA) window.neostOnDriveA(UTF8ToString($0)); },
           g_machine->fdc.mountedPath(0).c_str());
}

// Recule d'un cran. Le journal part sur la console du navigateur.
int stepRewind() {
    if (!g_machine) return 0;
    std::string why = "Rewind is off";
    const bool ok = g_rewind.enabled() && keepingHeldInput([&] { return g_rewind.stepBack(*g_machine, &why); });
    std::printf("[rewind] %s (%zu in ring)\n", ok ? "OK" : why.c_str(), g_rewind.count());
    if (ok) announceDriveA();          // le lecteur a pu changer
    return ok ? 1 : 0;
}

void onKey(GLFWwindow* w, int key, int /*scancode*/, int action, int mods) {
    if (!g_machine || action == GLFW_REPEAT) return;   // l'IKBD gère sa répétition
    // Repli indispensable aux trackpads / souris sans bouton central. Le keydown est
    // aussi un geste utilisateur valide pour demander le pointer lock du navigateur.
    // Seul le CHORD est réservé : un G sans Ctrl+Alt continue vers l'IKBD.
    static bool mouseCaptureChordHeld = false;
    if (key == GLFW_KEY_G) {
        if (action == GLFW_PRESS && (mods & GLFW_MOD_CONTROL) && (mods & GLFW_MOD_ALT)) {
            mouseCaptureChordHeld = true;
            setMouseCaptured(w, !g_mouseCaptured);
            return;
        }
        if (action == GLFW_RELEASE && mouseCaptureChordHeld) {
            mouseCaptureChordHeld = false;
            return;
        }
    }
    // Émulation joystick clavier active : les touches du joystick (flèches + Alt droit
    // droit) pilotent la manette et ne sont PAS transmises au clavier ST.
    if (g_kbdJoy && stjoy::kbdBit(key)) {
        if (action == GLFW_PRESS) g_kbdJoyPulse |= stjoy::kbdBit(key);   // vu même si lâché avant le tour
        return;
    }
    // Ctrl+Alt+R : retour arrière, même accord que le bureau ; R seul va à l'IKBD.
    static bool rewindChordHeld = false;
    if (key == GLFW_KEY_R) {
        if (action == GLFW_PRESS && (mods & GLFW_MOD_CONTROL) && (mods & GLFW_MOD_ALT)) {
            rewindChordHeld = true;
            stepRewind();
            return;
        }
        if (action == GLFW_RELEASE && rewindChordHeld) {
            rewindChordHeld = false;
            return;
        }
    }
    const uint8_t sc = neost::stkeys::scancodeFor(key, 0);
    if (sc && action == GLFW_PRESS) wsUserInput();
    if (sc) g_machine->keyEvent(sc, action == GLFW_PRESS);
}

void onMouseButton(GLFWwindow* w, int button, int action, int /*mods*/) {
    if (!g_machine) return;
    if (button == GLFW_MOUSE_BUTTON_MIDDLE) {
        if (action == GLFW_PRESS) setMouseCaptured(w, !g_mouseCaptured);
        return;
    }
    if (!g_mouseCaptured) return;
    if (action == GLFW_PRESS) wsUserInput();
    const bool l = glfwGetMouseButton(w, GLFW_MOUSE_BUTTON_LEFT)  == GLFW_PRESS;
    const bool r = glfwGetMouseButton(w, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
    g_machine->mouseEvent(0, 0, l, r);
}

// Produit le son d'UNE trame émulée et le remet à la page. À appeler APRÈS
// Machine::runFrame, et à CHAQUE trame : les écritures horodatées du YM et les
// événements DMA appartiennent à la trame qui vient de s'exécuter, et doivent être
// consommés là — sinon ils s'accumulent sans fin (fuite mémoire) et le son se
// désaligne. Sortie fermée (avant le geste utilisateur, onglet muet) : on appelle
// quand même la chaîne avec 0 échantillon, ce qui ne fait que DRAINER.
void produceAudioFrame() {
    Machine& m = *g_machine;
    const bool driveMotorAudible = m.fdc.motorOn() && m.fdc.selectedFloppyInserted();
    if (driveMotorAudible != g_driveMotorAudible) {
        g_driveMotorAudible = driveMotorAudible;
        EM_ASM({ if (window.neostDriveSound) window.neostDriveSound($0); },
               static_cast<int>(driveMotorAudible ? FdcSound::MotorOn : FdcSound::MotorOff));
    }
    const int64_t fc = m.frameCycles();
    if (g_audioRate == 0) { neost::mixEmulatedFrame(m.psg, &m.dmasnd, false, 0, 0, fc, g_mixBuf, 1.0f, 1.0f, m.falconAudio()); return; }

    // Débit : durée émulée × fréquence de sortie, avec report fractionnaire (la
    // moyenne colle EXACTEMENT au temps émulé). Puis asservissement proportionnel
    // vers le coussin, comme le natif : ±8 échantillons sur ~960, soit ≤ 0,8 % de
    // hauteur — inaudible, mais suffisant pour absorber la dérive entre l'horloge
    // de l'AudioContext et celle de la machine (elles ne sont PAS les mêmes).
    // A28 : le calcul est PARTAGÉ (core/Pacing.hpp) — il était recopié à
    // l'identique ici, dans le GUI natif et dans l'Android.
    const uint32_t guestRate = g_audioRate;
    const int n = g_audioSinkPaces ? g_pacer.nominalSamplesForFrame(fc, guestRate)
        : g_pacer.samplesForFrame(fc, guestRate, g_cushionFrames, g_queuedFrames);
    if (n <= 0) { neost::mixEmulatedFrame(m.psg, &m.dmasnd, false, 0, 0, fc, g_mixBuf, 1.0f, 1.0f, m.falconAudio()); return; }

    // Chaîne PARTAGÉE avec le GUI et le headless (core/AudioMix.cpp) : YM horodaté,
    // DMA STE horodaté, HPF, gains et tonalité LMC1992. La branche DMA est gatée par
    // le modèle courant — sur ST/Mega ST il n'y a pas de LMC, et son gain de
    // rattrapage ×2 doublerait un YM déjà à pleine échelle.
    float* st = neost::mixEmulatedFrame(m.psg, &m.dmasnd, machineHasDmaSound(m.bus.machine),
                                        uint32_t(n), guestRate, fc, g_mixBuf, 1.0f, 1.0f,
                                        m.falconAudio());
    if (!st) return;

    g_midiSynth.render(st, n, m.sched.now() - fc, fc);

    // Démarrage accéléré de la Workstation : le son est produit comme à 100 % (même chaîne,
    // même consommation des écritures horodatées), puis jeté : mis en file, il remplirait la
    // file de la page plus vite qu'elle ne se vide, et le retard resterait après le bureau.
    // Le volume passe à 0 pour que la rampe reparte du silence au retour du rythme réel.
    if (g_ws.fast) { g_pacer.applyMasterVolume(st, n, 0.0f); return; }

    // Volume maître en RAMPE sur le bloc (un saut poserait une marche par bloc :
    // clic audible au mute et « zipper » en glissant le curseur), puis clamp.
    g_pacer.applyMasterVolume(st, n, g_masterVol);
    neost::pacing::AudioPacer::clampStereo(st, n);

    // Estimation locale entre deux rapports de la page : sans elle, l'asservissement
    // verrait une file figée pendant plusieurs trames et sur-corrigerait.
    // Bornée à 1 s : contexte audio suspendu (page jamais cliquée), la page jette les
    // blocs sans rappeler neost_audio_set_queued — le cumul débordait l'int (UB, ~13 h).
    g_queuedFrames = std::min(g_queuedFrames + n, int(g_audioRate));
    EM_ASM({ if (window.neostAudioPush) window.neostAudioPush($0, $1); }, st, n);
}

// Entrées hôte (souris capturée, manettes) → machine. Appelé à chaque tour de la
// boucle, et pendant un blit HOG garé (neost_web_park_due) : l'IKBD n'est pas arrêté
// par le blitter, il continue d'échantillonner.
void pollHostInput() {
    glfwPollEvents();

    if (g_mouseCaptured) {                  // mouvement relatif → paquet IKBD
        double mx, my;
        glfwGetCursorPos(g_window, &mx, &my);
        const int dx = neost::mousescale::step(mx - g_lastMx, g_mouseScale, g_mouseAccX);
        const int dy = neost::mousescale::step(my - g_lastMy, g_mouseScale, g_mouseAccY);
        g_lastMx = mx; g_lastMy = my;
        if (dx || dy) {
            const bool l = glfwGetMouseButton(g_window, GLFW_MOUSE_BUTTON_LEFT)  == GLFW_PRESS;
            const bool r = glfwGetMouseButton(g_window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
            g_machine->mouseEvent(dx * MOUSE_X_SIGN, dy * MOUSE_Y_SIGN, l, r);
        }
    }

    // Joystick hôte → IKBD (manettes via l'API Gamepad du navigateur + émulation
    // clavier). Scruté chaque trame, comme le frontend natif.
    {
        uint8_t joy0 = 0, joy1 = 0;
        stjoy::compose(g_window, g_kbdJoy, g_kbdJoyPort, g_joyDeadzone, joy0, joy1);
        const uint8_t pulse = std::exchange(g_kbdJoyPulse, uint8_t(0));
        // Touche latchée dont l'opposée est tenue maintenant : pas ajoutée (contacts opposés).
        if (g_kbdJoy) {
            uint8_t& port = g_kbdJoyPort == 0 ? joy0 : joy1;
            port |= uint8_t(pulse & ~neost::touchhold::JoyHold::opposite(port));
        }
        joy0 = g_padHold[0].sample(joy0);
        joy1 = g_padHold[1].sample(joy1);
        const uint8_t touch = g_touch.joyBits();   // joystick tactile, OR-é
        (g_touchJoyPort == 0 ? joy0 : joy1) |= touch;
        g_machine->setJoysticks(joy0, joy1);   // IKBD + joypads STE ($FF9200/02)
    }

    g_machine->cpu.updateIpl();
}

neost::pacing::FramePacer g_framePacer;
// Boucle JSPI : une trame par tour (FramePacer::runStep), la page enchaîne les suivantes.
bool g_stepFrames = false;

// Ordres de la page qui remplacent l'état de la machine (reset, ROM, moniteur) reçus
// pendant qu'une instruction est garée (JSPI) : la pile garée ne se déroule qu'à sa
// reprise, ils attendent donc la fin du déroulement (cf. Machine::requestParkedAbort).
std::vector<std::function<void()>> g_deferred;

bool applyDeferred() {
    if (g_deferred.empty()) return false;
    std::vector<std::function<void()>> orders;
    orders.swap(g_deferred);
    for (auto& o : orders) o();
    return true;
}

bool replaceWhenUnparked(std::function<bool()> order) {
    if (g_machine->requestParkedAbort()) {
        g_deferred.push_back([order = std::move(order)] {
            // L'instruction coupée exige un reset même si le support a disparu
            // entre l'appel de la page et l'application de l'ordre.
            if (!order()) g_machine->hardReset();
        });
        return true;
    }
    // Trame en échec (exception remontée jusqu'à la page, cf. neost_jspi_start_loop) :
    // les ordres différés qu'elle n'a pas appliqués passent d'abord, dans l'ordre.
    const bool deferred = applyDeferred();
    const bool applied = order();
    // L'état est remplacé : une boucle arrêtée sur une trame en échec repart.
    if (deferred || applied) EM_ASM({
        if (Module.neostHalted) {
            Module.neostHalted = false;
            if (Module.onFrameResumed) Module.onFrameResumed();
        }
    });
    return applied;
}

void whenUnparked(std::function<void()> order) {
    replaceWhenUnparked([order = std::move(order)] {
        order();
        return true;
    });
}

void configureMegaCpu(Machine& machine) {
    if (machine.bus.machine == MachineType::MegaSt) {
        machine.cpu.setBusSpeed(true);
        std::fprintf(stderr, "[web] Mega ST: 68000 at 16 MHz\n");
    } else if (machine.bus.machine == MachineType::MegaSte) {
        machine.bus.write8(0xff8e21, 3);
        std::fprintf(stderr, "[web] Mega STE: 68000 at 16 MHz with cache\n");
    }
}

void warmBoot() {
    g_midiSynth.clearEvents();
    g_midiSynth.panic();
    // Un doigt encore posé (bouton, touche) est rendu à l'IKBD après son reset.
    keepingHeldInput([] { g_machine->reset(); return 0; });
    configureMegaCpu(*g_machine);
    wsBootBegin();
}

void coldBoot() {
    // La cartouche GEMDOS se monte hors exécution, avant que le TOS n'en lance
    // le C-INIT. Le bureau TOS lira ensuite son INF et lancera le programme.
    auto& gemdos = g_machine->gemdos;
    if (g_autoStartProgram != gemdos.autoStartProgram()
        || (!g_autoStartProgram.empty() && !gemdos.active())) {
        if (g_autoStartProgram.empty()) gemdos.clearAutoStart();
        else gemdos.setAutoStart(g_autoStartProgram);
        g_rewind.clear();  // changement de la cartouche ou de l'INF de boot
    }
    g_midiSynth.clearEvents();
    g_midiSynth.panic();
    keepingHeldInput([] { g_machine->hardReset(); return 0; });
    configureMegaCpu(*g_machine);
    wsBootBegin();
}

void presentFrame();

// --- Capture d'écran ---------------------------------------------------------
// La vue de la dernière trame AFFICHÉE (cadrage du zoom adaptatif compris), posée par
// presentFrame : la capture rend ce que l'utilisateur voit, pas le buffer entier.
int  g_viewX = 0, g_viewY = 0, g_viewW = 0, g_viewH = 0;
bool g_shotPending = false;      // demandée pendant une instruction garée
std::vector<uint8_t> g_shotRgba;

// Copie la vue en RGBA, à la taille d'affichage (displaySize : pixels doublés en basse
// résolution, lignes doublées en moyenne) pour garder le ratio de l'écran, puis la remet
// à la page. À n'appeler que sur une trame close : entre deux tours de boucle, ou dans
// presentFrame. Pendant une instruction garée, le Shifter dessine déjà la trame suivante.
void deliverScreenshot() {
    g_shotPending = false;
    const auto frame = currentVideo();
    const int w = frame.width, h = frame.height;
    if (!frame.pixels || w <= 0 || h <= 0) return;
    // Bornes défensives : la résolution a pu changer depuis la dernière vue posée.
    const int vx = std::max(0, std::min(g_viewX, w - 1)), vy = std::max(0, std::min(g_viewY, h - 1));
    const int vw = std::max(1, std::min(g_viewW > 0 ? g_viewW : w, w - vx));
    const int vh = std::max(1, std::min(g_viewH > 0 ? g_viewH : h, h - vy));
    int dw = 0, dh = 0;
    displaySize(vw, vh, frame.native, dw, dh);
    g_shotRgba.resize(std::size_t(dw) * std::size_t(dh) * 4u);
    const uint32_t* px = frame.pixels;
    uint8_t* o = g_shotRgba.data();
    for (int y = 0; y < dh; ++y) {
        const uint32_t* row = px + std::size_t(vy + y * vh / dh) * std::size_t(w) + vx;
        for (int x = 0; x < dw; ++x) {
            const uint32_t c = row[x * vw / dw];          // ARGB8888 → R, G, B, A
            *o++ = uint8_t(c >> 16); *o++ = uint8_t(c >> 8); *o++ = uint8_t(c); *o++ = 0xFF;
        }
    }
    EM_ASM({
        if (window.neostOnScreenshot)
            window.neostOnScreenshot(HEAPU8.slice($0, $0 + $1 * $2 * 4), $1, $2);
    }, g_shotRgba.data(), dw, dh);
    std::vector<uint8_t>().swap(g_shotRgba);             // la copie redevient disponible pour le tas
}

// Exécute les trames dues (0, 1 ou plus) ; rend leur nombre.
int runDueFrames() {
    // CADENCE : sur le TEMPS ÉMULÉ, pas sur requestAnimationFrame.
    //
    // La boucle exécutait UNE trame par tick rAF, c'est-à-dire à la fréquence de
    // rafraîchissement de l'ÉCRAN. Sur un moniteur 60 Hz, une machine PAL (50 Hz)
    // tournait donc à 120 % : musique et bruitages trop rapides, et pire encore
    // sur un écran 120/144 Hz. Le son sortait « bizarre » sans que rien ne soit
    // faux dans la synthèse — c'est l'horloge de la machine qui était fausse.
    //
    // Même modèle que le frontend natif : `g_emuNextMs` est l'échéance réelle de
    // la PROCHAINE trame émulée, et chaque trame la repousse de SA durée (la
    // géométrie vidéo décide : 50, 60 ou 71 Hz). Un tour rAF exécute donc 0, 1 ou
    // 2 trames selon ce que le temps réel réclame. Plafond à 4 pour ne pas
    // spiraler après un onglet mis en arrière-plan (rAF y est suspendu).
    // A28 : la boucle de rattrapage est PARTAGÉE (core/Pacing.hpp) — même
    // algorithme, au caractère près, que celle du frontend Android.
    // Boucle JSPI (g_stepFrames) : une trame par tour, la page enchaîne les suivantes dans
    // des tâches séparées tant qu'elles sont dues (neost_web_step_due) ; cf. runStep.
    const double nowMs = emscripten_get_now();
    // Workstation éteinte par FreeMiNT : plus rien ne tourne jusqu'à « Start again ».
    if (g_ws.poweredOff) return 0;
    // Démarrage accéléré : la trame est toujours due (la page enchaîne les tâches tant que
    // Module.neostFast le dit) ; au retour au rythme réel, l'horloge repart de maintenant.
    static bool wasFast = false;
    if (g_ws.fast || wasFast) g_framePacer.resync(nowMs);
    wasFast = g_ws.fast;
    auto one = [] {
        if (g_ws.poweredOff) return g_machine->frameCycles();   // éteinte au cours de ce tour
        wsBeforeFrame();
        g_machine->runFrame();
        neost::stkeys::followTos(g_machine->bus);
        wsAfterFrame();
        touchFrameDone();
        // Instruction garée déroulée (ordre de la page reçu pendant un blit HOG) :
        // l'état est celui d'une instruction coupée, l'ordre différé le remplace.
        if (applyDeferred()) return g_machine->frameCycles();
        produceAudioFrame();          // le son suit la trame, pas le rythme de l'écran
        g_rewind.onFrame(*g_machine);
        return g_machine->frameCycles();
    };
    const double cushionMs = g_audioRate ? 1000.0 * g_cushionFrames / g_audioRate : 0.0;
    return g_stepFrames ? g_framePacer.runStep(nowMs, one, cushionMs)
                        : g_framePacer.runDue(nowMs, one, cushionMs);
}

// Un tour de boucle : entrées, trames dues, affichage.
void mainLoopBody() {
    // À la toute première trame, on signale à la page que le runtime tourne
    // (le statut "Prêt" s'affiche alors de façon fiable, cf. shell.html).
    static bool announced = false;
    if (!announced) {
        announced = true;
        EM_ASM({ if (window.neostOnReady) window.neostOnReady(); });
    }
    if (EM_ASM_INT({ return Module.neostBootPending ? 1 : 0; })) return;
    pollHostInput();
    // Aucune trame due (écran plus rapide que la machine) : rien de neuf à
    // montrer, on garde l'image précédente plutôt que de re-téléverser la même.
    if (!g_stepFrames) {
        if (runDueFrames() == 0) return;
        // Démarrage accéléré sans JSPI (Safari, ?fiber=0) : runDueFrames n'y joue qu'une
        // trame par tour rAF, soit le rythme réel ; on enchaîne donc les trames dans le
        // tour, jusqu'à kFastSliceMs (même rôle que la garde de 100 ms de la boucle JSPI :
        // l'onglet affiche et reçoit les entrées entre deux tranches). Mêmes trames, même
        // ordre : seul le nombre de trames par tour change.
        constexpr double kFastSliceMs = 50.0;
        const double until = emscripten_get_now() + kFastSliceMs;
        while (g_ws.fast && emscripten_get_now() < until && runDueFrames() != 0) {}
        presentFrame();
        return;
    }
    // Boucle JSPI : une trame enchaînée hors requestAnimationFrame ne téléverse son image
    // que si le navigateur a pu afficher depuis la précédente (Module.neostShowDue, posé à
    // chaque tour rAF) ; sinon elle serait remplacée avant d'être vue. Une trame jouée et
    // pas encore montrée l'est au premier tour où l'affichage est possible.
    static bool unshown = false;
    if (runDueFrames() != 0) unshown = true;
    if (!unshown || !EM_ASM_INT({ return Module.neostShowDue ? 1 : 0; })) return;
    EM_ASM({ Module.neostShowDue = false; });
    unshown = false;
    presentFrame();
}

// Boucle sans JSPI : appelée par requestAnimationFrame (emscripten_set_main_loop).
void mainLoop() { mainLoopBody(); }

// Affiche la dernière trame émulée.
void presentFrame() {
    const auto frame = currentVideo();
    const int w = frame.width, h = frame.height;
    if (!frame.pixels || w <= 0 || h <= 0) return;
    uploadFrame(frame.pixels, w, h);

    // Région de contenu calculée à CHAQUE trame rendue, plein écran ou non :
    // l'hystérésis se compte en trames, et le passage en plein écran hérite
    // ainsi d'un latch déjà à jour au lieu de partir à froid.
    static neost::FramingLatch framing;   // la page n'a qu'une machine, qu'un affichage
    const auto content = neost::stContentRegion(g_machine->shifter, framing);
    const auto view = g_autoZoom && !frame.native ? content : neost::ContentRegion{0, 0, w, h};
    g_viewX = view.x; g_viewY = view.y;
    g_viewW = view.w; g_viewH = view.h;
    if (g_shotPending) deliverScreenshot();
    int dispW = 0, dispH = 0;
    displaySize(view.w, view.h, frame.native, dispW, dispH);
    // Moniteur couleur des ST : lignes 8/7 plus hautes. La capture d'écran garde des pixels entiers.
    if (!frame.native)
        dispH = int(std::lround(double(dispH) * neost::lineStretch(g_machine->shifter, g_machine->machineType())));
    if (!syncCanvasSize(dispW, dispH)) return;
    updateMouseScale(frame);
    drawScreen(float(view.x) / w, float(view.y) / h,
               float(view.x + view.w) / w, float(view.y + view.h) / h, dispW, dispH);
    glfwSwapBuffers(g_window);
}

} // namespace

// =============================================================================
//  Boucle JSPI : la trame peut rendre la main AU MILIEU d'une instruction.
//
//  Un blit HOG parti dans une instruction tient le CPU jusqu'à sa fin — plusieurs
//  secondes pour un grand blit. Sur le bureau, la coroutine de runFrame (core/EmuFiber)
//  rend la main à chaque fin de trame ; sur le web, c'est JSPI : la page appelle la
//  trame par un export « promising » (neost_web_tick, enveloppé à l'instanciation par
//  web/shell.html), et EmuFiber::yield suspend la pile wasm. Avant de suspendre, la
//  trame close est livrée (neost_web_parked_frame : son, image, cadence) ; la boucle
//  ci-dessous relance la pile quand la trame suivante est due (neost_web_park_due).
//
//  ⚠ La boucle est en JS PUR (requestAnimationFrame → export promising), et non dans
//  emscripten_set_main_loop : la pile « ombre » d'Emscripten (variables en mémoire
//  linéaire) est partagée par toutes les entrées dans le wasm. Pendant la suspension,
//  le pointeur de pile reste au fond de la pile suspendue, et les appels ré-entrants
//  (rappels clavier, neost_web_park_due) empilent EN DESSOUS. Une frame wasm sous
//  l'export (la boucle C d'emscripten_set_main_loop) remettrait au contraire le
//  pointeur en haut en sortant : les appels suivants écraseraient la pile suspendue.
//
//  Navigateur sans JSPI (ou page ?fiber=0) : boucle classique, le blit HOG d'un seul
//  tenant (l'onglet se fige le temps du blit).
// =============================================================================
EM_JS(void, neost_jspi_start_loop, (), {
    const tick = Module.neostTickPromising;
    let busy = false, dead = false, chained = false;
    Module.neostParkBudget = 0;
    Module.neostHalted = false;
    // Rattrapage par tâches : chaque tour joue UNE trame (FramePacer::runStep) ; si la
    // suivante est déjà due, elle part dans une nouvelle tâche (MessageChannel, sans le
    // délai minimal de setTimeout) au lieu d'attendre le prochain requestAnimationFrame.
    // Entre deux tâches, le navigateur affiche et livre les entrées ; le premier tour
    // après chaque rAF téléverse l'image (neostShowDue, mainLoopBody). Avant, un hôte
    // juste sous le temps réel jouait 4 trames d'un bloc par tour rAF et n'en montrait
    // que la dernière : 14 images/s sur le bureau de la Workstation, 57 depuis, au même
    // débit de son (docs/PERFORMANCE.md § 10).
    const chain = new MessageChannel();
    chain.port1.onmessage = () => { chained = false; turn(); };
    // Démarrage accéléré de la Workstation (Module.neostFast, posé par wsNotify) : chaque
    // trame est due, les tâches s'enchaînent sans attendre l'horloge. Garde : pas plus de
    // 100 ms sans tour rAF, pour que l'onglet affiche et reçoive les entrées (une touche
    // ou un clic rend le rythme réel).
    let rafAt = performance.now();
    function next() {
        const now = performance.now();
        if (Module.neostFast && now - rafAt > 100) return;
        if (!chained && !dead && !Module.neostHalted && Module._neost_web_step_due(now)) {
            chained = true;
            chain.port2.postMessage(0);
        }
    }
    Module.neostShowDue = true;
    function frame() {
        requestAnimationFrame(frame);
        rafAt = performance.now();
        Module.neostShowDue = true;   // une image peut être affichée : le prochain tour la téléverse
        if (dead || Module.neostHalted) return;
        if (busy) {
            // Instruction garée : relancée quand la trame suivante est due. Jusqu'à
            // 4 trames par tour en rattrapage (FramePacer::kMaxCatchUp) : celle-ci,
            // puis 3 de plus que neost_jspi_park (core/EmuFiber.cpp) enchaîne sans
            // attendre tant qu'elles sont déjà dues.
            const budget = Module.neostParkResolve ? Module._neost_web_park_due(performance.now()) : 0;
            if (budget) {
                Module.neostParkBudget = budget - 1;
                const r = Module.neostParkResolve;
                Module.neostParkResolve = null;
                r();
            }
            return;
        }
        if (chained) return;          // une trame due part déjà dans sa propre tâche
        turn();
    }
    function turn() {
        if (busy || dead || Module.neostHalted) return;
        // Tour ordinaire : une trame due au plus (runDueFrames) ; pas de budget hérité
        // d'un tour précédent pour une instruction qui se garerait pendant celui-ci.
        Module.neostParkBudget = 0;
        busy = true;
        // Trame en échec. Un piège wasm ou abort() (WebAssembly.RuntimeError) laisse
        // le runtime dans un état inconnu : arrêt définitif, rechargement demandé. Une
        // exception C++ ou JS remontée de la pile (garée ou non) coupe seulement
        // l'instruction en cours, comme un abandon : la machine reste arrêtée — rien
        // ne tourne sur un état à moitié exécuté — jusqu'à un ordre qui le remplace
        // (reset, ROM, moniteur : whenUnparked remet neostHalted). EmuFiber a remis
        // parked_ (garde RAII de yield) : ces ordres s'appliquent sur-le-champ.
        // Avant, busy restait vrai dans les deux cas : la boucle ne relançait plus la
        // trame, et seule une page rechargée repartait (mesuré, check_web_jspi.mjs).
        tick().then(() => { busy = false; next(); }, (e) => {
            console.error('[web] frame failed:', e);
            busy = false;
            if (e instanceof WebAssembly.RuntimeError) {
                dead = true;
                if (Module.onAbort) Module.onAbort(String(e));
                return;
            }
            Module.neostHalted = true;
            if (Module.onFrameFailed) Module.onFrameFailed(String(e));
        });
    }
    requestAnimationFrame(frame);
});

// =============================================================================
//  API exportée vers le JavaScript de la page (shell HTML).
// =============================================================================
// Modèles (core/MachinePresets.hpp) : aides des exports neost_preset_* plus bas.
static const neost::MachinePreset* presetAt(int i) {
    std::size_t n = 0;
    const neost::MachinePreset* all = neost::machinePresets(n);
    return (i >= 0 && std::size_t(i) < n) ? &all[i] : nullptr;
}
// Paramètres d'URL du modèle i : machine, mem, ttram, monitor/mono, falconcpu, mhz, profile.
static std::string presetQuery(const neost::MachinePreset& p) {
    std::string q = std::string("machine=") + machineName(p.machine) + "&mem=" + p.mem;
    if (p.fastRamMiB > 0) q += "&ttram=" + std::to_string(p.fastRamMiB) + "m";
    if (const char* fm = neost::presetFalconMonitorId(p.monitor)) q += std::string("&monitor=") + fm;
    q += p.monitor == neost::PresetMonitor::Mono ? "&mono=1" : "&mono=0";
    if (neost::presetHasFpuSocket(p)) q += p.fpu ? "&fpu=1" : "&fpu=0";
    if (p.machine == MachineType::Falcon && p.falconBootMode) {
        char vm[8];
        std::snprintf(vm, sizeof vm, "%04x", unsigned(p.falconBootMode));
        q += std::string("&vmode=") + vm;
    }
    if (p.machine == MachineType::Falcon && p.falconCpu != FalconCpu::Mc68030)
        q += std::string("&falconcpu=") + falconCpuName(p.falconCpu) + "&mhz=" + std::to_string(p.falconMhz);
    q += std::string("&profile=") + p.id;
    return q;
}
// ROM de démarrage : argv[1] (démo), sinon l'EmuTOS de la machine, ou le TOS du modèle
// choisi (?profile=). Appelée deux fois avec les mêmes entrées : par la page AVANT main()
// (neost_pick_boot_rom), pour télécharger cette ROM-là, puis par main(). Les ROM candidates
// d'un modèle viennent du manifeste de la page (chemin, taille, en-tête), pas d'un readdir :
// /roms ne contient que ce qui a déjà été téléchargé.
static std::string pickBootRom(const char* argvRom, const neost::MachinePreset* preset, bool workstation,
                        MachineType machType) {
    const bool wantsSte     = (machType == MachineType::Ste);
    const bool wantsMegaSte = (machType == MachineType::MegaSte);
    std::string romPath = workstation ? "/roms/etos512us.img" : argvRom ? std::string(argvRom)
        : machineHas68030(machType) ? "/roms/etos512us.img"
        : (wantsSte || wantsMegaSte ? "/roms/etos256us.img"
                                    : "/roms/etos192us.img");
    // Modèle choisi (?profile=) sans ROM imposée : son TOS d'Atari d'origine s'il est dans
    // /roms (build local), sinon l'EmuTOS de sa taille (core/MachinePresets.hpp,
    // pickTosForPreset), au pays de la ROM par défaut (US).
    if (!argvRom && preset && !workstation) {
        // Catalogue de la page : « chemin\ttaille\ten-tête hexadécimal (0x30 octets) » par ligne.
        const int n = EM_ASM_INT({
            Module.neostRomCatalogText = window.neostRomCatalog ? window.neostRomCatalog() : '';
            return lengthBytesUTF8(Module.neostRomCatalogText) + 1;
        });
        std::string text(std::size_t(n), '\0');
        EM_ASM({ stringToUTF8(Module.neostRomCatalogText, $0, $1); delete Module.neostRomCatalogText; },
               text.data(), n);
        text.resize(std::strlen(text.c_str()));
        std::vector<std::pair<std::string, neost::TosInfo>> cands;
        std::size_t pos = 0;
        while (pos < text.size()) {
            std::size_t end = text.find('\n', pos);
            if (end == std::string::npos) end = text.size();
            const std::string line = text.substr(pos, end - pos);
            pos = end + 1;
            const std::size_t t1 = line.find('\t'), t2 = line.find('\t', t1 == std::string::npos ? t1 : t1 + 1);
            if (t1 == std::string::npos || t2 == std::string::npos) continue;
            const std::string hex = line.substr(t2 + 1);
            uint8_t head[0x30] = {};
            std::size_t got = 0;
            for (; got < sizeof head && 2 * got + 1 < hex.size(); ++got)
                head[got] = uint8_t(std::strtoul(hex.substr(2 * got, 2).c_str(), nullptr, 16));
            neost::TosInfo t;
            if (!neost::readTosInfo(head, got, t)) continue;
            t.size = std::size_t(std::strtoull(line.substr(t1 + 1, t2 - t1 - 1).c_str(), nullptr, 10));
            cands.emplace_back(line.substr(0, t1), t);
        }
        std::sort(cands.begin(), cands.end(),
                  [](const auto& a, const auto& b) { return a.first < b.first; });
        std::vector<neost::TosInfo> infos;
        const neost::TosInfo* def = nullptr;
        for (const auto& c : cands) infos.push_back(c.second);
        for (std::size_t k = 0; k < cands.size(); ++k)
            if (cands[k].first == romPath) def = &infos[k];
        const int i = neost::pickTosForPreset(*preset, def, infos);
        if (i >= 0) romPath = cands[std::size_t(i)].first;
    }
    return romPath;
}

extern "C" {

// Un tour de boucle sous JSPI (appelé par la page via WebAssembly.promising) : seul
// contexte où la pile wasm peut être suspendue.
EMSCRIPTEN_KEEPALIVE void neost_web_tick() {
    // RAII : une trame en échec (exception) ne laisse pas le drapeau levé.
    struct CanSuspend {
        CanSuspend() { EmuFiber::setHostCanSuspend(true); }
        ~CanSuspend() { EmuFiber::setHostCanSuspend(false); }
    } canSuspend;
    mainLoopBody();
    applyDeferred();
}

// Trame close pendant une instruction garée (appelé par EmuFiber::yield, juste avant
// la suspension) : comme la fin du lambda de runDueFrames puis presentFrame. Le retour
// arrière ne prend pas d'instantané d'une instruction garée (Rewind::onFrame l'ignore).
EMSCRIPTEN_KEEPALIVE void neost_web_parked_frame() {
    wsAfterFrame();
    wsBeforeFrame();
    touchFrameDone();
    produceAudioFrame();
    g_framePacer.advance(g_machine->frameCycles());
    presentFrame();
}

// Boucle JSPI : la trame suivante est-elle déjà due ? La page enchaîne alors un tour
// dans une nouvelle tâche (cf. neost_jspi_start_loop). Sans effet sur la cadence.
EMSCRIPTEN_KEEPALIVE int neost_web_step_due(double nowMs) {
    if (g_ws.poweredOff) return 0;
    return g_ws.fast || g_framePacer.dueNow(nowMs) ? 1 : 0;
}

// Instruction garée : la trame suivante est-elle due ? Les entrées sont relevées au
// passage (rAF continue de tourner pendant le blit).
EMSCRIPTEN_KEEPALIVE int neost_web_park_due(double nowMs) {
    pollHostInput();
    return g_framePacer.due(nowMs, g_machine->frameCycles()) ? g_framePacer.maxCatchUp() : 0;
}

// Reset À CHAUD (bouton RESET de la machine) : les puces repartent aux valeurs de
// reset, la RAM est CONSERVÉE — le TOS voit son « memvalid » intact et refait un
// boot court.
EMSCRIPTEN_KEEPALIVE void neost_reset() {
    if (g_machine) whenUnparked(warmBoot);
}

// Reset À FROID (power-cycle) : efface la ST-RAM, donc le TOS refait un boot
// COMPLET (re-détection mémoire, re-init OS). C'est ce que fait « Hard Reset »
// dans le GUI bureau (AppLoop.cpp) et « Redémarrer » dans le menu Android — le
// web était le seul frontend à ne pas l'exposer, alors même que son bouton
// s'annonçait « Cold reset of the machine ».
EMSCRIPTEN_KEEPALIVE void neost_hard_reset() {
    if (g_machine) whenUnparked(coldBoot);
}

// Charge une autre ROM TOS (déjà présente dans le FS virtuel) et redémarre À FROID,
// comme le changement de ROM du bureau (App::applyConfig : reconfigure, retour
// arrière vidé). Rend 1 si la ROM est chargée, 0 sinon — la machine reste alors
// INTACTE (ancienne ROM, ancien profil, aucun reset), et la page le dit.
EMSCRIPTEN_KEEPALIVE int neost_load_tos(const char* path) {
    if (!g_machine || !path) return 0;
    // Charger D'ABORD : Bus::loadTos refuse un fichier absent ou de taille invalide
    // AVANT de toucher à la ROM courante. Avant, l'échec était ignoré — le profil
    // avait déjà pu basculer, puis un reset relançait l'ancienne ROM sur une machine
    // hybride, sans un mot. reconfigure() ne touche pas à la ROM : l'ordre est libre.
    if (!g_machine->loadTos(path)) {
        std::fprintf(stderr, "[web] ROM not loadable: %s — previous ROM kept\n", path);
        return 0;
    }
    // Garde machine/TOS comme le GUI et le headless (adjustMachineForTos) : un
    // TOS ≤ 1.04 chargé sur STE/Mega STE (menu ROM du shell) haltait le CPU —
    // écran figé sans message. On bascule le profil comme les autres frontends.
    // Ajuster depuis la machine DEMANDÉE (pas la courante) : sinon la bascule
    // STE→ST d'un vieux TOS était définitive — recharger ensuite un TOS moderne
    // laissait la session en ST jusqu'au rechargement de la page.
    const MachineType adj = Machine::adjustMachineForTos(g_reqMachine, path);
    // Vidé dans TOUS les cas, comme le bureau : un instantané pris sous l'ancienne
    // ROM y ramènerait la RAM d'un autre OS sous la nouvelle.
    g_rewind.clear();
    neost::stkeys::setCountryFromTos(g_machine->bus.rom);   // pays clavier de la nouvelle ROM
    // Reconfiguration et reset après le déroulement d'une instruction garée (JSPI).
    whenUnparked([adj] {
        if (adj != g_machine->bus.machine)
            g_machine->reconfigure(g_machine->bus.ram.size(), CpuCore::Moira, adj);
        // À FROID : un reset() à chaud gardait la RAM de l'ancien OS et son
        // « memvalid » — le nouveau TOS faisait un boot court sur des variables
        // système qui ne sont pas les siennes.
        coldBoot();
    });
    return 1;
}

// mono != 0 → moniteur monochrome (haute résolution) ; sinon couleur (basse rés).
// Comme sur le matériel, le type de moniteur est lu au reset → on reset.
EMSCRIPTEN_KEEPALIVE void neost_set_mono(int mono) {
    if (!g_machine) return;
    g_machine->mfp.setColorMonitor(mono == 0);
    whenUnparked(warmBoot);
}

// Monte une image déjà écrite dans le FS virtuel (cf. shell : dépôt de fichier
// → FS.writeFile → neost_mount_disk) dans le lecteur A.
//   reset != 0 : puis redémarrage À FROID pour booter dessus (« Mount A: + Reset ») ;
//   reset == 0 : INSERTION À CHAUD, la machine continue — c'est ainsi qu'on change
//                de disquette en cours de partie (« insert disk 2 »), comme le menu
//                Android et la borne : le programme voit l'éjection puis l'insertion
//                (transition de la protection en écriture, cf. Fdc::loadImage).
// Même nom qu'avant, signature étendue : la liste EXPORTED_FUNCTIONS
// (CMakeLists.txt) n'a pas à changer. Un ancien appel à un seul argument reçoit
// reset = 0 (JS → wasm : argument manquant = 0) — le shell passe donc TOUJOURS les deux.
// Rend 1 si l'image est montée, 0 sinon (rien n'est alors redémarré).
EMSCRIPTEN_KEEPALIVE int neost_mount_disk(const char* path, int reset) {
    if (!g_machine || !path) return 0;
    const bool ok = g_machine->fdc.loadImage(path, 0);
    announceDriveA();
    if (!ok) return 0;
    // Boot à FROID, comme le montage à chaud du GUI bureau (AppLoop.cpp pose
    // reqHardReset). Un reset à chaud laisse la RAM de la session précédente et
    // son « memvalid » : le TOS saute le boot complet, et une démo chargée par
    // dessus les restes d'une autre peut démarrer de travers.
    if (reset) whenUnparked(coldBoot);
    return 1;
}

// --- Disque dur et lecteur de CD-ROM du TT et du Falcon --------------------------
// Image déposée par l'utilisateur dans le FS virtuel (shell : FS.writeFile, comme une
// disquette). Disque dur : cible SCSI 0 du TT, IDE maître du Falcon ; le TOS ne sonde le bus
// qu'au démarrage → boot à froid. L'Atari écrit dans l'image (elle ne vit que dans la page).
// Rend 1 si monté, 0 sinon (machine sans ce port, image refusée).
EMSCRIPTEN_KEEPALIVE int neost_mount_hd(const char* path) {
    if (!g_machine || !path) return 0;
    Machine& m = *g_machine;
    const MachineType t = m.machineType();
    bool ok = false;
    if (t == MachineType::Tt) { m.bus.ttScsi.unmount(0); ok = m.bus.ttScsi.mount(path, 0); }
    else if (t == MachineType::Falcon) { m.ide.unmount(0); ok = m.ide.mount(0, path); }
    std::fprintf(stderr, "[web] hard disk %s: %s\n", ok ? "mounted" : "refused", path);
    if (ok) whenUnparked(coldBoot);
    return ok ? 1 : 0;
}
EMSCRIPTEN_KEEPALIVE void neost_eject_hd() {
    if (!g_machine) return;
    g_machine->bus.ttScsi.unmount(0);
    g_machine->ide.unmount(0);
    whenUnparked(coldBoot);
}
// Disque compact (.iso, ou .cue avec ses .bin dans le même dossier) dans le lecteur SCSI ID 6,
// celui des exemples de MetaDOS. Premier disque : le lecteur se branche et la machine
// redémarre (rend 2) ; ensuite le disque change à chaud, l'invité voit l'unit attention
// (rend 1). 0 : refusé (machine sans SCSI, image illisible, tiroir verrouillé par l'Atari).
constexpr int kWebCdScsiId = 6;
EMSCRIPTEN_KEEPALIVE int neost_insert_cd(const char* path) {
    if (!g_machine || !path) return 0;
    Machine& m = *g_machine;
    if (m.machineType() != MachineType::Tt && m.machineType() != MachineType::Falcon) return 0;
    if (m.bus.ttScsi.cdRomId() < 0) {
        if (!m.bus.ttScsi.mountedPath(kWebCdScsiId).empty() || !m.connectScsiCdRom(kWebCdScsiId, path)) return 0;
        whenUnparked(coldBoot);
        return 2;
    }
    return m.changeScsiCdRom(path) ? 1 : 0;
}
EMSCRIPTEN_KEEPALIVE int neost_eject_cd() {
    return g_machine && g_machine->bus.ttScsi.cdRomId() >= 0 && g_machine->changeScsiCdRom(std::string()) ? 1 : 0;
}

// Monte une image dans le lecteur B (secondaire) — pas de reset (B ne boote pas).
EMSCRIPTEN_KEEPALIVE int neost_mount_disk_b(const char* path) {
    return g_machine && path && g_machine->fdc.loadImage(path, 1);
}

// --- NeoST Workstation (page) : réglage du démarrage accéléré, arrêt propre ---------
// Réglage « Fast start » de la page, appliqué au démarrage en cours s'il n'a pas fini.
EMSCRIPTEN_KEEPALIVE void neost_ws_set_fast(int on) {
    g_ws.fastWanted = on != 0;
    if (!on) wsSetFast(false, "fast start turned off");
    else if (g_ws.boot.booting() && !g_ws.userInput && !g_ws.fast) {
        g_ws.fast = true;
        wsNotify();
    }
}
// Demande l'arrêt à XaAES (Ctrl+Alt+H, puis O). Rend 1 si l'arrêt part, 0 si la Workstation
// démarre encore (XaAES pas encore là) ou s'arrête déjà, -1 hors Workstation ou éteinte.
EMSCRIPTEN_KEEPALIVE int neost_ws_shutdown() {
    if (!g_workstation || g_ws.poweredOff) return -1;
    if (!wsXaaesUp() || g_ws.shutdown.active()) return 0;
    g_ws.fast = false;                         // l'invité peut poser une question : rythme réel
    g_ws.shutdown.start();
    g_ws.shutT0 = emscripten_get_now();
    std::fprintf(stderr, "[workstation] shutdown requested: Ctrl+Alt+H to XaAES, then OK\n");
    wsNotify();
    return 1;
}
// Arrêt bloqué : 0 annule, 1 réessaie (alerte jamais vue), 2 attend encore (garde relancée).
EMSCRIPTEN_KEEPALIVE void neost_ws_shutdown_answer(int what) {
    if (!g_workstation) return;
    if (what == 1) {
        g_ws.shutdown.start();
        g_ws.shutT0 = emscripten_get_now();
    } else if (what == 2) {
        g_ws.shutdown.keepWaiting();
    } else {
        g_ws.shutdown.cancel();
    }
    wsNotify();
}
// Machine éteinte par FreeMiNT : remise sous tension (démarrage à froid).
EMSCRIPTEN_KEEPALIVE void neost_ws_restart() {
    if (!g_workstation || !g_ws.poweredOff) return;
    g_ws.poweredOff = false;
    whenUnparked(coldBoot);
}

// --- Vrai processeur du clavier (HD6301) ----------------------------------------------
// La ROM du clavier appartient à Atari : la page ne la livre jamais. L'utilisateur fournit
// SON fichier ; la page l'écrit dans le FS de la page, appelle neost_set_ikbd_rom, puis
// l'efface (le cœur garde sa copie). Reconnue comme au bureau et au headless : 4 096
// octets et le CRC-32 de la seule version connue (Ikbd::isMcuRom). Le clavier redémarre ;
// l'anneau du retour arrière est vidé (ses états portent l'autre réglage, refusés au
// rechargement : « keyboard processor: same ROM setting required »).
// Rend 1 si le vrai processeur tourne, 0 si le fichier est refusé (clavier inchangé).
EMSCRIPTEN_KEEPALIVE int neost_set_ikbd_rom(const char* path) {
    if (!g_machine || !path) return 0;
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return 0;
    std::vector<uint8_t> rom(8192);
    const std::size_t n = std::fread(rom.data(), 1, rom.size(), f);
    std::fclose(f);
    rom.resize(n);
    if (!Ikbd::isMcuRom(rom.data(), rom.size())) {
        std::fprintf(stderr, "[web] keyboard ROM refused: %zu bytes, not the 4 KB HD6301V1 ROM of the Atari ST\n", n);
        return 0;
    }
    whenUnparked([rom = std::move(rom)] {
        g_machine->ikbd.removeMcu();
        g_machine->ikbd.setMcuRom(rom.data(), rom.size());
        g_rewind.clear();
        std::fprintf(stderr, "[web] keyboard: real HD6301 processor (LLE)\n");
    });
    return 1;
}
// Retour au clavier simulé (HLE), clavier redémarré.
EMSCRIPTEN_KEEPALIVE void neost_remove_ikbd_rom() {
    if (!g_machine || !g_machine->ikbd.hasMcu()) return;
    whenUnparked([] {
        g_machine->ikbd.removeMcu();
        g_rewind.clear();
        std::fprintf(stderr, "[web] keyboard: simulated (HLE)\n");
    });
}
EMSCRIPTEN_KEEPALIVE int neost_ikbd_lle() { return g_machine && g_machine->ikbd.hasMcu() ? 1 : 0; }

// Éjecte la disquette du lecteur A (0) ou B (1), à chaud : la page s'en sert pour
// « Forget this floppy » avant d'effacer l'image. A: vide est annoncé à la page.
EMSCRIPTEN_KEEPALIVE void neost_eject_disk(int drive) {
    if (!g_machine) return;
    g_machine->fdc.eject(drive ? 1 : 0);
    if (!drive) announceDriveA();
}

// Dossier du système de fichiers virtuel (Module.FS). Le montage et le reset
// à froid sont indivisibles côté invité, même si une instruction est garée.
// Renvoie 1 si l'ordre est appliqué ou différé, 0 si le montage est refusé
// aussitôt. Un échec différé redémarre sur le montage précédent.
EMSCRIPTEN_KEEPALIVE int neost_set_gemdos(const char* dir, int writeProtect) {
    if (!g_machine) return 0;
    std::string path;
    if (dir && *dir) {
        std::error_code error;
        const auto absolute = std::filesystem::absolute(dir, error);
        if (error || !std::filesystem::is_directory(absolute, error)) {
            std::fprintf(stderr, "[web] GEMDOS folder not found: %s\n", dir);
            return 0;
        }
        path = absolute.string();
    }
    return replaceWhenUnparked([path = std::move(path), readOnly = writeProtect != 0] {
        auto& gemdos = g_machine->gemdos;
        if (path.empty()) gemdos.unmount();
        else if (!gemdos.setDirectory(path)) return false;
        gemdos.setWriteProtect(readOnly);
        g_rewind.clear();
        coldBoot();
        return true;
    });
}

// Le shell a déjà copié les fichiers dans MEMFS. Résout le nom réel visible
// depuis le bureau, même si plusieurs noms hôtes partagent le même début.
EMSCRIPTEN_KEEPALIVE const char* neost_gemdos_atari_path(const char* root, const char* relative) {
    static std::string path;
    path = g_machine && root && relative ? g_machine->gemdos.atariPathForHost(root, relative) : "";
    return path.c_str();
}

// Prépare le chemin Atari pour le prochain démarrage à froid. Vide/NULL efface
// la demande. À ce stade, la cartouche et l'INF de la session restent intacts.
EMSCRIPTEN_KEEPALIVE int neost_set_autostart(const char* program) {
    if (!g_machine) return 0;
    if (!program || !*program) {
        g_autoStartProgram.clear();
        return 1;
    }
    auto normalized = GemdosHd::normalizeAutoStartProgram(program);
    if (normalized.empty()) return 0;
    g_autoStartProgram = std::move(normalized);
    return 1;
}

// Arme la trace pour le prochain démarrage. Aucun tampon alloué dans le moteur.
EMSCRIPTEN_KEEPALIVE void neost_set_falcon_trace(unsigned frames, unsigned detail) {
    if (!g_machine || frames > 100000) return;
    // Même origine des calendriers que dans main_headless, avant la première trame.
    // Les secondes émulées continuent ensuite de défiler normalement.
    if (frames) g_machine->freezeHostClocks();
    g_machine->bus.falconTrace.configure(frames, detail);
}

// Émulation joystick au clavier (flèches + Alt droit) : enabled != 0 active,
// port = 0/1 (défaut 1 = port « jeux »). Les manettes physiques (API Gamepad du
// navigateur) sont toujours scrutées, indépendamment de ce réglage.
EMSCRIPTEN_KEEPALIVE void neost_set_kbd_joystick(int enabled, int port) {
    g_kbdJoy     = (enabled != 0);
    g_kbdJoyPort = (port == 0) ? 0 : 1;
}

// Zone morte centrale des sticks analogiques (anti-drift), fraction [0,0.95].
// Le D-pad numérique n'est pas concerné.
EMSCRIPTEN_KEEPALIVE void neost_set_joy_deadzone(float dz) {
    if (!(dz == dz)) return;                       // NaN venu de la page : ignoré
    g_joyDeadzone = (dz < 0.0f) ? 0.0f : (dz > 0.95f ? 0.95f : dz);
}

// --- Sortie audio pilotée par la page ---------------------------------------
// La page ouvre la sortie une fois son AudioContext créé (elle seule connaît la
// fréquence réelle : 48 000 chez les uns, 44 100 chez les autres) et annonce le
// coussin qu'elle tient. Tant que ce n'est pas fait, rien n'est produit — mais les
// horodatages sont drainés à chaque trame (cf. produceAudioFrame).
// Zoom adaptatif (cadrage sur la zone active) — actif par défaut, cf. g_autoZoom.
// Le couper redonne le buffer entier, bordures noires comprises.
EMSCRIPTEN_KEEPALIVE void neost_set_auto_zoom(int on) { g_autoZoom = (on != 0); }

EMSCRIPTEN_KEEPALIVE void neost_audio_open(int rate, int cushionMs, float midiGain, int sinkPaces) {
    if (rate <= 0) return;
    // La banque GM n'est là qu'une fois téléchargée (premier octet MIDI, cf. neost_midi_ready).
    std::error_code ec;
    if (!g_midiSynth.isOpen() && std::filesystem::is_regular_file(kGmBank, ec)
        && !g_midiSynth.open(kGmBank, uint32_t(rate)))
        std::fprintf(stderr, "[gm] %s\n", g_midiSynth.lastError().c_str());
    g_midiSynth.setGain(midiGain >= 0.0f && midiGain <= 1.0f ? midiGain : 0.9f);
    if (cushionMs < 20)  cushionMs = 20;
    if (cushionMs > 250) cushionMs = 250;
    g_audioRate     = static_cast<uint32_t>(rate);
    g_cushionFrames = rate * cushionMs / 1000;
    g_audioSinkPaces = sinkPaces != 0;
    g_pacer.reset();
    g_queuedFrames  = 0;
    std::fprintf(stderr, "[web] audio out: %d Hz stereo, cushion %d ms (%d frames)\n",
                 rate, cushionMs, g_cushionFrames);
}

// Banque GM arrivée dans le FS (téléchargée par la page au premier octet MIDI, cf.
// window.neostMidiWanted) : le synthé s'ouvre avec les réglages de voie reçus pendant
// l'attente (GmSynth::byteAt), sans les notes de cette période. Rend 1 si le synthé joue.
// Sortie audio pas encore ouverte : neost_audio_open l'ouvrira.
EMSCRIPTEN_KEEPALIVE int neost_midi_ready() {
    if (g_midiSynth.isOpen()) return 1;
    if (g_audioRate == 0) return 0;
    if (!g_midiSynth.open(kGmBank, g_audioRate)) {
        std::fprintf(stderr, "[gm] %s\n", g_midiSynth.lastError().c_str());
        return 0;
    }
    return 1;
}

// ROM de démarrage que main() chargera (cf. pickBootRom) : la page la télécharge avant
// d'appeler main(). `argvRom` : la ROM de la démo, ou vide.
EMSCRIPTEN_KEEPALIVE const char* neost_pick_boot_rom(const char* argvRom) {
    static std::string out;
    char profBuf[32] = "", machBuf[16] = "st";
    EM_ASM({
        var p = new URLSearchParams(location.search);
        stringToUTF8(p.get('profile') || '', $0, 32);
        stringToUTF8(p.get('machine') || 'st', $1, 16);
    }, profBuf, machBuf);
    const auto* preset = profBuf[0] ? neost::findMachinePreset(profBuf) : nullptr;
    const bool ws = preset && !std::strcmp(profBuf, kOceanProfile);
    out = pickBootRom(argvRom && *argvRom ? argvRom : nullptr, preset, ws,
                      ws ? preset->machine : parseMachine(machBuf));
    return out.c_str();
}

// Ferme la sortie (onglet muet, échec Web Audio) : la production s'arrête, le cœur
// continue de tourner. Rouvrir avec neost_audio_open repart d'un coussin neuf.
EMSCRIPTEN_KEEPALIVE void neost_audio_close() {
    g_audioRate = 0;
    g_queuedFrames = 0;
    g_midiSynth.close();
}

// La page annonce ce qu'il lui reste en file (frames par canal) : c'est l'entrée de
// l'asservissement de débit. `underruns` = compteur cumulé, pour le diagnostic.
EMSCRIPTEN_KEEPALIVE void neost_audio_set_queued(int frames, int underruns) {
    g_queuedFrames = frames < 0 ? 0 : frames;
    g_audioUnderruns = uint32_t(underruns);
    // Garder le décompte exact, y compris le dernier incident d’une rafale.
    static uint32_t reported = 0;
    static double nextReport = 0;
    if (reported != g_audioUnderruns && emscripten_get_now() >= nextReport) {
        std::fprintf(stderr, "[web] audio underrun (total %u, +%u) — %d frames queued\n",
                     g_audioUnderruns, g_audioUnderruns - reported, g_queuedFrames);
        reported = g_audioUnderruns;
        nextReport = emscripten_get_now() + 5000.0;
    }
}

// Volume maître utilisateur (0..1), appliqué en rampe au mix final. Indépendant du
// LMC1992 ÉMULÉ, qui appartient à la machine.
// Retour arrière : on != 0 l'arme, 0 l'éteint et vide l'anneau.
EMSCRIPTEN_KEEPALIVE void neost_set_rewind(int on) {
    g_rewind.setBudget(kWebRewindBudget);
    g_rewind.setEnabled(on != 0);
}
// Recule d'environ une seconde ; 1 si c'est fait, 0 sinon (raison sur la console).
EMSCRIPTEN_KEEPALIVE int neost_rewind() { return stepRewind(); }

EMSCRIPTEN_KEEPALIVE void neost_set_volume(float v) {
    if (!(v == v)) return;                         // NaN : passait le clamp et sortait à pleine échelle
    g_masterVol = v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}
EMSCRIPTEN_KEEPALIVE float neost_get_volume() { return g_masterVol; }

// --- Dongles (page « Dongles » du shell) --------------------------------------
// Clé du port cartouche et un périphérique par port, comme la page Dongles du
// bureau et celle du menu Android. Les libellés et la compatibilité des connecteurs
// viennent du cœur (io/PortDevices, io/DongleTable) : le shell n'en recopie rien.
// Brancher ne redémarre pas — le logiciel sonde sa clé quand il le veut. Appliqué
// hors instruction garée (whenUnparked) : la clé cartouche s'accroche au Bus.

// Libellé de la clé cartouche `m` (ordre de CartridgeKey::Model), nullptr au-delà.
EMSCRIPTEN_KEEPALIVE const char* neost_cart_key_label(int m) {
    if (m < 0 || m >= neost::kCartKeyModelCount) return nullptr;
    return neost::cartKeyLabel(CartridgeKey::Model(m));
}
EMSCRIPTEN_KEEPALIVE int neost_port_device_count() { return int(PortDevices::Device::Count); }
// Libellé du périphérique `dev` sur le port `port` ("" s'il n'y va pas : seul le port
// que sonde son logiciel le reçoit, PortDevices::fits).
EMSCRIPTEN_KEEPALIVE const char* neost_port_device_label(int port, int dev) {
    static std::string s;
    s.clear();
    if (port < 0 || port >= int(PortDevices::Port::Count) || dev < 0 || dev >= int(PortDevices::Device::Count))
        return s.c_str();
    const auto p = PortDevices::Port(port);
    const auto d = PortDevices::Device(dev);
    if (!PortDevices::fits(p, d)) return s.c_str();
    s = PortDevices::label(d);
    return s.c_str();
}
EMSCRIPTEN_KEEPALIVE void neost_set_cart_key(int m) {
    if (!g_machine || m < 0 || m >= neost::kCartKeyModelCount) return;
    whenUnparked([m] { g_machine->setDongle(CartridgeKey::Model(m)); });
}
EMSCRIPTEN_KEEPALIVE void neost_plug_port(int port, int dev) {
    if (!g_machine || port < 0 || port >= int(PortDevices::Port::Count)
        || dev < 0 || dev >= int(PortDevices::Device::Count)) return;
    whenUnparked([port, dev] { g_machine->plugPort(PortDevices::Port(port), PortDevices::Device(dev)); });
}
EMSCRIPTEN_KEEPALIVE void neost_press_port_button() {
    if (g_machine) whenUnparked([] { g_machine->pressPortButton(); });
}
// Branchements au format partagé avec Android (io/DongleTable.hpp, formatDongleSetup) :
// la page les range dans localStorage et les rend au chargement suivant.
EMSCRIPTEN_KEEPALIVE const char* neost_get_dongles() {
    static std::string s;
    neost::DongleSetup d;
    if (g_machine) {
        d.key = g_machine->dongle.model();
        for (int p = 0; p < int(PortDevices::Port::Count); ++p)
            d.dev[p] = g_machine->ports.at(PortDevices::Port(p));
    }
    s = neost::formatDongleSetup(d);
    return s.c_str();
}
// Rebranche ce que `text` décrit ; rend le nombre d'emplacements occupés. Un texte
// abîmé ne branche que ce qu'il décrit correctement (parseDongleSetup).
EMSCRIPTEN_KEEPALIVE int neost_set_dongles(const char* text) {
    if (!g_machine || !text) return 0;
    const neost::DongleSetup d = neost::parseDongleSetup(text);
    int n = d.key != CartridgeKey::Model::None ? 1 : 0;
    for (int p = 0; p < int(PortDevices::Port::Count); ++p) n += d.dev[p] != PortDevices::Device::None ? 1 : 0;
    whenUnparked([d] {
        g_machine->setDongle(d.key);
        for (int p = 0; p < int(PortDevices::Port::Count); ++p)
            g_machine->plugPort(PortDevices::Port(p), d.dev[p]);
    });
    return n;
}
EMSCRIPTEN_KEEPALIVE int neost_get_cart_key() { return g_machine ? int(g_machine->dongle.model()) : 0; }
EMSCRIPTEN_KEEPALIVE int neost_get_port_device(int port) {
    if (!g_machine || port < 0 || port >= int(PortDevices::Port::Count)) return 0;
    return int(g_machine->ports.at(PortDevices::Port(port)));
}

// --- Save-states téléchargeables ----------------------------------------------
// Le bureau a un slot fichier (Ctrl+Alt+F5 / Ctrl+Alt+F7) ; le navigateur n'a pas de disque durable : la
// page télécharge l'état en fichier .state et le recharge par dépôt sur l'écran. Rien ne
// quitte la machine de l'utilisateur. Idée reprise de la copie ajfarrell75/atarist1
// (2026-09-05), réécrite sur les garde-fous actuels (instruction garée, en-tête validé).
// Depuis le 2026-11-24, l'état est AUTONOME (Machine::saveStateWithMedia) : il porte le
// contenu des deux lecteurs. Une disquette déposée vit dans le FS de la page et
// disparaît au rechargement : la reprise la recrée depuis l'état (recreateMissing). Un
// .state nu, d'avant ou du bureau, se recharge toujours (même image dans A: requise).
static std::string g_stateError;   // motif du dernier refus, en anglais (interface)

// Motif du dernier refus de neost_save_state / neost_load_state.
EMSCRIPTEN_KEEPALIVE const char* neost_state_error() { return g_stateError.c_str(); }

// Sérialise la machine et remet les octets à la page (window.neostOnStateSaved), qui
// en fait un téléchargement. Rend 1 si l'état est livré, 0 sinon (motif :
// neost_state_error). Refusé pendant un blit HOG garé (Machine::kParkedReason) : la
// trame n'est pas close, il n'y a pas d'état cohérent à prendre.
EMSCRIPTEN_KEEPALIVE int neost_save_state() {
    g_stateError.clear();
    if (!g_machine) { g_stateError = "The machine is not running"; return 0; }
    g_machine->lastStateError_.clear();
    std::vector<uint8_t> st;
    if (!g_machine->saveStateWithMedia(st)) {
        g_stateError = g_machine->lastStateError().empty() ? "Cannot serialize the machine"
                                                           : g_machine->lastStateError();
        return 0;
    }
    EM_ASM({
        if (window.neostOnStateSaved) window.neostOnStateSaved(HEAPU8.slice($0, $0 + $1));
    }, st.data(), int(st.size()));
    return 1;
}

// Restaure un état que la page a écrit dans le FS virtuel (fichier supprimé ensuite).
// L'en-tête (machine, RAM, ROM exacte, cartouche, dongles, CRC) est validé AVANT de
// toucher à la session : un état refusé laisse la machine intacte. Rend 0 si refusé
// (motif : neost_state_error), 1 si accepté — appliqué tout de suite, ou à la fin du
// déroulement d'une instruction garée (comme un changement de ROM : l'état remplace
// tout, l'instruction coupée ne compte plus). Le résultat de l'application arrive par
// window.neostOnStateLoaded(ok, motif).
EMSCRIPTEN_KEEPALIVE int neost_load_state(const char* path) {
    g_stateError.clear();
    if (!g_machine || !path) { g_stateError = "The machine is not running"; return 0; }
    // Lu d'un bloc dans le tas : pas de tampon sur la pile. La pile d'Emscripten fait
    // 64 Ko par défaut, et un tampon de 64 Ko y écrasait les globales voisines (mesuré :
    // le changement de ROM suivant mourait dans le constructeur de std::ifstream).
    std::vector<uint8_t> data;
    if (std::FILE* f = std::fopen(path, "rb")) {
        if (std::fseek(f, 0, SEEK_END) == 0) {
            const long n = std::ftell(f);
            if (n > 0 && static_cast<unsigned long>(n) <= 64UL * 1024 * 1024 + g_machine->bus.ttRam.size()
                && std::fseek(f, 0, SEEK_SET) == 0) {
                data.resize(std::size_t(n));
                if (std::fread(data.data(), 1, data.size(), f) != data.size()) data.clear();
            }
        }
        std::fclose(f);
    }
    std::remove(path);
    if (data.empty()) { g_stateError = "Cannot read the state file"; return 0; }
    g_machine->lastStateError_.clear();
    const bool withMedia = Machine::isStateWithMedia(data.data(), data.size());
    const bool headerOk = withMedia ? g_machine->stateWithMediaHeaderOk(data.data(), data.size())
                                    : g_machine->stateHeaderOk(data.data(), data.size());
    if (!headerOk) {
        g_stateError = g_machine->lastStateError().empty() ? "Not a NeoST state file"
                                                           : g_machine->lastStateError();
        return 0;
    }
    whenUnparked([d = std::move(data), withMedia] {
        g_machine->lastStateError_.clear();
        const bool ok = keepingHeldInput([&] {
            return withMedia ? g_machine->loadStateWithMedia(d.data(), d.size(), /*recreateMissing=*/true)
                             : g_machine->loadState(d.data(), d.size());
        });
        const std::string why = ok ? std::string() : g_machine->lastStateError();
        std::printf("[state] load %s%s%s\n", ok ? "OK" : "FAILED", ok ? "" : " : ", why.c_str());
        announceDriveA();
        EM_ASM({
            if (window.neostOnStateLoaded) window.neostOnStateLoaded($0, UTF8ToString($1));
        }, ok ? 1 : 0, why.c_str());
    });
    return 1;
}

// Capture de la vue affichée, livrée par window.neostOnScreenshot(rgba, w, h). Entre
// deux tours de boucle, la dernière trame close est encore dans le Shifter : capture
// immédiate. Instruction garée : le Shifter dessine déjà la trame suivante, la capture
// attend donc la prochaine trame présentée.
EMSCRIPTEN_KEEPALIVE void neost_screenshot() {
    if (!g_machine) return;
    if (g_machine->parkedInInstruction()) g_shotPending = true;
    else deliverScreenshot();
}

// --- Commandes tactiles --------------------------------------------------------
// Souris, joystick et clavier à l'écran de la page (web/shell.html), sur le modèle de
// l'APK Android. Idée de départ : la copie ajfarrell75/atarist1 (2026-09-06/14).

// Mouvement relatif (unités IKBD, déjà mises à l'échelle par la page), boutons tenus.
EMSCRIPTEN_KEEPALIVE void neost_set_mouse_capture(int captured) {
    if (g_window) setMouseCaptured(g_window, captured != 0);
}

EMSCRIPTEN_KEEPALIVE void neost_touch_mouse(int dx, int dy) {
    if (!g_machine) return;
    dx = neost::mousescale::step(dx, g_touchScale, g_touchAccX);
    dy = neost::mousescale::step(dy, g_touchScale, g_touchAccY);
    if (dx || dy)
        g_machine->mouseEvent(dx * MOUSE_X_SIGN, dy * MOUSE_Y_SIGN, touchLeft(), touchRight());
}

// Boutons de souris TENUS par la page (glisser-déposer GEM, tir maintenu).
EMSCRIPTEN_KEEPALIVE void neost_touch_buttons(int left, int right) {
    if (!g_machine) return;
    if (left || right) wsUserInput();
    g_touch.buttons(left != 0, right != 0);
    g_machine->mouseEvent(0, 0, touchLeft(), touchRight());
}

// Clic d'un tap, tenu neost::touchhold::kTapFrames trames puis relâché par touchFrameDone. Refusé
// (0) tant que le précédent court : un second tap dans le maintien l'écraserait, et le
// relâchement attendu ne viendrait jamais (constat de l'APK). Rend 1 si posé.
EMSCRIPTEN_KEEPALIVE int neost_touch_tap(int right) {
    if (!g_machine || !g_touch.tapStart(right != 0)) return 0;
    wsUserInput();
    g_machine->mouseEvent(0, 0, touchLeft(), touchRight());
    return 1;
}

// Touche du clavier à l'écran : scancode ST « make » (1..$72), appui ou relâchement.
// Par Machine::keyEvent, comme le clavier physique (un clavier USB NetUSBee suit).
EMSCRIPTEN_KEEPALIVE void neost_key_event(int scancode, int down) {
    if (!g_machine || scancode <= 0 || scancode > 0x72) return;
    if (down) wsUserInput();
    g_machine->keyEvent(uint8_t(scancode), down != 0);
}

// Joystick tactile : bits IKBD (haut $01, bas $02, gauche $04, droite $08, feu $80)
// sur le port `port` (0 ou 1), OR-és avec les manettes et le joystick clavier.
EMSCRIPTEN_KEEPALIVE void neost_set_touch_joystick(int bits, int port) {
    g_touch.setJoy(uint8_t(bits) & (stjoy::UP | stjoy::DOWN | stjoy::LEFT | stjoy::RIGHT | stjoy::FIRE));
    g_touchJoyPort = (port == 0) ? 0 : 1;
}

// Pays du TOS chargé (mot os_conf à $1C >> 1, codes de tos.h : 0 US, 1 DE, 2 FR…), pour
// les libellés du clavier à l'écran ; -1 si l'en-tête manque. Même lecture que
// stkeys::setCountryFromTos.
EMSCRIPTEN_KEEPALIVE int neost_tos_country() {
    if (!g_machine || g_machine->bus.rom.size() < 0x1E) return -1;
    const auto& r = g_machine->bus.rom;
    return ((r[0x1C] << 8) | r[0x1D]) >> 1;
}

// ROM chargée au démarrage : la page présélectionne celle-là dans son menu ROM.
EMSCRIPTEN_KEEPALIVE const char* neost_boot_rom() { return g_bootRom.c_str(); }

// ---- Modèles (core/MachinePresets.hpp), même table que la barre d'outils du GUI ----
// La page construit son menu « Model » avec ces fonctions ; un choix recharge la page
// avec les paramètres explicites de neost_preset_query (liens partageables).
EMSCRIPTEN_KEEPALIVE int neost_preset_count() {
    std::size_t n = 0;
    neost::machinePresets(n);
    return int(n);
}
EMSCRIPTEN_KEEPALIVE const char* neost_preset_id(int i)    { const auto* p = presetAt(i); return p ? p->id : ""; }
EMSCRIPTEN_KEEPALIVE const char* neost_preset_label(int i) {
    const auto* p = presetAt(i);
    if (!p) return "";
    if (std::strcmp(p->id, kOceanProfile) == 0) return "NeoST Workstation 800x600 Ocean";
    return p->label;
}
EMSCRIPTEN_KEEPALIVE const char* neost_preset_note(int i)  { const auto* p = presetAt(i); return p ? p->note : ""; }

EMSCRIPTEN_KEEPALIVE const char* neost_preset_query(int i) {
    static std::string q;
    const auto* p = presetAt(i);
    q = p ? presetQuery(*p) : std::string();
    return q.c_str();
}
// Modèle qui décrit la machine construite, -1 si réglage à la main.
EMSCRIPTEN_KEEPALIVE int neost_preset_current() {
    if (!g_machine) return -1;
    Machine& m = *g_machine;
    const MachineType t = m.machineType();
    const int fast = (t == MachineType::Tt || m.bus.falconFastRam()) ? int(m.bus.ttRam.size() >> 20) : 0;
    const auto* cur = g_workstation ? g_workstation : neost::matchMachinePreset(
        t, m.bus.ram.size(), fast, m.cpu.falconCpu(), m.cpu.falconCpuMhz(), m.bus.fpu.present);
    std::size_t n = 0;
    const neost::MachinePreset* all = neost::machinePresets(n);
    return cur ? int(cur - all) : -1;
}

} // extern "C"

int main(int argc, char** argv) {
    const std::string diskPath = (argc > 2) ? argv[2] : "/disks/diskA.st";

    // Les profils matériels conservent leur expansion d'URL. Ocean utilise
    // directement la table afin de garder le disque déjà chargé par preRun.
    char profBuf[32] = "";
    const int hasMachine = EM_ASM_INT({
        var p = new URLSearchParams(location.search);
        stringToUTF8(p.get('profile') || '', $0, 32);
        return p.has('machine') ? 1 : 0;
    }, profBuf);
    const auto* preset = profBuf[0] ? neost::findMachinePreset(profBuf) : nullptr;
    if (!std::strcmp(profBuf, kOceanProfile)) {
        if (!preset) {
            std::fprintf(stderr, "[web] Ocean workstation profile unavailable\n");
            return 1;
        }
        g_workstation = preset;
    } else if (preset && neost::isWorkstationPreset(*preset)) {
        std::fprintf(stderr, "[web] Workstation profile %s is unavailable on the Web\n", profBuf);
        return 1;
    } else if (preset && !hasMachine) {
        const std::string q = presetQuery(*preset);
        EM_ASM({
            var p = new URLSearchParams(location.search);
            new URLSearchParams(UTF8ToString($0)).forEach(function (v, k) { p.set(k, v); });
            location.replace('?' + p.toString());
        }, q.c_str());
        return 0;
    } else if (profBuf[0] && !hasMachine) {
        std::fprintf(stderr, "[web] ?profile=%s unknown\n", profBuf);
    }

    // NeoST n'a plus qu'un seul cœur 68000 : Moira (cycle-exact). Le paramètre d'URL
    // ?cpu= est encore lu pour rétro-compat (ancienne valeur "musashi" tolérée puis
    // ramenée à Moira avec un avertissement, cf. Cpu68k::parseCore).
    char cpuBuf[16] = "moira";
    EM_ASM({
        var c = new URLSearchParams(location.search).get('cpu') || 'moira';
        stringToUTF8(c, $0, 16);
    }, cpuBuf);
    const CpuCore cpuCore = Cpu68k::parseCore(cpuBuf);

    // Profil machine choisi par ?machine=st|megast|ste|megaste (défaut ST).
    // ST et non Mega STE : c'est la machine de référence des jeux et démos de
    // l'époque, et celle qu'attend un visiteur qui découvre la démo sans lire
    // la doc. Le Mega STE reste à un paramètre d'URL.
    char machBuf[16] = "st";
    EM_ASM({
        var m = new URLSearchParams(location.search).get('machine') || 'st';
        stringToUTF8(m, $0, 16);
    }, machBuf);
    const MachineType machType = g_workstation ? g_workstation->machine : parseMachine(machBuf);

    // Taille de ST-RAM choisie par ?mem=256k|512k|1m|2m|2176k|2560k|4m (défaut 1 Mo),
    // 2m|4m|10m sur TT et 1m|4m|14m sur Falcon (défaut 4 Mo, comme le headless). Une
    // taille que le profil n'a pas passe par machineRamBytes, comme partout ailleurs.
    char memBuf[16] = "";
    EM_ASM({
        var m = new URLSearchParams(location.search).get('mem') || '';
        stringToUTF8(m, $0, 16);
    }, memBuf);
    const std::size_t ramBytes = machineRamBytes(machType,
        g_workstation ? parseRamBytes(g_workstation->mem)
                     : memBuf[0] ? parseRamBytes(memBuf)
                                 : machineHas68030(machType) ? (4u << 20) : (1u << 20));

    // Moniteur couleur du Falcon : ?monitor=vga|rgb|tv (défaut VGA, comme le headless et
    // libretro). Le monochrome reste ?mono=1 / le bouton Screen (Mfp::colorMonitor).
    char monBuf[8] = "vga";
    EM_ASM({
        var m = new URLSearchParams(location.search).get('monitor') || 'vga';
        stringToUTF8(m, $0, 8);
    }, monBuf);
    const std::string monitor = g_workstation ? neost::presetFalconMonitorId(g_workstation->monitor)
                                               : monBuf;

    // Carte de TT-RAM du TT : ?ttram=0|Nm, N multiple de 4 jusqu'à 256 ici — même grammaire que
    // neost.cfg, --tt-ram et le cœur libretro (parseTtRamMiB) : cartes d'Atari de 4 ou 16 Mio
    // ([B] TT030 Field Service Manual § 2.2.4), au-delà cartes de tiers (Machine::setTtRamSize).
    // Aucune par défaut comme le headless ; une valeur invalide est annoncée et ignorée.
    char ttRamBuf[16] = "";
    EM_ASM({
        var m = new URLSearchParams(location.search).get('ttram') || '';
        stringToUTF8(m, $0, 16);
    }, ttRamBuf);
    const std::string ttRamArg = ttRamBuf;
    // Choix de NeoST, plafond propre à la page : 256 Mio. Le tas wasm s'arrête à 2 Gio (plafond par défaut
    //     d'Emscripten, seul -sALLOW_MEMORY_GROWTH est posé) et un état sauvegardé recopie toute
    //     la TT-RAM dans un vecteur (Bus : ar.raw), sans rattrapage d'un bad_alloc ; à 1 024 Mio
    //     la machine et un seul état dépasseraient le tas. Non mesuré au-delà de 48 Mio. À relever
    //     après : un état sauvegardé à chaque taille dans un navigateur, ou -sMAXIMUM_MEMORY=4GB.
    constexpr int kWebTtRamMaxMiB = 256;
    int ttRamMiB = g_workstation ? g_workstation->fastRamMiB
                                : ttRamArg.empty() ? 0 : parseTtRamMiB(ttRamArg);
    if (ttRamMiB > kWebTtRamMaxMiB) ttRamMiB = -1;
    if (ttRamMiB < 0)
        std::fprintf(stderr, "[web] ?ttram=%s ignored (0, or 4m to %dm in steps of 4m)\n",
                     ttRamArg.c_str(), kWebTtRamMaxMiB);
    const std::size_t ttRamBytes = ttRamMiB > 0 ? std::size_t(ttRamMiB) << 20 : 0;

    // ROM par défaut adaptée à la machine, et TOUTES libres — le bundle web est
    // public. ST / Mega ST : **EmuTOS 192 Ko**, qui est justement le build
    // « Atari ST ». STE et Mega STE : **EmuTOS 256 Ko**, le seul EmuTOS qui
    // programme le SCU (cf. CLAUDE.md : 192 Ko = ST/Mega ST, 256 Ko = STE/Mega STE).
    // ⚠ Le défaut du STE était resté `tos162uk.img`, posé le 2026-08-02 et jamais
    // revu — or la purge du 2026-08-30 a sorti cette ROM du bundle. L'enchaînement
    // était silencieux et faux : `adjustMachineForTos` ne pouvant pas OUVRIR le
    // fichier rendait la machine demandée telle quelle, la Machine était donc
    // construite en STE, `loadTos` échouait, et le repli chargeait EmuTOS 192 Ko —
    // une ROM ST-only — SANS rejouer la garde. Le STE public démarrait ainsi sur un
    // TOS qui ne le connaît pas. Pointer une ROM réellement embarquée referme le cas
    // à la source, avant même que le repli n'entre en jeu.
    // TT030 et Falcon030 (profils expérimentaux, proposés sur toutes les plateformes
    // depuis le 2026-12-04) : **EmuTOS 512 Ko**, le seul EmuTOS qui contienne le code
    // du 68030 et que le Bus accepte sur ces profils (Bus::loadTos).
    std::string romPath = pickBootRom(argc > 1 ? argv[1] : nullptr, preset, g_workstation != nullptr, machType);
    g_bootRom = romPath;

    if (!glfwInit()) { std::fprintf(stderr, "[web] glfwInit failed\n"); return 1; }

    // L'écran ST le plus grand est 640×400 (mono) ; le canvas est dimensionné par
    // la page. Pas de hint de profil : le port GLFW d'Emscripten crée un contexte
    // WebGL (GLES2) compatible avec nos shaders.
    // 640×400 n'est qu'une amorce : uploadFrame() redimensionne le canvas à la
    // taille d'affichage réelle dès la première trame, puis à chaque changement
    // de résolution.
    g_window = glfwCreateWindow(640, 400, "NeoST — Atari ST (WASM)", nullptr, nullptr);
    if (!g_window) { std::fprintf(stderr, "[web] window creation failed\n"); glfwTerminate(); return 1; }
    glfwMakeContextCurrent(g_window);

    // Garde machine/TOS au boot, comme le headless (main_headless.cpp) : un
    // ?machine=ste|megaste avec un vieux TOS en argv figeait le CPU sans message.
    g_reqMachine = machType;               // mémorisé pour neost_load_tos (menu ROM)
    const MachineType machTypeAdj = Machine::adjustMachineForTos(machType, romPath);
    // Quartz de session AVANT la construction, comme le headless (--quartz pal par
    // défaut) : resolveQuartz y substitue l'oscillateur unique du TT (32,215905 MHz).
    {
        neost::pacing::Quartz q = neost::pacing::Quartz::Pal;
        Machine::resolveQuartz("pal", machTypeAdj, romPath, q);
        neost::pacing::setQuartzGlobal(q);
    }
    static Machine machine(ramBytes, cpuCore, machTypeAdj); // RAM+cœur+machine (statique)
    g_machine = &machine;
    std::fprintf(stderr, "[web] CPU core: %s | machine: %s | RAM: %s\n",
                 Cpu68k::coreName(machine.cpu.core()), machineName(machTypeAdj), ramLabel(ramBytes));
    if (!machine.loadTos(romPath)) {
        if (g_workstation) {
            std::fprintf(stderr, "[web] Ocean requires the bundled EmuTOS 512 KiB ROM\n");
            return 1;
        }
        std::fprintf(stderr, "[web] TOS not found (%s) — falling back to EmuTOS 192 KB.\n", romPath.c_str());
        // switchTos et non loadTos : le repli rejoue la garde machine/TOS (une machine
        // construite en STE pour la ROM demandée redescend en ST sous EmuTOS 192 Ko).
        if (romPath != "/roms/etos192us.img" && !machine.switchTos("/roms/etos192us.img", machType))
            std::fprintf(stderr, "[web] no loadable TOS — CPU running on nothing.\n");
    }
    neost::stkeys::setCountryFromTos(machine.bus.rom);   // pays clavier du TOS de boot
    if ((!g_workstation || argc > 2) && !machine.loadDisk(diskPath))
        std::fprintf(stderr, "[web] floppy not found (%s).\n", diskPath.c_str());
    machine.mfp.setColorMonitor(true);  // couleur (basse rés) par défaut
    if (machTypeAdj == MachineType::Falcon)
        machine.bus.falconMonitor = monitor == "rgb" ? Bus::FalconMonitor::Rgb
                                  : monitor == "tv"  ? Bus::FalconMonitor::Tv : Bus::FalconMonitor::Vga;
    // Falcon à 68040 générique (?falconcpu=68040|68lc040&mhz=16|32, modèle
    // « Falcon030 + 68040 ») : processeur posé avant la RAM rapide, qu'il rend possible.
    if (machTypeAdj == MachineType::Falcon) {
        char fcBuf[16] = "", mhzBuf[8] = "";
        EM_ASM({
            var p = new URLSearchParams(location.search);
            stringToUTF8(p.get('falconcpu') || '', $0, 16);
            stringToUTF8(p.get('mhz') || '', $1, 8);
        }, fcBuf, mhzBuf);
        FalconCpu fc = g_workstation ? g_workstation->falconCpu : FalconCpu::Mc68030;
        if (g_workstation || (fcBuf[0] && parseFalconCpu(fcBuf, fc) && fc != FalconCpu::Mc68030)) {
            const int mhz = g_workstation ? g_workstation->falconMhz
                : fc == FalconCpu::Dfb1 ? 50 : std::strcmp(mhzBuf, "32") == 0 ? 32 : 16;
            if (machine.setFalconCpu(fc, mhz))
                std::fprintf(stderr, "[web] Falcon030 processor: generic %s at %d MHz\n", falconCpuName(fc), mhz);
            else if (g_workstation) return 1;
        }
    }
    // Mode vidéo de démarrage du Falcon (?vmode=HEX, mot Vsetmode du modèle choisi), écrit
    // dans la NVRAM avant le premier reset, comme « Set Video » ou la page Screen du GUI.
    if (machTypeAdj == MachineType::Falcon) {
        char vmBuf[8] = "";
        EM_ASM({ stringToUTF8(new URLSearchParams(location.search).get('vmode') || '', $0, 8); }, vmBuf);
        char* end = nullptr;
        const unsigned long vm = g_workstation ? g_workstation->falconBootMode
                                              : vmBuf[0] ? std::strtoul(vmBuf, &end, 16) : 0;
        if ((g_workstation || (vmBuf[0] && end && *end == '\0')) && vm > 0 && vm <= 0x1FF) {
            machine.bus.falconNvram().setBootVideoMode(uint16_t(vm));
            std::fprintf(stderr, "[web] Falcon boot mode %04lX\n", vm);
        }
    }
    // Carte SFP004 du Mega ST, support de FPU du Mega STE et du Falcon030 (?fpu=1) : MC68881/68882 posée dans le
    // support, comme fpu= du GUI. Le TT a la sienne, le 68040 l'a dans la puce.
    {
        const int fpuOn = EM_ASM_INT({ return new URLSearchParams(location.search).get('fpu') === '1' ? 1 : 0; });
        if (fpuOn && (machTypeAdj == MachineType::MegaSte || machTypeAdj == MachineType::MegaSt
                      || (machTypeAdj == MachineType::Falcon && !machine.bus.falcon040()))) {
            machine.bus.setFpuPresent(true);
            std::fprintf(stderr, "[web] FPU socket populated\n");
        }
    }
    if (ttRamBytes && (machTypeAdj == MachineType::Tt || machine.bus.falconFastRam())
        && machine.setTtRamSize(ttRamBytes))
        std::fprintf(stderr, "[web] %s: %zu MB\n", machTypeAdj == MachineType::Tt ? "TT-RAM" : "fast RAM",
                     ttRamBytes >> 20);

    if (g_workstation) {
        if (machine.machineType() != MachineType::Falcon || machine.bus.ttRam.size() != ttRamBytes) {
            std::fprintf(stderr, "[web] Ocean requires Falcon fast RAM\n");
            return 1;
        }
        if (!machine.ide.mount(0, kWorkstationImage)) {
            std::fprintf(stderr, "[web] Cannot mount Ocean boot image %s\n", kWorkstationImage);
            return 1;
        }
        // Le fichier reste dans MEMFS. IDE lit les secteurs via ce handle sans
        // recopier l'image dans le tas qui contient déjà les deux RAM invitées.
        machine.nf.enableVdi();
        std::fprintf(stderr, "[web] Ocean workstation: IDE master %s, fVDI enabled\n", kWorkstationImage);
        // Réglage « Fast start » de la page (localStorage, oui par défaut), lu avant le
        // premier démarrage : warmBoot lance le suivi avec lui.
        g_ws.fastWanted = EM_ASM_INT({
            try { return localStorage.getItem('neost.wsFastBoot') !== '0' ? 1 : 0; } catch (e) { return 1; }
        }) != 0;
    }

    // FDC RAPIDE par défaut en WASM (délais commande/transfert ÷10, ≙ --fastfdc du
    // headless et la case « Fast floppy » du GUI). Le navigateur est le seul frontend
    // où l'on ne peut RIEN régler avant de démarrer : pas de neost.cfg, pas de ligne
    // de commande. Or une disquette chargée à la vitesse d'un vrai lecteur donne un
    // écran figé de plusieurs dizaines de secondes — le visiteur d'une page conclut
    // que l'émulateur est planté avant d'avoir vu quoi que ce soit. Les autres
    // frontends gardent le défaut FIDÈLE (lent), qui reste ce que les étalons mesurent.
    machine.fdc.setFastFdc(true);

    // MODÈLE « PUSH » (comme le GUI et le headless) : on ARME l'horodatage des
    // écritures du PSG et des transitions PLAY/STOP du son DMA. Dès lors chaque
    // écriture porte son cycle DANS la trame, et produceAudioFrame les REJOUE à
    // leur instant — c'est ce qui rend les digidrums, le sync-buzzer et les
    // bruitages courts. Ces deux lignes ne sont pas un réglage : sans elles,
    // synthesizeFrame rend le jeu de registres « audio » que plus rien ne met à
    // jour, et la machine devient MUETTE.
    machine.armAudioClocks();

    // Les effets du boîtier ont leur propre source Web Audio. Un sondage du
    // lecteur vide pendant le démarrage du disque dur ne déclenche pas d'effet.
    // Le moteur suit l'état du lecteur à la fin de chaque trame.
    machine.fdc.setSoundSink([](FdcSound e) {
        if (e == FdcSound::MotorOn || e == FdcSound::MotorOff ||
            !machine.fdc.selectedFloppyInserted()) return;
        EM_ASM({ if (window.neostDriveSound) window.neostDriveSound($0); }, static_cast<int>(e));
    });

    // Disquette nommée par un état chargé (Fdc::restoreMedia) : seulement les dossiers
    // des disquettes de la page, /disks (embarquées) et /uploads (déposées). Un état
    // forgé ne fait plus réécrire une ROM de /userroms ni un fichier du disque GEMDOS
    // (/hd) par l'image qu'il porte. Ailleurs : la disquette du même nom, sinon refus.
    // Recréation d'une disquette disparue (rechargement de la page) : mêmes dossiers.
    static const auto pageDisk = [](const std::string& p) {
        const std::string n = std::filesystem::path(p).lexically_normal().string();
        for (const char* dir : {"/disks/", "/uploads/"})
            if (n.size() > std::strlen(dir) && n.compare(0, std::strlen(dir), dir) == 0) return true;
        return false;
    };
    machine.fdc.setMediaRecreateFilter([](const std::string& p) { return pageDisk(p); });
    machine.fdc.setMediaPathResolver([](const std::string& p) -> std::string {
        namespace fs = std::filesystem;
        std::error_code ec;
        const std::string n = fs::path(p).lexically_normal().string();
        if (pageDisk(n) && fs::is_regular_file(n, ec)) return n;
        const std::string name = fs::path(p).filename().string();
        if (name.empty() || name == "." || name == "..") return {};
        for (const char* dir : {"/uploads/", "/disks/"})
            if (fs::is_regular_file(std::string(dir) + name, ec)) return std::string(dir) + name;
        return {};
    });

    // Premier octet MIDI sans banque : la page la télécharge (window.neostMidiWanted) et
    // rappelle neost_midi_ready ; d'ici là, GmSynth retient les réglages de voie.
    machine.midi.setMidiSinkTimed([](uint8_t b, int64_t cycle) {
        static bool asked = false;
        if (!g_midiSynth.isOpen() && !asked) {
            asked = true;
            EM_ASM({ if (window.neostMidiWanted) window.neostMidiWanted(); });
        }
        g_midiSynth.byteAt(b, cycle);
    });
    warmBoot();

    initGl();

    glfwSetKeyCallback(g_window, onKey);
    glfwSetMouseButtonCallback(g_window, onMouseButton);
    emscripten_set_pointerlockchange_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT, nullptr,
                                              true, onPointerLockChange);
    announceDriveA();                  // la page apprend ce qu'il y a dans A: au boot

    std::printf("[web] NeoST started. Middle mouse button or Ctrl+Alt+G = capture/release.\n");

    // JSPI disponible (posé par la page à l'instanciation) : boucle JS pure, cf.
    // neost_jspi_start_loop. main() rend alors la main sans arrêter le runtime.
    if (EmuFiber::supported() && machine.frameFiber()) {
        std::printf("[web] JSPI: long blitter transfers yield every frame.\n");
        g_stepFrames = true;
        neost_jspi_start_loop();
        emscripten_exit_with_live_runtime();
    }
    // fps=0 → requestAnimationFrame ; simulate_infinite_loop=1 → main() ne rend
    // pas la main (le cœur reste vivant via la Machine statique).
    emscripten_set_main_loop(mainLoop, 0, 1);
    return 0;
}
