// =============================================================================
//  fuzz_devices.cpp — harnais de FUZZING de deux périphériques exposés à l'extérieur
//  (chasse du 2026-12-08, où ils ont tourné comme harnais jetables sous ASan/UBSan).
//
//  1. LECTEUR DE CD (io/CdImage, io/CdRom). Des feuilles .cue presque valides, tirées
//     d'une grammaire (fichiers, pistes de tous types, index, pré-gap, post-gap,
//     sessions, positions parfois hors du fichier), puis 60 commandes SCSI/ATAPI par
//     feuille acceptée, aux champs à moitié aléatoires, avec lecture des données, envoi
//     des paramètres et tirage d'échantillons audio.
//     Contrats : aucune lecture ni écriture hors bornes (ASan/UBSan) ; la table des
//     pistes d'une feuille ACCEPTÉE est cohérente (région <= début < fin, pistes dans
//     l'ordre) — l'invariant que le défaut « INDEX 01 après la fin de sa piste » violait.
//  2. USB DU NETUSBEE (io/Isp1160, io/UsbDevice). Une mise en route plausible du
//     contrôleur, puis des PTD semi-structurés par les accès cartouche : SETUP, CBW du
//     stockage de masse (opcodes, longueurs et LBA en partie aléatoires), transferts IN
//     et OUT, écritures de registres, événements clavier et souris. L'image du disque
//     USB est un fichier temporaire.
//     Contrat : aucune lecture ni écriture hors bornes (ASan/UBSan), pas de blocage.
//
//  Déterministe (graine fixe). Sans sanitizer il vérifie l'invariant des pistes et
//  l'absence de plantage ; il devient MORDANT dans le job `sanitizers` de la CI.
//
//  Lancer :  ./build/neost-fuzz-devices [--iters N] [--seed N]   (palier `fast`)
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "io/CdRom.hpp"
#include "TestTemp.hpp"   // dossiers temporaires par processus
#include "io/Isp1160.hpp"
#include "util/Log.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <vector>

