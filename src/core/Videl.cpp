// =============================================================================
//  Videl.cpp — cf. Videl.hpp.
//
//  Sources, par ordre de grade (CLAUDE.md) :
//   [B] Atari, « Falcon specification », 26 août 1992, § 4.4.1-4.4.2 (copie publiée par
//       M. Kropáček, mikrosk.github.io/sparrow/falcon_specification_19920826.html, lue le
//       2026-12-04). Spécification du générateur de timings (VTG) d'avant le VIDEL : les
//       adresses $FF8280-$FF82AC et la sémantique des compteurs y sont celles du VIDEL
//       livré ; les bits de $FF82C0/$FF82C2 et la palette, eux, ont changé (RAMDAC
//       abandonné). N'en sont tirés que les compteurs.
//   [B] Falcon030 Toolkit Developer Documentation v1.1 (1993-02-01), Hardware.12-15 et
//       Video.1 (archive.org rear_atarifalcon030toolkitdeveloperdocumentationv1.1_19930201).
//   [B] Schéma Falcon030 rév. A, feuilles 1 et 3 (sha256 4b376495…) : VID32MHZ = quartz
//       du bus (32,084988 MHz PAL), cf. docs/FALCON_BRINGUP.md § Horloges.
//   [B] MC68030 User's Manual, 3e éd. 1990, § 7.2.1, table 7-5 p. 7-11
//       (extern/datasheets/MC68030_UM_3ed_1990.pdf, sha256 ec2a2e6c…) : un octet écrit est
//       répliqué sur les quatre voies du bus de données.
//   [B] Atari, « Falcon030 Service Guide » C303062-001, 1992 (sha256 05c2d222…), « SG » : § 2.1.4
//       et 2.2.1, page PDF = page imprimée + 6. Document de la machine livrée.
//   [B] Atari, textes PRÉLIMINAIRES de décembre 1991 (publiés par M. Kropáček, techpubs
//       WP/SPARROW) : « Sparrow video chip specification » rév. A5 (VIDEL.A05, 19-12-91),
//       COMBO rév. A7 (COMBO.A07, 19-12-91), « Sparrow Specification » rév. A10
//       (SPARROWS.TXT, 18-12-91), « VTG Cook Book » rév. A2 (COOKBOOK.VTG, 12-12-91).
//   [C] EmuTOS bios/videl.c @ 05285e5 (tables des modes VGA/RGB/TV de TOS 4.04,
//       set_videl_vga, determine_vctl, determine_regc0, vsetrgb).
//   [D] Hatari src/falcon/videl.c @ a03cd7c3 (identique à 36a8acf0), GPL v2 ou ultérieure,
//       (c) the Hatari developers, issu d'ARAnyM. Ses formules citent les documents
//       d'Aura et d'Animal Mine sur le VIDEL (non retrouvés) ; les bordures s'appuient ici
//       sur le Cook Book d'Atari, cf. layout().
//   [D] RTL : apolkosnik/Falcon_MiSTer rtl/falcon/falcon_videl.sv @ 03d7ec28 (sans licence,
//       lu seulement) et dave-1024/falconfpga Falcon030_rtl/hdl/video @ 0a325faf (GPL-3).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST, GPL v3. Parties adaptées de Hatari
//  src/falcon/videl.c (formules des bordures, cf. Videl.hpp) : GPL v2 ou ultérieure,
//  voir packaging/licenses/THIRD-PARTY.txt.
// =============================================================================
#include "core/Videl.hpp"
#include "core/FalconRam.hpp"
#include "util/Env.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <numeric>

#include "core/StateArchive.hpp"
#include "util/Log.hpp"

namespace {

// Couleur STE 12 bits → ARGB8888 : même conversion que Shifter::stColorToArgb
// ([B] STE Developer Addendum, 25 mai 1989, p. PDF 7, sha256 e7797ba8 : le bit faible ajouté est au-dessus de l'ancien
// bit fort ; [D] Hatari conv_st.c:120-124 @ 36a8acf0, de même).
uint32_t steToArgb(uint16_t c) {
    auto ex = [](unsigned c4) -> uint32_t {
        uint32_t v = ((c4 & 0x7u) << 1) | ((c4 & 0x8u) >> 3);
        return v | (v << 4);
    };
    return 0xFF000000u | (ex((c >> 8) & 0xF) << 16) | (ex((c >> 4) & 0xF) << 8) | ex(c & 0xF);
}

void fill(uint32_t* p, int n, uint32_t c) {
    for (int i = 0; i < n; ++i) p[i] = c;
}

}  // namespace

void Videl::reset() {
    // [D] Hatari VIDEL_reset @ a03cd7c3 : palette Falcon par défaut, $FF820E et $FF8264
    // remis à 0 (« some are not initialized by TOS »). [D] La netlist du COMBEL le confirme pour ceux qu'il
    // porte : $FF8200-$FF8203, $FF820D-$FF8211 (docs/COMBEL_NETLIST.md @ v0.1). [F] Le reste des registres
    // n'a pas de valeur de reset documentée ; on part de zéro, sans image ni cadence
    // tant que TOS n'a rien programmé.
    baseHi_ = baseMid_ = baseLo_ = 0;
    sync_ = 0;
    lof_ = 0;
    lwd_ = 0;
    stShift_ = 0;
    stShifter_ = false;
    scroll64_ = scroll65_ = scroll_ = 0;
    scrollPrefetch_ = false;
    spshift_ = 0;
    hreg_.fill(0);
    vreg_.fill(0);
    vco_ = vmd_ = 0;
    counterAdjust_ = 0;
    frame_ = Frame{};
    field_ = 0;
    linesDone_ = 0;
    lineOffset_ = 0;
    latched_ = false;
    latchLine_ = palLine_ = -1;
    palLog_.clear();
    borderStart_ = borderNow_ = 0xFF000000u;
    borderLog_.clear();
    // La palette survit : comme sur ST, rien n'indique qu'un reset la touche ([F]).
}

// -----------------------------------------------------------------------------
//  Décodage du mode
// -----------------------------------------------------------------------------

// [D] Hatari VIDEL_getScreenBpp @ a03cd7c3, même règle dans [C] EmuTOS get_videl_bpp :
// SPSHIFT bit 10 (2 couleurs) > bit 8 (16 bits) > bit 4 (256 couleurs) ; sinon 4 plans
// en mode Falcon, ou la résolution ST si $FF8260 a été écrit après $FF8266.
int Videl::bppOf(const LineMode& m) {
    if (m.spshift & 0x400) return 1;
    if (m.spshift & 0x100) return 16;
    if (m.spshift & 0x010) return 8;
    if (!m.stShifter) return 4;
    return m.stShift == 0 ? 4 : m.stShift == 1 ? 2 : 1;
}

int Videl::bpp() const { return bppOf(shiftMode()); }

// Profondeur seule. deWords en dépend par cyclesPerPixel (VGA) : elle ne doit donc pas passer par
// currentMode, qui appelle deWords.
Videl::LineMode Videl::shiftMode() const {
    LineMode m;
    m.stShift = stShift_;
    m.stShifter = stShifter_;
    m.spshift = spshift_;
    return m;
}

Videl::LineMode Videl::currentMode() const {
    LineMode m = shiftMode();
    m.lwd = lwd_;
    m.fetch = uint16_t(deWords(bppOf(m)));
    m.scroll = scroll_;
    m.prefetch = scrollPrefetch_;
    return m;
}

// Retard d'un accès à la ST-RAM par la lecture vidéo : loi et durée des rafales dans
// core/FalconRam.hpp.
// Dates des rafales d'une ligne. [A] Falcon030 de redpixel, Atari-Forum p486989, p487001, p487008
// (RGB) et captures VGA du même fil, VREQ et DE relevés à 250 Méch/s, 600 lignes par mode, relus le
// 2026-12-28 (docs/BUS_FALCON_MESURES.md, § « Dates des demandes ») :
//   · première demande avant DE : 4,23 µs en 320 pixels RGB, 3,11 en 640, 3,29 en 640 VGA, soit
//     64 + 18 × (horloges par pixel) de l'horloge de base, à une près, en plans comme en 16 bits.
//     [F] Modèle : retard de DE sur HDB (deDelay) et deux pixels, extrapolé aux autres modes,
//     sauf en ST haute sur moniteur monochrome (mesure ci-dessous). HDB n'est pas sondé ;
//   · la deuxième 1,68 à 1,74 µs après, dès que le second tampon est libre : 27 horloges de 16 MHz ;
//   · les suivantes tous les 17 mots longs AFFICHÉS, comptés du début du DE ([B] VIDEL.A05 § 4.1 :
//     un tampon vidé redemande) ; celle d'après la dernière rafale reste sans transfert.
// [F] Service nominal de quatre horloges. [A] En VGA 256 couleurs (redpixel p483849, ID 1 et 2),
// VREQ↑ → RAS0↓ prend 5 à 13 horloges sur la première rafale, parfois 3 sur les suivantes.
// En mode doublé la grille du VIDEL regroupe deux balayages dans une ligne.
int Videl::ramWait16(int halfBusCycle, int ahead, int cycle) const {
    const falcon_ram::Occupation o = ramOccupation(halfBusCycle, ahead, cycle);
    return o.d ? falcon_ram::stall(o.x, o.d, cycle) : 0;
}

falcon_ram::Occupation Videl::ramOccupation(int halfBusCycle, int ahead, int cycle) const {
    if (!beam_ || !frame_.timing.valid) return {};
    int line;
    int64_t pos;
    LineTiming lt;
    if (!locate(beam_(), line, pos, lt)) return {};
    const int copies = frame_.timing.dbl;
    const int length = 2 * lt.cycles, period = length / copies;
    int phase = int(2 * pos + halfBusCycle) + ahead;
    // L'attente cumulée peut franchir la fin de la ligne.
    if (phase >= length) { phase -= length; lt = lineTiming(++line); }
    // Le DE est centré dans la ligne source pour les lignes doublées.
    const int start = 2 * lt.deStart - (copies - 1) * period / 2;
    const int64_t base = lt.clk25 ? kOsc25Hz : 4 * frame_.busHz;
    const int cpp = cyclesPerPixel();
    // [A] redpixel p486145 MONO : VREQ↑ précède DE↑ de 6,500 à 6,508 µs sur 28 603 lignes.
    // Arrondi à 104 horloges du bus à 16 MHz, sans déplacer DE ni en déduire la phase de HDB.
    const bool monoST = monitor_ == Monitor::Mono && stShifter_ && stShift_ == 2 &&
                        cpp == 1 && (vco_ & 0x104) == 0;
    const int lead = monoST ? 104 : base > 0 ? int((deDelay() + 2 * cpp) * (2 * frame_.busHz) / base) : 0;
    int rel = phase - start;
    // Les premières demandes d'un balayage tombent à la fin du précédent.
    if (rel >= period - lead - cycle) {
        rel -= period;
        if (phase - start + lead + cycle >= length) ++line;
    }
    if (!lineDisplayed(line)) return {};
    if (rel >= period - lead - cycle) rel -= period;
    const int y = line - frame_.timing.dispStartLine;
    const LineMode mode = latched_ && latchLine_ == y ? latch_ : currentMode();
    const int longs = int(lineFetch(mode) + 3) / 4;
    if (longs <= 0) return {};
    using namespace falcon_ram;
    const int span = std::min(period, 2 * (lt.deEnd - lt.deStart));
    const int bursts = (longs + kBurstLongs - 1) / kBurstLongs;
    constexpr int kSecondRequest = 27, kRequestToRas = 4;
    // Date de la rafale k, comptée du début du DE.
    auto date = [&](int k) {
        return kRequestToRas + (k == 0 ? -lead : k == 1 ? kSecondRequest - lead
                                                       : int(int64_t(k - 1) * kBurstLongs * span / longs));
    };
    // Dernière rafale commencée au plus `cycle` horloges après l'accès.
    int k = 1 + int(int64_t(std::max(0, rel + cycle - kRequestToRas)) * longs / (int64_t(kBurstLongs) * span));
    k = std::min(k, bursts - 1);
    while (k > 0 && date(k) >= rel + cycle) --k;
    const int n = std::min(kBurstLongs, longs - k * kBurstLongs);
    const uint32_t page = (lineAddress(std::max(y, linesDone_)) + uint32_t(k * kBurstLongs * 4)) & (kPageBytes - 1);
    const int duration = n + kBurstOverhead + (page + uint32_t(n) * 4 > kPageBytes ? kPageBreak : 0);
    return {rel - date(k), duration};
}

// Octets lus pendant le DE et pas d'une ligne affichée à la suivante. [D] Hatari
// ConvGen_ConvertWithoutZoom @ a03cd7c3 : LWD + LOF mots, plus un groupe de bpp mots si le
// défilement fin est actif (lecture anticipée, comme le STE). [B] COMBO rév. A7 § 2.3
// (préliminaire) : même somme, LWD, plus autant de mots que de plans si $FF8264 n'est pas
// nul, puis l'offset en fin de ligne. [D] Hatari VIDEL_VideoRasterHBL
// @ a03cd7c3 (videl.c:701-706) ajoute LWD + LOF tels qu'ils sont à chaque HBL : LOF est donc
// pris à la fin de la ligne, LWD et le défilement avec le mode latché de la ligne.
uint32_t Videl::lineFetch(const LineMode& m) const {
    const int b = bppOf(m);
    const bool prefetch = b < 16 && (m.scroll & 15) != 0 && m.prefetch;
    return uint32_t(2 * (m.fetch + (prefetch ? b : 0)));
}

// Mots lus pendant le DE. La broche DE tombe à HDE, pas après LWD mots ([A] hline) : LWD plus étroit n'arrête pas la
// lecture, qui continue aux adresses suivantes. [D] Netlist du COMBEL (docs/COMBEL_NETLIST.md @ v0.1) : le compteur suit les
// rafales du VIDEL, la largeur ne sert qu'au cumul d'une ligne à l'autre.
// [A] Falcon030 réel, vidéo de TPau65 citée plus bas (doubledFlags), 5 min 18 à 5 min 26 : les motifs d'Enraged couvrent les 384
// pixels du DE, par répétition d'une période de 68. [C] AVENA_DC.PRG n'écrit que des lignes contiguës de 136 octets, LWD = 68.
// Les tables de TOS 4.04 ont un DE de la largeur de LWD, ou de quatre unités de plus ([C], hline) : cet excès-là
// reste sans effet ([F] pixels cachés par la bordure, tranché par une capture). DE plus court que LWD : sans effet ([F], layout).
int Videl::deWords(int bpp) const {
    const int lwd = lwd_ & 0x3FF;
    if (!lwd || monitor_ == Monitor::Mono) return lwd;
    const int half = (hreg_[1] & 0x1FF) + 2, hdb = hreg_[4], div = divider();
    const int len = half + (hreg_[5] & 0x1FF) - ((hdb & 0x1FF) + 1 + deDelay() / div - ((hdb & 0x200) ? half : 0));
    if (len <= 0 || len >= 2 * half) return lwd;                            // registres incohérents, cf. hline
    const int cpp = cyclesPerPixel();
    const int pixels = std::min(len * div / cpp, kMaxWidth);
    const int slack = std::max(16, 4 * div / cpp);
    return pixels > lwd * 16 / bpp + slack ? (pixels * bpp + 15) / 16 : lwd;
}

