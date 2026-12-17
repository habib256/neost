// =============================================================================
//  PaintEditor — fenêtre Tools › Paint editor : dessiner dans la RAM de l'Atari.
//
//  Le modèle (plans, outils, annuler) vit dans core/PaintModel ; ici, la fenêtre,
//  la souris et le clavier, et l'aperçu de l'écran quand la machine est à l'arrêt.
//  Fenêtre fermée : aucun calcul. Sans dessin : la machine n'est jamais touchée.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>

struct App;
class Machine;

void drawPaintEditor(App& A, Machine& machine);

// Image de l'écran à téléverser à la place de celle du Shifter, ou nullptr : à l'arrêt,
// la dernière trame rendue ne voit pas les traits posés depuis ; l'éditeur la recopie
// et y repeint les groupes de 16 pixels qu'il a changés (cf. PaintEditor.cpp).
const uint32_t* paintScreenPreview(App& A, Machine& machine, int& width, int& height);

// Bouton du Bitmap explorer : même adresse, même format ; `follow` garde le suivi de l'écran.
void openPaintEditorAt(App& A, uint32_t addr, int planes, int strideBytes, int height, bool follow);

// Une ligne d'état pour le harnais --heat-at (commande « state »).
void paintLogState(App& A, const std::string& tag);
