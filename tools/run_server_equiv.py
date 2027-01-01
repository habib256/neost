#!/usr/bin/env python3
# =============================================================================
#  run_server_equiv.py — le mode serveur (--server) doit rendre EXACTEMENT ce
#  que rend la boucle --frames.
#
#  C'est LE contrat du mode serveur : un pilote externe archive des cellules et
#  rejoue des scripts au tuyau ; si le rejeu au tuyau divergeait du rejeu en
#  ligne de commande, toute son archive serait fausse — et silencieusement, car
#  les deux chemins « marchent ». On compare donc, sur la même configuration :
#    - les champs d'observation (frame, hachage d'écran, hachage RAM, sondes) ;
#    - la capture d'écran, au bit près ;
#    - la relecture par --load-state d'un état EXPORTÉ par le serveur ;
#    - le round-trip save/load des emplacements EN MÉMOIRE ;
#    - les commandes de débogage : un arrêt sur adresse laisse la machine dans le
#      MÊME état que la boucle --frames arrêtée par --break au même point, et
#      s'arrêter puis repartir ne change rien à la suite (états au bit près) ;
#    - un fuzz court : aucune ligne mal formée ne fait tomber le serveur.
#
#  Aucune ROM propriétaire, aucun jeu : EmuTOS + la disquette livrée, donc
#  exécutable en CI. Câblé au palier `fast` de run_all.py.
#
#  (c) 2026 VERHILLE Arnaud — projet NeoST.
# =============================================================================
import hashlib
import os
import random
import shutil
import struct
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from make_debug_prg import MAGIC, OFFSETS, build_prg  # noqa: E402
HEADLESS = os.path.join(ROOT, "build", "neost-headless")
ROM = os.path.join(ROOT, "roms", "etos192fr.img")
DISK = os.path.join(ROOT, "disks", "diskA.st")

# Un script qui exerce toute la grammaire, combinaisons comprises.
#
# ⚠ Il FINIT SUR UNE TRANSITION (un dernier masque différent du précédent), et ce
# n'est pas un détail : mesuré, une mutation posant l'entrée APRÈS la trame au lieu
# d'AVANT reste invisible si le script se termine par plusieurs trames de même
# masque — le décalage d'une trame se résorbe dans la répétition, et l'état final
# est identique des deux côtés. Sur une transition finale, la dernière trame est
# jouée avec le masque précédent au lieu du bon, et l'écart se voit.
SCRIPT = "R*10 [DF]*5 .*8 [$88]*4 F*3 [UL]"
SCRIPT_FRAMES = 10 + 5 + 8 + 4 + 3 + 1
TOTAL_FRAMES = 200

COMMON = ["--machine", "st", "--mem", "512k", "--fastfdc"]
# Fenêtre de hachage LARGE, $0-$8000 : elle couvre les vecteurs d'exception, ceux
# de l'IKBD/ACIA et la page de variables système du TOS (hz_200, frclock, vbclock)
# EN PLUS de la zone où le passage du joystick laisse sa trace.
#
# ⚠ Elle avait été rétrécie à $1000-$7000 sur un raisonnement FAUX : j'avais cru
# que $0-$8000 « ne couvrait pas » l'effet du joystick, alors qu'un écart dans
# $1000-$8000 est par construction un écart dans $0-$8000 — mesuré, l'ancienne
# fenêtre le détectait très bien. La mutation « entrée posée APRÈS la trame »
# passait pour deux tout autres raisons, corrigées ailleurs : la comparaison se
# faisait 169 trames APRÈS la fin du script (le décalage s'y était résorbé) et le
# script finissait sur des masques identiques. Rétrécir ne servait à rien et
# retirait de la couverture.
OBSERVE = ["--probe", "frclock=466:4", "--probe", "palram=45A:2", "--hash-ram", "0:8000"]

ok, fail = 0, 0


def check(what, got, want):
    global ok, fail
    if got == want:
        ok += 1
        print("  OK   %s" % what)
    else:
        fail += 1
        print("  FAIL %s\n         obtenu  %s\n         attendu %s" % (what, got, want))


