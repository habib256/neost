#include "util/PaintImage.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <utility>

// Décodeurs locaux à cette unité, comme dans Archive.cpp.
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_ONLY_BMP
#define STBI_NO_STDIO
#define STBI_NO_FAILURE_STRINGS
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#endif
#include "stb_image.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace neost::paint {
namespace {

using Color = std::array<float, 3>;
using Palette = std::array<Color, 16>;

struct Mode {
    int width, height, planes;
    std::size_t pixels() const { return std::size_t(width) * height; }
};

constexpr Mode kModes[] = {{320, 200, 4}, {640, 200, 2}, {640, 400, 1}};
constexpr int kMaxSide = 16384;
constexpr std::size_t kMaxPixels = 32u << 20;
constexpr std::size_t kScreenBytes = 32000;
constexpr std::size_t kDegasHeader = 34, kNeoHeader = 128, kEliteFooter = 32;

const Mode* findMode(int planes) {
    for (const Mode& mode : kModes)
        if (mode.planes == planes) return &mode;
    return nullptr;
}

bool validSize(int width, int height) {
    return width > 0 && height > 0 && width <= kMaxSide && height <= kMaxSide
        && std::size_t(width) * height <= kMaxPixels;
}

bool validImage(const Image& image) {
    return validSize(image.width, image.height)
        && image.rgb.size() == std::size_t(image.width) * image.height * 3;
}

bool validIndexed(const Indexed& image, const Mode& mode) {
    return image.pixels.size() == mode.pixels()
        && std::all_of(image.pixels.begin(), image.pixels.end(),
                       [&](uint8_t pixel) { return pixel < (1 << mode.planes); });
}

const std::array<float, 256>& linearLevels() {
    static const auto levels = [] {
        std::array<float, 256> table{};
        for (std::size_t i = 0; i < table.size(); ++i) {
            const float s = float(i) / 255.f;
            table[i] = s <= 0.04045f ? s / 12.92f : std::pow((s + 0.055f) / 1.055f, 2.4f);
        }
        return table;
    }();
    return levels;
}

uint8_t toSrgb(float linear) {
    linear = std::clamp(linear, 0.f, 1.f);
    const float s = linear <= 0.0031308f ? linear * 12.92f
                  : 1.055f * std::pow(linear, 1.f / 2.4f) - 0.055f;
    return uint8_t(std::lround(s * 255.f));
}

struct Span {
    int first = 0;
    int count = 0;
    std::size_t offset = 0;
};

struct Filter {
    std::vector<Span> spans;
    std::vector<float> weights;
};

double sinc(double x) {
    constexpr double pi = 3.14159265358979323846;
    return std::abs(x) < 1e-8 ? 1.0 : std::sin(pi * x) / (pi * x);
}

Filter makeFilter(int src, int dst, double scale, double pan) {
    Filter filter;
    filter.spans.resize(dst);
    const double excess = src - dst / scale;
    const double start = 0.5 * (excess + std::max(0.0, excess) * pan);
    const double kernelScale = std::min(scale, 1.0);
    const double radius = 3.0 / kernelScale;
    for (int i = 0; i < dst; ++i) {
        const double left = std::max(0.0, start + i / scale);
        const double right = std::min(double(src), start + (i + 1) / scale);
        if (right <= left) continue;

        // Le bord d'une bande noire peut traverser un pixel. On pondère
        // par la couverture réelle, indépendamment du noyau de reconstruction.
        const double coverage = std::min(1.0, (right - left) * scale);
        const double center = (left + right) * 0.5 - 0.5;
        const int first = std::max(0, int(std::ceil(center - radius)));
        const int last = std::min(src - 1, int(std::floor(center + radius)));
        const auto offset = filter.weights.size();
        filter.spans[i] = {first, last - first + 1, offset};
        double total = 0.0;
        for (int j = first; j <= last; ++j) {
            const double x = (j - center) * kernelScale;
            const double weight = sinc(x) * sinc(x / 3.0);
            filter.weights.push_back(float(weight));
            total += weight;
        }
        for (std::size_t j = offset; j < filter.weights.size(); ++j)
            filter.weights[j] *= float(coverage / total);
    }
    return filter;
}

template<class Sample>
Color filtered(const Filter& filter, int pos, Sample sample) {
    Color color{};
    const Span& span = filter.spans[pos];
    for (int i = 0; i < span.count; ++i) {
        const Color value = sample(span.first + i);
        const float weight = filter.weights[span.offset + i];
        for (int c = 0; c < 3; ++c) color[c] += value[c] * weight;
    }
    return color;
}

// [B] Atari STE TOS Release Notes (12/01/1990), p. 9 : le bit fort du
// quartet est le bit faible de l'intensité. L'extension en octets suit
// Shifter::stColorToArgb pour faire coïncider l'aperçu et le rendu NeoST.
Color wordColor(uint16_t word) {
    Color rgb{};
    for (int c = 0; c < 3; ++c) {
        const int nibble = (word >> (8 - 4 * c)) & 15;
        rgb[c] = float(((nibble & 7) * 2 + (nibble >> 3)) * 17);
    }
    return rgb;
}

uint16_t colorWord(const Color& rgb, bool ste) {
    uint16_t word = 0;
    for (float channel : rgb) {
        const int level = std::clamp(int(channel / (ste ? 17.f : 34.f) + 0.5f),
                                     0, ste ? 15 : 7);
        const int nibble = ste ? (level >> 1) | ((level & 1) << 3) : level;
        word = uint16_t((word << 4) | nibble);
    }
    return word;
}

Palette colorsOf(const Indexed& image) {
    Palette colors{};
    if (image.planes == 1) {
        // Même polarité que bitmapPalette et Shifter::renderLine en mono.
        const bool whiteZero = (image.palette[0] & 0x777) != 0;
        colors[whiteZero ? 0 : 1] = {255.f, 255.f, 255.f};
    } else {
        for (int i = 0; i < (1 << image.planes); ++i) colors[i] = wordColor(image.palette[i]);
    }
    return colors;
}

float distance(const Color& a, const Color& b) {
    const float r = a[0] - b[0], g = a[1] - b[1], blue = a[2] - b[2];
    return 3.f * r * r + 6.f * g * g + 2.f * blue * blue;
}

int nearest(const Color& color, const Palette& palette, int count) {
    int best = 0;
    float error = distance(color, palette[0]);
    for (int i = 1; i < count; ++i) {
        const float candidate = distance(color, palette[i]);
        if (candidate < error) {
            best = i;
            error = candidate;
        }
    }
    return best;
}

struct Sample {
    Color color{};
    int count = 0;

