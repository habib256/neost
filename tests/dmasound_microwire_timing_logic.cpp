// Hatari dmaSnd.c1037 : PendingCyclesOver rattrape tous les shifts de8cycles.
#include "core/Bus.hpp"
#include "core/DmaSound.hpp"
#include "core/Scheduler.hpp"
#include <cstdio>

namespace {
struct Checks {
    int count = 0, failures = 0;
    void equal(const char* label, int64_t got, int64_t expected) {
        ++count;
        if (got == expected) return;
        ++failures;
        if (failures < 16)
            std::printf("  FAIL Microwire timing %s: %lld attendu %lld\n", label,
                        static_cast<long long>(got), static_cast<long long>(expected));
    }
};
struct Rig {
    Bus bus;
    Scheduler scheduler;
    DmaSound sound{bus};
    int64_t live = 0;
    Rig() {
        bus.machine = MachineType::Ste;
        bus.dmasnd = &sound;
        scheduler.setLiveClock([this] { return live; });
        sound.setScheduler(&scheduler);
        scheduler.setCallback(Scheduler::MICROWIRE, [this] { sound.onMicrowireShift(); });
    }
    void start(uint16_t data = 0x04C0) {
        bus.write16(0xFF8924, 0x07FF);
        bus.write16(0xFF8922, data); // maître=0 : observable par masterGain après16shifts
    }
    int64_t due() {
        const int64_t remaining = scheduler.rawCyclesUntil(Scheduler::MICROWIRE);
        return remaining == INT64_MIN ? -1 : live + remaining;
    }
};
}