uint32_t Videl::lineAdvance(const LineMode& m) const {
    const uint32_t stride = lineFetch(m) - uint32_t(2 * (m.fetch - (m.lwd & 0x3FF))) + uint32_t(2 * (lof_ & 0x1FF));
    return frame_.layout.interlace ? 2 * stride : stride;
}

// Base vidéo : chaque ligne commence sur un mot long, dans tous les modes. [B] SG § 2.2.1.1, p. PDF 35 : l'image
// commence « at any even-word boundary ». [D] Netlist du COMBEL (docs/COMBEL_NETLIST.md @ v0.1) : une base ≡ 2 mod 4 lit les
// mêmes mots longs, en même nombre, que la base ≡ 0 ; le bit 1 ne sert qu'au cumul des lignes, d'où `fetchAddress`.
// ≠ [D] Hatari Video_GetScreenBaseAddr @ 36a8acf0, qui aligne sur 2 en 16 bits, sans source.
// [F] Le VIDEL voit aussi l'écriture de la base (VCS actif) et pourrait jeter le premier mot ; tranché par une base ≡ 2
// mod 4 en true color, filmée sur un Falcon.
uint32_t Videl::base() const {
    return (uint32_t(baseHi_) << 16) | (uint32_t(baseMid_) << 8) | (baseLo_ & ~1u);
}
namespace {
constexpr uint32_t fetchAddress(uint32_t a) { return a & 0xFFFFFCu; }
}

// Le compteur prend la base à la première rafale de la trame. [D] Netlist du COMBEL (docs/COMBEL_NETLIST.md @ v0.1) : il ne
// connaît que VINT, HINT et VREQ, et charge la base au premier VREQ qui suit VINT ; une base écrite avant vaut donc pour
// l'image, et le compteur écrit avant est perdu. ≠ [D] Falcon_MiSTer @ 03d7ec28 (repli du compteur vertical) et Hatari
// (VBL). [F] Avance du premier VREQ sur le DE de la première ligne : comptée nulle.
bool Videl::beforeFirstFetch() const {
    if (!frame_.timing.valid || linesDone_ != 0 || !beam_) return false;
    int line = 0;
    int64_t cyc = 0;
    LineTiming lt;
    if (!locate(beam_(), line, cyc, lt)) return false;
    const int first = frame_.timing.dispStartLine;
    return line < first || (line == first && cyc < lt.deStart);
}

// VMD bits 3-2 : horloges de base par pixel, 4, 2 ou 1. [D] Hatari
// Videl_GetPixelCyclesAndDivider @ a03cd7c3. [C] EmuTOS determine_vctl : 40 colonnes
// $00/$04, 80 colonnes $04/$08 selon le moniteur, cohérent avec 320 ou 640 pixels.
// [B] Sparrow Specification rév. A10 (préliminaire), $FF82C2 : pixel à 8 MHz (00), 16 ou
// 12,5 MHz (01), 32 ou 25 MHz (10), soit 4, 2 et 1 horloges.
// True color sur VGA : [D] Falcon_MiSTer rtl/falcon/falcon_videl.sv @ 03d7ec28, d'après la
// table 4.7 de la spécification Falcon de 1992 (prédiviseur 1 en true color, 2 en plans) et
// un logiciel réel : « 124 Beers Later » (Trio, 1994) affiche du 320 × 240 true color avec
// VMD = 1 et les timings VGA de TOS (HHT $C6), ce qui ne donne la ligne VGA de 31,5 kHz
// qu'avec des pixels de deux horloges ; il en tire aussi un 640 × 240 avec VMD bit 3 (une
// horloge). Le pixel vaut donc 2 horloges, 1 si VMD bit 3, et l'unité un pixel. Les modes
// true color de TOS sur VGA (VMD $4 et $5) donnent la même chose qu'avant ; seuls VMD bits
// 3-2 = 00 et 1x changent. ≠ [D] Hatari falcon/videl.c @ 36a8acf0, Videl_GetPixelCyclesAndDivider (4 horloges
// et diviseur 4 pour VMD bits 3-2 = 00).
// [F] Non mesuré sur un Falcon.
int Videl::cyclesPerPixel() const {
    if (monitor_ == Monitor::Vga && bpp() == 16) return (vmd_ & 8) ? 1 : 2;
    const unsigned v = vmd_ & 0xC;
    return v == 0 ? 4 : v == 4 ? 2 : 1;
}

// Horloges de base par unité du compteur horizontal.
// [C] Tables de TOS 4.04 reprises par EmuTOS : en mode compatible ST, HHT vaut $17 (VGA),
// $3E (RGB/TV) ou $1A (moniteur mono), pour des lignes de 31,47 kHz, 15,6 kHz et
// 35,7 kHz. Ces fréquences ne s'obtiennent qu'avec 16 horloges par unité : 2 × 25 × 16 =
// 800 horloges à 25,175 MHz, 2 × 64 × 16 = 2 048 et 2 × 28 × 16 = 896 à 32 MHz.
// ≠ [D] Hatari @ a03cd7c3, qui teste le VGA avant le mode ST et prend 2 : ses modes
// compatibles VGA sortent alors à 480 Hz, ramenés par défaut à 50 Hz (video.c:4504-4521).
// Hors mode ST : [D] Hatari videl.c:174-187 @ 36a8acf0, VGA 4 si VMD bits 3-2 = 0, sinon 2 ; RGB et TV : une unité par
// pixel. [B] Spécification du VIDEL rév. A5 § 4.6 : « In VGA the programmable counters are
// defined on a two pixel resolution » ; [B] VTG Cook Book rév. A2 : VCK = 12,5 MHz en VGA
// (deux horloges de 25,175 MHz), VCK = horloge pixel sur les autres moniteurs. Les tables de TOS le confirment : 2 × 200 × 2 = 800 horloges à 25,175 MHz en
// VGA, 2 × 256 × 4 = 2 048 à 32 MHz en RGB 320 pixels.
// [F] Le cas d'un $FF8260 écrit alors que les timings Falcon sont chargés n'est pas
// documenté. Falcon_MiSTer garde alors l'unité Falcon (HHT ≥ $50) ; tranché par une
// mesure de la fréquence ligne sur le fer.
int Videl::divider() const {
    if (stShifter_) return 16;
    if (monitor_ == Monitor::Vga) return bpp() == 16 ? cyclesPerPixel() : (vmd_ & 0xC) == 0 ? 4 : 2;
    return cyclesPerPixel();
}

// [D] Hatari VIDEL_Get_VFreq @ a03cd7c3 : VCO bit 2 = 25,175 MHz, sinon 32 MHz. [C] EmuTOS
// determine_regc0 : $186 sur VGA, $181/$183/$081/$083 sur RGB/TV, $080 en mono.
// [B] Schéma rév. A feuilles 1 et 3 : l'horloge « 32 MHz » du VIDEL est VID32MHZ, issue du
// quartz du bus (32,084988 MHz PAL, 32,215905 MHz NTSC) : quatre fois l'unité du Scheduler.
int64_t Videl::baseHz(int64_t busHz) const {
    return (vco_ & 4) ? kOsc25Hz : 4 * busHz;
}

uint16_t Videl::reg16(unsigned off) const {
    return uint16_t((read8Const(off) << 8) | read8Const(off + 1));
}

// -----------------------------------------------------------------------------
//  Image : zone active et bordures
// -----------------------------------------------------------------------------
Videl::Layout Videl::layout() const {
    Layout L;
    L.bpp = bpp();
    L.dbl = (vmd_ & 1) ? 2 : 1;
    L.interlace = (vmd_ & 2) != 0;
    // [D] Hatari VIDEL_getScreenWidth @ a03cd7c3 : largeur = $FF8210 × 16 / bpp ; [C] EmuTOS
    // get_videl_width, idem.
    // Plus large si HDE prolonge le DE : cf. deWords.
    L.xsize = deWords(L.bpp) * 16 / L.bpp;
    // [B] Spécification Falcon 1992 § 4.4.2 : registres verticaux en demi-lignes.
    // [D] Hatari videl.c:850 @ 36a8acf0 (VIDEL_getScreenHeight) et [C] EmuTOS get_videl_height : hauteur = VDE − VDB,
    // divisée par 2 hors entrelacé (VMD bit 1) puis par 2 en lignes doublées (VMD bit 0).
    const int vbb = vreg_[2] & 0x7FF, vbe = vreg_[3] & 0x7FF;
    const int vdb = vreg_[4] & 0x7FF, vde = vreg_[5] & 0x7FF;
    int ysize = vde > vdb ? vde - vdb : 0;
    int top = std::max(0, vdb - vbe), bottom = std::max(0, vbb - vde);
    if (!L.interlace) { ysize >>= 1; top >>= 1; bottom >>= 1; }
    if (L.dbl == 2) { ysize >>= 1; top >>= 1; bottom >>= 1; }
    L.ysize = ysize;

    // Bordures latérales. [B] Spécification 1992 § 4.4.2 : HBE et HBB bornent le blanking
    // dans la première et la seconde demi-ligne : la fenêtre visible du moniteur va de
    // HBE à HHT + 2 + HBB unités. HDB et HDE bornent le Display Enable ; HDB porte un bit
    // de demi-ligne (bit 9 sur le VIDEL). Bordure gauche : [D] Hatari VIDEL_getScreenWidth
    // @ a03cd7c3, décalage du pipeline entre DE et premier pixel, en horloges de base
    // divisées par le diviseur ; confirmé par le Cook Book, plus bas.
    // ≠ Hatari : (1) Hatari divise des UNITÉS par les horloges par pixel ; une unité vaut
    // diviseur / (horloges par pixel) pixels. (2) Bordure droite : le reste de la fenêtre
    // visible après la zone active, et non la formule de Hatari tirée de HDE, qui laisse
    // 16 pixels de trop ou de moins sur les modes compatibles RGB (tables de TOS 4.04,
    // selftest tests/videl_logic.cpp). Résultats : VGA 640 × 480 0 + 640 + 0, RGB
    // 320 × 200 40 + 320 + 60 = 420, le même 420 en overscan (8 + 384 + 28), VGA ST basse
    // 8 + 320 + 8 = 336. [F] HDE n'agit que s'il prolonge LWD (deWords ; Hatari et Falcon_MiSTer : jamais) :
    // un DE raccourci par HDE devrait laisser la couleur de bordure ; tranché par une capture.
    // Monochrome : aucune bordure. [B] VTG Cook Book rév. A2 (préliminaire), exemple 2 (STE
    // mono 640 × 400) : HBB = HBE = VBB = VBE = 0, aucun blanking ; HDB (527) et HDE (12) y
    // bornent pourtant le DE. Ils n'agissent ici que sur sa date (hline), pas sur l'image,
    // comme chez Hatari (grade D).
    // Terme fixe du décalage : 64 horloges de base en mode Falcon, 128 en mode ST chez Hatari ;
    // [D] Falcon_MiSTer rtl/falcon/falcon_videl.sv @ 03d7ec28 y ajoute 64 quand le bit 8 de
    // VCO est à 0. [B] Sparrow Specification rév. A10 (préliminaire), $FF82C0 bit 8 : à 0
    // « 4us Burst Time », à 1 2 µs ; soit 128 et 64 horloges de 32 MHz. TOS pose ce bit dans
    // tous ses modes sauf les modes compatibles ST sur RGB/TV
    // ($081/$083) et le mono ($080, sans bordure) : seuls les premiers bougent, de 64
    // horloges vers la droite (16 pixels en ST basse).
    // [B] VTG Cook Book rév. A2 (Atari, E. Dariel, 12-12-91, publié par M. Kropáček,
    // mikrosk.github.io/sparrow techpubs WP/SPARROW/COOKBOOK.VTG), § 5 et tableau 1 : HDB =
    // e − retard, le retard entre HDB et le début du DE valant d1 + d2 + d3 + 1 unité, avec
    // d1 = 2 ou 4 µs « for enabling the first two video bursts » (64 ou 128 horloges de 32 MHz),
    // d2 = 16 pixels (registre de défilement ; 2 µs en mode ST), d3 = 128 / bpp pixels (« 8
    // words » du pipeline, 0 en true color) ; HDE = d − fd − d3 : le DE finit d3 après HDE.
    // Ce tableau redonne exactement les décalages de Hatari en true color et en mode ST (17 et
    // 21 unités de 2 MHz en ST basse, colonnes 2 et 4 µs), mais 16 pixels et non 18 en
    // plans Falcon, où d3 compte 2 pixels de plus que le Cook Book. [A] Falcon030 de redpixel,
    // Atari-Forum p486989, p487001 et p487008, relu le 2026-12-28 : entre DE et l'image, 19 pixels en
    // 256 couleurs et 1 en True Color, soit 18 d'écart ; ces 18 pixels sont aussi l'écart des HDB
    // de TOS ([C] $1C et $2E), et l'image tombe au même point des deux modes, 14,952 µs après
    // HSYNC. NeoST suivait le Cook Book jusque-là, 2 pixels trop à gauche. [C] En 16 couleurs les
    // HDB de TOS donnent 34 pixels, 128 / 4 + 2. Les deux
    // colonnes d1 et le choix de TOS (bit 8 posé partout sauf en ST compatible RGB/TV, où seul
    // le retard de 4 µs remplit LWD) rattachent le bit 8 de VCO à la rafale de 2 µs : [B]+[C]
    // pour le terme de 64 horloges comme pour le nom du bit ([C] mêmes « 4us Burst » et « 2us
    // Burst » dans le diagnostic d'Atari, techpubs WP/SPARROW/DIAGS/VIDEO.S). [F] Le Cook Book précède le VIDEL
    // livré (« examples … not tested yet ») ; non mesuré sur un Falcon.
    if (monitor_ != Monitor::Mono) {
        const int cyc = cyclesPerPixel(), div = divider();
        const int ppu = std::max(1, div / cyc);
        const int half = (hreg_[1] & 0x1FF) + 2;
        const int hbb = hreg_[2] & 0x1FF, hbe = hreg_[3] & 0x1FF;
        const int hdb = hreg_[4] & 0x1FF;
        const int pipeline = pipelinePixels(L.bpp);
        const int hdbOff = (deDelay() + pipeline * cyc) / div + 1;
        const int left = hdb - hbe + hdbOff - ((hreg_[4] & 0x200) ? half : 0);
        const int window = (half + hbb - hbe) * ppu;
        // [F] HHT non programmé (moins de 8 unités, mise sous tension) ou fenêtre plus étroite
        // que la zone active : pas de bordure plutôt qu'une marge arbitraire.
        if (half >= 10 && window >= L.xsize) {
            L.left = std::max(0, left) * ppu;
            L.right = std::max(0, window - L.left - L.xsize);
        }
        if (vbb - vbe >= vde - vdb) {
            L.top = top;
            L.bottom = bottom;
        }
    }
    // Limite de présentation : on rogne les bordures, puis la zone active.
    L.xsize = std::min(L.xsize, kMaxWidth);
    L.ysize = std::min(L.ysize, kMaxHeight);
    if (int over = L.left + L.xsize + L.right - kMaxWidth; over > 0) {
        const int r = std::min(over, L.right); L.right -= r; over -= r;
        L.left -= std::min(over, L.left);
    }
    if (int over = L.top + L.ysize + L.bottom - kMaxHeight; over > 0) {
        const int b = std::min(over, L.bottom); L.bottom -= b; over -= b;
        L.top -= std::min(over, L.top);
    }
    L.width = L.left + L.xsize + L.right;
    L.height = L.top + L.ysize + L.bottom;
    // [D] Hatari videl.c:1004 @ 36a8acf0 ne dessine rien sous 32 × 32. Ici : au moins un pixel.
    L.valid = L.xsize >= 1 && L.ysize >= 1;
    return L;
}

