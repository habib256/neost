// Fichiers ouverts par le Finder : cf. OpenDocuments.hpp.
#include "gui/OpenDocuments.hpp"

#import <AppKit/AppKit.h>
#include <objc/runtime.h>

#include <cstdio>
#include <mutex>
#include <utility>

namespace {
std::mutex g_lock;
std::vector<std::string> g_pending;

// -[NSApplicationDelegate application:openURLs:] (macOS 10.13), ajoutée au délégué de GLFW.
void openURLs(id, SEL, NSApplication*, NSArray<NSURL*>* urls) {
    std::lock_guard<std::mutex> lock(g_lock);
    for (NSURL* url in urls) {
        if (!url.isFileURL || !url.path) continue;
        g_pending.emplace_back(url.path.fileSystemRepresentation);
        std::fprintf(stderr, "[open] from the system: %s\n", g_pending.back().c_str());
    }
}
}  // namespace

void installOpenDocumentsHandler() {
    Class delegate = NSClassFromString(@"GLFWApplicationDelegate");
    if (!delegate) {
        std::fprintf(stderr, "[open] GLFWApplicationDelegate not found: files opened by the Finder are ignored\n");
        return;
    }
    // Sans effet si GLFW l'implémente un jour : la sienne reste (class_addMethod n'écrase pas).
    if (!class_addMethod(delegate, @selector(application:openURLs:), reinterpret_cast<IMP>(openURLs), "v@:@@"))
        std::fprintf(stderr, "[open] GLFW already handles application:openURLs:\n");
}

std::vector<std::string> takeOpenedDocuments() {
    std::lock_guard<std::mutex> lock(g_lock);
    return std::exchange(g_pending, {});
}
