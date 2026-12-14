#include "NfHostFs.hpp"
#include "NfArgs.hpp"
#include "NfCharset.hpp"

#if !defined(__EMSCRIPTEN__)
#include "../util/HostPath.hpp"

#include <algorithm>
#include <array>
#include <cerrno>
#include <cstring>
#include <ctime>
#include <limits>
#include <optional>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#if defined(_WIN32)
#include "NfHostFs.win.hpp"
#else
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#endif
#endif

namespace {
// Contrat du pilote : ARAnyM 657080f, atari/hostfs/hostfs_nfapi.h
// et src/natfeat/hostfs.cpp ; côté invité, FreeMiNT 154de4d, sys/xfs/hostfs
// et sys/mint/{file,fsops}.h. Les structures sont alignées sur 2 octets.
enum Op : uint32_t {
    Version, DriveBits, Init, Root, Lookup, Create, GetDev, GetXattr,
    Chattr, Chown, Chmod, Mkdir, Rmdir, Remove, GetName, Rename, OpenDir,
    ReadDir, RewindDir, CloseDir, PathConf, Dfree, WriteLabel, ReadLabel,
    Symlink, Readlink, Hardlink, FsCntl, DiskChange, Release, DupCookie,
    Sync, MkNod, Unmount, DevOpen, DevWrite, DevRead, DevSeek, DevIoctl,
    DevDatime, DevClose, DevSelect, DevUnselect, Stat64
};
constexpr int32_t kBadDrive = -46;

#if !defined(__EMSCRIPTEN__)
constexpr int32_t kReadOnly = -13;
constexpr int32_t kInvalid = -32;
constexpr int32_t kIsDir = -24;
constexpr int32_t kBadArgument = -25;
constexpr int32_t kNoFile = -33;
constexpr int32_t kNoPath = -34;
constexpr int32_t kNoHandles = -35;
constexpr int32_t kDenied = -36;
constexpr int32_t kBadHandle = -37;
constexpr int32_t kNoMemory = -39;
constexpr int32_t kBadAddress = -40;
constexpr int32_t kNoMore = -49;
constexpr int32_t kRange = -64;
constexpr int32_t kExists = -85;
constexpr int32_t kIo = -90;
constexpr int32_t kNoSpace = -91;
constexpr uint16_t kAppend = 0x0008;
constexpr uint16_t kOpenCreate = 0x0200;
constexpr uint16_t kTruncate = 0x0400;
constexpr uint16_t kExclusive = 0x0800;
constexpr int32_t kMountPoint = -200;
constexpr uint32_t kExt3 = 0x800;
constexpr unsigned kMaxPath = 2048;
constexpr unsigned kMaxCookies = 4096;
constexpr unsigned kMaxHandles = 256;
#ifndef _WIN32
using NativeHandle = int;
using HostStat = struct stat;
using HostOffset = off_t;
using HostSpace = struct statvfs;
using HostDir = DIR;
constexpr NativeHandle kInvalidHandle = -1;
constexpr int kWriteAttributes = 0;
constexpr int kOpenDir = O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC;
constexpr auto hostClose = &close;
// Bionic fournit plusieurs surcharges fortifiées d'openat.
NativeHandle hostOpenAt(NativeHandle parent, const char* name, int flags) {
    return openat(parent, name, flags);
}
NativeHandle hostOpenAt(NativeHandle parent, const char* name, int flags, mode_t mode) {
    return openat(parent, name, flags, mode);
}
constexpr auto hostStat = &fstat;
constexpr auto hostStatAt = &fstatat;
constexpr auto hostSpace = &fstatvfs;
constexpr auto hostFdOpenDir = &fdopendir;
constexpr auto hostCloseDir = &closedir;
constexpr auto hostReadDir = &readdir;
constexpr auto hostRewindDir = &rewinddir;
constexpr auto hostRead = &pread;
constexpr auto hostWrite = &write;
constexpr auto hostWriteAt = &pwrite;
HostOffset hostAfterAppend(NativeHandle h) { return lseek(h, 0, SEEK_CUR); }
constexpr auto hostTruncate = &ftruncate;
constexpr auto hostTimes = &futimens;
constexpr auto hostChmod = &fchmod;
int hostRenameAt(NativeHandle oldParent, const char* oldName,
                 NativeHandle newParent, const char* newName, const HostStat&) {
    return renameat(oldParent, oldName, newParent, newName);
}
constexpr auto hostUnlinkAt = &unlinkat;
constexpr auto hostMkdirAt = &mkdirat;
void hostRollbackCreate(NativeHandle file, NativeHandle parent, const char* name) {
    HostStat opened{}, current{};
    if (hostStat(file, &opened) == 0 &&
        hostStatAt(parent, name, &current, AT_SYMLINK_NOFOLLOW) == 0 &&
        opened.st_dev == current.st_dev && opened.st_ino == current.st_ino)
        hostUnlinkAt(parent, name, 0);
}
NativeHandle hostOpenRoot(const std::string& path) {
    return open(path.c_str(), kOpenDir);
}
bool hostLocalTime(time_t t, std::tm& result) { return localtime_r(&t, &result) != nullptr; }
long hostUtcOffset(time_t, const std::tm& local) { return local.tm_gmtoff; }
#endif

struct Fd {
    NativeHandle val = kInvalidHandle;
#ifdef _WIN32
    // En interdisant le partage DELETE, un ancêtre reste en place tant
    // que le système de fichiers invité utilise un de ses descendants.
    std::unique_ptr<Fd> parent;
#endif