// -----------------------------------------------------------------------------
//  Cadence
// -----------------------------------------------------------------------------
// [B] Spécification Falcon 1992 § 4.4.2 : HHT = unités par demi-ligne (exemple VGA :
// « HHT = 410/2 − 2 » : une demi-ligne dure HHT + 2 unités) ; VFT = demi-lignes par trame
// ou par champ moins une, impaire hors entrelacé ; le compteur vertical compte les
// demi-lignes et repart à VFT. [D] Hatari VIDEL_Get_VFreq @ a03cd7c3 : même 2 × (HHT + 2).
// Contrôle sur les tables de TOS 4.04 ([C]) : VGA 2 × 200 unités × 2 horloges à
// 25,175 MHz = 31,47 kHz, VFT $419 → 525 lignes, 59,94 Hz ; RGB PAL 2 × 256 × 4 à
// 32,085 MHz = 15,67 kHz, VFT $271 → 313 lignes, 50,06 Hz, c'est-à-dire exactement la
// trame 50 Hz du ST (512 cycles × 313).
// Modèle NeoST : une ligne NeoST est une ligne SOURCE (deux lignes du moniteur en mode
// doublé), afin que le Timer B compte les lignes de l'image comme sur ST. [D] falconfpga
// @ 0a325faf fournit un DE par ligne native, Falcon_MiSTer @ 03d7ec28 un tic
// Timer B par ligne source. [F] Ligne du doublé qui porte le DE : la première ici
// (falconfpga) ; Falcon_MiSTer prend la seconde. Tranché par une mesure du Timer B.
// Les trames dont le nombre de lignes n'est pas entier (entrelacé : 312,5 ; doublé VGA :
// 262,5) alternent l'arrondi inférieur et supérieur d'une trame à l'autre.
// [F] Cycles par ligne arrondis au cycle du bus (VGA : 254,89 → 255, soit 0,04 %).
// [F] Origine horizontale de la ligne NeoST, donc date du HBL : milieu de l'intervalle
// hors DE. [B] SG § 2.2.1.6, p. PDF 38 : HINT- (broche 101) est le « horizontal display enable
// signal used for Hsync interrupt generation » : le HBL suit donc le DE horizontal, mais le
// guide ne dit pas quel front interrompt ; tranché par une mesure du HBL sur un Falcon.
// Retard de la broche DE sur HDB, en horloges de base. [B] VTG Cook Book rév. A2 § 5 : d1, 2 ou 4 µs
// selon le bit 8 de VCO, puis d2, 16 pixels (2 µs en mode ST). [A] cf. hline.
int Videl::deDelay() const {
    return ((vco_ & 0x100) ? 64 : 128) + (stShifter_ ? 64 : 16 * cyclesPerPixel());
}

// Pixels entre la broche DE et l'image, hors le pixel de sortie commun à tous les modes (sources : layout).
int Videl::pipelinePixels(int bpp) const { return bpp > 0 && (bpp < 16 || stShifter_) ? 128 / bpp + 2 : 0; }

// Partie horizontale : longueur de ligne et DE, d'après les registres du moment.
Videl::HLine Videl::hline(int64_t busHz, int dbl) const {
    HLine h;
    const int64_t bhz = baseHz(busHz);
    h.div = divider();
    h.cpp = cyclesPerPixel();
    h.clk25 = (vco_ & 4) != 0;
    const int half = (hreg_[1] & 0x1FF) + 2;
    h.units = 2 * half;
    h.half = half;
    h.hbb = hreg_[2] & 0x1FF;
    h.hbe = hreg_[3] & 0x1FF;
    if (busHz <= 0 || bhz <= 0) return h;
    h.uc = double(h.div) * double(busHz) / double(bhz);
    h.cycles = int(std::llround(h.units * dbl * h.uc));
    h.valid = h.units >= 8 && h.cycles >= 32 && h.cycles <= 4096;
    // DE horizontal, en unités depuis le début de la première demi-ligne. [B] Spécification
    // 1992 : HDB = compte − 1 où l'affichage commence ; HDE = compte où il finit. [D] Hatari videl.c:817-821 @ 36a8acf0 :
    // HDE dans la seconde demi-ligne, HDB dans la première sauf bit 9 (seconde demi-ligne
    // de la ligne précédente).
    // La broche DE monte après d1 + d2 (deDelay), et tombe à HDE. [A] Falcon030 de redpixel,
    // Atari-Forum p486989, p487001, p487008, 37 000 lignes relues le 2026-12-28 : DE dure 320 ou
    // 640 pixels exactement, et monte 33 unités (320) ou 49 (640) après HDB, HSS programmé selon TOS
    // ([C]) et HSYNC pris pour origine. [C] Les tables de TOS 4.04 donnent ainsi un DE de la largeur
    // affichée (selftest « DE = largeur affichée »), sauf en VGA à 2 couleurs et en True Color, plus larges de
    // 4 unités (3 pour le mode $0010). Avant le 2026-12-28 le DE partait de HDB : 352 unités pour 320 pixels en 256 couleurs.
    const int hdb = hreg_[4];
    h.start = (hdb & 0x1FF) + 1 + deDelay() / h.div - ((hdb & 0x200) ? half : 0);
    const int end = half + (hreg_[5] & 0x1FF);
    h.len = end - h.start;
    if (h.len <= 0 || h.len >= h.units) h.len = h.units * 3 / 4;   // [F] DE incohérent
    return h;
}

Videl::Timing Videl::timing(int64_t busHz, int field) const {
    Timing t;
    const int64_t bhz = baseHz(busHz);
    const int div = divider();
    const int half = (hreg_[1] & 0x1FF) + 2;
    t.unitsPerLine = 2 * half;
    t.halfLines = (vreg_[1] & 0x7FF) + 1;
    t.dbl = (vmd_ & 1) ? 2 : 1;
    t.interlace = (vmd_ & 2) != 0;
    if (busHz <= 0 || bhz <= 0) return t;
    const HLine h = hline(busHz, t.dbl);
    t.unitCycles = h.uc;
    t.cyclesPerLine = h.cycles;
    const int per = 2 * t.dbl;                      // demi-lignes par ligne NeoST
    t.linesPerFrame = (t.halfLines + ((field & 1) ? per - 1 : 0)) / per;
    t.lineHz = double(bhz) / (double(div) * t.unitsPerLine);
    t.fieldHz = 2.0 * t.lineHz / t.halfLines;
    t.valid = h.valid && t.linesPerFrame >= 32 && t.linesPerFrame <= 2048;
    if (!t.valid) return t;

    const int vdb = vreg_[4] & 0x7FF, vde = vreg_[5] & 0x7FF;
    t.dispStartLine = std::min(vdb / per, t.linesPerFrame);
    t.displayLines = vde > vdb ? (vde - vdb) / per : 0;
    t.displayLines = std::min(t.displayLines, t.linesPerFrame - t.dispStartLine);

    const int lineUnits = t.unitsPerLine * t.dbl;
    const int margin = (lineUnits - h.len) / 2;
    t.lineStartCycle = int(std::llround(margin * t.unitCycles));
    t.lineEndCycle = std::min(t.cyclesPerLine - 1, int(std::llround((margin + h.len) * t.unitCycles)));
    if (t.lineEndCycle <= t.lineStartCycle) t.lineEndCycle = t.lineStartCycle + 1;
    return t;
}

// -----------------------------------------------------------------------------
//  Grille ligne à ligne
// -----------------------------------------------------------------------------
// Prise d'effet de HHT et HDB, de l'horloge (VCO bit 2) et de la
// largeur de pixel (VMD bits 3-2, diviseur et unité qui en découlent) : au début de chaque
// ligne. [D] Falcon_MiSTer rtl/falcon/falcon_videl.sv @ 03d7ec28 (en-tête et bloc
// « latch the line parameters ») : « All horizontal registers and the mode are latched at the
// start of each line, so CPU writes never glitch sync/blank/DE inside a line » ; y sont
// latchés à chaque fin de ligne VCO bit 2, la profondeur, la largeur de pixel, l'unité, HHT,
// HBB, HBE, HSS, HDB, la banque, le défilement et LWD. [D] Hatari @ a03cd7c3 n'a pas de
// grille : VIDEL_renderScreen et la fréquence (VIDEL_Get_VFreq) sont pris à la VBL. Aucune
// source [A]/[B] ne date la prise d'effet.
// Pris aussi à chaque ligne (format v81, cf. « Registres verticaux ») : HBB, HBE (fenêtre
// visible de la ligne) et LWD (durée du DE) ; VFT, VBB, VBE, VDB, VDE comparés au début de
// chaque ligne. VMD bit 0 posé en cours de trame : cf. doubledFlags. Restent pris à la trame : VMD bits 0-1 (doublage, entrelacé ; [D] Falcon_MiSTer
// @ 03d7ec28 les latche aussi à la trame pour la lecture, fr_dbl et fr_ilace) et la géométrie de l'image
// (Videl::layout). HDE est relu à chaque ligne et ne compte que s'il prolonge LWD (deWords).
// Modèle NeoST de la ligne :
//  - l'origine d'une ligne NeoST est décalée du début vrai de la ligne (compteur horizontal à
//    0) d'un écart fixé à la trame : (début du DE − marge) unités de la trame, la marge étant
//    celle de Videl::timing (DE centré dans la ligne de la trame). [F] Latch à l'origine de la
//    ligne NeoST, et non au début vrai : une écriture faite entre les deux vaut une ligne plus
//    tôt que sur le FPGA ;
//  - longueur : 2 × (HHT + 2) unités × doublage, de la ligne ;
//  - début du DE : sa position dans le compteur de la ligne (HDB), moins l'écart ;
//  - durée d'un pixel : celle de la trame × (horloges par pixel / horloge de base) de la ligne
//    sur celles de la trame ; le DE dure la largeur de la zone active (LWD) en pixels de la
//    ligne, comme le de_len de Falcon_MiSTer : HDE ne change une ligne que s'il la prolonge au-delà de LWD (deWords).
// Une ligne dont les registres ne décrivent pas une ligne plausible (HHT en cours d'écriture :
// moins de 8 unités, ou hors de 32 … 4 096 cycles) garde la cadence de la précédente ([F]).
// L'image garde la géométrie de la trame : la ligne y est posée au temps, chaque pixel de
// l'image prenant le pixel de la ligne balayé à son instant (au plus proche, en début de
// pixel). Une trame dont aucune ligne ne change rend exactement l'image d'avant.
int Videl::startLine(int line) {
    const Timing& t = frame_.timing;
    if (!t.valid || lines_.empty()) return t.cyclesPerLine;
    if (line <= 0 || std::size_t(line) >= kMaxLines) return lineTiming(line).cycles;
    while (lines_.size() < std::size_t(line)) lines_.push_back(lineTiming(int(lines_.size())));
    lines_.resize(std::size_t(line));
    LineTiming l = lines_.back();                   // repli : la cadence de la ligne précédente
    // La grille est celle des lignes latchées : la ligne suit la précédente. La Machine en
    // tient le même compte (HBL à la fin de chaque ligne, longueur rendue ici).
    l.start = int32_t(int64_t(l.start) + l.cycles);
    const HLine h = hline(frame_.busHz, t.dbl);
    if (h.valid) {
        l.cycles = h.cycles;
        l.units = h.units * t.dbl;
        l.div = h.div;
        l.clk25 = h.clk25;
        const double ucf = t.unitCycles;
        double de;
        if (h.uc == ucf) de = double(frame_.refMargin + h.start - frame_.refStart) * h.uc;
        else de = double(h.start) * h.uc - double(frame_.refStart - frame_.refMargin) * ucf;
        int ds = int(std::llround(de));
        // Pixel : horloges par pixel sur l'horloge de base, rapportées à la trame.
        const int64_t bhzF = frame_.refClk25 ? kOsc25Hz : 4 * frame_.busHz;
        const int64_t bhzL = h.clk25 ? kOsc25Hz : 4 * frame_.busHz;
        int64_t num = int64_t(h.cpp) * bhzF, den = int64_t(frame_.refCpp) * bhzL;
        const int64_t g = std::gcd(num, den);
        if (g > 0) { num /= g; den /= g; }
        l.pixNum = int32_t(num);
        l.pixDen = int32_t(den);
        const int64_t deLenF = t.lineEndCycle - t.lineStartCycle;
        // Largeur du DE : LWD de la ligne ([D] Falcon_MiSTer @ 03d7ec28, de_len tiré de
        // lt_lwd latché au début de chaque ligne), en pixels de la ligne.
        const int xsF = frame_.layout.xsize;
        const int xsL = linePixels();
        l.pixels = xsF > 0 ? xsL : 0;
        const int64_t pn = xsF > 0 ? int64_t(xsL) : 1, pd = xsF > 0 ? int64_t(xsF) : 1;
        int de1 = ds + int((deLenF * num * pn + den * pd / 2) / (den * pd));
        // [F] DE qui déborderait de la ligne NeoST : rogné à la ligne.
        ds = std::clamp(ds, 0, l.cycles - 2);
        de1 = std::clamp(de1, ds + 1, l.cycles - 1);
        l.deStart = ds;
        l.deEnd = de1;
        visibleWindow(h, l);
    }
    l.flags = doubledFlags(verticalFlags(line), lines_.back().flags);
    lines_.push_back(l);
    // DIAG (NEOST_VIDEL_LINE_TRACE=1) : lignes latchées qui diffèrent de la trame.
    static const bool dbg = neost::env::get("NEOST_VIDEL_LINE_TRACE") != nullptr;
    if (dbg && !lineIsFrame(l))
        neost::log::err("[VLINE] line=%d cycles=%d (frame %d) de=%d-%d (frame %d-%d) pix=%d/%d hht=%03x vmd=%x vco=%x st=%d\n",
                     line, l.cycles, t.cyclesPerLine, l.deStart, l.deEnd, t.lineStartCycle, t.lineEndCycle,
                     l.pixNum, l.pixDen, hreg_[1], vmd_, vco_, int(stShifter_));
    return l.cycles;
}

