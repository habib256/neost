// Sélecteur de fichiers : Windows et Linux ; macOS dans FileDialog_mac.mm. Voir FileDialog.hpp.
#include "gui/FileDialog.hpp"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <vector>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commdlg.h>
#elif !defined(__APPLE__)
#include <cerrno>
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
#endif

namespace neost::filedialog {
namespace fs = std::filesystem;

#if defined(__APPLE__)
Result openNative(const std::string& title, const std::string& extensions, const std::string& directory, std::string& path);
#else
namespace {
// « st,msa » → « *.st;*.msa »
std::string patterns(const std::string& extensions, char separator) {
    std::string out = "*.";
    for (const char c : extensions) {
        if (c == ',') { out += separator; out += "*."; }
        else out += c;
    }
    return out;
}
}  // namespace
#endif

#if defined(_WIN32)
static Result openNative(const std::string& title, const std::string& extensions, const std::string& directory, std::string& path) {
    std::vector<wchar_t> buffer(32768, 0);
    const std::wstring wideTitle = fs::u8path(title).wstring(), wideDir = fs::u8path(directory).wstring();
    std::wstring filter = L"Atari files";
    filter.push_back(0);
    filter += fs::u8path(patterns(extensions, ';')).wstring();
    filter.push_back(0);
    filter += L"All files";
    filter.push_back(0);
    filter += L"*.*";
    filter.push_back(0);
    filter.push_back(0);
    OPENFILENAMEW dialog{};
    dialog.lStructSize = sizeof dialog;
    dialog.hwndOwner = GetActiveWindow();
    dialog.lpstrTitle = wideTitle.c_str();
    dialog.lpstrInitialDir = wideDir.empty() ? nullptr : wideDir.c_str();
    dialog.lpstrFilter = filter.c_str();
    dialog.lpstrFile = buffer.data();
    dialog.nMaxFile = DWORD(buffer.size());
    dialog.Flags = OFN_EXPLORER | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
    if (!GetOpenFileNameW(&dialog)) return CommDlgExtendedError() ? Result::Unavailable : Result::Cancelled;
    path = fs::path(buffer.data()).u8string();
    return Result::Selected;
}
#elif !defined(__APPLE__)
static std::string findOnPath(const char* name) {
    const char* all = std::getenv("PATH");
    std::string rest = all ? all : "/usr/local/bin:/usr/bin:/bin";
    while (!rest.empty()) {
        const std::size_t colon = rest.find(':');
        const std::string full = rest.substr(0, colon) + "/" + name;
        if (::access(full.c_str(), X_OK) == 0) return full;
        rest = colon == std::string::npos ? std::string() : rest.substr(colon + 1);
    }
    return {};
}

static Result openNative(const std::string& title, const std::string& extensions, const std::string& directory, std::string& path) {
    const std::string start = directory.empty() ? std::string() : directory + "/";
    std::vector<std::string> owned;
    std::string tool = findOnPath("zenity");
    if (!tool.empty()) {
        owned = {tool, "--file-selection", "--title=" + title, "--file-filter=Atari files | " + patterns(extensions, ' '),
                 "--file-filter=All files | *"};
        if (!start.empty()) owned.push_back("--filename=" + start);
    } else {
        tool = findOnPath("kdialog");
        if (tool.empty()) return Result::Unavailable;
        owned = {tool, "--title", title, "--getopenfilename", start.empty() ? std::string(".") : start, patterns(extensions, ' ')};
    }
    std::vector<char*> argv;
    for (std::string& a : owned) argv.push_back(a.data());
    argv.push_back(nullptr);
    // Une AppImage impose ses bibliothèques à ses enfants : un outil du système planterait. Fait avant le fork, où
    // rien ne doit plus allouer.
    std::vector<char*> env;
    for (char** e = environ; *e; ++e) if (std::string(*e).rfind("LD_LIBRARY_PATH=", 0) != 0) env.push_back(*e);
    env.push_back(nullptr);
    int channel[2];
    if (::pipe(channel) != 0) return Result::Unavailable;
    const pid_t child = ::fork();
    if (child == 0) {
        if (::dup2(channel[1], STDOUT_FILENO) < 0) ::_exit(127);
        for (int fd = 3; fd < 1024; ++fd) ::close(fd);
        ::execve(tool.c_str(), argv.data(), env.data());
        ::_exit(127);
    }
    ::close(channel[1]);
    if (child < 0) { ::close(channel[0]); return Result::Unavailable; }
    char buffer[4096];
    for (;;) {
        const ssize_t n = ::read(channel[0], buffer, sizeof buffer);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) break;
        if (path.size() < 32768) path.append(buffer, std::size_t(n));
    }
    ::close(channel[0]);
    int status = 0;
    while (::waitpid(child, &status, 0) < 0 && errno == EINTR) {}
    while (!path.empty() && path.back() == '\n') path.pop_back();
    if (!WIFEXITED(status) || WEXITSTATUS(status) > 1) return Result::Unavailable;
    return WEXITSTATUS(status) == 1 || path.empty() ? Result::Cancelled : Result::Selected;
}
#endif

Result open(const std::string& title, const std::string& extensions, const std::string& directory, std::string& path) {
    path.clear();
    if (const char* answer = std::getenv("NEOST_OPEN_FILE")) {
        path = answer;
        return path.empty() ? Result::Cancelled : Result::Selected;
    }
    const Result r = openNative(title, extensions, directory, path);
    if (r != Result::Selected) path.clear();
    return r;
}

}  // namespace neost::filedialog
