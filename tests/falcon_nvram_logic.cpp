#include "core/Machine.hpp"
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
