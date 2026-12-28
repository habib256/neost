// [interne] Modem Hayes, extension NeoST. Test TCP local (127.0.0.1), hors selftest :
// cible CMake `neost-modem-test`, bâtie avec NEOST_WITH_NET et lancée par le palier fast
// de tools/run_all.py (étapes réseau).
//   cmake --build build --target neost-modem-test && ./build/neost-modem-test
// Vérifie : chaîne AT multiple, ATDT asynchrone (le fil d'émulation ne bloque pas),
// raccroché sur chute de DTR (&D2) et non (&D0), abandon d'une numérotation par un
// caractère, raccroché au reset du PSG (lignes du port A au repos), liste blanche
// de domaines (numérotation hors liste refusée sans toucher au réseau), appel entrant
// (RING, RI, ATA, ATS0) et port SCC (DCD, DTR de WR5, file de 256 octets jamais débordée),
// numérotation sur un appel qui sonne, écoute non bloquante, plafond des numérotations en vol.
#include "net/HayesModem.hpp"
#include "core/YM2149.hpp"
#include "io/Mfp.hpp"
#include "io/Scc.hpp"

#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace {
using Clock = std::chrono::steady_clock;

// Écouteur TCP minimal sur 127.0.0.1, port choisi par le système.
struct Listener {
    neonet::SocketHandle fd = neonet::kInvalidSocket;
    int port = 0;
    bool open() {
        neonet::netInitOnce();
        fd = static_cast<neonet::SocketHandle>(socket(AF_INET, SOCK_STREAM, 0));
        if (!neonet::socketValid(fd)) return false;
        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        a.sin_port = 0;
#ifdef _WIN32
        if (bind(SOCKET(fd), reinterpret_cast<sockaddr*>(&a), sizeof a) != 0) return false;
        if (listen(SOCKET(fd), 4) != 0) return false;
        int len = sizeof a;
        getsockname(SOCKET(fd), reinterpret_cast<sockaddr*>(&a), &len);
#else
        if (bind(fd, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0) return false;
        if (listen(fd, 4) != 0) return false;
        socklen_t len = sizeof a;
        getsockname(fd, reinterpret_cast<sockaddr*>(&a), &len);
#endif
        port = ntohs(a.sin_port);
        return true;
    }
    // Accepte une connexion en attente (au plus `ms`).
    neonet::SocketHandle accept(int ms) {
#ifdef _WIN32
        fd_set r; FD_ZERO(&r); FD_SET(SOCKET(fd), &r);
        timeval tv{ms / 1000, (ms % 1000) * 1000};
        if (select(0, &r, nullptr, nullptr, &tv) != 1) return neonet::kInvalidSocket;
        return static_cast<neonet::SocketHandle>(::accept(SOCKET(fd), nullptr, nullptr));
#else
        pollfd p{fd, POLLIN, 0};
        if (poll(&p, 1, ms) != 1) return neonet::kInvalidSocket;
        return ::accept(fd, nullptr, nullptr);
#endif
    }
    ~Listener() { neonet::sockClose(fd); }
};

int fails = 0;
void expect(bool ok, const char* what) {
    if (!ok) { std::fprintf(stderr, "[modem-test] FAIL: %s\n", what); ++fails; }
}

struct Rig {
    Mfp mfp;
    std::string out;
    HayesModem modem{mfp, [this](uint8_t b) { out.push_back(char(b)); }};
    void type(const std::string& s) { for (char c : s) modem.onTx(uint8_t(c)); }
    // poll() « une fois par trame » jusqu'à voir `what`, au plus `ms`.
    bool waitFor(const std::string& what, int ms) {
        const auto end = Clock::now() + std::chrono::milliseconds(ms);
        while (Clock::now() < end) {
            modem.poll();
            if (out.find(what) != std::string::npos) return true;
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        return false;
    }
};

// Le pair voit-il la fin de connexion (EOF) dans les `ms` ?
bool peerSeesEof(neonet::SocketHandle s, int ms) {
    uint8_t b[64];
    const auto end = Clock::now() + std::chrono::milliseconds(ms);
    while (Clock::now() < end) {
        const int rc = neonet::sockRecv(s, b, int(sizeof b), 50);
        if (rc == 0 || rc == -1) return true;
    }
    return false;
}

std::string dialCmd(int port) { return "ATDT127.0.0.1:" + std::to_string(port) + "\r\n"; }
} // namespace

int main() {
    Listener srv;
    if (!srv.open()) { std::fprintf(stderr, "[modem-test] cannot listen on 127.0.0.1\n"); return 2; }

    // 1) Chaîne de commandes : &F puis E0 sur une seule ligne, puis plus d'écho.
    {
        Rig r;
        r.type("AT&FE0\r");
        expect(r.out == "AT&FE0\r\r\nOK\r\n", "AT&FE0 echoed then OK");
        r.out.clear();
        r.type("AT\r");
        expect(r.out == "\r\nOK\r\n", "ATE0 took effect inside a multi-command line");
        r.out.clear();
        r.type("AT&D9\r");
        expect(r.out == "\r\nERROR\r\n", "AT&D9 rejected");
        r.out.clear();
        r.type("AT+FCLASS=0\r");
        expect(r.out == "\r\nOK\r\n", "extended command tolerated");
        r.out.clear();
        r.type("AT E 1 I\r");
        expect(r.out == "\r\nNeoST virtual Hayes modem (TCP bridge)\r\n\r\nOK\r\n",
               "spaces before the echo parameter preserve the following command");
        r.out.clear();
        r.type("ATE2I\r");
        expect(r.out == "ATE2I\r\r\nERROR\r\n", "invalid echo value stops before I");
        r.out.clear();
        r.type("ATE0\r");
        expect(r.out == "ATE0\r\r\nOK\r\n", "rejected echo value leaves the previous setting");
        r.out.clear();
        const std::string fullLine = "ATE1" + std::string(196, ' ');
        r.type(fullLine + "I\r");
        expect(r.out == "\r\nERROR\r\n", "oversized AT line rejected at CR");
        r.out.clear();
        r.type("AT\r");
        expect(r.out == "\r\nOK\r\n", "truncated echo setting was never executed");
        r.out.clear();
        r.type(fullLine + "\r");
        expect(r.out == "\r\nOK\r\n", "AT line exactly at the limit is accepted");
        r.out.clear();
        r.type("ATE0\r");
        expect(r.out == "ATE0\r\r\nOK\r\n", "full-length command set echo and next line works");
        // Port hors bornes ou non numérique : refusé, sans numéroter. std::atoi
        // repliait 4294967319 sur 23 (fuzz du 2026-11-16).
        for (const char* bad : { "ATDT127.0.0.1:4294967319\r", "ATDT127.0.0.1:23abc\r",
                                 "ATDT127.0.0.1:0\r", "ATDT127.0.0.1:65536\r" }) {
            r.out.clear();
            r.type(bad);
            expect(r.out == "\r\nERROR\r\n" && !r.modem.dialing(), "bad dial port rejected");
        }
    }

    // 2) ATDT asynchrone, puis chute de DTR sous &D2 (défaut).
    {
        Rig r;
        r.modem.onPortA(0xEF);                    // DTR assertée (bit4 = 0)
        const auto t0 = Clock::now();
        r.type(dialCmd(srv.port));                // le LF final ne doit pas annuler l'appel
        const auto dt = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - t0);
        expect(dt.count() < 100, "ATDT returns without blocking the emulation thread");
        expect(r.modem.dialing(), "dial in progress after ATDT");
        expect(r.out.find("CONNECT") == std::string::npos, "CONNECT not delivered synchronously");
        expect(r.waitFor("CONNECT", 3000), "CONNECT delivered by poll()");
        const neonet::SocketHandle peer = srv.accept(1000);
        expect(neonet::socketValid(peer), "server accepted");
        expect(r.modem.connected() && r.modem.dataMode(), "online");
        r.out.clear();
        // [B] Hayes 44-012, p. PDF 47 (1-36) : une chute plus courte que S25 (0,05 s) est ignorée.
        r.modem.onPortA(0xFF);
        r.modem.poll(); r.modem.poll();
        r.modem.onPortA(0xEF);
        for (int i = 0; i < 10; ++i) r.modem.poll();
        expect(r.modem.connected() && r.modem.dataMode() && r.out.empty(), "DTR glitch shorter than S25 ignored");
        r.modem.onPortA(0xFF);                    // DTR retombe
        for (int i = 0; i < 3; ++i) r.modem.poll();
        expect(r.modem.connected(), "&D2: call kept until S25 has elapsed");
        r.modem.poll();
        expect(!r.modem.connected(), "&D2: DTR drop hangs up");
        // [B] Hayes 44-012, p. PDF 29 (1-18), effets H et S : « issue an OK result code ».
        expect(r.out == "\r\nOK\r\n", "&D2: OK reported");
        expect(peerSeesEof(peer, 1000), "&D2: peer sees the connection closed");
        neonet::sockClose(peer);
    }

