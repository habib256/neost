// FirmwareCatalog — voir FirmwareCatalog.hpp.
#include "core/FirmwareCatalog.hpp"
#include "util/Utf8Io.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

#include "util/Crc32.hpp"

namespace neost {
namespace {
constexpr KnownTos kKnown[] = {
    {0x2b7f2117u, "1.00", "France", 192},
    {0x16e3e979u, "1.00", "Germany", 192},
    {0x1a586c64u, "1.00", "UK", 192},
    {0xd331af30u, "1.00", "USA", 192},
    {0x8688fce6u, "1.02", "France", 192},
    {0x36a0058eu, "1.02", "Germany", 192},
    {0x673fd0c2u, "1.02", "Sweden", 192},
    {0x5fe16c66u, "1.02", "Switzerland", 192},
    {0x3b5cd0c5u, "1.02", "UK", 192},
    {0xd3c32283u, "1.02", "USA", 192},
    {0xa305a404u, "1.04", "France", 192},
    {0x62b82b42u, "1.04", "Germany", 192},
    {0xbb4370d4u, "1.04", "Netherlands", 192},
    {0xf4e8ecd2u, "1.04", "Spain", 192},
    {0x80ecfdceu, "1.04", "Sweden", 192},
    {0xe58f0bdfu, "1.04", "Switzerland", 192},
    {0xa50d1d43u, "1.04", "UK", 192},
    {0x90f4fbffu, "1.04", "USA", 192},
    {0xb6e58a46u, "1.06", "France", 256},
    {0x7c67c5c9u, "1.06", "Germany", 256},
    {0xd3a55216u, "1.06", "Italy", 256},
    {0x5cd2a540u, "1.06", "Spain", 256},
    {0xd72fea29u, "1.06", "UK", 256},
    {0xa2e25337u, "1.06", "USA", 256},
    {0x0ab003beu, "1.62", "France", 256},
    {0x2cdeb5e5u, "1.62", "Germany", 256},
    {0x90f124b1u, "1.62", "Sweden", 256},
    {0xd1c6f2fau, "1.62", "UK", 256},
    {0x1c1a4ebau, "1.62", "USA", 256},
    {0x27b83d2fu, "2.05", "France", 256},
    {0x518b24e6u, "2.05", "Germany", 256},
    {0xb28bf5a1u, "2.05", "Italy", 256},
    {0x2a426206u, "2.05", "Spain", 256},
    {0x6d49ccbeu, "2.05", "Sweden", 256},
    {0xe3a99ca7u, "2.06", "France", 256},
    {0x143cd2abu, "2.06", "Germany", 256},
    {0xbe61906du, "2.06", "Sweden", 256},
    {0x8c4fe57du, "2.06", "Switzerland", 256},
    {0x08538e39u, "2.06", "UK", 256},
    {0x3f2f840fu, "2.06", "USA", 256},
    {0x1945511cu, "3.06", "France", 512},
    {0x4fcbb59du, "3.06", "Germany", 512},
    {0x4f2404bcu, "3.06", "Poland", 512},
    {0x75dda215u, "3.06", "UK", 512},
    {0xe65adbd7u, "3.06", "USA", 512},
    {0x4fcf2471u, "4.00", "multilingual", 512},
    {0x4a1f42afu, "4.01", "multilingual", 512},
    {0x63f82f23u, "4.02", "multilingual", 512},
    {0x028b561du, "4.04", "multilingual", 512},
};
std::string lower(std::string s) {
    for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
}  // namespace

const KnownTos* knownTos(uint32_t crc) {
    for (const KnownTos& k : kKnown) if (k.crc == crc) return &k;
    return nullptr;
}
std::size_t expectedTosSize(uint16_t version) {
    return version < 0x0106 ? 192u * 1024 : version < 0x0300 ? 256u * 1024 : 512u * 1024;
}
// [B] TOS : pays dans os_conf >> 1, mêmes numéros que le témoin _AKP.
const char* tosCountryName(int country) {
    static const char* const names[] = {"USA", "Germany", "France", "UK", "Spain", "Italy", "Sweden",
                                        "Switzerland (French)", "Switzerland (German)"};
    if (country == 127) return "multilingual";
    return country >= 0 && country < int(std::size(names)) ? names[country] : "other country";
}

RomImage inspectRom(const std::string& path) {
    RomImage r;
    r.path = path;
    r.name = std::filesystem::path(path).filename().string();
    std::ifstream f(neost::u8::path(path), std::ios::binary);
    const std::vector<char> data((std::istreambuf_iterator<char>(f)), {});
    const auto* bytes = reinterpret_cast<const uint8_t*>(data.data());
    if (!readTosInfo(bytes, data.size(), r.tos)) return r;
    r.crc = crc32(bytes, data.size());
    r.known = knownTos(r.crc);
    if (r.known) r.verdict = RomVerdict::Known;
    else if (r.tos.emuTos) r.verdict = RomVerdict::Unlisted;
    else r.verdict = data.size() == expectedTosSize(r.tos.ver) ? RomVerdict::Unlisted : RomVerdict::WrongSize;
    return r;
}

std::vector<RomImage> scanRoms(const std::string& dir) {
    namespace fs = std::filesystem;
    std::vector<RomImage> out;
    std::error_code ec;
    fs::directory_iterator it(dir, fs::directory_options::skip_permission_denied, ec), end;
    for (; !ec && it != end; it.increment(ec)) {
        std::error_code ec2;
        if (it->is_regular_file(ec2) && lower(it->path().extension().string()) == ".img")
            out.push_back(inspectRom(it->path().string()));
    }
    std::sort(out.begin(), out.end(), [](const RomImage& a, const RomImage& b) {
        if (a.tos.emuTos != b.tos.emuTos) return a.tos.emuTos;
        if (a.tos.emuTos && a.tos.size != b.tos.size) return a.tos.size < b.tos.size;
        if (a.tos.ver != b.tos.ver) return a.tos.ver < b.tos.ver;
        return lower(a.name) < lower(b.name);
    });
    return out;
}

std::string romLabel(const RomImage& r) {
    if (r.verdict == RomVerdict::Unreadable) return "Not a TOS image";
    const std::string country = r.known ? r.known->country : tosCountryName(r.tos.country);
    char text[64];
    if (r.tos.emuTos) std::snprintf(text, sizeof text, "EmuTOS %d KB ", int(r.tos.size >> 10));
    else std::snprintf(text, sizeof text, "TOS %x.%02x ", r.tos.ver >> 8, r.tos.ver & 0xFF);
    return text + country;
}

std::string romMachines(const TosInfo& t) {
    static constexpr struct { MachineType type; const char* name; } kModels[] = {
        {MachineType::St, "ST"}, {MachineType::MegaSt, "Mega ST"}, {MachineType::Ste, "STE"},
        {MachineType::MegaSte, "Mega STE"}, {MachineType::Tt, "TT030"}, {MachineType::Falcon, "Falcon030"}};
    std::string out;
    std::size_t n = 0;
    for (const auto& m : kModels) n += tosRunsMachine(t, m.type);
    if (n == std::size(kModels)) return "every model";
    for (const auto& m : kModels)
        if (tosRunsMachine(t, m.type)) out += (out.empty() ? "" : ", ") + std::string(m.name);
    return out.empty() ? "-" : out;
}
std::vector<MachineType> machinesForTos(const TosInfo& t) {
    std::vector<MachineType> out;
    for (MachineType m : {MachineType::St, MachineType::Ste, MachineType::MegaSte, MachineType::Tt, MachineType::Falcon})
        if (tosRunsMachine(t, m)) out.push_back(m);
    return out;
}

RomInstall planRomInstall(const RomImage& dropped, const std::vector<RomImage>& present, const std::string& userRomsDir) {
    namespace fs = std::filesystem;
    RomInstall plan;
    if (dropped.verdict == RomVerdict::Unreadable) { plan.why = "This file is not a TOS image."; return plan; }
    if (dropped.verdict == RomVerdict::WrongSize) {
        plan.why = "This TOS image is damaged: it should be " + std::to_string(expectedTosSize(dropped.tos.ver)) +
                   " bytes long, the file has " + std::to_string(dropped.tos.size) + ".";
        return plan;
    }
    plan.ok = true;
    for (const RomImage& r : present)
        if (r.crc == dropped.crc && r.tos.size == dropped.tos.size && r.verdict != RomVerdict::Unreadable) {
            plan.target = r.path;
            return plan;
        }
    std::string stem = fs::path(dropped.name).stem().string();
    if (stem.empty()) stem = "tos";
    const fs::path dir(userRomsDir);
    std::error_code ec;
    for (int n = 1; n < 1000; ++n) {
        const fs::path candidate = dir / (stem + (n == 1 ? std::string() : "-" + std::to_string(n)) + ".img");
        if (!fs::exists(candidate, ec)) { plan.copy = true; plan.target = candidate.string(); return plan; }
        // Le nom est pris : par la même image (déjà rangée), ou par une autre.
        const RomImage there = inspectRom(candidate.string());
        if (there.crc == dropped.crc && there.tos.size == dropped.tos.size) { plan.target = candidate.string(); return plan; }
    }
    plan.ok = false;
    plan.why = "No free name for this image in " + userRomsDir + ".";
    return plan;
}

}  // namespace neost
