#!/usr/bin/env python3
"""Rejoue les programmes de lignes truquées de ljbk et compare aux verdicts relevés sur de vrais ST et STE.

[A] Paulo Simoes (ljbk), son STF dans ses deux états de réveil, et MiggyMog, STE (TOS 1.62, 4 Mo, carte
rév. 3.1), Atari-Forum t=9527, octobre et novembre 2006. Chaque programme refait la même bascule 50/60 Hz
sur 199 lignes. Si la GLUE la prend, l'image est fixe ; sinon elle clignote.

  HSTExxyy, HARD162E  ligne de 162 octets, passage à 60 Hz au pixel -xx, retour à 50 Hz au pixel -yy (p76101, p76105)
  0STExxyy, STF0WAKn  ligne de 0 octet, qui coupe l'image et la fait défiler (p76139)
  SYNCLIN0            vingt et une lignes de 0 à 230 octets, comptées par le programme lui-même (p235779, 2013)
  GLB36x_n à 376_n    bord gauche ouvert juste après un STOP, donc gigue E des IRQ autovectorisées (p79151, p79880)

L'état 1 de ljbk correspond à WS3 et son état 2 à WS2 : aucune autre paire ne donne tous ses verdicts. Il compte
« 5 [programmes HSTE] with STF wake-up 2 and 1 with STF wake-up 1 » sans les nommer (p76072) : le banc juge le nombre.

SYNCLIN0 affiche la longueur attendue et relit le compteur vidéo. ljbk les donne justes en WS1 et n'attend pas de
difficulté en WS3 et WS4 ; la ligne de 14 octets est photographiée sur le STF de troed en WS3 (p235953).

Les programmes sont des pièces jointes du forum : ils restent dans extern/datasheets, hors Git (sortie 77 s'ils
manquent). Les GLB attendent l'arrêt du moteur du lecteur et ne partent pas sous EmuTOS : il leur faut un TOS
Atari, sinon ils sont signalés NOT RUN.

  python3 tools/check_ljbk_lines.py [-j N]

(c) 2026 VERHILLE Arnaud — projet NeoST.
"""
import argparse
import re
import subprocess
import sys
import tempfile
import zipfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from check_ppm_nonuniform import parse_p6

ROOT = Path(__file__).resolve().parent.parent
HEADLESS = ROOT / "build/neost-headless"
BASE = ROOT / "extern/datasheets/atari-forum/06-GLUE-overscan"
FRAMES = 6                                   # trames consécutives comparées
EMUTOS = {"ste": ("roms/etos256uk.img", 345), "st": ("roms/etos192uk.img", 305)}   # départ vers 300 et 260
TOS = {"ste": ("roms/tos162uk.img", 1150), "st": ("roms/tos104uk.img", 650)}
HSTE_STE = {"4731", "4733", "4735", "4739"}  # les seuls des 44 donnés justes par MiggyMog


def archive(post):
    path = next((BASE / post).glob("*.zip"))
    with zipfile.ZipFile(path) as z:
        return {Path(n).name.upper(): z.read(n) for n in z.namelist() if not n.endswith("/")}


def observe(job):
    """« fixed », « flicker », « cut » (image coupée qui défile), « flash » (clignotement sans image) ou « absent »."""
    files, name, machine, wake, (rom, first) = job
    with tempfile.TemporaryDirectory(prefix="neost-ljbk-") as tmp:
        drive, floppy = Path(tmp) / "c", Path(tmp) / "a.st"
        drive.mkdir()
        floppy.write_bytes(bytes(737280))
        for other, data in files.items():
            if other.endswith(".PI1"):
                (drive / other).write_bytes(data)
        (drive / "LINES.PRG").write_bytes(files[name])
        cmd = [str(HEADLESS), str(ROOT / rom), "--machine", machine, "--mem", "1m",
               *(["--disk", str(floppy)] if "tos" == Path(rom).name[:3] else ["--no-disk"]),
               "--gemdos", str(drive), "--gemdos-ro", "--auto", "C:\\LINES.PRG", "--frames", str(first + FRAMES - 1),
               "--shot-from", str(first), "--shot-every", "1", f"{tmp}/s"]
        if wake:
            cmd += ["--wakestate", str(wake)]
        subprocess.run(cmd, check=True, capture_output=True, timeout=300)
        shots = [parse_p6(p.read_bytes()) for p in sorted(Path(tmp).glob("s*.ppm"))]
    # Un bureau figé n'est pas une image stable : l'image de ljbk a seize couleurs.
    picture = max(len({s[2][i:i + 3] for i in range(0, len(s[2]), 3)}) for s in shots) >= 8
    different = len({s[2] for s in shots})
    if different == 1:
        return "fixed" if picture else "absent"
    if not picture:
        return "flash"
    return "cut" if different == len(shots) else "flicker"   # le défilement ne montre jamais deux fois la même image


