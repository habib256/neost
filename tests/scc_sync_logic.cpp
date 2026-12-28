// [B] UM0109 WR3 p.149, modes synchrones à caractères p.100-111, synchro externe p.104-105 et WR4 p.151.
#include "io/Scc.hpp"
#include <cstdio>
#include <string>
#include <vector>

bool testSccSync() {
    int failures=0;
    auto check=[&](bool ok,const char* name) {
        if (!ok) { ++failures; std::fprintf(stderr,"SCC SYNC FAIL: %s\n",name); }
    };
    for (int c=0;c<2;++c) {
        Scc s;
        auto wr=[&](int r,int v) { s.write8(0x81+4*c,uint8_t(r)); s.write8(0x81+4*c,uint8_t(v)); };
        auto rr=[&](int r) { s.write8(0x81+4*c,uint8_t(r)); return s.read8(0x81+4*c); };
        auto pending=[&] { s.write8(0x81,3); return s.read8(0x81); };
        auto pop=[&] { return s.read8(0x83+4*c); };
        auto sync=[&](int mode) { if (mode) s.receiveByte(c,0x16); s.receiveByte(c,0x32); };   // WR6, WR7
        wr(14,0); // La source RxD externe est déconnectée en Local Loopback au reset.
        wr(3,0xc3); wr(6,0x16); wr(7,0x32);
        for (int mode : {0x00,0x10,0x30}) {
            wr(4,mode);
            if (mode==0x30) { s.setSyncInput(c,false); s.setSyncInput(c,true); }   // sortir de la chasse
            else sync(mode);
            s.receiveByte(c,0x16);
            check(!(rr(0)&1),"WR6 matching byte inhibited in mono/bi/external sync");
            s.receiveByte(c,0x32); check((rr(0)&1) && pop()==0x32,"WR7 is not the FIFO inhibit comparator");
        }
        wr(4,0); wr(3,0xc1); sync(0); s.receiveByte(c,0x16);
        check((rr(0)&1) && pop()==0x16,"inhibit disabled preserves matching byte");
        wr(3,0xc3); wr(4,0x20); s.receiveByte(c,0x16);
        check((rr(0)&1) && pop()==0x16,"SDLC bit has address semantics, no generic filter");
        wr(4,0x10); wr(10,1); sync(0x10); s.receiveByte(c,0x16);
        check((rr(0)&1) && pop()==0x16,"12-bit bisync ignores inhibit");
        wr(4,0); sync(0); s.receiveByte(c,0x16);
        check(!(rr(0)&1),"6-bit monosync comparator still uses all eight bits");
        s.receiveByte(c,0x96); check(pop()==0x96,"6-bit monosync does not mask comparator");
        wr(10,0); wr(4,4); s.receiveByte(c,0x16);
        check(!(rr(0)&1),"async also inhibits WR6 match, per manual caution");
        wr(3,3); wr(6,0xf6); s.receiveByte(c,0x16);
        check(!(rr(0)&1),"async short character compares FIFO byte with high bits set");
        wr(6,0x16); s.receiveByte(c,0x16);
        check((rr(0)&1) && pop()==0xf6,"async comparator uses full formatted byte");
        wr(4,0); wr(3,0xc3); wr(10,0); wr(1,8); wr(9,8); sync(0);
        s.receiveByte(c,0x16); check(!(pending()&(c?4:32)),"inhibited byte does not trigger first-character IRQ");
        for (int b : {0x41,0x42,0x43,0x16}) s.receiveByte(c,uint8_t(b));
        check((pending()&(c?4:32)) && pop()==0x41 && pop()==0x42 && pop()==0x43 && !(rr(1)&0x20),
              "inhibited byte does not consume FIFO or cause overrun");
    }
    // Synchro externe. [B] UM0109 WR4 D7-D6 p.151 ; AMD Am85C30 07513D § 4.10.2.5, p. 4-40 et 4-41.
    for (int c=0;c<2;++c) for (int variant : {0x30,0x70,0xb0,0xf0}) {
        Scc s;
        auto wr=[&](int r,int v) { s.write8(0x81+4*c,uint8_t(r)); s.write8(0x81+4*c,uint8_t(v)); };
        auto rr=[&](int r) { s.write8(0x81+4*c,uint8_t(r)); return s.read8(0x81+4*c); };
        auto got=[&](int b) { s.receiveByte(c,uint8_t(b)); const bool full=rr(0)&1; if (full) s.read8(0x83+4*c); return full; };
        wr(14,0); wr(15,0); wr(4,variant); wr(6,0x55); wr(7,0x32); wr(3,0xc1);
        check(!got(0x41),"external sync: hunting receiver takes nothing");
        check(!(rr(0)&0x10),"external sync: high /SYNC reads as 0");
        s.setSyncInput(c,true);
        check((rr(0)&0x10) && got(0x41),"external sync: falling /SYNC starts assembly");
        s.setSyncInput(c,false);
        check(!(rr(0)&0x10) && got(0x42),"external sync: rising /SYNC keeps receiving");
        s.setSyncInput(c,true); wr(3,0xd1);
        check(!got(0x43),"external sync: Enter Hunt with /SYNC already low waits for an edge");
        s.setSyncInput(c,false); s.setSyncInput(c,true);
        check(got(0x44),"external sync: next edge ends the hunt");
        wr(3,0xc0); wr(3,0xc1);
        check(!got(0x45),"external sync: enabling the receiver starts a hunt");
        const bool match=variant==0xb0;
        check(!got(0x32) && got(0x46)==match,"WR7 ends the hunt only with WR4 D7-D6 = 10, and is not stored");
        wr(3,0xd1); check(!got(0x31) && !got(0x47),"eight-bit sync character compares all bits");
        wr(3,0xd1); wr(10,1); check(!got(0x31) && got(0x48)==match,"six-bit sync character compares WR7 D7-D2");
        wr(3,0xd1); wr(11,0x80); s.setSyncInput(c,false); s.setSyncInput(c,true);
        check(!got(0x49) && !(rr(0)&0x10),"crystal oscillator takes the /SYNC pin");
        wr(11,0); wr(3,0xd1); s.setLoopback(true); wr(5,0x00); wr(5,0x80);
        check((rr(0)&0x10) && got(0x4a),"loopback plug: DTR drives /SYNC");
    }
    // [B] UM0109 WR4 D3-D2 p.151-152 : ni start ni stop en synchrone. Huit bits contre dix en 8N1.
    {
        int64_t cycles[2];
        for (int async=0;async<2;++async) {
            Scheduler sched; Scc s; s.setScheduler(&sched);
            auto wr=[&](int r,int v) { s.write8(0x85,uint8_t(r)); s.write8(0x85,uint8_t(v)); };
            wr(4,async?4:0x30); wr(11,0x50); wr(12,98); wr(13,0); wr(14,3); wr(3,0xc1);
            s.receiveByte(1,0x41); cycles[async]=sched.cyclesUntil(Scheduler::SCC_RX_B);
        }
        const int64_t drift=cycles[0]*10-cycles[1]*8;
        check(cycles[0]>0 && drift>-20 && drift<20,"synchronous character lasts its data bits only");
    }
    // Flux décalé : chaque bit compte, l'octet de l'hôte n'est qu'un paquet de huit.
    for (int c=0;c<2;++c) for (int mode : {0x00,0x01,0x10,0x11}) for (int shift=0;shift<8;++shift) for (int bits : {8,7,5}) {
        Scc s;
        auto wr=[&](int r,int v) { s.write8(0x81+4*c,uint8_t(r)); s.write8(0x81+4*c,uint8_t(v)); };
        auto rr=[&](int r) { s.write8(0x81+4*c,uint8_t(r)); return s.read8(0x81+4*c); };
        const bool bi=mode&0x10, shortSync=mode&1;
        wr(14,0); wr(15,0); wr(4,mode&0x10); wr(10,shortSync); wr(6,shortSync&&bi?0x6f:0x96); wr(7,0xb4);
        wr(3,(bits==8?0xc0:bits==7?0x40:0)|1);
        check(rr(0)&0x10,"mono/bisync hunt reads in RR0 D4");
        std::vector<int> line(shift,1);
        auto put=[&](unsigned v,int n) { for (int i=0;i<n;++i) line.push_back(v>>i&1); };
        if (bi) shortSync ? put(6,4) : put(0x96,8);
        if (shortSync&&!bi) put(0xb4>>2,6); else put(0xb4,8);
        const int text[]={0x41,0x12,0x6b};
        for (int t : text) put(t,bits);
        put(0,16);
        while (line.size()%8) line.push_back(0);
        std::vector<int> got;
        for (size_t i=0;i<line.size();i+=8) {
            int b=0; for (int k=0;k<8;++k) b|=line[i+k]<<k;
            s.receiveByte(c,uint8_t(b));
            while (rr(0)&1) got.push_back(s.read8(0x83+4*c));
        }
        const int mask=(1<<bits)-1;
        bool ok=got.size()>=3 && !(rr(0)&0x10);
        for (int i=0;ok&&i<3;++i) ok=(got[i]&mask)==(text[i]&mask);
        if (ok&&bits==7) ok=got[0]==((text[0]&0x7f)|(text[1]&1)<<7);   // instantané de huit bits, p.106
        check(ok,"character boundary follows the sync pattern at any bit offset");
    }
    // Front de /SYNC en plein octet : figure p.105, Data 0 commence deux bits avant le dernier échantillon.
    for (int c=0;c<2;++c) for (int sampled=0;sampled<=8;++sampled) {
        Scheduler sched; Scc s; s.setScheduler(&sched);
        const auto src=c?Scheduler::SCC_RX_B:Scheduler::SCC_RX_A;
        sched.setCallback(src,[&]{ s.onSerialEvent(c,false); });
        auto wr=[&](int r,int v) { s.write8(0x81+4*c,uint8_t(r)); s.write8(0x81+4*c,uint8_t(v)); };
        wr(4,0x30); wr(11,0x50); wr(12,98); wr(13,0); wr(14,3); wr(3,0xc1);
        const unsigned flow=0x5a3c96e1;
        for (int i=0;i<4;++i) s.receiveByte(c,uint8_t(flow>>(8*i)));
        const int64_t period=sched.cyclesUntil(src);
        sched.runTo(period+4); sched.runTo(period+period*sampled/8+2);   // au changement de bit, entre deux échantillons
        s.setSyncInput(c,true);
        sched.runTo(period*2+8); sched.runTo(period*3+8);
        s.write8(0x81+4*c,0);
        const uint8_t want=uint8_t(flow>>(8+sampled-2));
        check((s.read8(0x81+4*c)&1) && s.read8(0x83+4*c)==want,"/SYNC edge inside a byte places the first data bit");
    }
    // Émetteur : remplissage, CRC, puis remplissage. Contrôles publiés du CRC de « 123456789 » : CRC-16 = BB3D,
    // CCITT réfléchi à départ nul = 2189.
    for (int c=0;c<2;++c) for (int mode : {0x00,0x10}) for (int crc16 : {0,4}) {
        Scheduler sched; Scc s; s.setScheduler(&sched); std::vector<uint8_t> wire;
        s.setSerialSink([&](int,uint8_t b){ wire.push_back(b); });
        const auto tx=c?Scheduler::SCC_TX_B:Scheduler::SCC_TX_A;
        sched.setCallback(tx,[&]{ s.onSerialEvent(c,true); });
        auto cmd=[&](int v) { s.write8(0x81+4*c,uint8_t(v)); };
        auto wr=[&](int r,int v) { cmd(r); cmd(v); };
        auto rr=[&](int r) { cmd(r); return s.read8(0x81+4*c); };
        auto step=[&]{ sched.runTo(sched.liveNow()+sched.cyclesUntil(tx)); };
        wr(15,0); wr(4,mode); wr(6,0x96); wr(7,mode?0xb4:0x96); wr(11,0x50); wr(12,8); wr(13,0);
        wr(3,0xc9); wr(14,0x13); wr(5,0x69|crc16);          // bouclage local, CRC à l'émission et à la réception
        check(rr(0)&0x10,"receiver hunts before the first sync");
        for (int i=0;i<6;++i) step();
        check(!(rr(0)&0x10),"transmitter fill synchronizes the looped receiver");
        while (rr(0)&1) s.read8(0x83+4*c);
        const std::string text="123456789";
        cmd(0x80);
        std::vector<int> got, status; bool crcSeen=false;
        auto drain=[&]{ while (rr(0)&1) { status.push_back(rr(1)); got.push_back(s.read8(0x83+4*c)); } };
        for (size_t i=0;i<text.size();++i) {
            for (int guard=0;!(rr(0)&4)&&guard<9;++guard) { step(); drain(); }
            s.write8(0x83+4*c,uint8_t(text[i]));
            if (!i) cmd(0xc0);
        }
        for (int i=0;i<16;++i) {
            if (i==2) {                                      // aller-retour d'état en plein bloc
                std::vector<uint8_t> state;
                auto save=StateArchive::saver(state); s.serialize(save); sched.serialize(save);
                s.reset();
                auto load=StateArchive::loader(state.data(),state.size()); s.serialize(load); sched.serialize(load);
                check(load.ok(),"sync state reloads");
            }
            step(); crcSeen|=!(rr(0)&4)&&(rr(0)&0x40); drain();
        }
        check(crcSeen,"TX buffer reads full while the CRC is sent, after EOM is set");
        const int crc=crc16?0xbb3d:0x2189;
        size_t at=0; const std::string all(got.begin(),got.end());
        at=all.find(text);
        const bool found=at!=std::string::npos && got.size()>at+12;
        check(found,"block comes back after the fill");
        if (found) {
            check(got[at+9]==(crc&255) && got[at+10]==crc>>8,"transmitted CRC matches the published check value");
            check(got[at+11]==0x96 && got[at+12]==(mode?0xb4:0x96),"fill resumes after the CRC");
        }
        const std::string sent(wire.begin(),wire.end());
        const std::string head=mode?"\x96\xb4\x96\xb4":"\x96\x96";
        check(sent.compare(0,head.size()+text.size(),head+text)==0,"host link gets two sync units, then the data");
    }
    // Le motif $96 commence au bit 3. À la sauvegarde, il reste trois bits à reconnaître,
    // puis le premier caractère ($41) chevauche à son tour deux octets de l'hôte.
    {
        Scc s;
        auto wr=[&](int r,int v) { s.write8(0x85,uint8_t(r)); s.write8(0x85,uint8_t(v)); };
        wr(14,0); wr(15,0); wr(4,0); wr(7,0x96); wr(3,0xc1);
        const unsigned flow=(0x96u<<3)|(0x41u<<11);
        s.receiveByte(1,uint8_t(flow));
        std::vector<uint8_t> state;
        auto save=StateArchive::saver(state); s.serialize(save);
        Scc resumed;
        auto load=StateArchive::loader(state.data(),state.size()); resumed.serialize(load);
        resumed.receiveByte(1,uint8_t(flow>>8)); resumed.receiveByte(1,uint8_t(flow>>16));
        check(load.ok() && (resumed.read8(0x85)&0x11)==1 && resumed.read8(0x87)==0x41,
              "state preserves a partially matched sync pattern and the bit offset");
    }
    // Récepteur : le résultat jusqu'au second octet de CRC accompagne le deuxième caractère qui suit (p.109-110).
    for (int bad=0;bad<2;++bad) {
        Scc s;
        auto wr=[&](int r,int v) { s.write8(0x85,uint8_t(r)); s.write8(0x85,uint8_t(v)); };
        auto rr=[&](int r) { s.write8(0x85,uint8_t(r)); return s.read8(0x85); };
        wr(14,0); wr(15,0); wr(4,0); wr(6,0x96); wr(7,0x96); wr(5,4); wr(3,0xc9); wr(1,0x18); wr(9,8);
        s.receiveByte(1,0x96);
        int last=0;
        for (int b : std::initializer_list<int>{'1','2','3','4','5','6','7','8',bad?'8':'9',0x3d,0xbb,0,0}) {
            s.receiveByte(1,uint8_t(b)); last=rr(1); s.read8(0x87);
        }
        check(bool(last&0x40)==bool(bad),"CRC result reaches RR1 two characters after the block");
        s.receiveByte(1,0x41); s.receiveByte(1,0x42);
        check(s.read8(0x87)==0x41 && s.read8(0x87)==0x42,"CRC result does not lock the FIFO as a special condition");
    }
    // Parité reçue (WR4 D1-D0), sept bits.
    for (int even=0;even<2;++even) for (int flip=0;flip<2;++flip) {
        Scc s;
        auto wr=[&](int r,int v) { s.write8(0x85,uint8_t(r)); s.write8(0x85,uint8_t(v)); };
        wr(14,0); wr(15,0); wr(4,1|2*even); wr(6,0x96); wr(7,0x96); wr(3,0x41);
        s.receiveByte(1,0x96);
        s.receiveByte(1,uint8_t(0x43|(((even?1:0)^flip)<<7)));   // 0x43 : trois bits à 1
        s.write8(0x85,1);
        check(bool(s.read8(0x85)&0x10)==bool(flip),"synchronous parity error follows the received bit");
    }
    return failures==0;
}
#ifdef SCC_SYNC_STANDALONE
int main() { return testSccSync()?0:1; }
#endif
