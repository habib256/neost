// =============================================================================
//  ImGuiProbe.hpp — où est tel bouton ? Les rectangles des éléments ImGui de la
//  trame, par libellé, pour que le harnais --heat-at clique un bouton À SA PLACE
//  (comme une vraie souris) au lieu d'appeler la commande qu'il déclenche.
//
//  Branché sur les crochets « test engine » d'ImGui (IMGUI_ENABLE_TEST_ENGINE,
//  défini pour la seule cible neost) : ImGuiTestEngineHook_ItemAdd (identifiant et
//  rectangle de chaque élément soumis) et ImGuiTestEngineHook_ItemInfo (son
//  libellé). ImGui ne les appelle que si GImGui->TestEngineHookItems est vrai :
//  install() ne le pose QUE pendant un run piloté ; sans harnais, rien n'est appelé.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

#include <string>
#include <vector>

#include "imgui.h"

namespace imguiprobe {

struct Item {
    ImGuiID     id = 0;
    ImVec2      min{0, 0}, max{0, 0};   // rectangle affiché, coordonnées écran
    std::string label;                   // libellé complet (« ##id » compris)
    std::string window;                  // nom de la fenêtre ImGui qui l'a soumis
    bool        visible = false;         // non entièrement rogné par sa fenêtre
};

// Active l'enregistrement (crochets + remise à zéro à chaque NewFrame).
void install();
bool installed();
// Les éléments soumis depuis le dernier NewFrame (la trame en cours de dessin, complète
// une fois toutes les fenêtres soumises : c'est le cas quand le harnais tourne).
const std::vector<Item>& items();
// Libellé VISIBLE : ce qui précède « ## ».
std::string visibleLabel(const std::string& label);
// Recherche par libellé : « [FENÊTRE>]LIBELLÉ ». LIBELLÉ contenant « ## » se compare au
// libellé complet, sinon au libellé visible ; « *TEXTE » : libellé complet contenant TEXTE ;
// « @a/b » : identifiant tiré de la base de la fenêtre par la pile d'ID a puis b (onglet
// d'une barre d'onglets, élément qui ne déclare pas son libellé) ; FENÊTRE est une sous-chaîne du nom de la
// fenêtre. Sans fenêtre : d'abord les fenêtres dont le nom contient `prefer`, puis
// toutes. Le dernier soumis l'emporte (un menu ouvert passe devant la fenêtre). Seuls
// les éléments visibles comptent. nullptr si rien ne correspond.
const Item* find(const std::string& spec, const char* prefer = nullptr);

}  // namespace imguiprobe
