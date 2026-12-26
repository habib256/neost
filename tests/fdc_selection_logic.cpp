// Sélection PSG et index avant accès WD1772 : registres publics + Scheduler.
// Références Hatari : psg.c:FDC_SetDriveSide, fdc.c:FDC_UpdateAll et accès $8604.
#include "core/Bus.hpp"
#include "TestTemp.hpp"   // dossiers temporaires par processus
#include "core/Scheduler.hpp"
#include "core/StateArchive.hpp"
#include "core/YM2149.hpp"
#include "io/Fdc.hpp"
#include "io/Mfp.hpp"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <vector>

namespace {
struct Checks {
    int count = 0, failures = 0;
    void equal(const char* label, int64_t got, int64_t expected) {
        ++count;
        if (got == expected) return;
        ++failures;
        std::fprintf(stderr, "[fdc-selection] FAIL %s: got %lld, expected %lld\n",
                     label, static_cast<long long>(got), static_cast<long long>(expected));
    }
};
struct Rig {
    Bus bus{512 * 1024};
    YM2149 psg;
    Mfp mfp;
    Scheduler sched;
    Fdc fdc{bus, psg, mfp};
    int64_t live = 0;
    int pulses = 0;
    Rig() {
        sched.setLiveClock([this] { return live; });
        sched.setCallback(Scheduler::FDC, [this] { fdc.onFdcEvent(); });
        fdc.setScheduler(&sched);
        fdc.setHostWriteBack(false);
        fdc.setSoundSink([this](FdcSound sound) { if (sound == FdcSound::Index) ++pulses; });
        // Même connexion que Machine::Machine ; aucun accès FDC dans select().
        psg.setPortASink([this](uint8_t) { fdc.refreshDriveSide(); });
        psg.reset(); fdc.reset(true); mfp.reset();
        mfp.write8(0xFFFA09, 0x80); // capturer le front GPIP5 dans IPRB, même après clear IRQ
    }
    void select(uint8_t value) { psg.write8(0xFF8800, 7); psg.write8(0xFF8802, 0xC0); psg.write8(0xFF8800, 14); psg.write8(0xFF8802, value); }
    void mode(uint16_t value) {
        fdc.write8(0xFF8606, uint8_t(value >> 8)); fdc.write8(0xFF8607, uint8_t(value));
    }
    void data(uint8_t value) { fdc.write8(0xFF8604, 0); fdc.write8(0xFF8605, value); }
    uint8_t reg(uint16_t addressBits) { mode(0x80 | addressBits); return fdc.read8(0xFF8605); }
    void reg(uint16_t addressBits, uint8_t value) { mode(0x80 | addressBits); data(value); }
    bool irq() { return !(mfp.read8(0xFFFA01) & 0x20); }
    bool pending() { return mfp.read8(0xFFFA0D) & 0x80; }
    void advance(int64_t at) { live = at; sched.runTo(at); }
    bool next() {
        const int64_t due = sched.nextDue();
        if (due < 0) return false;
        advance(due); return true;
    }
    bool finish() {
        // Ne pas lire STR : cela masquerait une sélection seulement PULL.
        for (unsigned n = 0; n < 100000 && !irq(); ++n) if (!next()) return false;
        return irq();
    }
    void read(uint8_t sector = 2, uint8_t command = 0x88, uint8_t count = 1) {
        mode(0x90); data(count);
        fdc.write8(0xFF860D, 0); fdc.write8(0xFF860B, 0x20); fdc.write8(0xFF8609, 0);
        reg(4, sector); reg(0, command);
    }
    uint32_t address() {
        return (uint32_t(fdc.read8(0xFF8609)) << 16)
             | (uint32_t(fdc.read8(0xFF860B)) << 8) | fdc.read8(0xFF860D);
    }
    int64_t armIndex() {
        select(5); reg(0, 0xD4); next();
        // Le premier handler initialise la phase puis attend précisément l'index.
        return sched.nextDue();
    }
};
}

