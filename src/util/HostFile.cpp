// =============================================================================
//  HostFile.cpp — cf. HostFile.hpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "util/HostFile.hpp"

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
        if (!ownerWritable(target.string())) { err = "read-only file"; return false; }
        perms = fs::status(target, ec).permissions();
    }
    fs::path tmp = target;
    tmp += ".tmp";
    {
        std::ofstream o(tmp, std::ios::binary | std::ios::trunc);
        if (!o) { err = "cannot create tmp file"; return false; }
        // Avant le contenu : un fichier privé ne devient pas lisible le temps de l'écrire.
        // Sans effet, et sans gravité, là où le système de fichiers n'a pas de droits.
        if (exists) fs::permissions(tmp, perms, ec);
        if (size) o.write(reinterpret_cast<const char*>(data), std::streamsize(size));
        o.flush();   // sans quoi l'erreur d'E/S ne sort qu'à la fermeture, en silence
        if (!o.good()) {
            o.close();
            fs::remove(tmp, ec);
            err = "tmp write failed (disk full?)";
            return false;
        }
    }
    // fs::rename et PAS std::rename : le rename C de la CRT Windows échoue quand la
    // destination existe ; celui-ci remplace atomiquement sur les deux OS.
    fs::rename(tmp, target, ec);
    if (ec) {
        err = "cannot replace (" + ec.message() + ")";
        fs::remove(tmp, ec);
        return false;
    }
    return true;
}

}  // namespace neost::hostfile
