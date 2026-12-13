// Sélecteur de fichiers, macOS. Voir FileDialog.hpp.
#import <Cocoa/Cocoa.h>

#include "gui/FileDialog.hpp"

namespace neost::filedialog {
Result openNative(const std::string& title, const std::string& extensions, const std::string& directory, std::string& path) {
    @autoreleasepool {
        NSOpenPanel* panel = [NSOpenPanel openPanel];
        panel.message = [NSString stringWithUTF8String:title.c_str()];
        panel.canChooseFiles = YES;
        panel.canChooseDirectories = YES;                  // un dossier devient le lecteur C:
        panel.allowsMultipleSelection = NO;
        if (!directory.empty())
            panel.directoryURL = [NSURL fileURLWithPath:[NSString stringWithUTF8String:directory.c_str()] isDirectory:YES];
        // allowedFileTypes : seul filtre par extension avant macOS 11.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
        panel.allowedFileTypes = [[NSString stringWithUTF8String:extensions.c_str()] componentsSeparatedByString:@","];
#pragma clang diagnostic pop
        panel.allowsOtherFileTypes = YES;
        if ([panel runModal] != NSModalResponseOK) return Result::Cancelled;
        if (!panel.URL.isFileURL) return Result::Unavailable;
        path = panel.URL.fileSystemRepresentation;
        return Result::Selected;
    }
}
}  // namespace neost::filedialog
