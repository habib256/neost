#!/usr/bin/env python3
"""Génère les shaders GLSL de NeoST depuis leur source slang (packaging/libretro/shaders).

Le pilote « gl » de RetroArch (GLES du Raspberry Pi et de beaucoup d'Android, GL
de bureau ancien) ne lit que le format GLSL de libretro : un fichier par passe,
vertex et fragment séparés par #if defined(VERTEX)/#elif defined(FRAGMENT), et
des préréglages .glslp. Les passes slang restent LA source : ce script les
transpose mécaniquement, si bien que les deux jeux ne peuvent pas diverger
(`--check` le prouve en CI).

Ce que la transposition traduit, et pourquoi :
  · le bloc UBO disparaît : chaque réglage devient un uniform sous
    PARAMETER_UNIFORM (sinon son défaut en #define), comme le veut RetroArch ;
  · les tailles slang (vec4 : largeur, hauteur, inverses) se recomposent depuis les
    uniforms GLSL (InputSize, OutputSize, <alias>InputSize, OrigInputSize) ;
  · le pilote GL range une image dans une texture parfois plus grande (puissance
    de deux) : TexCoord va de 0 à InputSize/TextureSize. Le fragment retrouve la
    coordonnée normalisée 0..1 du slang, et chaque lecture repasse par une
    fonction qui borne au demi-texel (le clamp_to_edge du slang) puis remet à
    l'échelle de la texture ;
  · la rémanence (« <alias>Feedback ») devient FeedbackTexture, et le préréglage
    reçoit feedback_pass ;
  · fwidth : GLSL ES 1.00 l'obtient par GL_OES_standard_derivatives. Sans
    l'extension, il vaut 0 : bords francs, lignes et masque sans anticrénelage ;
  · uint et littéraux « 0u » : absents de GLSL ES 1.00, ramenés à int ;
  · aucune ligne #version : RetroArch pose celle du contexte (GL 2.1 de macOS compris).

  python3 tools/slang_to_glsl.py           # (ré)écrit shaders_glsl/ et presets/*/*.glslp
  python3 tools/slang_to_glsl.py --check   # échoue si un fichier généré n'est pas à jour

(c) 2026 VERHILLE Arnaud — projet NeoST.
"""
import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent / "packaging" / "libretro" / "shaders"
SLANG_DIR = ROOT / "shaders_slang"
GLSL_DIR = ROOT / "shaders_glsl"
PRESETS_DIR = ROOT / "presets"
TOOL = "tools/slang_to_glsl.py"

# Le vertex de toutes les passes slang : l'unique forme que la transposition accepte.
CANONICAL_VERTEX = [
    "layout(location = 0) in vec4 Position;",
    "layout(location = 1) in vec2 TexCoord;",
    "layout(location = 0) out vec2 vTexCoord;",
    "void main()", "{",
    "gl_Position = {inst}.MVP * Position;",
    "vTexCoord = TexCoord;",
    "}",
]

VERTEX_GLSL = """\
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
"""

# Le prologue du fragment. #extension avant toute instruction (GLSL ES 1.00 § 3.4).
# La précision haute est demandée quand le GPU l'offre : la passe RF calcule une
# phase de sous-porteuse que la demi-précision (fp16) ne tient pas.
FRAGMENT_PROLOGUE = """\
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
"""


def expand(path, seen=()):
    out = []
    for line in path.read_text().splitlines():
        m = re.match(r'\s*#include\s+"([^"]+)"', line)
        if m:
            inc = path.parent / m.group(1)
            if inc in seen:
                raise SystemExit(f"{path}: include loop on {inc}")
            out += expand(inc, seen + (inc,))
        else:
            out.append(line)
    return out


class Pass:
    """Une passe slang analysée : réglages, bloc UBO, échantillonneurs, étapes."""

    def __init__(self, path):
        self.path = path
        lines = expand(path)
        text = "\n".join(lines)
        ubo = re.search(r"layout\s*\([^)]*\)\s*uniform\s+UBO\s*\{(.*?)\}\s*(\w+)\s*;", text, re.S)
        if not ubo:
            raise SystemExit(f"{path}: no UBO block")
        self.inst = ubo.group(2)
        self.ubo_fields = re.findall(r"\b(?:float|uint|int|vec2|vec4|mat4)\s+(\w+)\s*;", ubo.group(1))
        text = text.replace(ubo.group(0), "")
        self.params = {}            # nom → ligne #pragma parameter
        self.param_defaults = {}    # nom → défaut (texte)
        for m in re.finditer(r'^\s*#pragma\s+parameter\s+(\w+)\s+"[^"]*"\s+(\S+).*$', text, re.M):
            self.params.setdefault(m.group(1), m.group(0).strip())
            self.param_defaults.setdefault(m.group(1), m.group(2))
        self.samplers = re.findall(r"uniform\s+sampler2D\s+(\w+)\s*;", text)
        common, parts, cur = [], {"vertex": [], "fragment": []}, None
        for line in text.splitlines():
            m = re.match(r"\s*#pragma\s+stage\s+(\w+)", line)
            if m:
                cur = m.group(1)
                continue
            (parts[cur] if cur else common).append(line)
        self.common, self.vertex, self.fragment = common, parts["vertex"], parts["fragment"]

    def check_vertex(self):
        got = [l.strip() for l in self.vertex if l.strip() and not l.strip().startswith("//")]
        want = [l.replace("{inst}", self.inst) for l in CANONICAL_VERTEX]
        if [re.sub(r"\s+", " ", l) for l in got] != want:
            raise SystemExit(f"{self.path}: vertex stage is not the canonical one; "
                             f"{TOOL} only transposes that form")


