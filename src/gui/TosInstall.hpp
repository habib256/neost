// =============================================================================
//  TosInstall — installer son TOS sans chercher.
//
//  Les paquets ne livrent qu'EmuTOS. Une image TOS déposée sur la fenêtre est reconnue par
//  son empreinte (core/FirmwareCatalog : sommes des TOS connus, taille attendue), rangée
//  dans le dossier roms/ du dossier de configuration de l'utilisateur (jamais le paquet ni
//  le dépôt), puis la fenêtre propose les modèles qui l'acceptent. Rien ne redémarre sans clic.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <string>

struct App;
struct ConfigUi;

// Image déposée qui porte l'en-tête et la taille d'un TOS : la ranger et préparer la fenêtre.
void installDroppedTos(App& A, const std::string& path);
void drawTosInstall(App& A, ConfigUi& ui);
// Dossier roms/ de l'utilisateur, dans son dossier de configuration (créé au besoin) : la
// fenêtre ROMs le parcourt aussi.
std::string userRomsDir(const App& A);
// Le même chemin, sans rien créer : le choix automatique du TOS (pickTosForMachine,
// pickRomForPreset) et la page ROM de la configuration le parcourent après roms/.
std::string userRomsDirPath(const App& A);
