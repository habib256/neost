#!/usr/bin/env python3
# =============================================================================
#  run_cyclebench.py — Gate d'AUTO-RÉGRESSION cycle (sans oracle Hatari).
#
#  Exécute la CARTOUCHE bench de cycles (make_cycle_bench.py --cart : mêmes corps de
#  boucle que le secteur de boot, mais pré-TOS → fiable en headless), trace au cycle
#  (NEOST_TRACE_CYC=1) et extrait, pour chaque boucle d'instruction, sa PÉRIODE stable
#  (cycles/itération = coût de l'instruction + dbra). Compare ces périodes à un golden
#  committé (tests/reference/cyclebench.json). Déterministe → tolérance 0 ; toute
#  dérive du modèle de cycle du cœur 68000 (Moira + wait states bus) fait échouer.
#
#  Usage :
#    python3 tools/run_cyclebench.py            # gate (exit 0/1)
#    python3 tools/run_cyclebench.py --update    # (re)génère le golden
#
#  (c) 2026 VERHILLE Arnaud — projet NeoST.
# =============================================================================
import argparse
import collections
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
# Suffixe .exe sous Windows : sans lui, le binaire est cherché sous un nom qui
# n'existe pas et la suite se déclare « non bâtie » — la seule plateforme livrée
# où les tests ne pouvaient pas tourner du tout.
_EXE = ".exe" if sys.platform == "win32" else ""
TOOLS = Path(__file__).resolve().parent
HEADLESS = ROOT / "build" / ("neost-headless" + _EXE)
# ROM LIBRE (EmuTOS 192 Ko) depuis le 2026-08-28 — purge § BLOQUANT RELEASE, pas 2 :
# ce gate vit dans le palier `fast`, il ne doit dépendre d'aucun fichier propriétaire.
# La bascule est SANS effet sur ce qu'il mesure — la cartouche bench prend la main
# AVANT le TOS (make_cycle_bench.py --cart, « pré-TOS → fiable en headless »), le TOS
# ne sert qu'à construire la machine. Vérifié plutôt que supposé : le golden
# tests/reference/cyclebench.json, posé sous tos102uk, passe TEL QUEL sous etos192fr
# (tolérance 0 cycle sur chaque période) — il n'a pas été régénéré.
ROM = ROOT / "roms" / "etos192fr.img"
OUT = ROOT / "tests" / "out"
GOLDEN = ROOT / "tests" / "reference" / "cyclebench.json"
CART = OUT / "cyclebench_cart.bin"
TRACE = OUT / "cyclebench.trace"

# Garde-fou A18 (audit 2026-08-27) : AUCUN appel à l'émulateur n'avait de timeout —
# un 68000 qui boucle (la régression même que ces tests cherchent) consommait les
# 45 min du job CI sans diagnostic. Verdict 124 (convention de timeout(1)) pour les
# appels à code de retour ; sortie 2 immédiate pour les appels check=True (leur
# échec est de toute façon fatal au run).
def run_timed(cmd, limit_s, **kw):
    try:
        return subprocess.run(cmd, timeout=limit_s, **kw)
    except subprocess.TimeoutExpired:
        print(f"  TIMEOUT après {limit_s}s : " + " ".join(map(str, cmd)),
              file=sys.stderr, flush=True)
        if kw.get("check"):
            sys.exit(2)
        return subprocess.CompletedProcess(cmd, 124)

FRAMES = 3
MIN_ITERS = 200          # une boucle doit itérer au moins ça pour être fiable

sys.path.insert(0, str(TOOLS))
import trace_diff as td  # noqa: E402


