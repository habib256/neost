#version 130

// GÉNÉRÉ par tools/slang_to_glsl.py depuis shaders_slang/neost/shaders/neost-glass.slang : ne pas éditer à la main.
// Format GLSL de libretro (pilote gl/GLES de RetroArch) ; la source est la passe slang.

// NeoST — RetroArch slang port of the desktop CRT pass.
// Copyright (C) 2026 VERHILLE Arnaud
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Passe 3 : le tube. Le fragment « verre » de CrtEffectStack (src/gui/CrtEffectStack.cpp),
// porté comme POM2 l'a fait pour le sien (pom2-glass.slang) : baril, netteté, teinte,
// luminosité / contraste / saturation, gamma du phosphore, lignes de balayage, masque,
// halo, éclairage central, gain, rémanence, dans cet ordre. Mêmes noms de réglages
// que CrtParams (src/gui/CrtParams.h), mêmes défauts.
//
// Ce que le ST ajoute : le moniteur se choisit SEUL. Un shader slang ne reçoit du
// cœur que l'image ; or le tampon de NeoST garde une ligne par ligne de balayage, si
// bien que sa hauteur dit le moniteur (docs/LIBRETRO.md, « Shaders : ce qu'un shader
// slang peut savoir ») :
//  · plus de 300 lignes → SM124 monochrome (640 × 400 à 71 Hz) : pas de lignes de
//    balayage visibles, pas de masque, un blanc légèrement froid ; un point coloré y
//    garde sa couleur (VGA du Falcon, modes couleur du TT) ;
//  · sinon → SC1224 couleur (200 lignes, avec ou sans bordures, zoom compris).
// NEOST_MONITOR force l'un ou l'autre.

// Défauts : CrtParams (src/gui/CrtParams.h) ; plages : celles du panneau du bureau.
#pragma parameter NEOST_MONITOR "NeoST monitor: auto, SC1224 colour, SM124 mono" 0.0 0.0 2.0 1.0
#pragma parameter NEOST_BRIGHTNESS "NeoST brightness" 0.0 -0.5 0.5 0.01
#pragma parameter NEOST_CONTRAST "NeoST contrast" 1.0 0.5 1.5 0.01
#pragma parameter NEOST_SATURATION "NeoST saturation" 1.0 0.0 2.0 0.01
#pragma parameter NEOST_HUE "NeoST hue" 0.0 -0.5 0.5 0.01
#pragma parameter NEOST_SHARPNESS "NeoST sharpness (0.5 = neutral)" 0.5 0.0 1.0 0.01
#pragma parameter NEOST_PERSISTENCE "NeoST phosphor persistence" 0.4 0.0 0.95 0.01
#pragma parameter NEOST_PHOSPHOR_GAMMA "NeoST phosphor gamma" 1.0 0.6 2.6 0.05
#pragma parameter NEOST_SCANLINES "NeoST scanlines (colour monitor)" 0.25 0.0 1.0 0.01
#pragma parameter NEOST_BARREL "NeoST barrel (curvature)" 0.025 0.0 0.3 0.005
#pragma parameter NEOST_CENTER_LIGHTING "NeoST centre lighting (1 = flat)" 1.0 0.5 1.0 0.01
#pragma parameter NEOST_SHADOW_MASK "NeoST mask: off, triad, aperture grille, dot" 0.0 0.0 3.0 1.0
#pragma parameter NEOST_SHADOW_STRENGTH "NeoST mask strength" 0.5 0.0 1.0 0.01
#pragma parameter NEOST_MASK_TRIADS "NeoST mask triads across the picture" 420.0 120.0 900.0 10.0
#pragma parameter NEOST_LUMINANCE_GAIN "NeoST luminance gain" 1.0 1.0 2.0 0.01
#pragma parameter NEOST_BLOOM "NeoST bloom (halation)" 0.0 0.0 1.0 0.01
#pragma parameter NEOST_MONO_TINT "NeoST mono white tint (0 = neutral, 1 = cold)" 0.4 0.0 1.0 0.01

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
uniform float NEOST_MONITOR;
#else
#define NEOST_MONITOR 0.0
#endif
#ifdef PARAMETER_UNIFORM
uniform float NEOST_BRIGHTNESS;
#else
#define NEOST_BRIGHTNESS 0.0
#endif
#ifdef PARAMETER_UNIFORM
uniform float NEOST_CONTRAST;
#else
#define NEOST_CONTRAST 1.0
#endif
#ifdef PARAMETER_UNIFORM
uniform float NEOST_SATURATION;
#else
#define NEOST_SATURATION 1.0
#endif
#ifdef PARAMETER_UNIFORM
uniform float NEOST_HUE;
#else
#define NEOST_HUE 0.0
#endif
#ifdef PARAMETER_UNIFORM
uniform float NEOST_SHARPNESS;
#else
#define NEOST_SHARPNESS 0.5
#endif
#ifdef PARAMETER_UNIFORM
uniform float NEOST_PERSISTENCE;
#else
#define NEOST_PERSISTENCE 0.4
#endif
#ifdef PARAMETER_UNIFORM
uniform float NEOST_PHOSPHOR_GAMMA;
#else
#define NEOST_PHOSPHOR_GAMMA 1.0
#endif
#ifdef PARAMETER_UNIFORM
uniform float NEOST_SCANLINES;
#else
#define NEOST_SCANLINES 0.25
#endif
#ifdef PARAMETER_UNIFORM
uniform float NEOST_BARREL;
#else
#define NEOST_BARREL 0.025
#endif
#ifdef PARAMETER_UNIFORM
uniform float NEOST_CENTER_LIGHTING;
#else
#define NEOST_CENTER_LIGHTING 1.0
#endif
#ifdef PARAMETER_UNIFORM
uniform float NEOST_SHADOW_MASK;
#else
#define NEOST_SHADOW_MASK 0.0
#endif
#ifdef PARAMETER_UNIFORM
uniform float NEOST_SHADOW_STRENGTH;
#else
#define NEOST_SHADOW_STRENGTH 0.5
#endif
#ifdef PARAMETER_UNIFORM
uniform float NEOST_MASK_TRIADS;
#else
#define NEOST_MASK_TRIADS 420.0
#endif
#ifdef PARAMETER_UNIFORM
uniform float NEOST_LUMINANCE_GAIN;
#else
#define NEOST_LUMINANCE_GAIN 1.0
#endif
#ifdef PARAMETER_UNIFORM
uniform float NEOST_BLOOM;
#else
#define NEOST_BLOOM 0.0
#endif
#ifdef PARAMETER_UNIFORM
uniform float NEOST_MONO_TINT;
#else
#define NEOST_MONO_TINT 0.4
#endif

