// =============================================================================
//  TouchHold.hpp — Boutons et joystick tactiles de la page web : durée minimale.
//
//  La page reçoit l'appui et le relâchement d'un doigt ENTRE deux trames émulées :
//  un tap de moins d'une trame (environ 20 ms) arrive tout entier avant la trame
//  suivante, sans qu'aucun temps émulé ne passe entre les deux. Or, en mode joystick
//  ($12, $14, $15…), l'IKBD ne lit les boutons et le joystick qu'à sa scrutation :
//  [D] src/io/Ikbd.cpp:1111-1119 @ 6d18c0fc8 (Ikbd::onAutoSend), toutes les
//  150000 cycles (≈ 18,7 ms à 8 MHz). Depuis le 2026-12-28, c'est encore vrai des boutons de la souris ;
//  le joystick suit l'anti-rebond de la ROM (5 ms, 10 ms pour le feu). Mesuré le 2026-12-16 (Ikbd HLE, $12 + $14, 200 phases) : un appui bref du
//  bouton 2 (= bouton de souris) était perdu 200 fois sur 200 ; FIRE, tenu une trame,
//  l'était 16 fois sur 200 à 60 Hz (133600 cycles) et 38 fois sur 200 à 71 Hz.
//
//  Règle : un appui, et aussi un relâchement, est vu au moins kMinFrames trames. Deux
//  trames font au moins 224000 cycles (71 Hz), plus qu'une période de scrutation. Le
//  changement demandé avant reste en attente (un appui et un relâchement au plus) ; un
//  doigt tenu plus longtemps n'est pas retardé. Sans le maintien du relâchement, un tir
//  automatique de 25 Hz ou plus, ou tout tir en vitesse ralentie, devenait un feu tenu
//  (passe 7 du 2026-12-17) ; la 0.7.7, sans maintien, en laissait passer une partie.
//  Exercé par tests/touch_hold_logic.cpp (avec l'IKBD), sans navigateur.
//
//  JoyHold sert aussi aux manettes physiques et au joystick au clavier des trois
//  frontends (bureau, web, Android) : ils sont SCRUTÉS une fois par tour de boucle,
//  et un tour peut ne faire tourner aucune trame (hôte à 120 Hz) ou une seule. Un
//  appui vu par une seule scrutation, ou signalé par un événement (touche GLFW,
//  bouton SDL) puis relâché avant la scrutation suivante, est tenu kMinFrames trames.
//  Un appui que l'hôte ne rapporte jamais (API Gamepad du navigateur, manette GLFW :
//  état seulement, aucun événement) reste perdu : rien ne peut le rattraper.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

#include <cstdint>

namespace neost::touchhold {

inline constexpr int kMinFrames = 2;   // appui ou relâchement : vu au moins deux trames
inline constexpr int kTapFrames = 4;   // clic d'un tap du pavé (constat de l'APK)

// Contacts (bits) dont chaque changement, appui comme relâchement, reste au moins kMinFrames
// trames à l'IKBD : un relâchement bref (tir automatique, vitesse ralentie) doit être vu par
// la scrutation autant qu'un appui bref, sinon deux appuis rapprochés se fondent en un feu
// tenu. Par contact, au plus deux changements en attente (un appui et un relâchement) : les
// changements plus rapides que la scrutation se fondent deux à deux, sans file qui retarde.
struct Holds {
    uint8_t host = 0;                  // contacts tenus par l'hôte
    uint8_t out = 0;                   // contacts envoyés
    uint8_t minFrames[8] = {};         // trames restantes du dernier changement envoyé
    uint8_t pending[8] = {};           // changements en attente (0, 1 ou 2)

    void sample(uint8_t bits) {
        const uint8_t edges = uint8_t(bits ^ host);
        for (int i = 0; i < 8; ++i) {
            if (!(edges & (1u << i))) continue;
            if (minFrames[i] == 0 && pending[i] == 0) { out = uint8_t(out ^ (1u << i)); minFrames[i] = kMinFrames; }
            else pending[i] = uint8_t(pending[i] == 2 ? 1 : pending[i] + 1);   // deux de trop : fondus
        }
        host = bits;
    }
    // Contacts rendus à l'hôte sans maintien ni attente (fin d'un demi-tour du joystick).
    void drop(uint8_t mask) {
        out = uint8_t((out & ~mask) | (host & mask));
        for (int i = 0; i < 8; ++i)
            if (mask & (1u << i)) minFrames[i] = pending[i] = 0;
    }
    void frameDone() {
        for (int i = 0; i < 8; ++i) {
            if (minFrames[i] > 0) --minFrames[i];
            if (minFrames[i] == 0 && pending[i] > 0) {
                out = uint8_t(out ^ (1u << i));
                --pending[i];
                minFrames[i] = kMinFrames;
            }
        }
    }
};

// Joystick (bits stjoy::UP…FIRE) : chaque changement vu au moins kMinFrames trames.
struct JoyHold {
    Holds h;

    // État relevé (ou appui signalé par un événement, OR-é) ; rend les bits à envoyer.
    uint8_t sample(uint8_t bits) {
        h.sample(bits);
        // Une direction tenue par l'hôte finit son opposée relâchée (maintien et attente) :
        // un vrai joystick ne ferme jamais haut et bas (ni gauche et droite) à la fois, et un
        // demi-tour bref (gauche vue une scrutation, puis droite) envoyait les deux. L'hôte qui
        // tient deux contacts opposés (deux flèches du clavier) les garde, comme avant.
        h.drop(uint8_t(opposite(bits) & ~bits));
        return value();
    }
    uint8_t value() const { return h.out; }
    // Bits opposés : haut ↔ bas (0 ↔ 1), gauche ↔ droite (2 ↔ 3) ; le feu n'en a pas.
    static constexpr uint8_t opposite(uint8_t b) {
        return uint8_t(((b & 0x05) << 1) | ((b & 0x0A) >> 1));
    }
    void frameDone() { h.frameDone(); }
};

struct State {
    Holds buttonsHold;                 // bit 0 = gauche, bit 1 = droit, tenus par la page
    int tap = 0;                       // trames restantes du clic d'un tap
    bool tapRight = false;
    JoyHold joy;                       // joystick tactile

    bool left() const  { return (buttonsHold.out & 1) || (tap > 0 && !tapRight); }
    bool right() const { return (buttonsHold.out & 2) || (tap > 0 && tapRight); }

    void buttons(bool nl, bool nr) { buttonsHold.sample(uint8_t((nl ? 1 : 0) | (nr ? 2 : 0))); }
    // Refusé tant que le clic précédent court (le relâchement attendu serait écrasé).
    bool tapStart(bool rightButton) {
        if (tap > 0) return false;
        tapRight = rightButton;
        tap = kTapFrames;
        return true;
    }
    void setJoy(uint8_t bits) { joy.sample(bits); }
    uint8_t joyBits() const { return joy.value(); }
    // Fin d'une trame émulée. Rend true si l'état des boutons de souris a changé
    // (l'appelant envoie alors le nouvel état à l'IKBD).
    bool frameDone() {
        const bool l0 = left(), r0 = right();
        buttonsHold.frameDone();
        if (tap > 0) --tap;
        joy.frameDone();
        return l0 != left() || r0 != right();
    }
};

}  // namespace neost::touchhold