int testFdcSelection() {
    Checks c;
    std::filesystem::path work;
    bool made = false;
    for (int n = 0; n < 1000 && !made; ++n) {
        work = neost::testtmp::root() / ("neost-fdc-selection-" + std::to_string(n));
        std::error_code ec; made = std::filesystem::create_directory(work, ec);
        if (ec) break;
    }
    c.equal("répertoire temporaire exclusif", made, true);
    if (!made) return c.failures;
    struct Cleanup {
        std::filesystem::path path;
        ~Cleanup() { std::error_code ec; std::filesystem::remove_all(path, ec); }
    } cleanup{work};
    std::filesystem::path paths[2] = {work / "a.st", work / "b.st"};
    for (int drive = 0; drive < 2; ++drive) {
        // 1 piste, 2 faces, 2 secteurs : la donnée distingue lecteur ET face.
        std::vector<uint8_t> image(2048, uint8_t(0xA0 + 0x10 * drive));
        std::fill(image.begin() + 512, image.begin() + 1024, uint8_t(0xA2 + 0x10 * drive));
        std::fill(image.begin() + 1536, image.end(), uint8_t(0xA3 + 0x10 * drive));
        image[0x13] = 4; image[0x14] = 0;
        image[0x18] = 2; image[0x19] = 0; image[0x1A] = 2; image[0x1B] = 0;
        FILE* file = std::fopen(paths[drive].string().c_str(), "wb");
        c.equal("création image", file != nullptr, true);
        if (!file) return c.failures;
        const bool written = std::fwrite(image.data(), 1, image.size(), file) == image.size();
        const bool closed = std::fclose(file) == 0;
        c.equal("image complète", written && closed, true);
        if (!written || !closed) return c.failures;
    }
    // Changement de média moteur lancé. La graine 7 donne un décalage
    // de 1 892 583 cycles, entre les périodes des pistes DD de 6268 et 8000
    // octets. Une phase calculée sur la mauvaise piste crée un index immédiat.
    const auto mixed = work / "mixed.stx";
    const auto wd = work / "mixed.wd1772";
    std::vector<uint8_t> base = {'R','S','Y',0,3,0,0,0,0,0,2,0,0,0,0,0};
    for (int face : {0, 1}) {
        const int length = face ? 6268 : 8000;
        base.insert(base.end(), {16,0,0,0, 0,0,0,0, 0,0,1,0,
                                uint8_t(length), uint8_t(length >> 8), uint8_t(face << 7), 0});
    }
    std::ofstream(mixed, std::ios::binary).write(reinterpret_cast<const char*>(base.data()), base.size());
    StxImage image;
    if (!image.parse(base)) return 1;
    image.saveTracks.emplace_back();
    image.saveTracks.back().data.assign(12536, 0x4E);
    if (!image.saveWd1772(wd.string())) return 1;
    std::vector<uint8_t> state;
    for (int scenario : {0, 1, 2}) {
        Rig r;
        c.equal("index : montage initial", r.fdc.loadImage(paths[0].string()), true);
        r.live = 10000000;
        r.armIndex();
        r.fdc.setIndexSeed(7);
        if (scenario == 0) {
            c.equal("index : compagnon HD sur base DD", r.fdc.loadImage(mixed.string()), true);
            auto ar = StateArchive::saver(state);
            r.fdc.writeMedia(ar, 0);
            std::filesystem::remove(wd);
        } else if (scenario == 1) {
            c.equal("index : montage lecteur B", r.fdc.loadImage(mixed.string(), 1), true);
            r.select(2); // lecteur B et face 1 en une seule écriture PSG
        } else {
            auto ar = StateArchive::loader(state.data(), state.size());
            const auto copy = Fdc::readMediaCopy(ar);
            c.equal("index : remontage par la copie", copy && r.fdc.restoreMedia(0, *copy), true);
        }
        (void)r.reg(2);
        c.equal("index : aucune impulsion au changement", r.pulses, 0);
        c.equal("index : aucune IRQ au changement", r.irq(), false);
        r.live += 1500000;
        (void)r.reg(2);
        c.equal("index : première impulsion sur le nouveau tour", r.pulses, 1);
    }
    {
        Rig r;
        c.equal("index : deux faces de longueurs différentes", r.fdc.loadImage(mixed.string()), true);
        r.live = 10000000;
        r.fdc.setIndexSeed(7);
        r.armIndex();
        r.select(4); // même lecteur, face plus courte
        (void)r.reg(2);
        c.equal("index : le changement de face seul ne boucle pas le tour", r.pulses, 0);
        r.live += 180000;
        (void)r.reg(2);
        c.equal("index : fin du tour sur la face courte", r.pulses, 1);
    }
    // Sans I2, la surveillance du moteur au repos garde sa sonde
    // lors d’une nouvelle sélection. Avec I2, viser le premier front.
    for (bool interrupt : {false, true}) {
        Rig r;
        c.equal("repos : montage", r.fdc.loadImage(paths[0].string()), true);
        r.live = 10000000;
        r.select(5);
        r.fdc.setIndexSeed(1);
        r.reg(0, interrupt ? 0xD4 : 0xD0);
        r.next();
        const int64_t probe = r.sched.nextDue();
        r.select(7);
        r.fdc.setIndexSeed(7);
        r.select(5);
        c.equal("repos : seule I2 recale la sonde", r.sched.nextDue() != probe, interrupt);
        for (int i = 0; i < 12 && r.fdc.motorOn(); ++i) r.next();
        c.equal("repos : arrêt après neuf tours", r.pulses, 9);
        c.equal("repos : moteur arrêté", r.fdc.motorOn(), false);
        c.equal("repos : interruption conditionnelle", r.irq(), interrupt);
    }
    // Deux pistes dont les mesures ne diffèrent que d’un octet MFM.
    // Le changement de face décale la fin du tour d’un octet entier.
    {
        const auto close = work / "close.stx";
        auto tracks = base;
        tracks[16 + 12] = uint8_t(6269 & 255);
        tracks[16 + 13] = uint8_t(6269 >> 8);
        std::ofstream(close, std::ios::binary).write(reinterpret_cast<const char*>(tracks.data()), tracks.size());
        int64_t due[2] = {};
        for (int split : {0, 1}) {
            Rig r;
            c.equal("phase : lecteur A", r.fdc.loadImage(paths[0].string()), true);
            c.equal("phase : lecteur B", r.fdc.loadImage(close.string(), 1), true);
            r.live = 10000000;
            r.armIndex();
            r.fdc.setIndexSeed(5);
            if (split) r.select(3);
            const int64_t first = r.sched.nextDue();
            r.select(2);
            due[split] = r.sched.nextDue();
            if (split) c.equal("phase : un octet de moins", first - due[split], 256);
            c.equal("phase : pas de front à la sélection", r.pulses, 0);
        }
        c.equal("phase : sélection simultanée ou au même cycle", due[0], due[1]);
    }
    // Aucun accès WD après la sélection. Seul le réveil de l’ordonnanceur
    // peut signaler l’index ou démarrer le transfert de piste.
    for (int cmd : {0xD4, 0xE8, 0xF8, 0x00}) {
        for (bool shorter : {true, false}) {
            Rig r;
            c.equal("attente : montage des deux faces", r.fdc.loadImage(mixed.string()), true);
            r.live = 10000000;
            r.fdc.setIndexSeed(shorter ? 7 : 5);
            r.select(shorter ? 5 : 4);
            r.reg(0, uint8_t(cmd));
            r.next();
            if (cmd == 0) r.next(); // première sonde de montée en régime
            const int64_t oldDue = r.sched.nextDue();
            r.select(shorter ? 4 : 5);
            const int64_t due = r.sched.nextDue();
            c.equal("attente : échéance suit la face", shorter ? due < oldDue : due > oldDue, true);
            r.advance(due - 1);
            c.equal("attente : aucun front avant échéance", r.pulses, 0);
            r.advance(due);
            c.equal("attente : réveil sur le premier index", r.pulses, 1);
            if (cmd == 0xD4) c.equal("attente : IRQ sans lecture WD", r.irq(), true);
        }
    }
    {
        Rig r;
        c.equal("dernier cycle : montage STX", r.fdc.loadImage(mixed.string()), true);
        r.live = 10000000;
        const int64_t due = r.armIndex();
        r.advance(due - 1);
        r.select(4);
        c.equal("dernier cycle : ne pas sauter un tour", r.sched.nextDue(), due);
        r.advance(due);
        c.equal("dernier cycle : IRQ à l’index", r.irq(), true);
    }
    {
        Rig r;
        c.equal("réinsertion : lecteur initial", r.fdc.loadImage(paths[0].string()), true);
        r.live = 10000000;
        r.fdc.setIndexSeed(1);
        r.armIndex();
        r.fdc.setIndexSeed(7);
        c.equal("réinsertion : piste longue", r.fdc.loadImage(mixed.string()), true);
        r.advance(r.live + 180000);
        c.equal("réinsertion : IRQ sans lecture WD", r.irq(), true);
    }
    for (int cmd : {0xE8, 0xF8}) {
        for (bool eject : {false, true}) {
            Rig r;
            c.equal("piste : montage initial", r.fdc.loadImage(paths[0].string()), true);
            r.live = 10000000;
            r.select(5);
            r.reg(0, uint8_t(cmd));
            r.next();
            if (eject) r.fdc.eject();
            else r.select(7);
            r.next(); // échéance de l’ancien index, sans disquette sélectionnée
            c.equal("piste : aucun index sans média", r.pulses, 0);
            r.fdc.setIndexSeed(1);
            if (eject) c.equal("piste : réinsertion", r.fdc.loadImage(paths[0].string()), true);
            else r.select(5);
            c.equal("piste : attendre le vrai front après retour", r.sched.nextDue() - r.live > 1000000, true);
            r.next();
            c.equal("piste : reprise au premier index", r.pulses, 1);
        }
    }
    // Deux cylindres sur la même face. La graine 7 place la tête en fin
    // de piste longue, la graine 5 à environ 84 % de la piste courte.
    const auto stepped = work / "stepped.stx";
    auto tracks = base;
    tracks[16 + 16 + 14] = 1; // deuxième descripteur, cylindre 1 face 0
    std::ofstream(stepped, std::ios::binary).write(reinterpret_cast<const char*>(tracks.data()), tracks.size());
    const struct { uint8_t command, start; } moves[] = {
        {0x58, 0}, {0x18, 0}, {0x78, 1}, {0x18, 1}, {0x08, 1}
    };
    for (const auto& move : moves) {
        Rig r;
        r.live = 10000000;
        r.select(5);
        r.reg(0, move.start ? 0x58 : 0x08); // placer la tête avant insertion
        c.equal("pas : position initiale", r.finish(), true);
        (void)r.reg(0);
        r.fdc.setIndexSeed(move.start ? 5 : 7);
        c.equal("pas : montage moteur lancé", r.fdc.loadImage(stepped.string()), true);
        r.pulses = 0;
        r.reg(6, 1 - move.start);
        r.reg(0, move.command);
        c.equal("pas : commande terminée", r.finish(), true);
        (void)r.reg(0);
        c.equal("pas : cylindre atteint", r.reg(2), 1 - move.start);
        c.equal("pas : aucun index anticipé", r.pulses, 0);
        r.live += move.start ? 400000 : 150000;
        (void)r.reg(2);
        c.equal("pas : premier index à la nouvelle période", r.pulses, 1);
    }
    const struct { uint8_t porta, expected; } selections[] = {
        {5, 0xA2}, {4, 0xA3}, {3, 0xB2}, {2, 0xB3}, {1, 0xA2}, {0, 0xA3}
    };
    for (const auto& selection : selections) {
        Rig r;
        c.equal("montage lecteur A", r.fdc.loadImage(paths[0].string(), 0), true);
        c.equal("montage lecteur B", r.fdc.loadImage(paths[1].string(), 1), true);
        r.select(7); r.read(); r.next();
        c.equal("commande sans lecteur encore pendante", r.irq(), false);
        r.select(selection.porta);
        c.equal("sélection tardive sans accès FDC termine", r.finish(), true);
        c.equal("lecteur, face active bas et priorité A", r.bus.ram[0x2000], selection.expected);
    }
    {
        Rig r;
        c.equal("montage lecture multi-face", r.fdc.loadImage(paths[0].string()), true);
        r.select(5); r.read(1, 0x98, 2);
        unsigned events = 0;
        while (r.address() < 0x2200 && ++events < 100000 && r.next()) {}
        c.equal("premier secteur transféré", r.address(), 0x2200);
        r.select(4); // pas d'accès FDC avant la recherche du second secteur
        while (r.address() < 0x2400 && ++events < 100000 && r.next()) {}
        c.equal("second secteur transféré", r.address(), 0x2400);
        c.equal("face changée entre secteurs", r.bus.ram[0x2200], 0xA3);
    }
    // Live franchit une échéance pendant l'instruction, AVANT le dispatch FDC.
    // FDC_UpdateAll doit déjà émettre le front d'index depuis TR/SR/DR.
    for (bool write : {false, true}) for (uint16_t bits : {2, 4, 6}) {
        Rig r;
        c.equal("montage index registres", r.fdc.loadImage(paths[0].string()), true);
        const int64_t due = r.armIndex();
        c.equal("index armé dans le futur", due > r.live, true);
        r.live = due - 1;
        if (write) r.reg(bits, 0x35); else (void)r.reg(bits);
        c.equal("pas de front avant index", r.irq(), false);
        r.live = due;
        if (write) r.reg(bits, 0x36); else (void)r.reg(bits);
        c.equal("registre actualise index au cycle dû", r.irq(), true);
        c.equal("front index capturé par le MFP", r.pending(), true);
        c.equal("une seule impulsion index", r.pulses, 1);
        r.advance(due + 1);
        c.equal("dispatch suivant ne répète pas index", r.pulses, 1);
    }
    {
        Rig r;
        c.equal("montage index commande", r.fdc.loadImage(paths[0].string()), true);
        const int64_t due = r.armIndex(); r.live = due;
        r.reg(0, 0x08); // nouvelle commande efface INTRQ après le front
        c.equal("commande efface ensuite INTRQ", r.irq(), false);
        c.equal("front précédent commande reste dans IPRB", r.pending(), true);
    }
    {
        Rig r;
        c.equal("montage exclusions DMA et ACSI", r.fdc.loadImage(paths[0].string()), true);
        const int64_t due = r.armIndex(); r.live = due;
        r.mode(0x90); (void)r.fdc.read8(0xFF8605); r.data(1);
        r.mode(0x88); (void)r.fdc.read8(0xFF8605);
        r.mode(0x80); (void)r.address(); (void)r.fdc.read8(0xFF8607);
        c.equal("compteur, ACSI et DMA ne simulent pas accès WD", r.irq(), false);
        c.equal("statut WD garde sa mise à jour existante", r.reg(0) & 2, 2);
        c.equal("lecture STR acquitte le front actualisé", r.irq(), false);
        c.equal("lecture STR a bien produit le front", r.pending(), true);
    }
    std::fprintf(stderr, "[fdc-selection] %d checks, %d FAIL\n", c.count, c.failures);
    return c.failures;
}

#ifdef NEOST_FDC_SELECTION_TEST_MAIN
int main() { return testFdcSelection() ? 1 : 0; }
#endif
