// =============================================================================
//  MediaPages.cpp — cf. MediaPages.hpp.
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "gui/MediaPages.hpp"
#include "gui/App.hpp"
#include "gui/StateSlots.hpp"
#include "util/MediaTitle.hpp"
#include "gui/ConfigWindow.hpp"
#include "core/Machine.hpp"
#include "core/TosChoice.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <future>
#include <memory>
#include <optional>
#include <unordered_set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "imgui.h"

#include "gui/Theme.hpp"
#include "gui/UiCommon.hpp"
#include "io/MediaScan.hpp"
#include "util/ArchiveDisks.hpp"
#include "util/RomProbe.hpp"
#include "util/Crc32.hpp"

namespace fs = std::filesystem;

// Champs de saisie LIBRE des pages Disque dur (chemin tapé à la main). Ils vivaient
// dans main.cpp, présentés comme « globaux pour que le sous-menu Profils les
// resynchronise » — mais ils y étaient dans un namespace ANONYME, donc à liaison
// interne, et plus personne ne les touchait ailleurs. Ils suivent donc leurs pages.
char g_gdBuf[512] = {0}, g_hdBuf[512] = {0};

namespace {

std::string floppySearchKey(std::string text) {
    for (char& ch : text) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return text;
}

// Constatations par image, pas de réglage implicite. Sources et périmètre des
// essais dans CASE_STUDIES.md et CLOSURE_CHANTIER.md.
constexpr FloppyCompatibility floppyProfiles[] = {
    {"a_037.st", 737280, 0x5717580c, "Operation Wolf (Automation 37, LGD image)",
     {}, 0, -1, 0, "Operation Wolf stalls at the Ocean logo. The loader requests tracks 80–82, "
                   "which this 80-track disk image does not contain.",
     0, 0, {}, nullptr, nullptr, 0, -1, nullptr, ""},
    {"a_069_2.st", 819200, 0xac67b8a2, "Barbarian II (Palace, Automation 69 Part 2)",
     MachineType::Ste, 0x0162, 3, 0, "Selecting Barbarian II returns to the desktop on STE with TOS 1.62 UK.",
     0, 0, MachineType::St, "1m", "tos104uk.img", 0x0104, 3, "ST, TOS 1.04 UK, 1 MB RAM",
     "Press 1 in the Automation menu. Level 1 appeared about 35 seconds after selection."},
    {"a_483_a.st", 829440, 0x745ebf88, "The Secret of Monkey Island (Automation 483A)",
     MachineType::Ste, 0x0162, 3, 0, "This edition's loader freezes on STE with TOS 1.62 UK.",
     0x00fefffe, 0x00e09608,
     MachineType::St, "1m", "tos104uk.img", 0x0104, 3, "ST, TOS 1.04 UK, 1 MB RAM",
     "Reached the game's protection screen."},
    {"new zealand story.st", 737280, 0x8a2ec06e, "The New Zealand Story (D-Bug/Vapour)",
     {}, 0, -1, 4u << 20, "This edition crashes while unpacking with 1 or 2 MB of RAM.",
     0, 0, {}, "4m", nullptr, 0, -1, "4 MB RAM", "Reached level 1."},
    {"closure.msa", 298538, 0xc4e5ad0, "Closure (Sync)",
     {}, 0, -1, 1u << 20, "The demo refuses to start with 512 KB of RAM.",
     0, 0, {}, "1m", nullptr, 0, -1, "At least 1 MB RAM", "The demo starts."},
    // Nom de la disquette dans les paquets (packaging/stage_free_data.sh). Constat du 2026-12-19,
    // EmuTOS 192 Ko UK sur ST : 512 Ko ramènent au bureau, 1 Mo montre l'écran titre (1 500 trames).
    {"neost_megademo.st", 737280, 0x74f4d74b, "NeoST Megademo (NeoST)",
     {}, 0, -1, 1u << 20, "The demo returns to the desktop with 512 KB of RAM.",
     0, 0, {}, "1m", nullptr, 0, -1, "At least 1 MB RAM", "The demo starts."},
    {"nocooper.msa", 791623, 0x2ffd7a5c, "No Cooper (1984)",
     MachineType::MegaSt, 0, -1, 0, "The demo freezes after the intro on Mega ST.",
     0, 0, MachineType::St, "1m", "tos102uk.img", 0x0102, 3,
     "ST, TOS 1.02 UK, 1 MB RAM", "The demo continues past the intro."},
    {"stardust (1994)(daze marketing ltd.)(disk 1 of 3)[cr hardcore][t].st",
     839680, 0xeb96b35c, "Stardust (Hardcore, disk 1)",
     MachineType::St, 0, -1, 0, "This edition uses STE sound hardware and freezes on ST.",
     0, 0, MachineType::Ste, "1m", "tos162fr.img", 0x0162, 2,
     "STE, TOS 1.62 FR, 1 MB RAM", "Reached the intro and presentation screen."},
    {"blood money (1989)(psygnosis)[cr delight][m superior][t].st",
     737280, 0x2febf862, "Blood Money (Delight/Superior)",
     {}, 0, -1, 1u << 20, "This edition stays on a black screen after the intro with 512 KB of RAM.",
     0, 0, {}, "1m", nullptr, 0, -1, "1 MB RAM", "Reached gameplay."},
    {"cubase_lite.st", 737280, 0x873ddef8, "Cubase Lite (Steinberg)",
     {}, 0, -1, 0, "MROS fails under EmuTOS. In color, Cubase asks you to choose a screen driver.",
     0, 0, MachineType::MegaSt, "1m", "tos104fr.img", 0x0104, 2,
     "Mega ST, TOS 1.04 FR, 1 MB RAM, monochrome", "Reached the Arrange window.", true, true},
    {"bolo (1987)(application systems heidelberg)(en-de)[m emt].st",
     746496, 0x5f1b975f, "Bolo (EMT edition)",
     {}, 0, -1, 0, "Use a monochrome monitor for the game's original high-resolution graphics.",
     0, 0, {}, nullptr, nullptr, 0, -1, "ST High (640 x 400)", "", false, true}
};

// Le catalogue sépare les titres par « , ». Utiliser les séparateurs autour de
// la correspondance garde aussi une recherche qui contient elle-même une virgule.
std::string matchingFloppyGames(const std::string& games, const std::string& query) {
    const std::string key = floppySearchKey(games);
    std::string matches;
    for (std::size_t next = 0;;) {
        const auto hit = key.find(query, next);
        if (hit == std::string::npos) break;
        const auto before = hit == 0 ? std::string::npos : games.rfind(", ", hit - 1);
        const auto start = before == std::string::npos ? 0 : before + 2;
        const auto end = games.find(", ", hit + query.size());
        if (!matches.empty()) matches += ", ";
        matches.append(games, start, end == std::string::npos ? end : end - start);
        if (end == std::string::npos) break;
        next = end + 2;
    }
    return matches;
}

}  // namespace

const FloppyCompatibility* findFloppyCompatibility(const std::string& path) {
    const std::string filename = floppySearchKey(fs::path(path).filename().string());
    for (const auto& profile : floppyProfiles) {
        if (filename != profile.filename) continue;
        std::error_code ec;
        if (fs::file_size(path, ec) != profile.size || ec) continue;
        std::vector<uint8_t> bytes(profile.size);
        std::ifstream file(fs::path(path), std::ios::binary);
        if (file.read(reinterpret_cast<char*>(bytes.data()), bytes.size())
            && neost::crc32(bytes.data(), bytes.size()) == profile.crc) return &profile;
    }
    return nullptr;
}

bool floppyProfileAffected(const FloppyCompatibility& profile, const Machine& machine) {
    const auto& rom = machine.bus.rom;
    return (!profile.problemMachine || machine.machineType() == *profile.problemMachine)
        && (!profile.problemTos || machine.bus.tosVersion == profile.problemTos)
        && (profile.problemCountry < 0 ||
            (rom.size() >= 30 && ((unsigned(rom[28]) << 8 | rom[29]) >> 1) == unsigned(profile.problemCountry)))
        && (!profile.minimumRam || machine.bus.ram.size() < profile.minimumRam)
        && ((!profile.problemEmuTos && !profile.testedMono)
            || (profile.problemEmuTos && tosHeaderIsEmuTos(rom.data(), rom.size()))
            || (profile.testedMono && machine.mfp.colorMonitor()));
}

std::string floppyProfileRom(const FloppyCompatibility& profile, const std::string& romsDir) {
    if (!profile.testedRomFile) return {};
    const auto path = (fs::path(romsDir) / profile.testedRomFile).string();
    neost::TosInfo info;
    if (!neost::readTosInfo(path, info) || info.ver != profile.testedTos
        || info.country != profile.testedCountry || info.emuTos || info.ntsc
        || !romLoadable(path, *profile.testedMachine)) return {};
    return path;
}

bool drawFloppyCompatibility(const FloppyCompatibility& profile, const std::string& romsDir,
                             bool allowRestart) {
    ImGui::TextWrapped("%s", profile.title);
    ImGui::TextWrapped("%s", profile.symptom);
    if (!profile.testedDescription) return false;
    if (*profile.verifiedUntil) {
        ImGui::TextWrapped("Tested with %s. %s", profile.testedDescription, profile.verifiedUntil);
    } else {
        ImGui::TextWrapped("Recommended display mode: %s.", profile.testedDescription);
    }
    if (!allowRestart) return false;
    if (profile.testedRomFile && floppyProfileRom(profile, romsDir).empty()) {
        ImGui::TextWrapped("Add %s to the ROMs folder to use this profile.", profile.testedRomFile);
        return false;
    }
    const char* restart = *profile.verifiedUntil ? "Restart with tested profile" : "Restart in monochrome";
    return ImGui::Button(restart);
}