    explicit Fd(NativeHandle fd = kInvalidHandle) : val(fd) {}
    Fd(Fd&& rhs) noexcept { *this = std::move(rhs); }
    Fd& operator=(Fd&& rhs) noexcept {
        if (val != kInvalidHandle) hostClose(val);
        val = std::exchange(rhs.val, kInvalidHandle);
#ifdef _WIN32
        parent = std::move(rhs.parent);
#endif
        return *this;
    }
    ~Fd() { if (val != kInvalidHandle) hostClose(val); }
    explicit operator bool() const { return val != kInvalidHandle; }
};

struct CloseDirectory {
    void operator()(HostDir* dir) const { hostCloseDir(dir); }
};
using Directory = std::unique_ptr<HostDir, CloseDirectory>;

uint32_t get(const uint8_t* src, unsigned bytes) {
    uint32_t result = 0;
    for (unsigned i = 0; i < bytes; ++i) result = (result << 8) | src[i];
    return result;
}

void put(uint8_t* dst, uint64_t value, unsigned bytes) {
    for (unsigned i = bytes; i > 0; --i) {
        dst[i - 1] = static_cast<uint8_t>(value);
        value >>= 8;
    }
}

bool readMem(NfArgs& a, uint32_t at, void* dst, size_t size) {
    return !a.fault && at && size && size - 1 <= UINT32_MAX - at &&
           a.read(at, dst, size);
}

bool writeMem(NfArgs& a, uint32_t at, const void* src, size_t size) {
    return !a.fault && at && size && size - 1 <= UINT32_MAX - at &&
           a.write(at, src, size);
}

int32_t writeLong(NfArgs& a, uint32_t at, uint32_t value) {
    uint8_t out[4];
    put(out, value, 4);
    return writeMem(a, at, out, sizeof out) ? 0 : kBadAddress;
}

std::optional<std::string> readName(NfArgs& a, uint32_t at) {
    std::string name;
    for (unsigned i = 0; i < kMaxPath; ++i) {
        char c;
        if (!at || i > UINT32_MAX - at || !readMem(a, at + i, &c, 1)) return {};
        if (!c) return name;
        name.push_back(c);
    }
    return {};
}

int32_t writeName(NfArgs& a, uint32_t at, uint32_t size, const std::string& name) {
    if (name.size() >= size) return kRange;
    return writeMem(a, at, name.c_str(), name.size() + 1) ? 0 : kBadAddress;
}

using neost::nfcharset::kAtariHigh;
using neost::nfcharset::toHost;

bool component(std::string_view name) {
    return !name.empty() && name.find_first_of("/\\:") == std::string_view::npos &&
           std::none_of(name.begin(), name.end(), [](unsigned char ch) { return ch < 0x20; });
}

std::optional<std::string> toAtari(std::string_view name) {
    const std::string utf8 = neost::hostpath::precomposeUtf8(std::string(name));
    std::string out;
    for (size_t i = 0; i < utf8.size();) {
        unsigned cp = static_cast<uint8_t>(utf8[i++]);
        if (cp < 0x7f) {
            out.push_back(cp);
            continue;
        }
        unsigned extra;
        unsigned min;
        if (cp >= 0xc2 && cp <= 0xdf) {
            extra = 1;
            min = 0x80;
            cp &= 0x1f;
        } else if (cp >= 0xe0 && cp <= 0xef) {
            extra = 2;
            min = 0x800;
            cp &= 0x0f;
        } else {
            return {};
        }
        if (extra > utf8.size() - i) return {};
        while (extra--) {
            unsigned next = static_cast<uint8_t>(utf8[i++]);
            if ((next & 0xc0) != 0x80) return {};
            cp = (cp << 6) | (next & 0x3f);
        }
        if (cp < min) return {};
        if (cp == 0x2206) {
            out.push_back(0x7f);
            continue;
        }
        auto it = std::find(std::begin(kAtariHigh), std::end(kAtariHigh), cp);
        if (it == std::end(kAtariHigh)) return {};
        out.push_back(0x80 + (it - std::begin(kAtariHigh)));
    }
    return out;
}

int32_t hostError(int fallback = kIo) {
    switch (errno) {
    case ENOENT:
    case ENOTDIR: return fallback;
    case ELOOP:
    case EACCES:
    case EPERM: return kDenied;
    case EMFILE:
    case ENFILE: return kNoHandles;
    case ENAMETOOLONG:
    case EOVERFLOW: return kRange;
    case EISDIR: return kIsDir;
    case EEXIST: return kExists;
    case ENOTEMPTY: return kDenied;
    case EBADF: return kBadHandle;
    case ENOSPC: return kNoSpace;
    case EROFS: return kReadOnly;
    default: return kIo;
    }
}

uint32_t packDosTime(time_t t) {
    std::tm local{};
    if (!hostLocalTime(t, local)) return 0;
    unsigned year = std::clamp(local.tm_year - 80, 0, 127);
    return (uint32_t(local.tm_hour) << 27) | (uint32_t(local.tm_min) << 21) |
           (uint32_t(local.tm_sec / 2) << 16) | (year << 9) |
           (uint32_t(local.tm_mon + 1) << 5) | uint32_t(local.tm_mday);
}

long utcOffset(time_t t) {
    std::tm local{};
    return hostLocalTime(t, local) ? hostUtcOffset(t, local) : 0;
}

uint32_t clamp32(uint64_t value) {
    return static_cast<uint32_t>(std::min<uint64_t>(value, UINT32_MAX));
}

bool visible(const HostStat& st) {
    return S_ISREG(st.st_mode) || S_ISDIR(st.st_mode);
}
#endif
} // namespace

#if !defined(__EMSCRIPTEN__)
struct NfHostFs::State {
    struct Cookie {
        uint16_t dev;
        std::string path; // Chemin relatif validé, en octets hôte.
        uint32_t refs = 0;
        uint32_t locks = 0;
        bool detached = false;
    };
    struct File {
        uint32_t address;
        uint32_t node;
        Fd fd;
        int64_t position = 0;
        bool writable = false;
        bool append = false;
    };
    struct Listing {
        uint32_t address;
        Cookie cookie;
        Directory dir;
        Fd ancestors;
        bool shortNames;
        uint16_t index = 0;
        std::string pending;
    };

    Fd root;
    unsigned drive = 0;
    bool writable = false;
    std::string label;
    uint16_t dev = 0;
    uint32_t fs = 0;
    uint32_t devDriver = 0;
    uint32_t flags = 0;
    uint32_t& nextId;

    explicit State(uint32_t& ids) : nextId(ids) {}
    long timezone = 0;
    std::unordered_map<uint32_t, Cookie> cookies;
    std::unordered_map<uint32_t, File> files;
    std::unordered_map<uint32_t, Listing> dirs;

    Cookie* cookie(const uint8_t* bytes) {
        auto it = cookies.find(get(bytes + 8, 4));
        if (it == cookies.end() || it->second.detached || get(bytes, 4) != fs ||
            get(bytes + 4, 2) != it->second.dev)
            return nullptr;
        return &it->second;
    }

    void releaseCookie(uint32_t id) {
        auto it = cookies.find(id);
        if (it != cookies.end() && --it->second.refs == 0) cookies.erase(it);
    }

