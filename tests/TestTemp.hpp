#pragma once
// =============================================================================
//  TestTemp.hpp — dossiers temporaires des tests : un dossier racine par processus.
//
//  Les tests écrivaient sous temp_directory_path() à des noms fixes (« neost-state-refusal »,
//  « neost_selftest_dwarf.elf »…) : deux neost-selftest lancés ensemble se marchaient dessus,
//  et l'un échouait à tort. Tout passe maintenant sous temp/neost-tests-<pid>/, créé au premier
//  usage et effacé à la sortie du processus (atexit). Un reste laissé par un processus tué au
//  même pid est effacé à la création.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include <cstdlib>
#include <filesystem>
#include <string>
#include <system_error>
#if defined(_WIN32)
#include <process.h>
#else
#include <unistd.h>
#endif

namespace neost::testtmp {

inline std::filesystem::path root() {
    // Chemin alloué et jamais détruit : le gestionnaire d'atexit passe APRÈS les destructeurs
    // des statiques construites avant son inscription (un statique local détruit rendait un
    // chemin vide, et le dossier restait).
    static const std::filesystem::path* dir = [] {
        std::error_code ec;
#if defined(_WIN32)
        const long pid = long(_getpid());
#else
        const long pid = long(getpid());
#endif
        auto* p = new std::filesystem::path(std::filesystem::temp_directory_path(ec) / ("neost-tests-" + std::to_string(pid)));
        std::filesystem::remove_all(*p, ec);
        std::filesystem::create_directories(*p, ec);
        std::atexit([] { std::error_code e; std::filesystem::remove_all(*dir, e); });
        return p;
    }();
    return *dir;
}

// Même signature que temp_directory_path(ec).
inline std::filesystem::path root(std::error_code& ec) {
    ec.clear();
    return root();
}

}  // namespace neost::testtmp
