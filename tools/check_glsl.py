#!/usr/bin/env python3
"""Vérifie les shaders GLSL de NeoST sans RetroArch (packaging/libretro/shaders/shaders_glsl).

Le pilote « gl » de RetroArch compile chaque passe deux fois (vertex, fragment)
(gfx/drivers_shader/shader_glsl.c, gl_glsl_compile_shader @ v1.22.2). Une ligne
#version du fichier serait gardée en GL de bureau (130 : refusé par le contexte GL 2.1
de macOS, vu le 2026-12-05) et réécrite en GLES ; les passes générées n'en ont plus,
et RetroArch n'en pose alors aucune en contexte ancien ou GLES (défaut du pilote :
GLSL 1.10, ES 1.00), celle du contexte en profil core (1.40, 1.50, 3.30…). Puis
« #define VERTEX|FRAGMENT », « #define PARAMETER_UNIFORM » et un
« #define <alias>_ALIAS » par alias du préréglage. Ce script rejoue cela avec
glslangValidator, pour ES 1.00, ES 3.00, GLSL 1.10, 1.20 (le bureau GL 2.1 d'un Pi 3
sous Mesa), 1.30 et 1.50 (profil core), avec et sans PARAMETER_UNIFORM, avec et sans
alias, puis lie vertex et fragment (accord des varyings et des précisions).
Pour ES 1.00, les limites minimales de l'annexe A (boucles inductives à bornes
constantes, indexation par constantes) sont imposées par un fichier de
ressources : glslang ne les vérifie pas par défaut, un GPU GLES 2 si.

Il contrôle aussi :
  · que le GLSL est à jour de sa source slang (tools/slang_to_glsl.py --check) ;
  · que chaque passe GLSL déclare exactement les « #pragma parameter » de sa
    passe slang (mêmes noms, libellés, défauts et plages) ;
  · que chaque .glslp désigne des fichiers qui existent, porte les mêmes réglages
    que son .slangp et un feedback_pass là où une passe relit sa sortie.

  python3 tools/check_glsl.py        # glslangValidator requis (brew/apt glslang)

(c) 2026 VERHILLE Arnaud — projet NeoST.
"""
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import slang_to_glsl as gen  # noqa: E402

ROOT = gen.ROOT
TARGETS = [("es100", "#version 100\n"), ("es300", "#version 300 es\n"), ("gl110", "#version 110\n"),
           ("gl120", "#version 120\n"), ("gl130", "#version 130\n"), ("gl150", "#version 150\n")]


def params_of(text):
    return sorted(re.sub(r"\s+", " ", m.group(0).strip())
                  for m in re.finditer(r"^\s*#pragma\s+parameter\s+.*$", text, re.M))


def preset_kv(text):
    return gen.parse_slangp(text)


# [B] The OpenGL ES Shading Language 1.00 rev. 17, annexe A § 4-5 : le minimum qu'un
#     GPU GLES 2 doit accepter. Mis à 0, chaque entrée devient une erreur de glslang.
ES100_LIMITS = ("nonInductiveForLoops", "whileLoops", "doWhileLoops", "generalUniformIndexing",
                "generalAttributeMatrixVectorIndexing", "generalVaryingIndexing",
                "generalSamplerIndexing", "generalVariableIndexing",
                "generalConstantMatrixVectorIndexing")


def es100_config(glslang, tmp):
    conf = subprocess.run([glslang, "-c"], capture_output=True, text=True, check=True).stdout
    for key in ES100_LIMITS:
        conf, n = re.subn(rf"^{key} 1$", f"{key} 0", conf, flags=re.M)
        if n != 1:
            raise SystemExit(f"glslangValidator -c: no '{key} 1' line to tighten")
    f = Path(tmp) / "es100.conf"
    f.write_text(conf)
    return str(f)


def compile_pass(glslang, glsl, tmp, aliases, es100_conf):
    """Compile et lie une passe GLSL dans chaque configuration. Renvoie les échecs."""
    text = glsl.read_text()
    if re.search(r"^\s*#\s*version", text, re.M):
        return [f"{glsl.name}: no #version line expected (RetroArch picks the context's)"]
    program = "\n" + text
    failures = []
    for target, version in TARGETS:
        for with_params in (True, False):
            for with_alias in (True, False):
                files = []
                for stage, ext in (("VERTEX", "vert"), ("FRAGMENT", "frag")):
                    defines = f"#define {stage}\n"
                    if with_params:
                        defines += "#define PARAMETER_UNIFORM\n"
                    if with_alias:
                        defines += "".join(f"#define {a}_ALIAS\n" for a in sorted(aliases))
                    f = Path(tmp) / f"{glsl.stem}.{target}.{int(with_params)}{int(with_alias)}.{ext}"
                    f.write_text(version + defines + program)
                    files.append(f)
                conf = [es100_conf] if target == "es100" else []
                for f in files:
                    r = subprocess.run([glslang] + conf + [str(f)], capture_output=True, text=True)
                    if r.returncode:
                        failures.append(f"{glsl.name} [{target} {f.suffix[1:]} params={with_params} "
                                        f"alias={with_alias}]\n{r.stdout}{r.stderr}")
                r = subprocess.run([glslang, "-l"] + conf + [str(f) for f in files],
                                   capture_output=True, text=True)
                if r.returncode:
                    failures.append(f"{glsl.name} [{target} link params={with_params} "
                                    f"alias={with_alias}]\n{r.stdout}{r.stderr}")
    return failures