    int32_t writeCookie(NfArgs& a, uint32_t out, Cookie value, uint16_t aux = 0) {
        // samefile() compare l'index du cookie, notamment à la racine du chroot.
        auto it = std::find_if(cookies.begin(), cookies.end(), [&](const auto& entry) {
            return !entry.second.detached && entry.second.dev == value.dev &&
                   entry.second.path == value.path;
        });
        if (it == cookies.end()) {
            if (cookies.size() >= kMaxCookies || !nextId) return kNoMemory;
            value.refs = 0;
            value.locks = 0;
            it = cookies.emplace(nextId++, std::move(value)).first;
        }
        const uint32_t id = it->first;
        if (it->second.refs == UINT32_MAX) return kNoMemory;
        ++it->second.refs;
        uint8_t bytes[12];
        put(bytes, fs, 4);
        put(bytes + 4, it->second.dev, 2);
        put(bytes + 6, aux, 2);
        put(bytes + 8, id, 4);
        if (writeMem(a, out, bytes, sizeof bytes)) return 0;
        releaseCookie(id);
        return kBadAddress;
    }

    Fd openDirectory(std::string_view path) const {
        // Chaque composant est ouvert sous son parent et sans suivre de lien.
        // On résout à chaque opération depuis le descripteur du montage.
        Fd fd(hostOpenAt(root.val, ".", kOpenDir));
        while (fd && !path.empty()) {
            const size_t slash = path.find('/');
            const std::string name(path.substr(0, slash));
            Fd next(hostOpenAt(fd.val, name.c_str(), kOpenDir));
#ifdef _WIN32
            if (next) next.parent = std::make_unique<Fd>(std::move(fd));
#endif
            fd = std::move(next);
            if (slash == std::string_view::npos) break;
            path.remove_prefix(slash + 1);
        }
        return fd;
    }

    Fd parentOf(const std::string& path, const char*& name) const {
        const size_t last = path.rfind('/');
        if (last == std::string::npos) {
            name = path.c_str();
            return openDirectory({});
        }
        name = path.c_str() + last + 1;
        return openDirectory(std::string_view(path).substr(0, last));
    }

    int32_t statPath(const std::string& path, HostStat& st) const {
        if (path.empty()) return hostStat(root.val, &st) == 0 ? 0 : hostError();
        const char* name;
        Fd parent = parentOf(path, name);
        if (!parent || hostStatAt(parent.val, name, &st, AT_SYMLINK_NOFOLLOW) != 0)
            return hostError(kNoFile);
        return visible(st) ? 0 : kNoFile;
    }

    int32_t editable(NativeHandle fd, HostStat& st) const {
        if (!writable) return kReadOnly;
        if (hostStat(fd, &st) != 0) return hostError();
        // L'invité ne peut pas créer de liens. On revérifie aussi les liens
        // éventuellement ajoutés par l'hôte après l'ouverture du fichier.
        if (S_ISREG(st.st_mode)) return st.st_nlink == 1 ? 0 : kDenied;
        return S_ISDIR(st.st_mode) ? 0 : kDenied;
    }

    Fd openFile(const std::string& path, int mode, bool mutate, bool allowDir = false) const {
        if (path.empty()) {
            if (allowDir) return Fd(hostOpenAt(root.val, ".", kOpenDir | mode));
            errno = EISDIR;
            return Fd();
        }
        const char* name;
        Fd parent = parentOf(path, name);
        if (!parent) return Fd();
        HostStat named{};
        if (hostStatAt(parent.val, name, &named, AT_SYMLINK_NOFOLLOW) != 0) return Fd();
        const bool dir = S_ISDIR(named.st_mode);
        if (!(S_ISREG(named.st_mode) || (allowDir && dir)) ||
            (mutate && !dir && named.st_nlink != 1)) {
            errno = dir ? EISDIR : EACCES;
            return Fd();
        }
        Fd fd(hostOpenAt(parent.val, name, mode | O_NONBLOCK | O_CLOEXEC | O_NOFOLLOW |
                                        (dir ? O_DIRECTORY : 0)));
        HostStat opened{};
        if (!fd || hostStat(fd.val, &opened) != 0) return Fd();
        if (!visible(opened) || opened.st_dev != named.st_dev || opened.st_ino != named.st_ino ||
            (mutate && !dir && opened.st_nlink != 1)) {
            errno = EACCES;
            return Fd();
        }
#ifdef _WIN32
        fd.parent = std::make_unique<Fd>(std::move(parent));
#endif
        return fd;
    }

    int32_t truncate(NativeHandle fd, uint32_t length) const {
        if (length > INT32_MAX) return kBadArgument;
        HostStat st{};
        int32_t result = editable(fd, st);
        if (result) return result;
        if (!S_ISREG(st.st_mode)) return kIsDir;
        return hostTruncate(fd, length) == 0 ? 0 : hostError();
    }

    int32_t timestamps(NfArgs& a, NativeHandle fd, uint16_t cmd, uint32_t in, unsigned count = 2) const {
        if (!writable) return kReadOnly;
        struct timespec time[2]{};
        if (in) {
            uint8_t bytes[8];
            if (!readMem(a, in, bytes, count * 4)) return kBadAddress;
            for (unsigned i = 0; i < 2; ++i) {
                unsigned dt = get(bytes + 4 * (i % count), 4);
                if (cmd == 0x4607) {
                    time[i].tv_sec = static_cast<int32_t>(dt);
                } else if (flags & kExt3) {
                    time_t utc = static_cast<int32_t>(dt);
                    time[i].tv_sec = utc - utcOffset(utc) + timezone;
                } else {
                    std::tm local{};
                    local.tm_hour = (dt >> 27) & 31;
                    local.tm_min = (dt >> 21) & 63;
                    local.tm_sec = ((dt >> 16) & 31) * 2;
                    local.tm_mday = dt & 31;
                    local.tm_mon = ((dt >> 5) & 15) - 1;
                    local.tm_year = ((dt >> 9) & 127) + 80;
                    local.tm_isdst = -1;
                    time[i].tv_sec = std::mktime(&local);
                }
            }
        }
        HostStat st{};
        int32_t result = editable(fd, st);
        if (result) return result;
        return hostTimes(fd, in ? time : nullptr) == 0 ? 0 : hostError();
    }

    uint32_t dateTime(time_t t) const {
        if (!(flags & kExt3)) return packDosTime(t);
        return static_cast<uint32_t>(t + utcOffset(t) - timezone);
    }

