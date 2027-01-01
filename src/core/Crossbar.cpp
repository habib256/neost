// =============================================================================
//  Crossbar.cpp — cf. Crossbar.hpp.
//
//  Copyright (c) 2026 VERHILLE Arnaud — projet NeoST (GPL v3 ou ultérieure).
//  Contient des parties adaptées de Hatari src/falcon/crossbar.c (« Falcon Crossbar
//  (Matrice) emulation », Hatari contributors), distribué sous GNU GPL version 2 ou,
//  au choix, toute version ultérieure : la logique du handshake DMA ↔ DSP, le décalage
//  de deux bits du DMA vers le DSP à 32 MHz, les tables de gain et d'atténuation et les
//  règles de mutisme. Les écarts avec Hatari sont signalés là où ils se trouvent.
//
//  Références, et leur grade :
//   [B] Atari Falcon030 Toolkit Developer Documentation v1.1 (1993-02-01), archive.org
//       « rear_atarifalcon030toolkitdeveloperdocumentationv1.1_19930201 » (sha1 préfixe
//       b0b275b134a0), couche texte : « Hardware.n » (guide matériel) et « Sound.n »
//       (XBIOS son).
//   [B] Atari Falcon030 Service Guide C303062-001 (1er oct. 1992), archive.org
//       « Atari_Falcon030_Service_Guide_P_C303062-001_Oct_1_1992 » (sha1 préfixe
//       3ae0fbbd4aa8) : « SG § n ».
//   [B] Schéma Falcon030 rév. A (Atari Microsystems Dallas), archive.org
//       « Atari_Falcon030_Schematic_Rev_A_undated » (sha256 4b376495…), lu sur image.
//   [B] Atari, « SDMA.TXT » (techpubs, PGSTREAM/TEXT, SHA-256 5572072f…), spécification du SDMA,
//       lignes numérotées par `tr -d '\r' < SDMA.TXT | nl` (sans lignes vides).
//   [B] Crystal, CS4216, fiche DS83F2 (Audio Databook 1994, SHA-256 59e163fa…) : « CS4216 p. n »,
//       pages imprimées ; p. 4-77 = p. PDF 341.
//   [C] EmuTOS bios/dmasound.c @ 05285e51 (reproduit les écritures de TOS 4.04).
//   [D] Hatari src/falcon/crossbar.c et src/ioMemTabFalcon.c @ a03cd7c3.
//   [D] falconfpga Falcon030_rtl/hdl/peri/falcon_dmasnd.v @ 93cc0eb9 (dave-1024, GPL-3).
// =============================================================================
#include "core/Crossbar.hpp"

#include <algorithm>
#include <climits>
#include <cmath>

#include "core/StateArchive.hpp"

namespace {

// [D] Hatari crossbar.c:193-197 @ a03cd7c3 (Crossbar_ADC_volume_table) : gain de l'ADC en
// pas de 1,5 dB, × 65536 × 2,66/4. Le pas est [B] (Toolkit Sound.2, LTGAIN : « Gain is
// measured in 1.5Db increments » ; CS4216 p. 4-88 : 0000 = « no gain », 1111 = +22,5 dB).
// L'échelle absolue (PSG × 2,66 au gain 15, × 0,2 au gain 0) est un étalonnage de Hatari.
// [B] Schéma Falcon030 C303007-001 rév. L, f. 9 (Service Guide, p. PDF 163) : le PSG arrive au
// codec par un diviseur R155 9,1 kΩ / R156 1 kΩ, soit environ 1/10 (déduit) ; CS4216 p. 4-78 :
// pleine échelle à 2,8 Vcc. Un gain 0 faible est donc attendu. [F] Valeur exacte tranchée par
// une mesure du niveau casque d'un son PSG à chaque gain sur un Falcon.
constexpr uint16_t kAdcGain[16] = {
    3276, 3894, 4628, 5500, 6537, 7769, 9234, 10975,
    13043, 15502, 18424, 21897, 26025, 30931, 36761, 43691,
};
// [D] Hatari crossbar.c:200-204 @ a03cd7c3 (Crossbar_DAC_volume_table) : atténuation
// × 65536, pas de -1,5 dB ([B] Toolkit Sound.2, LTATTEN ; CS4216 p. 4-88, 1111 = -22,5 dB).
constexpr uint16_t kDacAtten[16] = {
    65535, 55142, 46396, 39037, 32846, 27636, 23253, 19565,
    16462, 13851, 11654, 9806, 8250, 6942, 5841, 4915,
};

int64_t gcd64(int64_t a, int64_t b) {
    while (b) { const int64_t t = a % b; a = b; b = t; }
    return a;
}

}  // namespace

// ---- Décodage d'adresses -----------------------------------------------------------
// [D] Hatari ioMemTabFalcon.c:310-347 @ a03cd7c3 : $8900-$8913 (les octets pairs y sont
// muets, sans bus error), $8920-$8925, $8930-$8943. $8914-$891F, $8926-$892F et au-delà
// de $8943 : bus error. [A] Même carte relevée sur un Falcon, tests/buserror/results/fal_n_b.txt
// (archive de Hatari @ 36a8acf0), que Bus::buildIoFault applique.
bool Crossbar::decodes(uint32_t addr) {
    const uint32_t a = addr & 0xffffff;
    if (a < 0xff8900 || a > 0xff8943) return false;
    const uint32_t o = a & 0xff;
    return o <= 0x13 || (o >= 0x20 && o <= 0x25) || o >= 0x30;
}

Crossbar::Crossbar() { reset(); }

void Crossbar::reset() {
    // [D] Hatari Crossbar_Reset (crossbar.c:349-446 @ a03cd7c3) et falconfpga
    // falcon_dmasnd.v:234-245 @ 93cc0eb9, qui s'accordent sur : $8900 = $05, $8937 = 3
    // (additionneur : ADC et matrice), $8938 = 3 (PSG sur les deux voies de l'ADC),
    // gain 0, atténuation 0, $893C = $2401.
    // [B] SDMA.TXT l. 512 et 517 : « 01 - play (default) » pour les deux lignes, d'où $8900 = $05.
    // [B] CS4216 p. 4-86 : au reset, tous les bits de contrôle à zéro (gain, atténuation) ;
    // p. 4-89 : dans $2401, bit 10 = ADV (ADC valide), quartet bas 1 = version « B », « C »…
    // $8921 = $03 (50 kHz STE) : Hatari pose steFreq = 3 en interne sans l'écrire dans le
    // registre ; falconfpga l'écrit. [F] Sans cela, le codec serait muet au départ
    // ($8935 = 0 et $8921 = 0 → « mute condition », Toolkit Sound.10) et le PSG
    // n'aurait pas de son avant que TOS ne programme le son. Tranché par : $8921
    // lu à la mise sous tension d'un Falcon. [C] TOS 4.04 : dès la trame 66 du démarrage, $E06350 y pose 3
    // (50 kHz), $E06406 le mode 0 et $E0661A $8935 = 0 : la valeur ne compte qu'avant.
    irq00_ = 0x05; ctrl01_ = 0;
    trk20_ = 0; mode21_ = 0x03;
    mwMask_ = 0; mwUntil_ = 0;
    src_ = 0; dst_ = 0;
    div34_ = 0; div35_ = 0; rec36_ = 0; adder37_ = 3; adc38_ = 3; gain39_ = 0;
    atten3a_ = 0; status3c_ = 0x2401; reg3e_ = 0;
    gpio_.fill(0);
    play_ = Channel{}; rec_ = Channel{};
    for (Domain& d : dom_) d = Domain{};
    nextValid_ = false;
    playHsMaster_ = playHsFrame_ = recHsFrame_ = false;
    hsShift_ = 0; hsPrimed_ = false; monoByte_ = 0; playIdle_ = true; playFrameData_ = false;
    xmitWord_ = 0; xmitLoaded_ = false;
    adcL_ = adcR_ = 0;
    dacL_ = dacR_ = dacPendL_ = 0;
    ringW_ = ringR_ = 0; outL_ = outR_ = 0;
    headphoneLow_.fill(0.0f);
    // Lignes au repos ([D] Hatari crossbar.c:368-372 @ 36a8acf0 : SNDINT et SOUNDINT hauts).
    const bool wasS = sndint_, wasT = soundint_;
    sndint_ = soundint_ = true;
    if (!wasS && onSndint) onSndint(true, now_);
    if (!wasT && onSoundint) onSoundint(true, now_);
    reconfigure();
    notifyNext();
}

void Crossbar::setUnitsPerSecond(int64_t ups) {
    if (ups <= 0 || ups == ups_) return;
    ups_ = ups;
    for (Domain& d : dom_) d.n = 0;   // le repère de chaque domaine est recalculé
    nextValid_ = false;
    reconfigure();
    notifyNext();
}

void Crossbar::setExternalClockHz(int64_t hz) {
    if (hz < 0) hz = 0;
    if (hz == extHz_) return;
    extHz_ = hz;
    dom_[2].n = 0;
    nextValid_ = false;
    reconfigure();
    notifyNext();
}

void Crossbar::attachDsp(Dsp56001* dsp, std::function<void(int64_t)> sync) {
    if (dsp_ && dsp_ != dsp) dsp_->attachSsi(nullptr);
    dsp_ = dsp;
    dspSync_ = std::move(sync);
    if (dsp_) dsp_->attachSsi(this);
    reconfigure();
    notifyNext();
}

