#!/usr/bin/env python3
"""Démos de la scène sur le STE, le Falcon030 et le TT030 : lancement par le disque GEMDOS hôte,
empreintes d'images à des trames fixes, et cas forgés qui ne dépendent d'aucun média.

Deux parties :
  1. Cas forgés (toujours joués quand la ROM est là) : ce que les démos du corpus ont
     révélé, réduit à un programme généré ici. Code 77 si aucune ROM privée n'est présente.
  2. Corpus (facultatif) : les démos téléchargées (freeware, jamais versionnées ; URL et
     SHA-256 dans tools/demo_corpus.py, auteurs et configurations dans docs/TEST_SOFTWARE.md
     § Démos Falcon et TT). --fetch DIR le reconstitue dans un dossier vide. Le dossier est
     donné par --corpus ou NEOST_DEMO_CORPUS ; sans lui, la partie se saute en le disant.
     Chaque titre est lancé par --gemdos/--auto comme sous Hatari (--harddrive/--auto), et
     l'empreinte de chaque capture est comparée à celle relevée (échelon `snapshot` de
     docs/REFERENCE_LADDER.md : « n'a pas bougé », pas « fidèle »). Les verdicts de
     fidélité sont dans docs/CASE_STUDIES.md, titre par titre.

  python3 tools/run_falcon_demos.py                       # cas forgés (+ corpus s'il existe)
  python3 tools/run_falcon_demos.py --fetch DIR           # télécharge et vérifie le corpus
  python3 tools/run_falcon_demos.py --corpus DIR --record # relève les empreintes du corpus
"""
import argparse
import csv
import hashlib
import math
import os
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import demo_corpus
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


def fread_all_program():
    """Super(0) ; pour A:\\DATA.BIN (GEMDOS du TOS, disquette) puis C:\\DATA.BIN (disque
    GEMDOS hôte) : Fopen, Fread(handle, -1, $200000), D0 en $600 puis $604 ; « DONE » en $608."""
    w = [0x42A7, 0x3F3C, 0x0020, 0x4E41, 0x5C8F]                     # Super(0)
    fixups = []

    def one(name_label, dest):
        w.extend([0x4267, 0x487A, 0])                                  # clr.w -(sp) ; pea nom(pc)
        fixups.append((len(w) - 1, name_label))
        w.extend([0x3F3C, 0x003D, 0x4E41, 0x508F,                      # Fopen
                  0x3E00,                                              # move.w d0,d7
                  0x2F3C, 0x0020, 0x0000,                              # move.l #$200000,-(sp)
                  0x2F3C, 0xFFFF, 0xFFFF,                              # move.l #-1,-(sp)
                  0x3F07, 0x3F3C, 0x003F, 0x4E41, 0x4FEF, 0x000C,      # Fread, lea 12(sp),sp
                  0x21C0, dest,                                        # move.l d0,dest.w
                  0x3F07, 0x3F3C, 0x003E, 0x4E41, 0x588F])             # Fclose
    one("a", 0x0600)
    one("c", 0x0604)
    w.extend([0x21FC, 0x444F, 0x4E45, 0x0608, 0x60FE])                 # « DONE », bra.s *
    names = {"a": b"A:\\DATA.BIN\0\0", "c": b"C:\\DATA.BIN\0\0"}
    at = {}
    for label in ("a", "c"):
        at[label] = len(w)
        w.extend(int.from_bytes(names[label][i:i + 2], "big") for i in range(0, len(names[label]), 2))
    for idx, label in fixups:
        w[idx] = (2 * (at[label] - idx)) & 0xFFFF                      # d16(pc) depuis l'extension
    return w


def case_fread_all(rom):
    """TOS 4.0x : Fread avec une longueur de -1 lit jusqu'à la fin du fichier.

    [C] TOS 4.04 exécuté : son propre GEMDOS, sur la disquette (A:), rend la taille du
    fichier ; le disque GEMDOS hôte (C:) doit rendre la même. NeoST y rendait 0 (lecture du
    compte en signé, comme EmuTOS) : Delta (Lineout) charge ainsi ses modules (« fread … -1 »,
    DEMO.S playMod) et rendait la main au bureau au choix d'une partie."""
    from run_libretro import fat12_volume
    data = bytes((i * 7 + 3) & 0xFF for i in range(3000))
    with tempfile.TemporaryDirectory() as tmp:
        d = Path(tmp)
        write_prg(d / "FREAD.PRG", fread_all_program())
        (d / "DATA.BIN").write_bytes(data)
        disk = d / "a.st"
        disk.write_bytes(fat12_volume({"DATA.BIN": data}))
        # 4 Mo, RGB et disquette : ce démarrage tombait sur une course de TOS 4.04 avant que
        # le Falcon ait sa graine d'angle de disque (Machine.cpp, 2026-12-31).
        rc, log = run([rom, "--machine", "falcon", "--mem", "4m", "--monitor", "rgb", "--disk", disk,
                       "--gemdos", d, "--gemdos-ro", "--auto", "C:\\FREAD.PRG", "--frames", "2400",
                       "--probe", "a=600:4", "--probe", "c=604:4", "--probe", "ok=608:4",
                       "--probe-every", "2400"])
    m = re.findall(r"probe frame=2400 .*a=0x([0-9A-Fa-f]+) c=0x([0-9A-Fa-f]+) ok=0x([0-9A-Fa-f]+)", log)
    if rc or not m:
        return False, f"run failed (rc={rc})\n{log[-2000:]}"
    a, c, ok = (int(x, 16) for x in m[-1])
    if ok != 0x444F4E45:
        return False, f"program did not finish (A: D0=${a:08X}, C: D0=${c:08X})"
    if a != len(data) or c != a:
        return False, f"Fread(-1): TOS floppy D0={a}, host GEMDOS D0={c} (file {len(data)} bytes)"
    return True, f"Fread(-1) reads to end of file: {a} bytes on A: (TOS) and C: (host)"