    void add(const Color& value, int weight) {
        for (int c = 0; c < 3; ++c) color[c] += value[c] * weight;
        count += weight;
    }

    Color mean() const {
        return {color[0] / count, color[1] / count, color[2] / count};
    }
};

std::vector<Sample> makeHistogram(const Image& image) {
    // Une case sur cinq bits par canal. Garder la moyenne réelle des pixels
    // évite de quantifier deux fois, en particulier dans les aplats.
    std::vector<Sample> bins(1 << 15);
    for (std::size_t i = 0; i < image.rgb.size(); i += 3) {
        const int r = image.rgb[i], g = image.rgb[i + 1], b = image.rgb[i + 2];
        const int bin = ((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3);
        bins[bin].add({float(r), float(g), float(b)}, 1);
    }
    bins.erase(std::remove_if(bins.begin(), bins.end(), [](const Sample& s) { return !s.count; }),
               bins.end());
    for (Sample& s : bins) s.color = s.mean();
    return bins;
}

struct PaletteFit {
    Palette colors{};
    int count = 0;
    double error = std::numeric_limits<double>::infinity();
};

PaletteFit fitPalette(const std::vector<Sample>& samples, int limit, bool ste, uint32_t seed) {
    PaletteFit fit;
    std::vector<float> errors(samples.size(), 1.f);
    // Centres initiaux espacés par tirage pondéré par le carré de l'écart,
    // puis ajustés par k-moyennes sous la contrainte des niveaux matériels.
    for (; fit.count < limit; ++fit.count) {
        double total = 0.0;
        for (std::size_t j = 0; j < samples.size(); ++j)
            total += double(errors[j]) * samples[j].count;
        if (total == 0.0) break;

        seed = seed * 1664525u + 1013904223u;
        double ticket = total * (double(seed) / 4294967296.0);
        std::size_t chosen = 0;
        for (std::size_t j = 0; j < samples.size(); ++j) {
            const double weight = double(errors[j]) * samples[j].count;
            if (weight == 0.0) continue;
            chosen = j;
            ticket -= weight;
            if (ticket < 0.0) break;
        }
        const uint16_t word = colorWord(samples[chosen].color, ste);
        Color& center = fit.colors[fit.count];
        center = wordColor(word);
        for (std::size_t j = 0; j < samples.size(); ++j) {
            // Si la case donnerait le même mot, elle ne peut pas ajouter un centre.
            if (colorWord(samples[j].color, ste) == word) errors[j] = 0.f;
            else if (fit.count == 0) errors[j] = distance(samples[j].color, center);
            else errors[j] = std::min(errors[j], distance(samples[j].color, center));
        }
    }

    for (int iteration = 0; iteration < 16; ++iteration) {
        std::array<Sample, 16> sums{};
        double error = 0.0;
        for (const Sample& sample : samples) {
            const int i = nearest(sample.color, fit.colors, fit.count);
            sums[i].add(sample.color, sample.count);
            error += double(distance(sample.color, fit.colors[i])) * sample.count;
        }
        fit.error = error;
        Palette next = fit.colors;
        for (int i = 0; i < fit.count; ++i)
            if (sums[i].count) next[i] = wordColor(colorWord(sums[i].mean(), ste));
        if (next == fit.colors || iteration == 15) break;
        fit.colors = next;
    }
    return fit;
}

void mapPixels(const Image& image, const Palette& palette, int count, int dither, Indexed& out) {
    const int width = image.width;
    const float strength = std::clamp(dither, 0, 100) / (100.f * 16.f);
    const bool mono = out.planes == 1;
    std::vector<Color> row(width + 2), next(width + 2);
    for (int y = 0; y < image.height; ++y) {
        // Floyd-Steinberg serpentin : les deux cellules de garde absorbent
        // l'erreur qui sortirait de l'image.
        const int step = (y & 1) ? -1 : 1;
        for (int i = 0; i < width; ++i) {
            const int x = step > 0 ? i : width - 1 - i;
            const int slot = x + 1;
            const auto idx = std::size_t(y) * width + x;
            const uint8_t* src = &image.rgb[3 * idx];
            Color color{float(src[0]), float(src[1]), float(src[2])};
            if (mono) {
                const float luma = 0.2126f * color[0] + 0.7152f * color[1] + 0.0722f * color[2];
                color = {luma, luma, luma};
            }
            for (int c = 0; c < 3; ++c)
                color[c] = std::clamp(color[c] + row[slot][c], 0.f, 255.f);
            const int best = nearest(color, palette, count);
            out.pixels[idx] = uint8_t(best);
            if (strength == 0.f) continue;
            for (int c = 0; c < 3; ++c) {
                const float error = (color[c] - palette[best][c]) * strength;
                row[slot + step][c] += error * 7.f;
                next[slot - step][c] += error * 3.f;
                next[slot][c] += error * 5.f;
                next[slot + step][c] += error;
            }
        }
        row.swap(next);
        std::fill(next.begin(), next.end(), Color{});
    }
}

uint16_t readWord(const uint8_t* ptr) { return uint16_t((ptr[0] << 8) | ptr[1]); }

void writeWord(uint8_t* ptr, uint16_t word) {
    ptr[0] = uint8_t(word >> 8);
    ptr[1] = uint8_t(word);
}

}  // namespace

bool loadImage(const std::vector<uint8_t>& bytes, Image& image, std::string& error) {
    if (bytes.empty() || bytes.size() > std::size_t(std::numeric_limits<int>::max())) {
        error = "Invalid image file size.";
        return false;
    }
    int w = 0, h = 0, channels = 0;
    const int length = int(bytes.size());
    if (!stbi_info_from_memory(bytes.data(), length, &w, &h, &channels)) {
        error = "Expected a valid PNG, JPEG or BMP image.";
        return false;
    }
    if (!validSize(w, h)) {
        error = "Image exceeds 16384 pixels per side or 32 Mi pixels in total.";
        return false;
    }

    std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> rgba(
        stbi_load_from_memory(bytes.data(), length, &w, &h, &channels, 4), stbi_image_free);
    if (!rgba || !validSize(w, h)) {
        error = "Could not decode the image.";
        return false;
    }
    Image result{w, h, std::vector<uint8_t>(std::size_t(w) * h * 3)};
    const auto& linear = linearLevels();
    for (std::size_t i = 0; i < result.rgb.size() / 3; ++i) {
        const auto* pixel = rgba.get() + 4 * i;
        for (int c = 0; c < 3; ++c)
            result.rgb[3 * i + c] = pixel[3] == 255 ? pixel[c]
                : toSrgb(linear[pixel[c]] * (pixel[3] / 255.f));
    }
    image = std::move(result);
    error.clear();
    return true;
}

Image resizeImage(const Image& image, int width, int height, bool crop,
                  float zoom, float panX, float panY) {
    if (!validImage(image) || !validSize(width, height)
        || !std::isfinite(zoom) || !std::isfinite(panX) || !std::isfinite(panY)) return {};
    zoom = std::clamp(zoom, 1.f, 4.f);
    if (image.width == width && image.height == height && zoom == 1.f) return image;
    const double sx = double(width) / image.width, sy = double(height) / image.height;
    const double scale = (crop ? std::max(sx, sy) : std::min(sx, sy)) * zoom;
    const auto horizontal = makeFilter(image.width, width, scale, std::clamp(panX, -1.f, 1.f));
    const auto vertical = makeFilter(image.height, height, scale, std::clamp(panY, -1.f, 1.f));

    // Passe séparable : choisir l'ordre des axes qui minimise le nombre de
    // résultats intermédiaires. Un seul profil est conservé à la fois.
    const bool xFirst = std::size_t(width) * image.height <= std::size_t(height) * image.width;
    const Filter& first = xFirst ? horizontal : vertical;
    const Filter& second = xFirst ? vertical : horizontal;
    const int inner = xFirst ? image.height : image.width;
    const auto& levels = linearLevels();
    std::vector<Color> line(inner);
    Image result{width, height, std::vector<uint8_t>(std::size_t(width) * height * 3)};
    for (std::size_t a = 0; a < first.spans.size(); ++a) {
        if (first.spans[a].count == 0) continue;
        for (int j = 0; j < inner; ++j) {
            line[j] = filtered(first, int(a), [&](int k) -> Color {
                const auto pixel = xFirst ? std::size_t(j) * image.width + k
                                          : std::size_t(k) * image.width + j;
                const uint8_t* src = &image.rgb[3 * pixel];
                return {levels[src[0]], levels[src[1]], levels[src[2]]};
            });
        }
        for (std::size_t b = 0; b < second.spans.size(); ++b) {
            const Color color = filtered(second, int(b), [&](int k) { return line[k]; });
            const auto pixel = xFirst ? b * width + a : a * width + b;
            for (int c = 0; c < 3; ++c) result.rgb[3 * pixel + c] = toSrgb(color[c]);
        }
    }
    return result;
}

Indexed quantize(const Image& image, int planes, bool ste, int dither) {
    const Mode* mode = findMode(planes);
    if (!mode || !validImage(image)) return {};
    Image fitted;
    const Image* source = &image;
    if (image.width != mode->width || image.height != mode->height) {
        fitted = resizeImage(image, mode->width, mode->height, false, 1.f, 0.f, 0.f);
        source = &fitted;
    }

    Indexed out{planes, std::vector<uint8_t>(mode->pixels()), {}};
    int count = 2;
    if (planes == 1) {
        out.palette[1] = 0x777;
    } else {
        const auto samples = makeHistogram(*source);
        PaletteFit best;
        for (uint32_t seed : {1u, 42u, 137u, 32768u}) {
            const auto trial = fitPalette(samples, 1 << planes, ste, seed);
            if (trial.error < best.error) best = trial;
            if (best.error == 0.0) break;
        }
        // Trier les mots actifs pour stabiliser leurs index entre deux aperçus.
        count = best.count;
        for (int i = 0; i < count; ++i) out.palette[i] = colorWord(best.colors[i], ste);
        std::sort(out.palette.begin(), out.palette.begin() + count);
        count = int(std::unique(out.palette.begin(), out.palette.begin() + count) - out.palette.begin());
        std::fill(out.palette.begin() + count, out.palette.end(), 0);
    }
    mapPixels(*source, colorsOf(out), count, dither, out);
    return out;
}

// [B] Atari Discovery Pack, manuel NEOchrome, ch. 5 ; manuel HyperPaint,
// annexe D (DEGAS). [B] Atari ST Hardware Specification (07/01/1986),
// « Video Display » : mots entrelacés par groupes de 16 pixels, plan 0
// au bit faible de l'index et bit 15 du mot à gauche de chaque groupe.
bool decodeAtari(const std::vector<uint8_t>& bytes, Indexed& image) {
    const bool neo = bytes.size() == kNeoHeader + kScreenBytes;
    if (!neo && bytes.size() != kDegasHeader + kScreenBytes
             && bytes.size() != kDegasHeader + kScreenBytes + kEliteFooter) return false;

    const auto* src = bytes.data();
    if (neo && readWord(src) != 0) return false;
    const int res = readWord(src + (neo ? 2 : 0));
    if (res > 2) return false;
    const Mode& mode = kModes[res];
    Indexed result{mode.planes, std::vector<uint8_t>(mode.pixels()), {}};
    const auto* palette = src + (neo ? 4 : 2);
    for (int i = 0; i < 16; ++i) result.palette[i] = readWord(palette + 2 * i);

    const uint8_t* screen = src + (neo ? kNeoHeader : kDegasHeader);
    for (std::size_t base = 0; base < result.pixels.size(); base += 16) {
        for (int p = 0; p < mode.planes; ++p, screen += 2) {
            const uint16_t word = readWord(screen);
            for (int i = 0; i < 16; ++i)
                result.pixels[base + i] |= uint8_t(((word >> (15 - i)) & 1) << p);
        }
    }
    image = std::move(result);
    return true;
}

std::vector<uint8_t> encodeAtari(const Indexed& image, bool neo) {
    const Mode* mode = findMode(image.planes);
    if (!mode || !validIndexed(image, *mode)) return {};

    const std::size_t header = neo ? kNeoHeader : kDegasHeader;
    std::vector<uint8_t> bytes(header + kScreenBytes);
    writeWord(bytes.data() + (neo ? 2 : 0), uint16_t(mode - kModes));
    auto* palette = bytes.data() + (neo ? 4 : 2);
    for (int i = 0; i < 16; ++i) writeWord(palette + 2 * i, image.palette[i]);
    if (neo) {
        writeWord(bytes.data() + 58, uint16_t(mode->width));
        writeWord(bytes.data() + 60, uint16_t(mode->height));
    }

    auto* screen = bytes.data() + header;
    for (std::size_t base = 0; base < image.pixels.size(); base += 16) {
        for (int p = 0; p < mode->planes; ++p, screen += 2) {
            uint16_t word = 0;
            for (int i = 0; i < 16; ++i)
                word |= uint16_t(((image.pixels[base + i] >> p) & 1) << (15 - i));
            writeWord(screen, word);
        }
    }
    return bytes;
}

Image renderIndexed(const Indexed& image) {
    const Mode* mode = findMode(image.planes);
    if (!mode || !validIndexed(image, *mode)) return {};
    const Palette palette = colorsOf(image);
    Image result{mode->width, mode->height, std::vector<uint8_t>(mode->pixels() * 3)};
    for (std::size_t i = 0; i < image.pixels.size(); ++i)
        for (int c = 0; c < 3; ++c) result.rgb[3 * i + c] = uint8_t(palette[image.pixels[i]][c]);
    return result;
}

}  // namespace neost::paint