uniform int FrameCount;
uniform vec2 OutputSize;
uniform sampler2D Texture;
uniform vec2 InputSize;
uniform vec2 TextureSize;
uniform sampler2D OrigTexture;
uniform vec2 OrigInputSize;
uniform vec2 OrigTextureSize;
uniform sampler2D FeedbackTexture;
uniform vec2 FeedbackInputSize;
uniform vec2 FeedbackTextureSize;
#ifdef NeoSTCable_ALIAS
uniform sampler2D NeoSTCableTexture;
uniform vec2 NeoSTCableInputSize;
uniform vec2 NeoSTCableTextureSize;
#else
#define NeoSTCableTexture OrigTexture
#define NeoSTCableInputSize OrigInputSize
#define NeoSTCableTextureSize OrigTextureSize
#endif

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

vec4 neost_tex_NeoSTCable(vec2 uv)
{
    if (NeoSTCableTextureSize.x < 1.0 || NeoSTCableInputSize.x < 1.0) return vec4(0.0, 0.0, 0.0, 1.0);
    vec2 lim = 0.5 / NeoSTCableInputSize;
    return COMPAT_TEXTURE(NeoSTCableTexture, clamp(uv, lim, 1.0 - lim) * NeoSTCableInputSize / NeoSTCableTextureSize);
}

vec4 neost_tex_NeoSTGlassFeedback(vec2 uv)
{
    if (FeedbackTextureSize.x < 1.0 || FeedbackInputSize.x < 1.0) return vec4(0.0, 0.0, 0.0, 1.0);
    vec2 lim = 0.5 / FeedbackInputSize;
    return COMPAT_TEXTURE(FeedbackTexture, clamp(uv, lim, 1.0 - lim) * FeedbackInputSize / FeedbackTextureSize);
}

#define uSrcSize (neost_size(NeoSTCableInputSize).xy)
#define uOutSize (neost_size(OutputSize).xy)

float cubicWeight(float x)
{
    x = abs(x);
    if (x < 1.0) return x * x * (1.5 * x - 2.5) + 1.0;
    if (x < 2.0) return x * (x * (-0.5 * x + 2.5) - 4.0) + 2.0;
    return 0.0;
}

