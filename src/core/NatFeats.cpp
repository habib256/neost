// Interface des pilotes invités [D] ARAnyM @ 657080fe, src/natfeats.cpp:19-69,
// nf_basicset.h:29-68, nfclipbrd.cpp:33-104 et ethernet_nfapi.h:37-52.
#include "NatFeats.hpp"
#include "Bus.hpp"
#include "NfCharset.hpp"
#include "Cpu68k.hpp"
#include "NfHostFs.hpp"
#include "NfVdi.hpp"
#include "StateArchive.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace {
constexpr size_t MaxText = 1024 * 1024;
bool readString(NfArgs& a, uint32_t ptr, std::string& out, size_t max) {
    for (size_t i = 0; i < max; ++i) {
        char c;
        if (i > UINT32_MAX - ptr || !a.read(ptr + uint32_t(i), &c, 1)) return false;
        if (!c) return true;
        out += c;
    }
    return false;
}
int32_t copyText(NfArgs& a, uint32_t dst, uint32_t size, const std::string& text) {
    if (a.fault) return -1;
    if (size) {
        const auto part = text.substr(0, size - 1);
        if (!a.write(dst, part.c_str(), part.size() + 1)) return -1;
    }
    return int32_t(text.size());
}
std::string toHost(std::string text) {
    text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
    return neost::nfcharset::toHost(text);
}
std::string toGuest(const std::string& text) {
    std::string out;
    for (size_t i = 0; i < text.size() && out.size() < MaxText - 1;) {
        const unsigned char c = text[i++];
        if (c < 128) {
            if (c == '\n' && (out.empty() || out.back() != '\r')) out += '\r';
            out += char(c);
            continue;
        }
        unsigned n = c < 192 ? 0 : c < 224 ? 1 : c < 240 ? 2 : 3;
        char32_t u = c & (63u >> n);
        while (n && i < text.size() && (text[i] & 192) == 128) {
            u = (u << 6) | (text[i++] & 63);
            --n;
        }
        if (!n && u == 0x2206) { out += char(127); continue; }
        const auto* glyphs = neost::nfcharset::kAtariHigh;
        auto p = std::find(glyphs, glyphs + 128, u);
        out += !n && p != glyphs + 128 ? char(128 + (p - glyphs)) : '?';
    }
    return out;
}
}

// Messages des invités de la Workstation qui inquiètent sans signaler d'erreur. Le texte
// exact est cherché : toute autre ligne, même voisine, passe sans commentaire.
//   · EmuTOS 1.4 cherche NF_CONFIG, propre à ARAnyM, que NeoST ne fournit pas ;
//   · FreeMiNT 816d5f70 cherche BOOTSTRAP (ARAnyM : noyau passé par l'hôte), idem ;
//   · fVDI 57454496 (paquet 020, sans FreeType) ignore le dossier de polices de FVDI.SYS ;
//   · mintara.prg démarre sans protection mémoire (docs/WORKSTATION.md, profil).
const char* NatFeats::expectedNote(const std::string& text) {
    static constexpr struct { const char* text; const char* note; } kExpected[] = {
        {"NF_CONFIG not available", "EmuTOS looks for an ARAnyM feature that NeoST does not need"},
        {"BOOTSTRAP natfeat not available", "FreeMiNT looks for an ARAnyM boot feature that NeoST does not need"},
        {"Font directory specified without FreeType support!", "this fVDI build uses its built-in fonts"},
        {"PMMU is requested but not present", "this FreeMiNT kernel runs without memory protection"},
    };
    for (const auto& e : kExpected)
        if (text.find(e.text) != std::string::npos) return e.note;
    return nullptr;
}

