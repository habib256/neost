// =============================================================================
//  HostFile.hpp — réécriture ATOMIQUE d'un fichier de l'utilisateur (tmp + rename).
//
//  Une image réécrite en entier (.msa ré-encodée, compagnon .wd1772) ne doit ni être
//  tronquée par une coupure, ni changer de nature au passage. Renommer un temporaire
//  par-dessus le chemin remplaçait le LIEN SYMBOLIQUE au lieu du fichier qu'il désigne,
//  rendait les droits par défaut à un fichier privé, et passait outre la lecture seule
//  (le renommage ne demande que le droit d'écrire dans le dossier).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>

namespace neost::hostfile {

// Droit d'écriture du PROPRIÉTAIRE (Hatari Floppy_IsWriteProtected, mode automatique).
// Via std::filesystem : sous Windows, l'attribut « lecture seule ».
bool ownerWritable(const std::string& path);

// Compare aussi les alias (liens et composants relatifs), y compris deux chemins
// qui désignent une même destination encore inexistante.
bool sameFile(const std::string& a, const std::string& b);

// Vérifie si le dossier peut accueillir un temporaire de replaceContents.
bool probeWritableDirectory(const std::string& directory);

// Remplace tout le contenu de `path`, ou le crée. Les liens sont suivis, les droits du
// fichier gardés ; un fichier en lecture seule ou un lien pendant est REFUSÉ. Sur échec le
// fichier est intact et `err` (en anglais, pour le journal) dit pourquoi.
bool replaceContents(const std::string& path, const uint8_t* data, std::size_t size, std::string& err);

}  // namespace neost::hostfile
