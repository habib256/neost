#!/usr/bin/env python3
# =============================================================================
#  run_heatmap_gestures.py — les gestes de la fenêtre « Memory Heatmap », JOUÉS.
#
#  Lance le vrai GUI (./build/neost) et pilote la carte par --heat-at : pointeur,
#  molette, glisser gauche et milieu, clic, double-clic, clic droit et entrées du
#  menu contextuel, Maj + glisser, touches (C, flèches, +, −, Échap, Ctrl+G +
#  saisie + Entrée, Alt+←/→), minicarte. Les événements passent par les rappels
#  GLFW d'ImGui et de NeoST (src/gui/HeatMapHarness.cpp), comme une vraie souris.
#  Chaque étape journalise l'état ([heatmap] state TAG: …) ; ce script le relit
#  et vérifie chaque geste, y compris la règle clavier : pointeur hors de la carte,
#  une touche arrive au ST ; sur la carte, « C » efface la carte sans y arriver.
#
#  HORS PALIER : il ouvre une vraie fenêtre, passe un instant en plein écran et
#  tourne en temps réel (~40 s). Les entrées physiques sont coupées pendant le run
#  (HeatMapHarness.cpp) : la vraie souris et le clavier n'y changent rien, ce que
#  la commande « noise » vérifie. À lancer à la main après un changement de la
#  fenêtre ou de InputCallbacks.cpp :
#
#    python3 tools/run_heatmap_gestures.py [--gui build/neost] [--shots DOSSIER]
#
#  Config isolée (XDG_CONFIG_HOME temporaire) ; --heat-at gèle neost.cfg et
#  imgui.ini. Code de sortie 0 si toutes les vérifications passent, 1 si l'une
#  échoue, 2 si le GUI est absent (un binaire de build/ manquant est une casse,
#  pas un saut : cf. EXIT_SKIPPED dans run_all.py).
#
#  (c) 2026 VERHILLE Arnaud — projet NeoST.
# =============================================================================
import argparse
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
START = 300          # bureau EmuTOS atteint

STATE_RE = re.compile(r"\[heatmap\] state (\S+): (.*)$")
TIP_RE = re.compile(r"\[heatmap\] tip (\S+): age=(-?\d+) text=(.*)$")
GL_RE = re.compile(r"\[heatmap\] gl (\S+): projdepth=(-?\d+) mvdepth=(-?\d+) glerrors=(\d+)")
LIT_RE = re.compile(r"\[heatmap\] lit (\S+): (\d+)/(\d+) fullscreen=(\d)")


def scenario(shots: str | None, export: str) -> list[str]:
    s: list[str] = []
    w = lambda n=3: s.append(f"wait {n}")
    st = lambda tag: s.append(f"state {tag}")
    shot = lambda name: s.append(f"shot {shots}/{name}") if shots else None
    # 1. Molette autour du pointeur.
    s += ["fit"]; w(); s += ["at 0.3 0.6"]; w(); st("Z0")
    s += ["wheel 2"]; w(); st("Z1"); shot("wheel")
    # 2. Glisser gauche, puis milieu (panoramique ; le bouton central ne capture plus la souris).
    s += ["drag left -100 0 5"]; w(); st("PL")
    s += ["drag middle 80 0 5"]; w(); st("PM")
    # 3. Clic = sélection ; flèches ; Échap.
    s += ["select $4C0", "zoom 24"]; w(); s += ["point $4C4"]; w(2); s += ["click"]; w(); st("CL")
    s += ["key right"]; w(2); st("AR")
    s += ["key up"]; w(2); st("AU")
    s += ["key escape"]; w(2); st("ES")
    # 4. Clic droit et chaque entrée du menu.
    def menu(label, tag, settle=3):
        s.extend(["point $4C4", "wait 2", "click right"])
        if tag == "MC":
            s.append("wait 4")
            shot("menu")
        s.append(f"menu {label}")
        w(settle); st(tag)
    def submenu(parent, entry, tag):
        s.extend(["point $4C4", "wait 2", "click right", "wait 4", f"menu {parent}", "wait 3",
                  f"menu {parent}/{entry}"])
        w(3); st(tag)
    menu("Copy address", "MC")
    # Les entrées du clic droit du débogueur, posées dans sa liste unique.
    menu("Break on execute", "MB")
    menu("Break on execute", "MB2")             # cochée : un second clic la retire
    menu("Break on read of", "MWR")
    menu("Break on write of", "MWW")
    menu("Break on write of", "MW0")            # cochée : retirée
    st("MA0"); menu("Add to Watch", "MA")
    menu("Show in memory view", "MM", 4)
    menu("Show in disassembly", "MD", 4)
    menu("Zoom to this cell", "MZ")
    # 5. Maj + glisser : une plage ; sa surveillance typée (watchpoint de plage) ; Échap l'efface.
    s += ["point $4C4"]; w(2); s += ["drag shift+left 40 0 4"]; w(); st("SR"); shot("range")
    submenu("The range", "Break on write", "SWW")
    submenu("The range", "Break on read or write", "SWB")
    # La même surveillance, retirée par sa ligne dans la liste du débogueur (vrai clic).
    s += ["float 560 30 700 800"]; w(4)
    # Le débogueur est en bas, bas de plafond : sa liste se fait défiler à la molette.
    s += ["reveal Debugger/##bplist"]; w(3)
    s += ["item Debugger>*##bkdel"]; w(2); s += ["click"]; w(3); st("SWD")
    s += ["float 0 30 700 800"]; w(4)
    submenu("The range", "Break on read", "SWR")
    s += ["item R##inspwatch"]; w(2); st("IWR0"); s += ["click"]; w(3); st("IWR")
    s += ["item W##inspwatch"]; w(2); s += ["click"]; w(3); st("IWW")
    s += ["item Off##inspwatch"]; w(2); s += ["click"]; w(3); st("IW0")
    s += ["at 0.5 0.5"]; w(2); s += ["key escape"]; w(2); st("SE")
    # 6. + et −.
    st("P0"); s += ["key plus"]; w(2); st("P1"); s += ["key minus"]; w(2); st("P2")
    # 7. Ctrl+G, saisie, Entrée ; Alt+← / Alt+→.
    s += ["select $4C4"]; w(2); st("G0")
    s += ["key ctrl+g"]; w(3); s += ["type $FC0030", "key enter"]; w(4); st("G1")
    s += ["at 0.5 0.5"]; w(2); s += ["key alt+left"]; w(3); st("H1")
    s += ["key alt+right"]; w(3); st("H2")
    # 8. Double-clic dans le vide (gouttière à gauche de la ST-RAM) = carte entière.
    s += ["fit"]; w(); s += ["at 0.01 0.5"]; w(2); s += ["wheel 3"]; w(); st("D0")
    s += ["dclick"]; w(); st("D1")
    # 9. Minicarte : clic, glisser, repli, dépli.
    s += ["at 0.5 0.5"]; w(2); s += ["wheel 8"]; w(); st("M0"); shot("minimap")
    s += ["mini 0.8 0.2"]; w(2); s += ["click"]; w(); st("M1")
    s += ["mini 0.3 0.7"]; w(2); s += ["drag left 20 -10 4"]; w(); st("M2")
    s += ["minibutton"]; w(2); s += ["click"]; w(); st("M3")
    s += ["minibutton"]; w(2); s += ["click"]; w(); st("M4")
    # 10. Le clavier et le ST : hors de la carte, la touche arrive ; sur la carte,
    #     une touche qui n'est pas un raccourci arrive aussi, « C » n'arrive pas.
    s += ["out"]; w(4); st("K0"); s += ["key a"]; w(8); st("K1")
    s += ["at 0.5 0.5"]; w(3); s += ["key a"]; w(3); st("K2")
    s += ["key c"]; w(3); st("K3")
    # Ctrl+G fenêtre focalisée, pointeur ailleurs : la carte prend G, le ST ne reçoit
    # que le Ctrl (sa touche physique), et le champ Go to prend la saisie.
    s += ["click"]; w(2); s += ["out"]; w(3); st("F0"); s += ["key ctrl+g"]; w(3); st("F1")
    s += ["key escape"]; w(3); st("F2")
    s += more(shots, export)
    st("END")
    return s


