// =============================================================================
//  StKeys — touche GLFW → scancode « make » du clavier Atari ST.
//
//  Module PARTAGÉ par les frontends GLFW (bureau src/main.cpp ET web
//  src/web/main_web.cpp — Emscripten fournit le même GLFW). A21, audit
//  2026-08-27 : cette table vivait en DEUX copies, et la copie web s'arrêtait
//  avant le pavé numérique, Undo et Help — et n'avait pas du tout le keymap
//  international (un hôte AZERTY sous TOS FR tapait en QWERTY dans le
//  navigateur). Une seule définition, deux appelants — même recette que
//  core/AudioMix et util/HostPath, pour la même raison.
//
//  Deux étages, port de Hatari sdl/keymap.c :
//   · SYMBOLIQUE pour les touches imprimables hors rangée numérique : le CARACTÈRE
//     de la disposition HÔTE (glfwGetKeyName) → scancode ST, à travers une table par
//     défaut + des surcharges selon le PAYS du TOS chargé (setCountryFromTos,
//     pays lu dans l'en-tête ROM, mot os_conf à $1C >> 1).
//   · POSITIONNEL pour la rangée numérique, les fonctions, les flèches, le pavé,
//     les modificateurs et si glfwGetKeyName ne répond pas.
//
//  L'AUTOREPEAT n'est PAS l'affaire de ce module : l'appelant ignore les
//  GLFW_REPEAT (sur un vrai ST c'est le TOS qui répète, l'IKBD n'émet qu'un
//  make par appui, comme Hatari).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <utility>
#include <vector>

class Bus;

namespace neost::stkeys {

// [interne] Conserve le scancode transmis par touche hôte. Deux touches
// physiques (Alt gauche/droit, par exemple) peuvent piloter la même touche ST.
template<std::size_t KeyCount>
class HeldKeys {
public:
    bool press(int key, uint8_t sc) {
        if (unsigned(key) >= KeyCount || !sc || held_[key]) return false;
        const bool first = std::find(held_.begin(), held_.end(), sc) == held_.end();
        held_[key] = sc;
        return first;
    }

    uint8_t release(int key) {
        if (unsigned(key) >= KeyCount || !held_[key]) return 0;
        const uint8_t sc = held_[key];
        held_[key] = 0;
        return std::find(held_.begin(), held_.end(), sc) == held_.end() ? sc : 0;
    }

    // Scancode que tient cette touche, 0 sinon.
    uint8_t held(int key) const { return unsigned(key) < KeyCount ? held_[std::size_t(key)] : uint8_t(0); }

private:
    std::array<uint8_t, KeyCount> held_{};
};

// Retient les touches pendant qu'un instantané de la machine est en attente, puis les
// rend dans l'ordre une fois l'état restauré. Bascule bureau ⇄ borne : GLFW pompe les
// événements DANS glfwSetWindowMonitor sous macOS ([D] GLFW @ 3.4, src/cocoa_window.m,
// _glfwSetWindowMonitorCocoa → _glfwPollEventsCocoa) ; le BREAK de Ctrl ou d'Alt livré là
// atteignait l'IKBD, puis loadState l'effaçait — la touche restait collée côté ST.
class KeyGate {
public:
    void hold() { holding_ = true; }
    // Vrai si la touche est retenue (l'appelant ne l'envoie pas).
    bool keep(uint8_t sc, bool down) {
        if (holding_) kept_.emplace_back(sc, down);
        return holding_;
    }
    template <typename Send>
    void release(const Send& send) {
        holding_ = false;
        for (const auto& [sc, down] : kept_) send(sc, down);
        kept_.clear();
    }

private:
    bool holding_ = false;
    std::vector<std::pair<uint8_t, bool>> kept_;
};

// Le bureau reçoit à la fois le clavier physique et les clics sur la photo du
// clavier ST. Une touche de la photo a sa propre place, même quand son scancode
// coïncide avec un numéro de touche hôte.
template<std::size_t PhysicalKeyCount>
class DesktopKeyboard {
public:
    uint8_t physical(int key, uint8_t sc, bool down) {
        if (unsigned(key) >= PhysicalKeyCount) return 0;
        return event(key, sc, down);
    }

    uint8_t onScreen(uint8_t sc, bool down) {
        return event(int(PhysicalKeyCount) + sc, sc, down);
    }

private:
    uint8_t event(int source, uint8_t sc, bool down) {
        if (down) return held_.press(source, sc) ? sc : 0;
        return held_.release(source);
    }
    HeldKeys<PhysicalKeyCount + 128> held_;
};

// Mapping POSITIONNEL seul : touche GLFW → scancode ST (0 = ignorée). Suppose
// un hôte QWERTY US ; préférer scancodeFor() qui tente d'abord le symbolique.
uint8_t positionalScancode(int glfwKey);

// Scancode ST d'une touche GLFW : positionnel pour la rangée numérique,
// symbolique avec repli positionnel ailleurs. Le scancode GLFW natif (2e paramètre
// du callback clavier) est transmis à glfwGetKeyName.
uint8_t scancodeFor(int glfwKey, int glfwScancode);

// Caractère que la disposition hôte donne à une touche imprimable (glfwGetKeyName,
// sans modificateur), nullptr sinon. Seul point d'accès à la disposition : le
// scancode ST (scancodeFor) et les raccourcis de la carte de chaleur passent par lui.
// Un harnais peut le remplacer (setKeyNameHook) pour jouer une autre disposition
// (AZERTY…) sans la poser sur l'hôte ; nullptr rétablit glfwGetKeyName.
const char* hostKeyName(int glfwKey, int glfwScancode);
using KeyNameHook = const char* (*)(int glfwKey, int glfwScancode);
void setKeyNameHook(KeyNameHook hook);

// Lit le pays du TOS chargé dans son en-tête ROM et arme les surcharges
// symboliques. À rappeler à CHAQUE changement de ROM (le pays peut changer).
void setCountryFromTos(const std::vector<uint8_t>& rom);
// À appeler à chaque trame : reprend, deux fois par seconde, le clavier que ce TOS a mis en service (TOS 4 et EmuTOS
// 512 Ko en contiennent plusieurs, core/TosLanguage).
void followTos(const Bus& bus);

// Exposés pour un futur auto-test (tables pures, sans GLFW à l'exécution) :
// premier point de code d'une chaîne UTF-8, et mapping symbolique (0xFF = pas
// de correspondance → repli positionnel).
uint32_t utf8First(const char* s);
uint8_t  symbolicForCountry(uint32_t cp);

} // namespace neost::stkeys
