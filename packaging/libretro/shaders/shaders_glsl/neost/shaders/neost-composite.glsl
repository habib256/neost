#version 130

// GÉNÉRÉ par tools/slang_to_glsl.py depuis shaders_slang/neost/shaders/neost-composite.slang : ne pas éditer à la main.
// Format GLSL de libretro (pilote gl/GLES de RetroArch) ; la source est la passe slang.

// NeoST — RetroArch slang: the ST's PAL composite signal, as a TV fed by the RF lead sees it.
// Copyright (C) 2026 VERHILLE Arnaud
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Passe 0 du préréglage neost-rf, à la place du câble RGB : l'image codée en PAL
// composite puis décodée par un téléviseur. Un seul signal porte la luminance et la
// couleur, d'où ce que l'on voyait sur la télé du salon : texte de moyenne résolution
// baveux, franges colorées sur les traits fins (diaphotie couleur), points aux
// transitions de couleur (diaphotie luminance), couleur verticalement moyennée par
// la ligne à retard.
//
// Codage — [B] Rec. ITU-R BT.470-6 (11/1998), tableau 2, PAL B, G, H, I :
//   Y = 0,299 R + 0,587 G + 0,114 B (item 2.4) ; U = 0,493 (B − Y), V = 0,877 (R − Y)
//   (item 2.5) ; M = Y + U sin ωt ± V cos ωt, le signe de V changeant à chaque ligne
//   (item 2.9) ; fsc = 4 433 618,75 Hz (item 2.11) ; U et V atténués de moins de 3 dB
//   à 1,3 MHz, de plus de 20 dB à 4 MHz (item 2.6). Bande vidéo nominale : 5 MHz en
//   B/G, 5,5 MHz en I (tableau 1, item 6).
// Décodage : démodulation synchrone de U et V (×2 sin, ×2 cos, passe-bas de la bande
// de chrominance) ; luminance = signal filtré à la bande RF, moins la chrominance
// remodulée (un réjecteur centré sur fsc, aussi large que la bande de chrominance) ;
// ligne à retard PAL : U et V moyennés avec la ligne précédente.
// [F] Le téléviseur lui-même n'est pas mesuré : réjecteur, filtres et ligne à retard
//     sont ceux d'un décodeur idéal aux bandes de la norme. Tranché par : la réponse
//     relevée d'un téléviseur PAL de l'époque. Ni bruit, ni écho, ni porteuse son.
//
// Phase de la sous-porteuse le long de la ligne. Le quartz PAL du ST, 32,084988 MHz
// ([D] src/core/Pacing.hpp quartzInfo « pal », comme Hatari), donne une ligne de 512
// cycles CPU à 8,021247 MHz à 50 Hz ([D] src/core/Shifter.hpp, cyclesPerLine) :
// 63,830 µs, soit 283,000 périodes de sous-porteuse (fsc × 2048 / 32,084988 MHz =
// 282,99999). Le quartz est un multiple de fsc par 2048/283 : la phase est la même au
// début de chaque ligne et d'une trame à l'autre, le motif des franges ne défile pas.
// [B] Atari 520ST/1040ST Service Manual, C026118-002 rév. B, janvier 1987, § 2.7 et
//     glossaire (archive.org/details/atari520st1040stservicemanual) : le codeur a son
//     propre quartz couleur (liste de pièces du 1040STFM NTSC : 3,579545 MHz, à côté du
//     32,0424 MHz) et une boucle à phase asservie « locks the horizontal sync signal onto
//     the color burst reference frequency » ; sans elle les couleurs dansent. La
//     sous-porteuse n'est donc pas divisée du quartz du ST, mais elle lui est verrouillée :
//     phase fixe d'une ligne à l'autre, comme ici.
// [B] Atari, Schematic Diagram (520ST/260ST), dessin C070231 rév. M, feuille 3 sur 3,
//     « WITH MODULATOR », table de référence (archive.org/details/
//     Atari_520ST_Schematic_1985, PDF sha256 cabf194b…) : PAL (cartes -002, -003, -005)
//     Y2 = 32,084988 MHz et Y3 = 4,433618 MHz ; NTSC (-001) Y2 = 32,0424 MHz et
//     Y3 = 3,579545 MHz. Une bascule 74HC74 (U41) cadencée par HSYNC compare la ligne à
//     Y3 et corrige l'oscillateur de Y2 : c'est la boucle du manuel de service. Les deux
//     quartz PAL sont dans le rapport 2048/283 (4,43361875 × 2048 / 283 = 32,0849866),
//     d'où 283 périodes par ligne de 512 cycles ; en NTSC, 227 par ligne de 508 cycles.
// [F] Phase à l'origine de l'image : arbitraire (0). La lecture de la boucle (quelle
//     entrée de la bascule, quel sens de correction) vient d'un scan à basse définition.
// La bascule de V suit la ligne ; 313 lignes par trame ([D] Shifter.hpp, linesPerFrame,
// comme Hatari video.h SCANLINES_PER_FRAME_50HZ @ 36a8acf0) est impair : une même
// ligne de l'écran change de signe à chaque trame. FrameCount compte les trames
// PRÉSENTÉES (à 60 Hz d'écran, une trame sur cinq est doublée).
// À 60 Hz (ligne de 508 cycles), le vrai signal avance de 0,79 période par ligne : non
// modélisé, l'image ne dit pas sa fréquence au shader. [F]
//
// Horloge des points : comme le câble (neost-cable.slang), déduite de la taille de
// l'image. La sortie est deux fois plus large que la source, pour que les franges à
// 4,43 MHz tiennent sous Nyquist même en basse résolution (16 MHz d'échantillonnage).
// Un point du ST est un palier : chaque point est lu une fois, coupé en kSub tranches
// dont le produit signal × sous-porteuse s'intègre exactement (formes closes), et
// chaque tranche est pondérée par le noyau pris en son centre. Deux tranches : le
// noyau est échantillonné à 16 MHz en basse résolution, et le terme à 2 fsc (8,87 MHz)
// du démodulateur se replie à 7,1 MHz, loin de la bande de chrominance que garde le
// passe-bas ; avec un seul échantillon par point (8 MHz), il revenait à 0,87 MHz et
// marbrait les aplats. Huit points de part et d'autre : ± 1,1 µs en basse résolution,
// ± 0,56 µs en moyenne. Contrôlé hors écran (tools/render_shaders.py) : un aplat
// revient à l'identique, au niveau près sur 255, en basse comme en moyenne résolution ;
// un échelon de chrominance monte de 10 à 90 % en 0,25 µs.
// Sinus et cosinus avancent par rotations, sans trigonométrie dans la boucle : 17
// points lus deux fois (deux lignes), 34 tranches par échantillon de sortie.
// Précision : float 32 bits requis (highp en GLES).

