// =============================================================================
//  FileDialog — sélecteur de fichiers du système : AppKit, Windows, zenity ou kdialog.
//
//  Modal : l'émulation attend. Fil de l'interface seulement, hors rendu ImGui.
//  Harnais : NEOST_OPEN_FILE=CHEMIN répond à la place de l'utilisateur.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <string>

namespace neost::filedialog {

enum class Result { Selected, Cancelled, Unavailable };

// `extensions` : « st,msa,zip », sans point. `directory` : dossier de départ, vide = celui du système.
Result open(const std::string& title, const std::string& extensions, const std::string& directory, std::string& path);

}  // namespace neost::filedialog