    int32_t writeStat(NfArgs& a, uint32_t out, const HostStat& st, bool big) const {
        const bool dir = S_ISDIR(st.st_mode);
        const bool canWrite = writable && (dir || st.st_nlink == 1) && (st.st_mode & S_IWUSR);
        const uint16_t mode = (dir ? 0040000 : 0100000) | 0444 |
                              (dir || (st.st_mode & 0111) ? 0111 : 0) |
                              (canWrite ? 0222 : 0);
        const uint64_t blockSize = std::max<uint64_t>(512, st.st_blksize);
        if (big) {
            uint8_t data[128]{};
            put(data, drive, 8);
            put(data + 8, st.st_ino, 4);
            put(data + 12, mode, 4);
            put(data + 16, st.st_nlink, 4);
            put(data + 36, st.st_atime, 8);
            put(data + 48, st.st_mtime, 8);
            put(data + 60, st.st_ctime, 8);
#ifdef __APPLE__
            put(data + 44, st.st_atimespec.tv_nsec, 4);
            put(data + 56, st.st_mtimespec.tv_nsec, 4);
            put(data + 68, st.st_ctimespec.tv_nsec, 4);
#else
            put(data + 44, st.st_atim.tv_nsec, 4);
            put(data + 56, st.st_mtim.tv_nsec, 4);
            put(data + 68, st.st_ctim.tv_nsec, 4);
#endif
            put(data + 72, st.st_size, 8);
            put(data + 80, st.st_blocks, 8);
            put(data + 88, blockSize, 4);
            return writeMem(a, out, data, sizeof data) ? 0 : kBadAddress;
        }
        uint8_t data[52]{};
        put(data, mode, 2);
        put(data + 2, st.st_ino, 4);
        put(data + 6, drive, 2);
        put(data + 10, st.st_nlink, 2);
        put(data + 16, clamp32(st.st_size), 4);
        put(data + 20, blockSize, 4);
        put(data + 24, clamp32((uint64_t(st.st_blocks) * 512 + blockSize - 1) / blockSize), 4);
        put(data + 28, dateTime(st.st_mtime), 4);
        put(data + 32, dateTime(st.st_atime), 4);
        put(data + 36, dateTime(st.st_ctime), 4);
        put(data + 40, (dir ? 0x10 : 0) | (canWrite ? 0 : 1), 2);
        return writeMem(a, out, data, sizeof data) ? 0 : kBadAddress;
    }

    int32_t init(NfArgs& a);
    int32_t findChild(std::string& path, std::string_view name) const;
    int32_t xfs(NfArgs& a, Op op);
    int32_t list(NfArgs& a, Op op);
    int32_t device(NfArgs& a, Op op);
    int32_t ctrl(NfArgs& a, const Cookie& base);
    int32_t mutation(NfArgs& a, Op op);
    int32_t childPath(NfArgs& a, const Cookie& base, uint32_t namePtr, std::string& path);
    void detach(const std::string& path);
    int32_t move(const std::string& from, const std::string& to);
};

int32_t NfHostFs::State::init(NfArgs& a) {
    const uint16_t requested = a[0];
    const auto name = readName(a, a[1]);
    // Les paramètres « hostroot » et « halfSensitive » restent côté invité.
    const uint32_t fsPtr = a[4];
    const uint32_t driverPtr = a[5];
    if (!name || a.fault) return kBadAddress;
    const char letter = drive < 26 ? 'A' + drive : '1' + (drive - 26);
    auto upper = [](char c) { return c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c; };
    const bool direct = name->size() == 2 && upper((*name)[0]) == letter && (*name)[1] == ':';
    const bool unified = name->size() == 4 && upper((*name)[0]) == 'U' && (*name)[1] == ':' &&
                         ((*name)[2] == '\\' || (*name)[2] == '/') && upper((*name)[3]) == letter;
    if ((!direct && !unified) || (requested < 32 && requested != drive)) return kNoPath;
    uint8_t fsFlags[4];
    if (!driverPtr || !fsPtr || fsPtr > UINT32_MAX - 139 ||
        !readMem(a, fsPtr + 4, fsFlags, sizeof fsFlags)) return kBadAddress;
    const long offset = utcOffset(std::time(nullptr));
    int32_t result = writeLong(a, fsPtr + 136, static_cast<uint32_t>(-offset));
    if (result) return result;
    dirs.clear();
    files.clear();
    cookies.clear();
    dev = requested;
    fs = fsPtr;
    devDriver = driverPtr;
    flags = get(fsFlags, 4);
    timezone = offset;
    return 0;
}

int32_t NfHostFs::State::findChild(std::string& path, std::string_view name) const {
    HostStat st{};
    int32_t result = statPath(path, st);
    if (result) return result;
    if (!S_ISDIR(st.st_mode)) return kNoPath;
    if (name.empty() || name == ".") return 0;
    if (name == "..") {
        if (path.empty()) return kMountPoint;
        size_t slash = path.rfind('/');
        path.resize(slash == std::string::npos ? 0 : slash);
        return 0;
    }
    if (!component(name)) return kDenied;
    if (!path.empty()) path += '/';
    path += toHost(name);
    if (path.size() >= kMaxPath) return kRange;
    return statPath(path, st);
}

int32_t NfHostFs::State::childPath(NfArgs& a, const Cookie& base, uint32_t namePtr,
                                             std::string& path) {
    auto name = readName(a, namePtr);
    if (!name) return kBadAddress;
    if (!component(*name) || *name == "." || *name == "..") return kDenied;
    path = base.path;
    if (!path.empty()) path += '/';
    path += toHost(*name);
    return path.size() < kMaxPath ? 0 : kRange;
}

namespace {
bool subtree(std::string_view path, std::string_view parent) {
    return path == parent || (path.size() > parent.size() && path[parent.size()] == '/' &&
                             path.substr(0, parent.size()) == parent);
}
}

void NfHostFs::State::detach(const std::string& path) {
    for (auto& pair : cookies)
        if (subtree(pair.second.path, path)) pair.second.detached = true;
    for (auto& pair : dirs)
        if (subtree(pair.second.cookie.path, path)) pair.second.cookie.detached = true;
}

int32_t NfHostFs::State::move(const std::string& from, const std::string& to) {
    const char* oldName;
    Fd oldDir = parentOf(from, oldName);
    if (!oldDir) return hostError(kNoPath);
    const char* newName;
    Fd newDir = parentOf(to, newName);
    if (!newDir) return hostError(kNoPath);
    HostStat oldStat{}, newStat{};
    if (hostStatAt(oldDir.val, oldName, &oldStat, AT_SYMLINK_NOFOLLOW) != 0)
        return hostError(kNoFile);
    if (!visible(oldStat) || (S_ISREG(oldStat.st_mode) && oldStat.st_nlink != 1)) return kDenied;
    const bool exists = hostStatAt(newDir.val, newName, &newStat, AT_SYMLINK_NOFOLLOW) == 0;
    if (!exists && errno != ENOENT) return hostError(kNoFile);
    if (exists && (!visible(newStat) || (S_ISREG(newStat.st_mode) && newStat.st_nlink != 1)))
        return kDenied;
    if (from == to) return 0;

    // Prépare les nouveaux chemins avant de toucher au disque.
    const bool sameNode = exists && oldStat.st_dev == newStat.st_dev && oldStat.st_ino == newStat.st_ino;
    std::vector<std::pair<Cookie*, std::string>> changes;
    auto prepare = [&](Cookie& cookie) {
        if (!cookie.detached && subtree(cookie.path, from))
            changes.emplace_back(&cookie, to + cookie.path.substr(from.size()));
    };
    for (auto& pair : cookies) prepare(pair.second);
    for (auto& pair : dirs) prepare(pair.second.cookie);
    if (hostRenameAt(oldDir.val, oldName, newDir.val, newName, oldStat) != 0) return hostError();
    if (!sameNode) detach(to);
    for (auto& change : changes) {
        change.first->path = std::move(change.second);
        change.first->detached = false;
    }
    return 0;
}

