#!/usr/bin/env python3
"""Démos de la scène sur le Falcon030 et le TT030 : lancement par le disque GEMDOS hôte,
empreintes d'images à des trames fixes, et cas forgés qui ne dépendent d'aucun média.

Deux parties :
  1. Cas forgés (toujours joués quand la ROM est là) : ce que les démos du corpus ont
     révélé, réduit à un programme généré ici. Code 77 si aucune ROM privée n'est présente.
  2. Corpus (facultatif) : les démos téléchargées (freeware, jamais versionnées ; URL,
     auteurs et SHA-256 dans docs/TEST_SOFTWARE.md § Démos Falcon et TT). Le dossier est
     donné par --corpus ou NEOST_DEMO_CORPUS ; sans lui, la partie se saute en le disant.
     Chaque titre est lancé par --gemdos/--auto comme sous Hatari (--harddrive/--auto), et
     l'empreinte de chaque capture est comparée à celle relevée (échelon `snapshot` de
     docs/REFERENCE_LADDER.md : « n'a pas bougé », pas « fidèle »). Les verdicts de
     fidélité sont dans docs/CASE_STUDIES.md, titre par titre.

  python3 tools/run_falcon_demos.py                       # cas forgés (+ corpus s'il existe)
  python3 tools/run_falcon_demos.py --corpus DIR --record # relève les empreintes du corpus
"""
import argparse
import hashlib
import math
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

from run_libretro import write_prg

ROOT = Path(__file__).resolve().parent.parent
HEADLESS = ROOT / "build" / ("neost-headless.exe" if sys.platform == "win32" else "neost-headless")
ROMS = ROOT / "roms"


def run(args, timeout=600):
    r = subprocess.run([str(HEADLESS), *map(str, args)], capture_output=True, text=True,
                       timeout=timeout)
    return r.returncode, r.stdout + r.stderr


# -----------------------------------------------------------------------------
#  Cas forgés
# -----------------------------------------------------------------------------
def relative_open_program():
    """Super(0), Fopen("DRVT.DAT", 0) SANS lecteur, D0 en $600, témoin « DRVO » en $604 si
    le fichier s'ouvre. Lancé de C: par le bureau, il exige que le lecteur courant soit C:."""
    words = [0x42A7, 0x3F3C, 0x0020, 0x4E41, 0x5C8F,      # Super(0)
             0x4267, 0x487A, 0x001C,                        # clr.w -(sp) ; pea name(pc)
             0x3F3C, 0x003D, 0x4E41, 0x508F,                # Fopen
             0x21C0, 0x0600,                                # move.l d0,$600.w
             0x4A80, 0x6B08,                                # tst.l d0 ; bmi.s fin
             0x21FC, 0x4452, 0x564F, 0x0604,                # move.l #'DRVO',$604.w
             0x60FE]                                        # bra.s *
    name = b"DRVT.DAT\0\0"
    words += [int.from_bytes(name[i:i + 2], "big") for i in range(0, len(name), 2)]
    return words


def case_relative_open(rom):
    """TOS 4.0x : un programme lancé de C: ouvre un fichier relatif sur C:.

    [C] TOS 4.02/4.04 exécutés : Dgetdrv rend 2, mais l'octet $37 (p_curdrv) de la basepage
    reste 0 ; GemdosHd le lisait et envoyait la requête à A: (EPTHNF, la démo rendait la
    main au bureau : EKO System, Electric Night, in2ition…)."""
    with tempfile.TemporaryDirectory() as tmp:
        d = Path(tmp)
        write_prg(d / "DRV.PRG", relative_open_program())
        (d / "DRVT.DAT").write_bytes(b"NEOST")
        rc, log = run([rom, "--machine", "falcon", "--mem", "4m", "--monitor", "rgb", "--no-disk",
                       "--gemdos", d, "--gemdos-ro", "--auto", "C:\\DRV.PRG", "--frames", "2400",
                       "--probe", "d0=600:4", "--probe", "ok=604:4", "--probe-every", "2400"])
    m = re.findall(r"probe frame=2400 .*d0=0x([0-9A-Fa-f]+) ok=0x([0-9A-Fa-f]+)", log)
    if rc or not m:
        return False, f"run failed (rc={rc})\n{log[-2000:]}"
    d0, ok = int(m[-1][0], 16), int(m[-1][1], 16)
    if ok != 0x4452564F:
        return False, f"Fopen(\"DRVT.DAT\") from C: returned D0=${d0:08X} (expected a handle)"
    return True, f"Fopen relative to C: -> handle {d0}"