    // 3) &D0 : DTR ignorée ; « +++ » puis ATH raccrochent.
    {
        Rig r;
        r.type("AT&D0\r");
        r.modem.onPortA(0xEF);
        r.type(dialCmd(srv.port));
        expect(r.waitFor("CONNECT", 3000), "&D0: connected");
        const neonet::SocketHandle peer = srv.accept(1000);
        r.modem.onPortA(0xFF);
        expect(r.modem.connected() && r.modem.dataMode(), "&D0: DTR drop ignored");
        r.out.clear();
        // Temps de garde (2026-11-12) : un « +++ » au milieu des données n'échappe
        // pas, il est transmis tel quel ; un « +++ » suivi trop tôt d'un octet non plus.
        r.type("a+++b");
        for (int i = 0; i < 60; ++i) r.modem.poll();
        expect(r.modem.dataMode() && r.out.empty(), "+++ inside data stays data");
        r.type("+++");
        r.type("c");                              // le silence final est rompu
        for (int i = 0; i < 60; ++i) r.modem.poll();
        expect(r.modem.dataMode() && r.out.empty(), "+++ without trailing guard stays data");
        {
            std::string got;
            uint8_t b[64];
            const auto end = Clock::now() + std::chrono::milliseconds(1000);
            while (got.size() < 9 && Clock::now() < end) {
                const int rc = neonet::sockRecv(peer, b, int(sizeof b), 50);
                if (rc > 0) got.append(reinterpret_cast<char*>(b), std::size_t(rc));
            }
            expect(got == "a+++b+++c", "peer received the '+' bytes unchanged");
        }
        r.type("+++");                            // silence avant (60 trames), puis…
        // Le temps de garde est défini en trames émulées, pas en secondes hôtes.
        // waitFor(2000) n'exécutait que 38 polls sur cette machine : faux échec.
        for (int i = 0; i < 49; ++i) r.modem.poll();
        expect(r.modem.dataMode() && r.out.empty(), "+++ guard has not elapsed at frame 49");
        r.modem.poll();
        expect(!r.modem.dataMode() && r.out == "\r\nOK\r\n",
               "+++ framed by guard time escapes at frame 50");
        r.type("ATH\r");
        expect(!r.modem.connected(), "+++ then ATH hangs up");
        expect(r.out.find("OK") != std::string::npos, "ATH answered OK");
        neonet::sockClose(peer);
    }