def md5(path):
    with open(path, "rb") as f:
        return hashlib.md5(f.read()).hexdigest()


class EmulatorFailed(Exception):
    """Le binaire est sorti ≠ 0 : le message du binaire DOIT remonter, sinon le
    verdict fast n'est qu'un traceback CalledProcessError sans la cause."""


def run_bin(cmd, stdin=None):
    r = subprocess.run(cmd, input=stdin, capture_output=True, text=True)
    if r.returncode != 0:
        raise EmulatorFailed("%s\n  → code %d\n%s" % (" ".join(cmd[:4]) + " …", r.returncode,
                                                       "\n".join("  | " + l for l in
                                                                  r.stderr.splitlines()[-8:])))
    return r.stdout


def run_cli(frames, shot=None, script=True):
    """Boucle --frames : la référence."""
    cmd = [HEADLESS, ROM] + COMMON + OBSERVE + ["--frames", str(frames),
                                                "--probe-every", str(frames)]
    if script:
        cmd += ["--joy-script", "0", SCRIPT]
    if shot:
        cmd += ["--screenshot", shot]
    out = run_bin(cmd)
    lines = [l for l in out.splitlines() if l.startswith("probe ")]
    if not lines:
        raise EmulatorFailed("la boucle --frames n'a émis aucun échantillon")
    return lines[-1][len("probe "):]


def run_server(commands, shot=None, extra=()):
    """Session serveur : rend la liste des réponses."""
    cmd = [HEADLESS, ROM] + COMMON + OBSERVE + list(extra) + ["--server"]
    script = "\n".join(commands) + "\nquit\n"
    return run_bin(cmd, stdin=script).splitlines()