def case_auto_desktop(rom):
    """TOS 4.0x : le bureau de --auto s'ouvre en ST basse, quel que soit le mode de
    démarrage de la NVRAM, comme celui du TOS sans NEWDESK.INF.

    [C] TOS 4.04 exécuté sans disque ni INF : NVRAM $001A sur VGA → bureau en ST basse (INF de
    la ROM, $E597DE, « #E 18 03 00 06 00 82 »). L'INF virtuel l'a suivie à tort du
    2026-12-04 (1ee68297, bureau en 640 × 480) au correctif. Vsetmode(-1) relu par un
    programme lancé du bureau : ST compatible (bit 7) et 4 plans."""
    words = [0x3F3C, 0xFFFF, 0x3F3C, 0x0058, 0x4E4E, 0x588F,          # Vsetmode(-1)
             0x7E00, 0x3E00,                                          # moveq #0,d7 ; move.w d0,d7
             0x42A7, 0x3F3C, 0x0020, 0x4E41, 0x5C8F,                  # Super(0)
             0x21C7, 0x0600,                                          # move.l d7,$600.w
             0x21FC, 0x4D4F, 0x4445, 0x0604,                          # « MODE »
             0x60FE]
    with tempfile.TemporaryDirectory() as tmp:
        d = Path(tmp)
        write_prg(d / "MODE.PRG", words)
        cfg = d / "vga.cfg"
        cfg.write_text(f"falcon_nvram={falcon_nvram_hex(0x001A)}\n")
        rc, log = run([rom, "--from-cfg", cfg, "--machine", "falcon", "--mem", "4m", "--monitor", "vga",
                       "--no-disk", "--gemdos", d, "--gemdos-ro", "--auto", "C:\\MODE.PRG",
                       "--frames", "2400", "--probe", "m=600:4", "--probe", "ok=604:4",
                       "--probe-every", "2400"])
    m = re.findall(r"probe frame=2400 .*m=0x([0-9A-Fa-f]+) ok=0x([0-9A-Fa-f]+)", log)
    if rc or not m:
        return False, f"run failed (rc={rc})\n{log[-2000:]}"
    mode, ok = int(m[-1][0], 16) & 0xFFFF, int(m[-1][1], 16)
    if ok != 0x4D4F4445:
        return False, "program did not run from the desktop"
    if mode & 0x87 != 0x82:
        return False, f"desktop mode ${mode:04X} (NVRAM $001A): expected ST low ($xx82)"
    return True, f"desktop in ST low (Vsetmode ${mode:04X}) with a 640x480 NVRAM boot mode"


def mode_program():
    """Vsetmode(-1) relu par un programme lancé du bureau : mot en $600, « MODE » en $604."""
    return [0x3F3C, 0xFFFF, 0x3F3C, 0x0058, 0x4E4E, 0x588F,          # Vsetmode(-1)
            0x7E00, 0x3E00,                                          # moveq #0,d7 ; move.w d0,d7
            0x42A7, 0x3F3C, 0x0020, 0x4E41, 0x5C8F,                  # Super(0)
            0x21C7, 0x0600,                                          # move.l d7,$600.w
            0x21FC, 0x4D4F, 0x4445, 0x0604,                          # « MODE »
            0x60FE]


def desktop_mode(rom, extra, inf=None):
    """Mode Vsetmode du bureau de --auto (RGB, NVRAM $00A2) ; None si le programme n'a pas tourné."""
    with tempfile.TemporaryDirectory() as tmp:
        d = Path(tmp)
        write_prg(d / "MODE.PRG", mode_program())
        if inf:
            (d / "NEWDESK.INF").write_bytes(inf)
        cfg = d / "stlow.cfg"
        cfg.write_text(f"falcon_nvram={falcon_nvram_hex(0x00A2)}\n")
        rc, log = run([rom, "--from-cfg", cfg, "--machine", "falcon", "--mem", "4m", "--monitor", "rgb",
                       "--no-disk", "--gemdos", d, "--gemdos-ro", "--auto", "C:\\MODE.PRG", *extra,
                       "--frames", "2400", "--probe", "m=600:4", "--probe", "ok=604:4",
                       "--probe-every", "2400"])
    m = re.findall(r"probe frame=2400 .*m=0x([0-9A-Fa-f]+) ok=0x([0-9A-Fa-f]+)", log)
    if rc or not m or int(m[-1][1], 16) != 0x4D4F4445:
        return None, log
    return int(m[-1][0], 16) & 0xFFFF, log


