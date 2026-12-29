// MC68901 : réception alignée à droite, bits inutilisés à zéro (MAME rx_clock).
#include "io/Mfp.hpp"
#include <cstdio>
int testMfpRxFormat() {
    int checks=0,failures=0;
    auto eq=[&](const char* name,int64_t got,int64_t want) {
        ++checks; if(got!=want) { ++failures; if(failures<8)std::printf("  FAIL MFP RX format %s: %lld attendu %lld\n",name,(long long)got,(long long)want); }
    };
    // Données hôte : le bit de parité n'est pas fourni par l'API octet.
    for(int bits=5;bits<=8;++bits) for(int parity=0;parity<2;++parity) {
        Scheduler s; Mfp m; m.setScheduler(&s);
        s.setCallback(Scheduler::SERIAL_RX,[&]{m.onSerialRxEvent();});
        m.write8(0xFFFA29,0x88|((8-bits)<<5)|(parity<<2)); m.write8(0xFFFA2B,1);
        m.write8(0xFFFA07,0x18);
        for(int b=0;b<256;++b) {
            m.receiveByte(uint8_t(b)); s.runTo(s.nextDue());
            eq("RXFULL",m.read8(0xFFFA2B)&0x80,0x80);
            eq("pas erreur synthétique",m.read8(0xFFFA2B)&0x70,0);
            eq("données hôte",m.read8(0xFFFA2F),b&((1<<bits)-1));
        }
    }
    // Bouclage : mêmes lignes et même UCR pour TX/RX, largeur engagée conservée.
    for(int bits=5;bits<=8;++bits) {
        Scheduler s; Mfp m; m.setScheduler(&s); m.setLoopback(true);
        s.setCallback(Scheduler::SERIAL_TX,[&]{m.onSerialTxEvent();});
        m.write8(0xFFFA29,0x88|((8-bits)<<5)); m.write8(0xFFFA2B,1);m.write8(0xFFFA2D,1);
        m.write8(0xFFFA2F,0xFF); m.write8(0xFFFA29,0x88); s.runTo(s.nextDue());
        eq("bouclage engagé",m.read8(0xFFFA2F),(1<<bits)-1);
    }
    for(int bits=5;bits<=8;++bits) {
        Scheduler s; Mfp m; m.setScheduler(&s);
        s.setCallback(Scheduler::SERIAL_RX,[&]{m.onSerialRxEvent();});
        m.write8(0xFFFA29,0x88|((8-bits)<<5));m.write8(0xFFFA2B,1);
        m.receiveByte(0xFF);m.receiveByte(0xFF);
        const auto due=s.nextDue();m.write8(0xFFFA29,0x88);
        eq("échéance engagée",s.nextDue(),due);
        std::vector<uint8_t> state;auto save=StateArchive::saver(state);s.serialize(save);m.serialize(save);
        s.runTo(due);m.read8(0xFFFA2F);s.runTo(s.nextDue());m.read8(0xFFFA2F);
        auto load=StateArchive::loader(state.data(),state.size());s.serialize(load);m.serialize(load);
        eq("archive en vol",load.ok(),1);s.runTo(s.nextDue());
        eq("largeur engagée restaurée",m.read8(0xFFFA2F),(1<<bits)-1);
        s.runTo(s.nextDue());eq("largeur caractère suivant",m.read8(0xFFFA2F),0xFF);
    }
    for (int bits=5;bits<=8;++bits) { // Mot synchrone déjà aligné, F/S forcé.
        Scheduler s;Mfp m;m.setScheduler(&s);s.setCallback(Scheduler::SERIAL_RX,[&]{m.onSerialRxEvent();});
        m.write8(0xFFFA29,0x80|((8-bits)<<5));m.write8(0xFFFA2B,9);m.receiveByte(0xFF);s.runTo(s.nextDue());
        eq("sync width",m.read8(0xFFFA2F),(1<<bits)-1);
    }
    // [B] MK68901 p. 15-16. Le premier SCR aligne le récepteur sans remplir UDR.
    for (bool errorEnabled : {false,true}) {
        Scheduler s; Mfp m; m.setScheduler(&s);
        s.setCallback(Scheduler::SERIAL_RX,[&]{m.onSerialRxEvent();});
        auto send=[&](uint8_t b){m.receiveByte(b);s.runTo(s.nextDue());};
        m.write8(0xFFFA29,0x80);
        m.write8(0xFFFA27,0x16);
        m.write8(0xFFFA07,errorEnabled ? 0x18 : 0x10);
        m.write8(0xFFFA2B,1);
        send(0x55);
        eq("search ignores data",m.read8(0xFFFA2B),1);
        eq("search no IRQ",m.ipra,0);
        send(0x16);
        eq("found without BF",m.read8(0xFFFA2B),9);
        eq("found IRQ",m.ipra,errorEnabled ? 8 : 16);
        m.write8(0xFFFA0B,0);
        send(0x16);
        eq("repeat match",m.read8(0xFFFA2B),0x8D);
        eq("repeat IRQ",m.ipra,16);
        send(0x33);
        eq("lost word preserves M",m.read8(0xFFFA2B),0x8D);
        eq("repeat data",m.read8(0xFFFA2F),0x16);
        eq("OE after UDR",m.read8(0xFFFA2B),0x4D);
        m.write8(0xFFFA2B,0x0B);
        m.write8(0xFFFA0B,0);
        send(0x16);
        eq("strip no BF",m.read8(0xFFFA2B),0x0F);
        eq("strip no IRQ",m.ipra,0);
        send(0x42);
        eq("ordinary clears M",m.read8(0xFFFA2B),0x8B);
        send(0x16);
        eq("strip while full",m.read8(0xFFFA2F),0x42);
        eq("strip no OE",m.read8(0xFFFA2B),0x0B);
        m.write8(0xFFFA2B,1);
        send(0x42);
        eq("software restarts search",m.read8(0xFFFA2B),1);
    }
    { // Les fixtures sans Scheduler gardent leur bouclage instantané huit bits.
        Mfp m;m.setLoopback(true);m.write8(0xFFFA29,0xE8);m.write8(0xFFFA2B,1);
        m.write8(0xFFFA2F,0xFF);eq("fixture sans Scheduler",m.read8(0xFFFA2F),0xFF);
    }
    { // Un masque forgé ne doit pas être accepté par le chargeur d'archive.
        Mfp m;std::vector<uint8_t> state;auto save=StateArchive::saver(state);m.serialize(save);
        const size_t tail=sizeof(uint32_t)+4*sizeof(bool)+3*sizeof(uint8_t)
            +4*sizeof(int64_t)+sizeof(int)+sizeof(bool)+2*sizeof(int64_t)+sizeof(int);
        state[state.size()-tail-sizeof(uint8_t)]=0;
        auto load=StateArchive::loader(state.data(),state.size());m.serialize(load);
        eq("masque invalide rejeté",load.ok(),0);
    }
    std::printf("[selftest-mfp-rx-format] %d checks, %d FAIL\n",checks,failures);return failures;
}
#ifdef NEOST_MFP_RX_FORMAT_TEST_MAIN
int main(){return testMfpRxFormat()?1:0;}
#endif
