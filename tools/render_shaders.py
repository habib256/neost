#!/usr/bin/env python3
"""Rendu hors écran des chaînes de shaders de NeoST, slang ET GLSL, sans RetroArch.

Rejoue ce que fait RetroArch avec un préréglage (passes, échelles, alias, filtres,
rémanence) sur un contexte OpenGL sans fenêtre (moderngl), deux fois :
  · slang : chaque étape compilée en SPIR-V (glslangValidator) puis rendue en
    GLSL 4.10 (spirv-cross), avec la sémantique slang (tailles vec4, MVP, alias,
    <alias>Feedback, FrameCount) ;
  · GLSL : le fichier .glsl tel que le pilote « gl » le compile (#version
    du contexte, #define VERTEX/FRAGMENT, PARAMETER_UNIFORM, <alias>_ALIAS), avec
    sa sémantique (InputSize/TextureSize, textures en puissance de deux comme
    gl2.c, FeedbackTexture).
Puis compare les deux images finales : c'est la preuve que la transposition de
tools/slang_to_glsl.py rend la même chose que la source.

Limites : le GLSL est compilé en « #version 330 » (le profil cœur de macOS refuse
130) — c'est la branche __VERSION__ >= 130 des fichiers, celle que prend aussi
GLES 3 ; la branche GLES 2 (texture2D, gl_FragColor) n'est vérifiée que par
compilation (tools/check_glsl.py). Le rendu passe par le pilote OpenGL de l'hôte
(Apple sur Metal, Mesa llvmpipe sous Linux), pas par celui d'un Pi.

  python3 tools/render_shaders.py --compare            # toutes les mires, tous les préréglages
  python3 tools/render_shaders.py --preset neost-rf --input mire.png --out rf.png
  Dépendances : moderngl, numpy, Pillow (pip), glslangValidator, spirv-cross.

(c) 2026 VERHILLE Arnaud — projet NeoST.
"""
import argparse
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import slang_to_glsl as gen  # noqa: E402

try:
    import moderngl
    import numpy as np
    from PIL import Image
except ImportError as e:  # pragma: no cover
    print(f"SKIP: {e.name} missing (pip install moderngl numpy pillow)")
    sys.exit(0 if "--skip-ok" in sys.argv else 2)


def next_pow2(n):
    p = 1
    while p < n:
        p *= 2
    return p