namespace {
namespace fs = std::filesystem;

bool fuzzCdRom(const fs::path& dir, unsigned seed, unsigned runs, unsigned& opened) {
    { std::ofstream f(dir / "a.bin", std::ios::binary); std::vector<char> z(2352 * 700, 1); f.write(z.data(), std::streamsize(z.size())); }
    { std::ofstream f(dir / "b.iso", std::ios::binary); std::vector<char> z(2048 * 300, 2); f.write(z.data(), std::streamsize(z.size())); }
    { std::ofstream f(dir / "c.bin", std::ios::binary); std::vector<char> z(2336 * 50 + 7, 3); f.write(z.data(), std::streamsize(z.size())); }
    for (unsigned run = 0; run < runs; ++run) {
        std::mt19937 rng(seed * 100003u + run);
        auto R = [&](unsigned n) { return unsigned(rng() % n); };
        std::string s;
        struct F { const char* name; unsigned bytes; };
        const F files[] = {{"a.bin", 2352 * 700}, {"b.iso", 2048 * 300}, {"c.bin", 2336 * 50 + 7}};
        auto fmt = [](unsigned fr) { char b[32]; std::snprintf(b, sizeof b, "%02u:%02u:%02u", fr / 4500, fr / 75 % 60, fr % 75); return std::string(b); };
        unsigned track = 1, session = 1;
        const unsigned nfiles = 1 + R(3);
        for (unsigned f = 0; f < nfiles; ++f) {
            const F& file = files[R(3)];
            if (f && !R(3)) s += "REM SESSION " + std::to_string(R(8) ? ++session : R(5)) + "\n";
            s += std::string("FILE \"") + file.name + "\" " + (R(6) ? "BINARY" : "MOTOROLA") + "\n";
            const unsigned ntracks = 1 + R(4);
            unsigned pos = 0;
            for (unsigned t = 0; t < ntracks; ++t) {
                static const char* types[] = {"AUDIO", "MODE1/2048", "MODE1/2352", "MODE2/2336", "MODE2/2352"};
                static const unsigned sizes[] = {2352, 2048, 2352, 2336, 2352};
                const unsigned ty = R(5), room = file.bytes / sizes[ty];
                s += "  TRACK " + std::to_string(track++) + " " + types[ty] + "\n";
                if (!R(4)) s += "    PREGAP " + fmt(R(200)) + "\n";
                if (!R(6)) s += "    FLAGS DCP\n";
                if (!R(3)) { s += "    INDEX 00 " + fmt(pos) + "\n"; pos += R(40); }
                s += "    INDEX 01 " + fmt(pos) + "\n";
                for (unsigned i = 2; i < 2 + R(3) && !R(2); ++i) { pos += 1 + R(30); s += "    INDEX " + std::to_string(i) + " " + fmt(pos) + "\n"; }
                if (!R(4)) s += "    POSTGAP " + fmt(R(200)) + "\n";
                pos += R(8) ? 1 + R(room / ntracks + 1) : R(room * 2 + 1);
            }
        }
        const fs::path cue = dir / "t.cue";
        { std::ofstream f(cue); f << s; }
        static int64_t now = 0;
        CdRom cd(R(2) ? CdRom::Transport::Scsi : CdRom::Transport::Atapi);
        cd.setClock([] { return now; }, 8000000);
        if (!cd.insert(cue.string())) continue;
        ++opened;
        // Invariants de la table des pistes.
        uint32_t prevEnd = 0;
        for (const auto& t : cd.disc().tracks()) {
            if (!(t.region <= t.start && t.start < t.end && t.region >= prevEnd)) {
                std::fprintf(stderr, "INVARIANT run %u: track %u region %u start %u end %u prevEnd %u\n%s", run, t.number, t.region, t.start, t.end, prevEnd, s.c_str());
                return false;
            }
            prevEnd = t.end;
        }
        for (unsigned k = 0; k < 60; ++k) {
            uint8_t c[12];
            static const uint8_t ops[] = {0x00,0x03,0x08,0x0B,0x12,0x15,0x1A,0x1B,0x1E,0x25,0x28,0x2B,0x42,0x43,0x44,0x45,0x47,0x48,0x4B,0x4E,0x55,0x5A,0xA5,0xA8,0xB9,0xBB,0xBD,0xBE};
            for (auto& b : c) b = R(4) ? uint8_t(R(3)) : uint8_t(rng());
            c[0] = ops[R(sizeof ops)];
            if (R(2)) { c[2] = 0; c[3] = 0; c[4] = uint8_t(R(4)); c[5] = uint8_t(rng()); }
            cd.execute(c, 12);
            now += R(4000000);
            const uint32_t n = cd.dataLength();
            if (cd.dataOut()) { for (uint32_t i = 0; i < n; ++i) cd.dataOutByte(i, uint8_t(rng())); cd.endDataOut(); }
            else for (uint32_t i = 0; i < n && i < 200000; i += 1 + R(700)) (void)cd.dataIn(i);
            float l, r; cd.audioFrame(now + R(100000), l, r);
        }
    }
    return true;
}

void fuzzUsb(const fs::path& dir, unsigned seed, unsigned runs) {
    const fs::path img = dir / "usb.img";
    { std::ofstream f(img, std::ios::binary); std::vector<char> z(512 * 64, 5); f.write(z.data(), std::streamsize(z.size())); }
    for (unsigned run = 0; run < runs; ++run) {
        std::mt19937 rng(seed * 7919u + run);
        auto R = [&](unsigned n) { return unsigned(rng() % n); };
        static int64_t now = 0;
        Isp1160 u;
        u.setEnabled(true);
        u.setClock([] { return now; });
        u.reset();
        const UsbDevice::Kind kinds[] = {UsbDevice::Kind::Keyboard, UsbDevice::Kind::Mouse, UsbDevice::Kind::Storage, UsbDevice::Kind::None};
        for (unsigned p = 0; p < 2; ++p) { const auto k = kinds[R(4)]; u.attach(p, k, k == UsbDevice::Kind::Storage ? img.string() : std::string(), R(2)); }
        uint8_t o;
        auto latch = [&](uint8_t b) { u.cartRead(Isp1160::LSB_WRITE + (uint32_t(b) << 1), o, true); };
        auto cmd = [&](uint8_t c) { latch(c); u.cartRead(Isp1160::MSB_CMD_WRITE, o, true); };
        auto wr16 = [&](uint16_t w) { latch(uint8_t(w)); u.cartRead(Isp1160::MSB_DATA_WRITE + (uint32_t(w >> 8) << 1), o, true); };
        auto rd16 = [&] { uint8_t hi, lo; u.cartRead(Isp1160::DATA_READ, hi, true); u.cartRead(Isp1160::DATA_READ + 1, lo, false); return uint16_t(hi << 8 | lo); };
        auto w16 = [&](uint8_t r, uint16_t v) { cmd(r | 0x80); wr16(v); };
        auto w32 = [&](uint8_t r, uint32_t v) { cmd(r | 0x80); wr16(uint16_t(v)); wr16(uint16_t(v >> 16)); };
        auto tick = [&](unsigned ms) { now += int64_t(ms) * 8021; u.sync(); };
        // Mise en route plausible.
        w16(Isp1160::HCHWCFG, 1); w16(Isp1160::HCATLBUFLEN, R(6) ? 4096 : uint16_t(rng()));
        w32(Isp1160::HCRHDESCA, 0x200); w32(Isp1160::HCCONTROL, 2u << 6);
        for (unsigned p = 0; p < 2; ++p) { w32(Isp1160::HCRHPORT1 + p, 1u << 8); w32(Isp1160::HCRHPORT1 + p, 1u << 4); }
        tick(12);
        auto ptd = [&](unsigned ep, unsigned pid, const std::vector<uint8_t>& data, unsigned total, unsigned addr) {
            std::vector<uint8_t> b(8 + ((total + 3) & ~3u), 0);
            const uint16_t w0 = 1 << 11, w1 = uint16_t(ep << 12 | 0x800 | (R(8) ? 64 : R(1024))), w2 = uint16_t((total & 0x3FF) | pid << 10);
            b[0] = uint8_t(w0); b[1] = uint8_t(w0 >> 8); b[2] = uint8_t(w1); b[3] = uint8_t(w1 >> 8);
            b[4] = uint8_t(w2); b[5] = uint8_t(w2 >> 8); b[6] = uint8_t(addr);
            for (std::size_t i = 0; i < data.size() && 8 + i < b.size(); ++i) b[8 + i] = data[i];
            w16(Isp1160::HCXFERCTR, uint16_t(R(10) ? b.size() : R(5000)));
            cmd(Isp1160::HCATLPORT | 0x80);
            for (std::size_t i = 0; i + 1 < b.size(); i += 2) wr16(uint16_t(b[i] | b[i + 1] << 8));
            tick(1 + R(3));
            w16(Isp1160::HCXFERCTR, uint16_t(R(10) ? b.size() : R(5000)));
            cmd(Isp1160::HCATLPORT);
            for (std::size_t i = 0; i < b.size() + R(8); i += 2) (void)rd16();
        };
        auto setup = [&](std::vector<uint8_t> s) { ptd(0, 0, s, R(12) ? 8 : R(20), 0); };
        setup({0, 9, 1, 0, 0, 0, 0, 0}); ptd(0, 2, {}, 0, 0);               // SET_CONFIGURATION 1
        for (unsigned k = 0; k < 80; ++k) {
            switch (R(8)) {
            case 0: { std::vector<uint8_t> s(8); for (auto& b : s) b = R(3) ? uint8_t(R(12)) : uint8_t(rng());
                      static const uint8_t rts[] = {0x80, 0x81, 0x82, 0x00, 0x02, 0x21, 0xA1, 0x01};
                      s[0] = rts[R(8)]; setup(s); ptd(0, R(3), {}, R(3) ? R(70) : R(1024), 0); break; }
            case 1: case 2: case 3: {                                           // CBW
                std::vector<uint8_t> c(31, 0); c[0] = 'U'; c[1] = 'S'; c[2] = 'B'; c[3] = 'C';
                for (unsigned i = 4; i < 8; ++i) c[i] = uint8_t(rng());
                static const uint8_t ops[] = {0x00, 0x03, 0x08, 0x0A, 0x12, 0x1A, 0x1B, 0x25, 0x28, 0x2A, 0x35, 0x5A};
                const unsigned count = R(4);
                const uint32_t len = R(4) ? count * 512 : uint32_t(rng());
                for (unsigned i = 0; i < 4; ++i) c[8 + i] = uint8_t(len >> (8 * i));
                c[12] = R(2) ? 0x80 : 0; c[14] = uint8_t(R(8) ? 10 : R(20));
                c[15] = ops[R(sizeof ops)]; c[17] = c[18] = c[19] = 0; c[20] = uint8_t(R(6) ? R(64) : rng()); c[22] = 0; c[23] = uint8_t(count); c[19] = uint8_t(R(40));
                if (!R(10)) c[R(31)] = uint8_t(rng());
                ptd(2, 1, c, R(12) ? 31 : R(64), 0); break; }
            case 4: case 5: ptd(1, 2, {}, R(3) ? 64 : R(1024), 0); break;        // IN
            case 6: { std::vector<uint8_t> d(64); for (auto& b : d) b = uint8_t(rng()); ptd(2, 1, d, R(3) ? 64 : R(1024), 0); break; }
            default: { const uint8_t r = uint8_t(R(0x42)); if (R(2)) { cmd(r); (void)rd16(); (void)rd16(); } else { cmd(r | 0x80); wr16(uint16_t(rng())); wr16(uint16_t(rng())); }
                       u.keyEvent(uint8_t(rng()), R(2)); u.mouseEvent(int(rng()), int(rng()), R(2), R(2)); tick(R(5)); break; }
            }
        }
    }
}
}  // namespace