// ---- Horloges ------------------------------------------------------------------------
// [B] Toolkit Hardware.20-21 : trois horloges maîtres (25,175 MHz, 32 MHz, externe) ;
// « The bit clock is taken from the master clock divided by a programmable value » ;
// « The Sample rate is then the bit rate, divided by 128 ». [B] Toolkit Sound.7
// (devconnect) : « The sample rate is the clock value divided by 256, divided by the
// prescale value. These values are N-1 where N is the actual divisor » : une trame dure
// 256·N périodes du maître, N = prescale + 1, et le bit 64·… : 2·N périodes par bit.
//
// Compatibilité STE ($8935 = 0). [B] Toolkit Sound.8 : « If prescale=0 then the sound
// system uses the /1280,/640,/320,/160 compatability mode prescaler » (bits 1-0 de $8921,
// [C] EmuTOS soundcmd(6)) ; [B] Hardware.21 : « The internal 25.175 MHz clock is used to
// support STE compatible 50KHz, 25KHz, and 12.5KHz sound sample rates. (Note that the
// built in DACs do not actually support a 6.25KHz sample rate) ». Les cadences sont donc
// 25,175 MHz / 256 / 2, 4, 8 = 49 170, 24 585, 12 292 Hz, celles de CLK50K, CLK25K et
// CLK12K de la table de Sound.10 ; 6,25 kHz (N = 16) est muet.
// [D] Hatari crossbar.c:1354-1370 @ a03cd7c3 rend ici les cadences du STE (50 066, 25 033,
// 12 517, 6 258 Hz) : écart de 1,8 %, non retenu. falconfpga falcon_dmasnd.v:139-153 @
// 93cc0eb9 suit la doc, d'après l'Atari Compendium et la doc de Paula 2.2 (« F030 :
// 12.3 / 24.6 / 49.2 kHz »).
unsigned Crossbar::divisorFor(Clock c) const {
    if (steCompat()) {
        static constexpr unsigned kSte[4] = {16, 8, 4, 2};
        return c == Clock::Mhz25 ? kSte[mode21_ & 3] : 0;
    }
    switch (c) {
        case Clock::Mhz25:
        case Clock::Mhz32: return (div35_ & 0x0f) + 1u;
        // [B] SDMA.TXT l. 684-702 et 917-921, Toolkit Sound.7 : même table
        // pour les deux octets. $8934 sélectionne EX_CLK, 0 le coupe et
        // 1..11 donnent N = 2..12. La note de compatibilité vise $8935.
        // [F] 12..15 : prolongement de la formule, à mesurer sur Falcon
        // en comptant les fronts de synchronisation pour un EX_CLK connu.
        case Clock::External: return (div34_ & 0x0f) ? (div34_ & 0x0f) + 1u : 0u;
        default: return 0;
    }
}

// Horloge d'une source. Champs de $8930 : [D] Hatari crossbar.c:1042-1072 @ a03cd7c3 ;
// [C] EmuTOS devconnect_falcon (bits 2-1 DMA, 6-5 DSP, 10-9 externe). En compatibilité
// STE tout passe par 25,175 MHz ([D] Hatari crossbar.c:1432-1450 @ 36a8acf0, Crossbar_InterruptHandler_25Mhz).
// L'ADC : [B] Hardware.20 « The Codec can only use the Internal 25.175MHz, or External
// clock » ; [C] EmuTOS (comme TOS 4.04) écrit $6000 dans $8930 pour l'horloge externe.
Crossbar::Clock Crossbar::sourceClock(Source s) const {
    if (steCompat()) return Clock::Mhz25;
    switch (s) {
        case DmaPlay: return Clock((src_ >> 1) & 3);
        case DspXmit: return Clock((src_ >> 5) & 3);
        case ExtIn:   return Clock((src_ >> 9) & 3);
        default:      return (src_ & 0x2000) ? Clock::External : Clock::Mhz25;
    }
}

Crossbar::RateInfo Crossbar::rate(Source s) const {
    RateInfo r{sourceClock(s), 0, steCompat(), 0.0};
    r.divisor = divisorFor(r.clock);
    const int64_t f = r.clock == Clock::Mhz25 ? kOsc25Hz : r.clock == Clock::Mhz32 ? kOsc32Hz
                    : r.clock == Clock::External ? extHz_ : 0;
    // [A] Falcon030 d'Anima, RATETEST (F030MXDRV @ 2a740695) : prédiviseurs 3, 1 et 2, 24 585,5, 49 171,1 et 32 781 trames
    // SSI par seconde sur dix secondes, contre 24 585, 49 170 et 32 780 ici.
    if (r.divisor && f) r.hz = double(f) / (256.0 * r.divisor);
    else r.divisor = f ? r.divisor : 0;
    return r;
}

// [B] Toolkit Sound.10, table 25,175 MHz : prescale 6, 8, 10 et 12 à 15 « invalid for
// codec » ; Sound.7 : « N greater than 12 will result in a mute condition » ; Sound.10 :
// prescale 0 avec le diviseur de compatibilité /1280 (bits 1-0 de $8921 à 0) → « a mute
// condition will occur ». [D] Hatari crossbar.c:1304-1311 @ a03cd7c3, même liste.
bool Crossbar::codecMuted() const {
    const unsigned p = div35_ & 0x0f;
    if (p == 0) return (mode21_ & 3) == 0;
    return p == 6 || p == 8 || p == 10 || p >= 12;
}

// ---- Domaines d'horloge et créneaux ---------------------------------------------------
// Une source sert ses mots dans les premiers créneaux de chaque trame : [B] Toolkit
// Hardware.28-29 : « In Continuous mode there are 128 clock cycles per sample period.
// XO_SYNC will go high for the first 16 bits […] a maximum of 8 tracks of 16 bit data
// can be transferred. Data words are transmitted MSB first, end-on-end, with no gaps in
// between them. The number of words per sample period is determined by the source
// device. » Le mot k est donc reçu à la fin de son 16ᵉ bit : (k+1)·32·N périodes du
// maître après le début de la trame. [D] Hatari étale les mots sur toute la période
// (crossbar.c:1286 @ 36a8acf0, un mot toutes les période/(2·pistes)) : non retenu.
// [F] Phase : un domaine qui démarre (ou change de diviseur) ouvre sa trame à la date
// courante. Le vrai diviseur tourne en continu ; sa phase n'est pas observable sans
// mesure.
// À mesurer sur Falcon : délai entre l’écriture de $8935 et le prochain front de
// synchro de trame, en décalant cette écriture d’un cycle à chaque essai.
unsigned Crossbar::sourceWords(Source s) const {
    if (s == DspXmit) return std::max(2 * playTracks(), dspSlots());
    return s == DmaPlay ? 2 * playTracks() : 2;
}

// Créneaux d'émission que voit le SSI du DSP en mode réseau. [B] DSP56000 UM 1990
// § 11.3.2.3.7 : TDE est posé à chaque créneau, y compris « for a disabled time slot period
// in network mode (as if data were being transmitted after the TSR was written) » ;
// § 11.3.7.3 : « The frame rate dividers (DC4-DC0) control the number of time slots per
// frame ». [B] Toolkit Hardware.28 : l'horloge du Crossbar est continue, 128 périodes
// d'horloge par trame, donc huit mots de 16 bits au plus. Les créneaux au-delà des pistes
// de lecture (2 × pistes de $8920) passent aussi : chaque destination garde les siens
// (enregistrement : pistes de $8936, jusqu'à huit mots ; DAC : la piste écoutée).
// « The number of words per sample period is determined by the source device »
// (Hardware.28) : pour le DSP, ses créneaux.
// Un créneau désactivé (TSR écrit) livre zéro : STD en haute impédance (§ 11.3.2.3.13),
// tirée à la masse sur la carte (cf. dspXmitLoad). Un programme qui règle DC au-delà de huit créneaux : ses créneaux de trop ne passent pas
// (la trame suivante commence) ; la réception n'est servie que sur les mots de la source
// qui la nourrit.
unsigned Crossbar::dspSlots() const {
    if (!dsp_ || !dspXmitConnected() || recordHandshakeFromDsp()) return 0;
    return std::min(dsp_->ssiNetworkSlots(), 8u);
}

bool Crossbar::sourceNeedsClock(Source s) const {
    auto consumes = [&](Dest d) {
        if (destSource(d) != s) return false;
        switch (d) {
            case DmaRecord: return rec_.running;
            case DspRecv:   return dspRecvConnected() && dsp_ != nullptr;
            case ExtOut:    return bool(extOutput);
            default:        return s != Adc;      // ADC → DAC : calculé au rendu
        }
    };
    const bool any = consumes(DmaRecord) || consumes(DspRecv) || consumes(ExtOut) || consumes(Dac);
    switch (s) {
        case DmaPlay: return play_.running || !playIdle_;
        case DspXmit:
            if (!dspXmitConnected() || !dsp_) return false;
            if (recordHandshakeFromDsp() && rec_.running) return true;
            return any;
        case ExtIn: return bool(extInput) && any;
        default:    return any;
    }
}

void Crossbar::reconfigure() {
    static constexpr Clock kClk[3] = {Clock::Mhz25, Clock::Mhz32, Clock::External};
    // Sorties de la matrice vers le SSI : en haute impédance si la liaison est débranchée
    // ([B] Toolkit Sound.6 dsptristate, Hardware.28) ; le DSP peut alors prendre son horloge.
    if (dsp_) dsp_->ssiMatrixDrives(dspXmitConnected(), dspRecvConnected());
    for (unsigned i = 0; i < 3; ++i) {
        Domain& d = dom_[i];
        unsigned words = 0;
        for (Source s : {Adc, DspXmit, ExtIn, DmaPlay})
            if (sourceClock(s) == kClk[i] && sourceNeedsClock(s))
                words = std::max(words, sourceWords(s));
        const int64_t f = i == 0 ? kOsc25Hz : i == 1 ? kOsc32Hz : extHz_;
        const unsigned n = (words && f) ? divisorFor(kClk[i]) : 0u;
        if (n == 0) { d.n = 0; d.words = 0; d.slot = 0; continue; }
        if (d.n != n) {
            d.clock = uint8_t(kClk[i]);
            d.n = uint16_t(n);
            d.epoch = now_;
            d.ticks = 0;
            d.slot = 0;
            // Unités par période du maître = ups / f, réduit.
            const int64_t g = gcd64(ups_, f);
            d.num = ups_ / g;
            d.den = f / g;
        }
        d.words = uint8_t(std::min(words, 8u));
        if (d.slot > d.words) { d.slot = 0; d.ticks += 256 * int64_t(d.n); }
    }
    nextValid_ = false;
    dirty_ = false;
}

