// =============================================================================
//  Utf8Io.cpp — cf. Utf8Io.hpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "util/Utf8Io.hpp"

#include <cerrno>
#include <cstdint>
#include <cstring>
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
std::FILE* fopenShared(const char* utf8, const char* mode) {
    const bool plus = std::strchr(mode, '+') != nullptr, read = mode[0] == 'r', append = mode[0] == 'a';
    const DWORD access = (read || plus ? GENERIC_READ : 0) | (!read || plus ? GENERIC_WRITE : 0);
    const HANDLE h = ::CreateFileW(widen(utf8).c_str(), access, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                   nullptr, read ? OPEN_EXISTING : append ? OPEN_ALWAYS : CREATE_ALWAYS,
                                   FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        const DWORD e = ::GetLastError();
        errno = e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND ? ENOENT
              : e == ERROR_ACCESS_DENIED || e == ERROR_SHARING_VIOLATION ? EACCES : EINVAL;
        return nullptr;
    }
    const int fd = ::_open_osfhandle(reinterpret_cast<intptr_t>(h),
                                     (plus ? _O_RDWR : read ? _O_RDONLY : _O_WRONLY) | (append ? _O_APPEND : 0) | _O_BINARY);
    if (fd < 0) { ::CloseHandle(h); return nullptr; }
    std::FILE* f = ::_fdopen(fd, mode);
    if (!f) ::_close(fd);
    return f;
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
    const std::wstring name = widen(utf8);
    const DWORD kind = times ? ::GetFileAttributesW(name.c_str()) : INVALID_FILE_ATTRIBUTES;
    if (kind == INVALID_FILE_ATTRIBUTES || !(kind & FILE_ATTRIBUTE_DIRECTORY))
        return ::_wutime(name.c_str(), times ? &t : nullptr);
    // _wutime refuse un dossier. Un handle de dossier demande FILE_FLAG_BACKUP_SEMANTICS
    // ([B] Microsoft Learn, CreateFileW, « Directories »). FILETIME : 100 ns depuis 1601.
    const HANDLE h = ::CreateFileW(name.c_str(), FILE_WRITE_ATTRIBUTES,
                                   FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                                   FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (h == INVALID_HANDLE_VALUE) { errno = EACCES; return -1; }
    const auto fileTime = [](int64_t seconds) {
        const uint64_t v = uint64_t(seconds + 11644473600LL) * 10000000u;
        return FILETIME{DWORD(v), DWORD(v >> 32)};
    };
    const FILETIME read = fileTime(times->actime), written = fileTime(times->modtime);
    const bool done = ::SetFileTime(h, nullptr, &read, &written) != 0;
    ::CloseHandle(h);
    if (!done) errno = EACCES;
    return done ? 0 : -1;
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
bool sameFile(std::FILE* f, const std::string& utf8) {
    BY_HANDLE_FILE_INFORMATION a{}, b{};
    const auto open = reinterpret_cast<HANDLE>(::_get_osfhandle(::_fileno(f)));
    if (open == INVALID_HANDLE_VALUE || !::GetFileInformationByHandle(open, &a)) return false;
    const HANDLE named = ::CreateFileW(widen(utf8).c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                       nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (named == INVALID_HANDLE_VALUE) return false;
    const bool ok = ::GetFileInformationByHandle(named, &b) != 0;
    ::CloseHandle(named);
    return ok && a.dwVolumeSerialNumber == b.dwVolumeSerialNumber && a.nFileIndexHigh == b.nFileIndexHigh
        && a.nFileIndexLow == b.nFileIndexLow;
}
std::FILE* fopenNew(const std::string& utf8) {
    const int fd = ::_wopen(widen(utf8).c_str(), _O_CREAT | _O_EXCL | _O_WRONLY | _O_BINARY, _S_IREAD | _S_IWRITE);
    if (fd < 0) return nullptr;
    std::FILE* f = ::_fdopen(fd, "wb");
    if (!f) ::_close(fd);
    return f;
}
#else
bool sameFile(std::FILE* f, const std::string& utf8) {
    struct stat a{}, b{};
    return ::fstat(::fileno(f), &a) == 0 && ::stat(utf8.c_str(), &b) == 0 && a.st_dev == b.st_dev && a.st_ino == b.st_ino;
}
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