NatFeats::NatFeats(Bus& b, Cpu68k& c) : bus(b), cpu(c) { cpu.setNatFeats(this); }
NatFeats::~NatFeats() { cpu.setNatFeats(nullptr); }
NfVdiActivity NatFeats::vdiActivity() const { return vdi ? vdi->activity() : NfVdiActivity{}; }
void NatFeats::enableVdi() { vdi = std::make_unique<NfVdi>(); enabled = true; }
bool NatFeats::configure(bool basic, bool graphics, const std::string& folder,
                         bool writable, std::unique_ptr<NetBackend> backend) {
    // Préparer la nouvelle session avant de révoquer les anciens accès.
    std::unique_ptr<NfHostFs> volume;
    if (!folder.empty()) {
        volume = std::make_unique<NfHostFs>();
        if (!volume->mount(folder, 15, writable)) return false;
    } else if (writable) return false;
    auto surface = graphics ? std::make_unique<NfVdi>() : nullptr;
    reset();
    getText = {};
    putText = {};
    fs = std::move(volume);
    vdi = std::move(surface);
    network = std::move(backend);
    enabled = basic || graphics || fs || network;
    return true;
}
void NatFeats::reset() {
    if (fs) fs->reset();
    if (vdi) vdi->reset();
    if (network) network->nicReset();
    packet.clear();
    started = exiting = debugger = false;
    physicalPointers = true;
    exitCode = reboot = 0;
    clip = Clip::Closed;
    buffer.clear();
    if (speed && fast) speed(false);
    fast = false;
}
void NatFeats::serializeDisplay(StateArchive& ar) {
    bool present = hasVdi();
    ar(present);
    ar.check(present == hasVdi(), "Virtual display differs from the session");
    if (present && vdi) vdi->serialize(ar);
}
void NatFeats::afterLoad() {
    // Aucun contenu du presse-papiers ni descripteur hôte dans un état.
    clip = Clip::Closed;
    buffer.clear();
    exiting = debugger = false;
    reboot = exitCode = 0;
    if (fs) fs->reset();
    if (network) {
        packet.clear();
        network->nicReset();
        cpu.updateIpl();
    }
}
void NatFeats::poll() {
    if (!started || !network) return;
    network->poll();
    if (packet.empty() && network->recv(packet)) {
        if (packet.size() > 2048 || packet.size() < 14) packet.clear();
        cpu.updateIpl();
    }
}
const uint32_t* NatFeats::display(int& w, int& h) {
    if (vdi && vdi->active()) {
        w = vdi->width();
        h = vdi->height();
        return vdi->pixels().data();
    }
    if (bus.novaEnabled() && bus.renderNova(novaPixels, w, h)) return novaPixels.data();
    return nullptr;
}