// Date de la frontière `d.slot` de la trame : 0 = début du mot 0, k = fin du mot k-1 et
// début du mot k, `words` = fin du dernier mot servi.
int64_t Crossbar::slotDate(const Domain& d) const {
    const int64_t t = d.ticks + int64_t(d.slot) * 32 * d.n;
    return d.epoch + (t * d.num) / d.den;
}

int64_t Crossbar::nextEvent() const {
    if (nextValid_) return nextCache_;
    int64_t best = INT64_MAX;
    for (const Domain& d : dom_)
        if (d.n && d.words) best = std::min(best, slotDate(d));
    nextCache_ = best;
    nextValid_ = true;
    return best;
}

void Crossbar::runTo(int64_t date) {
    for (;;) {
        // Rien d'échu (cas courant) : pas de recherche du domaine.
        if (nextEvent() > date) break;
        int pick = -1;
        int64_t when = INT64_MAX;
        for (int i = 0; i < 3; ++i) {
            const Domain& d = dom_[i];
            if (!d.n || !d.words) continue;
            const int64_t t = slotDate(d);
            if (t < when) { when = t; pick = i; }
        }
        if (pick < 0 || when > date) break;
        if (when > now_) now_ = when;
        Domain& d = dom_[pick];
        const unsigned slot = d.slot;
        nextValid_ = false;
        if (++d.slot > d.words) {
            d.slot = 0;
            // Nombre de créneaux relu à chaque trame : le DSP peut avoir changé CRA ou CRB.
            if (dsp_) dirty_ = true;
            d.ticks += 256 * int64_t(d.n);
            // Repli du repère : garde ticks·num loin du débordement.
            if (d.ticks >= d.den) {
                const int64_t q = d.ticks / d.den;
                d.epoch += q * d.num;
                d.ticks -= q * d.den;
            }
        }
        processSlot(unsigned(pick), slot, now_);
        if (dirty_) reconfigure();
    }
    if (date > now_) now_ = date;
    notifyNext();
}

void Crossbar::notifyNext() {
    const int64_t n = nextEvent();
    if (n == notified_) return;
    notified_ = n;
    if (onNextEvent) onNextEvent(n);
}

// Frontière `edge` d'une trame : fin du mot edge-1 (le mot est livré à ses destinations),
// puis début du mot edge (l'émetteur du DSP charge son registre à décalage).
// [B] DSP56000 UM 1990 § 11.3.2.3.7 (TDE) : « This flag is set when the contents of the
// transmit data register are transferred to the transmit shift register » ; § 11.3.7,
// exemple du mode réseau (fig. 11-86) : « When the frame sync occurs, data (D1) is
// transferred to the transmit shift register, setting TDE. Data (D1) is shifted out
// during the first word time ». L'émission se charge donc au DÉBUT de son créneau ; la
// réception (RDF) et toute destination ne voient le mot qu'à la fin. Avec des mots bout à
// bout, le DSP qui émet dispose d'un seul mot (32·N périodes du maître, 81 cycles de son
// horloge à 49 170 Hz) pour écrire le mot suivant, et la réception du mot k-1 tombe avec
// le chargement du mot k. Constat logiciel : EPlay 1.69 (lecture d'un WAV, émission et
// réception du SSI actives) perdait un créneau toutes les 0,2 à 1 s quand l'émission se
// chargeait à la fin du mot, en même temps que la longue interruption de réception.
void Crossbar::processSlot(unsigned domain, unsigned edge, int64_t date) {
    const Clock c = Clock(dom_[domain].clock);
    if (edge >= 1) {
        const unsigned slot = edge - 1;
        // Ordre à date égale : [D] Hatari @ 36a8acf0, Crossbar_InterruptHandler_25Mhz (ADC, DSP, DMA).
        if (sourceClock(Adc) == c && slot < 2 && sourceNeedsClock(Adc)) slotAdc(slot, date);
        if (sourceClock(DspXmit) == c && slot < sourceWords(DspXmit) && sourceNeedsClock(DspXmit))
            slotDspXmit(slot, date);
        if (sourceClock(ExtIn) == c && slot < 2 && sourceNeedsClock(ExtIn)) slotExtIn(slot, date);
        if (sourceClock(DmaPlay) == c && slot < sourceWords(DmaPlay) && sourceNeedsClock(DmaPlay))
            slotDmaPlay(slot, date);
    }
    if (edge < dom_[domain].words && sourceClock(DspXmit) == c && edge < sourceWords(DspXmit)
        && sourceNeedsClock(DspXmit))
        dspXmitLoad(edge, date);
    if (edge < dom_[domain].words) dspRecvStart(c, edge, date);
}

// Début du mot `slot` vers la réception du DSP, en flux continu : le SSI y échantillonne RE
// ([B] DSP56000 UM 1990 § 11.3.2.2.13 p. 11-80 : un RE effacé pendant la réception laisse
// finir et transférer le mot). Le handshake DMA → DSP (horloge gatée, [B] Toolkit
// Hardware.29) n'a pas de début de mot daté : le SSI lit RE à la fin (cf.
// Dsp56001::ssiRxWordStart).
void Crossbar::dspRecvStart(Clock c, unsigned slot, int64_t date) {
    if (!dsp_ || !dspRecvConnected()) return;
    const Source s = destSource(DspRecv);
    if (sourceClock(s) != c || !sourceNeedsClock(s)) return;
    if ((s == DmaPlay && playHandshakeToDsp()) || slot >= sourceWords(s)) return;
    if (s == DspXmit && recordHandshakeFromDsp()) return;
    if (dspSync_) dspSync_(date);
    dsp_->ssiRxWordStart(slot == 0);
}