vec3 sampleSrc(vec2 uv)
{
    uv = clamp(uv, 0.0, 1.0);
    vec2 mag2 = uOutSize / uSrcSize;
    // Réduction horizontale (moyenne ou mono dans une fenêtre étroite) : moyenne des
    // colonnes couvertes.
    if (mag2.x < 0.995) {
        const int kBox = 8;
        float foot = (1.0 / mag2.x) / uSrcSize.x;
        vec3 acc = vec3(0.0);
        for (int i = 0; i < kBox; i++) {
            float o = ((float(i) + 0.5) / float(kBox) - 0.5) * foot;
            acc += neost_tex_NeoSTCable(vec2(clamp(uv.x + o, 0.0, 1.0), uv.y)).rgb;
        }
        return acc / float(kBox);
    }
    float mag = max(mag2.x, mag2.y);
    if (mag <= 1.25)
        return neost_tex_NeoSTCable(uv).rgb;
    vec2 coord = uv * uSrcSize - 0.5;
    vec2 f = fract(coord);
    coord = floor(coord);
    vec3 col = vec3(0.0);
    float wsum = 0.0;
    for (int j = -1; j <= 2; j++) {
        for (int i = -1; i <= 2; i++) {
            vec2 offs = vec2(float(i), float(j));
            vec2 samp = (coord + offs + 0.5) / uSrcSize;
            float w = cubicWeight(offs.x - f.x) * cubicWeight(offs.y - f.y);
            col += neost_tex_NeoSTCable(clamp(samp, 0.0, 1.0)).rgb * w;
            wsum += w;
        }
    }
    return col / max(wsum, 1e-4);
}