def debug_checks(tmp):
    """Commandes de débogage, sur le programme fabriqué par make_debug_prg.py,
    lancé depuis un lecteur GEMDOS hôte (--auto)."""
    print("Débogage au tuyau")
    gem = os.path.join(tmp, "gem")
    os.mkdir(gem)
    prg = os.path.join(gem, "DBGTEST.PRG")
    with open(prg, "wb") as f:
        f.write(build_prg())
    media = ["--machine", "st", "--mem", "512k", "--no-disk", "--gemdos", gem, "--auto", "C:\\DBGTEST.PRG"]

    def srv(commands):
        cmd = [HEADLESS, ROM] + media + ["--server"]
        return run_bin(cmd, stdin="\n".join(commands) + "\nquit\n").splitlines()

    def fields(line):
        return dict(t.split("=", 1) for t in line.split()[1:] if "=" in t)

    # Le programme tourne-t-il, et où ? « symbols … auto » lit sa page de base.
    rsp = srv(["run 25", "symbols %s auto" % prg] * 40)
    loaded = [l for l in rsp if l.startswith("ok count=")]
    check("symbols auto : programme trouvé et ses 5 symboles chargés",
          bool(loaded) and fields(loaded[0]).get("count"), "5")
    if not loaded:
        return
    base = int(fields(loaded[0])["base"], 16)
    tick = base + OFFSETS["tick"]
    counter = base + OFFSETS["counter"]
    sym = "symbols %s %X" % (prg, base)

    # 1. Arrêt sur adresse : même état que la boucle --frames arrêtée par --break.
    srv_state = os.path.join(tmp, "srv_break.state")
    cli_state = os.path.join(tmp, "cli_break.state")
    rsp = srv(["break %X" % tick, "cont 3000", "save 0", "export 0 " + srv_state, "regs"])
    stop = fields(rsp[1])
    check("cont : arrêt sur le point d'arrêt", (stop.get("stop"), stop.get("pc")), ("break", "%06X" % tick))
    check("regs : PC sur le point d'arrêt, au milieu d'une trame",
          (fields(rsp[4]).get("pc"), fields(rsp[4]).get("midframe")), ("%08X" % tick, "1"))
    run_bin([HEADLESS, ROM] + media + ["--frames", "3000", "--break", "%X" % tick, "--save-state", cli_state])
    check("arrêt serveur == arrêt --break de la boucle --frames (état au bit près)",
          md5(srv_state), md5(cli_state))

    # 2. S'arrêter, repartir : la suite est celle d'une course sans arrêt.
    a_state = os.path.join(tmp, "a.state")
    b_state = os.path.join(tmp, "b.state")
    ra = srv([sym, "break tick", "cont", "cont", "watch counter:w", "cont", "step 3", "next", "delete all",
              "run 300", "save 0", "export 0 " + a_state])
    obs_a = ra[9]                       # réponse de « run 300 »
    hits = sum(1 for l in ra if " stop=" in " " + l)
    check("trois arrêts puis reprise : réponses d'arrêt", hits >= 5, True)
    end_frame = int(fields(obs_a)["frame"])
    rb = srv(["run %d" % end_frame, "save 0", "export 0 " + b_state])
    check("arrêts, pas et reprise : même observation qu'une course continue", rb[0], obs_a)
    check("arrêts, pas et reprise : même état qu'une course continue", md5(a_state), md5(b_state))

    # 3. Lire une variable entre deux arrêts : le compteur avance d'un tour.
    rsp = srv([sym, "break tick", "cont", "peek counter 4", "cont", "peek counter 4", "peek magic 4",
               "sym counter", "disasm tick 3"])
    c1, c2 = int(rsp[3][3:], 16), int(rsp[5][3:], 16)
    check("peek d'un symbole entre deux arrêts : +1 par tour", c2 - c1, 1)
    check("peek de la variable 'magic'", rsp[6], "ok %08X" % MAGIC)
    check("sym : adresse du symbole", fields(rsp[7]).get("addr"), "%06X" % counter)
    dis = rsp[8][3:].split("|")
    check("disasm : trois instructions, la première étiquetée <tick>",
          (len(dis), "<tick>" in dis[0], "addq.l" in dis[1]), (3, True, True))

    # 4. Pas à pas : instruction, par-dessus un appel, retour.
    rsp = srv([sym, "break tick", "cont", "delete all", "step 2", "regs", "next", "regs", "break bump",
               "cont", "finish"])
    d7 = lambda l: int(fields(l)["d7"], 16)
    check("step 2 : PC sur le bsr", fields(rsp[4]).get("pc"), "%06X" % (base + 8))
    check("next : par-dessus l'appel (PC après le bsr, D7 + 1)",
          (fields(rsp[6]).get("pc"), d7(rsp[7]) - d7(rsp[5])), ("%06X" % (base + 12), 1))
    check("finish : retour de bump", (fields(rsp[10]).get("stop"), fields(rsp[10]).get("pc")),
          ("step", "%06X" % (base + 12)))

    # 5. Surveillance, écriture, carte de chaleur, liste.
    rsp = srv([sym, "watch counter:w", "cont", "breaks", "delete 1", "breaks", "poke magic 11223344",
               "peek magic 4", "poke FC0000 00", "peek FC0000 1", "heat top", "heat on", "run 3",
               "heat top 2 x", "heat off"])
    w = fields(rsp[2])
    check("watch : arrêt après l'écriture du compteur",
          (w.get("stop"), w.get("access"), w.get("addr")), ("watch", "write", "%06X" % counter))
    check("breaks / delete", (rsp[3].startswith("ok count=1 1=write:"), rsp[5]), (True, "ok count=0"))
    check("poke en RAM relu par peek", rsp[7], "ok 11223344")
    check("poke en ROM refusé, ROM intacte",
          (rsp[8].startswith("err poke:"), rsp[9] != "ok 00"), (True, True))
    check("heat : refusée éteinte, cellules exécutées une fois allumée",
          (rsp[10].startswith("err"), rsp[13].startswith("ok x ")), (True, True))

    # 6. Capture PNG.
    png = os.path.join(tmp, "dbg.png")
    srv(["run 10", "shot " + png])
    with open(png, "rb") as f:
        check("shot .png : signature PNG", f.read(8), b"\x89PNG\r\n\x1a\n")


