// =============================================================================
//  HayesModem.cpp — Modem Hayes émulé (cf. HayesModem.hpp).
//
//  [B] Hayes, « Technical Reference for Hayes Modem Users », réf. 44-012, © 1990, 1993
//  (sha256 18b5ad38…, extern/datasheets) : référence commune à la famille Hayes, pas la
//  fiche d'un modèle précis ; NeoST n'en émule aucun. Cité « Hayes 44-012 », page du PDF
//  puis page imprimée. Il ne donne pas toutes les valeurs d'usine, propres à chaque modem.
//  La recommandation UIT-T V.250 (07/2003) est citée à part, là où elle a été lue ; elle
//  n'est pas dans extern/datasheets.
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
        : scc_(scc), ch_(ch), ring_(std::move(ring)) { scc_.setSyncInput(ch_, true); }   // DSR tenue : &S0, réglage d'usine
    ~SccModemPort() override {
        scc_.setSyncInput(ch_, false);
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

// [B] Hayes 44-012, p. PDF 12 (1-1), 40 (1-29) et 45 (1-34) : le modem rend RING quand la ligne
// sonne, ATA décroche ; S0 est le numéro de la sonnerie à laquelle il décroche seul, 0 = jamais.
void HayesModem::answer() {
    const neonet::SocketHandle fd = incoming_;
    incoming_ = neonet::kInvalidSocket;
    dropIncoming();
    if (neonet::socketValid(fd_)) neonet::sockClose(fd_);
    fd_ = fd;
    dataMode_ = true;
    answered_ = true; offHook_ = false;
    plusCount_ = 0; escArmed_ = false;
    mtrace("answered", "incoming call");
    sendConnect();
    port_->setDcd(true);
}

void HayesModem::pollRing() {
    // Un appel en cours, une numérotation ou une ligne prise par ATH1 laisse le suivant en
    // file d'attente TCP.
    if (!neonet::socketValid(incoming_)) {
        if (busy() || offHook_ || !neonet::socketValid(listen_)) return;
        incoming_ = neonet::sockAcceptPending(listen_);
        if (!neonet::socketValid(incoming_)) return;
        mtrace("incoming call on port", std::to_string(listenPort_));
        ringPolls_ = 0; rings_ = 0;
    }
    if (ringPolls_ == 0) {
        if (rings_ == kMaxRings) { mtrace("incoming call", "not answered"); dropIncoming(); return; }
        ++rings_;
        port_->setRi(true);
        sendResult(Result::Ring);
        if (sreg_[0] > 0 && rings_ >= sreg_[0]) { answer(); return; }
    } else if (ringPolls_ == kRingOnPolls) {
        port_->setRi(false);
    }
    ringPolls_ = (ringPolls_ + 1) % kRingCyclePolls;
}

void HayesModem::out(uint8_t b) {
    if (toSt_) toSt_(b);
    else port_->toSt(b);
}

// [B] Hayes 44-012, p. PDF 39 (1-28), table des formats. Code de résultat : sous V1
// <CR><LF>texte<CR><LF>, sous V0 numéro<CR>. Texte d'information : sous V1
// <CR><LF>texte<CR><LF>, sous V0 texte<CR><LF>.
void HayesModem::sendInfo(const std::string& s) {
    // S3 et S4 sont ces deux caractères, [B] même manuel, p. PDF 45 (1-34).
    if (verbose_) { out(sreg_[3]); out(sreg_[4]); }
    for (char c : s) out(uint8_t(c));
    out(sreg_[3]);
    out(sreg_[4]);
}

void HayesModem::sendResult(Result r, int baud) {
    // [B] Hayes 44-012, p. PDF 24 (1-13) : Q1 coupe tous les codes ; Q2 coupe RING et, en mode
    // réponse, CONNECT et NO CARRIER.
    if (quiet_ == 1) return;
    if (quiet_ == 2 && (r == Result::Ring
                        || (answered_ && (r == Result::Connect || r == Result::NoCarrier)))) return;
    static const char* const kText[] = {"OK", "CONNECT", "RING", "NO CARRIER", "ERROR"};
    std::string text = kText[int(r)];
    int code = int(r);
    // [B] p. PDF 26 (1-15) : X0 rend CONNECT sans débit. P. PDF 40-41 (1-29, 1-30) : sous X1 à
    // X4, CONNECT seul vaut de 0 à 300 bit/s ; un numéro par débit au-delà.
    if (r == Result::Connect && extended_ > 0 && baud > 300) {
        text += " " + std::to_string(baud);
        switch (baud) {
        case 1200:  code = 5;  break;
        case 2400:  code = 10; break;
        case 4800:  code = 11; break;
        case 7200:  code = 24; break;
        case 9600:  code = 12; break;
        case 12000: code = 25; break;
        case 14400: code = 13; break;
        case 19200: code = 14; break;
        case 38400: code = 28; break;
        default:    break;                       // [F] débit sans numéro dans le manuel : 1
        }
    }
    if (verbose_) { sendInfo(text); return; }
    for (char c : std::to_string(code)) out(uint8_t(c));
    out(sreg_[3]);
}

void HayesModem::sendConnect() {
    sendResult(Result::Connect, port_->baud() > 0 ? port_->baud() : 9600);
}

// Valeurs d'usine des registres S. [B] Hayes 44-012, p. PDF 45-47 (1-34 à 1-36), pour S0, S2 à
// S5, S9, S25 et S26 ; les autres viennent du profil donné en exemple p. PDF 44 (1-33), qui
// s'accorde avec ces pages mais varie selon le modèle. S0 et S25 agissent ; les autres se
// relisent sans effet. Un registre absent du manuel se relit à 0.
std::array<uint8_t, 256> HayesModem::factorySRegs() {
    std::array<uint8_t, 256> s{};
    s[2] = 43; s[3] = 13; s[4] = 10; s[5] = 8; s[6] = 2; s[7] = 30; s[8] = 2; s[9] = 6;
    s[10] = 14; s[11] = 70; s[12] = 50; s[25] = 5; s[26] = 1; s[36] = 5; s[38] = 20;
    s[44] = 3; s[46] = 2; s[48] = 7; s[49] = 8; s[50] = 16;
    return s;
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

void HayesModem::hangUp(bool notify, Result code) {
    const bool hadCall = busy();
    cancelDial();
    if (neonet::socketValid(fd_)) {
        neonet::sockClose(fd_);
        fd_ = neonet::kInvalidSocket;
    }
    dataMode_ = false;
    plusCount_ = 0; escArmed_ = false;
    offHook_ = false;
    port_->setDcd(false);                        // porteuse tombée
    if (notify && hadCall) sendResult(code);
    answered_ = false;
}

void HayesModem::resetProfile() {                // ATZ / AT&F : profil d'usine
    hangup(false);
    echo_ = true;
    dtrMode_ = 2;                                // cf. dtrDropped
    verbose_ = true;
    quiet_ = 0;
    extended_ = 4;
    sreg_ = factorySRegs();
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
    if (host.empty() || port <= 0 || port > 65535) { sendResult(Result::Error); return; }
    // Liste blanche (2026-11-12) : refus AVANT toute résolution — un nom hors
    // liste ne part pas au résolveur de l'hôte. Le journal le dit toujours, pas
    // seulement sous NEOST_NET_TRACE ; l'ST lit un NO CARRIER ordinaire, que tous
    // les terminaux et scripts de numérotation connaissent.
    if (barred_ || (!allowed_.empty() && !nat::domainAllowed(allowed_, host))) {
        std::fprintf(stderr, "[WARN] Net: modem dial to %s refused — %s "
                             "allowlist (net_allow_domains)\n", host.c_str(),
                     barred_ ? "invalid domain" : "not in the domain");
        sendResult(Result::NoCarrier);
        return;
    }

    // Un abandon (tout octet émis pendant l'établissement) rend la main au modem mais pas
    // son fil hôte, qui vit jusqu'à l'issue de la résolution et de la connexion. Un
    // programme invité qui enchaîne « ATD… » et un octet en créait des centaines par
    // seconde de temps série, sans plafond.
    if (gDialThreads.load() >= kMaxDialThreads) {
        std::fprintf(stderr, "[WARN] Net: modem dial to %s refused — %d earlier dials still pending\n",
                     host.c_str(), kMaxDialThreads);
        sendResult(Result::NoCarrier);
        return;
    }
    // [B] Hayes 44-012, p. PDF 148 (D-13, § D.4.4) : dès la commande D, le modem décroche.
    // Déduit : la ligne est prise, un appel entrant ne peut plus sonner. L'appelant est rejeté
    // ([B] un central lui rend l'occupation quand la ligne appelée est décrochée : Bellcore SR-2275, éd. 3, 1997, tableau 6-38, p. 6-219, p. PDF 375) ; sans cela RING arrivait dans le flux de l'appel sortant, et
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
        sendResult(Result::NoCarrier);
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
            else sendResult(Result::NoCarrier);
            return;
        case 'O':                                // ATO : retour en ligne
            digits(0);
            // [B] Hayes 44-012, p. PDF 24 (1-13) : modem raccroché et au repos, ERROR ; décroché
            // (ATH1), il tente l'établissement. Déduit : personne au bout, NO CARRIER.
            if (neonet::socketValid(fd_)) { dataMode_ = true; sendResult(Result::Connect); }
            else sendResult(offHook_ ? Result::NoCarrier : Result::Error);
            return;
        case 'H': {
            // [B] Hayes 44-012, p. PDF 17 (1-6) : H0 raccroche, H1 décroche sans établir. H2 n'existe
            // que sur certains Smartmodem 1200 : ERROR. [F] Un appel qui sonne est rejeté, comme par D.
            const int h = digits(0);
            if (h > 1) { sendResult(Result::Error); return; }
            if (h == 0) { hangup(false); break; }
            if (!busy()) { dropIncoming(); offHook_ = true; }
            break;
        }
        case 'Z':
            // [B] Hayes 44-012, p. PDF 26 (1-15) : raccroche, rend le profil, et le reste de la
            // ligne est ignoré. Aucun profil enregistré ici : celui d'usine.
            digits(0);
            resetProfile();
            sendResult(Result::Ok);
            return;
        case 'V': case 'Q': case 'X': {          // [B] Hayes 44-012, p. PDF 24 à 26 (1-13 à 1-15)
            const int n = digits(0);
            if (n > (c == 'V' ? 1 : c == 'Q' ? 2 : 4)) { sendResult(Result::Error); return; }
            if (c == 'V') verbose_ = n != 0;
            else if (c == 'Q') quiet_ = n;
            else extended_ = n;
            break;
        }
        case 'E': {                              // [B] UIT-T V.250 (07/2003), § 6.2.4
            const int e = digits(0);
            if (e > 1) { sendResult(Result::Error); return; }
            echo_ = e != 0;
            break;
        }
        case 'I':                                // ATI : identification
            digits(0);
            sendInfo("NeoST virtual Hayes modem (TCP bridge)");
            break;
        case 'S': {                              // Sn=v / Sn? (cf. factorySRegs)
            const int reg = digits(0);
            if (i < body.size() && body[i] == '=') {
                ++i;
                const int v = digits(0);
                // [B] Hayes 44-012, p. PDF 45 (1-34) : S3 et S4 de 0 à 127, S5 de 0 à 32 ou 127.
                if (v > 255 || ((reg == 3 || reg == 4) && v > 127) || (reg == 5 && v > 32 && v != 127)) {
                    sendResult(Result::Error);
                    return;
                }
                if (reg < int(sreg_.size())) sreg_[std::size_t(reg)] = uint8_t(v);
            } else if (i < body.size() && body[i] == '?') {
                ++i;
                char buf[8];
                std::snprintf(buf, sizeof buf, "%03d", reg < int(sreg_.size()) ? sreg_[std::size_t(reg)] : 0);
                sendInfo(buf);
            }
            break;
        }
        case '&': {                              // &Dn, &F ; le reste est toléré
            skipSpaces();
            if (i >= body.size()) { sendResult(Result::Error); return; }
            const char e = char(std::toupper(uint8_t(body[i++])));
            const int n = digits(-1);
            if (e == 'F') { resetProfile(); break; }
            if (e == 'D') {
                const int mode = n < 0 ? 0 : n;
                if (mode > 3) { sendResult(Result::Error); return; }
                dtrMode_ = mode;
            }
            break;
        }
        default:
            // M, L, B, C… : tolérés, argument numérique compris. Commandes
            // étendues (+FCLASS=0, \N3, %C…) : tolérées jusqu'au « ; » suivant, comme
            // l'ancienne réponse OK à toute ligne inconnue.
            if (std::isalpha(uint8_t(c))) { digits(0); break; }
            while (i < body.size() && body[i] != ';') ++i;
            if (i < body.size()) ++i;
            break;
        }
    }
    sendResult(Result::Ok);
}

