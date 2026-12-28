// Clavier du TOS chargé (core/TosLanguage) : la légende d'une touche doit être ce que ce TOS tape vraiment.
//
// Chaque EmuTOS du dépôt démarre, puis une boucle Bconin(2) posée en RAM prend le processeur : chaque touche est frappée
// sans Shift puis avec, et le caractère rendu par le BIOS est comparé à la légende. Une touche morte ne rend rien : la
// touche Espace qui suit donne son accent.
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "core/DebugReport.hpp"
#include "core/Machine.hpp"
#include "core/TosLanguage.hpp"
#include "libretro/Osk.hpp"
#include "util/HostPath.hpp"

// `nvram` : pays à écrire dans l'horloge avant le démarrage (TT, Falcon), -1 sinon. `row` reçoit les six premières lettres.
int checkTypedLegends(const std::string& rom, MachineType type, int nvram, int frames, std::string& row) {
    constexpr uint32_t kCode = 0x70000, kOut = 0x71000;
    auto m = std::make_unique<Machine>(machineHas68030(type) ? 4u << 20 : 1u << 20, CpuCore::Moira, type);
    m->freezeHostClocks();
    if (!m->bus.loadTos(rom)) { std::printf("  FAIL : %s illisible\n", rom.c_str()); return 1; }
    m->reset();
    if (nvram >= 0) {
        neost::debugreport::NvramImage img{};
        neost::debugreport::nvramLoad(*m, img);
        img[6] = img[7] = uint8_t(nvram);
        neost::debugreport::nvramStore(*m, img);
        m->reset();
    }
    for (int i = 0; i < frames; ++i) m->runFrame();

    const auto sets = neost::findKeyTables(m->bus.rom);
    const int active = neost::activeKeyTables(sets, m->bus.romBase, m->bus.ram.data(), m->bus.ram.size());
    if (active < 0) { std::printf("  FAIL : %s : aucune table de clavier en service (%zu jeux)\n", rom.c_str(), sets.size()); return 1; }

    // boucle : move.w #2,-(sp) ; move.w #2,-(sp) ; trap #13 ; addq.l #4,sp ; move.l d0,(a4)+ ; bra.s boucle
    static constexpr uint8_t kLoop[] = {0x3F, 0x3C, 0, 2, 0x3F, 0x3C, 0, 2, 0x4E, 0x4D, 0x58, 0x8F, 0x28, 0xC0, 0x60, 0xF0};
    std::copy(std::begin(kLoop), std::end(kLoop), m->bus.ram.begin() + kCode);
    m->cpu.setSr(0x2300);
    m->cpu.setReg(15, 0x6F000);
    m->cpu.setReg(12, kOut);
    m->cpu.debugSetPc(kCode);
    for (int i = 0; i < 10; ++i) m->runFrame();

    uint32_t seen = m->cpu.reg(12);                          // des touches en attente dans le tampon : ignorées
    const auto press = [&](uint8_t sc) {
        m->keyEvent(sc, true);
        for (int i = 0; i < 3; ++i) m->runFrame();
        m->keyEvent(sc, false);
        for (int i = 0; i < 3; ++i) m->runFrame();
        const uint32_t end = m->cpu.reg(12);
        if (end == seen) return -1;
        seen = end;
        return int(m->bus.ram[end - 1]);
    };
    int bad = 0;
    for (const bool shift : {false, true}) {
        if (shift) { m->keyEvent(0x2A, true); for (int i = 0; i < 3; ++i) m->runFrame(); }
        for (int sc = 0x02; sc <= 0x72; ++sc) {
            const bool character = (sc <= 0x35 && sc != 0x0E && sc != 0x0F && sc != 0x1C && sc != 0x1D && sc != 0x2A)
                                || sc == 0x4A || sc == 0x4E || sc == 0x60 || (sc >= 0x63 && sc <= 0x71);
            if (!character) continue;
            int c = press(uint8_t(sc));
            if (c < 0) c = press(0x39);
            const std::string typed = c <= ' ' ? std::string() : neost::hostpath::atariToUtf8(std::string(1, char(c)));
            const neost::KeyLegend k = neost::keyLegend(m->bus.rom, sets[std::size_t(active)], uint8_t(sc));
            std::string want = shift && !k.shift.empty() ? k.shift : k.base;
            if (!shift && k.shift.empty() && !k.base.empty()) {
                // Lettre : la légende est la majuscule, la touche seule tape la minuscule.
                const uint8_t low = m->bus.rom[sets[std::size_t(active)] + std::size_t(sc)];
                want = low > 7 ? neost::hostpath::atariToUtf8(std::string(1, char(low))) : k.base;
            }
            if (!shift && sc >= 0x10 && sc <= 0x15) row += k.base;
            if (typed == want) continue;
            if (++bad <= 8) std::printf("  FAIL : %s, touche $%02X%s : tape « %s », légende « %s »\n", rom.c_str(), unsigned(sc),
                                        shift ? " + Shift" : "", typed.c_str(), want.c_str());
        }
    }
    return bad;
}