int32_t NfHostFs::State::mutation(NfArgs& a, Op op) {
    if (!writable) return kReadOnly;
    uint8_t bytes[12];
    if (!readMem(a, a[0], bytes, sizeof bytes)) return kBadAddress;
    auto* base = cookie(bytes);
    if (!base) return kBadHandle;
    if (op == Chattr || op == Chmod) {
        const uint16_t mode = a[1];
        if (a.fault) return kBadAddress;
        Fd fd = openFile(base->path, O_RDONLY | kWriteAttributes, true, true);
        if (!fd) return hostError(kNoFile);
        HostStat st{};
        int32_t result = editable(fd.val, st);
        if (result) return result;
        unsigned permissions = mode & 0777;
        if (op == Chattr) {
            permissions = st.st_mode & 0777;
            if (mode & 1) permissions &= ~0222;
            else permissions |= 0200;
        }
        return hostChmod(fd.val, permissions) == 0 ? 0 : hostError();
    }

    std::string path;
    int32_t result = childPath(a, *base, a[1], path);
    if (result) return result;
    if (op == Rename) {
        if (!readMem(a, a[2], bytes, sizeof bytes)) return kBadAddress;
        auto* target = cookie(bytes);
        if (!target) return kBadHandle;
        std::string other;
        result = childPath(a, *target, a[3], other);
        return result ? result : move(path, other);
    }
    const char* name;
    Fd parent = parentOf(path, name);
    if (!parent) return hostError(kNoPath);
    if (op == Create) {
        const unsigned mode = a[2] & 0777;
        const uint32_t out = a[4];
        uint8_t previous[12];
        if (!readMem(a, out, previous, sizeof previous)) return kBadAddress;
        if (cookies.size() >= kMaxCookies || !nextId) return kNoMemory;
        Fd fd(hostOpenAt(parent.val, name, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, mode));
        if (!fd) return hostError(kNoFile);
        // Une erreur de retour de cookie ne doit pas laisser un fichier vide.
        auto rollback = [&] { hostRollbackCreate(fd.val, parent.val, name); };
        try {
            detach(path);
            result = writeCookie(a, out, Cookie{base->dev, path});
        } catch (const std::bad_alloc&) {
            rollback();
            throw;
        }
        if (result) rollback();
        return result;
    }
    if (op == Mkdir) {
        const unsigned mode = a[2] & 0777;
        if (a.fault) return kBadAddress;
        if (hostMkdirAt(parent.val, name, mode) != 0) return hostError(kNoPath);
        detach(path);
        return 0;
    }
    HostStat st{};
    if (hostStatAt(parent.val, name, &st, AT_SYMLINK_NOFOLLOW) != 0) return hostError(kNoFile);
    if (op == Remove && (!S_ISREG(st.st_mode) || st.st_nlink != 1)) return kDenied;
    if (op == Rmdir && !S_ISDIR(st.st_mode)) return kDenied;
    if (hostUnlinkAt(parent.val, name, op == Rmdir ? AT_REMOVEDIR : 0) != 0) return hostError();
    detach(path);
    return 0;
}

int32_t NfHostFs::State::ctrl(NfArgs& a, const Cookie& base) {
    const uint16_t cmd = a[2];
    const uint32_t out = a[3];
    switch (cmd) {
    case 0x6d05: return writeName(a, out, 8, "hostfs");
    case 0x4603:
    case 0x4604:
    case 0x4607: {
        if (!writable) return kReadOnly;
        if (a.fault) return kBadAddress;
        std::string path = base.path;
        const uint32_t namePtr = a[1];
        if (namePtr) {
            int32_t result = childPath(a, base, namePtr, path);
            if (result) return result;
        }
        Fd fd = openFile(path, cmd == 0x4604 ? O_WRONLY : (O_RDONLY | kWriteAttributes), true, cmd != 0x4604);
        if (!fd) return hostError(kNoFile);
        return cmd == 0x4604 ? truncate(fd.val, out) : timestamps(a, fd.val, cmd, out);
    }
    case 0x6602:
    case 0x6604:
    case 0x7602: return kReadOnly;
    case 0xf100: {
        if (!out) return a.fault ? kBadAddress : 0;
        uint8_t data[72]{};
        std::memcpy(data, "hostfs-xfs", 10);
        put(data + 32, 4, 4);
        put(data + 36, 15u << 16, 4);
        std::memcpy(data + 40, "host filesystem", 15);
        return writeMem(a, out, data, sizeof data) ? 0 : kBadAddress;
    }
    case 0xf101: {
        if (!out) return a.fault ? kBadAddress : 0;
        HostSpace space{};
        if (hostSpace(root.val, &space) != 0) return hostError();
        uint8_t data[36]{};
        put(data, space.f_frsize, 4);
        put(data + 4, space.f_blocks, 8);
        put(data + 12, writable ? space.f_bavail : 0, 8);
        put(data + 20, space.f_files, 8);
        put(data + 28, space.f_favail, 8);
        return writeMem(a, out, data, sizeof data) ? 0 : kBadAddress;
    }
    case 0x4600:
    case 0x4606: {
        const uint32_t namePtr = a[1];
        std::string path = base.path;
        if (namePtr) {
            auto name = readName(a, namePtr);
            if (!name) return kBadAddress;
            int32_t result = findChild(path, *name);
            if (result) return result;
        }
        HostStat st{};
        int32_t result = statPath(path, st);
        return result ? result : writeStat(a, out, st, cmd == 0x4606);
    }
    default: return kInvalid;
    }
}

