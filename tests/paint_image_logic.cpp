// Import, cadrage, conversion ST/STE et formats image Atari de l'éditeur de dessin.
#include "util/PaintImage.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>

#define STB_IMAGE_WRITE_STATIC
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STBI_WRITE_NO_STDIO
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#endif
#include "stb_image_write.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace {
using namespace neost::paint;

int g_checks = 0, g_failures = 0;

void check(bool ok, const char* label) {
    ++g_checks;
    if (!ok) {
        ++g_failures;
        std::fprintf(stderr, "[paint-image] FAIL: %s\n", label);
    }
}

void appendBytes(void* context, void* data, int size) {
    auto& bytes = *static_cast<std::vector<uint8_t>*>(context);
    const auto* begin = static_cast<const uint8_t*>(data);
    bytes.insert(bytes.end(), begin, begin + size);
}

Image solid(int w, int h, uint8_t value) {
    return {w, h, std::vector<uint8_t>(std::size_t(w) * h * 3, value)};
}

int channel(const Image& img, int x, int y, int c = 0) {
    const auto offset = (std::size_t(y) * img.width + x) * 3 + c;
    return offset < img.rgb.size() ? img.rgb[offset] : -1;
}

void testImport() {
    std::vector<uint8_t> bytes;
    Image image;
    std::string error = "Previous error";
    const uint8_t rgba[] = {23, 45, 67, 255, 255, 255, 255, 128, 9, 8, 7, 0};
    check(stbi_write_png_to_func(appendBytes, &bytes, 3, 1, 4, rgba, 12) != 0
          && loadImage(bytes, image, error) && error.empty()
          && image.width == 3 && image.height == 1
          && image.rgb == std::vector<uint8_t>{23, 45, 67, 188, 188, 188, 0, 0, 0},
          "PNG: RGB order and alpha over black");

    if (bytes.size() >= 20) {
        bytes[16] = 0x7f;  // octet fort de largeur dans IHDR
        check(!loadImage(bytes, image, error) && !error.empty() && image.width == 3,
              "PNG: reject oversized dimensions before replacing the output");
    }

    bytes.clear();
    const uint8_t rgb[] = {11, 55, 190, 25, 52, 94, 5, 200, 17, 100, 19, 255};
    check(stbi_write_bmp_to_func(appendBytes, &bytes, 2, 2, 3, rgb) != 0
          && loadImage(bytes, image, error) && error.empty()
          && image.width == 2 && image.height == 2
          && image.rgb == std::vector<uint8_t>(rgb, rgb + sizeof rgb),
          "BMP: bottom-up rows, row padding and BGR order");

    bytes.clear();
    const Image flat = solid(8, 8, 123);
    check(stbi_write_jpg_to_func(appendBytes, &bytes, 8, 8, 3, flat.rgb.data(), 95) != 0
          && loadImage(bytes, image, error) && image.width == 8 && image.height == 8
          && image.rgb.size() == flat.rgb.size()
          && std::all_of(image.rgb.begin(), image.rgb.end(), [](int v) { return std::abs(v - 123) <= 2; }),
          "JPEG: RGB output and dimensions");

    check(!loadImage({0xff, 0xd8, 0xff}, image, error) && !error.empty() && image.width == 8
          && !loadImage({}, image, error), "Invalid input leaves the decoded image intact");
}

