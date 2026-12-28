// =============================================================================
//  HayesModem.hpp — Modem Hayes émulé sur l'USART MFP (RS-232).
//
//  Le grand débloqueur du logiciel d'époque : terminaux, BBS, et les piles
//  TCP/IP historiques (STiK/STinG en SLIP/PPP) parlent toutes à « un modem sur
//  le port série ». On interprète les commandes AT côté hôte et on ouvre de
//  vraies connexions TCP : `ATDT hote:port` → CONNECT, puis pont transparent
//  octets ↔ socket. C'est l'équivalent des modules « WiFi modem » ESP8266
//  vendus pour ST, qui se branchent sur le port série d'origine.
//
//  Câblage (frontend) : Mfp::setSerialSink → onTx (octets émis par l'ST) ;
//  Machine::setRs232LineSink → onPortA (DTR, et le reset qui la fait retomber) ;
//  les réponses/le flux entrant reviennent par Mfp::receiveByte (livraison
//  cadencée au débit série + IRQ RxFull — cf. Scheduler::SERIAL_RX). poll()
//  se lance une fois par trame : il pompe le TCP entrant et livre l'issue d'une
//  numérotation. DCD suit la porteuse (Mfp::setRs232Dcd).
//
//  Numérotation ASYNCHRONE : la résolution et la connexion tournent sur un fil
//  hôte ; le fil d'émulation ne s'y bloque plus. CONNECT ou NO CARRIER arrive à
//  la première trame qui suit l'issue — date hôte, comme tout le trafic réel, hors
//  du contrat de déterminisme.
//
//  Ports (depuis le 2026-12-04) : le modem parle à un ModemPort — l'USART d'un MFP
//  (port RS-232 du ST, Serial 1 du TT) ou un canal du SCC (Modem 2 du Mega STE, du TT
//  et du Falcon). Le port porte la file de réception (4 096 octets côté MFP, 256 côté
//  SCC), le débit annoncé par CONNECT et les lignes DCD, RI et DTR quand elles sont
//  câblées. Sur le SCC, DTR (WR5 D7) est relevée à chaque poll().
//
//  Appel entrant : listen() ouvre un port TCP d'écoute. Une connexion en attente fait
//  sonner le modem (RING, RI assertée pendant la sonnerie) ; ATA décroche, ou S0=n
//  décroche seul à la n-ième sonnerie.
//
//  Échappement « +++ » : avec temps de garde (depuis le 2026-11-12) — silence,
//  trois '+', silence, comptés en trames (S12 appels de poll()). Un « +++ »
//  au milieu d'un transfert binaire reste donc une donnée.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "io/Mfp.hpp"
#include "net/Socket.hpp"

class Scc;

// Port série sur lequel le modem est branché (cf. en-tête).
class ModemPort {
public:
    virtual ~ModemPort() = default;
    virtual void toSt(uint8_t b) = 0;            // octet reçu par l'ordinateur
    virtual int  rxRoom() const = 0;             // place libre dans la file de réception
    virtual int  baud() const = 0;               // débit programmé ; 0 = inconnu
    virtual void setDcd(bool) {}                 // porteuse (&C1) ; sans effet si non câblée
    virtual void setRi(bool) {}                  // sonnerie ; sans effet si non câblée
    virtual int  dtr() const { return -1; }      // DTR relevée par le port, -1 = autre chemin
};
// USART d'un MFP ; `controlLines` = DCD (GPIP1) et RI (GPIP6) câblées (port RS-232 du ST).
std::unique_ptr<ModemPort> makeMfpModemPort(Mfp& mfp, bool controlLines);
// Canal `channel` du SCC ; `ring` reçoit RI (vide = non câblée).
std::unique_ptr<ModemPort> makeSccModemPort(Scc& scc, int channel, std::function<void(bool)> ring);

class HayesModem {
public:
    // `toSt` remplace Mfp::receiveByte comme sortie vers l'ST (tests) ; vide = MFP.
    explicit HayesModem(Mfp& mfp, std::function<void(uint8_t)> toSt = {})
        : HayesModem(makeMfpModemPort(mfp, true), std::move(toSt)) {}
    // Branché sans appel en cours : DCD retombe dès le branchement, pas au premier poll().
    explicit HayesModem(std::unique_ptr<ModemPort> port, std::function<void(uint8_t)> toSt = {})
        : port_(std::move(port)), toSt_(std::move(toSt)) { port_->setDcd(false); }
    ~HayesModem();
    HayesModem(const HayesModem&) = delete;
    HayesModem& operator=(const HayesModem&) = delete;

    void onTx(uint8_t b);       // octet écrit par l'ST dans l'UDR
    void onPortA(uint8_t a);    // lignes du port A du PSG (DTR = bit4, actif bas)
    void onDtr(bool asserted);  // DTR vue par le modem (port A du PSG ou WR5 du SCC)
    void poll();                // une fois par trame : issue du dial + TCP entrant
    // Appels entrants : écoute TCP sur `port` (0 = choisi par le système, relu par
    // listenPort()), sur 127.0.0.1 seulement si `loopbackOnly`. false + `err` en cas d'échec.
    bool listen(int port, bool loopbackOnly, std::string& err);
    int  listenPort() const { return listenPort_; }
    bool ringing() const { return neonet::socketValid(incoming_); }
    bool connected() const { return neonet::socketValid(fd_); }
    bool dialing() const { return dial_ != nullptr; }
    bool dataMode() const { return dataMode_; }
    void hangup(bool notify) { hangUp(notify, Result::NoCarrier); }
    // Liste blanche de domaines (net_allow_domains, syntaxe d'extern/nat/NatAllowlist.h) ;
    // vide = toute destination. Une numérotation hors liste répond NO CARRIER et le dit
    // au journal, sans toucher au réseau. Liste invalide : false, l'appel en cours est
    // raccroché et PLUS AUCUNE numérotation ne sort tant qu'une liste valide ne l'a pas
    // remplacée (une faute de frappe ne doit pas valoir « aucune limite »).
    bool setAllowedDomains(const std::string& text);

