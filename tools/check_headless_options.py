#!/usr/bin/env python3
# =============================================================================
#  check_headless_options.py — Auto-tests du HARNAIS lui-même (chantier A4).
#
#  POURQUOI. `neost-headless` EST le framework de test du projet : toute la preuve
#  produite ici passe par ses options. Or il avait des modes d'échec SILENCIEUX, et
#  la passe du 2026-08-25 l'a payé cher — TROIS « bloquants » sur huit venaient de
#  l'instrument et non de l'émulateur (Xenon 2, Flood, Dynamite Dux, tous jouables
#  une fois la repro corrigée), parce que `--joy-at` / `--joy-script` / `--mouse-at`
#  étaient des SCALAIRES : la dernière occurrence écrasait les précédentes sans le
#  moindre avertissement. Un verdict « confirmé à l'oracle » a même été rendu FAUX
#  par la durée d'appui (40 ms côté NeoST contre ~600 ms côté Hatari).
#
#  `neost-selftest` couvre « la logique pure » — et le parsing d'arguments EN EST.
#  Ces tests-ci sont en BOÎTE NOIRE (on lance le binaire et on lit ce qu'il fait)
#  parce que le parsing vit dans main_headless.cpp, hors de toute bibliothèque :
#  l'extraire pour le tester coûterait plus cher que la panne qu'on veut éviter.
#
#  RÈGLE : chaque test vérifie un COMPORTEMENT OBSERVABLE, jamais une implémentation.
#  Et chacun porte le bug qu'il empêche de revenir.
#
#  Usage : check_headless_options.py   (code de sortie 1 au premier échec)
#
#  (c) 2026 VERHILLE Arnaud — projet NeoST. Outil de test (domaine public).
# =============================================================================
import os
import re
import struct
import subprocess
import tempfile
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
# Suffixe .exe sous Windows : sans lui, le binaire est cherché sous un nom qui
# n'existe pas et la suite se déclare « non bâtie » — la seule plateforme livrée
# où les tests ne pouvaient pas tourner du tout.
_EXE = ".exe" if sys.platform == "win32" else ""
# NEOST_HEADLESS : un autre binaire — c'est ainsi qu'on vérifie qu'un contrôle est
# ROUGE sur l'ancien comportement (binaire d'avant le correctif).
HEADLESS = Path(os.environ.get("NEOST_HEADLESS") or ROOT / "build" / ("neost-headless" + _EXE))
ROM = ROOT / "roms" / "etos192fr.img"          # ROM LIBRE : ces tests survivent au
                                               # retrait des TOS Atari propriétaires.

fails = []


def run(args, frames=60):
    cp = subprocess.run([str(HEADLESS), str(ROM), "--frames", str(frames)] + args,
                        cwd=ROOT, capture_output=True, text=True, timeout=180)
    return cp.stdout + cp.stderr


def check(name, cond, why, detail=""):
    if cond:
        print(f"  OK   {name}")
    else:
        print(f"  ✗    {name}\n       {why}")
        if detail:
            print(f"       observé : {detail.strip()[:300]}")
        fails.append(name)


def rc_of(args, stdin=None, timeout=180):
    """(code, sortie) d'une invocation BRUTE (la ROM et --frames sont à la charge de l'appelant)."""
    cp = subprocess.run([str(HEADLESS)] + [str(a) for a in args], cwd=ROOT, input=stdin,
                        capture_output=True, text=True, timeout=timeout)
    return cp.returncode, cp.stdout + cp.stderr


def file_size_limit(size):
    """Limite POSIX appliquée au seul processus enfant."""
    import resource
    import signal

    def apply():
        signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
        resource.setrlimit(resource.RLIMIT_FSIZE, (size, size))

    return apply


def check_input_scripts():
    def hashes(*options):
        rc, out = rc_of([ROM, "--no-disk", "--frames", "4", "--state-hash-every", "1", *options])
        values = re.findall(r"^state-hash frame=(\d+) ([0-9a-f]{16})$", out, re.M)
        return values if rc == 0 and [n for n, _ in values] == ["1", "2", "3", "4"] else []

    for name, options, reference in (
        ("Déplacements souris concurrents", ["--mouse-at", "0", "RRR", "--mouse-at", "0", "LLL"],
         ["--mouse-at", "0", "LLL"]),
        ("Reprise du glisser après une fenêtre prioritaire", ["--mouse-at", "0", "rr", "--mouse-at", "0", "."],
         ["--mouse-at", "0", ".r"]),
        ("Reprise de --joy-at à la fin du script",
         ["--joy", "04", "--joy-at", "0", "80", "--joy-script", "1", "."],
         ["--joy", "04", "--joy-at", "0", "80", "--joy-at", "1", "00", "--joy-at", "2", "80"]),
        ("--joy-at reçu pendant un script sans --joy initial",
         ["--joy-script", "0", "RR", "--joy-at", "1", "80"],
         ["--joy-at", "0", "08", "--joy-at", "2", "80"]),
    ):
        expected = hashes(*reference)
        check(name, bool(expected) and hashes(*options) == expected,
              "les deux séquences équivalentes doivent produire le même état à chaque trame.")

    with tempfile.TemporaryDirectory() as work:
        state = Path(work) / "held.state"
        rc, out = rc_of([ROM, "--no-disk", "--frames", "2", "--joy", "00,04", "--save-state", state])
        expected = hashes("--load-state", state, "--joy", "00,04", "--joy-at", "0", "80")
        check("--joy-at préserve le port 0 restauré", rc == 0 and bool(expected) and
              hashes("--load-state", state, "--joy-at", "0", "80") == expected,
              "le pilotage du port 1 doit conserver l'état du port 0 chargé depuis la sauvegarde.", out)

        cli, server = Path(work) / "cli.state", Path(work) / "server.state"
        rc, out = rc_of([ROM, "--no-disk", "--frames", "3", "--key-down", "1", "a",
                         "--mouse-at", "1", "r.", "--save-state", cli])
        commands = (f"run 1\nkey make 1e\nmouse 8 0 1\nrun 1\nmouse 0 0 0\n"
                    f"run 1\nsave 0\nexport 0 {server}\nquit\n")
        srv_rc, srv_out = rc_of([ROM, "--no-disk", "--server"], stdin=commands)
        check("Clavier et souris identiques en serveur et en CLI", rc == srv_rc == 0 and
              cli.is_file() and server.is_file() and cli.read_bytes() == server.read_bytes(),
              "un make tenu doit conserver son routage dans les deux sauvegardes.", out + srv_out)

    rc, out = rc_of(["--mouse-at", "0", "LZ"])
    check("Token souris invalide signalé", rc == 2 and "unknown mouse token 'Z'" in out,
          "une faute de frappe doit être signalée avant le démarrage.", out)


def sleeping_libretro_case(module, work):
    import time
    time.sleep(10)


def check_determinism_runner():
    from run_determinism import parse_hashes

    value = "fedcba9876543210"
    first = f"state-hash frame=2 {value}\n"
    second = f"state-hash frame=4 {value}\n"
    for label, output in (("trame absente", second), ("fin tronquée", first),
                          ("instruction garée", first + "state-hash frame=4 parked\n"),
                          ("trame répétée", first + first + second)):
        try:
            parse_hashes(output, 4, 2)
        except ValueError:
            rejected = True
        else:
            rejected = False
        check("déterminisme : " + label, rejected, "chaque période doit livrer son empreinte complète.")
    run = subprocess.run([sys.executable, str(ROOT / "tools" / "run_determinism.py"),
                          "--frames", "10", "--every", "2"], capture_output=True, text=True, timeout=60)
    check("déterminisme : reprise alignée sur la cadence des relevés",
          run.returncode == 0 and "identique sur 3 empreintes" in run.stdout,
          "la reprise à la trame 5 comparait les trames impaires avec les trames paires.", run.stdout + run.stderr)


def check_libretro_runner():
    import multiprocessing
    from run_libretro import run_case

    result = subprocess.run([sys.executable, str(ROOT / "tools" / "run_libretro.py"),
                             "--module", __file__, "--only", "unknown-case"],
                            capture_output=True, text=True, timeout=10)
    check("libretro : un nom de cas inconnu échoue", result.returncode == 2,
          "une faute dans --only donnait un succès avec zéro cas exécuté.")
    for join in ("0", "1"):
        result = subprocess.run([sys.executable, str(ROOT / "tools" / "libretro_netplay.py"),
                                 "--frames", "1", "--join", join], capture_output=True, text=True)
        check(f"netplay : jonction {join} sur une seule trame refusée",
              result.returncode == 2 and "--join < --frames" in result.stderr,
              "le banc doit transférer un état puis comparer au moins une trame.")
    previous = set(multiprocessing.active_children())
    ok, detail = run_case(sleeping_libretro_case, None, timeout=0.2)
    check("libretro : le délai termine le processus du cas", not ok and "timeout" in detail
          and set(multiprocessing.active_children()) == previous,
          "un fils resté actif bloquait la sortie du banc après le délai.")