int32_t NfHostFs::State::xfs(NfArgs& a, Op op) {
    const uint32_t address = a[op == DupCookie ? 1 : 0];
    uint8_t bytes[12];
    if (!readMem(a, address, bytes, sizeof bytes)) return kBadAddress;
    const auto* base = cookie(bytes);
    if (op == Release) {
        const uint32_t id = get(bytes + 8, 4);
        auto it = cookies.find(id);
        if (it == cookies.end() || get(bytes, 4) != fs || get(bytes + 4, 2) != it->second.dev)
            return kBadHandle;
        releaseCookie(id);
        return 0;
    }
    if (!base) return kBadHandle;
    switch (op) {
    case Lookup: {
        auto name = readName(a, a[1]);
        if (!name) return kBadAddress;
        Cookie child = *base;
        int32_t result = findChild(child.path, *name);
        return result ? result : writeCookie(a, a[2], std::move(child), get(bytes + 6, 2));
    }
    case GetDev: {
        int32_t result = writeLong(a, a[1], 0);
        return result ? result : static_cast<int32_t>(devDriver);
    }
    case GetXattr:
    case Stat64: {
        HostStat st{};
        int32_t result = statPath(base->path, st);
        return result ? result : writeStat(a, a[1], st, op == Stat64);
    }
    case GetName: {
        uint8_t target[12];
        if (!readMem(a, a[1], target, sizeof target)) return kBadAddress;
        const auto* dir = cookie(target);
        if (!dir) return kBadHandle;
        const auto& rootPath = base->path;
        std::string path = '/' + dir->path;
        if (rootPath == dir->path) {
            path.clear();
        } else if (!rootPath.empty() && dir->path.compare(0, rootPath.size(), rootPath) == 0 &&
                   dir->path[rootPath.size()] == '/') {
            path = dir->path.substr(rootPath.size());
        } else if (dir->path.empty()) {
            path.clear();
        }
        auto name = toAtari(path);
        if (!name) return kNoPath;
        std::replace(name->begin(), name->end(), '/', '\\');
        return writeName(a, a[2], static_cast<uint16_t>(a[3]), *name);
    }
    case PathConf: {
        static constexpr int32_t values[] = {
            kMaxHandles, 1, kMaxPath, 255, 512, 0,
#if defined(_WIN32)
            2, // NTFS conserve la casse et les recherches utilisent OBJ_CASE_INSENSITIVE.
#else
            0,
#endif
            0x0fffffdf, 0x00000ffb, 255
        };
        const int16_t which = a[1];
        if (which == -1) return 9;
        return which >= 0 && which < 10 ? values[which] : kInvalid;
    }
    case Dfree: {
        HostSpace space{};
        if (hostSpace(root.val, &space) != 0) return hostError();
        uint8_t data[16]{};
        put(data, writable ? clamp32(space.f_bavail) : 0, 4);
        put(data + 4, clamp32(space.f_blocks), 4);
        put(data + 8, space.f_frsize, 4);
        put(data + 12, 1, 4);
        return writeMem(a, a[1], data, sizeof data) ? 0 : kBadAddress;
    }
    case ReadLabel: return writeName(a, a[1], static_cast<uint16_t>(a[2]), label);
    case Readlink: return kInvalid;
    case FsCntl: return ctrl(a, *base);
    case DupCookie:
        return writeCookie(a, a[0], *base, get(bytes + 6, 2));
    default:
        return kInvalid;
    }
}

int32_t NfHostFs::State::list(NfArgs& a, Op op) {
    const uint32_t address = a[0];
    uint8_t bytes[22];
    if (!readMem(a, address, bytes, sizeof bytes)) return kBadAddress;
    if (op == OpenDir) {
        const auto* base = cookie(bytes);
        if (!base) return kBadHandle;
        const bool shortNames = static_cast<uint16_t>(a[1]) != 0;
        if (a.fault) return kBadAddress;
        if (dirs.size() >= kMaxHandles || !nextId) return kNoHandles;
        Fd fd = openDirectory(base->path);
        if (!fd) return hostError(kNoPath);
        Directory stream(hostFdOpenDir(fd.val));
        if (!stream) return hostError(kNoPath);
        fd.val = kInvalidHandle; // fdopendir a pris le descripteur.
        const uint32_t id = nextId++;
        put(bytes + 12, 0, 2);
        put(bytes + 14, shortNames, 2);
        put(bytes + 18, id, 4);
        dirs.emplace(id, Listing{address, *base, std::move(stream), std::move(fd), shortNames, 0, {}});
        if (writeMem(a, address, bytes, sizeof bytes)) return 0;
        dirs.erase(id);
        return kBadAddress;
    }
    auto it = dirs.find(get(bytes + 18, 4));
    if (it == dirs.end() || it->second.address != address) return kBadHandle;
    Listing& listing = it->second;
    if (op == CloseDir) {
        dirs.erase(it);
        return 0;
    }
    if (listing.cookie.detached) return kNoMore;
    if (op == RewindDir) {
        put(bytes + 12, 0, 2);
        if (!writeMem(a, address, bytes, sizeof bytes)) return kBadAddress;
        hostRewindDir(listing.dir.get());
        listing.index = 0;
        listing.pending.clear();
        return 0;
    }

    const uint32_t namePtr = a[1];
    const uint16_t capacity = a[2];
    const uint32_t cookiePtr = a[3];
    if (a.fault) return kBadAddress;
    for (;;) {
        if (listing.pending.empty()) {
            errno = 0;
            const auto* entry = hostReadDir(listing.dir.get());
            if (!entry) return errno ? hostError() : kNoMore;
            listing.pending = entry->d_name;
        }
        const auto& hostName = listing.pending;
        const auto name = toAtari(hostName);
        if (!name || !component(*name)) {
            listing.pending.clear();
            continue;
        }
        Cookie child = listing.cookie;
        if (hostName == ".." || hostName == ".") {
            if (child.path.empty() || findChild(child.path, hostName) != 0) {
                listing.pending.clear();
                continue;
            }
        } else {
            if (!child.path.empty()) child.path += '/';
            child.path += hostName;
        }
        HostStat st{};
        if (child.path.size() >= kMaxPath || statPath(child.path, st) != 0) {
            listing.pending.clear();
            continue;
        }

        // Les appels MiNT (flags=0) précèdent le nom long de son inode.
        // L'interface TOS retourne un nom de 8+3 caractères s'il est disponible.
        std::string output;
        if (listing.shortNames) {
            const size_t dot = name->rfind('.');
            const bool tooLong = dot == std::string::npos ? name->size() > 8 :
                                 dot > 8 || name->size() - dot - 1 > 3;
            if (tooLong) {
                listing.pending.clear();
                continue;
            }
        } else {
            output.resize(4);
            put(reinterpret_cast<uint8_t*>(output.data()), st.st_ino, 4);
        }
        output += *name;
        int32_t result = writeName(a, namePtr, capacity, output);
        if (result) {
            if (result == kRange) listing.pending.clear();
            return result;
        }
        put(bytes + 12, static_cast<uint16_t>(listing.index + 1), 2);
        if (!writeMem(a, address, bytes, sizeof bytes)) return kBadAddress;
        result = writeCookie(a, cookiePtr, std::move(child));
        if (result) return result;
        ++listing.index;
        listing.pending.clear();
        return 0;
    }
}

