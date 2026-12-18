#pragma once

#include <array>
#include <cstdint>
#include <vector>

struct NfArgs;
class StateArchive;

// Activité du pilote, vue de l'hôte : compteurs qui ne font que croître, hors état sauvegardé
// et sans effet sur l'émulation. Le suivi du démarrage de la Workstation (src/WorkstationBoot.hpp)
// en lit les différences d'une trame à l'autre.
struct NfVdiActivity {
    uint64_t calls = 0;   // tous les appels du pilote
    uint64_t mouse = 0;   // dont le pointeur (Mouse), qui suit la souris de l'utilisateur
    uint64_t opens = 0;   // ouvertures de la station physique (OpenWk)
    uint64_t texts = 0;   // blocs de texte (TextArea)
};

// Surface virtuelle du pilote NatFeat fVDI, indépendante du Shifter et du VIDEL.
class NfVdi {
public:
    int32_t call(uint32_t sub, NfArgs& a);
    void reset();
    void serialize(StateArchive& ar);
    bool active() const { return open_ && !native_.empty(); }
    int width() const { return width_; }
    int height() const { return height_; }
    const std::vector<uint32_t>& pixels() const;
    const NfVdiActivity& activity() const { return activity_; }

private:
    int32_t setResolution(int width, int height, int depth);
    int32_t mouse(NfArgs& a);
    uint32_t argb(uint32_t native) const;

    int width_ = 0;
    int height_ = 0;
    int depth_ = 0;
    bool open_ = false;
    std::array<uint32_t, 256> palette_{};
    std::vector<uint32_t> native_;
    mutable std::vector<uint32_t> rendered_;
    mutable bool dirty_ = true;
    NfVdiActivity activity_;   // jamais remis à zéro, jamais sérialisé

    struct Cursor {
        int x = 0, y = 0, hotX = 0, hotY = 0;
        uint32_t fg = 0, bg = 0;
        bool shown = false;
        std::array<uint16_t, 16> mask{}, shape{};
    } cursor_;
};
