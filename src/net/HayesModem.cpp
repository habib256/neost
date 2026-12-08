// =============================================================================
//  HayesModem.cpp — Modem Hayes émulé (cf. HayesModem.hpp).
//
//  Les comportements Hayes ci-dessous (AT&Dn, abandon de la numérotation) sont
//  ceux du jeu de commandes Hayes tel que le reprennent les modems compatibles et
//  la recommandation ITU-T V.250 ; aucun de ces textes n'est dans
//  extern/datasheets, d'où le grade [E] des commentaires. Tranché par : le manuel
//  d'un modem Hayes (Smartmodem 2400, Accura) ou V.250, rouvert à la section.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "net/HayesModem.hpp"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <system_error>
#include <thread>

#include "io/Scc.hpp"
#include "net/Socket.hpp"
#include "NatAllowlist.h"   // nat::domainAllowed (extern/nat, même règle que le NAT)

namespace {
std::atomic<int> gDialThreads{0};                // fils de numérotation encore en vie
HayesModem::Connector gConnector;                // lu et posé sur le fil d'émulation

void mtrace(const char* what, const std::string& detail) {
    static const bool on = std::getenv("NEOST_NET_TRACE") != nullptr;
    if (on) std::fprintf(stderr, "[modem] %s %s\n", what, detail.c_str());
}

// USART d'un MFP. [D] Hatari rs232.c / mfp.c @ f0736b24 (cf. Mfp.hpp) : CTS, DCD, RI sur
// GPIP2, 1 et 6, actives bas ; Serial 1 du TT n'en câble aucune (main_headless.cpp,
// § III.4 du manuel matériel).
class MfpModemPort final : public ModemPort {
public:
    MfpModemPort(Mfp& mfp, bool lines) : mfp_(mfp), lines_(lines) {}
    void toSt(uint8_t b) override { mfp_.receiveByte(b); }
    // File hôte du MFP : 4 096 octets (Mfp::kHostRxMax) ; la marge garde la place des
    // réponses du modem (NO CARRIER) derrière un flux entrant.
    int  rxRoom() const override { return std::max(0, 3500 - int(mfp_.hostRxPending())); }
    int  baud() const override { return mfp_.serialBaud(); }
    void setDcd(bool on) override { if (lines_) mfp_.setRs232Dcd(on); }
    void setRi(bool on) override { if (lines_) mfp_.setRs232Ri(on); }
private:
    Mfp& mfp_;
    bool lines_;
};

// Canal du SCC. File hôte de 256 octets (Scc::receiveByte) ; DCD par Scc::setDcdInput ;
// DTR relevée dans WR5. Débrancher le modem rend au connecteur son repos (DCD présente,
// pas de sonnerie : cf. Scc::getDCD).
class SccModemPort final : public ModemPort {
public:
    SccModemPort(Scc& scc, int ch, std::function<void(bool)> ring)
        : scc_(scc), ch_(ch), ring_(std::move(ring)) {}
    ~SccModemPort() override {
        scc_.setDcdInput(ch_, true);
        if (ring_) ring_(false);
    }
    void toSt(uint8_t b) override { scc_.receiveByte(ch_, b); }
    int  rxRoom() const override { return std::max(0, scc_.hostRxRoom(ch_) - 16); }
    int  baud() const override { return scc_.asyncBaud(ch_); }
    void setDcd(bool on) override { scc_.setDcdInput(ch_, on); }
    void setRi(bool on) override { if (ring_) ring_(on); }
    int  dtr() const override { return scc_.dtrAsserted(ch_) ? 1 : 0; }
private:
    Scc& scc_;
    int ch_;
    std::function<void(bool)> ring_;
};
} // namespace

std::unique_ptr<ModemPort> makeMfpModemPort(Mfp& mfp, bool controlLines) {
    return std::make_unique<MfpModemPort>(mfp, controlLines);
}
std::unique_ptr<ModemPort> makeSccModemPort(Scc& scc, int channel, std::function<void(bool)> ring) {
    return std::make_unique<SccModemPort>(scc, channel, std::move(ring));
}