def more(shots: str | None, export: str) -> list[str]:
    """Lot 6 : trackpad, AZERTY, ancrage et taille, chaque bouton cliqué à sa place,
    bouton central, entrées physiques coupées."""
    s: list[str] = []
    w = lambda n=3: s.append(f"wait {n}")
    st = lambda tag: s.append(f"state {tag}")
    shot = lambda name: s.append(f"shot {shots}/{name}") if shots else None
    item = lambda label, n=2: s.extend([f"item {label}", f"wait {n}"])
    click = lambda n=3: s.extend(["click", f"wait {n}"])
    # 11. Trackpad : deltas fractionnaires, rafale inertielle, défilement horizontal.
    s += ["select $40000", "zoom 4"]; w(3); s += ["at 0.35 0.55"]; w(2); st("T0")
    s += ["wheel 0.1"]; w(2); st("T1")
    s += ["burst 40 0.05 0 4 TB"]; w(2); st("T2")
    s += ["burst 30 -0.02 0 3 TC"]; w(2); st("T3")
    s += ["wheel 0 -1.5"]; w(2); st("T4")
    s += ["wheel 0 0.25"]; w(2); st("T5")
    # 12. AZERTY : les raccourcis par caractère, le ST par le même scancode que le GUI.
    s += ["select $4C4", "zoom 8"]; w(3); s += ["at 0.5 0.5"]; w(2)
    s += ["layout azerty"]; w(1); st("Y0")
    s += ["key slash"]; w(2); st("Y1")          # « = » de l'AZERTY Mac : zoom avant
    s += ["key equal"]; w(2); st("Y2")          # « - » de l'AZERTY Mac : zoom arrière
    s += ["key c"]; w(2); st("Y3")              # C au même endroit : efface, rien au ST
    s += ["key minus"]; w(3); st("Y4")          # « ) » : pas un raccourci, va au ST
    s += ["out"]; w(3); s += ["key q"]; w(4); st("Y5")   # A de l'AZERTY : scancode de « a »
    s += ["key 4"]; w(4); st("Y4DIGIT")
    s += ["key 5"]; w(4); st("Y5DIGIT")
    s += ["at 0.5 0.5"]; w(2); s += ["key ctrl+g"]; w(3); st("Y6"); s += ["key escape"]; w(3)
    s += ["layout azerty-pc"]; w(1); s += ["at 0.5 0.5"]; w(2); st("Y7")
    s += ["key equal"]; w(2); st("Y8")          # « = » de l'AZERTY PC : zoom avant
    s += ["key 6"]; w(2); st("Y9")              # « - » sur le 6 : zoom arrière
    s += ["out"]; w(3); s += ["key 6"]; w(4); st("Y6DIGIT")
    s += ["layout qwerty"]; w(1); s += ["out"]; w(3); s += ["key q"]; w(4); st("Y10")
    for key in range(1, 11):
        s += [f"key f{key}"]; w(4); st(f"STF{key}")
    # 13. Chaque bouton de la barre d'outils, cliqué à sa place (libellé ImGui).
    s += ["at 0.5 0.5"]; w(2)
    item("Cumulative"); click(); st("B1")
    item("Recent"); click(); st("B2")
    for k in "RWXM":
        item(f"{k}##kindchip"); click(); st(f"BK{k}")
        item(f"{k}##kindchip"); click(); st(f"BK{k}2")
    item("ROM"); click(); st("BR1"); item("ROM"); click(); st("BR2")
    item("Cart/IO"); click(); st("BC1"); item("Cart/IO"); click(); st("BC2")
    item("Fade"); st("BF0"); s += ["drag left 60 0 6"]; w(3); st("BF1")
    item("Fade"); s += ["drag left -60 0 6"]; w(3); st("BF2")
    item("Clear"); st("BX0"); click(); st("BX1")
    item("Freeze"); click(); st("BZ1"); item("Freeze"); click(); st("BZ2")
    s += ["select $4C4", "goto $FC0000"]; w(3); st("BN0")
    item("<"); click(); st("BN1"); item(">"); click(); st("BN2")
    item("Inspector"); click(); st("BI1"); item("Inspector"); click(); st("BI2")
    item("Row"); click(4); item("64"); click(4); st("BW1")
    item("Row"); click(4); item("512"); click(4); st("BW2")
    view = ["Region names", "Video memory marker", "Address 0 at the bottom", "Fill the window",
            "Trail of old accesses", "Glow of fresh accesses"]
    for i, label in enumerate(view):
        item("View"); click(4); item(label); click(4); st(f"BV{i}")
        item("View"); click(4); item(label); click(4); st(f"BV{i}b")
    item("View"); click(4); item("Symbols"); click(4); st("BVS")      # grisé sans symboles
    s += ["key escape"]; w(2)
    s += ["zoom 8"]; w(3); item("View"); click(4); item("Whole memory"); click(4); st("BVH")
    item("##heatgoto"); click(); st("BG0"); s += ["key primary+a", "type $FC0030", "key enter"]; w(4); st("BG")
    # Export → Save, par la saisie du chemin.
    item("Export"); click(4); st("BE0"); item("##heatexportpath"); click()
    s += ["key primary+a", f"type {export}"]; w(2); item("Save"); click(4); st("BE1")
    # Même nom : le popup demande d'abord l'écrasement (second clic sur Overwrite).
    item("Export"); click(4); item("##heatexportpath"); click()
    s += ["key primary+a", f"type {export}"]; w(2); item("Save"); click(4); st("BE2")
    item("Overwrite"); click(4); st("BE3")
    # Extension inconnue : refusée, rien n'est écrit, le popup reste ouvert.
    item("Export"); click(4); item("##heatexportpath"); click()
    s += ["key primary+a", f"type {export[:-4]}.jpg"]; w(2); item("Save"); click(4); st("BE4")
    item("Cancel"); click(4); st("BE5")
    # Infobulles : présence et texte.
    for label, tag in [("Recent", "TR"), ("M##kindchip", "TM"), ("Clear", "TX"), ("Export", "TE"), ("Fade", "TF"),
                       ("Row", "TW")]:
        item(label, 3); s.append(f"tip {tag}")
    # Inspecteur : boutons, onglets, lignes du classement, fermeture.
    s += ["mode cumulative"]; w(90); s += ["select $4BA"]; w(4)
    item("Memory view"); click(4); st("IM")
    item("Disassembly"); click(4); st("ID")
    for k, tab in enumerate(["Read", "Write", "Exec", "Master"]):
        if tab != "Read":
            item(f"heatinspector>@##hottabs/{tab}##hot{k}"); click(3); st(f"IT{tab}")
    item("heatinspector>@##hottabs/Read##hot0"); click(3); st("ITRead")
    item("*##hot0_0"); click(4); st("IH")
    item("code"); click(4); st("IC")
    item("*##closeinsp"); click(3); st("IX")
    s += ["opts inspector=1", "mode recent"]; w(4)
    # 14. Bouton central : sur l'écran ST il bascule la capture, sur la carte jamais.
    s += ["out"]; w(3); s += ["click middle"]; w(4); st("MC1"); s += ["click middle"]; w(4); st("MC2")
    s += ["at 0.5 0.5"]; w(3); s += ["click middle"]; w(4); st("MC3")
    # 15. Entrées physiques : une rafale par les rappels GLFW installés ne change rien.
    # La note de l'export (6 s à l'écran) doit être partie : sa ligne en moins change la
    # hauteur de la vue, donc le cadrage, entre les deux états comparés.
    s += ["select $4C4", "zoom 6"]; w(370); s += ["at 0.4 0.4"]; w(3); st("NZ0"); s += ["noise"]; w(5); st("NZ1")
    # 16. Ancrage, onglet caché, désancrage, redimensionnement.
    s += ["dock Configuration"]; w(6); st("DK1")
    s += ["tab Configuration"]; w(2); click(6); st("DK2")
    s += ["tab Memory Heatmap"]; w(2); click(6); st("DK3")
    s += ["appsize 980 720"]; w(10); st("DN2"); shot("narrow-docked")
    s += ["appsize 1280 860"]; w(10)
    s += ["float 0 30 700 800"]; w(6); st("DK4")
    s += ["select $4C4", "zoom 6"]; w(4); st("RZ0")
    for i, (ww, hh) in enumerate([(600, 700), (480, 640), (380, 560), (300, 480), (230, 400), (700, 230),
                                  (700, 160), (700, 800)]):
        s += [f"resize {ww} {hh}"]; w(4); st(f"RZ{i + 1}")
    s += ["resize 300 480"]; w(4); shot("narrow-float"); s += ["resize 700 800"]; w(4)
    # 17. Bouton central dans les MARGES de l'écran ST (hors de l'image, ligne d'aide
    #     comprise) : il capture la souris, comme sur l'image.
    s += ["stmargin"]; w(3); st("SM0"); s += ["click middle"]; w(4); st("SM1"); s += ["click middle"]; w(4); st("SM2")
    # 18. Touche tenue : l'appui décide. Une flèche tenue pour le ST ne déplace pas la
    #     sélection quand le pointeur entre dans la carte ; tenue pour la carte, elle
    #     n'arrive pas au ST quand le pointeur en sort.
    s += ["select $4C4", "zoom 8"]; w(3); s += ["out"]; w(3); st("KR0")
    s += ["keydown right"]; w(2); st("KR1"); s += ["at 0.5 0.5"]; w(3)
    s += ["keyrep right", "keyrep right", "keyrep right"]; w(2); st("KR2"); s += ["keyup right"]; w(2)
    s += ["at 0.5 0.5"]; w(3); st("KM0"); s += ["keydown right"]; w(2); st("KM1")
    s += ["keyrep right"]; w(2); st("KM2"); s += ["out"]; w(3)
    s += ["keyrep right", "keyrep right"]; w(2); st("KM3"); s += ["keyup right"]; w(3); st("KM4")
    # 19. Lueur : rien ne reste empilé sur les piles de matrices GL, aucune erreur ;
    #     puis plein écran (Alt+Entrée) : l'image n'est pas noire.
    s += ["mode recent", "opts glow=1 fill=1", "fit"]; w(4); s += ["at 0.5 0.5"]; w(2)
    s += ["gl GL0"]; w(60); s += ["gl GL1"]; w(60); s += ["gl GL2"]
    s += ["out"]; w(2); s += ["key alt+enter"]; w(40); s += ["lit FS"]; w(4)
    s += ["key alt+enter"]; w(40); s += ["lit BACK"]; w(4); s += ["gl GL3"]
    return s