int testDmaSoundMicrowireTiming() {
    Checks check;
    for (int lateness : {0, 3, 8, 32, 119, 120, 180}) {
        Rig rig;
        rig.start();
        rig.live = 8 + lateness;
        rig.scheduler.runTo(rig.live);
        const int steps = int(std::min<int64_t>(16, rig.live / 8));
        check.equal("données après rattrapage", rig.bus.read16(0xFF8922), uint16_t(uint32_t(0x04C0) << steps));
        const uint32_t mask = 0x07FF;
        const uint16_t rotated = steps == 16 ? uint16_t(mask)
            : uint16_t((mask << steps) | (mask >> (16 - steps)));
        check.equal("masque après rattrapage", rig.bus.read16(0xFF8924), rotated);
        check.equal("prochain front garde grille", rig.due(), steps == 16 ? -1 : 8 * (steps + 1));
        check.equal("commande appliquée exactement au bout", rig.sound.masterGain() < 0.001f, steps == 16);
    }
    {
        Rig rig;
        rig.live = 37; // instruction CPU en cours, Scheduler encore à zéro
        rig.start();
        check.equal("départ au temps MMIO vivant", rig.due(), 45);
    }
    {
        Rig rig;
        rig.start();
        rig.live = 40;
        rig.scheduler.runTo(40);
        std::vector<uint8_t> bytes;
        auto save = StateArchive::saver(bytes);
        rig.scheduler.serialize(save);
        rig.sound.serialize(save);
        rig.live = 128;
        rig.scheduler.runTo(128);
        auto load = StateArchive::loader(bytes.data(), bytes.size());
        rig.scheduler.serialize(load);
        rig.sound.serialize(load);
        check.equal("archive transfert en cours", load.ok(), true);
        rig.live = 40;
        check.equal("archive phase restaurée", rig.due(), 48);
        rig.live = 127;
        rig.scheduler.runTo(127);
        check.equal("commande pas encore appliquée", rig.sound.masterGain() < 0.001f, false);
        rig.live = 128;
        rig.scheduler.runTo(128);
        check.equal("commande appliquée après archive", rig.sound.masterGain() < 0.001f, true);
    }
    {
        Rig rig;
        rig.start(0x04C0);
        rig.live = 40; // aucun dispatch depuis le début
        check.equal("lecture MMIO rattrape données", rig.bus.read16(0xFF8922), uint16_t(0x04C0u << 5));
        check.equal("lecture MMIO garde phase", rig.due(), 48);
        rig.bus.write16(0xFF8924, 0xFFFF);
        rig.bus.write16(0xFF8922, 0xFFFF);
        check.equal("écritures pendant transfert ignorées", rig.bus.read16(0xFF8922), uint16_t(0x04C0u << 5));
        check.equal("masque pendant transfert intact", rig.bus.read16(0xFF8924), uint16_t((0x07FFu << 5) | (0x07FFu >> 11)));
        rig.live = 128;
        rig.bus.write16(0xFF8924, 0x07FF); // termine l'ancienne commande avant la nouvelle
        check.equal("fin MMIO applique ancienne commande", rig.sound.masterGain() < 0.001f, true);
        rig.bus.write16(0xFF8922, 0x04E8); // maître40 : retour0dB après128cycles
        check.equal("nouveau mot complet non altéré", rig.bus.read16(0xFF8922), 0x04E8);
        check.equal("nouveau départ après fin physique", rig.due(), 136);
        rig.live = 256;
        rig.scheduler.runTo(256);
        check.equal("nouvelle commande appliquée", rig.sound.masterGain() > 0.99f, true);
    }
    {
        Rig rig;
        rig.start();
        rig.live = 7;
        check.equal("avant premier front", rig.bus.read16(0xFF8922), 0x04C0);
        check.equal("masque avant premier front", rig.bus.read16(0xFF8924), 0x07FF);
        rig.live = 8;
        check.equal("premier front exact via MMIO", rig.bus.read16(0xFF8924), 0x0FFE);
        check.equal("deuxième front après lecture", rig.due(), 16);
        rig.live = 127;
        rig.bus.write16(0xFF8922, 0xFFFF);
        rig.bus.write16(0xFF8924, 0xFFFF);
        check.equal("écriture juste avant fin reste ignorée", rig.due(), 128);
        check.equal("avant fin pas décodage", rig.sound.masterGain() > 0.99f, true);
        rig.live = 128;
        check.equal("seizième front exact via MMIO", rig.bus.read16(0xFF8922), 0);
        check.equal("masque original après fin", rig.bus.read16(0xFF8924), 0x07FF);
        check.equal("fin annule source échue", rig.due(), -1);
        check.equal("décodage exact à fin", rig.sound.masterGain() < 0.001f, true);
    }
    {
        // Systematic Error (Imagina, 1993) : boucle d'init $F1AC, espacements relevés sous
        // TOS 1.62 (NEOST_MW_TRACE) — masque, +40 donnée, puis masque 28 cycles après la
        // donnée, en plein décalage, et attente « cmpi.w #$7ff,$ff8924 / bne » (28 cycles
        // par tour). La démo tourne sur le fer : la boucle DOIT sortir à chaque commande.
        // Ignorer l'écriture (règle actuelle, [F] contre l'arrêt de MiSTery) applique
        // aussi la commande interrompue : aigus 12 ($048C) puis basses 9 ($0449).
        Rig rig;
        const uint16_t cmds[3] = {0x0001, 0x048C, 0x0449};
        bool exits = true;
        for (uint16_t cmd : cmds) {
            rig.bus.write16(0xFF8924, 0x07FF);
            int polls = 0;
            rig.live += 12;
            rig.scheduler.runTo(rig.live);
            while (rig.bus.read16(0xFF8924) != 0x07FF && polls < 64) {
                rig.live += 28;
                rig.scheduler.runTo(rig.live);
                ++polls;
            }
            exits = exits && polls < 64;
            rig.live += 28;
            rig.scheduler.runTo(rig.live);
            rig.bus.write16(0xFF8922, cmd);
            rig.live += 28;                        // dbra puis masque de la commande suivante
            rig.scheduler.runTo(rig.live);
        }
        rig.live += 256;
        rig.scheduler.runTo(rig.live);
        check.equal("Systematic Error : l'attente du masque sort", exits, true);
        check.equal("Systematic Error : aigus de la commande interrompue", rig.sound.lmcTreble(), 12);
        check.equal("Systematic Error : basses de la dernière commande", rig.sound.lmcBass(), 9);
    }
    // [B] Atari STE Developer Addendum p. PDF 27 et LMC1992 p. 9.
    // Deux champs contigus en eux-mêmes, de 2 et 9 bits. Balayer les
    // 21 placements, avec tous les bits hors masque à zéro puis à un.
    {
        Rig rig;
        const auto send = [&](uint16_t mask, uint16_t data) {
            rig.bus.write16(0xFF8924, mask);
            rig.bus.write16(0xFF8922, data);
            rig.live += 128;
            rig.scheduler.runTo(rig.live);
        };
        for (int low = 0; low <= 5; ++low) {
            for (int high = low + 9; high <= 14; ++high) {
                const uint16_t mask = uint16_t((3u << high) | (0x1ffu << low));
                for (int pad : {0, 0xffff}) {
                    send(0x07ff, 0x0446);
                    send(mask, uint16_t((2u << high) | (0x4cu << low) | (pad & ~mask)));
                    check.equal("adresse et charge séparables", rig.sound.lmcBass(), 12);
                    check.equal("masque intact après seize pas", rig.bus.read16(0xFF8924), mask);
                    check.equal("donnée vidée", rig.bus.read16(0xFF8922), 0);
                }
            }
        }
        // D'autres bits peuvent être horlogés entre adresse et charge.
        // On ne recherche jamais une deuxième adresse dans le même envoi.
        send(0xffff, 0xbe42);
        check.equal("neuf derniers bits de la trame longue", rig.sound.lmcBass(), 2);
        for (unsigned address : {0u, 1u, 3u}) {
            send(0xc7ff, uint16_t((address << 14) | 0x044b));
            check.equal("adresse étrangère devant un faux préfixe", rig.sound.lmcBass(), 2);
        }
        send(0xc7ff, 0x8048);
        check.equal("deux bits intermédiaires indifférents", rig.sound.lmcBass(), 8);
        for (int mask : {0, 0x03ff, 0xa1ff, 0xc2ff}) {
            send(mask, 0x8049);
            check.equal("champ incomplet ou disjoint", rig.sound.lmcBass(), 8);
        }
        // Adressage séparé, puis mots vus dans la trace STE.
        const auto routesYm = [&] {
            float out[2]{};
            const float ym = 0.25f;
            rig.sound.mixStereo(out, &ym, 1, 48000, 128);
            return out[0] == ym && out[1] == ym;
        };
        send(0x0ffe, 0x0803);
        check.equal("INPUT1 : YM sur les deux sorties", routesYm(), true);
        send(0xc1ff, 0x8000);
        check.equal("OPEN : YM coupé sur les deux sorties", routesYm(), false);
        send(0xc1ff, 0x8001);
        check.equal("INPUT1 rétablie", routesYm(), true);
    }
    {
        Rig rig;
        rig.bus.write16(0xFF8924, 0xc1ff);
        rig.bus.write16(0xFF8922, 0x808c);
        rig.live = 40;
        rig.scheduler.runTo(40);
        std::vector<uint8_t> bytes;
        auto save = StateArchive::saver(bytes);
        rig.scheduler.serialize(save);
        rig.sound.serialize(save);
        rig.live = 128;
        rig.scheduler.runTo(128);
        check.equal("aigus après intervalle", rig.sound.lmcTreble(), 12);
        rig.live = 40;
        auto load = StateArchive::loader(bytes.data(), bytes.size());
        rig.scheduler.serialize(load);
        rig.sound.serialize(load);
        check.equal("archive au milieu de l'intervalle", load.ok(), true);
        rig.live = 127;
        rig.scheduler.runTo(127);
        check.equal("adresse seule sans effet", rig.sound.lmcTreble(), 6);
        rig.live = 128;
        rig.scheduler.runTo(128);
        check.equal("aigus après reprise", rig.sound.lmcTreble(), 12);
    }
    std::printf("[dmasound-microwire-timing] %d checks, %d FAIL\n", check.count, check.failures);
    return check.failures;
}
#ifdef NEOST_DMASOUND_MICROWIRE_TIMING_TEST_MAIN
int main() { return testDmaSoundMicrowireTiming() ? 1 : 0; }
#endif