void neost_main()
{
    int monitor = int(NEOST_MONITOR + 0.5);
    bool mono = monitor == 2 || (monitor == 0 && uSrcSize.y > 300.0);

    vec2 cuv = vTexCoord * 2.0 - 1.0;
    float r2 = dot(cuv, cuv);
    vec2 buv = cuv * (1.0 + NEOST_BARREL * r2);
    vec2 uv  = buv * 0.5 + 0.5;
    vec2  edge     = min(uv, 1.0 - uv);
    vec2  edgeFw   = max(fwidth(uv), vec2(1e-4));
    float edgeMask = clamp(min(edge.x / edgeFw.x, edge.y / edgeFw.y), 0.0, 1.0);
    vec3 rgb = sampleSrc(uv);

    {
        float amt = (NEOST_SHARPNESS - 0.5) * 2.0;
        if (amt != 0.0) {
            vec2 t = 1.0 / uSrcSize;
            vec3 blurred = (
                sampleSrc(uv + vec2(-t.x, 0.0)) +
                sampleSrc(uv + vec2( t.x, 0.0)) +
                sampleSrc(uv + vec2(0.0, -t.y)) +
                sampleSrc(uv + vec2(0.0,  t.y))) * 0.25;
            rgb = clamp(rgb + amt * (rgb - blurred), 0.0, 1.0);
        }
    }

    if (NEOST_HUE != 0.0) {
        float Y = dot(rgb, vec3( 0.299,    0.587,    0.114));
        float U = dot(rgb, vec3(-0.14713, -0.28886,  0.436));
        float V = dot(rgb, vec3( 0.615,   -0.51499, -0.10001));
        float a  = NEOST_HUE * 3.14159265;
        float cs = cos(a), sn = sin(a);
        float Ur = U * cs - V * sn;
        float Vr = U * sn + V * cs;
        rgb = vec3(Y                 + 1.139883 * Vr,
                   Y - 0.394642 * Ur - 0.580622 * Vr,
                   Y + 2.032062 * Ur);
    }

    rgb = (rgb - 0.5) * NEOST_CONTRAST + 0.5 + NEOST_BRIGHTNESS;
    float luma = dot(rgb, vec3(0.299, 0.587, 0.114));
    rgb = mix(vec3(luma), rgb, clamp(NEOST_SATURATION, 0.0, 4.0));
    rgb = clamp(rgb, 0.0, 1.0);

    // SM124 : un écran blanc, teinté vers le froid. [F] Teinte réglée à l'œil, aucune
    // mesure du phosphore du SM124 ; tranché par : une photo calibrée d'un SM124.
    if (mono) {
        float y = dot(rgb, vec3(0.299, 0.587, 0.114));
        vec3 white = y * mix(vec3(1.0), vec3(0.92, 0.97, 1.0), NEOST_MONO_TINT);
        // En automatique, la hauteur ne suffit plus : le VGA du Falcon (480 lignes) et les
        // modes couleur du TT dépassent aussi 300 lignes. Un point coloré garde sa couleur
        // (moniteur VGA : ni lignes de balayage ni masque visibles, comme le SM124) ; une
        // image sans chroma sort comme avant. NEOST_MONITOR = 2 force le blanc du SM124.
        float chroma = max(rgb.r, max(rgb.g, rgb.b)) - min(rgb.r, min(rgb.g, rgb.b));
        rgb = mix(white, rgb, monitor == 2 ? 0.0 : smoothstep(0.02, 0.10, chroma));
    }

    if (NEOST_PHOSPHOR_GAMMA != 1.0)
        rgb = pow(max(rgb, vec3(0.0)), vec3(NEOST_PHOSPHOR_GAMMA));

    // Lignes de balayage : une ligne de la source = une ligne du faisceau. Sur le
    // SM124 (400 lignes), elles ne se voient pas : coupées.
    float outRow = uv.y * (uSrcSize.y * 2.0);
    float rowFw  = max(fwidth(outRow), 1e-4);
    float scanAA = clamp(1.0 - (rowFw - 0.5) / 0.5, 0.0, 1.0);
    float beam   = 0.5 - 0.5 * cos(3.14159265 * outRow);
    float scan   = mono ? 0.0 : NEOST_SCANLINES;
    rgb *= 1.0 - scan * (1.0 - beam) * scanAA;

    // Masque, attaché au verre : NEOST_MASK_TRIADS triades sur la largeur de l'image.
    // [F] 420 triades : ordre de grandeur d'un 14 pouces couleur, pas une mesure du
    // SC1224 ; tranché par : sa fiche technique (pas du masque) et sa largeur utile.
    // Les marches du masque sont décalées de 0,2 cellule. Sans décalage, le centre de
    // l'écran (uv = 0,5, un entier de cellules) tombe pile sur une marche, et toute la
    // colonne ou ligne centrale dépend du dernier bit de l'interpolateur, donc du pilote.
    // 0,2 plutôt qu'une fraction simple : aux échelles entières ou demi-entières
    // (400 lignes sur 800 px, 200 sur 800), les centres des pixels tombent sur les
    // multiples de 1/8 d'une cellule ; 0,2 et 0,7 (rangée décalée de 1,5) les évitent.
    int maskType = mono ? 0 : int(NEOST_SHADOW_MASK + 0.5);
    if (maskType != 0 && NEOST_SHADOW_STRENGTH > 0.0) {
        float oxBase = uv.x * NEOST_MASK_TRIADS * 3.0 + 0.2;
        float maskRow = outRow + 0.2;
        float maskFw = max(fwidth(oxBase), 1e-4);
        float maskAA = clamp(1.0 - (maskFw - 1.0) / 2.0, 0.0, 1.0);
        float ox = oxBase;
        if (maskType == 3)
            ox += (mod(floor(maskRow * 0.5), 2.0) < 1.0) ? 0.0 : 1.5;
        float strength = NEOST_SHADOW_STRENGTH * maskAA;
        int phase = int(mod(floor(ox), 3.0));
        const float maskDark = 0.5, maskLight = 1.5;
        vec3 mask = vec3(maskDark);
        if      (phase == 0) mask.r = maskLight;
        else if (phase == 1) mask.g = maskLight;
        else                 mask.b = maskLight;
        vec3 atten = mix(vec3(1.0), mask, strength);
        if (maskType == 1 || maskType == 3) {
            float vrow = mod(floor(maskRow), 3.0);
            if (vrow < 1.0) atten *= mix(1.0, 0.7, strength);
        }
        rgb *= atten;
    }

    if (NEOST_BLOOM > 0.0)
        rgb += neost_tex_Source(clamp(uv, 0.0, 1.0)).rgb * NEOST_BLOOM;

    {
        vec2 lighting = cuv * (1.0 / NEOST_CENTER_LIGHTING - 1.0);
        rgb *= exp(-dot(lighting, lighting));
    }

    rgb *= NEOST_LUMINANCE_GAIN;
    rgb *= edgeMask;

    // Rémanence, en dernier, sur la couleur finale ; aucune histoire à la première trame.
    // Comptée en trames PRÉSENTÉES : un contenu à 50 Hz sur un écran à 60 Hz voit des
    // trames doublées (docs/LIBRETRO.md).
    float retention = FrameCount == 0 ? 0.0 : clamp(NEOST_PERSISTENCE, 0.0, 0.98);
    vec3 prev = neost_tex_NeoSTGlassFeedback(vTexCoord).rgb;
    rgb = max(rgb, prev * retention - 0.5 / 256.0);

    FragColor = vec4(rgb, 1.0);
}

void main()
{
    vTexCoord = vRawTexCoord * TextureSize / max(InputSize, vec2(1.0));
    neost_main();
}

#endif