def case_desk_mode(rom):
    """--desk-mode : bureau de TOS 4 dans un mode Falcon (Cycedelic Knockout refuse le mode
    compatible ST : « Please don't start this demo in the com »).

    Pose le mot de la NVRAM et la ligne #E de l'INF virtuel ; le bureau suit la ligne #E
    ([C] TOS 4.04 exécuté, cf. docs/FALCON_BRINGUP.md)."""
    mode, log = desktop_mode(rom, ["--desk-mode", "0022"])
    if mode is None:
        return False, f"program did not run from the desktop\n{log[-1500:]}"
    if mode & 0x1FF != 0x0022:
        return False, f"desktop mode ${mode:04X} with --desk-mode 0022 (expected $0022)"
    return True, f"desktop in Falcon 320x200x16 (Vsetmode ${mode:04X})"


def case_user_inf(rom):
    """INF de l'utilisateur à la racine du disque GEMDOS du programme --auto : base de l'INF
    virtuel même quand C: n'est pas le lecteur de démarrage (Falcon sans pilote de disque).
    Avant : l'INF intégré (ST basse) était pris et la ligne #E de l'utilisateur ignorée."""
    inf = (b"#a000000\r\n#b000000\r\n#c7770007000600070055200505552220770557075055507703111103\r\n"
           b"#d                                             \r\n"
           b"#E 18 01 00 06 00 22 00 00 00 00 \r\n#W 00 00 00 07 26 0C 00 @\r\n")
    mode, log = desktop_mode(rom, [], inf)
    if mode is None:
        return False, f"program did not run from the desktop\n{log[-1500:]}"
    if "used as the INF base" not in log:
        return False, "the host folder's NEWDESK.INF was not used"
    if mode & 0x1FF != 0x0022:
        return False, f"desktop mode ${mode:04X} with #E ... 00 22 in C:\\NEWDESK.INF (expected $0022)"
    return True, f"user NEWDESK.INF honoured: desktop Vsetmode ${mode:04X}"


FORGED = [("tos4-relative-open", ("tos404.img", "tos402.img"), case_relative_open),
          ("tos4-desk-mode", ("tos404.img", "tos402.img"), case_desk_mode),
          ("tos4-user-inf", ("tos404.img", "tos402.img"), case_user_inf),
          ("tos4-fread-all", ("tos404.img", "tos402.img"), case_fread_all),
          ("tos4-auto-desktop", ("tos404.img", "tos402.img"), case_auto_desktop)]