def synclin(wake):
    """Longueur attendue et longueur relue de chaque ligne de SYNCLIN0, pour un état de réveil."""
    path = BASE.parent / "02-Hardscroll/p235779/synclin0.zip"
    keys = [*range(0x02, 0x0E), 0x29, *range(0x3B, 0x42), 0x44]      # F8 et F9 : pas de longueur annoncée
    first, step = 700, 40
    with tempfile.TemporaryDirectory(prefix="neost-ljbk-") as tmp:
        drive, floppy = Path(tmp) / "c", Path(tmp) / "a.st"
        drive.mkdir()
        floppy.write_bytes(bytes(737280))
        with zipfile.ZipFile(path) as z:
            for n in z.namelist():
                (drive / Path(n).name.upper()).write_bytes(z.read(n))
        cmd = [str(HEADLESS), str(ROOT / TOS["st"][0]), "--machine", "st", "--mem", "1m", "--wakestate", str(wake),
               "--disk", str(floppy), "--gemdos", str(drive), "--gemdos-ro", "--auto", "C:\\SYNCLIN0.PRG",
               "--frames", str(first + step * len(keys)), "--probe-every", "1"]
        # Adresses sous TOS 1.04 UK, 1 Mo : numéro de ligne, longueur attendue, octets lus dans la trame.
        for name, at in (("F", 0x12C3C), ("EXP", 0x12C42), ("GOT", 0x12C46)):
            cmd += ["--probe", f"{name}={at:X}:2"]
        for i, k in enumerate(keys):
            cmd += ["--scancode-at", str(first + step * i), f"{k:02x}"]
        out = subprocess.run(cmd, check=True, capture_output=True, text=True, timeout=300).stdout
    seen = {}
    for m in re.finditer(r"frame=(\d+).*? F=0x(\w+) EXP=0x(\w+) GOT=0x(\w+)", out):
        i, late = divmod(int(m[1]) - first, step)
        if 0 <= i < len(keys) and late >= step // 2:
            seen.setdefault(i, set()).add((int(m[2], 16), int(m[3], 16), int(m[4], 16) - 31840))
    return [seen.get(i, set()) for i in range(len(keys))]


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("-j", type=int, default=4, metavar="N", help="émulateurs en parallèle")
    args = parser.parse_args()
    if not BASE.exists():
        print(f"NOT RUN — {BASE.relative_to(ROOT)} absent")
        return 77
    h162, last, zero, glb, hard = (archive(p) for p in ("p76062", "p76101", "p76123", "p79151", "p75784"))
    jobs = []                                # (libellé, travail, verdict attendu ou None)

    def add(files, name, machine, wake, want, rom=EMUTOS):
        jobs.append((f"{machine}{f' WS{wake}' if wake else ''} {Path(name).stem}",
                     (files, name, machine, wake, rom[machine]), want))

    tos = [(m, w) for m, w in (("ste", 0), ("st", 3), ("st", 2)) if (ROOT / TOS[m][0]).exists()]
    if len(tos) < 3:
        print("NOT RUN — GLB : TOS 1.62 UK ou 1.04 UK absent")
    hste = sorted(n for n in h162 if n.startswith("HSTE"))
    for n in hste:
        # 43xx : « no image just b& W flashing background »
        add(h162, n, "ste", 0, "fixed" if n[4:8] in HSTE_STE else "flash" if n[4:6] == "43" else "flicker")
        add(h162, n, "st", 3, None)
        add(h162, n, "st", 2, None)
    for n, good in (("HSTE4727.TOS", 2), ("HSTE4729.TOS", 3)):
        add(last, n, "ste", 0, "fixed")
        for wake in (3, 2):
            add(last, n, "st", wake, "fixed" if wake == good else "flicker")
    for n in ("4315", "4319", "4323", "4327", "4331", "4335"):
        add(zero, f"0STE{n}.TOS", "ste", 0, "cut" if n >= "4327" else "fixed")
    add(zero, "STF0WAK1.PRG", "st", 3, "cut")
    add(zero, "STF0WAK2.PRG", "st", 2, "cut")
    add(hard, "HARD162E.PRG", "ste", 0, "flicker flash")   # « complete flickering » (DrCoolZic, p75967)
    for wake in (3, 2):
        add(hard, "HARD162E.PRG", "st", wake, "fixed")
    good = {("ste", 0): {"368_2", "368_3"}, ("st", 3): {"372_1", "372_2", "372_3"},
            ("st", 2): {"372_2", "372_3", "376_1", "376_2", "376_3"}}
    for machine, wake in tos:
        for n in sorted(x for x in glb if x.startswith("GLB")):
            add(glb, n, machine, wake, "fixed" if n[3:8] in good[machine, wake] else "flicker", TOS)

    wakes = (1, 2, 3, 4) if (ROOT / TOS["st"][0]).exists() else ()
    with ThreadPoolExecutor(args.j) as pool:
        lines = pool.map(synclin, wakes)
        seen = list(pool.map(observe, [j[1] for j in jobs]))
    failed, checks = 0, 0
    for wake, rows in zip(wakes, lines):
        numbers = {f for row in rows for f, _, _ in row}
        bad = [sorted(row) for row in rows if len(row) != 1 or any(want != got for _, want, got in row)]
        if len(numbers) != len(rows):        # le programme n'a pas suivi les touches
            bad.append(f"{len(numbers)} lignes vues")
        checks += len(rows)
        failed += min(len(bad), len(rows))
        print(f"  {'FAIL' if bad else 'OK'} st WS{wake} : SYNCLIN0, {len(rows)} longueurs {bad or ''}")
    for (label, _, want), got in zip(jobs, seen):
        if want is None:
            continue
        checks += 1
        if got not in want.split():
            failed += 1
            print(f"  FAIL {label} : {got}, {want} sur la machine")
    for wake, want in ((3, 1), (2, 5)):
        names = [j[0].split()[-1] for j, got in zip(jobs, seen) if j[2] is None and j[1][3] == wake and got == "fixed"]
        checks += 1
        failed += len(names) != want
        print(f"  {'OK' if len(names) == want else 'FAIL'} st WS{wake} : {len(names)} HSTE justes sur {len(hste)}, "
              f"{want} relevé(s) par ljbk ({', '.join(names)})")
    print(f"{checks - failed}/{checks} verdicts conformes aux vrais STF et STE")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