int testTosLanguage() {
    int failures = 0;
    const struct { const char* rom; MachineType type; const char* row; int country; } kCases[] = {
        {"roms/etos192fr.img", MachineType::St, "AZERTY", 2},      {"roms/etos192uk.img", MachineType::St, "QWERTY", 3},
        {"roms/etos192us.img", MachineType::St, "QWERTY", 0},      {"roms/etos256fr.img", MachineType::Ste, "AZERTY", 2},
        {"roms/etos256uk.img", MachineType::Ste, "QWERTY", 3},     {"roms/etos256us.img", MachineType::Ste, "QWERTY", 0},
        {"roms/etos512fr.img", MachineType::Falcon, "AZERTY", 2},  {"roms/etos512uk.img", MachineType::Falcon, "QWERTY", 3},
        {"roms/etos512us.img", MachineType::Falcon, "QWERTY", 0},
    };
    std::vector<neost::TosInfo> infos;
    for (const auto& c : kCases) {
        std::string row;
        // EmuTOS de 512 Ko : le clavier vient de la NVRAM, que le menu des langues écrit.
        failures += checkTypedLegends(c.rom, c.type, c.type == MachineType::Falcon ? c.country : -1, 500, row);
        if (row != c.row) { ++failures; std::printf("  FAIL : %s : rangée %s\n", c.rom, row.c_str()); }
        neost::TosInfo t;
        if (!neost::readTosInfo(c.rom, t) || t.country != c.country) { ++failures; std::printf("  FAIL : %s : pays\n", c.rom); }
        infos.push_back(t);
    }
    const auto expect = [&](bool ok, const char* what) { if (!ok) { ++failures; std::printf("  FAIL : menu des langues : %s\n", what); } };

    // La touche morte ^ ¨ du clavier français.
    {
        Machine m(512u << 10, CpuCore::Moira, MachineType::St);
        m.bus.loadTos("roms/etos192fr.img");
        const auto sets = neost::findKeyTables(m.bus.rom);
        const auto k = sets.empty() ? neost::KeyLegend{} : neost::keyLegend(m.bus.rom, sets[0], 0x1A);
        expect(k.base == "^" && k.shift == "¨", "touche morte ^ ¨");
    }

    // Clavier virtuel de RetroArch : la table désignée en RAM, pas la première de la ROM (l'américaine).
    {
        using namespace neost::lr;
        const std::vector<uint32_t> frame(640 * 400);
        const auto panel = [&](const char* rom, int set) {
            Machine m(512u << 10, CpuCore::Moira, MachineType::St);
            m.bus.loadTos(rom);
            oskReset(m.bus.rom);
            oskToggle();
            if (set >= 0) {
                std::vector<uint8_t> ram(0x10000);
                const uint32_t at = m.bus.romBase + neost::findKeyTables(m.bus.rom)[std::size_t(set)];
                for (int k = 0; k < 3; ++k)
                    for (int b = 0; b < 4; ++b) ram[std::size_t(0x1000 + k * 4 + b)] = uint8_t((at + uint32_t(k) * 0x80) >> (24 - 8 * b));
                oskFollowTos(m.bus.rom, m.bus.romBase, ram);
            }
            const uint32_t* px = composeOverlay(frame.data(), 640, 640, 400, {}, {});
            return px ? std::vector<uint32_t>(px, px + frame.size()) : std::vector<uint32_t>{};
        };
        const auto french = panel("roms/etos192fr.img", -1), american = panel("roms/etos512fr.img", -1),
                   followed = panel("roms/etos512fr.img", 2);
        expect(!french.empty() && french != american && french == followed, "clavier de RetroArch en AZERTY");
        oskReset({});
    }

    // Une langue change d'image à taille égale ; un autre modèle prend l'EmuTOS de sa taille.
    const auto choose = [&](MachineType t, const neost::TosInfo* cur, const std::vector<neost::TosInfo>& all, int country, bool emuTos) {
        for (const auto& c : neost::languageChoices(t, cur, all)) if (c.country == country && c.emuTos == emuTos) return c;
        return neost::LanguageChoice{};
    };
    expect(choose(MachineType::Ste, &infos[7], infos, 2, true).image == 6, "STE en EmuTOS 512 Ko UK : le français de 512 Ko");
    expect(choose(MachineType::Ste, nullptr, infos, 2, true).image == 3, "STE : EmuTOS de 256 Ko");
    expect(choose(MachineType::St, nullptr, infos, 2, true).image == 0, "ST : EmuTOS de 192 Ko");
    expect(choose(MachineType::Falcon, nullptr, infos, 3, true).image == 7, "Falcon : EmuTOS de 512 Ko");
    expect(choose(MachineType::Falcon, nullptr, infos, 2, true).nvram && !choose(MachineType::Ste, nullptr, infos, 2, true).nvram,
           "clavier d'EmuTOS dans la NVRAM du Falcon seulement");
    expect(neost::languageChoices(MachineType::St, nullptr, infos).size() == 3, "trois langues d'EmuTOS");

    // TOS 4 : une image, neuf claviers, six langues de texte.
    neost::TosInfo tos4;
    tos4.size = 512u << 10; tos4.ver = 0x0404; tos4.country = neost::kMultilingualTos;
    auto withTos4 = infos;
    withTos4.push_back(tos4);
    const auto spanish = choose(MachineType::Falcon, nullptr, withTos4, 4, false);
    const auto swedish = choose(MachineType::Falcon, nullptr, withTos4, 6, false);
    expect(spanish.nvram && !spanish.keyboardOnly && spanish.image == int(infos.size()), "TOS 4 : espagnol par la NVRAM");
    expect(swedish.nvram && swedish.keyboardOnly && swedish.keyboard == 6, "TOS 4 : clavier suédois, menus anglais");
    withTos4.back().ver = 0x0400;
    const auto french400 = choose(MachineType::Falcon, nullptr, withTos4, 2, false);
    expect(french400.nvram && french400.keyboard == 0, "TOS 4.00 : menus français, clavier américain");
    expect(choose(MachineType::Falcon, nullptr, withTos4, 6, false).image < 0, "TOS 4.00 : pas de suédois");
    return failures;
}
