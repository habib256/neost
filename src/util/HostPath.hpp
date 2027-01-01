//  HostPath.hpp — la seule définition des chemins de l'hôte.
//
//   · Séparateur interne = '/'. Win32 l'accepte dans toutes ses API fichier ;
//     normaliser à l'entrée évite de comparer deux séparateurs partout.
//   · Le style est un paramètre d'exécution, pas un #ifdef : l'auto-test valide
//     les sémantiques Posix et Windows sur n'importe quelle machine
//     (tests/selftest_logic.cpp). Sous Windows, un chemin absolu commence par une
//     lettre de lecteur (« C:\Temp ») ou une racine UNC (« \\serveur\partage »),
//     pas par '/' : le préfixer du répertoire courant était le bug de l'issue #37.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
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
// (sémantique de std::filesystem::path::operator/).
std::string join(const std::string& base, const std::string& tail, Style style = kNative);

// Résolution LEXICALE : normalise les séparateurs, préfixe `cwd` si le chemin est
// relatif, puis résout « . » et « .. » sans toucher au disque. Sous Windows,
// un chemin qualifié mais relatif à un autre lecteur garde son préfixe : seul
// l'hôte connaît le répertoire courant de cet autre lecteur.
std::string lexicalAbsolute(const std::string& p, const std::string& cwd,
                            Style style = kNative);

// Idem, avec le répertoire courant du processus.
std::string makeAbsolute(const std::string& p);

// Recomposition Unicode NFD → NFC d'un nom de fichier UTF-8, restreinte aux
// caractères du jeu Atari (port de Str_DecomposedToPrecomposedUtf8,
// hatari/src/str.c:726). macOS rend les noms en NFD (« é » = « e » + U+0301) ; le
// TOS n'a qu'un octet par lettre accentuée : sans recomposition, un fichier accentué
// du lecteur GEMDOS est introuvable depuis le TOS. Sans effet sur Linux (déjà NFC).
// Fonction pure, sans #ifdef (auto-test sur toute machine). La chaîne ne s'allonge
// jamais : deux caractères UTF-8 en deviennent un.
std::string precomposeUtf8(const std::string& s);

// Jeu de caractères de l'Atari ↔ UTF-8, pour les noms du lecteur GEMDOS.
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

// Répertoire courant du processus, séparateurs normalisés ('\' → '/' sous Windows).
std::string currentDir();

}  // namespace neost::hostpath