#pragma parameter NEOST_RF_BANDWIDTH "NeoST RF luma bandwidth (MHz)" 5.0 2.0 6.0 0.1
#pragma parameter NEOST_CHROMA_BANDWIDTH "NeoST PAL chroma bandwidth (MHz)" 1.3 0.5 2.0 0.05
#pragma parameter NEOST_PAL_DELAY_LINE "NeoST PAL delay line (0 = simple PAL)" 1.0 0.0 1.0 1.0

#if defined(VERTEX)

#if __VERSION__ >= 130
#define COMPAT_VARYING out
#define COMPAT_ATTRIBUTE in
#else
#define COMPAT_VARYING varying
#define COMPAT_ATTRIBUTE attribute
#endif

COMPAT_ATTRIBUTE vec4 VertexCoord;
COMPAT_ATTRIBUTE vec4 TexCoord;
COMPAT_VARYING vec2 vRawTexCoord;
uniform mat4 MVPMatrix;

void main()
{
    gl_Position = MVPMatrix * VertexCoord;
    vRawTexCoord = TexCoord.xy;
}

#elif defined(FRAGMENT)

#if defined(GL_ES) && __VERSION__ < 300
#extension GL_OES_standard_derivatives : enable
#endif
#ifdef GL_ES
#ifdef GL_FRAGMENT_PRECISION_HIGH
precision highp float;
#else
precision mediump float;
#endif
#endif

#if __VERSION__ >= 130
#define COMPAT_VARYING in
#define COMPAT_TEXTURE texture
out vec4 FragColor;
#else
#define COMPAT_VARYING varying
#define COMPAT_TEXTURE texture2D
#define FragColor gl_FragColor
#endif

