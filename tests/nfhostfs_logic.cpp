#include "core/NfArgs.hpp"
#include "TestTemp.hpp"   // dossiers temporaires par processus
#include "core/NfHostFs.hpp"

#include <array>
#include <cstdio>
#include <cstring>

#if !defined(__EMSCRIPTEN__)
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#ifndef _WIN32
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace {
struct HostFsTest {
    NfHostFs host;
    std::array<uint8_t, 4096> ram{};
    int failures = 0;

    void expect(const char* label, int32_t got, int32_t expected) {
        if (got == expected) return;
        ++failures;
        std::fprintf(stderr, "[nfhostfs] FAIL %s: %d != %d\n", label, got, expected);
    }
    void put(unsigned at, uint32_t n) {
        for (unsigned i = 0; i < 4; ++i) ram[at + i] = n >> (24 - 8 * i);
    }
    uint32_t get(unsigned at) const {
        return uint32_t(ram[at]) << 24 | uint32_t(ram[at+1]) << 16 |
               uint32_t(ram[at+2]) << 8 | ram[at+3];
    }
    void name(unsigned at, const char* text) {
        std::memcpy(ram.data() + at, text, std::strlen(text) + 1);
    }
    int32_t call(uint32_t op, std::initializer_list<uint32_t> args = {}) {
        constexpr unsigned base = 4;
        unsigned addr = base;
        for (auto arg : args) {
            put(addr, arg);
            addr += 4;
        }
        // Un argument supplémentaire accidentel déclenche un défaut de lecture.
        NfArgs a{
            [&](uint32_t at, void* dst, size_t size) {
                if (at > ram.size() || size > ram.size() - at || (at < 64 && at >= addr))
                    return false;
                std::memcpy(dst, ram.data() + at, size);
                return true;
            },
            [&](uint32_t at, const void* src, size_t size) {
                if (at > ram.size() || size > ram.size() - at) return false;
                std::memcpy(ram.data() + at, src, size);
                return true;
            },
            base
        };
        return host.call(op, a);
    }
};
}
#endif

