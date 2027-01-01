// =============================================================================
//  crossbar_logic.cpp — Crossbar du Falcon030 nu (lot C) : cadences, DMA lecture et
//  enregistrement, fronts SNDINT/SOUNDINT, liaison SSI avec un vrai Dsp56001,
//  rendu, sauvegarde d'état. Mémoire simulée par un tableau ; temps en unités du
//  Scheduler (8 000 000 par seconde : 32 MHz / 4).
//
//  Attendus : les cadences et les règles de mutisme sont celles du Toolkit Falcon030
//  (Sound.7-10, Hardware.20-29) ; les dates découlent de la trame de 256·N périodes et
//  des mots bout à bout (Hardware.28). Tout le reste est calculé à la main ici.
// =============================================================================
#include "core/AudioMix.hpp"
#include "core/Machine.hpp"
#include "core/Crossbar.hpp"
#include "core/YM2149.hpp"
#include "core/StateArchive.hpp"
#include "io/Dsp56001Core.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <utility>
#include <cstring>
#include <vector>

namespace {

int g_failures = 0;

void check(const char* label, int64_t got, int64_t expected) {
    if (got == expected) return;
    ++g_failures;
    std::printf("  FAIL Crossbar %s : %lld attendu %lld\n", label, (long long)got, (long long)expected);
}

void checkNear(const char* label, double got, double expected, double tol) {
    if (std::fabs(got - expected) <= tol) return;
    ++g_failures;
    std::printf("  FAIL Crossbar %s : %.4f attendu %.4f (±%.4f)\n", label, got, expected, tol);
}

// Banc : mémoire de 64 Kio en $10000, horloge pilotée, journal des fronts.
struct Bench {
    Crossbar x;
    std::vector<uint8_t> ram = std::vector<uint8_t>(0x20000, 0);
    int64_t t = 0;
    struct Edge { bool snd; bool level; int64_t date; };
    std::vector<Edge> edges;
    Bench() {
        x.readByte = [this](uint32_t a) { return a < ram.size() ? ram[a] : uint8_t(0xff); };
        x.writeByte = [this](uint32_t a, uint8_t v) { if (a < ram.size()) ram[a] = v; };
        x.setClock([this] { return t; });
        x.onSndint = [this](bool l, int64_t d) { edges.push_back({true, l, d}); };
        x.onSoundint = [this](bool l, int64_t d) { edges.push_back({false, l, d}); };
        x.onNextEvent = [this](int64_t n) { armed.push_back(n); };
    }
    std::vector<int64_t> armed;
    void w8(uint32_t a, uint8_t v) { x.write8(0xff8900 | a, v); }
    void w16(uint32_t a, uint16_t v) { w8(a, uint8_t(v >> 8)); w8(a + 1, uint8_t(v)); }
    uint8_t r8(uint32_t a) { return x.read8(0xff8900 | a); }
    void setFrame(uint32_t start, uint32_t end, bool record = false) {
        uint8_t c = r8(0x01);
        w8(0x01, uint8_t(record ? (c | 0x80) : (c & 0x7f)));
        w8(0x03, uint8_t(start >> 16)); w8(0x05, uint8_t(start >> 8)); w8(0x07, uint8_t(start));
        w8(0x0f, uint8_t(end >> 16)); w8(0x11, uint8_t(end >> 8)); w8(0x13, uint8_t(end));
    }
    void run(int64_t to) { t = to; x.runTo(to); }
    uint32_t counter() { return uint32_t(r8(0x09)) << 16 | uint32_t(r8(0x0b)) << 8 | r8(0x0d); }
};

// ---- Cadences : registres → fréquence --------------------------------------------------
// Octets pairs au-dessus des registres d'adresse du DMA ($8902-$8912) : $00. Lockup lit le
// compteur par un mot long en $FF8908 et ne tourne sur le fer (4 Mio) qu'avec $00 dans
// l'octet de poids fort (cf. Crossbar::regRead).
void testEvenBytes() {
    Bench b;
    b.setFrame(0x051460, 0x061460);
    for (uint32_t a = 0x02; a <= 0x12; a += 2) check("octet pair $89xx du DMA", b.r8(a), 0x00);
    const uint32_t l = uint32_t(b.r8(0x08)) << 24 | uint32_t(b.r8(0x09)) << 16
                     | uint32_t(b.r8(0x0a)) << 8 | b.r8(0x0b);
    check("move.l $ffff8908 : octet fort nul", l >> 24, 0);
}

void testRates() {
    Crossbar x;
    // [B] Toolkit Sound.7 : cadence = horloge / 256 / (prescale + 1). Comparées aux tables
    // entières de Hatari (crossbar.c:214-250, arrondies ou tronquées : tolérance 1 Hz).
    static const int kH25[15] = {49170, 32780, 24585, 19668, 16390, 14049, 12292, 10927, 9834,
                                 8940, 8195, 7565, 7024, 6556, 6146};
    static const int kH32[15] = {62500, 41666, 31250, 25000, 20833, 17857, 15624, 13889, 12500,
                                 11363, 10416, 9615, 8928, 8333, 7812};
    for (int p = 1; p <= 15; ++p) {
        x.write8(0xff8935, uint8_t(p));
        x.write8(0xff8930, 0x00); x.write8(0xff8931, 0x00);   // DMA lecture sur 25,175 MHz
        Crossbar::RateInfo r = x.rate(Crossbar::DmaPlay);
        char lab[64];
        std::snprintf(lab, sizeof lab, "25 MHz p=%d", p);
        checkNear(lab, r.hz, kH25[p - 1], 1.0);
        check(lab, r.divisor, p + 1);
        x.write8(0xff8931, 0x04);                             // bits 2-1 = 10 : 32 MHz
        r = x.rate(Crossbar::DmaPlay);
        std::snprintf(lab, sizeof lab, "32 MHz p=%d", p);
        checkNear(lab, r.hz, kH32[p - 1], 1.0);
        check(lab, r.clock == Crossbar::Clock::Mhz32, 1);
        // [B] Sound.10 : p = 6, 8, 10, 12-15 invalides pour le codec → muet.
        std::snprintf(lab, sizeof lab, "muet p=%d", p);
        check(lab, x.codecMuted(), p == 6 || p == 8 || p == 10 || p >= 12);
        // ADC : jamais sur 32 MHz ([B] Hardware.20).
        check("ADC sur 25 MHz", x.rate(Crossbar::Adc).clock == Crossbar::Clock::Mhz25, 1);
    }
    // Compatibilité STE ($8935 = 0) : 25,175 MHz / 256 / 16, 8, 4, 2 ([B] Hardware.21).
    x.write8(0xff8935, 0);
    static const double kSte[4] = {25175000.0 / 4096, 25175000.0 / 2048, 25175000.0 / 1024, 25175000.0 / 512};
    for (int f = 0; f < 4; ++f) {
        x.write8(0xff8921, uint8_t(f));
        const Crossbar::RateInfo r = x.rate(Crossbar::DmaPlay);
        check("STE : drapeau", r.steCompat, 1);
        check("STE : horloge 25 MHz même si $8930 dit 32", r.clock == Crossbar::Clock::Mhz25, 1);
        checkNear("STE : cadence", r.hz, kSte[f], 0.01);
        check("STE : muet à 6,25 kHz seulement", x.codecMuted(), f == 0);
    }
    checkNear("STE 50 kHz = CLK50K", x.rate(Crossbar::DmaPlay).hz, 49169.92, 0.01);
    // Horloge externe : 22,5792 MHz / 256 / 2 = 44,1 kHz ([B] Hardware.21, « CD rate »).
    x.write8(0xff8935, 1);
    x.write8(0xff8931, 0x02);                                 // DMA : horloge externe
    x.write8(0xff8934, 1);
    check("externe absente", int64_t(x.rate(Crossbar::DmaPlay).hz), 0);
    x.setExternalClockHz(22579200);
    checkNear("externe 44,1 kHz", x.rate(Crossbar::DmaPlay).hz, 44100.0, 0.001);
}

// [B] Atari SDMA.TXT (5572072f…), l. 684-702 et 917-921, Toolkit Sound.7.
// Prédiviseur externe en octet haut. Garder la base interne différente pour
// déceler une confusion entre $8934 et $8935, y compris dans l'ordonnanceur.
void testExternalPrescale() {
    for (int p = 1; p <= 11; ++p) {
        Bench b;
        b.x.setExternalClockHz(32000000);
        b.w16(0x34, uint16_t((p << 8) | (p == 1 ? 3 : 1)));
        b.w16(0x30, 0x0003);             // DMA sur EX_CLK, sans handshake
        b.w8(0x21, 0x40);                // une piste stéréo, 16 bits
        b.setFrame(0x10000, 0x10040);
        b.w8(0x01, 1);
        const int n = p + 1;
        const auto rate = b.x.rate(Crossbar::DmaPlay);
        check("EX_CLK source", rate.clock == Crossbar::Clock::External, 1);
        check("EX_CLK divisor", rate.divisor, n);
        checkNear("EX_CLK rate", rate.hz, 125000.0 / n, 0.001);
        // 8 MHz de simulation. Une trame de 128 bits prend 64 N cycles.
        // Le premier mot droit finit au 32e bit. Comparer les intervalles
        // sans attribuer au manuel la phase du premier front.
        b.run(8 * 64 * n);
        const auto& dac = b.x.pendingDac();
        check("EX_CLK pairs", dac.size(), 8);
        for (size_t i = 1; i < dac.size(); ++i)
            check("EX_CLK spacing", dac[i].date - dac[i - 1].date, 64 * n);
    }
    Bench b;
    b.w16(0x30, 0x0003);
    b.w16(0x34, 0x0001);
    b.x.setExternalClockHz(24576000);
    check("EX_CLK off", b.x.rate(Crossbar::DmaPlay).divisor, 0);
    b.w8(0x34, 1);
    checkNear("EX_CLK DAT", b.x.rate(Crossbar::DmaPlay).hz, 48000.0, 0.001);
}

// ---- DMA lecture : rampes en mémoire → paires au DAC ---------------------------------
void testPlay16() {
    Bench b;
    // Rampe 16 bits stéréo : L = $0100·i, R = -$0100·i, 16 échantillons (64 octets).
    for (int i = 0; i < 16; ++i) {
        const uint16_t l = uint16_t(0x100 * i), r = uint16_t(-0x100 * i);
        b.ram[0x10000 + 4 * i] = uint8_t(l >> 8); b.ram[0x10001 + 4 * i] = uint8_t(l);
        b.ram[0x10002 + 4 * i] = uint8_t(r >> 8); b.ram[0x10003 + 4 * i] = uint8_t(r);
    }
    b.w8(0x35, 1);                       // N = 2
    b.w16(0x30, 0x0005);                 // DMA lecture : 32 MHz, sans handshake
    b.w8(0x21, 0x40);                    // 16 bits stéréo
    b.w8(0x00, 0x05);                    // lecture → SNDINT et SOUNDINT
    b.setFrame(0x10000, 0x10040);
    b.edges.clear();
    b.w8(0x01, 0x01);                    // lecture, sans boucle, à t = 0
    // 32 MHz, N = 2 : trame = 512 périodes = 128 unités ; mot k reçu à (k+1)·64 périodes
    // = (k+1)·16 unités. Paire DAC à la fin du mot droit : 32 + 128·i.
    check("16 bits : compteur après remplissage initial", b.counter(), 0x10020);
    b.run(4000);
    const auto dac = b.x.pendingDac();
    check("16 bits : 16 paires + retour à zéro", dac.size(), 17);
    for (int i = 0; i < 16 && i < int(dac.size()); ++i) {
        check("16 bits : date", dac[i].date, 32 + 128 * i);
        check("16 bits : gauche", dac[i].left, int16_t(0x100 * i));
        check("16 bits : droite", dac[i].right, int16_t(-0x100 * i));
    }
    if (dac.size() == 17) {
        check("16 bits : zéro une trame après", dac[16].date, 32 + 128 * 16);
        check("16 bits : zéro", dac[16].left | dac[16].right, 0);
    }
    // Fin de trame au fetch du dernier mot : remplissage par moitiés, la FIFO de 32 octets
    // réclame 16 octets après le 4ᵉ échantillon, puis après le 8ᵉ : le dernier mot est lu
    // au créneau droit de l'échantillon 7 → 7·128 + 32 = 928.
    check("16 bits : fronts", b.edges.size(), 4);
    if (b.edges.size() == 4) {
        check("début : SNDINT bas", b.edges[0].snd && !b.edges[0].level && b.edges[0].date == 0, 1);
        check("début : SOUNDINT bas", !b.edges[1].snd && !b.edges[1].level, 1);
        check("fin : SNDINT haut", b.edges[2].snd && b.edges[2].level, 1);
        check("fin : date", b.edges[2].date, 928);
    }
    check("16 bits : bit 0 de $8901 effacé", b.r8(0x01) & 1, 0);
    check("16 bits : compteur en fin", b.counter(), 0x10040);
    check("16 bits : plus d'événement", b.x.nextEvent() == INT64_MAX, 1);
    check("16 bits : échéances annoncées", b.armed.size() >= 2 && b.armed.back() == INT64_MAX, 1);
}

void testPlay8() {
    // 8 bits stéréo : un octet par créneau, octet haut du mot (gauche = octet pair).
    {
        Bench b;
        for (int i = 0; i < 32; ++i) b.ram[0x10000 + i] = uint8_t(i * 3 - 40);
        b.w8(0x35, 1); b.w16(0x30, 0x0005); b.w8(0x21, 0x00);
        b.setFrame(0x10000, 0x10020);
        b.w8(0x01, 0x01);
        b.run(16 * 128 + 200);
        const auto dac = b.x.pendingDac();
        check("8 bits stéréo : 16 paires + zéro", dac.size(), 17);
        for (int i = 0; i < 16 && i < int(dac.size()); ++i) {
            check("8 bits stéréo : gauche", dac[i].left, int16_t(int8_t(2 * i * 3 - 40) * 256));
            check("8 bits stéréo : droite", dac[i].right, int16_t(int8_t((2 * i + 1) * 3 - 40) * 256));
        }
    }
    // 8 bits mono : le même octet aux deux voies ([B] SG § 2.2.2.2).
    {
        Bench b;
        for (int i = 0; i < 32; ++i) b.ram[0x10000 + i] = uint8_t(0x80 + i);
        b.w8(0x35, 1); b.w16(0x30, 0x0005); b.w8(0x21, 0x80);
        b.setFrame(0x10000, 0x10020);
        b.w8(0x01, 0x01);
        b.run(40 * 128);
        const auto dac = b.x.pendingDac();
        check("8 bits mono : 32 paires + zéro", dac.size(), 33);
        bool ok = dac.size() == 33;
        for (int i = 0; ok && i < 32; ++i)
            ok = dac[i].left == int16_t(int8_t(0x80 + i) * 256) && dac[i].right == dac[i].left
                 && dac[i].date == 32 + 128 * i;
        check("8 bits mono : L = R = octet, une paire par trame", ok, 1);
    }
    // Multipiste : 2 pistes 16 bits, piste écoutée 1 → mots 2 et 3 de chaque trame.
    {
        Bench b;
        for (int i = 0; i < 64; ++i) { b.ram[0x10000 + 2 * i] = uint8_t(i); b.ram[0x10001 + 2 * i] = 0; }
        b.w8(0x35, 1); b.w16(0x30, 0x0005); b.w8(0x21, 0x40);
        b.w8(0x20, 0x11);                // 2 pistes, écoute piste 1 (bits 5-4)
        b.setFrame(0x10000, 0x10080);
        b.w8(0x01, 0x01);
        b.run(4 * 128 + 100);
        const auto dac = b.x.pendingDac();
        check("multipiste : 4 trames", dac.size() >= 4, 1);
        for (int i = 0; i < 4 && i < int(dac.size()); ++i) {
            check("multipiste : date du mot 3", dac[i].date, 64 + 128 * i);
            check("multipiste : gauche = mot 2", dac[i].left, int16_t((4 * i + 2) << 8));
            check("multipiste : droite = mot 3", dac[i].right, int16_t((4 * i + 3) << 8));
        }
        // Moniteur piste 2 avec 2 pistes : jamais servi (mots 4-5 absents).
    }
    // Compatibilité STE 50 kHz : 25,175 MHz, N = 2 → trame = 512 périodes de 25,175 MHz
    // = 512·320/1007 unités ; paire au mot 2 : 128·320/1007 = 40,67 → 40.
    {
        Bench b;
        b.ram[0x10000] = 0x40;
        b.w8(0x21, 0x03);                // $8935 = 0, STE 50 kHz, 8 bits stéréo
        b.setFrame(0x10000, 0x10010);
        b.w8(0x01, 0x01);
        b.run(2000);
        const auto dac = b.x.pendingDac();
        check("STE : 8 paires + zéro", dac.size(), 9);
        if (dac.size() >= 2) {
            check("STE : date paire 0", dac[0].date, 128 * 320 / 1007);
            check("STE : date paire 1", dac[1].date, (512 + 128) * 320 / 1007);
        }
    }
}

// ---- Fin de trame, boucle, lignes selon $8900 ------------------------------------------
void testLines() {
    // $8900 = 0 : lignes toujours hautes, même pendant la lecture ([NP] relayé par Hatari).
    {
        Bench b;
        b.w8(0x35, 1); b.w16(0x30, 0x0005); b.w8(0x21, 0x40);
        b.w8(0x00, 0x00);
        b.setFrame(0x10000, 0x10010);
        b.edges.clear();
        b.w8(0x01, 0x01);
        b.run(3000);
        check("$8900 = 0 : aucun front", b.edges.size(), 0);
        check("$8900 = 0 : SNDINT haut", b.x.sndint(), 1);
    }
    // Lecture vers SOUNDINT seulement ($8900 bit 2), en boucle : chaque fin de trame
    // donne un front montant puis descendant à la même date.
    {
        Bench b;
        b.w8(0x35, 1); b.w16(0x30, 0x0005); b.w8(0x21, 0x40);
        b.w8(0x00, 0x04);
        b.setFrame(0x10000, 0x10010);   // 16 octets = 4 échantillons
        b.edges.clear();
        b.w8(0x01, 0x03);               // lecture + boucle
        check("boucle : SNDINT inchangé", b.x.sndint(), 1);
        b.run(10 * 128);
        int rise = 0, fall = 0;
        bool pairs = true;
        for (size_t i = 0; i < b.edges.size(); ++i) {
            if (b.edges[i].snd) { pairs = false; continue; }
            if (b.edges[i].level) {
                ++rise;
                pairs = pairs && i + 1 < b.edges.size() && !b.edges[i + 1].level
                        && b.edges[i + 1].date == b.edges[i].date;
            } else ++fall;
        }
        check("boucle : SOUNDINT seul, fronts appariés", pairs, 1);
        check("boucle : fronts descendants = montants + 1", fall, rise + 1);
        check("boucle : toujours en marche", b.x.playing(), 1);
        // [NP] La boucle est figée au départ : effacer le bit 1 n'arrête pas la boucle.
        b.w8(0x01, 0x01);
        const size_t n0 = b.edges.size();
        b.run(30 * 128);
        check("boucle figée : la lecture continue", b.x.playing(), 1);
        check("boucle figée : nouveaux fronts", b.edges.size() > n0, 1);
        // Arrêt par le CPU : ligne au repos tout de suite.
        b.w8(0x01, 0x00);
        check("arrêt CPU : SOUNDINT haut", b.x.soundint(), 1);
        check("arrêt CPU : $8901", b.r8(0x01), 0);
    }
    // Enregistrement vers SNDINT (bit 1) : la lecture ne touche pas la ligne.
    {
        Bench b;
        b.w8(0x35, 1); b.w16(0x30, 0x0005); b.w8(0x21, 0x40);
        b.w8(0x00, 0x02);
        b.setFrame(0x10000, 0x10010);
        b.w8(0x01, 0x01);
        check("lecture seule : SNDINT haut (bit 0 à 0)", b.x.sndint(), 1);
        b.w8(0x01, 0x11);
        check("enregistrement : SNDINT bas", b.x.sndint(), 0);
    }
}

// ---- Enregistrement --------------------------------------------------------------------
void testRecord() {
    // ADC → DMA enregistrement, 16 bits stéréo, rampe fournie par adcInput.
    {
        Bench b;
        int n = 0;
        b.x.adcInput = [&](int64_t, int16_t& l, int16_t& r) { l = int16_t(0x1000 + n); r = int16_t(-n); ++n; };
        b.w8(0x35, 1);                   // ADC sur 25,175 MHz, N = 2
        b.w16(0x32, 0x0007);             // DMA enregistrement ← ADC (bits 2-1 = 11), sans handshake
        b.w8(0x21, 0x40);
        b.w8(0x00, 0x02);                // enregistrement → SNDINT
        b.setFrame(0x10100, 0x10140, true);   // 64 octets = 16 échantillons
        b.edges.clear();
        b.w8(0x01, 0x10);
        check("enreg. : SNDINT bas au départ", b.x.sndint(), 0);
        // Trame 25,175 MHz N = 2 : 512 périodes = 162,7 unités ; 3 trames = 488 unités.
        b.run(int64_t(3) * 512 * 320 / 1007 + 1);
        // 3 échantillons = 12 octets en FIFO, rien encore en mémoire (vidange à 16).
        b.w8(0x01, 0x90);                // sélection du jeu enregistrement (bit 7), RE tenu
        check("enreg. : compteur en retard de la FIFO", b.counter(), 0x10100);
        b.run(int64_t(16) * 512 * 320 / 1007 + 1);
        bool ok = true;
        for (int i = 0; i < 16; ++i) {
            const uint16_t l = uint16_t(0x1000 + i), r = uint16_t(-i);
            ok = ok && b.ram[0x10100 + 4 * i] == (l >> 8) && b.ram[0x10101 + 4 * i] == (l & 0xff)
                 && b.ram[0x10102 + 4 * i] == (r >> 8) && b.ram[0x10103 + 4 * i] == (r & 0xff);
        }
        check("enreg. : 16 échantillons en mémoire", ok, 1);
        check("enreg. : RE effacé par le matériel", b.r8(0x01) & 0x10, 0);
        check("enreg. : SNDINT revenu haut", b.x.sndint(), 1);
        check("enreg. : rien au-delà de la fin", b.ram[0x10140], 0);
        // Fin de trame avec le dernier octet reçu : 16ᵉ échantillon, mot droit, à
        // 15·512 + 128 périodes.
        check("enreg. : date de fin", b.edges.size() == 2 ? b.edges[1].date : -1,
              (int64_t(15) * 512 + 128) * 320 / 1007);
    }
    // Arrêt par le CPU : la FIFO est vidée en mémoire ([B] Sound.6).
    {
        Bench b;
        b.x.adcInput = [](int64_t, int16_t& l, int16_t& r) { l = 0x1234; r = 0x5678; };
        b.w8(0x35, 1); b.w16(0x32, 0x0007); b.w8(0x21, 0x40);
        b.setFrame(0x10100, 0x10200, true);
        b.w8(0x01, 0x90);
        b.run(int64_t(2) * 512 * 320 / 1007 + 1);   // 2 échantillons = 8 octets en FIFO
        check("vidange : rien en mémoire avant l'arrêt", b.ram[0x10100], 0);
        b.w8(0x01, 0x80);
        check("vidange : 8 octets écrits", b.ram[0x10100] == 0x12 && b.ram[0x10107] == 0x78, 1);
        check("vidange : compteur", b.counter(), 0x10108);
    }
    // DMA lecture → DMA enregistrement (copie), 8 bits stéréo.
    {
        Bench b;
        for (int i = 0; i < 32; ++i) b.ram[0x10000 + i] = uint8_t(0xa0 + i);
        b.w8(0x35, 1); b.w16(0x30, 0x0005);
        b.w16(0x32, 0x0001);             // DMA enregistrement ← DMA lecture
        b.w8(0x21, 0x00);
        b.setFrame(0x10200, 0x10240, true);   // enregistrement toujours en 16 bits ([B] SDMA.TXT)
        b.setFrame(0x10000, 0x10020, false);
        b.w8(0x01, 0x11);
        b.run(40 * 128);
        bool ok = true;
        for (int i = 0; i < 32; ++i)
            ok = ok && b.ram[0x10200 + 2 * i] == uint8_t(0xa0 + i) && b.ram[0x10201 + 2 * i] == 0;
        check("copie DMA → DMA : octets rangés en mots", ok, 1);
        check("copie DMA → DMA : enregistrement fini", b.x.recording(), 0);
    }
}

// ---- DSP ↔ Crossbar par SSI -------------------------------------------------------------
namespace enc {
constexpr uint32_t movepImm(int pp) { return 0x084080 | 0x8000 | 0x34 << 8 | uint32_t(pp & 0x3f); }
constexpr uint32_t movepReg(bool toPp, int reg, int pp) {
    return 0x084000 | (toPp ? 0x8000u : 0u) | uint32_t(reg & 0x3f) << 8 | uint32_t(pp & 0x3f);
}
constexpr uint32_t jclrPp(int pp, int bit) { return 0x0a8080 | uint32_t(pp & 0x3f) << 8 | uint32_t(bit & 31); }
constexpr uint32_t jmp(int a) { return 0x0c0000 | uint32_t(a & 0xfff); }
}  // namespace enc

void loadCopyProgram(Dsp56001& d) {
    // Recopie RX → TX : CRA WL = 16 bits, CRB TE + RE, mode normal ; attente de RDF
    // (SR bit 7, [B] UM § 11.3.2.3), lecture de RX, écriture dans TX, boucle.
    const uint32_t prog[] = {
        enc::movepImm(0x2c), 0x004000,
        enc::movepImm(0x2d), 0x003000,
        enc::jclrPp(0x2e, 7), 0x000004,
        enc::movepReg(false, dsp56k::DSP_REG_A, 0x2f),
        enc::movepReg(true, dsp56k::DSP_REG_A, 0x2f),
        enc::jmp(4),
    };
    uint16_t at = 0;
    for (uint32_t w : prog) d.poke(Dsp56001::P, at++, w);
    // PCC : broches du SSI, PC4 en E/S (demande de handshake) ; sans elles le SSI reste en
    // reset individuel ([B] UM § 11.3.5).
    d.poke(Dsp56001::X, 0xffe1, 0x1e8);
}

void testDspLink() {
    Bench b;
    Dsp56001 dsp;
    dsp.skipBootstrap();
    loadCopyProgram(dsp);
    b.x.attachDsp(&dsp, [&](int64_t date) { dsp.runUntil(uint64_t(date) * Dsp56001::kCyclesPerBusUnit); });
    // Lecture 16 bits stéréo → réception DSP ; émission DSP → DMA enregistrement.
    // Les deux sources sur 32 MHz, N = 2 : un mot toutes les 16 unités = 64 cycles DSP.
    for (int i = 0; i < 32; ++i) {
        const uint16_t w = uint16_t(0x1111 * (i % 15) + i);
        b.ram[0x10000 + 2 * i] = uint8_t(w >> 8);
        b.ram[0x10001 + 2 * i] = uint8_t(w);
    }
    b.w8(0x35, 1);
    b.w16(0x30, 0x00d5);   // DSP : connecté, 32 MHz, sans handshake ; DMA : 32 MHz, sans handshake
    b.w16(0x32, 0x009b);   // réception DSP ← DMA (connectée) ; DMA enregistrement ← DSP
    b.w8(0x21, 0x40);
    b.setFrame(0x10100, 0x10140, true);
    b.setFrame(0x10000, 0x10040, false);
    b.w8(0x01, 0x11);
    b.run(30 * 128);
    // [B] UM § 11.3.2.3.7 : l'émission se charge au DÉBUT de son créneau, la réception
    // n'est complète qu'à la fin. Avec deux mots bout à bout, le chargement du mot 1 tombe
    // avec la réception du mot 0 : le programme de recopie n'a pas encore vu ce mot. Le
    // mot émis à chaque créneau est donc le dernier mot reçu AVANT le début du créneau :
    // le mot 1 de la trame précédente, deux fois (0 au départ, TX initial).
    auto recWord = [&](int i) { return b.ram[0x10100 + 2 * i] << 8 | b.ram[0x10101 + 2 * i]; };
    auto playWord = [&](int i) { return i < 0 ? 0 : b.ram[0x10000 + 2 * i] << 8 | b.ram[0x10001 + 2 * i]; };
    bool ok = true;
    for (int i = 0; i < 32; ++i) ok = ok && recWord(i) == playWord(2 * (i / 2) - 1);
    check("SSI : DMA → DSP → DMA, émission chargée au début du créneau", ok, 1);
    if (!ok)
        for (int i = 0; i < 8; ++i)
            std::printf("    rec[%d] = $%04x, play[%d] = $%04x\n", i, recWord(i), i, playWord(i));
    check("SSI : enregistrement fini", b.x.recording(), 0);

    // Handshake DMA lecture → DSP : après une demande (PC4), un seul mot passe par demande.
    // À 25,175 MHz, puis à 32 MHz où le DSP reçoit les mots décalés de deux bits ([D] Hatari,
    // lecteur MPEG de nocrew) dès que la liaison est établie, le premier mot absorbé ([C]
    // Lockup, cf. Crossbar::slotDmaPlay).
    for (int clk32 = 0; clk32 < 2; ++clk32) {
        Bench h;
        Dsp56001 d2;
        d2.skipBootstrap();
        loadCopyProgram(d2);
        h.x.attachDsp(&d2, [&](int64_t date) { d2.runUntil(uint64_t(date) * Dsp56001::kCyclesPerBusUnit); });
        for (int i = 0; i < 64; ++i) h.ram[0x10000 + i] = uint8_t(i);
        h.w8(0x35, 1);
        h.w16(0x30, clk32 ? 0x0084 : 0x0080);   // DSP connecté ; DMA 25 ou 32 MHz, handshake
        h.w16(0x32, 0x0080);   // réception DSP ← DMA, connectée, handshake ($8932 bits 6-4 = 0)
        h.w8(0x21, 0x40);
        h.setFrame(0x10000, 0x10040);
        h.w8(0x01, 0x01);
        // Mot k de la rampe : (2k) << 8 | (2k + 1) ; le DSP le reçoit cadré à gauche (WL 16).
        auto word = [](int k) { return uint16_t((2 * k) << 8 | (2 * k + 1)); };
        auto dspA1 = [&] {
            d2.runUntil(uint64_t(h.t) * Dsp56001::kCyclesPerBusUnit);
            return int64_t(d2.reg(dsp56k::DSP_REG_A1));
        };
        // Mot k vu par le DSP : la rampe à 25 MHz ; à 32 MHz (mot k − 1 << 2) | (mot k >> 14),
        // le mot 0 n'étant jamais livré seul.
        auto seen = [&](int k) {
            return clk32 ? uint16_t((word(k - 1) << 2) | (word(k) >> 14)) : word(k);
        };
        // Avant toute demande le flux est continu (2 mots par trame).
        h.run(200);
        const int64_t a0 = dspA1();
        int k0 = -1;
        for (int k = clk32; k < 32 && k0 < 0; ++k)
            if (a0 == int64_t(seen(k)) << 8) k0 = k;
        check("handshake : flux continu avant la demande", k0 >= 0, 1);
        check("handshake : plusieurs mots déjà passés", k0 >= 2, 1);
        h.x.dspSsiPlayRequest();               // le DSP réclame un mot (PC4)
        h.run(1200);
        const int64_t a1 = dspA1();
        h.x.dspSsiPlayRequest();
        h.run(1400);
        const int64_t a2 = dspA1();
        if (!clk32) {
            check("handshake 25 MHz : un seul mot par demande", a1, int64_t(word(k0 + 1)) << 8);
            check("handshake 25 MHz : mot suivant", a2, int64_t(word(k0 + 2)) << 8);
        } else {
            check("handshake 32 MHz : décalage de deux bits (1)", a1, int64_t(seen(k0 + 1)) << 8);
            check("handshake 32 MHz : décalage de deux bits (2)", a2, int64_t(seen(k0 + 2)) << 8);
        }
        // Continu, 1 200 unités de plus auraient vidé la trame (fin à $10040).
        check("handshake : flux tenu", h.counter(), 0x10020);
    }

    // Seconde lecture sur la liaison décalée (handshake vers le DSP à 32 MHz) restée établie :
    // elle recommence comme la première, son premier mot remplit le registre. Avant le
    // 2026-12-05, le DSP recevait d'abord (0 << 2) | (mot 0 >> 14), les zéros de la vidange
    // de la lecture précédente (cf. Crossbar::startPlay, [F] au-delà de la première lecture).
    {
        Bench h;
        Dsp56001 d2;
        d2.skipBootstrap();
        loadCopyProgram(d2);
        h.x.attachDsp(&d2, [&](int64_t date) { d2.runUntil(uint64_t(date) * Dsp56001::kCyclesPerBusUnit); });
        for (int i = 0; i < 64; ++i) h.ram[0x10000 + i] = uint8_t(i);
        const uint16_t b0 = 0xC3A5, b1 = 0x5A3C;
        h.ram[0x10100] = uint8_t(b0 >> 8); h.ram[0x10101] = uint8_t(b0);
        for (int i = 2; i < 64; i += 2) { h.ram[0x10100 + i] = uint8_t(b1 >> 8); h.ram[0x10101 + i] = uint8_t(b1); }
        h.w8(0x35, 1);
        h.w16(0x30, 0x0084);   // DSP connecté ; DMA 32 MHz, handshake
        h.w16(0x32, 0x0080);   // réception DSP ← DMA, connectée, handshake
        h.w8(0x21, 0x40);
        h.setFrame(0x10000, 0x10040);
        h.w8(0x01, 0x01);
        h.run(3000);           // première lecture jouée en entier (flux continu), puis vidange
        h.setFrame(0x10100, 0x10140);
        h.x.dspSsiPlayRequest();
        h.w8(0x01, 0x01);      // seconde lecture, liaison inchangée
        h.run(4200);
        d2.runUntil(uint64_t(h.t) * Dsp56001::kCyclesPerBusUnit);
        const int64_t first = int64_t(uint16_t((b0 << 2) | (b1 >> 14))) << 8;
        check("handshake 32 MHz : seconde lecture, premier mot = (mot 0 << 2) | (mot 1 >> 14)",
              int64_t(d2.reg(dsp56k::DSP_REG_A1)), first);
    }
}

// Handshake sans aucun appel manuel au DSP : il n'avance que lorsque le Crossbar le
// synchronise (comme dans la machine, hors accès hôte et VBL). Le programme réclame un mot
// (PC4), attend RDF, lit RX, recommence. Chaque créneau doit synchroniser le DSP AVANT de
// lire le drapeau de demande, sinon la demande suivante n'est jamais vue (relecture
// 2026-12-04 : ~1 mot par trame vidéo dans la machine, ici 1 mot en tout).
void testDspHandshakeLazy() {
    Bench h;
    Dsp56001 d;
    d.skipBootstrap();
    d.poke(Dsp56001::X, 0xffe1, 0x1e8);   // PCC : SSI, PC4 en E/S (handshake)
    const uint32_t prog[] = {
        enc::movepImm(0x2c), 0x004000,          // CRA : WL 16 bits
        enc::movepImm(0x2d), 0x003000,          // CRB : TE + RE
        enc::movepImm(0x23), 0x000010,          // PCDDR : PC4 en sortie (handshake)
        enc::movepImm(0x25), 0x000010,          // 6 : PCD bit 4 = demande d'un mot
        enc::jclrPp(0x2e, 7), 0x000008,         // 8 : attendre RDF
        enc::movepReg(false, dsp56k::DSP_REG_A, 0x2f),   // 10 : lire RX
        enc::jmp(6),
    };
    uint16_t at = 0;
    for (uint32_t w : prog) d.poke(Dsp56001::P, at++, w);
    int syncs = 0;
    h.x.attachDsp(&d, [&](int64_t date) {
        ++syncs;
        d.runUntil(uint64_t(date) * Dsp56001::kCyclesPerBusUnit);
    });
    for (int i = 0; i < 0x400; ++i) h.ram[0x10000 + i] = uint8_t(i);
    h.w8(0x35, 1);
    h.w16(0x30, 0x0080);   // DSP connecté ; DMA 25 MHz, handshake
    h.w16(0x32, 0x0080);   // réception DSP ← DMA, connectée, handshake
    h.w8(0x21, 0x40);
    h.setFrame(0x10000, 0x10400);
    h.w8(0x01, 0x01);
    h.run(2000);
    const uint32_t c0 = h.counter();
    h.run(12000);
    const uint32_t c1 = h.counter();
    // 25,175 MHz / 256 / 2 = 49,2 kHz stéréo : une trame de deux créneaux toutes les
    // ~163 unités, donc ~122 créneaux en 10 000 unités, un mot de 16 bits par demande et
    // par créneau (mesuré : 120 mots ; 0 avant la correction).
    check("handshake paresseux : le DMA avance mot après mot", (c1 - c0) >= 2 * 100, 1);
    check("handshake paresseux : pas plus d'un mot par créneau", (c1 - c0) <= 2 * 124, 1);
}

// Demande de handshake TENUE : le DSP lève PC4 une seule fois, attend deux mots sans réécrire
// PCD, puis baisse PC4 (la forme du mixeur de Lockup, Mystic Bytes 2018, P:$26-$31).
// [B] Toolkit Hardware.29 : la source échantillonne la synchro à la fin de chaque mot et
// en envoie un autre tant qu'elle est haute. Avant la correction (un mot par écriture,
// comme Hatari), le second mot n'arrivait jamais : PC restait sur l'attente.
void testDspHandshakeHeld() {
    Bench h;
    Dsp56001 d;
    d.skipBootstrap();
    d.poke(Dsp56001::X, 0xffe1, 0x1e8);   // PCC : SSI, PC4 en E/S (handshake)
    constexpr uint32_t bclrPd4 = 0x0a8000 | 0x25 << 8 | 4;      // bclr #4,x:$ffe5
    const uint32_t prog[] = {
        enc::movepImm(0x2c), 0x004000,          // 0 : CRA : WL 16 bits
        enc::movepImm(0x2d), 0x003000,          // 2 : CRB : TE + RE
        enc::movepImm(0x23), 0x000010,          // 4 : PCDDR : PC4 en sortie
        enc::movepImm(0x25), 0x000010,          // 6 : PC4 haut, une seule écriture
        enc::jclrPp(0x2e, 7), 0x000008,         // 8 : attendre RDF
        enc::movepReg(false, dsp56k::DSP_REG_A, 0x2f),   // 10 : premier mot
        enc::jclrPp(0x2e, 7), 0x00000b,         // 11 : attendre RDF, PC4 toujours haut
        enc::movepReg(false, dsp56k::DSP_REG_B, 0x2f),   // 13 : second mot
        bclrPd4,                                // 14 : PC4 bas
        enc::jmp(15),                           // 15 : fin
    };
    uint16_t at = 0;
    for (uint32_t w : prog) d.poke(Dsp56001::P, at++, w);
    h.x.attachDsp(&d, [&](int64_t date) { d.runUntil(uint64_t(date) * Dsp56001::kCyclesPerBusUnit); });
    for (int i = 0; i < 0x400; ++i) h.ram[0x10000 + i] = uint8_t(i);
    h.w8(0x35, 1);
    h.w16(0x30, 0x0080);   // DSP connecté ; DMA 25 MHz, handshake
    h.w16(0x32, 0x0080);   // réception DSP ← DMA, connectée, handshake
    h.w8(0x21, 0x40);
    h.setFrame(0x10000, 0x10400);
    h.w8(0x01, 0x01);
    h.run(4000);
    d.runUntil(uint64_t(h.t) * Dsp56001::kCyclesPerBusUnit);
    check("handshake tenu : second mot reçu sans nouvelle écriture de PC4", d.pc(), 15);
    // PC4 bas : la lecture n'avance plus (au plus un mot de 4 octets, la FIFO mise à part).
    const uint32_t c0 = h.counter();
    h.run(12000);
    check("handshake tenu : flux arrêté une fois PC4 bas", h.counter() - c0 <= 4, 1);
}

// Liaison DMA → DSP en handshake à 32 MHz, forme de l'initialisation de Lockup (Mystic
// Bytes 2018, P:$7B42-$7B5C) : PC4 haut, attente, lecture, PC4 bas, deux fois ; le 68030
// réécrit la matrice APRÈS la demande du DSP. Le DSP doit lire (mot 0 << 2) | (mot 1 >> 14)
// puis (mot 1 << 2) | (mot 2 >> 14) : le premier mot de la liaison remplit le registre sans
// être livré ([C] Lockup : premier mot lu = durée du morceau en ticks, $582F, cf.
// Crossbar::slotDmaPlay). Avant le correctif : $160B (mot 0 brut, matrice réécrite → pas de
// décalage) puis $0003.
void testDspHandshakeFirstWord() {
    for (int rewrite = 0; rewrite < 2; ++rewrite) {
        Bench h;
        Dsp56001 d;
        d.skipBootstrap();
    d.poke(Dsp56001::X, 0xffe1, 0x1e8);   // PCC : SSI, PC4 en E/S (handshake)
        constexpr uint32_t bsetPd4 = 0x0a8000 | 0x25 << 8 | 0x20 | 4;   // bset #4,x:$ffe5
        constexpr uint32_t bclrPd4 = 0x0a8000 | 0x25 << 8 | 4;          // bclr #4,x:$ffe5
        const uint32_t prog[] = {
            enc::movepImm(0x2c), 0x004100,          // 0 : CRA : WL 16 bits, deux créneaux
            enc::movepImm(0x2d), 0x002808,          // 2 : CRB : RE, mode réseau (Lockup)
            enc::movepImm(0x23), 0x000010,          // 4 : PCDDR : PC4 en sortie
            bsetPd4,                                // 6 : PC4 haut
            enc::jclrPp(0x2e, 7), 0x000007,         // 7 : attendre RDF
            bclrPd4,                                // 9 : PC4 bas
            enc::movepReg(false, dsp56k::DSP_REG_A, 0x2f),   // 10 : premier mot
            bsetPd4,                                // 11
            enc::jclrPp(0x2e, 7), 0x00000c,         // 12
            bclrPd4,                                // 14
            enc::movepReg(false, dsp56k::DSP_REG_B, 0x2f),   // 15 : second mot
            enc::jmp(16),                           // 16 : fin
        };
        uint16_t at = 0;
        for (uint32_t w : prog) d.poke(Dsp56001::P, at++, w);
        h.x.attachDsp(&d, [&](int64_t date) { d.runUntil(uint64_t(date) * Dsp56001::kCyclesPerBusUnit); });
        // Les quatre premiers mots du flux de Lockup (data/2e97533c).
        const uint8_t head[] = {0x16, 0x0b, 0xc0, 0x00, 0x00, 0x00, 0x28, 0x2d};
        for (int i = 0; i < 0x400; ++i) h.ram[0x10000 + i] = i < 8 ? head[i] : uint8_t(i);
        h.w8(0x35, 1);
        h.w16(0x30, 0x0084);   // DSP connecté ; DMA 32 MHz, handshake
        h.w16(0x32, 0x0080);   // réception DSP ← DMA, connectée, handshake
        h.w8(0x21, 0x40);
        h.setFrame(0x10000, 0x10400);
        if (rewrite) {
            // Le DSP lève sa demande, puis le 68030 réécrit la matrice et lance la lecture.
            d.runUntil(200);
            h.w16(0x32, 0x0080);
        }
        h.w8(0x01, 0x01);
        h.run(4000);
        d.runUntil(uint64_t(h.t) * Dsp56001::kCyclesPerBusUnit);
        const char* l1 = rewrite ? "handshake 32 MHz, matrice réécrite : premier mot = (w0 << 2) | (w1 >> 14)"
                                 : "handshake 32 MHz : premier mot = (w0 << 2) | (w1 >> 14)";
        const char* l2 = rewrite ? "handshake 32 MHz, matrice réécrite : second mot = (w1 << 2) | (w2 >> 14)"
                                 : "handshake 32 MHz : second mot = (w1 << 2) | (w2 >> 14)";
        check(l1, int64_t(d.reg(dsp56k::DSP_REG_A1)), int64_t(0x582F) << 8);
        check(l2, int64_t(d.reg(dsp56k::DSP_REG_B1)), 0);
        check("handshake 32 MHz : programme fini", d.pc(), 16);
    }
}

// Émission chargée au début du créneau, sous une longue interruption de réception. Mode
// réseau à deux mots (la forme des lecteurs du Falcon : EPlay 1.69, dsp/mp3.a56) : TX par
// une interruption rapide (`movep r7,x:TX` puis `move (r7)+n7`), RX par une longue
// interruption de plus d'un mot (REP de 60 NOP). [B] UM § 11.3.2.3.7 et fig. 11-86 : TX
// passe dans le registre à décalage au début du créneau. Le chargement du mot 0 tombe donc
// seul en début de trame, celui du mot 1 avec la fin de réception du mot 0 ; l'émission du
// mot 0 de la trame suivante a toute la trame. Chargée à la fin du mot (avant le
// 2026-12-04), l'émission tombait avec chaque réception et manquait le mot 1 à chaque
// trame (mot répété). Le flux émis doit compter sans trou ni répétition.
// La routine de réception lit RX EN TÊTE (2026-12-05) : lu après plus d'un mot, le mot
// suivant arrive avec RDF encore posé, ROE monte et le mot est perdu ([B] UM § 11.3.2.3.6
// p. 11-83) ; sans routine en P:$000E, le programme ne s'en relève pas (cf.
// dsp56001_logic.cpp, testSsiErrors). Avant, NeoST écrasait RX sans rien dire.
void testSsiTightSlot() {
    Bench b;
    Dsp56001 d;
    d.skipBootstrap();
    auto movei = [](int reg, uint32_t v, std::vector<uint32_t>& p) {
        p.push_back(0x400000u | uint32_t((reg >> 3) & 3) << 20 | uint32_t(reg & 7) << 16 | 0xf400u);
        p.push_back(v & 0xffffff);
    };
    auto put = [&](uint16_t at, std::initializer_list<uint32_t> ws) {
        for (uint32_t w : ws) d.poke(Dsp56001::P, at++, w);
    };
    put(0x00, {0x0c0050});                                   // jmp $50
    put(0x0c, {0x0d0040, 0x000000});                         // RX : jsr $40 (longue)
    put(0x10, {enc::movepReg(true, 0x17, 0x2f), 0x204f00});  // TX : movep r7,x:TX ; move (r7)+n7
    put(0x40, {enc::movepReg(false, dsp56k::DSP_REG_A, 0x2f), // movep x:RX,a
               0x063ca0, 0x000000, 0x000004});               // rep #60 ; nop ; rti
    std::vector<uint32_t> m;
    movei(0x1f, 0x000100, m);                                // n7 = $100 : un pas par mot de 16 bits
    movei(0x17, 0x000100, m);                                // r7 = $100
    for (uint32_t w : {enc::movepImm(0x21), 0x0001f8u,       // PCC : SSI
                       enc::movepImm(0x2c), 0x004100u,       // CRA : 16 bits, 2 mots par trame
                       enc::movepImm(0x2d), 0x00f800u,       // CRB : RIE TIE RE TE, mode réseau
                       enc::movepImm(0x3f), 0x003000u,       // IPR : SSI au niveau 2
                       0x00fcb8u})                           // andi #$fc,mr
        m.push_back(w);
    const uint16_t loop = uint16_t(0x50 + m.size());
    m.push_back(enc::jmp(loop));
    uint16_t at = 0x50;
    for (uint32_t w : m) d.poke(Dsp56001::P, at++, w);
    b.x.attachDsp(&d, [&](int64_t date) { d.runUntil(uint64_t(date) * Dsp56001::kCyclesPerBusUnit); });
    for (int i = 0; i < 0x100; ++i) b.ram[0x10000 + i] = uint8_t(0x5a ^ i);
    b.w8(0x35, 1);
    b.w16(0x30, 0x00d5);   // DSP : connecté, 32 MHz ; DMA : 32 MHz ; sans handshake
    b.w16(0x32, 0x009b);   // réception DSP ← DMA ; DMA enregistrement ← DSP
    b.w8(0x21, 0x40);
    b.setFrame(0x10100, 0x10180, true);
    b.setFrame(0x10000, 0x10100, false);
    b.w8(0x01, 0x13);      // lecture en boucle, enregistrement
    b.run(80 * 128);
    auto rec = [&](int i) { return b.ram[0x10100 + 2 * i] << 8 | b.ram[0x10101 + 2 * i]; };
    int i0 = 0;
    while (i0 < 64 && rec(i0) == 0) ++i0;
    bool ok = i0 < 8;
    for (int i = i0 + 1; i < 64; ++i) ok = ok && rec(i) == rec(i - 1) + 1;
    check("SSI : émission au début du créneau, sous une longue interruption RX", ok, 1);
    if (!ok)
        for (int i = 0; i < 12; ++i) std::printf("    rec[%d] = $%04x\n", i, rec(i));
    check("SSI : ni débordement (ROE) ni sous-alimentation (TUE)", (d.peek(Dsp56001::X, 0xffee) >> 4) & 3, 0);
}

// Mode réseau à huit créneaux (CRA DC = 7) : le DSP voit TDE à chaque créneau ([B] UM
// § 11.3.2.3.7) et la matrice prend ses huit mots ; l'enregistrement sur quatre pistes
// stéréo ($8936 = 3, [B] Toolkit Sound.4 settracks) les garde tous. Une seule piste de
// lecture ($8920 = 0) : avant le 2026-12-04, deux créneaux seulement passaient.
void testSsiEightSlots() {
    Bench b;
    Dsp56001 d;
    d.skipBootstrap();
    auto put = [&](uint16_t at, std::initializer_list<uint32_t> ws) {
        for (uint32_t w : ws) d.poke(Dsp56001::P, at++, w);
    };
    put(0x00, {0x0c0050});
    put(0x10, {enc::movepReg(true, 0x17, 0x2f), 0x204f00});  // TX : movep r7,x:TX ; move (r7)+n7
    put(0x50, {0x77f400, 0x000100,                           // move #$100,n7
               0x67f400, 0x000100,                           // move #$100,r7
               enc::movepImm(0x21), 0x0001f8,                // PCC : SSI
               enc::movepImm(0x2c), 0x004700,                // CRA : 16 bits, 8 créneaux
               enc::movepImm(0x2d), 0x005800,                // CRB : TIE, TE, mode réseau
               enc::movepImm(0x3f), 0x003000,                // IPR : SSI au niveau 2
               0x00fcb8, enc::jmp(0x5d)});
    b.x.attachDsp(&d, [&](int64_t date) { d.runUntil(uint64_t(date) * Dsp56001::kCyclesPerBusUnit); });
    b.w8(0x35, 1);
    b.w16(0x30, 0x00d0);   // DSP : connecté, 32 MHz, sans handshake
    b.w16(0x32, 0x0003);   // DMA enregistrement ← DSP, sans handshake
    b.w8(0x21, 0x40);
    b.w8(0x20, 0x00);      // une piste de lecture
    b.w8(0x36, 0x03);      // quatre pistes enregistrées : huit mots
    b.setFrame(0x10000, 0x10400, true);
    b.w8(0x01, 0x90);                                    // jeu de registres d'enregistrement
    // Trame : 512 périodes de 32 MHz = 128 unités. 40 trames.
    b.run(1000);
    const uint32_t c0 = b.counter();
    b.run(1000 + 40 * 128);
    const uint32_t c1 = b.counter();
    check("SSI réseau 8 créneaux : huit mots enregistrés par trame", (c1 - c0) / 2 >= 8 * 39 && (c1 - c0) / 2 <= 8 * 41, 1);
    auto rec = [&](int i) { return b.ram[0x10000 + 2 * i] << 8 | b.ram[0x10001 + 2 * i]; };
    int i0 = 0;
    while (i0 < 64 && rec(i0) == 0) ++i0;
    bool ok = i0 < 16;
    int bad = -1;
    for (int i = i0 + 1; i < 300 && ok; ++i) if (!(ok = rec(i) == ((rec(i - 1) + 1) & 0xff))) bad = i;   // r7 sur 16 bits : $00xx
    check("SSI réseau 8 créneaux : un mot neuf par créneau, sans trou", ok, 1);
    if (!ok || (c1 - c0) / 2 < 8 * 39) {
        std::printf("    mots %u, i0 %d, écart %d, ssiNetworkSlots %u :", (c1 - c0) / 2, i0, bad, d.ssiNetworkSlots());
        for (int i = std::max(0, bad - 10); i < std::max(20, bad + 10); ++i) std::printf(" %04x", rec(i));
        std::printf("\n");
    }
}

// Créneau désactivé : l'interruption d'émission écrit TSR au lieu de TX à chaque créneau.
// [B] UM § 11.3.2.3.13 : STD en haute impédance pendant le créneau ; [B] schéma rév. A f. 8 :
// STD tiré à la masse (RP3) : la matrice enregistre des zéros. Avant le correctif (TSR ne
// faisait qu'effacer TDE, comme Hatari), le dernier TX ($1234) était réémis à chaque créneau.
// Boucle d'attente sur elle-même en P:$005B (2026-12-05) : le programme sautait en $5D et
// glissait sur des NOP jusqu'en RAM externe (15 états d'attente de BCR), où la latence
// d'interruption dépassait un mot : sous-alimentation (TUE, [B] UM § 11.3.2.3.5), vecteur
// P:$0012 vide et TSR plus jamais écrit.
void testSsiDisabledSlot() {
    Bench b;
    Dsp56001 d;
    d.skipBootstrap();
    auto put = [&](uint16_t at, std::initializer_list<uint32_t> ws) {
        for (uint32_t w : ws) d.poke(Dsp56001::P, at++, w);
    };
    put(0x00, {0x0c0050});
    put(0x10, {enc::movepImm(0x2e), 0x000000});              // TX vide : movep #0,x:TSR
    put(0x50, {enc::movepImm(0x21), 0x0001f8,                // PCC : SSI
               enc::movepImm(0x2c), 0x004100,                // CRA : 16 bits, 2 créneaux
               enc::movepImm(0x2f), 0x123400,                // TX = $1234
               enc::movepImm(0x2d), 0x005800,                // CRB : TIE, TE, mode réseau
               enc::movepImm(0x3f), 0x003000,                // IPR : SSI au niveau 2
               0x00fcb8, enc::jmp(0x5b)});
    b.x.attachDsp(&d, [&](int64_t date) { d.runUntil(uint64_t(date) * Dsp56001::kCyclesPerBusUnit); });
    b.w8(0x35, 1);
    b.w16(0x30, 0x00d0);   // DSP : connecté, 32 MHz, sans handshake
    b.w16(0x32, 0x0003);   // DMA enregistrement ← DSP, sans handshake
    b.w8(0x21, 0x40);
    b.setFrame(0x10000, 0x10400, true);
    b.w8(0x01, 0x90);
    b.run(1000 + 40 * 128);
    auto rec = [&](int i) { return b.ram[0x10000 + 2 * i] << 8 | b.ram[0x10001 + 2 * i]; };
    int n1234 = 0, other = 0;
    for (int i = 0; i < 60; ++i) {
        if (rec(i) == 0x1234) ++n1234;
        else if (rec(i) != 0) ++other;
    }
    // TX écrit avant TE : le premier créneau émet $1234, tous les suivants sont désactivés
    // (l'interruption, en RAM interne, écrit TSR bien avant le créneau suivant). Avant le
    // 2026-12-05 (boucle en $5D, cf. plus haut), jusqu'à 12 $1234 sur 60 étaient tolérés.
    check("SSI : créneaux désactivés (TSR) enregistrés à zéro", n1234 <= 1 && other == 0, 1);
    check("SSI : TSR à temps, pas de sous-alimentation (TUE)", (d.peek(Dsp56001::X, 0xffee) >> 4) & 1, 0);
    if (n1234 > 1 || other) {
        std::printf("    ");
        for (int i = 0; i < 16; ++i) std::printf(" %04x", rec(i));
        std::printf("\n");
    }
}

// Voies du DAC alimenté par le DSP, mode réseau à deux créneaux, émission lancée par TIE et
// TE alors que TDE vaut 1 (reset), sans TX écrit d'avance : la séquence de Lockup ($7B65-$7B66,
// CRB $6808 puis $7808) et de Hmmm ($7B5E, CRB $5800). [B] DSP56000/DSP56001 UM 1990
// § 11.3.2.2.14 p. 11-81 : « The DSP will be interrupted when TIE and the TDE flag in the SSI
// status register is set » ; § 11.3.7.3.1 p. 11-122 : « When the frame sync is detected (or
// generated), the first data word will be transferred from TX to the transmit shift
// register » : le premier mot écrit part dans le premier créneau de la trame. [B] Toolkit
// (DevDoc 1993-01-25) Sound.1 : « One 16-bit stereo track : L R L R » ; Hardware.29 : la
// synchro marque le premier mot de la trame ; d'où (déduction) le créneau 0 = voie gauche.
// Le programme écrit $0040 puis $00C0 alternés : la gauche doit recevoir $0040. Avant le
// 2026-12-05 (demande levée au créneau seulement, comme Hatari), le premier mot partait au
// créneau 1 : voies échangées.
void testSsiStereoOrder() {
    Bench b;
    Dsp56001 d;
    d.skipBootstrap();
    auto put = [&](uint16_t at, std::initializer_list<uint32_t> ws) {
        for (uint32_t w : ws) d.poke(Dsp56001::P, at++, w);
    };
    put(0x00, {0x0c0050});
    put(0x10, {enc::movepReg(true, 0x17, 0x2f), 0x204f00});  // TX : movep r7,x:TX ; move (r7)+n7
    put(0x50, {0x77f400, 0x008000,                           // move #$8000,n7
               0x67f400, 0x004000,                           // move #$4000,r7 : $4000, $C000, $4000…
               enc::movepImm(0x21), 0x0001f8,                // PCC : SSI
               enc::movepImm(0x2c), 0x004100,                // CRA : 16 bits, 2 créneaux
               enc::movepImm(0x2d), 0x005800,                // CRB : TIE, TE, mode réseau (TDE = 1)
               enc::movepImm(0x3f), 0x003000,                // IPR : SSI au niveau 2
               0x00fcb8, enc::jmp(0x5d)});
    b.x.attachDsp(&d, [&](int64_t date) { d.runUntil(uint64_t(date) * Dsp56001::kCyclesPerBusUnit); });
    b.w8(0x35, 1);
    b.w16(0x30, 0x00d0);   // DSP : connecté, 32 MHz, sans handshake
    b.w16(0x32, 0x3000);   // DAC ← DSP, sans handshake
    b.w8(0x37, 0x02);      // additionneur : matrice seule
    b.run(40 * 128);
    std::vector<float> st(2 * 4);
    b.x.render(st.data(), nullptr, 4, 30 * 128, 40 * 128);
    checkNear("SSI → DAC : premier mot écrit (TIE, TDE = 1) à gauche", st[0], 0x40 / 32768.0, 1e-6);
    checkNear("SSI → DAC : second mot à droite", st[1], 0xc0 / 32768.0, 1e-6);
    check("SSI → DAC : ni TUE ni ROE", (d.peek(Dsp56001::X, 0xffee) >> 4) & 3, 0);
}

// ---- Registres, décodage, microwire, reset du codec ---------------------------------------
void testRegisters() {
    Bench b;
    check("décodage $8913", Crossbar::decodes(0xff8913), 1);
    check("décodage $8914 (bus error)", Crossbar::decodes(0xff8914), 0);
    check("décodage $8926 (bus error)", Crossbar::decodes(0xff8926), 0);
    check("décodage $8943", Crossbar::decodes(0xff8943), 1);
    check("décodage $8944 (bus error)", Crossbar::decodes(0xff8944), 0);
    check("reset $8900", b.r8(0x00), 0x05);
    check("reset $893C", b.r8(0x3c) << 8 | b.r8(0x3d), 0x2401);
    check("octet pair $8902 (cf. testEvenBytes)", b.r8(0x02), 0x00);
    b.w8(0x22, 0x12); b.w8(0x23, 0x34);
    check("microwire $8922 relu 0", b.r8(0x22) | b.r8(0x23), 0);
    // [B] SDMA.TXT, UWIRE : !MASK à la première lecture qui suit une écriture de la donnée.
    b.t = 100;
    b.r8(0x24); b.r8(0x25);
    b.w8(0x24, 0x0f); b.w8(0x25, 0xf0);
    check("$8924 relu tel quel après sa propre écriture", b.r8(0x24) << 8 | b.r8(0x25), 0x0ff0);
    b.w8(0x22, 0x04); b.w8(0x23, 0xd5);
    check("$8924 inversé après la donnée", b.r8(0x24) << 8 | b.r8(0x25), 0xf00f);
    check("$8924 rétabli à la lecture suivante", b.r8(0x24) << 8 | b.r8(0x25), 0x0ff0);
    b.w8(0x3c, 0xff); b.w8(0x3d, 0xff);
    check("$893C en lecture seule", b.r8(0x3c) << 8 | b.r8(0x3d), 0x2401);
    b.w8(0x3e, 0xff); b.w8(0x3f, 0xff);
    check("$893E en lecture seule", b.r8(0x3e) << 8 | b.r8(0x3f), 0);
    // Jeu enregistrement / lecture des registres de trame.
    b.setFrame(0x123456, 0x234567, false);
    b.setFrame(0x0a0b0c, 0x0d0e0f, true);
    check("début enregistrement (pair)", b.r8(0x07), 0x0c);
    check("fin enregistrement (bit 0 effacé)", b.r8(0x13), 0x0e);
    b.w8(0x01, 0x00);
    check("début lecture", b.r8(0x03) << 16 | b.r8(0x05) << 8 | b.r8(0x07), 0x123456);
    // Reset du codec par le bit 3 de $8937.
    b.w16(0x30, 0x1234); b.w16(0x32, 0x5678); b.w8(0x35, 3); b.w8(0x39, 0x88);
    b.w8(0x37, 0x0b);
    check("reset codec : $8930", b.r8(0x30) | b.r8(0x31), 0);
    check("reset codec : $8935", b.r8(0x35), 0);
    check("reset codec : $8939", b.r8(0x39), 0);
    check("reset codec : $8937 garde le bit 3", b.r8(0x37), 0x08);
    // GPIO : latches.
    b.w8(0x41, 0x07); b.w8(0x43, 0x05);
    check("GPIO", b.x.gpioDirection() << 8 | b.x.gpioData(), 0x0705);
}

// ---- Rendu : additionneur, gain, atténuation, mutisme, haut-parleur ----------------------
void testRender() {
    Bench b;
    for (int i = 0; i < 8; ++i) { b.ram[0x10000 + 4 * i] = 0x40; b.ram[0x10002 + 4 * i] = 0xc0; }
    b.w8(0x35, 1); b.w16(0x30, 0x0005); b.w8(0x21, 0x40);
    b.w8(0x37, 0x02);                // additionneur : matrice seule
    b.setFrame(0x10000, 0x10020);
    b.w8(0x01, 0x03);                // en boucle : le DAC reste à (+0,5, -0,5)
    b.run(1024);
    std::vector<float> st(2 * 8);
    // Fenêtre [128, 1024) : DAC = (+0,5, -0,5) tenu.
    b.x.render(st.data(), nullptr, 8, 128, 1024);
    checkNear("rendu : gauche", st[0], 0.5, 1e-4);
    checkNear("rendu : droite", st[1], -0.5, 1e-4);
    // Atténuation gauche 15 (-22,5 dB), droite 0.
    b.w16(0x3a, 0x0f00);
    b.run(2048);
    std::vector<float> st2(2 * 4);
    b.x.render(st2.data(), nullptr, 4, 1024, 1024 + 4 * 64);
    checkNear("rendu : atténuation 15", st2[0], 0.5 * 4915.0 / 65536.0, 1e-4);
    // PSG par l'ADC (gain 15 à gauche, × 43691/16384) additionné, matrice coupée.
    b.w16(0x3a, 0x0000);
    b.w8(0x37, 0x01); b.w8(0x38, 0x03); b.w8(0x39, 0xf0);
    const float ym[4] = {0.1f, 0.1f, 0.1f, 0.1f};
    b.x.render(st2.data(), ym, 4, 2048, 2048 + 256);
    checkNear("rendu : PSG gain 15", st2[0], 0.1 * 43691.0 / 16384.0 * 65535.0 / 65536.0, 1e-4);
    checkNear("rendu : PSG gain 0", st2[1], 0.1 * 3276.0 / 16384.0 * 65535.0 / 65536.0, 1e-4);
    // Haut-parleur : mono, coupé par XSPKON.
    b.x.render(st2.data(), ym, 4, 2304, 2560, Crossbar::Output::Speaker);
    checkNear("haut-parleur : mono", st2[0], st2[1], 1e-6);
    b.x.setSpeakerGate(true);
    b.x.render(st2.data(), ym, 4, 2560, 2816, Crossbar::Output::Speaker);
    checkNear("haut-parleur coupé", st2[0], 0.0, 1e-9);
    b.x.render(st2.data(), ym, 4, 2816, 3072, Crossbar::Output::Headphone);
    check("casque : non coupé", st2[0] != 0.0f, 1);
    // Chemin de production (neost::mixEmulatedFrame) : la sortie choisie par l'hôte est
    // celle rendue ; haut-parleur coupé par XSPKON, casque intact (relecture du 2026-12-04).
    {
        Bench p;                                   // DAC tenu à (+0,5, +0,5)
        for (int i = 0; i < 8; ++i) { p.ram[0x10000 + 4 * i] = 0x40; p.ram[0x10002 + 4 * i] = 0x40; }
        p.w8(0x35, 1); p.w16(0x30, 0x0005); p.w8(0x21, 0x40);
        p.w8(0x37, 0x02);
        p.setFrame(0x10000, 0x10020);
        p.w8(0x01, 0x03);
        p.run(2048);
        YM2149 psg;
        neost::FrameMixBuffers mb;
        neost::FalconAudio fa;
        fa.crossbar = &p.x; fa.t0 = 1024; fa.t1 = 1024 + 256;
        auto mix = [&](Crossbar::Output o) {
            fa.output = uint8_t(o);
            return neost::mixEmulatedFrame(psg, nullptr, false, 4, 48000, 256, mb, 1.0f, 1.0f, &fa)[0];
        };
        p.x.setSpeakerGate(false);
        checkNear("production : haut-parleur ouvert", mix(Crossbar::Output::Speaker), 0.5, 1e-4);
        p.x.setSpeakerGate(true);
        checkNear("production : haut-parleur coupé par XSPKON", mix(Crossbar::Output::Speaker), 0.0, 1e-9);
        checkNear("production : casque non coupé, première réponse du filtre",
                  mix(Crossbar::Output::Headphone), 0.20748, 1e-4);
    }
    // Codec muet (p = 6) : tout est silencieux, PSG compris.
    b.w8(0x35, 6);
    b.x.render(st2.data(), ym, 4, 3072, 3328);
    checkNear("muet", std::fabs(st2[0]) + std::fabs(st2[1]), 0.0, 1e-9);
}

void testHeadphoneResponse() {
    Crossbar x;
    constexpr unsigned rate = 48000, frames = 4800;
    std::vector<float> st(2 * frames);
    for (unsigned i = 0; i < frames; ++i) {
        const double phase = 2.0 * 3.14159265358979323846 * i / rate;
        st[2 * i] = float(std::sin(100 * phase));
        st[2 * i + 1] = float(std::sin(1000 * phase));
    }
    x.applyHeadphoneResponse(st.data(), frames / 2, rate);
    x.applyHeadphoneResponse(st.data() + frames, frames / 2, rate);
    double bass = 0.0, mid = 0.0;
    for (unsigned i = frames / 2; i < frames; ++i) {
        bass += st[2 * i] * st[2 * i];
        mid += st[2 * i + 1] * st[2 * i + 1];
    }
    checkNear("casque LM386 : équilibre 100 Hz / 1 kHz", 10 * std::log10(bass / mid), 6.23, 0.15);
}

// ---- Sauvegarde d'état : aller-retour au milieu d'une lecture ----------------------------
void testSerialize() {
    auto setup = [](Bench& b) {
        for (int i = 0; i < 256; ++i) b.ram[0x10000 + i] = uint8_t(i * 7);
        b.w8(0x35, 2); b.w16(0x30, 0x0001); b.w8(0x21, 0x00);
        b.w8(0x00, 0x05);
        b.setFrame(0x10000, 0x10100);
    };
    Bench a;
    setup(a);
    a.w8(0x01, 0x03);
    a.run(3000);
    std::vector<uint8_t> blob;
    StateArchive s = StateArchive::saver(blob);
    a.x.serialize(s, true);
    Bench c;
    c.ram = a.ram;
    StateArchive l = StateArchive::loader(blob.data(), blob.size());
    c.x.serialize(l, true);
    check("état : chargé", l.ok() && l.consumed(), 1);
    c.t = a.t;
    check("état : compteur", c.counter(), a.counter());
    check("état : prochain événement", c.x.nextEvent(), a.x.nextEvent());
    a.edges.clear(); c.edges.clear();
    a.run(20000); c.run(20000);
    const auto da = a.x.pendingDac(), dc = c.x.pendingDac();
    bool same = da.size() == dc.size();
    for (size_t i = 0; same && i < da.size(); ++i)
        same = da[i].date == dc[i].date && da[i].left == dc[i].left && da[i].right == dc[i].right;
    check("état : mêmes paires DAC après reprise", same, 1);
    check("état : mêmes fronts", a.edges.size(), c.edges.size());
    std::vector<uint8_t> b2, b3;
    StateArchive s2 = StateArchive::saver(b2), s3 = StateArchive::saver(b3);
    a.x.serialize(s2, true); c.x.serialize(s3, true);
    check("état : octets identiques après reprise", b2 == b3, 1);
    // Filtre du casque (v116) : la trame qui suit une reprise sonne comme d'un trait.
    std::vector<float> first(2 * 64, 0.5f), next(2 * 64, -0.25f), replay = next;
    a.x.applyHeadphoneResponse(first.data(), 64, 48000);
    std::vector<uint8_t> b4;
    StateArchive s4 = StateArchive::saver(b4);
    a.x.serialize(s4, true);
    a.x.applyHeadphoneResponse(next.data(), 64, 48000);
    StateArchive l4 = StateArchive::loader(b4.data(), b4.size());
    c.x.serialize(l4, true);
    c.x.applyHeadphoneResponse(replay.data(), 64, 48000);
    check("état : filtre du casque repris", l4.ok() && l4.consumed() && replay == next && next[0] != -0.1f, 1);
    // États forgés (relecture du 2026-12-04) : la fraction num/den du domaine 25 MHz se
    // recalcule (8 MHz / 25,175 MHz = 320 / 1007), le repère reste près de now_.
    const int64_t num = 320, den = 1007;
    std::size_t at = 0;
    for (; at + 16 <= blob.size(); ++at)
        if (std::memcmp(blob.data() + at, &num, 8) == 0 && std::memcmp(blob.data() + at + 8, &den, 8) == 0) break;
    check("état : fraction du domaine 25 MHz trouvée", at + 16 <= blob.size(), 1);
    auto refused = [&](std::size_t off, int64_t v) {
        std::vector<uint8_t> bad = blob;
        std::memcpy(bad.data() + off, &v, 8);
        Bench z;
        StateArchive l2 = StateArchive::loader(bad.data(), bad.size());
        z.x.serialize(l2, true);
        return !l2.ok();
    };
    if (at + 16 <= blob.size()) {
        check("état forgé : den de 2^60 refusé", refused(at + 8, int64_t(1) << 60), 1);
        check("état forgé : num de 2^62 refusé", refused(at, int64_t(1) << 62), 1);
        // epoch, ticks, num, den : le repère précède ticks.
        check("état forgé : repère 2^31 unités en arrière refusé", refused(at - 16, -(int64_t(1) << 31)), 1);
    }
}

// ---- ADC : entrées analogiques, choix des voies, gain, saturation ---------------------
// [B] Toolkit Sound.3 (ADCINPUT : bit 1 gauche, bit 0 droite, 1 = PSG) et Sound.2 (gain par
// pas de 1,5 dB) ; mot = niveau × gain × 32768 arrondi (cf. Crossbar::adcConvert).
void testAdcInputs() {
    Bench b;
    float psg = 0.25f, micL = -0.5f, micR = 0.125f;
    b.x.psgLevel = [&](int64_t) { return psg; };
    b.x.micLevel = [&](int64_t, float& l, float& r) { l = micL; r = micR; };
    b.w8(0x35, 1); b.w16(0x32, 0x0007); b.w8(0x21, 0x40);
    auto record = [&](uint8_t adc, uint8_t gain, uint32_t at) {
        b.w8(0x38, adc); b.w8(0x39, gain);
        b.setFrame(at, at + 16, true);
        b.w8(0x01, 0x90);
        b.run(b.t + int64_t(5) * 512 * 320 / 1007 + 1);
        b.w8(0x01, 0x80);
        auto w = [&](unsigned i) { return int16_t(b.ram[at + i] << 8 | b.ram[at + i + 1]); };
        return std::make_pair(w(0), w(2));
    };
    auto expect = [](float v, int g) {
        static const int kG[16] = {3276, 3894, 4628, 5500, 6537, 7769, 9234, 10975,
                                   13043, 15502, 18424, 21897, 26025, 30931, 36761, 43691};
        const float s = std::floor(v * (kG[g] / 16384.0f) * 32768.0f + 0.5f);
        return int16_t(std::clamp(s, -32768.0f, 32767.0f));
    };
    auto p = record(0x03, 0x00, 0x10100);                 // PSG à gauche et à droite, gain 0
    check("ADC : PSG à gauche", p.first, expect(psg, 0));
    check("ADC : PSG à droite", p.second, expect(psg, 0));
    check("ADC : pas de saturation", b.r8(0x3c) & 0x03, 0);
    p = record(0x00, 0xF5, 0x10200);                      // micro des deux côtés, gains 15 et 5
    check("ADC : micro à gauche, gain 15", p.first, expect(micL, 15));
    check("ADC : micro à droite, gain 5", p.second, expect(micR, 5));
    p = record(0x02, 0x88, 0x10300);                      // PSG à gauche, micro à droite
    check("ADC : PSG à gauche seul", p.first, expect(psg, 8));
    check("ADC : micro à droite seul", p.second, expect(micR, 8));
    b.w8(0x37, 0x08); b.w8(0x37, 0x00);                   // efface la saturation du micro à gain 15
    check("ADC : reset du codec, saturation effacée", b.r8(0x3c) & 0x03, 0);
    b.w8(0x35, 1); b.w16(0x32, 0x0007); b.w8(0x21, 0x40); // matrice remise après le reset
    micL = -0.9f; psg = 0.0f;                             // -0,9 × 2,67 : saturation à gauche
    p = record(0x00, 0xF0, 0x10400);
    check("ADC : saturé à -32768", p.first, -32768);
    check("ADC : bit L de saturation ($893C bit 9)", b.r8(0x3c) & 0x03, 0x02);
    b.w8(0x37, 0x08); b.w8(0x37, 0x00);                   // reset du codec (sndstatus(1))
    check("ADC : saturation effacée par le reset du codec", b.r8(0x3c) & 0x03, 0);
}

// Machine Falcon : le PSG enregistré par le DMA à travers l'ADC. Voie A en carré
// (TP = 64 : une bascule tous les 64 pas de 250 kHz, 1 958 Hz), volume 15 ; ADC sur les deux
// voies, 49 170 Hz, 16 bits stéréo. Le flux enregistré doit porter le carré : voies égales,
// ~25 échantillons par demi-période, amplitude franche ; voie coupée, plus rien.
void testAdcPsgRecord() {
    Machine m(1u << 20, CpuCore::Moira, MachineType::Falcon);
    m.hardReset();
    auto psgw = [&](uint8_t r, uint8_t v) { m.bus.write8(0xFF8800, r); m.bus.write8(0xFF8802, v); };
    auto w8 = [&](uint32_t a, uint8_t v) { m.bus.write8(0xFF8900 | a, v); };
    psgw(0, 64); psgw(1, 0); psgw(7, 0x3e); psgw(8, 15);
    w8(0x35, 1); w8(0x32, 0x00); w8(0x33, 0x07); w8(0x21, 0x40); w8(0x38, 0x03); w8(0x39, 0x00);
    w8(0x01, 0x80);
    w8(0x03, 0x01); w8(0x05, 0x00); w8(0x07, 0x00);
    w8(0x0f, 0x01); w8(0x11, 0x40); w8(0x13, 0x00);       // 16 Kio = 4 096 paires
    w8(0x01, 0x90);
    const int64_t ups = neost::pacing::busHzExact();
    m.sched.syncTo(m.sched.now() + ups / 20);             // 50 ms ≈ 2 458 paires
    psgw(7, 0x3f);                                        // voie coupée
    m.sched.syncTo(m.sched.now() + ups / 20);
    auto smp = [&](int i, int c) { return int16_t(m.bus.read8(0x10000 + 4 * i + 2 * c) << 8
                                                  | m.bus.read8(0x10001 + 4 * i + 2 * c)); };
    bool same = true;
    int crossings = 0, peak = 0;
    for (int i = 200; i < 2200; ++i) {
        same = same && smp(i, 0) == smp(i, 1);
        if ((smp(i, 0) >= 0) != (smp(i - 1, 0) >= 0)) ++crossings;
        peak = std::max(peak, std::abs(int(smp(i, 0))));
    }
    check("ADC machine : voies égales (PSG mono)", same, 1);
    // 2 000 paires à 49 170 Hz = 40,7 ms : 2 × 1 958 × 0,0407 ≈ 159 passages par zéro.
    check("ADC machine : carré de 1 958 Hz (passages par zéro)", crossings >= 150 && crossings <= 168, 1);
    if (!(crossings >= 150 && crossings <= 168)) std::printf("    passages %d\n", crossings);
    check("ADC machine : amplitude franche", peak > 1000, 1);
    int tail = 0;
    for (int i = 4000; i < 4096; ++i) tail = std::max(tail, std::abs(int(smp(i, 0))));
    check("ADC machine : voie coupée, signal retombé", tail < peak / 4, 1);
    // Reprise d'état en plein enregistrement : même suite à l'octet.
    psgw(7, 0x3e);
    w8(0x01, 0x80); w8(0x01, 0x90);
    m.sched.syncTo(m.sched.now() + ups / 100);
    std::vector<uint8_t> st;
    check("ADC machine : sauvegarde", m.saveState(st), 1);
    Machine n(1u << 20, CpuCore::Moira, MachineType::Falcon);
    check("ADC machine : chargement", n.loadState(st.data(), st.size()), 1);
    psgw(0, 90);
    n.bus.write8(0xFF8800, 0); n.bus.write8(0xFF8802, 90);
    m.sched.syncTo(m.sched.now() + ups / 50);
    n.sched.syncTo(n.sched.now() + ups / 50);
    bool same2 = true;
    for (uint32_t a = 0x10000; a < 0x14000; ++a) same2 = same2 && m.bus.read8(a) == n.bus.read8(a);
    check("ADC machine : reprise d'état identique", same2, 1);
}

}  // namespace

int testCrossbar() {
    g_failures = 0;
    testEvenBytes();
    testRates();
    testExternalPrescale();
    testPlay16();
    testPlay8();
    testLines();
    testRecord();
    testDspLink();
    testDspHandshakeLazy();
    testDspHandshakeHeld();
    testDspHandshakeFirstWord();
    testSsiDisabledSlot();
    testSsiStereoOrder();
    testSsiTightSlot();
    testSsiEightSlots();
    testRegisters();
    testRender();
    testHeadphoneResponse();
    testSerialize();
    testAdcInputs();
    testAdcPsgRecord();
    return g_failures;
}
