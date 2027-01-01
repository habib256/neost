// KryoFlux STREAM : le fichier du cylindre 0, face 0 désigne tout le jeu de pistes.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace kryoflux {
// Renvoie le nom de la première piste du même disque, ou une chaîne vide.
std::string firstTrack(const std::string& path);
bool isFirstTrack(const std::string& path);
bool load(const std::string& path, std::vector<uint8_t>& scp, std::string& error);
}