Videl::LineTiming Videl::lineTiming(int line) const {
    const Timing& t = frame_.timing;
    if (lines_.empty() || line < 0) {
        LineTiming l;
        l.start = int32_t(int64_t(line) * t.cyclesPerLine);
        l.cycles = t.cyclesPerLine;
        l.deStart = t.lineStartCycle;
        l.deEnd = t.lineEndCycle;
        l.units = t.unitsPerLine * t.dbl;
        l.div = divider();
        l.clk25 = (vco_ & 4) != 0;
        l.pixels = frame_.layout.xsize;
        if (!lines_.empty()) { l = lines_.front(); l.start = int32_t(int64_t(line) * l.cycles); }
        l.flags = t.valid ? verticalFlags(line) : kLineDisplay;
        return l;
    }
    if (std::size_t(line) < lines_.size()) return lines_[std::size_t(line)];
    // Ligne à venir : la cadence de la dernière latchée, les drapeaux des registres du moment.
    LineTiming l = lines_.back();
    l.start = int32_t(l.start + int64_t(line - int(lines_.size()) + 1) * l.cycles);
    l.flags = verticalFlags(line);
    return l;
}

// Registres verticaux comparés au compteur et fenêtre visible horizontale, ligne à ligne.
// [D] Falcon_MiSTer rtl/falcon/falcon_videl.sv @ 03d7ec28 : VFC (demi-lignes) comparé en
// direct à VFT (repli du compteur à chaque demi-ligne), à VDB/VDE au HDB de la ligne (ligne
// affichée), à VBB/VBE au début de la ligne (ligne effacée) et à VSS (synchro) ; HBB, HBE,
// HSS, HDB et LWD latchés au début de chaque ligne, l'effacement coupant aussi les pixels du
// DE hors de [HBE, HHT + 2 + HBB). [B] Atari, « Sparrow video chip specification » rév. A5
// (19-12-91) § 1 : le VIDEL reprend du COMBO du STE les « Horizontal DE/Blank counter » et
// « Vertical DE/Blank counter » ; ni elle ni le VTG Cook Book rév. A2 (12-12-91) ne parlent
// d'un registre tampon ni d'une prise d'effet différée. Ce silence ne prouve pas la
// comparaison en direct : la date de prise d'effet reste [D] Falcon_MiSTer @ 03d7ec28, [F] sur le fer.
// [D] Hatari @ a03cd7c3 prend tout à la VBL. Modèle NeoST, à la granularité de la ligne :
//  - ligne affichée : VDB ≤ compteur < VDE pris au début de chaque ligne, en lignes NeoST
//    (vdb / (2 × doublage) comme Videl::timing). Pilote le Timer B (Shifter::
//    liveLineDisplayed) et le rendu : une ligne de la fenêtre de la trame qui n'est plus
//    affichée prend la couleur de bordure et n'avance pas le compteur vidéo ;
//  - ligne effacée : hors de la fenêtre VBE … VBB de Videl::layout, prise au début de la
//    ligne : noire ;
//  - VFT : la trame finit dès que le compteur atteint VFT (Machine::onHbl, au début de
//    chaque ligne : liveLinesPerFrame) ;
//  - HBE, HBB : fenêtre visible de la ligne, noire au-dehors, DE compris ;
//  - LWD : durée du DE de la ligne (startLine).
// Restent [F], tranchés par une capture sur un Falcon : granularité de la demi-ligne (une
// écriture de VFT, VBB ou VBE prend effet ici au début de la ligne NeoST suivante) ; une
// ligne qui devient affichée hors de la fenêtre de la trame compte pour le Timer B mais
// n'est pas dessinée (l'image garde la géométrie de la trame) ; une écriture de VFT pendant
// la dernière ligne ne prolonge plus la trame ; VSS ne donne que la VBL et HSS n'a pas d'effet (NeoST ne
// modélise pas la date du HBL dans la ligne) ; l'effacement à l'intérieur de
// l'affichage décrit par des registres FIXES (VBB < VDE, curtain de « 124 Beers Later »
// selon Falcon_MiSTer) n'est pas modélisé : layout() montre alors tout l'affichage.
int Videl::linePixels() const {
    const int b = bpp();
    return b > 0 ? std::min(deWords(b) * 16 / b, kMaxWidth) : 0;
}

double Videl::unitToCycle(const HLine& h, double u) const {
    // Même règle que le début du DE dans startLine : origine de la ligne NeoST décalée du
    // début vrai de (refStart − refMargin) unités de la trame.
    const double ucf = frame_.timing.unitCycles;
    if (h.uc == ucf) return (double(frame_.refMargin - frame_.refStart) + u) * h.uc;
    return u * h.uc - double(frame_.refStart - frame_.refMargin) * ucf;
}

void Videl::visibleWindow(const HLine& h, LineTiming& l) const {
    l.visStart = int32_t(std::llround(unitToCycle(h, h.hbe)));
    l.visEnd = int32_t(std::llround(unitToCycle(h, h.half + h.hbb)));
    l.hStart = int32_t(std::llround(unitToCycle(h, 0)));
    l.hEnd = int32_t(std::llround(unitToCycle(h, 2 * h.half)));
}

int32_t Videl::verticalFlags(int line) const {
    const Timing& t = frame_.timing;
    const int per = 2 * std::max(1, t.dbl);
    const int vbb = vreg_[2] & 0x7FF, vbe = vreg_[3] & 0x7FF;
    const int vdb = vreg_[4] & 0x7FF, vde = vreg_[5] & 0x7FF;
    const int ds = vdb / per, dn = vde > vdb ? (vde - vdb) / per : 0;
    int32_t f = (line >= ds && line < ds + dn) ? kLineDisplay : 0;
    if (monitor_ == Monitor::Mono) return f;            // aucune bordure (cf. layout)
    // Fenêtre visible verticale. Registres de la trame : celle de layout(), qui montre tout
    // l'affichage quand VBE … VBB est plus court que lui. Registres changés en cours de
    // trame : la fenêtre VBE … VBB des registres du moment, qui coupe aussi l'affichage
    // ([D] Falcon_MiSTer @ 03d7ec28 : ligne effacée si VFC ≥ VBB au début de la ligne).
    const bool asFrame = vbb == frame_.vbb && vbe == frame_.vbe && vdb == frame_.vdb && vde == frame_.vde;
    if (asFrame && vbb - vbe < vde - vdb) return f;
    const int top = std::max(0, vdb - vbe) / per, bottom = std::max(0, vbb - vde) / per;
    if (line < ds - top || line >= ds + dn + bottom || (!asFrame && line * per >= vbb)) f |= kLineBlank;
    return f;
}

// Doublement ($FF82C2 bit 0) posé après le début d'une trame qui ne double pas : les lignes affichées vont par paires,
// la seconde relit l'adresse de la première, et le Timer B compte une ligne par paire.
// [A] Vidéo d'un Falcon030 réel (TPau65, « Atari Falcon 030, Enraged demo by Avena & Digital Chaos (Real Hardware) »,
// youtube.com/watch?v=Jes9K8n7sYs, 1 min 33 à 2 min) : plasma centré, moitiés haute et basse de même hauteur.
// [C] AVENA_DC.PRG : la VBL pose 1 ($108688) et 60 en compte du Timer B ; le gestionnaire ($1086C6) pose 0 puis
// écrit l'adresse des 120 lignes du bas une à une. Le haut doit donc durer 120 lignes pour 60 comptes.
// [F] La paire commencée se termine, même si le bit retombe. Trame prise doublée dont le bit retombe : reste doublée.
// Le HBL garde une interruption par ligne du moniteur. À trancher sur Falcon : dates de HINT et TBI autour de l'écriture.
int32_t Videl::doubledFlags(int32_t flags, int32_t previous) const {
    if (!(flags & kLineDisplay) || frame_.timing.dbl != 1) return flags;
    if ((previous & kLinePair) && (previous & kLineDisplay)) return flags | kLineRepeat;
    return (vmd_ & 1) ? flags | kLinePair : flags;
}

bool Videl::lineCounted(int line) const {
    if (!lineDisplayed(line)) return false;
    if (lines_.empty() || line < 0) return true;
    const int last = int(lines_.size()) - 1;
    int32_t f = lines_[std::size_t(std::min(line, last))].flags;
    for (int i = last + 1; i <= line; ++i) f = doubledFlags(verticalFlags(i), f);
    return !(f & kLineRepeat);
}

bool Videl::lineDisplayed(int line) const {
    const Timing& t = frame_.timing;
    if (!t.valid || lines_.empty()) return line >= t.dispStartLine && line < t.dispStartLine + t.displayLines;
    if (line >= 0 && std::size_t(line) < lines_.size()) return (lines_[std::size_t(line)].flags & kLineDisplay) != 0;
    return (verticalFlags(line) & kLineDisplay) != 0;
}

int Videl::liveLinesPerFrame(int cur) const {
    const Timing& t = frame_.timing;
    if (!t.valid) return t.linesPerFrame;
    const int per = 2 * std::max(1, t.dbl);
    const int halfLines = (vreg_[1] & 0x7FF) + 1;
    const int n = (halfLines + ((field_ & 1) ? per - 1 : 0)) / per;
    return std::clamp(n, cur + 1, std::max(cur + 1, int(kMaxLines) - 1));
}

// VBL : au début de la première ligne du champ où le compteur vertical atteint VSS, le début de la synchro verticale.
// [B] Schémas Falcon030 rév. A f. 3 et rév. L f. 4 (SG p. PDF 158) : l'entrée VINT du COMBEL (broche 34) vient de VSYNC
// (broche 6 du VIDEL) par R50, 33 Ω ; la sortie VINT- (broche 97), « vertical display enable signal used for Vsync
// interrupt generation » (SG § 2.2.1.6, p. PDF 38), y est en l'air.
// [D] Netlist du COMBEL (docs/COMBEL_NETLIST.md @ v0.1) : l'interruption part du front descendant de VINT ; synchro active à
// l'état bas, donc VSS. ≠ [D] Falcon_MiSTer rtl/falcon/falcon_videl.sv:97-98 et :778 @ 03d7ec28 (VBB) et Hatari
// src/video.c:5041-5084 @ 36a8acf0 (début de la trame).
// La base, elle, n'est prise qu'à la première rafale (beforeFirstFetch) : un gestionnaire de VBL qui écrit la base, LOF
// et le défilement fin les voit donc pris ensemble à l'image suivante. [C] Sonolumineszenz 1.2 (Avena, gestionnaire
// $17EB74) et Electric Night (Dune, $193BA) le supposent (docs/CASE_STUDIES.md, « Sonolumineszenz et Electric Night »).
// [F] Comparé au début de la ligne NeoST (source, `per` demi-lignes) et non à la
// demi-ligne ; date exacte dans la ligne (ici le début de la ligne NeoST) non mesurée.
bool Videl::vblAtLine(int line) const {
    const Timing& t = frame_.timing;
    if (!t.valid) return false;
    const int per = 2 * std::max(1, t.dbl);
    return line * per >= int(vreg_[6] & 0x7FF);
}

bool Videl::lineBordersAsFrame(const LineTiming& lt, bool active) const {
    if (lines_.empty()) return true;
    const LineTiming& f = lines_.front();
    return (!active || lineIsFrame(lt)) && lt.visStart == f.visStart && lt.visEnd == f.visEnd
           && lt.hStart == f.hStart && lt.hEnd == f.hEnd
           && !(lt.flags & kLineBlank) && ((lt.flags & kLineDisplay) != 0) == active;
}

bool Videl::locate(int64_t fc, int& line, int64_t& pos, LineTiming& lt) const {
    if (lines_.empty() || fc < 0) return false;
    const LineTiming& last = lines_.back();
    if (fc >= last.start) {
        const int64_t k = (fc - last.start) / last.cycles;
        line = int(lines_.size()) - 1 + int(k);
        pos = (fc - last.start) % last.cycles;
        lt = last;
        lt.start = int32_t(last.start + k * last.cycles);
        return true;
    }
    auto it = std::upper_bound(lines_.begin(), lines_.end(), fc,
                               [](int64_t v, const LineTiming& l) { return v < l.start; });
    if (it == lines_.begin()) return false;
    --it;
    line = int(it - lines_.begin());
    lt = *it;
    pos = std::min<int64_t>(fc - it->start, it->cycles - 1);
    return true;
}

// Pixel de la ligne balayé à la position `pos` : (pos − début du DE) / durée d'un pixel de la
// ligne, la durée d'un pixel de la trame valant la durée de son DE sur la largeur active.
int Videl::linePixel(const LineTiming& lt, int64_t pos) const {
    const Timing& t = frame_.timing;
    const int64_t deLenF = t.lineEndCycle - t.lineStartCycle;
    return int((pos - lt.deStart) * frame_.layout.xsize * lt.pixDen / (deLenF * lt.pixNum));
}

namespace {
int64_t floorDiv64(int64_t a, int64_t b) {
    const int64_t q = a / b;
    return (a % b != 0 && ((a < 0) != (b < 0))) ? q - 1 : q;
}
int64_t ceilDiv64(int64_t a, int64_t b) { return -floorDiv64(-a, b); }
}  // namespace

