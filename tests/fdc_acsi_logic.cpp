// ACSI/DMA : protocole des registres et datation de l'IRQ, sans ROM ni CPU.
// Référence : Hatari hdc.c Acsi_DmaTransfer / HDC_ACSI_InterruptHandler_Update.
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
#include <vector>

namespace {
struct Checks {
    int count = 0, failures = 0;
    void expect(const char* label, int64_t actual, int64_t expected) {
        ++count;
        if (actual == expected) return;
        ++failures;
        std::printf("  FAIL ACSI %-43s = %lld (attendu %lld)\n", label,
                    (long long)actual, (long long)expected);
    }
};
struct Rig {
    Bus bus{512 * 1024};
    YM2149 psg;
    Mfp mfp;
    Scheduler sched;
    Fdc fdc{bus, psg, mfp};
    int64_t live = 0;
    Rig() {
        fdc.setScheduler(&sched);
        sched.setCallback(Scheduler::FDC, [this] { fdc.onFdcEvent(); });
        sched.setCallback(Scheduler::ACSI_IRQ, [this] { fdc.onAcsiIrq(); });
        sched.setLiveClock([this] { return live; });
        reset();
    }
    void reset() { fdc.reset(true); mfp.reset(); sched.reset(); live = 0; }
    void advance(int64_t cycle) { live = cycle; sched.runTo(cycle); }
    void mode(uint16_t v) {
        fdc.write8(0xFF8606, uint8_t(v >> 8)); fdc.write8(0xFF8607, uint8_t(v));
    }
    void data(uint8_t v) { fdc.write8(0xFF8604, 0); fdc.write8(0xFF8605, v); }
    bool irq() { return !(mfp.read8(0xFFFA01) & 0x20); }
    // Lecture du statut ACSI (/CS de la cible) : la cible relâche IRQ (notes ACSI d'Atari, p. 5).
    void ack() { mode(0x88); (void)fdc.read8(0xFF8605); }
    void prepare(uint8_t opcode = 8, bool write = false, bool dmaEnabled = false,
                 uint8_t dmaCount = 1, uint8_t blocks = 1) {
        mode(write ? 0x190 : 0x90); data(dmaCount);
        fdc.write8(0xFF8609, 0); fdc.write8(0xFF860B, 0x20); fdc.write8(0xFF860D, 0);
        const uint16_t commandMode = (write ? 0x108 : 8) | (dmaEnabled ? 0 : 0x80);
        mode(commandMode); data(opcode);
        mode(commandMode | 2);
        for (uint8_t v : {uint8_t(0), uint8_t(0), uint8_t(1), blocks, uint8_t(0)}) data(v);
    }
    void start(bool write = false) { mode(write ? 0x100 : 0); }
    uint32_t address() {
        return (uint32_t(fdc.read8(0xFF8609)) << 16)
             | (uint32_t(fdc.read8(0xFF860B)) << 8) | fdc.read8(0xFF860D);
    }
};
}

