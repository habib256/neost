// =============================================================================
//  TosLanguage.cpp — cf. TosLanguage.hpp.
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/TosLanguage.hpp"

#include <algorithm>
#include <iterator>

#include "core/Bus.hpp"
#include "core/FirmwareCatalog.hpp"
#include "util/HostPath.hpp"

namespace neost {

// [C] Relevé sur les 46 images TOS 1.00 à 4.04 et EmuTOS 192, 256 et 512 Ko essayées le 2026-12-28 : les trois tables se
// suivent, 128 octets chacune, et ces scancodes y ont la même valeur dans tous les pays.
std::vector<uint32_t> findKeyTables(const std::vector<uint8_t>& rom) {
    struct Fixed { uint8_t sc, value; };
    static constexpr Fixed kFixed[] = {
        {0x01, 0x1B}, {0x0E, 0x08}, {0x0F, 0x09}, {0x1C, 0x0D}, {0x1D, 0}, {0x2A, 0}, {0x36, 0}, {0x38, 0},
        {0x39, ' '},  {0x3A, 0},    {0x53, 0x7F}, {0x67, '7'},  {0x68, '8'}, {0x72, 0x0D},
    };
    const auto table = [&](std::size_t at) {
        return rom[at] == 0 && std::all_of(std::begin(kFixed), std::end(kFixed),
                                           [&](const Fixed& f) { return rom[at + f.sc] == f.value; });
    };
    std::vector<uint32_t> sets;
    for (std::size_t at = 0; at + 0x180 <= rom.size(); ++at)
        if (rom[at + 1] == 0x1B && table(at) && table(at + 0x80) && table(at + 0x100)) {
            sets.push_back(uint32_t(at));
            at += 0x17F;
        }
    return sets;
}

int activeKeyTables(const std::vector<uint32_t>& sets, uint32_t romBase, const uint8_t* ram, std::size_t ramSize) {
    if (sets.size() < 2) return int(sets.size()) - 1;
    const auto be32 = [&](std::size_t at) {
        return uint32_t(ram[at]) << 24 | uint32_t(ram[at + 1]) << 16 | uint32_t(ram[at + 2]) << 8 | ram[at + 3];
    };
    // Variables du système : sous 64 Kio.
    for (std::size_t at = 0x400; at + 12 <= std::min<std::size_t>(ramSize, 0x10000); at += 2) {
        const uint32_t first = be32(at) - romBase;
        if (first < sets.front() || first > sets.back() || be32(at + 4) - romBase != first + 0x80
            || be32(at + 8) - romBase != first + 0x100) continue;
        if (const auto it = std::find(sets.begin(), sets.end(), first); it != sets.end()) return int(it - sets.begin());
    }
    return -1;
}

// [C] EmuTOS : une valeur de 1 à 7 est une touche morte. La structure du clavier (six adresses de tables, puis celle des
// touches mortes) mène à une liste de couples « lettre, lettre accentuée » ; le couple de l'espace donne l'accent seul.
static uint8_t deadKeyAccent(const std::vector<uint8_t>& rom, uint32_t set, uint8_t dead) {
    const auto be32 = [&](std::size_t at) {
        return uint32_t(rom[at]) << 24 | uint32_t(rom[at + 1]) << 16 | uint32_t(rom[at + 2]) << 8 | rom[at + 3];
    };
    const uint32_t base = be32(8);                                      // os_beg
    for (std::size_t at = 0; at + 28 <= rom.size(); at += 2) {
        if (be32(at) != base + set || be32(at + 4) != base + set + 0x80 || be32(at + 8) != base + set + 0x100) continue;
        const std::size_t list = std::size_t(be32(at + 24) - base) + (dead - 1) * 4u;
        if (list + 4 > rom.size()) return 0;
        for (std::size_t p = be32(list) - base; p + 1 < rom.size() && rom[p]; p += 2)
            if (rom[p] == ' ') return rom[p + 1];
        return 0;
    }
    return 0;
}

KeyLegend keyLegend(const std::vector<uint8_t>& rom, uint32_t set, uint8_t sc) {
    KeyLegend k;
    if (sc >= 0x80 || set + 0x180 > rom.size()) return k;
    const auto text = [&](uint8_t c) {
        if (c >= 1 && c <= 7) c = deadKeyAccent(rom, set, c);
        return c <= ' ' || c == 0x7F ? std::string() : hostpath::atariToUtf8(std::string(1, char(c)));
    };
    const uint8_t base = rom[set + sc], shift = rom[set + 0x80 + sc], caps = rom[set + 0x100 + sc];
    if (base != shift && shift == caps) k.base = text(shift);           // lettre : Caps Lock fait comme Shift
    else {
        k.base = text(base);
        if (shift != base) k.shift = text(shift);
    }
    return k;
}

namespace {
int headerCountry(const Bus& bus) {
    return bus.rom.size() < 0x1E ? -1 : (bus.rom[0x1C] << 8 | bus.rom[0x1D]) >> 1;
}

// [C] Témoin _AKP : clavier dans l'octet bas, langue du texte dans le suivant ; TOS 4.04 le pose d'après la NVRAM (octets 20
// et 21 de l'horloge). Table des témoins à l'adresse lue en $5A0, close par un nom nul. -1 : absent.
int akpCookie(const Bus& bus) {
    const auto be32 = [&](uint32_t at) {
        return uint32_t(bus.ram[at]) << 24 | uint32_t(bus.ram[at + 1]) << 16 | uint32_t(bus.ram[at + 2]) << 8 | bus.ram[at + 3];
    };
    if (bus.ram.size() < 0x600) return -1;
    uint32_t at = be32(0x5A0);
    for (int i = 0; i < 128 && at >= 0x400 && !(at & 1) && at + 8 <= bus.ram.size(); ++i, at += 8) {
        const uint32_t name = be32(at);
        if (name == 0) break;
        if (name == 0x5F414B50) return int(be32(at + 4) & 0xFFFF);
    }
    return -1;
}
}  // namespace

int tosTextCountry(const Bus& bus) {
    const int c = headerCountry(bus);
    if (c != kMultilingualTos) return c;
    const int akp = akpCookie(bus);
    return akp < 0 ? -1 : akp >> 8;
}

// [C] EmuTOS 512 Ko français sur Falcon, NVRAM d'usine : menus en français, clavier américain (tests/tos_language_logic.cpp).
bool keyboardInNvram(const TosInfo& t, MachineType m) {
    return machineHas68030(m) && (t.country == kMultilingualTos || (t.emuTos && t.size >= 512u * 1024));
}

int tosKeyboardCountry(const Bus& bus) {
    const int c = headerCountry(bus);
    TosInfo t;
    if (!readTosInfo(bus.rom.data(), bus.rom.size(), t) || !keyboardInNvram(t, bus.machine)) return c;
    const int akp = akpCookie(bus);
    if (akp < 0) return c == kMultilingualTos ? -1 : c;
    // [C] TOS 4.00 ($E0368A) et 4.04 ($E036E2) : une entrée par pays, neuf jeux de tables rangés US, UK, DE, ES, FR, SE, IT,
    // CH-DE, CH-FR. TOS 4.00 pose _AKP d'après la NVRAM et garde pourtant le premier jeu : la table en service décide.
    if (c == kMultilingualTos) {
        static constexpr int kOrder[] = {0, 3, 1, 4, 2, 6, 5, 8, 7};
        const auto sets = findKeyTables(bus.rom);
        const int active = activeKeyTables(sets, bus.romBase, bus.ram.data(), bus.ram.size());
        if (sets.size() == std::size(kOrder) && active >= 0) return kOrder[active];
    }
    return akp & 0xFF;
}

const char* languageName(int country) {
    static const char* const kNames[] = {"English (US)", "German", "French", "English (UK)", "Spanish", "Italian", "Swedish",
                                         "Swiss French", "Swiss German"};
    return country >= 0 && country < int(std::size(kNames)) ? kNames[country] : tosCountryName(country);
}

const char* languageCode(int country) {
    static const char* const kCodes[] = {"US", "DE", "FR", "UK", "ES", "IT", "SE", "CH-F", "CH-D"};
    return country >= 0 && country < int(std::size(kCodes)) ? kCodes[country] : "?";
}

// [C] Rangée du haut des tables ci-dessus, relevée sur les mêmes images.
const char* keyboardName(int country) {
    return country == 2 ? "AZERTY" : country == 1 || country == 7 || country == 8 ? "QWERTZ" : "QWERTY";
}

std::vector<LanguageChoice> languageChoices(MachineType m, const TosInfo* cur, const std::vector<TosInfo>& infos) {
    std::vector<LanguageChoice> out;
    const std::size_t native = machineHas68030(m) ? 512u * 1024 : machineIsSte(m) ? 256u * 1024 : 192u * 1024;
    for (const bool emuTos : {false, true}) {
        const auto usable = [&](const TosInfo& t) { return t.emuTos == emuTos && tosRunsMachine(t, m); };
        std::vector<int> countries;
        bool multilingual = false;
        for (const TosInfo& t : infos) {
            if (!usable(t)) continue;
            if (t.country == kMultilingualTos) multilingual = true;
            else if (std::find(countries.begin(), countries.end(), t.country) == countries.end()) countries.push_back(t.country);
        }
        // [C] TOS 4.04 démarré avec chaque valeur de la NVRAM (2026-12-28) : menus traduits de 0 à 5, anglais de 6 à 8, où
        // seule la table de clavier change.
        if (multilingual && machineHas68030(m))
            for (int c = 0; c <= 8; ++c)
                if (std::find(countries.begin(), countries.end(), c) == countries.end()) countries.push_back(c);
        std::sort(countries.begin(), countries.end());
        for (const int c : countries) {
            // Même version que le TOS courant (EmuTOS : même taille), puis la taille d'EmuTOS du modèle ; le rang d'origine
            // départage.
            int best = -1;
            long bestScore = 0;
            for (std::size_t i = 0; i < infos.size(); ++i) {
                const TosInfo& t = infos[i];
                if (!usable(t) || (t.country != c && !(t.country == kMultilingualTos && machineHas68030(m)))) continue;
                const int rank = tosVersionRank(m, t.ver);
                const bool same = cur && cur->emuTos == t.emuTos && (emuTos ? cur->size == t.size : cur->ver == t.ver);
                const long s = (same ? 0 : 100) + (emuTos && t.size != native ? 50 : 0) + rank * 2 + (t.country == c ? 0 : 1);
                if (best < 0 || s < bestScore) { best = int(i); bestScore = s; }
            }
            if (best < 0) continue;
            const TosInfo& t = infos[std::size_t(best)];
            const bool usKeys = t.country == kMultilingualTos && t.ver == 0x0400;      // cf. tosKeyboardCountry
            if (usKeys && c > 5) continue;                                             // ni menus ni clavier
            out.push_back({c, best, emuTos, keyboardInNvram(t, m), t.country == kMultilingualTos && c > 5, usKeys ? 0 : c});
        }
    }
    return out;
}

}  // namespace neost