// Pixel de l'image x ↔ instant de la ligne : début du DE de la trame + (x − bordure gauche)
// × durée d'un pixel de la trame. Pixel i de la ligne au pixel x de l'image :
// i = ⌊(D + (x − gauche) × dl) × den / (dl × num)⌋, D = (début du DE de la trame − celui de
// la ligne) × largeur, dl = durée du DE de la trame.
void Videl::lineSpan(const LineTiming& lt, int& x0, int& x1) const {
    const Layout& L = frame_.layout;
    const Timing& t = frame_.timing;
    if (lineIsFrame(lt)) { x0 = L.left; x1 = L.left + L.xsize; return; }
    const int64_t dl = t.lineEndCycle - t.lineStartCycle;
    const int64_t D = int64_t(t.lineStartCycle - lt.deStart) * L.xsize;
    const int64_t a = L.left + ceilDiv64(-D, dl);
    const int64_t b = L.left + ceilDiv64(int64_t(lt.pixels) * dl * lt.pixNum - D * lt.pixDen, dl * lt.pixDen);
    x0 = int(std::clamp<int64_t>(a, 0, L.width));
    x1 = int(std::clamp<int64_t>(b, x0, L.width));
}

void Videl::pictureHorizontalSpan(int& left, int& right) const {
    const Layout& l = frame_.layout;
    left = l.left;
    right = l.left + l.xsize;
    const Timing& t = frame_.timing;
    if (!l.valid || !t.valid || t.lineEndCycle <= t.lineStartCycle) return;
    const int first = t.dispStartLine;
    const int end = std::min(int(lines_.size()), first + (l.interlace ? (l.ysize + 1 - field_) / 2 : l.ysize));
    for (int line = std::max(0, first); line < end; ++line) {
        const auto& timing = lines_[size_t(line)];
        if ((timing.flags & (kLineDisplay | kLineBlank)) != kLineDisplay || lineIsFrame(timing)) continue;
        int x0, x1;
        lineSpan(timing, x0, x1);
        if (x1 > x0) {
            left = std::min(left, x0);
            right = std::max(right, x1);
        }
    }
}

// -----------------------------------------------------------------------------
//  Trame et rendu
// -----------------------------------------------------------------------------
void Videl::beginFrame(int64_t busHz) {
    field_ ^= 1;
    frame_.timing = timing(busHz, field_);
    frame_.layout = layout();
    const Layout& L = frame_.layout;
    // Référence des lignes : la ligne 0 est celle de la trame (cf. startLine).
    const Timing& t = frame_.timing;
    frame_.busHz = busHz;
    frame_.vbb = vreg_[2] & 0x7FF; frame_.vbe = vreg_[3] & 0x7FF;
    frame_.vdb = vreg_[4] & 0x7FF; frame_.vde = vreg_[5] & 0x7FF;
    lines_.clear();
    if (t.valid) {
        const HLine h = hline(busHz, t.dbl);
        frame_.refStart = h.start;
        frame_.refMargin = (t.unitsPerLine * t.dbl - h.len) / 2;
        frame_.refCpp = std::max(1, h.cpp);
        frame_.refClk25 = h.clk25;
        LineTiming l0;
        l0.cycles = t.cyclesPerLine;
        l0.deStart = t.lineStartCycle;
        l0.deEnd = t.lineEndCycle;
        l0.units = t.unitsPerLine * t.dbl;
        l0.div = h.div;
        l0.clk25 = h.clk25;
        l0.pixels = frame_.layout.xsize;
        visibleWindow(h, l0);
        l0.flags = verticalFlags(0);
        lines_.push_back(l0);
    }
    // [D] Hatari VIDEL_RestartVideoCounter @ a03cd7c3 : le compteur repart de la base à la
    // VBL. Ici au début de la trame (compteur vertical à 0, juste après la synchro
    // verticale, [B] spécification 1992 : la synchro retombe quand le compteur atteint VFT) ; les écritures
    // suivantes de la base y restent prises jusqu'à la première lecture (beforeFirstFetch).
    frame_.base = base();
    counterAdjust_ = 0;
    linesDone_ = 0;
    lineOffset_ = 0;
    latched_ = false;
    latchLine_ = palLine_ = -1;
    palLog_.clear();
    late_ = {};
    borderStart_ = borderNow_ = borderColor(currentMode(), stPal_.data(), falconPal_.data());
    borderLog_.clear();
    // Horloge externe ($FF820A bit 0) : [C] EmuTOS bios/videl.c vsetsync @ 05285e5, [B]
    // Toolkit v1.1 Video.5 (VsetSync, bit « external clock ») ; [B] Toolkit Hardware.14 :
    // broche 15, « The Atari Falcon030 will use this signal as master video clock, when
    // selected in software », tirée au +5 V par 4,7 kΩ. Sans genlock branché, aucune
    // horloge : le moniteur ne reçoit rien, image noire. [F] Le générateur de timings
    // devrait s'arrêter aussi (plus de HBL, de VBL ni de DE) ; NeoST garde la cadence de la
    // trame (TODO « Balayage VIDEL »). Latché au début de la trame.
    frame_.noSignal = (sync_ & 1) != 0;
    // Pas d'une ligne. [D] Hatari ConvGen_ConvertWithoutZoom @ a03cd7c3 : LWD + LOF mots, plus
    // un groupe de bpp mots si le défilement fin est actif ([B] préliminaire, cf. lineFetch).
    const int words = lwd_ & 0x3FF, offset = lof_ & 0x1FF;
    // [B] Spécification du VIDEL rév. A5 § 4.9 : en true color, « the pixel scroll register
    // must be loaded with zeroes (no scroll) » ; le défilement passe par l'adresse.
    frame_.scroll = L.bpp < 16 ? (scroll_ & 15) : 0;
    frame_.prefetch = frame_.scroll != 0 && scrollPrefetch_;
    const int extra = frame_.prefetch ? L.bpp : 0;
    const uint32_t stride = uint32_t(2 * (words + offset + extra));
    frame_.fetch = uint32_t(2 * (words + extra));
    // Entrelacé : [B] COMBO rév. A7 § 2.3 (préliminaire) : la base est avancée « on the
    // beginning of the second line of the display on odd fields », et chaque ligne ajoute deux
    // fois le pas. Hatari (grade D) rend toute l'image à chaque trame.
    frame_.stride = stride;
    frame_.fieldOffset = (L.interlace && field_) ? stride : 0;
    frame_.advance = L.interlace ? 2 * stride : stride;
    if (!L.valid) return;
    if (L.width != picW_ || L.height != picH_) {
        picW_ = L.width;
        picH_ = L.height;
        picture_.assign(size_t(picW_) * size_t(picH_), 0xFF000000u);
    }
}

// Adresse de la ligne affichée `y` : les lignes déjà rendues ont avancé chacune selon son
// mode ; au-delà, extrapolation avec les registres courants.
uint32_t Videl::lineAddress(int y) const {
    const uint32_t ahead = uint32_t(y - linesDone_) * lineAdvance(currentMode());
    return (frame_.base + frame_.fieldOffset + lineOffset_ + ahead + uint32_t(counterAdjust_)) & 0xFFFFFFu;
}

uint32_t Videl::falconArgb(const uint8_t* fp, unsigned index) {
    // [D] Hatari VIDEL_UpdateColors @ a03cd7c3 : R, G, (vide), B sur six bits hauts,
    // étendus en recopiant les deux bits de poids fort. [C] EmuTOS vsetrgb : même ordre R G 0 B.
    // [B] SG § 2.2.1.3, p. PDF 35 : 256 registres de 18 bits, donc six bits par composante.
    const uint8_t* rgb = fp + (index & 0xFF) * 4;
    auto ex = [](uint8_t c) -> uint32_t { return uint32_t(c | (c >> 6)); };
    return 0xFF000000u | (ex(rgb[0]) << 16) | (ex(rgb[1]) << 8) | ex(rgb[3]);
}

// Couleur de bordure : la couleur 0 de la palette en service. [D] Hatari conv_gen.c
// @ a03cd7c3 (palette.native[0], couleur Falcon 0 en 16 bits). Banque Falcon (SPSHIFT bits
// 3-0) : l'entrée 0 de la palette, pas celle de la banque. [D] Falcon_MiSTer
// rtl/falcon/falcon_videl.sv @ 03d7ec28 (pal_idx = 0 hors DE, la banque n'entre qu'avec
// l'indice d'un pixel affiché). [F] Non vérifié sur un Falcon. Moniteur mono : aucune
// bordure ([D] Hatari falcon/videl.c:780-786 @ 36a8acf0, d'après la doc d'Aura et Animal Mine), noir.
uint32_t Videl::borderColor(const LineMode& m, const uint16_t* stp, const uint8_t* fp) const {
    if (monitor_ == Monitor::Mono) return 0xFF000000u;
    const int b = bppOf(m);
    if (m.stShifter && b <= 4) return steToArgb(stp[0]);
    return falconArgb(fp, 0);
}

// Toute écriture qui peut changer la couleur de bordure (palette, $FF8260, SPSHIFT) date
// la nouvelle couleur au faisceau ; les bordures se peignent à la fin de la trame.
void Videl::logBorder() {
    const uint32_t c = borderColor(currentMode(), stPal_.data(), falconPal_.data());
    if (c == borderNow_) return;
    borderNow_ = c;
    const int64_t fc = beam_ ? beam_() : -1;
    const int32_t t = int32_t(std::clamp<int64_t>(fc, 0, INT32_MAX));
    // Borne de sûreté : au-delà, la dernière entrée prend la couleur la plus récente.
    if (borderLog_.size() < kMaxBorderChanges) borderLog_.push_back({t, c});
    else borderLog_.back().argb = c;
}

// -----------------------------------------------------------------------------
//  Balayage : prise d'effet des écritures pendant la trame
// -----------------------------------------------------------------------------
// Palette : agit au pixel en cours de balayage. [B] « Falcon specification » 1992 § 4.1.1
// (conception à RAMDAC, abandonnée, mais même principe d'une table de couleurs dans le
// chemin des pixels) : « changing palette values on the fly during active video will
// probably cause the video to sparkle as the CLUT rams are single ported » : la table est lue
// pixel après pixel pendant l'affichage. [D] Falcon_MiSTer rtl/falcon/falcon_videl.sv
// @ 03d7ec28 : copie vidéo de la palette lue à chaque pixel. [D] Hatari @ a03cd7c3 rend
// toute l'image à la VBL (VIDEL_renderScreen) : aucun changement en cours de trame.
// Position : proportionnelle au temps écoulé dans le DE, moins le retard entre DE et la sortie du pixel
// (cf. logPalette). [F] Étincelle de la RAM simple port : non modélisée ; tranchée par une capture sur un Falcon.
// Mode (profondeur, palette ST ou Falcon, banque, largeur lue $FF8210, défilement fin) :
// latché au début du DE de chaque ligne ; une écriture pendant le DE vaut pour la ligne
// suivante. [D] Falcon_MiSTer @ 03d7ec28 latche « all horizontal registers and the mode »
// au début de chaque ligne (avant le DE). [F] Instant exact du latch dans la ligne (début
// de ligne, HDB ou début de la lecture) : non documenté. Timings horizontaux, horloge et
// largeur de pixel : au début de chaque ligne (cf. « Grille ligne à ligne ») ; registres
// verticaux : comparés au début de chaque ligne (cf. « Registres verticaux ») ; l'image garde
// la géométrie de la trame.
// Bordures : cf. paintBorders, couleur datée au faisceau sur toute la trame.
bool Videl::beamInDe(int& y, int& x) const {
    const Timing& t = frame_.timing;
    const Layout& L = frame_.layout;
    if (!t.valid || !L.valid || !beam_ || t.cyclesPerLine <= 0) return false;
    const int64_t fc = beam_();
    if (fc < 0) return false;
    y = int(fc / t.cyclesPerLine) - t.dispStartLine;
    const int cyc = int(fc % t.cyclesPerLine);
    if (y < 0 || y >= t.displayLines || y != linesDone_) return false;
    if (cyc < t.lineStartCycle || cyc >= t.lineEndCycle) return false;
    x = int(int64_t(cyc - t.lineStartCycle) * L.xsize / (t.lineEndCycle - t.lineStartCycle));
    return true;
}

void Videl::latchMode() {
    int y = 0, x = 0;
    if (latched_ || !beamInDe(y, x)) return;
    latch_ = currentMode();
    latchLine_ = y;
    latched_ = true;
}

// [A] Le pixel sort 19 horloges de pixel après DE en 256 couleurs et 1 en True Color (Falcon030 de redpixel,
// Atari-Forum p486989 à p487008). La table de couleurs est lue en fin de chaîne : en True Color, sans table, il ne reste
// qu'une horloge. Une écriture au cycle t colore donc le pixel qui sort à t, pas celui dont DE est à t.
// [F] Que l'écriture agisse sur ce pixel même : tranché par un raster vertical capturé sur un Falcon.
void Videl::logPalette(uint16_t slot, uint16_t before, uint16_t after) {
    late_.from = -1;
    const Timing& t = frame_.timing;
    const Layout& L = frame_.layout;
    if (before == after || !beam_ || !t.valid || !L.valid || t.cyclesPerLine <= 0) return;
    const int64_t fc = beam_();
    if (fc < 0) return;
    const int64_t de = t.lineEndCycle - t.lineStartCycle;
    const int y = linesDone_;
    // Pixel de la ligne active `line` qui sort maintenant.
    auto pixel = [&](int line) {
        const int64_t start = int64_t(t.dispStartLine + line) * t.cyclesPerLine + t.lineStartCycle;
        return floorDiv64((fc - start) * L.xsize, de) - paletteLag();
    };
    // Ligne déjà rendue à la fin de son DE, dont la fin sort encore.
    if (late_.y >= 0 && late_.y == y - 1) {
        const int64_t x = pixel(late_.y);
        if (x < late_.n) late_.from = int(std::max<int64_t>(x, 0));
    }
    // Ligne en cours : avant son premier pixel, l'écriture vaut pour toute la ligne.
    if (y >= t.displayLines) return;
    const int64_t x = pixel(y);
    if (x < 0 || x >= L.xsize) return;
    if (palLine_ != y) { palLog_.clear(); palLine_ = y; }
    // Borne de sûreté : un 68030 à 16 MHz écrit au plus quelques centaines de registres
    // pendant un DE (128 µs au plus en mode doublé) ; au-delà, la ligne garde sa fin.
    if (palLog_.size() < kMaxPalWrites) palLog_.push_back({int16_t(x), slot, before, after});
}

void Videl::repaintLate() {
    if (late_.from < 0) return;
    const Layout& L = frame_.layout;
    uint32_t* row = picture_.data() + size_t(L.top + late_.py) * size_t(picW_) + L.left;
    std::array<uint32_t, 256> colors;
    buildColors(late_.mode, stPal_.data(), falconPal_.data(), colors);
    for (int x = late_.from; x < late_.n; ++x) row[x] = colors[lateIdx_[size_t(x)]];
    late_.from = -1;
}