    struct DialJob;             // numérotation en vol (partagée avec son fil hôte)

    // Numérotations en vol dans tout le processus, abandonnées comprises : un fil hôte vit
    // jusqu'à l'issue de sa résolution et de sa connexion. Au-delà, ATD répond NO CARRIER.
    static constexpr int kMaxDialThreads = 4;
    // Connexion d'une numérotation (hôte, port, délai en ms, erreur) ; vide = neonet::tcpConnect.
    // Remplacée par les tests pour tenir une numérotation en vol sans dépendre du réseau.
    using Connector = std::function<neonet::SocketHandle(const std::string&, int, int, std::string&)>;
    static void setConnectorForTest(Connector connector);

private:
    std::unique_ptr<ModemPort> port_;
    std::function<void(uint8_t)> toSt_;
    neonet::SocketHandle listen_ = neonet::kInvalidSocket;     // écoute des appels entrants
    neonet::SocketHandle incoming_ = neonet::kInvalidSocket;   // appel qui sonne
    int  listenPort_ = 0;
    int  ringPolls_ = 0;        // trames écoulées depuis le début de la sonnerie
    int  rings_ = 0;            // sonneries déjà émises pour cet appel
    // [B] Cadence de sonnerie nord-américaine : « 2 seconds on, 4 seconds off » (Bellcore, SR-2275, « Notes on the
    // Networks », éd. 3, décembre 1997, § 6.17.3.1.2, p. 6-184, p. PDF 340), dans les bornes de 47 CFR § 68.306 (d)(3).
    // Comptée en trames (poll) comme le temps de garde de « +++ ». Choix de NeoST : un appel qui sonne dix fois sans
    // réponse est rejeté.
    static constexpr int kRingOnPolls = 100, kRingCyclePolls = 300, kMaxRings = 10;
    neonet::SocketHandle fd_ = neonet::kInvalidSocket;
    std::shared_ptr<DialJob> dial_;
    std::string dialLabel_;     // « hôte:port » de la numérotation en vol (journal)
    bool dataMode_ = false;
    bool echo_ = true;
    int  dtrMode_ = 2;          // AT&Dn, &D2 par défaut (cf. dtrDropped)
    bool verbose_ = true;       // ATVn : V1 = codes en toutes lettres, V0 = numériques
    int  quiet_ = 0;            // ATQn : 1 = aucun code, 2 = pas de RING ni de code en réponse
    int  extended_ = 4;         // ATXn : 0 = CONNECT sans débit
    bool answered_ = false;     // appel courant pris par ATA ou S0 (cf. Q2)
    bool offHook_ = false;      // ATH1 : ligne prise sans appel
    std::array<uint8_t, 256> sreg_ = factorySRegs();
    bool dtrOn_ = false;        // dernier DTR vu (vrai = assertée)
    bool dtrKnown_ = false;     // aucun front tant que le premier état n'est pas connu
    int  dtrDropPolls_ = -1;    // trames depuis une chute de DTR pas encore confirmée (S25), -1 = aucune
    int  plusCount_ = 0;
    // Temps de garde de « +++ » : 50 appels de poll() (une trame chacun), soit à 50 Hz la
    // seconde que S12 vaut par défaut ([B] Hayes 44-012, p. PDF 64, 1-53). Le modem part « au silence » : un « +++ » tapé
    // avant toute trame est encadré de silence.
    // S12 compte en 1/50 s : une trame à 50 Hz ([B] Hayes 44-012, p. PDF 47).
    static constexpr int kMaxGuardPolls = 255;
    int  guardPolls() const { return sreg_[12]; }
    uint8_t plusChar_ = '+';         // caractère S2 retenu, à rendre si l'échappement avorte
    int  idlePolls_ = kMaxGuardPolls;   // trames écoulées depuis le dernier octet émis (saturé)
    bool escArmed_ = false;          // trois '+' vus, en attente du silence final
    std::string cmd_;           // ligne AT en cours d'accumulation
    std::vector<std::string> allowed_;   // liste blanche de domaines (vide = OFF)
    bool barred_ = false;                // liste invalide : toute numérotation refusée

    void out(uint8_t b);
    // Codes de résultat, au numéro qu'ils portent sous V0 ([B] Hayes 44-012, p. PDF 40, 1-29).
    enum class Result { Ok = 0, Connect = 1, Ring = 2, NoCarrier = 3, Error = 4 };
    static std::array<uint8_t, 256> factorySRegs();
    void sendResult(Result r, int baud = 0);  // baud > 0 : débit annoncé par CONNECT
    void sendInfo(const std::string& s);      // texte d'information (ATI, Sr?)
    void sendConnect();                       // CONNECT au débit du port
    bool busy() const { return dial_ != nullptr || neonet::socketValid(fd_); }
    void hangUp(bool notify, Result code);    // raccroche ; `code` seulement si un appel existait
    void dtrDropped();                        // effet de &Dn, chute de DTR confirmée
    void execute(const std::string& line);
    void dial(const std::string& target);
    void cancelDial();
    void resetProfile();
    void flushPlus();
    void answer();
    void pollRing();
    void dropIncoming();
};
