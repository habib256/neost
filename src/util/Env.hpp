// =============================================================================
//  Env.hpp — LA porte des variables d'environnement lues par le cœur.
//
//  Le cœur lit des verrous NEOST_* (tools/env_locks.json) : des A/B de comportement et
//  des traces. Un exécutable de NeoST (headless, bureau, bancs) les lit tels quels.
//  Le module libretro, lui, ne doit pas dépendre de l'environnement du frontend : deux
//  joueurs en netplay dont l'un aurait un NEOST_WS posé n'émuleraient plus la même
//  machine, et une trace écrirait des fichiers depuis RetroArch.
//
//  Une seule fonction, deux définitions choisies À L'ÉDITION DE LIENS :
//   · util/Env.cpp (dans l'archive neost_core) : std::getenv, la conduite de toujours ;
//   · libretro/EnvGate.cpp (objet du module) : les NEOST_* ne passent que si
//     NEOST_LIBRETRO_ENV=1 (bancs, débogage du module).
//  Un objet du module définit le symbole : l'éditeur de liens ne tire donc pas Env.o de
//  l'archive (règle des archives statiques, ld64, GNU ld et lld). Les variables lues dès
//  le chargement (initialiseurs de portée de namespace, Cpu68k.cpp) passent elles aussi
//  par la porte du module, sans question d'ordre d'initialisation.
//  ⚠ Lire une variable UNE fois (`static const`, constructeur, initialiseur), jamais à chaque accès, ligne ou
//  trame : sous Windows, getenv coûte en proportion du nombre de variables (issue n° 49, 8 à 30 images par
//  seconde sur les rasters). Garde : tests/env_lookup_logic.cpp.
//  ⚠ Env.cpp ne doit définir QUE cette fonction (sinon doublon au lien du module).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

namespace neost::env {

// ≡ std::getenv(name), sauf dans le module libretro (cf. plus haut).
const char* get(const char* name);

}  // namespace neost::env
