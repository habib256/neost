#pragma once

// Adaptateur natif Windows, à inclure seulement depuis NfHostFs.cpp.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winternl.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <cwchar>

namespace {
using NativeHandle = HANDLE;
using HostOffset = int64_t;
const NativeHandle kInvalidHandle = INVALID_HANDLE_VALUE;
constexpr int O_DIRECTORY = 0x00010000;
constexpr int O_NOFOLLOW = 0x00020000;
constexpr int O_NONBLOCK = 0;
constexpr int O_CLOEXEC = 0;
constexpr int AT_SYMLINK_NOFOLLOW = 0;
constexpr int AT_REMOVEDIR = 1;
constexpr int kWriteAttributes = 0x00040000;
constexpr int kOpenDir = O_RDONLY | O_DIRECTORY | O_NOFOLLOW;
// Les handles ouverts depuis la racine gardent leur nom jusqu'à leur fermeture.
constexpr DWORD kShare = FILE_SHARE_READ | FILE_SHARE_WRITE;

struct HostStat {
    unsigned st_mode;
    DWORD st_dev;
    uint64_t st_ino;
    DWORD st_nlink;
    int64_t st_size;
    int64_t st_blocks;
    unsigned st_blksize;
    time_t st_atime, st_mtime, st_ctime;
    timespec st_atim, st_mtim, st_ctim;
};
struct HostSpace {
    uint64_t f_frsize, f_blocks, f_bavail, f_files, f_favail;
};

std::wstring pathUtf16(std::string_view input) {
    if (input.empty() || input.size() > INT_MAX) return {};
    const int size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, input.data(),
                                         static_cast<int>(input.size()), nullptr, 0);
    if (!size) return {};
    std::wstring result(size, L'\0');
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, input.data(),
                            static_cast<int>(input.size()), result.data(), size)) return {};
    return result;
}

void hostClose(NativeHandle h) { CloseHandle(h); }

int windowsError(DWORD error) {
    switch (error) {
    case ERROR_FILE_NOT_FOUND:
    case ERROR_PATH_NOT_FOUND: errno = ENOENT; break;
    case ERROR_INVALID_NAME:
    case ERROR_ACCESS_DENIED:
    case ERROR_SHARING_VIOLATION:
    case ERROR_DELETE_PENDING:
    case ERROR_CANNOT_MAKE: errno = EACCES; break;
    case ERROR_FILE_EXISTS:
    case ERROR_ALREADY_EXISTS: errno = EEXIST; break;
    case ERROR_DIR_NOT_EMPTY: errno = ENOTEMPTY; break;
    case ERROR_WRITE_PROTECT: errno = EROFS; break;
    case ERROR_HANDLE_DISK_FULL:
    case ERROR_DISK_FULL: errno = ENOSPC; break;
    case ERROR_NOT_SAME_DEVICE: errno = EXDEV; break;
    case ERROR_DIRECTORY: errno = ENOTDIR; break;
    case ERROR_FILENAME_EXCED_RANGE: errno = ENAMETOOLONG; break;
    case ERROR_TOO_MANY_OPEN_FILES: errno = EMFILE; break;
    default: errno = EIO; break;
    }
    return -1;
}