    // 4) Un caractère pendant la numérotation l'abandonne ; le socket ne fuit pas.
    {
        Rig r;
        r.type(dialCmd(srv.port));
        r.out.clear();
        r.type("A");                              // premier octet d'un ATH, par exemple
        expect(!r.modem.dialing(), "keystroke aborts the dial");
        expect(r.out == "\r\nNO CARRIER\r\n", "abort reported as NO CARRIER");
        expect(!r.waitFor("CONNECT", 300), "no late CONNECT after an abort");
        expect(!r.modem.connected(), "still on hook after the abort");
        const neonet::SocketHandle peer = srv.accept(1000);
        if (neonet::socketValid(peer)) {          // le fil a pu connecter avant l'abandon
            expect(peerSeesEof(peer, 1000), "aborted dial closes its socket");
            neonet::sockClose(peer);
        }
    }

    // 5) Reset du PSG : port A au repos ($FF), DTR retombe, l'appel est raccroché.
    {
        Rig r;
        YM2149 psg;
        psg.setPortALineSink([&r](uint8_t a) { r.modem.onPortA(a); });
        psg.write8(0xFF8800, 7); psg.write8(0xFF8802, 0xC0); psg.write8(0xFF8800, 14);
        psg.write8(0xFF8802, 0xEF);               // DTR assertée
        r.type(dialCmd(srv.port));
        expect(r.waitFor("CONNECT", 3000), "reset: connected");
        const neonet::SocketHandle peer = srv.accept(1000);
        psg.reset();
        for (int i = 0; i < 4; ++i) r.modem.poll();   // S25
        expect(!r.modem.connected(), "PSG reset drops DTR and hangs up");
        expect(peerSeesEof(peer, 1000), "reset: peer sees the connection closed");
        neonet::sockClose(peer);
        psg.setPortALineSink({});
    }

