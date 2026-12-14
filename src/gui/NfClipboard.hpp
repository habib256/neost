#pragma once

#include "core/NatFeats.hpp"

struct GLFWwindow;

#ifdef __APPLE__
void connectNfClipboard(NatFeats& nf, GLFWwindow* window);
#ifdef __OBJC__
@class NSPasteboard;
// Le banc utilise une planche privée, jamais celle du bureau de l'utilisateur.
void connectNfPasteboard(NatFeats& nf, NSPasteboard* board);
#endif
#else
#include <GLFW/glfw3.h>
inline void connectNfClipboard(NatFeats& nf, GLFWwindow* window) {
    nf.getText = [window] {
        const char* text = glfwGetClipboardString(window);
        return std::string(text ? text : "");
    };
    nf.putText = [window](const std::string& text) {
        glfwSetClipboardString(window, text.c_str());
    };
}
#endif