// ---- Sources ---------------------------------------------------------------------------
// DMA lecture. Un mot de 16 bits par créneau ; en 8 bits, l'octet occupe l'octet HAUT du
// mot. [F] Cadrage « MSB first » du flux série (Hardware.28) appliqué à un échantillon de
// 8 bits ; le DSP le reçoit alors comme une fraction pleine échelle. À vérifier sur
// Falcon en lisant au SSI le mot issu de $40 ($4000 ou $0040). [D] Hatari
// crossbar.c:1640-1658 @ a03cd7c3 envoie l'octet signé brut au DSP et à l'enregistrement,
// et × 64 au DAC (12 dB sous le cadrage MSB) : non retenu, à trancher par un relevé de
// niveau casque d'un échantillon 8 bits pleine échelle contre un 16 bits.
// Mono 8 bits : [B] SG § 2.2.2.2 « A MONO mode is provided which will feed the same data
// to both channels simultaneously » : chaque octet sert le créneau pair et le suivant.
// [D] Hatari (crossbar.c:1651-1658 @ 36a8acf0) relit l'octet suivant pour le créneau impair (R(n) = L(n+1)) : non retenu.
void Crossbar::slotDmaPlay(unsigned slot, int64_t date) {
    // [D] Hatari crossbar.c:1662-1683 @ a03cd7c3 : handshake DMA → réception DSP. Une
    // fois que le DSP a demandé un mot (PC4, dspSsiPlayRequest), un mot ne passe que par
    // demande. Avant la première demande, le flux est continu.
    // Le DSP est paresseux : il n'a peut-être pas encore exécuté, à cette date, l'écriture
    // de PC4 qui réclame le mot. Le synchroniser AVANT de lire les drapeaux, sinon une
    // demande faite depuis le dernier échange n'est vue qu'au prochain accès hôte ou à la
    // VBL (relecture du 2026-12-04 : ~1 mot par trame au lieu d'un par créneau).
    // Demande tenue : [B] Toolkit Hardware.29 (protocole « handshaked », gated clock) :
    // « SYNC is sampled by the source device at the end of each word. If SYNC is high and
    // another word is ready to be sent, CLK and DATA will become active for another 16
    // cycles. » Le signal est un NIVEAU : tant que le DSP tient PC4 haut, un mot passe à
    // chaque créneau ; Hatari (un mot par écriture de PC4) n'en livre qu'un. Lockup
    // (Mystic Bytes, 2018) tient PC4 sur deux mots ($27-$31 de son mixeur) et attendait le
    // second sans fin. [F] Cadence : un mot par créneau de la trame continue, pas la
    // cadence du gated clock (16 périodes + 2 au moins, Hardware.29) ; date
    // d'échantillonnage de PC4 = début du créneau, pas la fin du mot précédent.
    // À mesurer sur Falcon : décaler la demande PC4 autour du dernier front SCK,
    // relever sur SRD si le mot numéroté suivant est transmis ou retardé.
    if (playHandshakeToDsp() && dspSync_) dspSync_(date);
    const bool hs = playHandshakeToDsp() && playHsMaster_;
    if (hs && !playHsFrame_ && !(dsp_ && dsp_->ssiPlayRequestHeld())) return;

    if (slot == 0) playFrameData_ = false;
    uint16_t word = 0;
    uint8_t hi = 0, lo = 0;
    if (mode16()) {
        if (play_.fifoCount >= 2 && playPull(hi) && playPull(lo)) {
            word = uint16_t(hi << 8 | lo);
            playFrameData_ = true;
        }
    } else if (modeMono()) {
        if ((slot & 1) == 0) {
            const bool got = playPull(hi);
            monoByte_ = got ? hi : 0;
            playFrameData_ = playFrameData_ || got;
        }
        word = uint16_t(monoByte_ << 8);
    } else if (playPull(hi)) {
        word = uint16_t(hi << 8);
        playFrameData_ = true;
    }
    // [D] Hatari crossbar.c:1669-1678 @ a03cd7c3 : « When DMA Play --> DSP Receive is in
    // HandShake mode at 32 Mhz, data are shifted 2 bits on the left after the transfer.
    // This occurs with all demos using the Mpeg2 player from nocrew ». Constat logiciel :
    // le mot vu par le DSP est fait des 14 bits bas du mot précédent et des 2 bits hauts du
    // mot courant. [F] La physique pourrait être les deux périodes d'horloge insérées entre
    // deux mots. À mesurer sur Falcon : écart SCK entre les deux premiers mots
    // après activation du handshake aux horloges de 25 et 32 MHz. Mode gaté ([B] Hardware.29 : « A minimum of two clock periods will always
    // be inserted between data words ») ; pourquoi à 32 MHz seulement, rien ne le dit.
    // ≠ Hatari, deux points, d'après le contrat du logiciel ([C] Lockup, Mystic Bytes 2018,
    // flux data/2e97533c joué par son programme DSP, cf. CASE_STUDIES « Lockup ») :
    //  - le décalage vaut pour tout mot de la liaison configurée (matrice en handshake vers
    //    la réception du DSP, horloge de 32 MHz), et non seulement après la première demande
    //    du DSP (playHsMaster_) : Lockup réécrit la matrice après sa demande, si bien que son
    //    premier mot passait sans décalage ;
    //  - le premier mot de la liaison ne fait que remplir le registre : le DSP ne reçoit
    //    rien avant les 2 bits hauts du second. Le premier mot que lit Lockup est la durée
    //    du morceau en ticks, $582F = 22 575, soit (mot 0 << 2) | (mot 1 >> 14) du fichier,
    //    et 22 575 × 256 octets en font la taille à 192 octets près (5 779 392 octets) ; ses
    //    blocs IMA ADPCM (prédicteur, index, 62 mots) ne tombent en place qu'au 18e bit du
    //    fichier (index 0 … 88 dans 100 % des 200 premiers blocs, contre 92,5 % au 19e bit,
    //    53 % au 17e et 42,5 % au mieux ailleurs). Hatari livre (0 << 2) | (mot 0 >> 14)
    //    d'abord : le décodeur de Lockup lit alors le prédicteur à la place de l'index et
    //    sature. [F] Instant où la liaison reprend ce retard de deux bits (ici : remise à
    //    zéro du Crossbar et liaison qui s'établit, par la matrice ou l'horloge) ; tranché
    //    par une capture de SC0/SRD au début d'un transfert en handshake sur un Falcon.
    if (hsDspShift()) {
        const uint16_t t = uint16_t((hsShift_ << 2) + ((word & 0xc000) >> 14));
        hsShift_ = word;
        word = t;
        if (!hsPrimed_) {
            hsPrimed_ = true;
            playRefill(date, false);
            return;
        }
    }
    deliver(DmaPlay, word, slot, slot == 0, date);
    playRefill(date, false);
    // Fin de vidange : une trame de zéros après le dernier échantillon, puis plus rien.
    // [B] CS4216 p. 4-86, 4-87 et 4-89 : le codec ne coupe sa sortie que sur commande (MUTE), sur une
    // synchro fausse ou une SCLK hors limites ; sinon il convertit le mot reçu. [F] Le SDMA est
    // supposé émettre des zéros une fois vide (de même Hatari, crossbar.c:2025-2029). Tranché
    // par : un relevé de la ligne de données du codec après la fin d'une lecture.
    if (!play_.running && play_.fifoCount == 0 && slot + 1 >= sourceWords(DmaPlay)
        && !playFrameData_ && !playIdle_) {
        playIdle_ = true;
        dirty_ = true;
    }
}

void Crossbar::slotDspXmit(unsigned slot, int64_t date) {
    // [D] Hatari crossbar.c:1509-1563 et 1831-1853 @ a03cd7c3.
    if (recordHandshakeFromDsp()) {
        // DMA enregistrement maître, DSP esclave : un mot par synchro de trame (SC2/TX).
        // Synchronisé AVANT de lire recHsFrame_ (même raison que slotDmaPlay).
        if (!rec_.running) return;
        if (dspSync_) dspSync_(date);
        if (!recHsFrame_) return;
        const uint32_t data = dsp_->ssiTransmit();
        if (trace_) trace_->event(neost::FalconTrace::Dsp, neost::FalconTrace::DspTransmit, date, slot, data);
        recHsFrame_ = false;
        recordWord(uint16_t(data), date);
        return;
    }
    // Fin du mot : livraison du mot chargé au début du créneau (dspXmitLoad). Sans
    // chargement (source branchée en cours de trame), le chargement se fait ici.
    if (!xmitLoaded_) dspXmitLoad(slot, date);
    xmitLoaded_ = false;
    deliver(DspXmit, xmitWord_, slot, slot == 0, date);
}

// Début du mot `slot` : synchro de trame et transfert de TX vers le registre à décalage
// (TDE posé). Le handshake d'enregistrement garde son échange à la fin du mot.
void Crossbar::dspXmitLoad(unsigned slot, int64_t date) {
    if (recordHandshakeFromDsp()) return;
    if (dspSync_) dspSync_(date);
    dsp_->ssiTxFrameSync(slot == 0);
    // [D] Hatari falcon/crossbar.c:1539-1545 et 1943 @ 36a8acf0 garde les 16 bits faibles du mot émis (paramètre int16_t).
    // Créneau désactivé (TSR) : STD du DSP en haute impédance. [B] Schéma Falcon030 rév. A
    // f. 8 : le net STD (comme SC0-SC2, SCK, SRD, RECDATA, RECCLK, RECSYNC) passe par le
    // réseau RP3, dont la broche commune va à la masse : tiré au niveau bas, la matrice lit
    // des zéros. [F] Valeur du réseau (« 47K » sur le scan) et seuil de l'entrée du Crossbar
    // non relevés ; tranché par un relevé de la matrice sur un créneau désactivé.
    const uint32_t t = dsp_->ssiTransmit();
    if (trace_) trace_->event(neost::FalconTrace::Dsp, neost::FalconTrace::DspTransmit, date, slot, t);
    xmitWord_ = (t & Dsp56001::kSsiHighZ) ? 0 : uint16_t(t);
    xmitLoaded_ = true;
}

void Crossbar::slotExtIn(unsigned slot, int64_t date) {
    deliver(ExtIn, extInput(date, slot), slot, slot == 0, date);
}

void Crossbar::slotAdc(unsigned slot, int64_t date) {
    // [B] SG broches du codec : SDOUT porte les deux voies ; gauche d'abord ([D] Hatari
    // crossbar.c:1904-1915 @ 36a8acf0 : synchro de trame sur le mot gauche).
    if (slot == 0) {
        int16_t l = 0, r = 0;
        if (adcInput) adcInput(date, l, r);
        else adcConvert(date, l, r);
        adcL_ = l; adcR_ = r;
    }
    deliver(Adc, uint16_t(slot == 0 ? adcL_ : adcR_), slot, slot == 0, date);
}

// Conversion d'une paire par l'ADC du codec, une fois par trame d'échantillon.
// Entrée de chaque voie : [B] Toolkit Sound.3 (soundcmd ADCINPUT) : « The input can either be
// the left and right channel of the PSG or the left and right channel of the microphone »,
// bit 1 = gauche, bit 0 = droite, 1 = PSG ; [B] Hardware.32 : « The PSG signals can
// optionally be fed to the ADC input ». Le PSG est mono : [B] SG § 2.2.2.1 « The three sound
// channel outputs are mixed, along with Audio In, and sent to the CODEC IC » ; la même voie
// entre à gauche et à droite.
// Gain : [B] Sound.2 (LTGAIN, RTGAIN) « Gain is measured in 1.5Db increments », bits 7-4
// gauche, 3-0 droite de $8939 ; table de kAdcGain ([D] Hatari crossbar.c:193-197 @ a03cd7c3,
// échelle [F] à mesurer sur Falcon au casque pour les seize gains, cf. plus haut),
// la même qu'au rendu (ADC → additionneur), pour le PSG comme pour le micro.
// Saturation : [B] Sound.8 (sndstatus) « Left (L) or Right (R) clipping is indicated if it
// has occured during the A/D conversion » ; [C] EmuTOS bios/dmasound.c:766 @ 05285e51
// (sndstatus) rend (($893C) >> 4) & $3F, L au bit 5 et R au bit 4 : bits 9 et 8 du
// registre ; [B] CS4216 p. 4-89, bits 23 (LCL) et 24 (RCL) de la sous-trame. Posés à la
// saturation, effacés par le reset du codec (codecReset).
// [B] CS4216 p. 4-89 : mot de 16 bits en complément à deux, poids fort d'abord.
// [F] Mot = niveau × 32768 arrondi, sans le filtre anti-repliement ni le délai de groupe du
// codec ; bits de saturation collants jusqu'au reset.
// À vérifier sur Falcon : enregistrer un échelon puis une impulsion écrêtée, relever
// le retard en trames et relire deux fois $893C après retour sous le seuil.
void Crossbar::adcConvert(int64_t date, int16_t& l, int16_t& r) {
    float micL = 0.0f, micR = 0.0f;
    const bool psgL = (adc38_ & 2) != 0, psgR = (adc38_ & 1) != 0;
    if ((!psgL || !psgR) && micLevel) micLevel(date, micL, micR);
    const float psg = (psgL || psgR) && psgLevel ? psgLevel(date) : 0.0f;
    const float gL = kAdcGain[(gain39_ >> 4) & 15] / 16384.0f;
    const float gR = kAdcGain[gain39_ & 15] / 16384.0f;
    auto conv = [](float v, bool& clip) -> int16_t {
        const float s = std::floor(v * 32768.0f + 0.5f);
        clip = s > 32767.0f || s < -32768.0f;
        return int16_t(std::clamp(s, -32768.0f, 32767.0f));
    };
    bool clipL = false, clipR = false;
    l = conv((psgL ? psg : micL) * gL, clipL);
    r = conv((psgR ? psg : micR) * gR, clipR);
    if (clipL) status3c_ |= 0x0200;
    if (clipR) status3c_ |= 0x0100;
}