def fnum(v: str) -> float:
    return float(v)


def parse(line: str) -> dict[str, str]:
    out: dict[str, str] = {}
    for tok in line.split(" "):
        if "=" in tok:
            k, v = tok.split("=", 1)
            out[k] = v
    return out


def checks(S: dict[str, dict[str, str]], T, D) -> list[tuple[str, bool]]:
    def f(tag, key):
        return fnum(S[tag][key])

    def pair(tag, key):
        a, b = S[tag][key].split(",")
        return fnum(a), fnum(b)

    def near(a, b, eps=1e-3):
        return abs(a - b) <= eps * max(1.0, abs(a), abs(b))

    r: list[tuple[str, bool]] = []
    add = lambda name, ok: r.append((name, bool(ok)))
    z0u, z1u = pair("Z0", "under"), pair("Z1", "under")
    add("wheel: zoom x1.25 per notch", near(f("Z1", "zoom"), f("Z0", "zoom") * 1.5625))
    add("wheel: the canvas point under the pointer does not move", near(z0u[0], z1u[0]) and near(z0u[1], z1u[1]))
    add("left drag: pan by the drag / scale",
        near(pair("PL", "pan")[0], pair("Z1", "pan")[0] + 100 / f("Z1", "sx"), 1e-2))
    add("middle drag: pan", near(pair("PM", "pan")[0], pair("PL", "pan")[0] - 80 / f("PL", "sx"), 1e-2))
    add("middle drag: the mouse is NOT captured by the ST", S["PM"]["captured"] == "0")
    add("click selects the cell under the pointer", S["CL"]["sel"] == "$0004C4")
    add("right arrow: next cell", S["AR"]["sel"] == "$0004C6")
    add("up arrow (address 0 at the bottom): next row", S["AU"]["sel"] == "$0008C6")
    add("Escape: no selection", S["ES"]["sel"] == "-")
    add("menu Copy address: clipboard", S["MC"]["clip"] == "$0004C4")
    add("menu Break on execute: armed, and in the Debugger's list",
        S["MB"]["bp"] == "1" and S["MB"]["bl"] == "1" and S["MB"]["blkind"] == "x")
    add("menu Break on execute (checked): removed from the engine and the list",
        S["MB2"]["bp"] == "0" and S["MB2"]["bl"] == "0")
    add("menu Break on read: one read range watchpoint, one list entry",
        S["MWR"]["wr"] == "1" and S["MWR"]["wrkind"] == "1" and S["MWR"]["wp"] == "0"
        and S["MWR"]["bl"] == "1" and S["MWR"]["blkind"] == "r")
    add("menu Break on write: same range, kind changed, still one entry",
        S["MWW"]["wr"] == "1" and S["MWW"]["wrkind"] == "2" and S["MWW"]["bl"] == "1" and S["MWW"]["blkind"] == "w")
    add("menu Break on write (checked): removed", S["MW0"]["wr"] == "0" and S["MW0"]["bl"] == "0")
    add("menu Add to Watch: one more Watch line, the Watch window shown",
        int(S["MA"]["watch"]) == int(S["MA0"]["watch"]) + 1 and S["MA"]["watchwin"] == "1")
    add("menu Show in memory view: marked word", S["MM"]["mark"] == "$0004C4/2" and S["MM"]["hex"] == "$000480")
    add("menu Show in disassembly: code at the cell", S["MD"]["dbg"] == "addr" and S["MD"]["view"] == "$0004C4")
    add("the Debugger opens below the ST screen, not over it (map floated off its node)", S["MD"]["dbgcentral"] == "0")
    add("menu Zoom to this cell: selected, remembered", S["MZ"]["sel"] == "$0004C4" and int(S["MZ"]["nav"].split("/")[0]) >= 1)
    add("Shift+drag: a range from the pressed cell", S["SR"]["range"].startswith("$0004C4-"))
    add("menu The range/Break on write: ONE range watchpoint, write, in the list",
        S["SWW"]["wr"] == "1" and S["SWW"]["wrkind"] == "2" and S["SWW"]["bl"] == "1" and S["SWW"]["blkind"] == "w")
    add("menu The range/Break on read or write", S["SWB"]["wr"] == "1" and S["SWB"]["wrkind"] == "3"
        and S["SWB"]["bl"] == "1" and S["SWB"]["blkind"] == "b")
    add("Debugger list: the range removed by its own button", S["SWD"]["wr"] == "0" and S["SWD"]["bl"] == "0")
    add("inspector R/W/Off buttons, through the list",
        S["IWR"]["wrkind"] == "1" and S["IWW"]["wrkind"] == "2" and S["IWW"]["blkind"] == "w"
        and S["IW0"]["wr"] == "0" and S["IW0"]["bl"] == "0")
    add("Escape: the range goes first", S["SE"]["range"] == "-")
    add("+ zooms in x1.5", near(f("P1", "zoom"), min(64.0, f("P0", "zoom") * 1.5)))
    add("- zooms back", near(f("P2", "zoom"), f("P0", "zoom")))
    add("Ctrl+G, typed address, Enter: selected", S["G1"]["sel"] == "$FC0030")
    add("Ctrl+G: the jump is remembered", int(S["G1"]["nav"].split("/")[0]) == int(S["G0"]["nav"].split("/")[0]) + 1)
    # Ctrl part au ST à l'appui (rien ne dit encore qu'un G suivra) ; G, la saisie et
    # Entrée, non.
    add("Ctrl+G, typing, Enter: only the Ctrl key reached the ST",
        int(S["G1"]["stkeys"]) == int(S["G0"]["stkeys"]) + 1)
    add("Alt+Left: back to the cell before the jump", S["H1"]["sel"] == "$0004C4")
    add("Alt+Right: forward again", S["H2"]["sel"] == "$FC0030")
    add("double-click in the void: whole memory", S["D0"]["fit"] == "0" and S["D0"]["hover"] == "-" and S["D1"]["fit"] == "1")
    add("minimap shown when zoomed", S["M0"]["mini"] == "1")
    add("minimap click: the view moves", S["M1"]["pan"] != S["M0"]["pan"])
    add("minimap drag: the view follows", S["M2"]["pan"] != S["M1"]["pan"])
    add("minimap button: hidden, then shown", S["M3"]["minimap"] == "0" and S["M4"]["minimap"] == "1")
    add("pointer off the map: a key reaches the ST", int(S["K1"]["stkeys"]) == int(S["K0"]["stkeys"]) + 1)
    add("... and the ST read the IKBD byte ($FFFC02 read count rose)", int(S["K1"]["acia"]) > int(S["K0"]["acia"]))
    add("pointer on the map: a non-shortcut key still reaches the ST",
        int(S["K2"]["stkeys"]) == int(S["K1"]["stkeys"]) + 1)
    add("pointer on the map: C clears the map", int(S["K3"]["epoch"]) == int(S["K2"]["epoch"]) + 1)
    add("pointer on the map: C does not reach the ST", S["K3"]["stkeys"] == S["K2"]["stkeys"])
    add("Ctrl+G window focused, pointer elsewhere: only Ctrl reaches the ST",
        int(S["F1"]["stkeys"]) == int(S["F0"]["stkeys"]) + 1 and S["F1"]["wantkbd"] == "1")
    add("Escape leaves the Go to field, keyboard back to the ST", S["F2"]["wantkbd"] == "0")
    r += checks_more(S, T, D)
    return r