int testAcsiIrqTiming() {
    Checks c;
    std::filesystem::path work;
    bool made = false;
    for (int n = 0; n < 1000 && !made; ++n) {
        work = neost::testtmp::root() / ("neost-acsi-irq-" + std::to_string(n));
        std::error_code ec;
        made = std::filesystem::create_directory(work, ec);
        if (ec) break;
    }
    c.expect("répertoire temporaire exclusif", made, true);
    if (!made) return c.failures;
    struct Cleanup {
        std::filesystem::path dir;
        ~Cleanup() { std::error_code ec; std::filesystem::remove_all(dir, ec); }
    } cleanup{work};
    const auto path = work / "acsi.img";
    std::vector<uint8_t> image(2048, 0xA5);
    FILE* fp = std::fopen(path.string().c_str(), "wb");
    c.expect("création image", fp != nullptr, true);
    if (!fp) return c.failures;
    const bool written = std::fwrite(image.data(), 1, image.size(), fp) == image.size();
    const bool closed = std::fclose(fp) == 0;
    c.expect("image complète", written && closed, true);
    if (!written || !closed) return c.failures;
    Rig r;
    c.expect("montage cible0", r.fdc.mountAcsi(path.string()), true);
    r.fdc.setFastFdc(true); // le raccourci disquette ne doit pas accélérer l'ACSI.

    // L'acquittement des octets est immédiat ; seuls les 1000 cycles post-DMA
    // sont différés. L'horloge live peut avancer pendant l'instruction CPU.
    r.advance(100); r.live = 137;
    r.prepare();
    c.expect("acquittement paquet immédiat", r.irq(), true);
    r.start();
    c.expect("données DMA immédiates", r.bus.ram[0x2000], 0xA5);
    c.expect("adresse DMA immédiate", r.address(), 0x2200);
    c.expect("IRQ abaissée pendant DMA", r.irq(), false);
    c.expect("date basée sur liveNow", r.sched.nextDue(), 1137);
    r.advance(1136); c.expect("IRQ absente à live+999", r.irq(), false);
    r.advance(1137); c.expect("IRQ présente à live+1000", r.irq(), true);
    r.advance(1138); c.expect("IRQ tenue à live+1001", r.irq(), true);
    r.ack(); r.advance(3000);
    c.expect("échéance consommée une seule fois", r.irq(), false);

    // INT_CPU_CYCLE chez Hatari : seul le Mega STE à 16 MHz divise le délai
    // dans le domaine bus. Un contrôle parasite ne change rien sur ST/STE.
    const struct { MachineType machine; uint8_t control; int delay; } speeds[] = {
        {MachineType::MegaSte, 0, 1000}, {MachineType::MegaSte, 2, 500},
        {MachineType::St, 2, 1000}, {MachineType::Ste, 2, 1000}
    };
    for (const auto& speed : speeds) {
        r.reset(); r.bus.machine = speed.machine; r.bus.megaSteCacheCtrl = speed.control;
        r.advance(100); r.live = 137; r.prepare(); r.start();
        c.expect("fréquence CPU : date bus", r.sched.nextDue(), 137 + speed.delay);
        r.advance(136 + speed.delay); c.expect("fréquence CPU : avant échéance", r.irq(), false);
        r.advance(137 + speed.delay); c.expect("fréquence CPU : à échéance", r.irq(), true);
    }
    r.bus.machine = MachineType::MegaSte;
    r.bus.fdc = &r.fdc; // accès réel au registre cache/fréquence via le Bus
    r.reset(); r.bus.megaSteCacheCtrl = 0;
    r.prepare(); r.start(); r.advance(400);
    r.bus.write8(0xFF8E21, 2);
    c.expect("8→16 MHz : ticks CPU restants conservés", r.sched.nextDue(), 700);
    r.advance(699); c.expect("8→16 MHz : avant échéance", r.irq(), false);
    r.advance(700); c.expect("8→16 MHz : à échéance", r.irq(), true);
    r.reset(); r.bus.megaSteCacheCtrl = 2;
    r.prepare(); r.start(); r.advance(200);
    r.bus.write8(0xFF8E21, 0);
    c.expect("16→8 MHz : ticks CPU restants conservés", r.sched.nextDue(), 800);
    r.advance(799); c.expect("16→8 MHz : avant échéance", r.irq(), false);
    r.advance(800); c.expect("16→8 MHz : à échéance", r.irq(), true);
    r.reset(); r.bus.megaSteCacheCtrl = 0;
    r.prepare(); r.start(); r.live = 1001; // échéance dépassée, pas encore dispatchée
    r.bus.write8(0xFF8E21, 2);
    c.expect("bascule ne repousse pas une IRQ échue", r.sched.nextDue(), 1000);
    r.advance(1001); c.expect("IRQ échue livrée après bascule", r.irq(), true);
    r.bus.machine = MachineType::Ste; r.bus.megaSteCacheCtrl = 0;

    // [A] C. Zietz, STE et Gigafile, 28 décembre 2025 : le premier BGACK
    // précède le paquet ACSI. Les 32 premiers octets sont déjà hors de RAM.
    {
        r.reset();
        r.fdc.write8(0xFF860B, 0x20);
        for (int i = 0; i < 512; ++i) r.bus.ram[0x2000 + i] = uint8_t(i);
        r.mode(0x90); r.mode(0x190); r.data(1);
        c.expect("STE : préchargement avant commande", r.address(), 0x2020);
        std::vector<uint8_t> saved;
        auto writer = StateArchive::saver(saved);
        r.fdc.serialize(writer);
        r.mode(0x90);
        c.expect("STE : bascule sans recul", r.address(), 0x2020);
        auto reader = StateArchive::loader(saved.data(), saved.size());
        r.fdc.serialize(reader);
        c.expect("STE : restauration avant commande", reader.ok(), true);
        std::fill_n(r.bus.ram.begin() + 0x2000, 512, uint8_t(0xCC));
        r.mode(0x188); r.data(0x0A); r.mode(0x18A);
        for (int b : {0, 0, 1, 1, 0}) r.data(uint8_t(b));
        r.start(true);
        c.expect("STE : un secteur, préchargement compris", r.address(), 0x2200);
        c.expect("STE : compte épuisé", r.fdc.read8(0xFF8607) & 3, 1);
        fp = std::fopen(path.string().c_str(), "rb");
        if (!fp) return 1;
        const auto n = std::fread(image.data(), 1, image.size(), fp);
        if (std::fclose(fp) != 0 || n != image.size()) return 1;
        int matches = 0;
        for (int i = 0; i < 512; ++i) matches += image[512 + i] == (i < 32 ? i : 0xCC);
        c.expect("STE : deux banques puis RAM courante", matches, 512);
    }

    // Écriture et lecture utilisent le même mécanisme d'IRQ.
    r.reset(); std::fill_n(r.bus.ram.begin() + 0x2000, 512, uint8_t(0x66));
    r.prepare(0x0A, true); r.start(true);
    c.expect("écriture IRQ différée", r.irq(), false);
    c.expect("écriture adresse immédiate", r.address(), 0x2200);
    r.advance(999); c.expect("écriture avant échéance", r.irq(), false);
    r.advance(1000); c.expect("écriture à échéance", r.irq(), true);

    // Une IRQ disquette déjà active n'est pas effacée par ClearHdcIRQ.
    // À échéance, FDC_SetIRQ(HDC) reprend la source, sans nouveau front GPIP.
    r.reset(); r.prepare();
    r.mfp.write8(0xFFFA09, 0x80); // autorise le latch de fronts GPIP5, canal7
    r.mode(0x80); r.data(0xD8); // Force Interrupt immédiate du WD1772
    r.mfp.write8(0xFFFA0D, 0); // acquitte le front, garde la ligne active
    r.start(); c.expect("DMA préserve IRQ FDC", r.irq(), true);
    r.advance(1000);
    c.expect("IRQ HDC ne génère pas un second front", r.mfp.read8(0xFFFA0D) & 0x80, 0);
    // GPIP5 = deux sorties câblées : le statut ACSI relâche la cible, l'IRQ forcée du WD1772
    // tient la ligne jusqu'à son $D0 (notes ACSI d'Atari 1985 ; WD177X-00 p. 1-16).
    r.ack(); c.expect("statut ACSI : IRQ disquette forcée garde GPIP5", r.irq(), true);
    r.mode(0x80); r.data(0xD0); (void)r.fdc.read8(0xFF8605);
    c.expect("$D0 puis statut FDC : GPIP5 relâchée", r.irq(), false);
    // Réciproque : une IRQ ACSI pendante survit à la lecture du statut FDC.
    r.reset(); r.prepare();
    c.expect("acquittement ACSI pendant", r.irq(), true);
    r.mode(0x80); (void)r.fdc.read8(0xFF8605);
    c.expect("statut FDC n'efface pas l'IRQ ACSI", r.irq(), true);
    r.ack(); c.expect("statut ACSI relâche GPIP5", r.irq(), false);

    // Un paquet suivant n'annule pas le timer amont, même si sa cible est vide.
    r.reset(); r.prepare(); r.start(); r.advance(400);
    r.mode(0x88); r.data(0x20); // TEST UNIT READY cible1 absente : aucun acquittement
    c.expect("cible vide sans IRQ immédiate", r.irq(), false);
    r.advance(999); c.expect("ancienne IRQ encore différée", r.irq(), false);
    r.advance(1000); c.expect("paquet suivant conserve ancienne échéance", r.irq(), true);

    // CycInt remplace une échéance de même source : le deuxième DMA réarme.
    r.reset(); r.prepare(); r.start(); r.advance(400); r.prepare(); r.start();
    r.advance(1000); c.expect("nouveau DMA remplace ancienne échéance", r.irq(), false);
    r.advance(1399); c.expect("deuxième DMA avant échéance", r.irq(), false);
    r.advance(1400); c.expect("deuxième DMA à échéance", r.irq(), true);

    // DMA déjà activée pendant le paquet : Hatari conserve son acquittement
    // immédiat APRÈS la copie, tout en programmant aussi la fin différée.
    r.reset(); r.prepare(8, false, true);
    c.expect("paquet avec DMA active : données", r.address(), 0x2200);
    c.expect("paquet avec DMA active : acquittement", r.irq(), true);
    r.ack(); r.advance(999); c.expect("ack ne consomme pas le timer DMA", r.irq(), false);
    r.advance(1000); c.expect("DMA active : fin différée", r.irq(), true);

    // Pas de DMA effective : ni adresse avancée ni fausse fin différée.
    r.reset(); r.prepare(8, true); r.ack(); r.start(true);
    c.expect("sens DMA incorrect : adresse inchangée", r.address(), 0x2000);
    c.expect("sens DMA incorrect : aucun timer", r.sched.nextDue(), -1);
    r.advance(1000); c.expect("sens DMA incorrect : aucune IRQ", r.irq(), false);
    r.reset(); r.prepare(0); r.ack(); r.start();
    c.expect("commande sans données : aucun timer", r.sched.nextDue(), -1);

    // Compteur de secteurs DMA (même puce que la disquette) : décompté par bloc de
    // 512 o jusqu'à zéro ($8606 bit1 = 0, cf. diagnostic Field Service), aucun
    // octet acquitté à compte nul, transfert borné à count×512. Hatari l'ignore.
    auto dmaStatus = [&] { r.mode(0x80); return int(r.fdc.read8(0xFF8607)); };
    r.reset(); std::fill_n(r.bus.ram.begin() + 0x2000, 1536, uint8_t(0));
    r.prepare(8, false, false, 2, 2); r.start();
    c.expect("compte 2, 2 blocs : données", r.bus.ram[0x23FF], 0xA5);
    c.expect("compte 2, 2 blocs : adresse", r.address(), 0x2400);
    c.expect("compte 2, 2 blocs : bit1 compteur nul", dmaStatus() & 2, 0);
    r.reset(); std::fill_n(r.bus.ram.begin() + 0x2000, 1536, uint8_t(0));
    r.prepare(8, false, false, 1, 2); r.start();
    c.expect("compte 1, 2 blocs : 1er bloc", r.bus.ram[0x21FF], 0x66);  // LBA1 réécrit plus haut
    c.expect("compte 1, 2 blocs : 2e bloc non acquitté", r.bus.ram[0x2200], 0);
    c.expect("compte 1, 2 blocs : adresse", r.address(), 0x2200);
    r.reset(); std::fill_n(r.bus.ram.begin() + 0x2000, 1536, uint8_t(0));
    r.prepare(8, false, false, 0, 1); r.start();
    c.expect("compte nul : aucune donnée", r.bus.ram[0x2000], 0);
    c.expect("compte nul : adresse inchangée", r.address(), 0x2000);
    c.expect("compte nul : aucun timer", r.sched.nextDue(), -1);
    // Compte programmé ensuite (pilote tardif) : le retour en mode DMA débloque.
    r.mode(0x90); r.data(1); r.start();
    c.expect("compte tardif : données livrées", r.bus.ram[0x2000], 0x66);
    c.expect("compte tardif : bit1 compteur nul", dmaStatus() & 2, 0);

    // [B] Guide ACSI 1991 p. 14 et 18 : la RAM ne reçoit que des blocs de 16 octets. Une INQUIRY de 36
    // octets en livre 32 ; les 4 derniers attendent dans la FIFO.
    // INQUIRY consomme 32 octets du premier bloc DMA. Réécrire le
    // compteur sans basculer WRBIT conserve la position dans ce bloc.
    for (int count : {1, 2}) {
        r.reset();
        r.prepare(0x12, false, false, 1, 36); r.start();
        c.expect("INQUIRY : 32 octets livrés sur 36", r.address(), 0x2020);
        r.advance(1000); r.ack();
        std::fill_n(r.bus.ram.begin() + 0x2000, 1024, uint8_t(0xCC));
        r.prepare(8, false, false, uint8_t(count), 2); r.start();
        const int end = 0x2000 + count * 512 - 32;
        c.expect("bloc entamé : adresse finale", r.address(), end);
        c.expect("bloc entamé : dernier octet", r.bus.ram[end - 1], count == 1 ? 0x66 : 0xA5);
        c.expect("bloc entamé : RAM suivante intacte", r.bus.ram[end], 0xCC);
        c.expect("bloc entamé : compteur épuisé sans erreur", dmaStatus() & 3, 1);
    }

    // Les 480 octets restants tiennent exactement en fin de RAM.
    // Un contrôle de plage sur 512 octets refuserait toute la copie.
    r.reset(); r.prepare(0x12, false, false, 1, 36); r.start();
    r.advance(1000); r.ack();
    r.prepare();
    const uint32_t start = uint32_t(r.bus.ram.size()) - 480;
    r.fdc.write8(0xFF860D, uint8_t(start));
    r.fdc.write8(0xFF860B, uint8_t(start >> 8));
    r.fdc.write8(0xFF8609, uint8_t(start >> 16));
    r.bus.ram.back() = 0xCC;
    r.start();
    c.expect("fin de RAM : adresse exacte", r.address(), r.bus.ram.size());
    c.expect("fin de RAM : dernier octet copié", r.bus.ram.back(), 0x66);
    c.expect("fin de RAM : aucune erreur DMA", dmaStatus() & 3, 1);

    r.reset(); r.prepare(0x12, false, false, 1, 36); r.start();
    r.advance(1000); r.ack();
    r.mode(0x190); // bascule de WRBIT, puis retour en lecture dans prepare
    r.prepare(); r.start();
    c.expect("après reset FIFO : bloc entier disponible", r.address(), 0x2200);
    c.expect("après reset FIFO : compteur épuisé", dmaStatus() & 3, 1);

    // Le DMA est commun à l’ACSI et au FDC. Sans bascule de WRBIT,
    // READ SECTOR doit respecter le bloc déjà entamé par INQUIRY.
    const auto floppy = work / "mixed.st";
    std::vector<uint8_t> sector(512, 0x5A);
    sector[0x13] = sector[0x18] = sector[0x1A] = 1;
    sector[0x14] = sector[0x19] = sector[0x1B] = 0;
    fp = std::fopen(floppy.string().c_str(), "wb");
    if (!fp) return 1;
    const bool saved = std::fwrite(sector.data(), 1, sector.size(), fp) == sector.size();
    if (std::fclose(fp) != 0 || !saved) return 1;
    c.expect("DMA partagé : montage disquette", r.fdc.loadImage(floppy.string()), true);
    for (int prefix : {2, 15, 16, 30, 36}) {
        for (int blocks : {1, 2}) {
            r.reset();
            std::fill_n(r.bus.ram.begin() + 0x2000, 1040, uint8_t(0xCC));
            r.prepare(0x12, false, false, uint8_t(blocks), uint8_t(prefix));
            r.start(); r.advance(1000); r.ack();
            c.expect("DMA partagé : adresse après INQUIRY", r.address(), 0x2000 + (prefix & ~15));
            r.psg.write8(0xFF8800, 7); r.psg.write8(0xFF8802, 0xC0); r.psg.write8(0xFF8800, 14); r.psg.write8(0xFF8802, 5);
            for (int n = 0; n < blocks; ++n) {
                r.mode(0x84); r.data(1);
                r.mode(0x80); r.data(0x88);
                for (int j = 0; j < 2000 && !r.irq() && r.sched.nextDue() >= 0; ++j)
                    r.advance(r.sched.nextDue());
                c.expect("DMA partagé : fin de lecture", r.irq(), true);
                c.expect("DMA partagé : statut WD", r.fdc.read8(0xFF8605) & 0x1D, 0);
            }
            // La queue de l’INQUIRY précède les octets de la disquette, dans la même FIFO.
            const int end = 0x2000 + blocks * 512;
            c.expect("DMA partagé : adresse à épuisement", r.address(), end);
            c.expect("DMA partagé : dernier octet", r.bus.ram[end - 1], 0x5A);
            c.expect("DMA partagé : RAM suivante intacte", r.bus.ram[end], 0xCC);
            c.expect("DMA partagé : octets excédentaires refusés", dmaStatus() & 3, 0);
        }
    }

    // READ ADDRESS laisse six octets en FIFO. Un READ(6) qui suit sans
    // réinitialisation ne doit ni les doubler ni les faire passer après lui.
    const struct { bool toggle; uint8_t count; } cases[] = {{false, 1}, {false, 2}, {true, 2}};
    for (const auto& [toggle, count] : cases) {
        for (bool immediate : {false, true}) {
            r.reset();
            r.psg.write8(0xFF8800, 7); r.psg.write8(0xFF8802, 0xC0); r.psg.write8(0xFF8800, 14); r.psg.write8(0xFF8802, 5);
            r.mode(0x90); r.data(1);
            r.fdc.write8(0xFF860B, 0x20);
            r.mode(0x80); r.data(0xC8);
            for (int j = 0; j < 32 && !r.irq() && r.sched.nextDue() >= 0; ++j)
                r.advance(r.sched.nextDue());
            c.expect("FIFO : READ ADDRESS terminé", r.irq(), true);
            c.expect("FIFO : six octets en attente", r.address(), 0x2000);
            c.expect("FIFO : adresse valide", r.fdc.read8(0xFF8605) & 0x1D, 0);
            if (toggle) r.mode(0x190);
            std::fill_n(r.bus.ram.begin() + 0x2000, 1040, uint8_t(0xCC));
            r.prepare(8, false, immediate, count);
            if (!immediate) r.start();
            const int prefix = toggle ? 0 : 6;
            const int end = 0x2200;     // blocs de 16 octets : les `prefix` derniers restent en FIFO
            c.expect("FIFO : adresse cumulée", r.address(), end);
            if (!toggle) {
                c.expect("FIFO : piste avant données ACSI", r.bus.ram[0x2000], 0);
                c.expect("FIFO : secteur avant données ACSI", r.bus.ram[0x2002], 1);
                c.expect("FIFO : taille avant données ACSI", r.bus.ram[0x2003], 2);
            }
            c.expect("FIFO : données ACSI jusqu’à la limite", std::all_of(r.bus.ram.begin() + 0x2000 + prefix,
                     r.bus.ram.begin() + end, [](uint8_t b) { return b == 0x66; }), true);
            c.expect("FIFO : octet suivant intact", r.bus.ram[end], 0xCC);
            c.expect("FIFO : compteur de secteurs", dmaStatus() & 2, count == 1 ? 0 : 2);
            if (count == 1) continue;
            r.advance(r.live + 1000); r.ack();
            r.mode(0x84); r.data(1); r.mode(0x80); r.data(0x88);
            for (int j = 0; j < 2000 && !r.irq() && r.sched.nextDue() >= 0; ++j)
                r.advance(r.sched.nextDue());
            c.expect("FIFO : lecture suivante terminée", r.irq(), true);
            c.expect("FIFO : pas de décalage du secteur suivant",
                     std::equal(sector.begin(), sector.end() - prefix, r.bus.ram.begin() + 0x2200 + prefix), true);
            c.expect("FIFO : deux blocs consommés", r.address(), 0x2400);
            c.expect("FIFO : limite des deux blocs", r.bus.ram[0x2400], 0xCC);
        }
    }

    for (bool immediate : {false, true}) {
        r.reset(); r.prepare(8, false, immediate, 0);
        if (!immediate) r.start();
        c.expect("compte nul : erreur DMA même après acquittement", dmaStatus() & 3, 0);
        c.expect("compte nul : aucune copie", r.address(), 0x2000);
        r.mode(0x90); r.data(1); r.start();
        c.expect("compte rechargé : adresse finale", r.address(), 0x2200);
        c.expect("compte rechargé : erreur effacée", dmaStatus() & 3, 1);
    }

    for (bool cold : {false, true}) {
        r.reset(); r.prepare(); r.start(); r.advance(400); r.fdc.reset(cold);
        c.expect("reset annule l'échéance ACSI", r.sched.nextDue(), -1);
        r.advance(1000); c.expect("reset empêche l'IRQ tardive", r.irq(), false);
    }

    // Le Scheduler sérialise la date et l'activité ; le FDC garde la source
    // d'IRQ, le MFP son niveau. Reprise dans une autre carte à configuration égale.
    r.reset(); r.prepare(); r.start(); r.advance(400);
    std::vector<uint8_t> state;
    auto save = StateArchive::saver(state);
    r.sched.serialize(save); r.mfp.serialize(save); r.fdc.serialize(save);
    Rig restored; restored.fdc.setFastFdc(true);   // même option : le corps ne la change pas
    c.expect("montage cible pour reprise", restored.fdc.mountAcsi(path.string()), true);
    auto load = StateArchive::loader(state.data(), state.size());
    restored.sched.serialize(load); restored.mfp.serialize(load); restored.fdc.serialize(load);
    restored.live = 400;
    c.expect("archive de reprise valide", load.ok(), true);
    c.expect("reprise conserve date absolue", restored.sched.nextDue(), 1000);
    c.expect("reprise avant IRQ", restored.irq(), false);
    restored.advance(999); c.expect("reprise à échéance-1", restored.irq(), false);
    restored.advance(1000); c.expect("reprise à échéance", restored.irq(), true);
    restored.ack(); restored.advance(2000);
    c.expect("reprise : événement unique", restored.irq(), false);

    // Cache 16 Ko du Mega STE : une écriture DMA ne doit jamais laisser une ligne
    // rance. Le DMA prend le bus par BGACK, qui invalide le cache ([D] Hatari
    // m68000.c:1288-1296 @ f0736b24, MegaSTE_Cache_Flush) ; chaque rafale vide le
    // cache AVANT ses écritures, sans instruction CPU entre les deux.
    {
        Rig m;
        c.expect("cache : montage cible0", m.fdc.mountAcsi(path.string()), true);
        m.bus.machine = MachineType::MegaSte;
        m.bus.megaSteCacheCtrl = 1;                       // cache ON, 8 MHz
        std::fill_n(m.bus.ram.begin() + 0x2000, 512, uint8_t(0x12));
        c.expect("cache : ligne posée", m.bus.megaSteCacheUpdate(0x2000, 2, 0x1212, false, true), true);
        uint16_t v = 0;
        c.expect("cache : hit avant DMA", m.bus.megaSteCacheRead(0x2000, 2, v, true) && v == 0x1212, true);
        m.prepare(); m.start();                           // READ : la cible écrit son bloc en RAM
        c.expect("cache : RAM écrite par le DMA", m.bus.ram[0x2000] != 0x12, true);
        const uint16_t ramWord = uint16_t((m.bus.ram[0x2000] << 8) | m.bus.ram[0x2001]);
        const bool hit = m.bus.megaSteCacheRead(0x2000, 2, v, true);
        c.expect("cache : pas de ligne rance après DMA", !hit || v == ramWord, true);
    }
    // Interrompre WRITE SECTOR dans chacune des banques, puis enchaîner
    // deux WRITE(6) avec ou sans bascule de WRBIT. Tester les deux ordres
    // de programmation et le mot partagé quand le préfixe est impair.
    for (int consumed : {1, 2, 15, 16, 17, 31, 32}) {
        const bool early = consumed > 16;
        const int buffered = early ? 32 : 16;
        for (bool toggle : {false, true}) {
            r.reset();
            r.psg.write8(0xFF8800, 7); r.psg.write8(0xFF8802, 0xC0); r.psg.write8(0xFF8800, 14); r.psg.write8(0xFF8802, 5);
            std::vector<uint8_t> source(1056);
            for (size_t i = 0; i < source.size(); ++i)
                source[i] = uint8_t(7 + consumed + (toggle ? 64 : 0) + 37 * i + i / 512);
            std::copy(source.begin(), source.end(), r.bus.ram.begin() + 0x2000);
            if (!early) { r.mode(0x190); r.data(3); }
            r.fdc.write8(0xFF860D, 0); r.fdc.write8(0xFF860B, 0x20); r.fdc.write8(0xFF8609, 0);
            if (early) { r.mode(0x190); r.data(3); }
            r.mode(0x184); r.data(1);
            r.mode(0x180); r.data(0xA8);
            r.mode(0x186);
            for (int j = 0; j < 32 && r.fdc.read8(0xFF8605) != source[0] && r.sched.nextDue() >= 0; ++j)
                r.advance(r.sched.nextDue());
            c.expect("écriture : premier octet dans DR", r.fdc.read8(0xFF8605), source[0]);
            for (int i = 1; i < consumed; ++i) r.advance(r.sched.nextDue());
            c.expect("écriture : dernier octet dans DR", r.fdc.read8(0xFF8605), source[consumed - 1]);
            c.expect("écriture : adresse après les rafales", r.address(), 0x2000 + buffered);
            r.mode(0x180);
            r.data(0xD0); // FORCE INTERRUPT sans bascule de WRBIT
            std::fill_n(r.bus.ram.begin() + 0x2000, buffered, uint8_t(0xCC));
            if (toggle) { r.mode(0x90); r.mode(0x190); r.data(3); }
            const int offset = toggle ? buffered : consumed;
            for (int block : {1, 2}) {
                r.mode(0x188); r.data(0x0A); r.mode(0x18A);
                r.data(0); r.data(0); r.data(uint8_t(block)); r.data(1); r.data(0);
                r.start(true);
                r.advance(r.live + 1000);
                c.expect("écriture : fin DMA", r.irq(), true);
                r.mode(0x188);
                c.expect("écriture : statut ACSI", r.fdc.read8(0xFF8605), 0);
                const int next = 0x2000 + offset + block * 512;
                c.expect("écriture : adresse au mot suivant", r.address(), (next + 1) & ~1);
                if (offset & 1) r.bus.ram[next] = 0xCC; // l’octet voisin est déjà en FIFO
            }
            fp = std::fopen(path.string().c_str(), "rb");
            if (!fp) return 1;
            const auto bytes = std::fread(image.data(), 1, image.size(), fp);
            if (std::fclose(fp) != 0 || bytes != image.size()) return 1;
            c.expect("écriture : bloc précédent intact", image[511], 0xA5);
            c.expect("écriture : bloc suivant intact", image[1536], 0xA5);
            c.expect("écriture : premier bloc exact",
                     std::equal(image.begin() + 512, image.begin() + 1024, source.begin() + offset), true);
            c.expect("écriture : deuxième bloc sans décalage",
                     std::equal(image.begin() + 1024, image.begin() + 1536, source.begin() + offset + 512), true);
        }
    }

    std::printf("[selftest-acsi] %d checks, %d FAIL\n", c.count, c.failures);
    return c.failures;
}

#ifdef NEOST_ACSI_TEST_MAIN
int main() { return testAcsiIrqTiming() ? 1 : 0; }
#endif
