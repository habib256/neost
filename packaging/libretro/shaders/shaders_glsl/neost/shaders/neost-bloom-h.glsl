#version 130

// GÉNÉRÉ par tools/slang_to_glsl.py depuis shaders_slang/neost/shaders/neost-bloom-h.slang : ne pas éditer à la main.
// Format GLSL de libretro (pilote gl/GLES de RetroArch) ; la source est la passe slang.

// NeoST — RetroArch slang port of the desktop CRT pass.
// Copyright (C) 2026 VERHILLE Arnaud
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Passe 1 : halo, sélection des points lumineux et flou horizontal.

// NeoST — RetroArch slang port of the desktop CRT pass.
// Copyright (C) 2026 VERHILLE Arnaud
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Le halo (halation) partagé par neost-bloom-h et neost-bloom-v : la passe de POM2
// (pom2-bloom.inc), le rayon compté en points de la ligne de 640 du ST.
// [D] libretro glsl-shaders/bloom (hunterk, domaine public) ; genou et repliement
//     de Casso (`bloom_h.hlsl` @ 2d899adf), comme POM2.

#pragma parameter NEOST_BLOOM "NeoST bloom (halation)" 0.0 0.0 1.0 0.01
#pragma parameter NEOST_BLOOM_RADIUS "NeoST bloom radius (dots of the 640-dot line)" 2.0 0.5 6.0 0.1
#pragma parameter NEOST_BLOOM_THRESHOLD "NeoST bloom threshold" 0.5 0.0 1.0 0.01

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
uniform float NEOST_BLOOM;
#else
#define NEOST_BLOOM 0.0
#endif
#ifdef PARAMETER_UNIFORM
uniform float NEOST_BLOOM_RADIUS;
#else
#define NEOST_BLOOM_RADIUS 2.0
#endif
#ifdef PARAMETER_UNIFORM
uniform float NEOST_BLOOM_THRESHOLD;
#else
#define NEOST_BLOOM_THRESHOLD 0.5
#endif

uniform vec2 OrigInputSize;
uniform vec2 FinalViewportSize;
uniform sampler2D Texture;
uniform vec2 InputSize;
uniform vec2 TextureSize;

// Coordonnée normalisée 0..1 de l'image, celle que le slang appelle vTexCoord.
vec2 vTexCoord;

vec4 neost_size(vec2 s)
{
    return vec4(s, 1.0 / max(s, vec2(1.0)));
}

vec4 neost_final_viewport()
{
    if (FinalViewportSize.x >= 1.0 && FinalViewportSize.y >= 1.0)
        return neost_size(FinalViewportSize);
    vec2 o = max(OrigInputSize, vec2(1.0));
    return neost_size(o * vec2(o.x <= 480.0 ? 2.0 : 1.0, o.y <= 300.0 ? 2.0 : 1.0));
}

vec4 neost_tex_Source(vec2 uv)
{
    if (TextureSize.x < 1.0 || InputSize.x < 1.0) return vec4(0.0, 0.0, 0.0, 1.0);
    vec2 lim = 0.5 / InputSize;
    return COMPAT_TEXTURE(Texture, clamp(uv, lim, 1.0 - lim) * InputSize / TextureSize);
}

vec3 tap(vec2 uv, float threshold)
{
    vec3 c = neost_tex_Source(clamp(uv, 0.0, 1.0)).rgb;
    if (threshold < 0.0) return c;
    float knee = max(threshold * 0.5, 0.0001);
    float lum  = max(c.r, max(c.g, c.b));
    float soft = clamp(lum - threshold + knee, 0.0, 2.0 * knee);
    float over = max(soft * soft / (4.0 * knee), lum - threshold);
    return c * (over / max(lum, 0.0001));
}

vec3 blur(vec2 uv, vec2 stp, float threshold)
{
    vec3 acc = tap(uv, threshold) * 0.227027;
    acc += (tap(uv + stp,       threshold) + tap(uv - stp,       threshold)) * 0.1945946;
    acc += (tap(uv + stp * 2.0, threshold) + tap(uv - stp * 2.0, threshold)) * 0.1216216;
    acc += (tap(uv + stp * 3.0, threshold) + tap(uv - stp * 3.0, threshold)) * 0.054054;
    acc += (tap(uv + stp * 4.0, threshold) + tap(uv - stp * 4.0, threshold)) * 0.016216;
    return acc;
}

float bloomStepX() { return NEOST_BLOOM_RADIUS / 640.0; }
float bloomStepY()
{
    return bloomStepX() * neost_final_viewport().x / max(neost_final_viewport().y, 1.0);
}

void neost_main()
{
    if (NEOST_BLOOM <= 0.0) {
        FragColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }
    FragColor = vec4(blur(vTexCoord, vec2(bloomStepX(), 0.0), NEOST_BLOOM_THRESHOLD), 1.0);
}

void main()
{
    vTexCoord = vRawTexCoord * TextureSize / max(InputSize, vec2(1.0));
    neost_main();
}

#endif