// Sans dérivées (GLES 2 sans GL_OES_standard_derivatives) : fwidth vaut 0, ce qui
// coupe l'anticrénelage des bords, des lignes de balayage et du masque.
#if defined(GL_ES) && __VERSION__ < 300 && !defined(GL_OES_standard_derivatives)
#define fwidth(x) ((x) * 0.0)
#endif

COMPAT_VARYING vec2 vRawTexCoord;

#ifdef PARAMETER_UNIFORM
uniform float NEOST_RF_BANDWIDTH;
#else
#define NEOST_RF_BANDWIDTH 5.0
#endif
#ifdef PARAMETER_UNIFORM
uniform float NEOST_CHROMA_BANDWIDTH;
#else
#define NEOST_CHROMA_BANDWIDTH 1.3
#endif
#ifdef PARAMETER_UNIFORM
uniform float NEOST_PAL_DELAY_LINE;
#else
#define NEOST_PAL_DELAY_LINE 1.0
#endif

uniform int FrameCount;
uniform sampler2D Texture;
uniform vec2 InputSize;
uniform vec2 TextureSize;

// Coordonnée normalisée 0..1 de l'image, celle que le slang appelle vTexCoord.
vec2 vTexCoord;

vec4 neost_size(vec2 s)
{
    return vec4(s, 1.0 / max(s, vec2(1.0)));
}

vec4 neost_tex_Source(vec2 uv)
{
    if (TextureSize.x < 1.0 || InputSize.x < 1.0) return vec4(0.0, 0.0, 0.0, 1.0);
    vec2 lim = 0.5 / InputSize;
    return COMPAT_TEXTURE(Texture, clamp(uv, lim, 1.0 - lim) * InputSize / TextureSize);
}

const int   kTaps = 8;               // points de part et d'autre
const int   kSub  = 2;               // tranches par point
const float kPi   = 3.14159265;
const float kFsc  = 4.43361875;      // MHz — [B] BT.470-6, tableau 2, item 2.11

vec2 rotate(vec2 z, vec2 r)
{
    return vec2(z.x * r.x - z.y * r.y, z.x * r.y + z.y * r.x);
}

vec2 unitAngle(float a)
{
    return vec2(cos(a), sin(a));
}

vec3 rgbToYuv(vec3 c)
{
    float y = dot(c, vec3(0.299, 0.587, 0.114));
    return vec3(y, 0.493 * (c.b - y), 0.877 * (c.r - y));
}