void Videl::renderLine(int y, const uint8_t* ram, std::size_t ramSize) {
    if (y < 0) return;
    const Layout& L = frame_.layout;
    const int py = L.interlace ? 2 * y + field_ : y;
    const LineMode m = (latched_ && latchLine_ == y) ? latch_ : currentMode();
    const bool replay = palLine_ == y && !palLog_.empty();
    const uint32_t off = lineOffset_ + uint32_t(y - linesDone_) * lineAdvance(currentMode());
    const LineTiming lt = lineTiming(frame_.timing.dispStartLine + y);
    if (!(lt.flags & kLineDisplay)) {
        // Ligne sortie de l'affichage (VDB/VDE comparés au début de la ligne, cf. « Registres
        // verticaux ») : aucune lecture, le compteur reste ; paintBorders la peint en bordure.
        lineOffset_ = off;
        linesDone_ = y + 1;
        if (latched_ && latchLine_ <= y) { latched_ = false; latchLine_ = -1; }
        palLog_.clear();
        palLine_ = -1;
        return;
    }
    renderRow(py, fetchAddress(frame_.base + frame_.fieldOffset + off + uint32_t(counterAdjust_)),
              m, replay, ram, ramSize, &lt);
    // Ligne suivante : avance selon le mode de cette ligne, LOF pris maintenant.
    lineOffset_ = off + ((lt.flags & kLinePair) ? 0 : lineAdvance(m));
    linesDone_ = y + 1;
    if (latched_ && latchLine_ <= y) { latched_ = false; latchLine_ = -1; }
    palLog_.clear();
    palLine_ = -1;
}

void Videl::renderAll(const uint8_t* ram, std::size_t ramSize) {
    const LineMode m = currentMode();
    for (int py = 0; py < frame_.layout.ysize; ++py)
        renderRow(py, fetchAddress(frame_.base + uint32_t(py) * frame_.stride + uint32_t(counterAdjust_)),
                  m, false, ram, ramSize);
}

void Videl::renderRow(int py, uint32_t addr, const LineMode& m, bool replay, const uint8_t* ram,
                      std::size_t ramSize, const LineTiming* lt) {
    const Layout& L = frame_.layout;
    if (!L.valid || picture_.empty() || L.width != picW_ || L.height != picH_) return;
    if (py < 0 || py >= L.ysize) return;
    uint32_t* row = picture_.data() + size_t(L.top + py) * size_t(picW_);
    if (frame_.noSignal) { fill(row, picW_, 0xFF000000u); return; }
    // Ligne de la cadence de la trame : ses pixels sont ceux de l'image. Sinon (grille ligne à
    // ligne, cf. startLine) : la ligne est rendue à part puis posée au temps.
    const bool direct = !lt || lineIsFrame(*lt);
    late_.y = -1;
    late_.n = 0;
    std::array<uint32_t, kMaxWidth> buf;
    renderPixels(direct ? row + L.left : buf.data(), addr, m, replay, ram, ramSize,
                 direct ? -1 : std::clamp<int>(lt->pixels, 0, kMaxWidth));
    // [F] Une ligne de géométrie propre (rendue à part) ne reprend pas ses derniers pixels.
    if (direct) {
        if (lt && late_.n > 0) { late_.y = L.interlace ? (py - field_) / 2 : py; late_.py = py; }
        return;
    }
    const Timing& t = frame_.timing;
    int x0 = 0, x1 = 0;
    lineSpan(*lt, x0, x1);
    const int64_t dl = t.lineEndCycle - t.lineStartCycle;
    const int64_t D = int64_t(t.lineStartCycle - lt->deStart) * L.xsize;
    for (int x = x0; x < x1; ++x) {
        const int64_t i = floorDiv64((D + int64_t(x - L.left) * dl) * lt->pixDen, dl * lt->pixNum);
        row[x] = buf[size_t(std::clamp<int64_t>(i, 0, std::max(0, lt->pixels - 1)))];
    }
}

// Couleur de chaque indice d'une ligne de mode `m`, hors True Color.
void Videl::buildColors(const LineMode& m, const uint16_t* stp, const uint8_t* fp,
                        std::array<uint32_t, 256>& colors) const {
    const int bpp = bppOf(m);
    const bool mono = monitor_ == Monitor::Mono;
    // Banque de 16 couleurs (SPSHIFT bits 3-0). [B] « Sparrow video chip specification »
    // rév. A5 (Atari, E. Dariel et M. Segal, 19-12-91, publiée par M. Kropáček, techpubs
    // WP/SPARROW/VIDEL.A05), § 4.5 : « The Four Bank bits out of the SP Shift Mode register
    // (FF8266), can be used in less than 8 color planes modes, for selecting one out of 16
    // color groups » : 1 et 4 plans Falcon (le mode 2 plans passe par $FF8260 et la palette
    // ST). [D] Falcon_MiSTer @ 03d7ec28 ne l'applique qu'en 4 plans, Hatari jamais. [F] La
    // spécification précède le VIDEL livré.
    const unsigned first = (bpp < 8 && !m.stShifter) ? (m.spshift & 15u) * 16 : 0;
    if (mono) {
        // [B] Toolkit v1.1 Hardware.12 : la broche 4 porte la sortie monochrome 1 bit du
        // mode haute résolution ST, aux niveaux du ST. Polarité : [B] spécification du
        // VIDEL rév. A5 § 4.5 : « Bit 0 of address 0 is used during MONO mode for
        // Inverse/Normal mode selection » ; bit 0 du registre ST 0 à 1 (blanc de TOS,
        // $777 ou $FFF) : fond blanc. ≠ [D] Hatari conv_st.c:526 @ 36a8acf0 (couleur 0 & $777, règle
        // gardée par le Shifter du ST) ; les deux s'accordent sur $000 et $FFF. [B] SG
        // § 2.2.1.3, p. PDF 35, le confirme sur la machine livrée : « inverter for inverse
        // video controlled by bit 0 of palette register 0 ».
        const bool inv = (stp[0] & 1) == 0;
        colors[0] = inv ? 0xFF000000u : 0xFFFFFFFFu;
        colors[1] = inv ? 0xFFFFFFFFu : 0xFF000000u;
    } else if (m.stShifter && bpp <= 4) {
        // [C] EmuTOS use_ste_palette : modes ST basse et 4 couleurs par la palette STE.
        for (int i = 0; i < 16; ++i) colors[size_t(i)] = steToArgb(stp[i]);
    } else {
        // Banque : cf. `first`.
        for (int i = 0; i < (1 << bpp); ++i) colors[size_t(i)] = falconArgb(fp, first + unsigned(i));
    }
}

// Les L.xsize pixels de la zone active d'une ligne, dans `dst`.
void Videl::renderPixels(uint32_t* dst, uint32_t addr, const LineMode& m, bool replay,
                         const uint8_t* ram, std::size_t ramSize, int count) {
    // Pixels du DE : la zone active de la trame, ou ceux d'une ligne de largeur propre (LWD).
    const int N = count < 0 ? frame_.layout.xsize : count;
    // Palette au début du DE : la palette courante dont on défait, de la plus récente à la
    // plus ancienne, les écritures datées de la ligne (cf. « Balayage »).
    std::array<uint16_t, 16> stLocal;
    std::array<uint8_t, 1024> fLocal;
    uint16_t* stp = stPal_.data();
    uint8_t* fp = falconPal_.data();
    if (replay) {
        stLocal = stPal_;
        fLocal = falconPal_;
        stp = stLocal.data();
        fp = fLocal.data();
        for (auto it = palLog_.rbegin(); it != palLog_.rend(); ++it) {
            if (it->slot < 16) stp[it->slot] = it->before;
            else fp[it->slot - 0x100] = uint8_t(it->before);
        }
    }
    // Bordures gauche et droite : à la fin de la trame (paintBorders), au pixel daté.
    const uint32_t bc = borderColor(m, stPal_.data(), falconPal_.data());

    const uint32_t fetch = lineFetch(m);
    if (size_t(addr) > ramSize || fetch > ramSize - addr) {
        fill(dst, N, 0xFF000000u);
        return;
    }
    const uint8_t* src = ram + addr;
    const int bpp = bppOf(m);
    const bool mono = monitor_ == Monitor::Mono;

    if (bpp == 16 && mono) {
        // [B] Toolkit v1.1 Hardware.12 : « In True color mode this pin [4, Mono/Overlay]
        // represents the same polarity as bit 5 (the overlay bit) of each pixel », niveau
        // haut = 1. Un moniteur mono branché affiche donc le bit 5, en mode overlay ou non.
        // Niveau haut = blanc : déduit de [B] Hardware.12 (sortie aux niveaux du ST) et de [B]
        // SM124 Service Manual, p. 3 : « Video : 1 Vp-p Positive ». [B] Schémas rév. A f. 3 et
        // rév. L f. 4 : MONO (broche 8) passe par un 2N3904 en émetteur suiveur, sans inversion.
        // [F] Les moniteurs mono ne synchronisent qu'à 71 Hz : un mode true color aux
        // timings VGA ou RGB n'y tiendrait pas l'image ; NeoST la montre quand même.
        const int n = std::min<int>(N, int(fetch / 2));
        for (int x = 0; x < n; ++x, src += 2) dst[x] = (src[1] & 0x20) ? 0xFFFFFFFFu : 0xFF000000u;
        fill(dst + n, N - n, 0xFF000000u);
        return;
    }
    if (bpp == 16) {
        // [B] Toolkit v1.1 Video.1 : RRRRRGGGGGGBBBBB ; mode overlay (SPSHIFT bit 9, [D]
        // Hatari videl.c:495-503 @ 36a8acf0) RRRRRGGGGGXBBBBB, X = bit d'incrustation sorti sur la broche 4
        // (Hardware.12-13). [B] VIDEL rév. A5 § 4.9 (préliminaire) : le vert est « reduced to 5
        // bits » quand le bit de contrôle du pixel est posé, en XGA et genlock.
        const bool overlay = (m.spshift & 0x200) != 0;
        const int n = std::min<int>(N, int(fetch / 2));
        for (int x = 0; x < n; ++x, src += 2) {
            const unsigned p = (unsigned(src[0]) << 8) | src[1];
            const unsigned r = p >> 11, b = p & 31;
            unsigned g = (p >> 5) & 63;
            if (overlay) g &= 0x3E;
            dst[x] = 0xFF000000u | (((r << 3) | (r >> 2)) << 16) | (((g << 2) | (g >> 4)) << 8) |
                     (b << 3) | (b >> 2);
        }
        fill(dst + n, N - n, bc);
        return;
    }

    if (mono && bpp != 1) {
        // [B] Toolkit v1.1 Hardware.12 : la broche 4 n'est la sortie mono qu'en ST haute
        // résolution, et le bit d'overlay en true color. [B] SG § 2.2.1.6, p. PDF 37 (MONO,
        // broche 8) : sortie monochrome dès qu'on n'est pas en XGA, 2, 4 et 8 plans compris.
        // [F] Le signal qu'elle porte alors n'est pas décrit : noir. Tranché par une capture.
        fill(dst, N, 0xFF000000u);
        return;
    }
    std::array<uint32_t, 256> colors;
    auto build = [&] { buildColors(m, stp, fp, colors); };
    build();

    // Plans entrelacés par groupes de 16 pixels, bit 15 à gauche ([B] Toolkit v1.1
    // Video.1 : « arranged as they are in an ST, STE or TT »). Indices d'abord, couleurs
    // ensuite, pour rejouer la palette au pixel.
    const int groups = int(fetch) / (2 * bpp);
    const int scroll = bpp < 16 ? (m.scroll & 15) : 0;
    static_assert(kMaxWidth <= int(std::tuple_size<decltype(lateIdx_)>::value), "lateIdx_ trop court");
    auto& idx = lateIdx_;
    int n = 0;
    for (int g = scroll / 16; n < N && g < groups; ++g) {
        const uint8_t* p = src + size_t(g) * size_t(2 * bpp);
        uint16_t planes[8];
        for (int k = 0; k < bpp; ++k) planes[k] = uint16_t((p[2 * k] << 8) | p[2 * k + 1]);
        for (int bit = (g == scroll / 16) ? (scroll & 15) : 0; bit < 16 && n < N; ++bit) {
            unsigned c = 0;
            for (int k = 0; k < bpp; ++k) c |= ((planes[k] >> (15 - bit)) & 1u) << k;
            idx[size_t(n++)] = uint8_t(c);
        }
    }
    int x = 0;
    if (replay) {
        for (const PalWrite& w : palLog_) {
            const int until = std::clamp<int>(w.x, 0, n);
            for (; x < until; ++x) dst[x] = colors[idx[size_t(x)]];
            if (w.slot < 16) stp[w.slot] = w.after;
            else fp[w.slot - 0x100] = uint8_t(w.after);
            build();
        }
    }
    for (; x < n; ++x) dst[x] = colors[idx[size_t(x)]];
    fill(dst + n, N - n, bc);
    late_.n = n;
    late_.mode = m;
}

void Videl::finishFrame() {
    const Layout& L = frame_.layout;
    if (L.valid && !picture_.empty() && L.width == picW_ && L.height == picH_) {
        if (frame_.noSignal) fill(picture_.data(), picW_ * picH_, 0xFF000000u);
        else paintBorders();
    }
    // Journal consommé : vide à la frontière de trame, il ne pèse pas dans les états qu'on y
    // prend (borne du cœur libretro, retour arrière).
    borderLog_.clear();
    borderStart_ = borderNow_;
}

namespace {
int64_t floorDiv(int64_t a, int64_t b) {
    const int64_t q = a / b;
    return (a % b != 0 && ((a < 0) != (b < 0))) ? q - 1 : q;
}
}  // namespace