// Valider toute la plage avant la première écriture. Les pages 030 peuvent
// mesurer seulement 256 octets. Aucun passage par les E/S ou les miroirs.
bool NatFeats::transfer(uint32_t addr, void* data, size_t size, bool write, bool super, bool physical) {
    if (size > 16u * 1024 * 1024 || (size && size - 1 > UINT32_MAX - addr)) return false;
    struct Part { uint8_t* mem; size_t len; };
    std::vector<Part> parts;
    auto* bytes = static_cast<uint8_t*>(data);
    while (size) {
        uint32_t p = addr;
        if (!physical && !cpu.translate(addr, super ? 5 : 1, write, p)) return false;
        p = bus.normalizeAddress(p);
        const size_t n = std::min<size_t>(256 - (addr & 255), size);
        uint8_t* mem = nullptr;
        auto map = [&](std::vector<uint8_t>& region, uint32_t base) {
            if (p >= base && uint64_t(p - base) + n <= region.size())
                mem = region.data() + (p - base);
        };
        map(bus.ram, 0);
        map(bus.ttRam, Bus::kTtRamBase);
        if (!write) map(bus.rom, bus.romBase);
        if (!mem || (write && p < 8) || (!super && p < 0x800)) return false;
        if (write) parts.push_back({mem, n});
        else { std::memcpy(bytes, mem, n); bytes += n; }
        addr += uint32_t(n);
        size -= n;
    }
    for (auto part : parts) {
        std::memcpy(part.mem, bytes, part.len);
        bytes += part.len;
    }
    return true;
}
int32_t NatFeats::invoke(bool lookup, uint32_t sp, bool super, uint32_t cycles) {
    if (!enabled || sp > UINT32_MAX - 8) return -1;
    NfArgs a;
    a.base = sp + 4;
    a.read = [&](uint32_t addr, void* data, size_t size) {
        return !a.fault && transfer(addr, data, size, false, super, a.physical);
    };
    a.stack = [&](uint32_t addr, void* data, size_t size) {
        return !a.fault && transfer(addr, data, size, false, super, false);
    };
    a.write = [&](uint32_t addr, const void* data, size_t size) {
        return !a.fault && transfer(addr, const_cast<void*>(data), size, true, super, a.physical);
    };
    const auto value = dispatch(lookup, super, cycles, a);
    return a.fault ? -1 : value;
}
int32_t NatFeats::dispatch(bool lookup, bool super, uint32_t cycles, NfArgs& a) {
    const uint32_t arg = a[0];
    if (a.fault) return -1;
    a.base += 4;
    enum Id { Name = 1, Version, Stderr, Exit, Shutdown, Cycles, Debugger, Fast, Vdi, Clipboard, HostFS, Ethernet };
    const char* names[] = {nullptr, "NF_NAME", "NF_VERSION", "NF_STDERR", "NF_EXIT",
        "NF_SHUTDOWN", "NF_CYCLES", "NF_DEBUGGER", "NF_FASTFORWARD",
        vdi ? "FVDI" : nullptr, getText && putText ? "CLIPBRD" : nullptr,
        fs ? "HOSTFS" : nullptr, network ? "ETHERNET" : nullptr};
    // Les pointeurs du socle, du presse-papiers et d'Ethernet sont PHYSIQUES :
    // [D] ARAnyM src/include/natfeats.h:38 @ e71f71f0 (NATFEAT_PHYS_ADDR) ; [C] Linux/m68k,
    // arch/m68k/emu/natfeat.c et nfeth.c, qui passent virt_to_phys(). Un noyau logé en
    // TT-RAM a une adresse logique différente. fVDI et les structures de HostFS restent
    // logiques ([D] ARAnyM src/natfeat/hostfs.cpp:624-637 @ e71f71f0), comme tout appel en mode utilisateur : la MMU y
    // garde la protection entre processus (écart voulu avec ARAnyM).
    //
    // [C] Linux, arch/m68k/include/asm/page_mm.h (m68k_fixup_memoffset) : avant
    // paging_init, virt_to_phys() rend encore l'adresse logique, et `debug=nfcon` cherche
    // NF_STDERR à ce moment. La recherche d'un nom dit donc quelle convention est en cours :
    // celle qui trouve un service vaut pour les appels suivants. nf_init() la refait après
    // paging_init. ARAnyM n'a pas ce repli.
    const unsigned service = arg >> 20;
    if (lookup) {
        auto find = [&](bool physical) -> int32_t {
            a.physical = physical;
            a.fault = false;
            std::string name;
            if (!readString(a, arg, name, 80)) return 0;
            for (auto& c : name) if (c >= 'a' && c <= 'z') c -= 32;
            for (unsigned i = 1; i <= Ethernet; ++i)
                if (names[i] && name == names[i]) return int32_t(i << 20);
            return 0;
        };
        if (!super) return find(false);
        for (bool physical : {true, false})
            if (const int32_t id = find(physical)) {
                physicalPointers = physical;
                return id;
            }
        return 0;
    }
    a.physical = super && physicalPointers && service != Vdi && service != HostFS;
    const unsigned id = service, sub = arg & 0xfffff;
    if (id > Ethernet || !names[id]) return 0;
    if (!super && (id == Shutdown || id == HostFS || id == Ethernet)) return -36;
    switch (id) {
    case Name:
#ifdef NEOST_VERSION
        return copyText(a, a[0], a[1], sub == 1 ? "NeoST " NEOST_VERSION : "NeoST");
#else
        return copyText(a, a[0], a[1], "NeoST");
#endif
    case Version: return 0x10000;
    case Stderr: {
        std::string s;
        if (sub || !readString(a, a[0], s, 65536)) return -1;
        std::fwrite(s.data(), 1, s.size(), stderr);
        // Avertissements attendus des invités de la Workstation : une ligne d'explication sous
        // la leur, le texte de l'invité intact (cf. expectedNote). EmuTOS et le noyau écrivent
        // caractère par caractère : la ligne se reconstitue ici, bornée.
        for (char c : s) {
            if (c != '\n') {
                if (stderrLine.size() < 256) stderrLine += c;
                continue;
            }
            if (const char* note = expectedNote(stderrLine))
                std::fprintf(stderr, "[natfeats] (expected on this profile: %s)\n", note);
            stderrLine.clear();
        }
        std::fflush(stderr);
        return int32_t(s.size());
    }
    case Exit: {
        const auto status = a[0];
        if (!sub && !a.fault && !exiting) { exiting = true; exitCode = int(status); }
        return 0;
    }
    case Shutdown:
        if (sub == 1 || sub == 2) reboot = int(sub);
        else if (sub == 0 || sub == 3) exiting = true;
        return 0;
    case Cycles: return int32_t(cycles);
    case Debugger: debugger = true; return 0;
    case Fast: {
        bool old = fast;
        if (!sub) {
            bool next = a[0] != 0;
            if (!a.fault) { fast = next; if (speed) speed(fast); }
        }
        return old;
    }
    case Vdi: return vdi->call(sub, a);
    case Clipboard: return clipboard(sub, a);
    case HostFS: return fs->call(sub, a);
    case Ethernet: return ethernet(sub, a);
    default: return 0;
    }
}

