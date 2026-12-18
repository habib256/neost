#pragma once
#include <string>
#include "core/PaintModel.hpp"
#include "util/PaintImage.hpp"
struct App;

// Le sélecteur système s'ouvre entre deux trames du bureau.
bool paintFileExtension(const std::string& ext);
void requestPaintFile(App& app, const std::string& path);
std::string pollPaintFile(App& app);  // disquette à démarrer, après confirmation

// Le résultat ne quitte la fenêtre modale qu'après validation explicite.
bool drawPaintFiles(App& app, const neost::paint::Surface& target, bool drawing,
                    neost::paint::Indexed& result);