def sampler_glue(name, feedback_alias):
    """Fonction de lecture d'un échantillonneur slang : coordonnée normalisée 0..1."""
    if name == "Source":
        tex, size = "Texture", "InputSize",
        tsize = "TextureSize"
    elif name == "Original":
        tex, size, tsize = "OrigTexture", "OrigInputSize", "OrigTextureSize"
    elif name == feedback_alias + "Feedback":
        tex, size, tsize = "FeedbackTexture", "FeedbackInputSize", "FeedbackTextureSize"
    else:
        tex, size, tsize = name + "Texture", name + "InputSize", name + "TextureSize"
    decl = [f"uniform sampler2D {tex};", f"uniform vec2 {size};", f"uniform vec2 {tsize};"]
    body = (f"vec4 neost_tex_{name}(vec2 uv)\n{{\n"
            f"    if ({tsize}.x < 1.0 || {size}.x < 1.0) return vec4(0.0, 0.0, 0.0, 1.0);\n"
            f"    vec2 lim = 0.5 / {size};\n"
            f"    return COMPAT_TEXTURE({tex}, clamp(uv, lim, 1.0 - lim) * {size} / {tsize});\n}}\n")
    return decl, body


def translate_pass(p, alias, feedback_alias, aliases, rel_src):
    """Le fichier .glsl d'une passe."""
    p.check_vertex()
    builtins_used = set(p.ubo_fields) - set(p.params)
    known = {"MVP", "SourceSize", "OutputSize", "OriginalSize", "FinalViewportSize", "FrameCount"}
    known |= {a + "Size" for a in aliases}
    unknown = builtins_used - known
    if unknown:
        raise SystemExit(f"{p.path}: no GLSL mapping for {sorted(unknown)}")

    # Pas de « #version » : RetroArch choisit celui du contexte (aucun en GL 2.1, ce qui vaut
    # 1.10 ; 1.40 et plus en profil core ; 1.00 ou 3.00 ES). Un « #version 130 » écrit ici
    # était refusé par le contexte GL 2.1 de macOS (« version '130' is not supported », repli
    # sur le shader de base ; RetroArch 1.22.2, 2026-12-05). Le texte compile sous 1.10, 1.20,
    # 1.30, 1.40, 1.50, 3.30, ES 1.00 et ES 3.00 (glslangValidator ; recette : docs/archive/CHANGELOG_0.7.md, entrée du 2026-12-05).
    out = [f"// GÉNÉRÉ par {TOOL} depuis shaders_slang/{rel_src} : ne pas éditer à la main.",
           "// Format GLSL de libretro (pilote gl/GLES de RetroArch) ; la source est la passe slang."]
    # En-tête commun : commentaires et réglages, au niveau du fichier.
    head, shared_code = [], []
    for line in p.common:
        s = line.strip()
        if s.startswith("#version") or not s and not head:
            continue
        if s.startswith("//") or not s:
            head.append(line)
        elif s.startswith("#pragma parameter"):
            head.append(s)
        elif s.startswith("#pragma"):
            continue
        else:
            shared_code.append(line)
    while head and not head[-1].strip():
        head.pop()
    head = [l for i, l in enumerate(head) if l.strip() or (i and head[i - 1].strip())]
    out += [""] + head + ["", "#if defined(VERTEX)", "", VERTEX_GLSL.rstrip(), "",
                          "#elif defined(FRAGMENT)", "", FRAGMENT_PROLOGUE.rstrip(), ""]

    frag_text = "\n".join(shared_code + p.fragment)
    # Réglages : uniform sous PARAMETER_UNIFORM, défaut sinon.
    used_params = [n for n in p.params if re.search(rf"\b{p.inst}\.{n}\b", frag_text)]
    for n in used_params:
        out += ["#ifdef PARAMETER_UNIFORM", f"uniform float {n};", "#else",
                f"#define {n} {p.param_defaults[n]}", "#endif"]
    out.append("")

    # Tailles et compteurs.
    glue_decl, glue_fn = [], []
    need = lambda f: re.search(rf"\b{p.inst}\.{f}\b", frag_text)
    glue_fn.append("vec4 neost_size(vec2 s)\n{\n    return vec4(s, 1.0 / max(s, vec2(1.0)));\n}\n")
    if need("FrameCount"):
        glue_decl.append("uniform int FrameCount;")
    if need("OutputSize"):
        glue_decl.append("uniform vec2 OutputSize;")
    if need("OriginalSize") or need("FinalViewportSize"):
        glue_decl.append("uniform vec2 OrigInputSize;")
    if need("FinalViewportSize"):
        glue_decl.append("uniform vec2 FinalViewportSize;")
        # Un RetroArch ancien ne fournit pas FinalViewportSize en GLSL : on retombe sur
        # l'aspect que le cœur annonce (sx = 2 jusqu'à 480 points ; sy = 16/7 jusqu'à 300
        # lignes, le SC1224 des ST, src/libretro/Aspect.cpp), seul le rapport servant.
        glue_fn.append(
            "vec4 neost_final_viewport()\n{\n"
            "    if (FinalViewportSize.x >= 1.0 && FinalViewportSize.y >= 1.0)\n"
            "        return neost_size(FinalViewportSize);\n"
            "    vec2 o = max(OrigInputSize, vec2(1.0));\n"
            "    return neost_size(o * vec2(o.x <= 480.0 ? 2.0 : 1.0, o.y <= 300.0 ? 2.2857143 : 1.0));\n}\n")
    # Échantillonneurs : Source est toujours là (InputSize, TextureSize donnent vTexCoord).
    samplers = list(dict.fromkeys(["Source"] + p.samplers))
    alias_fallback = []
    for s in samplers:
        if s == "Source" or s == "Original" or s.endswith("Feedback") or s in aliases:
            pass
        else:
            raise SystemExit(f"{p.path}: unknown sampler {s}")
        d, f = sampler_glue(s, feedback_alias or "")
        if s in aliases:
            # Hors préréglage (passe chargée seule), l'alias n'existe pas : l'image
            # d'origine en tient lieu (le câble, coupé, la laisserait telle quelle).
            alias_fallback.append(f"#ifdef {s}_ALIAS\n" + "\n".join(d) + "\n#else\n"
                                  f"#define {s}Texture OrigTexture\n"
                                  f"#define {s}InputSize OrigInputSize\n"
                                  f"#define {s}TextureSize OrigTextureSize\n#endif")
            d = ["uniform sampler2D OrigTexture;", "uniform vec2 OrigInputSize;",
                 "uniform vec2 OrigTextureSize;"]
        glue_decl += d
        glue_fn.append(f)
    out += list(dict.fromkeys(glue_decl))
    out += alias_fallback
    out += ["", "// Coordonnée normalisée 0..1 de l'image, celle que le slang appelle vTexCoord.",
            "vec2 vTexCoord;", ""]
    out += [f.rstrip() + "\n" for f in glue_fn]

    # Corps du fragment, transposé.
    body = []
    for line in shared_code + p.fragment:
        s = line.strip()
        if re.match(r"layout\s*\([^)]*\)\s*(in|out)\s", s) or re.match(r"layout\s*\([^)]*\)\s*uniform\s+sampler2D", s):
            continue
        if s.startswith("#pragma") or s.startswith("#version"):
            continue
        body.append(line)
    body = "\n".join(body).strip("\n") + "\n"

    def field(m):
        f = m.group(1)
        if f in p.params:
            return f
        if f == "SourceSize":
            return "neost_size(InputSize)"
        if f == "OutputSize":
            return "neost_size(OutputSize)"
        if f == "OriginalSize":
            return "neost_size(OrigInputSize)"
        if f == "FinalViewportSize":
            return "neost_final_viewport()"
        if f == "FrameCount":
            return "FrameCount"
        if f.endswith("Size") and f[:-4] in aliases:
            return f"neost_size({f[:-4]}InputSize)"
        raise SystemExit(f"{p.path}: no GLSL mapping for {p.inst}.{f}")

    body = re.sub(rf"\b{p.inst}\.(\w+)\b", field, body)
    body = re.sub(r"\btexture\s*\(\s*(\w+)\s*,\s*", lambda m: f"neost_tex_{m.group(1)}(", body)
    body = re.sub(r"\b(\d+)u\b", r"\1", body)
    body = re.sub(r"\buint\b", "int", body)
    if not re.search(r"\bvoid\s+main\s*\(\s*\)", body):
        raise SystemExit(f"{p.path}: no fragment main()")
    body = re.sub(r"\bvoid\s+main\s*\(\s*\)", "void neost_main()", body)
    out += [body.rstrip(), "",
            "void main()", "{",
            "    vTexCoord = vRawTexCoord * TextureSize / max(InputSize, vec2(1.0));",
            "    neost_main();", "}", "", "#endif", ""]
    return "\n".join(out)


