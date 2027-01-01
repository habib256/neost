#!/usr/bin/env python3
# =============================================================================
#  run_game_replay.py — Des parties jouées, identiques à l'image près avec Hatari.
#
#  POURQUOI. Les étalons voient des écrans fixes et des démos. Une partie fait passer entrées, IRQ, FDC et
#  vidéo ensemble, sur des milliers de trames : une dérive d'un cycle finit par changer le jeu.
#
#  COMMENT. tests/replays/replays.json donne le disque, les touches, les changements de disquette et un
#  script joystick. Hatari et NeoST
#  jouent les mêmes masques (tools/compare_titles.py --joy), et chaque trame demandée doit rester sous
#  max_diff %. Échelon `hatari` : un vert dit « d'accord avec Hatari », pas « comme le fer ».
#  Les diagnostics d'échecs connus sont exclus par défaut, demandés par --only et
#  comptés à part. Ils ne valident jamais la compatibilité d'un jeu.
#  --manifest permet aussi les parcours natifs ref_kind=snapshot : image finale
#  inspectée + absence de halt + médias intacts, comptés séparément de Hatari.
#
#  Usage : run_game_replay.py [--only ID]
#  Code 77 sans Pillow, sans Hatari, ou si aucun disque n'est présent.
#
#  (c) 2026 VERHILLE Arnaud — projet NeoST. Outil de test.
# =============================================================================
from __future__ import annotations

import argparse
import hashlib
import json
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from suite_result import report_cases

ROOT = Path(__file__).resolve().parent.parent


def unique_fields(pairs):
    """Un doublon JSON peut masquer une trame, une erreur ou une empreinte."""
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"Duplicate JSON field: {key}")
        result[key] = value
    return result


def snapshot_args(args: list[str], work: Path) -> list[str]:
    """Isoler les disquettes des deux lecteurs et les changements datés."""
    cmd = list(args)
    copies = {}
    for i, option in enumerate(args):
        if option not in ("--disk", "--diskb", "--disk-at"):
            continue
        j = i + (2 if option == "--disk-at" else 1)
        if j >= len(args):
            raise ValueError(f"Missing file for {option}")
        source = (ROOT / args[j]).resolve()
        if source not in copies:
            dest = work / f"drive-{len(copies)}{source.suffix}"
            shutil.copyfile(source, dest)
            copies[source] = str(dest)
        cmd[j] = copies[source]
    # Empêcher le montage par défaut de disks/diskA.st.
    if "--disk" not in args and "--no-disk" not in args:
        cmd.append("--no-disk")
    return cmd


def play_snapshot(r: dict, work: Path) -> tuple[int, list[str]]:
    """Parcours natif inspecté : aucune conclusion d'accord avec Hatari ou le matériel."""
    try:
        from PIL import Image
    except ImportError:
        return 77, ["Pillow missing"]
    for path, expected in r["media_sha256"].items():
        if hashlib.sha256((ROOT / path).read_bytes()).hexdigest() != expected:
            return 1, [f"Unexpected source media: {path}"]
    shot = work / "native.ppm"
    shot.unlink(missing_ok=True)
    exe = "neost-headless.exe" if sys.platform == "win32" else "neost-headless"
    cmd = [str(ROOT / "build" / exe), *snapshot_args(r["args"], work), "--screenshot", str(shot)]
    done = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, timeout=1800)
    for path, expected in r["media_sha256"].items():
        if hashlib.sha256((ROOT / path).read_bytes()).hexdigest() != expected:
            return 1, [f"Source media changed during replay: {path}"]
    if done.returncode != 0 or "CPU halted" in done.stdout + done.stderr:
        return 1, [f"Native replay failed or halted: {done.stderr.strip()[-400:]}"]
    if not shot.exists():
        return 1, ["Missing final native capture"]
    with Image.open(shot) as img:
        rgb = img.convert("RGB")
        if list(rgb.size) != r["size"]:
            note = f"Unexpected final size: {rgb.size}, expected {r['size']}"
            # Diagnostic seulement : décrire le champ commun avec les anciens
            # témoins PAL sans accepter un changement du cadre complet.
            if rgb.size == (416, 285) and r["size"] == [416, 276]:
                common = hashlib.sha256(rgb.crop((0, 9, 416, 285)).tobytes()).hexdigest()
                state = "matches" if common == r["rgb_sha256"] else "differs"
                note += f"; historical PAL area {state} (RGB SHA-256 {common})"
            return 1, [note]
        actual = hashlib.sha256(rgb.tobytes()).hexdigest()
        if actual != r["rgb_sha256"]:
            return 1, [f"Unexpected final scene (snapshot checkpoint): RGB SHA-256 {actual}"]
    return 0, ["snapshot only; no hardware or Hatari verdict"]


