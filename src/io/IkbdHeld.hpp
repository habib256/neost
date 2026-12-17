// =============================================================================
//  IkbdHeld.hpp — Entrée tenue par l'hôte à travers une reprise d'état ou un reset.
//
//  Un état (ou un instantané du retour arrière) porte l'entrée que l'hôte tenait À LA
//  SAUVEGARDE : boutons de souris (Ikbd::mouseLeft_/mouseRight_), touches
//  (hostKeys_), joystick (hostJoy_). Le recharger fait croire à l'IKBD que l'hôte
//  tient encore ce qu'il a lâché depuis : le GEM gardait le bouton enfoncé jusqu'au
//  prochain mouvement, le TOS répétait une touche sans fin (TODO § 3.6, 2026-12-16).
//  Ikbd::resetHw remet aussi les boutons à zéro alors qu'un doigt les tient encore.
//
//  Règle : l'entrée de l'hôte ne change pas parce que la machine a changé d'état.
//  Le frontend relève l'entrée tenue (capture) AVANT de remplacer l'état, puis la
//  rend (restore) : un événement par écart seulement, rien si tout concorde.
//  Fait par frontend (bureau, web, Android), jamais dans le cœur : l'exécution
//  anticipée et le netplay de libretro rechargent des états et rejouent leur entrée
//  trame par trame ; un paquet souris ajouté au chargement les ferait diverger.
//  Le joystick se recale aussi seul (setJoysticks à chaque tour), restore l'avance
//  d'un tour. Un clavier ou une souris USB (ISP1160) ne passe pas par l'IKBD : hors
//  de cette règle.
//  Exercé par tests/ikbd_held_logic.cpp (avec l'IKBD).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

#include <cstdint>

#include "io/Ikbd.hpp"

namespace neost::ikbdheld {

struct Held {
    uint8_t keys[128] = {};
    bool left = false, right = false;
    uint8_t joy0 = 0, joy1 = 0;
};

inline Held capture(const Ikbd& k) {
    Held h;
    for (int sc = 1; sc < 128; ++sc) h.keys[sc] = k.hostKeyDown(uint8_t(sc)) ? 1 : 0;
    k.hostButtons(h.left, h.right);
    k.hostJoystick(h.joy0, h.joy1);
    return h;
}

// `k` = l'IKBD après la reprise ; key(sc, down), mouse(l, r), joy(j0, j1) passent par la
// machine (Machine::keyEvent, mouseEvent(0, 0, l, r), setJoysticks). Rend le nombre
// d'événements envoyés.
template <class Key, class Mouse, class Joy>
int restore(const Ikbd& k, const Held& h, Key&& key, Mouse&& mouse, Joy&& joy) {
    int sent = 0;
    for (int sc = 1; sc < 128; ++sc)
        if (k.hostKeyDown(uint8_t(sc)) != (h.keys[sc] != 0)) { key(uint8_t(sc), h.keys[sc] != 0); ++sent; }
    bool l = false, r = false;
    k.hostButtons(l, r);
    if (l != h.left || r != h.right) { mouse(h.left, h.right); ++sent; }
    uint8_t j0 = 0, j1 = 0;
    k.hostJoystick(j0, j1);
    if (j0 != h.joy0 || j1 != h.joy1) { joy(h.joy0, h.joy1); ++sent; }
    return sent;
}

// Commodités pour une machine complète (gabarit : ce fichier n'inclut pas Machine.hpp).
template <class M> Held captureFrom(const M& m) { return capture(m.ikbd); }
template <class M> int restoreTo(M& m, const Held& h) {
    return restore(m.ikbd, h,
                   [&](uint8_t sc, bool down) { m.keyEvent(sc, down); },
                   [&](bool l, bool r) { m.mouseEvent(0, 0, l, r); },
                   [&](uint8_t j0, uint8_t j1) { m.setJoysticks(j0, j1); });
}

}  // namespace neost::ikbdheld