def main():
    glslang = shutil.which("glslangValidator")
    if not glslang:
        print("glslangValidator not found (brew install glslang / apt install glslang-tools)")
        return 2
    failures = 0

    # 1. À jour de la source slang.
    files = gen.generate()
    stale = [f for f, t in files.items() if not f.exists() or f.read_text() != t]
    if stale:
        failures += len(stale)
        for f in stale:
            print(f"FAIL {f.relative_to(ROOT)}: stale, run tools/slang_to_glsl.py")
    else:
        print(f"OK   {len(files)} generated files match their slang source")

    aliases = set()
    for p in ROOT.rglob("*.slangp"):
        kv = preset_kv(p.read_text())
        aliases |= {v for k, v in kv.items() if re.fullmatch(r"alias\d+", k) and v}

    # 2. Compilation et réglages, passe par passe.
    with tempfile.TemporaryDirectory() as tmp:
        es100_conf = es100_config(glslang, tmp)
        for src in sorted(gen.SLANG_DIR.rglob("*.slang")):
            rel = src.relative_to(gen.SLANG_DIR)
            glsl = gen.GLSL_DIR / rel.with_suffix(".glsl")
            if not glsl.exists():
                failures += 1
                print(f"FAIL {rel}: no GLSL counterpart")
                continue
            errs = compile_pass(glslang, glsl, tmp, aliases, es100_conf)
            sp, gp = params_of("\n".join(gen.expand(src))), params_of(glsl.read_text())
            if sp != gp:
                errs.append(f"{glsl.name}: parameters differ from the slang pass\n"
                            f"  slang only: {sorted(set(sp) - set(gp))}\n  glsl only: {sorted(set(gp) - set(sp))}")
            if errs:
                failures += len(errs)
                for e in errs:
                    print(f"FAIL {e}")
            else:
                print(f"OK   {glsl.relative_to(ROOT)} ({len(gp)} parameters, "
                      f"{len(TARGETS)} targets x 4 variants, linked)")

    # 3. Préréglages.
    for glslp in sorted(list(gen.GLSL_DIR.rglob("*.glslp")) + list(gen.PRESETS_DIR.rglob("*.glslp"))):
        text = glslp.read_text()
        refs = re.findall(r'^\s*shader\d+\s*=\s*"?([^"\n]+?)"?\s*$', text, re.M)
        refs += re.findall(r'^#reference\s+"([^"]+)"', text, re.M)
        bad = [r for r in refs if not (glslp.parent / r.strip()).exists() or not r.strip().endswith((".glsl", ".glslp"))]
        slangp = glslp.with_suffix(".slangp")
        if glslp.is_relative_to(gen.GLSL_DIR):
            slangp = gen.SLANG_DIR / glslp.relative_to(gen.GLSL_DIR).with_suffix(".slangp")
        problems = list(bad)
        if not slangp.exists():
            problems.append(f"no slang preset {slangp.name}")
        else:
            a, b = preset_kv(slangp.read_text()), preset_kv(text)
            strip = lambda kv: {k: v.replace(".slang", ".glsl") for k, v in kv.items() if k != "feedback_pass"}
            if strip(a) != strip(b):
                problems.append("keys differ from the slang preset")
            if "shaders" in b:
                n = int(b["shaders"])
                passes = [gen.GLSL_DIR / Path(glslp.parent.relative_to(gen.GLSL_DIR)) / b[f"shader{i}"]
                          for i in range(n)]
                wants = any("FeedbackTexture" in p.read_text() for p in passes if p.exists())
                fb = b.get("feedback_pass")
                if wants and (fb is None or not 0 <= int(fb) < n - 1):
                    problems.append("a pass reads FeedbackTexture but feedback_pass is missing or "
                                    "names the last pass (RetroArch keeps no feedback for it)")
        if problems:
            failures += 1
            print(f"FAIL {glslp.relative_to(ROOT)}: {problems}")
        else:
            print(f"OK   {glslp.relative_to(ROOT)} ({len(refs)} files)")

    print("\nGLSL OK" if not failures else f"\n{failures} failure(s)")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