void HayesModem::onPortA(uint8_t a) {
    onDtr((a & 0x10) == 0);                      // bit4 = 0 → DTR assertée (actif bas)
}

void HayesModem::onDtr(bool dtr) {
    const bool fell = dtrKnown_ && dtrOn_ && !dtr;
    dtrOn_ = dtr;
    dtrKnown_ = true;
    if (dtr) dtrDropPolls_ = -1;                 // revenue avant S25 : chute ignorée
    if (!fell) return;
    // [B] Hayes 44-012, p. PDF 29 (1-18) : &D1 et &D2 n'agissent qu'en ligne ou pendant
    // l'établissement, et si DTR reste basse plus longtemps que S25 ; &D3 agit
    // « immediately […] regardless of state ». P. PDF 47 (1-36) : S25 en 1/100 s.
    if (dtrMode_ == 3 || (busy() && sreg_[25] == 0)) dtrDropped();
    else if (busy()) dtrDropPolls_ = 0;          // poll() conclut
}

void HayesModem::dtrDropped() {
    dtrDropPolls_ = -1;
    // [B] Hayes 44-012, p. PDF 29 (1-18), table de &D sous &Q0 : sur un front DTR active →
    // inactive, &D0 ignore, &D1 repasse en mode commande en gardant l'appel (OK), &D2
    // raccroche et repasse en mode commande (OK), &D3 réinitialise le modem (aucun code).
    // Le OK de &D2 est propre à cet événement (effets H et S de la table) : il l'emporte sur la p. PDF 40 (1-29),
    // qui donne NO CARRIER pour un raccroché en général.
    // Défaut &D2, choix de NeoST (2026-12-27) : un BBS ou un terminal qui raccroche par DTR marche sans rien régler.
    // [B] Hayes livre &D0 (p. PDF 120, B-9 : « Modem ignores changes in DTR status (factory setting) » ; profil de &V,
    // p. PDF 37, 1-26), mais les profils varient d'un modem à l'autre (même page). Seul un FRONT agit : un
    // logiciel qui ne touche jamais à DTR (le TOS la laisse au repos) garde un modem utilisable.
    // Le reset du ST remet le port A du PSG au repos ($FF) : DTR retombe comme sur le
    // fer, et un appel en cours est raccroché sous &D2.
    mtrace("DTR dropped, &D", std::to_string(dtrMode_));
    switch (dtrMode_) {
    case 1:
        if (dataMode_) {
            dataMode_ = false; plusCount_ = 0; escArmed_ = false;
            sendResult(Result::Ok);
        }
        break;
    case 2:
        hangUp(true, Result::Ok);
        cmd_.clear();
        break;
    case 3:
        resetProfile();
        cmd_.clear();
        break;
    default:
        break;
    }
}