void testResize() {
    const Image white = solid(4, 2, 255);
    const Image fit = resizeImage(white, 4, 4, false, 1, 0, 0);
    check(fit.width == 4 && fit.height == 4
          && channel(fit, 0, 0) == 0 && channel(fit, 0, 1) == 255
          && channel(fit, 3, 2) == 255 && channel(fit, 3, 3) == 0,
          "Fit keeps aspect ratio and centers the black bands");
    const Image crop = resizeImage(white, 4, 4, true, 1, 0, 0);
    check(crop.rgb == solid(4, 4, 255).rgb, "Crop fills the frame without dark edges");

    Image bars = solid(12, 4, 0);
    for (int y = 0; y < 4; ++y)
        for (int x = 0; x < 12; ++x) bars.rgb[3 * (y * 12 + x) + x / 4] = 255;
    const Image left = resizeImage(bars, 4, 4, true, 1, -1, 0);
    const Image center = resizeImage(bars, 4, 4, true, 1, 0, 0);
    const Image right = resizeImage(bars, 4, 4, true, 1, 1, 0);
    check(channel(left, 1, 1, 0) == 255 && channel(center, 1, 1, 1) == 255
          && channel(right, 1, 1, 2) == 255, "Horizontal pan selects either edge or the center");
    check(resizeImage(bars, 4, 4, true, 9, 2, 0).rgb
          == resizeImage(bars, 4, 4, true, 4, 1, 0).rgb, "Zoom and pan clamp to their supported range");

    Image rows = solid(4, 12, 0);
    std::fill(rows.rgb.begin() + 6 * 4 * 3, rows.rgb.end(), 255);
    const Image top = resizeImage(rows, 4, 4, true, 2, 0, -1);
    const Image bottom = resizeImage(rows, 4, 4, true, 2, 0, 1);
    check(top.rgb == solid(4, 4, 0).rgb && bottom.rgb == solid(4, 4, 255).rgb,
          "Vertical pan reaches both edges while zoomed");

    Image checker = solid(64, 64, 0);
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 64; ++x)
            if ((x + y) & 1) std::fill_n(&checker.rgb[3 * (y * 64 + x)], 3, uint8_t(255));
    const Image reduced = resizeImage(checker, 8, 8, false, 1, 0, 0);
    check(reduced.rgb.size() == 8 * 8 * 3
          && std::all_of(reduced.rgb.begin(), reduced.rgb.end(), [](int v) { return v >= 186 && v <= 190; }),
          "Lanczos reduction averages fine detail in linear light");

    check(resizeImage(bars, 12, 4, true, 1, -1, 1).rgb == bars.rgb
          && resizeImage({2, 2, {0}}, 4, 4, false, 1, 0, 0).rgb.empty()
          && resizeImage(white, 0, 4, false, 1, 0, 0).rgb.empty()
          && resizeImage(white, 4, 4, false, std::numeric_limits<float>::quiet_NaN(), 0, 0).rgb.empty(),
          "Identity resize and malformed geometry");
}

void testQuantize() {
    Image colors = solid(320, 200, 0);
    for (int x = 0; x < 320; ++x) {
        const int c = x / 20;
        for (int y = 0; y < 200; ++y) {
            const auto idx = 3 * (y * 320 + x);
            colors.rgb[idx] = uint8_t((c & 3) * 34);
            colors.rgb[idx + 1] = uint8_t((c >> 2) * 68);
            colors.rgb[idx + 2] = 238;
        }
    }
    const Indexed st = quantize(colors, 4, false, 0);
    check(st.planes == 4 && renderIndexed(st).rgb == colors.rgb
          && std::all_of(st.palette.begin(), st.palette.end(), [](uint16_t w) { return (w & ~0x777) == 0; }),
          "ST: preserve sixteen exact colors with three bits per channel");

    const Image mid = solid(640, 200, 17);
    const Indexed ste = quantize(mid, 2, true, 0);
    check(ste.planes == 2 && ste.palette[0] == 0x888 && renderIndexed(ste).rgb == mid.rgb,
          "STE: the high register bit contributes the smallest color step");

    Image gradient = solid(640, 200, 0);
    for (int y = 0; y < 200; ++y)
        for (int x = 0; x < 640; ++x)
            std::fill_n(&gradient.rgb[3 * (y * 640 + x)], 3, uint8_t(x * 238 / 639));
    const Indexed full = quantize(gradient, 2, false, 100);
    const Indexed fullAgain = quantize(gradient, 2, false, 120);
    const Indexed off = quantize(gradient, 2, false, 0);
    const Indexed offAgain = quantize(gradient, 2, false, -1);
    check(full.pixels.size() == 640 * 200 && off.pixels.size() == full.pixels.size()
          && full.palette == off.palette && full.pixels != off.pixels
          && full.pixels == fullAgain.pixels && off.pixels == offAgain.pixels
          && std::all_of(full.pixels.begin(), full.pixels.end(), [](int p) { return p < 4; }),
          "Dither adjusts pixel mapping, clamps to 0..100 and is reproducible");

    const Image gray = solid(640, 400, 120);
    const Indexed mono = quantize(gray, 1, false, 100);
    const auto white = std::count(mono.pixels.begin(), mono.pixels.end(), uint8_t(1));
    check(mono.planes == 1 && mono.palette[0] == 0 && mono.palette[1] == 0x777
          && white > 110000 && white < 130000, "Mono: diffuse luminance between black and white");
    const Indexed native = quantize(solid(16, 10, 50), 4, true, 0);
    check(native.pixels.size() == 320 * 200 && quantize(gray, 3, false, 0).planes == 0
          && quantize({}, 4, false, 0).planes == 0,
          "Quantize fits to native dimensions and rejects invalid planes or pixels");
}

