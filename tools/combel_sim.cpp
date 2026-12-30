// combel_sim — simule au niveau interrupteur la netlist du COMBEL (Falcon030), extraite des photos de la puce
// par ijor (C302995 v0.1, Atari-Forum p504492). Résultats, preuves et limites : docs/COMBEL_NETLIST.md.
//
// La netlist reste hors Git (extern/datasheets/atari-forum/…/p504492/Combel_TL_Netlist.zip). Usage :
//   c++ -O2 -std=c++17 tools/combel_sim.cpp -o combel_sim
//   ./combel_sim CombelSpiceNetlist.sp timing [FF8007] [FF8006]   durées de cycle par adresse
//   ./combel_sim CombelSpiceNetlist.sp berr   [FF8007]            carte des E/S : réponse, erreur, silence
//   ./combel_sim CombelSpiceNetlist.sp regs                       bits présents, effet de /RESET et de /POR
//   ./combel_sim CombelSpiceNetlist.sp watchdog                   chien de garde selon $FF8007
//   ./combel_sim CombelSpiceNetlist.sp blitter [FF8007]           arbitrage et cadence du blitter
//   ./combel_sim CombelSpiceNetlist.sp keyclock                   KHZ500W selon TOK et TXD
//
// Délai unitaire : chaque étage de transistors compte pour un pas, sans temps réel. Un délai de porte voisin
// d'une demi-horloge peut donc décaler un résultat d'une horloge (cas connu : le blitter, voir le document).
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace {

struct Netlist {
    struct Transistor { int drain, gate, source; bool pmos; };
    std::vector<Transistor> fets;
    std::unordered_map<std::string, int> ids;
    std::vector<uint8_t> value;
    std::vector<int8_t> drive, pull;                       // -1 : rien ; sinon le niveau imposé ou rappelé
    std::vector<int> gateIdx, gateList, chanIdx, chanList; // transistors par grille, puis par canal
    std::vector<int> mark, dirty, group;
    std::vector<uint8_t> queued;
    int stamp = 0, vcc = 0, gnd = 0;

    int node(const std::string& s) { return ids.emplace(s, int(ids.size())).first->second; }
    int at(const std::string& s) const {
        const auto it = ids.find(s);
        if (it == ids.end()) { std::fprintf(stderr, "node %s not found\n", s.c_str()); std::exit(2); }
        return it->second;
    }
    void load(const char* path) {
        vcc = node("VCC"); gnd = node("GND");
        std::ifstream in(path);
        std::vector<int> pullDowns;
        for (std::string line; std::getline(in, line);) {
            if (line.empty()) continue;
            std::istringstream is(line);
            std::string name, a, b, c, bulk, model;
            if (line[0] == 'M') {
                is >> name >> a >> b >> c >> bulk >> model;
                const int d = node(a), g = node(b), s = node(c);
                fets.push_back({d, g, s, !model.empty() && model[0] == 'p'});
            } else if (line.compare(0, 2, "R_") == 0) {
                is >> name >> a >> b;
                pullDowns.push_back(node(a));
            }
        }
        if (fets.empty()) { std::fprintf(stderr, "%s: no transistor\n", path); std::exit(2); }
        const std::size_t n = ids.size();
        value.assign(n, 0); value[vcc] = 1;
        drive.assign(n, -1); pull.assign(n, -1); mark.assign(n, 0); queued.assign(n, 0);
        for (int p : pullDowns) pull[p] = 0;
        index(gateIdx, gateList, true);
        index(chanIdx, chanList, false);
    }
    void index(std::vector<int>& first, std::vector<int>& list, bool gates) const {
        first.assign(ids.size() + 1, 0);
        for (const auto& t : fets) { if (gates) ++first[t.gate + 1]; else { ++first[t.drain + 1]; ++first[t.source + 1]; } }
        for (std::size_t i = 1; i < first.size(); ++i) first[i] += first[i - 1];
        list.resize(first.back());
        std::vector<int> pos(first.begin(), first.end() - 1);
        for (int k = 0; k < int(fets.size()); ++k) {
            const auto& t = fets[k];
            if (gates) list[pos[t.gate]++] = k; else { list[pos[t.drain]++] = k; list[pos[t.source]++] = k; }
        }
    }
    void touch(int n) { if (n != vcc && n != gnd && !queued[n]) { queued[n] = 1; dirty.push_back(n); } }
    // Niveau du groupe de nœuds reliés par des transistors passants ; -1 si deux niveaux s'opposent.
    int solve(int start) {
        group.assign(1, start);
        mark[start] = ++stamp;
        bool high = false, low = false;
        int weak = -1;
        long ones = 0, zeros = 0;                          // charge retenue par un groupe isolé
        for (std::size_t k = 0; k < group.size(); ++k) {
            const int a = group[k];
            if (drive[a] == 1) high = true; else if (drive[a] == 0) low = true;
            if (pull[a] >= 0) weak = pull[a];
            (value[a] ? ones : zeros) += 1 + gateIdx[a + 1] - gateIdx[a];
            for (int i = chanIdx[a]; i < chanIdx[a + 1]; ++i) {
                const auto& t = fets[chanList[i]];
                if (t.pmos ? value[t.gate] : !value[t.gate]) continue;
                const int other = t.drain == a ? t.source : t.drain;
                if (other == vcc) high = true;
                else if (other == gnd) low = true;
                else if (mark[other] != stamp) { mark[other] = stamp; group.push_back(other); }
            }
        }
        if (high && low) return -1;
        if (high || low) return high;
        return weak >= 0 ? weak : ones > zeros;
    }
    void settle() {
        std::vector<int> now;
        std::vector<std::pair<int, int>> changes;
        for (int wave = 0; !dirty.empty(); ++wave) {
            now.swap(dirty); dirty.clear();
            for (int n : now) queued[n] = 0;
            if (wave > 2000) return;                       // boucle instable : l'état est gardé
            changes.clear();
            const int base = stamp;
            for (std::size_t i = 0; i < now.size(); ++i) {
                if (mark[now[i]] > base) continue;
                const int level = solve(now[i]);
                if (level < 0) continue;
                for (int a : group) if (value[a] != level) changes.push_back({a, level});
                if (wave > 600 && !changes.empty()) { for (int n : now) touch(n); break; }   // un groupe à la fois
            }
            for (const auto& c : changes) value[c.first] = uint8_t(c.second);
            for (const auto& c : changes)
                for (int i = gateIdx[c.first]; i < gateIdx[c.first + 1]; ++i) {
                    touch(fets[gateList[i]].drain); touch(fets[gateList[i]].source);
                }
        }
    }
    void set(int n, int level) { if (drive[n] != level) { drive[n] = int8_t(level); touch(n); } }
    int get(int n) const { return value[n]; }
};

// Carte du Falcon autour du COMBEL : U62, U63, U67 et U68 (relevé des GAL par L. Amsdon), et un 68030 réduit à
// son cycle asynchrone ([B] MC68030 UM § 7.3.1). Rappels du bus : [B] schéma C303007-001 rév. L, feuille 2.
struct Falcon {
    Netlist n;
    std::array<int, 24> A{};
    std::array<int, 16> D{};
    std::array<int, 3> FC{};
    int AS, UDS, LDS, RW, DTACK, BERR, CLK, CPUCLK, VPA, VMA, R8006;
    long halves = 0;                                       // demi-périodes de 32 MHz
    int straps = 0x16;                                     // $FF8006 : RAM, attentes
    int limit = 700;                                       // horloges avant d'abandonner un cycle
    bool as = false, ds = false, write = false, berrBefore = false;
    bool dl1 = false, delayed = false, p16 = false, p12 = false;         // U63
    bool qa = false, qb = false, qc = false, qd = true, armed = false, z3a = false;   // U62 et U67
    bool dsack = false, berr = false;

    int pin(const char* s) const { return n.at(s); }
    explicit Falcon(const char* path) {
        n.load(path);
        auto up = [&](int id) { n.pull[id] = 1; };
        for (int i = 1; i < 24; ++i) up(A[i] = pin(("A" + std::to_string(i)).c_str()));
        for (int i = 0; i < 16; ++i) up(D[i] = pin(("D" + std::to_string(i)).c_str()));
        for (int i = 0; i < 3; ++i) up(FC[i] = pin(("FC" + std::to_string(i)).c_str()));
        up(AS = pin("AS")); up(UDS = pin("UDS")); up(LDS = pin("LDS")); up(RW = pin("RW"));
        up(DTACK = pin("DTACK")); up(BERR = pin("BERR")); up(pin("BR")); up(pin("BGACK")); up(VPA = pin("VPA"));
        CLK = pin("CLK"); CPUCLK = pin("CPUCLK"); VMA = pin("VMA"); R8006 = pin("R8006");
        for (const char* s : {"VMA", "SCCWAIT", "EINT7", "EINT5", "MFPINT", "BGI", "PAD0X", "PAD0Y", "PAD1X", "PAD1Y",
                              "HINT", "VINT", "TXD", "TOK"}) n.set(pin(s), 1);
        for (const char* s : {"EINT3", "EINT1", "VREQ", "TEST", "TEST2", "EVEN_ODD", "BMODE", "POR", "RESET"})
            n.set(pin(s), 0);
        n.set(CLK, 0);
        std::srand(1);
        for (std::size_t i = 2; i < n.value.size(); ++i) { n.value[i] = std::rand() & 1; n.touch(int(i)); }
        n.settle();
        clocks(200); n.set(pin("POR"), 1); clocks(64); n.set(pin("RESET"), 1); clocks(200);
    }
    void clocks(int count) { for (int i = 0; i < 2 * count; ++i) { n.set(CLK, !n.drive[CLK]); n.settle(); ++halves; } }
    void combine() {
        for (int pass = 0; pass < 4; ++pass) {
            n.set(VMA, n.get(VPA));                        // U62 recopie /VPA
            if (!write) {
                const bool sel = !n.get(R8006);
                for (int i = 0; i < 8; ++i) n.set(D[8 + i], sel ? (straps >> i) & 1 : -1);
            }
            n.settle();
            const bool vpa = !n.get(VPA), dtack = !n.get(DTACK);
            armed = (vpa && qa && !qc) || (vpa && qb && armed) || (ds && armed) || (vpa && qb && !qc && qd);
            z3a = (vpa && !qb && armed && qc) || (ds && z3a);
            dsack = as && (z3a || (delayed && dtack));
            berr = delayed && as && ((!n.get(BERR) && dtack) || p12);
        }
    }
    // Une demi-période de 32 MHz. Rend +1 ou -1 sur un front de CPUCLK.
    int step() {
        const int before = n.get(CPUCLK);
        berrBefore = !n.get(BERR);
        n.set(CLK, !n.drive[CLK]); n.settle(); ++halves;
        const int after = n.get(CPUCLK);
        if (after && !before) {
            const bool late = (p16 && berrBefore && as) || (as && p12), seen = delayed && as, next = as && dl1;
            const bool a = (!qb && !qc) || (qb && qc), b = (qa && !qc) || (!qa && qb), c = (qa && qc) || (!qa && qb);
            qa = a; qb = b; qc = c; qd = n.get(VPA);
            p12 = late; p16 = seen; delayed = next; dl1 = as;
        }
        combine();
        return after == before ? 0 : after ? 1 : -1;
    }
    void edge(int which) { while (step() != which) {} }
    struct Cycle { int clocks; int data; bool fault; bool ended; };
    // sizes : 3 = mot, 2 = octet pair, 1 = octet impair. Durée d'un AS↓ au suivant, au plus tôt.
    Cycle bus(uint32_t a, bool wr, int data = 0, int lanes = 3, int fc = 5) {
        edge(1);
        for (int i = 0; i < 16; ++i) n.set(D[i], -1);      // les données de l'écriture précédente ont tenu jusqu'ici
        write = wr;
        for (int i = 1; i < 24; ++i) n.set(A[i], (a >> i) & 1);
        for (int i = 0; i < 3; ++i) n.set(FC[i], (fc >> i) & 1);
        n.set(RW, !wr); n.settle();
        edge(-1);
        as = true; n.set(AS, 0);
        auto strobe = [&] {                                // en lecture, U62 baisse les deux
            ds = true;
            if ((lanes & 2) || !wr) n.set(UDS, 0);
            if ((lanes & 1) || !wr) n.set(LDS, 0);
            n.settle();
        };
        if (wr) { for (int i = 0; i < 16; ++i) n.set(D[i], (data >> i) & 1); n.settle(); } else strobe();
        combine();
        Cycle r{0, 0, false, false};
        for (bool seen = false; r.clocks < limit;) {
            const bool ok = dsack, bad = berr;
            if (step() != -1) continue;
            if (++r.clocks == 1 && wr) strobe();
            if (seen) { r.ended = true; if (bad) r.fault = true; break; }   // erreur tardive : UM § 7.5.1
            if (ok || bad) { seen = true; r.fault = bad && !ok; }
        }
        for (int i = 0; i < 16; ++i) r.data |= n.get(D[i]) << i;
        as = ds = false;
        n.set(AS, -1); n.set(UDS, -1); n.set(LDS, -1); n.settle();
        ++r.clocks;
        return r;
    }
    int read(uint32_t a) { return bus(a, false).data; }
    void control(int v) { bus(0xFF8006, true, v, 1); read(0xFF8006); }   // la lecture fait copier les ponts
};

std::string verdict(const Falcon::Cycle& c) {
    return (!c.ended ? "none" : c.fault ? "BERR" : "ok") + (c.ended ? std::to_string(c.clocks) : std::string());
}

void timing(Falcon& f, int ctl, int straps) {
    f.straps = straps; f.control(ctl); f.limit = 40;
    static const std::pair<uint32_t, const char*> spots[] = {
        {0x001000, "ST-RAM"}, {0x800000, "RAM above the fitted size"}, {0xE00000, "ROM"}, {0xFA0000, "cartridge"},
        {0xF00000, "IDE"}, {0xFF8006, "COMBEL registers"}, {0xFF8240, "VIDEL"}, {0xFF8800, "PSG"},
        {0xFF8960, "RTC address"}, {0xFF8962, "RTC data"}, {0xFF8A00, "blitter"}, {0xFF8C80, "SCC"},
        {0xFF9202, "joypads"}, {0xFFFC00, "ACIA"}, {0xFFFE00, "undecoded"}, {0xFF8600, "SDMA hole"}};
    std::printf("$FF8007=%02X $FF8006=%02X, CPU clocks per bus cycle\n", ctl, straps);
    for (const auto& s : spots) {
        std::map<std::string, int> rd, wr;
        const int tries = s.first == 0xFF8600 ? 1 : 12;
        for (int i = 0; i < tries; ++i) {
            ++rd[verdict(f.bus(s.first, false))];
            f.clocks(1 + i % 5);                           // balaye les phases des horloges lentes
            if (s.first != 0xFF8006) ++wr[verdict(f.bus(s.first, true))];
        }
        std::printf("  %-26s read", s.second);
        for (const auto& k : rd) std::printf(" %s", k.first.c_str());
        std::printf("   write");
        for (const auto& k : wr) std::printf(" %s", k.first.c_str());
        std::puts("");
    }
}

void faultMap(Falcon& f, int ctl) {
    f.control(ctl); f.limit = 22;
    std::string last; uint32_t from = 0xFF8000;
    std::printf("$FF8007=%02X, even bytes read in the I/O area\n", ctl);
    for (uint32_t a = 0xFF8000; a <= 0x1000000; a += 2) {
        std::string k = "end";
        if (a < 0x1000000) { const auto c = f.bus(a, false, 0, 2); k = !c.ended ? "none" : c.fault ? "BERR" : "ok"; }
        if (k != last) { if (!last.empty()) std::printf("  %06X-%06X %s\n", from, a - 1, last.c_str()); from = a; last = k; }
    }
}

void registers(Falcon& f) {
    static const uint32_t regs[] = {0xFF8000, 0xFF8006, 0xFF800C, 0xFF8200, 0xFF8202, 0xFF8204, 0xFF8206, 0xFF8208,
                                    0xFF820C, 0xFF820E, 0xFF8210, 0xFF8A00, 0xFF8A20, 0xFF8A24, 0xFF8A3A};
    std::puts("address  cold  FFFF  0000");
    for (uint32_t r : regs) {
        const int cold = f.read(r);
        f.bus(r, true, 0xFFFF); const int ones = f.read(r);
        f.bus(r, true, 0x0000); const int zeros = f.read(r);
        std::printf("%06X   %04X  %04X  %04X\n", r, cold, ones, zeros);
    }
    f.bus(0xFF8006, true, 0xFF, 1);
    std::printf("$FF8006 with $FF8007=FF: %04X\n", f.read(0xFF8006));
    f.n.set(f.pin("RESET"), 0); f.clocks(200); f.n.set(f.pin("RESET"), 1); f.clocks(200);
    std::printf("after /RESET:            %04X\n", f.read(0xFF8006));
    f.n.set(f.pin("POR"), 0); f.n.set(f.pin("RESET"), 0); f.clocks(200);
    f.n.set(f.pin("POR"), 1); f.clocks(64); f.n.set(f.pin("RESET"), 1); f.clocks(200);
    std::printf("after /POR and /RESET:   %04X\n", f.read(0xFF8006));
}

void watchdog(Falcon& f) {
    for (int ctl : {0x25, 0xA5, 0x24, 0xA4, 0x05}) {
        f.control(ctl);
        std::printf("$FF8007=%02X  $FF8600: %s  $FFFE00: %s\n", ctl, verdict(f.bus(0xFF8600, false)).c_str(),
                    verdict(f.bus(0xFFFE00, false)).c_str());
    }
}

void blitter(Falcon& f, int ctl) {
    f.control(ctl);
    auto w = [&](int o, int v) { f.bus(0xFF8A00u + unsigned(o), true, v); };
    w(0x20, 2); w(0x22, 2); w(0x24, 1); w(0x26, 0); w(0x28, 0xFFFF); w(0x2A, 0xFFFF); w(0x2C, 0xFFFF);
    w(0x2E, 2); w(0x30, 2); w(0x32, 2); w(0x34, 0); w(0x36, 4); w(0x38, 1); w(0x3A, 0x0203);
    f.bus(0xFF8A3C, true, 0xC000, 2);                      // BUSY et HOG
    f.edge(1);
    for (int d : f.D) f.n.set(d, -1);
    f.n.set(f.RW, -1); f.write = false; f.n.settle();
    const int BR = f.pin("BR"), BGI = f.pin("BGI"), BGACK = f.pin("BGACK");
    int br = 1, ack = 1, strobe = 1, clk = 0, asked = -1, last = -1;
    std::printf("$FF8007=%02X, 4 words copied, CPU clocks\n", ctl);
    for (int i = 0; i < 4000; ++i) {
        if (f.step() == 1) ++clk;
        const char* half = f.n.get(f.CPUCLK) ? "" : ".5";
        if (f.n.get(BR) != br) { br = !br; std::printf("  %d%s BR %d\n", clk, half, br); if (!br) asked = clk; }
        if (asked >= 0 && clk == asked + 3) {              // le 68030 accorde et lâche le bus
            asked = -1; f.n.set(BGI, 0);
            for (int k = 1; k < 24; ++k) f.n.set(f.A[k], -1);
            for (int fc : f.FC) f.n.set(fc, -1);
            f.n.settle();
        }
        if (f.n.get(BGACK) != ack) {
            ack = !ack; std::printf("  %d%s BGACK %d\n", clk, half, ack);
            if (!ack) { f.n.set(BGI, 1); f.n.settle(); last = clk; } else break;
        }
        if (f.n.get(f.AS) != strobe) {
            strobe = !strobe;
            if (!strobe) {
                uint32_t a = 0;
                for (int k = 1; k < 24; ++k) a |= uint32_t(f.n.get(f.A[k])) << k;
                std::printf("  %d%s AS falls, +%d, %s %06X\n", clk, half, clk - last, f.n.get(f.RW) ? "read" : "write", a);
                last = clk;
            }
        }
    }
}

void keyClock(Falcon& f) {
    const int tok = f.pin("TOK"), txd = f.pin("TXD"), gated = f.pin("KHZ500W");
    for (int v : {3, 1, 0, 2}) {
        f.n.set(tok, v >> 1); f.n.set(txd, v & 1); f.n.settle();
        f.clocks(64);
        int edges = 0;
        for (int i = 0, was = f.n.get(gated); i < 1280; ++i) { f.step(); if (f.n.get(gated) != was) { was = !was; ++edges; } }
        std::printf("TOK=%d TXD=%d  KHZ500W: %d edges in 20 us\n", v >> 1, v & 1, edges);
    }
}

}  // namespace

int main(int argc, char** argv) {
    const std::string mode = argc > 2 ? argv[2] : "";
    const int ctl = argc > 3 ? int(std::strtol(argv[3], nullptr, 16)) : 0x25;
    const int straps = argc > 4 ? int(std::strtol(argv[4], nullptr, 16)) : 0x16;
    if (mode != "timing" && mode != "berr" && mode != "regs" && mode != "watchdog" && mode != "blitter" && mode != "keyclock") {
        std::fprintf(stderr, "usage: %s NETLIST.sp timing|berr|regs|watchdog|blitter|keyclock [FF8007] [FF8006]\n", argv[0]);
        return 2;
    }
    Falcon f(argv[1]);
    if (mode == "timing") timing(f, ctl, straps);
    else if (mode == "berr") faultMap(f, ctl);
    else if (mode == "regs") registers(f);
    else if (mode == "watchdog") watchdog(f);
    else if (mode == "blitter") blitter(f, ctl);
    else keyClock(f);
    return 0;
}
