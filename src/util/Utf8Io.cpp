// =============================================================================
//  Utf8Io.cpp — cf. Utf8Io.hpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "util/Utf8Io.hpp"

#include <fcntl.h>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <direct.h>
#include <dirent.h>
#include <io.h>
#include <wchar.h>
#endif

namespace neost::u8 {

#if defined(_WIN32)
std::wstring widen(const std::string& utf8) {
    if (utf8.empty()) return {};
    // MB_ERR_INVALID_CHARS : sans lui, Windows (depuis Vista) remplace chaque séquence
    // invalide par U+FFFD et n'échoue jamais ([B] Microsoft Learn, MultiByteToWideChar,
    // « MB_ERR_INVALID_CHARS ») ; le repli ANSI ci-dessous était mort, et deux noms GEMDOS
    // qui ne différaient que par un octet ≥ $80 (« A\x84 », « A\x94 ») ouvraient le même
    // fichier hôte « A\uFFFD ».
    const int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(), int(utf8.size()), nullptr, 0);
    if (n <= 0) {
        // Pas de l'UTF-8 valide : lu comme de l'ANSI, la conduite d'avant.
        const int a = MultiByteToWideChar(CP_ACP, 0, utf8.data(), int(utf8.size()), nullptr, 0);
        std::wstring w(std::size_t(a > 0 ? a : 0), L'\0');
        if (a > 0) MultiByteToWideChar(CP_ACP, 0, utf8.data(), int(utf8.size()), w.data(), a);
        return w;
    }
    std::wstring w(std::size_t(n), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(), int(utf8.size()), w.data(), n);
    return w;
}

std::string narrow(const std::wstring& wide) {
    if (wide.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, wide.data(), int(wide.size()), nullptr, 0, nullptr, nullptr);
    std::string s(std::size_t(n > 0 ? n : 0), '\0');
    if (n > 0) WideCharToMultiByte(CP_UTF8, 0, wide.data(), int(wide.size()), s.data(), n, nullptr, nullptr);
    return s;
}

std::filesystem::path path(const std::string& utf8) { return std::filesystem::path(widen(utf8)); }
std::string string(const std::filesystem::path& p) { return narrow(p.wstring()); }

std::FILE* fopen(const char* utf8, const char* mode) {
    return ::_wfopen(widen(utf8).c_str(), widen(mode).c_str());
}
int stat(const char* utf8, struct stat* st) { return ::wstat(widen(utf8).c_str(), st); }
int access(const char* utf8, int mode) { return ::_waccess(widen(utf8).c_str(), mode); }
int mkdir(const char* utf8, int) { return ::_wmkdir(widen(utf8).c_str()); }
int rmdir(const char* utf8) { return ::_wrmdir(widen(utf8).c_str()); }
int unlink(const char* utf8) { return ::_wunlink(widen(utf8).c_str()); }
int rename(const char* from, const char* to) { return ::_wrename(widen(from).c_str(), widen(to).c_str()); }
int chmod(const char* utf8, int mode) { return ::_wchmod(widen(utf8).c_str(), mode); }
int utime(const char* utf8, const struct utimbuf* times) {
    // struct utimbuf et struct _utimbuf de MinGW : mêmes champs (actime, modtime).
    struct _utimbuf t{};
    if (times) { t.actime = times->actime; t.modtime = times->modtime; }
    return ::_wutime(widen(utf8).c_str(), times ? &t : nullptr);
}

Dir::Dir(const char* utf8) : handle_(::_wopendir(widen(utf8).c_str())) {}
Dir::~Dir() { if (handle_) ::_wclosedir(static_cast<_WDIR*>(handle_)); }
const char* Dir::next() {
    if (!handle_) return nullptr;
    const struct _wdirent* e = ::_wreaddir(static_cast<_WDIR*>(handle_));
    if (!e) return nullptr;
    name_ = narrow(e->d_name);
    return name_.c_str();
}
std::FILE* fopenNew(const std::string& utf8) {
    const int fd = ::_wopen(widen(utf8).c_str(), _O_CREAT | _O_EXCL | _O_WRONLY | _O_BINARY, _S_IREAD | _S_IWRITE);
    if (fd < 0) return nullptr;
    std::FILE* f = ::_fdopen(fd, "wb");
    if (!f) ::_close(fd);
    return f;
}
#else
std::FILE* fopenNew(const std::string& utf8) {
    const int fd = ::open(utf8.c_str(), O_CREAT | O_EXCL | O_WRONLY | O_CLOEXEC, 0666);
    if (fd < 0) return nullptr;
    std::FILE* f = ::fdopen(fd, "wb");
    if (!f) ::close(fd);
    return f;
}

Dir::Dir(const char* utf8) : handle_(::opendir(utf8)) {}
Dir::~Dir() { if (handle_) ::closedir(static_cast<DIR*>(handle_)); }
const char* Dir::next() {
    if (!handle_) return nullptr;
    const struct dirent* e = ::readdir(static_cast<DIR*>(handle_));
    return e ? e->d_name : nullptr;
}
#endif

}  // namespace neost::u8
