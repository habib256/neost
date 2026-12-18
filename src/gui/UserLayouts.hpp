// =============================================================================
//  UserLayouts.hpp — les dispositions personnelles du bureau et « Previous layout ».
//
//  Une disposition = les fenêtres ouvertes (identifiants de gui/Panels) et le texte des
//  réglages d'ImGui tel que SaveIniSettingsToMemory le rend : l'arbre d'ancrage, la
//  place de chaque fenêtre, et la taille de la fenêtre hôte (section [NeoST][Window],
//  gui/DockLayout). Rien de la machine.
//
//  Ici seulement les décisions, sans ImGui : noms acceptés, nom de fichier, format,
//  rangement dans un dossier, mémoire de la disposition d'avant. La moitié ImGui (prise
//  et pose, entre deux trames) est dans gui/Panels.cpp. Testé par neost-selftest
//  (tests/debug_launch_logic.cpp).
//
//  Les dispositions vivent dans le dossier de configuration de l'utilisateur
//  (<dossier de neost.cfg>/layouts/<nom>.layout), jamais dans le paquet ; sous harnais,
//  dans le dossier temporaire du harnais, comme les états.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <optional>
#include <string>
#include <vector>

namespace neost::layouts {

struct Snapshot {
    std::vector<std::string> openPanels;   // identifiants de gui/Panels (« debugger », « cpu »…)
    std::string imguiIni;                  // texte de SaveIniSettingsToMemory, tel quel
    std::vector<std::string> views;        // vues supplémentaires du débogueur : « memory2 ADDR EXPR »
};

// Nom affiché : 1 à 40 caractères imprimables, sans « / » ni « \ » ni « ## » (ImGui y
// couperait l'identifiant d'un élément de menu). Les espaces de
// tête et de queue sont retirés par cleanName.
std::string cleanName(const std::string& name);
bool        validName(const std::string& name);
// Nom de fichier sûr partout (lettres, chiffres, « - », « _ » ; le reste en « _ »),
// suivi de « .layout ». Deux noms qui ne diffèrent que par la casse ou la ponctuation
// partagent un fichier : le dernier enregistré remplace l'autre.
std::string fileNameFor(const std::string& name);

// Format : en-tête « NeoST layout 1 », « name=… », une ligne « panel=… » par fenêtre
// ouverte, puis « [imgui] » et le texte d'ImGui jusqu'à la fin.
std::string serialize(const std::string& name, const Snapshot& s);
bool        parse(const std::string& text, std::string& name, Snapshot& s);

// Un DockId de fenêtre qui ne figure pas dans l'arbre [Docking][Data] du même texte est
// retiré : rattacher une fenêtre vivante à un nœud inconnu est une assertion d'ImGui.
std::string dropDanglingDockIds(const std::string& ini);

// Le dossier des dispositions. Vide : rien n'est lu ni écrit (la mémoire de la
// disposition d'avant marche quand même, en mémoire).
class Store {
public:
    void setDirectory(std::string dir) { dir_ = std::move(dir); }
    const std::string& directory() const { return dir_; }
    bool usable() const { return !dir_.empty(); }
    // Noms enregistrés, triés sans casse.
    std::vector<std::string> list() const;
    bool save(const std::string& name, const Snapshot& s, std::string& err) const;
    bool load(const std::string& name, Snapshot& s) const;
    bool remove(const std::string& name) const;
private:
    std::string dir_;
};

// « Previous layout » : avant chaque disposition choisie, celle de l'écran est gardée ;
// la rappeler échange les deux, si bien qu'un second appel revient à la première.
class Undo {
public:
    void remember(Snapshot s) { kept_ = std::move(s); }
    bool available() const { return kept_.has_value(); }
    // Rend la disposition gardée et garde `current` à sa place.
    std::optional<Snapshot> swap(Snapshot current);
private:
    std::optional<Snapshot> kept_;
};

}  // namespace neost::layouts