    // 6) Liste blanche de domaines (2026-11-12) : hors liste, NO CARRIER sans
    //    numéroter ; une adresse listée passe.
    {
        Rig r;
        expect(r.modem.setAllowedDomains("bbs.example.org"), "allowlist parsed");
        r.type(dialCmd(srv.port));
        expect(!r.modem.dialing(), "allowlist: a dial outside the list never starts");
        expect(r.out.find("NO CARRIER") != std::string::npos, "allowlist: refusal is NO CARRIER");
        const neonet::SocketHandle none = srv.accept(200);
        expect(!neonet::socketValid(none), "allowlist: nothing reached the server");
        neonet::sockClose(none);
        r.out.clear();
        expect(!r.modem.setAllowedDomains("bad..name"), "invalid allowlist rejected");
        r.type(dialCmd(srv.port));
        expect(!r.modem.dialing() && r.out.find("NO CARRIER") != std::string::npos,
               "invalid allowlist: no dial at all");
        r.out.clear();
        expect(r.modem.setAllowedDomains("bbs.example.org, 127.0.0.1"), "allowlist with an address");
        r.type(dialCmd(srv.port));
        expect(r.waitFor("CONNECT", 3000), "allowlist: a listed address connects");
        const neonet::SocketHandle peer = srv.accept(1000);
        expect(neonet::socketValid(peer), "allowlist: server accepted the listed dial");
        neonet::sockClose(peer);
    }

    // 7) Liste INVALIDE (2026-12-03) : échec FERMÉ. Un modem neuf (liste vide = aucune
    //    limite) à qui l'on donne une liste illisible ne compose plus rien ; un appel en
    //    cours est raccroché.
    {
        Rig r;
        expect(!r.modem.setAllowedDomains("bbs.example.org, bad..name"), "typo in the allowlist rejected");
        r.type(dialCmd(srv.port));
        expect(!r.modem.dialing() && !r.waitFor("CONNECT", 200), "fresh modem, invalid allowlist: no dial");
        expect(r.modem.setAllowedDomains(""), "empty allowlist lifts the bar");
        r.out.clear();
        r.type(dialCmd(srv.port));
        expect(r.waitFor("CONNECT", 3000), "valid allowlist: dials again");
        const neonet::SocketHandle peer = srv.accept(1000);
        expect(!r.modem.setAllowedDomains("bad..name") && !r.modem.connected(),
               "invalid allowlist hangs up the call in progress");
        neonet::sockClose(peer);
    }