def loop_periods(insns, labels):
    pcs = {int(address, 16): name for name, address in labels.items()}
    if not pcs or len(pcs) != len(labels):
        raise ValueError("table de boucles vide ou adresses en double")
    counts = {name: collections.Counter() for name in labels}
    previous = None
    for i, ins in enumerate(insns):
        if ins.cyc is None or (previous is not None and ins.cyc <= previous):
            raise ValueError(f"horloge absente ou non croissante à l'instruction {i}")
        previous = ins.cyc
        name = pcs.get(ins.pc)
        if name is None or i < 2:
            continue
        start, branch = insns[i - 2], insns[i - 1]
        # make_cycle_bench.py émet un seul opcode de corps, puis DBRA D7.
        # Le retour via les autres boucles ne mesure pas une itération.
        if start.pc == ins.pc and branch.text.partition(":")[2].lstrip().lower().startswith("dbra "):
            counts[name][ins.cyc - start.cyc] += 1
    periods = {}
    for name, histogram in counts.items():
        modes = histogram.most_common(2)
        period = None
        if modes and modes[0][1] >= MIN_ITERS and (len(modes) == 1 or modes[0][1] > modes[1][1]):
            period = modes[0][0]
        periods[name] = period
    return periods


def measure() -> dict:
    OUT.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=OUT) as tmp:
        cart, trace = Path(tmp) / CART.name, Path(tmp) / TRACE.name
        labels = Path(str(cart) + ".labels.json")
        run_timed([sys.executable, str(TOOLS / "make_cycle_bench.py"), "--cart", str(cart)],
                  120, cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
        done = run_timed([str(HEADLESS), str(ROM), "--cart", str(cart),
                          "--frames", str(FRAMES), "--trace", str(trace)],
                         300, cwd=ROOT, check=True, env={**os.environ, "NEOST_TRACE_CYC": "1"},
                         stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
        if b"[headless] CPU halted" in done.stderr:
            raise ValueError("CPU arrêté pendant la capture")
        insns, _ = td.parse(trace, "neost")
        periods = loop_periods(insns, json.loads(labels.read_text()))
        # Conserver les sorties usuelles pour l'inspection, après lecture de
        # notre propre capture, même si une autre exécution publie la sienne.
        cart.replace(CART)
        labels.replace(str(CART) + ".labels.json")
        trace.replace(TRACE)
        return periods


def main() -> int:
    parser = argparse.ArgumentParser(description="Contrôle des périodes du banc 68000", allow_abbrev=False)
    parser.add_argument("--update", action="store_true")
    args = parser.parse_args()
    try:
        return check(args.update)
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        print(f"CYCLE-BENCH : {exc}", file=sys.stderr)
        return 2


def check(update):
    if not HEADLESS.exists():
        print(f"Build requis : cmake --build build  ({HEADLESS} absent)", file=sys.stderr)
        return 2
    periods = measure()

    if update:
        # Refus d'un golden à trous : une boucle mesurée None (< MIN_ITERS itérations)
        # écrite dans le golden donnait ensuite « OK name None » pour toujours —
        # une ligne verte en permanence qui ne valide rien (None == None).
        holes = [n for n, p in periods.items() if p is None]
        if holes:
            print("période dominante absente ou insuffisamment mesurée pour : "
                  + ", ".join(holes) + " — golden NON écrit", file=sys.stderr)
            return 2
        with tempfile.TemporaryDirectory(dir=GOLDEN.parent) as tmp:
            staged = Path(tmp) / GOLDEN.name
            staged.write_text(json.dumps(periods, indent=1) + "\n")
            staged.replace(GOLDEN)
        print(f"golden cycle écrit : {GOLDEN.relative_to(ROOT)}")
        for n, p in periods.items():
            print(f"  {n:12} {p} cyc/itér")
        return 0

    if not GOLDEN.exists():
        print(f"golden absent ({GOLDEN.relative_to(ROOT)}) — lancer --update", file=sys.stderr)
        return 2
    golden = json.loads(GOLDEN.read_text())

    ok = True
    for name, want in golden.items():
        got = periods.get(name)
        # Un golden null (ancien --update permissif) ou une mesure None ne peuvent
        # pas compter OK : None == None validerait zéro cycle.
        if want is None or got is None or got != want:
            ok = False
            print(f"  FAIL {name:12} got={got} want={want}")
        else:
            print(f"  OK   {name:12} {got} cyc/itér")
    # boucles nouvelles / disparues
    for name in periods:
        if name not in golden:
            ok = False
            print(f"  FAIL boucle sans référence : {name} = {periods[name]}")
    print("\n" + ("CYCLE-BENCH OK" if ok else "CYCLE-BENCH : DÉRIVE détectée"))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