def parse_slangp(text):
    kv = {}
    for m in re.finditer(r'^\s*([A-Za-z_][\w]*)\s*=\s*"?([^"\n]*?)"?\s*$', text, re.M):
        kv[m.group(1)] = m.group(2)
    return kv


def translate_preset(path, passes_by_file):
    """Le .glslp d'un .slangp : chemins, feedback_pass, le reste à l'identique."""
    text = path.read_text()
    kv = parse_slangp(text)
    lines = [f"# GENERATED by {TOOL} from {path.name}: do not edit by hand."]
    ref = re.search(r'^#reference\s+"([^"]+)"', text, re.M)
    if ref:
        target = ref.group(1).replace("shaders_slang", "shaders_glsl").replace(".slangp", ".glslp")
        body = text.replace(ref.group(1), target)
        return "\n".join(lines) + "\n" + body
    n = int(kv["shaders"])
    aliases = {kv.get(f"alias{i}", ""): i for i in range(n) if kv.get(f"alias{i}")}
    feedback = None
    for i in range(n):
        p = passes_by_file[(path.parent / kv[f"shader{i}"]).resolve()]
        for s in p.samplers:
            if s.endswith("Feedback") and s[:-8] in aliases:
                if feedback is not None and feedback != aliases[s[:-8]]:
                    raise SystemExit(f"{path}: GLSL presets have a single feedback pass")
                feedback = aliases[s[:-8]]
    body = re.sub(r"^(\s*shader\d+\s*=\s*\"?[^\"\n]*?)\.slang(\"?\s*)$", r"\1.glsl\2", text, flags=re.M)
    if feedback is not None:
        body = re.sub(r"^(shaders\s*=\s*\d+\s*)$",
                      rf"\1\n# The persistence pass reads its own previous output.\nfeedback_pass = {feedback}",
                      body, count=1, flags=re.M)
    return "\n".join(lines) + "\n" + body


