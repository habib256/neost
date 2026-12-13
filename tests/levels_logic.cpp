// Catalogues de l'interface : niveaux d'émulation (core/EmulationLevels) et ROM connues (core/FirmwareCatalog).
#include "core/EmulationLevels.hpp"
#include "core/FirmwareCatalog.hpp"
#include "util/Crc32.hpp"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <set>
#include <string>
#include <vector>

namespace {
int checks = 0, failures = 0;
void check(bool ok, const std::string& what) {
    ++checks;
    if (!ok) { ++failures; std::printf("[levels] FAIL %s\n", what.c_str()); }
}
std::string write(const char* name, const std::vector<uint8_t>& data) {
    const std::string path = std::string("neost-selftest-") + name;
    std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
    return path;
}
}  // namespace

int testLevels() {
    using namespace neost;
    std::size_t n = 0;
    const LevelEntry* list = levelEntries(n);
    std::set<std::string> ids, groups;
    const char* group = "";
    for (std::size_t i = 0; i < n; ++i) {
        const LevelEntry& e = list[i];
        check(ids.insert(e.id).second, std::string("unique id ") + e.id);
        check(*e.name && *e.modelled && *e.note, std::string("every text filled for ") + e.id);
        if (std::strcmp(group, e.group)) { group = e.group; check(groups.insert(group).second, std::string("one run for group ") + group); }
    }
    // La fenêtre bascule entre ces deux paires : leurs deux moitiés doivent exister, à des niveaux différents.
    for (const char* id : {"keyboard_lle", "keyboard_hle", "fdc", "fdc_fast"}) check(ids.count(id) == 1, std::string("pair member ") + id);

    // Verdicts d'une image : un TOS 1.04 de 192 Ko, puis le même avec un octet de moins.
    std::vector<uint8_t> tos(192 * 1024, 0xFF);
    const uint8_t head[] = {0x60, 0x2E, 0x01, 0x04, 0x00, 0xFC, 0x00, 0x30};
    std::memcpy(tos.data(), head, sizeof head);
    tos[0x1C] = 0x00; tos[0x1D] = 0x05;                         // France, 50 Hz
    const std::string good = write("rom.img", tos);
    RomImage r = inspectRom(good);
    check(r.verdict == RomVerdict::Unlisted && r.crc == crc32(tos.data(), tos.size()), "an unknown TOS of the right size is unlisted");
    check(romLabel(r) == "TOS 1.04 France" && romMachines(r.tos) == "ST, Mega ST", "label and machines of TOS 1.04: " + romLabel(r) + " / " + romMachines(r.tos));
    tos.pop_back();
    check(inspectRom(write("rom.img", tos)).verdict == RomVerdict::WrongSize, "one byte missing is a damaged image");
    check(inspectRom(write("rom.img", {1, 2, 3})).verdict == RomVerdict::Unreadable, "three bytes are not a TOS");
    std::remove(good.c_str());
    const KnownTos* k = knownTos(0x1a586c64u);                  // [D] MAME atarist.cpp, tos100uk.bin
    check(k && !std::strcmp(k->version, "1.00") && !std::strcmp(k->country, "UK"), "TOS 1.00 UK is known by its checksum");
    check(expectedTosSize(0x0104) == 196608 && expectedTosSize(0x0162) == 262144 && expectedTosSize(0x0404) == 524288, "sizes by version");
    std::printf("[levels] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
