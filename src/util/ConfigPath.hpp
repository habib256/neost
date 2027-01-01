// =============================================================================
//  ConfigPath.hpp — OÙ vit neost.cfg ?
//
//  `exeDir + "/../neost.cfg"` convient aux installations portables (arbre de dev,
//  AppImage, zip Windows), pas à un `/usr/bin/neost` : l'utilisateur n'écrit pas dans
//  `/usr/`, l'écriture échoue en silence ou ne réussit que pour root.
//
//  La règle, dans l'ordre — et elle ne SURPREND jamais l'installation portable :
//    1. si `<exeDir>/../neost.cfg` EXISTE, c'est lui. Rien ne change pour l'arbre
//       de dev, l'AppImage, le zip Windows, la borne — pas de migration, pas de
//       config qui « disparaît » après une mise à jour ;
//    2. sinon, si une config UTILISATEUR existe, c'est elle
//       (`$XDG_CONFIG_HOME/neost/neost.cfg`, défaut `~/.config/neost/` ;
//        `%APPDATA%\neost\neost.cfg` sous Windows) ;
//    3. sinon, on choisit où ÉCRIRE : à côté du binaire si ce dossier est
//       inscriptible (installation portable neuve) et hors d'un paquet macOS
//       (X.app/Contents), sinon dans la config utilisateur (installation système).
//
//  Fonction PURE : la règle prend ses sondes (existe ? inscriptible ? environnement ?)
//  en paramètre — le test les fournit en mémoire, la production les branche sur le
//  disque (comme `hostpath::Style` pour la sémantique Windows).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include "util/HostPath.hpp"

#include <functional>
#include <string>

namespace neost::cfgpath {

// Sondes injectables (cf. le bandeau) : en production elles regardent le disque et
// l'environnement, en test elles répondent depuis une table.
struct Probe {
    std::function<bool(const std::string&)> exists;       // ce fichier existe-t-il ?
    std::function<bool(const std::string&)> dirWritable;  // ce dossier est-il inscriptible ?
    std::function<std::string(const char*)> env;          // variable d'environnement (vide si absente)
};

// Sondes réelles (système de fichiers + getenv).
Probe systemProbe();

// Dossier de configuration UTILISATEUR, sans le nom de fichier. Vide si l'on ne
// sait pas le construire (ni XDG_CONFIG_HOME ni HOME, ni APPDATA sous Windows) —
// l'appelant retombe alors sur le dossier du binaire.
std::string userConfigDir(const Probe& p, hostpath::Style style = hostpath::kNative);

// Chemin COMPLET du neost.cfg à utiliser, selon la règle en quatre cas du bandeau.
std::string resolve(const std::string& exeDir, const Probe& p,
                    hostpath::Style style = hostpath::kNative);

// Dossier des profils nommés : TOUJOURS à côté du neost.cfg retenu — les deux se
// déplacent ensemble, sinon on installe des profils que la config ne retrouve pas.
std::string profilesDirFor(const std::string& cfgFile, hostpath::Style style = hostpath::kNative);

// Dossier des bureaux NeoST Workstation installés depuis le paquet : à côté du neost.cfg
// retenu, comme les profils. Dans l'arbre de développement, c'est workstations/ à la
// racine — l'emplacement que tools/workstation.py remplit déjà.
std::string workstationsDirFor(const std::string& cfgFile, hostpath::Style style = hostpath::kNative);

}  // namespace neost::cfgpath