// Bordures au pixel daté. Le temps d'un pixel prolonge celui de la zone active (cf.
// « Balayage ») : le pixel x de la ligne NeoST `ln` est balayé au cycle
// ln × cycles par ligne + début du DE + (x − bordure gauche) × durée du DE / largeur.
// Une couleur journalisée au cycle t colore les pixels dont le temps la suit, ce qui
// prolonge la règle de la palette rejouée dans le DE (x = ⌊(t − début) × largeur / durée⌋).
// Le pixel sort paletteLag() pixels après DE (cf. logPalette) : même retard ici.
void Videl::paintBorderSpan(uint32_t* row, int x0, int x1, int64_t t0) const {
    if (x1 <= x0) return;
    const Timing& t = frame_.timing;
    const Layout& L = frame_.layout;
    const int64_t de = t.lineEndCycle - t.lineStartCycle;
    const int lag = paletteLag();
    auto firstPixel = [&](int32_t te) { return L.left - lag + floorDiv((int64_t(te) - t0) * L.xsize, de); };
    // Première entrée qui ne s'applique pas encore au pixel x0.
    auto it = std::partition_point(borderLog_.begin(), borderLog_.end(),
                                   [&](const BorderChange& c) { return firstPixel(c.t) <= x0; });
    uint32_t color = it == borderLog_.begin() ? borderStart_ : std::prev(it)->argb;
    int x = x0;
    for (; it != borderLog_.end() && x < x1; ++it) {
        const int64_t until = std::min<int64_t>(firstPixel(it->t), x1);
        if (until > x) { fill(row + x, int(until - x), color); x = int(until); }
        color = it->argb;
    }
    fill(row + x, x1 - x, color);
}

void Videl::paintBorders() {
    const Layout& L = frame_.layout;
    const Timing& t = frame_.timing;
    const bool borders = L.left + L.right + L.top + L.bottom != 0;
    const bool dated = t.valid && t.lineEndCycle > t.lineStartCycle && L.xsize > 0;
    // Ligne NeoST d'une rangée de l'image, ou −1 (entrelacé : rangée de l'autre champ).
    auto rowLine = [&](int r) {
        int64_t rel = r - L.top;
        if (L.interlace) {
            if ((rel - field_) & 1) return -1;
            rel = floorDiv(rel - field_, 2);
        }
        return int(t.dispStartLine + rel);
    };
    // Trame sans bordure : rien à peindre tant que chaque ligne affichée est celle de la
    // trame (DE, fenêtre visible, affichage, effacement) ; le parcours des lignes latchées
    // coûte bien moins que la peinture (relecture 2026-12-04 : la grille ligne à ligne
    // faisait peindre chaque trame du Falcon).
    if (!borders) {
        if (!dated || lines_.size() <= 1) return;
        bool same = true;
        for (int r = 0; r < L.ysize && same; ++r) {
            const int line = rowLine(r + L.top);
            if (line >= 0) same = lineBordersAsFrame(lineTiming(line), true);
        }
        if (same) return;
    }
    const LineTiming f0 = lines_.empty() ? LineTiming{} : lines_.front();
    for (int r = 0; r < L.height; ++r) {
        const bool active = r >= L.top && r < L.top + L.ysize;
        uint32_t* row = picture_.data() + size_t(r) * size_t(picW_);
        if (!dated) {
            // Repli sans cadence (rendu d'un bloc) : la couleur courante partout.
            if (active) { fill(row, L.left, borderNow_); fill(row + L.left + L.xsize, L.right, borderNow_); }
            else fill(row, L.width, borderNow_);
            continue;
        }
        const int line = rowLine(r);
        if (line < 0) continue;
        // Début de la ligne sur la grille ligne à ligne (cf. startLine) ; une ligne au DE
        // déplacé laisse la bordure autour de sa propre fenêtre.
        const LineTiming lt = lineTiming(line);
        if (lt.flags & kLineBlank) { fill(row, L.width, 0xFF000000u); continue; }   // VBB/VBE
        if (active && !borders && lineBordersAsFrame(lt, true)) continue;
        const int64_t t0 = int64_t(lt.start) + t.lineStartCycle;
        if (active && (lt.flags & kLineDisplay)) {
            int x0 = L.left, x1 = L.left + L.xsize;
            lineSpan(lt, x0, x1);
            paintBorderSpan(row, 0, x0, t0);
            paintBorderSpan(row, x1, L.width, t0);
        } else {
            paintBorderSpan(row, 0, L.width, t0);
        }
        // Fenêtre visible de la ligne (HBE, HBB latchés à son début) : noire au-dehors, DE
        // compris, dans la durée de la ligne ([début, HBE) et [HHT + 2 + HBB, fin)). L'image
        // de la trame va de son HBE à son HBB ; un cycle c de la ligne tombe au pixel
        // (c − HBE de la trame) × largeur de l'image / (HBB − HBE de la trame). Au-delà de la
        // fin d'une ligne plus courte que celle de la trame, le temps est celui de la ligne
        // suivante : bordure.
        if (!lines_.empty() && (lt.visStart != f0.visStart || lt.visEnd != f0.visEnd
                                || lt.hStart != f0.hStart || lt.hEnd != f0.hEnd)
            && f0.visEnd > f0.visStart) {
            const int64_t win = int64_t(f0.visEnd) - f0.visStart;
            auto px = [&](int64_t c) {
                return std::clamp<int64_t>(ceilDiv64((c - f0.visStart) * L.width, win), 0, L.width);
            };
            const int64_t a0 = px(lt.hStart), a1 = std::max(a0, px(lt.visStart));
            const int64_t b0 = px(lt.visEnd), b1 = std::max(b0, px(lt.hEnd));
            fill(row + a0, int(a1 - a0), 0xFF000000u);
            fill(row + b0, int(b1 - b0), 0xFF000000u);
        }
    }
}

// Compteur vidéo au faisceau courant. [D] Hatari VIDEL_ScreenCounter_ReadByte @ a03cd7c3
// rend un compteur avancé à chaque HBL de LWD + LOF ajoutés à une adresse en OCTETS (il
// additionne des mots) : défaut non porté. Ici : début de la ligne affichée, plus la
// part lue du DE. [F] Avance uniforme pendant le DE par paquets de 4 octets (bus vidéo
// de 32 bits, [B] Service Guide § 2.1.9, segment 2 du DIP U56) ; tranché par une lecture
// au cycle sur le fer.
uint32_t Videl::counter() const {
    const Timing& t = frame_.timing;
    const int64_t fc = beam_ ? beam_() : -1;
    int line = 0;
    int64_t cyc = 0;
    LineTiming lt;
    if (!t.valid || t.cyclesPerLine <= 0 || !locate(fc, line, cyc, lt)) return lineAddress(0);
    const int y = line - t.dispStartLine;
    if (y < 0) return lineAddress(0);
    if (y >= t.displayLines) return lineAddress(t.displayLines);
    if (!lineDisplayed(line)) return lineAddress(std::max(y, linesDone_));   // sans lecture
    if (cyc < lt.deStart) return lineAddress(y);
    if (cyc >= lt.deEnd) return lineAddress(y + 1);
    const LineMode m = (latched_ && latchLine_ == y) ? latch_ : currentMode();
    const int64_t done = (cyc - lt.deStart) * lineFetch(m) / (lt.deEnd - lt.deStart);
    return (lineAddress(y) + (uint32_t(done) & ~3u)) & 0xFFFFFFu;
}

// -----------------------------------------------------------------------------
//  Registres
// -----------------------------------------------------------------------------
uint8_t Videl::read8Const(unsigned o) const {
    switch (o) {
        case 0x01: return baseHi_;
        case 0x03: return baseMid_;
        case 0x0A: return uint8_t(sync_ & 3);
        case 0x0B: case 0x0C: return 0x00;     // [D] ioMemTabFalcon.c @ a03cd7c3 : 0, pas $FF
        case 0x0D: return baseLo_;
        case 0x0E: return uint8_t((lof_ >> 8) & 1);   // [D] Hatari videl.c:331 @ 36a8acf0
        case 0x0F: return uint8_t(lof_);
        case 0x10: return uint8_t(lwd_ >> 8);
        case 0x11: return uint8_t(lwd_);
        case 0x60: return uint8_t(stShift_ & 3);       // [D] bits 2-7 à 0, Hatari videl.c:401 @ 36a8acf0
        case 0x61: case 0x62: case 0x63: return 0x00;  // [D] Hatari ioMemTabFalcon.c:265 @ 36a8acf0
        case 0x64: return scroll64_;
        case 0x65: return scroll65_;
        case 0x66: return uint8_t(spshift_ >> 8);
        case 0x67: return uint8_t(spshift_);
        default: break;
    }
    if (o >= 0x40 && o < 0x60) {
        const uint16_t c = stPal_[(o - 0x40) / 2];
        return (o & 1) ? uint8_t(c) : uint8_t(c >> 8);
    }
    if (o >= 0x68 && o <= 0x7F) return 0x00;           // [D] Hatari ioMemTabFalcon.c:269 @ 36a8acf0
    if (o >= 0x80 && o <= 0x91) {
        const uint16_t w = hreg_[(o - 0x80) / 2];
        return (o & 1) ? uint8_t(w) : uint8_t(w >> 8);
    }
    if (o >= 0xA0 && o <= 0xAD) {
        const uint16_t w = vreg_[(o - 0xA0) / 2];
        return (o & 1) ? uint8_t(w) : uint8_t(w >> 8);
    }
    if (o >= 0xC0 && o <= 0xC1) return (o & 1) ? uint8_t(vco_) : uint8_t(vco_ >> 8);
    if (o >= 0xC2 && o <= 0xC3) return (o & 1) ? uint8_t(vmd_) : uint8_t(vmd_ >> 8);
    return 0xFF;                                         // [D] Hatari ioMemTabFalcon.c:280,288 @ 36a8acf0
}

uint8_t Videl::read8(uint32_t a) {
    if (a >= 0xFF9800u) return falconPal_[a - 0xFF9800u];
    const unsigned o = a & 0xFF;
    if (o == 0x05 || o == 0x07 || o == 0x09) {
        const uint32_t c = counter();
        return uint8_t(c >> (o == 0x05 ? 16 : o == 0x07 ? 8 : 0));
    }
    // Compteurs horizontal (HHC) et vertical (VFC). [B] Spécification 1992 § 4.4.2 : HC
    // compte les unités de la demi-ligne, VC les demi-lignes de la trame. ≠ [D] Hatari
    // @ a03cd7c3 : VFC incrémenté à chaque lecture, HHC relu tel qu'écrit. [F] Phase par
    // rapport à la ligne NeoST (origine de ligne non mesurée).
    if (o <= 0xA1 && (o == 0x80 || o == 0x81 || o == 0xA0 || o == 0xA1)) {
        const Timing& t = frame_.timing;
        const int64_t fc = beam_ ? beam_() : -1;
        uint16_t v = 0;
        int line = 0;
        int64_t pos = 0;
        LineTiming lt;
        if (t.valid && t.unitCycles > 0 && locate(fc, line, pos, lt)) {
            // Ligne de la grille (cf. startLine) : ses demi-lignes et son unité.
            const int per = 2 * t.dbl;
            const double halfCycles = double(lt.cycles) / per;
            const int64_t k = std::min<int64_t>(int64_t(double(pos) / halfCycles), per - 1);
            const int64_t hl = int64_t(line) * per + k;
            const double uc = double(lt.div) * double(frame_.busHz) /
                              double(lt.clk25 ? kOsc25Hz : 4 * frame_.busHz);
            if (o >= 0xA0) v = uint16_t(std::min<int64_t>(hl, t.halfLines - 1) & 0x7FF);
            else v = uint16_t(int64_t((double(pos) - double(k) * halfCycles) / uc) & 0x3FF);
        }
        return (o & 1) ? uint8_t(v) : uint8_t(v >> 8);
    }
    return read8Const(o);
}

void Videl::writeSt8260(uint8_t v) {
    // [D] Hatari VIDEL_ST_ShiftModeWriteByte @ a03cd7c3 : l'écriture choisit la palette ST et
    // programme $FF8210 et $FF82C2 selon le moniteur. [C] EmuTOS set_videl_vga (cas 4
    // couleurs) réécrit $FF8210 et $FF82C2 après $FF8260 : « writing to the ST shifter has
    // just overwritten these registers ». [B] La spécification 1992 § 4.4.1 décrivait déjà ce
    // rechargement automatique (registres VC#) ; les valeurs livrées sont celles de Hatari,
    // cohérentes avec determine_vctl d'EmuTOS sauf la haute résolution sur moniteur mono
    // (EmuTOS écrit $08 que l'écriture de $FF8260 écrase ; Hatari 0). [B] VIDEL rév. A5 § 2,
    // p. 3 (préliminaire), « VTC loading in STe mode » : mêmes valeurs que ci-dessous pour RGB,
    // TV et VGA, et $8 en haute résolution mono ([C] idem DIAGS/VIDEO.S), que NeoST suit.
    // [D] Hatari y met 0 (videl.c:421 @ 36a8acf0). [F] Document préliminaire : une relecture de $FF82C2 sur un Falcon mono confirmerait.
    stShift_ = v & 3;
    stShifter_ = true;
    const bool vga = monitor_ == Monitor::Vga;
    switch (stShift_) {
        case 0: lwd_ = 0x50; vmd_ = vga ? 0x5 : 0x0; break;
        case 1: lwd_ = 0x50; vmd_ = vga ? 0x9 : 0x4; break;
        case 2: lwd_ = 0x28; vmd_ = (monitor_ == Monitor::Mono || vga) ? 0x8 : 0x6; break;
        default: lwd_ = 0x50; vmd_ = 0x0; break;
    }
}