namespace {

enum class LibraryMedia { All, Floppy, HardDisk, Gemdos, Cartridge, Cd, Archive };
constexpr const char* libraryMediaNames[] = {
    "All media", "Floppy", "Hard disk", "GEMDOS", "Cartridge", "CD-ROM", "Archive"
};

bool hardDiskImageExtension(std::string_view ext) {
    return ext == ".img" || ext == ".hd" || ext == ".acsi" || ext == ".vhd" ||
           ext == ".raw" || ext == ".scsi" || ext == ".ide";
}

bool cdImageExtension(std::string_view ext) {
    return ext == ".iso" || ext == ".cue";
}

bool cartridgeExtension(std::string_view ext) {
    return ext == ".bin" || ext == ".img" || ext == ".rom" || ext == ".stc";
}

std::string libraryPath(const std::string& path) {
    if (path.empty()) return {};
    std::error_code ec;
    const auto absolute = fs::absolute(path, ec);
    return (ec ? fs::path(path) : absolute).lexically_normal().string();
}

struct LibraryDrive {
    LibraryMedia media;
    std::string name, mounted;
    std::string* mount = nullptr;
    bool* eject = nullptr;
    CdRequest* cd = nullptr;
    int connect = -2;
    bool locked = false;
    int floppy = -1;
};

bool libraryMountMatches(const LibraryDrive& drive, const std::string& path, const std::string& alias = {}) {
    if (drive.mounted.empty()) return false;
    if (path == drive.mounted || alias == drive.mounted) return true;
    // Un chemin de dossier peut passer par un alias (/var et /private/var sur macOS).
    // Réserver la comparaison de fichiers aux noms identiques parmi les lignes visibles.
    return drive.floppy >= 0 && fs::path(path).filename() == fs::path(drive.mounted).filename()
        && Fdc::sameHostFile(path, drive.mounted);
}

std::vector<LibraryDrive> libraryDrives(ConfigUi& ui) {
    using Media = LibraryMedia;
    auto& m = *ui.machine;
    const auto type = m.machineType();
    auto& scsi = m.bus.ttScsi;
    std::vector<LibraryDrive> drives = {
        {Media::Floppy, "A:", m.fdc.mountedPath(0), &ui.reqMountA, &ui.reqEjectA, nullptr, -2, false, 0},
        {Media::Floppy, "B:", m.fdc.mountedPath(1), &ui.reqMountB, &ui.reqEjectB, nullptr, -2, false, 1},
        {Media::Gemdos, "GEMDOS", m.gemdos.active() ? ui.curGemdos : "", &ui.reqMountGemdos, &ui.reqEjectGemdos},
        {Media::Cartridge, "Cartridge", m.bus.mountedCartPath(), &ui.reqMountCart, &ui.reqEjectCart}
    };
    if (type == MachineType::Falcon) {
        for (int unit = 0; unit < 2; ++unit) {
            const char* label = unit ? "IDE slave" : "IDE master";
            if (!m.ide.isCdRom(unit))
                drives.push_back({Media::HardDisk, label, m.ide.mountedPath(unit),
                                  &ui.reqMountIde[unit], &ui.reqEjectIde[unit]});
            auto& cd = ui.reqIdeCd[unit];
            if (m.ide.isCdRom(unit))
                drives.push_back({Media::Cd, label, m.ide.cdRom(unit).path(),
                                  &cd.insert, &cd.eject, &cd, -2, m.ide.cdRom(unit).removalPrevented()});
            else if (!m.ide.present(unit))
                drives.push_back({Media::Cd, label, "", &cd.insert, &cd.eject, &cd, unit});
        }
    }
    if (type == MachineType::Tt || machineHasDmaScsi(type)) {
        auto& cd = ui.reqScsiCd;
        for (int id = 0; id < TtScsi::kInitiatorId; ++id) {
            const auto label = "SCSI " + std::to_string(id);
            if (id == scsi.cdRomId()) {
                drives.push_back({Media::Cd, label, scsi.cdRom().path(), &cd.insert, &cd.eject,
                                  &cd, -2, scsi.cdRom().removalPrevented()});
                continue;
            }
            drives.push_back({Media::HardDisk, label, scsi.mountedPath(id),
                              id ? &ui.reqMountScsiIds[id] : &ui.reqMountScsi,
                              id ? &ui.reqEjectScsiIds[id] : &ui.reqEjectScsi});
            if (scsi.cdRomId() < 0 && scsi.mountedPath(id).empty())
                drives.push_back({Media::Cd, label, "", &cd.insert, &cd.eject, &cd, id});
        }
    }
    if (type != MachineType::Falcon)
        drives.push_back({Media::HardDisk, "ACSI 0", m.fdc.acsiMountedPath(0), &ui.reqMountAcsi, &ui.reqEjectAcsi});
    for (auto& drive : drives) drive.mounted = libraryPath(drive.mounted);
    return drives;
}

struct LibraryEntry {
    std::string path, rel, key;
    std::optional<neost::CompDiskInfo> compilation;
    LibraryMedia media;
    const FloppyCompatibility* compatibility;
    std::string mountedAlias;
    neost::MediaTitle title;
    std::string titleKey;
};

using LibraryDirs = std::array<std::string, 5>;

// Le scan et les empreintes des images tournent hors de la boucle qui produit le son.
// Les chemins et le catalogue sont propres au travailleur. Les résultats portent
// leurs libellés, pour que le prochain scan puisse démarrer pendant leur affichage.
std::vector<LibraryEntry> scanLibrary(const LibraryDirs& dirs, const std::string& mountedGemdos,
                                      const std::shared_ptr<neost::CompDiskCatalog>& catalog) {
    using Media = LibraryMedia;
    using Entry = LibraryEntry;
    const auto& [disksDir, hdDir, cartsDir, gemdosDir, archiveCache] = dirs;
    const fs::path base(disksDir);
    const fs::path gemdos(libraryPath(mountedGemdos));
    const auto gemdosCache = (fs::path(archiveCache) / "gemdos").string();
    std::error_code ec;
    std::vector<Entry> cache;
    auto add = [&](const std::string& path, std::string rel, Media media,
                   const neost::CompDiskInfo* info = nullptr) {
        std::string key = floppySearchKey(rel);
        std::string alias;
        if ((media == Media::Gemdos || media == Media::Archive) && neost::archive::isZipArchiveName(path) &&
            gemdos.filename() == "drive" &&
            gemdos.parent_path().parent_path().parent_path().filename() == fs::path(path).filename()) {
            const auto cached = neost::archive::cachedUnpackDir(path, gemdosCache);
            if (!cached.empty()) alias = libraryPath((fs::path(cached) / "drive").string());
        }
        cache.push_back({libraryPath(path), std::move(rel), std::move(key),
                         info ? std::optional(*info) : std::nullopt, media,
                         media == Media::Floppy ? findFloppyCompatibility(path) : nullptr,
                         std::move(alias), {}, {}});
        Entry& e = cache.back();
        const std::size_t cut = e.rel.find_last_of('/', e.rel.size() > 1 ? e.rel.size() - 2 : 0);
        e.title = neost::mediaTitle(cut == std::string::npos ? e.rel : e.rel.substr(cut + 1));
        if (cut != std::string::npos) e.title.rest += (e.title.rest.empty() ? "" : "   ") + e.rel.substr(0, cut);
        e.titleKey = floppySearchKey(e.title.title + " " + e.title.rest);
    };
    // Itération manuelle : le range-for lancerait filesystem_error sur un
    // sous-dossier/symlink illisible.
    fs::recursive_directory_iterator dit(base, fs::directory_options::skip_permission_denied, ec), dend;
    while (!ec && dit != dend) {
        const fs::directory_entry& e = *dit;
        std::error_code ec2;
        if (e.is_regular_file(ec2) && !neost::archive::isMacMetadata(e.path().lexically_relative(base))) {
            const auto ext = floppySearchKey(e.path().extension().string());
            const auto path = e.path().string();
            const auto rel = e.path().lexically_relative(base).generic_string();
            if (neost::romprobe::isFloppyImageExtension(ext)) {
                add(path, rel, Media::Floppy, catalog ? catalog->find(path) : nullptr);
            } else if (cdImageExtension(ext)) {
                add(path, rel, Media::Cd);
            } else if (!archiveCache.empty() && neost::archive::isFloppyArchiveName(path)) {
                const auto dir = neost::archive::cachedUnpackDir(path, archiveCache);
                const auto disks = neost::archive::unpackedFloppies(dir);
                const auto* archiveInfo = catalog ? catalog->find(ext == ".gz" ? e.path().stem().string() : path)
                                                  : nullptr;
                add(path, rel, Media::Archive, archiveInfo);
                for (const auto& d : disks) {
                    const auto* info = catalog ? catalog->find(d) : nullptr;
                    if (!info && disks.size() == 1) info = archiveInfo;
                    add(d, rel + " > " + fs::path(d).lexically_relative(dir).generic_string(), Media::Floppy, info);
                }
            }
        }
        dit.increment(ec);
    }
    ec.clear();
    if (!gemdosDir.empty() && fs::is_directory(gemdosDir, ec))
        add(gemdosDir, "gemdos/", Media::Gemdos);
    ec.clear();
    const fs::path hd(hdDir);
    // Un sous-dossier de hd/ est un volume GEMDOS. Ses fichiers restent dans ce volume.
    for (fs::directory_iterator it(hd, fs::directory_options::skip_permission_denied, ec), end;
         !ec && it != end; it.increment(ec)) {
        const auto& entry = *it;
        std::error_code entryError;
        const auto path = entry.path().string();
        const auto name = entry.path().filename().string();
        if (entry.is_directory(entryError)) {
            if (!name.empty() && name.front() != '.') add(path, name + "/", Media::Gemdos);
        } else if (entry.is_regular_file(entryError) && !neost::archive::isMacMetadata(entry.path().filename())) {
            const auto ext = floppySearchKey(entry.path().extension().string());
            if (neost::archive::isZipArchiveName(path)) add(path, name, Media::Gemdos);
            else if (hardDiskImageExtension(ext)) add(path, name, Media::HardDisk);
            else if (cdImageExtension(ext)) add(path, name, Media::Cd);
        }
    }
    ec.clear();
    const fs::path carts(cartsDir);
    for (fs::recursive_directory_iterator it(carts, fs::directory_options::skip_permission_denied, ec), end;
         !ec && it != end; it.increment(ec)) {
        std::error_code entryError;
        const auto rel = it->path().lexically_relative(carts);
        if (it->is_regular_file(entryError) && !neost::archive::isMacMetadata(rel) &&
            cartridgeExtension(floppySearchKey(it->path().extension().string())))
            add(it->path().string(), rel.generic_string(), Media::Cartridge);
    }
    return cache;
}

}  // namespace

