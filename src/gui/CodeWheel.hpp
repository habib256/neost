#pragma once

struct App;

// Roues de codes locales. Le dialogue natif est exécuté après le rendu ImGui.
void drawCodeWheelWindow(App& app);
void handleCodeWheelFile(App& app);
void shutdownCodeWheel();
