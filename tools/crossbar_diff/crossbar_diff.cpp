// =============================================================================
//  crossbar_diff.cpp — banc différentiel Crossbar NeoST ↔ Hatari crossbar.c @ a03cd7c3.
//
//  Configurations tirées au hasard (graine), en mode Falcon ($8935 ≠ 0, hors cadences
//  muettes) : 8 bits stéréo, 8 bits mono ou 16 bits stéréo, 1 à 4 pistes, piste écoutée
//  0 ou 1, horloge 25,175 ou 32 MHz, boucle ou non, interruptions $8900, enregistrement
//  en boucle locale DMA → DMA (16 bits). Les deux modèles reçoivent les mêmes écritures
//  et la même mémoire ; on compare :
//   - la suite des paires reçues par le DAC (valeurs ; 8 bits : NeoST = Hatari × 4,
//     cadrage de l'octet haut contre × 64 ; mono : voie gauche seule, Hatari décalant
//     la droite d'un octet) ;
//   - leur nombre (±2 : Hatari étale les mots sur la période, NeoST les met bout à
//     bout ; NeoST ajoute une paire nulle en fin de lecture) ;
//   - le nombre de fronts SNDINT et SOUNDINT (±2 : NeoST date la fin au fetch) ;
//   - $8901 en fin de course, et la mémoire enregistrée.
//  Écarts voulus, documentés dans src/core/Crossbar.cpp et non testés ici : cadences de
//  compatibilité STE, pistes écoutées 2-3, dates exactes, FIFO.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST. Outil de développement, non livré.
// =============================================================================
#include "core/Crossbar.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <vector>

extern "C" {
struct hx_pair { int64_t date; int16_t l, r; };
void hx_init(uint8_t* ram, uint32_t n);
void hx_reset(void);
void hx_write8(uint32_t a, uint8_t v);
void hx_run(int64_t to);
int hx_pairs(const hx_pair** p);
int hx_snd_edges(void);
int hx_tai_edges(void);
uint8_t hx_ctrl(void);
}