int testNfHostFs() {
#if defined(__EMSCRIPTEN__)
    return 0;
#else
    namespace fs = std::filesystem;
#ifdef _WIN32
    fs::path home;
    const auto now = std::chrono::steady_clock::now().time_since_epoch().count();
    for (unsigned i = 0; i < 128; ++i) {
        home = neost::testtmp::root() / ("neost-hostfs-" + std::to_string(now) + "-" + std::to_string(i));
        if (fs::create_directory(home)) break;
        home.clear();
    }
    if (home.empty()) return 1;
#else
    char pwd[] = "/tmp/neost-nfhostfs-XXXXXX";
    if (!mkdtemp(pwd)) return 1;
    const fs::path home(pwd);
#endif
    struct Cleanup {
        fs::path path;
        ~Cleanup() { std::error_code ec; fs::remove_all(path, ec); }
    } cleanup{home};
    const fs::path root = home / "Share";
    const fs::path outside = home / "Outside";
    fs::create_directories(root / "Nested folder");
    fs::create_directory(outside);
    const fs::path longHostName = fs::u8path("Long café name.txt");
    std::ofstream(root / longHostName) << "123456789";
    std::ofstream(outside / "private") << "blocked";
    std::error_code fileLinkError, dirLinkError;
    fs::create_symlink(outside / "private", root / "file-link", fileLinkError);
    fs::create_directory_symlink(outside, root / "dir-link", dirLinkError);
#ifndef _WIN32
    if (fileLinkError || dirLinkError || mkfifo((root / "pipe").c_str(), 0600) != 0) return 1;
#endif

    HostFsTest t;
    constexpr uint32_t mountName = 64, hostPath = 96, filesys = 256, driver = 448;
    constexpr uint32_t rootCookie = 500, fileCookie = 520, listing = 560, file = 600;
    constexpr uint32_t search = 800, output = 1000, entryCookie = 1500;
    t.expect("ABI version", t.call(0), 4);
    t.expect("empty drive map", t.call(1), 0);
    t.expect("no default root", t.call(3, {2, rootCookie}), -46);
    if (!dirLinkError)
        t.expect("reject symlink root", t.host.mount((root / "dir-link").u8string() + "/", 2), 0);
    t.expect("mount", t.host.mount(root.u8string(), 2), 1);
    t.expect("drive map", t.call(1), 4);
    t.name(mountName, "U:\\D");
    t.name(hostPath, "/not/selected/by/the/host");
    t.put(filesys + 4, 0x800);
    t.expect("wrong drive", t.call(2, {34, mountName, hostPath, 0, filesys, driver}), -34);
    t.name(mountName, "U:\\C");
    t.expect("init", t.call(2, {34, mountName, hostPath, 1, filesys, driver}), 0);
    t.expect("device number", t.call(3, {34, rootCookie}), 0);
    t.expect("drive alias", t.call(3, {2, listing}), 0);
    t.expect("cookie FILESYS", t.get(rootCookie), filesys);
    t.expect("cookie dev and aux", t.get(rootCookie + 4), 34 << 16);
    t.expect("duplicate root", t.call(30, {entryCookie, rootCookie}), 0);
    t.expect("duplicate root identity", t.get(entryCookie + 8), t.get(rootCookie + 8));
    t.expect("release duplicate", t.call(29, {entryCookie}), 0);
    t.expect("driver", t.call(6, {rootCookie, output}), driver);

    const char longName[] = "Long caf\x82 name.txt";
    t.name(search, longName);
    t.expect("long Atari name", t.call(4, {rootCookie, search, fileCookie}), 0);
    t.expect("STAT64", t.call(43, {fileCookie, output}), 0);
    t.expect("64-bit size high", t.get(output + 72), 0);
    t.expect("64-bit size low", t.get(output + 76), 9);
    t.expect("read-only mode", t.get(output + 12), 0100444);
    t.expect("XATTR", t.call(7, {fileCookie, output}), 0);
    t.expect("XATTR size", t.get(output + 16), 9);
    t.expect("XATTR attributes", t.get(output + 40), 1 << 16);
    t.expect("file getname", t.call(14, {rootCookie, fileCookie, output, 100}), 0);
    t.expect("returned Atari path", std::strcmp(reinterpret_cast<char*>(t.ram.data() + output),
                                               "\\Long caf\x82 name.txt"), 0);

    t.put(file, 0x00010200);
    std::memcpy(t.ram.data() + file + 12, t.ram.data() + fileCookie, 12);
    t.expect("open with create flag", t.call(34, {file}), -13);
    t.put(file, 0x00010000);
    t.expect("read-only open", t.call(34, {file}), 0);
    t.expect("host descriptor not exposed", t.get(file + 4) != 0, 1);
    t.expect("reject write", t.call(35, {file, output, 3}), -13);
    t.expect("reject truncate", t.call(38, {file, 0x4604, output}), -13);
    t.put(output, 0x10203040);
    t.expect("guest lock list", t.call(38, {file, 6, output}), 0);
    t.put(output, 0);
    t.expect("restore guest lock list", t.call(38, {file, 5, output}), 0);
    t.expect("guest pointer preserved", t.get(output), 0x10203040);
    t.expect("bad buffer", t.call(36, {file, 4094, 4}), -40);
    t.expect("read after bad buffer", t.call(36, {file, output, 4}), 4);
    t.expect("first bytes", t.get(output), 0x31323334);
    t.expect("seek past end", t.call(37, {file, 2, 2}), 11);
    t.expect("eof", t.call(36, {file, output, 4}), 0);
    t.expect("seek back from end", t.call(37, {file, uint32_t(-2), 2}), 7);
    t.expect("short read", t.call(36, {file, output, 4}), 2);
    t.expect("last bytes", t.get(output) >> 16, 0x3839);
    t.expect("close with reference", t.call(40, {file, 1}), 0);
    t.expect("file still open", t.call(36, {file, output, 4}), 0);
    t.put(file, 0);
    t.expect("last close", t.call(40, {file, 1}), 0);
    t.expect("closed handle", t.call(36, {file, output, 4}), -37);

    t.expect("opendir", t.call(16, {listing, 0}), 0);
    t.expect("tiny readdir", t.call(17, {listing, output, 4, entryCookie}), -64);
    t.expect("rewinddir", t.call(18, {listing}), 0);
    unsigned count = 0, longNames = 0;
    int32_t result;
    while ((result = t.call(17, {listing, output, 100, entryCookie})) == 0 && count < 10) {
        const auto* name = reinterpret_cast<const char*>(t.ram.data() + output + 4);
        longNames += std::strcmp(name, longName) == 0;
        ++count;
        t.expect("release dir entry", t.call(29, {entryCookie}), 0);
    }
    t.expect("end of directory", result, -49);
    t.expect("only regular file and directory", count, 2);
    t.expect("listing preserves long name", longNames, 1);
    t.expect("closedir", t.call(19, {listing}), 0);
    t.expect("closed directory handle", t.call(17, {listing, output, 100, entryCookie}), -37);

    for (const char* hidden : {"file-link", "dir-link", "pipe", "private"}) {
        t.name(search, hidden);
        t.expect(hidden, t.call(4, {rootCookie, search, entryCookie}), -33);
    }
    for (const char* escape : {"../Outside/private", "..\\Outside\\private", "/private", "C:private"}) {
        t.name(search, escape);
        t.expect(escape, t.call(4, {rootCookie, search, entryCookie}), -36);
    }
    t.name(search, "..");
    t.expect("root parent belongs to MiNT", t.call(4, {rootCookie, search, entryCookie}), -200);
    t.name(search, "Nested folder");
    t.expect("nested directory", t.call(4, {rootCookie, search, entryCookie}), 0);
    t.name(search, "..");
    t.expect("nested parent", t.call(4, {entryCookie, search, listing}), 0);
    t.expect("root path from nested parent", t.call(14, {rootCookie, listing, output, 100}), 0);
    t.expect("empty root path", t.ram[output], 0);
    fs::rename(root / "Nested folder", root / "Moved folder");
    fs::create_directory_symlink(outside, root / "Nested folder", dirLinkError);
    if (!dirLinkError)
        t.expect("replace a cached directory with a link", t.call(16, {entryCookie, 0}) < 0, 1);
    t.expect("reject chmod", t.call(10, {fileCookie, 0777}), -13);
    t.expect("reject create", t.call(5, {rootCookie, search, 0644, 0, listing}), -13);
    t.expect("reject delete", t.call(13, {rootCookie, search}), -13);
    t.expect("reject timestamp write", t.call(27, {rootCookie, search, 0x4607, output}), -13);
    t.expect("contents intact", fs::file_size(root / longHostName), 9);

    t.host.reset();
    t.expect("drive persists after reset", t.call(1), 4);
    t.expect("root requires driver reinit", t.call(3, {2, rootCookie}), -46);
    t.expect("reinit", t.call(2, {34, mountName, hostPath, 0, filesys, driver}), 0);
    t.expect("stale cookie after reset", t.call(7, {rootCookie, output}), -37);
    t.host.unmount();
    t.expect("drive removed", t.call(1), 0);

    t.expect("mount writable", t.host.mount(root.u8string(), 2, true), 1);
    t.expect("init writable", t.call(2, {34, mountName, hostPath, 0, filesys, driver}), 0);
    t.expect("root writable", t.call(3, {34, rootCookie}), 0);
    t.name(search, "Writable folder");
    t.expect("create directory", t.call(11, {rootCookie, search, 0755}), 0);
    t.expect("lookup writable directory", t.call(4, {rootCookie, search, entryCookie}), 0);
    t.name(search, "A new file.bin");
    t.expect("reject create with invalid return address", t.call(5, {entryCookie, search, 0644, 0, 4094}), -40);
    t.expect("failed create leaves no file", fs::exists(root / "Writable folder" / "A new file.bin"), 0);
    t.expect("create file", t.call(5, {entryCookie, search, 0644, 0, fileCookie}), 0);
    t.expect("exclusive create", t.call(5, {entryCookie, search, 0644, 0, listing}), -85);
    t.put(file, 0x00010a02); // O_RDWR | O_CREAT | O_EXCL : XFS_CREATE a déjà créé le fichier.
    std::memcpy(t.ram.data() + file + 12, t.ram.data() + fileCookie, 12);
    t.expect("open created file", t.call(34, {file}), 0);
    t.name(output, "Created!");
    t.expect("invalid write buffer", t.call(35, {file, 4095, 8}), -40);
    t.expect("write bytes", t.call(35, {file, output, 8}), 8);
    t.expect("seek before read back", t.call(37, {file, 0, 0}), 0);
    t.expect("read back write", t.call(36, {file, output, 8}), 8);
    t.expect("read back first word", t.get(output), 0x43726561);
    t.expect("read back second word", t.get(output + 4), 0x74656421);
    t.expect("writable xattr", t.call(7, {fileCookie, output}), 0);
    t.expect("writable attributes", t.get(output + 40), 0);
    t.put(output, 3);
    t.expect("truncate descriptor", t.call(38, {file, 0x4604, output}), 0);
    t.expect("new host file size", fs::file_size(root / "Writable folder" / "A new file.bin"), 3);
    t.name(search, "Writable folder");
    t.name(output, "Renamed folder");
#ifdef _WIN32
    t.expect("deny rename while an ancestor handle is held",
             t.call(15, {rootCookie, search, rootCookie, output}), -36);
    t.put(file, 0);
    t.expect("close before rename", t.call(40, {file, 1}), 0);
    t.expect("rename after close", t.call(15, {rootCookie, search, rootCookie, output}), 0);
    t.put(file, 0x00010002);
    t.expect("reopen after rename", t.call(34, {file}), 0);
#else
    t.expect("rename parent of open file", t.call(15, {rootCookie, search, rootCookie, output}), 0);
#endif
    t.expect("file retains identity after guest rename", t.call(37, {file, 0, 2}), 3);
    const auto writtenPath = root / "Renamed folder" / "A new file.bin";
    const auto recentLink = outside / "recent-link";
    std::error_code linkError;
    fs::create_hard_link(writtenPath, recentLink, linkError);
#ifndef _WIN32
    if (linkError) return 1;
#endif
    if (!linkError) {
        t.put(output, 1);
        t.expect("late hardlink blocks truncate", t.call(38, {file, 0x4604, output}), -36);
        t.expect("late hardlink blocks write", t.call(35, {file, output, 1}), -36);
        t.expect("late hardlink blocks chmod", t.call(10, {fileCookie, 0600}), -36);
    }
    t.put(file, 0);
    t.expect("close writable descriptor before unlinking", t.call(40, {file, 1}), 0);
    if (linkError) {
        // Certains volumes Windows refusent la création du lien pendant
        // l'ouverture. On vérifie le lien préexistant après fermeture.
        fs::create_hard_link(writtenPath, recentLink);
        t.put(file, 0x00010401);
        t.expect("already-linked file cannot be opened for truncation", t.call(34, {file}), -36);
    }
    t.name(search, "A new file.bin");
    t.expect("hardlink cannot be removed by guest", t.call(13, {entryCookie, search}), -36);
    t.expect("outside hardlink still has original size", fs::file_size(recentLink), 3);
    fs::remove(recentLink);
    t.put(file, 0x00010009); // O_WRONLY | O_APPEND.
    t.expect("open append", t.call(34, {file}), 0);
    t.name(output, "abc");
    t.expect("append", t.call(35, {file, output, 3}), 3);
    t.expect("append at end", t.call(37, {file, 0, 1}), 6);
    t.put(file, 0);
    t.expect("close append", t.call(40, {file, 1}), 0);
    t.put(file, 0x00010401); // O_WRONLY | O_TRUNC.
    t.expect("open and truncate", t.call(34, {file}), 0);
    t.expect("host file truncated", fs::file_size(writtenPath), 0);
    t.put(file, 0);
    t.expect("close truncated file", t.call(40, {file, 1}), 0);
    t.expect("make file read-only", t.call(8, {fileCookie, 1}), 0);
    t.expect("read-only file attributes", t.call(7, {fileCookie, output}), 0);
    t.expect("read-only attribute after chmod", t.get(output + 40), 1 << 16);
    t.expect("restore write attribute", t.call(8, {fileCookie, 0}), 0);
    t.put(output, 1600000000);
    t.put(output + 4, 1600000000);
    t.expect("set file times", t.call(27, {entryCookie, search, 0x4607, output}), 0);
    t.expect("get changed times", t.call(43, {fileCookie, output}), 0);
    t.expect("new modification timestamp", t.get(output + 52), 1600000000);
    t.expect("remove file", t.call(13, {entryCookie, search}), 0);
    t.expect("file removed on host", fs::exists(writtenPath), 0);
    t.expect("remove stales cookie", t.call(7, {fileCookie, output}), -37);
    t.expect("release detached cookie", t.call(29, {fileCookie}), 0);
    t.name(search, "Renamed folder");
    t.expect("remove directory", t.call(12, {rootCookie, search}), 0);
    t.expect("directory removed on host", fs::exists(writtenPath.parent_path()), 0);

    fs::create_hard_link(outside / "private", root / "external-hardlink");
    t.name(search, "external-hardlink");
    t.expect("lookup external hardlink", t.call(4, {rootCookie, search, fileCookie}), 0);
    t.put(file, 0x00010401);
    std::memcpy(t.ram.data() + file + 12, t.ram.data() + fileCookie, 12);
    t.expect("opening external hardlink for truncation denied", t.call(34, {file}), -36);
    t.expect("truncating external hardlink by path denied",
             t.call(27, {rootCookie, search, 0x4604, 0}), -36);
    t.expect("outside data untouched", fs::file_size(outside / "private"), 7);
    t.name(search, "file-link");
    if (!fileLinkError) {
        t.expect("cannot replace symlink target", t.call(27, {rootCookie, search, 0x4604, 0}) < 0, 1);
        t.expect("cannot remove symlink", t.call(13, {rootCookie, search}) < 0, 1);
    }
    t.name(search, "..");
    t.expect("cannot make parent directory", t.call(11, {rootCookie, search, 0755}), -36);
    t.expect("cannot create hardlink", t.call(26, {rootCookie, search, rootCookie, output}), -36);
    t.expect("cannot create symlink", t.call(24, {rootCookie, search, output}), -36);

    std::ofstream(root / "rename-from") << "src";
    std::ofstream(root / "rename-to") << "destination";
    t.name(search, "rename-from");
    t.name(output, "external-hardlink");
    t.expect("rename to hardlink fails", t.call(15, {rootCookie, search, rootCookie, output}), -36);
    t.expect("hardlink outside size after rename", fs::file_size(outside / "private"), 7);
    t.name(output, "rename-to");
#ifdef _WIN32
    t.expect("Windows does not replace an existing rename target",
             t.call(15, {rootCookie, search, rootCookie, output}), -85);
    t.expect("Windows rename target preserved", fs::file_size(root / "rename-to"), 11);
    t.expect("Windows rename source preserved", fs::file_size(root / "rename-from"), 3);
#else
    t.expect("POSIX replaces a regular rename target",
             t.call(15, {rootCookie, search, rootCookie, output}), 0);
    t.expect("POSIX replaced destination size", fs::file_size(root / "rename-to"), 3);
#endif

    return t.failures ? 1 : 0;
#endif
}