def adversarial_checks(tmp):
    """90 refus sans mutation observable et 10 commandes valides aux limites."""
    nm = os.path.join(tmp, "debug symbols.nm")
    with open(nm, "w", encoding="ascii") as f:
        f.write("00001234 T fade\n00002346 T tick\n")
    shot = os.path.join(tmp, "unexpected.ppm")
    groups = [
        ["run -1", "run 1e2", "run 10000001", "run 999999999999999999999", "run 0 1",
         "cont 0", "cont 10000001", "step -1", "step 1000001", "next 2"],
        ["joy 100", "joy 80 -1", "joy 0x", "joy 80 00 01", "key make 00",
         "key break 80", "key down 39", "mouse -32769 0 0", "mouse 0 32768 0", "mouse 1 1 4"],
        ["play F[", "play R[]", "play U[$100]", "play L[0x]", "play [U.]",
         "play F*", "play D*-2", "play R*10000001", "play F*5000001D*5000000", "play U*2?"],
        ["peek 100000000 1", "peek 0 0", "peek 0 4097", "peek 0 0x10", "poke 100 A",
         "poke 100 01GG", "poke 100 11$F", "poke 100 " + "AA"*4097, "poke FC0000 AB", "poke FF8200 00"],
        ["watch 100:", "watch tick:", "watch 100::r", "watch 1-2:x", "watch 1-:w",
         "watch FFFFFF-1000001", "watch 0-1000000:r", "watch 10-2000011:w",
         "watch 1000000-FFFFFF:rw", "watch 0-FFFFFFFF"],
        ["delete 4294967297", "delete -1", "delete 0", "delete all now", "break 0x",
         "break tick extra", "breaks all", "disasm 0 257", "disasm 0 0", "finish 1"],
        ["probe " + name + "=100" for name in ("stop", "id", "addr", "pc", "sym", "access")]
        + ["probe frclock=1", "probe x=1:3", "probe " + "z"*65 + "=0", "probe a b=1"],
        ["save -1", "save 64", "load 63", "load 0x0", "import 0", "export 0",
         "insert A", "eject A extra", "insert C absent.st", "slots 0"],
        ["shot " + shot + "\0.png", "symbols " + nm + "\0junk", "run \v1", "step \f1",
         "joy 0\r1", "probe a\vb=0", "heat top 0", "heat top 1001", "heat top 1 q", "heat on extra"],
    ]
    # Après chaque commande, relire les mêmes témoins. Comparer à l'état juste
    # précédent pour qu'une mutation ne fasse pas échouer tout le reste du lot.
    setup = ["symbols " + nm, "break tick", "save 0", "heat on"]
    witnesses = ["observe", "regs", "breaks", "slots", "hello"]
    for group in groups:
        commands = setup + witnesses
        for cmd in group:
            commands.extend([cmd] + witnesses)
        replies = run_server(commands)
        if len(replies) != len(commands) + 1 or replies[-1] != "ok bye" or any(
                not line.startswith("ok ") for line in replies[:len(setup)]):
            raise EmulatorFailed("session adversariale incomplète : " + repr(replies[:5]))
        i = len(setup) + len(witnesses)
        for cmd in group:
            before = replies[i-len(witnesses):i]
            after = replies[i+1:i+1+len(witnesses)]
            wrote_file = cmd.startswith("shot ") and os.path.exists(shot)
            check(repr(cmd[:72]), (replies[i].startswith("err "), before == after, wrote_file),
                  (True, True, False))
            i += 1 + len(witnesses)

    valid = [
        ("watch fade:w", "ok id=2 kind=write lo=001234 hi=001234"),
        ("watch fade", "ok id=3 kind=access lo=001234 hi=001234"),
        ("break $fade", "ok id=4 kind=exec addr=00FADE sym=tick+55192"),
        ("watch 1000000-1000001", "ok id=5 kind=readwrite lo=000000 hi=000001"),
        ("watch 1-0", "ok id=5 kind=readwrite lo=000000 hi=000001"),
        ("delete 2", "ok count=4"), ("break tick", "ok id=1 kind=exec addr=002346 sym=tick"),
        ("poke fade 00aB", "ok bytes=2"), ("peek 0x1234 2", "ok 00AB"),
        ("mouse -32768 32767 3\r", "ok"),
    ]
    replies = run_server(setup + [cmd for cmd, _ in valid])
    for i, (cmd, expected) in enumerate(valid, len(setup)):
        check(repr(cmd), replies[i], expected)