NativeHandle checkedWindowsHandle(NativeHandle h, bool requireDirectory) {
    if (h == kInvalidHandle) {
        windowsError(GetLastError());
        return h;
    }
    FILE_ATTRIBUTE_TAG_INFO info{};
    if (GetFileType(h) != FILE_TYPE_DISK ||
        !GetFileInformationByHandleEx(h, FileAttributeTagInfo, &info, sizeof info) ||
        (info.FileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
        hostClose(h);
        errno = ENOENT;
        return kInvalidHandle;
    }
    if (requireDirectory && !(info.FileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
        hostClose(h);
        errno = ENOTDIR;
        return kInvalidHandle;
    }
    return h;
}

NativeHandle hostOpenRoot(const std::string& path) {
    const auto name = pathUtf16(path);
    if (name.empty()) return kInvalidHandle;
    return checkedWindowsHandle(CreateFileW(name.c_str(), GENERIC_READ, kShare, nullptr,
                                            OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS |
                                            FILE_FLAG_OPEN_REPARSE_POINT, nullptr), true);
}

template <typename Fn>
Fn ntdll(const char* exportName) {
    const FARPROC addr = GetProcAddress(GetModuleHandleW(L"ntdll.dll"), exportName);
    Fn fn = nullptr;
    static_assert(sizeof fn == sizeof addr);
    std::memcpy(&fn, &addr, sizeof fn);
    return fn;
}

std::wstring checkedComponent(const char* component) {
    auto name = pathUtf16(component);
    if (name.empty() || name == L"." || name == L".." ||
        name.find_first_of(L"/\\:") != std::wstring::npos ||
        name.size() > USHRT_MAX / sizeof(wchar_t)) {
        errno = EACCES;
        return {};
    }
    return name;
}

NativeHandle openRelative(NativeHandle parent, const char* component, ACCESS_MASK access,
                          ULONG disposition, bool directory, ULONG attributes = 0) {
    auto name = checkedComponent(component);
    if (name.empty()) return kInvalidHandle;
    static const auto ntCreate = ntdll<decltype(&NtCreateFile)>("NtCreateFile");
    static const auto statusError = ntdll<decltype(&RtlNtStatusToDosError)>("RtlNtStatusToDosError");
    if (!ntCreate || !statusError) {
        errno = ENOSYS;
        return kInvalidHandle;
    }
    const auto bytes = static_cast<USHORT>(name.size() * sizeof(wchar_t));
    UNICODE_STRING part{bytes, bytes, name.data()};
    constexpr ULONG kDontReparse = 0x00001000;
    OBJECT_ATTRIBUTES object{};
    InitializeObjectAttributes(&object, &part, OBJ_CASE_INSENSITIVE | kDontReparse, parent, nullptr);
    IO_STATUS_BLOCK io{};
    HANDLE h = INVALID_HANDLE_VALUE;
    const ULONG option = FILE_OPEN_REPARSE_POINT | FILE_SYNCHRONOUS_IO_NONALERT |
                         (directory ? FILE_DIRECTORY_FILE : 0);
    const NTSTATUS status = ntCreate(&h, access | SYNCHRONIZE, &object, &io, nullptr, attributes,
                                     kShare, disposition, option, nullptr, 0);
    if (status < 0) {
        constexpr NTSTATUS kReparseEncountered = static_cast<NTSTATUS>(0xc000050bu);
        if (status == kReparseEncountered) errno = ENOENT;
        else windowsError(statusError(status));
        return kInvalidHandle;
    }
    return checkedWindowsHandle(h, directory);
}

NativeHandle reopenDirectory(NativeHandle parent, ACCESS_MASK access) {
    // Réouvrir l'objet épinglé par son identifiant, sans résoudre de nom hôte.
    BY_HANDLE_FILE_INFORMATION info{};
    if (!GetFileInformationByHandle(parent, &info)) {
        windowsError(GetLastError());
        return kInvalidHandle;
    }
    FILE_ID_DESCRIPTOR id{};
    id.dwSize = sizeof id;
    id.Type = FileIdType;
    id.FileId.QuadPart = (uint64_t(info.nFileIndexHigh) << 32) | info.nFileIndexLow;
    return checkedWindowsHandle(OpenFileById(parent, &id, access, kShare, nullptr,
                                             FILE_FLAG_BACKUP_SEMANTICS |
                                             FILE_FLAG_OPEN_REPARSE_POINT), true);
}

NativeHandle hostOpenAt(NativeHandle parent, const char* component, int flags, unsigned = 0) {
    const bool directory = (flags & O_DIRECTORY) != 0;
    const bool create = (flags & (O_CREAT | O_EXCL)) == (O_CREAT | O_EXCL);
    ACCESS_MASK access = FILE_READ_ATTRIBUTES;
    if (!(flags & O_WRONLY)) access |= FILE_READ_DATA;
    if (flags & (O_WRONLY | O_RDWR)) access |= FILE_WRITE_DATA | FILE_APPEND_DATA | FILE_WRITE_ATTRIBUTES;
    if (flags & kWriteAttributes) access |= FILE_WRITE_ATTRIBUTES;
    if (create) access |= DELETE; // Pour annuler via le handle si le cookie ne peut pas être remis.
    if (std::strcmp(component, ".") == 0 && directory && !create) {
        if (flags & kWriteAttributes) return reopenDirectory(parent, access | SYNCHRONIZE);
        NativeHandle copy = kInvalidHandle;
        if (!DuplicateHandle(GetCurrentProcess(), parent, GetCurrentProcess(), &copy,
                             0, FALSE, DUPLICATE_SAME_ACCESS)) {
            windowsError(GetLastError());
            return kInvalidHandle;
        }
        return copy;
    }
    return openRelative(parent, component, access, create ? FILE_CREATE : FILE_OPEN,
                        directory, create ? FILE_ATTRIBUTE_NORMAL : 0);
}

timespec windowsTime(int64_t ticks) {
    constexpr int64_t kEpoch = 116444736000000000;
    constexpr int64_t kTicksPerSecond = 10000000;
    const int64_t delta = ticks - kEpoch;
    int64_t sec = delta / kTicksPerSecond;
    int64_t rem = delta % kTicksPerSecond;
    if (rem < 0) {
        --sec;
        rem += kTicksPerSecond;
    }
    return {static_cast<time_t>(sec), static_cast<long>(rem * 100)};
}

int hostStat(NativeHandle h, HostStat* st) {
    BY_HANDLE_FILE_INFORMATION id{};
    FILE_BASIC_INFO basic{};
    FILE_STANDARD_INFO standard{};
    if (!GetFileInformationByHandle(h, &id) ||
        !GetFileInformationByHandleEx(h, FileBasicInfo, &basic, sizeof basic) ||
        !GetFileInformationByHandleEx(h, FileStandardInfo, &standard, sizeof standard))
        return windowsError(GetLastError());
    if (id.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) {
        errno = ENOENT;
        return -1;
    }
    st->st_mode = standard.Directory ? S_IFDIR | 0555 : S_IFREG | 0444;
    if (!(id.dwFileAttributes & FILE_ATTRIBUTE_READONLY)) st->st_mode |= 0222;
    st->st_dev = id.dwVolumeSerialNumber;
    st->st_ino = (uint64_t(id.nFileIndexHigh) << 32) | id.nFileIndexLow;
    st->st_nlink = standard.NumberOfLinks;
    st->st_size = standard.Directory ? 0 : standard.EndOfFile.QuadPart;
    st->st_blocks = standard.AllocationSize.QuadPart / 512;
    st->st_blksize = 512;
    st->st_atim = windowsTime(basic.LastAccessTime.QuadPart);
    st->st_mtim = windowsTime(basic.LastWriteTime.QuadPart);
    st->st_ctim = windowsTime(basic.ChangeTime.QuadPart);
    st->st_atime = st->st_atim.tv_sec;
    st->st_mtime = st->st_mtim.tv_sec;
    st->st_ctime = st->st_ctim.tv_sec;
    return 0;
}

int hostStatAt(NativeHandle parent, const char* name, HostStat* st, int) {
    NativeHandle h = openRelative(parent, name, FILE_READ_ATTRIBUTES, FILE_OPEN, false);
    if (h == kInvalidHandle) return -1;
    const int result = hostStat(h, st);
    hostClose(h);
    return result;
}

int hostSpace(NativeHandle h, HostSpace* space) {
    static const auto query = ntdll<decltype(&NtQueryVolumeInformationFile)>(
        "NtQueryVolumeInformationFile");
    if (!query) {
        errno = ENOSYS;
        return -1;
    }
    struct VolumeSize {
        LARGE_INTEGER units;
        LARGE_INTEGER free;
        ULONG sectorsPerUnit;
        ULONG bytesPerSector;
    } volume{};
    IO_STATUS_BLOCK io{};
    constexpr auto sizeInformation = static_cast<FS_INFORMATION_CLASS>(3); // FileFsSizeInformation
    if (query(h, &io, &volume, sizeof volume, sizeInformation) < 0) {
        errno = EIO;
        return -1;
    }
    space->f_frsize = uint64_t(volume.sectorsPerUnit) * volume.bytesPerSector;
    space->f_blocks = volume.units.QuadPart;
    space->f_bavail = volume.free.QuadPart;
    space->f_files = UINT64_MAX;
    space->f_favail = UINT64_MAX;
    return 0;
}

struct HostDir {
    struct Entry { char d_name[1024]{}; };
    NativeHandle handle;
    alignas(FILE_ID_BOTH_DIR_INFO) std::array<uint8_t, 32768> buffer{};
    size_t cursor = 0;
    bool fetch = true;
    bool restart = true;
    Entry entry;
};

HostDir* hostFdOpenDir(NativeHandle h) {
    // Chaque énumération doit disposer d'un curseur propre.
    const NativeHandle listing = reopenDirectory(h, FILE_LIST_DIRECTORY | FILE_READ_ATTRIBUTES | SYNCHRONIZE);
    if (listing == kInvalidHandle) return nullptr;
    auto* dir = new HostDir{listing, {}, 0, true, true, {}};
    hostClose(h);
    return dir;
}

void hostCloseDir(HostDir* dir) {
    hostClose(dir->handle);
    delete dir;
}

const HostDir::Entry* hostReadDir(HostDir* dir) {
    for (;;) {
        if (dir->fetch) {
            const auto cls = dir->restart ? FileIdBothDirectoryRestartInfo : FileIdBothDirectoryInfo;
            if (!GetFileInformationByHandleEx(dir->handle, cls, dir->buffer.data(), dir->buffer.size())) {
                const DWORD error = GetLastError();
                if (error == ERROR_NO_MORE_FILES || error == ERROR_FILE_NOT_FOUND) errno = 0;
                else windowsError(error);
                return nullptr;
            }
            dir->restart = false;
            dir->fetch = false;
            dir->cursor = 0;
        }
        constexpr size_t header = offsetof(FILE_ID_BOTH_DIR_INFO, FileName);
        if (dir->cursor > dir->buffer.size() - header) {
            errno = EIO;
            return nullptr;
        }
        const auto* entry = reinterpret_cast<const FILE_ID_BOTH_DIR_INFO*>(
            dir->buffer.data() + dir->cursor);
        const size_t remaining = dir->buffer.size() - dir->cursor;
        if (entry->FileNameLength > remaining - header || entry->FileNameLength % sizeof(wchar_t) ||
            (entry->NextEntryOffset &&
             (entry->NextEntryOffset < header + entry->FileNameLength ||
              entry->NextEntryOffset % alignof(FILE_ID_BOTH_DIR_INFO)))) {
            errno = EIO;
            return nullptr;
        }
        dir->fetch = entry->NextEntryOffset == 0;
        dir->cursor += entry->NextEntryOffset;
        if (entry->FileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) continue;
        const int chars = entry->FileNameLength / sizeof(wchar_t);
        const int bytes = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, entry->FileName,
                                             chars, dir->entry.d_name, sizeof dir->entry.d_name - 1,
                                             nullptr, nullptr);
        if (!bytes) continue;
        dir->entry.d_name[bytes] = '\0';
        return &dir->entry;
    }
}

void hostRewindDir(HostDir* dir) { dir->fetch = dir->restart = true; }

int64_t hostRead(NativeHandle h, void* out, size_t count, HostOffset offset) {
    LARGE_INTEGER at{};
    at.QuadPart = offset;
    DWORD got = 0;
    if (!SetFilePointerEx(h, at, nullptr, FILE_BEGIN)) return windowsError(GetLastError());
    if (!ReadFile(h, out, static_cast<DWORD>(count), &got, nullptr)) {
        const DWORD error = GetLastError();
        if (error == ERROR_HANDLE_EOF) return 0;
        return windowsError(error);
    }
    return got;
}

bool hostLocalTime(time_t t, std::tm& result) { return localtime_s(&result, &t) == 0; }

long hostUtcOffset(time_t t, std::tm local) {
    return static_cast<long>(_mkgmtime(&local) - t);
}

bool windowsEditable(NativeHandle h, bool allowDir = false) {
    HostStat st{};
    if (hostStat(h, &st) != 0) return false;
    if ((S_ISREG(st.st_mode) && st.st_nlink == 1) || (S_ISDIR(st.st_mode) && allowDir)) return true;
    errno = EACCES;
    return false;
}

int64_t windowsWrite(NativeHandle h, const void* in, size_t count, OVERLAPPED* offset) {
    if (!windowsEditable(h)) return -1;
    DWORD sent = 0;
    if (!WriteFile(h, in, static_cast<DWORD>(count), &sent, offset)) return windowsError(GetLastError());
    return sent;
}

int64_t hostWrite(NativeHandle h, const void* in, size_t count) {
    // Offset maximal : append atomique dans le système de fichiers Windows.
    OVERLAPPED at{};
    at.Offset = at.OffsetHigh = MAXDWORD;
    return windowsWrite(h, in, count, &at);
}

int64_t hostWriteAt(NativeHandle h, const void* in, size_t count, HostOffset offset) {
    OVERLAPPED at{};
    at.Offset = static_cast<DWORD>(offset);
    at.OffsetHigh = static_cast<DWORD>(static_cast<uint64_t>(offset) >> 32);
    return windowsWrite(h, in, count, &at);
}

HostOffset hostAfterAppend(NativeHandle h) {
    LARGE_INTEGER zero{}, position{};
    return SetFilePointerEx(h, zero, &position, FILE_CURRENT)
        ? position.QuadPart : windowsError(GetLastError());
}

int hostTruncate(NativeHandle h, HostOffset length) {
    if (!windowsEditable(h)) return -1;
    FILE_END_OF_FILE_INFO end{};
    end.EndOfFile.QuadPart = length;
    return SetFileInformationByHandle(h, FileEndOfFileInfo, &end, sizeof end)
        ? 0 : windowsError(GetLastError());
}

int hostTimes(NativeHandle h, const timespec* times) {
    if (!windowsEditable(h, true)) return -1;
    FILETIME dates[2]{};
    if (times) {
        constexpr int64_t kEpoch = 116444736000000000;
        for (unsigned i = 0; i < 2; ++i) {
            const uint64_t ticks = kEpoch + static_cast<int64_t>(times[i].tv_sec) * 10000000 +
                                   times[i].tv_nsec / 100;
            dates[i] = {static_cast<DWORD>(ticks), static_cast<DWORD>(ticks >> 32)};
        }
    } else {
        GetSystemTimeAsFileTime(&dates[0]);
        dates[1] = dates[0];
    }
    return SetFileTime(h, nullptr, &dates[0], &dates[1]) ? 0 : windowsError(GetLastError());
}

int hostChmod(NativeHandle h, unsigned mode) {
    if (!windowsEditable(h, true)) return -1;
    FILE_BASIC_INFO basic{};
    if (!GetFileInformationByHandleEx(h, FileBasicInfo, &basic, sizeof basic))
        return windowsError(GetLastError());
    DWORD attributes = basic.FileAttributes & ~FILE_ATTRIBUTE_NORMAL;
    if (mode & 0222) attributes &= ~FILE_ATTRIBUTE_READONLY;
    else attributes |= FILE_ATTRIBUTE_READONLY;
    FILE_BASIC_INFO update{};
    update.FileAttributes = attributes ? attributes : FILE_ATTRIBUTE_NORMAL;
    return SetFileInformationByHandle(h, FileBasicInfo, &update, sizeof update)
        ? 0 : windowsError(GetLastError());
}

int markForDeletion(NativeHandle h) {
    FILE_DISPOSITION_INFO removal{TRUE};
    return SetFileInformationByHandle(h, FileDispositionInfo, &removal, sizeof removal)
        ? 0 : windowsError(GetLastError());
}

void hostRollbackCreate(NativeHandle file, NativeHandle, const char*) {
    if (windowsEditable(file)) markForDeletion(file);
}

int hostUnlinkAt(NativeHandle parent, const char* name, int flags) {
    const bool directory = flags == AT_REMOVEDIR;
    const auto h = openRelative(parent, name, DELETE | FILE_READ_ATTRIBUTES, FILE_OPEN, directory);
    if (h == kInvalidHandle) return -1;
    HostStat st{};
    const int result = [&] {
        if (hostStat(h, &st) != 0) return -1;
        if (directory != !!S_ISDIR(st.st_mode) || (!directory && st.st_nlink != 1)) {
            errno = EACCES;
            return -1;
        }
        return markForDeletion(h);
    }();
    hostClose(h);
    return result;
}

int hostMkdirAt(NativeHandle parent, const char* name, unsigned) {
    const auto h = openRelative(parent, name, FILE_READ_ATTRIBUTES, FILE_CREATE,
                                true, FILE_ATTRIBUTE_DIRECTORY);
    if (h == kInvalidHandle) return -1;
    hostClose(h);
    return 0;
}

int hostRenameAt(NativeHandle oldParent, const char* oldName,
                 NativeHandle newParent, const char* newName, const HostStat& expected) {
    static const auto set = ntdll<decltype(&NtSetInformationFile)>("NtSetInformationFile");
    static const auto statusError = ntdll<decltype(&RtlNtStatusToDosError)>("RtlNtStatusToDosError");
    if (!set || !statusError) {
        errno = ENOSYS;
        return -1;
    }
    const auto target = checkedComponent(newName);
    if (target.empty()) return -1;
    constexpr size_t header = offsetof(FILE_RENAME_INFO, FileName);
    const size_t bytes = target.size() * sizeof(wchar_t);
    const size_t size = header + bytes + sizeof(wchar_t);
    auto info = std::make_unique<uint8_t[]>(std::max(size, sizeof(FILE_RENAME_INFO)));
    auto* request = ::new (info.get()) FILE_RENAME_INFO{};
    request->RootDirectory = newParent;
    request->FileNameLength = static_cast<DWORD>(bytes);
    std::memcpy(info.get() + header, target.data(), bytes);
    const auto h = openRelative(oldParent, oldName, DELETE | FILE_READ_ATTRIBUTES, FILE_OPEN, false);
    if (h == kInvalidHandle) return -1;
    const int result = [&] {
        HostStat st{};
        if (hostStat(h, &st) != 0) return -1;
        if ((S_ISREG(st.st_mode) && st.st_nlink != 1) ||
            st.st_dev != expected.st_dev || st.st_ino != expected.st_ino) {
            errno = EACCES;
            return -1;
        }
        // ReplaceIfExists reste à zéro. Un concurrent ne peut donc pas introduire
        // en destination un lien physique ou un point de réanalyse à remplacer.
        IO_STATUS_BLOCK io{};
        const NTSTATUS status = set(h, &io, request, static_cast<ULONG>(size), FileRenameInformation);
        return status < 0 ? windowsError(statusError(status)) : 0;
    }();
    hostClose(h);
    return result;
}
} // namespace
