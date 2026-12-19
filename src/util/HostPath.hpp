// =============================================================================
//  HostPath.hpp — LA définition des chemins de l'HÔTE, une seule fois.
//
//  Pourquoi ce module existe : NeoST avait QUATRE notions concurrentes de
//  « chemin absolu » — GemdosHd (port de File_MakeAbsoluteName), les deux
//  résolveurs de main.cpp, et le lambda `resolve` de --from-cfg côté headless.
//  Toutes appliquaient la règle Unix « ça commence par '/' ». Sous Windows un
//  chemin absolu commence par une LETTRE DE LECTEUR (« C:\Temp ») ou une racine
//  UNC (« \\serveur\partage ») : le dossier glissé sur la fenêtre était donc pris
//  pour relatif et préfixé du répertoire courant, ce qui a rendu le lecteur C:
//  inutilisable sur TOUS les paquets Windows (issue #37) — et le même défaut
//  dormait encore dans --from-cfg après le correctif.
//
//  Deux règles de conception :
//
//   · SÉPARATEUR INTERNE = '/'. Win32 accepte '/' dans toutes ses API fichier ;
//     normaliser à l'entrée évite d'avoir à comparer deux séparateurs partout
//     (c'est déjà ce que fait GemdosHd, dont tout le corps compare avec '/').
//
//   · LE STYLE EST UN PARAMÈTRE D'EXÉCUTION, pas un #ifdef. C'est LA leçon de
//     l'issue #37 : personne ne pouvait exercer la sémantique Windows depuis un
//     Mac ou une CI Linux, donc personne ne l'a exercée. Avec `Style`, l'auto-test
//     valide les deux mondes sur n'importe quelle machine — cf. tests/selftest_logic.cpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

#include <string>

namespace neost::hostpath {

// Style de chemin de l'hôte. `Native` n'est PAS une troisième valeur : c'est
// celle des deux qui correspond à la plateforme de compilation.
enum class Style { Posix, Windows };

constexpr Style kNative =
#if defined(_WIN32)
    Style::Windows;
#else
    Style::Posix;
#endif

constexpr char SEP = '/';        // séparateur interne (accepté par Win32 aussi)

// « C: », « c:/… » — préfixe de lecteur Windows.
bool hasDriveLetter(const std::string& p);

// Chemin à ouvrir directement, sans préfixer un dossier de recherche. Sous Windows
// cela inclut les chemins qualifiés par un lecteur (« C:jeu.st ») et ceux ancrés
// à la racine du lecteur courant (« /jeu.st »).
bool isAbsolute(const std::string& p, Style style = kNative);

// '\' → '/' (sans effet en style Posix, où '\' est un caractère de nom LÉGAL —
// convertir y casserait les noms de fichiers, d'où le paramètre).
std::string normalizeSeparators(std::string p, Style style = kNative);

// Normalise les séparateurs puis retire ceux de fin (File_CleanFileName).
// Préserve « C:/ » sous Windows : « C: » désigne le dossier courant du lecteur.
std::string stripTrailingSep(std::string p, Style style = kNative);

// Concatène en garantissant un séparateur unique. Un `tail` absolu écrase `base`
// (sémantique de std::filesystem::path::operator/ et du bon sens : joindre une
// base à un chemin déjà absolu était exactement le bug #37).
std::string join(const std::string& base, const std::string& tail, Style style = kNative);

// Résolution LEXICALE : normalise les séparateurs, préfixe `cwd` si le chemin est
// relatif, puis résout « . » et « .. » sans toucher au disque. Sous Windows,
// un chemin qualifié mais relatif à un autre lecteur garde son préfixe : seul
// l'hôte connaît le répertoire courant de cet autre lecteur.
std::string lexicalAbsolute(const std::string& p, const std::string& cwd,
                            Style style = kNative);

// Idem, avec le répertoire courant du processus.
std::string makeAbsolute(const std::string& p);

// Répertoire courant du processus, séparateurs normalisés ('\' sous Windows).
// Recomposition Unicode NFD → NFC d'un nom de fichier UTF-8, restreinte aux
// caractères qui EXISTENT dans le jeu Atari (port de Str_DecomposedToPrecomposedUtf8,
// hatari/src/str.c:726).
//
// POURQUOI, et pourquoi ce n'est pas cosmétique : macOS rend les noms de fichiers en
// forme DÉCOMPOSÉE (NFD) — « café » y est stocké « cafe » + U+0301 (accent aigu
// combinant), soit 6 caractères. Le code Atari, lui, ne connaît qu'un octet unique
// par lettre accentuée. Sans recomposition, un fichier accentué du lecteur GEMDOS est
// INTROUVABLE depuis le TOS : la comparaison de noms échoue et le listing affiche des
// caractères parasites. Nul sur Linux (déjà en NFC) ; le port est donc sans effet
// mesurable ailleurs, ce qui est exactement ce qu'on veut.
//
// Fonction PURE et sans #ifdef, pour la même raison que `Style` ci-dessus : l'auto-test
// l'exerce depuis n'importe quelle machine (cf. tests/selftest_logic.cpp).
// La chaîne ne s'allonge jamais : deux caractères UTF-8 en deviennent un.
std::string precomposeUtf8(const std::string& s);

// Jeu de caractères de l'Atari ↔ UTF-8, pour les noms du lecteur GEMDOS (0.7.9).
// [B] Unicode Consortium, « Atari ST/TT Character Set to Unicode » (ATARIST.TXT,
// Public/MAPPINGS/VENDORS/MISC) : octets $80-$FF ; table recopiée de
// [D] hatari/src/str.c:396-414 @ 36a8acf0 (mapAtariToUnicode, même source).
// Un nom Atari à octet ≥ $80 (É = $90) n'est pas de l'UTF-8 : Windows le refuse
// (u8::widen), macOS aussi (EILSEQ sur APFS), Linux l'écrit tel quel.
// atariToUtf8 : chaque octet ≥ $80 devient son caractère en UTF-8 (forme NFC) ; le
// reste est recopié. utf8ToAtari : faux si `s` n'est pas de l'UTF-8 valide ou si un de
// ses caractères manque au jeu de l'Atari (`out` est alors indéfini). Fonctions pures.
std::string atariToUtf8(const std::string& s);
bool utf8ToAtari(const std::string& s, std::string& out);

std::string currentDir();

}  // namespace neost::hostpath