// Routage : chaque destination lit sa source dans $8932 ([D] Hatari crossbar.c:1086-1161 @ 36a8acf0,
// [C] EmuTOS devconnect_falcon). Une source peut alimenter plusieurs destinations
// ([B] Hardware.20 : « It can send it's data to any (or all) receiving devices »).
void Crossbar::deliver(Source s, uint16_t word, unsigned slot, bool frame, int64_t date) {
    if (destSource(DmaRecord) == s && !(s == DspXmit && recordHandshakeFromDsp()))
        toRecord(word, slot, date);
    if (destSource(Dac) == s && s != Adc) toDac(word, slot, s, date);
    if (destSource(DspRecv) == s) toDspRecv(word, frame, date);
    if (destSource(ExtOut) == s && extOutput) extOutput(date, word, frame);
}

// ---- Destinations ------------------------------------------------------------------------
void Crossbar::toDspRecv(uint16_t word, bool frame, int64_t date) {
    // [D] Hatari Crossbar_SendDataToDspReceive (crossbar.c:1572-1592 @ a03cd7c3) : la
    // synchro de trame SC1 n'est pas envoyée en handshake ; le jeton de handshake est
    // consommé par tout mot remis au DSP.
    if (!dspRecvConnected() || !dsp_) return;
    if (dspSync_) dspSync_(date);
    // Un mot servi par la demande tenue (slotDmaPlay) est aussi un mot de handshake.
    if (!playHsFrame_ && !(playHandshakeToDsp() && playHsMaster_)) dsp_->ssiRxFrameSync(frame);
    playHsFrame_ = false;
    if (trace_) trace_->event(neost::FalconTrace::Dsp, neost::FalconTrace::DspReceive, date, frame, word);
    dsp_->ssiReceive(word);
}

void Crossbar::toDac(uint16_t word, unsigned slot, Source s, int64_t date) {
    // Piste écoutée : [B] Toolkit Sound.5 setmontracks ; bits 5-4 de $8920 ([C] EmuTOS ;
    // [D] Hatari crossbar.c:1023 @ 36a8acf0 masque avec 30 décimal = $1E et perd les pistes 2-3).
    const unsigned base = (s == DmaPlay || s == DspXmit) ? 2 * monitorTrack() : 0;
    if (slot == base) dacPendL_ = int16_t(word);
    else if (slot == base + 1) dacPush(date, dacPendL_, int16_t(word));
}

void Crossbar::dacPush(int64_t date, int16_t l, int16_t r) {
    dacL_ = l; dacR_ = r;
    ring_[ringW_ & (kDacRing - 1)] = DacSample{date, l, r};
    ++ringW_;
    if (ringW_ - ringR_ > kDacRing) ringR_ = ringW_ - kDacRing;   // personne ne lit : on jette
}

void Crossbar::toRecord(uint16_t word, unsigned slot, int64_t date) {
    if (!rec_.running) return;
    // [F] $8936 (pistes enregistrées, Toolkit Sound.4 settracks) borne les créneaux
    // retenus ; Hatari l'ignore et enregistre tout mot reçu.
    // À vérifier sur Falcon : envoyer huit mots distincts par trame depuis le DSP,
    // et faire varier $8936.
    if (slot >= 2 * recTracks()) return;
    recordWord(word, date);
}

void Crossbar::recordWord(uint16_t word, int64_t date) {
    if (!rec_.running) return;
    if (trace_) trace_->event(neost::FalconTrace::Dma, neost::FalconTrace::DmaRecord, date, rec_.addr, word);
    auto push = [&](uint8_t b) {
        // [B] Hardware.22 : « If it cannot get access to the system bus in time, data
        // will overflow » : octet perdu quand la FIFO est pleine.
        if (rec_.fifoCount >= 32) return;
        rec_.fifo[(rec_.fifoRd + rec_.fifoCount) & 31] = b;
        ++rec_.fifoCount;
    };
    // Toujours des mots, quel que soit $FF8921. [B] SDMA.TXT, « Description » : « The DMA channel into memory
    // (record) can only store samples in the 16 bit form », le mode 8 bits étant « playback only » ; même phrase
    // dans la Falcon030 Developer Documentation du 25 janvier 1993 (sha256 abf48cb4…).
    // [D] Hatari crossbar.c @ 36a8acf0 enregistre des octets en mode 8 bits : écart voulu.
    push(uint8_t(word >> 8));
    push(uint8_t(word));
    recordFlush(date, false);
}

// ---- Canaux DMA -------------------------------------------------------------------------
// FIFO : [B] Hardware.21-23 « Since the FIFOs are 32 bytes deep » ; enregistrement :
// « When its FIFO becomes half full it will attempt to write it to memory ».
// [F] Lecture : la FIFO se remplit au départ, puis par rafales dès que la moitié est
// libre (symétrique de l'enregistrement). La règle exacte de remplissage fixe l'avance
// du compteur $8909 et de la fin de trame sur le DAC (16 à 32 octets) : un relevé de
// $FF8909 en boucle serrée sur un Falcon la trancherait.
bool Crossbar::playPull(uint8_t& b) {
    if (play_.fifoCount == 0) return false;
    b = play_.fifo[play_.fifoRd];
    play_.fifoRd = uint8_t((play_.fifoRd + 1) & 31);
    --play_.fifoCount;
    return true;
}

void Crossbar::playRefill(int64_t date, bool force) {
    if (!play_.running) return;
    if (!force && 32 - play_.fifoCount < 16) return;
    int restarts = 0;
    while (play_.running) {
        if (play_.addr >= play_.frameEnd) {
            // Fin de trame vue au fetch du dernier mot. Une trame vide ne reboucle qu'une
            // fois par remplissage : la suivante attend le créneau suivant.
            if (restarts++) break;
            endOfFrame(play_, date);
            continue;
        }
        if (32 - play_.fifoCount < 2) break;
        const uint8_t hi = readByte ? readByte(play_.addr & 0xffffff) : 0;
        const uint8_t lo = readByte ? readByte((play_.addr + 1) & 0xffffff) : 0;
        if (trace_) trace_->event(neost::FalconTrace::Dma, neost::FalconTrace::DmaRead, date, play_.addr, (hi << 8) | lo);
        play_.fifo[(play_.fifoRd + play_.fifoCount) & 31] = hi;
        play_.fifo[(play_.fifoRd + play_.fifoCount + 1) & 31] = lo;
        play_.fifoCount = uint8_t(play_.fifoCount + 2);
        play_.addr = (play_.addr + 2) & 0xffffff;
    }
}

// Fin de trame d'un canal. [A] rapporté par Hatari (crossbar.c:96-98 et 117-118 @ 36a8acf0,
// notes [NP] d'un vrai Falcon) : la boucle est figée au départ ; en boucle, la ligne
// passe brièvement au repos puis redevient active, ce qui permet une interruption au
// début ou à la fin de chaque trame selon l'AER. Les deux fronts sont émis à la même
// date, comme Hatari ([F] largeur réelle de l'impulsion : falconfpga prend 2 µs).
// À mesurer sur Falcon : largeur du retour au repos sur GPIP7 en lecture bouclée.
// La nouvelle trame relit les registres de début et de fin courants ([D] Hatari @ 36a8acf0,
// Crossbar_setDmaPlay_Settings).
void Crossbar::endOfFrame(Channel& c, int64_t date) {
    c.active = false;
    frameLines(date);
    if (c.loop) {
        c.frameStart = c.regStart;
        c.frameEnd = c.regEnd;
        c.addr = c.frameStart;
        c.active = true;
        frameLines(date);
        return;
    }
    c.running = false;
    // Le matériel efface le bit de marche ([D] Hatari crossbar.c:1729-1730 et 1815-1816 @ 36a8acf0 ;
    // [B] Toolkit Sound.6 : « check to see if the record enable (RE) bit was cleared by
    // the hardware »).
    ctrl01_ &= uint8_t(&c == &play_ ? ~0x01 : ~0x10);
    dirty_ = true;
}