int32_t NfHostFs::State::device(NfArgs& a, Op op) {
    const uint32_t address = a[0];
    uint8_t bytes[24];
    if (!readMem(a, address, bytes, sizeof bytes)) return kBadAddress;
    const uint32_t oldId = get(bytes + 4, 4);
    auto it = files.find(oldId);
    if (op == DevOpen) {
        auto* node = cookie(bytes + 12);
        if (!node) return kBadHandle;
        if (node->refs == UINT32_MAX) return kNoMemory;
        const uint16_t openFlags = get(bytes + 2, 2);
        const uint16_t mode = openFlags & 3;
        const bool write = mode == 1 || mode == 2;
        const bool append = write && (openFlags & kAppend);
        if (!writable && (write || (openFlags & (kOpenCreate | kTruncate | kExclusive | kAppend))))
            return kReadOnly;
        if ((openFlags & kTruncate) && !write) return kDenied;
        if (it != files.end() && it->second.address == address) return kBadHandle;
        if (files.size() >= kMaxHandles || !nextId) return kNoHandles;
        const int access = mode == 1 ? O_WRONLY : mode == 2 ? O_RDWR : O_RDONLY;
        // XFS_CREATE a déjà créé le fichier pour MiNT. L'ouverture ne recrée
        // jamais un fichier disparu et ne transmet pas O_TRUNC à openat.
        Fd fd = openFile(node->path, access | (append ? O_APPEND : 0), write);
        if (!fd) return hostError(kNoFile);
        const uint32_t id = nextId++;
        const uint32_t nodeId = get(bytes + 20, 4);
        auto opened = files.emplace(id, File{address, nodeId, std::move(fd), 0, write, append});
        int32_t result = writeLong(a, address + 4, id);
        if (!result && (openFlags & kTruncate)) {
            result = truncate(opened.first->second.fd.val, 0);
            if (result) writeLong(a, address + 4, oldId);
        }
        if (result) files.erase(id);
        else ++node->refs;
        return result;
    }
    if (it == files.end() || it->second.address != address) return kBadHandle;

    auto& file = it->second;
    auto editableFile = [&]() -> int32_t {
        HostStat opened{}, named{};
        int32_t result = editable(file.fd.val, opened);
        if (result) return result;
        auto node = cookies.find(file.node);
        if (node == cookies.end() || node->second.detached ||
            statPath(node->second.path, named) != 0 ||
            named.st_dev != opened.st_dev || named.st_ino != opened.st_ino) return kDenied;
        return 0;
    };
    auto writeTime = [&](uint16_t cmd, uint32_t out, unsigned count) -> int32_t {
        int32_t result = editableFile();
        if (result) return result;
#ifdef _WIN32
        if (!file.writable) {
            const auto node = cookies.find(file.node);
            Fd fd = openFile(node->second.path, O_RDONLY | kWriteAttributes, true);
            if (!fd) return hostError(kNoFile);
            HostStat opened{}, metadata{};
            if (hostStat(file.fd.val, &opened) != 0 || hostStat(fd.val, &metadata) != 0 ||
                opened.st_dev != metadata.st_dev || opened.st_ino != metadata.st_ino)
                return kDenied;
            return timestamps(a, fd.val, cmd, out, count);
        }
#endif
        return timestamps(a, file.fd.val, cmd, out, count);
    };
    switch (op) {
    case DevRead: {
        const uint32_t out = a[1];
        const uint32_t count = a[2];
        if (a.fault || (count && (!out || count - 1 > UINT32_MAX - out))) return kBadAddress;
        if (count > INT32_MAX) return kRange;
        std::array<uint8_t, 8192> buffer;
        uint32_t total = 0;
        while (total < count) {
            const int64_t available = std::numeric_limits<HostOffset>::max() - file.position - total;
            if (available <= 0) break;
            const auto offset = file.position + total;
            const auto size = std::min<uint64_t>({count - total, buffer.size(),
                                                  static_cast<uint64_t>(available)});
            const int64_t got = hostRead(file.fd.val, buffer.data(), size, offset);
            if (got < 0 && errno == EINTR) continue;
            if (got < 0) {
                file.position += total;
                return total ? int32_t(total) : hostError();
            }
            if (!got) break;
            if (!writeMem(a, out + total, buffer.data(), got)) {
                file.position += total;
                return total ? int32_t(total) : kBadAddress;
            }
            total += got;
        }
        file.position += total;
        return static_cast<int32_t>(total);
    }
    case DevWrite: {
        if (!writable) return kReadOnly;
        if (!file.writable) return kDenied;
        const uint32_t in = a[1];
        const uint32_t count = a[2];
        if (a.fault || (count && (!in || count - 1 > UINT32_MAX - in))) return kBadAddress;
        if (count > INT32_MAX) return kRange;
        std::array<uint8_t, 8192> buffer;
        uint32_t total = 0;
        while (total < count) {
            int32_t result = editableFile();
            if (result) return total ? int32_t(total) : result;
            const size_t size = std::min<size_t>(count - total, buffer.size());
            if (!readMem(a, in + total, buffer.data(), size))
                return total ? int32_t(total) : kBadAddress;
            if (file.position > std::numeric_limits<HostOffset>::max() - static_cast<int64_t>(size))
                return total ? int32_t(total) : kRange;
            const int64_t sent = file.append ? hostWrite(file.fd.val, buffer.data(), size) :
                                               hostWriteAt(file.fd.val, buffer.data(), size, file.position);
            if (sent < 0 && errno == EINTR) continue;
            if (sent < 0) return total ? int32_t(total) : hostError();
            if (!sent) break;
            total += sent;
            if (file.append) {
                const HostOffset position = hostAfterAppend(file.fd.val);
                if (position < 0) return static_cast<int32_t>(total);
                file.position = position;
            } else {
                file.position += sent;
            }
        }
        return static_cast<int32_t>(total);
    }
    case DevSeek: {
        const int32_t offset = a[1];
        const uint16_t whence = a[2];
        if (a.fault) return kBadAddress;
        int64_t origin;
        switch (whence) {
        case 0: origin = 0; break;
        case 1: origin = file.position; break;
        case 2: {
            HostStat st{};
            if (hostStat(file.fd.val, &st) != 0) return hostError();
            origin = st.st_size;
            break;
        }
        default: return kBadArgument;
        }
        if (origin > int64_t(INT32_MAX) - offset || origin < -int64_t(offset)) return kRange;
        file.position = origin + offset;
        return static_cast<int32_t>(file.position);
    }
    case DevIoctl: {
        const uint16_t cmd = a[1];
        const uint32_t out = a[2];
        if (a.fault) return kBadAddress;
        switch (cmd) {
        case 5: // F_GETLK
        case 6: // F_SETLK
        case 7: { // F_SETLKW : le pilote gère les verrous, HostFS garde l'adresse invitée.
            auto node = cookies.find(file.node);
            if (node == cookies.end()) return kBadHandle;
            if (cmd == 5) return writeLong(a, out, node->second.locks);
            uint8_t locks[4];
            if (!readMem(a, out, locks, sizeof locks)) return kBadAddress;
            node->second.locks = get(locks, 4);
            return 0;
        }
        case 0x4602: return writeLong(a, out, writable && file.writable ? 1 : 0);
        case 0x4605: return writeLong(a, out, 0);
        case 0x4604: {
            if (!writable) return kReadOnly;
            if (!file.writable) return kDenied;
            uint8_t bytes[4];
            if (!readMem(a, out, bytes, sizeof bytes)) return kBadAddress;
            int32_t result = editableFile();
            return result ? result : truncate(file.fd.val, get(bytes, 4));
        }
        case 0x4603:
        case 0x4607: return writeTime(cmd, out, 2);
        case 0x6602:
        case 0x6604:
        case 0x7602: return kReadOnly;
        case 0x6d05: return writeName(a, out, 8, "hostfs");
        case 0x4600:
        case 0x4601:
        case 0x4606: {
            HostStat st{};
            if (hostStat(file.fd.val, &st) != 0) return hostError();
            if (cmd == 0x4601)
                return writeLong(a, out, clamp32(std::max<int64_t>(0, st.st_size - file.position)));
            return writeStat(a, out, st, cmd == 0x4606);
        }
        default: return kInvalid;
        }
    }
    case DevDatime: {
        const uint32_t out = a[1];
        const uint16_t write = a[2];
        if (a.fault) return kBadAddress;
        if (write) {
            if (!out) return kBadAddress;
            return writeTime(0x4603, out, 1);
        }
        HostStat st{};
        if (hostStat(file.fd.val, &st) != 0) return hostError();
        return writeLong(a, out, dateTime(st.st_mtime));
    }
    case DevClose:
        if (static_cast<int16_t>(get(bytes, 2)) <= 0) {
            releaseCookie(file.node);
            files.erase(it);
        }
        return 0;
    case DevSelect: {
        const uint16_t mode = a[2];
        if (a.fault) return kBadAddress;
        return mode == 0 || (mode == 1 && writable && file.writable) ? 1 : 0;
    }
    case DevUnselect: return 0;
    default: return kInvalid;
    }
}
#else
struct NfHostFs::State {};
#endif