# ---------------------------------------------------------------- mires ----------
def test_card(kind):
    """Mires synthétiques, aux tailles exactes du tampon du cœur (docs/LIBRETRO.md)."""
    if kind == "low":            # basse résolution, zone active 320 × 200
        w, h = 320, 200
    elif kind == "border":       # basse résolution avec bordures, 416 × 276
        w, h = 416, 276
    elif kind == "med":          # moyenne résolution 640 × 200
        w, h = 640, 200
    else:                        # mono 640 × 400
        w, h = 640, 400
    y, x = np.mgrid[0:h, 0:w]
    img = np.zeros((h, w, 3), np.float32)
    if kind == "mono":
        img[:] = ((x // 8 + y // 16) % 2)[..., None]
        img[(y % 16 < 8) & (x % 2 == 0) & (y > h // 2)] = 1.0
        return (img * 255).astype(np.uint8)
    # Huit barres de couleur de la palette ST (niveaux 0-7 sur 3 bits).
    bars = [(7, 7, 7), (7, 7, 0), (0, 7, 7), (0, 7, 0), (7, 0, 7), (7, 0, 0), (0, 0, 7), (0, 0, 0)]
    top = y < h * 0.45
    for i, c in enumerate(bars):
        sel = top & (x * 8 // w == i)
        img[sel] = np.array(c) / 7.0
    # Dégradé de gris (8 niveaux), lignes verticales d'un point, damier fin, texte simulé.
    mid = (y >= h * 0.45) & (y < h * 0.6)
    img[mid] = ((x[mid] * 8 // w) / 7.0)[..., None]
    low = y >= h * 0.6
    img[low & (x < w // 3)] = ((x % 2 == 0)[low & (x < w // 3)])[..., None]
    sel = low & (x >= w // 3) & (x < 2 * w // 3)
    img[sel] = (((x + y) % 2 == 0)[sel])[..., None] * np.array([1.0, 0.43, 0.0])
    sel = low & (x >= 2 * w // 3)
    img[sel] = np.array([0.0, 0.0, 0.57])
    txt = sel & (y % 10 < 7) & (x % 8 < 6) & ((x // 8 + y // 10) % 3 != 0) & (x % 3 != 1)
    img[txt] = 1.0
    if kind == "border":
        img[(y < 30) | (y >= h - 46) | (x < 48) | (x >= w - 48)] = np.array([0.0, 0.0, 0.29])
    return (np.clip(img, 0, 1) * 255).astype(np.uint8)


# -------------------------------------------------------------- préréglages -------
def read_preset(path):
    text = path.read_text()
    ref = re.search(r'^#reference\s+"([^"]+)"', text, re.M)
    if ref:
        return read_preset((path.parent / ref.group(1)).resolve())
    kv = gen.parse_slangp(text)
    n = int(kv["shaders"])
    passes = []
    for i in range(n):
        st = kv.get(f"scale_type{i}", "source")
        passes.append({
            "file": (path.parent / kv[f"shader{i}"]).resolve(),
            "alias": kv.get(f"alias{i}", ""),
            "linear": kv.get(f"filter_linear{i}", "false") == "true",
            "type_x": kv.get(f"scale_type_x{i}", st),
            "type_y": kv.get(f"scale_type_y{i}", st),
            "sx": float(kv.get(f"scale_x{i}", kv.get(f"scale{i}", "1.0"))),
            "sy": float(kv.get(f"scale_y{i}", kv.get(f"scale{i}", "1.0"))),
        })
    params = {}
    names = kv.get("parameters", "")
    for name in filter(None, names.split(";")):
        params[name] = float(kv[name])
    return {"passes": passes, "params": params, "feedback": int(kv.get("feedback_pass", -1))}


def pass_sizes(preset, src, viewport):
    sizes, cur = [], src
    for i, p in enumerate(preset["passes"]):
        last = i == len(preset["passes"]) - 1
        def dim(t, s, c, v):
            if t == "viewport":
                return max(1, round(v * s))
            if t == "absolute":
                return int(s)
            return max(1, round(c * s))
        w = viewport[0] if last else dim(p["type_x"], p["sx"], cur[0], viewport[0])
        h = viewport[1] if last else dim(p["type_y"], p["sy"], cur[1], viewport[1])
        sizes.append((w, h))
        cur = (w, h)
    return sizes


def parameter_defaults(files):
    d = {}
    for f in files:
        for m in re.finditer(r'#pragma\s+parameter\s+(\w+)\s+"[^"]*"\s+(\S+)', "\n".join(gen.expand(f))):
            d.setdefault(m.group(1), float(m.group(2)))
    return d


QUAD = np.array([0, 0, 1, 0, 0, 1, 1, 1], np.float32)
ORTHO = np.array([[2, 0, 0, 0], [0, 2, 0, 0], [0, 0, -1, 0], [-1, -1, 0, 1]], np.float32)  # colonnes


def set_uniform(prog, name, value):
    if name in prog:
        u = prog[name]
        if isinstance(value, (tuple, list)):
            u.value = tuple(value)
        else:
            u.value = value


# ------------------------------------------------------------------- slang -------
def slang_program(ctx, path, tmp):
    p = gen.Pass(path)
    srcs = {}
    for stage, lines in (("vert", p.vertex), ("frag", p.fragment)):
        text = "#version 450\n" + "\n".join(
            l for l in gen.expand(path)
            if not re.match(r"\s*#(version|pragma)\b", l)) + "\n"
        # Découpage comme RetroArch : commun + étape.
        common, parts, cur = [], {"vertex": [], "fragment": []}, None
        for line in gen.expand(path):
            m = re.match(r"\s*#pragma\s+stage\s+(\w+)", line)
            if m:
                cur = m.group(1)
                continue
            if re.match(r"\s*#pragma\s+(parameter|name|format)\b", line):
                continue
            (parts[cur] if cur else common).append(line)
        src = "\n".join(common + parts["vertex" if stage == "vert" else "fragment"]) + "\n"
        f = Path(tmp) / f"{path.stem}.{stage}"
        f.write_text(src)
        spv = str(f) + ".spv"
        subprocess.run(["glslangValidator", "-V", "--target-env", "vulkan1.0", "-S", stage, str(f), "-o", spv],
                       check=True, capture_output=True)
        out = subprocess.run(["spirv-cross", spv, "--version", "410", "--no-es", "--no-420pack-extension",
                              "--glsl-emit-ubo-as-plain-uniforms"], check=True, capture_output=True, text=True)
        srcs[stage] = out.stdout
    prog = ctx.program(vertex_shader=srcs["vert"], fragment_shader=srcs["frag"])
    return prog, p.inst


def render_slang(ctx, preset, frames, src_img, viewport, params, tmp):
    passes = preset["passes"]
    progs = [slang_program(ctx, p["file"], tmp) for p in passes]
    h, w = src_img.shape[:2]
    sizes = pass_sizes(preset, (w, h), viewport)
    orig = ctx.texture((w, h), 3, np.ascontiguousarray(src_img).tobytes())
    outs = [ctx.texture(s, 4) for s in sizes]
    fbos = [ctx.framebuffer([t]) for t in outs]
    fb_idx = next((i for i, p in enumerate(passes) if p["alias"] and any(
        (p["alias"] + "Feedback") in pp["file"].read_text() for pp in passes)), -1)
    feedback = ctx.texture(sizes[fb_idx], 4) if fb_idx >= 0 else None
    if feedback:
        feedback.write(bytes(sizes[fb_idx][0] * sizes[fb_idx][1] * 4))
    for t in [orig] + outs + ([feedback] if feedback else []):
        t.repeat_x = t.repeat_y = False
    vbo = ctx.buffer(QUAD.tobytes())
    for frame in range(frames):
        for i, (p, (prog, inst)) in enumerate(zip(passes, progs)):
            src = orig if i == 0 else outs[i - 1]
            src.filter = (moderngl.LINEAR, moderngl.LINEAR) if p["linear"] else (moderngl.NEAREST, moderngl.NEAREST)
            sw, sh = (w, h) if i == 0 else sizes[i - 1]
            ow, oh = sizes[i]
            u = lambda n: f"{inst}.{n}"
            set_uniform(prog, u("MVP"), tuple(ORTHO.flatten()))
            set_uniform(prog, u("SourceSize"), (sw, sh, 1 / sw, 1 / sh))
            set_uniform(prog, u("OriginalSize"), (w, h, 1 / w, 1 / h))
            set_uniform(prog, u("OutputSize"), (ow, oh, 1 / ow, 1 / oh))
            set_uniform(prog, u("FinalViewportSize"), (viewport[0], viewport[1], 1 / viewport[0], 1 / viewport[1]))
            set_uniform(prog, u("FrameCount"), frame)
            for j, q in enumerate(passes[:i]):
                if q["alias"]:
                    qw, qh = sizes[j]
                    set_uniform(prog, u(q["alias"] + "Size"), (qw, qh, 1 / qw, 1 / qh))
            for name, v in params.items():
                set_uniform(prog, u(name), v)
            unit = 0
            bind = {"Source": src, "Original": orig}
            for j, q in enumerate(passes[:i]):
                if q["alias"]:
                    bind[q["alias"]] = outs[j]
            if feedback and passes[fb_idx]["alias"]:
                bind[passes[fb_idx]["alias"] + "Feedback"] = feedback
            for name, tex in bind.items():
                if name in prog:
                    tex.use(unit)
                    prog[name].value = unit
                    unit += 1
            vao = ctx.vertex_array(prog, [(vbo, "2f", "Position")] +
                                   ([(vbo, "2f", "TexCoord")] if "TexCoord" in prog else []))
            fbos[i].use()
            fbos[i].viewport = (0, 0, ow, oh)
            vao.render(moderngl.TRIANGLE_STRIP)
            vao.release()
        if feedback:
            ctx.copy_framebuffer(feedback, fbos[fb_idx])
    data = fbos[-1].read(components=3)
    return np.frombuffer(data, np.uint8).reshape(sizes[-1][1], sizes[-1][0], 3)


# -------------------------------------------------------------------- GLSL -------
def glsl_program(ctx, path, aliases):
    text = path.read_text()
    assert not re.search(r"^\s*#\s*version", text, re.M), path   # RetroArch pose celle du contexte
    body = "\n" + text
    progs = {}
    for stage in ("VERTEX", "FRAGMENT"):
        defines = f"#define {stage}\n#define PARAMETER_UNIFORM\n" + "".join(f"#define {a}_ALIAS\n" for a in aliases)
        progs[stage] = "#version 330\n" + defines + body
    return ctx.program(vertex_shader=progs["VERTEX"], fragment_shader=progs["FRAGMENT"])


def render_glsl(ctx, preset, frames, src_img, viewport, params):
    passes = preset["passes"]
    aliases = [p["alias"] for p in passes if p["alias"]]
    progs = [glsl_program(ctx, p["file"], aliases) for p in passes]
    h, w = src_img.shape[:2]
    sizes = pass_sizes(preset, (w, h), viewport)
    # Comme gl2.c : textures en puissance de deux, l'image dans un coin.
    def pot_tex(sz):
        side = next_pow2(max(sz))
        t = ctx.texture((side, side), 4)
        t.write(bytes(side * side * 4))
        t.repeat_x = t.repeat_y = False
        return t
    orig = pot_tex((w, h))
    rgba = np.concatenate([src_img, np.full((h, w, 1), 255, np.uint8)], axis=2)
    orig.write(np.ascontiguousarray(rgba).tobytes(), viewport=(0, 0, w, h))
    outs = [pot_tex(s) for s in sizes[:-1]]
    final = ctx.texture(sizes[-1], 4)
    fbos = [ctx.framebuffer([t]) for t in outs] + [ctx.framebuffer([final])]
    fb_idx = preset["feedback"]
    feedback = pot_tex(sizes[fb_idx]) if fb_idx >= 0 else None
    fb_fbo = ctx.framebuffer([feedback]) if feedback else None
    vbo_pos = ctx.buffer(QUAD.tobytes())
    for frame in range(frames):
        for i, (p, prog) in enumerate(zip(passes, progs)):
            src = orig if i == 0 else outs[i - 1]
            src.filter = (moderngl.LINEAR, moderngl.LINEAR) if p["linear"] else (moderngl.NEAREST, moderngl.NEAREST)
            sw, sh = (w, h) if i == 0 else sizes[i - 1]
            tw, th = src.size
            ow, oh = sizes[i]
            tc = QUAD.reshape(4, 2) * np.array([sw / tw, sh / th], np.float32)
            vbo_tc = ctx.buffer(np.concatenate([tc, np.zeros((4, 2), np.float32)], axis=1).astype(np.float32).tobytes())
            set_uniform(prog, "MVPMatrix", tuple(ORTHO.flatten()))
            set_uniform(prog, "InputSize", (sw, sh))
            set_uniform(prog, "TextureSize", (tw, th))
            set_uniform(prog, "OutputSize", (ow, oh))
            set_uniform(prog, "OrigInputSize", (w, h))
            set_uniform(prog, "OrigTextureSize", orig.size)
            set_uniform(prog, "FinalViewportSize", viewport)
            set_uniform(prog, "FrameCount", frame)
            for name, v in params.items():
                set_uniform(prog, name, v)
            bind = {"Texture": src, "OrigTexture": orig}
            for j, q in enumerate(passes[:i]):
                if q["alias"]:
                    bind[q["alias"] + "Texture"] = outs[j]
                    set_uniform(prog, q["alias"] + "InputSize", sizes[j])
                    set_uniform(prog, q["alias"] + "TextureSize", outs[j].size)
            if feedback:
                bind["FeedbackTexture"] = feedback
                set_uniform(prog, "FeedbackInputSize", sizes[fb_idx])
                set_uniform(prog, "FeedbackTextureSize", feedback.size)
            unit = 0
            for name, tex in bind.items():
                if name in prog:
                    tex.use(unit)
                    prog[name].value = unit
                    unit += 1
            vao = ctx.vertex_array(prog, [(vbo_pos, "2f", "VertexCoord")] +
                                   ([(vbo_tc, "4f", "TexCoord")] if "TexCoord" in prog else []))
            fbos[i].use()
            fbos[i].viewport = (0, 0, ow, oh)
            vao.render(moderngl.TRIANGLE_STRIP)
            vao.release()
            vbo_tc.release()
        if feedback:
            # gl2.c échange les FBO ; une copie de la région vaut l'échange ici.
            ctx.copy_framebuffer(fb_fbo, fbos[fb_idx])
    data = fbos[-1].read(components=3)
    return np.frombuffer(data, np.uint8).reshape(sizes[-1][1], sizes[-1][0], 3)


def make_context():
    for kw in ({}, {"backend": "egl"}):
        try:
            return moderngl.create_standalone_context(require=330, **kw)
        except Exception as e:  # noqa: BLE001
            err = e
    raise RuntimeError(err)


def preset_paths(name):
    slangp = gen.SLANG_DIR / "neost" / f"{name}.slangp"
    glslp = gen.GLSL_DIR / "neost" / f"{name}.glslp"
    return slangp, glslp


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--compare", action="store_true", help="slang against GLSL, every preset and card")
    ap.add_argument("--preset", default="neost-auto")
    ap.add_argument("--format", choices=["slang", "glsl"], default="slang")
    ap.add_argument("--input", help="picture to feed (PNG/PPM); default: a test card")
    ap.add_argument("--card", default="low", choices=["low", "border", "med", "mono"])
    ap.add_argument("--viewport", default="1280x800")
    ap.add_argument("--frames", type=int, default=3)
    ap.add_argument("--set", action="append", default=[], help="NAME=VALUE, a shader parameter")
    ap.add_argument("--out", help="PNG to write")
    ap.add_argument("--save-dir", help="--compare: write every pair of pictures here")
    ap.add_argument("--tolerance", type=int, default=3, help="--compare: max difference per channel (0-255)")
    ap.add_argument("--skip-ok", action="store_true", help="exit 0 with SKIP when no GL context exists")
    args = ap.parse_args()
    for tool in ("glslangValidator", "spirv-cross"):
        if not shutil.which(tool):
            print(f"SKIP: {tool} not found")
            return 0 if args.skip_ok else 2
    try:
        ctx = make_context()
    except Exception as e:  # noqa: BLE001
        print(f"SKIP: no OpenGL 3.3 context ({e})")
        return 0 if args.skip_ok else 2
    print(f"GL: {ctx.info['GL_RENDERER']} / {ctx.info['GL_VERSION']}")
    vw, vh = (int(v) for v in args.viewport.split("x"))
    sets = {k: float(v) for k, v in (s.split("=", 1) for s in args.set)}

    with tempfile.TemporaryDirectory() as tmp:
        if not args.compare:
            img = np.array(Image.open(args.input).convert("RGB")) if args.input else test_card(args.card)
            # L'image du cœur, ligne 0 en haut ; OpenGL lit la ligne 0 en bas.
            img = img[::-1].copy()
            slangp, glslp = preset_paths(args.preset)
            path = slangp if args.format == "slang" else glslp
            pre = read_preset(path)
            params = parameter_defaults(p["file"] for p in read_preset(slangp)["passes"])
            params.update(pre["params"])
            params.update(sets)
            if args.format == "slang":
                out = render_slang(ctx, pre, args.frames, img, (vw, vh), params, tmp)
            else:
                out = render_glsl(ctx, pre, args.frames, img, (vw, vh), params)
            Image.fromarray(out[::-1]).save(args.out or f"{args.preset}-{args.format}.png")
            print(f"wrote {args.out or args.preset + '-' + args.format + '.png'}")
            return 0

        failures = 0
        presets = sorted(p.stem for p in (gen.SLANG_DIR / "neost").glob("*.slangp"))
        # Deux fenêtres : une échelle 4:1 nette et une échelle non entière.
        for viewport in ((vw, vh), (1067, 667)):
            for name in presets:
                slangp, glslp = preset_paths(name)
                ps, pg = read_preset(slangp), read_preset(glslp)
                params = parameter_defaults(p["file"] for p in ps["passes"])
                params.update(ps["params"])
                params.update(sets)
                if pg["params"] != ps["params"]:
                    failures += 1
                    print(f"FAIL {name}: preset parameters differ")
                for card in ("low", "border", "med", "mono"):
                    img = test_card(card)[::-1].copy()
                    a = render_slang(ctx, ps, args.frames, img, viewport, params, tmp)
                    b = render_glsl(ctx, pg, args.frames, img, viewport, params)
                    d = np.abs(a.astype(int) - b.astype(int))
                    over = (d > args.tolerance).any(axis=2)
                    # Le masque est une fonction en marches (floor) : un pixel dont la
                    # coordonnée tombe à un ULP d'une marche change de phase selon
                    # l'arrondi de l'interpolateur, ici différent entre les deux chemins
                    # (uv réel contre uv × TextureSize / InputSize). Ces bascules sont
                    # isolées et rares ; une erreur de transposition, elle, fait des plages.
                    # Vérifié : avec NEOST_SHADOW_STRENGTH=0, aucun pixel ne dépasse.
                    pad = np.pad(over, 1)
                    neigh = sum(pad[1 + dy:pad.shape[0] - 1 + dy, 1 + dx:pad.shape[1] - 1 + dx]
                                for dy in (-1, 0, 1) for dx in (-1, 0, 1) if dy or dx)
                    clustered = int((over & (neigh >= 2)).sum())
                    isolated = int(over.sum()) - clustered
                    bad = clustered + max(0, isolated - over.size // 10000)
                    tag = f"{name:16s} {card:6s} {viewport[0]}x{viewport[1]}"
                    if args.save_dir:
                        Path(args.save_dir).mkdir(parents=True, exist_ok=True)
                        stem = f"{name}-{card}-{viewport[0]}x{viewport[1]}"
                        Image.fromarray(a[::-1]).save(Path(args.save_dir) / f"{stem}-slang.png")
                        Image.fromarray(b[::-1]).save(Path(args.save_dir) / f"{stem}-glsl.png")
                    status = "OK  " if bad == 0 else "FAIL"
                    failures += bad != 0
                    print(f"{status} {tag} max {d.max():3d} mean {d.mean():.4f}"
                          f" step flips {isolated} clustered {clustered}")
        print("\nRENDER slang == GLSL" if not failures else f"\n{failures} failure(s)")
        return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
