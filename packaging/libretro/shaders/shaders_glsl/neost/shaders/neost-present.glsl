#version 130

// GÉNÉRÉ par tools/slang_to_glsl.py depuis shaders_slang/neost/shaders/neost-present.slang : ne pas éditer à la main.
// Format GLSL de libretro (pilote gl/GLES de RetroArch) ; la source est la passe slang.

// NeoST — RetroArch slang port of the desktop CRT pass (src/gui/CrtEffectStack.cpp).
// Copyright (C) 2026 VERHILLE Arnaud
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Dernière passe : recopie la passe « verre » à l'écran, 1:1. Elle existe parce que
// la passe verre relit sa propre sortie précédente (rémanence) et que RetroArch ne
// garde de texture de retour que pour une passe qui n'est pas la dernière (même
// montage que POM2, libretro/shaders/shaders_slang/pom2/shaders/pom2-present.slang).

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

void neost_main()
{
    FragColor = vec4(neost_tex_Source(vTexCoord).rgb, 1.0);
}

void main()
{
    vTexCoord = vRawTexCoord * TextureSize / max(InputSize, vec2(1.0));
    neost_main();
}

#endif