NfHostFs::NfHostFs() = default;
NfHostFs::~NfHostFs() = default;

bool NfHostFs::mount(const std::string& path, unsigned drive, bool writable) {
#if !defined(__EMSCRIPTEN__)
    if (path.empty() || path.find('\0') != std::string::npos || drive >= 32) return false;
    const std::string clean = neost::hostpath::stripTrailingSep(path);
    auto next = std::make_unique<State>(nextId_);
    next->root = Fd(hostOpenRoot(clean));
    if (!next->root) return false;
    next->drive = drive;
    next->writable = writable;
    next->label = "HOSTFS";
    auto name = toAtari(std::string_view(clean).substr(clean.find_last_of("/\\") + 1));
    if (name && component(*name)) next->label = *name;
    state_ = std::move(next);
    return true;
#else
    (void)path;
    (void)drive;
    (void)writable;
    return false;
#endif
}

bool NfHostFs::mounted() const { return bool(state_); }
void NfHostFs::unmount() { state_.reset(); }

void NfHostFs::reset() {
#if !defined(__EMSCRIPTEN__)
    if (!state_) return;
    state_->dirs.clear();
    state_->files.clear();
    state_->cookies.clear();
    state_->fs = 0;
    state_->devDriver = 0;
    state_->flags = 0;
#endif
}

int32_t NfHostFs::call(uint32_t sub, NfArgs& a) {
    if (sub == Version) return 4;
#if !defined(__EMSCRIPTEN__)
    if (sub == DriveBits) return state_ ? static_cast<int32_t>(1u << state_->drive) : 0;
    if (!state_) return kBadDrive;
    auto& s = *state_;
    try {
        if (sub == Init) return s.init(a);
        if (!s.fs) return kBadDrive;
        switch (sub) {
        case Root: {
            const uint16_t device = a[0];
            const uint32_t out = a[1];
            if (a.fault) return kBadAddress;
            if (device != s.dev && device != s.drive) return kBadDrive;
            return s.writeCookie(a, out, State::Cookie{device, {}});
        }
        case Create:
        case Chattr:
        case Chmod:
        case Mkdir:
        case Rmdir:
        case Remove:
        case Rename:
            return s.mutation(a, static_cast<Op>(sub));
        case Chown:
        case WriteLabel:
        case Symlink:
        case Hardlink:
        case MkNod:
            return s.writable ? kDenied : kReadOnly;
        case DevWrite:
            if (!s.writable) return kReadOnly;
            return s.device(a, DevWrite);
        case DiskChange:
        case Sync:
            return 0;
        case OpenDir:
        case ReadDir:
        case RewindDir:
        case CloseDir:
            return s.list(a, static_cast<Op>(sub));
        case DevOpen:
        case DevRead:
        case DevSeek:
        case DevIoctl:
        case DevDatime:
        case DevClose:
        case DevSelect:
        case DevUnselect:
            return s.device(a, static_cast<Op>(sub));
        case Lookup:
        case GetDev:
        case GetXattr:
        case GetName:
        case PathConf:
        case Dfree:
        case ReadLabel:
        case Readlink:
        case FsCntl:
        case Release:
        case DupCookie:
        case Stat64:
            return s.xfs(a, static_cast<Op>(sub));
        default:
            return kInvalid;
        }
    } catch (const std::bad_alloc&) {
        return kNoMemory;
    }
#else
    (void)a;
    return sub == DriveBits ? 0 : kBadDrive;
#endif
}