FORGED = [("tos4-relative-open", ("tos404.img", "tos402.img"), case_relative_open)]


# -----------------------------------------------------------------------------
#  Corpus
# -----------------------------------------------------------------------------
# id : (machine, rom, moniteur, options, dossier dans le corpus, programme, trames,
#       {trame: empreinte}). Empreintes relevées par --record (sha256 des pixels, 16 car.).
TITLES = {
}


def frame_hash(ppm: Path) -> str:
    data = ppm.read_bytes()
    # P6 <w> <h> <max>\n : on hache l'en-tête (taille) et les pixels.
    return hashlib.sha256(data).hexdigest()[:16]


def run_title(corpus, tid, spec, keep):
    machine, rom, monitor, opts, folder, prg, frames, _ = spec
    romp = ROMS / rom
    if not romp.exists():
        return None, f"ROM {rom} absent"
    d = corpus / folder
    if not d.is_dir():
        return None, f"{folder} absent from corpus"
    args = [romp, "--machine", machine, "--mem", "4m", "--no-disk", *opts]
    if machine == "falcon":
        args += ["--monitor", monitor]
    with tempfile.TemporaryDirectory() as tmp:
        out = Path(keep) if keep else Path(tmp)
        out.mkdir(parents=True, exist_ok=True)
        last = max(frames)
        # --shot-every N P : une capture toutes les N trames ; N = PGCD des trames voulues.
        step = 0
        for f in frames:
            step = math.gcd(step, f)
        prefix = out / f"{tid}-"
        rc, log = run([*args, "--gemdos", d, "--gemdos-ro", "--auto", "C:\\" + prg,
                       "--frames", last, "--shot-every", step, prefix, "--shot-from", min(frames)],
                      timeout=1200)
        if rc:
            return False, f"rc={rc}\n{log[-1500:]}"
        got = {}
        for f in frames:
            p = Path(f"{prefix}{f:05d}.ppm")
            if not p.exists():
                return False, f"no capture at frame {f}"
            got[f] = frame_hash(p)
        if not keep:
            for p in out.glob(f"{tid}-*.ppm"):
                p.unlink()
    return True, got


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--corpus", type=Path, default=os.environ.get("NEOST_DEMO_CORPUS"),
                    help="dossier du corpus de démos (défaut : $NEOST_DEMO_CORPUS)")
    ap.add_argument("--only", action="append", help="cas forgé ou titre")
    ap.add_argument("--record", action="store_true", help="imprime les empreintes du corpus")
    ap.add_argument("--keep", type=Path, help="garder les captures du corpus dans ce dossier")
    a = ap.parse_args()
    if not HEADLESS.exists():
        print(f"missing {HEADLESS}")
        return 2
    failures = 0
    ran = 0
    for name, roms, fn in FORGED:
        if a.only and name not in a.only:
            continue
        rom = next((ROMS / r for r in roms if (ROMS / r).exists()), None)
        if not rom:
            print(f"SKIP {name}: no {' / '.join(roms)}")
            continue
        ok, msg = fn(rom)
        ran += 1
        failures += not ok
        print(f"{'PASS' if ok else 'FAIL'} {name} ({rom.name}): {msg}")

    if not a.corpus or not Path(a.corpus).is_dir():
        print("corpus: skipped (no --corpus / NEOST_DEMO_CORPUS directory)")
    else:
        for tid, spec in TITLES.items():
            if a.only and tid not in a.only:
                continue
            ok, res = run_title(Path(a.corpus), tid, spec, a.keep)
            if ok is None:
                print(f"SKIP {tid}: {res}")
                continue
            ran += 1
            if not ok:
                failures += 1
                print(f"FAIL {tid}: {res}")
                continue
            if a.record:
                print(f"    {tid!r}: {res!r},")
                continue
            want = spec[7]
            bad = [f for f in spec[6] if want.get(f) != res[f]]
            failures += bool(bad)
            print(f"{'FAIL' if bad else 'PASS'} {tid}"
                  + (f": frames {bad} changed ({', '.join(res[f] for f in bad)})" if bad else ""))
    if ran == 0:
        return 77
    print("ALL OK" if not failures else f"{failures} FAILURE(S)")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
