// KryoFlux Stream File Documentation, Jean Louis-Guérin, v1.1, p. 5–10.
// https://kryoflux.com/download/kryoflux_stream_protocol_rev1.1.pdf
// Conversion en mémoire vers les intervalles SCP pour partager la PLL, les contrôles
// de densité, les lectures à cheval sur l'index et le compagnon d'écriture.
#include "io/KryoFlux.hpp"
#include "util/Utf8Io.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>

namespace kryoflux {
namespace {
using Bytes = std::vector<uint8_t>;
constexpr unsigned kTracks = 168, kTurns = 5;
uint32_t le32(const uint8_t* p) {
    return p[0] | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
}
void put(Bytes& v, std::size_t pos, uint32_t value) {
    for (unsigned i = 0; i < 4; ++i) v[pos + i] = uint8_t(value >> (8 * i));
}

bool appendTrack(const Bytes& data, unsigned track, Bytes& out) {
    // Les blocs hors bande peuvent arriver après la transition qu'ils désignent.
    // La position ne compte que les octets du flux, NOP et débordements compris.
    struct Index { uint32_t pos, sample; };
    std::vector<Index> indexes;
    std::vector<uint64_t> times;
    std::vector<uint32_t> transitions;
    uint64_t ticks = 0;
    bool ended = false;
    for (std::size_t i = 0; i < data.size();) {
        const unsigned op = data[i++];
        if (op == 13) {
            if (data.size() - i < 3) return false;
            const unsigned type = data[i], n = data[i + 1] + 256u * data[i + 2];
            i += 3;
            if (type == 13 && n == 0x0d0d) break;
            if (type == 0 || type == 13 || n > data.size() - i) return false;
            const auto* p = data.data() + i;
            if (type == 1 || type == 3) {
                if (n != 8 || le32(p) != times.size()) return false;
                if (type == 3) {
                    if (ended || le32(p + 4)) return false;
                    ended = true;
                }
            } else if (type == 2) {
                if (n != 12) return false;
                if (indexes.size() <= kTurns) indexes.push_back({le32(p), le32(p + 4)});
            }
            i += n;
            continue;
        }
        const unsigned size = op <= 7 || op == 9 ? 2 : op == 10 || op == 12 ? 3 : 1;
        if (ended || size - 1 > data.size() - i) return false;
        times.push_back(ticks);
        times.insert(times.end(), size - 1, UINT64_MAX);
        if (op == 11) ticks += 65536;
        else if (op <= 7 || op >= 12) {
            if (op <= 7) ticks += op * 256 + data[i];
            else if (op == 12) ticks += data[i] * 256u + data[i + 1];
            else ticks += op;
            transitions.push_back(uint32_t(times.size()));
        }
        i += size - 1;
    }
    if (indexes.size() < 2) return false;
    times.push_back(ticks);
    std::vector<uint64_t> pulses;
    for (auto index : indexes) {
        if (index.pos >= times.size() || times[index.pos] == UINT64_MAX) return false;
        const auto at = times[index.pos] + index.sample;
        // STREAM v1.1 p. 8 : la position est celle de la transition qui suit
        // l'index. Le compteur ne peut pas situer l'index au-delà de celle-ci.
        const auto next = std::upper_bound(transitions.begin(), transitions.end(), index.pos);
        if (next != transitions.end() && at > times[*next]) return false;
        if (at > ticks + 65535 || (!pulses.empty() && at <= pulses.back())) return false;
        pulses.push_back(at);
    }

    const auto base = out.size();
    put(out, 16 + 4 * track, uint32_t(base));
    out.insert(out.end(), {'T','R','K',uint8_t(track)});
    out.resize(base + 4 + kTurns * 12);
    auto edge = transitions.begin();
    for (std::size_t turn = 0; turn + 1 < pulses.size(); ++turn) {
        const auto start = pulses[turn], end = pulses[turn + 1], duration = end - start;
        if (duration < 1000000 || duration > 40000000) return false;
        // Ramener les dates absolues à 200 ms avant de les différencier : le
        // rapport entre deux index élimine la fréquence sck sans dérive cumulée.
        const auto from = out.size();
        uint32_t last = 0;
        while (edge != transitions.end() && times[*edge] <= end) {
            const auto time = times[*edge++];
            if (time <= start) continue;
            const auto now = uint32_t(((time - start) * 8000000 + duration / 2) / duration);
            if (now <= last) continue;
            auto gap = now - last;
            // Le mot nul prolonge l'intervalle, il ne peut pas le terminer.
            if (!(gap & 65535)) --gap;
            last += gap;
            while (gap > 65535) { out.insert(out.end(), {0, 0}); gap -= 65536; }
            out.push_back(uint8_t(gap >> 8));
            out.push_back(uint8_t(gap));
        }
        const auto entry = base + 4 + turn * 12;
        put(out, entry, 8000000);
        put(out, entry + 4, uint32_t((out.size() - from) / 2));
        put(out, entry + 8, uint32_t(from - base));
    }
    return out.size() <= kMaxDisk;
}
} // namespace

std::string firstTrack(const std::string& path) {
    const auto n = path.size();
    if (n < 8 || path[n - 8] < '0' || path[n - 8] > '8' || path[n - 7] < '0' || path[n - 7] > '9'
        || (path[n - 8] == '8' && path[n - 7] > '3') || path[n - 6] != '.'
        || (path[n - 5] != '0' && path[n - 5] != '1')) return {};
    auto first = path;
    first[n - 8] = first[n - 7] = first[n - 5] = '0';
    return isFirstTrack(first) ? first : std::string{};
}

bool isFirstTrack(const std::string& path) {
    if (path.size() < 8 || path.compare(path.size() - 8, 5, "00.0.")) return false;
    const auto ext = path.substr(path.size() - 3);
    return (ext[0] == 'r' || ext[0] == 'R') && (ext[1] == 'a' || ext[1] == 'A') && (ext[2] == 'w' || ext[2] == 'W');
}

bool load(const std::string& path, Bytes& scp, std::string& error) {
    if (!isFirstTrack(path)) { error = path; return false; }
    Bytes out(16 + 4 * kTracks);
    out[0] = 'S'; out[1] = 'C'; out[2] = 'P'; out[5] = kTurns; out[8] = 1;
    std::size_t total = 0;
    for (unsigned track = 0; track < kTracks; ++track) {
        auto name = path;
        name[name.size() - 8] = char('0' + track / 20);
        name[name.size() - 7] = char('0' + track / 2 % 10);
        name[name.size() - 5] = char('0' + track % 2);
        const auto file = neost::u8::path(name);
        std::error_code ec;
        if (track && !std::filesystem::exists(file, ec) && !ec) continue;
        error = name;
        if (!std::filesystem::is_regular_file(file, ec)) return false;
        std::ifstream f(file, std::ios::binary | std::ios::ate);
        const std::streamsize size = f.tellg();
        if (size <= 0 || std::size_t(size) > kMaxTrack || (total += std::size_t(size)) > kMaxDisk) return false;
        Bytes data(static_cast<std::size_t>(size));
        f.seekg(0);
        if (!f.read(reinterpret_cast<char*>(data.data()), size) || !appendTrack(data, track, out)) return false;
        out[7] = uint8_t(track);
    }
    error.clear();
    scp.swap(out);
    return true;
}
} // namespace kryoflux
