// =============================================================================
//  FalconRam.hpp — partage de la ST-RAM du Falcon030 par le COMBEL.
//
//  La vidéo et le rafraîchissement ne prennent pas le bus : ils retardent le DTACK du
//  maître en cours ([B] COMBEL SPEC REV A07 § 2.1 ; Falcon030 Service Guide § 2.1.8).
//
//  Loi du retard, en horloges de 16 MHz (processeur à 8 MHz : cf. stall). [A] Falcon030 de redpixel, Atari-Forum, août 2025,
//  captures Saleae à 250 Méch/s (p484120, ID 7 : accès du CPU ; p484654, ID 15 : blitter en
//  HOG), relues le 2026-12-28, docs/BUS_FALCON_MESURES.md § « Loi du retard ». Soit x la date
//  de l'accès (AS↓) comptée depuis le RAS↓ de l'occupation, D sa durée :
//    · −2 ≤ x < D : l'accès s'allonge de D − x, donc de D + 2 au plus ;
//    · ailleurs, aucun retard. Un accès plus avancé se termine d'abord, puis l'occupation
//      commence et le suivant paie D + 1 ou D + 2.
//  D = 4 pour un rafraîchissement (CAS avant RAS), n + 3 pour une rafale de n mots longs,
//  3 de plus si elle change de page.
//  Une demande arrivée pendant l'attente d'un accès est servie à la suite, en entier : D + 2 de plus.
//  Intervalles relevés entre deux AS↓ du blitter (ID 15) : 5 ; 26-27 (17 mots longs) ; 16-17 (7) ;
//  10-11 (rafraîchissement) ; 32-33 = 26-27 + 6 ; 22-23 = 16-17 + 6 ; 54-55 = 26-27 + 6 + 22.
//  Contrôle : le blitter en HOG, à 5 horloges par accès, passe avec cette loi à 8,2 à 1 % près en
//  640 × 480 × 256 VGA ; la capture en compte 8 619 164 pour 1 048 576 accès, soit 8,220.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <algorithm>
#include <cstdint>

namespace falcon_ram {

// Avance maximale d'un accès sur l'occupation qui l'allonge encore.
constexpr int kEarly = 2;

// Rafale vidéo : 17 mots longs au plus ([B] Service Guide § 2.1.4), RAS compris.
constexpr int kBurstLongs = 17;
constexpr int kBurstOverhead = 3;
// [A] Second RAS au milieu d'une rafale : trois horloges de plus entre les CAS extrêmes, tous les
//   1 024 mots longs (mêmes captures, ID 1 et 2). [F] Que la page commence sur un multiple de
//   4 Kio : la phase absolue n'a pas été sondée.
constexpr int kPageBreak = 3;
constexpr uint32_t kPageBytes = 4096;

// [A] Un cycle CAS avant RAS toutes les 192 horloges en moyenne, à 16 comme à 8 MHz (96 horloges
//   de CPU), cinq captures. La dispersion de phase (étendue de 28 à 30 horloges
//   ramenées à 16 MHz, ID 7 à 11) n'est pas modélisée.
constexpr int kRefreshPeriod = 192;
constexpr int kRefreshClocks = 4;

// Retard d'un accès de `cycle` horloges commencé x horloges après l'occupation de durée D.
// L'accès trop avancé pour être allongé (x < −kEarly) porte ici le retard dû au suivant, qui attend
// D + 1 : [A] 81 % des 212 314 rafales isolées et 80 % des 38 963 rafraîchissements isolés de la capture ID 15,
// D + 2 pour le reste. [F] C'est un majorant pour un accès isolé, dont le suivant vient plus tard.
//
// Processeur à 8 MHz (cycle de 8). [A] Même machine, captures ID 8 et 11 (p484120, p484176), relues le 2026-12-28,
// ~5 300 rafales de 17, 2 700 de 7 et 10 400 rafraîchissements isolés par capture : même loi avec une horloge d'avance de
// plus, arrondie à l'horloge de 8 MHz inférieure, sans exception. Passé trois horloges d'avance, le RAS↓ est reporté à
// 10 horloges au moins après l'AS↓, et l'accès enchaîné attend D.
constexpr int stall(int x, int d, int cycle) {
    if (x >= d || x <= -cycle) return 0;
    if (cycle == 8) return (x < -3 ? d : d - x) & ~1;
    return x < -kEarly ? d + 1 : d + std::min(-x, kEarly);
}

// Occupation la plus récente, ou qui commence pendant l'accès : date de l'accès comptée depuis son RAS↓,
// durée. Durée nulle : aucune.
struct Occupation { int x = 0; int d = 0; };

constexpr Occupation refreshAt(int64_t clk, int cycle) {
    const int phase = int(clk % kRefreshPeriod);
    return {phase - kRefreshPeriod > -cycle ? phase - kRefreshPeriod : phase, kRefreshClocks};
}

// Retard total d'un accès commencé à la date `clk` (horloges de 16 MHz). `video(décalage)` rend
// l'occupation de la vidéo vue d'une date décalée d'autant d'horloges.
template <class Video>
int wait(int64_t clk, int cycle, Video&& video) {
    int total = 0;
    int last[2] = {INT32_MIN, INT32_MIN};              // dernière demande examinée, datée depuis l'accès
    for (int i = 0; i < 8; ++i) {
        const Occupation o[2] = {refreshAt(clk + total, cycle), video(total)};
        int next = -1;
        for (int k = 0; k < 2; ++k)
            if (o[k].d > 0 && total - o[k].x > last[k]
                && (next < 0 || total - o[k].x < total - o[next].x)) next = k;
        if (next < 0) break;
        last[next] = total - o[next].x;
        total += total ? o[next].d + kEarly : stall(o[next].x, o[next].d, cycle);
    }
    return total;
}

}  // namespace falcon_ram
