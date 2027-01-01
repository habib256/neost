#!/usr/bin/env python3
"""Campagne de synchronisation du cœur libretro sur une collection de disquettes.

Pour chaque image (.st/.msa/.stx/.ipf/.dim, ou une liste .m3u), options par défaut du
module (démarrage et disquette accélérés compris), mêmes entrées scriptées :

  plain     la partie jouée trame après trame : empreinte de la RAM et de l'image.
  runahead  anticipation simulée comme RetroArch (une instance) : chaque trame jouée
            cachée, état pris, N trames anticipées (la dernière montrée), état repris ;
            un retour en arrière de quelques trames de temps en temps (netplay). La RAM
            de chaque trame réelle doit être celle de `plain`.
  netplay   un invité, autre processus, autre dossier de sauvegardes, qui a joué
            autrement, reprend l'état de l'hôte à la trame K et doit coïncider ensuite
            avec `plain`. `--osk-join` : le clavier virtuel est ouvert chez l'hôte à
            la jonction (L3 bref juste avant), et utilisé après.

  python3 tools/libretro_sync_campaign.py DOSSIER… [--frames N] [--join K] [--jobs J]

Les images sont recopiées dans un dossier temporaire (le cœur écrit ses copies
privées dans le dossier des sauvegardes, jamais l'original, mais on ne prend pas le
risque). TOS : ceux de roms/ (--roms).

(c) 2026 VERHILLE Arnaud — projet NeoST.
"""
import argparse
import hashlib
import json
import multiprocessing as mp
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(HERE))
EXTS = {".st", ".msa", ".stx", ".ipf", ".scp", ".dim", ".m3u"}