def compare_argv(r: dict, work: Path) -> list[str]:
    """Options de compare_titles.py pour un parcours du manifeste (sans SORTIE ni DISQUE).

    Partagé avec cpu_swap_gate.py, qui rejoue la même partie dans NeoST seul.
    """
    cmd = ["--machine", r["machine"], "--rom", r["rom"], "--mem", str(r["mem"]),
           "--frames", ",".join(map(str, r["frames"])), "--window", str(r.get("window", 6)), "--step", str(r.get("step", 2)),
           "--jobs", "1"]
    for field in ("fdc_seed", "hatari_seed", "key_hold", "offset", "mouse_step", "hatari_delay", "hatari_delay_from"):
        if field in r:
            cmd += ["--" + field.replace("_", "-"), str(r[field])]
    if "joy" in r:                                     # sans joystick : un titre qui se joue à la souris
        joy = work / "joy.txt"
        joy.write_text(" ".join([r["joy"]] * r.get("joy_repeat", 1)) + "\n")
        cmd += ["--joy", f'{r["joy_at"]}:{joy}']
    if "auto" in r:                                    # programme lancé sans passer par le bureau : TOS 1.04 ou plus
        cmd += ["--auto", r["auto"]]
    if "disk_b" in r:
        cmd += ["--disk-b", r["disk_b"]]
    for at in r.get("keys", []):
        cmd += ["--key", f"{at}:57"]
    for at, code in r.get("scancodes", []):            # autre touche que l'espace : [trame, scancode décimal]
        cmd += ["--key", f"{at}:{code}"]
    for at, script in r.get("mouse", []):
        cmd += ["--mouse", f"{at}:{script}"]
    for at, disk in r.get("swaps", []):                # changement de disquette : [trame, chemin]
        cmd += ["--swap", f"{at}:{disk}"]
    return cmd


def play(r: dict, work: Path) -> tuple[int, list[str]]:
    if r.get("ref_kind") == "snapshot":
        return play_snapshot(r, work)
    cmd = [sys.executable, str(ROOT / "tools" / "compare_titles.py"), str(work / "out"), r["disk"],
           *compare_argv(r, work)]
    summary = work / "out" / "summary.json"
    summary.unlink(missing_ok=True)
    done = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, timeout=1800)
    if done.returncode == 77:
        return 77, [done.stdout.strip()]
    if done.returncode != 0:
        return 1, [done.stderr.strip()[-400:]]
    try:
        rows = json.loads(summary.read_text(), object_pairs_hook=unique_fields)
    except (OSError, ValueError) as exc:
        return 1, [f"Cannot read comparison summary: {exc}"]
    if (not isinstance(rows, list) or len(rows) != 1 or not isinstance(rows[0], dict)
            or rows[0].get("disk") != Path(r["disk"]).name):
        return 1, ["Expected exactly one result for the requested disk"]
    if not all(key in rows[0] for key in ("neost_halted", "hatari_halted")):
        return 1, ["Missing CPU halt status in comparison summary"]
    return assess(r, rows[0])


