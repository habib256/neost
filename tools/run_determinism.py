#!/usr/bin/env python3
# =============================================================================
#  run_determinism.py — L'état complet de la machine est-il reproductible, et rejouable ?
#
#  POURQUOI. Une perte de déterminisme fausse tous les étalons sans rien casser de visible : une image
#  identique ne prouve pas un état identique. L'empreinte hache l'archive du save-state, RAM et puces.
#  C'est aussi le socle d'un retour arrière et d'un jeu en réseau en lockstep.
#
#  COMMENT. Trois passes, avec les mêmes entrées joystick et clavier :
#    A   : le boot en entier, une empreinte toutes les N trames ;
#    A'  : la même chose, qui doit rendre les mêmes empreintes ;
#    B   : reprise depuis un save-state pris en cours de route, mêmes entrées : mêmes empreintes ;
#    C   : le même état, numéro de format antérieur au plus ancien pris en charge : refus EXPLICITE (message, code non nul),
#          jamais un chargement silencieux ni un plantage. C'est l'attendu de l'échange du cœur
#          tant qu'il change le format (TODO § 2, « Sort des .state à l'échange »).
#  La première ligne qui diffère date la perte. Le test porte sur la ROM libre, sans disque privé.
#
#  Usage : run_determinism.py [--rom roms/etos192fr.img] [--frames 800] [--every 50]
#  Code 2 sans neost-headless ou sans la ROM EmuTOS ; 77 sans un TOS Atari passé par --rom.
#
#  (c) 2026 VERHILLE Arnaud — projet NeoST. Outil de test.
# =============================================================================
from __future__ import annotations

import argparse
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HEADLESS = ROOT / "build" / ("neost-headless.exe" if sys.platform == "win32" else "neost-headless")


def parse_hashes(output: str, frames: int, every: int) -> dict[int, str]:
    result = {}
    for line in output.splitlines():
        if not line.startswith("state-hash "):
            continue
        expected = (len(result) + 1) * every
        match = re.fullmatch(r"state-hash frame=(\d+) ([0-9a-fA-F]{16})", line)
        if not match or int(match[1]) != expected or expected > frames:
            raise ValueError(f"empreinte attendue à la trame {expected}, reçu {line!r}")
        result[expected] = match[2].lower()
    if len(result) != frames // every:
        raise ValueError(f"empreinte absente à la trame {(len(result) + 1) * every}")
    return result


def hashes(cmd: list[str], frames: int, every: int) -> dict[int, str]:
    proc = subprocess.run(cmd + ["--frames", str(frames), "--state-hash-every", str(every)],
                          cwd=ROOT, capture_output=True, text=True, timeout=600, check=True)
    return parse_hashes(proc.stdout, frames, every)


def first_gap(a: dict[int, str], b: dict[int, str], offset: int = 0) -> int | None:
    for frame, expected in a.items():
        if frame > offset and b.get(frame - offset) != expected:
            return frame
    return None


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--rom", default="roms/etos192fr.img")
    ap.add_argument("--machine", default="st")
    ap.add_argument("--frames", type=int, default=800)
    ap.add_argument("--every", type=int, default=50)
    a = ap.parse_args()
    if a.every < 1 or a.frames < 2 * a.every:
        ap.error("il faut au moins deux périodes complètes et --every > 0")
    # Binaire ou ROM EmuTOS (versionnée) absents : dépôt cassé, pas un saut légitime.
    # Seul un TOS Atari passé par --rom, non redistribuable, se saute (77).
    if not HEADLESS.exists():
        print(f"ERREUR — déterminisme : {HEADLESS} absent (cmake --build build)", file=sys.stderr)
        return 2
    if not (ROOT / a.rom).exists():
        if Path(a.rom).name.startswith("etos"):
            print(f"ERREUR — déterminisme : ROM libre {a.rom} absente — dépôt incomplet", file=sys.stderr)
            return 2
        print(f"SKIP — déterminisme : ROM propriétaire {a.rom} absente")
        return 77
    base = [str(HEADLESS), a.rom, "--machine", a.machine]
    # Le headless recommence à numéroter ses trames à zéro après la reprise.
    split = (a.frames // a.every // 2) * a.every
    start = split + 100                 # les entrées commencent après la reprise
    script = "F*10 .*20 R*30 U*30 .*10 "
    joy = ["--joy-script", str(start), script * 8]
    full = base + [*joy, "--scancode-at", str(start + 40), "39"]
    first = hashes(full, a.frames, a.every)
    gap = first_gap(first, hashes(full, a.frames, a.every))
    if gap is not None:
        print(f"ÉCHEC — deux passes identiques divergent à la trame {gap}")
        return 1
    with tempfile.TemporaryDirectory() as tmp:
        state = str(Path(tmp) / "mid.state")
        subprocess.run(base + ["--frames", str(split), "--save-state", state], cwd=ROOT, capture_output=True,
                       timeout=600, check=True)
        resumed = hashes(base + ["--load-state", state, "--joy-script", str(start - split), script * 8,
                                 "--scancode-at", str(start + 40 - split), "39"], a.frames - split, a.every)
        # C : l'en-tête porte magic(4) puis la version (2 octets, petit-boutiste).
        data = bytearray(Path(state).read_bytes())
        version = int.from_bytes(data[4:6], "little")
        # La v91 est encore lisible depuis la v92. La v90 est hors contrat.
        unsupported = 90
        data[4:6] = unsupported.to_bytes(2, "little")
        older = Path(tmp) / "older.state"
        older.write_bytes(data)
        r = subprocess.run(base + ["--load-state", str(older), "--frames", "1"], cwd=ROOT,
                           capture_output=True, text=True, timeout=600)
    gap = first_gap(first, resumed, split)
    if gap is not None:
        print(f"ÉCHEC — la reprise depuis le save-state diverge à la trame {gap}")
        return 1
    if r.returncode <= 0 or f"unsupported format v{unsupported} " not in r.stderr + r.stdout:
        print(f"ÉCHEC — un état au format v{unsupported} n'est pas refusé explicitement (code {r.returncode})")
        return 1
    print(f"DÉTERMINISME OK : {len(first)} empreintes, reprise à la trame {split} identique sur {len(resumed)} "
          f"empreintes ; état v{unsupported} refusé par le format v{version}")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except ValueError as exc:
        sys.exit(f"ÉCHEC — {exc}")