def inputs(f, osk=False):
    """Entrées, fonction de la trame seule : de quoi passer des écrans titres (Espace,
    Return, feu), bouger joystick et souris. `osk` : L3 bref juste avant la jonction,
    puis la croix et A dans le clavier virtuel."""
    pad = set()
    phase = (f // 40) % 6
    if phase == 1:
        pad = {"B"} if f % 40 < 6 else set()
    elif phase == 2:
        pad = {"RIGHT"} if (f // 8) % 2 else {"UP"}
    elif phase == 4:
        pad = {"LEFT", "B"} if f % 40 < 20 else {"DOWN"}
    keys = {32} if f % 150 in (70, 71, 72) else ({13} if f % 230 in (110, 111) else set())
    dx = 3 if f % 7 == 0 else (-2 if f % 11 == 0 else 0)
    click = f % 90 < 2
    if osk:
        pad = set(pad)
        if f % 30 < 3:
            pad.add("RIGHT")
        if f % 45 == 10:
            pad.add("A")
    return pad, keys, dx, click


def apply(c, f, osk=False):
    pad, keys, dx, click = inputs(f, osk)
    c.pad[0] = pad
    c.keys = keys
    c.mouse[0], c.mouse[2] = dx, click


def h(b):
    return hashlib.sha1(b).hexdigest()[:12]


def make_core(module, work, roms, options=None):
    from libretro_frontend import Core
    system = work / "system" / "neost"
    system.mkdir(parents=True, exist_ok=True)
    for t in roms.glob("*.img"):
        if t.name.startswith(("etos", "tos")):
            shutil.copy(t, system / t.name)
    (work / "saves").mkdir(exist_ok=True)
    opts = {"neost_clock": "fixed", "neost_drive_sound": "disabled"}
    opts.update(options or {})
    return Core(module, work / "system", work / "saves", opts)


def run_plain(c, frames, join, osk_join, blob_path=None):
    out = []
    for f in range(frames):
        if osk_join and f in (join - 3, join - 2):
            c.pad[0] = {"L3"} if f == join - 3 else set()
            c.keys, c.mouse[0], c.mouse[2] = set(), 0, False
        else:
            apply(c, f, osk_join and f >= join)
        c.run(1)
        if blob_path and f == join - 1:
            blob = c.save_state()
            assert blob, "host could not serialize at the join frame"
            Path(blob_path).write_bytes(blob)
        out.append((h(c.ram()), c.frame_hash()))
    return out


def run_runahead(c, frames, ahead, ref, rollback_every=25, rollback_depth=6):
    """Anticipation simulée ; rend la première trame où la RAM diffère de `ref`, ou None."""
    states = {}
    for f in range(frames):
        apply(c, f)
        c.av_enable = 0
        c.run(1)                              # trame réelle, cachée
        s = c.save_state()
        assert s, f"serialize refused at frame {f}"
        states[f] = s
        if h(c.ram()) != ref[f][0]:
            return f"frame {f}: RAM differs from the plain run"
        for k in range(ahead):
            apply(c, f)                       # entrées prédites : celles de la trame
            c.av_enable = 3 if k == ahead - 1 else 0
            c.run(1)
        assert c.load_state(s), f"unserialize refused at frame {f}"
        c.av_enable = 3
        if f and f % rollback_every == 0 and f >= rollback_depth:
            back = f - rollback_depth
            assert c.load_state(states[back]), f"rollback to {back} refused"
            for g in range(back + 1, f + 1):
                apply(c, g)
                c.av_enable = 2 if g < f else 3
                c.run(1)
                if h(c.ram()) != ref[g][0]:
                    return f"rollback from {f} to {back}: RAM differs at frame {g}"
            c.av_enable = 3
        states.pop(f - 2 * rollback_depth, None)
    return None


def worker(args):
    module, image, frames, join, ahead, osk_join, roms, tmpdir = args
    work = Path(tempfile.mkdtemp(prefix="neost-sync-", dir=tmpdir))
    t0 = time.time()
    res = {"image": str(image), "osk_join": osk_join}
    try:
        media = work / "media"
        media.mkdir()
        if image.suffix.lower() == ".m3u":
            for line in image.read_text(errors="replace").splitlines():
                line = line.split("|")[0].strip()
                if line and not line.startswith("#") and (image.parent / line).is_file():
                    shutil.copy(image.parent / line, media / Path(line).name)
        local = media / image.name
        shutil.copy(image, local)
        blob = work / "host.state"
        # Chaque rôle dans son processus : un module par processus.
        for role in ("plain", "runahead", "guest"):
            out = work / f"{role}.json"
            r = subprocess.run([sys.executable, __file__, "--role", role, "--module", str(module),
                                "--work", str(work / role), "--content", str(local), "--blob", str(blob),
                                "--ref", str(work / "plain.json"), "--out", str(out), "--frames", str(frames),
                                "--join", str(join), "--ahead", str(ahead), "--roms", str(roms)]
                               + (["--osk-join"] if osk_join else []),
                               capture_output=True, text=True, errors="replace", timeout=1800)
            if r.returncode or not out.exists():
                tail = [ln for ln in r.stderr.splitlines() if not ln.startswith("[")][-6:]
                res[role] = f"process exit {r.returncode}: " + " | ".join(tail)
                break
            res[role] = json.loads(out.read_text())
        ref = res.get("plain")
        if isinstance(ref, dict) and isinstance(res.get("guest"), dict):
            g = res["guest"]["hashes"]
            p = ref["hashes"][join:]
            # La RAM juge l'émulation. L'image peut différer un temps sans elle : le cadrage
            # adaptatif compte son hystérésis en trames montrées (hors état), et un invité
            # neuf n'a pas montré les mêmes.
            bad = next((join + i for i, (a, b) in enumerate(zip(p, g)) if a[0] != b[0]), None)
            res["netplay"] = None if bad is None and len(g) == len(p) else f"diverged at frame {bad}"
            img = [join + i for i, (a, b) in enumerate(zip(p, g)) if a[1] != b[1]]
            res["netplay_image"] = f"{len(img)} frames framed differently, last {img[-1]}" if img else None
    except subprocess.TimeoutExpired:
        res["error"] = "timeout"
    except Exception as e:
        res["error"] = repr(e)
    finally:
        shutil.rmtree(work, ignore_errors=True)
    res["seconds"] = round(time.time() - t0, 1)
    return res


def role_main(a):
    c = make_core(Path(a.module), Path(a.work), Path(a.roms))
    assert c.load(Path(a.content)), "load failed"
    if a.role == "plain":
        hashes = run_plain(c, a.frames, a.join, a.osk_join, a.blob)
        sizes = c.lib.retro_serialize_size()
        Path(a.out).write_text(json.dumps({"hashes": hashes, "state_bytes": sizes,
                                           "last_frame": hashes[-1][1]}))
    elif a.role == "runahead":
        ref = json.loads(Path(a.ref).read_text())["hashes"]
        if a.osk_join:
            Path(a.out).write_text(json.dumps({"result": "skipped (osk scenario)"}))
            return 0
        Path(a.out).write_text(json.dumps({"result": run_runahead(c, a.frames, a.ahead, ref)}))
    else:
        # Invité : a joué autrement (feu, Espace, clavier virtuel ouvert puis fermé).
        c.pad[0] = {"UP", "B"}
        c.keys = {32}
        c.run(37)
        c.pad[0], c.keys = {"L3"}, set()
        c.run(1)
        c.pad[0] = set()
        c.run(5)
        c.savestate_context = 3               # RETRO_SAVESTATE_CONTEXT_ROLLBACK_NETPLAY
        assert c.load_state(Path(a.blob).read_bytes()), "guest refused the host's state"
        hashes = []
        for f in range(a.join, a.frames):
            apply(c, f, a.osk_join)
            c.run(1)
            hashes.append((h(c.ram()), c.frame_hash()))
        Path(a.out).write_text(json.dumps({"hashes": hashes}))
    return 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("dirs", nargs="*", type=Path)
    ap.add_argument("--module", type=Path)
    ap.add_argument("--frames", type=int, default=1200)
    ap.add_argument("--join", type=int, default=700)
    ap.add_argument("--ahead", type=int, default=2)
    ap.add_argument("--jobs", type=int, default=max(1, (mp.cpu_count() or 2) - 2))
    ap.add_argument("--osk-join", action="store_true")
    ap.add_argument("--roms", type=Path, default=ROOT / "roms")
    ap.add_argument("--json", type=Path)
    ap.add_argument("--role", choices=["plain", "runahead", "guest"])
    ap.add_argument("--work")
    ap.add_argument("--content")
    ap.add_argument("--blob")
    ap.add_argument("--ref")
    ap.add_argument("--out")
    a = ap.parse_args()
    if a.role:
        return role_main(a)
    from run_libretro import default_module
    module = (a.module or default_module()).resolve()
    images = sorted(p.resolve() for d in a.dirs for p in (d.rglob("*") if d.is_dir() else [d])
                    if p.is_file() and p.suffix.lower() in EXTS)
    tmp = tempfile.mkdtemp(prefix="neost-sync-campaign-")
    jobs = [(module, img, a.frames, a.join, a.ahead, a.osk_join, a.roms.resolve(), tmp) for img in images]
    failed = 0
    results = []
    try:
        with mp.get_context("spawn").Pool(a.jobs, maxtasksperchild=1) as pool:
            for res in pool.imap_unordered(worker, jobs):
                results.append(res)
                plain = res.get("plain")
                ra = res.get("runahead")
                problems = []
                if res.get("error"):
                    problems.append(res["error"])
                if not isinstance(plain, dict):
                    problems.append(f"plain: {plain}")
                if isinstance(ra, dict) and ra.get("result") and not str(ra["result"]).startswith("skipped"):
                    problems.append(f"runahead: {ra['result']}")
                elif ra is not None and not isinstance(ra, dict):
                    problems.append(f"runahead: {ra}")
                if res.get("netplay"):
                    problems.append(f"netplay: {res['netplay']}")
                elif isinstance(res.get("guest"), str):
                    problems.append(f"guest: {res['guest']}")
                failed += bool(problems)
                note = f"(netplay image: {res['netplay_image']})" if res.get("netplay_image") else ""
                print(f"{'FAIL' if problems else 'OK  '} {Path(res['image']).name[:60]:60s} {res['seconds']:6.1f}s "
                      + ("; ".join(problems) if problems else note), flush=True)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    if a.json:
        a.json.write_text(json.dumps(results, indent=1))
    print(f"\n{len(results) - failed}/{len(results)} images in sync (plain, run-ahead {a.ahead}, netplay join "
          f"at {a.join}{', OSK open at the join' if a.osk_join else ''})")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
