// Éditeur de dessin (core/PaintModel) : pixels en plans entrelacés dans les trois
// résolutions du ST, bords, mots à cheval, remplissage, annuler et rétablir, octet changé
// par la machine entre-temps, historique plein, ROM et trous refusés, cache du Mega STE.
// [B] Atari ST Hardware Specification (Atari Corp., 1985), § Video Display : le mot k
// d'un groupe de 16 pixels porte le bit k de l'index, le bit 15 est le pixel de gauche.
#include "core/Bus.hpp"
#include "core/BitmapView.hpp"
#include "core/PaintModel.hpp"

#include <cstdio>
#include <vector>

namespace {
using namespace neost::paint;

int g_checks = 0, g_failures = 0;
void check(bool ok, const char* label) {
    ++g_checks;
    if (!ok) { ++g_failures; std::fprintf(stderr, "[paint] FAIL: %s\n", label); }
}

// Une RAM de test : `ram` octets à partir de 0, lecture seule au-delà de `romFrom`.
struct ArrayMemory : Memory {
    std::vector<uint8_t> bytes;
    uint32_t romFrom;
    explicit ArrayMemory(std::size_t n, uint32_t rom = ~0u) : bytes(n, 0), romFrom(rom) {}
    bool read(uint32_t a, uint8_t& v) const override {
        if (a >= bytes.size()) return false;
        v = bytes[a];
        return true;
    }
    bool write(uint32_t a, uint8_t v) override {
        if (a >= bytes.size() || a >= romFrom) return false;
        bytes[a] = v;
        return true;
    }
};

// Index du pixel relu par l'autre décodeur du dépôt (core/BitmapView).
unsigned viewIndex(const ArrayMemory& m, const Surface& s, int x, int y) {
    return neost::bitmapPixelIndex(m.bytes.data() + s.base + std::size_t(y) * std::size_t(s.strideBytes), s.planes, x);
}

void testResolutions() {
    for (const int planes : {4, 2, 1}) {
        const int stride = planes == 1 ? 80 : 160, height = planes == 1 ? 400 : 200;
        ArrayMemory m(0x10000);
        const Surface s = makeSurface(0x1000, planes, stride, height, 0xFFFFFF);
        check(s.width == (planes == 4 ? 320 : 640), "width from the stride");
        Stroke st;
        Canvas c(m, s, st);
        const unsigned last = colorCount(planes) - 1;
        // Le dernier index au pixel 0, l'index 1 au pixel 15 (fin du groupe), 2 au pixel 16.
        c.setPixel(0, 0, last);
        c.setPixel(15, 0, 1);
        c.setPixel(16, 3, planes > 1 ? 2 : 1);
        c.setPixel(s.width - 1, s.height - 1, last);
        check(viewIndex(m, s, 0, 0) == last && c.pixel(0, 0) == int(last), "pixel 0 holds the last index");
        check(viewIndex(m, s, 15, 0) == 1 && viewIndex(m, s, 14, 0) == 0, "pixel 15: bit 0 of the group");
        check(viewIndex(m, s, 16, 3) == (planes > 1 ? 2u : 1u), "pixel 16 starts the next group");
        check(viewIndex(m, s, s.width - 1, s.height - 1) == last, "last pixel of the image");
        // Octets attendus : pixel 0 = bit 7 de l'octet fort de chaque plan.
        for (int k = 0; k < planes; ++k)
            check((m.bytes[0x1000 + 2 * k] & 0x80) != 0, "pixel 0 sets bit 7 of each plane's high byte");
        check(m.bytes[0x1000 + 1] == 0x01, "pixel 15 sets bit 0 of plane 0's low byte");
        check(m.bytes[0x1000 + 2 * planes] == 0, "pixel 15 stays in its group");
        // Rien en dehors de l'image.
        check(m.bytes[0x0FFF] == 0 && m.bytes[0x1000 + std::size_t(stride) * height] == 0, "nothing outside the image");
    }
}

void testEdges() {
    ArrayMemory m(0x10000);
    const Surface s = makeSurface(0x100, 4, 160, 200, 0xFFFFFF);
    Stroke st;
    Canvas c(m, s, st);
    c.setPixel(-1, 0, 15);
    c.setPixel(320, 0, 15);
    c.setPixel(0, -1, 15);
    c.setPixel(0, 200, 15);
    check(st.edits.empty(), "pixels outside the image are clipped");
    // Pinceau de 8 au coin : seul le quart dans l'image.
    c.brush(0, 0, 8, 1);
    int lit = 0;
    for (int y = 0; y < 8; ++y)
        for (int x = 0; x < 8; ++x) lit += c.pixel(x, y) == 1;
    check(lit == 5 * 5, "brush of 8 at the corner: 5 x 5 inside");
    // Ligne qui sort de l'image : coupée, sans écrire au-delà.
    c.line(310, 5, 340, 5, 1, 2);
    check(c.pixel(319, 5) == 2 && m.bytes[0x100 + 160 * 5 + 160] == 0, "line clipped at the right edge");
    // Mot à cheval : les pixels 7 et 8 sont dans deux octets du même mot.
    Stroke st2;
    Canvas c2(m, s, st2);
    c2.setPixel(7, 10, 1);
    c2.setPixel(8, 10, 1);
    check(m.bytes[0x100 + 1600] == 0x01 && m.bytes[0x100 + 1601] == 0x80, "pixels 7 and 8: both bytes of the word");
    // Largeur de ligne du STE : la ligne y commence à base + y × stride.
    ArrayMemory m3(0x10000);
    const Surface ste = makeSurface(0x200, 4, 160 + 2 * 4, 200, 0xFFFFFF);
    Stroke st3;
    Canvas c3(m3, ste, st3);
    check(ste.width == 336, "STE line width: 168 bytes = 336 pixels");
    c3.setPixel(0, 1, 1);
    check(m3.bytes[0x200 + 168] == 0x80, "STE line width moves line 1");
    // Bresenham, extrémités comprises.
    const auto pts = linePoints(0, 0, 5, 2);
    check(pts.size() == 6 && pts.front().x == 0 && pts.back().x == 5 && pts.back().y == 2, "line ends included");
    check(linePoints(3, 3, 3, 3).size() == 1, "line of one point");
}

void testRectAndFill() {
    ArrayMemory m(0x10000);
    const Surface s = makeSurface(0, 4, 160, 200, 0xFFFFFF);
    Stroke st;
    Canvas c(m, s, st);
    c.rect(10, 10, 20, 15, false, 1, 3);
    check(c.pixel(10, 10) == 3 && c.pixel(20, 15) == 3 && c.pixel(15, 12) == 0, "empty rectangle");
    c.rect(-50, -50, 2, 2, true, 1, 4);
    check(c.pixel(0, 0) == 4 && c.pixel(2, 2) == 4 && c.pixel(3, 3) == 0, "filled rectangle clipped");
    // Remplissage dans le rectangle vide : l'intérieur seulement.
    const int n = c.fill(15, 12, 5);
    check(n == 9 * 4, "fill inside the outline: 9 x 4");
    check(c.pixel(10, 12) == 3 && c.pixel(21, 12) == 0, "fill stops at the outline");
    // Damier : 4 voisins, la diffusion ne passe pas en diagonale.
    ArrayMemory d(0x10000);
    Stroke sd;
    Canvas cd(d, s, sd);
    for (int y = 0; y < 200; ++y)
        for (int x = 0; x < 320; ++x)
            if ((x + y) & 1) cd.setPixel(x, y, 1);
    Stroke sf;
    Canvas cf(d, s, sf);
    check(cf.fill(4, 4, 7) == 1, "checkerboard: one cell only");
    // Bandes verticales de deux colonnes : une bande entière.
    ArrayMemory b(0x10000);
    Stroke sb;
    Canvas cb(b, s, sb);
    for (int y = 0; y < 200; ++y)
        for (int x = 0; x < 320; ++x)
            if ((x >> 1) & 1) cb.setPixel(x, y, 2);
    Stroke sbf;
    Canvas cbf(b, s, sbf);
    check(cbf.fill(0, 0, 9) == 2 * 200, "stripes: one stripe of 2 x 200");
    check(cbf.fill(0, 0, 9) == 0, "fill with the same colour does nothing");
}

void testUndo() {
    ArrayMemory m(0x10000);
    const Surface s = makeSurface(0, 4, 160, 200, 0xFFFFFF);
    History h;
    Stroke st;
    Canvas c(m, s, st);
    c.line(0, 0, 40, 0, 1, 15);
    const std::vector<uint8_t> drawn = m.bytes;
    h.push(std::move(st));
    check(h.canUndo() && !h.canRedo(), "one stroke to undo");
    auto r = h.undo(m);
    check(r.done && r.kept == 0 && c.pixel(0, 0) == 0 && c.pixel(40, 0) == 0, "undo restores the bytes");
    r = h.redo(m);
    check(r.done && r.kept == 0 && m.bytes == drawn, "redo puts them back");
    // La machine change un octet du trait : annuler le laisse tel quel et le compte.
    m.bytes[2] = 0x5A;
    r = h.undo(m);
    check(r.kept == 1 && m.bytes[2] == 0x5A, "undo keeps a byte the machine changed");
    int left = 0;
    for (const uint8_t b : m.bytes) left += b != 0;
    check(left == 1, "undo restores the other bytes");
    r = h.redo(m);
    check(r.kept == 1 && m.bytes[2] == 0x5A, "redo keeps it too");
    // Un trait qui ne change rien n'entre pas ; un nouveau trait efface le rétablissement.
    Stroke none;
    h.push(std::move(none));
    check(h.undoCount() == 1, "an empty stroke is not kept");
    h.undo(m);
    Stroke st2;
    Canvas c2(m, s, st2);
    c2.setPixel(100, 100, 1);
    h.push(std::move(st2));
    check(!h.canRedo(), "a new stroke clears redo");
    // Octet repassé deux fois : une entrée, valeur de départ et dernière valeur.
    Stroke st3;
    Canvas c3(m, s, st3);
    c3.setPixel(200, 50, 1);
    c3.setPixel(200, 50, 2);
    c3.setPixel(200, 50, 0);
    st3.finish();
    check(st3.edits.empty(), "a byte back to its first value is dropped");
    // Échap : le trait en cours est défait sans entrer dans l'historique.
    Stroke st4;
    Canvas c4(m, s, st4);
    const std::vector<uint8_t> before = m.bytes;
    c4.brush(60, 60, 4, 9);
    History::revert(m, st4);
    check(m.bytes == before, "escape reverts the stroke in progress");
}

void testHistoryBound() {
    ArrayMemory m(0x10000);
    const Surface s = makeSurface(0, 4, 160, 200, 0xFFFFFF);
    History h(1000, 3);
    for (int i = 0; i < 5; ++i) {
        Stroke st;
        Canvas c(m, s, st);
        c.setPixel(i * 16, 0, 1);
        h.push(std::move(st));
    }
    check(h.undoCount() == 3, "history keeps the last 3 strokes");
    History small(10, 100);
    for (int i = 0; i < 4; ++i) {
        Stroke st;
        Canvas c(m, s, st);
        c.line(0, 10 + i, 15, 10 + i, 1, 15);   // 4 plans × 2 octets = 8 octets
        small.push(std::move(st));
    }
    check(small.undoCount() == 1 && small.edits() <= 10, "history bounded in bytes");
    // L'historique vidé ne réécrit plus rien.
    small.clear();
    check(!small.canUndo() && !small.undo(m).done, "cleared history undoes nothing");
}

void testWideFormats() {
    ArrayMemory m(0x40000);
    const Surface tt = makeSurface(0, 8, 320, 480, 0xFFFFFFFF);
    Stroke st;
    Canvas c(m, tt, st);
    check(tt.width == 320, "8 planes: 320 pixels");
    c.setPixel(17, 2, 0xA5);
    check(c.pixel(17, 2) == 0xA5 && viewIndex(m, tt, 17, 2) == 0xA5, "8 planes: index 165");
    const Surface tc = makeSurface(0x20000, 16, 640, 200, 0xFFFFFFFF);
    Stroke s2;
    Canvas c2(m, tc, s2);
    check(tc.width == 320, "16 bits: 320 pixels");
    c2.setPixel(3, 1, 0xF81F);
    check(m.bytes[0x20000 + 640 + 6] == 0xF8 && m.bytes[0x20000 + 640 + 7] == 0x1F, "16 bits: big-endian word");
    check(c2.pixel(3, 1) == 0xF81F, "16 bits: read back");
}

void testReadOnly() {
    // ROM simulée : l'écriture est refusée, comptée, et la diffusion s'arrête.
    ArrayMemory m(0x10000, 0x8000);
    const Surface s = makeSurface(0x7F00, 4, 160, 4, 0xFFFFFF);   // la ROM commence au milieu de la ligne 1
    Stroke st;
    Canvas c(m, s, st);
    check(c.fill(0, 0, 6) == 320 * 4, "fill visits each pixel once even when writes fail");
    // Couleur 6 : seuls les plans 1 et 2 changent, la moitié des octets de la ROM.
    check(st.refused() == (0x7F00 + 640 - 0x8000) / 2 && m.bytes[0x8000] == 0, "read-only bytes are refused once each and left alone");
    check(c.pixel(0, 1) == 6 && c.pixel(0, 2) == 0, "RAM painted, ROM untouched");
    // Image au bord de la mémoire : un trou se lit -1.
    const Surface hole = makeSurface(0xFFF0, 4, 160, 2, 0xFFFFFF);
    Stroke sh;
    Canvas ch(m, hole, sh);
    check(ch.pixel(0, 1) == -1, "a hole reads -1");
}

void testBus() {
    // Bus réel : RAM écrite, ROM, registres et trous refusés, rien n'y change.
    Bus bus(512 * 1024, MachineType::Ste);
    bus.rom.assign(0x40000, 0x4E);
    bus.romBase = 0xE00000;
    BusMemory mem(bus, nullptr);
    check(mem.write(0x10000, 0xAB) && bus.ram[0x10000] == 0xAB, "RAM written");
    check(!mem.write(0xE00010, 0x00) && bus.rom[0x10] == 0x4E, "ROM refused");
    const uint16_t pal = bus.peek16(0xFF8240);
    check(!mem.write(0xFF8240, 0x07) && bus.peek16(0xFF8240) == pal, "registers refused");
    check(!mem.write(0xFA0000, 0x00), "cartridge refused");
    uint8_t v = 0;
    const bool mapped = bus.peekMapped8(0x200000, v);
    check(!mapped && !mem.write(0x200000, 0x11), "hole refused (512 KB machine, $200000)");
    // Une image posée sur la ROM : rien ne change, chaque octet refusé une fois.
    const Surface s = makeSurface(0xE00000, 4, 160, 2, 0xFFFFFF);
    Stroke st;
    Canvas c(mem, s, st);
    c.rect(0, 0, 319, 1, true, 1, 15);
    check(st.refused() == 320 && st.edits.empty() && bus.rom[0] == 0x4E && bus.rom[319] == 0x4E, "image on the ROM refused");

    // Mega STE, cache allumé : une ligne cachée ne survit pas à l'écriture de l'éditeur.
    Bus mste(1024 * 1024, MachineType::MegaSte);
    mste.megaSteCacheCtrl = 0x01;
    mste.ram[0x8000] = 0x12; mste.ram[0x8001] = 0x34;
    mste.megaSteCacheUpdate(0x8000, 2, 0x1234, false, true);
    uint16_t cached = 0;
    check(mste.megaSteCacheRead(0x8000, 2, cached, true) && cached == 0x1234, "Mega STE: word in the cache");
    BusMemory mm(mste, nullptr);
    check(!mm.write(0xE00000, 0) && mste.megaSteCacheRead(0x8000, 2, cached, true), "a refused write keeps the cache");
    check(mm.write(0x8000, 0x56) && mm.flushed(), "Mega STE: write flushes once");
    check(!mste.megaSteCacheRead(0x8000, 2, cached, true), "Mega STE: the CPU no longer sees the stale word");
    check(mste.ram[0x8000] == 0x56, "Mega STE: RAM written");
}
}  // namespace

int testPaintModel() {
    g_checks = g_failures = 0;
    testResolutions();
    testEdges();
    testRectAndFill();
    testUndo();
    testHistoryBound();
    testWideFormats();
    testReadOnly();
    testBus();
    std::printf("[paint] %d checks, %d FAIL\n", g_checks, g_failures);
    return g_failures;
}
