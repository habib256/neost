// =============================================================================
//  GemdosContent.cpp — cf. GemdosContent.hpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "io/GemdosContent.hpp"
#include "util/Utf8Io.hpp"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <sys/stat.h>
#if !defined(_WIN32)
#include <unistd.h>
#endif

namespace {

constexpr int64_t kBlock = 4096;

uint64_t mix(uint64_t h) {                       // finaliseur de splitmix64
    h = (h ^ (h >> 30)) * 0xBF58476D1CE4E5B9ull;
    h = (h ^ (h >> 27)) * 0x94D049BB133111EBull;
    return h ^ (h >> 31);
}

// Le rang du bloc entre dans son empreinte : deux blocs échangés changent la somme.
uint64_t blockHash(const uint8_t* p, std::size_t n, std::size_t index) {
    uint64_t h = mix(uint64_t(index) + 0x9E3779B97F4A7C15ull) ^ n;
    for (; n >= 8; p += 8, n -= 8) {
        uint64_t w;
        std::memcpy(&w, p, 8);
        h = (h ^ w) * 0x9FB21C651E98DF25ull;
        h ^= h >> 32;
    }
    uint64_t tail = 0;
    for (std::size_t i = 0; i < n; ++i) tail |= uint64_t(p[i]) << (8 * i);
    return mix(h ^ tail);
}

std::size_t blocksFor(int64_t size) { return std::size_t((size + kBlock - 1) / kBlock); }

// Lecture à une position sans toucher au flux de l'invité : ni sa position, ni son tampon
// (deux handles sur le même fichier ont chacun le leur, et un tampon lu d'avance peut être
// périmé). Windows n'a pas pread : un flux à part, le temps de la lecture.
class Reader {
public:
    Reader(std::FILE* fp, const std::string& path) {
#if defined(_WIN32)
        (void)fp;
        own_ = neost::u8::fopen(path.c_str(), "rb");
#else
        (void)path;
        fd_ = fp ? fileno(fp) : -1;
#endif
    }
    ~Reader() { if (own_) std::fclose(own_); }
    Reader(const Reader&) = delete;
    Reader& operator=(const Reader&) = delete;
    bool ok() const { return own_ || fd_ >= 0; }
    // Octets lus, moins de `n` en fin de fichier ; -1 sur erreur.
    int64_t at(int64_t offset, uint8_t* out, std::size_t n) {
#if defined(_WIN32)
        if (fseeko(own_, offset, SEEK_SET) != 0) return -1;
        const std::size_t got = std::fread(out, 1, n, own_);
        return got < n && std::ferror(own_) ? -1 : int64_t(got);
#else
        std::size_t got = 0;
        while (got < n) {
            const ssize_t r = pread(fd_, out + got, n - got, off_t(offset) + off_t(got));
            if (r < 0) return -1;
            if (r == 0) break;
            got += std::size_t(r);
        }
        return int64_t(got);
#endif
    }
private:
    std::FILE* own_ = nullptr;
    int fd_ = -1;
};

}  // namespace

GemdosContent::Meta GemdosContent::metaOf(const std::string& path) {
    Meta m;
    struct stat st {};
    std::error_code ec;
    const auto time = std::filesystem::last_write_time(path, ec);
    if (ec || neost::u8::stat(path.c_str(), &st) != 0) return m;
    m.ok = true;
    m.dev = uint64_t(st.st_dev); m.ino = uint64_t(st.st_ino); m.size = int64_t(st.st_size);
    m.mtime = int64_t(time.time_since_epoch().count());
    // Date de CHANGEMENT (contenu, droits, date remise) : elle ne se remet pas, elle. Absente
    // de Windows, où un fichier réécrit puis redaté pendant la session passe inaperçu.
#if defined(__APPLE__)
    m.ctime = int64_t(st.st_ctimespec.tv_sec) * 1000000000 + st.st_ctimespec.tv_nsec;
#elif !defined(_WIN32)
    m.ctime = int64_t(st.st_ctim.tv_sec) * 1000000000 + st.st_ctim.tv_nsec;
#endif
    return m;
}

GemdosContent::File& GemdosContent::file(const std::string& path) {
    if (files_.size() >= kMaxFiles && !tracked(path)) {
        const auto oldest = std::min_element(files_.begin(), files_.end(),
            [](const auto& a, const auto& b) { return a.second.used < b.second.used; });
        files_.erase(oldest);
    }
    File& f = files_[path];
    f.used = ++clock_;
    return f;
}

