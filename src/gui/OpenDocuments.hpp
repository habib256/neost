// =============================================================================
//  OpenDocuments — fichiers ouverts par le système (macOS : Finder, « Ouvrir avec »,
//  `open -a NeoST fichier`, glisser sur l'icône du Dock).
//
//  Le GLFW du bureau ne reçoit pas l'événement d'ouverture de document : son délégué
//  d'application (GLFWApplicationDelegate) n'a ni application:openURLs: ni
//  application:openFiles:, et un fichier ouvert par le Finder n'arrive pas dans argv.
//  installOpenDocumentsHandler() ajoute application:openURLs: à ce délégué AVANT
//  glfwInit : NSApplication livre les documents du lancement pendant finishLaunching,
//  que glfwInit déroule ; ceux d'une application déjà lancée arrivent pendant
//  glfwPollEvents. Les chemins attendent takeOpenedDocuments(), lu à chaque tour de la
//  boucle (gui/AppLoop.cpp, handleOpenFile), qui les traite comme « Open a file... ».
//  Ailleurs que sur macOS : rien (Windows et Linux passent le fichier dans argv).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <string>
#include <vector>

#if defined(__APPLE__)
void installOpenDocumentsHandler();
std::vector<std::string> takeOpenedDocuments();
#else
inline void installOpenDocumentsHandler() {}
inline std::vector<std::string> takeOpenedDocuments() { return {}; }
#endif