def lot_2026_11_12() -> None:
    """Pannes silencieuses du headless relevées le 2026-11-12 (C1-C9 du lot de correction).

    Chaque contrôle est ROUGE sur le binaire d'avant (NEOST_HEADLESS=ancien binaire)."""
    rom = str(ROM)
    with tempfile.TemporaryDirectory() as td:
        tmp = Path(td)
        missing = tmp / "absent" / "nowhere"          # dossier inexistant : ni lu ni écrit

        # Une adresse sûrement exécutée en trame 0 : la 6ᵉ instruction du boot, relevée
        # à la trace (aucune adresse codée en dur : la ROM peut changer).
        rc_of([rom, "--frames", "1", "--trace", tmp / "boot.txt"])
        pcs = [m.group(1).upper() for m in
               (re.match(r"^([0-9A-Fa-f]{5,8}):", l) for l in
                (tmp / "boot.txt").read_text(errors="replace").splitlines()[:200]) if m]
        k = next((i for i in range(5, len(pcs)) if pcs[i] not in pcs[:i]), None)
        target = pcs[k].lstrip("0") if k is not None else None
        check("lot 11-12 : adresse de boot relevée à la trace", target is not None,
              "la trace d'une trame doit lister les premières instructions du TOS.")
        if target is None:
            return

        # --- C1 : --save-state-test / --rewind-test refusent un démarrage raté --
        # Le bug : ils sortaient avant le bilan outFail et ignoraient --load-state —
        # disquette introuvable ou état refusé, le test passait en vert sur le boot nu.
        for test in ("--save-state-test", "--rewind-test"):
            rc, out = rc_of([rom, "--frames", "5", test, "--disk", tmp / "absent.st"])
            check(f"C1 {test} avec --disk introuvable échoue", rc != 0,
                  "un média demandé et absent ne doit pas laisser l'auto-test passer.", out[-300:])
        rc, out = rc_of([rom, "--frames", "5", "--save-state-test", "--load-state", tmp / "absent.state"])
        check("C1 --save-state-test honore --load-state (état introuvable → échec)", rc != 0,
              "--load-state était ignoré par l'auto-test.", out[-300:])

        # --- C2 : --acsi / --sd1 / --gemdos introuvables -------------------------
        for opt, val in (("--acsi", tmp / "absent.img"), ("--sd1", tmp / "absent.img"),
                         ("--gemdos", missing)):
            rc, out = rc_of([rom, "--frames", "5", opt, val])
            check(f"C2 {opt} introuvable → code ≠ 0", rc != 0,
                  "la machine démarrait sans le disque demandé, code 0.", out[-300:])
        rc, out = rc_of([rom, "--gemdos", missing, "--server"], stdin="hello\nquit\n")
        check("C2 --server refuse de démarrer sans le --gemdos demandé",
              rc != 0 and "ok neost=" not in out,
              "hello annonçait une session à qui il manquait son disque.", out[-300:])

        # --- C3 : --server refuse les options qu'il ne lit pas --------------------
        for extra in (["--keys-at", "5", "A"], ["--keys", "A"], ["--reset-at", "5"],
                      ["--joy-at", "5", "80"], ["--walk-mouse"], ["--state-hash-every", "1"],
                      ["--trace", tmp / "s.txt", "--trace-from", "5"], ["--until-pc", target]):
            rc, out = rc_of([rom, *extra, "--server"], stdin="quit\n")
            check(f"C3 --server refuse {extra[0] if extra[0] != '--trace' else '--trace-from'}",
                  rc == 2, "l'option était ignorée en silence (aucun effet, code 0).", out[-300:])

        # --- C4 : --until-pc à l'instruction près ---------------------------------
        # Le bug : PC comparé en FIN DE TRAME — l'adresse n'était presque jamais
        # « atteinte » et la trace courait jusqu'au bout.
        rc, out = rc_of([rom, "--frames", "5", "--until-pc", target, "--trace", tmp / "u.txt"])
        lines = (tmp / "u.txt").read_text(errors="replace").splitlines() if (tmp / "u.txt").exists() else []
        check("C4 --until-pc s'arrête AVANT l'instruction visée",
              rc == 0 and f"PC=${int(target, 16):06X} reached at frame 0" in out and len(lines) == k,
              "le run doit s'arrêter dès que le PC atteint l'adresse, trace comprise.",
              f"code {rc}, {len(lines)} ligne(s) de trace (attendu {k}) {out[-200:]}")

        # --- C5 : après un --break, ni --keys ni --walk-mouse ; trame du break capturée
        rc, out = rc_of([rom, "--frames", "5", "--break", target, "--keys", "A",
                         "--shot-every", "1", tmp / "b_"])
        check("C5 --keys n'est pas « injecté » sur un CPU figé par --break",
              "keys injected" not in out and "skipped" in out,
              "les touches tournaient sur un CPU gelé et s'annonçaient injectées.", out[-300:])
        check("C5 la trame du --break a sa capture --shot-every", (tmp / "b_00001.ppm").exists(),
              "la trame du break sortait sans capture périodique (ni son).", out[-300:])

        # --- C6 : analyse stricte des valeurs --------------------------------------
        rc, out = rc_of([rom, "--frames", "5", "--break", "$" + target])
        check("C6 --break $ADDR est lu en hexa (et non comme 0)",
              f"BREAK ${int(target, 16):06X}" in out, "strtoul lisait « $FC0052 » comme 0.", out[-300:])
        for extra in (["--reset-at", "abc"], ["--trace-from", "x1"], ["--fdc-seed", "abc"],
                      ["--until-pc", "zz"], ["--ultrasatan-id", "9"], ["--state-hash-every", "1x"]):
            rc, out = rc_of([rom, "--frames", "5", *extra])
            check(f"C6 {' '.join(extra)} est refusé (code 2)", rc == 2,
                  "atoi/strtoul rendaient 0 en silence.", out[-300:])
        dump = tmp / "d.bin"
        rc, out = rc_of([rom, "--frames", "3", "--dump-at", "2", "0", "010", dump])
        check("C6 --dump-at LEN se lit en décimal (010 = 10 octets, pas 8)",
              rc == 0 and dump.exists() and dump.stat().st_size == 10,
              "la longueur était lue en base 0 (octal).", f"code {rc}")

        # --- C7 : late() prévient pour toutes les injections datées ---------------
        rc, out = rc_of([rom, "--frames", "10", "--reset-at", "50", "--key-down", "60", "a",
                         "--key-up", "70", "a", "--button-at", "80", "--joy-script", "90", "F"])
        for opt in ("--reset-at", "--key-down", "--key-up", "--button-at", "--joy-script"):
            check(f"C7 {opt} au-delà du run est signalé",
                  f"WARNING: {opt} at frame" in out, "l'injection n'avait pas lieu, sans un mot.",
                  out[-300:])

        # --- C8 : sorties en échec → code ≠ 0 ----------------------------------------
        sym = tmp / "t.sym"
        sym.write_text("00fc0030 T _start\n")
        for name, extra in (("--scc-dump", ["--scc-dump", missing / "s.bin"]),
                            ("--printer", ["--printer", missing / "p.txt"]),
                            ("--console-log sans --gemdos", ["--console-log", tmp / "c.txt"]),
                            ("--symbols introuvable", ["--symbols", tmp / "absent.sym"]),
                            ("--break-sym inconnu", ["--symbols", sym, "--break-sym", "nope"])):
            rc, out = rc_of([rom, "--frames", "3", *extra])
            check(f"C8 {name} → code ≠ 0", rc != 0,
                  "une sortie demandée et non produite rendait 0.", out[-300:])

        # --- C9 : --from-cfg rejoue midi_loopback= ------------------------------------
        cfg = tmp / "neost.cfg"
        cfg.write_text(f"rom={ROM}\nmachine=st\nmidi_loopback=1\n")
        rc, out = rc_of(["--from-cfg", cfg, "--frames", "2"])
        check("C9 --from-cfg rejoue midi_loopback=", "MIDI loopback cable plugged" in out,
              "la fiche MIDI OUT→IN du GUI était oubliée au rejeu.", out[-300:])

        # --- --from-cfg rejoue la sortie écoutée du Falcon et du TT (page Sound) ----------
        rom512 = ROOT / "roms" / "etos512us.img"
        if rom512.is_file():
            for machine, key, needle in (("falcon", "falcon_output=speaker", "Falcon030 sound heard: internal speaker"),
                                         ("tt", "tt_output=speaker", "TT030 sound heard: internal speaker")):
                cfg.write_text(f"rom={rom512}\nmachine={machine}\nmem=4m\n{key}\n")
                rc, out = rc_of(["--from-cfg", cfg, "--frames", "2"])
                check(f"--from-cfg rejoue {key}", rc == 0 and needle in out,
                      "la sortie choisie dans le GUI doit atteindre --falcon-output / --tt-output.", out[-300:])

            # ide_order= (page Hard disks) : une table AHDI au format du 68030 est reconnue en
            # « auto » ; « cpu » l'impose (forced) ; « ata » la laisse dans l'ordre du disque.
            import struct
            ide = tmp / "cpu-order.ide"
            root = bytearray(512)
            struct.pack_into(">I", root, 0x1C2, 2048)
            root[0x1C6] = 0x01
            root[0x1C7:0x1CA] = b"GEM"
            struct.pack_into(">II", root, 0x1CA, 2, 2046)
            ide.write_bytes(bytes(root) + bytes(2047 * 512))
            for order, line in (("auto", "image in 68030 byte order, words swapped"),
                                ("cpu", "image in 68030 byte order (forced)"),
                                ("ata", None)):
                cfg.write_text(f"rom={rom512}\nmachine=falcon\nmem=4m\nide={ide}\nide_order={order}\n")
                rc, out = rc_of(["--from-cfg", cfg, "--frames", "2"])
                ok = rc == 0 and (line in out if line else "68030 byte order" not in out)
                check(f"--from-cfg rejoue ide_order={order}", ok,
                      "l'ordre imposé dans le GUI doit atteindre --ide-order.", out[-300:])

            # ide_cd= / scsi_cd= (page Hard disks) : le lecteur de CD-ROM du GUI est branché au
            # rejeu, sur la même unité ou le même ID ; la cartouche de run_cdrom.py y lit l'ISO.
            sys.path.insert(0, str(ROOT / "tools"))
            import run_cdrom as rc_mod
            witness = rc_mod.WITNESS + bytes((i * 37 + 11) & 0xFF for i in range(3000 - len(rc_mod.WITNESS)))
            iso, _ = rc_mod.iso_image(witness)
            blocks = len(iso) // 2048
            cmds = rc_mod.commands(blocks)
            image = tmp / "disc.iso"
            image.write_bytes(iso)
            for machine, key, cart, atapi, needle in (
                    ("falcon", f"ide_cd={image}", rc_mod.atapi_cart(cmds, 0xA0), True,
                     "Falcon IDE unit 0: ATAPI CD-ROM drive"),
                    ("tt", f"scsi_cd=3:{image}", rc_mod.scsi_cart(cmds, 3, False), False,
                     "SCSI target 3: CD-ROM drive")):
                probe, dump = tmp / "cd.cart", tmp / "cd.bin"
                probe.write_bytes(cart)
                if dump.exists():
                    dump.unlink()
                cfg.write_text(f"rom={rom512}\nmachine={machine}\nmem=4m\n{key}\n")
                rc, out = rc_of(["--from-cfg", cfg, "--no-disk", "--cart", probe, "--frames", "40",
                                 "--dump-at", "39", f"{rc_mod.BASE:x}", str(rc_mod.DUMP), dump])
                errors = (rc_mod.judge(dump.read_bytes(), iso, witness, blocks, atapi)
                          if rc == 0 and dump.exists() else [f"rc={rc}"])
                check(f"--from-cfg rejoue {key.split('=')[0]}= ({machine})", needle in out and not errors,
                      "le lecteur de CD-ROM du GUI doit atteindre --ide-cd / --scsi-cd.",
                      "; ".join(errors) + " | " + out[-300:])

            # cd_audio= (liste « CD audio » de la page Hard disks) : la voie du son des lecteurs.
            for machine, key, needle in (("tt", "cd_audio=off", "CD drive audio: off"),
                                         ("falcon", "cd_audio=mic", "CD drive audio: mic")):
                cfg.write_text(f"rom={rom512}\nmachine={machine}\nmem=4m\n{key}\n")
                rc, out = rc_of(["--from-cfg", cfg, "--frames", "2"])
                check(f"--from-cfg rejoue {key} ({machine})", rc == 0 and needle in out,
                      "le son des lecteurs choisi dans le GUI doit atteindre --cd-audio.", out[-300:])

            # modem_port= et modem_listen= (page Network) : le port du TT et l'écoute ; un port
            # absent de la machine retombe sur l'USART du MFP, avec un avertissement.
            for machine, extra, needles in (
                    ("tt", "modem_port=serial1\nmodem_listen=0\n",
                     ("Hayes modem on TT Serial 1", "Hayes modem answers calls on 127.0.0.1:")),
                    ("st", "modem_port=modem2\n",
                     ("modem_port=modem2 not on this machine", "Hayes modem on RS-232"))):
                rom = rom512 if machine == "tt" else ROM
                cfg.write_text(f"rom={rom}\nmachine={machine}\nmem=4m\nmodem=1\n{extra}")
                rc, out = rc_of(["--from-cfg", cfg, "--frames", "2"])
                if "no network backend" in out:
                    continue
                check(f"--from-cfg rejoue le modem ({machine}: {extra.strip().replace(chr(10), ' ')})",
                      rc == 0 and all(n in out for n in needles),
                      "le port et l'écoute choisis dans le GUI doivent atteindre --modem-port / --modem-listen.",
                      out[-400:])

        for name in ("side-a", "side-b"):
            with zipfile.ZipFile(tmp / f"{name}.zip", "w", zipfile.ZIP_DEFLATED) as z:
                z.writestr("Set/__MACOSX/A.st", "metadata")
                z.write(ROOT / "disks/diskA.st", "Set/" + name + ".st")
        cfg.write_text(f"rom={ROM}\nmachine=st\ndisk=side-a.zip\ndiskb=side-b.zip\n")
        rc, out = rc_of(["--from-cfg", cfg, "--server"], stdin="hello\nquit\n")
        check("Les deux lecteurs montent la disquette du ZIP malgré __MACOSX", rc == 0 and
              re.search(r"disk=.*side-a\.st diskb=.*side-b\.st(?: |$)", out) is not None,
              "la première image doit être la disquette, même si les métadonnées la précèdent.", out[-1000:])
        with zipfile.ZipFile(tmp / "empty.zip", "w") as z:
            z.writestr("README.TXT", "No floppy")
        rc, out = rc_of(["--from-cfg", cfg, "--disk", tmp / "empty.zip", "--frames", "0"])
        check("Un ZIP sans disquette est refusé", rc != 0 and "no floppy image" in out,
              "un média demandé doit être monté ou signalé en erreur.", out[-1000:])

        # --- Soupçons confirmés -----------------------------------------------------
        for extra in (["--machine", "mega-ste"], ["--mem", "3m"]):
            rc, out = rc_of([rom, "--frames", "2", *extra])
            check(f"{' '.join(extra)} est refusé (code 2)", rc == 2,
                  "une valeur inconnue tournait en STE / 512k, code 0.", out[-300:])
        rc, out = rc_of([rom, "--mono", "--fdc-seed", "7", "--server"], stdin="hello\nquit\n")
        check("hello annonce --mono et --fdc-seed", " mono=1 " in out and " fdcseed=7 " in out,
              "deux sessions différentes avaient le même hello.", out[-300:])
        rc, out = rc_of([rom, "--frames", "20", "--joy", "80", "--joy-script", "5", "..."])
        check("--joy tenu reprend à la fin d'un --joy-script", "held --joy restored" in out,
              "le port restait sur le dernier masque du script.", out[-300:])

        # --- D : outils Python -------------------------------------------------------
        check_determinism_runner()
        check_libretro_runner()
        tools = ROOT / "tools"
        a, b = tmp / "a.txt", tmp / "b.txt"
        a.write_text("FC0030: bra $fc004e\nFC004E: move.w #$2700,sr\nFC0052: cmpi.b\n")
        b.write_text("FC0030: bra $fc004e\n")
        td_rc = subprocess.run([sys.executable, str(tools / "trace_diff.py"), str(a), str(b),
                                "--neost-format", "neost", "--hatari-format", "neost"],
                               capture_output=True, text=True).returncode
        check("D trace_diff : une trace tronquée n'est pas « identique »", td_rc == 1,
              "le préfixe commun seul concluait « Identiques », code 0.")
        td_rc = subprocess.run([sys.executable, str(tools / "trace_diff.py"), str(a), str(a),
                                "--regs", "--neost-format", "neost", "--hatari-format", "neost"],
                               capture_output=True, text=True).returncode
        check("D trace_diff : --regs sans registre dans les traces échoue", td_rc == 1,
              "« registres inclus » s'affichait sans aucun registre comparé.")
        big = tmp / "big.ppm"
        big.write_bytes(b"P6\n500 300\n255\n" + bytes(500 * 300 * 3))
        ref = tmp / "ref.ppm"
        ref.write_bytes(b"P6\n416 276\n255\n" + bytes(416 * 276 * 3))
        cs_rc = subprocess.run([sys.executable, str(tools / "compare_screenshot.py"), str(big),
                                str(ref), "--crop", "buffer"], capture_output=True).returncode
        check("D compare_screenshot : une image de taille inattendue est refusée", cs_rc == 2,
              "elle était recadrée au centre et comparée (vert possible).")
        bright = tmp / "red15.ppm"
        bright.write_bytes(b"P6\n1 1\n15\n\x0f\x00\x00")
        rgb = tmp / "rgb.ppm"
        for red, expected in ((15, 1), (255, 0)):
            rgb.write_bytes(b"P6\r\n1 1\r\n255\r\n" + bytes([red, 0, 0]))
            cp = subprocess.run([sys.executable, str(tools / "compare_screenshot.py"),
                                 str(bright), str(rgb), "--crop", "full", "--max", "0"],
                                capture_output=True)
            check(f"PPM : rouge 15/15 comparé à {red}/255", cp.returncode == expected,
                  "l'intensité d'une composante dépend du maximum annoncé dans l'en-tête.")
        tc = subprocess.run([sys.executable, "-c",
                             "import title_cmd as t; a = t.parse(['o', 'd.st', '--mem', '3']); print(a.mem)"],
                            cwd=tools, capture_output=True, text=True)
        tc1 = subprocess.run([sys.executable, "-c",
                              "import title_cmd as t; from pathlib import Path; "
                              "a = t.parse(['o', 'd.st', '--mem', '1']); "
                              "print(t.neost_cmd.__module__, a.mem)"],
                             cwd=tools, capture_output=True, text=True)
        check("D title_cmd : --mem 3 refusé, --mem 1 = 1m des deux côtés",
              tc.returncode != 0 and tc1.stdout.split()[-1:] == ["1m"],
              "« --mem 3 » devenait 3m (512k) côté NeoST et 3 Mio côté Hatari.",
              tc.stdout + tc.stderr[-200:] + tc1.stdout)
        hs = subprocess.run([sys.executable, "-c",
                             "import subprocess, run_hatari_suite as s; "
                             "print(s.headless_failed('x', subprocess.CompletedProcess([], 1, '', 'boom')), "
                             "s.headless_failed('x', subprocess.CompletedProcess([], 0, '', '')))"],
                            cwd=tools, capture_output=True, text=True)
        check("D run_hatari_suite : un code ≠ 0 du headless fait échouer le cas",
              hs.stdout.strip().endswith("True False"),
              "le code de retour du headless était ignoré.", hs.stdout + hs.stderr[-200:])


