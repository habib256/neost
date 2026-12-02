#version 130

// GÉNÉRÉ par tools/slang_to_glsl.py depuis shaders_slang/neost/shaders/neost-cable.slang : ne pas éditer à la main.
// Format GLSL de libretro (pilote gl/GLES de RetroArch) ; la source est la passe slang.

// NeoST — RetroArch slang port of the desktop CRT pass.
// Copyright (C) 2026 VERHILLE Arnaud
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Passe 0 : le câble RGB analogique (Péritel, moniteur). Le passe-bas sinc fenêtré
// de POM2 (pom2-cable.slang), horizontal, par canal, sur la grille de la SOURCE.
// Un même câble est une fraction différente de Nyquist selon la résolution, comme le
// vrai : l'horloge des points du ST se déduit de la taille de l'image reçue.
//  · ≤ 480 points de large : basse résolution, 8 MHz — la ligne active couvre 320
//    cycles CPU à 8 MHz pour 320 points (VideoGeometry, src/core/Shifter.hpp : DE de 56
//    à 376) ;
//  · plus de 300 lignes : mono, 32 MHz (640 points en 160 cycles CPU, DE de 0 à 160) ;
//  · sinon : moyenne résolution, 16 MHz (640 points en 320 cycles).
// 0 MHz, ou une coupure au-delà de Nyquist, laisse passer l'image telle quelle.

#pragma parameter NEOST_RGB_BANDWIDTH "NeoST analog RGB bandwidth (MHz, 0 = off)" 0.0 0.0 16.0 0.1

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
uniform float NEOST_RGB_BANDWIDTH;
#else
#define NEOST_RGB_BANDWIDTH 0.0
#endif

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

const int   kTaps = 8;
const float kPi   = 3.14159265;

void neost_main()
{
    float fsMHz = neost_size(InputSize).x <= 480.0 ? 8.0 : (neost_size(InputSize).y > 300.0 ? 32.0 : 16.0);
    float cutoff = NEOST_RGB_BANDWIDTH / fsMHz;   // cycles par point
    if (NEOST_RGB_BANDWIDTH <= 0.0 || cutoff >= 0.5) {
        FragColor = vec4(neost_tex_Source(vTexCoord).rgb, 1.0);
        return;
    }
    float texel = neost_size(InputSize).z;
    float fc2   = 2.0 * cutoff;
    vec3  acc  = neost_tex_Source(vTexCoord).rgb * fc2;
    float wsum = fc2;
    for (int k = 1; k <= kTaps; k++) {
        float x = fc2 * float(k);
        float h = fc2 * (sin(kPi * x) / (kPi * x))
                      * (0.5 + 0.5 * cos(kPi * float(k) / float(kTaps + 1)));
        float dx = float(k) * texel;
        acc += (neost_tex_Source(vec2(clamp(vTexCoord.x - dx, 0.0, 1.0), vTexCoord.y)).rgb +
                neost_tex_Source(vec2(clamp(vTexCoord.x + dx, 0.0, 1.0), vTexCoord.y)).rgb) * h;
        wsum += 2.0 * h;
    }
    // Normalisé par la somme des poids : un aplat reste exactement plat.
    FragColor = vec4(acc / max(wsum, 1e-4), 1.0);
}

void main()
{
    vTexCoord = vRawTexCoord * TextureSize / max(InputSize, vec2(1.0));
    neost_main();
}

#endif