// Numérotation en vol. Le fil hôte détient sa propre référence : s'il finit après
// un abandon (ou après la destruction du modem), il ferme lui-même son socket.
struct HayesModem::DialJob {
    std::mutex m;
    bool done = false;
    bool cancelled = false;
    neonet::SocketHandle fd = neonet::kInvalidSocket;
    std::string err;
};

HayesModem::~HayesModem() {
    cancelDial();
    if (neonet::socketValid(fd_)) neonet::sockClose(fd_);
    dropIncoming();
    neonet::sockClose(listen_);
}

bool HayesModem::listen(int port, bool loopbackOnly, std::string& err) {
    dropIncoming();
    neonet::sockClose(listen_);
    listen_ = neonet::tcpListen(port, loopbackOnly, listenPort_, err);
    return neonet::socketValid(listen_);
}

void HayesModem::dropIncoming() {
    if (neonet::socketValid(incoming_)) {
        neonet::sockClose(incoming_);
        incoming_ = neonet::kInvalidSocket;
    }
    if (port_ && (rings_ || ringPolls_)) port_->setRi(false);
    ringPolls_ = rings_ = 0;
}

// [E] Jeu de commandes Hayes (commande A, registre S0 ; V.250 non relue ici) : la ligne sonne,
// le modem rend RING à chaque sonnerie, ATA décroche ; S0 ≠ 0 décroche à la S0-ième.
void HayesModem::answer() {
    const neonet::SocketHandle fd = incoming_;
    incoming_ = neonet::kInvalidSocket;
    dropIncoming();
    if (neonet::socketValid(fd_)) neonet::sockClose(fd_);
    fd_ = fd;
    dataMode_ = true;
    plusCount_ = 0; escArmed_ = false;
    mtrace("answered", "incoming call");
    const int baud = port_->baud() > 0 ? port_->baud() : 9600;
    sendStr("CONNECT " + std::to_string(baud));
    port_->setDcd(true);
}

void HayesModem::pollRing() {
    // Un appel en cours, ou une numérotation, laisse le suivant en file d'attente TCP.
    if (!neonet::socketValid(incoming_)) {
        if (neonet::socketValid(fd_) || dial_ || !neonet::socketValid(listen_)) return;
        incoming_ = neonet::sockAcceptPending(listen_);
        if (!neonet::socketValid(incoming_)) return;
        mtrace("incoming call on port", std::to_string(listenPort_));
        ringPolls_ = 0; rings_ = 0;
    }
    if (ringPolls_ == 0) {
        if (rings_ == kMaxRings) { mtrace("incoming call", "not answered"); dropIncoming(); return; }
        ++rings_;
        port_->setRi(true);
        sendStr("RING");
        if (s0_ > 0 && rings_ >= s0_) { answer(); return; }
    } else if (ringPolls_ == kRingOnPolls) {
        port_->setRi(false);
    }
    ringPolls_ = (ringPolls_ + 1) % kRingCyclePolls;
}

void HayesModem::out(uint8_t b) {
    if (toSt_) toSt_(b);
    else port_->toSt(b);
}

void HayesModem::sendStr(const std::string& s) {
    for (char c : s) out(uint8_t(c));
    out('\r');
    out('\n');
}

void HayesModem::cancelDial() {
    if (!dial_) return;
    {
        std::lock_guard<std::mutex> lk(dial_->m);
        dial_->cancelled = true;
        // Issue déjà rendue mais pas encore relevée par poll() : le socket est à nous.
        if (dial_->done && neonet::socketValid(dial_->fd)) {
            neonet::sockClose(dial_->fd);
            dial_->fd = neonet::kInvalidSocket;
        }
    }
    mtrace("dial cancelled:", dialLabel_);
    dial_.reset();
}

void HayesModem::hangup(bool notify) {
    const bool hadCall = dial_ != nullptr || neonet::socketValid(fd_);
    cancelDial();
    if (neonet::socketValid(fd_)) {
        neonet::sockClose(fd_);
        fd_ = neonet::kInvalidSocket;
    }
    dataMode_ = false;
    plusCount_ = 0; escArmed_ = false;
    port_->setDcd(false);                        // porteuse tombée
    if (notify && hadCall) sendStr("NO CARRIER");
}