int32_t NatFeats::clipboard(unsigned sub, NfArgs& a) {
    if (!sub) return 1;
    if (sub == 1) {
        const auto mode = a[1];
        if (a.fault) return -1;
        clip = mode == 1 ? Clip::Read : Clip::Write;
        buffer = clip == Clip::Read ? toGuest(getText()) : std::string();
        return 0;
    }
    if (sub == 2) {
        // aranym.xfs signale la troncature par OPEN en écriture puis CLOSE,
        // sans WRITE. Le prochain stat relit alors un fichier vide.
        if (clip == Clip::Write) putText(toHost(buffer));
        buffer.clear();
        clip = Clip::Closed;
        return 0;
    }
    const auto addr = a[1], len = a[2], pos = a[3];
    auto abortWrite = [&] {
        clip = Clip::Closed;
        buffer.clear();
        return -1;
    };
    if (a.fault) return abortWrite();
    if (sub == 3 && clip == Clip::Read) {
        if (pos >= buffer.size()) return 0;
        size_t n = std::min<size_t>(len, buffer.size() - pos);
        return a.write(addr, buffer.data() + pos, n) ? int32_t(n) : -1;
    }
    if (sub == 4 && clip == Clip::Write && pos <= buffer.size() && len <= MaxText - pos) {
        std::string part(len, 0);
        if (!a.read(addr, part.data(), len)) return abortWrite();
        buffer.resize(pos);
        buffer += part;
        return int32_t(len);
    }
    return abortWrite();
}

int32_t NatFeats::ethernet(unsigned sub, NfArgs& a) {
    if (!sub) return 5;
    if (sub == 1) return 5;
    const auto dev = a[0];
    if (a.fault) return -1;
    if (sub == 2) {
        if (!dev) return irq();
        if (dev == 1) { packet.clear(); cpu.updateIpl(); }
        return 0;
    }
    if (dev) return sub == 3 ? -15 : 0;
    if (sub == 3) { started = true; return 0; }
    if (sub == 4) {
        started = false;
        packet.clear();
        cpu.updateIpl();
        return 0;
    }
    if (sub == 5) return int32_t(packet.size());
    const auto dst = a[1], len = a[2];
    if (a.fault) return -1;
    constexpr uint8_t mac[] = {2, 0x4e, 0x53, 0x54, 0, 1};
    switch (sub) {
    case 6:
        return a.write(dst, packet.data(), std::min<size_t>(len, packet.size())) ? 0 : -1;
    case 7: {
        uint8_t frame[2048];
        if (!started || len < 14 || len > sizeof(frame) || !a.read(dst, frame, len)) return -1;
        network->send(frame, int(len));
        return 0;
    }
    case 8: return a.write(dst, mac, std::min<size_t>(len, sizeof(mac))) ? 1 : 0;
    case 9: return copyText(a, dst, len, "10.0.2.2");
    case 10: return copyText(a, dst, len, "10.0.2.15");
    case 11: return copyText(a, dst, len, "255.255.255.0");
    default: return -32;
    }
}