def lot_2026_12_03() -> None:
    """Pannes silencieuses relevées le 2026-12-03. Chaque contrôle est ROUGE sur le binaire
    d'avant (NEOST_HEADLESS=ancien binaire) ou, pour les outils, sur le script d'avant."""
    rom = str(ROM)
    with tempfile.TemporaryDirectory() as td:
        tmp = Path(td)
        # Cartouche diagnostic : ton A, enveloppe 10, attente DBRA de plusieurs
        # trames, même écriture R13, boucle. Comparer les valeurs seules perd la relance.
        words = [0xfa52, 0x235f, 0x46fc, 0x2700]
        for reg, value in [(0, 250), (7, 62), (8, 16), (11, 100), (13, 10)]:
            words.extend([0x11fc, reg, 0x8800, 0x11fc, value, 0x8802])
        words.extend([0x303c, 50000, 0x51c8, 0xfffe, 0x11fc, 10, 0x8802, 0x60fe])
        cart, ym = tmp / "psg.cart", tmp / "psg.ym"
        cart.write_bytes(struct.pack(f">{len(words)}H", *words))
        rc, out = rc_of([rom, "--no-disk", "--cart", cart, "--frames", "10",
                         "--sound-dump", tmp / "psg.wav", "--ym-dump", ym])
        data = ym.read_bytes() if ym.exists() else b""
        body = data[34:-4].split(b"\0", 3)[-1]
        shapes = body[13::16]
        check("--ym-dump YM6 et réarmement R13", rc == 0 and data[:12] == b"YM6!LeOnArD!"
              and struct.unpack_from(">IIHIHIH", data, 12)[:3] == (10, 0, 0)
              and data.endswith(b"End!") and len(body) == 160 and body[0::16] == bytes([250])*10
              and shapes[0] == 10 and shapes.count(10) == 2 and shapes.count(255) == 8
              and not any(body[14::16] + body[15::16]),
              "Deux écritures identiques de R13 doivent produire deux relances.", out[-300:])
        # --server : sorties que seule la boucle --frames écrit.
        for opt in ("--scc-dump", "--unknowns", "--ym-dump"):
            rc, out = rc_of([rom, opt, tmp / "x", "--server"], stdin="quit\n")
            check(f"12-03 --server refuse {opt}", rc == 2 and opt in out,
                  "l'option était ignorée en silence : aucun fichier, code 0.", out[-300:])
        # Bancs d'état : entrées datées et sorties de fin de run jamais appliquées.
        for test in ("--save-state-test", "--rewind-test"):
            for extra in (["--screenshot", tmp / "q.ppm"], ["--sound-dump", tmp / "q.wav"],
                          ["--ym-dump", tmp / "q.ym"],
                          ["--save-state", tmp / "q.state"], ["--dump-at", "1", "0", "4", tmp / "q.bin"],
                          ["--keys-at", "2", "a"], ["--unknowns", tmp / "q.txt"]):
                rc, out = rc_of([rom, "--frames", "5", test, *extra])
                check(f"12-03 {test} refuse {extra[0]}", rc == 2 and extra[0] in out,
                      "le banc sortait en 0 sans appliquer l'option.", out[-300:])
        rc, out = rc_of([rom, "--frames", "2", "--unknowns", tmp / "absent" / "u.txt"])
        check("12-03 --unknowns non écrit → code 1", rc == 1, "l'échec d'écriture rendait 0.", out[-300:])
        # Un caractère sans touche ST était sauté, la recette tournait sans la frappe.
        for extra in (["--keys", "a-b"], ["--keys-at", "2", "/"], ["--key-down", "2", ":"], ["--key-up", "2", ""]):
            rc, out = rc_of([rom, "--frames", "3", *extra])
            check(f"12-03 {extra[0]} refuse un caractère sans touche", rc == 2 and extra[0] in out,
                  "la frappe demandée n'avait pas lieu, code 0.", out[-300:])
        rc, out = rc_of([rom, "--frames", "3", "--ethernec", "--dongle", "cubase3"])
        check("12-03 --dongle refusé par le port cartouche → code 1", rc == 1 and "--dongle refused" in out,
              "le matériel demandé manquait, code 0.", out[-300:])
        gem = tmp / "C"
        gem.mkdir()
        rc, out = rc_of([rom, "--frames", "3", "--gemdos", gem, "--ethernec"])
        check("12-03 --ethernec refusé par le port cartouche → code 1", rc == 1 and "--ethernec refused" in out,
              "le matériel demandé manquait, code 0.", out[-300:])
        # Anneau MIDI : même grammaire que la page MIDI ; un anneau non ouvert fait échouer.
        rc, out = rc_of([rom, "--frames", "3", "--midi-net", "nohost"])
        if "no network backend" not in out:
            check("12-03 --midi-net illisible → code 2", rc == 2, "le run partait sans anneau, code 0.", out[-300:])
            import socket
            with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as busy:
                busy.bind(("0.0.0.0", 0))
                rc, out = rc_of([rom, "--frames", "3", "--midi-net",
                                 f"127.0.0.1:9:{busy.getsockname()[1]}"])
            check("12-03 --midi-net, port occupé → code 1", rc == 1, "le run partait sans anneau, code 0.", out[-300:])
            # Les trames qui suivent --keys collectent encore l'anneau : le test envoie un
            # datagramme étranger (compté « malformed ») après le début de la séquence.
            with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
                probe.bind(("127.0.0.1", 0))
                port = probe.getsockname()[1]
            proc = subprocess.Popen([str(HEADLESS), rom, "--no-disk", "--frames", "1", "--keys",
                                     "a" * 400, "--midi-net", f"127.0.0.1:9:{port}"], cwd=ROOT,
                                    stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
            with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as tx:
                import time
                while proc.poll() is None:
                    try:
                        tx.sendto(b"not a ring datagram", ("127.0.0.1", port))
                    except OSError:
                        pass
                    time.sleep(0.02)
            err = proc.stderr.read()
            check("12-03 --keys : l'anneau MIDI reste servi", proc.returncode == 0 and
                  "not ring format v1" in err,
                  "les trames d'après --keys ne collectaient plus rien du réseau.", err[-300:])

        # Outils : ROM ou binaire absents (versionnés, bâtis) = casse, jamais 0 ni 77.
        tree = tmp / "tree"
        for d in ("tools", "build", "roms", "disks"):
            (tree / d).mkdir(parents=True)
        import shutil
        for tool in ("check_frame_grid.py", "run_wsdetect.py", "run_closure_intro_guard.py"):
            shutil.copy(ROOT / "tools" / tool, tree / "tools" / tool)
            cp = subprocess.run([sys.executable, str(tree / "tools" / tool)], capture_output=True, text=True)
            check(f"12-03 {tool} sans binaire ni ROM → code 2", cp.returncode == 2,
                  "un contrôle qui n'a rien exécuté rendait 0 ou 77.", cp.stdout + cp.stderr)
        if os.name != "nt":
            stub = tree / "build" / "neost-headless"
            stub.write_text("#!/bin/sh\necho 'warm reset at frame' >&2\n")
            stub.chmod(0o755)
            (tree / "roms" / "etos192us.img").touch()
            (tree / "disks" / "diskA.st").touch()
            cp = subprocess.run([sys.executable, str(tree / "tools" / "check_frame_grid.py")],
                                capture_output=True, text=True)
            check("12-03 check_frame_grid sans trame relevée échoue", cp.returncode == 1,
                  "« OK : 0 trames » : le contrôle ne vérifiait rien.", cp.stdout + cp.stderr)


def lot_2026_12_04_debug() -> None:
    """Outils d'observation du TT et du Falcon (lot debug, 2026-12-04) : --inspect-at,
    --translate, --dsp-break et le rapport de --break sur 68030. EmuTOS 512 Ko, libre."""
    rom512 = ROOT / "roms" / "etos512us.img"
    if not rom512.exists():
        print("  --   lot debug sauté : roms/etos512us.img absente")
        return
    rom = str(rom512)
    # Vues du TT : PMMU, FPU, second MFP, SCU, NVRAM ; une adresse de TT-RAM traduite.
    rc, out = rc_of([rom, "--machine", "tt", "--frames", "60", "--inspect-at", "59", "all",
                     "--translate", "1000000"])
    want = ("=== cpu", "VBR=", "CACR=", "=== mmu", "TC=", "TT0=", "Translate $01000000:", "=== fpu",
            "MC68882", "=== mfp2", "=== scu", "=== scc", "=== scsi", "TT DMAC", "=== rtc", "checksum")
    check("12-04 --inspect-at all (TT)", rc == 0 and all(w in out for w in want),
          "une vue du TT manque ou le run échoue : " + ", ".join(w for w in want if w not in out), out[-300:])
    # Vues du Falcon : DSP, VIDEL, Crossbar, IDE, NVRAM (mode vidéo décodé).
    rc, out = rc_of([rom, "--machine", "falcon", "--frames", "60", "--inspect-at", "59",
                     "dsp,videl,crossbar,ide,rtc"])
    want = ("=== dsp", "Host (68030 side)", "SSI:", "=== videl", "VMD=", "Timing:", "=== crossbar",
            "DAC", "=== ide", "Unit 0", "=== rtc", "Boot video mode")
    check("12-04 --inspect-at (Falcon)", rc == 0 and all(w in out for w in want),
          "une vue du Falcon manque : " + ", ".join(w for w in want if w not in out), out[-300:])
    # Une vue absente du modèle, une trame jamais atteinte : code non nul, pas de silence.
    rc, out = rc_of([str(ROM), "--frames", "5", "--inspect-at", "2", "dsp"])
    check("12-04 --inspect-at dsp sur ST → code 1", rc == 1 and "no 'dsp' view" in out,
          "une vue demandée et absente passait en silence.", out[-300:])
    rc, out = rc_of([str(ROM), "--frames", "5", "--inspect-at", "50", "cpu"])
    check("12-04 --inspect-at trame jamais atteinte → code 1", rc == 1 and "never reached" in out,
          "aucune vue écrite, code 0.", out[-300:])
    # Sans effet de bord : l'empreinte de l'état est la même avec et sans inspection.
    # --translate fait parcourir les tables de la PMMU (EmuTOS l'active) : l'ATC et ses bits
    # d'historique sont dans l'état. Sans lui, une traduction qui touchait l'ATC passait
    # (relecture du 2026-12-04, par mutation de Cpu68k::translate).
    base = [rom, "--machine", "falcon", "--frames", "40", "--state-hash-every", "10"]
    _, plain = rc_of(base)
    _, seen = rc_of(base + ["--inspect-at", "15", "all", "--inspect-at", "25", "all",
                            "--translate", "123456", "--translate", "50000000"])
    hashes = lambda t: [l for l in t.splitlines() if "hash" in l.lower() and "frame" in l.lower()]
    check("12-04 --inspect-at ne touche pas l'état", hashes(plain) and hashes(plain) == hashes(seen),
          "une vue a modifié la machine (lecture avec effet de bord).", "\n".join(hashes(seen))[-300:])
    # Point d'arrêt du DSP : le DSP s'arrête AVANT P:$51 (boucle de repos d'EmuTOS), le
    # rapport donne les deux processeurs ; refusé sans DSP.
    rc, out = rc_of([rom, "--machine", "falcon", "--frames", "300", "--dsp-break", "51"])
    check("12-04 --dsp-break (Falcon)", rc == 0 and "DSP BREAK P:0051" in out and "> P:0051" in out
          and "68030:" in out, "le point d'arrêt du DSP n'a pas arrêté la machine.", out[-300:])
    rc, out = rc_of([str(ROM), "--frames", "3", "--dsp-break", "51"])
    check("12-04 --dsp-break sans DSP → code 2", rc == 2 and "no DSP56001" in out,
          "le point d'arrêt était accepté sur une machine sans DSP.", out[-300:])
    # --break sur 68030 : le rapport porte les registres de contrôle et la PMMU.
    rc, out = rc_of([rom, "--machine", "tt", "--frames", "60", "--inspect-at", "59", "cpu"])
    m = re.search(r"^PC=([0-9A-F]{8})", out, re.M)
    if m:
        rc, out = rc_of([rom, "--machine", "tt", "--frames", "120", "--break", m.group(1)])
        check("12-04 --break sur TT : registres du 68030", "BREAK" in out and "VBR=" in out and "TC=" in out
              and "FPCR=" in out, "le rapport d'arrêt ne montrait que D0-A7 sur un 68030.", out[-300:])
    else:
        check("12-04 --break sur TT : PC relevé", False, "la vue cpu ne donne pas de PC.", out[-300:])


def lot_2026_12_04() -> None:
    """--desk-mode (bureau de TOS 4 en mode Falcon, Cycedelic Knockout) : option refusée hors
    Falcon ou mal formée, et mot posé dans la NVRAM (EmuTOS le prend tel quel au démarrage)."""
    rom = str(ROM)
    rc, out = rc_of([rom, "--frames", "2", "--desk-mode", "0022"])
    check("12-04 --desk-mode hors Falcon → code 2", rc == 2 and "--desk-mode" in out,
          "le mot du bureau ne s'applique qu'au Falcon ; ailleurs l'option partait en silence.", out[-300:])
    rc, out = rc_of([rom, "--machine", "falcon", "--frames", "2", "--desk-mode", "22g"])
    check("12-04 --desk-mode illisible → code 2", rc == 2 and "--desk-mode" in out,
          "un mot hexadécimal mal formé doit être refusé.", out[-300:])
    rom512 = ROOT / "roms" / "etos512us.img"
    if rom512.exists():
        def hz(extra):
            rc, out = rc_of([rom512, "--machine", "falcon", "--mem", "4m", "--monitor", "rgb", "--no-disk",
                             "--frames", "300", *extra])
            m = re.findall(r"video: \d+x\d+ @ (\d+) Hz", out)
            return (rc, m[-1] if m else None, out)
        rc0, hz0, _ = hz([])
        rc1, hz1, out = hz(["--desk-mode", "0022"])
        check("12-04 --desk-mode pose le mot de la NVRAM (EmuTOS, RGB : 60 → 50 Hz)",
              rc0 == 0 and rc1 == 0 and hz0 == "60" and hz1 == "50",
              "le mot $0022 (bit PAL) doit atteindre la NVRAM que lit EmuTOS au démarrage.",
              f"sans : {hz0} Hz, avec : {hz1} Hz ; {out[-200:]}")


def check_output_errors():
    with tempfile.TemporaryDirectory() as work:
        tmp = Path(work)
        cli = [ROM, "--no-disk"]
        rc, out = rc_of([*cli, "--frames", "2", "--shot-every", "1", tmp / "empty-",
                         "--shot-from", "3"])
        check("Capture périodique hors plage : échec explicite",
              rc == 1 and "no capture frame reached" in out and not list(tmp.glob("empty-*")),
              "une demande de captures qui ne produit aucun fichier doit échouer.", out)

        # Point d'arrêt dérivé de la ROM utilisée par le test.
        trace = tmp / "boot.trace"
        rc, out = rc_of([*cli, "--frames", "1", "--trace", trace])
        target = trace.read_text().split(":", 1)[0].strip() if rc == 0 and trace.is_file() else ""
        check("Trace de démarrage pour le point d'arrêt", bool(re.fullmatch(r"[0-9A-Fa-f]+", target)),
              "une trame de boot doit fournir une première instruction.", out)
        if re.fullmatch(r"[0-9A-Fa-f]+", target):
            disk = ROOT / "disks" / "diskA.st"
            args = [*cli, "--frames", "3", "--disk-at", "2", disk]
            rc, out = rc_of([*args, "--break", target])
            check("Point d'arrêt : échange de disquette manqué signalé",
                  rc == 0 and "BREAK" in out and "--disk-at at frame 2 is never applied" in out,
                  "la borne réelle est la trame d'arrêt, même avec --frames 3.", out)
            rc, out = rc_of(args)
            check("Échange atteint : montage sans avertissement",
                  rc == 0 and "diskA.st" in out and "is never applied" not in out,
                  "la même injection doit être exécutée si le run va jusqu'au bout.", out)

        if os.name == "posix":
            # La limite Windows des chemins dépend de la configuration de l'hôte.
            folder = tmp / ("a" * 170) / ("b" * 170)
            folder.mkdir(parents=True)
            prefix = folder / ("p" * 180)
            shots = [Path(f"{prefix}{frame:05d}.ppm") for frame in (1, 2)]
            rc, out = rc_of([*cli, "--frames", "2", "--shot-every", "1", prefix])
            check("Capture périodique : deux chemins complets au-delà de 512 octets",
                  rc == 0 and set(folder.iterdir()) == set(shots),
                  "la longueur du chemin ne doit pas faire disparaître le numéro de trame.", out)

            output = tmp / "probes.txt"
            with output.open("wb") as stream:
                proc = subprocess.run(
                    [str(HEADLESS), str(ROM), "--no-disk", "--frames", "3", "--probe-every", "1"],
                    cwd=ROOT, stdout=stream, stderr=subprocess.PIPE, text=True, timeout=15,
                    preexec_fn=file_size_limit(40))
            check("Sondes : sortie tronquée signalée et code 1",
                  output.stat().st_size == 40 and proc.returncode == 1
                  and "FAILED to write stdout" in proc.stderr,
                  "un échec d'écriture sur stdout doit faire échouer le run.", proc.stderr)


def check_server_hardware_identity():
    rom = ROOT / "roms" / "etos512us.img"
    for label, machine, options, expected in (
        ("TT 68882", "tt", [], "cpu=68030 fpu=1 fpu_model=68882 fast_ram_mib=0"),
        ("TT 68881 et 4 Mio", "tt", ["--tt-ram", "4m", "--fpu", "68881"],
         "cpu=68030 fpu=1 fpu_model=68881 fast_ram_mib=4"),
        ("Falcon 68030", "falcon", [], "cpu=68030 fpu=0 fpu_model=- fast_ram_mib=0"),
        ("Falcon 68040", "falcon", ["--falcon-cpu", "68040"],
         "cpu=68040 fpu=1 fpu_model=68040 cpu_mhz=16 fast_ram_mib=0"),
        ("Falcon 68LC040", "falcon",
         ["--falcon-cpu", "68lc040", "--falcon-cpu-mhz", "32", "--tt-ram", "4m"],
         "cpu=68LC040 fpu=0 fpu_model=- cpu_mhz=32 fast_ram_mib=4"),
    ):
        rc, out = rc_of([rom, "--machine", machine, "--no-disk", *options, "--server"],
                        stdin="hello\nquit\n")
        hello = next((line for line in out.splitlines() if line.startswith("ok neost=")), "")
        check("hello : " + label, rc == 0 and set(expected.split()) <= set(hello.split()),
              "la réponse doit identifier la configuration effective.", hello or out)


def check_state_file_writes():
    with tempfile.TemporaryDirectory() as work:
        tmp = Path(work)
        cli = [ROM, "--no-disk", "--frames", "2"]
        state = tmp / "backup.state"
        rc, out = rc_of([*cli, "--save-state", state])
        check("État témoin créé", rc == 0 and state.is_file(),
              "les essais ont besoin d'un état NeoST valide.", out)
        if rc != 0 or not state.is_file():
            return

        sibling = tmp / "backup.state.tmp"
        sibling.write_bytes(b"fichier voisin")
        rc, out = rc_of([*cli, "--save-state", state])
        check("Sauvegarde : le fichier voisin .tmp reste intact",
              rc == 0 and sibling.is_file() and sibling.read_bytes() == b"fichier voisin",
              "une sauvegarde ne doit pas emprunter un nom déjà occupé.", out)
        original = state.read_bytes()

        if os.name == "posix":
            commands = f"run 3\nsave 0\nexport 0 {state}\nload 0\nquit\n"
            proc = subprocess.run(
                [str(HEADLESS), str(ROM), "--no-disk", "--server"], cwd=ROOT, input=commands,
                capture_output=True, text=True, timeout=15, preexec_fn=file_size_limit(4096))
            responses = proc.stdout.splitlines()
            check("Export interrompu : ancien fichier et emplacement préservés",
                  proc.returncode == 0 and len(responses) == 5 and responses[2].startswith("err ")
                  and responses[3] == responses[0] and state.read_bytes() == original,
                  "un export signalé en erreur doit laisser l'ancien état lisible.",
                  proc.stdout + proc.stderr)
            # L'ancien binaire tronque le fichier : rétablir le témoin pour les autres cas.
            if state.read_bytes() != original:
                state.write_bytes(original)

        subdir = tmp / "subdir"
        subdir.mkdir()
        alias = subdir / ".." / state.name
        rc, out = rc_of([*cli, "--load-state", state, "--trace", alias])
        check("Trace et état d'entrée en conflit : refus avant toute écriture",
              rc == 2 and "--trace conflicts with --load-state" in out
              and state.read_bytes() == original,
              "l'ouverture de la trace ne doit pas tronquer l'état à charger.", out)
        if state.read_bytes() != original:
            state.write_bytes(original)
        rc, out = rc_of([*cli, "--save-state", state, "--screenshot", alias])
        check("Capture et état de sortie en conflit : refus avant toute écriture",
              rc == 2 and "--screenshot conflicts with --save-state" in out
              and state.read_bytes() == original,
              "une capture ne doit pas remplacer l'état annoncé comme sauvegardé.", out)
        if state.read_bytes() != original:
            state.write_bytes(original)

        periodic_state = tmp / "periodic-00001.ppm"
        periodic_state.write_bytes(original)
        rc, out = rc_of([*cli, "--load-state", periodic_state,
                         "--shot-every", "1", tmp / "periodic-"])
        check("Capture périodique : une destination calculée protège l'état chargé",
              rc == 1 and "--shot-every conflicts with --load-state" in out
              and periodic_state.read_bytes() == original and (tmp / "periodic-00002.ppm").is_file(),
              "la protection doit aussi s'appliquer aux noms qui dépendent de la trame.", out)

        rc, out = rc_of([*cli, "--load-state", state, "--save-state", alias])
        check("Reprise et sauvegarde au même endroit autorisées",
              rc == 0 and "state restored" in out and "state saved" in out
              and state.read_bytes() != original,
              "la mise à jour en place reste valide après la lecture de l'état.", out)


def check_media_destinations():
    with tempfile.TemporaryDirectory() as work:
        tmp = Path(work)
        cli = [ROM, "--no-disk", "--disk-ro"]
        disk = tmp / "probe.st"
        image = (ROOT / "disks" / "diskA.st").read_bytes()
        disk.write_bytes(image)
        alias_dir = tmp / "alias"
        alias_dir.mkdir()
        alias = alias_dir / ".." / disk.name
        hdd = tmp / "harddisk.img"
        hdd_bytes = bytes(128 * 512)
        hdd.write_bytes(hdd_bytes)
        rom = tmp / "tos.img"
        rom_bytes = ROM.read_bytes()
        rom.write_bytes(rom_bytes)
        for label, args, file, original, conflict in (
            ("Disquette au boot", [*cli, "--disk", disk, "--frames", "1", "--screenshot", alias],
             disk, image, "--screenshot conflicts with --disk"),
            ("Disquette datée", [*cli, "--disk-at", "2", disk, "--frames", "3", "--trace", alias],
             disk, image, "--trace conflicts with --disk-at"),
            ("Image ACSI", [*cli, "--acsi", hdd, "--frames", "1", "--screenshot", hdd],
             hdd, hdd_bytes, "--screenshot conflicts with --acsi"),
            ("ROM", [rom, "--no-disk", "--frames", "1", "--trace", rom],
             rom, rom_bytes, "--trace conflicts with TOS ROM"),
        ):
            rc, out = rc_of(args)
            check(f"{label} : sortie en conflit refusée avant écriture",
                  rc == 2 and conflict in out and file.read_bytes() == original,
                  "une sortie headless doit préserver le média qu'elle recouvre.", out)
            if file.read_bytes() != original:
                file.write_bytes(original)

        periodic = tmp / "periodic-00001.ppm"
        periodic.write_bytes(image)
        rc, out = rc_of([*cli, "--disk-at", "0", periodic, "--frames", "2",
                         "--shot-every", "1", tmp / "periodic-"])
        check("Capture périodique : une disquette insérée reste intacte",
              rc == 1 and "--shot-every conflicts with mounted floppy A" in out
              and periodic.read_bytes() == image and (tmp / "periodic-00002.ppm").is_file(),
              "les chemins calculés par trame doivent aussi respecter les médias montés.", out)

        shot = tmp / "screen.ppm"
        state = tmp / "control.state"
        commands = f"insert B {disk}\nsave 0\nshot {alias}\nexport 0 {disk}\nshot {shot}\nexport 0 {state}\nquit\n"
        rc, out = rc_of([*cli, "--server"], stdin=commands)
        check("Serveur : captures et exports protégés sur une disquette insérée à chaud",
              rc == 0 and "err shot: destination conflicts with mounted floppy B" in out
              and "err export: destination conflicts with mounted floppy B" in out
              and disk.read_bytes() == image and shot.is_file() and state.is_file(),
              "les refus laissent la disquette et la session utilisables.", out)

        archive = tmp / "floppy.zip"
        with zipfile.ZipFile(archive, "w") as z:
            z.writestr("disk.st", image)
        archive_bytes = archive.read_bytes()
        cfg = tmp / "neost.cfg"
        cfg.write_text("machine=st\n")
        archive_cli = [*cli, "--from-cfg", cfg, "--server"]
        rc, out = rc_of(archive_cli, stdin=f"insert A {archive}\nhello\nquit\n")
        match = re.search(r"^ok drive=A path=(.+)$", out, re.M)
        if rc != 0 or match is None:
            check("Disquette extraite de l'archive", False, "l'archive témoin doit se monter.", out)
            return
        extracted = Path(match.group(1))
        rc, out = rc_of([*cli, "--from-cfg", cfg, "--disk", archive,
                         "--frames", "1", "--screenshot", extracted])
        check("CLI : une image déjà extraite et destinée au montage reste intacte",
              rc == 2 and "--screenshot conflicts with cached floppy image" in out
              and extracted.read_bytes() == image,
              "le fichier d'écriture du cache est distinct du ZIP fourni.", out)
        if extracted.read_bytes() != image:
            extracted.write_bytes(image)
        commands = f"insert A {archive}\nshot {archive}\nshot {extracted}\nquit\n"
        rc, out = rc_of(archive_cli, stdin=commands)
        check("Serveur : source ZIP et image extraite toutes deux protégées",
              rc == 0 and out.count("err shot: destination conflicts with mounted floppy A") == 2
              and archive.read_bytes() == archive_bytes and extracted.read_bytes() == image,
              "les deux fichiers sont utilisés par le montage et doivent être préservés.", out)


def check_floppy_companion_destinations():
    with tempfile.TemporaryDirectory() as work:
        tmp = Path(work)
        cli = [ROM, "--no-disk", "--disk-ro"]
        disk = tmp / "protected.img"  # STX détectée par son contenu.
        stx = (struct.pack("<4sHH2xBB4x", b"RSY\0", 3, 1, 1, 2)
               + struct.pack("<IIHHHBB", 16 + 512, 0, 1, 0, 6250 * 8, 0, 0)
               + b"\x11" * 512)
        disk.write_bytes(stx)
        companion = tmp / "protected.img.wd1772"
        overlay = struct.pack(">6sBBII", b"WD1772", 1, 0, 1, 0)
        overlay += struct.pack(">4sIBBHBBBBHH", b"SECT", 16 + 512, 0, 0, (60 + 12 + 4) * 8,
                               0, 0, 1, 2, 0, 512) + b"\x77" * 512
        companion.write_bytes(overlay)

        rc, out = rc_of([*cli, "--disk-at", "15", disk,
                         "--frames", "1", "--trace", companion])
        check("Trace : compagnon d'une disquette datée préservé avant le boot",
              rc == 2 and "--trace conflicts with floppy companion" in out
              and companion.read_bytes() == overlay,
              "une trace ne doit pas écraser les secteurs sauvegardés.", out)
        if companion.read_bytes() != overlay:
            companion.write_bytes(overlay)

        rc, out = rc_of([*cli, "--server"],
                        stdin=f"insert B {disk}\nsave 0\nshot {companion}\n"
                              f"export 0 {companion}\nshot {tmp / 'screen.ppm'}\nquit\n")
        check("Serveur : compagnon d'une disquette insérée à chaud préservé",
              rc == 0 and " (1 sector(s), 0 track(s))" in out
              and "err shot: destination conflicts with floppy B companion" in out
              and "err export: destination conflicts with floppy B companion" in out
              and companion.read_bytes() == overlay and (tmp / "screen.ppm").is_file(),
              "les deux sorties doivent épargner le compagnon et laisser la session utilisable.", out)

        archive = tmp / "protected.zip"
        with zipfile.ZipFile(archive, "w") as z:
            z.writestr("disk.stx", stx)
        cfg = tmp / "neost.cfg"
        cfg.write_text("machine=st\n")
        archive_cli = [*cli, "--from-cfg", cfg]
        rc, out = rc_of([*archive_cli, "--server"], stdin=f"insert A {archive}\nquit\n")
        match = re.search(r"^ok drive=A path=(.+)$", out, re.M)
        if rc != 0 or match is None:
            check("Disquette STX extraite de l'archive", False, "l'archive témoin doit se monter.", out)
            return
        cached_companion = Path(match.group(1)).with_suffix(".wd1772")
        cached_companion.write_bytes(overlay)
        rc, out = rc_of([*archive_cli, "--disk", archive,
                         "--frames", "1", "--screenshot", cached_companion])
        check("Capture : compagnon d'une image STX extraite de l'archive préservé",
              rc == 2 and "--screenshot conflicts with floppy companion" in out
              and cached_companion.read_bytes() == overlay,
              "les secteurs sauvegardés dans le cache doivent rester intacts.", out)


def check_debugger_completion():
    with tempfile.TemporaryDirectory() as work:
        tmp = Path(work)
        cli = [ROM, "--no-disk"]
        trace = tmp / "boot.trace"
        rc, out = rc_of([*cli, "--frames", "1", "--trace", trace])
        pcs = re.findall(r"^([0-9A-Fa-f]+):", trace.read_text(), re.M) if trace.is_file() else []
        check("Trace témoin du débogueur", rc == 0 and len(pcs) >= 6,
              "les premières instructions donnent des points d'arrêt reproductibles.", out)
        if rc != 0 or len(pcs) < 6:
            return
        start, target = pcs[0], pcs[5]
        target_value = int(target, 16)
        reached = f"PC=${target_value:06X} reached at frame 0"
        rc, out = rc_of([*cli, "--frames", "1", "--until-pc", "7FFFFE"])
        check("--until-pc : cible manquée à la limite du run",
              rc == 1 and "--until-pc target $7FFFFE not reached (1 frames run)" in out,
              "la limite de trames ne vaut pas un arrêt sur le PC demandé.", out)
        rc, out = rc_of([*cli, "--frames", "3", "--until-pc", target, "--break", start])
        check("--until-pc : arrêt sur un autre PC",
              rc == 1 and "BREAK" in out and f"target ${target_value:06X} not reached" in out,
              "un autre point d'arrêt doit être signalé avec la cible manquée.", out)
        alias = f"{0xFF000000 | target_value:08X}"
        rc, out = rc_of([*cli, "--frames", "2", "--until-pc", alias])
        check("--until-pc : adresse repliée comme le point d'arrêt du 68000",
              rc == 0 and reached in out and "BREAK" not in out,
              "le rapport doit comparer les adresses après le même masque que le CPU.", out)
        rc, out = rc_of([*cli, "--frames", "2", "--until-pc", alias, "--break", target])
        check("Point d'arrêt partagé : atteinte et registres annoncés",
              rc == 0 and reached in out and "BREAK" in out,
              "un arrêt explicite à la même adresse conserve son relevé.", out)

        rc, out = rc_of([*cli, "--frames", "0", "--until-pc", target, "--keys", "ab",
                         "--probe-every", "1"])
        check("--keys : arrêt au PC pendant la première trame ajoutée",
              rc == 0 and reached in out and "probe frame=1" in out
              and "probe frame=2" not in out and "keys injected" not in out,
              "les trames qui suivent l'arrêt ne doivent être ni jouées ni annoncées.", out)
        rc, out = rc_of([*cli, "--frames", "0", "--break", target, "--walk-mouse", "--probe-every", "1"])
        check("--walk-mouse : arrêt pendant la première trame ajoutée",
              rc == 0 and "BREAK" in out and "probe frame=1" in out
              and "probe frame=2" not in out and "sequence: click-drag" not in out,
              "la séquence souris doit s'interrompre sur le point d'arrêt.", out)

        previous = b"ancienne trace\n"
        trace.write_bytes(previous)
        rc, out = rc_of([*cli, "--frames", "4", "--break", start, "--trace-from", "2", "--trace", trace])
        check("Trace différée : arrêt anticipé sans troncature de l'ancien fichier",
              rc == 1 and "frame 2 never reached (1 frames run)" in out
              and trace.read_bytes() == previous,
              "une fenêtre manquée ne doit pas ouvrir la destination.", out)
        rc, out = rc_of([*cli, "--frames", "0", "--trace-from", "0", "--trace", trace])
        check("Trace différée : aucune trame et ancienne trace intacte",
              rc == 1 and "frame 0 never reached (0 frames run)" in out
              and trace.read_bytes() == previous,
              "la fenêtre à la trame zéro exige tout de même une trame jouée.", out)
        rc, out = rc_of([*cli, "--frames", "0", "--keys", "ab",
                         "--trace-from", "2", "--trace", trace])
        check("Trace différée : ouverture pendant les trames de --keys",
              rc == 0 and trace.is_file() and trace.stat().st_size > len(previous),
              "la fenêtre de trace doit suivre le même compteur que les captures.", out)
        rc, out = rc_of([*cli, "--frames", "1", "--trace-from", "0"])
        check("--trace-from sans destination : code 2",
              rc == 2 and "--trace-from requires --trace" in out,
              "une fenêtre sans sortie de trace doit être signalée.", out)


def check_cli_edge_cases():
    cli = [ROM, "--no-disk", "--frames", "4"]

    rc, out = rc_of([*cli, "--reset-at", "1", "--reset-at", "3"])
    check("Deux resets datés dans le même run", rc == 0 and
          re.findall(r"warm reset at frame (\d+)", out) == ["1", "3"],
          "aucun reset ne doit écraser le précédent.", out)

    with tempfile.TemporaryDirectory() as work:
        first, second = Path(work) / "first.bin", Path(work) / "second.bin"
        rc, out = rc_of([*cli, "--dump-at", "1", "0", "4", first, "--dump-at", "3", "4", "8", second])
        check("Deux dumps mémoire dans le même run", rc == 0 and
              first.is_file() and first.stat().st_size == 4 and second.is_file() and second.stat().st_size == 8
              and "RAM dump frame 1" in out and "RAM dump frame 3" in out,
              "les deux fichiers demandés doivent être produits.", out)

    for name, options, diagnostic in (
        ("Scancode sans valeur", ["--scancode-at", "0", ""], "--scancode-at expects hex scancodes"),
        ("Scancode avec virgule finale", ["--scancode-at", "0", "39,"], "--scancode-at expects hex scancodes"),
        ("Script souris vide", ["--mouse-at", "0", ""], "--mouse-at"),
        ("Début de capture sans captures périodiques", ["--shot-from", "0"], "--shot-from requires"),
        ("Pas d'instructions sans banc d'état", ["--state-test-steps", "1"], "--save-state-test"),
        ("Condition sans banc d'état", ["--state-test-when", "ide"], "--save-state-test"),
        ("Vue vide entre deux virgules", ["--inspect-at", "0", "cpu,,mfp"], "--inspect-at"),
        ("Trace et vues sur le même flux", ["--trace", "-", "--inspect-at", "0", "cpu"], "stdout"),
        ("Trace et empreintes sur le même flux", ["--trace", "-", "--state-hash-every", "1"], "stdout"),
    ):
        rc, out = rc_of([*cli, *options])
        check(name, rc == 2 and diagnostic in out, "l'invocation doit être refusée avant le boot.", out)

    falcon = [ROOT / "roms" / "etos512us.img", "--machine", "falcon", "--no-disk", "--frames", "0"]
    for mode in ("0022", "0x0022", "$0022"):
        rc, out = rc_of([*falcon, "--desk-mode", mode])
        check(f"Mode de bureau Falcon {mode}", rc == 0, "la notation hexadécimale doit être acceptée.", out)


def check_config_empty_drives():
    with tempfile.TemporaryDirectory() as work:
        root = Path(work)
        cfg = root / "machine.cfg"
        cfg.write_bytes(b"disk=\r\ndiskb=\r\n")
        cli = [ROM, "--frames", "0", "--disk", root / "absent-a.st", "--diskb", root / "absent-b.st"]
        rc, out = rc_of([*cli, "--from-cfg", cfg])
        check("cfg audit : lecteurs explicitement vides en tête de reprise",
              rc == 0 and "drive A: empty" in out and "absent-b.st" not in out,
              "une ligne vide doit éjecter le disque prévu avant la reprise de config.", out)
        cfg.write_text("machine=st\n")
        rc, out = rc_of([*cli, "--from-cfg", cfg])
        check("cfg audit : options médias absentes d’un profil partiel",
              rc != 0 and "absent-a.st" in out,
              "une configuration qui omet la disquette doit laisser la demande précédente intacte.", out)

        cfg.write_bytes(b"\xef\xbb\xbfide_cd_off=1\nide2_cd_off=1\nscsi_cd=\nscsi3=\n")
        cli = [ROOT / "roms" / "etos512us.img", "--machine", "falcon", "--frames", "0", "--no-disk",
               "--ide-cd", "0=" + str(root / "absent-master.iso"),
               "--ide-cd", "1=" + str(root / "absent-slave.iso"),
               "--scsi-cd", "6=" + str(root / "absent-scsi.iso"),
               "--scsi", "3:" + str(root / "absent-disk.img"), "--from-cfg", cfg]
        rc, out = rc_of(cli)
        check("cfg audit : le headless respecte aussi les débranchements du profil",
              rc == 0 and "absent-" not in out,
              "un lecteur explicitement absent doit remplacer l’ancien choix.", out)


def main() -> int:
    if not HEADLESS.exists():
        print(f"neost-headless absent ({HEADLESS}) — bâtir d'abord.")
        return 1
    print("Auto-tests du harnais headless (options de pilotage) :")

    check_input_scripts()
    check_cli_edge_cases()
    check_config_empty_drives()
    check_output_errors()
    check_server_hardware_identity()
    check_state_file_writes()
    check_media_destinations()
    check_floppy_companion_destinations()
    check_debugger_completion()
    lot_2026_12_04_debug()

    # --- OUTIL-1 : les options de pilotage sont RÉPÉTABLES --------------------
    # Le bug : scalaires, dernière occurrence gagnante, sans avertissement. Trois
    # faux « bloquants » en une seule passe de balayage.
    out = run(["--joy-at", "10", "0x80", "--joy-at", "30", "0x08"])
    n = out.count("joystick applied at frame")
    check("--joy-at est répétable", n == 2,
          "deux --joy-at doivent produire DEUX applications ; une seule = retour du "
          "scalaire « dernière occurrence gagnante » (OUTIL-1).",
          f"{n} ligne(s) « joystick applied »")

    # Le corollaire : c'est bien la PREMIÈRE qui a été jouée, pas seulement la dernière.
    check("--joy-at joue la PREMIÈRE occurrence",
          "frame 10: port1=$80" in out,
          "l'application de la trame 10 manque : les occurrences sont écrasées.",
          out)

    # --- Durée d'appui réglable (A4) -----------------------------------------
    # Le bug : 2 trames câblées en dur (~40 ms), incomparable au --cmd-fifo d'Hatari
    # (~600 ms). C'est ce qui a rendu FAUX un verdict « confirmé à l'oracle ».
    out = run(["--key-hold", "20", "--keys-at", "10", "a"], frames=60)
    check("--key-hold est accepté", "unknown option" not in out.lower(),
          "l'option de durée d'appui doit exister : sans elle, aucune A/B honnête "
          "contre l'oracle n'est possible.", out)

    # Le bug : --key-hold 0 (ou négatif) n'envoyait JAMAIS le relâchement (appui et
    # relâche sur la même phase, « else if ») — touches collées jusqu'à la fin.
    for bad in ("0", "-3"):
        out = run(["--key-hold", bad, "--keys-at", "10", "a"], frames=30)
        check(f"--key-hold {bad} est REFUSÉ", "--key-hold must be" in out,
              "une durée < 1 trame laissait la touche enfoncée tout le run.", out)

    # --- --dump-at sur une fenêtre MMIO qui faute ------------------------------
    # Le bug : bus.read8 hors instruction ; $FF8604 en octet faute → moira::BusError
    # lancée hors de execute() → std::terminate. Cpu68k::triggerBusError abandonne
    # désormais la faute hors de execute() ; --dump-at garde read8 (relit les puces).
    import tempfile
    with tempfile.TemporaryDirectory() as td:
        dump = Path(td) / "mmio.bin"
        cp = subprocess.run([str(HEADLESS), str(ROM), "--frames", "3", "--dump-at", "2",
                             "FF8600", "16", str(dump)],
                            cwd=ROOT, capture_output=True, text=True, timeout=180)
        check("--dump-at sur $FF8600 (FDC/DMA) ne fait pas planter",
              cp.returncode == 0 and dump.exists() and dump.stat().st_size == 16,
              "le dump d'une fenêtre MMIO qui faute en octet tuait le processus.",
              f"code {cp.returncode} {cp.stderr[-300:]}")

        # --- --from-cfg rejoue AUSSI les extensions du GUI --------------------
        # Le bug : ultrasatan=/sd2=/dongle=/ports lus par le lecteur partagé puis
        # JAMAIS recopiés — le « rejeu fidèle » tournait sur un autre matériel.
        cfg = Path(td) / "neost.cfg"
        cfg.write_text("rom=%s\nmachine=st\nultrasatan=1\ndongle=cubase2\n"
                       "joy1=leaderboard\nprinter=prosound\nrs232=bogus\n" % ROM)
        cp = subprocess.run([str(HEADLESS), "--from-cfg", str(cfg), "--frames", "2"],
                            cwd=ROOT, capture_output=True, text=True, timeout=180)
        out = cp.stdout + cp.stderr
        for what, needle in (("ultrasatan=", "UltraSatan on ACSI targets 0-1"),
                             ("dongle=", "cartridge key (cubase2)"),
                             ("joy1=", "joy1: Leader Board"),
                             ("printer=", "printer: Pro Sound"),
                             ("identifiant inconnu ignoré", "unknown rs232=bogus ignored")):
            check(f"--from-cfg rejoue {what}", needle in out,
                  "la clé de neost.cfg doit atteindre l'option headless homologue.", out)

    # --- Scancodes bruts (A4) : le pavé numérique redevient atteignable -------
    out = run(["--scancode-at", "10", "70,6d,6e"], frames=60)
    check("--scancode-at est accepté", "unknown option" not in out.lower(),
          "les scancodes bruts doivent exister : stScancode() ne mappe pas le pavé "
          "numérique, ce qui rendait les menus de compilation impilotables.", out)

    # --- A14 : --disk-ro, l'écriture invitée ne touche plus le fichier hôte ---
    # Le bug : deux images SUIVIES PAR GIT modifiées dans l'arbre par des runs
    # (Eliminator le 2026-08-25, disks/diskA.st par le test F du diagnostic le
    # 2026-08-27). L'option coupe le write-through vers le fichier ; les écritures
    # restent en RAM, donc la machine invitée ne voit AUCUNE différence.
    # ⚠ CE TEST-CI ne prouve que l'existence et l'annonce de l'option — le palier
    # `fast` n'a aucun programme invité qui écrive vraiment sur une disquette (les
    # *-selftest sortent AVANT la configuration du FDC, l'option ne les concerne
    # pas). La preuve DE BOUT EN BOUT vit dans tools/run_megaste_diag.py (palier
    # `full`) : son test F formate les deux disquettes, et le runner échoue si les
    # images sacrificielles ont bougé d'un octet.
    out = run(["--disk-ro"], frames=30)
    check("--disk-ro est accepté et ANNONCÉ", "--disk-ro:" in out,
          "l'option doit exister et dire ce qu'elle fait : un run archivé doit "
          "porter la trace de ce qui a été protégé (A14).", out)

    # --- Garde-fou anti-« aide silencieuse » ---------------------------------
    # Piège zsh déjà consigné en mémoire projet : une variable multi-mots non quotée
    # devient UN argument, et le headless affiche son aide au lieu d'émuler. Un test
    # qui ne verrait pas la différence validerait du vide.
    out = run([])
    check("un run nominal ÉMULE (il n'affiche pas son aide)",
          "usage:" not in out.lower() and "video:" in out.lower(),
          "un run sans option doit émuler et rapporter « video: … Hz » ; s'il affiche "
          "l'aide, tous les autres tests mesureraient du vide.", out)

    # --- Disquette A par défaut, --no-disk (2026-11-12) ------------------------
    # Le bug : du 2026-11-11 au 2026-11-12, sans --disk le lecteur A restait vide ;
    # EmuTOS attendait alors le délai de la disquette absente (bureau vers ~900 trames
    # au lieu de ~400) et tout boot sans --disk ralentissait (smoke des paquets rouge,
    # PGO des paquets Pi entraîné sans le chemin FDC). Décision d'auteur : montée d'office.
    # run() tourne depuis la racine du dépôt (cwd=ROOT), où la disquette existe.
    check("sans --disk, disks/diskA.st est montée d'office",
          "drive a: empty" not in out.lower(),
          "un run sans --disk doit monter la disquette par défaut : lecteur vide, "
          "EmuTOS met deux fois plus de trames à atteindre le bureau.", out)
    out = run(["--no-disk"], frames=30)
    check("--no-disk laisse le lecteur A vide, et le dit",
          "drive a: empty (--no-disk)" in out.lower(),
          "l'option doit exister pour les recettes qui veulent un lecteur vide.", out)

    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        # --- Un seul instant de fin de run, touches comprises (2026-11-11) ------
        # Le bug : --keys tournait APRÈS la boucle principale, donc après la sonde
        # finale, --save-state et --sound-dump ; seule la capture voyait les touches.
        # Preuve : --keys et l'injection datée équivalente (--keys-at à la trame
        # --frames, même cadence de 4 trames) doivent graver le MÊME état, octet
        # pour octet, et la même capture.
        a, b = tmp / "keys.state", tmp / "keysat.state"
        out_k = run(["--keys", "A", "--save-state", str(a), "--screenshot", str(tmp / "k.ppm")],
                    frames=60)
        out_a = run(["--keys-at", "60", "A", "--save-state", str(b),
                     "--screenshot", str(tmp / "a.ppm")], frames=60 + 4 + 60)
        same = (a.exists() and b.exists() and a.read_bytes() == b.read_bytes()
                and (tmp / "k.ppm").read_bytes() == (tmp / "a.ppm").read_bytes())
        check("--keys : save-state et capture décrivent le même instant",
              same, "l'état gravé avec --keys doit être celui de la fin du run, touches "
              "comprises — identique à --keys-at sur la même chronologie.",
              out_k[-300:] + out_a[-300:])

        # --- --shot-every numérote comme --screenshot (2026-11-11) --------------
        # Le bug : P<F>.ppm montrait l'écran après F+1 trames. On cherche une trame
        # où l'écran CHANGE, pour que l'égalité ne soit pas due à un écran figé.
        run(["--shot-every", "1", str(tmp / "p_")], frames=120)
        shots = {int(p.stem[2:]): p.read_bytes() for p in tmp.glob("p_*.ppm")}
        moving = [f for f in sorted(shots) if f - 1 in shots and shots[f] != shots[f - 1]]
        aligned = False
        if moving:
            f = moving[-1]
            run(["--screenshot", str(tmp / "one.ppm")], frames=f)
            aligned = (tmp / "one.ppm").read_bytes() == shots[f]
        check("--shot-every : P<F>.ppm est l'écran de --frames F --screenshot",
              aligned and 0 not in shots,
              "la capture périodique d'index F doit être celle de --frames F ; une trame "
              "d'écart fausse tout recalage contre Hatari.",
              f"index {sorted(shots)[:3]}…, trames mobiles {moving[-3:]}")
        check("--shot-every : la recherche a trouvé un écran qui bouge", bool(moving),
              "sans trame mobile entre 1 et 120, le test d'alignement ne prouve rien.")

        # --- Comparateur : un écart toléré l'est par sa ZONE (2026-11-11) -------
        # Le bug : `max_diff_px` tolérait un NOMBRE ; un autre jeu de pixels faux, de
        # même effectif, passait. Hors zone, un seul pixel doit faire échouer.
        w, h = 416, 276
        hdr = f"P6\n{w} {h}\n255\n".encode()
        ref = bytearray(w * h * 3)
        inzone, outzone = bytearray(ref), bytearray(ref)
        for x in range(w):
            for y in (274, 275):
                inzone[(y * w + x) * 3] = 0xFF
            for y in (10, 11):
                outzone[(y * w + x) * 3] = 0xFF
        (tmp / "r.ppm").write_bytes(hdr + ref)
        (tmp / "in.ppm").write_bytes(hdr + inzone)
        (tmp / "out.ppm").write_bytes(hdr + outzone)

        def cmp_rc(img):
            return subprocess.run([sys.executable, str(ROOT / "tools" / "compare_screenshot.py"),
                                   str(tmp / img), str(tmp / "r.ppm"), "--crop", "buffer",
                                   "--max", "0", "--tolerate", "0,274,416,2"],
                                  capture_output=True, timeout=120).returncode
        check("comparateur : un écart DANS la zone tolérée passe", cmp_rc("in.ppm") == 0,
              "--tolerate doit exclure les pixels de sa zone du compte.")
        check("comparateur : le même nombre de pixels HORS zone échoue", cmp_rc("out.ppm") == 1,
              "832 pixels faux ailleurs que dans la zone ne doivent pas passer pour l'écart connu.")

    lot_2026_11_12()
    lot_2026_12_03()
    lot_2026_12_04()

    # --- GUI : la seule surface testable SANS ÉCRAN (chantier A8) --------------
    # Le GUI est un angle mort total — aucun test ne le couvrait, et c'est pourtant
    # là que vivent les rapports utilisateur restants. Sa couche d'ARGUMENTS, elle,
    # est atteignable : `--help`, `--version` et le rejet d'options sortent AVANT
    # toute création de fenêtre. C'est peu, mais c'est la première couverture
    # automatisée de ce binaire.
    gui = ROOT / "build" / ("neost" + _EXE)
    if not gui.exists():
        print("  ·    GUI non bâti — tests d'arguments du GUI sautés (cible « neost »)")
    else:
        def run_gui(args):
            cp = subprocess.run([str(gui)] + args, cwd=ROOT,
                                capture_output=True, text=True, timeout=60)
            return cp.returncode, cp.stdout + cp.stderr

        rc, out = run_gui(["--help"])
        check("GUI : --help sort proprement (sans ouvrir de fenêtre)",
              rc == 0 and "Usage:" in out,
              "le GUI doit répondre à --help et sortir en 0 ; c'était l'un des points "
              "de conformité relevés au TODO.", f"code {rc}")

        # Le vrai piège : une faute de frappe était AVALÉE EN SILENCE, et l'utilisateur
        # croyait avoir activé l'option.
        rc, out = run_gui(["--kisok"])
        check("GUI : une option inconnue est REFUSÉE (pas avalée)",
              rc == 2 and "unknown option" in out,
              "toute option en '-' non reconnue doit produire un message ET un code "
              "non nul ; sinon une faute de frappe passe inaperçue.", f"code {rc}")

        rc, out = run_gui(["--version"])
        check("GUI : --version n'a pas régressé", rc == 0 and "NeoST" in out,
              "--version doit continuer de sortir l'identité de build en 0.", f"code {rc}")

    print()
    if fails:
        print(f"ÉCHEC — {len(fails)} test(s) du harnais : {', '.join(fails)}")
        print("L'instrument est en panne : tant qu'il l'est, AUCUNE mesure produite "
              "avec lui ne vaut quoi que ce soit.")
        return 1
    print("HARNAIS OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