void HayesModem::resetProfile() {                // ATZ / AT&F : profil d'usine
    hangup(false);
    echo_ = true;
    dtrMode_ = 2;
    s0_ = 0;
}

bool HayesModem::setAllowedDomains(const std::string& text) {
    barred_ = !nat::parseAllowedDomains(text, allowed_);
    if (barred_) hangup(true);
    return !barred_;
}

void HayesModem::setConnectorForTest(Connector connector) { gConnector = std::move(connector); }

void HayesModem::dial(const std::string& target) {
    // ATD[T|P] hôte:port — la partie numérotation tolère espaces et virgules.
    std::string t;
    for (char c : target)
        if (!std::isspace(uint8_t(c)) && c != ',') t += c;
    if (!t.empty() && (t[0] == 'T' || t[0] == 't' || t[0] == 'P' || t[0] == 'p'))
        t.erase(0, 1);
    const auto colon = t.rfind(':');
    const std::string host = colon == std::string::npos ? t : t.substr(0, colon);
    // Port : chiffres seuls, borné AVANT conversion. std::atoi ne détecte pas le
    // débordement : « ATDhost:4294967319 » composait le port 23 (fuzz du 2026-11-16).
    int port = 23;
    if (colon != std::string::npos) {
        const std::string p = t.substr(colon + 1);
        port = !p.empty() && p.size() <= 5
               && p.find_first_not_of("0123456789") == std::string::npos ? std::stoi(p) : 0;
    }
    if (host.empty() || port <= 0 || port > 65535) { sendStr("ERROR"); return; }
    // Liste blanche (2026-11-12) : refus AVANT toute résolution — un nom hors
    // liste ne part pas au résolveur de l'hôte. Le journal le dit toujours, pas
    // seulement sous NEOST_NET_TRACE ; l'ST lit un NO CARRIER ordinaire, que tous
    // les terminaux et scripts de numérotation connaissent.
    if (barred_ || (!allowed_.empty() && !nat::domainAllowed(allowed_, host))) {
        std::fprintf(stderr, "[WARN] Net: modem dial to %s refused — %s "
                             "allowlist (net_allow_domains)\n", host.c_str(),
                     barred_ ? "invalid domain" : "not in the domain");
        sendStr("NO CARRIER");
        return;
    }

    // Un abandon (tout octet émis pendant l'établissement) rend la main au modem mais pas
    // son fil hôte, qui vit jusqu'à l'issue de la résolution et de la connexion. Un
    // programme invité qui enchaîne « ATD… » et un octet en créait des centaines par
    // seconde de temps série, sans plafond.
    if (gDialThreads.load() >= kMaxDialThreads) {
        std::fprintf(stderr, "[WARN] Net: modem dial to %s refused — %d earlier dials still pending\n",
                     host.c_str(), kMaxDialThreads);
        sendStr("NO CARRIER");
        return;
    }
    // [E] Usage Hayes : numéroter prend la ligne, un appel entrant ne peut plus sonner.
    // L'appelant est rejeté ; sans cela RING arrivait dans le flux de l'appel sortant, et
    // sous ATS0 la sonnerie suivante décrochait en fermant l'appel établi.
    dropIncoming();

    // La résolution DNS et la connexion (jusqu'à 5 s) tournent hors du fil
    // d'émulation : elles le gelaient, GUI compris. L'issue est relevée par poll().
    auto job = std::make_shared<DialJob>();
    const Connector connect = gConnector ? gConnector : Connector(neonet::tcpConnect);
    ++gDialThreads;
    try {
        std::thread([job, host, port, connect] {
            std::string err;
            const neonet::SocketHandle fd = connect(host, port, 5000, err);
            {
                std::lock_guard<std::mutex> lk(job->m);
                if (job->cancelled) {
                    neonet::sockClose(fd);
                } else {
                    job->fd = fd;
                    job->err = err;
                    job->done = true;
                }
            }
            --gDialThreads;
        }).detach();
    } catch (const std::system_error&) {
        --gDialThreads;
        mtrace("dial failed:", "cannot start the dial thread");
        sendStr("NO CARRIER");
        return;
    }
    dial_ = std::move(job);
    dialLabel_ = host + ":" + std::to_string(port);
    plusCount_ = 0; escArmed_ = false;
    mtrace("dialing", dialLabel_);
}

