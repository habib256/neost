// =============================================================================
//  spectrum512.cpp — outil en ligne de commande du convertisseur Spectrum 512.
//
//  Usage : spectrum512 [--optimize] [--dither N] [--effort N] [--calm N] [--flat N] [--keep N] [--table FICHIER]
//                      ENTRÉE.ppm SORTIE.spu [RENDU.ppm]
//    ENTRÉE   PPM binaire (P6) de 320 × 199, 8 bits par composante.
//    SORTIE   fichier .SPU de 51 104 octets.
//    RENDU    l'image affichée, d'après la même règle de position.
//    --table  règle de l'afficheur : 320 lignes de 16 registres (−1 : interdit).
//             Défaut : la règle du format .SPU.
//
//  Sert la construction de la NeoST Megademo (neostgames/demos/neostmegademo/gallery.py).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "util/Spectrum512.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

using namespace neost::spectrum512;

static bool readPpm(const char* path, std::vector<uint8_t>& rgb) {
    FILE* f = std::fopen(path, "rb");
    if (!f) return false;
    int w = 0, h = 0, m = 0;
    const bool ok = std::fscanf(f, "P6 %d %d %d", &w, &h, &m) == 3 && w == kWidth && h == kHeight && m == 255;
    if (ok) {
        std::fgetc(f);
        rgb.resize(std::size_t(w) * h * 3);
    }
    const bool full = ok && std::fread(rgb.data(), 1, rgb.size(), f) == rgb.size();
    std::fclose(f);
    return full;
}

static bool readTable(const char* path, SlotTable& table) {
    FILE* f = std::fopen(path, "r");
    if (!f) return false;
    bool ok = true;
    for (int x = 0; x < kWidth && ok; ++x)
        for (int c = 0; c < 16 && ok; ++c) {
            int s = 0;
            ok = std::fscanf(f, "%d", &s) == 1 && s >= -1 && s < 48;
            table.slot[x][c] = int8_t(s);
        }
    std::fclose(f);
    return ok;
}

static bool writeFile(const char* path, const void* data, std::size_t size, const char* header = nullptr) {
    FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    if (header) std::fputs(header, f);
    const bool ok = std::fwrite(data, 1, size, f) == size;
    return std::fclose(f) == 0 && ok;
}

int main(int argc, char** argv) {
    Options opt;
    bool explicitKeep = false;
    SlotTable table = formatTable();
    std::vector<const char*> files;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--optimize") opt.optimize = true;
        else if (a == "--ste") opt.ste = true;
        else if (i + 1 < argc && a == "--dither") opt.dither = std::atoi(argv[++i]);
        else if (i + 1 < argc && a == "--effort") opt.effort = std::atoi(argv[++i]);
        else if (i + 1 < argc && a == "--calm") opt.calm = std::atoi(argv[++i]);
        else if (i + 1 < argc && a == "--flat") opt.flat = std::atoi(argv[++i]);
        else if (i + 1 < argc && a == "--keep") { opt.keep = std::atoi(argv[++i]); explicitKeep = true; }
        else if (i + 1 < argc && a == "--table") {
            if (!readTable(argv[++i], table)) {
                std::fprintf(stderr, "spectrum512: bad table %s\n", argv[i]);
                return 2;
            }
        } else files.push_back(argv[i]);
    }
    if (opt.optimize && !explicitKeep) opt.keep = 0;
    if (files.size() < 2 || files.size() > 3) {
        std::fprintf(stderr, "usage: spectrum512 [--ste] [--optimize] [--dither N] [--effort N] [--calm N] [--flat N] [--keep N] [--table FILE] in.ppm out.spu [render.ppm]\n");
        return 2;
    }
    std::vector<uint8_t> rgb;
    if (!readPpm(files[0], rgb)) {
        std::fprintf(stderr, "spectrum512: %s is not a 320x199 binary PPM\n", files[0]);
        return 1;
    }
    const Picture pic = convert(rgb.data(), table, opt);
    const std::vector<uint8_t> spu = encodeSpu(pic);
    if (!writeFile(files[1], spu.data(), spu.size())) {
        std::fprintf(stderr, "spectrum512: cannot write %s\n", files[1]);
        return 1;
    }
    if (files.size() == 3) {
        std::vector<uint8_t> out(rgb.size());
        render(pic, table, out.data());
        if (!writeFile(files[2], out.data(), out.size(), "P6\n320 199\n255\n")) {
            std::fprintf(stderr, "spectrum512: cannot write %s\n", files[2]);
            return 1;
        }
    }
    return 0;
}