def generate():
    files = {}
    passes = {}
    for src in sorted(SLANG_DIR.rglob("*.slang")):
        passes[src.resolve()] = Pass(src)
    # Les alias et la passe de rémanence se lisent dans les préréglages ; ils doivent
    # s'accorder d'un préréglage à l'autre pour qu'un seul .glsl serve à tous.
    alias_of = {}
    for preset in sorted(SLANG_DIR.rglob("*.slangp")):
        kv = parse_slangp(preset.read_text())
        for i in range(int(kv["shaders"])):
            f = (preset.parent / kv[f"shader{i}"]).resolve()
            a = kv.get(f"alias{i}", "")
            if alias_of.setdefault(f, a) != a:
                raise SystemExit(f"{preset}: pass {f.name} has alias {a!r} here, {alias_of[f]!r} elsewhere")
    aliases = {a for a in alias_of.values() if a}
    for src, p in passes.items():
        rel = src.relative_to(SLANG_DIR.resolve())
        dst = GLSL_DIR / rel.with_suffix(".glsl")
        files[dst] = translate_pass(p, alias_of.get(src, ""), alias_of.get(src, ""), aliases, rel.as_posix())
    for preset in sorted(SLANG_DIR.rglob("*.slangp")):
        dst = GLSL_DIR / preset.relative_to(SLANG_DIR).with_suffix(".glslp")
        files[dst] = translate_preset(preset, passes)
    for preset in sorted(PRESETS_DIR.rglob("*.slangp")):
        files[preset.with_suffix(".glslp")] = translate_preset(preset, passes)
    return files


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--check", action="store_true", help="fail if a generated file is stale")
    args = ap.parse_args()
    files = generate()
    stale = []
    for dst, text in files.items():
        old = dst.read_text() if dst.exists() else None
        if old != text:
            stale.append(dst)
            if not args.check:
                dst.parent.mkdir(parents=True, exist_ok=True)
                dst.write_text(text)
    # Un .glsl/.glslp sans source slang est un reste : le signaler.
    orphans = [f for f in list(GLSL_DIR.rglob("*.glsl")) + list(GLSL_DIR.rglob("*.glslp"))
               + list(PRESETS_DIR.rglob("*.glslp")) if f not in files]
    for f in orphans:
        print(f"ORPHAN {f.relative_to(ROOT)} (no slang source)")
    if args.check:
        for f in stale:
            print(f"STALE {f.relative_to(ROOT)} — run {TOOL}")
        print("GLSL up to date" if not stale and not orphans else "GLSL out of date")
        return 1 if stale or orphans else 0
    for f in stale:
        print(f"wrote {f.relative_to(ROOT)}")
    print(f"{len(files)} files, {len(stale)} rewritten")
    return 1 if orphans else 0


if __name__ == "__main__":
    sys.exit(main())