void HayesModem::onTx(uint8_t b) {
    if (dial_) {
        // [B] Hayes 44-012, p. PDF 148 (D-13) : tout caractère reçu pendant l'établissement
        // abandonne l'appel, en général avec NO CARRIER ; p. PDF 101 (A-6) : OK pendant la
        // composition des chiffres, NO CARRIER ensuite. Une connexion TCP n'a pas de
        // composition : NO CARRIER toujours. Choix de NeoST : le LF qui suit le CR de la ligne
        // ATD (terminaux en CRLF) et NUL sont ignorés, sans quoi « ATDT…\r\n »
        // s'annulerait lui-même. ATH ou « +++ » annulent donc par leur premier octet.
        if (b == sreg_[4] || b == 0) return;
        cancelDial();
        cmd_.clear();
        sendResult(Result::NoCarrier);
        return;
    }
    if (dataMode_) {
        // Échappement « +++ » AVEC temps de garde (2026-11-12). [B] Hayes 44-012,
        // p. PDF 64 (1-53) et 47 (1-36, registre S12) : une seconde de silence par défaut,
        // trois '+' espacés de moins que ce délai, une seconde de silence, puis OK. Brevet
        // US 4 549 302, cité par le manuel, non relu. poll() conclut.
        // Sans garde, tout « +++ » d'un transfert binaire (ZMODEM, archive, image)
        // basculait en mode commande, avalait les trois octets et répondait « OK » au
        // milieu du flux. Le temps se compte en appels de poll() (une trame émulée,
        // déterministe) : 1 s à 50 Hz, ~0,83 s à 60 Hz, ~0,7 s en haute résolution.
        // [B] Même manuel, p. PDF 45 et 47 : S2 est le caractère d'échappement, au-delà de 127 il n'y en a plus ;
        // S12 est le délai en 1/50 s, et 0 le supprime (« timing is not a factor »).
        const bool timed = sreg_[12] != 0;
        const bool quiet = idlePolls_ >= guardPolls();
        idlePolls_ = 0;
        if (escArmed_) flushPlus();              // silence final rompu : c'étaient des données
        if (sreg_[2] <= 127 && b == sreg_[2]) {
            if (plusCount_ > 0 && timed && quiet) flushPlus();   // trop espacés : données, on repart
            if (plusCount_ > 0 || quiet) {
                plusChar_ = b;
                if (++plusCount_ < 3) return;
                if (timed) { escArmed_ = true; return; }   // reste à voir le silence final
                dataMode_ = false; plusCount_ = 0;         // S12 = 0 : aucun silence attendu
                sendResult(Result::Ok);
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
    if (b == sreg_[3]) {
        std::string line = cmd_;
        cmd_.clear();
        // Le préfixe AT/at est requis ; tout le reste est ignoré en silence.
        if (line.size() >= 2 && std::toupper(uint8_t(line[0])) == 'A'
            && std::toupper(uint8_t(line[1])) == 'T') {
            // [B] UIT-T V.250 (07/2003), § 5.5 : ERROR à la terminaison si la
            // ligne a débordé. Exécuter le préfixe tronqué modifiait le profil.
            if (line.size() > maxLine) sendResult(Result::Error);
            else execute(line);
        }
        return;
    }
    if (cmd_.size() > maxLine) return;           // un octet de trop mémorise le débordement
    if (b == sreg_[5] || b == 127) {             // S5 ; DEL toléré
        if (!cmd_.empty()) cmd_.pop_back();
        return;
    }
    if (b >= 0x20) cmd_ += char(b);
}

// '+' retenus (début d'échappement avorté) : c'étaient des données.
void HayesModem::flushPlus() {
    for (int i = 0; i < plusCount_; ++i) {
        if (neonet::socketValid(fd_)) neonet::sockSend(fd_, &plusChar_, 1);
    }
    plusCount_ = 0; escArmed_ = false;
}

void HayesModem::poll() {
    // DTR relevée par le port (canal du SCC) : un front par trame au plus.
    if (const int d = port_->dtr(); d >= 0) onDtr(d != 0);
    // Chute de DTR en attente de S25, comptée en trames comme le temps de garde : à 50 Hz une
    // trame vaut deux unités. La trame entamée au moment de la chute ne compte pas.
    if (!busy()) dtrDropPolls_ = -1;
    if (dtrDropPolls_ >= 0 && ++dtrDropPolls_ > (sreg_[25] + 1) / 2) dtrDropped();
    // Temps de garde de « +++ » (cf. onTx) : une trame de plus sans octet émis.
    if (idlePolls_ < kMaxGuardPolls) ++idlePolls_;
    if (dataMode_ && plusCount_ > 0 && sreg_[12] != 0 && idlePolls_ >= guardPolls()) {
        if (escArmed_) {                         // « +++ » encadré de silence : échappement
            dataMode_ = false;
            plusCount_ = 0; escArmed_ = false;
            sendResult(Result::Ok);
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
                sendResult(Result::NoCarrier);
            } else {
                // Une nouvelle numérotation après +++ remplace la porteuse courante.
                if (neonet::socketValid(fd_)) neonet::sockClose(fd_);
                fd_ = fd;
                dataMode_ = true;
                answered_ = false; offHook_ = false;
                plusCount_ = 0; escArmed_ = false;
                mtrace("connected to", dialLabel_);
                sendConnect();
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