def assess(r: dict, row: dict) -> tuple[int, list[str]]:
    """Un accord pixel ne suffit pas si le CPU est arrêté ou une capture manque."""
    if not isinstance(row, dict) or not isinstance(row.get("frames"), dict):
        return 1, ["Invalid frame report"]
    if "error" in row:
        return 1, [str(row["error"]) or "Unspecified comparison error"]
    if any(type(row.get(f"{name}_halted", False)) is not bool for name in ("neost", "hatari")):
        return 1, ["Invalid CPU halt flag"]
    if not r.get("diagnostic"):
        halted = [name for name in ("neost", "hatari") if row.get(f"{name}_halted")]
        if halted:
            return 1, [f'CPU halted: {", ".join(halted)}']
    frames = r.get("frames")
    if (not isinstance(frames, list) or not frames or any(type(f) is not int or f <= 0 for f in frames)
            or len(set(frames)) != len(frames)):
        return 1, ["Expected distinct positive frame numbers"]
    limit = r.get("max_diff")
    if type(limit) not in (int, float) or not 0 <= limit <= 100:
        return 1, ["Invalid max_diff percentage"]
    requested = set(map(str, frames))
    missing = requested - row["frames"].keys()
    if missing:
        return 1, [f'Missing frames: {", ".join(sorted(missing))}']
    if requested != row["frames"].keys() or any(not isinstance(v, dict) for v in row["frames"].values()):
        return 1, ["Unexpected frames or invalid frame details"]
    # Une empreinte absente des deux côtés ne constitue jamais une preuve.
    checkpoints = r.get("scene_hashes", {})
    if not isinstance(checkpoints, dict):
        return 1, ["Invalid scene checkpoints"]
    for frame, expected in checkpoints.items():
        if (not isinstance(expected, str) or not re.fullmatch("[0-9a-f]{64}", expected)
                or row["frames"].get(str(frame), {}).get("neost_rgb_sha256") != expected):
            return 1, [f"Unexpected scene at frame {frame} (snapshot checkpoint)"]
    bad = []
    for frame, result in row["frames"].items():
        diff = result.get("diff")
        if type(diff) not in (int, float) or not 0 <= diff <= 100:
            bad.append(f"Invalid difference at frame {frame}")
        elif diff > limit:
            bad.append(f"Frame {frame}: {diff} %")
    return (1 if bad else 0), bad


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--only")
    ap.add_argument("--manifest", type=Path, default=ROOT / "tests/replays/replays.json")
    a = ap.parse_args()
    try:
        document = json.loads(a.manifest.read_text(), object_pairs_hook=unique_fields)
    except (OSError, ValueError) as exc:
        ap.error(f"Cannot read manifest: {exc}")
    replays = document.get("replays") if isinstance(document, dict) else None
    if not isinstance(replays, list):
        ap.error("Expected a list of replays")
    for r in replays:
        name = r.get("id") if isinstance(r, dict) else None
        if not isinstance(name, str) or not name.strip() or "," in name:
            ap.error("Expected a non-empty replay ID without commas")
        if type(r.get("diagnostic", False)) is not bool:
            ap.error(f"{name}: diagnostic must be a boolean")
        if r.get("ref_kind", "hatari") not in ("snapshot", "hatari"):
            ap.error(f"{name}: unknown reference kind")
        if not isinstance(r.get("media_sha256", {}), dict):
            ap.error(f"{name}: expected a media hash map")
        swaps = r.get("swaps", [])
        if not isinstance(swaps, list) or any(
                not isinstance(item, list) or len(item) != 2 or not isinstance(item[1], str)
                for item in swaps):
            ap.error(f"{name}: expected disk swaps as [frame, path] pairs")
        paths = ["disk", "rom"] + (["disk_b"] if "disk_b" in r else [])
        if not all(isinstance(r.get(k), str) and r[k] for k in paths):
            ap.error(f"{name}: expected disk and ROM paths")
    ids = {r["id"] for r in replays}
    if len(ids) != len(replays):
        ap.error("Duplicate replay ID in manifest")
    selected = set(a.only.split(",")) if a.only is not None else None
    if selected:
        unknown = selected - ids
        if unknown:
            ap.error(f'Unknown replay IDs: {", ".join(sorted(unknown))}')
    omitted = ran = failed = diagnostics = snapshots = 0
    for r in replays:
        if selected and r["id"] not in selected:
            continue
        if r.get("diagnostic") and not selected:
            print(f'SKIP {r["id"]}: diagnostic only; select it explicitly with --only')
            continue
        paths = [r["disk"], r["rom"], *r.get("media_sha256", {})]
        if "disk_b" in r:
            paths.append(r["disk_b"])
        paths.extend(disk for _, disk in r.get("swaps", []))
        missing = [path for path in dict.fromkeys(paths) if not (ROOT / path).is_file()]
        if missing:
            omitted += 1
            print(f'SKIP {r["id"]}: missing media: {", ".join(missing)}')
            continue
        with tempfile.TemporaryDirectory() as tmp:
            try:
                code, notes = play(r, Path(tmp))
            except subprocess.TimeoutExpired as exc:
                code, notes = 1, [f"Replay timed out after {exc.timeout} s"]
            except (OSError, ValueError, KeyError, TypeError) as exc:
                code, notes = 1, [f"Replay failed: {exc}"]
        if code == 77:
            omitted += 1
            print(f'SKIP {r["id"]} : {notes[0]}')
            continue
        ran += 1
        diagnostics += bool(r.get("diagnostic"))
        snapshots += r.get("ref_kind") == "snapshot" and not r.get("diagnostic")
        failed += code != 0
        verdict = "DIAG" if r.get("diagnostic") else "SNAP" if r.get("ref_kind") == "snapshot" else "OK  "
        print(f'{verdict if code == 0 else "FAIL"} {r["id"]} {"; ".join(notes)}')
    report_cases(ran, omitted)
    if not ran:
        return 77
    native = f", {snapshots} snapshot" if snapshots else ""
    print(f'REPLAYS: {ran - diagnostics - snapshots} compatibility{native}, {diagnostics} diagnostic, {failed} failed')
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
