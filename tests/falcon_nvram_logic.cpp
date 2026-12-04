#include "core/Machine.hpp"
#include "core/StateArchive.hpp"
#include <vector>
#include <cstdio>
#include <memory>

int testFalconNvram() {
    Bus bus(1u << 20, MachineType::Falcon);
    Rtc rtc;
    bus.rtc = &rtc;
    int64_t cycles = 0;
    rtc.setClock([&] { return cycles; });
    rtc.setSecondCycles(100);
    rtc.setDateTime({59, 59, 23, 2, 31, 12, 44});

    const auto read = [&](uint8_t index) {
        bus.write8(0xFFFF8961, index);
        return bus.read8(0xFFFF8963);
    };
    const auto write = [&](uint8_t index, uint8_t value) {
        bus.write8(0xFF8961, index);
        bus.write8(0xFF8963, value);
    };
    int failures = 0;
    const auto check = [&](const char* label, int got, int expected) {
        if (got != expected) {
            ++failures;
            std::printf("  FAIL Falcon NVRAM %s : %02x attendu %02x\n", label, got, expected);
        }
    };

    uint8_t sum = 0;
    for (uint8_t i = 14; i < 62; ++i) sum += read(i);
    check("checksum", read(63), sum);
    check("complément", read(62), uint8_t(~sum));
    check("mode VGA", read(29), 0x1A);
    // Préférences d'usine selon le moniteur et la région (os_conf bit 0) à la mise sous
    // tension : RGB d'une ROM PAL → $012A (80 colonnes, 16 couleurs, entrelacé, PAL).
    {
        Bus b2(1u << 20, MachineType::Falcon);
        b2.rtc = &rtc;
        b2.rom.assign(0x40, 0);
        b2.rom[0x1D] = 0xFF;                               // os_conf $00FF : PAL (TOS 4.0x)
        b2.falconMonitor = Bus::FalconMonitor::Rgb;
        b2.resetFalconIo(true);
        const auto rd = [&](uint8_t i) { b2.write8(0xFF8961, i); return int(b2.read8(0xFF8963)); };
        check("usine RGB PAL : mot vidéo", rd(28) << 8 | rd(29), 0x012A);
        uint8_t s2 = 0;
        for (uint8_t i = 14; i < 62; ++i) s2 += uint8_t(rd(i));
        check("usine RGB PAL : checksum", rd(63), s2);
        b2.rom[0x1D] = 0x00;                               // os_conf $0000 : NTSC (EmuTOS US)
        b2.resetFalconIo(true);
        check("usine RGB NTSC : mot vidéo", rd(28) << 8 | rd(29), 0x010A);
        b2.falconMonitor = Bus::FalconMonitor::Vga;
        b2.resetFalconIo(true);
        check("usine VGA : mot vidéo", rd(28) << 8 | rd(29), 0x001A);
        // Une préférence écrite par le système n'est plus remplacée.
        b2.write8(0xFF8961, 20); b2.write8(0xFF8963, 2);   // langue
        b2.falconMonitor = Bus::FalconMonitor::Rgb;
        b2.resetFalconIo(true);
        check("préférences modifiées gardées", rd(28) << 8 | rd(29), 0x001A);
    }
    write(13, 0);
    check("pile", read(13), 0x80);
    check("année depuis 1968", read(9), 56);
    cycles += 100;
    check("passage au nouvel an", read(9), 57);
    check("mois", read(8), 1);
    check("jour", read(7), 1);
    check("jour de semaine", read(6), 4);
    check("minuit", read(4), 0);
    write(11, 0x80); // SET, BCD et 12 h
    check("minuit BCD 12h", read(4), 0x12);
    write(4, 0x91);
    write(0, 0x58);
    cycles += 2800;
    check("heure gelée", read(4), 0x91);
    check("secondes gelées", read(0), 0x58);
    write(11, 6);    // reprise en binaire, 24 h
    check("23 heures", read(4), 23);
    cycles += 100;
    check("reprise", read(0), 59);
    write(14, 0x53);
    write(15, 0xA1);
    // [B] Service Guide C303062-001 § 2.1.7 : le port d'adresse est en écriture seule ;
    // [F] la valeur relue ($FF) n'est pas documentée.
    check("sélecteur en écriture seule", bus.read8(0xFF8961), 0xFF);
    bus.resetFalconIo();
    check("RAM après reset", read(14), 0x53);
    check("octets indépendants", read(15), 0xA1);
    check("checksum écrit par le logiciel", read(63), sum);
    const auto image = bus.falconNvram().batteryImage();
    FalconNvram restored;
    check("image de pile complète", restored.loadBatteryImage(image), true);
    restored.select(15);
    check("octet persistant après relance", restored.read(nullptr), 0xA1);
    auto invalid = image;
    invalid.front() = 'f';
    invalid.back() = '?';
    check("image de pile malformée", restored.loadBatteryImage(invalid), false);
    check("image de pile tronquée", restored.loadBatteryImage(image.substr(2)), false);
    check("restauration atomique", restored.batteryImage() == image, true);
    rtc.setSecondCycles(32768);
    rtc.setDateTime({0, 0, 0, 0, 1, 1, 0});
    check("UIP au départ", read(10), 0x20);
    cycles += 32759;
    check("UIP avant transfert", read(10), 0x20);
    ++cycles;
    check("UIP pendant transfert", read(10), 0xA0);
    cycles += 8;
    check("UIP après transfert", read(10), 0x20);
    check("seconde transférée", read(0), 1);

    // Registre C : drapeaux PF/AF/UF lus par scrutation ([B] DS12887 p. 9-10) — l'IRQ
    // du DS1287 n'est pas câblée sur le Falcon (schéma rév. A feuille 2).
    {
        Bus b(1u << 20, MachineType::Falcon);
        Rtc clk;
        b.rtc = &clk;
        int64_t t = 0;
        clk.setClock([&] { return t; });
        clk.setSecondCycles(32768);              // un cycle = un tic du quartz
        clk.setDateTime({0, 0, 12, 3, 4, 12, 46});   // mercredi 4/12/2026 12:00:00
        const auto rd = [&](uint8_t i) { b.write8(0xFF8961, i); return b.read8(0xFF8963); };
        const auto wr = [&](uint8_t i, uint8_t v) { b.write8(0xFF8961, i); b.write8(0xFF8963, v); };
        wr(11, 0x06);                            // binaire, 24 h
        wr(10, 0x2F);                            // diviseur en marche, 500 ms
        check("C au départ", rd(12), 0x00);
        t += 16000;
        check("C avant la demi-seconde", rd(12), 0x00);
        t += 1000;
        check("PF à 500 ms, sans IRQF (PIE = 0)", rd(12), 0x40);
        check("C effacé par la lecture", rd(12), 0x00);
        wr(11, 0x46);                            // PIE
        t += 16384;
        check("PF + UF, IRQF par PIE", rd(12), 0xD0);
        wr(10, 0x20);                            // pas de périodique
        t += 32768 * 3;
        check("UF seul après trois secondes", rd(12), 0x10);
        // Alarme exacte (binaire) : 12:00:10.
        wr(1, 10); wr(3, 0); wr(5, 12);
        wr(11, 0x26);                            // AIE
        t += 32768 * 4;                          // 12:00:08
        check("alarme pas encore", rd(12), 0x10);
        t += 32768 * 2;                          // 12:00:10
        check("AF + UF, IRQF par AIE", rd(12), 0xB0);
        t += 32768;
        check("alarme passée", rd(12), 0x10);
        // Alarme « indifférent » sur les heures et minutes : chaque minute à :30.
        wr(1, 30); wr(3, 0xC0); wr(5, 0xFF);
        t += 32768 * 25;                         // 12:00:36 : la seconde :30 est passée
        check("alarme rattrapée sur plusieurs secondes", rd(12) & 0x20, 0x20);
        t += 32768 * 30;                         // 12:01:06
        check("pas d'alarme hors :30", rd(12) & 0x20, 0x00);
        // BCD et 12 h : 12:01:xx PM s'écrit 92h ; alarme 12:01:10 en BCD.
        wr(11, 0x80);                            // SET, BCD, 12 h
        wr(11, 0x00);
        check("heure BCD 12 h PM", rd(4), 0x92);
        rd(12);
        wr(1, 0x10); wr(3, 0x01); wr(5, 0x92);
        t += 32768 * 4;                          // 12:01:10
        check("alarme en BCD 12 h", rd(12) & 0x20, 0x20);
        // SET : la copie utilisateur est figée, la mise à jour interne continue (p. 7).
        wr(11, 0x80);
        t += 32768;
        check("SET : UF encore posé", rd(12) & 0x10, 0x10);
        wr(11, 0x06);
        rd(12);
        // DSE : premier dimanche d'avril 1:59:59 → 3:00:00 ; dernier dimanche d'octobre
        // 1:59:59 → 1:00:00, une seule fois. [B] DS12887 p. 9 (≠ MC146818A).
        clk.setDateTime({58, 59, 1, 0, 5, 4, 46});   // dimanche 5/4/2026 01:59:58
        wr(11, 0x07);
        rd(12);
        t += 32768 * 2;
        check("DSE printemps : 3 h", rd(4), 3);
        check("DSE printemps : 0 min", rd(2), 0);
        clk.setDateTime({58, 59, 1, 0, 25, 10, 46}); // dimanche 25/10/2026 01:59:58
        rd(12);
        t += 32768 * 2;
        check("DSE automne : 1 h", rd(4), 1);
        check("DSE automne : 0 min", rd(2), 0);
        t += 32768 * 3600;
        check("DSE automne : une seule fois", rd(4), 2);
        clk.setDateTime({58, 59, 1, 0, 29, 3, 46}); // dimanche 29/3/2026 (dernier de mars)
        rd(12);
        t += 32768 * 2;
        check("DSE : pas de saut hors du premier dimanche d'avril", rd(4), 2);
        // État : registres, drapeaux et repères.
        wr(10, 0x2F); rd(12);
        t += 20000;
        std::vector<uint8_t> blob;
        { StateArchive ar = StateArchive::saver(blob); b.falconNvram().serialize(ar); }
        FalconNvram copy;
        { StateArchive ar = StateArchive::loader(blob.data(), blob.size()); copy.serialize(ar);
          check("état relu", ar.ok(), true); }
        copy.select(12);
        check("état : PF porté", copy.read(&clk), 0x40);
        blob[64] = 0x50;                         // index hors domaine
        FalconNvram forged;
        { StateArchive ar = StateArchive::loader(blob.data(), blob.size()); forged.serialize(ar);
          check("état forgé refusé", ar.ok(), false); }
        // RESET du DS1287 = mise sous tension seulement : le bouton reset garde PIE.
        wr(11, 0x46);
        b.resetFalconIo(/*cold=*/false);
        check("reset à chaud : PIE gardé", rd(11), 0x46);
        b.resetFalconIo(/*cold=*/true);
        check("mise sous tension : PIE effacé", rd(11), 0x06);
    }

    // Copie interne et copie utilisateur : [B] DS12887 p. 7 (SET fige la copie utilisateur,
    // le décompte continue) et p. 8 (première mise à jour 500 ms après DV = 010).
    {
        Bus b(1u << 20, MachineType::Falcon);
        Rtc clk;
        b.rtc = &clk;
        int64_t t = 0;
        clk.setClock([&] { return t; });
        clk.setSecondCycles(32768);
        clk.setDateTime({0, 0, 12, 3, 4, 12, 46});   // 12:00:00
        const auto rd = [&](uint8_t i) { b.write8(0xFF8961, i); return b.read8(0xFF8963); };
        const auto wr = [&](uint8_t i, uint8_t v) { b.write8(0xFF8961, i); b.write8(0xFF8963, v); };
        wr(11, 0x06);                            // binaire, 24 h
        check("DV : départ", rd(0), 0);
        t += 8192;                               // 12:00:00,25
        wr(10, 0x60);                            // DV = 110 : chaîne tenue en reset
        t += 32768 * 5;
        check("DV = 110 : heure figée", rd(0), 0);
        wr(10, 0x20);                            // DV = 010
        t += 16383;
        check("DV = 010 : pas de mise à jour avant 500 ms", rd(0), 0);
        t += 1;
        check("DV = 010 : première mise à jour à 500 ms", rd(0), 1);
        t += 32767;
        check("DV = 010 : seconde suivante une seconde après", rd(0), 1);
        t += 1;
        check("DV = 010 : 12:00:02", rd(0), 2);
        // SET sans écriture : la copie utilisateur est figée, le décompte continue.
        wr(11, 0x86);
        t += 32768 * 3;
        check("SET : copie utilisateur figée", rd(0), 2);
        wr(11, 0x06);
        check("SET relâché sans écriture : aucune seconde perdue", rd(0), 5);
        // SET avec écriture des secondes seules : l'heure écrite passe dans le décompte au
        // retour de SET, sans toucher à la phase (prochaine seconde 0,5 s plus loin).
        t += 16384;                              // 12:00:05,5
        wr(11, 0x86);
        wr(0, 30);
        t += 32768 * 2;                          // 12:00:07,5 dans le décompte
        check("SET : l'octet écrit se relit", rd(0), 30);
        wr(11, 0x06);
        check("SET relâché : heure écrite", rd(0), 30);
        check("SET relâché : minutes de la copie figée", rd(2), 0);
        t += 16383;
        check("SET relâché : phase gardée (avant)", rd(0), 30);
        t += 1;
        check("SET relâché : phase gardée (seconde)", rd(0), 31);
        // Écriture hors SET : droit dans le décompte, phase gardée.
        t += 8192;
        wr(2, 7);
        t += 24575;
        check("hors SET : minute écrite", rd(2), 7);
        check("hors SET : phase gardée (avant)", rd(0), 31);
        t += 1;
        check("hors SET : phase gardée (seconde)", rd(0), 32);
        // État : copie figée et drapeau d'écriture.
        wr(11, 0x86);
        wr(0, 45);
        std::vector<uint8_t> blob;
        { StateArchive ar = StateArchive::saver(blob); b.falconNvram().serialize(ar); }
        FalconNvram copy;
        { StateArchive ar = StateArchive::loader(blob.data(), blob.size()); copy.serialize(ar);
          check("SET : état relu", ar.ok() && ar.consumed(), true); }
        copy.select(11);
        copy.write(0x06, &clk);
        copy.select(0);
        check("SET : écriture transférée après reprise d'état", copy.read(&clk), 45);
    }

    // [interne] Le calendrier suit la session lors d'un changement de profil.
    // La retenue du Ricoh reste propre au Mega, y compris si le Falcon règle l'heure.
    for (bool pending : {false, true}) {
        auto m = std::make_unique<Machine>(4u << 20, CpuCore::Moira, MachineType::MegaSte);
        m->rtc.setSecondCycles(100);
        m->rtc.setDateTime({58, 59, 23, 2, 31, 12, 44});
        m->bus.write8(0xFFFC3B, 0);            // TIMER EN = 0
        if (pending) m->sched.runTo(m->sched.now() + 100);
        m->reconfigure(4u << 20, CpuCore::Moira, MachineType::Falcon);
        const auto dallas = [&](uint8_t reg) {
            m->bus.write8(0xFF8961, reg);
            return m->bus.read8(0xFF8963);
        };
        check("Mega arrêté vers Falcon : heure conservée", dallas(0), 58);
        m->sched.runTo(m->sched.now() + 200);
        check("Falcon : minuit", dallas(4), 0);
        check("Falcon : jour de l'an", dallas(7), 1);
        m->bus.write8(0xFF8961, 2);
        m->bus.write8(0xFF8963, 13);           // 00:13:00
        m->sched.runTo(m->sched.now() + 100);  // seconde non encore lue du Falcon
        m->reconfigure(4u << 20, CpuCore::Moira, MachineType::MegaSte);
        check("retour Mega : TIMER EN conservé", m->bus.read8(0xFFFC3B) & 8, 0);
        check("retour Mega : minute du Falcon", m->rtc.getDateTime().min, 13);
        check("retour Mega : seconde du Falcon", m->rtc.getDateTime().sec, 1);
        m->bus.write8(0xFFFC3B, 8);
        check("retour Mega : retenue du Ricoh seul", m->rtc.getDateTime().sec, pending ? 2 : 1);
    }
    return failures;
}
