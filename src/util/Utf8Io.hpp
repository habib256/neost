// =============================================================================
//  Utf8Io.hpp — Ouvrir un fichier de l'hôte par un chemin UTF-8, Windows compris.
//
//  Les chemins de NeoST sont des std::string en UTF-8 : c'est ce que donnent
//  RetroArch (libretro), GLFW et les fichiers de configuration. Sous Windows, les
//  fonctions « étroites » du CRT (fopen, stat, opendir, mkdir…) et les flux ouverts
//  par un const char* lisent la page de code ANSI : un dossier accentué ou un nom
//  non latin y devient introuvable. Le bureau et le headless s'en tiraient par le
//  manifeste UTF-8 du processus (packaging/windows/neost.rc) ; une DLL chargée par
//  RetroArch n'a pas ce recours (le manifeste est celui de l'exécutable hôte).
//
//  Règle : toute ouverture d'un fichier hôte du cœur et du module libretro passe par
//  ces fonctions. Sous Linux et macOS, elles appellent la fonction POSIX du même nom,
//  sans conversion : rien n'y change. Sous Windows, elles convertissent en UTF-16
//  (MultiByteToWideChar) et appellent la variante large (_wfopen, wstat, _wopendir…).
//
//  std::filesystem : libstdc++ (MinGW, seul compilateur Windows de NeoST et du buildbot
//  de libretro) lit déjà un std::string comme de l'UTF-8 ([D] libstdc++
//  bits/fs_path.h:900-930 @ 16.2.0, path::_S_convert, branche
//  _GLIBCXX_FILESYSTEM_IS_WINDOWS). u8::path le fait explicitement, pour ne pas dépendre
//  de la bibliothèque (MSVC lit de l'ANSI).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

#include <cstdio>
#include <filesystem>
#include <string>

#include <sys/stat.h>
#include <sys/types.h>
#if defined(_WIN32)
#include <sys/utime.h>
#else
#include <dirent.h>
#include <unistd.h>
#include <utime.h>
#endif

namespace neost::u8 {

#if defined(_WIN32)
std::wstring widen(const std::string& utf8);
std::string narrow(const std::wstring& wide);

std::filesystem::path path(const std::string& utf8);
std::string string(const std::filesystem::path& p);
std::FILE* fopen(const char* utf8, const char* mode);
std::FILE* fopenShared(const char* utf8, const char* mode);
int stat(const char* utf8, struct stat* st);
int access(const char* utf8, int mode);
int mkdir(const char* utf8, int mode);
int rmdir(const char* utf8);
int unlink(const char* utf8);
int rename(const char* from, const char* to);
int chmod(const char* utf8, int mode);
int utime(const char* utf8, const struct utimbuf* times);
#else
inline std::filesystem::path path(const std::string& utf8) { return std::filesystem::path(utf8); }
inline std::string string(const std::filesystem::path& p) { return p.string(); }
inline std::FILE* fopen(const char* utf8, const char* mode) { return std::fopen(utf8, mode); }
inline std::FILE* fopenShared(const char* utf8, const char* mode) { return std::fopen(utf8, mode); }
inline int stat(const char* utf8, struct stat* st) { return ::stat(utf8, st); }
inline int access(const char* utf8, int mode) { return ::access(utf8, mode); }
inline int mkdir(const char* utf8, int mode) { return ::mkdir(utf8, mode_t(mode)); }
inline int rmdir(const char* utf8) { return ::rmdir(utf8); }
inline int unlink(const char* utf8) { return ::unlink(utf8); }
inline int rename(const char* from, const char* to) { return std::rename(from, to); }
inline int chmod(const char* utf8, int mode) { return ::chmod(utf8, mode_t(mode)); }
inline int utime(const char* utf8, const struct utimbuf* times) { return ::utime(utf8, times); }
#endif

// Surcharges de commodité : un chemin déjà en std::filesystem::path passe tel quel, une
// chaîne C comme une std::string (sans elles, l'appel serait ambigu).
inline const std::filesystem::path& path(const std::filesystem::path& p) { return p; }
inline std::filesystem::path path(const char* utf8) { return path(std::string(utf8)); }
inline std::FILE* fopen(const std::string& utf8, const char* mode) { return fopen(utf8.c_str(), mode); }
// fopenShared : un fichier que NeoST peut renommer ou effacer pendant qu'il est ouvert (une reprise
// d'état défait des fichiers que le programme tient encore). C'est la règle de POSIX ; Windows la
// refuse aux fichiers de fopen, qui ne partagent pas l'effacement ([B] Microsoft Learn, CreateFileW,
// FILE_SHARE_DELETE).
// Le fichier ouvert `f` est-il celui que nomme `utf8` ? POSIX : même périphérique et même inode.
// Windows ne remplit pas ces champs de la même façon selon fstat et stat ([B] Microsoft Learn, _fstat
// et _stat, st_dev et st_ino) : on compare le volume et l'index du fichier.
bool sameFile(std::FILE* f, const std::string& utf8);
// Crée un fichier qui n'existe pas encore, en écriture binaire (nullptr s'il existe). Le
// mode « wbx » de C11 n'est compris que de l'UCRT ([B] Microsoft Learn, fopen, modificateur
// x, absent avant Visual Studio 2015) ; le msvcrt.dll des chaînes MXE, dont celle du buildbot
// de libretro, le refuse ou l'ignore : open(O_CREAT | O_EXCL) partout.
std::FILE* fopenNew(const std::string& utf8);

// Lecture d'un dossier : noms rendus en UTF-8 (« . » et « .. » compris, comme readdir).
class Dir {
public:
    explicit Dir(const char* utf8);
    explicit Dir(const std::string& utf8) : Dir(utf8.c_str()) {}
    ~Dir();
    Dir(const Dir&) = delete;
    Dir& operator=(const Dir&) = delete;
    explicit operator bool() const { return handle_ != nullptr; }
    // Nom suivant, nullptr à la fin. Valable jusqu'à l'appel suivant.
    const char* next();

private:
    void* handle_ = nullptr;
#if defined(_WIN32)
    std::string name_;
#endif
};

}  // namespace neost::u8