# -----------------------------------------------------------------------------
#  Corpus
# -----------------------------------------------------------------------------
# Titres rejoués. Champs : machine, rom, moniteur (Falcon), options du headless, dossier
# dans le corpus, programme lancé de C:, empreintes {trame: sha256[:16] de la capture PPM}.
# Les empreintes sont un échelon `snapshot` ; le verdict de fidélité est dans
# docs/CASE_STUDIES.md. --record les réimprime.
# Cadence du 68030 : toute capture à trame fixe dépend du nombre d'instructions que le
# processeur exécute par trame (calculs, décompactage, enchaînement des écrans). Le lot
# `bus030` change le compte des cycles du 68030 (src/core/Cpu68k.cpp) : après sa fusion,
# toutes les empreintes du Falcon et du TT sont à relever de nouveau (--record), titre par
# titre en revoyant les captures (--keep) contre le verdict de CASE_STUDIES. Les plus
# sensibles : celles qui tombent pendant un calcul ou une transition (Chaos A.D., Delta,
# Knockout, Lockup, Time Out) ; les moins sensibles : un écran tenu (Bound 4, TT-Noise).
# 17 images de 12 titres relevées de nouveau le 2027-01-01 (adressage indexé court du 68030, deux
# horloges de moins) : revues avant et après, mêmes scènes, animation un peu plus avancée.
# Relevées le 2026-12-31 (recouvrement des copies du 68030) : les 41 titres revus avant et
# après, mêmes scènes, animations un peu en avance.
# Une empreinte d'écran uni ne juge rien (n'importe quel noir l'égale) : aucune capture jugée
# n'a plus de 98 % de pixels d'une même couleur (relevé du 2026-12-05 : R U Exp 3000 et 4200,
# Electric Night 6000, Papa 5400, Warum 3000 et Chaos A.D. 4200 remplacées par une trame où la
# démo montre quelque chose).
TITLES = {
    # Falcon030, TOS 4.04, RGB
    "django":   dict(machine="falcon", rom="tos404.img", dir="falcon/django01-final", prg="DJANGO01.PRG",
                     frames={2400: "5f806f86ca883999", 3600: "a38c01b2bc0423e2"}),
    "ruexp":    dict(machine="falcon", rom="tos404.img", dir="falcon/r_u_exp/r_u_exp", prg="R_U_EXP.TOS",
                     frames={2400: "3dc424f1f9e30342", 3000: "e2d08da4f00e8020", 3200: "897db8a717ddc204"}),
    "electric": dict(machine="falcon", rom="tos404.img", dir="falcon/electric/ELECTRIC.NGT", prg="ELECTRIC.PRG",
                     frames={1800: "1ba77f285fbf31fc", 3000: "4f49e9f4cd9266d0", 4800: "8567e44eeef3ddb2", 6600: "e65914448a94902d"}),
    "w1600":    dict(machine="falcon", rom="tos404.img", dir="falcon/1600x600/1600X600", prg="1600X600.PRG",
                     opts=["--key-hold", "10", "--keys-at", "2000", " ", "--keys-at", "2300", " "],
                     frames={3000: "874efcdcc07ab9bc"}),
    # Obnoxious : course de la démo elle-même (docs/CASE_STUDIES.md, « Obnoxious »). Elle écrit
    # TDDR pendant que le Timer D de TOS compte encore (/4, TDDR=2), puis l'arrête : si le
    # compteur ne passe pas par 01 entre les deux écritures (~19 % des phases du quartz du MFP),
    # son interruption tombe en pleine initialisation du mixeur, qui boucle sans fin (noir
    # 320 × 100). Le lanceur attend 10 VBL : phase saine au centre de la fenêtre.
    "obnox":    dict(machine="falcon", rom="tos404.img", dir="falcon/obnox/obnox", prg="OBNOXI.PRG",
                     launch_vbls=10,
                     frames={3600: "22c92543e1fe566e", 4800: "7414358ae5e14410", 6000: "5e122325c96f38e8"}),
    # Beams, trames 6000 et 7200 (2026-12-09) : tunnel vert rempli par des blits HOG d'une
    # ligne, puis la scène des faisceaux ; avant le correctif de l'arbitrage du 68030
    # (Cpu68k.cpp bus030Cycle), lignes brouillées puis démo morte.
    "beams":    dict(machine="falcon", rom="tos404.img", dir="tt/beams_v01/beams", prg="BEAMS.PRG",
                     frames={3000: "768448be26f8b396", 4200: "9a3b40f1e840c72d", 6000: "b11121eca3d31fa3", 7500: "9423c76fdbc47e02"}),
    "yepyha":   dict(machine="falcon", rom="tos404.img", dir="falcon/yepyha/YEPYHA", prg="YEPYHA.TOS",
                     frames={3000: "639f83f285a75fc8", 4800: "f7ce878a1eef410b"}),
    # Trame 4200 relevée le 2026-12-05 après l'AJAX à 8,000 MHz (Fdc.cpp) : même scène, l'objet
    # tourné d'un autre angle (phase de l'animation, comparée à l'image d'avant) ; 3000 inchangée.
    # Hmmm, trame 4200 relevée le 2026-12-05 : demande d'émission du SSI en niveau (TIE posé avec
    # TDE à 1 interrompt sans attendre un créneau, [B] UM § 8.2.5) ; l'étoile tourne avec un temps
    # de décalage (avant : 07578f07eee19b99, image comparée, même scène).
    "hmmm":     dict(machine="falcon", rom="tos404.img", dir="falcon/hmmm/HMMM/HMMM", prg="HMMM.TOS",
                     frames={3000: "f5c055ea9004da1a", 4200: "5a6e9067580e123f"}),
    "ekosys":   dict(machine="falcon", rom="tos404.img", dir="falcon/exosys/EKOSYS", prg="SYSTEM.PRG",
                     frames={3600: "12b077de6c179122", 5400: "8647733495c6eb54"}),
    "enrage":   dict(machine="falcon", rom="tos404.img", dir="falcon/enrage/ENRAGE", prg="AVENA_DC.PRG",
                     opts=["--key-hold", "10", "--keys-at", "2000", " "], frames={3600: "fe58ee18e53e4af6", 6080: "fa026beae321513f"}),
    # Whirlpool pose TE du SSI avant d'écrire TX : si un créneau tombe entre les deux (~40 cycles
    # sur une trame de ~650), TUE le mène à P:$0012, qui ne contient que des NOP, et il se fige
    # sur un écran noir. [B] DSP56000 UM 1990 § 11.3.2.2.12 p. 11-80 : « write data to TX or TSR
    # before setting TE ». Le lancement direct tombait dans cette fenêtre le 2026-12-31 ; douze
    # lancements décalés sur douze passent. [F] Même course sur un vrai Falcon, à y constater.
    "whirl":    dict(machine="falcon", rom="tos404.img", dir="falcon/whirl/XTREAM", prg="WHIRPOOL.PRG",
                     launch_vbls=10,
                     frames={4000: "f3f83a95663478df", 6000: "c14679319019f22a"}),
    # Lockup : mixeur sous la minuterie du SCI et handshake DMA → DSP tenu (123c7c04) ; 5400
    # relevée de nouveau le 2026-12-05 (premier mot du handshake à 32 MHz : musique décodée).
    "lockup":   dict(machine="falcon", rom="tos404.img", dir="falcon/lockup_v13/Demo", prg="DEMO.TOS",
                     frames={3600: "81f130f8952d643e", 5400: "3ad9f143bd72adff"}),
    # Delta : modules chargés par Fread(h, -1, …) (2c5645ca) ; « 1 » au menu ASCII, « a » au
    # menu graphique (la touche frappée pendant l'intro est lue et jetée par la démo).
    "delta":    dict(machine="falcon", rom="tos404.img", dir="falcon/delta", prg="DEMO.TOS",
                     opts=["--key-hold", "10", "--keys-at", "2000", "1", "--keys-at", "4600", "a"],
                     frames={5400: "a083c711d7096a2b", 7200: "7e5d54e290eb702d"}),
    # Lost Blubb : déplacer le pointeur sur START, puis cliquer.
    # Captures de la silhouette, de la danseuse sur fond irisé et de la route.
    "lost-blubb": dict(machine="falcon", rom="tos404.img", dir="falcon/blubb/LOSTBLUB", prg="LOSTBLUB.PRG",
                       opts=["--mouse-at", "2400", "R" * 22 + "D" * 13 + "...111"],
                       frames={3900: "8f7a7eac353412a4", 5700: "d6c7ec8e46348bed", 7200: "2055e4785644bd9a"}),
    # X-tasie : déplacer la mire, revenir au centre et valider. Logo, tunnel et sphère avec cube.
    "xtasie":   dict(machine="falcon", rom="tos404.img", dir="falcon/xtasie", prg="XTASIE.TOS",
                     opts=["--mouse-at", "2400", "RDUL...111"],
                     frames={3600: "941c86314c384d8a", 4500: "ebd65f44bd53d14c", 6000: "70c4ae1dd5ff7622"}),
    # Agony 1.3 attend le nom complet du module, puis Retour. Logo, crédits et dégradé.
    "agony":    dict(machine="falcon", rom="tos404.img", dir="falcon/agony/agony", prg="AGONY.TOS",
                     opts=["--key-hold", "10", "--keys-at", "2400", "spread.ntk\n"],
                     frames={3300: "036d495cf3732c11", 3600: "2996c196aa857639", 5400: "8dcf9f606e1e2240"}),
    "in2ition": dict(machine="falcon", rom="tos404.img", dir="falcon/in2ition/in2ition", prg="DEMO.TOS",
                     opts=["--fpu", "68882"], frames={3000: "c7baad3606a70a58", 4800: "1d97e3079e658ad5"}),
    "joy":      dict(machine="falcon", rom="tos404.img", dir="falcon/joy11", prg="JOY_RGB.PRG",
                     frames={3000: "aa51ad83cf3125e6", 4200: "cdb24607a955b099"}),
    "sono":     dict(machine="falcon", rom="tos404.img", dir="falcon/sono1_2/SONO1_2", prg="SL1_2.PRG",
                     opts=["--key-hold", "10", "--keys-at", "2000", " "], frames={3600: "1544ead7a0780431", 5400: "042d883371572a01"}),
    "papa":     dict(machine="falcon", rom="tos404.img", dir="falcon/bladerun/PAPAWAS.94", prg="PAPA_WAS.TOS",
                     frames={3600: "f1c807efc94c346d", 4150: "806c2b5998e841da"}),
    # Warum : la trame 4800 tombe depuis le 2026-12-05 sur un noir de transition (empreinte de
    # tout écran noir 420×283) ; jugée à 6000 (damier bleu en mouvement), et à 3300 (cercles et
    # croix) au lieu de 3000 (98,8 % de noir).
    "warum":    dict(machine="falcon", rom="tos404.img", dir="falcon/warum/WARUM", prg="WARUM.PRG",
                     frames={3300: "a38032ee7fec2cc0", 6000: "ebc06b7d0fbab076"}),
    "autoverb": dict(machine="falcon", rom="tos404.img", dir="falcon/autoverb/lazer", prg="UNGTO.PRG",
                     frames={3000: "cf4ce1b7be35529e", 4900: "ac74e067fd67f1d4"}),
    "beers":    dict(machine="falcon", rom="tos404.img", dir="falcon/124beers", prg="124BEERS.TOS",
                     monitor="vga", frames={3000: "e17e8eef18ae26ce", 4800: "d8fffa4f4333a8b8"}),
    "chaosad":  dict(machine="falcon", rom="tos404.img", dir="falcon/chaosad/CHAOS_AD.94", prg="MICKDEM2.PRG",
                     opts=["--key-hold", "10", "--keys-at", "2000", "f"], frames={3600: "a2c8256294162812", 6000: "ff6d48023f15c7ee"}),
    "sv2019":   dict(machine="falcon", rom="tos404.img", dir="falcon2/sv2019inv/SV2019INV", prg="SV2019.TOS",
                     mem="14m", frames={3600: "e10883ef4fcdf6b3", 5400: "a925b28195c1879c"}),
    "stocasto": dict(machine="falcon", rom="tos404.img", dir="falcon2/stocasto/stocasto", prg="STOCASTO.PRG",
                     frames={3000: "fad9c457076f9061", 4800: "8ce941cb5f764931"}),
    "plasma50": dict(machine="falcon", rom="tos404.img", dir="falcon2/UKDEMOS/UKDEMOS", prg="PLASMA50.PRG",
                     opts=["--key-hold", "10", "--keys-at", "2000", " "], frames={3600: "04dbb35a3f8b838e", 4800: "c92bca86f75b7759"}),
    "terror":   dict(machine="falcon", rom="tos404.img", dir="falcon2/TERRORF/TERROR", prg="TERROR_F.PRG",
                     frames={3600: "2f2d957482846541", 5400: "25ff5f66dab55ee4"}),
    "timeout":  dict(machine="falcon", rom="tos404.img", dir="falcon2/time_out/time_out.tmb", prg="MAIN.PRG",
                     opts=["--key-hold", "10", "--keys-at", "2000", " "], frames={5400: "6b00d1d94613f3be"}),
    # Bound 4 : une seule scène (baleines, sphère de verre) ; Hatari se fige sans la sphère.
    "bound4":   dict(machine="falcon", rom="tos404.img", dir="falcon2/bound4/bound4", prg="BOUND4.TOS",
                     frames={3000: "15520bb73d564458", 9000: "463dc52c929df397"}),
    # Cycedelic Knockout : bureau en mode Falcon (--desk-mode), Espace à l'écran du haut-parleur.
    "knockout": dict(machine="falcon", rom="tos404.img", dir="falcon2/knockout/knockout", prg="KNOCKOUT.PRG",
                     opts=["--desk-mode", "0022", "--key-hold", "10", "--scancode-at", "2000", "39"],
                     frames={4400: "61fdd4595ba7ba77", 9600: "8fa5d43e88ec8e5c"}),
    "beams-falcon": dict(machine="falcon", rom="tos404.img", dir="falcon/beams", prg="BEAMS.PRG",
                        frames={2500: "b04c85c1ae9d82b9", 3500: "a910984a8b2befbd", 4500: "63ea74d1412f8ef8"}),
    # Falkenflug utilise le coprocesseur dès son initialisation, puis attend une touche
    # après l'autotest DSP. Les deux captures jugent le jeu spatial et le plasma.
    "falkenflug": dict(machine="falcon", rom="tos404.img", dir="falcon/falkenflug", prg="DEMO.TOS",
                       mem="14m", opts=["--fpu", "68882", "--key-hold", "10", "--keys-at", "3000", " "],
                       frames={4000: "afdcb4a1fbc182df", 6500: "f550f8993e74c9cd"}),
    # TT030, TOS 3.06 UK, VGA
    "bragg":    dict(machine="tt", rom="tos306uk.img", dir="tt/bragg", prg="BRAGG256.TOS",
                     frames={2500: "1f30a54b057b4247", 3500: "faa07395df63959f"}),
    "ttnoise":  dict(machine="tt", rom="tos306uk.img", dir="tt/ttnoise", prg="TTNOISE.PRG",
                     frames={2500: "a4f321d6347951d2"}),
    "tthires":  dict(machine="tt", rom="tos306uk.img", dir="tt/tt_hires", prg="TT_HIRES.PRG",
                     frames={2500: "ef18e58c15db957b", 4500: "ab7bf87aef7fd80f"}),
    "dynamite": dict(machine="tt", rom="tos306uk.img", dir="tt/dynamite/dynamite", prg="DYNAMITE.PRG",
                     frames={2500: "f8d59c32f9a8414d", 4000: "9560ea188cdd262f"}),
    "glasstro": dict(machine="tt", rom="tos306uk.img", dir="tt/glasstro/GLASSTRO", prg="GLASSTRO.PRG",
                     frames={2500: "e79a6536dfb16a71"}),
    "mandel":   dict(machine="tt", rom="tos306uk.img", dir="tt/mandel/MANDTSCC", prg="256MBROT.PRG",
                     frames={2500: "d8f22e18468c8ab5"}),
    # Elegant Machinery : piste de 24,5 Mio en TT-RAM, 32 Mio (24a80f49).
    "elegant":  dict(machine="tt", rom="tos306uk.img", dir="tt/elegant/elegant", prg="MACHINE.TOS",
                     ttram="32m", frames={3000: "94e93b9bff62bd75", 4800: "eb26d33d2ec9093f"}),
    "super-scaler": dict(machine="ste", rom="tos162uk.img", dir="ste/super-scaler",
                         prg="4KSSST.PRG", mem="1m",
                         frames={2000: "c470d8e0b8bdef00", 2600: "08062d5a177e03bd"}),
}