void Crossbar::startPlay(int64_t date) {
    // Une lecture qui démarre sur la liaison décalée (handshake vers le DSP à 32 MHz)
    // recommence comme la première : son premier mot remplit le registre (cf. slotDmaPlay).
    // [C] Lockup (contrat du premier mot d'une lecture : (mot 0 << 2) | (mot 1 >> 14)) ;
    // [B] Toolkit Hardware.29 (handshake, horloge gatée) : « If SYNC is high and another
    // word is ready to be sent, CLK and DATA will become active for another 16 cycles » —
    // sans mot prêt, l'horloge s'arrête, rien ne passe entre deux lectures : les zéros de la
    // vidange de la lecture précédente ne doivent pas précéder le premier mot de la
    // suivante. [F] Une seconde lecture sans rupture de la liaison se comporte comme la
    // première : aucun logiciel connu ne l'exerce ; tranché par une capture de SC0/SRD au
    // début de deux lectures successives en handshake sur un Falcon.
    if (hsDspShift()) { hsPrimed_ = false; hsShift_ = 0; }
    play_.running = true;
    play_.loop = (ctrl01_ & 0x02) != 0;
    play_.frameStart = play_.regStart;
    play_.frameEnd = play_.regEnd;
    play_.addr = play_.frameStart;
    play_.fifoRd = play_.fifoCount = 0;
    play_.active = true;
    playIdle_ = false;
    monoByte_ = 0;
    frameLines(date);
    playRefill(date, true);
    dirty_ = true;
}

void Crossbar::stopPlay(int64_t date) {
    // Arrêt par le CPU : immédiat, FIFO vidée ([D] falconfpga falcon_dmasnd.v:269-271 @ 93cc0eb9).
    play_.running = false;
    play_.loop = false;
    play_.active = false;
    play_.fifoRd = play_.fifoCount = 0;
    frameLines(date);
    dirty_ = true;
}

void Crossbar::startRecord(int64_t date) {
    rec_.running = true;
    rec_.loop = (ctrl01_ & 0x20) != 0;
    rec_.frameStart = rec_.regStart;
    rec_.frameEnd = rec_.regEnd;
    rec_.addr = rec_.frameStart;
    rec_.fifoRd = rec_.fifoCount = 0;
    rec_.active = true;
    frameLines(date);
    dirty_ = true;
}

void Crossbar::stopRecord(int64_t date) {
    // [B] Toolkit Sound.6 (buffoper) : « If the bit was cleared then the FIFO is flushed,
    // if not then software must flush the FIFO by clearing the record enable (RE) bit ».
    recordFlush(date, true);
    rec_.running = false;
    rec_.loop = false;
    rec_.active = false;
    rec_.fifoRd = rec_.fifoCount = 0;
    frameLines(date);
    dirty_ = true;
}

// Vidange de la FIFO d'enregistrement : à mi-remplissage ([B] Hardware.22), ou dès
// qu'elle contient de quoi finir la trame ([F] : la fin de trame tombe alors avec le
// dernier octet reçu, comme dans Hatari qui écrit chaque mot sans FIFO), ou en entier.
// À vérifier sur Falcon : boucler sur 2 à 14 octets et comparer le dernier mot en
// RAM au front de fin de trame puis un créneau après, cache D coupé.
void Crossbar::recordFlush(int64_t date, bool all) {
    if (!rec_.running || rec_.fifoCount == 0) return;
    const uint32_t room = rec_.frameEnd > rec_.addr ? rec_.frameEnd - rec_.addr : 0;
    if (!all && rec_.fifoCount < 16 && rec_.fifoCount < room) return;
    int restarts = 0;
    while (rec_.running && rec_.fifoCount) {
        if (rec_.addr >= rec_.frameEnd) {
            if (restarts++) break;
            endOfFrame(rec_, date);
            continue;
        }
        if (writeByte) writeByte(rec_.addr & 0xffffff, rec_.fifo[rec_.fifoRd]);
        rec_.fifoRd = uint8_t((rec_.fifoRd + 1) & 31);
        --rec_.fifoCount;
        rec_.addr = (rec_.addr + 1) & 0xffffff;
    }
    if (rec_.running && rec_.addr >= rec_.frameEnd && !restarts) endOfFrame(rec_, date);
    if (!rec_.running) rec_.fifoRd = rec_.fifoCount = 0;   // fin sans boucle : le reste est perdu
}

// Lignes SNDINT (GPIP7) et SOUNDINT (TAI). [B] SG broches du SDMA : « This output is low
// when sound DMA is active and high otherwise […] This signal can be programmed to come
// from either the record or play channels ». [A] rapporté par Hatari (crossbar.c:
// 100-115 @ 36a8acf0, notes [NP]) : bit 0 de $8900 = lecture → SNDINT, bit 1 = enregistrement →
// SNDINT, bit 2 = lecture → SOUNDINT, bit 3 = enregistrement → SOUNDINT ; bit à 0 → ligne
// toujours haute. [C] EmuTOS setinterrupt : même codage. [B] SDMA.TXT l. 497-519 : même codage,
// et les deux canaux activés à la fois donnent « play OR record » (de même falconfpga) ;
// Hatari ne suit que le dernier canal qui a changé.
// [F] SOUNDINT est « similar to SINT but wider » : largeur non modélisée.
// À mesurer sur Falcon : capturer simultanément TAI et GPIP7 à chaque boucle.
void Crossbar::frameLines(int64_t date) {
    const bool p = play_.active, r = rec_.active;
    const bool s = !((p && (irq00_ & 1)) || (r && (irq00_ & 2)));
    const bool t = !((p && (irq00_ & 4)) || (r && (irq00_ & 8)));
    if (s != sndint_) { sndint_ = s; if (onSndint) onSndint(s, date); }
    if (t != soundint_) { soundint_ = t; if (onSoundint) onSoundint(t, date); }
}

// Reset du codec par le bit 3 de $8937. [C] EmuTOS sndstatus (« TOS does this, so do
// we ») : TOS 4.04 pose puis efface ce bit pour remettre le son à zéro.
// [B] SDMA.TXT l. 721-723 : « Global Sound Reset », 1 remet à zéro la section son, « Not self
// clearing ». ⚠ La section reste donc en reset tant que le bit vaut 1 (déduit) ; ici, seul le
// front montant agit : écart non corrigé.
// [C] Liste des registres touchés, d'après le commentaire d'EmuTOS : $8920, $8921, $8930-$893B
// à zéro, $8937 sauf le bit 3 ; SDMA.TXT ne la donne pas. [F] Tranché par : une relecture de
// ces registres sur un Falcon, bit 3 posé.
// [B] Toolkit Sound.8 décrit l'état après sndstatus(1) : DSP déconnecté, gain et
// atténuation nuls, connexions remises à zéro, additionneur coupé, 8 bits stéréo, pistes
// 0 — cohérent avec ces effets.
void Crossbar::codecReset() {
    trk20_ = 0; mode21_ = 0;
    src_ = 0; dst_ = 0;
    div34_ = 0; div35_ = 0; rec36_ = 0;
    adder37_ &= 0x08;
    adc38_ = 0; gain39_ = 0; atten3a_ = 0;
    // [B] Sound.8 : sndstatus(1) « is used to clear the overflow status bits if clipping has
    // occured » ; [C] EmuTOS sndstatus : le reset passe par ce bit 3 de $8937.
    status3c_ &= uint16_t(~0x0300);
    playHsMaster_ = false; playHsFrame_ = playHandshakeToDsp();
    dirty_ = true;
}

// ---- Handshake DSP ------------------------------------------------------------------
// [D] Hatari Crossbar_DmaPlayInHandShakeMode et Crossbar_DmaRecordInHandShakeMode_Frame
// (crossbar.c:1742-1746, 1858-1861 @ a03cd7c3), appelés par le DSP (port C).
void Crossbar::dspSsiPlayRequest() { playHsMaster_ = true; playHsFrame_ = true; }
void Crossbar::dspSsiRecordFrame(bool frame) { recHsFrame_ = frame; }

// ---- MMIO ---------------------------------------------------------------------------
int64_t Crossbar::liveDate() const {
    const int64_t t = clock_ ? clock_() : now_;
    return t > now_ ? t : now_;
}

uint8_t Crossbar::regRead(uint32_t addr) const {
    const Channel& c = (ctrl01_ & 0x80) ? rec_ : play_;   // bit 7 de $8901 : jeu enregistrement
    const unsigned o = addr & 0xff;
    switch (o) {
        case 0x00: return irq00_;
        case 0x01: return ctrl01_;
        case 0x03: return uint8_t(c.regStart >> 16);
        case 0x05: return uint8_t(c.regStart >> 8);
        case 0x07: return uint8_t(c.regStart);
        // Compteur : adresse mémoire du canal (fetch en lecture, écriture en
        // enregistrement), en avance ou en retard de la FIFO sur le flux ([B] Sound.9
        // buffptr : « where the data is being read/written within the buffers »).
        case 0x09: return uint8_t(c.addr >> 16);
        case 0x0b: return uint8_t(c.addr >> 8);
        case 0x0d: return uint8_t(c.addr);
        case 0x0f: return uint8_t(c.regEnd >> 16);
        case 0x11: return uint8_t(c.regEnd >> 8);
        case 0x13: return uint8_t(c.regEnd);
        case 0x20: return trk20_;
        case 0x21: return mode21_;
        // [D] Hatari ioMemTabFalcon.c:332 @ a03cd7c3 : « Microwire data - n/a on Falcon,
        // always read 0 ». [B] SDMA.TXT l. 348-349 et 571-572 : registre factice, relu 0.
        case 0x22: case 0x23: return 0x00;
        case 0x24: case 0x25: {
            const uint16_t m = mwInvert_() ? uint16_t(~mwMask_) : mwMask_;
            return o == 0x24 ? uint8_t(m >> 8) : uint8_t(m);
        }
        case 0x30: return uint8_t(src_ >> 8);
        case 0x31: return uint8_t(src_);
        case 0x32: return uint8_t(dst_ >> 8);
        case 0x33: return uint8_t(dst_);
        case 0x34: return div34_;
        case 0x35: return div35_;
        case 0x36: return rec36_;
        case 0x37: return adder37_;
        case 0x38: return adc38_;
        case 0x39: return gain39_;
        case 0x3a: return uint8_t(atten3a_ >> 8);
        case 0x3b: return uint8_t(atten3a_);
        case 0x3c: return uint8_t(status3c_ >> 8);
        case 0x3d: return uint8_t(status3c_);
        case 0x3e: return uint8_t(reg3e_ >> 8);
        case 0x3f: return uint8_t(reg3e_);
        case 0x40: case 0x41: case 0x42: case 0x43: return gpio_[o - 0x40];
        // Octets pairs $8902-$8912 (au-dessus des octets d'adresse du DMA) : $00.
        // [C, contrat du logiciel] Lockup (Mystic Bytes, 2018, primée sur des Falcon de série,
        // « at least 4MB ») lit le compteur par `move.l $ffff8908.w,d0 ; lsl.w #8,d0 ;
        // move.b $ffff890d.w,d0` et soustrait l'adresse de son tampon : avec $FF en $8908, le
        // compte de son Fread devient $FF000400, que TOS 4.04 lit non signé (cf. GemdosHd::
        // gemRead) : 5,5 Mio chargés en $51460, ERANGE sur 4 Mio, retour au bureau. Elle ne
        // tourne sur le fer que si l'octet vaut $00. [D] falconfpga falcon_dmasnd.v @ 93cc0eb9
        // rend $00 ; [D] Hatari IoMem_VoidRead @ a03cd7c3 rend $FF (d'où son « 14 Mio requis »
        // pour Lockup). [F] Non mesuré sur un Falcon.
        // À vérifier sur Falcon par SDMAPR.PRG, accès octet, mot et long à $FF8908.
        case 0x02: case 0x04: case 0x06: case 0x08: case 0x0a: case 0x0c: case 0x0e:
        case 0x10: case 0x12:
            return 0x00;
        default: return 0xff;
    }
}