void neost_main()
{
    float fpix = neost_size(InputSize).x <= 480.0 ? 8.0 : (neost_size(InputSize).y > 300.0 ? 32.0 : 16.0);
    float dt   = 1.0 / fpix;                         // µs par point
    float ds   = dt / float(kSub);                   // µs par tranche
    float xs   = vTexCoord.x * neost_size(InputSize).x;  // position en points
    float p0   = floor(xs);
    float t0   = xs * dt;
    float span = (float(kTaps) + 1.0) * dt;
    float fY   = NEOST_RF_BANDWIDTH;
    float fC   = NEOST_CHROMA_BANDWIDTH;

    float row  = floor(vTexCoord.y * neost_size(InputSize).y);
    float vCur = (row + 0.5) * neost_size(InputSize).w;
    float vPrv = max(row - 0.5, 0.5) * neost_size(InputSize).w;
    float sw   = mod(row + float(FrameCount), 2.0) < 1.0 ? 1.0 : -1.0;

    // Sous-porteuse au bord gauche de la première tranche, puis une rotation par tranche.
    float wds = 2.0 * kPi * kFsc * ds;               // radians par tranche
    vec2  ea  = unitAngle(2.0 * kPi * fract(kFsc * (p0 - float(kTaps)) * dt));
    vec2  rot = unitAngle(wds);
    // Noyaux. [F] Passe-bas : sinc de coupure fc, fenêtre de Hann sur ± span ; coupure
    // à −6 dB à fc et non −3 dB : un ordre de grandeur de filtre, pas celui de la norme.
    // x = 2 fc τ ; sin(π x) et la fenêtre cos(π τ / span) avancent par rotations.
    float tau = (p0 - float(kTaps)) * dt + 0.5 * ds - t0;   // centre de la tranche
    float xY  = 2.0 * fY * tau,  xC = 2.0 * fC * tau;
    vec2  zY  = unitAngle(kPi * xY),  rY = unitAngle(kPi * 2.0 * fY * ds);
    vec2  zC  = unitAngle(kPi * xC),  rC = unitAngle(kPi * 2.0 * fC * ds);
    vec2  zW  = unitAngle(kPi * tau / span), rW = unitAngle(kPi * ds / span);

    float lum = 0.0, sumS = 0.0, sumC = 0.0, wY = 0.0, wC = 0.0;
    vec2  uvCur = vec2(0.0), uvPrv = vec2(0.0);
    for (int k = -kTaps; k <= kTaps; k++) {
        float u = clamp((p0 + float(k) + 0.5) * neost_size(InputSize).z, 0.0, 1.0);
        vec3  a = rgbToYuv(neost_tex_Source(vec2(u, vCur)).rgb);
        vec3  b = rgbToYuv(neost_tex_Source(vec2(u, vPrv)).rgb);
        for (int j = 0; j < kSub; j++) {
            vec2 eb  = rotate(ea, rot);
            vec2 ea2 = vec2(ea.x * ea.x - ea.y * ea.y, 2.0 * ea.x * ea.y);
            vec2 eb2 = vec2(eb.x * eb.x - eb.y * eb.y, 2.0 * eb.x * eb.y);
            // Moyennes sur la tranche : sin, cos, sin 2θ, cos 2θ.
            float mS  = (ea.x - eb.x) / wds;
            float mC  = (eb.y - ea.y) / wds;
            float mS2 = (ea2.x - eb2.x) / (2.0 * wds);
            float mC2 = (eb2.y - ea2.y) / (2.0 * wds);

            float win = 0.5 + 0.5 * zW.x;
            float hY  = win * (abs(xY) < 1e-3 ? 1.0 : zY.y / (kPi * xY));
            float hC  = win * (abs(xC) < 1e-3 ? 1.0 : zC.y / (kPi * xC));

            // Ligne courante : M = Y + U sin + sw·V cos, puis 2M sin et 2M cos moyennés.
            lum  += hY * (a.x + a.y * mS + sw * a.z * mC);
            sumS += hY * mS;
            sumC += hY * mC;
            wY   += hY;
            uvCur += hC * vec2(2.0 * a.x * mS + a.y * (1.0 - mC2) + sw * a.z * mS2,
                               sw * (2.0 * a.x * mC + a.y * mS2 + sw * a.z * (1.0 + mC2)));
            // Ligne précédente : bascule opposée.
            uvPrv += hC * vec2(2.0 * b.x * mS + b.y * (1.0 - mC2) - sw * b.z * mS2,
                               -sw * (2.0 * b.x * mC + b.y * mS2 - sw * b.z * (1.0 + mC2)));
            wC   += hC;

            ea = eb;
            zY = rotate(zY, rY);  xY += 2.0 * fY * ds;
            zC = rotate(zC, rC);  xC += 2.0 * fC * ds;
            zW = rotate(zW, rW);
        }
    }
    uvCur /= wC;
    uvPrv /= wC;
    if (row < 0.5)          // première ligne : pas de ligne précédente dans l'image
        uvPrv = uvCur;
    // Réjecteur : la chrominance démodulée, remodulée telle que le filtre RF l'a laissée.
    float Y = (lum - uvCur.x * sumS - sw * uvCur.y * sumC) / wY;
    vec2 UV = mix(uvCur, 0.5 * (uvCur + uvPrv), clamp(NEOST_PAL_DELAY_LINE, 0.0, 1.0));

    float R = Y + UV.y / 0.877;
    float B = Y + UV.x / 0.493;
    float G = (Y - 0.299 * R - 0.114 * B) / 0.587;
    FragColor = vec4(clamp(vec3(R, G, B), 0.0, 1.0), 1.0);
}

void main()
{
    vTexCoord = vRawTexCoord * TextureSize / max(InputSize, vec2(1.0));
    neost_main();
}

#endif