def launcher_program(prg, vbls):
    """Lanceur : Mshrink(0, basepage, $400), `vbls` × Vsync, Pexec(0, prg, "", NULL), Pterm0.

    Décale le départ d'un programme d'un nombre entier de trames, sans rien changer d'autre
    que ce délai (et l'adresse de chargement du programme, derrière le lanceur). Sert aux
    démos dont l'issue dépend de la phase du quartz du MFP au moment où elles écrivent
    leurs timers (Obnoxious) : la phase avance d'environ la moitié d'une période de Timer D
    (/4, TDDR=2) par trame. Utilisable tel quel sur le fer."""
    w = [0x2A6F, 0x0004,                     # movea.l 4(sp),a5
         0x4FFA, 0]                          # lea pile(pc),sp
    fix = [(len(w) - 1, "stk")]
    w += [0x2F3C, 0x0000, 0x0400,            # move.l #$400,-(sp)
          0x2F0D, 0x4267, 0x3F3C, 0x004A,    # move.l a5,-(sp) ; clr.w -(sp) ; Mshrink
          0x4E41, 0x4FEF, 0x000C,
          0x3E3C, vbls & 0xFFFF,             # move.w #vbls,d7
          0x6008,                            # bra.s test
          0x3F3C, 0x0025, 0x4E4E, 0x548F,    # boucle : Vsync
          0x51CF, 0xFFF6,                    # test : dbra d7,boucle
          0x42A7, 0x487A, 0]                 # clr.l -(sp) (env) ; pea cmd(pc)
    fix.append((len(w) - 1, "cmd"))
    w += [0x487A, 0]                         # pea nom(pc)
    fix.append((len(w) - 1, "name"))
    w += [0x4267, 0x3F3C, 0x004B, 0x4E41, 0x4FEF, 0x0010,   # Pexec(0, …)
          0x4267, 0x4E41]                                    # Pterm0
    at = {}
    name = prg.encode() + b"\0"
    if len(name) & 1:
        name += b"\0"
    at["name"] = len(w)
    w += [int.from_bytes(name[i:i + 2], "big") for i in range(0, len(name), 2)]
    at["cmd"] = len(w)
    w += [0] + [0] * 128                     # ligne de commande vide, puis la pile
    at["stk"] = len(w)
    w += [0]
    for idx, label in fix:
        w[idx] = (2 * (at[label] - idx)) & 0xFFFF                 # d16(pc) depuis l'extension
    return w


