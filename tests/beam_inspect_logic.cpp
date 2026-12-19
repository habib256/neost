// Débogueur, lot 6 : inspecteur du faisceau (core/BeamInspect, core/VideoWriteLog).
// Logique pure, puis l'OBSERVATION : une machine dont le Shifter journalise ses écritures
// finit dans le même état, à l'octet près, qu'une machine sans journal.
#include "core/BeamInspect.hpp"
#include "core/Machine.hpp"
#include "core/VideoGlue.hpp"
#include "core/VideoWriteLog.hpp"

#include <cstdio>
#include <filesystem>
#include <memory>
#include <vector>

namespace bi = neost::beaminspect;

namespace {
int g_checks = 0, g_fail = 0;
void check(bool ok, const char* what) {
    ++g_checks;
    if (!ok) { ++g_fail; std::fprintf(stderr, "[beam-inspect] FAIL: %s\n", what); }
}

bi::PixelMap lowMap() {
    bi::PixelMap m;
    m.valid = true;
    m.width = 416; m.height = 285;
    m.topRow = 38; m.firstLine = 63;
    m.visFirstCycle = 56 - 48;
    m.pixelsPerCycle = 1;
    m.cyclesPerLine = 512; m.linesPerFrame = 313;
    m.deStartCycle = 56; m.deEndCycle = 376; m.displayLines = 200;
    m.bytesPer16Pixels = 8;
    return m;
}

void testPure() {
    const bi::PixelMap m = lowMap();
    int line = 0, cycle = 0;
    check(bi::pixelToBeam(m, 48, 38, line, cycle) && line == 63 && cycle == 56, "pixel du coin de l'ecran actif");
    float x = 0, y = 0;
    check(bi::beamToPixel(m, 63, 56, x, y) && x == 48.f && y == 38.f, "faisceau -> pixel, aller-retour");
    check(!bi::beamToPixel(m, 10, 56, x, y), "ligne de blanc vertical : hors du tampon");
    check(!bi::pixelToBeam(m, 416, 0, line, cycle), "hors du tampon");
    bi::PixelMap med = m; med.pixelsPerCycle = 2; med.visFirstCycle = 56; med.topRow = 0; med.bytesPer16Pixels = 4;
    check(bi::pixelToBeam(med, 33, 0, line, cycle) && cycle == 72, "moyenne : deux pixels par cycle");

    // Adresse : ligne nominale, 16 pixels = 8 octets en basse résolution.
    bi::LineState ls; ls.known = true; ls.scrollSnap = 0x40; ls.displayed = true;
    const neost::VideoLineFetch f{0x78000, 160};
    uint32_t a = 0;
    check(bi::addressAt(m, ls, f, 56, a) && a == 0x78000, "premier mot de la ligne");
    check(bi::addressAt(m, ls, f, 56 + 17, a) && a == 0x78008, "deuxieme groupe de 16 pixels");
    check(!bi::addressAt(m, ls, f, 40, a), "bordure gauche : pas d'adresse");
    check(!bi::addressAt(m, ls, f, 376, a), "fin de DE : pas d'adresse");
    bi::LineState open = ls; open.borderMask = glue::LEFT_OFF;
    check(!bi::addressAt(m, open, f, 100, a), "bordure ouverte : adresse non calculee");
    bi::LineState scrolled = ls; scrolled.scrollSnap = 0x40 | 5;
    check(!bi::addressAt(m, scrolled, f, 100, a) && bi::fineScroll(scrolled) == 5, "defilement fin : adresse non calculee");

    const bi::Borders b1 = bi::bordersOf(open, 100, m);
    check(b1.left && !b1.right && !b1.top && !b1.bottom, "bordure gauche ouverte");
    bi::LineState top = ls; top.borderMask = glue::RIGHT_OFF;
    const bi::Borders b2 = bi::bordersOf(top, 40, m);
    check(b2.top && b2.right && !b2.left, "ligne affichee au-dessus de la fenetre nominale : haut ouvert");
    check(bi::bordersOf(ls, 270, m).bottom, "ligne affichee sous la fenetre nominale : bas ouvert");

    // Journal : un mot de palette en deux octets = une entrée ; plafond.
    neost::VideoWriteLog log;
    log.beginFrame();
    log.record(1000, 0xFF8240, 0x0700, 0xFC1000);
    log.record(1000, 0xFF8240, 0x0777, 0xFC1000);
    log.record(1000, 0xFF820A, 0x02, 0xFC1004);
    log.record(600, 0xFF8242, 0x0070, 0xFC0FF0);
    check(log.writes.size() == 3 && log.writes[0].value == 0x0777, "mot de palette fusionne");
    const std::vector<neost::VideoWrite> sorted = bi::sortedByCycle(log.writes);
    check(sorted[0].frameCycle == 600, "tri par cycle");
    const auto [f0, l0] = bi::writesInLine(sorted, 512, 1);
    check(f0 == 0 && l0 == 3 && bi::writesInLine(sorted, 512, 0).second == 0, "ecritures de la ligne 1 (cycles 512-1023)");
    std::array<uint16_t, 16> start{};
    const auto p2 = bi::paletteAtLineStart(start, sorted, 512, 2);
    check(p2[0] == 0x0777 && p2[1] == 0x0070, "palette au debut de la ligne 2");
    const auto p1 = bi::paletteAtLineStart(start, sorted, 512, 1);
    check(p1[0] == 0 && p1[1] == 0, "palette au debut de la ligne 1 : rien avant le cycle 512");
    check(bi::registerName(0xFF8246) == "palette 3" && bi::registerName(0xFF820A) == "sync", "noms des registres");
    log.attached();
    check(!log.fromFrameStart && log.writes.empty(), "attache en cours de trame");

    // Cibles.
    neost::BeamPosition now;
    now.valid = now.hasCycle = true; now.frames = 10; now.line = 100; now.cycle = 200;
    now.cyclesPerLine = 512; now.linesPerFrame = 313;
    bi::Target t = bi::targetAhead(now, 150, 0);
    check(t.frame == 10 && t.line == 150, "point devant : cette trame");
    t = bi::targetAhead(now, 50, 0);
    check(t.frame == 11, "point derriere : trame suivante");
    t = bi::targetAhead(now, 100, 200);
    check(t.frame == 11, "point du faisceau lui-meme : trame suivante");
    check(!bi::reached(now, bi::nextLine(now)), "ligne suivante pas encore atteinte");
    neost::BeamPosition later = now; later.line = 101; later.cycle = 0;
    check(bi::reached(later, bi::nextLine(now)), "ligne suivante atteinte");
    check(!bi::reached(later, bi::nextFrame(now)) && bi::nextFrame(now).frame == 11, "trame suivante");
    neost::BeamPosition last = now; last.line = 312;
    check(bi::nextLine(last).frame == 11 && bi::nextLine(last).line == 0, "derniere ligne : la suivante est la VBL");
    neost::BeamPosition over = now; over.frames = 11; over.line = 0; over.cycle = 0;
    check(bi::reached(over, bi::nextVbl(now)), "VBL atteinte");
}

// Même machine, avec et sans journal : mêmes empreintes, même état sauvegardé.
void testObservation(MachineType type, uint32_t ram, const char* rom, int frames, const char* name) {
    if (!std::filesystem::exists(rom)) { check(false, "ROM EmuTOS absente"); return; }
    auto a = std::make_unique<Machine>(ram, CpuCore::Moira, type);
    auto b = std::make_unique<Machine>(ram, CpuCore::Moira, type);
    // Horloges de date figées : la RTC et l'UltraSatan liraient sinon l'heure de l'hôte à la
    // construction de chaque machine ; une seconde entre les deux donnait 2 FAIL (2026-12-19).
    for (Machine* m : {a.get(), b.get()}) { m->freezeHostClocks(); m->bus.loadTos(rom); m->reset(); }
    neost::VideoWriteLog log;
    b->shifter.setWriteLog(&log);
    std::size_t writes = 0, romWrites = 0, linesRead = 0;
    for (int i = 0; i < frames; ++i) {
        a->runFrame();
        b->runFrame();
        writes += log.writes.size();
        for (const neost::VideoWrite& w : log.writes) if (w.pc >= 0xE00000) ++romWrites;
        if (i == frames - 1) for (const neost::VideoLineFetch& f : log.lines) if (f.bytes > 0) ++linesRead;
    }
    // Quelques pas d'instruction, comme la course de l'inspecteur.
    for (int i = 0; i < 2000; ++i) { a->stepInstruction(); b->stepInstruction(); }
    b->shifter.setWriteLog(nullptr);
    uint64_t ma = 0, ca = 0, mb = 0, cb = 0;
    const bool ha = a->archHash(ma, ca), hb = b->archHash(mb, cb);
    std::vector<uint8_t> sa, sb;
    const bool oka = a->saveState(sa), okb = b->saveState(sb);
    char what[160];
    std::snprintf(what, sizeof what, "%s : empreintes identiques avec et sans journal", name);
    check(ha && hb && ma == mb && ca == cb, what);
    std::snprintf(what, sizeof what, "%s : etats sauvegardes identiques", name);
    check(oka && okb && sa == sb, what);
    const bool stFamily = type != MachineType::Falcon && type != MachineType::Tt;
    if (stFamily) {
        std::snprintf(what, sizeof what, "%s : des ecritures video journalisees, avec le PC de la ROM", name);
        check(writes > 0 && romWrites > 0, what);
        std::snprintf(what, sizeof what, "%s : lignes lues par le compteur video notees", name);
        check(linesRead >= 200, what);
        const bi::PixelMap pm = b->shifter.pixelMap();
        std::snprintf(what, sizeof what, "%s : geometrie du tampon", name);
        check(pm.valid && pm.width == b->shifter.width() && pm.height == b->shifter.height(), what);
    } else {
        std::snprintf(what, sizeof what, "%s : pas de correspondance pixel-faisceau", name);
        check(!b->shifter.pixelMap().valid, what);
    }
    std::fprintf(stderr, "[beam-inspect] %s: %zu writes over %d frames, %zu lines read\n", name, writes, frames, linesRead);
}
}  // namespace

int testBeamInspect() {
    testPure();
    testObservation(MachineType::St, 1u << 20, "roms/etos192uk.img", 120, "ST");
    testObservation(MachineType::Ste, 1u << 20, "roms/etos256uk.img", 120, "STE");
    testObservation(MachineType::Tt, 2u << 20, "roms/etos512uk.img", 30, "TT");
    testObservation(MachineType::Falcon, 4u << 20, "roms/etos512uk.img", 30, "Falcon");
    std::printf("[beam-inspect] %d checks, %d FAIL\n", g_checks, g_fail);
    return g_fail;
}