bool GemdosContent::readAll(std::FILE* fp, const std::string& path, std::vector<uint64_t>& blocks, int64_t& size) {
    Reader in(fp, path);
    if (!in.ok()) return false;
    std::vector<uint8_t> chunk(std::size_t(kBlock) * 64);
    blocks.clear();
    size = 0;
    for (;;) {
        const int64_t got = in.at(size, chunk.data(), chunk.size());
        if (got < 0) return false;
        bytesRead_ += uint64_t(got);
        for (int64_t o = 0; o < got; o += kBlock)
            blocks.push_back(blockHash(chunk.data() + o, std::size_t(std::min(kBlock, got - o)), blocks.size()));
        size += got;
        if (got < int64_t(chunk.size())) return true;
    }
}

bool GemdosContent::hash(const std::string& path, std::FILE* fp, uint64_t& out) {
    // Métadonnées AVANT la lecture : un changement pendant celle-ci se verra au prochain appel.
    const Meta now = metaOf(path);
    if (!now.ok) return false;
    File& f = file(path);
    if (f.known && f.meta == now) {
        if (f.anyDirty) {
            Reader in(fp, path);
            if (!in.ok()) return false;
            uint8_t block[kBlock];
            for (std::size_t i = 0; i < f.blocks.size(); ++i) {
                if (!f.dirty[i]) continue;
                const int64_t got = in.at(int64_t(i) * kBlock, block, kBlock);
                if (got < 0) return false;
                bytesRead_ += uint64_t(got);
                f.sum -= f.blocks[i];
                f.blocks[i] = blockHash(block, std::size_t(got), i);
                f.sum += f.blocks[i];
                f.dirty[i] = 0;
            }
            f.anyDirty = false;
        }
    } else {
        std::vector<uint64_t> blocks;
        int64_t size = 0;
        if (!readAll(fp, path, blocks, size)) return false;
        // Changé hors de l'invité : les contenus par lesquels la session est passée ne sont plus
        // joignables par ses seules écritures. Un bloc qu'il a écrit depuis ne prouve rien.
        bool foreign = f.known && size != f.size;
        if (f.known && !foreign)
            for (std::size_t i = 0; i < blocks.size() && !foreign; ++i)
                foreign = !f.dirty[i] && blocks[i] != f.blocks[i];
        if (foreign) { f.seen.clear(); f.order.clear(); }
        f.known = true;
        f.meta = now;
        f.size = size;
        f.blocks = std::move(blocks);
        f.dirty.assign(f.blocks.size(), 0);
        f.anyDirty = false;
        f.sum = 0;
        for (uint64_t b : f.blocks) f.sum += b;
    }
    out = mix(f.sum + mix(uint64_t(f.size)));
    return true;
}

void GemdosContent::saw(const std::string& path, uint64_t h) {
    File& f = file(path);
    if (!f.order.empty() && f.last == h) return;
    f.last = h;
    if (!f.seen.insert(h).second) return;
    f.order.push_back(h);
    if (f.order.size() > kMaxContents) { f.seen.erase(f.order.front()); f.order.pop_front(); }
}

bool GemdosContent::seen(const std::string& path, uint64_t h) const {
    const auto it = files_.find(path);
    return it != files_.end() && it->second.seen.count(h) != 0;
}

bool GemdosContent::firstNotice(const std::string& path) {
    File& f = file(path);
    const bool first = !f.noticed;
    f.noticed = true;
    return first;
}

void GemdosContent::wrote(const std::string& path, int64_t offset, int64_t length) {
    const auto it = files_.find(path);
    if (it == files_.end() || !it->second.known || offset < 0 || length <= 0) return;
    File& f = it->second;
    const std::size_t before = f.blocks.size();
    // L'ancien dernier bloc change d'empreinte quand le fichier s'allonge, même sans y écrire.
    const bool grows = offset + length > f.size;
    if (grows) {
        f.size = offset + length;
        f.blocks.resize(blocksFor(f.size), 0);
        f.dirty.resize(f.blocks.size(), 0);
    }
    std::size_t first = std::size_t(offset / kBlock);
    if (grows && before && first >= before) first = before - 1;
    for (std::size_t i = first; i <= std::size_t((offset + length - 1) / kBlock); ++i) f.dirty[i] = 1;
    f.anyDirty = true;
}

void GemdosContent::replaced(const std::string& path) {
    const auto it = files_.find(path);
    if (it != files_.end()) it->second.known = false;
}

void GemdosContent::replacedAll() {
    for (auto& f : files_) f.second.known = false;
}

GemdosContent::GuestEdit::GuestEdit(GemdosContent& owner, const std::string& path) : owner_(owner) {
    const auto it = owner.files_.find(path);
    if (it != owner.files_.end() && it->second.known && it->second.meta == metaOf(path)) path_ = path;
}

GemdosContent::GuestEdit::~GuestEdit() {
    if (path_.empty()) return;
    const auto it = owner_.files_.find(path_);
    if (it != owner_.files_.end() && it->second.known) it->second.meta = metaOf(path_);
}