void HayesModem::execute(const std::string& line) {
    // Ligne « AT… » (préfixe vérifié par l'appelant) : plusieurs commandes peuvent
    // s'enchaîner (« AT&FE0&D2 », chaînes d'initialisation des terminaux) ; D, A et O
    // terminent la ligne. Une seule réponse finale, OK ou ERROR.
    const std::string body = line.substr(2);
    mtrace("AT", body);
    std::size_t i = 0;
    // [B] UIT-T V.250 (07/2003), § 5.2.1 et 5.3.1 : les espaces sont libres
    // dans les commandes de syntaxe de base, y compris avant leur paramètre.
    auto skipSpaces = [&] {
        while (i < body.size() && body[i] == ' ') ++i;
    };
    auto digits = [&](int def) {
        skipSpaces();
        if (i >= body.size() || !std::isdigit(uint8_t(body[i]))) return def;
        int v = 0;
        while (i < body.size() && std::isdigit(uint8_t(body[i]))) {
            if (v < 100000) v = v * 10 + (body[i] - '0');
            ++i;
            skipSpaces();
        }
        return v;
    };
    while (i < body.size()) {
        const char c = char(std::toupper(uint8_t(body[i++])));
        switch (c) {
        case ' ':
            break;
        case 'D':                                // ATD… : numérotation, fin de ligne
            dial(body.substr(i));
            return;
        case 'A':                                // ATA : décroche l'appel qui sonne
            if (neonet::socketValid(incoming_)) answer();
            else sendStr("NO CARRIER");
            return;
        case 'O':                                // ATO : retour en ligne
            digits(0);
            if (neonet::socketValid(fd_)) { dataMode_ = true; sendStr("CONNECT"); }
            else sendStr("NO CARRIER");
            return;
        case 'H':                                // ATH : raccrocher
            digits(0);
            hangup(false);
            break;
        case 'Z':                                // ATZ : profil d'usine
            digits(0);
            resetProfile();
            break;
        case 'E': {                              // [B] UIT-T V.250 (07/2003), § 6.2.4
            const int e = digits(0);
            if (e > 1) { sendStr("ERROR"); return; }
            echo_ = e != 0;
            break;
        }
        case 'I':                                // ATI : identification
            digits(0);
            sendStr("NeoST virtual Hayes modem (TCP bridge)");
            break;
        case 'S': {                              // Sn=v / Sn? : S0 tenu, les autres tolérés
            const int reg = digits(0);
            if (i < body.size() && body[i] == '=') {
                ++i;
                const int v = digits(0);
                if (reg == 0) {
                    if (v > 255) { sendStr("ERROR"); return; }
                    s0_ = v;
                }
            } else if (i < body.size() && body[i] == '?') {
                ++i;
                char buf[8];
                std::snprintf(buf, sizeof buf, "%03d", reg == 0 ? s0_ : 0);
                sendStr(buf);
            }
            break;
        }
        case '&': {                              // &Dn, &F ; le reste est toléré
            skipSpaces();
            if (i >= body.size()) { sendStr("ERROR"); return; }
            const char e = char(std::toupper(uint8_t(body[i++])));
            const int n = digits(-1);
            if (e == 'F') { resetProfile(); break; }
            if (e == 'D') {
                const int mode = n < 0 ? 0 : n;
                if (mode > 3) { sendStr("ERROR"); return; }
                dtrMode_ = mode;
            }
            break;
        }
        default:
            // V, X, Q, M, L, B, C… : tolérés, argument numérique compris. Commandes
            // étendues (+FCLASS=0, \N3, %C…) : tolérées jusqu'au « ; » suivant, comme
            // l'ancienne réponse OK à toute ligne inconnue.
            if (std::isalpha(uint8_t(c))) { digits(0); break; }
            while (i < body.size() && body[i] != ';') ++i;
            if (i < body.size()) ++i;
            break;
        }
    }
    sendStr("OK");
}

void HayesModem::onPortA(uint8_t a) {
    onDtr((a & 0x10) == 0);                      // bit4 = 0 → DTR assertée (actif bas)
}