void Videl::write8(uint32_t a, uint8_t v, int width) {
    if (a >= 0xFF9800u) {
        // [D] Hatari VIDEL_FalconColorRegsWrite @ a03cd7c3 : masque $FCFC00FC.
        const uint32_t i = a - 0xFF9800u;
        const uint8_t nv = (i & 3) == 2 ? 0 : uint8_t(v & 0xFC);
        logPalette(uint16_t(0x100 + i), falconPal_[i], nv);
        falconPal_[i] = nv;
        repaintLate();
        if (i < 4) logBorder();
        return;
    }
    const unsigned o = a & 0xFF;
    if (o >= 0x40 && o < 0x60) {
        // [B] MC68030 UM table 7-5 : un octet écrit est présent sur toutes les voies ; le
        // registre mot le prend en entier. [D] Hatari Videl_ColorReg_WriteWord @ a03cd7c3 :
        // move.b #$07,$FF8240 donne $707. Stockée sur 12 bits (palette STE).
        uint16_t& c = stPal_[(o - 0x40) / 2];
        uint16_t col;
        if (width == 1) col = uint16_t((v << 8) | v);
        else col = (o & 1) ? uint16_t((c & 0xFF00) | v) : uint16_t((c & 0x00FF) | (v << 8));
        logPalette(uint16_t((o - 0x40) / 2), c, uint16_t(col & 0x0FFF));
        c = col & 0x0FFF;
        repaintLate();
        if (o < 0x42) logBorder();
        return;
    }
    // Registres du mode de ligne : latchés au début du DE (cf. « Balayage »).
    if (o == 0x10 || o == 0x11 || o == 0x60 || o == 0x64 || o == 0x65 || o == 0x66 || o == 0x67)
        latchMode();
    switch (o) {
        // [D] Écrire l'octet haut ou moyen remet l'octet bas à 0, comme sur STE ; le bit 0 du bas n'existe pas.
        // Netlist du COMBEL, simulée (docs/COMBEL_NETLIST.md @ v0.1), d'accord avec Hatari @ a03cd7c3 (VIDEL_ScreenBase_WriteByte).
        case 0x01: case 0x03: case 0x0D:
            if (o == 0x0D) baseLo_ = v & 0xFE;
            else { (o == 0x01 ? baseHi_ : baseMid_) = v; baseLo_ = 0; }
            if (beforeFirstFetch()) frame_.base = base();
            return;
        case 0x05: case 0x07: case 0x09: {
            // [D] L'octet remplace aussitôt celui du compteur, dont les bits 0 et 1 restent à 0 : netlist du
            // COMBEL (docs/COMBEL_NETLIST.md @ v0.1), d'accord avec Hatari @ a03cd7c3 pour l'écriture. La puce repart donc
            // de là à la rafale suivante. [F] NeoST lit la ligne d'un bloc et n'en tient compte qu'à la suivante.
            if (beforeFirstFetch()) return;               // la première rafale recharge la base
            const uint32_t cur = counter();
            const int sh = o == 0x05 ? 16 : o == 0x07 ? 8 : 0;
            const uint32_t nv = (cur & ~(0xFFu << sh)) | (uint32_t(sh ? v : v & 0xFC) << sh);
            counterAdjust_ += int32_t(nv) - int32_t(cur);
            return;
        }
        // [D] Bits 2-7 câblés à 0, Hatari videl.c (VIDEL_SyncMode_WriteByte) @ 36a8acf0. Bit 1 : 50/60 Hz de TOS ; bit 0 : horloge externe
        // (cf. beginFrame), prise à la trame suivante.
        case 0x0A: sync_ = v & 3; return;
        case 0x0E: lof_ = uint16_t((lof_ & 0xFF) | ((v & 1) << 8)); return;
        case 0x0F: lof_ = uint16_t((lof_ & 0x100) | v); return;
        // [D] Dix bascules, les autres bits relus à 0 (netlist du COMBEL, docs/COMBEL_NETLIST.md @ v0.1).
        case 0x10: lwd_ = uint16_t((lwd_ & 0x00FF) | ((v & 3) << 8)); return;
        case 0x11: lwd_ = uint16_t((lwd_ & 0xFF00) | v); return;
        case 0x60: writeSt8260(v); logBorder(); return;
        // Défilement fin. [B] DevDoc 1992 Hardware.4 (page 15 du PDF) : « Horizontal
        // scrolling is supported, compatible with STE ». Comme sur STE (cf. Shifter) :
        // $FF8265 pose le décalage avec lecture anticipée d'un groupe, $FF8264 seul le pose
        // sans. [D] Hatari videl.c:978 @ 36a8acf0 ne lit que $FF8265. Prise d'effet : ligne suivante (mode latché).
        case 0x64: scroll64_ = v; scroll_ = v & 15; scrollPrefetch_ = false; return;
        case 0x65: scroll65_ = v; scroll_ = v & 15; scrollPrefetch_ = true; return;
        // [D] Hatari VIDEL_Falcon_ShiftMode_WriteWord @ a03cd7c3 : palette Falcon.
        // SPSHIFT bits 5 et 6 : VSYNC et HSYNC externes ([C] EmuTOS vsetsync @ 05285e5, [B]
        // Toolkit v1.1 Video.5 VsetSync). Mémorisés et relus. [B] Toolkit Hardware.14 : en
        // entrée, un niveau bas sur VSYNC tient le générateur vertical en reset ; HSYNC « should
        // not be programmed as an input ». [F] Sans genlock, niveau de la broche 14 en entrée
        // inconnu (pas de tirage documenté) : aucun effet modélisé, comme une broche au repos
        // haut. Tranché par un relevé de la broche 14 sur un Falcon sans périphérique.
        case 0x66: spshift_ = uint16_t((spshift_ & 0x00FF) | (v << 8)); stShifter_ = false; logBorder(); return;
        case 0x67: spshift_ = uint16_t((spshift_ & 0xFF00) | v); stShifter_ = false; logBorder(); return;
        default: break;
    }
    // [B] Spécification 1992 § 4.4.2 : HC et VC inscriptibles « to facilitate testing ».
    // [F] Écriture ignorée ici (compteurs dérivés du faisceau).
    if (o >= 0x82 && o <= 0x91) {
        uint16_t& w = hreg_[(o - 0x80) / 2];
        w = (o & 1) ? uint16_t((w & 0xFF00) | v) : uint16_t((w & 0x00FF) | (v << 8));
        return;
    }
    if (o >= 0xA2 && o <= 0xAD) {
        uint16_t& w = vreg_[(o - 0xA0) / 2];
        w = (o & 1) ? uint16_t((w & 0xFF00) | v) : uint16_t((w & 0x00FF) | (v << 8));
        return;
    }
    if (o >= 0xC0 && o <= 0xC1) { vco_ = (o & 1) ? uint16_t((vco_ & 0xFF00) | v) : uint16_t((vco_ & 0xFF) | (v << 8)); return; }
    if (o >= 0xC2 && o <= 0xC3) { vmd_ = (o & 1) ? uint16_t((vmd_ & 0xFF00) | v) : uint16_t((vmd_ & 0xFF) | (v << 8)); return; }
}

// -----------------------------------------------------------------------------
//  État (section réservée au lot K des sauvegardes Falcon)
// -----------------------------------------------------------------------------
void Videl::serialize(StateArchive& ar, bool hasFetch) {
    ar(baseHi_); ar(baseMid_); ar(baseLo_); ar(sync_);
    ar(lof_); ar(lwd_); ar(stPal_); ar(stShift_); ar(stShifter_);
    ar(scroll64_); ar(scroll65_); ar(scroll_); ar(scrollPrefetch_);
    ar(spshift_); ar(hreg_); ar(vreg_); ar(vco_); ar(vmd_);
    ar(falconPal_); ar(counterAdjust_); ar(field_);
    ar.fixBools(stShifter_, scrollPrefetch_);
    if (ar.loading())
        ar.check(stShift_ <= 3 && scroll_ <= 15 && (field_ == 0 || field_ == 1),
                 "VIDEL register state out of range");
    // Trame verrouillée (lot K) : une sauvegarde peut tomber en pleine trame (débogueur),
    // et le compteur vidéo, le pas des lignes et le rendu en dépendent. Champ par champ :
    // les structures ont des octets de bourrage.
    Timing& t = frame_.timing;
    ar(t.valid); ar(t.cyclesPerLine); ar(t.linesPerFrame); ar(t.displayLines); ar(t.dispStartLine);
    ar(t.lineStartCycle); ar(t.lineEndCycle); ar(t.dbl); ar(t.interlace); ar(t.unitsPerLine);
    ar(t.halfLines); ar(t.unitCycles); ar(t.lineHz); ar(t.fieldHz);
    Layout& L = frame_.layout;
    ar(L.valid); ar(L.bpp); ar(L.xsize); ar(L.ysize); ar(L.left); ar(L.right); ar(L.top);
    ar(L.bottom); ar(L.width); ar(L.height); ar(L.dbl); ar(L.interlace);
    ar(frame_.base); ar(frame_.fieldOffset); ar(frame_.stride); ar(frame_.advance);
    ar(frame_.fetch); ar(frame_.scroll); ar(frame_.prefetch); ar(frame_.noSignal);
    // Grille ligne à ligne (format v79) : référence de la trame et lignes latchées.
    ar(frame_.busHz); ar(frame_.refStart); ar(frame_.refMargin); ar(frame_.refCpp);
    ar(frame_.refClk25);
    // Registres verticaux de la trame et lignes à drapeaux (format v81).
    ar(frame_.vbb); ar(frame_.vbe); ar(frame_.vdb); ar(frame_.vde);
    ar.podVec(lines_);
    // Balayage en cours de trame (format v74) : lignes rendues, mode latché, palette datée.
    ar(linesDone_); ar(lineOffset_); ar(latched_); ar(latchLine_);
    ar(latch_.stShift); ar(latch_.stShifter); ar(latch_.spshift); ar(latch_.lwd);
    ar(latch_.scroll); ar(latch_.prefetch);
    if (hasFetch) ar(latch_.fetch);                                        // v114
    else if (ar.loading()) latch_.fetch = latch_.lwd & 0x3FF;
    ar.check(latch_.fetch <= 0x3FF || latch_.fetch <= kMaxWidth, "VIDEL fetch width out of range");
    ar(palLine_);
    ar.podVec(palLog_);
    ar.fixBools(latched_, latch_.stShifter, latch_.prefetch);
    // Bordures datées de la trame (format v75), peintes à sa fin.
    ar(borderStart_); ar(borderNow_);
    ar.podVec(borderLog_);
    // Image : l'entrelacé ne rend qu'un champ par trame, l'autre persiste d'une trame à la
    // suivante ; une ligne jamais rendue garde aussi son contenu. Sans elle, une reprise
    // ne rendrait pas la même image que l'exécution continue.
    ar(picW_); ar(picH_);
    const bool pictureKept = size_t(picW_) * size_t(picH_) <= kMaxStatePicture;
    if (ar.loading() || pictureKept) {
        std::vector<uint32_t> shown;
        if (ar.loading()) shown.swap(picture_);
        ar.podVec(picture_);
        // Image trop grande pour l'état : celle de l'écran reste si elle a la même taille, sinon noir.
        if (ar.loading() && ar.ok() && picture_.empty() && !pictureKept
                && picW_ > 0 && picW_ <= kMaxWidth && picH_ > 0 && picH_ <= kMaxHeight) {
            picture_.swap(shown);
            picture_.resize(size_t(picW_) * size_t(picH_), 0xFF000000u);
        }
    } else {
        uint32_t none = 0;
        ar(none);
    }
    if (!ar.loading()) return;
    late_ = {};
    ar.check(linesDone_ >= 0 && linesDone_ <= 4096 && latchLine_ >= -1 && latchLine_ <= 4096
                 && palLine_ >= -1 && palLine_ <= 4096 && latch_.stShift <= 3 && latch_.scroll <= 15
                 && palLog_.size() <= kMaxPalWrites && borderLog_.size() <= kMaxBorderChanges,
             "VIDEL line scan state out of range");
    for (const PalWrite& w : palLog_)
        ar.check(w.x >= 0 && w.x <= kMaxWidth
                     && ((w.slot < 16 && w.before <= 0xFFF && w.after <= 0xFFF)
                         || (w.slot >= 0x100 && w.slot < 0x500 && w.before <= 0xFF && w.after <= 0xFF)),
                 "VIDEL palette write out of range");
    // Bornes de tout ce qui indexe l'image (renderRow, finishFrame) ou divise (counter).
    ar.check(picW_ >= 0 && picW_ <= kMaxWidth && picH_ >= 0 && picH_ <= kMaxHeight
                 && picture_.size() == size_t(picW_) * size_t(picH_),
             "VIDEL picture out of range");
    const bool bppOk = L.bpp == 1 || L.bpp == 2 || L.bpp == 4 || L.bpp == 8 || L.bpp == 16;
    ar.check(!L.valid || (bppOk && L.xsize >= 0 && L.ysize >= 0 && L.left >= 0 && L.right >= 0
                          && L.top >= 0 && L.bottom >= 0 && L.width <= kMaxWidth
                          && L.height <= kMaxHeight
                          && int64_t(L.left) + L.xsize + L.right <= L.width
                          && int64_t(L.top) + L.ysize + L.bottom <= L.height),
             "VIDEL locked layout out of range");
    ar.check(frame_.scroll >= 0 && frame_.scroll <= 15 && frame_.fetch <= 0x10000u,
             "VIDEL locked line out of range");
    // Lignes : bornes des divisions (locate, linePixel, lineSpan) et des boucles de rendu.
    ar.check(frame_.vbb >= 0 && frame_.vbb <= 0x7FF && frame_.vbe >= 0 && frame_.vbe <= 0x7FF
                 && frame_.vdb >= 0 && frame_.vdb <= 0x7FF && frame_.vde >= 0 && frame_.vde <= 0x7FF,
             "VIDEL frame vertical registers out of range");
    ar.check(frame_.busHz >= 0 && frame_.busHz <= 100000000 && frame_.refCpp >= 1
                 && frame_.refCpp <= 4 && lines_.size() <= kMaxLines
                 // busHz nul et VCO bit 2 à 0 : 0/0 dans l'unité de HHC (read8).
                 && (lines_.empty() || (t.valid && frame_.busHz > 0)),
             "VIDEL line grid out of range");
    int64_t prevEnd = 0;
    for (const LineTiming& l : lines_) {
        ar.check(l.start == prevEnd && l.cycles >= 32 && l.cycles <= 4096 && l.deStart >= 0
                     && l.deEnd > l.deStart && l.deEnd < l.cycles && l.units >= 8
                     && l.units <= 4 * (0x1FF + 2) && l.div >= 1 && l.div <= 16
                     && (l.clk25 == 0 || l.clk25 == 1) && l.pixNum >= 1 && l.pixDen >= 1
                     && l.pixels >= 0 && l.pixels <= kMaxWidth && (l.flags & ~15) == 0
                     && l.visStart >= -65536 && l.visStart <= 65536 && l.visEnd >= -65536
                     && l.visEnd <= 65536 && l.hStart >= -65536 && l.hStart <= 65536
                     && l.hEnd >= -65536 && l.hEnd <= 65536,
                 "VIDEL latched line out of range");
        prevEnd = int64_t(l.start) + l.cycles;
    }
    ar.check(!t.valid || (t.cyclesPerLine > 0 && t.cyclesPerLine <= 4096 && t.linesPerFrame > 0
                          && t.linesPerFrame <= 4096 && t.displayLines >= 0
                          && t.displayLines <= 4096 && t.dispStartLine >= 0
                          && t.dispStartLine <= 4096 && t.lineStartCycle >= 0
                          && t.lineEndCycle > t.lineStartCycle && t.lineEndCycle <= 8192
                          && (t.dbl == 1 || t.dbl == 2) && t.unitsPerLine >= 8
                          && t.unitsPerLine <= 2 * (0x1FF + 2) && t.halfLines >= 1
                          && t.halfLines <= 0x800 && std::isfinite(t.unitCycles)
                          && t.unitCycles > 0.01 && t.unitCycles <= 64.0
                          && std::isfinite(t.lineHz) && std::isfinite(t.fieldHz)),
             "VIDEL locked timing out of range");
}