    // 8) Appel entrant : RING et RI à chaque sonnerie, ATA décroche, le flux passe.
    {
        struct Lines : ModemPort {
            std::string& out; bool ri = false, dcd = true; int riRises = 0;
            explicit Lines(std::string& o) : out(o) {}
            void toSt(uint8_t b) override { out.push_back(char(b)); }
            int  rxRoom() const override { return 4096; }
            int  baud() const override { return 19200; }
            void setDcd(bool on) override { dcd = on; }
            void setRi(bool on) override { if (on && !ri) ++riRises; ri = on; }
        };
        std::string out;
        auto owned = std::make_unique<Lines>(out);
        Lines* lines = owned.get();
        HayesModem modem{std::move(owned)};
        std::string err;
        expect(modem.listen(0, true, err) && modem.listenPort() > 0, "listen on a free local port");
        std::string cerr;
        const neonet::SocketHandle caller = neonet::tcpConnect("127.0.0.1", modem.listenPort(), 1000, cerr);
        expect(neonet::socketValid(caller), "caller connects to the listening modem");
        for (int i = 0; i < 20 && !modem.ringing(); ++i) {
            modem.poll();
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        expect(modem.ringing() && out == "\r\nRING\r\n" && lines->ri, "first ring: RING and RI asserted");
        for (int i = 0; i < 100; ++i) modem.poll();
        expect(!lines->ri, "RI released after the two-second ring");
        for (int i = 0; i < 200; ++i) modem.poll();
        expect(lines->riRises == 2 && out == "\r\nRING\r\n\r\nRING\r\n", "second ring six seconds later");
        out.clear();
        for (char c : std::string("ATA\r")) modem.onTx(uint8_t(c));
        expect(out == "ATA\r\r\nCONNECT 19200\r\n" && modem.connected() && modem.dataMode() && !lines->ri,
               "ATA answers with CONNECT at the port rate");
        modem.poll();
        expect(lines->dcd, "DCD asserted while the call is up");
        out.clear();
        const uint8_t hello[] = {'h', 'i'};
        neonet::sockSend(caller, hello, 2);
        const auto end = Clock::now() + std::chrono::milliseconds(1000);
        while (out.size() < 2 && Clock::now() < end) {
            modem.poll();
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        expect(out == "hi", "caller data reaches the computer");
        neonet::sockClose(caller);
        const auto end2 = Clock::now() + std::chrono::milliseconds(1000);
        while (modem.connected() && Clock::now() < end2) {
            modem.poll();
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        expect(!modem.connected() && out.find("NO CARRIER") != std::string::npos && !lines->dcd,
               "caller hang-up: NO CARRIER, DCD dropped");
    }

    // 9) ATS0=2 : décroché automatique à la deuxième sonnerie ; S0? relit le registre.
    {
        Rig r;
        r.type("ATE0S0=2\r");
        r.out.clear();
        r.type("ATS0?\r");
        expect(r.out == "\r\n002\r\n\r\nOK\r\n", "S0? reads back the auto-answer count");
        r.type("ATS0=256\r");
        expect(r.out.find("ERROR") != std::string::npos, "S0 above 255 rejected");
        std::string err, cerr;
        expect(r.modem.listen(0, true, err), "listen for the auto-answer test");
        const neonet::SocketHandle caller = neonet::tcpConnect("127.0.0.1", r.modem.listenPort(), 1000, cerr);
        r.out.clear();
        for (int i = 0; i < 20 && !r.modem.ringing(); ++i) {
            r.modem.poll();
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        for (int i = 0; i < 299; ++i) r.modem.poll();
        expect(r.modem.ringing() && !r.modem.connected(), "still ringing before the second ring");
        r.modem.poll();
        expect(r.modem.connected() && r.out.find("\r\nRING\r\n\r\nRING\r\n\r\nCONNECT") == 0,
               "ATS0=2 answers on the second ring");
        neonet::sockClose(caller);
    }

    // 10) Port SCC (Modem 2) : DCD suit la porteuse dans RR0, DTR se lit dans WR5, et la
    //     file de 256 octets du canal n'est jamais débordée par un flux entrant.
    {
        Scc scc;                                  // sans ordonnanceur : livraison immédiate
        auto writeReg = [&](int reg, uint8_t v) { scc.write8(0xFF8C85, uint8_t(reg)); scc.write8(0xFF8C85, v); };
        // [B] UM0109 p.56 : WR15 tient DCD en latch ; « Reset Ext/Status » (WR0 = $10) le
        // rouvre pour relire la broche courante.
        auto rr0 = [&] { scc.write8(0xFF8C85, 0x10); scc.write8(0xFF8C85, 0x10); return scc.read8(0xFF8C85); };
        expect(rr0() & 0x08, "SCC B: DCD present with nothing plugged");
        {
            HayesModem modem{makeSccModemPort(scc, 1, {})};
            modem.poll();
            expect(!(rr0() & 0x08), "SCC B: no carrier, DCD dropped in RR0");
            writeReg(5, 0x80);                    // DTR assertée
            modem.poll();
            writeReg(4, 0x44); writeReg(3, 0xC1); // x16, 1 stop, 8 bits, récepteur actif
            for (char c : dialCmd(srv.port)) modem.onTx(uint8_t(c));
            const auto end = Clock::now() + std::chrono::milliseconds(3000);
            while (!modem.connected() && Clock::now() < end) {
                modem.poll();
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
            const neonet::SocketHandle peer = srv.accept(1000);
            modem.poll();
            expect(modem.connected() && (rr0() & 0x08), "SCC B: carrier raises DCD");
            std::string blob(1000, 'x');
            neonet::sockSend(peer, reinterpret_cast<const uint8_t*>(blob.data()), int(blob.size()));
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            modem.poll();
            expect(scc.hostRxRoom(1) >= 0 && modem.connected(), "SCC B: queue bounded, call kept");
            writeReg(5, 0x00);                    // DTR retombe : &D2 raccroche après S25
            for (int i = 0; i < 4; ++i) modem.poll();
            expect(!modem.connected() && !(rr0() & 0x08), "SCC B: DTR drop in WR5 hangs up");
            neonet::sockClose(peer);
        }
        expect(rr0() & 0x08, "SCC B: unplugging the modem restores DCD");
    }

    // 11) Chasse du 2026-12-08. Numéroter pendant qu'un appel entrant sonne : la ligne est
    //     prise, l'appelant est rejeté. Sans le correctif la sonnerie continuait : RING
    //     arrivait dans le flux de l'appel sortant, et sous ATS0=2 la deuxième sonnerie
    //     décrochait en fermant l'appel établi.
    {
        Rig r;
        std::string err, cerr;
        expect(r.modem.listen(0, true, err), "listen while testing a dial over a ringing call");
        r.type("ATE0S0=2\r");
        const neonet::SocketHandle caller = neonet::tcpConnect("127.0.0.1", r.modem.listenPort(), 1000, cerr);
        for (int i = 0; i < 40 && !r.modem.ringing(); ++i) {
            r.modem.poll();
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        expect(r.modem.ringing(), "incoming call rings before the dial");
        r.type(dialCmd(srv.port));
        expect(!r.modem.ringing(), "dialing takes the line: the ringing call is dropped");
        expect(r.waitFor("CONNECT", 3000), "outgoing call established");
        const neonet::SocketHandle peer = srv.accept(1000);
        r.out.clear();
        for (int i = 0; i < 700; ++i) r.modem.poll();      // plus de deux cycles de sonnerie
        expect(r.out.empty(), "no RING nor CONNECT injected into the outgoing call");
        expect(r.modem.connected() && !peerSeesEof(peer, 100), "the dialed call is still up");
        expect(peerSeesEof(caller, 500), "the caller sees the line drop");
        neonet::sockClose(peer);
        neonet::sockClose(caller);
    }

#ifndef _WIN32
    // 12) L'écoute ne bloque jamais accept() (appelant reparti entre poll et accept), et la
    //     connexion acceptée reste bloquante (sous BSD et macOS elle hériterait du mode).
    {
        int port = 0;
        std::string err;
        const neonet::SocketHandle l = neonet::tcpListen(0, true, port, err);
        expect(neonet::socketValid(l) && (fcntl(l, F_GETFL, 0) & O_NONBLOCK), "listening socket is non-blocking");
        const neonet::SocketHandle c = neonet::tcpConnect("127.0.0.1", port, 1000, err);
        neonet::SocketHandle a = neonet::kInvalidSocket;
        for (int i = 0; i < 40 && !neonet::socketValid(a); ++i) {
            a = neonet::sockAcceptPending(l);
            if (!neonet::socketValid(a)) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        expect(neonet::socketValid(a) && !(fcntl(a, F_GETFL, 0) & O_NONBLOCK), "accepted socket is blocking");
        neonet::sockClose(a);
        neonet::sockClose(c);
        neonet::sockClose(l);
    }
#endif

    // 13) Numérotations abandonnées : au plus kMaxDialThreads fils hôtes en vie. La connexion
    //     de test attend un signal, pour tenir les numérotations en vol sans réseau. Son
    //     état est partagé par copie : un fil hôte peut finir après ce bloc.
    {
        struct Sync { std::mutex m; std::condition_variable cv; bool release = false; int started = 0; };
        const auto sync = std::make_shared<Sync>();
        HayesModem::setConnectorForTest([sync](const std::string&, int, int, std::string& err) {
            std::unique_lock<std::mutex> lk(sync->m);
            ++sync->started;
            sync->cv.wait(lk, [&] { return sync->release; });
            err = "test connector";
            return neonet::kInvalidSocket;
        });
        auto startedIs = [&](int n, int ms) {
            const auto end = Clock::now() + std::chrono::milliseconds(ms);
            for (;;) {
                { std::lock_guard<std::mutex> lk(sync->m); if (sync->started == n) return true; }
                if (Clock::now() >= end) return false;
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
        };
        Rig r;
        r.type("ATE0\r");
        for (int i = 0; i < HayesModem::kMaxDialThreads; ++i) {
            r.out.clear();
            r.type("ATDexample.invalid\r");
            expect(r.modem.dialing(), "dial accepted below the pending limit");
            r.type("x");                             // abandon : le fil hôte reste en vie
            expect(r.out == "\r\nNO CARRIER\r\n" && !r.modem.dialing(), "dial aborted by a character");
        }
        expect(startedIs(HayesModem::kMaxDialThreads, 3000), "one host thread per aborted dial");
        r.out.clear();
        r.type("ATDexample.invalid\r");
        expect(r.out == "\r\nNO CARRIER\r\n" && !r.modem.dialing(), "dial refused while four aborted dials are pending");
        expect(startedIs(HayesModem::kMaxDialThreads, 50), "no host thread for the refused dial");
        { std::lock_guard<std::mutex> lk(sync->m); sync->release = true; }
        sync->cv.notify_all();
        bool again = false;
        const auto end = Clock::now() + std::chrono::milliseconds(3000);
        while (!again && Clock::now() < end) {
            r.out.clear();
            r.type("ATDexample.invalid\r");
            again = r.modem.dialing();
            if (!again) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        expect(again && r.waitFor("NO CARRIER", 3000), "dialing works again once the pending dials have ended");
        HayesModem::setConnectorForTest({});
    }

    // 14) Formats et commandes du manuel Hayes 44-012 : V, Q, X, Z, H1, O, Sr? et &D3.
    {
        Rig r;
        auto cmd = [&r](const char* s) { r.out.clear(); r.type(s); return r.out; };
        r.type("ATE0\r");
        // [B] p. PDF 44 (1-33) et 45 (1-34) : valeurs d'usine.
        expect(cmd("ATS2?S3?S4?S5?S25?\r") ==
               "\r\n043\r\n\r\n013\r\n\r\n010\r\n\r\n008\r\n\r\n005\r\n\r\nOK\r\n", "S-register factory values");
        expect(cmd("ATS7=45S7?\r") == "\r\n045\r\n\r\nOK\r\n", "S-register write reads back");
        // [B] p. PDF 39 (1-28) : V0 rend le numéro suivi de CR, le texte sans CR LF initial.
        expect(cmd("ATV0\r") == "0\r", "V0: numeric OK");
        expect(cmd("ATS7?\r") == "045\r\n0\r", "V0: information text format");
        expect(cmd("ATV2\r") == "4\r", "V0: numeric ERROR");
        // [B] p. PDF 24 (1-13) : ATO modem raccroché = erreur ; Q1 coupe les codes.
        expect(cmd("ATO\r") == "4\r", "ATO while on hook is an error");
        expect(cmd("ATQ1\r").empty() && cmd("AT\r").empty(), "Q1 disables result codes");
        // [B] p. PDF 26 (1-15) : Z rend le profil et ignore le reste de la ligne.
        expect(cmd("ATZV0E0\r") == "\r\nOK\r\n", "ATZ restores the profile, rest of the line ignored");
        expect(cmd("AT\r") == "AT\r\r\nOK\r\n", "ATZ: echo back on, V0 and E0 not executed");
        r.type("ATE0\r");
        expect(cmd("ATS7?\r") == "\r\n030\r\n\r\nOK\r\n", "ATZ restores S-registers");
        expect(cmd("ATX5\r") == "\r\nERROR\r\n" && cmd("ATQ3\r") == "\r\nERROR\r\n"
               && cmd("ATH2\r") == "\r\nERROR\r\n", "out-of-range X, Q and H rejected");

        // [B] p. PDF 17 (1-6) : H1 prend la ligne ; aucun appel ne sonne avant H0.
        std::string err, cerr;
        expect(r.modem.listen(0, true, err), "listen while off hook");
        expect(cmd("ATH1\r") == "\r\nOK\r\n", "ATH1 goes off hook");
        const neonet::SocketHandle caller = neonet::tcpConnect("127.0.0.1", r.modem.listenPort(), 1000, cerr);
        for (int i = 0; i < 20; ++i) {
            r.modem.poll();
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
        expect(!r.modem.ringing(), "no ring while off hook");
        expect(cmd("ATO\r") == "\r\nNO CARRIER\r\n", "ATO off hook: handshake fails");
        r.type("ATH0\r");
        for (int i = 0; i < 40 && !r.modem.ringing(); ++i) {
            r.modem.poll();
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        expect(r.modem.ringing(), "rings again once on hook");
        // ATH1 pendant un appel le garde ; Q2 tait CONNECT en réponse.
        expect(cmd("ATQ2A\r").empty() && r.modem.connected(), "Q2: no CONNECT in answer mode");
        for (int i = 0; i < 50; ++i) r.modem.poll();
        r.type("+++");
        for (int i = 0; i < 50; ++i) r.modem.poll();
        expect(cmd("ATH1\r") == "\r\nOK\r\n" && r.modem.connected(), "ATH1 keeps an established call");
        expect(cmd("ATQ0X0V0\r") == "0\r", "X0 V0 set");
        neonet::sockClose(caller);
        r.type("ATH\r");

        // [B] p. PDF 26 (1-15) et 41 (1-30) : X0 = code 1, sinon un numéro par débit.
        r.out.clear();
        r.type(dialCmd(srv.port));
        expect(r.waitFor("\r", 3000) && r.out == "1\r", "X0 V0: CONNECT is 1 without the rate");
        neonet::sockClose(srv.accept(1000));
        r.modem.hangup(false);
        // [B] p. PDF 29 (1-18) : &D3 réinitialise sans code de résultat, sans attendre S25.
        r.type("ATV1X4&D3\r");
        r.modem.onPortA(0xEF);
        r.type(dialCmd(srv.port));
        expect(r.waitFor("CONNECT", 3000), "&D3: connected");
        const neonet::SocketHandle peer = srv.accept(1000);
        r.out.clear();
        r.modem.onPortA(0xFF);
        expect(!r.modem.connected() && r.out.empty(), "&D3: silent reset");
        expect(cmd("AT\r") == "AT\r\r\nOK\r\n", "&D3: factory profile restored");
        neonet::sockClose(peer);
    }

    // 15) S2 à S5 et S12, [B] Hayes 44-012 p. PDF 45 (1-34) et 47 (1-36).
    {
        Rig r;
        auto cmd = [&r](const char* s) { r.out.clear(); r.type(s); return r.out; };
        auto frames = [&r](int n) { for (int i = 0; i < n; ++i) r.modem.poll(); };
        r.type("ATE0\r");
        expect(cmd("ATS3=128\r") == "\r\nERROR\r\n" && cmd("ATS4=200\r") == "\r\nERROR\r\n"
               && cmd("ATS5=33\r") == "\r\nERROR\r\n" && cmd("ATS5=127\r") == "\r\nOK\r\n",
               "S3, S4 and S5 ranges");
        expect(cmd("ATS5=1\r") == "\r\nOK\r\n" && cmd("ATX9\x01" "4\r") == "\r\nOK\r\n", "S5 is the backspace character");
        expect(cmd("ATS3=33S4=35\r") == "!#OK!#", "S3 and S4 frame the result code");
        expect(cmd("AT\r").empty() && cmd("!") == "!#OK!#", "S3 terminates the command line");
        r.type("ATDT127.0.0.1:" + std::to_string(srv.port) + "!#");
        expect(r.modem.dialing(), "S4 after S3 does not cancel the dial");
        expect(cmd("\n") == "!#NO CARRIER!#", "the old line feed now aborts the dial");
        const auto aborted = srv.accept(500);
        if (neonet::socketValid(aborted)) neonet::sockClose(aborted);
        expect(cmd("ATZ!") == "\r\nOK\r\n", "ATZ restores S3 and S4");
        r.type("ATE0S2=42S12=10\r");
        r.type(dialCmd(srv.port));
        expect(r.waitFor("CONNECT", 3000), "S2/S12: connected");
        const neonet::SocketHandle peer = srv.accept(1000);
        r.out.clear();
        frames(10); r.type("+++"); frames(60);
        expect(r.modem.dataMode() && r.out.empty(), "S2=42: +++ is data");
        r.type("***"); frames(9);
        expect(r.modem.dataMode(), "S12=10: guard not elapsed at frame 9");
        frames(1);
        expect(!r.modem.dataMode() && r.out == "\r\nOK\r\n", "S12=10: escapes at frame 10");
        r.type("ATS2=43S12=0O\r");
        r.out.clear();
        r.type("a+++");
        expect(!r.modem.dataMode() && r.out == "\r\nOK\r\n", "S12=0: timing is not a factor");
        r.type("ATS2=128S12=10O\r");
        r.out.clear();
        frames(20); r.type("\x80\x80\x80"); frames(20);
        expect(r.modem.dataMode() && r.out.empty(), "S2 above 127 disables the escape");
        r.modem.hangup(false);
        neonet::sockClose(peer);
    }

    if (fails) return 1;
    std::fprintf(stderr, "[modem-test] AT chain, async dial, DTR &D2/&D0, dial abort, "
                         "PSG reset, domain allowlist, incoming call, ATS0, SCC port, dial over a ringing call, "
                         "non-blocking listen, pending dial limit, result formats: OK\n");
    return 0;
}
