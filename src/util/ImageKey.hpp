// Empreinte FNV-1a du support original. La copie modifiable conserve son identité
// au fil des écritures de l'Atari et après un déplacement de l'original homonyme.
#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include "util/Utf8Io.hpp"

namespace neost {

constexpr uint64_t kImageHashSeed = 14695981039346656037ULL;
inline uint64_t hashImageBytes(uint64_t h, const uint8_t* p, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) h = (h ^ p[i]) * 1099511628211ULL;
    return h;
}

inline std::string imageKey(uint64_t h) {
    char out[32];
    std::snprintf(out, sizeof out, "img-%016llx", static_cast<unsigned long long>(h));
    return out;
}

inline uint64_t imageNameHash(const std::filesystem::path& path) {
    const auto name = path.filename().u8string();
    return hashImageBytes(kImageHashSeed, reinterpret_cast<const uint8_t*>(name.c_str()), name.size() + 1);
}

inline std::string fileImageKey(const std::filesystem::path& path) {
    std::ifstream file(neost::u8::path(path), std::ios::binary);
    if (!file) return {};
    std::array<uint8_t, 65536> chunk;
    uint64_t h = imageNameHash(path);
    do {
        file.read(reinterpret_cast<char*>(chunk.data()), chunk.size());
        h = hashImageBytes(h, chunk.data(), static_cast<std::size_t>(file.gcount()));
    } while (file);
    return file.eof() && !file.bad() ? imageKey(h) : std::string();
}

} // namespace neost