void HayesModem::onDtr(bool dtr) {
    const bool fell = dtrKnown_ && dtrOn_ && !dtr;
    dtrOn_ = dtr;
    dtrKnown_ = true;
    if (!fell) return;
    // [E] Jeu de commandes Hayes, AT&D (cf. en-tête) : sur un front DTR active → inactive,
    // &D0 ignore, &D1 repasse en mode commande en gardant l'appel, &D2 raccroche et
    // repasse en mode commande, &D3 réinitialise le modem. [F] Défaut &D2 (celui des
    // modems compatibles courants, pas forcément du Smartmodem d'origine) et résultat
    // NO CARRIER émis quand un appel tombe. Seul un FRONT agit : un logiciel qui ne
    // touche jamais à DTR (le TOS la laisse au repos) garde un modem utilisable.
    // Le reset du ST remet le port A du PSG au repos ($FF) : DTR retombe comme sur le
    // fer, et un appel en cours est raccroché sous &D2.
    mtrace("DTR dropped, &D", std::to_string(dtrMode_));
    switch (dtrMode_) {
    case 1:
        if (dataMode_) { dataMode_ = false; plusCount_ = 0; escArmed_ = false; sendStr("OK"); }
        break;
    case 2:
        hangup(true);
        cmd_.clear();
        break;
    case 3: {
        const bool hadCall = dial_ != nullptr || neonet::socketValid(fd_);
        resetProfile();
        cmd_.clear();
        if (hadCall) sendStr("NO CARRIER");
        break;
    }
    default:
        break;
    }
}

void HayesModem::onTx(uint8_t b) {
    if (dial_) {
        // [E] V.250, commande D : tout caractère reçu pendant l'établissement abandonne
        // l'appel (NO CARRIER) et n'est pas interprété. Le LF qui suit le CR de la ligne
        // ATD (terminaux en CRLF) et NUL sont ignorés, sans quoi « ATDT…\r\n »
        // s'annulerait lui-même. ATH ou « +++ » annulent donc par leur premier octet.
        if (b == '\n' || b == 0) return;
        cancelDial();
        cmd_.clear();
        sendStr("NO CARRIER");
        return;
    }
    if (dataMode_) {
        // Échappement « +++ » AVEC temps de garde (2026-11-12). [E] Usage Hayes (brevet
        // US 4 549 302, Heatherington, non relu ici ; registre S12 = 50 × 1/50 s) : une
        // seconde de silence, trois '+' rapprochés, une seconde de silence — poll() conclut.
        // Sans garde, tout « +++ » d'un transfert binaire (ZMODEM, archive, image)
        // basculait en mode commande, avalait les trois octets et répondait « OK » au
        // milieu du flux. Le temps se compte en appels de poll() (une trame émulée,
        // déterministe) : 1 s à 50 Hz, ~0,83 s à 60 Hz, ~0,7 s en haute résolution.
        const bool quiet = idlePolls_ >= kGuardPolls;
        idlePolls_ = 0;
        if (escArmed_) flushPlus();              // silence final rompu : c'étaient des données
        if (b == '+') {
            if (plusCount_ > 0 && quiet) flushPlus();   // '+' trop espacés : données, on repart
            if (plusCount_ > 0 || quiet) {
                if (++plusCount_ == 3) escArmed_ = true;   // reste à voir le silence final
                return;
            }
        } else if (plusCount_ > 0) {
            flushPlus();                         // les '+' retenus étaient des données
        }
        if (neonet::socketValid(fd_) && neonet::sockSend(fd_, &b, 1) < 0)
            hangup(true);                        // connexion morte
        return;
    }

    // Mode commande : écho + accumulation jusqu'au CR.
    constexpr std::size_t maxLine = 200;         // préfixe AT compris
    if (echo_) out(b);
    if (b == '\r') {
        std::string line = cmd_;
        cmd_.clear();
        // Le préfixe AT/at est requis ; tout le reste est ignoré en silence.
        if (line.size() >= 2 && std::toupper(uint8_t(line[0])) == 'A'
            && std::toupper(uint8_t(line[1])) == 'T') {
            // [B] UIT-T V.250 (07/2003), § 5.5 : ERROR à la terminaison si la
            // ligne a débordé. Exécuter le préfixe tronqué modifiait le profil.
            if (line.size() > maxLine) sendStr("ERROR");
            else execute(line);
        }
        return;
    }
    if (cmd_.size() > maxLine) return;           // un octet de trop mémorise le débordement
    if (b == 8 || b == 127) {                    // backspace
        if (!cmd_.empty()) cmd_.pop_back();
        return;
    }
    if (b >= 0x20) cmd_ += char(b);
}