def opt(S, tag):
    """opt=C<cum>S<show>F<fade>W<row>:<12 bascules> (cf. optCode, HeatMapHarness.cpp)."""
    v = S[tag]["opt"]
    head, flags = v.split(":")
    m = re.match(r"C(\d)S(\d+)F(\d+)W(\d+)", head)
    names = ["tt", "rom", "cartio", "regions", "symbols", "video", "bottom", "fill", "trail", "glow", "insp", "mini"]
    d = {"cum": int(m.group(1)), "show": int(m.group(2)), "fade": int(m.group(3)), "row": int(m.group(4))}
    d.update({n: int(c) for n, c in zip(names, flags)})
    return d


def checks_more(S, T, D) -> list[tuple[str, bool]]:
    def f(tag, key):
        return fnum(S[tag][key])

    def pair(tag, key):
        a, b = S[tag][key].split(",")
        return fnum(a), fnum(b)

    def near(a, b, eps=1e-3):
        return abs(a - b) <= eps * max(1.0, abs(a), abs(b))

    r: list[tuple[str, bool]] = []
    add = lambda name, ok: r.append((name, bool(ok)))
    # Trackpad.
    add("wheel 0.1: fractional zoom (x1.25^0.1)", near(f("T1", "zoom"), f("T0", "zoom") * 1.25 ** 0.1))
    add("burst of 40 x 0.05 over 10 frames: zoom x1.25^2", near(f("T2", "zoom"), f("T1", "zoom") * 1.25 ** 2.0))
    tb = [S[k] for k in sorted((k for k in S if k.startswith("TB.")), key=lambda k: int(k.split(".")[1]))]
    zs = [fnum(x["zoom"]) for x in tb]
    add("burst: zoom grows at every frame, no jump (each step x1.25^0.2)",
        len(zs) == 10 and all(near(b, a * 1.25 ** 0.2) for a, b in zip([f("T1", "zoom")] + zs, zs)))
    u0 = pair("T0", "under")
    add("burst: the canvas point under the pointer never moves",
        all(near(fnum(x["under"].split(",")[0]), u0[0]) and near(fnum(x["under"].split(",")[1]), u0[1]) for x in tb))
    add("reverse burst: zoom back by x1.25^-0.6", near(f("T3", "zoom"), f("T2", "zoom") * 1.25 ** -0.6))
    add("horizontal wheel: pans, does not zoom",
        near(f("T4", "zoom"), f("T3", "zoom")) and near(pair("T4", "pan")[0], pair("T3", "pan")[0] + 1.5 * 48 / f("T3", "sx"), 1e-2)
        and near(pair("T4", "pan")[1], pair("T3", "pan")[1]))
    add("fractional horizontal wheel", near(pair("T5", "pan")[0], pair("T4", "pan")[0] - 0.25 * 48 / f("T4", "sx"), 1e-2))
    # AZERTY.
    add("AZERTY Mac: '=' key (US slash place) zooms in", near(f("Y1", "zoom"), min(64.0, f("Y0", "zoom") * 1.5)))
    add("AZERTY Mac: '-' key (US equal place) zooms out", near(f("Y2", "zoom"), f("Y0", "zoom")))
    add("AZERTY: C clears the map, nothing to the ST",
        int(S["Y3"]["epoch"]) == int(S["Y2"]["epoch"]) + 1 and S["Y3"]["stkeys"] == S["Y2"]["stkeys"])
    add("AZERTY: ')' is not a shortcut, it reaches the ST", int(S["Y4"]["stkeys"]) == int(S["Y3"]["stkeys"]) + 1
        and near(f("Y4", "zoom"), f("Y2", "zoom")))
    add("AZERTY: A key (US Q place) gives the ST the scancode of 'a' ($1E)", S["Y5"]["stsc"] == "$1E")
    add("AZERTY Mac: 4 and 5 give the ST the number-row scancodes ($05 and $06)",
        S["Y4DIGIT"]["stsc"] == "$05" and S["Y5DIGIT"]["stsc"] == "$06")
    add("AZERTY: Ctrl+G opens Go to", S["Y6"]["wantkbd"] == "1")
    add("AZERTY PC: '=' zooms in", near(f("Y8", "zoom"), min(64.0, f("Y7", "zoom") * 1.5)))
    add("AZERTY PC: '-' on the 6 zooms out", near(f("Y9", "zoom"), f("Y7", "zoom")))
    add("AZERTY PC: 6 outside the map gives the ST the scancode of 6 ($07)", S["Y6DIGIT"]["stsc"] == "$07")
    add("QWERTY again: Q key gives $10", S["Y10"]["stsc"] == "$10")
    add("F1–F10 reach the ST without a modifier",
        all(S[f"STF{key}"]["stsc"] == f"${0x3A + key:02X}" for key in range(1, 11)))
    # Barre d'outils.
    add("click Cumulative / Recent", opt(S, "B1")["cum"] == 1 and opt(S, "B2")["cum"] == 0)
    for i, k in enumerate("RWXM"):
        add(f"click chip {k}: hide then show", opt(S, f"BK{k}")["show"] == 15 ^ (1 << i) and opt(S, f"BK{k}2")["show"] == 15)
    add("click ROM twice", opt(S, "BR1")["rom"] == 0 and opt(S, "BR2")["rom"] == 1)
    add("click Cart/IO twice", opt(S, "BC1")["cartio"] == 0 and opt(S, "BC2")["cartio"] == 1)
    add("drag the Fade slider: right raises, left lowers",
        opt(S, "BF1")["fade"] > opt(S, "BF0")["fade"] and opt(S, "BF2")["fade"] < opt(S, "BF1")["fade"])
    add("click Clear", int(S["BX1"]["epoch"]) == int(S["BX0"]["epoch"]) + 1)
    add("click Freeze, again", S["BZ1"]["frozen"] == "1" and S["BZ2"]["frozen"] == "0")
    add("click < and >", S["BN1"]["sel"] == "$0004C4" and S["BN2"]["sel"] == "$FC0000")
    add("click Inspector twice", opt(S, "BI1")["insp"] == 0 and opt(S, "BI2")["insp"] == 1)
    add("Row combo: 64, then 512", opt(S, "BW1")["row"] == 64 and opt(S, "BW2")["row"] == 512)
    for i, key in enumerate(["regions", "video", "bottom", "fill", "trail", "glow"]):
        add(f"View menu: {key} toggled and back", opt(S, f"BV{i}")[key] != opt(S, f"BV{i}b")[key])
    add("View menu: Symbols greyed without a symbol table", opt(S, "BVS")["symbols"] == 1)
    add("View menu: Whole memory", S["BVH"]["fit"] == "1")
    add("Go to field: typed address, Enter", S["BG"]["sel"] == "$FC0030")
    add("Export popup opened", S["BE0"]["popup"] == "1")
    add("Export -> Save wrote a PNG and closed the popup", D.get("png_ok", False) and S["BE1"]["popup"] == "0")
    add("Export onto an existing file: Save asks first (popup stays open)", S["BE2"]["popup"] == "1")
    add("... Overwrite replaces it", S["BE3"]["popup"] == "0" and D.get("png_overwritten", False))
    add("Export with an unknown extension (.jpg): refused, nothing written",
        S["BE4"]["popup"] == "1" and not D.get("jpg_written", True) and S["BE5"]["popup"] == "0")
    for tag, want in [("TR", "Brightness = how recently"), ("TM", "Bus master"), ("TX", "Forget every recorded access"),
                      ("TE", "PNG image"), ("TF", "Recent mode"), ("TW", "Words per row")]:
        t = T.get(tag, (99, ""))
        add(f"tooltip {tag}: shown on hover ('{want}')", t[0] <= 3 and want in t[1])
    add("inspector Memory view", S["IM"]["mark"].startswith("$0004BA"))
    add("inspector Disassembly", S["ID"]["dbg"] == "addr" and S["ID"]["view"] == "$0004BA")
    add("inspector tabs clicked: each one opens its list",
        all(S[f"IT{t}"]["hottab"] == str(k) for k, t in enumerate(["Read", "Write", "Exec", "Master"])))
    add("inspector Most accessed row: jumps there", S["IH"]["sel"] != "-")
    add("inspector code button: disassembly at the reader", S["IC"]["dbg"] == "addr")
    add("inspector close button", opt(S, "IX")["insp"] == 0)
    # Bouton central.
    add("middle button over the ST screen: capture on, then off", S["MC1"]["captured"] == "1" and S["MC2"]["captured"] == "0")
    add("middle button over the map: no capture", S["MC3"]["captured"] == "0")
    # Entrées physiques.
    keys = ["zoom", "pan", "sel", "hover", "stkeys", "captured", "epoch", "ptr", "viewsz"]
    moved = [f"{k}: {S['NZ0'][k]} -> {S['NZ1'][k]}" for k in keys if S["NZ0"][k] != S["NZ1"][k]]
    add("physical noise through the installed GLFW callbacks changes nothing"
        + (f" ({'; '.join(moved)})" if moved else ""), not moved and D.get("noise") == "dropped")
    # Ancrage.
    add("dock with Configuration: docked", S["DK1"]["docked"] == "1")
    add("tab hidden behind Configuration: not drawn, recorder detached",
        S["DK2"]["drawn"] == "0" and S["DK2"]["attached"] == "0")
    add("tab back: drawn, attached, map cleared on return",
        S["DK3"]["drawn"] == "1" and S["DK3"]["attached"] == "1" and int(S["DK3"]["epoch"]) > int(S["DK1"]["epoch"]))
    add("float again: undocked", S["DK4"]["docked"] == "0")
    c0 = pair("RZ0", "centre")
    ok_c = all(near(pair(f"RZ{i}", "centre")[0], c0[0], 1e-2) and near(pair(f"RZ{i}", "centre")[1], c0[1], 2e-2)
               for i in range(1, 9))
    add("resize by steps: the view keeps its centre", ok_c)
    add("resize: toolbar items never overlap", all(S[f"RZ{i}"]["tbover"] == "0" for i in range(0, 9)))
    add("resize: toolbar never runs past the right edge", all(S[f"RZ{i}"]["tbclip"] == "0" for i in range(0, 9)))
    add("very narrow / very low: still drawn and attached",
        all(S[f"RZ{i}"]["drawn"] == "1" and S[f"RZ{i}"]["attached"] == "1" for i in range(1, 9)))
    add("docked in a narrow node, app window shrunk: drawn, attached, toolbar clean",
        S["DN2"]["docked"] == "1" and S["DN2"]["drawn"] == "1" and S["DN2"]["attached"] == "1"
        and S["DN2"]["tbover"] == "0" and S["DN2"]["tbclip"] == "0")
    # Marges de l'écran ST.
    add("middle button in the ST screen margins (outside the image): capture on, then off",
        S["SM0"]["stwin"] == "1" and S["SM0"]["captured"] == "0" and S["SM1"]["captured"] == "1"
        and S["SM2"]["captured"] == "0")
    # Touche tenue.
    add("arrow held for the ST: its repeats never move the map selection",
        S["KR1"]["stkeys"] == str(int(S["KR0"]["stkeys"]) + 1) and S["KR2"]["sel"] == S["KR0"]["sel"])
    add("arrow held for the map: moves, repeats move, nothing reaches the ST",
        S["KM1"]["sel"] != S["KM0"]["sel"] and S["KM2"]["sel"] != S["KM1"]["sel"]
        and S["KM4"]["stkeys"] == S["KM0"]["stkeys"])
    add("arrow held for the map, pointer gone: repeats neither move it nor reach the ST",
        S["KM3"]["sel"] == S["KM2"]["sel"] and S["KM3"]["stkeys"] == S["KM2"]["stkeys"])
    # Lueur, piles GL, plein écran.
    gl = D.get("gl", {})
    add("glow: GL matrix stacks stay at depth 1, no GL error (GL0..GL3)",
        all(t in gl for t in ("GL0", "GL1", "GL2", "GL3"))
        and all(gl[t] == (1, 1, 0) for t in ("GL0", "GL1", "GL2", "GL3")))
    lit = D.get("lit", {})
    add(f"full screen after the map (Alt+Enter): the image is not black {lit.get('FS')}",
        "FS" in lit and lit["FS"][2] == 1 and lit["FS"][0] > 0.05 * lit["FS"][1])
    add("back from full screen: windowed again, image drawn",
        "BACK" in lit and lit["BACK"][2] == 0 and lit["BACK"][0] > 0.05 * lit["BACK"][1])
    return r


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0] if __doc__ else None)
    ap.add_argument("--gui", default=str(ROOT / "build" / "neost"))
    ap.add_argument("--rom", default="roms/etos192us.img")
    ap.add_argument("--shots", default=None, help="dossier des captures (PPM) des étapes clés")
    ap.add_argument("--dock-log", action="store_true", help="imprime chaque changement d'ancrage (dockwatch)")
    ap.add_argument("--log", default=None, help="copie du journal brut du GUI (stderr) dans ce fichier")
    a = ap.parse_args()
    if not Path(a.gui).is_file():
        print(f"ÉCHEC : {a.gui} absent (construire la cible neost)")
        return 2
    if a.shots:
        Path(a.shots).mkdir(parents=True, exist_ok=True)
    tmp = tempfile.TemporaryDirectory(prefix="neost-heat-export-")
    export = str(Path(tmp.name) / "export.png")
    cmds = scenario(str(Path(a.shots).resolve()) if a.shots else None, export)
    args = [a.gui, a.rom, "--no-config", "--run-frames", "8000", "--heat-at", "1", "dockwatch on",
            "--heat-at", "5", "open", "--heat-at", "40", "float 0 30 700 800",
            "--heat-at", "60", "opts inspector=1 minimap=1 fill=1"]
    for c in cmds:
        args += ["--heat-at", str(START), c]
    states: dict[str, dict[str, str]] = {}
    tips: dict[str, tuple[int, str]] = {}
    diag: dict[str, object] = {}
    docks: list[str] = []
    failures: list[str] = []
    notes: list[str] = []
    with tempfile.TemporaryDirectory(prefix="neost-heat-gestures-") as cfg:
        env = dict(os.environ, XDG_CONFIG_HOME=cfg)
        p = subprocess.Popen(args, cwd=ROOT, env=env, stderr=subprocess.PIPE, stdout=subprocess.DEVNULL, text=True)
        assert p.stderr is not None
        raw = open(a.log, "w") if a.log else None
        for line in p.stderr:
            if raw:
                raw.write(line)
            line = line.rstrip("\n")
            if "script FAILED" in line:
                failures.append(line)
            if line.startswith("[heatmap] Map "):
                notes.append(line)
            mt = TIP_RE.search(line)
            if mt:
                tips[mt.group(1)] = (int(mt.group(2)), mt.group(3))
            mg = GL_RE.search(line)
            if mg:
                diag.setdefault("gl", {})[mg.group(1)] = (int(mg.group(2)), int(mg.group(3)), int(mg.group(4)))
            ml = LIT_RE.search(line)
            if ml:
                diag.setdefault("lit", {})[ml.group(1)] = (int(ml.group(2)), int(ml.group(3)), int(ml.group(4)))
            if "[heatmap] noise:" in line:
                diag["noise"] = "dropped" if "dropped" in line else "delivered"
            if "[heatmap] dock frame=" in line:
                docks.append(line)
            m = STATE_RE.search(line)
            if m:
                states[m.group(1)] = parse(m.group(2))
                if m.group(1) == "END":
                    p.terminate()
                    break
        if raw:
            raw.close()
        try:
            p.wait(timeout=60)
        except subprocess.TimeoutExpired:
            p.kill()
    try:
        data = Path(export).read_bytes()
        diag["png_ok"] = data[:8] == b"\x89PNG\r\n\x1a\n" and len(data) > 1000
    except OSError:
        diag["png_ok"] = False
    diag["png_overwritten"] = bool(diag["png_ok"]) and any("Map overwritten:" in x for x in notes)
    diag["jpg_written"] = Path(export[:-4] + ".jpg").exists()
    tmp.cleanup()
    if a.dock_log:
        for d in docks:
            print(d)
    if "END" not in states:
        print("ÉCHEC : le scénario ne s'est pas terminé (état END absent)")
        return 1
    ok = True
    for f in failures:
        print(f"ÉCHEC du harnais : {f}")
        ok = False
    for name, good in checks(states, tips, diag):
        print(f"{'OK   ' if good else 'ÉCHEC'} {name}")
        ok = ok and good
    print("OK : tous les gestes vérifiés." if ok else "ÉCHEC : au moins un geste.")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