namespace {
constexpr uint32_t kRam = 0x40000;

struct Result { bool ok; char why[160]; };

Result runSeed(uint32_t seed, bool verbose) {
    std::mt19937 rng(seed);
    auto pick = [&](int n) { return int(rng() % uint32_t(n)); };
    std::vector<uint8_t> ramH(kRam), ramN(kRam);
    for (uint32_t i = 0x10000; i < 0x20000; ++i) ramH[i] = ramN[i] = uint8_t(rng());

    static const int kValid[] = {1, 2, 3, 4, 5, 7, 9, 11};
    const int p = kValid[pick(8)];
    const int clk = pick(2) ? 2 : 0;                 // 25,175 ou 32 MHz
    const int modeSel = pick(3);                     // 0 : 8 st, 1 : 16 st, 2 : 8 mono
    const int tracks = modeSel == 2 ? 1 : 1 + pick(4);
    const int mon = pick(std::min(tracks, 2));
    const bool loop = pick(2);
    const bool record = modeSel == 1 && pick(2);
    // Les deux canaux sur une même ligne : NeoST fait le OU, Hatari suit le dernier canal
    // qui a bougé (écart voulu) ; avec l'enregistrement, une seule source par ligne.
    uint8_t irq = uint8_t(pick(16));
    if (record) irq &= pick(2) ? 0x05 : 0x0a;
    const uint8_t mode21 = modeSel == 1 ? 0x40 : modeSel == 2 ? 0x80 : 0x00;
    const int bytesPerFrame = modeSel == 1 ? 4 * tracks : modeSel == 2 ? 1 : 2 * tracks;
    const int frames = 8 + pick(200);
    // Trame d'un nombre entier d'échantillons, paire ; mono : nombre pair d'échantillons
    // ([B] SG § 2.2.2.2). Une fin au milieu d'un échantillon est un cas limite où les deux
    // modèles diffèrent sans arbitre.
    const uint32_t len = uint32_t(bytesPerFrame * (frames + (frames & 1)));
    const uint32_t start = 0x10000 + 4 * uint32_t(pick(0x100));
    const uint32_t recStart = 0x30000;

    Crossbar x;
    x.readByte = [&](uint32_t a) { return a < kRam ? ramN[a] : uint8_t(0xff); };
    x.writeByte = [&](uint32_t a, uint8_t v) { if (a < kRam) ramN[a] = v; };
    int nSnd = 0, nTai = 0;
    x.onSndint = [&](bool, int64_t) { ++nSnd; };
    x.onSoundint = [&](bool, int64_t) { ++nTai; };
    int64_t t = 0;
    x.setClock([&] { return t; });
    hx_init(ramH.data(), kRam);
    hx_reset();
    auto w8 = [&](uint32_t a, uint8_t v) { x.write8(0xff8900 | a, v); hx_write8(0xff8900 | a, v); };
    auto w16 = [&](uint32_t a, uint16_t v) { w8(a, uint8_t(v >> 8)); w8(a + 1, uint8_t(v)); };
    auto frame = [&](uint32_t s, uint32_t e) {
        w8(0x03, uint8_t(s >> 16)); w8(0x05, uint8_t(s >> 8)); w8(0x07, uint8_t(s));
        w8(0x0f, uint8_t(e >> 16)); w8(0x11, uint8_t(e >> 8)); w8(0x13, uint8_t(e));
    };
    w8(0x35, uint8_t(p));
    w16(0x30, uint16_t(0x0009 | clk << 1));          // DMA : horloge, sans handshake, DSP déconnecté
    w16(0x32, 0x0119);                               // DAC, enregistrement, sortie ext. ← DMA ; DSP ← DMA sans handshake
    w8(0x20, uint8_t((tracks - 1) | mon << 4));
    w8(0x21, mode21);
    w8(0x00, irq);
    w8(0x36, uint8_t(tracks - 1));                   // pistes enregistrées = pistes lues
    if (record) {
        w8(0x01, 0x80);
        frame(recStart, recStart + len);
        w8(0x01, 0x00);
    }
    frame(start, start + len);
    w8(0x01, uint8_t(0x01 | (loop ? 0x02 : 0) | (record ? 0x10 : 0)));

    const double hz = (clk ? 32000000.0 : 25175000.0) / (256.0 * (p + 1));
    const int64_t unitsPerFrame = int64_t(8000000.0 / hz) + 1;
    const int64_t end = unitsPerFrame * (int64_t(len / uint32_t(bytesPerFrame)) * (loop ? 3 : 1) + 4);
    for (t = 0; t < end; ) { t = std::min(end, t + 997); x.runTo(t); hx_run(t); }

    const hx_pair* hp;
    const int nh = hx_pairs(&hp);
    const auto np = x.pendingDac();
    Result r{true, {0}};
    auto fail = [&](const char* fmt, long a, long b) {
        if (!r.ok) return;
        r.ok = false;
        std::snprintf(r.why, sizeof r.why, fmt, a, b);
    };
    int n = std::min<int>(nh, int(np.size()));
    // Mono en boucle : Hatari teste la fin de trame à chaque mot et relance la trame entre
    // le mot gauche et le mot droit du dernier échantillon, qui est perdu à chaque tour
    // (crossbar.c:1655-1722). NeoST boucle à la frontière d'échantillon : seule la
    // première trame est comparée.
    if (modeSel == 2 && loop) n = std::min<int>(n, int(len) - 1);
    for (int i = 0; i < n && r.ok; ++i) {
        const int sh = modeSel == 1 ? 0 : 2;
        const int hl = hp[i].l * (1 << sh), hr = hp[i].r * (1 << sh);
        if (np[i].left != hl) fail("pair %ld : gauche NeoST %ld", i, np[i].left);
        if (modeSel != 2 && np[i].right != hr) fail("pair %ld : droite NeoST %ld", i, np[i].right);
    }
    if (!(modeSel == 2 && loop) && std::abs(nh - int(np.size())) > 2) fail("paires : Hatari %ld NeoST %ld", nh, long(np.size()));
    const int tol = (modeSel == 2 && loop) ? 1 << 20 : 2;
    if (std::abs(hx_snd_edges() - nSnd) > tol) fail("fronts SNDINT : Hatari %ld NeoST %ld", hx_snd_edges(), nSnd);
    if (std::abs(hx_tai_edges() - nTai) > tol) fail("fronts SOUNDINT : Hatari %ld NeoST %ld", hx_tai_edges(), nTai);
    if (!loop && (hx_ctrl() & 0x01) != (x.peek8(0xff8901) & 0x01)) fail("$8901 : Hatari %ld NeoST %ld", hx_ctrl(), x.peek8(0xff8901));
    if (record && !loop && std::memcmp(&ramH[recStart], &ramN[recStart], len) != 0) fail("mémoire enregistrée différente%ld%ld", 0, 0);
    if (verbose || !r.ok)
        std::printf("seed %u : p=%d clk=%s mode=%d pistes=%d mon=%d boucle=%d enreg=%d irq=%x len=%u "
                    "paires H/N %d/%zu fronts S %d/%d T %d/%d %s%s\n",
                    seed, p, clk ? "32" : "25", modeSel, tracks, mon, loop, record, irq, len, nh,
                    np.size(), hx_snd_edges(), nSnd, hx_tai_edges(), nTai, r.ok ? "OK" : "ÉCART : ", r.why);
    return r;
}
}  // namespace

int main(int argc, char** argv) {
    uint32_t first = 1, count = 500;
    bool verbose = false;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--seeds") && i + 1 < argc) count = uint32_t(std::atoi(argv[++i]));
        else if (!std::strcmp(argv[i], "--first") && i + 1 < argc) first = uint32_t(std::atoi(argv[++i]));
        else if (!std::strcmp(argv[i], "-v")) verbose = true;
    }
    int bad = 0;
    for (uint32_t s = first; s < first + count; ++s) bad += !runSeed(s, verbose).ok;
    std::printf("crossbar_diff : %u graines, %d écart(s)\n", count, bad);
    return bad ? 1 : 0;
}