int main(int argc, char** argv) {
    unsigned iters = 300, seed = 1;
    for (int i = 1; i + 1 < argc; i += 2) {
        const unsigned v = unsigned(std::strtoul(argv[i + 1], nullptr, 10));
        if (!std::strcmp(argv[i], "--iters")) iters = v;
        else if (!std::strcmp(argv[i], "--seed")) seed = v;
        else { std::fprintf(stderr, "usage: %s [--iters N] [--seed N]\n", argv[0]); return 2; }
    }
    if ((argc & 1) == 0 || iters == 0 || iters > 1000000) {
        std::fprintf(stderr, "usage: %s [--iters N] [--seed N]\n", argv[0]);
        return 2;
    }
    std::error_code ec;
    const fs::path dir = neost::testtmp::root() / ("neost-fuzz-devices-" + std::to_string(seed) + "-" + std::to_string(iters));
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    if (ec) { std::fprintf(stderr, "[fuzz-devices] cannot create %s\n", dir.string().c_str()); return 2; }
    // Chaque disque accepté s'annonce au journal du cœur : des centaines de lignes sans
    // intérêt ici. Les messages du harnais, eux, passent par stdio.
    neost::log::setSink([](const char*, void*) {});
    unsigned opened = 0;
    const bool ok = fuzzCdRom(dir, seed, 2 * iters, opened);
    if (ok) fuzzUsb(dir, seed, iters);
    fs::remove_all(dir, ec);
    if (!ok) return 1;
    // Une grammaire qui ne produirait plus de feuille acceptée ne testerait plus rien.
    if (opened * 4 < 2 * iters) {
        std::fprintf(stderr, "[fuzz-devices] FAIL only %u of %u cue sheets accepted\n", opened, 2 * iters);
        return 1;
    }
    std::printf("[fuzz-devices] seed %u: %u/%u cue sheets accepted and driven, %u USB sessions, 0 FAIL\n",
                seed, opened, 2 * iters, iters);
    return 0;
}