def dominant_share(ppm: Path) -> float:
    """Part (0-1) des pixels de la couleur la plus fréquente d'une capture PPM (P6, 8 bits)."""
    data = ppm.read_bytes()
    fields, pos = [], 0
    while len(fields) < 4:                           # « P6 », largeur, hauteur, maximum
        while data[pos:pos + 1].isspace():
            pos += 1
        end = pos
        while not data[end:end + 1].isspace():
            end += 1
        fields.append(data[pos:end])
        pos = end
    px = data[pos + 1:]
    counts = {}
    for i in range(0, len(px) - 2, 3):
        k = px[i:i + 3]
        counts[k] = counts.get(k, 0) + 1
    return max(counts.values()) / max(1, len(px) // 3)


# Au-delà, une capture est un écran uni : son empreinte égale celle de tout écran pareil
# (un noir de transition, une démo figée) et ne juge rien.
UNIFORM_MAX = 0.98


def frame_hash(ppm: Path) -> str:
    """Empreinte de la capture entière (en-tête PPM compris : la taille compte)."""
    return hashlib.sha256(ppm.read_bytes()).hexdigest()[:16]


def run_title(corpus, tid, spec, keep):
    romp = ROMS / spec["rom"]
    if not romp.exists():
        return None, f"ROM {spec['rom']} absent"
    d = demo_corpus.resolve(corpus, spec["dir"])
    if d is None or not d.is_dir():
        return None, f"{spec['dir']} absent from corpus"
    if demo_corpus.resolve(d, spec["prg"]) is None:
        return False, f"{spec['prg']} absent from {spec['dir']}"
    # Les archives d'Atari (zipinfo : hôte « atr ») n'ont pas de droits Unix : unzip crée leurs
    # fichiers en mode 000. Le disque GEMDOS ne peut pas les ouvrir et la démo s'arrête sur
    # « file not found » ; une capture de cette alerte n'est pas uniforme et passait pour un
    # verdict (Electric Night, 124 Beers, 2026-12-10). `cmake -E tar xf` les extrait lisibles.
    unreadable = demo_corpus.unreadable(d)
    if unreadable:
        return False, (f"{len(unreadable)} fichier(s) illisible(s) sous {spec['dir']} "
                       f"(archive Atari extraite en mode 000) : chmod -R u+r {d}")
    machine = spec["machine"]
    args = [romp, "--machine", machine, "--mem", spec.get("mem", "4m"), "--no-disk", *spec.get("opts", [])]
    with tempfile.TemporaryDirectory() as tmp:
        if machine == "falcon":
            # NVRAM $00A2 (ST basse PAL) : le bureau s'ouvre en ST basse dans tous les cas
            # (INF de la ROM), mais la NVRAM de mise sous tension ($0082, sans bit PAL) le
            # mettrait à 60 Hz ; les empreintes ont été relevées à 50 Hz, comme sous Hatari.
            cfg = Path(tmp) / "stlow.cfg"
            cfg.write_text(f"falcon_nvram={falcon_nvram_hex(0x00A2)}\n")
            args = [romp, "--from-cfg", cfg, *args[1:], "--monitor", spec.get("monitor", "rgb")]
        return run_title_args(corpus, tid, spec, keep, d, args, machine)


def falcon_nvram_hex(boot_mode):
    """Image NVRAM (octets 14-63) d'usine de NeoST, mode de démarrage `boot_mode` (mot
    Vsetmode, octets 28-29), checksum Atari ([C] TOS 4.02 $E021F8 : somme de $0E..$3D)."""
    b = [0] * 64
    b[22], b[23], b[30] = 0x11, ord("."), 0x87
    b[28], b[29] = boot_mode >> 8, boot_mode & 0xFF
    total = sum(b[14:62]) & 0xFF
    b[62], b[63] = (~total) & 0xFF, total
    return "".join(f"{x:02X}" for x in b[14:64])


def run_title_args(corpus, tid, spec, keep, d, args, machine):
    if machine == "tt":
        # TOS 3.06 : Espace saute le test de la TT-RAM (cf. run_tt_boot.py).
        args += ["--tt-ram", spec.get("ttram", "4m"), "--scancode-at", "800", "39"]   # $39 = Espace
    frames = sorted(spec["frames"])
    with tempfile.TemporaryDirectory() as tmp:
        prg = spec["prg"]
        if "launch_vbls" in spec:
            # Copie du dossier (le corpus reste en lecture seule) et lanceur à délai.
            src = d
            d = Path(tmp) / "c"
            shutil.copytree(src, d)
            write_prg(d / "NEOSTDLY.PRG", launcher_program(prg, spec["launch_vbls"]))
            prg = "NEOSTDLY.PRG"
        out = Path(keep) if keep else Path(tmp)
        out.mkdir(parents=True, exist_ok=True)
        # --shot-every N P : une capture toutes les N trames ; N = PGCD des trames voulues.
        step = 0
        for f in frames:
            step = math.gcd(step, f)
        prefix = out / f"{tid}-"
        rc, log = run([*args, "--gemdos", d, "--gemdos-ro", "--auto", "C:\\" + prg,
                       "--frames", frames[-1], "--shot-every", step, prefix,
                       "--shot-from", frames[0]], timeout=1200)
        if rc:
            return False, f"rc={rc}\n{log[-1500:]}"
        got = {}
        for f in frames:
            p = Path(f"{prefix}{f:05d}.ppm")
            if not p.exists():
                return False, f"no capture at frame {f}"
            share = dominant_share(p)
            if share > UNIFORM_MAX:
                return False, f"frame {f} is a uniform screen ({100 * share:.1f} % of one colour): it judges nothing"
            got[f] = frame_hash(p)
        if not keep:
            for p in out.glob(f"{tid}-*.ppm"):
                p.unlink()
    return True, got


def title_archive(spec):
    """Archive d'un titre : celle dont le dossier d'extraction est le plus proche du sien."""
    holds = [a for a in demo_corpus.ARCHIVES if Path(spec["dir"]).is_relative_to(a.dest)]
    return max(holds, key=lambda a: len(a.dest))


def fetch_corpus(corpus, only):
    """Télécharge les archives (toutes, ou celles des titres de --only), puis vérifie que le
    programme de chaque titre est en place et lisible."""
    titles = {t: s for t, s in TITLES.items() if not only or t in only}
    if only and len(titles) != len(set(only)):
        print(f"unknown title: {', '.join(sorted(set(only) - set(titles)))}")
        return 2
    failures = demo_corpus.fetch(corpus, {title_archive(s).name for s in titles.values()} if only else None)
    missing = 0
    for tid, spec in titles.items():
        d = demo_corpus.resolve(corpus, spec["dir"])
        if d is None or demo_corpus.resolve(d, spec["prg"]) is None or demo_corpus.unreadable(d):
            missing += 1
            print(f"FAIL  {tid}: {spec['dir']}/{spec['prg']} missing or unreadable")
    print(f"corpus: {len(titles) - missing}/{len(titles)} titles ready, {failures} archive failure(s)")
    return 1 if failures or missing else 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--corpus", type=Path, default=os.environ.get("NEOST_DEMO_CORPUS"),
                    help="dossier du corpus de démos (défaut : $NEOST_DEMO_CORPUS)")
    ap.add_argument("--fetch", type=Path, metavar="DIR",
                    help="télécharge et extrait le corpus dans DIR, puis s'arrête (--only : ces titres)")
    ap.add_argument("--only", action="append", help="cas forgé ou titre")
    ap.add_argument("--record", action="store_true", help="imprime les empreintes du corpus")
    ap.add_argument("--jobs", type=int, default=1, help="titres du corpus joués en même temps (défaut : 1)")
    ap.add_argument("--keep", type=Path, help="garder les captures du corpus dans ce dossier")
    ap.add_argument("--list-demozoo", choices=("ste", "tt", "falcon", "all"),
                    help="liste le catalogue Demozoo local, avec --only comme filtre de titre ou d'identifiant")
    a = ap.parse_args()
    if a.list_demozoo:
        terms = [term.casefold() for term in a.only or []]
        catalogues = {
            "ste": ("ST-E.tsv",), "tt": ("TT-Falcon.tsv",), "falcon": ("TT-Falcon.tsv",),
            "all": ("ST-E.tsv", "TT-Falcon.tsv"),
        }
        for filename in catalogues[a.list_demozoo]:
            with (ROOT / "data/demozoo" / filename).open(encoding="utf-8", newline="") as catalogue:
                for row in csv.DictReader(catalogue, delimiter="\t"):
                    machine, title, production = row["machine"], row["titre"], row["id"]
                    if a.list_demozoo != "all" and machine != a.list_demozoo:
                        continue
                    if terms and not any(term == production or term in title.casefold() for term in terms):
                        continue
                    url = f"https://demozoo.org/productions/{production}/"
                    print("\t".join((machine, title, row["type"], row["sortie"], url)))
        return 0
    if a.fetch:
        return fetch_corpus(a.fetch, a.only)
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
        # Chaque titre a son processus et son dossier temporaire ; map() rend les verdicts dans l'ordre de la table.
        chosen = [(t, s) for t, s in TITLES.items() if not a.only or t in a.only]
        pool = ThreadPoolExecutor(max(1, a.jobs))
        results = pool.map(lambda ts: run_title(Path(a.corpus), *ts, a.keep), chosen)
        for (tid, spec), (ok, res) in zip(chosen, results):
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
            want = spec["frames"]
            bad = [f for f in sorted(want) if want[f] != res[f]]
            failures += bool(bad)
            print(f"{'FAIL' if bad else 'PASS'} {tid}"
                  + (f": frames {bad} changed ({', '.join(res[f] for f in bad)})" if bad else ""))
    if ran == 0:
        return 77
    print("ALL OK" if not failures else f"{failures} FAILURE(S)")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