def fuzz_checks():
    """Lignes mal formées : une réponse ok/err par ligne, et le serveur survit."""
    print("Fuzz des commandes de débogage")
    rng = random.Random(20261219)
    verbs = ["break", "watch", "breaks", "delete", "cont", "step", "next", "finish", "regs", "poke",
             "disasm", "symbols", "sym", "heat", "peek", "run"]
    junk = ["", "0", "-1", "$", "0x", "FFFFFFFF", "1FFFFFF", "zz", "all", "top", "on", "off", "clear",
            "x", "r:w", "100-50", "0-FFFFFFFF", "FC0000:rw", "counter", "4E7", "4E71", "99999999999",
            "/nonexistent auto", "auto", "3", "1000001", "on on", "top 0", "top 5 q", "\t", "é"]
    lines = []
    for _ in range(300):
        v = rng.choice(verbs)
        if v in ("cont", "run"):
            lines.append(v + " " + rng.choice(["1", "2", "0", "-3", "x", ""]))
            continue
        lines.append((v + " " + " ".join(rng.choice(junk) for _ in range(rng.randint(0, 3)))).rstrip())
    lines += ["step", "next", "finish", "cont 5", "heat on", "run 2", "heat top 3", "heat off"]
    cmd = [HEADLESS, ROM] + COMMON + ["--server"]
    r = subprocess.run(cmd, input="\n".join(lines) + "\nquit\n", capture_output=True, text=True)
    out = r.stdout.splitlines()
    ok_err = all(l == "ok" or l.startswith("ok ") or l.startswith("err ") for l in out)
    check("fuzz : %d lignes, une réponse ok/err chacune, sortie propre" % len(lines),
          (r.returncode, len(out), ok_err, out[-1] if out else None), (0, len(lines) + 1, True, "ok bye"))


