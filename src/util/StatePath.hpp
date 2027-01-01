// =============================================================================
//  StatePath.hpp — Chemin de l'hôte tel qu'un état l'inscrit.
//
//  Un état nomme les supports montés par leur chemin. Deux joueurs n'ont pas le même
//  dossier de sauvegardes : à émulation identique, leurs états différaient par ces
//  octets, et par leur taille quand les chemins n'ont pas la même longueur. Or le jeu
//  en réseau de RetroArch compare l'empreinte de l'état ENTIER pour savoir si les deux
//  machines vont ensemble, et sa taille (network/netplay/netplay_frontend.c:3227-3249
//  et 6129-6135 @ v1.22.2). Un frontend qui range ses copies privées dans un dossier à lui le déclare
//  (Machine::setStatePathBase) : ce préfixe s'écrit « /neost ».
//
//  À la reprise, rien de neuf : la disquette passe par le résolveur du frontend
//  (Fdc::setMediaPathResolver), la racine d'un C: par GemdosHd::stateRebase, comme pour
//  l'état d'une autre machine. Les états d'avant se relisent.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <algorithm>
#include <string>

namespace neost {

#ifdef _WIN32
inline constexpr bool kWindowsPaths = true;
#else
inline constexpr bool kWindowsPaths = false;
#endif

// `base` sans séparateur final ; vide = chemin rendu tel quel. Sous Windows, le même dossier
// s'écrit avec « / » ou « \ » (RetroArch et std::filesystem les mélangent) et dans les deux
// casses : la comparaison les confond, et le chemin inscrit n'a que des « / ».
inline std::string statePath(const std::string& path, const std::string& base, bool windows = kWindowsPaths) {
    const auto fold = [windows](char c) {
        if (!windows) return c;
        return c == '\\' ? '/' : c >= 'A' && c <= 'Z' ? char(c + 32) : c;
    };
    if (base.empty() || path.size() <= base.size()
        || !std::equal(base.begin(), base.end(), path.begin(), [&](char a, char b) { return fold(a) == fold(b); }))
        return path;
    const char next = path[base.size()];
    if (next != '/' && next != '\\') return path;
    std::string out = "/neost" + path.substr(base.size());
    if (windows) std::replace(out.begin(), out.end(), '\\', '/');
    return out;
}

}  // namespace neost