// La cadence vient de l'en-tête. Le nom du fichier peut être quelconque.
std::optional<GameSetup> gameSetup(const std::string& path) {
    neost::TosInfo t;
    if (!neost::romprobe::looksLikeTosRom(path) || !neost::readTosInfo(path, t)) return {};
    const bool st = t.emuTos ? t.size == 192 * 1024 : t.ver == 0x0104;
    const bool large = !t.emuTos && t.ver == 0x0206;
    if (!st && !large && !(t.emuTos ? t.size == 256 * 1024 : t.ver == 0x0162)) return {};
    const auto model = st ? MachineType::St : MachineType::Ste;
    if (!neost::tosRunsMachine(t, model) || !romLoadable(path, model)) return {};
    std::string label = st ? "ST / 1 MB" : large ? "STE / 4 MB" : "STE / 1 MB";
    label += t.ntsc ? " / NTSC / " : " / PAL / ";
    label += t.emuTos ? "EmuTOS" : st ? "TOS 1.04" : large ? "TOS 2.06" : "TOS 1.62";
    return GameSetup{model, large ? "4m" : "1m", label};
}

void drawDiskLibraryPage(App& A, ConfigUi& ui, const std::string& archiveCache, std::string_view status) {
    using Media = LibraryMedia;
    const auto& disksDir = ui.disksDir;
    const auto* catalog = ui.compDisks;
    const auto drives = libraryDrives(ui);
    static std::string helpDisk, rememberRom;
    static std::vector<std::pair<std::string, std::string>> choices;
    bool help = false;
    auto assist = [&](const std::string& disk) { helpDisk = disk; help = true; };

    if (ImGui::CollapsingHeader("Mounted media", ImGuiTreeNodeFlags_DefaultOpen)) {
        bool any = false;
        for (const auto& drive : drives) {
            if (drive.mounted.empty()) continue;
            any = true;
            ImGui::PushID(drive.eject);
            ImGui::BeginDisabled(drive.locked);
            if (IconButton(ICON_FA_EJECT, "Eject")) *drive.eject = true;
            ImGui::EndDisabled();
            if (drive.locked && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                ImGui::SetTooltip("Disc locked by the Atari");
            ImGui::SameLine();
            if (drive.floppy >= 0) {
                auto& fdc = ui.machine->fdc;
                const bool protectedDisk = fdc.diskWriteProtected(drive.floppy);
                const bool forced = fdc.diskWriteProtectForced(drive.floppy);
                ImGui::BeginDisabled(forced);
                if (ImGui::Button(protectedDisk ? ICON_FA_LOCK "###WriteProtect" : ICON_FA_LOCK_OPEN "###WriteProtect"))
                    fdc.setDiskWriteProtectTab(drive.floppy, !protectedDisk);
                ImGui::EndDisabled();
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                    ImGui::SetTooltip("%s", forced ? "Write protection is required for this disk."
                                                    : (protectedDisk ? "Write-protected. Click to allow writes."
                                                                     : "Writable. Click to write-protect."));
                ImGui::SameLine();
            }
            ImGui::Text("%s  %s", drive.name.c_str(), fs::path(drive.mounted).filename().string().c_str());
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", drive.mounted.c_str());
            ImGui::PopID();
        }
        if (!any) ImGui::TextDisabled("No media mounted");
    }

    using Entry = LibraryEntry;
    static std::string selected;                  // chemin montré dans le volet du bas
    static int sortColumn = 0;
    static bool sortDown = false;
    struct Result {
        std::size_t index;
        std::string games;
        std::size_t count = 1;
        bool child = false;
    };
    static std::unordered_set<std::string> expanded;
    static bool regroup = false;
    static std::vector<Entry> cache;
    static std::vector<Result> results;
    static LibraryDirs scanDirs;
    static std::string scanGemdos;
    static const neost::CompDiskCatalog* sourceCatalog = nullptr;
    static const neost::CompDiskCatalog* pendingCatalog = nullptr;
    static std::shared_ptr<neost::CompDiskCatalog> scanCatalog;
    static std::future<std::vector<Entry>> pending;
    static double nextScan = 0.0;
    static bool hasScanned = false;
    static bool refreshRequested = true;
    static bool resort = false;
    static char search[256] = {};
    static std::string profileDisk;
    static const FloppyCompatibility* selectedProfile = nullptr;
    static int mediaFilter = 0;
    static int collection = 0;
    static std::vector<std::string> favorites, recent;
    constexpr const char* collections[] = {"Collection", "Favorites", "Recent"};
    const std::array dirs = {disksDir, ui.hdDir, ui.cartsDir, ui.gemdosDir, archiveCache};
    const double now = ImGui::GetTime();
    if (sourceCatalog != catalog) {
        sourceCatalog = catalog;
        // find() tient un cache mutable des empreintes. La borne conserve son propre catalogue.
        scanCatalog = catalog ? std::make_shared<neost::CompDiskCatalog>(*catalog) : nullptr;
        refreshRequested = true;
    }

    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 8);
    bool filterChanged = ImGui::Combo("##MediaType", &mediaFilter, libraryMediaNames, IM_ARRAYSIZE(libraryMediaNames));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 8);
    filterChanged |= ImGui::Combo("##Collection", &collection, collections, IM_ARRAYSIZE(collections));
    ImGui::SameLine();
    if (ImGui::Button("Refresh")) refreshRequested = true;

    const auto& style = ImGui::GetStyle();
    const float clearWidth = ImGui::CalcTextSize("Clear").x + 2 * style.FramePadding.x;
    ImGui::SetNextItemWidth(std::max(1.0f, ImGui::GetContentRegionAvail().x - clearWidth - style.ItemSpacing.x));
    bool searchChanged = ImGui::InputTextWithHint("##DiskLibrarySearch", "Search titles, compilations or files",
                                                 search, sizeof search, ImGuiInputTextFlags_EscapeClearsAll);
    ImGui::SameLine();
    ImGui::BeginDisabled(search[0] == '\0');
    if (ImGui::Button("Clear")) {
        search[0] = '\0';
        searchChanged = true;
    }
    ImGui::EndDisabled();
    bool refreshed = false;
    if (pending.valid() && pending.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        nextScan = now + 2.0;
        auto scanned = pending.get();
        if (scanDirs == dirs && scanGemdos == ui.curGemdos && pendingCatalog == catalog) {
            cache = std::move(scanned);
            refreshed = true;
            hasScanned = true;
        }
    }
    if (!pending.valid() && (refreshRequested || scanDirs != dirs || scanGemdos != ui.curGemdos || now >= nextScan)) {
        scanDirs = dirs;
        scanGemdos = ui.curGemdos;
        pendingCatalog = catalog;
        pending = std::async(std::launch::async, scanLibrary, scanDirs, scanGemdos, scanCatalog);
        refreshRequested = false;
    }
    const bool orderChanged = std::exchange(resort, false);
    if (refreshed || orderChanged) {
        std::stable_sort(cache.begin(), cache.end(),
                         [](const Entry& a, const Entry& b) {
                             if (sortColumn == 1 && a.media != b.media) return sortDown ? b.media < a.media : a.media < b.media;
                             return sortColumn == 0 && sortDown ? b.titleKey < a.titleKey : a.titleKey < b.titleKey;
                         });
    }

    std::string_view term(search);
    const auto first = term.find_first_not_of(" \t");
    const bool searching = first != std::string_view::npos;
    if (std::exchange(regroup, false) || refreshed || orderChanged || searchChanged || filterChanged || favorites != ui.cfg->libraryFavorites ||
        recent != ui.cfg->libraryRecent) {
        favorites = ui.cfg->libraryFavorites;
        recent = ui.cfg->libraryRecent;
        results.clear();
        const std::string query = searching
            ? floppySearchKey(std::string(term.substr(first, term.find_last_not_of(" \t") - first + 1)))
            : std::string();
        for (std::size_t i = 0; i < cache.size(); ++i) {
            const auto& entry = cache[i];
            if (mediaFilter != 0 && entry.media != static_cast<Media>(mediaFilter) &&
                !(entry.media == Media::Archive && mediaFilter == static_cast<int>(Media::Floppy))) continue;
            if (collection == 1 && std::find(favorites.begin(), favorites.end(), entry.path) == favorites.end()) continue;
            if (collection == 2 && std::find(recent.begin(), recent.end(), entry.path) == recent.end()) continue;
            std::string games;
            if (searching && entry.compilation) games = matchingFloppyGames(entry.compilation->games, query);
            if (searching && games.empty() && entry.key.find(query) == std::string::npos) {
                const auto& info = entry.compilation;
                if (!info || (floppySearchKey(info->name).find(query) == std::string::npos
                           && floppySearchKey(info->team).find(query) == std::string::npos)) continue;
            }
            results.push_back({i, std::move(games)});
        }
        if (!collection && !searching) {
            std::vector<std::string> paths;
            for (const auto& r : results) {
                const auto& e = cache[r.index];
                paths.push_back(!e.compilation && (e.media == Media::Floppy || e.media == Media::Archive)
                                    ? e.path : std::string());
            }
            std::vector<Result> rows;
            for (const auto& group : neost::groupLibraryDisks(paths)) {
                const auto firstDisk = group.front();
                rows.push_back({results[firstDisk].index, {}, group.size()});
                if (group.size() > 1 && expanded.count(paths[firstDisk]))
                    for (auto i : group)
                        if (i != firstDisk) rows.push_back({results[i].index, {}, 1, true});
            }
            results.swap(rows);
        }
        if (collection == 2) {
            std::sort(results.begin(), results.end(), [&](const Result& a, const Result& b) {
                return std::find(recent.begin(), recent.end(), cache[a.index].path) <
                       std::find(recent.begin(), recent.end(), cache[b.index].path);
            });
        } else if (searching) {
            // Les titres de jeux passent devant les correspondances de noms de
            // fichiers. Chaque groupe conserve l'ordre des chemins.
            std::stable_partition(results.begin(), results.end(), [](const Result& r) { return !r.games.empty(); });
        }
    }
    if (!hasScanned && pending.valid())
        ImGui::TextDisabled("Scanning media…");
    else if (results.empty())
        ImGui::TextDisabled("%s", search[0] ? "No matching media." : "No media in this view.");

    bool openProfile = false;
    auto drawImage = [&](const Result& result) {
        const auto& en = cache[result.index];
        const Media physical = en.media == Media::Archive ? Media::Floppy : en.media;
        const bool hasAdvice = en.compatibility && floppyProfileAffected(*en.compatibility, *ui.machine);
        auto showAdvice = [&] {
            profileDisk = en.path;
            selectedProfile = en.compatibility;
            openProfile = true;
        };
        const LibraryDrive* mounted = nullptr;
        const LibraryDrive* preferred = nullptr;
        const auto ext = floppySearchKey(fs::path(en.path).extension().string());
        for (const auto& drive : drives) {
            if ((drive.media == physical || (en.media == Media::Archive && drive.media == Media::Gemdos))
                && libraryMountMatches(drive, en.path, en.mountedAlias))
                mounted = &drive;
            if (drive.media != physical) continue;
            if (physical == Media::Cd && drive.locked) continue;
            if (!preferred) preferred = &drive;
            if (physical == Media::Cd && drive.connect == -2 && preferred->connect != -2)
                preferred = &drive;
            if (physical == Media::HardDisk &&
                ((ext == ".scsi" && drive.name == "SCSI 0") || (ext == ".acsi" && drive.name == "ACSI 0")))
                preferred = &drive;
        }
        const bool alreadyInA = mounted && mounted->mount == &ui.reqMountA;
        const bool quickMount = preferred && (!mounted || alreadyInA);
        auto submit = [&](const LibraryDrive& drive) {
            *drive.mount = en.path;
            if (drive.cd) drive.cd->drive = drive.connect;
        };
        auto launch = [&] {
            if (!quickMount) return;
            if (hasAdvice && !ui.cfg->libraryBootRom.count(en.path)) {
                showAdvice();
                return;
            }
            submit(*preferred);
            ui.reqBootLibraryFloppy = physical == Media::Floppy;
        };

        // Le titre d'abord ; éditeur, version et dossier ensuite, en gris : eux se coupent quand la colonne est étroite.
        std::string label = en.title.title;
        const std::string& folder = en.title.rest;
        if (const auto& info = en.compilation) {
            if (searching) label = info->name + "  |  " + label;
            else           label += "  |  " + info->name;
            if (!result.games.empty()) label = result.games + "  |  " + label;
        }
        const bool favorite = std::find(favorites.begin(), favorites.end(), en.path) != favorites.end();
        ImGui::PushID(en.path.c_str());
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        if (result.count > 1) {
            const bool open = expanded.count(en.path) != 0;
            const auto button = std::string(open ? "- " : "+ ") + std::to_string(result.count) + " disks";
            if (ImGui::Button(button.c_str())) {
                if (open) expanded.erase(en.path);
                else expanded.insert(en.path);
                regroup = true;
            }
            ImGui::SameLine();
        } else if (result.child) {
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetFrameHeight());
        }
        // Keep the ID independent of the filename, which can contain ImGui label tokens.
        const ImVec2 rowStart = ImGui::GetCursorScreenPos();
        if (ImGui::Selectable("##Name", en.path == selected, ImGuiSelectableFlags_AllowDoubleClick,
                              ImVec2(0, ImGui::GetFrameHeight()))) {
            selected = en.path;
            if (ImGui::IsMouseDoubleClicked(0)) launch();
        }
        const auto rowEnd = ImGui::GetItemRectMax();
        const bool nameHovered = ImGui::IsItemHovered();
        ImGui::GetWindowDrawList()->PushClipRect(rowStart, rowEnd, true);
        ImGui::GetWindowDrawList()->AddText(ImVec2(rowStart.x, rowStart.y + style.FramePadding.y),
                                           (mounted ? ImGui::GetColorU32(theme::palette().accent) : ImGui::GetColorU32(ImGuiCol_Text)), label.c_str());
        if (!folder.empty())
            ImGui::GetWindowDrawList()->AddText(
                ImVec2(rowStart.x + ImGui::CalcTextSize(label.c_str()).x + ImGui::GetFontSize() * 0.8f, rowStart.y + style.FramePadding.y),
                ImGui::GetColorU32(ImGuiCol_TextDisabled), folder.c_str());
        ImGui::GetWindowDrawList()->PopClipRect();
        if (ImGui::BeginPopupContextItem("Media actions")) {
            for (const auto& drive : drives) {
                if (drive.media != physical) continue;
                ImGui::PushID(drive.name.c_str());
                std::string action = drive.name;
                if (physical == Media::Floppy) action = "Insert floppy in " + action;
                else if (physical == Media::Cd) action = (drive.connect == -2 ? "Insert in " : "Connect and insert in ") + action;
                if (ImGui::MenuItem(action.c_str(), nullptr, false, !mounted && !drive.locked)) {
                    submit(drive);
                    ui.reqLibraryFloppyOnly = en.media == Media::Archive;
                }
                ImGui::PopID();
            }
            if (physical == Media::Floppy && ImGui::MenuItem("This game won't start")) assist(en.path);
            if (hasAdvice && ImGui::MenuItem("Compatibility")) showAdvice();
            if (ImGui::MenuItem(favorite ? "Remove from favorites" : "Add to favorites"))
                ui.reqToggleLibraryFavorite = en.path;
            ImGui::EndPopup();
        } else if (nameHovered && ImGui::BeginTooltip()) {
            ImGui::PushTextWrapPos(ImGui::GetFontSize() * 36.0f);
            ImGui::TextUnformatted(en.rel.c_str());
            if (const auto& info = en.compilation) {
                ImGui::TextUnformatted(info->name.c_str());
                if (!info->games.empty()) ImGui::TextUnformatted(info->games.c_str());
            }
            ImGui::PopTextWrapPos();
            ImGui::EndTooltip();
        }

        ImGui::TableNextColumn();
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(libraryMediaNames[static_cast<int>(en.media)]);
        ImGui::TableNextColumn();
        if (mounted && !alreadyInA) {
            ImGui::AlignTextToFramePadding();
            ImGui::TextDisabled("%s", mounted->name.c_str());
        } else {
            const char* action = physical == Media::Floppy ? (alreadyInA ? "Boot A:" : "Boot")
                               : physical == Media::Cartridge ? "Plug in"
                               : physical == Media::Cd ? "Insert" : "Mount";
            ImGui::BeginDisabled(!quickMount);
            if (ImGui::Button(action)) launch();
            ImGui::EndDisabled();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
                if (!preferred && physical == Media::Cd)
                    ImGui::SetTooltip("A Falcon or TT with an available CD-ROM drive is required");
                else if (preferred)
                    ImGui::SetTooltip("%s", preferred->name.c_str());
            }
        }

        ImGui::TableNextColumn();
        if (!favorite) ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        if (IconButton(ICON_FA_STAR, favorite ? "Remove from favorites" : "Add to favorites"))
            ui.reqToggleLibraryFavorite = en.path;
        if (!favorite) ImGui::PopStyleColor();
        ImGui::PopID();
    };

    const Entry* detail = nullptr;
    if (!selected.empty()) {
        const auto visible = std::find_if(results.begin(), results.end(),
                                          [&](const Result& r) { return cache[r.index].path == selected; });
        if (visible != results.end()) detail = &cache[visible->index];
    }
    const float detailH = detail ? ImGui::GetFontSize() * 9.0f + ImGui::GetStyle().ItemSpacing.y * 2 : 0.0f;
    const float footer = -(status.empty() ? 0.0f : ImGui::GetTextLineHeightWithSpacing()) - detailH;
    if (ImGui::BeginTable("Library media", 4, ImGuiTableFlags_ScrollY | ImGuiTableFlags_Resizable | ImGuiTableFlags_Sortable |
                         ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV, ImVec2(0, footer))) {
        ImGui::TableSetupColumn("Title", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Medium", ImGuiTableColumnFlags_WidthFixed, ImGui::GetFontSize() * 4.6f);
        ImGui::TableSetupColumn("##drive", ImGuiTableColumnFlags_NoSort | ImGuiTableColumnFlags_WidthFixed, ImGui::CalcTextSize("Boot A:").x + ImGui::GetStyle().FramePadding.x * 2);
        ImGui::TableSetupColumn("##favorite", ImGuiTableColumnFlags_NoSort | ImGuiTableColumnFlags_WidthFixed, ImGui::GetFontSize() * 2.2f);
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableHeadersRow();
        if (searchChanged || filterChanged) ImGui::SetScrollY(0);
        if (ImGuiTableSortSpecs* specs = ImGui::TableGetSortSpecs(); specs && specs->SpecsDirty && specs->SpecsCount > 0) {
            const int column = specs->Specs[0].ColumnIndex;
            const bool down = specs->Specs[0].SortDirection == ImGuiSortDirection_Descending;
            if (column != sortColumn || down != sortDown) { sortColumn = column; sortDown = down; resort = true; }
            specs->SpecsDirty = false;
        }
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(results.size()));
        while (clipper.Step()) {
            for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i)
                drawImage(results[i]);
        }
        ImGui::EndTable();
    }
    if (detail) {
        const float em = ImGui::GetFontSize(), boxH = em * 9.0f, boxW = boxH * 1.45f;
        const ImVec2 at = ImGui::GetCursorScreenPos();
        ImDrawList* draw = ImGui::GetWindowDrawList();
        draw->AddRectFilled(at, ImVec2(at.x + boxW, at.y + boxH), ImGui::GetColorU32(ImGuiCol_FrameBg), 4.0f);
        ImTextureID tex{};
        int w = 0, h = 0;
        if (mediaPicture(A, detail->path, tex, w, h) && w > 0 && h > 0) {
            const float k = std::min(boxW / float(w), boxH / float(h)), dw = float(w) * k, dh = float(h) * k;
            const ImVec2 p(at.x + (boxW - dw) * 0.5f, at.y + (boxH - dh) * 0.5f);
            draw->AddImage(ImTextureRef(tex), p, ImVec2(p.x + dw, p.y + dh));
        } else {
            const char* text = "no picture yet";
            const ImVec2 size = ImGui::CalcTextSize(text);
            draw->AddText(ImVec2(at.x + (boxW - size.x) * 0.5f, at.y + (boxH - size.y) * 0.5f), ImGui::GetColorU32(ImGuiCol_TextDisabled), text);
        }
        ImGui::Dummy(ImVec2(boxW, boxH));
        if (!tex) theme::tooltip("NeoST takes one after a minute of play. You can also set it yourself.");
        ImGui::SameLine();
        if (ImGui::BeginChild("##detail", ImVec2(0, boxH))) {
            ImGui::PushTextWrapPos(0.0f);
            ImGui::TextUnformatted(detail->title.title.c_str());
            theme::dimWrapped("%s", detail->rel.c_str());
            if (const auto& info = detail->compilation) theme::dimWrapped("%s: %s", info->name.c_str(), info->games.c_str());
            ImGui::PopTextWrapPos();
            const bool floppy = detail->media == Media::Floppy || detail->media == Media::Archive;
            const bool inA = floppy && libraryMountMatches(drives.front(), detail->path);
            // Boutons à la suite, repliés quand le volet est étroit.
            const float right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
            bool first = true;
            auto button = [&](const char* label) {
                const float width = ImGui::CalcTextSize(label).x + ImGui::GetStyle().FramePadding.x * 2;
                if (!first && ImGui::GetItemRectMax().x + ImGui::GetStyle().ItemSpacing.x + width < right) ImGui::SameLine();
                first = false;
                return ImGui::SmallButton(label);
            };
            if (floppy) {
                if (button("Start")) ui.reqStartFloppy = detail->path;
                theme::tooltip("Insert in drive A and restart");
                if (button("This game won't start")) assist(detail->path);
                if (button("Insert in A")) { ui.reqMountA = detail->path; ui.reqLibraryFloppyOnly = detail->media == Media::Archive; }
                if (button("Insert in B")) { ui.reqMountB = detail->path; ui.reqLibraryFloppyOnly = detail->media == Media::Archive; }
                ImGui::BeginDisabled(!inA);
                if (button(ICON_FA_CAMERA " Set picture") && writeScreenPng(A, mediaPicturePath(A, detail->path), 400)) forgetMediaPicture();
                ImGui::EndDisabled();
                theme::tooltip(inA ? "Use what the Atari shows now as the picture" : "Available while this disk is in drive A");
            }
        }
        ImGui::EndChild();
    }
    if (!status.empty()) {
        ImGui::TextUnformatted(status.data(), status.data() + status.size());
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%.*s", static_cast<int>(status.size()), status.data());
    }
    if (help) {
        choices.clear();
        rememberRom.clear();
        const bool current = libraryMountMatches(drives.front(), helpDisk)
            || (!drives.front().mounted.empty() && A.diskSource == helpDisk);
        if (current && !A.harnessRun && !A.workstationLock && A.hwValid && ui.machine->mfp.colorMonitor()) {
            const auto rom = A.resolvePath(A.hwRom);
            auto setup = gameSetup(rom);
            if (setup && ui.machine->machineType() == setup->machine && A.hwMem == setup->mem)
                rememberRom = rom;
        }
        std::error_code ec;
        for (fs::directory_iterator it(ui.romsDir, ec), end; !ec && it != end; it.increment(ec)) {
            if (!it->is_regular_file(ec)) continue;
            const auto path = it->path().string();
            if (auto setup = gameSetup(path))
                choices.emplace_back(setup->label + " / " + it->path().filename().string(), path);
        }
        std::sort(choices.begin(), choices.end());
        ImGui::OpenPopup("This game won't start");
    }
    if (ImGui::BeginPopupModal("This game won't start", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::PushTextWrapPos(std::min(ImGui::GetFontSize() * 38, ImGui::GetIO().DisplaySize.x * 0.9f));
        ImGui::TextUnformatted(fs::path(helpDisk).filename().string().c_str());
        ImGui::TextUnformatted("Try a color setup. Restarting changes the active settings and loses unsaved progress.");
        ImGui::TextUnformatted("If it works, return here and remember the setup for this disk.");
        ImGui::PopTextWrapPos();
        const bool inB = libraryMountMatches(drives[1], helpDisk);
        if (inB) ImGui::TextDisabled("Eject this disk from drive B first.");
        if (choices.empty()) ImGui::TextDisabled("No compatible TOS or EmuTOS found in the ROMs folder.");
        ImGui::BeginDisabled(inB);
        if (ImGui::BeginChild("##setups", ImVec2(0, ImGui::GetTextLineHeightWithSpacing() * 8))) {
            for (const auto& [label, path] : choices) {
                if (theme::selectableText(label.c_str())) {     // nom de ROM : peut contenir « ## »
                    ui.reqMountA = helpDisk;
                    ui.reqTryRom = path;
                    ui.reqBootLibraryFloppy = true;
                    ui.reqLibraryFloppyOnly = true;
                    ImGui::CloseCurrentPopup();
                }
            }
        }
        ImGui::EndChild();
        ImGui::EndDisabled();
        const auto saved = ui.cfg->libraryBootRom.find(helpDisk);
        if (saved != ui.cfg->libraryBootRom.end()) {
            ImGui::Text("Saved: %s", fs::path(saved->second).filename().string().c_str());
            if (ImGui::Button("Forget setup")) ui.reqForgetDisk = helpDisk;
        }
        if (!rememberRom.empty()) {
            if (ImGui::Button("Remember current setup")) {
                ui.reqRememberDisk = helpDisk;
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
        }
        if (ImGui::Button("Close")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    if (openProfile) ImGui::OpenPopup("Floppy compatibility");
    if (ImGui::BeginPopupModal("Floppy compatibility", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        if (selectedProfile) {
            const bool inDriveB = profileDisk == drives[1].mounted;
            if (drawFloppyCompatibility(*selectedProfile, ui.romsDir, !inDriveB)) {
                ui.reqFloppyProfile = profileDisk;
                ImGui::CloseCurrentPopup();
            }
            if (inDriveB) ImGui::TextDisabled("Eject this disk from drive B to start it from A.");
            else ImGui::TextDisabled("Restarting changes the active machine settings.");
            ImGui::BeginDisabled(inDriveB);
            if (ImGui::Button("Mount in A only")) {
                ui.reqMountA = profileDisk;
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndDisabled();
            ImGui::SameLine();
        }
        if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}

// Page « Cartouche » : images de carts/ branchées sur le port $FA0000. Un reset
// reste nécessaire pour que le TOS relise le magic de boot.
void drawCartPage(const std::string& cartsDir, const std::string& mounted,
                  std::string& reqMount, bool& reqEject) {
    if (!mounted.empty()) {
        if (IconButton(ICON_FA_EJECT, "Eject")) reqEject = true;
        ImGui::SameLine();
        ImGui::Text("plugged: %s", fs::path(mounted).filename().string().c_str());
    } else {
        ImGui::TextDisabled("(cartridge port empty)");
    }
    ImGui::Separator();
    ImGui::TextDisabled("Images in %s/", cartsDir.c_str());

    std::error_code ec;
    if (fs::is_directory(cartsDir, ec)) {
        const std::string mountedName = mounted.empty() ? "" : fs::path(mounted).filename().string();
        // Itération MANUELLE, comme la page Disquettes : l'error_code passé au constructeur
        // ne couvre QUE la construction — l'incrément du range-for, lui, lève
        // filesystem_error si le dossier devient illisible en cours de parcours (carts/
        // sur une clé USB retirée), et personne ne l'attrape ici → std::terminate.
        fs::directory_iterator it(cartsDir, fs::directory_options::skip_permission_denied, ec), end;
        while (!ec && it != end) {
            const fs::directory_entry& e = *it;
            // is_regular_file() SANS error_code LANCE sur un symlink dont la cible est devenue
            // illisible (clé USB débranchée) : rien ne l'attrape ici → std::terminate.
            std::error_code ec2;
            if (e.is_regular_file(ec2)) {
                std::string ext = e.path().extension().string();
                for (auto& ch : ext) ch = (char)std::tolower((unsigned char)ch);
                if (cartridgeExtension(ext)) {
                    const std::string name = e.path().filename().string();
                    ImGui::PushID(name.c_str());
                    if (name == mountedName) {
                        ImGui::TextDisabled("●");          // branchée
                    } else if (ImGui::SmallButton("Plug in")) {
                        reqMount = e.path().string();
                    }
                    ImGui::SameLine();
                    ImGui::TextUnformatted(name.c_str());
                    ImGui::PopID();
                }
            }
            it.increment(ec);
        }
    } else {
        ImGui::TextDisabled("(carts/ folder not found)");
    }
    ImGui::Separator();
    ImGui::TextDisabled("Plugging in / ejecting restarts the machine to re-detect the cart.");
    ImGui::TextDisabled("Exclusive with the GEMDOS drive: both occupy $FA0000.");
}

// Page « Disques durs » : les deux chemins d'accès (HD GEMDOS = dossier hôte monté en
// C:, image ACSI = disque dur émulé sur la cible 0). Ils demandaient jusqu'ici de TAPER
// un chemin absolu dans un menu ; on liste ici les candidats trouvés sur disque — un
// clic monte, comme pour une disquette — le champ libre restant pour ce qui vit
// ailleurs (le glisser-déposer sur la fenêtre couvre le même besoin).
//
// Convention de rangement, volontairement simple et documentée dans hd/README.md :
//   · un DOSSIER dans hd/ (et le dossier gemdos/ du dépôt) = un lecteur GEMDOS ;
//   · un FICHIER image à plat dans hd/ = une image ACSI.
// Le scan des images ACSI n'est donc PAS récursif : sans ça, les .img rangés DANS un
// lecteur GEMDOS (hd/JEUX/DEMOS/truc.img) seraient proposés comme disques durs.
// Champ de saisie LIBRE d'un chemin, avec VERDICT IMMÉDIAT. Il y avait là deux façons
// de croire l'interface cassée : ce que l'on tape ne va au champ que si la souris n'est
// PAS capturée (main.cpp:854 — sinon les touches partent au clavier ST), et le bouton
// refuse SILENCIEUSEMENT un champ vide ; quant au message d'échec du montage, il
// s'affiche en bas de la fenêtre PRINCIPALE, invisible quand la Configuration est
// détachée dans sa propre fenêtre. On répond donc sur place : le verdict s'affiche sous
// le champ pendant la frappe, et Entrée vaut clic.
//
// Un seul stat() par trame sur une chaîne courte : sans commune mesure avec le scan de
// dossier que cette page met en cache (cf. la note de drawDiskLibraryPage).
static bool pathEntryRow(const char* id, const char* hint, char* buf, std::size_t bufSz,
                         bool wantDir) {
    ImGui::SetNextItemWidth(-70.0f);
    const bool entered = ImGui::InputTextWithHint(id, hint, buf, bufSz,
                                                  ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    char btn[64];
    std::snprintf(btn, sizeof btn, "Mount##%s", id);
    const bool clicked = ImGui::Button(btn);

    // Messages COURTS : le panneau est étroit (nav de gauche + fenêtre parfois
    // détachée), et une phrase complète y était coupée en plein milieu. Le détail
    // part en infobulle, qui, elle, n'est pas contrainte par la largeur.
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", wantDir
            ? "Absolute path to a host folder or ZIP archive\n"
              "Simple folders use C:, or the drive after ACSI partitions.\n"
              "Enter or Mount validates.\n"
              "Tip: folders and ZIP archives in hd/ are listed above.\n"
              "Note: typing only reaches this field when the mouse is NOT captured\n"
              "(middle-click or Ctrl+Alt+G releases it)."
            : "Absolute path to a hard disk image (.img .hd .acsi .vhd .raw)\n"
              "Enter or Mount validates.\n"
              "Tip: an image dropped in hd/ is listed above, no typing needed.");

    if (buf[0]) {
        std::error_code ec;
        const bool ok = wantDir
            ? fs::is_directory(buf, ec) || (neost::archive::isZipArchiveName(buf) && fs::is_regular_file(buf, ec))
            : fs::is_regular_file(buf, ec);
        if (ok) ImGui::TextColored(theme::palette().ok,
                                   "Mount or Enter");
        else    ImGui::TextColored(theme::palette().danger,
                                   wantDir ? "no such folder or ZIP" : "no such file");
        if (!ok) return false;                      // on ne propose pas un montage voué à l'échec
    } else {
        ImGui::TextDisabled("absolute path, or drop it in hd/");
        return false;                               // champ vide : le bouton ne fait rien, on le DIT
    }
    return entered || clicked;
}

std::string hardDiskDriveLetters(uint32_t mask) {
    std::string letters;
    for (int drive = 2; drive < 26; ++drive) {
        if (!(mask & (uint32_t(1) << drive))) continue;
        const int first = drive;
        while (drive + 1 < 26 && (mask & (uint32_t(1) << (drive + 1)))) ++drive;
        if (!letters.empty()) letters += ", ";
        letters += char('A' + first);
        letters += ':';
        if (drive != first) {
            letters += "–";
            letters += char('A' + drive);
            letters += ':';
        }
    }
    return letters;
}

void drawHardDiskPage(ConfigUi& ui) {
    const auto& hdDir = ui.hdDir;
    const auto& gemdosDefault = ui.gemdosDir;
    const auto& machine = *ui.machine;
    const bool gemdosActive = machine.gemdos.active();
    const uint32_t gemdosDrives = machine.gemdos.driveMask();
    // Scan mis en cache 2 s, comme la page Disquettes : la fenêtre peut rester ouverte
    // et un parcours de dossier par trame coûte le budget PAL entier sur une grosse
    // ludothèque (cf. la note de drawDiskLibraryPage).
    struct Cand { std::string path, label; };
    static std::vector<Cand> gemCands, acsiCands, isoCands;
    static std::string cacheDir;
    static double      cacheTime = -1.0;
    const double now = ImGui::GetTime();
    bool refresh = (cacheDir != hdDir) || cacheTime < 0.0 || (now - cacheTime) > 2.0;
    if (refresh) {
        gemCands.clear(); acsiCands.clear(); isoCands.clear();
        cacheDir = hdDir; cacheTime = now;
        std::error_code ec;
        // Le gemdos/ du dépôt est un lecteur à part entière : le proposer en tête.
        if (fs::is_directory(gemdosDefault, ec))
            gemCands.push_back({ gemdosDefault, gemdosDefault + "/" });
        ec.clear();
        if (fs::is_directory(hdDir, ec)) {
            fs::directory_iterator it(hdDir, fs::directory_options::skip_permission_denied, ec), end;
            while (!ec && it != end) {
                const fs::directory_entry& e = *it;
                std::error_code ec2;
                if (e.is_directory(ec2)) {
                    gemCands.push_back({ e.path().string(),
                                         e.path().lexically_relative(fs::path(hdDir).parent_path())
                                             .generic_string() + "/" });
                } else if (e.is_regular_file(ec2)) {
                    std::string ext = e.path().extension().string();
                    for (auto& ch : ext) ch = (char)std::tolower((unsigned char)ch);
                    if (neost::archive::isZipArchiveName(e.path().string()))
                        gemCands.push_back({e.path().string(), e.path().filename().string()});
                    else if (hardDiskImageExtension(ext)) {
                        acsiCands.push_back({ e.path().string(),
                                              e.path().filename().string() });
                    }
                    // Images de CD-ROM, pour les lecteurs du TT et du Falcon : .iso (données) ou
                    // feuille .cue (pistes de données et audio).
                    if (cdImageExtension(ext))
                        isoCands.push_back({ e.path().string(), e.path().filename().string() });
                }
                it.increment(ec);
            }
        }
        auto byLabel = [](const Cand& a, const Cand& b) { return a.label < b.label; };
        std::sort(gemCands.begin(),  gemCands.end(),  byLabel);
        std::sort(acsiCands.begin(), acsiCands.end(), byLabel);
        std::sort(isoCands.begin(), isoCands.end(), byLabel);
    }

    // Le chemin monté vient de la config (« gemdos ») et le candidat du scan
    // (« build/../gemdos ») : la comparaison textuelle rate. fs::equivalent tranche
    // sur l'inode — le coût est négligeable, ces listes tiennent en quelques entrées.
    auto samePath = [](const std::string& a, const std::string& b) {
        if (a.empty() || b.empty()) return false;
        if (a == b) return true;
        std::error_code ec;
        return fs::equivalent(a, b, ec) && !ec;
    };

    // ── GEMDOS ────────────────────────────────────────────────────────────
    ImGui::TextDisabled(ICON_FA_FOLDER_OPEN " GEMDOS — folders and ZIP archives");
    if (gemdosActive) {
        // PushID OBLIGATOIRE : IconButton dérive son ID du seul texte de l'icône, et
        // cette page affiche jusqu'à TROIS ICON_FA_EJECT (GEMDOS, ACSI, slot 2). Deux
        // montés en même temps = deux widgets de même ID → ImGui ouvre son avertissement
        // « conflicting ID » et les clics partent sur le mauvais bouton. driveRow(), page
        // Disquettes, applique déjà cette discipline ; ici elle manquait.
        ImGui::PushID("ejectGemdos");
        if (IconButton(ICON_FA_EJECT, "Eject the GEMDOS drive")) ui.reqEjectGemdos = true;
        ImGui::PopID();
        ImGui::SameLine();
        const std::string letters = hardDiskDriveLetters(gemdosDrives);
        if (!letters.empty()) ImGui::Text("%s %s", letters.c_str(), ui.curGemdos.c_str());
        else {
            ImGui::TextUnformatted(ui.curGemdos.c_str());
            ImGui::TextDisabled("(No drive letters available for this folder.)");
        }
        ImGui::TextDisabled("(occupies cartridge port $FA0000 — exclusive with a cartridge)");
    } else {
        ImGui::TextDisabled("(no GEMDOS drive mounted)");
    }
    for (const auto& c : gemCands) {
        ImGui::PushID(c.path.c_str());
        if (gemdosActive && samePath(c.path, ui.curGemdos)) ImGui::TextDisabled("●");
        else if (ImGui::SmallButton("Mount")) ui.reqMountGemdos = c.path;
        ImGui::SameLine();
        ImGui::TextUnformatted(c.label.c_str());
        ImGui::PopID();
    }
    if (pathEntryRow("##gdPath", "path to a host folder or ZIP…", g_gdBuf, sizeof g_gdBuf, true))
        ui.reqMountGemdos = g_gdBuf;

    ImGui::Separator();

    auto diskRow = [&](const char* bus, const std::string& current, int parts,
                       std::string& mount, bool& eject, char (&path)[512], int target = 0) {
        ImGui::PushID(bus);
        ImGui::TextDisabled(ICON_FA_HDD " %s — hard disk image (target %d)", bus, target);
        if (current.empty()) ImGui::TextDisabled("(no disk image mounted)");
        else {
            if (IconButton(ICON_FA_EJECT, "Eject the hard disk image")) eject = true;
            ImGui::SameLine();
            ImGui::Text("mounted: %s — %d partition(s) on bus",
                        fs::path(current).filename().string().c_str(), parts);
        }
        for (const auto& c : acsiCands) {
            ImGui::PushID(c.path.c_str());
            if (samePath(c.path, current)) ImGui::TextDisabled("●");
            else if (ImGui::SmallButton("Mount")) mount = c.path;
            ImGui::SameLine();
            ImGui::TextUnformatted(c.label.c_str());
            ImGui::PopID();
        }
        if (pathEntryRow("##hdPath", "path to a hard disk image…", path, sizeof path, false))
            mount = path;
        ImGui::PopID();
    };
    // Lecteur de CD-ROM branché (io/CdRom.hpp) : image .iso ou feuille .cue (pistes de données
    // et audio) en lecture seule, changée à chaud. Le système de l'Atari a besoin d'un pilote
    // (MetaDOS et son BOS) pour la lire.
    auto cdRow = [&](const char* id, const CdRom& cd, CdRequest& req, char (&path)[512]) {
        ImGui::PushID(id);
        ImGui::TextDisabled(ICON_FA_COMPACT_DISC " %s — CD-ROM drive (.iso or .cue image, read only)", id);
        if (!cd.hasImage()) ImGui::TextDisabled("(no disc)");
        else {
            const bool locked = cd.removalPrevented();
            if (IconButton(ICON_FA_EJECT, locked ? "Force eject (the Atari has locked the disc)"
                                                 : "Eject the disc")) {
                req.eject = true;
                req.force = locked;
            }
            ImGui::SameLine();
            ImGui::Text("disc: %s%s", fs::path(cd.path()).filename().string().c_str(),
                        locked ? " (locked by the Atari)" : "");
        }
        for (const auto& c : isoCands) {
            ImGui::PushID(c.path.c_str());
            if (samePath(c.path, cd.path())) ImGui::TextDisabled("●");
            else if (ImGui::SmallButton("Insert")) req.insert = c.path;
            ImGui::SameLine();
            ImGui::TextUnformatted(c.label.c_str());
            ImGui::PopID();
        }
        if (pathEntryRow("##isoPath", "path to an .iso or .cue image…", path, sizeof path, false))
            req.insert = path;
        ImGui::PopID();
    };
    // Le Falcon n'a pas de port ACSI (--acsi refusé par le headless) : IDE et SCSI.
    const bool falcon = machine.machineType() == MachineType::Falcon;
    const bool tt = machine.machineType() == MachineType::Tt;
    int diskParts = falcon ? 0 : machine.fdc.acsiPartitionCount();
    // SCSI (TT, et le 5380 du Falcon derrière le DMA ST). Sur TT il passe AVANT l'ACSI : c'est
    // le port de disque dur de la machine, et à la taille de fenêtre par défaut son champ de
    // chemin tombait sous la barre de défilement horizontale de la page (TODO, 2026-12-04).
    auto scsiBlock = [&]() {
        static char scsiPath[512]{};
        const auto& scsi = machine.bus.ttScsi;
        const int parts = scsi.partitionCount();
        diskParts += parts;
        diskRow("SCSI", scsi.mountedPath(), parts, ui.reqMountScsi, ui.reqEjectScsi, scsiPath);
        // Cibles 1 à 6 : l'ID 7 est celui de l'hôte (TtScsi::kInitiatorId), TT comme Falcon.
        if (ImGui::TreeNode(falcon ? "More SCSI targets (IDs 1-6; ID 7 is the Falcon)"
                                   : "More SCSI targets (IDs 1-6; ID 7 is the TT)")) {
            static char morePaths[TtScsi::kInitiatorId][512]{};
            for (int id = 1; id < TtScsi::kInitiatorId; ++id) {
                char label[16];
                std::snprintf(label, sizeof label, "SCSI %d", id);
                diskRow(label, scsi.mountedPath(id), parts, ui.reqMountScsiIds[size_t(id)],
                        ui.reqEjectScsiIds[size_t(id)], morePaths[id], id);
            }
            ImGui::TreePop();
        }
        // Lecteur de CD-ROM SCSI (scsi_cd=ID:ISO) : un seul, sur un ID sans disque. Le
        // brancher, le déplacer ou le débrancher redémarre la machine.
        static const char* const cdIds[] = { "None", "ID 0", "ID 1", "ID 2", "ID 3", "ID 4", "ID 5", "ID 6" };
        int sel = scsi.cdRomId() + 1;
        ImGui::SetNextItemWidth(120.0f);
        if (ImGui::Combo("SCSI CD-ROM drive", &sel, cdIds, 8) && sel - 1 != scsi.cdRomId())
            ui.reqScsiCd.drive = sel - 1;
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Connects a CD-ROM drive on a free SCSI ID and restarts the machine.\n"
                              "The Atari needs a driver: MetaDOS with CDARGEN.BOS (TT) or a\n"
                              "SCSI BOS for the Falcon, set to the same ID.");
        static char scsiIsoPath[512]{};
        if (scsi.cdRomId() >= 0) {
            char label[16];
            std::snprintf(label, sizeof label, "SCSI %d", scsi.cdRomId());
            cdRow(label, scsi.cdRom(), ui.reqScsiCd, scsiIsoPath);
        }
    };
    const int acsiParts = diskParts;
    if (tt) scsiBlock();
    if (!falcon) {
        if (tt) ImGui::Separator();
        diskRow("ACSI", machine.fdc.acsiMountedPath(), acsiParts, ui.reqMountAcsi, ui.reqEjectAcsi, g_hdBuf);
    }
    if (falcon) {
        // Port IDE du Falcon : image brute, octets dans l'ordre du disque (io/FalconIde.hpp).
        static char idePaths[2][512]{};
        const int parts = machine.ide.partitionCount();
        diskParts += parts;
        // Ordre des octets de l'image (ide_order=, --ide-order du headless) : reconnu à la
        // table AHDI par défaut, ou imposé — un changement redémarre une unité montée.
        auto orderRow = [&](int unit) {
            if (!ui.cfg) return;
            const std::string& cur = unit ? ui.cfg->ide2Order : ui.cfg->ideOrder;
            static const char* const ids[] = { "auto", "ata", "cpu" };
            static const char* const labels[] = { "Auto", "Disk (ATA)", "68030" };
            int sel = cur == "ata" ? 1 : cur == "cpu" ? 2 : 0;
            ImGui::PushID(unit);
            // Liste déroulante étroite : trois boutons radio débordaient de la page ancrée.
            ImGui::SetNextItemWidth(120.0f);
            if (ImGui::Combo("Byte order", &sel, labels, 3) && cur != ids[sel])
                ui.reqIdeOrder[size_t(unit)] = ids[sel];
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("Auto: an image whose AHDI table reads in 68030 order is swapped on access.\n"
                                  "Disk (ATA): bytes as on the drive. 68030: words swapped on access.");
            ImGui::PopID();
        };
        // Une unité est un disque ou un lecteur de CD-ROM ATAPI (ide_cd=, ide2_cd=) : la case
        // remplace l'un par l'autre et redémarre la machine.
        static char ideIsoPaths[2][512]{};
        for (int unit = 0; unit < 2; ++unit) {
            const char* name = unit ? "IDE slave" : "IDE master";
            const bool isCd = machine.ide.isCdRom(unit);
            if (isCd) {
                cdRow(name, machine.ide.cdRom(unit), ui.reqIdeCd[size_t(unit)], ideIsoPaths[unit]);
            } else {
                diskRow(name, machine.ide.mountedPath(unit), parts, ui.reqMountIde[size_t(unit)],
                        ui.reqEjectIde[size_t(unit)], idePaths[unit], unit);
                orderRow(unit);
            }
            bool box = isCd;
            ImGui::PushID(unit);
            if (ImGui::Checkbox("ATAPI CD-ROM drive", &box)) ui.reqIdeCd[size_t(unit)].drive = box ? unit : -1;
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("This IDE unit becomes a CD-ROM drive instead of a hard disk.\n"
                                  "Restarts the machine. The Atari needs an ATAPI CD-ROM driver.");
            ImGui::PopID();
        }
    }
    if (falcon) scsiBlock();
    // Son des lecteurs de CD (cd_audio=, Machine::CdAudioRoute) : sortie ligne mêlée côté hôte,
    // ou prise micro du Falcon (ADC du codec, entendue si le logiciel choisit le micro).
    if ((tt || falcon) && ui.cfg) {
        static const char* const ids[] = { "line", "mic", "audioin", "off" };
        static const char* const labels[] = { "Line out, mixed", "Falcon microphone jack",
                                              "Falcon Audio In (with the PSG)", "Not connected" };
        const std::string& cur = ui.cfg->cdAudio;
        const int sel = cur == "mic" ? 1 : cur == "audioin" ? 2 : cur == "off" ? 3 : 0;
        ImGui::SetNextItemWidth(200.0f);
        if (ImGui::BeginCombo("CD audio", labels[sel])) {
            for (int i = 0; i < 4; ++i) {
                if ((i == 1 || i == 2) && !falcon) continue;  // le TT n'a pas d'entrée audio
                if (ImGui::Selectable(labels[i], i == sel) && cur != ids[i]) ui.reqCdAudio = ids[i];
            }
            ImGui::EndCombo();
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Where the CD drives' analog audio (PLAY AUDIO) goes.\n"
                              "Line out: mixed into the machine's line/headphone output.\n"
                              "Falcon microphone jack: through the codec ADC, heard only when\n"
                              "the software selects the microphone ($FF8938); TOS selects the PSG.\n"
                              "Falcon Audio In: mixed with the PSG before the codec (Service Guide\n"
                              "2.2.2.1), heard wherever the PSG is heard.");
    }
    if (gemCands.empty() && acsiCands.empty() && isoCands.empty())
        ImGui::TextDisabled("(nothing in %s/ — add a folder, ZIP or image)", hdDir.c_str());

    // UltraSatan (extension NeoST) : l'interface SD de Jookie sur les IDs 0-1. Le
    // slot 1 EST l'image ACSI ci-dessus (ID 0) ; le slot 2 (ID 1) se monte ici.
    // Sans carte, un slot répond quand même (INQUIRY « JOOKIE  UltraSatan »).
    ImGui::Separator();
    bool us = machine.ultraSatanEnabled();
    if (ImGui::Checkbox("UltraSatan (2 SD slots on ACSI IDs 0-1, JOOKIE INQUIRY, RTC, 'US' commands)", &us))
        ui.reqUltraSatan = us ? 1 : 0;
    if (machine.ultraSatanEnabled()) {
        ImGui::TextDisabled("slot 1 = the ACSI image above (ID 0) — slot 2 (ID 1):");
        if (!ui.curSd2.empty()) {
            ImGui::PushID("ejectSd2");
            if (IconButton(ICON_FA_EJECT, "Eject the slot 2 card")) ui.reqEjectSd2 = true;
            ImGui::PopID();
            ImGui::SameLine();
            ImGui::Text("slot 2: %s", fs::path(ui.curSd2).filename().string().c_str());
        } else {
            ImGui::TextDisabled("(slot 2 empty)");
        }
        for (const auto& c : acsiCands) {
            ImGui::PushID(("sd2" + c.path).c_str());
            if (!ui.curSd2.empty() && samePath(c.path, ui.curSd2)) ImGui::TextDisabled("●");
            else if (ImGui::SmallButton("Slot 2")) ui.reqMountSd2 = c.path;
            ImGui::SameLine();
            ImGui::TextUnformatted(c.label.c_str());
            ImGui::PopID();
        }
        static char g_sd2Buf[512] = "";
        ImGui::SetNextItemWidth(-70.0f);
        ImGui::InputTextWithHint("##sd2Path", "path to a raw SD image for slot 2…", g_sd2Buf, sizeof g_sd2Buf);
        ImGui::SameLine();
        if (ImGui::Button("Mount##sd2Free") && g_sd2Buf[0]) ui.reqMountSd2 = g_sd2Buf;
    }

    uint32_t acsiDrives = 0;
    for (int drive = 2; drive < 26 && drive - 2 < diskParts; ++drive)
        acsiDrives |= uint32_t(1) << drive;
    const uint32_t sharedDrives = gemdosActive ? gemdosDrives & acsiDrives : 0;
    if (sharedDrives) {
        const std::string letters = hardDiskDriveLetters(sharedDrives);
        ImGui::TextColored(theme::palette().warn,
                           "GEMDOS and disk partitions both use %s", letters.c_str());
    }
    ImGui::Separator();
    ImGui::TextDisabled("Mounting restarts");
    ImGui::TextDisabled("the machine (TOS only probes disks at boot).");
}

// Page « Network » : les extensions réseau de NeoST (cf. docs/EXTENSIONS.md).
// Discipline habituelle : données en entrée, requêtes en sortie, AUCUNE E/S ici.
void drawNetworkPage(bool modemOn, bool etherOn,
                     bool netusbeeOn, bool cartMounted,
                     bool natOn, bool natAvail,
                     int& reqModem, int& reqEther, int& reqNetUsbee, int& reqNat, ConfigUi& ui) {
    ImGui::TextDisabled("Network extensions (NeoST)");
    ImGui::TextWrapped("Hardware that really existed on the ST, emulated here: a Hayes "
                       "modem on the serial port, and NE2000-based cartridge-port "
                       "adapters for the period TCP/IP stacks (STinG, MiNTnet).");
    ImGui::Separator();

    // Modem Hayes : le logiciel d'époque — terminaux, BBS, STinG/STiK en SLIP —
    // parle à « un modem sur le port série ».
    bool mdm = modemOn;
    if (ImGui::Checkbox("Hayes modem (AT commands \xe2\x86\x92 TCP bridge)", &mdm))
        reqModem = mdm ? 1 : 0;
    if (ui.cfg && ui.machine) {
        // Port du modem (modem_port=, --modem-port) : les ports série de la machine. Un port
        // absent n'est pas proposé ; la clé le garde pour la machine qui l'a.
        const MachineType t = ui.machine->machineType();
        static const char* const ids[] = { "st", "serial1", "modem2" };
        static const char* const labels[] = { "Modem 1 / RS-232 (MFP)", "Serial 1 (TT, second MFP)",
                                              "Modem 2 (SCC channel B)" };
        const bool has[] = { true, t == MachineType::Tt, machineHasScc(t) };
        if (has[1] || has[2]) {
            int sel = 0;
            for (int i = 1; i < 3; ++i) if (has[i] && ui.cfg->modemPort == ids[i]) sel = i;
            ImGui::SetNextItemWidth(230.0f);
            if (ImGui::BeginCombo("Modem port", labels[sel])) {
                for (int i = 0; i < 3; ++i)
                    if (has[i] && ImGui::Selectable(labels[i], sel == i) && sel != i) ui.reqModemPort = ids[i];
                ImGui::EndCombo();
            }
        }
        // Appels entrants (modem_listen=, --modem-listen) : une connexion TCP fait sonner le
        // modem ; ATA ou ATS0=n répond. Vide = pas d'écoute.
        if (!ui.modemListenInit) {
            std::snprintf(ui.modemListenEdit, sizeof ui.modemListenEdit, "%s", ui.cfg->modemListen.c_str());
            ui.modemListenInit = true;
        }
        ImGui::SetNextItemWidth(110.0f);
        ImGui::InputTextWithHint("##modemListen", "[0.0.0.0:]port", ui.modemListenEdit, sizeof ui.modemListenEdit);
        ImGui::SameLine();
        if (ImGui::Button("Answer calls")) ui.reqModemListen = true;
        if (ui.modemListenPort > 0)
            ImGui::TextDisabled("Answering on port %d (ATA or ATS0=n answers)", ui.modemListenPort);
        else
            ImGui::TextDisabled("Incoming calls: a TCP connection rings the modem. Empty = off.");
    }

    // EtherNEC : NE2000 sur le port cartouche → pilotes STinG/MiNTnet historiques.
    // NetUSBee : la MÊME NE2000 + un hôte USB ISP1160 — les deux sont exclusifs
    // (un seul montage sur le port cartouche).
    bool eth = etherOn && !netusbeeOn;
    bool nub = netusbeeOn;
    if (cartMounted && !etherOn && !netusbeeOn) {
        ImGui::TextDisabled("EtherNEC / NetUSBee: free the cartridge port to enable");
    } else {
        if (netusbeeOn) ImGui::TextDisabled("EtherNEC (NE2000): included in the NetUSBee below");
        else if (ImGui::Checkbox("EtherNEC (NE2000 on the cartridge port)", &eth))
            reqEther = eth ? 1 : 0;
        if (ImGui::Checkbox("NetUSBee (NE2000 + ISP1160 USB host on the cartridge port)", &nub))
            reqNetUsbee = nub ? 1 : 0;
    }

    if (netusbeeOn && ui.cfg) {
        const char* names[] = {"Empty", "USB keyboard", "USB mouse", "USB disk image", "USB disk image (read only)"};
        for (int p = 0; p < 2; ++p) {
            ImGui::PushID(p);
            const auto& spec = p ? ui.cfg->usb2 : ui.cfg->usb1;
            int kind = spec == "keyboard" ? 1 : spec == "mouse" ? 2 :
                       spec.rfind("disk-ro:",0) == 0 ? 4 : spec.rfind("disk:",0) == 0 ? 3 : 0;
            if (ImGui::Combo(p ? "USB port 2" : "USB port 1", &kind, names, 5)) {
                if (kind < 3) { ui.reqUsbPort = p; ui.reqUsbSpec = kind == 1 ? "keyboard" : kind == 2 ? "mouse" : "none"; }
                else {
                    ui.usbReadOnly[p] = kind == 4;
                    const std::string path = spec.rfind("disk-ro:",0) == 0 ? spec.substr(8) : spec.rfind("disk:",0) == 0 ? spec.substr(5) : "";
                    std::snprintf(ui.usbImage[p], sizeof(ui.usbImage[p]), "%s", path.c_str());
                    ImGui::OpenPopup("USB disk");
                }
            }
            if (ImGui::BeginPopup("USB disk")) {
                ImGui::InputText("Image path", ui.usbImage[p], sizeof(ui.usbImage[p]));
                if (ImGui::Button("Mount")) {
                    ui.reqUsbPort = p; ui.reqUsbSpec = std::string(ui.usbReadOnly[p] ? "disk-ro:" : "disk:") + ui.usbImage[p];
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }
            if (kind >= 3) ImGui::TextWrapped("%s", spec.c_str());
            ImGui::PopID();
        }
        ImGui::TextDisabled("USB drivers required inside the ST (FreeMiNT/TOS USB stack).");
    }

    // NAT : le « câble » de la NE2000 — boucle locale (défaut) ou Internet réel
    // (NAT mode utilisateur). Bascule à chaud : la carte vue par le pilote ST ne
    // change pas. Sans effet tant qu'aucun adaptateur ci-dessus n'est monté.
    ImGui::Separator();
    if (!natAvail) {
        ImGui::TextDisabled("Host networking is disabled in this build");
    } else {
        bool sl = natOn;
        if (ImGui::Checkbox("Real Internet for the NE2000 (built-in NAT)", &sl))
            reqNat = sl ? 1 : 0;
        ImGui::TextDisabled("ST 10.0.2.15, gateway 10.0.2.2, DNS 10.0.2.3 \xe2\x80\x94 needs an ST-side"
                            " TCP/IP stack (STinG ENEC.STX, MiNTnet)");
        if (!ui.natInit && ui.cfg) {
            ui.natRestricted = ui.cfg->natRestricted;
            ui.natAllowLoopback = ui.cfg->natAllowLoopback;
            std::snprintf(ui.natForwards, sizeof(ui.natForwards), "%s", ui.cfg->natForwards.c_str());
            std::snprintf(ui.netAllowDomains, sizeof(ui.netAllowDomains), "%s",
                          ui.cfg->netAllowDomains.c_str());
            ui.natInit = true;
        }
        ImGui::Checkbox("Restricted: virtual services only", &ui.natRestricted);
        ImGui::Checkbox("Allow access to host loopback", &ui.natAllowLoopback);
        ImGui::InputText("Published ports", ui.natForwards, sizeof(ui.natForwards));
        ImGui::TextDisabled("tcp:127.0.0.1:6502:23;udp:0.0.0.0:6503:6502");
        ImGui::TextWrapped("Use 0.0.0.0 to publish on the LAN. Remote guests connect to this "
                           "computer's LAN address and host port. Ethernet broadcasts stay local.");
        ImGui::InputText("Allowed domains", ui.netAllowDomains, sizeof(ui.netAllowDomains));
        ImGui::TextDisabled("Empty = no limit. example.org, 10.1.2.3 \xe2\x80\x94 also applies to"
                            " the Hayes modem");
        if (ImGui::Button("Apply NAT settings")) ui.reqNatOptions = true;
    }
}
