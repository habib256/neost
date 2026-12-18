#include "SpectrumDisk.hpp"

#include <algorithm>
#include <iterator>

namespace neost::spectrum512 {
namespace {

constexpr uint8_t kProgram[] = {
#include "SpectrumDiskPrg.inc"
};
constexpr std::size_t kSectorBytes = 512;
constexpr std::size_t kSectorsPerCluster = 2;
constexpr std::size_t kSectorsPerTrack = 9;
constexpr std::size_t kSides = 2;
constexpr std::size_t kSectors = 80 * kSides * kSectorsPerTrack;
constexpr std::size_t kFatSectors = 3;
constexpr std::size_t kRootEntries = 112;
constexpr std::size_t kEntryBytes = 32;
constexpr std::size_t kFatBytes = kFatSectors * kSectorBytes;
constexpr std::size_t kRootOffset = kSectorBytes + 2 * kFatBytes;
constexpr std::size_t kDataOffset = kRootOffset + kRootEntries * kEntryBytes;
constexpr std::size_t kClusterBytes = kSectorsPerCluster * kSectorBytes;
constexpr unsigned kAutoCluster = 2;
constexpr unsigned kProgramCluster = 3;
constexpr uint8_t kMedia = 0xf9;
constexpr uint16_t kEndOfChain = 0xfff;
constexpr std::size_t kProgramBytes = sizeof(kProgram) + kSpuSize;
constexpr unsigned kProgramClusters = (kProgramBytes + kClusterBytes - 1) / kClusterBytes;

constexpr std::size_t clusterOffset(unsigned cluster) {
    return kDataOffset + (cluster - 2) * kClusterBytes;
}

static_assert(clusterOffset(kProgramCluster + kProgramClusters) <= kSectors * kSectorBytes);
constexpr std::size_t kPrgDataSizeOffset = 6;
static_assert(((uint32_t{kProgram[kPrgDataSizeOffset]} << 24) |
               (uint32_t{kProgram[kPrgDataSizeOffset + 1]} << 16) |
               (uint32_t{kProgram[kPrgDataSizeOffset + 2]} << 8) |
               kProgram[kPrgDataSizeOffset + 3]) == kSpuSize);

void putLe16(uint8_t* dst, uint16_t value) {
    dst[0] = uint8_t(value);
    dst[1] = uint8_t(value >> 8);
}

void setFat(uint8_t* fat, unsigned cluster, uint16_t next) {
    uint8_t* entry = fat + cluster * 3 / 2;
    // Deux entrées de 12 bits se partagent l'octet du milieu.
    if (cluster & 1) {
        entry[0] = uint8_t((entry[0] & 0x0f) | (next << 4));
        entry[1] = uint8_t(next >> 4);
    } else {
        entry[0] = uint8_t(next);
        entry[1] = uint8_t((entry[1] & 0xf0) | (next >> 8));
    }
}

void setEntry(uint8_t* entry, const char (&name)[12], uint8_t attributes,
              uint16_t cluster, uint32_t size = 0) {
    std::copy_n(name, 11, entry);
    entry[11] = attributes;
    putLe16(entry + 24, 0x0021);  // 1er janvier 1980
    putLe16(entry + 26, cluster);
    putLe16(entry + 28, uint16_t(size));
    putLe16(entry + 30, uint16_t(size >> 16));
}

}  // namespace

std::vector<uint8_t> makeDisk(const Picture& picture) {
    std::vector<uint8_t> disk(kSectors * kSectorBytes, 0);
    uint8_t* boot = disk.data();
    // BPB Atari comme dans tools/make_floppy.py. Le TOS lance le dossier AUTO.
    boot[0] = 0x60;
    boot[1] = 0x1c;
    std::copy_n("NeoST SP5", 9, boot + 2);  // OEM (6 octets), série (3 octets)
    putLe16(boot + 11, kSectorBytes);
    boot[13] = kSectorsPerCluster;
    putLe16(boot + 14, 1);  // secteur réservé au BPB
    boot[16] = 2;            // nombre de FAT
    putLe16(boot + 17, kRootEntries);
    putLe16(boot + 19, kSectors);
    boot[21] = kMedia;
    putLe16(boot + 22, kFatSectors);
    putLe16(boot + 24, kSectorsPerTrack);
    putLe16(boot + 26, kSides);

    uint8_t* fat = boot + kSectorBytes;
    setFat(fat, 0, 0xf00 | kMedia);
    setFat(fat, 1, kEndOfChain);
    setFat(fat, kAutoCluster, kEndOfChain);
    constexpr unsigned end = kProgramCluster + kProgramClusters;
    for (unsigned cluster = kProgramCluster; cluster < end; ++cluster)
        setFat(fat, cluster, cluster + 1 < end ? uint16_t(cluster + 1) : kEndOfChain);
    std::copy_n(fat, kFatBytes, fat + kFatBytes);

    setEntry(boot + kRootOffset, "AUTO       ", 0x10, kAutoCluster);
    uint8_t* directory = boot + clusterOffset(kAutoCluster);
    setEntry(directory, ".          ", 0x10, kAutoCluster);
    setEntry(directory + kEntryBytes, "..         ", 0x10, 0);
    setEntry(directory + 2 * kEntryBytes, "SPECTRUMPRG", 0x20, kProgramCluster, kProgramBytes);

    uint8_t* program = boot + clusterOffset(kProgramCluster);
    std::copy(std::begin(kProgram), std::end(kProgram), program);
    const auto spu = encodeSpu(picture);
    std::copy(spu.begin(), spu.end(), program + sizeof(kProgram));
    return disk;
}

}  // namespace neost::spectrum512