void testAtariFiles() {
    const int widths[] = {320, 640, 640}, heights[] = {200, 200, 400};
    for (int res = 0; res < 3; ++res) {
        const int planes = 4 >> res;
        for (bool neo : {false, true}) {
            const std::size_t header = neo ? 128 : 34, palette = neo ? 4 : 2;
            std::vector<uint8_t> fixture(header + 32000);
            fixture[neo ? 3 : 1] = uint8_t(res);
            fixture[palette] = 0x08;
            fixture[palette + 1] = 0x17;
            fixture[header] = 0x80;      // plan 0, pixel 0
            fixture[header + 1] = 0x01;  // plan 0, pixel 15
            fixture[header + 2 * planes] = 0x80; // plan 0, pixel 16
            if (planes > 1) fixture[header + 2] = 0x40; // plan 1, pixel 1
            if (planes > 2) fixture[header + 6] = 0x80; // plan 3, pixel 0
            fixture.back() = 0x01;

            Indexed image;
            const bool decoded = decodeAtari(fixture, image);
            check(decoded && image.planes == planes && image.palette[0] == 0x817
                  && image.pixels.size() == std::size_t(widths[res] * heights[res]),
                  "Atari header: dimensions and big-endian palette");
            if (!decoded || image.pixels.size() < 17) continue;
            check(image.pixels[0] == (planes == 4 ? 9 : 1)
                  && image.pixels[1] == (planes >= 2 ? 2 : 0)
                  && image.pixels[15] == 1 && image.pixels[16] == 1
                  && image.pixels.back() == (1 << (planes - 1)),
                  "Atari screen: leftmost bit, interleaved planes and next group");
            const auto encoded = encodeAtari(image, neo);
            if (neo) {
                fixture[58] = uint8_t(widths[res] >> 8);
                fixture[59] = uint8_t(widths[res]);
                fixture[60] = uint8_t(heights[res] >> 8);
                fixture[61] = uint8_t(heights[res]);
            }
            check(encoded == fixture, "Atari encoding matches the independent byte layout");

            if (!neo) {
                auto elite = fixture;
                elite.resize(elite.size() + 32, 0x55);
                Indexed readElite;
                check(decodeAtari(elite, readElite) && readElite.pixels == image.pixels
                      && readElite.palette == image.palette, "Read uncompressed DEGAS Elite");
            }
            const Image rendered = renderIndexed(image);
            check(rendered.width == widths[res] && rendered.height == heights[res]
                  && (planes == 1 ? channel(rendered, 2, 0) == 255 && channel(rendered, 0, 0) == 0
                                  : channel(rendered, 2, 0) == 17 && channel(rendered, 2, 0, 2) == 238),
                  "Render palette or monochrome polarity");
            if (planes == 1) {
                image.palette[0] = 0;
                image.palette[1] = 0x700;
                const Image reversed = renderIndexed(image);
                check(channel(reversed, 2, 0) == 0 && channel(reversed, 0, 0, 1) == 255,
                      "Mono ignores the second palette entry");
            }
            auto invalid = fixture;
            invalid[0] = 0x80;
            check(!decodeAtari(invalid, image) && image.planes == planes,
                  "Reject invalid NEO ID or compressed DEGAS marker");
            fixture.pop_back();
            check(!decodeAtari(fixture, image), "Reject truncated Atari screen");
            image.pixels[0] = uint8_t(1 << planes);
            check(encodeAtari(image, neo).empty() && renderIndexed(image).rgb.empty(),
                  "Reject out-of-range palette index");
        }
    }
    Indexed empty;
    check(encodeAtari({4, {0}, {}}, false).empty() && !decodeAtari({}, empty),
          "Reject incomplete or empty inputs");
}

}  // namespace

int testPaintImage() {
    g_checks = g_failures = 0;
    testImport();
    testResize();
    testQuantize();
    testAtariFiles();
    std::printf("[paint-image] %d checks, %d FAIL\n", g_checks, g_failures);
    return g_failures;
}