uint8_t Crossbar::peek8(uint32_t addr) const { return regRead(addr); }

uint8_t Crossbar::read8(uint32_t addr) {
    runTo(liveDate());
    const uint8_t v = regRead(addr);
    if ((addr & 0xff) == 0x25) mwUntil_ = 0;       // première lecture du masque finie
    return v;
}

void Crossbar::write8(uint32_t addr, uint8_t v) {
    const int64_t date = liveDate();
    runTo(date);
    Channel& c = (ctrl01_ & 0x80) ? rec_ : play_;
    auto setByte = [](uint32_t& r, unsigned shift, uint8_t b) {
        r = ((r & ~(0xffu << shift)) | uint32_t(b) << shift) & 0xfffffe;   // [D] Hatari @ 36a8acf0 « addr & ~1 »
    };
    switch (addr & 0xff) {
        case 0x00:
            irq00_ = v;
            frameLines(date);
            break;
        case 0x01: {
            ctrl01_ = v;
            // [A] rapporté par Hatari (crossbar.c:96-98 @ 36a8acf0) : la boucle n'est lue qu'au
            // départ ; écrire $8901 pendant la marche ne la change pas.
            if (!play_.running && (v & 0x01)) startPlay(date);
            else if (play_.running && !(v & 0x01)) stopPlay(date);
            if (!rec_.running && (v & 0x10)) startRecord(date);
            else if (rec_.running && !(v & 0x10)) stopRecord(date);
            break;
        }
        case 0x03: setByte(c.regStart, 16, v); break;
        case 0x05: setByte(c.regStart, 8, v); break;
        case 0x07: setByte(c.regStart, 0, v); break;
        // $8909-$890D : [D] Hatari @ 36a8acf0 mémorise l'écriture sans s'en servir ; ignorée ici.
        case 0x0f: setByte(c.regEnd, 16, v); break;
        case 0x11: setByte(c.regEnd, 8, v); break;
        case 0x13: setByte(c.regEnd, 0, v); break;
        case 0x20: trk20_ = v; dirty_ = true; break;
        case 0x21: mode21_ = v; dirty_ = true; break;
        // [B] SDMA.TXT, UWIRE : « returns !MASK on the first read after a write to the data register. Then on
        // subsequent mask reads it returns MASK ». Une boucle d'attente écrite pour le STE voit donc le
        // masque bouger puis revenir. [D] Hatari (crossbar.c:584-612 @ a03cd7c3) l'inverse pendant 8 cycles
        // après une écriture du masque : la spécification prime.
        case 0x22: case 0x23: mwUntil_ = kMwArmed; break;
        case 0x24: mwMask_ = uint16_t((mwMask_ & 0x00ff) | v << 8); break;
        case 0x25: mwMask_ = uint16_t((mwMask_ & 0xff00) | v); break;
        case 0x30: case 0x31: {
            const bool wasLink = hsDspShift();
            src_ = (addr & 1) ? uint16_t((src_ & 0xff00) | v) : uint16_t((src_ & 0x00ff) | v << 8);
            if (!wasLink && hsDspShift()) hsPrimed_ = false;   // cf. slotDmaPlay
            dirty_ = true;
            break;
        }
        case 0x32: case 0x33:
        {
            const bool wasLink = hsDspShift();
            dst_ = (addr & 1) ? uint16_t((dst_ & 0xff00) | v) : uint16_t((dst_ & 0x00ff) | v << 8);
            // [D] Hatari crossbar.c:1156-1158 @ 36a8acf0 : nouvelle matrice → handshake réarmé.
            playHsFrame_ = playHandshakeToDsp();
            playHsMaster_ = false;
            if (!wasLink && hsDspShift()) hsPrimed_ = false;   // cf. slotDmaPlay
            dirty_ = true;
            break;
        }
        case 0x34: div34_ = v; dirty_ = true; break;
        case 0x35: div35_ = v; dirty_ = true; break;
        case 0x36: rec36_ = v; break;
        case 0x37: {
            const bool rise = !(adder37_ & 0x08) && (v & 0x08);
            adder37_ = v;
            if (rise) codecReset();
            break;
        }
        case 0x38: adc38_ = v; break;
        case 0x39: gain39_ = v; break;
        case 0x3a: atten3a_ = uint16_t((atten3a_ & 0x00ff) | v << 8); break;
        case 0x3b: atten3a_ = uint16_t((atten3a_ & 0xff00) | v); break;
        // $893C (état du codec) et $893E : lecture seule, « AUX A/B Input Field (R) » ([B] SDMA.TXT) ; les bits
        // de saturation viennent d'adcConvert. [D] Hatari les laisse inscriptibles
        // (ioMemTabFalcon.c:344-345 @ 36a8acf0).
        case 0x3c: case 0x3d: case 0x3e: case 0x3f: break;
        // GPIO : [C] TOS 4.04 $E0003E initialise la direction ; [B] Toolkit Sound.6 gpio :
        // trois bits, « At reset these three lines are programmed as outputs and driven
        // low by TOS ». Latches comme Hatari ([D] ioMemTabFalcon.c:346-347 @ 36a8acf0) ; les broches
        // en entrée ne sont pas modélisées. [B] SDMA.TXT l. 227 : entrées après un reset.
        case 0x40: case 0x41: case 0x42: case 0x43: gpio_[(addr & 0xff) - 0x40] = v; break;
        default: break;
    }
    if (dirty_) reconfigure();
    notifyNext();
}

// ---- Rendu ----------------------------------------------------------------------------
// Chaîne du codec : [B] SG § 2.2.2.1 « The three sound channel outputs are mixed, along
// with Audio In, and sent to the CODEC IC » ; [B] Toolkit Sound.3 : ADDERIN « Set the 16
// bit signed adder to receive it's input from the ADC, Matrix or both » (bit 0 ADC, bit 1
// matrice), ADCINPUT (bit 1 gauche, bit 0 droite : 1 = PSG, 0 = micro), gain de l'ADC et
// atténuation du DAC par pas de 1,5 dB. [D] Hatari Crossbar_GenerateSamples (crossbar.c:
// 1967-2100 @ a03cd7c3) pour l'ordre : (ADC × gain) + matrice, puis × atténuation.
// [F] Saturation à 16 bits de l'additionneur (Hatari tronque en int16 ; falconfpga sature).
// À mesurer sur Falcon : sommer deux signaux en phase à 75 % de la pleine échelle,
// observer le signe de la crête au casque avec atténuation en sortie.
// Le micro : micLevel (rien de branché par défaut : voie nulle ; le headless peut y injecter
// un WAV, --falcon-mic).
// Sorties : [B] SG § 2.2.2.2 (les deux voies mélangées vers les haut-parleurs) ; schéma
// rév. A, feuille 10 : XSPKON (port A du PSG, bit 6) court-circuite par Q6 le signal du
// haut-parleur interne : 1 = coupé ; la sortie casque n'en dépend pas.
void Crossbar::render(float* st, const float* ym, uint32_t frames, int64_t t0, int64_t t1,
                      Output out) {
    if (frames == 0 || t1 <= t0) { discardAudio(t1); return; }
    if (out != Output::Headphone) headphoneLow_.fill(0.0f);
    const float gL = kAdcGain[(gain39_ >> 4) & 15] / 16384.0f;
    const float gR = kAdcGain[gain39_ & 15] / 16384.0f;
    const float aL = kDacAtten[(atten3a_ >> 8) & 15] / 65536.0f;
    const float aR = kDacAtten[(atten3a_ >> 4) & 15] / 65536.0f;
    const bool psgL = (adc38_ & 2) != 0, psgR = (adc38_ & 1) != 0;
    const bool addAdc = (adder37_ & 1) != 0, addMatrix = (adder37_ & 2) != 0;
    const bool muted = codecMuted();
    const bool dacFromAdc = destSource(Dac) == Adc;
    const int64_t span = t1 - t0;
    for (uint32_t i = 0; i < frames; ++i) {
        const int64_t ta = t0 + span * i / frames;
        const int64_t tb = t0 + span * (i + 1) / frames;
        // Moyenne de la valeur tenue du DAC sur [ta, tb) : décimation sans repliement
        // grossier quand le DAC va plus vite que l'hôte, maintien sinon.
        int64_t sumL = 0, sumR = 0, cur = ta;
        while (ringR_ < ringW_) {
            const DacSample& e = ring_[ringR_ & (kDacRing - 1)];
            if (e.date >= tb) break;
            if (e.date > cur) {
                sumL += int64_t(outL_) * (e.date - cur);
                sumR += int64_t(outR_) * (e.date - cur);
                cur = e.date;
            }
            outL_ = e.left; outR_ = e.right;
            ++ringR_;
        }
        float mL, mR;
        if (tb > ta) {
            sumL += int64_t(outL_) * (tb - cur);
            sumR += int64_t(outR_) * (tb - cur);
            mL = float(double(sumL) / double(tb - ta)) / 32768.0f;
            mR = float(double(sumR) / double(tb - ta)) / 32768.0f;
        } else {
            mL = outL_ / 32768.0f;
            mR = outR_ / 32768.0f;
        }
        const float y = ym ? ym[i] : 0.0f;
        float micL = 0.0f, micR = 0.0f;
        if ((!psgL || !psgR) && micLevel) micLevel(ta, micL, micR);
        const float adcLv = (psgL ? y : micL) * gL;
        const float adcRv = (psgR ? y : micR) * gR;
        if (dacFromAdc) { mL = adcLv; mR = adcRv; }
        float l = (addAdc ? adcLv : 0.0f) + (addMatrix ? mL : 0.0f);
        float r = (addAdc ? adcRv : 0.0f) + (addMatrix ? mR : 0.0f);
        l = std::clamp(l, -1.0f, 32767.0f / 32768.0f) * aL;
        r = std::clamp(r, -1.0f, 32767.0f / 32768.0f) * aR;
        if (muted) l = r = 0.0f;
        if (out != Output::Headphone) {
            const float m = (out == Output::Speaker && xspkon_) ? 0.0f : 0.5f * (l + r);
            l = r = m;
        }
        st[2 * i] = l;
        st[2 * i + 1] = r;
    }
}

