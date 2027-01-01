// KryoFlux STREAM : le fichier du cylindre 0, face 0 désigne tout le jeu de pistes.
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace kryoflux {
inline constexpr std::size_t kMaxTrack = 2u << 20;
inline constexpr std::size_t kMaxDisk = 192u << 20;
// Renvoie le nom de la première piste du même disque, ou une chaîne vide.
std::string firstTrack(const std::string& path);
bool isFirstTrack(const std::string& path);
bool load(const std::string& path, std::vector<uint8_t>& scp, std::string& error);
}
