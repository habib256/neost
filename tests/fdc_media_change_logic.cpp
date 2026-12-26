// Sélection PSG et index avant accès WD1772 : registres publics + Scheduler.
// Références Hatari : psg.c:FDC_SetDriveSide, fdc.c:FDC_UpdateAll et accès $8604.
#include "core/Bus.hpp"
#include "TestTemp.hpp"   // dossiers temporaires par processus
#include "core/Scheduler.hpp"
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
        std::fprintf(stderr, "[fdc-media-change] FAIL %s: got %lld, expected %lld\n",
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
    void advance(int64_t at) {
        // L'ancien banc utilisait une trame synthétique de 1000 cycles.
        // Chaque frontière appelle maintenant explicitement la broche VBL.
        for (int64_t boundary = (live / 1000 + 1) * 1000; boundary <= at; boundary += 1000) {
            live = boundary;
            sched.runTo(boundary);
            fdc.onVbl();
        }
        live = at;
        sched.runTo(at);
    }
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

int testFdcMediaChange() {
    Checks c;std::filesystem::path work;bool made=false;
    for(int n=0;n<1000&&!made;++n){work=neost::testtmp::root()/("neost-media-change-"+std::to_string(n));std::error_code ec;made=std::filesystem::create_directory(work,ec);if(ec)break;}
    if(!made)return 1;struct Clean{std::filesystem::path p;~Clean(){std::error_code ec;std::filesystem::remove_all(p,ec);}} clean{work};
    // diskB.st : une image par lecteur — Fdc::loadImage refuse la même dans A et B.
    const auto path=work/"disk.st",ro=work/"readonly.st",pathB=work/"diskB.st";
    std::vector<uint8_t> image(2048,0);image[0x13]=4;image[0x18]=2;image[0x1A]=2;
    for(auto p:{path,ro,pathB}){FILE*f=std::fopen(p.string().c_str(),"wb");if(!f)return 1;bool ok=std::fwrite(image.data(),1,image.size(),f)==image.size();std::fclose(f);if(!ok)return 1;}
    std::filesystem::permissions(ro,std::filesystem::perms::owner_read);
    auto wprt=[](Rig&r,int drive){r.select(drive?3:5);r.reg(0,0xD0);return (r.reg(0)&0x40)!=0;};
    for(int drive:{0,1}) {
        Rig r;r.fdc.loadImage(path.string(),drive);
        r.advance(20000);c.equal("insertion initiale writable",wprt(r,drive),false);
        r.fdc.eject(drive);r.advance(25000);r.fdc.loadImage(path.string(),drive);
        c.equal("réinsertion garde phase éjection",wprt(r,drive),true);
        std::vector<uint8_t> state;{auto ar=StateArchive::saver(state);r.sched.serialize(ar);r.fdc.serialize(ar);}
        r.advance(37999);c.equal("éjection tient18VBL",wprt(r,drive),true);
        r.advance(38000);c.equal("phase insertion restaure WPRT",wprt(r,drive),false);
        // Pendant State2, une nouvelle éjection démarre immédiatement State1.
        r.advance(40000);r.fdc.eject(drive);r.advance(41000);r.fdc.loadImage(path.string(),drive);
        c.equal("nouvelle action pendant State2",wprt(r,drive),true);
        r.advance(57999);c.equal("nouvelle phase18VBL",wprt(r,drive),true);
        r.advance(58000);c.equal("nouvelle insertion",wprt(r,drive),false);
        {auto ar=StateArchive::loader(state.data(),state.size());r.sched.serialize(ar);r.fdc.serialize(ar);c.equal("snapshot phases",ar.ok(),true);}
        r.live=25000;r.advance(37999);c.equal("snapshot garde phase1",wprt(r,drive),true);
        r.advance(38000);c.equal("snapshot transition phase2",wprt(r,drive),false);
    }
    {
        Rig r;r.fdc.loadImage(path.string(),0);r.fdc.loadImage(pathB.string(),1);r.advance(20000);
        r.fdc.eject(0);r.advance(25000);r.fdc.loadImage(path.string(),0);
        c.equal("autre lecteur indépendant",wprt(r,1),false);
        r.fdc.loadImage(ro.string(),0);r.advance(60000);
        c.equal("phase insertion ne force pas WPRT zéro",wprt(r,0),true);
    }
    {
        Rig r;r.fdc.loadImage(path.string());r.advance(20000);
        r.fdc.eject();r.advance(21000);r.fdc.loadImage(path.string());
        r.advance(22000);r.fdc.eject();r.advance(23000);r.fdc.loadImage(path.string());
        c.equal("actions rapides gardent première échéance",wprt(r,0),true);
        r.advance(38000);c.equal("actions rapides dernière insertion",wprt(r,0),false);
        // Swap direct : mêmes deux actions qu'eject puis insert.
        r.advance(60000);r.fdc.loadImage(path.string());
        c.equal("swap direct force WPRT",wprt(r,0),true);
        r.advance(78000);c.equal("swap direct finit première phase",wprt(r,0),false);
        r.advance(100000);r.fdc.eject();r.advance(101000);r.fdc.loadImage(path.string());
        c.equal("phase forcée avant écriture",wprt(r,0),true);
        std::fill(r.bus.ram.begin()+0x2000,r.bus.ram.begin()+0x2200,0xCC);
        r.reg(4,2);r.mode(0x190);r.data(1);
        r.fdc.write8(0xFF860D,0);r.fdc.write8(0xFF860B,0x20);r.fdc.write8(0xFF8609,0);
        r.mode(0x180);r.data(0xA8);
        c.equal("écriture pendant WPRT synthétique",r.finish(),true);
        c.equal("signal WPRT ne protège pas média",r.reg(0)&0x59,0);
        r.read(2);c.equal("relecture écriture",r.finish(),true);
        c.equal("donnée écrite",r.bus.ram[0x2000],0xCC);
    }
    {
        // WD177x type II : WPRT testé APRÈS la montée en régime (6 index, h=0) et le
        // délai E, pas avant le moteur (MAME wd_fdc.cpp SETTLE_DONE ; Hatari faute
        // dès le premier événement). Type III : avant l'attente de l'index.
        Rig r;r.fdc.loadImage(ro.string(),0);r.select(5);
        std::fill(r.bus.ram.begin()+0x2000,r.bus.ram.begin()+0x2200,0xCC);
        r.reg(4,1);r.mode(0x190);r.data(1);
        r.fdc.write8(0xFF860D,0);r.fdc.write8(0xFF860B,0x20);r.fdc.write8(0xFF8609,0);
        r.mode(0x180);r.data(0xA4);                       // WRITE SECTOR, h=0, E=1
        r.advance(r.live+100000);
        c.equal("WRITE SECTOR protégé : pas de faute immédiate",r.irq(),false);
        c.equal("WRITE SECTOR protégé : moteur lancé",r.reg(0)&0xC1,0x81);
        c.equal("WRITE SECTOR protégé termine",r.finish(),true);
        c.equal("WRITE SECTOR protégé après montée en régime",r.live>=5*1600000,true);
        c.equal("WRITE SECTOR protégé : WPRT seul",r.reg(0)&0x5D,0x40);
        const int64_t t0=r.live;                          // moteur encore lancé
        r.mode(0x180);r.data(0xF4);                       // WRITE TRACK, E=1 (15 ms)
        c.equal("WRITE TRACK protégé termine",r.finish(),true);
        c.equal("WRITE TRACK protégé : délai E sans attente d'index",
                r.live-t0>=100000&&r.live-t0<=140000,true);
        c.equal("WRITE TRACK protégé : WPRT",r.reg(0)&0x44,0x40);
    }
    {
        Rig r;
        c.equal("montage pour la languette A", r.fdc.loadImage(path.string(), 0), true);
        c.equal("montage pour la languette B", r.fdc.loadImage(pathB.string(), 1), true);
        r.fdc.setDiskWriteProtectTab(0, true);
        c.equal("languette A visible dans WPRT", wprt(r, 0), true);
        c.equal("languette A sans effet sur B", wprt(r, 1), false);

        r.select(5);
        r.reg(4, 2);
        r.mode(0x190); r.data(1);
        r.mode(0x180); r.data(0xA8);
        c.equal("WRITE SECTOR avec languette termine", r.finish(), true);
        c.equal("WRITE SECTOR avec languette refuse", r.reg(0) & 0x5D, 0x40);
        r.mode(0x180); r.data(0xF8);
        c.equal("WRITE TRACK avec languette termine", r.finish(), true);
        c.equal("WRITE TRACK avec languette refuse", r.reg(0) & 0x44, 0x40);

        r.fdc.reset(true);
        c.equal("reset garde la languette en place", wprt(r, 0), true);
        c.equal("montage absent refuse", r.fdc.loadImage((work / "missing.st").string(), 0), false);
        c.equal("montage refusé garde la languette", wprt(r, 0), true);
        r.fdc.setDiskWriteProtectTab(0, false);
        c.equal("ouvrir la languette rétablit WPRT", wprt(r, 0), false);
        r.fdc.setDiskWriteProtectTab(0, true);
        c.equal("remplacement A par une image en lecture seule", r.fdc.loadImage(ro.string(), 0), true);
        r.fdc.setDiskWriteProtectTab(0, false);
        c.equal("lecture seule imposée malgré la languette", r.fdc.diskWriteProtectForced(0), true);
        r.fdc.eject(0);
        c.equal("la protection imposée quitte le lecteur vide", r.fdc.diskWriteProtectForced(0), false);
        c.equal("réinsertion de A", r.fdc.loadImage(path.string(), 0), true);
        c.equal("la nouvelle disquette démarre déverrouillée", r.fdc.diskWriteProtected(0), false);
    }
    auto beginWrite = [](Rig& r, int cmd, bool started) {
        r.select(5);
        std::fill(r.bus.ram.begin() + 0x2000, r.bus.ram.begin() + 0x4000, 0xCC);
        r.reg(4, 2);
        r.mode(0x190); r.data(16);
        r.fdc.write8(0xFF860D, 0); r.fdc.write8(0xFF860B, 0x20); r.fdc.write8(0xFF8609, 0);
        r.mode(0x180); r.data(uint8_t(cmd));
        r.next(); // préparation terminée, média encore accessible
        if (started) {
            for (int i = 0; i < 32 && !r.irq() && r.address() == 0x2000; ++i) r.next();
        }
    };
    // Verrouiller après le contrôle initial, soit pendant la recherche
    // de l’ID ou de l’index, soit après la première rafale de 16 octets.
    for (int cmd : {0xA8, 0xF8}) {
        for (bool started : {false, true}) {
            Rig r;
            c.equal("verrou tardif : montage", r.fdc.loadImage(path.string()), true);
            const auto generation = r.fdc.mediaGeneration(0);
            beginWrite(r, cmd, started);
            const uint32_t before = r.address();
            c.equal("verrou tardif : position initiale DMA", before, started ? 0x2010 : 0x2000);
            r.fdc.setDiskWriteProtectTab(0, true);
            // Rouvrir dès le refus ou dès la première rafale indue. Un contrôle
            // limité à la validation finale laisserait alors passer l’écriture.
            for (int i = 0; i < 64 && !r.irq() && r.address() == before; ++i) r.next();
            r.fdc.setDiskWriteProtectTab(0, false);
            c.equal("verrou tardif : fin de commande", r.finish(), true);
            c.equal("verrou tardif : WPRT seul", r.reg(0) & 0x5D, 0x40);
            c.equal("verrou tardif : aucune rafale supplémentaire", r.address(), before);
            c.equal("verrou tardif : média intact", r.fdc.mediaGeneration(0), generation);
            r.read(2);
            c.equal("verrou tardif : relecture terminée", r.finish(), true);
            c.equal("verrou tardif : secteur lisible", r.reg(0) & 0x1D, 0);
            c.equal("verrou tardif : contenu initial",
                    std::equal(image.begin() + 512, image.begin() + 1024, r.bus.ram.begin() + 0x2000), true);
        }
    }
    // Après la première rafale, un nouveau montage ne doit pas hériter du tampon.
    enum class Change { Replace, Eject, Remount, Restore, Protected, Other };
    for (int cmd : {0xA8, 0xF8}) {
        for (Change change : {Change::Replace, Change::Eject, Change::Remount,
                              Change::Restore, Change::Protected, Change::Other}) {
            Rig r;
            c.equal("cible : montage initial", r.fdc.loadImage(path.string()), true);
            beginWrite(r, cmd, true);
            c.equal("cible : première rafale", r.address(), 0x2010);
            switch (change) {
            case Change::Eject:
                r.fdc.eject();
                [[fallthrough]];
            case Change::Replace:
                c.equal("cible : remplacement", r.fdc.loadImage(pathB.string()), true);
                break;
            case Change::Remount:
                c.equal("cible : même chemin remonté", r.fdc.loadImage(path.string()), true);
                break;
            case Change::Restore: {
                Rig source;
                c.equal("cible : montage de la copie", source.fdc.loadImage(pathB.string()), true);
                const auto copy = source.fdc.copyMedia(0);
                c.equal("cible : reprise isolée", copy && r.fdc.restoreMedia(0, *copy), true);
                break;
            }
            case Change::Protected:
                c.equal("cible : remplacement protégé", r.fdc.loadImage(ro.string()), true);
                break;
            case Change::Other:
                c.equal("cible : montage refusé", r.fdc.loadImage((work / "missing.st").string()), false);
                c.equal("cible : autre lecteur", r.fdc.loadImage(pathB.string(), 1), true);
                break;
            }
            const auto a = r.fdc.mediaGeneration(0), b = r.fdc.mediaGeneration(1);
            c.equal("cible : fin de commande", r.finish(), true);
            const bool interrupted = change != Change::Other;
            const int expected = change == Change::Protected ? 0x40 : (interrupted ? 4 : 0);
            c.equal("cible : statut de fin", r.reg(0) & 0x5D, expected);
            c.equal("cible : génération A préservée", r.fdc.mediaGeneration(0) == a, interrupted);
            c.equal("cible : génération B préservée", r.fdc.mediaGeneration(1), b);
            if (!interrupted) continue;
            c.equal("cible : DMA arrêté", r.address(), 0x2010);
            r.read(2);
            c.equal("cible : relecture terminée", r.finish(), true);
            c.equal("cible : secteur lisible", r.reg(0) & 0x1D, 0);
            c.equal("cible : secteur intact",
                    std::equal(image.begin() + 512, image.begin() + 1024, r.bus.ram.begin() + 0x2000), true);
        }
    }
    {
        Rig r;
        c.equal("CRC : montage initial", r.fdc.loadImage(path.string()), true);
        beginWrite(r, 0xA8, true);
        // Le premier octet est parti. Les 511 suivants puis l’entrée dans
        // l’attente du CRC précèdent encore la validation du secteur.
        for (int i = 0; i < 512; ++i) r.next();
        c.equal("CRC : DMA terminé", r.address(), 0x2200);
        c.equal("CRC : validation en attente", r.irq(), false);
        c.equal("CRC : remplacement", r.fdc.loadImage(pathB.string()), true);
        const auto generation = r.fdc.mediaGeneration(0);
        c.equal("CRC : commande terminée", r.finish(), true);
        c.equal("CRC : données perdues", r.reg(0) & 0x5D, 4);
        c.equal("CRC : aucun secteur recopié", r.fdc.mediaGeneration(0), generation);
    }
    // La graine 18 place la tête entre les ID 1 et 2 de la première
    // disquette. La seconde ne porte que le secteur 1 sur chaque face.
    const auto single = work / "single.st";
    auto one = image;
    one[0x18] = 1;
    FILE* file = std::fopen(single.string().c_str(), "wb");
    if (!file) return 1;
    const bool written = std::fwrite(one.data(), 1, one.size(), file) == one.size();
    if (std::fclose(file) != 0 || !written) return 1;
    for (int phase : {0, 1, 2}) {
        const int cmd = phase == 0 ? 0xC8 : 0x88;
        Rig r;
        c.equal("ID : disque à deux secteurs", r.fdc.loadImage(path.string()), true);
        r.live = 10000000;
        r.fdc.setIndexSeed(18);
        r.select(5);
        r.read(2, uint8_t(cmd));
        r.next(); // prochain ID déjà calculé
        if (phase == 2) r.next(); // ID validé, attente de la marque de données
        c.equal("ID : remplacement", r.fdc.loadImage(single.string()), true);
        if (cmd == 0xC8) {
            // Les six octets de READ ADDRESS ne remplissent pas la FIFO.
            // Observer directement le troisième octet (numéro de secteur).
            std::vector<uint8_t> dr;
            for (int i = 0; i < 16 && !r.irq(); ++i) {
                r.next();
                if (!r.irq()) dr.push_back(r.reg(6));
            }
            c.equal("ID : six octets servis", dr.size() >= 6, true);
            if (dr.size() >= 6) c.equal("ID : secteur de la nouvelle piste", dr[dr.size() - 4], 1);
        }
        c.equal("ID : commande terminée", r.finish(), true);
        c.equal("ID : statut du nouveau disque", r.reg(0) & 0x1D, cmd == 0x88 ? 0x10 : 0);
        if (cmd == 0x88) c.equal("ID : recherche pendant cinq tours", r.pulses, 5);
    }
    {
        Rig r;
        c.equal("adresse : montage", r.fdc.loadImage(path.string()), true);
        r.select(5);
        r.read(2, 0xC8);
        r.next(); // recherche
        r.next(); // début du champ ID
        r.next(); // premier octet
        c.equal("adresse : remplacement en cours de champ", r.fdc.loadImage(single.string()), true);
        c.equal("adresse : commande terminée", r.finish(), true);
        c.equal("adresse : champ incomplet", r.reg(0) & 0x1D, 4);
    }
    const auto blank = work / "blank.stx";
    const uint8_t track[] = {'R','S','Y',0,3,0,0,0,0,0,1,0,0,0,0,0,
                             16,0,0,0, 0,0,0,0, 0,0,1,0, 0x7C,0x18,0,0};
    std::ofstream(blank, std::ios::binary).write(reinterpret_cast<const char*>(track), sizeof track);
    for (int cmd : {0x0C, 0x1C, 0x6C}) {
        Rig r;
        c.equal("vérification : montage initial", r.fdc.loadImage(path.string()), true);
        r.select(5);
        r.reg(6, 0);
        r.reg(0, uint8_t(cmd));
        r.next();
        r.next(); // fin du délai de stabilisation, ID en attente
        c.equal("vérification : piste vierge", r.fdc.loadImage(blank.string()), true);
        c.equal("vérification : commande terminée", r.finish(), true);
        c.equal("vérification : aucun ID sur la nouvelle piste", r.reg(0) & 0x10, 0x10);
    }
    for (int cmd : {0x88, 0xE8}) {
        Rig r;
        c.equal("lecture : disque initial", r.fdc.loadImage(path.string()), true);
        r.select(5);
        std::fill(r.bus.ram.begin() + 0x2000, r.bus.ram.begin() + 0x2200, 0xCC);
        r.read(2, uint8_t(cmd));
        for (int i = 0; i < 64 && r.address() == 0x2000 && !r.irq(); ++i) r.next();
        c.equal("lecture : une rafale en RAM", r.address(), 0x2010);
        r.fdc.eject();
        c.equal("lecture : fin après éjection", r.finish(), true);
        c.equal("lecture : transfert incomplet", r.reg(0) & 0x1D, 4);
        c.equal("lecture : DMA arrêté", r.address(), 0x2010);
        c.equal("lecture : RAM suivante intacte", r.bus.ram[0x2010], 0xCC);
    }
    std::fprintf(stderr,"[fdc-media-change] %d checks, %d FAIL\n",c.count,c.failures);return c.failures;
}
#ifdef NEOST_FDC_MEDIA_CHANGE_TEST_MAIN
int main(){return testFdcMediaChange()?1:0;}
#endif