def main():
    # Un BINAIRE absent est un échec, pas un saut : « SKIP » sur build/neost-headless
    # faisait lire VERT un palier fast lancé sans avoir compilé.
    if not os.path.exists(HEADLESS):
        print("  ÉCHEC : %s absent (compiler d'abord)" % HEADLESS)
        return 1
    # ROM EmuTOS et disquette sont COMMITÉES : leur absence signale un dépôt
    # incomplet, pas un environnement légitimement dépourvu. Un « SKIP » y ferait
    # lire vert un palier fast qui n'a jamais exercé le contrat du serveur.
    for p in (ROM, DISK):
        if not os.path.exists(p):
            print("  ÉCHEC : %s absent (dépôt incomplet ?)" % p)
            return 1

    tmp = tempfile.mkdtemp(prefix="neost-srv-")
    disk_copy = shutil.copyfile(DISK, os.path.join(tmp, "diskA.st"))
    # Même chemin dans toutes les sessions, y compris les relectures d’état.
    COMMON.extend(["--disk", disk_copy])
    adversarial_checks(tmp)
    cli_shot = os.path.join(tmp, "cli.ppm")
    srv_shot = os.path.join(tmp, "srv.ppm")
    exported = os.path.join(tmp, "cell.state")

    print("Équivalence --server / --frames")
    ref = run_cli(TOTAL_FRAMES, shot=cli_shot)

    # 1. Même script, même reste de trames, au tuyau.
    rest = TOTAL_FRAMES - SCRIPT_FRAMES
    rsp = run_server(["play " + SCRIPT, "run %d" % rest, "shot " + srv_shot])
    obs = [l[len("ok "):] for l in rsp if l.startswith("ok frame=")]
    got = obs[-1] if obs else None      # la DERNIÈRE observation : après « run »
    check("observation identique à la boucle --frames", got, ref)
    check("capture d'écran identique au bit près", md5(srv_shot), md5(cli_shot))

    # 2. Round-trip des emplacements EN MÉMOIRE : rejouer depuis un état
    #    sauvegardé doit redonner exactement le même point d'arrivée.
    rsp = run_server([
        "play " + SCRIPT, "save 0",
        "run %d" % rest, "observe",          # trajet direct
        "load 0", "run %d" % rest, "observe",  # même trajet après restauration
    ])
    obs = [l[len("ok "):] for l in rsp if l.startswith("ok frame=")]
    # play, run, observe, load, run, observe → les deux « observe » aux indices 2 et 5
    check("save/load en mémoire : arrivée identique", obs[2], obs[5])
    check("save/load en mémoire : == boucle --frames", obs[2], ref)

    # 2 bis. LE CHEMIN DES ENTRÉES, comparé À LA FIN DU SCRIPT — pas 170 trames
    #    plus loin, où un décalage d'une trame s'est déjà résorbé. C'est ce que le
    #    verdict ne couvrait pas : une mutation posant l'entrée APRÈS la trame au
    #    lieu d'AVANT passait les six vérifications sans rien faire rougir.
    ref_script = run_cli(SCRIPT_FRAMES)
    rsp = run_server(["play " + SCRIPT])
    obs = [l[len("ok "):] for l in rsp if l.startswith("ok frame=")]
    check("entrées posées à la MÊME trame (fin du script)", obs[-1] if obs else None, ref_script)

    # Et le script doit VRAIMENT laisser une trace : sans quoi la vérification
    # ci-dessus comparerait deux fois la même absence d'effet.
    check("le script joystick a un effet observable",
          ref_script != run_cli(SCRIPT_FRAMES, script=False), True)

    # 2 ter. FIDÉLITÉ DE REPRISE D'UNE CELLULE : reprendre un emplacement doit rejouer
    #    à l'identique QUEL QUE SOIT ce que le client a fait entre-temps. La première
    #    version reposait au « load » le joystick tenu AU MOMENT DU LOAD, pas celui du
    #    « save » : même cellule, deux hachages RAM selon la branche explorée (fuzz).
    direct = run_server(["run 30", "play F*10", "save 0", "run 20", "observe"])
    branch = run_server(["run 30", "play F*10", "save 0", "play .*5", "load 0", "run 20", "observe"])
    d = [l[len("ok "):] for l in direct if l.startswith("ok frame=")][-1]
    b = [l[len("ok "):] for l in branch if l.startswith("ok frame=")][-1]
    check("reprise d'une cellule : identique quelle que soit la branche entre-temps", b, d)

    # 2 quater. « joy » (serveur) et --joy (ligne de commande) lisent le MÊME masque.
    #    --joy lisait « 80 » en base 0 (80 décimal = $50, bas+droite) là où le serveur
    #    lisait de l'hexa : le bit FEU, le plus utilisé, était celui qui cassait.
    cli_joy = subprocess.run([HEADLESS, ROM] + COMMON + OBSERVE +
                             ["--frames", "60", "--joy", "80", "--probe-every", "60"],
                             capture_output=True, text=True)
    cli_ram = [l for l in cli_joy.stdout.splitlines()
               if l.startswith("probe ")][-1][len("probe "):].split(" ", 1)[1]
    srv_joy = run_server(["joy 80", "run 60"])
    srv_ram = [l[len("ok "):] for l in srv_joy if l.startswith("ok frame=")][-1].split(" ", 1)[1]
    check("--joy 80 (ligne de commande) == joy 80 (serveur)", srv_ram, cli_ram)

    # 2 quater bis. Le joystick TENU au démarrage (--joy) et celui que porte un état
    #    IMPORTÉ survivent à save/load. Le serveur amorçait sa copie du tenu à 0 et
    #    « load » la reposait : « --server --joy 80 » + « save 0 ; load 0 » relâchait
    #    le feu, et « import ; load » relâchait celui du fichier — le serveur ne
    #    valait plus --load-state (mesuré : deux hachages RAM différents).
    srv_plain = run_server(["run 30", "run 30"], extra=["--joy", "80"])
    srv_sl = run_server(["run 30", "save 0", "load 0", "run 30"], extra=["--joy", "80"])
    ram = lambda rsp: [l[len("ok "):] for l in rsp if l.startswith("ok frame=")][-1].split(" ", 1)[1]
    check("--server --joy 80 : save/load ne relâche pas le feu", ram(srv_sl), ram(srv_plain))
    joy_state = os.path.join(tmp, "joy.state")
    run_bin([HEADLESS, ROM] + COMMON + ["--frames", "30", "--joy", "80", "--save-state", joy_state])
    out = run_bin([HEADLESS, ROM] + COMMON + OBSERVE +
                  ["--load-state", joy_state, "--frames", "30", "--probe-every", "30"])
    cli_after = [l for l in out.splitlines() if l.startswith("probe ")][-1][len("probe "):]
    srv_imp = run_server(["import 0 " + joy_state, "load 0", "run 30"])
    check("import ; load (feu tenu dans le fichier) == --load-state",
          ram(srv_imp), cli_after.split(" ", 1)[1])

    # 2 quinquies. La même session rejouée deux fois rend les mêmes octets.
    session = ["run 20", "play " + SCRIPT, "save 0", "key make 39", "run 5", "key break 39",
               "mouse 8 -4 1", "run 5", "peek 400 32", "load 0", "run 10", "observe"]
    check("session rejouée deux fois : réponses identiques",
          run_server(session), run_server(session))

    # 3. Un état EXPORTÉ par le serveur doit se relire par --load-state, sinon
    #    l'archive du pilote ne serait pas rejouable hors serveur.
    run_server(["play " + SCRIPT, "save 0", "export 0 " + exported])
    cmd = ([HEADLESS, ROM] + COMMON + OBSERVE +
           ["--load-state", exported, "--frames", str(rest),
            "--probe-every", str(rest)])
    out = run_bin(cmd)
    lines = [l for l in out.splitlines() if l.startswith("probe ")]
    after = lines[-1][len("probe "):]
    # La datation repart de 0 après --load-state : on compare tout sauf « frame= ».
    check("état exporté relu par --load-state",
          after.split(" ", 1)[1], ref.split(" ", 1)[1])

    # Un état incomplet garde l'en-tête et la magie du fichier original.
    truncated_state = os.path.join(tmp, "truncated.state")
    with open(exported, "rb") as src, open(truncated_state, "wb") as dst:
        dst.write(src.read(4096))
    rsp = run_server(["run 8", "save 0", "slots", "run 1", "import 0 " + truncated_state,
                      "slots", "observe", "load 0"])
    check("import tronqué : CRC refusé", rsp[4].startswith("err import: State file is corrupt"), True)
    check("import tronqué : taille de la cellule préservée", rsp[5], rsp[2])
    check("import tronqué : machine courante préservée", rsp[6], rsp[3])
    check("import tronqué : ancienne cellule toujours lisible", rsp[7], rsp[0])

    # Une configuration TT acceptée dont l'état dépasse l'ancienne borne de 64 Mio.
    tt_state = os.path.join(tmp, "tt.state")
    tt = [HEADLESS, os.path.join(ROOT, "roms", "etos512us.img"),
          "--machine", "tt", "--tt-ram", "64m", "--no-disk"]
    run_bin(tt + ["--frames", "1", "--save-state", tt_state])
    check("état TT au-delà de 64 Mio", os.path.getsize(tt_state) > 64 * 1024 * 1024, True)
    run_bin(tt + ["--frames", "1", "--load-state", tt_state])
    rsp = run_bin(tt + ["--server"], stdin=(
        f"run 1\nsave 0\nexport 0 {tt_state}\nimport 1 {tt_state}\nload 1\nquit\n"
    )).splitlines()
    check("état TT : export puis import sans perte", rsp[3], rsp[2])
    check("état TT : import relu avec la même empreinte",
          rsp[4], rsp[0].replace("frame=1 ", "frame=0 ", 1))

    # Un secteur incomplet ne suffit pas pour le modèle ST brut ; un petit MSA
    # RLE reste lisible même si le fichier hôte fait moins de 512 octets.
    truncated_disk = os.path.join(tmp, "truncated.st")
    with open(DISK, "rb") as src, open(truncated_disk, "wb") as dst:
        dst.write(src.read(511))
    compressed_disk = os.path.join(tmp, "compressed.msa")
    with open(compressed_disk, "wb") as f:
        f.write(struct.pack(">6HBBH", 0x0E0F, 1, 0, 0, 0, 4, 0xE5, 0, 512))
    rsp = run_server(["hello", "insert A " + truncated_disk, "hello",
                      "insert A " + compressed_disk])
    check("image brute sans secteur complet refusée", rsp[1].startswith("err cannot mount "), True)
    check("montage refusé : disquette précédente préservée", rsp[2], rsp[0])
    check("image MSA compressée de moins de 512 octets acceptée",
          rsp[3], "ok drive=A path=" + compressed_disk)

    # 4. Erreurs : un emplacement vide, une commande inconnue et un script fautif
    #    doivent répondre « err », pas mourir ni mentir.
    rsp = run_server(["load 3", "bogus", "play R*30[DF", "peek 400 99999"])
    check("erreurs signalées sans casser la session",
          sum(1 for l in rsp if l.startswith("err ")), 4)

    # Une faute sur « quit » ou « exit » doit aussi laisser les emplacements accessibles.
    no_args = ["hello", "observe", "slots", "exit", "quit"]
    rsp = run_server(["save 0"] + [cmd + " extra" for cmd in no_args] + ["load 0"])
    check("commandes sans argument : rejet et session conservée",
          [line.split()[0] for line in rsp], ["ok"] + ["err"] * len(no_args) + ["ok", "ok"])

    for name in ("frame", "screen", "ram"):
        spec = name + "=0:1"
        result = subprocess.run([HEADLESS, ROM, "--no-disk", "--frames", "1", "--probe", spec],
                                capture_output=True, text=True)
        check("CLI refuse la sonde " + name,
              result.returncode == 2 and "reserved probe name" in result.stderr, True)
        check("serveur refuse la sonde " + name,
              "err reserved probe name '" + name + "'" in run_server(["probe " + spec]), True)

    for args in (["--server", "--probe", "pc=100"], ["--probe", "pc=100", "--server"]):
        result = subprocess.run([HEADLESS, ROM, "--no-disk"] + args, input="", capture_output=True, text=True)
        check("nom de sonde réservé " + " ".join(args),
              result.returncode == 2 and "reserved probe name" in result.stderr, True)
    run_bin([HEADLESS, ROM, "--no-disk", "--probe", "pc=100", "--frames", "0"])

    debug_checks(tmp)
    fuzz_checks()

    print("[server-equiv] %d OK, %d FAIL" % (ok, fail))
    # Ménage sur SUCCÈS seulement : chaque exécution laissait 2 Mo d'états dans
    # /tmp, et ce verdict tourne au palier `fast`, donc à chaque push. En échec on
    # garde tout — les images et les états SONT la matière du diagnostic.
    if fail == 0:
        shutil.rmtree(tmp, ignore_errors=True)
    else:
        print("  artefacts conservés dans %s" % tmp)
    return 0 if fail == 0 else 1


if __name__ == "__main__":
    try:
        sys.stdout.reconfigure(errors="replace")   # verdict lisible même en locale ASCII
    except Exception:
        pass
    try:
        sys.exit(main())
    except EmulatorFailed as e:
        print("  FAIL l'émulateur a échoué :\n%s" % e)
        print("[server-equiv] ÉCHEC")
        sys.exit(1)