// '+' retenus (début d'échappement avorté) : c'étaient des données.
void HayesModem::flushPlus() {
    for (int i = 0; i < plusCount_; ++i) {
        const uint8_t plus = '+';
        if (neonet::socketValid(fd_)) neonet::sockSend(fd_, &plus, 1);
    }
    plusCount_ = 0; escArmed_ = false;
}

void HayesModem::poll() {
    // DTR relevée par le port (canal du SCC) : un front par trame au plus.
    if (const int d = port_->dtr(); d >= 0) onDtr(d != 0);
    // Temps de garde de « +++ » (cf. onTx) : une trame de plus sans octet émis.
    if (idlePolls_ < kGuardPolls) ++idlePolls_;
    if (dataMode_ && plusCount_ > 0 && idlePolls_ >= kGuardPolls) {
        if (escArmed_) {                         // « +++ » encadré de silence : échappement
            dataMode_ = false;
            plusCount_ = 0; escArmed_ = false;
            sendStr("OK");
        } else {
            flushPlus();                         // un ou deux '+' isolés : données
        }
    }
    // Issue d'une numérotation : relevée ici, à la trame, jamais sur le fil hôte.
    if (dial_) {
        neonet::SocketHandle fd = neonet::kInvalidSocket;
        std::string err;
        bool done = false;
        {
            std::lock_guard<std::mutex> lk(dial_->m);
            if (dial_->done) {
                done = true;
                fd = dial_->fd;
                err = dial_->err;
                dial_->fd = neonet::kInvalidSocket;
            }
        }
        if (done) {
            dial_.reset();
            if (!neonet::socketValid(fd)) {
                // L'appel courant (mis en attente par « +++ ») est conservé.
                mtrace("dial failed:", err);
                sendStr("NO CARRIER");
            } else {
                // Une nouvelle numérotation après +++ remplace la porteuse courante.
                if (neonet::socketValid(fd_)) neonet::sockClose(fd_);
                fd_ = fd;
                dataMode_ = true;
                plusCount_ = 0; escArmed_ = false;
                mtrace("connected to", dialLabel_);
                const int baud = port_->baud() > 0 ? port_->baud() : 9600;
                sendStr("CONNECT " + std::to_string(baud));
            }
        }
    }
    // DCD suit la porteuse (&C1) EN PERMANENCE : le reset du MFP et le branchement d'un
    // adaptateur de port la remettaient « présente » sans connexion, alors qu'elle
    // retombait après ATH — deux états de repos différents selon l'historique.
    port_->setDcd(neonet::socketValid(fd_));
    pollRing();
    if (!neonet::socketValid(fd_)) return;
    // Mode commande (après « +++ ») : un modem retient les données distantes. Les lire
    // les mêlait à l'écho et aux réponses OK/CONNECT des commandes AT ; elles restent
    // dans le socket jusqu'à ATO.
    if (!dataMode_) return;
    // La livraison à l'ordinateur reste cadencée au débit série par la puce.
    // Pompe le TCP entrant tant que la file du port a de la place, sans jamais lire
    // plus qu'elle ne peut prendre : la file du SCC ne tient que 256 octets.
    while (port_->rxRoom() > 0 && neonet::sockHasData(fd_)) {
        uint8_t tmp[512];
        const int want = std::min(int(sizeof tmp), port_->rxRoom());
        const int rc = neonet::sockRecv(fd_, tmp, want, 0);
        if (rc <= 0) {                           // fermé ou erreur
            hangup(true);
            return;
        }
        for (int i = 0; i < rc; ++i) out(tmp[i]);
    }
}
