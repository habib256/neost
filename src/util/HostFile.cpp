// =============================================================================
//  HostFile.cpp — cf. HostFile.hpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "util/HostFile.hpp"
#include "util/Utf8Io.hpp"

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <system_error>

namespace fs = std::filesystem;

namespace neost::hostfile {

bool ownerWritable(const std::string& path) {
    std::error_code ec;
    const fs::perms pm = fs::status(path, ec).permissions();
    return !ec && (pm & fs::perms::owner_write) != fs::perms::none;
}

bool sameFile(const std::string& a, const std::string& b) {
    if (a.empty() || b.empty()) return false;
    std::error_code ec;
    if (fs::equivalent(a, b, ec)) return true;
    auto normalize = [](const fs::path& path) {
        std::error_code error;
        const auto absolute = fs::absolute(path, error);
        if (error) return path.lexically_normal();
        const auto canonical = fs::weakly_canonical(absolute, error);
        return error ? absolute.lexically_normal() : canonical;
    };
    return normalize(a) == normalize(b);
}

namespace {
fs::path reserveStage(const fs::path& directory, std::error_code& ec) {
    // Réserver un répertoire propre à cette opération, sur le même volume que
    // la destination. create_directory départage aussi deux processus concurrents.
    static std::atomic<unsigned> sequence{0};
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const std::string prefix = ".neost-write-" + std::to_string(stamp) + "-";
    for (int attempt = 0; attempt < 16; ++attempt) {
        const auto candidate = directory / (prefix + std::to_string(sequence++));
        if (fs::create_directory(candidate, ec)) return candidate;
        if (ec && ec != std::errc::file_exists) break;
    }
    return {};
}
}  // namespace

bool probeWritableDirectory(const std::string& directory) {
    std::error_code ec;
    const fs::path stage = reserveStage(directory, ec);
    return !stage.empty() && fs::remove(stage, ec);
}

bool replaceContents(const std::string& path, const uint8_t* data, std::size_t size, std::string& err) {
    std::error_code ec;
    fs::path target(path);
    const bool isLink = fs::is_symlink(fs::symlink_status(target, ec));
    const bool exists = fs::exists(target, ec);
    if (isLink && !exists) { err = "dangling symbolic link"; return false; }
    fs::perms perms = fs::perms::unknown;
    if (exists) {
        // Le fichier désigné, pas le lien. Un chemin ordinaire reste tel quel.
        if (isLink) {
            target = fs::canonical(target, ec);
            if (ec) { err = ec.message(); return false; }
        }
        const auto status = fs::status(target, ec);
        if (ec) { err = ec.message(); return false; }
        if (!fs::is_regular_file(status)) { err = "not a regular file"; return false; }
        perms = status.permissions();
        if ((perms & fs::perms::owner_write) == fs::perms::none) {
            err = "read-only file";
            return false;
        }
    }

    const fs::path stage = reserveStage(target.parent_path(), ec);
    if (stage.empty()) {
        err = ec ? "cannot create temporary directory (" + ec.message() + ")"
                 : "cannot reserve temporary directory";
        return false;
    }
    const fs::path tmp = stage / "data";
    auto cleanup = [&] {
        std::error_code ignored;
        fs::remove(tmp, ignored);
        fs::remove(stage, ignored);
    };

    std::ofstream o(neost::u8::path(tmp), std::ios::binary);
    if (o) {
        // Avant le contenu : un fichier privé ne devient pas lisible le temps de l'écrire.
        if (exists) fs::permissions(tmp, perms, ec);
        if (!ec && size) o.write(reinterpret_cast<const char*>(data), std::streamsize(size));
        o.close();   // le dernier vidage peut être le premier à signaler une erreur
    }
    if (!o || ec) {
        err = ec ? "cannot preserve file permissions (" + ec.message() + ")"
                 : "temporary write failed (disk full?)";
        cleanup();
        return false;
    }
    // fs::rename et PAS std::rename : le rename C de la CRT Windows échoue quand la
    // destination existe ; celui-ci remplace atomiquement sur les deux OS.
    fs::rename(tmp, target, ec);
    cleanup();
    if (ec) {
        err = "cannot replace (" + ec.message() + ")";
        return false;
    }
    return true;
}

}  // namespace neost::hostfile