void Crossbar::applyHeadphoneResponse(float* st, uint32_t frames, uint32_t sampleRate) {
    if (!sampleRate || codecMuted()) {
        headphoneLow_.fill(0.0f);
        return;
    }
    // [B] Atari Falcon030, schéma rév. A du 28 mai 1992, feuille 10 : R130/C95
    // et R123/C90 (10 kΩ, 33 nF) en série entre les broches 1 et 5 des LM386.
    // [B] TI LM386, SNAS545D, § 9.2.1 et 9.2.5 : cette branche est en parallèle
    // avec la résistance interne de 15 kΩ. Rapport au gain statique : plateau
    // à Rext/(Rext + Rint) et constante de temps (Rext + Rint) × C.
    constexpr double kInternalOhms = 15000.0;
    constexpr double kFeedbackOhms = 10000.0;
    constexpr double kFeedbackFarads = 33e-9;
    constexpr double kTotalOhms = kInternalOhms + kFeedbackOhms;
    constexpr float kDirectGain = float(kFeedbackOhms / kTotalOhms);
    const float alpha = float(-std::expm1(-1.0 / (kTotalOhms * kFeedbackFarads * sampleRate)));
    for (uint32_t i = 0; i < frames; ++i) {
        for (size_t ch = 0; ch < headphoneLow_.size(); ++ch) {
            float& x = st[2 * i + ch];
            float& low = headphoneLow_[ch];
            low += alpha * (x - low);
            x = kDirectGain * x + (1.0f - kDirectGain) * low;
        }
    }
    for (float& low : headphoneLow_)
        if (std::abs(low) < 1e-12f) low = 0.0f;
}

void Crossbar::discardAudio(int64_t upTo) {
    headphoneLow_.fill(0.0f);
    while (ringR_ < ringW_) {
        const DacSample& e = ring_[ringR_ & (kDacRing - 1)];
        if (e.date >= upTo) break;
        outL_ = e.left; outR_ = e.right;
        ++ringR_;
    }
}

std::vector<Crossbar::DacSample> Crossbar::pendingDac() const {
    std::vector<DacSample> v;
    for (uint64_t i = ringR_; i < ringW_; ++i) v.push_back(ring_[i & (kDacRing - 1)]);
    return v;
}

// ---- Sauvegarde d'état -----------------------------------------------------------------
void Crossbar::serialize(StateArchive& ar, bool hasHeadphone) {
    ar(irq00_); ar(ctrl01_); ar(trk20_); ar(mode21_);
    ar(mwMask_); ar(mwUntil_);
    ar(src_); ar(dst_);
    ar(div34_); ar(div35_); ar(rec36_); ar(adder37_); ar(adc38_); ar(gain39_);
    ar(atten3a_); ar(status3c_); ar(reg3e_);
    ar.arr(*reinterpret_cast<uint8_t(*)[4]>(gpio_.data()));
    for (Channel* c : {&play_, &rec_}) {
        ar(c->regStart); ar(c->regEnd); ar(c->frameStart); ar(c->frameEnd); ar(c->addr);
        ar(c->running); ar(c->loop); ar(c->active);
        ar.arr(c->fifo); ar(c->fifoRd); ar(c->fifoCount);
        ar.check(c->fifoRd < 32 && c->fifoCount <= 32, "Crossbar FIFO");
    }
    nextValid_ = false;
    for (Domain& d : dom_) {
        ar(d.clock); ar(d.n); ar(d.words); ar(d.slot); ar(d.epoch); ar(d.ticks); ar(d.num); ar(d.den);
        ar.check(d.n <= 16 && d.words <= 8 && (d.words == 0 || d.slot <= d.words)
                 && d.num > 0 && d.den > 0 && d.ticks >= 0 && d.ticks < d.den + 256 * 17
                 && d.clock <= 2, "Crossbar domain");
    }
    ar(now_); ar(ups_); ar(extHz_);
    // Horloges dans leur domaine : l'unité du bus (8 à 16 MHz selon le quartz) et une
    // horloge externe de quelques dizaines de MHz au plus ([B] Hardware.21 : 22,5792 MHz
    // pour le CD). Bornes larges, elles n'excluent que le forgé.
    ar.check(ups_ >= 1000000 && ups_ <= 100000000 && extHz_ >= 0 && extHz_ <= 100000000,
             "Crossbar clocks");
    static constexpr Clock kClk[3] = {Clock::Mhz25, Clock::Mhz32, Clock::External};
    for (unsigned i = 0; i < 3 && ar.ok(); ++i) {
        const Domain& d = dom_[i];
        if (!d.n) continue;
        // Un domaine actif porte la fraction réduite ups / f que reconfigure() calcule :
        // num et den ne se relisent pas, ils se recalculent (un den forgé de 2^60 gelait
        // runTo, un num de 2^62 débordait t·num).
        const int64_t f = i == 0 ? kOsc25Hz : i == 1 ? kOsc32Hz : extHz_;
        const int64_t g = f > 0 ? gcd64(ups_, f) : 1;
        ar.check(f > 0 && d.clock == uint8_t(kClk[i]) && d.num == ups_ / g && d.den == f / g,
                 "Crossbar domain ratio");
        // Repère : reconfigure() le pose à now_, le repli de runTo l'avance de num unités
        // au plus par tour, et les créneaux sont servis à leur date. Un repère légitime est
        // donc au plus à deux périodes du maître (2·num) avant now_, jamais après. Un
        // repère forgé loin dans le passé ferait traiter des millions de créneaux au
        // premier runTo. Le contrôle ne se calcule que sur une fraction validée : un num
        // forgé de 2^62 ferait déborder 2·num (comportement indéfini, vu par UBSan).
        if (!ar.ok()) break;
        ar.check(!d.words || (d.epoch <= now_ + 65536 && d.epoch >= now_ - 2 * d.num - 65536),
                 "Crossbar domain epoch");
    }
    ar(sndint_); ar(soundint_);
    ar(playHsMaster_); ar(playHsFrame_); ar(recHsFrame_); ar(hsShift_); ar(hsPrimed_);
    ar(monoByte_); ar(playIdle_); ar(playFrameData_); ar(adcL_); ar(adcR_);
    ar(xmitWord_); ar(xmitLoaded_);
    ar(dacL_); ar(dacR_); ar(dacPendL_); ar(xspkon_);
    ar(outL_); ar(outR_);
    // Paires DAC en attente seulement (l'anneau entier pèserait 256 Kio par état).
    std::vector<DacSample> pend;
    if (!ar.loading()) pend = pendingDac();
    ar.objVec(pend, 12, [](StateArchive& a, DacSample& e) { a(e.date); a(e.left); a(e.right); });
    ar.check(pend.size() <= kDacRing, "Crossbar DAC ring");
    // v116 : mémoire du filtre du casque. Un retour arrière reprend un état par trame : la
    // remettre à zéro faisait claquer le son cinquante fois par seconde.
    if (hasHeadphone) {
        for (float& low : headphoneLow_) {
            ar(low);
            ar.check(std::isfinite(low) && std::abs(low) <= 64.0f, "Crossbar headphone filter");
        }
    } else if (ar.loading()) headphoneLow_.fill(0.0f);
    if (ar.loading() && ar.ok()) {
        ringR_ = ringW_ = 0;
        for (const DacSample& e : pend) { ring_[ringW_ & (kDacRing - 1)] = e; ++ringW_; }
        dirty_ = false;
        notified_ = INT64_MIN;
    }
}
