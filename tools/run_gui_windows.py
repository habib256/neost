#!/usr/bin/env python3
"""Fenêtres d'information, palette de commandes et dispositions du GUI, pilotées à la souris et au clavier.

Le harnais --heat-at clique chaque élément à sa place, par son libellé ; un élément introuvable fait échouer le
script. Vérifie donc qu'une action trouvée a son effet : la ROM choisie est chargée, un niveau basculé propose
le retour, un accent change sans casser la trame.

  python3 tools/run_gui_windows.py [build/neost] [--only NOM]

(c) 2026 VERHILLE Arnaud — projet NeoST. Outil de test (domaine public).
"""
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ROM = "roms/etos256fr.img"


def dwarf_elf(base):
    """ELF 68000 minimal : symbole « my_vbl » à BASE et des lignes DWARF 3 de « src/fx.c » (10 à BASE, 12 à BASE+8)."""
    import struct
    shstr = b"\0.shstrtab\0.strtab\0.symtab\0.debug_line\0"
    strtab = b"\0my_vbl\0"
    symtab = bytes(16) + struct.pack(">IIIBBH", 1, base, 10, 0x12, 0, 1)
    header = bytes([2, 1, 0xFB, 14, 13, 0, 1, 1, 1, 1, 0, 0, 0, 1, 0, 0, 1]) + b"src\0\0" + b"fx.c\0\x01\0\0\0"
    program = (b"\0\x05\x02" + struct.pack(">I", base) + b"\x03\x09\x01"   # $BASE ligne 10
               + b"\x02\x04\x03\x02\x01"                                    # +8 octets, ligne 12
               + b"\x02\x01\0\x01\x01")                                     # fin à +10
    body = struct.pack(">HI", 3, len(header)) + header + program
    line = struct.pack(">I", len(body)) + body
    head = bytes([0x7F, ord("E"), ord("L"), ord("F"), 1, 2, 1]) + bytes(9)
    offs, data = [], b""
    for blob in (shstr, strtab, symtab, line):
        while (52 + len(data)) % 4:
            data += b"\0"
        offs.append(52 + len(data))
        data += blob
    while (52 + len(data)) % 4:
        data += b"\0"
    shoff = 52 + len(data)
    elf = head + struct.pack(">HHIIIIIHHHHHH", 2, 4, 1, base, 0, shoff, 0, 52, 0, 0, 40, 5, 1) + data
    def sh(name, typ, off, size, link, ent):
        return struct.pack(">IIIIIIIIII", name, typ, 0, 0, off, size, link, 0, 1, ent)
    elf += sh(0, 0, 0, 0, 0, 0) + sh(1, 3, offs[0], len(shstr), 0, 0) + sh(11, 3, offs[1], len(strtab), 0, 0)
    elf += sh(19, 2, offs[2], len(symtab), 2, 16) + sh(27, 1, offs[3], len(line), 0, 0)
    return elf


def elf_section(elf, name):
    """Contenu d'une section d'un ELF 32 bits gros-boutiste (en-tête System V)."""
    import struct
    shoff, = struct.unpack_from(">I", elf, 32)
    shentsize, shnum, shstrndx = struct.unpack_from(">HHH", elf, 46)
    sections = [struct.unpack_from(">IIIIII", elf, shoff + k * shentsize) for k in range(shnum)]
    names_at = sections[shstrndx][4]
    for sh_name, _type, _flags, _addr, offset, size in sections:
        if elf[names_at + sh_name:].split(b"\0", 1)[0].decode() == name:
            return elf[offset:offset + size]
    raise ValueError(f"section {name} absente")


def palette(text):
    """Ouvre la palette, tape, valide : Ctrl+Alt+K vient du rappel clavier du GUI."""
    return ["key ctrl+alt+k", "wait 4", f"type {text}", "wait 3", "key enter", "wait 6"]


def click(item):
    return [f"item {item}", "wait 2", "click left", "wait 6"]


def wake_setting(reopen=False):
    """Page Machine de la configuration, par sa recherche : « Video wake state ».

    Avec un neost.cfg lu, la configuration est déjà ouverte (onglet caché) : la refermer puis la rouvrir.
    """
    return (palette("close configuration") if reopen else []) + palette("open configuration") + ["item Configuration>##cfgsearch", "wait 2", "click left", "wait 2",
                                            "key ctrl+a", "type wake state", "wait 4"] + click("Video wake state")


OPEN_PADLOCK = "Disk Library>\uf3c1###WriteProtect"
# Éditeur de dessin : le pointeur au départ du trait, en haut à gauche du centre de l'image.
PAINT_SEEK = ["item Paint editor>##canvas", "wait 2", "drag middle -100 -60 5", "wait 2"]
SHAPES = ["NTSC television (1.22)", "4:3 (1.33)", "PAL television (1.47)", "In between (1.50)", "Square pixels (1.60)",
          "Wide 16:9 (1.78)", "Atari SC1224 monitor (1.40)"]
CLOSED_PADLOCK = "Disk Library>\uf023###WriteProtect"
CASES = {
    # nom : (ROM de départ, commandes, textes attendus sur stderr, textes interdits)
    "palette-rom-use": (palette("open roms") + ["item ROMs>##romfilter", "wait 2", "click left", "wait 3",
                                                "type 256 KB USA", "wait 4"] + click("ROMs>Use") + ["wait 10"],
                        ["etos256us.img", "live reconfigure"], []),
    "levels-fast-floppy": (palette("open emulation levels") + ["item levels>##levelfilter", "wait 2", "click left",
                                                               "wait 3", "type WD1772", "wait 4"]
                           + click("levels>Switch to H1") + ["item levels>Switch to L1", "wait 2"], [], []),
    "palette-keyboard-window": (palette("open atari keyboard") + ["inwin Keyboard", "wait 2"], [], []),
    "layouts": (palette("debug layout") + ["inwin Debugger", "wait 2"] + palette("music layout")
                + ["inwin Keyboard", "wait 2"] + palette("play layout") + ["inwin Disk", "wait 2"], [], []),
    # Disposition personnelle : enregistrée sous un nom, rappelée depuis une autre, puis « Previous layout ».
    "layouts-personal": (palette("debug layout") + ["inwin Debugger", "wait 2"] + palette("save layout as")
                         + ["inwin Save layout", "wait 2", "type My debug", "wait 2", "key enter", "wait 6"]
                         + palette("play layout") + ["inwin Disk", "wait 2"] + palette("my debug")
                         + ["inwin Debugger", "wait 2"] + palette("previous layout") + ["inwin Disk", "wait 2"],
                        ["[layout] saved 'My debug'", "[layout] applied 'My debug'", "[layout] previous layout"],
                        ["[layout] FAILED"]),
    # Démarrage en débogage : état, symboles, binaire injecté (vecteur VBL et routine), point d'arrêt sur un
    # symbole, départ à l'arrêt ; on repart, l'arrêt tombe dans la routine injectée ; on efface et on repart.
    "debugger-launch": (["wait 10", "state launched", "key ctrl+alt+p", "wait 20"] + click("Debugger>Clear all")
                        + ["key ctrl+alt+p", "wait 5"],
                        ["[debugger] state restored from", "[debugger] symbols: 1 loaded",
                         "[debugger] loaded 4 bytes at $000070", "[debugger] loaded 10 bytes at $030000",
                         "[debugger] breakpoint at $030000 (my_vbl)", "[debugger] started paused at pc=$",
                         "[debugger] stop pc=$030000"], ["[debugger] state refused"]),
    # Inspecteur du faisceau : à l'arrêt, ligne suivante, trame suivante, VBL, puis « Run to this beam position »
    # par le clic droit sur l'image ; chaque course s'arrête au point visé.
    "beam-inspector": (palette("beam inspector") + ["wait 20", "key ctrl+alt+p", "wait 6"]
                       + click("Beam inspector>Next line") + click("Beam inspector>Next frame")
                       + click("Beam inspector>Next VBL")
                       + ["inwin Beam inspector 0.3 0.5", "wait 3", "click right", "wait 4"]
                       + click("Run to this beam position") + ["key ctrl+alt+p", "wait 5"],
                       ["[beam] next line ->", "[beam] next frame ->", "[beam] next vbl ->", "[beam] run to ->"],
                       ["[beam] stop (breakpoint", "[beam] stop (watchpoint", "Beam run stopped"]),
    "accent-and-thanks": (palette("accent amber") + palette("open thank") + ["item thanks>##roll", "wait 2",
                                                                            "click left", "wait 4"], [], []),
    "configuration-interface": (palette("interface accent") + click("Configuration>Red (Fuji)")
                                + click("Configuration>100 %"), [], []),
    "workstation": (palette("workstation") + click("Configuration>NatFeats") +
                    click("Configuration>fVDI virtual display") +
                    click("Configuration>*Apply and restart") +
                    ["item Configuration>Mount HostFS at P:", "wait 2"],
                    ["[workstation] settings applied; restarting machine"], []),
    "workstation-hostfs": (palette("workstation") + click("Configuration>Mount HostFS at P:") +
                           click("Configuration>##hostfs-directory") + ["type {hostfs}", "wait 4"] +
                           click("Configuration>*Apply and restart") +
                           click("Configuration>Allow HostFS writes") +
                           click("Configuration>*Apply and restart"),
                           ["[workstation] HostFS on P: (read-only)", "[workstation] HostFS on P: (read/write)"], []),
    "workstation-model-menu": (palette("1440x900 ocean") + ["inwin Install Workstation", "wait 2"] +
                               click("Install Workstation>Copy install command") +
                               click("Install Workstation>Close") +
                               palette("1920x1080 graphite") + ["inwin Install Workstation", "wait 2"] +
                               click("Install Workstation>Close"),
                               ["[workstation] ws-ocean: not installed", "[workstation] ws-graphite: not installed"],
                               ["[main] model ws-"]),
    "escape-closes-palette": (["key ctrl+alt+k", "wait 4", "type zzz", "wait 3", "key escape", "wait 4"]
                              + palette("open about") + ["item about>*Copy for a bug report", "wait 2"], [], []),
    "open-and-start": (["key ctrl+alt+o", "wait 10"], ["[open]", "opened_a.msa"], ["No file chooser"]),
    "states-and-screenshot": (palette("state in slot 2") + palette("from slot 2") + palette("from slot 7")
                              + ["key ctrl+alt+s", "wait 4"] + palette("open saved states")
                              + click("states>*Save in 2") + ["inwin Replace", "wait 2"]
                              + click("Replace a state>Save over it") + palette("open messages")
                              + ["item messages>Clear", "wait 2"],
                              ["save OK", "load OK", "This slot is empty", "[shot]"], []),
    "welcome-demo": (palette("open welcome") + click("welcome>*The Cuddly Demos") + ["wait 20"],
                     ["model 1040st: st, 1m, etos192uk.img"], []),
    # Disposition d'un paquet : disks/ à plat, la Megademo sous son nom livré (packaging/stage_free_data.sh).
    "welcome-megademo": (palette("open welcome") + click("welcome>*NeoST Megademo") + ["frame 1400", "shot {tmp}/megademo-"],
                         ["model 1040st: st, 1m, etos192uk.img"], []),
    # Un état fait sur le modèle de départ, rechargé depuis une Mega STE : refusé, puis accepté machine refaite.
    "state-from-another-machine": (palette("state in slot 4") + palette("mega ste") + ["wait 30"] + palette("from slot 4")
                                   + click("Another machine>Switch and load") + ["wait 20"],
                                   ["model megaste", "slot 4 needs another setup", "load OK"], []),
    "record-video": (["key ctrl+alt+v", "wait 120", "key ctrl+alt+v", "wait 6"], ["[rec] saved"], []),
    "find-a-setting": (palette("open configuration") + ["item Configuration>##cfgsearch", "wait 2", "click left", "wait 2",
                                                        "type scanlines", "wait 4"] + click("CRT look")
                       + ["item Configuration>*Auto zoom", "wait 2"], [], []),
    "rewind-timeline": (palette("open rewind") + click("rewind>Keep the last moments in memory") + ["wait 260",
                        "item rewind>##timeline", "wait 3", "click left", "wait 6"], ["[rewind] Back"], []),
    # À l'arrêt l'émulation n'avance plus, seules les trames de l'interface comptent : le script finit par la reprise.
    "memory-find": (palette("open memory") + click("Memory (hex)>##memfind")
                    + ["type ????", "wait 3", "key enter", "wait 4", "state first-match"]
                    + click("Memory (hex)>Find next"),
                    ["mark=$000000/2", "mark=$000001/2"], []),
    "debugger-margin": (palette("debug layout") + ["wait 30", "key ctrl+alt+p", "wait 5", "key ctrl+alt+n", "wait 5",
                        "item Debugger>Step Over", "wait 2", "item Debugger>Step Out", "wait 2", "item ##margin", "wait 2", "click left", "wait 3", "click left", "wait 3", "key ctrl+alt+p", "wait 5"],
                        [], []),
    "debugger-condition": (palette("debug layout") + ["wait 30", "key ctrl+alt+p", "wait 5",
                            "item ##margin", "wait 2", "click right", "wait 3"]
                           + click("Stop here if...") + click("Breakpoint condition>Hex value (unsigned)")
                           + ["key ctrl+a", "type 2A", "wait 3"] + click("Breakpoint condition>Apply")
                           + ["state condition-applied", "item ##margin", "wait 2", "click right", "wait 3"]
                           + click("Breakpoint condition...") + click("Breakpoint condition>Remove condition")
                           + ["state condition-removed"] + click("##margin") + ["key ctrl+alt+p", "wait 5"],
                           ["state condition-applied", "bp=1 bpcond=1", "bp=1 bpcond=0"], []),
    # Touches du débogueur : écran au premier plan, Espace, F7 et Tab vont à l'Atari ; à l'arrêt le
    # débogueur prend le focus, centre le PC, et les mêmes touches pilotent le pas à pas sans rien
    # envoyer à l'Atari. Puis le ralenti (Ctrl+Alt+L) aller et retour. Vérifié par debugger_checks.
    "debugger-keys": (palette("debug layout") + ["wait 30", "stmargin", "wait 2", "click left", "wait 3",
                      "state screen-before", "key space", "wait 3", "key f7", "wait 3", "key tab", "wait 3",
                      "state screen-after", "key ctrl+alt+p", "wait 6", "state dbg-paused", "key space", "wait 4",
                      "key f8", "wait 4", "key shift+space", "wait 8", "key down", "wait 3", "key up", "wait 3",
                      "key tab", "wait 3", "state dbg-keys", "key ctrl+alt+l", "wait 4", "key ctrl+alt+l", "wait 4",
                      "key ctrl+alt+p", "wait 5"],
                      ["[debugger] key Space or F7", "[debugger] key Ctrl+Space or F8", "[debugger] key Shift+Space",
                       "[debugger] key Down", "[debugger] key Up", "[debugger] key Tab", "[speed] 10%", "[speed] 100%"],
                      []),
    # Liste unique des points d'arrêt : clic droit sur une ligne, « Break on write », « Add to Watch » ;
    # l'entrée désactivée quitte le moteur (wr=0) sans quitter la liste. Vérifié par breaklist_checks.
    "debugger-breaklist": (palette("debug layout") + ["wait 30", "key ctrl+alt+p", "wait 5",
                           "item ##margin", "wait 2", "click right", "wait 3"] + click("*Break on write of")
                           + ["item ##margin", "wait 2", "click right", "wait 3"] + click("*Add to Watch")
                           + ["inwin Watch", "wait 2", "state bl-added"] + click("Debugger>##on")
                           + ["state bl-disabled"] + click("Debugger>##on") + ["state bl-enabled",
                              "key ctrl+alt+p", "wait 5"],
                           ["state bl-added", "state bl-disabled"], []),
    # Une fenêtre ouverte ne prend pas le clavier : Tab et les lettres vont à l'Atari, Ctrl+Alt+K ouvre la palette ;
    # le champ de Watch ne le prend que cliqué. Même chose, inspecteur du faisceau au premier plan.
    # Vérifié par keyboard_checks.
    "watch-keyboard": (palette("open watch") + ["inwin Watch", "wait 2", "state wk-open", "key tab", "wait 4",
                                                "state wk-tab", "key a", "wait 4", "state wk-a"]
                       + click("Watch>##watchexpr") + ["type 4C4", "wait 2", "key enter", "wait 4", "state wk-typed"]
                       + palette("open beam inspector") + ["inwin Beam inspector", "wait 2"]
                       + click("Beam inspector>Follow beam") + ["state bi-open", "key tab", "wait 4", "key a", "wait 4",
                                                                "state bi-keys"],
                       [], []),
    # Droite suit la cible de la ligne choisie, Gauche y revient, Maj+Gauche montre l'appelant ;
    # Ctrl+G va au champ « go to ». (Page Haut/Bas : touches absentes du harnais, cf. selftest.)
    # En tête de la ROM ($E00000, EmuTOS 256 Ko), « bra.s » vers le code de démarrage.
    "debugger-follow": (palette("debug layout") + ["wait 30", "key ctrl+alt+p", "wait 5", "key shift+space", "wait 8",
                        "key shift+left", "wait 3", "key ctrl+g", "wait 3", "type e00000", "key enter", "wait 3",
                        "key right", "wait 3", "key left", "wait 3", "key ctrl+alt+p", "wait 5"],
                        ["[debugger] key Shift+Left", "[debugger] key Ctrl+G", "[debugger] goto $E00000",
                         "[debugger] key Right -> cursor=$E00030", "[debugger] key Left -> cursor=$E00000"], []),
    # Symbole contenant « ## » : la ligne du désassembleur ne sert pas de libellé ImGui
    # (ImGui y masquerait la suite). Le symbole à $0 vaut pour toutes les lignes.
    "debugger-symbol-hash": (palette("debug layout") + ["wait 30", "key ctrl+alt+p", "wait 5", "reveal ##bplist", "wait 3"]
                             + click("Debugger>*###symbols") + click("Debugger>##sympath") + ["type {symfile}", "wait 3"]
                             + click("Debugger>Load") + ["wait 4", "dump items", "key ctrl+alt+p", "wait 5"],
                             ["[heatmap] item '##text'"], ["a##b"]),
    # Édition à l'arrêt : deux octets tapés en hexadécimal (Entrée passe au suivant), un en ASCII, un refus
    # en ROM ; D0 reçoit une expression, le PC une adresse. Vérifié par edit_checks.
    "debugger-edit": (palette("debug layout") + ["wait 30", "key ctrl+alt+p", "wait 6"]
                      + click("Memory (hex)>Base address") + ["key ctrl+a", "type 10000", "key enter", "wait 4"]
                      + click("Memory (hex)>##hx0_0") + ["type AB", "key enter", "wait 3", "type CD", "key enter",
                                                         "wait 3", "key escape", "wait 3"]
                      + click("Memory (hex)>##as0_2") + ["type Z", "key enter", "wait 3", "key escape", "wait 3",
                                                         "state mem-edited", "shot {shots}/edit-memory"]
                      + ["item Debugger>*##rD0", "wait 2", "dclick left", "wait 4", "key ctrl+a", "type a0+$10",
                         "key enter", "wait 4", "state reg-edited", "item Debugger>*##rPC", "wait 2", "dclick left",
                         "wait 4", "key ctrl+a", "type 10000", "key enter", "wait 4", "state pc-edited",
                         "shot {shots}/edit-registers"]
                      + click("Memory (hex)>Base address") + ["key ctrl+a", "type e00000", "key enter", "wait 4"]
                      + click("Memory (hex)>##hx0_0") + ["type 00", "key enter", "wait 3", "key escape", "wait 3",
                                                         "key ctrl+alt+p", "wait 5"],
                      ["[debugger] wrote 1 byte(s) at $010000", "[debugger] wrote 1 byte(s) at $010001",
                       "[debugger] wrote 1 byte(s) at $010002", "[debugger] set D0=$", "[debugger] set PC=$00010000",
                       "[debugger] write refused: $E00000 is not RAM"], []),
    # Assembleur en ligne : à $10000, deux instructions (Entrée passe à la suivante), une erreur de syntaxe ;
    # puis le menu de ligne en ROM, refusé. Vérifié par asm_checks (octets relus dans la vue mémoire).
    "debugger-assemble": (palette("debug layout") + ["wait 30", "key ctrl+alt+p", "wait 6"]
                          + click("Memory (hex)>Base address") + ["key ctrl+a", "type 10000", "key enter", "wait 4"]
                          + click("Debugger>##dasmgoto") + ["type 10000", "key enter", "wait 4", "key a", "wait 4",
                             "key ctrl+a", "type move.w #$1234,d0", "key enter", "wait 4", "key ctrl+a", "type nop",
                             "key enter", "wait 4", "key ctrl+a", "type frobnicate d0", "key enter", "wait 4",
                             "state assembled", "shot {shots}/assemble", "key escape", "wait 4"]
                          + click("Debugger>##dasmgoto") + ["type e00000", "key enter", "wait 4",
                             "item ##margin", "wait 2", "click right", "wait 3"] + click("Assemble here...")
                          + ["key ctrl+a", "type nop", "key enter", "wait 4", "key escape", "wait 4",
                             "key ctrl+alt+p", "wait 5"],
                          ["[debugger] assembled 4 byte(s) at $010000: move.w #$1234,d0",
                           "[debugger] assembled 2 byte(s) at $010004: nop",
                           "[debugger] assemble refused: Unknown or unsupported instruction: frobnicate",
                           "[debugger] assemble refused: $E0"], []),
    # Vues supplémentaires : une vue mémoire qui suit A7, un listing qui suit le PC, gardés par une disposition
    # personnelle et rouverts par elle après la disposition « Play ». Vérifié par views_checks.
    "debugger-views": (palette("debug layout") + ["wait 20"] + palette("new memory view")
                       + click("Memory 2>##viewfollow") + ["type a7", "key enter", "wait 4"]
                       + palette("new disassembly view") + click("Disassembly 2>##viewfollow")
                       + ["type pc", "key enter", "wait 4", "key ctrl+alt+p", "wait 6", "state views-open",
                          "shot {shots}/views"]
                       + palette("save layout as") + ["inwin Save layout", "wait 2", "type Views", "wait 2",
                                                      "key enter", "wait 6"]
                       + palette("play layout") + ["wait 6", "state views-closed"] + palette("views")
                       + ["inwin Memory 2", "wait 4", "state views-back", "key ctrl+alt+p", "wait 5"],
                       ["[debugger] opened memory view 2", "[debugger] opened disassembly view 2",
                        "[layout] saved 'Views'", "[layout] applied 'Views'"], []),
    # Profileur : une trame entière, puis un intervalle Start/Stop ; un clic sur la routine la plus chère
    # montre son code dans le débogueur.
    "profiler": (palette("debug layout") + ["wait 20"] + palette("open profiler") + click("Profiler>Profile one frame")
                 + ["wait 20"] + click("Profiler>*Start") + ["wait 40"] + click("Profiler>*Stop")
                 + ["wait 4", "shot {shots}/profiler"] + click("Profiler>*##p0") + ["wait 4"],
                 ["[profiler] started for one frame", "[profiler] stopped: ", "[profiler] show $"], []),
    # Step Back : trois pas, trois pas en arrière (Maj+F7) ramènent l'état du départ ; puis une course de
    # vingt trames et un pas en arrière rejoué depuis la pause ; enfin une course reprise et arrêtée par
    # Ctrl+Alt+P (Ctrl et Alt vont à l'Atari) avec une touche tapée entre-temps : entrées relevées et
    # rejouées, le pas en arrière est servi. Vérifié par stepback_checks.
    # Dater la pause en trames émulées. Après 30 tours d’interface, on pouvait
    # tomber dans le STOP d’EmuTOS ($E13D0E), sans instruction à faire avancer.
    "debugger-stepback": (palette("debug layout") + ["frame 90", "key ctrl+alt+p", "wait 6", "state sb-start",
                          "key space", "wait 4", "state sb-one", "key space", "wait 4", "state sb-two",
                          "key space", "wait 4", "state sb-ahead",
                          "key shift+f7", "wait 4", "state sb-two-back", "key shift+f7", "wait 4", "state sb-one-back",
                          "key shift+f7", "wait 4", "state sb-back",
                          "key shift+f7", "wait 4"] + click("Debugger>*Continue") + ["wait 20"]
                          + click("Debugger>*Pause") + ["state sb-run"] + click("Debugger>Step Back") + ["wait 4", "state sb-run-back",
                          "shot {shots}/stepback", "key ctrl+alt+p", "wait 12", "key x", "wait 12", "key ctrl+alt+p",
                          "wait 4", "state sb-keys"] + click("Debugger>Step Back") + ["wait 4", "state sb-keys-back",
                          "key ctrl+alt+p", "wait 5"],
                          ["[debugger] step back refused: Nothing to step back to"], ["Replay diverged"]),
    # Symboles DWARF : un ELF fabriqué par le banc (my_vbl, src/fx.c lignes 10 et 12) ; --break fx.c:12 arrête
    # sur la deuxième instruction de la routine injectée ; « fx.c:10 » s'ajoute dans la liste des points d'arrêt.
    "debugger-dwarf": (["wait 10", "key ctrl+alt+p", "wait 20", "state dwarf-stop", "shot {shots}/dwarf"]
                       + click("Debugger>##bpaddr") + ["type fx.c:10", "key enter", "wait 4", "state dwarf-bp"]
                       + click("Debugger>Clear all") + ["key ctrl+alt+p", "wait 5"],
                       ["[debugger] symbols: 1 loaded from", ", 3 source lines", "[debugger] breakpoint at $030008 (fx.c:12)",
                        "[debugger] stop pc=$030008"], ["[debugger] state refused", "--break: unknown"]),
    # Symboles DWARF d'un vrai m68k-elf-gcc (tests/elf/gcc_dwarf5.elf, routine de VBL liée à $30000) :
    # --break main.c:10 arrête sur l'appel de add, le listing montre main.c et util.c.
    "debugger-dwarf-gcc": (["wait 10", "key ctrl+alt+p", "wait 20", "state dwarf-gcc-stop", "shot {shots}/dwarf-gcc"]
                           + click("Debugger>Clear all") + ["key ctrl+alt+p", "wait 5"],
                           ["[debugger] symbols: 7 loaded from", ", 16 source lines",
                            "[debugger] breakpoint at $030010 (main.c:10)", "[debugger] stop pc=$030010"],
                           ["[debugger] state refused", "--break: unknown"]),
    "choose-a-pad": (palette("open joysticks") + click("Joystick>Choose a pad for port 1") + click("Joystick>Cancel")
                     + ["item Joystick>Choose a pad for port 1", "wait 2"], [], []),
    # Deux disquettes « _a » et « _b » : la suivante, puis le retour à la première.
    "next-disk": (["key ctrl+alt+o", "wait 10", "key ctrl+alt+d", "wait 8", "key ctrl+alt+d", "wait 8"],
                  ["[disks] 1 of 2: opened_a.msa", "[disks] 2 of 2: opened_b.msa"], []),
    "click-gives-the-mouse": (["inwin Atari ST Screen", "wait 3", "click left", "wait 8", "key ctrl+alt+g", "wait 5"]
                              + palette("open messages") + ["item messages>Clear", "wait 2"],
                              ["[mouse] captured", "[mouse] released"], []),
    "library-detail": (["key ctrl+alt+o", "wait 60"] + palette("close configuration")
                       + ["item Disk Library>##DiskLibrarySearch", "wait 2", "click left", "wait 2", "type cuddly_demos", "wait 4",
                          "item ##Name", "wait 2", "click left", "wait 4", "item Insert in B", "wait 2"], ["[open]"], []),
    "game-setup": (["key ctrl+alt+o", "wait 60"] + palette("close configuration")
                   + click("Disk Library>##DiskLibrarySearch") + ["type opened_a", "wait 6"]
                   + click("Disk Library>##Name") + click("This game won't start")
                   + click("STE / 1 MB / PAL / EmuTOS / etos256uk.img") + ["wait 20"],
                   ["[open]", "etos256uk.img", "live reconfigure"], []),
    # Réglage retenu (library_boot) avec une ROM relative au dossier de l'arbre, NeoST lancé
    # d'ailleurs : la ROM se résout comme rom=, le jeu démarre au lieu d'être refusé.
    "saved-game-setup": (["key ctrl+alt+o", "wait 60"], ["[open]", "etos256uk.img", "live reconfigure"], []),
    "mounted-media-lock": (["key ctrl+alt+o", "wait 60"] + palette("close configuration")
                           + click(OPEN_PADLOCK) + click("Disk Library>Boot A:")
                           + click(CLOSED_PADLOCK) + ["item " + OPEN_PADLOCK, "wait 2"]
                           + click("Disk Library>##DiskLibrarySearch") + ["type opened_b", "wait 4"]
                           + click("Disk Library>##Name") + click("Insert in B")
                           + click(CLOSED_PADLOCK) + ["item " + CLOSED_PADLOCK, "wait 2",
                                                      "item " + OPEN_PADLOCK, "wait 2"], ["[open]"], []),
    # Wakestate dans la barre du bas, comme Hatari : ST seulement (EmuTOS 192 Ko = ST), valeur de
    # l'instance (WS3 par défaut, NEOST_WS sinon) ; aucun segment en STE (ROM du banc, 256 Ko).
    "wakestate-st": (["wait 30"], ["[statusbar] wakestate WS3"], ["[statusbar] wakestate hidden"]),
    "wakestate-ws1": (["wait 30"], ["[statusbar] wakestate WS1"], ["[statusbar] wakestate WS3"]),
    "wakestate-ste": (["wait 30"], [], ["[statusbar] wakestate WS"]),
    # Réglage du bureau (page Machine) : WS1 choisi puis appliqué → la barre suit.
    "wakestate-config": (wake_setting() + click("Configuration>WS1") + click("Configuration>*Apply and restart")
                         + ["wait 20"], ["[cfg] pending hardware settings: 1", "[statusbar] wakestate WS1", "live reconfigure"], []),
    # Sur STE, le réglage est grisé : cliquer WS1 ne met rien en attente, rien ne redémarre.
    "wakestate-ste-page": (wake_setting(reopen=True) + click("Configuration>WS1") + ["wait 10"],
                           [], ["[statusbar] wakestate WS", "live reconfigure", "[cfg] pending hardware settings: 1"]),
    # STE demandé, TOS du ST (EmuTOS 192 Ko) : la machine tourne en ST (adjustMachineForTos), le
    # réglage n'est pas grisé ; WS1 choisi se met en attente.
    "wakestate-tos-st-page": (wake_setting(reopen=True) + click("Configuration>WS1") + ["wait 10"],
                              ["[statusbar] wakestate WS3", "[cfg] pending hardware settings: 1"], []),
    # État pris en WS2, repris en WS3 : adopté (barre WS2), pas refusé.
    "wakestate-state": (wake_setting() + click("Configuration>WS2") + click("Configuration>*Apply and restart")
                        + ["wait 30"] + palette("state in slot 2") + wake_setting()
                        + click("Configuration>WS3 (default)") + click("Configuration>*Apply and restart")
                        + ["wait 30"] + palette("from slot 2") + ["wait 10"],
                        ["[statusbar] wakestate WS2", "save OK", "[state] wake state WS2 taken from the state (was WS3)",
                         "load OK"], ["State needs the same ST video wake state"]),
    # Wakestate repris d'un état, puis mise sous tension (retour au WS3 de la configuration) : le
    # retour arrière ne bute pas sur les instantanés de l'autre wakestate (« State refused »).
    "wakestate-rewind-reset": (wake_setting() + click("Configuration>WS2") + click("Configuration>*Apply and restart")
                               + ["wait 30"] + palette("state in slot 2") + wake_setting()
                               + click("Configuration>WS3 (default)") + click("Configuration>*Apply and restart")
                               + ["wait 30"] + palette("close configuration") + palette("open rewind")
                               + click("rewind>Keep the last moments in memory") + palette("from slot 2")
                               + ["wait 160"] + palette("off and on again") + ["wait 40"]
                               + ["key ctrl+alt+r", "wait 8"] * 4,
                               ["[state] wake state WS2 taken from the state (was WS3)", "[rewind] "],
                               ["[rewind] State refused"]),
    # État illisible dont le réglage ne diffère que par le wakestate (adopté à la reprise) :
    # refusé avec sa raison, sans la popup « Another machine » qui refaisait la machine.
    "wakestate-broken-state": (palette("from slot 3") + ["wait 10"], ["[state] load FAILED"],
                               ["needs another setup"]),
    # « Switch and load » vers un ST dont le réglage porte wakestate=2 (banc en STE, WS3 configuré) :
    # le modèle change, le wakestate configuré reste (la reprise adopte celui de l'état, sans
    # récrire neost.cfg).
    "wakestate-switch-keeps-setting": (palette("from slot 3") + ["wait 10"] + click("Another machine>Switch and load")
                                       + ["wait 40"],
                                       ["slot 3 needs another setup", "[statusbar] wakestate WS3"],
                                       ["[statusbar] wakestate WS2"]),
    # Éditeur de dessin : à l'arrêt, une ligne tracée à la souris simulée change la RAM et l'image montrée ;
    # annuler, rétablir, raccourcis gardés hors de l'Atari, adresse verrouillée, reprise, puis reset qui vide
    # l'historique. Les valeurs sont vérifiées par paint_checks.
    "paint-spectrum": (["frame 300"] + palette("open paint editor") + ["wait 12"]
                       + click("Paint editor>Import...") + ["wait 15"]
                       + click("Save SPU") + click("Save SPC") + click("Boot picture...")
                       + click("Keep running") + ["state paint-cancelled"]
                       + click("Boot picture...") + click("Save and restart") + ["wait 60"],
                       ["[paint] preview 320x199 Spectrum", "[paint] Saved", ".st (720 KB"], []),
    # Attendre le bureau en trames du ST, pas en rafraîchissements de la GUI.
    # Sous charge, 380 rafraîchissements pouvaient épuiser le budget avant Apply.
    "paint-import": (["frame 380"] + palette("open paint editor") + ["wait 12"]
                     + click("Paint editor>Import...") + ["wait 90", "state paint-preview"]
                     + click("Apply to RAM") + ["state paint-applied", "key ctrl+z", "wait 6",
                       "state paint-reverted", "key ctrl+shift+z", "wait 6", "state paint-restored",
                       "key ctrl+alt+p", "wait 6"],
                     ["[paint] preview 320x200 indexed", "[paint] Picture and palette applied.",
                      "[paint] undo:", "[paint] redo:"], []),
    "paint-editor": (["frame 400"] + palette("open paint editor") + ["wait 10"]
                     + click("Paint editor>*##pause") + ["wait 4"] + click("Paint editor>*##line")
                     # Le pointeur va à la fin du futur trait sans dessiner (bouton du milieu) : couleur d'avant.
                     # Loin du centre, où le pointeur de GEM repeint son fond à la reprise.
                     + PAINT_SEEK + ["drag middle 60 0 10", "wait 3", "state paint-before"]
                     + PAINT_SEEK + ["drag left 60 0 10", "wait 4", "state paint-line",
                                     "key ctrl+z", "wait 4", "state paint-undone", "key ctrl+shift+z", "wait 4",
                                     "state paint-redone", "key p", "wait 3", "state paint-key"]
                     + click("Paint editor>Lock address") + ["state paint-locked"]
                     + click("Paint editor>*##pause") + ["wait 30"]
                     + PAINT_SEEK + ["drag middle 60 0 10", "wait 3", "state paint-running"]
                     + palette("open bitmap explorer") + ["key l", "wait 3", "state paint-unfocused"]
                     + click("Bitmap explorer>*Open in Paint editor") + ["wait 6", "state paint-from-bitmap"]
                     + palette("reset button") + ["wait 20", "state paint-reset"],
                     ["[paint] stroke line:", "[paint] undo: ", "[paint] redo: ", "[paint] lock $",
                      "[paint] open at $", "History cleared"], []),
    # TT et Falcon : un programme lancé du lecteur GEMDOS (VIDEO_PRG) passe l'écran en 256 couleurs
    # ou en vrai-couleur et le remplit ; à l'arrêt, un trait tiré à la souris change la RAM et
    # l'image montrée (aperçu natif). Vérifié par paint_native_checks.
    # VIDEO_PRG change de mode vers la trame 710 sur TT sous EmuTOS 512 Ko, puis remplit l'écran.
    **{name: (["frame 900"] + palette("open paint editor") + ["wait 20"]
              + click("Paint editor>*##pause") + click("Paint editor>*##line")
              # Pas de recherche au bouton du milieu : l'image 320 × 480 est étroite dans la fenêtre.
              + ["item Paint editor>##canvas", "wait 2", "drag left 40 0 10", "wait 4", "state paint-native",
                 "shot {shots}/" + name, "key ctrl+alt+p", "wait 10"],
              ["[paint] stroke line:", "[paint] preview: 1 lines shown, 0 left"], [])
       for name in ("paint-tt-256", "paint-falcon-256", "paint-falcon-truecolor", "paint-tt-smear",
                    "paint-falcon-doubled", "paint-falcon-rgb-80", "paint-falcon-st-vga")},
    # Degas et NEOchrome sur TT et Falcon, dans une résolution compatible ST : export Degas de
    # l'écran du TT (palette ST = banque TT), import d'une image appliquée au Falcon en basse ST
    # sur VGA (registres ST du VIDEL), annulée puis refaite. Vérifié par paint_st_format_checks.
    "paint-tt-export": (["frame 900"] + palette("open paint editor") + ["wait 20"]
                        + click("Paint editor>*##pause") + click("Paint editor>Export...") + click("Degas")
                        + ["state paint-exported", "key ctrl+alt+p", "wait 6"],
                        ["[paint] Saved "], []),
    "paint-falcon-import": (["frame 900"] + palette("open paint editor") + ["wait 20"]
                            + click("Paint editor>Import...") + ["wait 90"]
                            + click("Apply to RAM") + ["state paint-applied", "shot {shots}/paint-falcon-import",
                                                       "key ctrl+z", "wait 6", "state paint-reverted",
                                                       "key ctrl+shift+z", "wait 6", "state paint-restored",
                                                       "key ctrl+alt+p", "wait 6"],
                            ["[paint] preview 320x200 indexed", "[paint] Picture and palette applied.",
                             "[paint] undo:", "[paint] redo:"], []),
    # À l'arrêt, un trait de crayon sur un écran au défilement fin du STE (scroll_336) et sur des
    # bordures ouvertes (overscan_top) : les lignes touchées sont repeintes là où la trame les
    # montre (journal du faisceau), aucune n'attend la reprise. Vérifié par paint_shift_checks.
    **{name: (["key ctrl+alt+o", "frame 360"] + palette("open paint editor") + ["wait 20"]
              + click("Paint editor>*##pause") + click("Paint editor>*##pencil")
              + ["item Paint editor>##canvas", "wait 2", "drag left 20 50 10", "wait 4", "state paint-shift",
                 "shot {shots}/" + name, "key ctrl+alt+p", "wait 10", "shot {shots}/" + name + "-running"],
              ["[paint] stroke pencil:", "[paint] preview lines from the beam log"], [])
       for name in ("paint-ste-scroll", "paint-overscan")},
    # « This disk needs the network card » : la disquette STinG livrée porte ENEC.STX. Carte absente,
    # le bureau le dit ; « Not now » ne repose plus la question pour cette image ; le bouton branche
    # l'EtherNEC et le NAT puis redémarre ; port cartouche pris : dit, sans bouton.
    "net-disk-decline": (["key ctrl+alt+o", "wait 30", "state net-offer", "shot {shots}/net-disk"]
                         + click("This disk needs the network card>Not now") + ["wait 10", "state net-declined"],
                         ["[netdisk] network card driver ENEC.STX on the floppy in A:", "[netdisk] declined for this disk"],
                         ["[netdisk] EtherNEC and NAT requested"]),
    "net-disk-plug": (["key ctrl+alt+o", "wait 30"]
                      + click("This disk needs the network card>Plug in the network card and restart")
                      + ["wait 30", "state net-plugged"],
                      ["[netdisk] EtherNEC and NAT requested"], []),
    "net-disk-port-taken": (["key ctrl+alt+o", "wait 30", "state net-port"]
                            + click("This disk needs the network card>OK") + ["wait 10", "state net-port-noted"],
                            ["[netdisk] port taken, noted"], ["[netdisk] EtherNEC and NAT requested"]),
    # Bruits du lecteur : choisir le jeu de MAME dans la configuration recharge ses échantillons,
    # revenir à Steem SSE recharge les siens.
    "drive-sound-set": (palette("open configuration") + ["item Configuration>##cfgsearch", "wait 2", "click left", "wait 2",
                                                         "key ctrl+a", "type floppy drive sound", "wait 4"]
                        + click("Floppy drive sound") + click("Configuration>MAME##drivesoundset")
                        + ["wait 4", "shot {shots}/drive-sound-set"] + click("Configuration>Steem SSE##drivesoundset"),
                        ["[DriveSound] set mame loaded", "[DriveSound] set steem loaded"], []),
    # TOS déposé sur la fenêtre (ici EmuTOS 192 Ko au dernier octet changé, par Ctrl+Alt+O) : reconnu, rangé dans le roms/ de
    # l'utilisateur (dossier temporaire du harnais), puis proposé au ST ; le clic redémarre en ST.
    # Déposé une seconde fois : déjà rangé, pas de copie.
    "tos-install": (["wait 30", "key ctrl+alt+o", "wait 10", "state tos-offer", "shot {shots}/tos-install"]
                    + click("Install a TOS>Not now") + ["key ctrl+alt+o", "wait 10"]
                    + click("Install a TOS>ST") + ["wait 30"],
                    ["[tos] dropped opened_a.img: EmuTOS 192 KB UK, unlisted checksum, copied to ",
                     "[tos] dropped opened_a.img: EmuTOS 192 KB UK, unlisted checksum, already in ",
                     "neost-harness/roms/opened_a.img on st", "live reconfigure"], ["apply refused"]),
    # TOS rangé par « Install a TOS » dans le roms/ de l'utilisateur (ici EmuTOS 512 Ko, dernier octet
    # changé ; le roms/ du banc n'a qu'EmuTOS 256 Ko) : la page ROM le liste sous « Your TOS images »,
    # et le Falcon de la barre d'outils le prend (avant : « No TOS for the Falcon 030 in roms/ »).
    "user-rom-selector": (["wait 30", "key ctrl+alt+o", "wait 10"] + click("Install a TOS>Not now")
                          + palette("rom and tos")
                          + ["shot {shots}/user-rom-selector"] + click("Configuration>##opened_a.img")
                          + click("Configuration>*Apply and restart") + ["wait 30"],
                          ["[tos] dropped opened_a.img: EmuTOS 512 KB UK", "neost-harness/roms/opened_a.img (512 KB", "live reconfigure"],
                          ["apply refused"]),
    # Langue du TOS, à droite du modèle : la ROM change, et le clavier affiché porte les légendes de ses tables.
    "language-menu": (palette("open atari keyboard") + ["wait 30"] + click("##toolbar>##language") + ["shot {shots}/language-menu", "key escape"]
                      + palette("english (uk), emutos") + ["wait 60", "shot {shots}/language-uk"]
                      + palette("french, emutos") + ["wait 60", "shot {shots}/language-fr"],
                      ["[kbd] on-screen legends: AZERTY", "[main] language UK: etos192uk.img", "[kbd] on-screen legends: QWERTY",
                       "[main] language FR: etos192fr.img"], ["apply refused"]),
    # Forme de l'image couleur (menu Display) : à chaque choix, l'image reprend toute la largeur ou toute la hauteur
    # (shape_checks), puis encore une fois sans Auto zoom.
    "picture-shape": ([c for label in SHAPES for c in click("Display") + click("*Picture shape") + click(label) + click("Display")]
                      + ["shot {shots}/picture-shape"]
                      + click("Display") + click("*Auto zoom (adaptive framing)") + click("Display") + click("*Picture shape")
                      + ["shot {shots}/picture-shape-menu"] + click("Square pixels (1.60)") + ["wait 4"],
                      [], []),
    # Falcon : EmuTOS 512 Ko garde la langue de son image et prend son clavier dans la NVRAM, que le menu écrit.
    "language-falcon": (palette("open atari keyboard") + palette("falcon 030 (restarts)") + ["frame 450"]
                        + palette("english (us), emutos") + ["frame 850"] + palette("french, emutos")
                        + ["frame 1250", "shot {shots}/language-falcon"],
                        ["[main] language US: etos512us.img", "[main] language US written to NVRAM",
                         "[main] language FR: etos512fr.img", "[main] language FR written to NVRAM",
                         "[kbd] on-screen legends: AZERTY (key table 3 of 18)"], ["apply refused"]),
    "user-rom-preset": (["wait 30", "key ctrl+alt+o", "wait 10"] + click("Install a TOS>Not now")
                        + palette("falcon 030 (restarts)") + ["wait 60"],
                        ["[tos] dropped opened_a.img: EmuTOS 512 KB UK", "[main] model falcon: falcon, 4m, opened_a.img"],
                        ["no TOS in roms/"]),
    # Plusieurs fenêtres ouvertes (débogueur, Paint editor, carte de chaleur, configuration), la
    # carte sous le pointeur : Alt+Entrée entre en plein écran puis en sort, sans aller à l'Atari.
    # Deux instances : tools/check_fullscreen_two_instances.py (macOS, fenêtres réelles).
    "fullscreen-many-windows": (palette("open debugger") + palette("open paint editor") + palette("open memory heat map")
                                + palette("open configuration") + ["wait 10", "key alt+enter", "wait 20",
                                                                   "state fs-on", "key alt+kpenter", "wait 20", "state fs-off"],
                                ["[display] Alt+Enter received", "[display] full screen on", "[display] full screen off"],
                                []),
    # Bandes Spectrum 512 : la palette change à chaque ligne, l'éditeur prévient.
    # Puis à l'arrêt, un trait : l'écran le montre avec la palette de chaque colonne (rasters).
    "paint-raster": (["key ctrl+alt+o", "frame 460"] + palette("open paint editor") + ["wait 20", "state paint-raster"]
                     # La gomme (couleur 0) : l'image entière porte l'index 1, que les rasters recolorent.
                     + click("Paint editor>*##pause") + click("Paint editor>*##eraser")
                     + ["item Paint editor>##canvas", "wait 2", "drag left 0 60 10", "wait 4", "state paint-raster-line",
                        "shot {shots}/paint-raster", "key ctrl+alt+p", "wait 10"],
                     ["[open]"], []),
}
# Cas lancés sur une autre ROM ou avec une variable d'environnement.
CASE_ROM = {name: "roms/etos192uk.img" for name in ("wakestate-st", "wakestate-ws1", "wakestate-config", "wakestate-state",
                                                    "wakestate-tos-st-page", "wakestate-rewind-reset",
                                                    "wakestate-broken-state", "debugger-launch",
                                                    "debugger-dwarf", "debugger-dwarf-gcc")}
CASE_ENV = {"wakestate-ws1": {"NEOST_WS": "1"}, "picture-shape": {"NEOST_SCALE_DIAG": "1"}}
# Disquette ouverte par Ctrl+Alt+O (disks/etalons/), cuddly_demos.msa sinon.
CASE_DISK = {"tos-install": "../../roms/etos192uk.img", "user-rom-selector": "../../roms/etos512uk.img",
             "user-rom-preset": "../../roms/etos512uk.img", "net-disk-decline": "../sting_ethernec.st", "net-disk-plug": "../sting_ethernec.st",
             "net-disk-port-taken": "../sting_ethernec.st", "paint-raster": "spec512_bands.st", "paint-ste-scroll": "scroll_336.st", "paint-overscan": "overscan_top.st"}
# Configuration lue au lieu de --no-config (le modèle par défaut est le ST, même sous EmuTOS 256 Ko).
CASE_CFG = {"net-disk-port-taken": f"machine=st\nuiVersion=5\ncart={ROOT / 'disks' / 'etalons' / 'selftest_cart.bin'}\n",
            "paint-ste-scroll": "machine=ste\nuiVersion=5\n", "wakestate-ste": "machine=ste\nuiVersion=5\n", "wakestate-ste-page": "machine=ste\nuiVersion=5\n",
            "wakestate-tos-st-page": "machine=ste\nuiVersion=5\n",
            "wakestate-switch-keeps-setting": "machine=ste\nuiVersion=5\n"}
# Programme du lecteur GEMDOS des parcours TT et Falcon : modèle, fonction XBIOS et son mot
# (EsetShift $0700 = TT basse résolution, 8 plans ; Vsetmode $13 = VGA 320 × 480 en 8 plans,
# $14 = la même en vrai-couleur), puis un motif de mots écrit dans Physbase, et une boucle.
VIDEO_PRG = {"paint-tt-256": ("tt", 80, 0x0700), "paint-falcon-256": ("falcon", 88, 0x13),
             "paint-falcon-truecolor": ("falcon", 88, 0x14),
             # TT : EsetSmear(1) (XBIOS 87), mode « smear » dans la résolution de démarrage ;
             # Falcon : VsetMode(VERTFLAG | VGA | 256 couleurs), 320 × 240 en lignes doublées.
             "paint-tt-smear": ("tt", 87, 1), "paint-falcon-doubled": ("falcon", 88, 0x113),
             # Moniteur RGB : 640 × 200 en 256 couleurs, un point d'une seule horloge (demi-point, y doublé
             # à l'affichage) ; VGA : basse résolution ST compatible, lignes doublées.
             "paint-falcon-rgb-80": ("falcon", 88, 0x0B), "paint-falcon-st-vga": ("falcon", 88, 0x92),
             "paint-tt-export": ("tt", 87, 0), "paint-falcon-import": ("falcon", 88, 0x92)}
# Réglages ajoutés au neost.cfg de ces parcours.
VIDEO_CFG = {"paint-falcon-rgb-80": "falcon_monitor=rgb\n"}
# Plans attendus par parcours d'image native (8 par défaut).
VIDEO_PLANES = {"paint-falcon-truecolor": "16", "paint-tt-smear": "4", "paint-falcon-st-vga": "4"}


def video_prg(func, arg):
    code = (bytes.fromhex("3F3C%04X3F3C%04X4E4E588F" % (arg, func))      # XBIOS func(arg)
            + bytes.fromhex("3F3C00024E4E548F2040")                       # Physbase → a0
            + bytes.fromhex("243C00012C007200")                           # 76 800 mots, d1 = 0
            + bytes.fromhex("30C106410841538266F6")                       # move.w d1,(a0)+ ; addi.w #$841,d1
            + bytes.fromhex("60FE"))                                      # bra.s *
    return struct.pack(">HIIIIIIH", 0x601A, len(code), 0, 0, 0, 0, 0, 0) + code + bytes(4)


# Trames émulées, en temps réel : les parcours longs d'abord nommés, 420 pour les autres.
FRAMES = {"debugger-stepback": 700, "language-menu": 700, "picture-shape": 1200, "language-falcon": 1500, "paint-tt-export": 2000, "paint-falcon-import": 2000, "paint-tt-smear": 2000, "paint-falcon-doubled": 2000, "paint-falcon-rgb-80": 2000, "paint-falcon-st-vga": 2000, "paint-ste-scroll": 1200, "paint-overscan": 1200, "paint-tt-256": 2000, "paint-falcon-256": 2000, "paint-falcon-truecolor": 2000, "paint-spectrum": 1100, "paint-import": 1000, "paint-editor": 1200, "paint-raster": 700, "rewind-timeline": 700, "wakestate-state": 900, "wakestate-rewind-reset": 2000, "states-and-screenshot": 700, "state-from-another-machine": 700, "library-detail": 520,
          # Les commandes ImGui avancent au rythme des présentations, qui
          # peuvent être moins nombreuses que les trames de l'Atari.
          "profiler": 800, "layouts-personal": 800, "fullscreen-many-windows": 900,
          "user-rom-preset": 750, "record-video": 520, "welcome-megademo": 1500, "game-setup": 650, "saved-game-setup": 520, "mounted-media-lock": 520,
          # Le rendu logiciel sous Xvfb peut présenter moins de trames que l’Atari en 4K.
          "interface-zoom": 1200}
WORKERS = int(os.environ.get("NEOST_GUI_WORKERS", "4"))   # 1 sur une machine juste en mémoire
# Captures des parcours du débogueur (« shot {shots}/nom ») : dossier jetable, à regarder.
SHOTS = os.environ.get("NEOST_GUI_SHOTS", tempfile.gettempdir())
# Échecs que le parcours provoque exprès.
EXPECTED_FAILED = ("This slot is empty", "slot3.state : State refused")


def run(gui, name, commands, expected, forbidden):
    args = [gui, CASE_ROM.get(name, ROM), "--no-config", "--verbose", "--run-frames", str(FRAMES.get(name, 420))]
    with tempfile.TemporaryDirectory(prefix="neost-gui-windows-") as tmp:
        hostfs = Path(tmp) / "share"
        if name == "workstation-hostfs":
            hostfs.mkdir()
        start = "60"
        if name == "debugger-launch":
            # État d'un 1040 ST de 1 Mo (le modèle de --no-config), fait par le headless voisin ; la machine
            # démarre à l'arrêt : le script part de la trame 0.
            cfg = Path(tmp) / "st.cfg"
            cfg.write_text(f"machine=st\nmem=1m\nrom={ROOT / CASE_ROM[name]}\n")
            state = Path(tmp) / "scene.state"
            subprocess.run([str(Path(gui).resolve().parent / "neost-headless"), "--from-cfg", str(cfg), "--frames", "200",
                            "--save-state", str(state)], capture_output=True, timeout=120)
            (Path(tmp) / "fx.bin").write_bytes(bytes.fromhex("33fc0700ffff82404e73"))  # move.w #$700,$ffff8240 ; rte
            (Path(tmp) / "vbl.bin").write_bytes(bytes.fromhex("00030000"))
            (Path(tmp) / "fx.sym").write_text("00030000 T my_vbl\n")
            args += ["--load-state", str(state), "--symbols", str(Path(tmp) / "fx.sym"), "--load", f"70:{Path(tmp) / 'vbl.bin'}",
                     "--load", f"my_vbl:{Path(tmp) / 'fx.bin'}", "--break", "my_vbl", "--stop"]
            start = "0"
        if name == "debugger-dwarf-gcc":
            # Même scène, avec le code et les symboles d'un vrai ELF de m68k-elf-gcc.
            cfg = Path(tmp) / "st.cfg"
            cfg.write_text(f"machine=st\nmem=1m\nrom={ROOT / CASE_ROM[name]}\n")
            state = Path(tmp) / "scene.state"
            subprocess.run([str(Path(gui).resolve().parent / "neost-headless"), "--from-cfg", str(cfg), "--frames", "200",
                            "--save-state", str(state)], capture_output=True, timeout=120)
            elf = ROOT / "tests" / "elf" / "gcc_dwarf5.elf"
            (Path(tmp) / "vbl.bin").write_bytes(bytes.fromhex("00030000"))
            (Path(tmp) / "text.bin").write_bytes(elf_section(elf.read_bytes(), ".text"))
            args += ["--load-state", str(state), "--symbols", str(elf), "--load", f"70:{Path(tmp) / 'vbl.bin'}",
                     "--load", f"vbl:{Path(tmp) / 'text.bin'}", "--break", "main.c:10", "--stop"]
            start = "0"
        if name == "debugger-dwarf":
            # Même scène que debugger-launch, symboles et lignes lus dans un ELF.
            cfg = Path(tmp) / "st.cfg"
            cfg.write_text(f"machine=st\nmem=1m\nrom={ROOT / CASE_ROM[name]}\n")
            state = Path(tmp) / "scene.state"
            subprocess.run([str(Path(gui).resolve().parent / "neost-headless"), "--from-cfg", str(cfg), "--frames", "200",
                            "--save-state", str(state)], capture_output=True, timeout=120)
            (Path(tmp) / "fx.bin").write_bytes(bytes.fromhex("33fc0700ffff82404e73"))  # move.w #$700,$ffff8240 ; rte
            (Path(tmp) / "vbl.bin").write_bytes(bytes.fromhex("00030000"))
            (Path(tmp) / "fx.elf").write_bytes(dwarf_elf(0x30000))
            args += ["--load-state", str(state), "--symbols", str(Path(tmp) / "fx.elf"), "--load", f"70:{Path(tmp) / 'vbl.bin'}",
                     "--load", f"my_vbl:{Path(tmp) / 'fx.bin'}", "--break", "fx.c:12", "--stop"]
            start = "0"
        for command in commands + ["state journey-end"]:                    # une commande due attend la fin de la précédente
            # « frame N » date les commandes suivantes en trames émulées, comme --run-frames.
            # « wait N » attend N tours d'interface. Sous charge, attendre ainsi le démarrage du
            # TT ou du Falcon pouvait épuiser les 2 000 trames avant le premier clic.
            if command.startswith("frame "):
                start = str(int(command.split()[1]))
                continue
            args += ["--heat-at", start, command.replace("{hostfs}", str(hostfs)).replace("{symfile}", str(Path(tmp) / "hash.sym"))
                     .replace("{shots}", SHOTS).replace("{tmp}", tmp)]
        (Path(tmp) / "hash.sym").write_text("00000000 T a##b\n")
        cwd = ROOT
        disk_dir = Path(tmp)
        if name in VIDEO_PRG:
            model, func, arg = VIDEO_PRG[name]
            gem = Path(tmp) / "gem"
            gem.mkdir()
            (gem / "T.PRG").write_bytes(video_prg(func, arg))
            (Path(tmp) / "neost").mkdir()
            (Path(tmp) / "neost" / "neost.cfg").write_text(
                f"machine={model}\nrom={ROOT / 'roms' / 'etos512uk.img'}\ngemdos={gem}\nuiVersion=5\n"
                + VIDEO_CFG.get(name, ""))
            args.remove("--no-config")
            args[:2] = [str(Path(gui).resolve()), "--auto", "C:\\T.PRG"]
            cwd = Path(tmp)
        if name == "workstation-model-menu":
            # Isoler la recherche des profils pour tester l'aide sans les installations locales.
            cwd = disk_dir
            copy = cwd / Path(gui).name
            shutil.copy2(Path(gui).resolve(), copy)
            args[:2] = [str(copy), str(ROOT / ROM)]
        if name in CASE_CFG:
            args.remove("--no-config")
            cwd = disk_dir
            args[:2] = [str(Path(gui).resolve()), str(ROOT / args[1])]
            (Path(tmp) / "neost").mkdir()
            (Path(tmp) / "neost" / "neost.cfg").write_text(CASE_CFG[name])
        if name == "wakestate-broken-state":
            # Emplacement 3 : état abîmé, réglage pris sous WS2 (le banc tourne en WS3).
            states_dir = Path(tmp) / "neost-harness" / "states"
            states_dir.mkdir(parents=True)
            (states_dir / "slot3.state").write_bytes(b"NSTS" + bytes(200))
            (states_dir / "slot3.state.cfg").write_text("wakestate=2\n")
        if name == "wakestate-switch-keeps-setting":
            # Emplacement 3 : état abîmé pris sur un ST sous WS2 ; le banc tourne en STE.
            states_dir = Path(tmp) / "neost-harness" / "states"
            states_dir.mkdir(parents=True)
            (states_dir / "slot3.state").write_bytes(b"NSTS" + bytes(200))
            (states_dir / "slot3.state.cfg").write_text(
                f'machine=st\nrom={ROOT / "roms" / "etos192uk.img"}\nwakestate=2\n')
        if name == "saved-game-setup":
            # Configuration lue (XDG_CONFIG_HOME=tmp, écriture gelée par le harnais) ; aucun roms/ ici.
            # Un neost.cfg à la racine de l'arbre passerait avant (util/ConfigPath.hpp, cas 1).
            args.remove("--no-config")
            cwd = disk_dir
            args[:2] = [str(Path(gui).resolve()), str(ROOT / ROM)]
        if name == "welcome-megademo":
            cwd = disk_dir
            (cwd / "disks").mkdir()
            shutil.copy(ROOT / "disks/etalons/demos/NeoST Megademo - NeoST (ST 1MB).st", cwd / "disks/neost_megademo.st")
            args[:2] = [str(Path(gui).resolve()), str(ROOT / ROM)]
        if name in ("mounted-media-lock", "game-setup"):
            # La bibliothèque doit indexer les copies inscriptibles du banc.
            cwd = disk_dir
            disk_dir /= "disks"
            disk_dir.mkdir()
            if name == "game-setup":
                (cwd / "roms").mkdir()
                shutil.copy(ROOT / "roms" / "etos256uk.img", cwd / "roms")
            args[:2] = [str(Path(gui).resolve()), str(ROOT / ROM)]
        source = ROOT / "disks" / "etalons" / CASE_DISK.get(name, "cuddly_demos.msa")
        disk = disk_dir / ("opened_a" + source.suffix)  # une copie : l'émulateur écrit dans l'image montée
        shutil.copy(source, disk)
        second = shutil.copy(disk, disk.with_name("opened_b" + source.suffix))
        if name == "mounted-media-lock":
            Path(second).chmod(0o400)
        if name == "saved-game-setup":
            (Path(tmp) / "neost").mkdir()
            (Path(tmp) / "neost" / "neost.cfg").write_text('library_boot="' + str(disk).replace("\\", "\\\\") + '" "roms/etos256uk.img"\n')
        if name in ("user-rom-selector", "user-rom-preset"):
            # roms/ du banc : EmuTOS 256 Ko seulement (aucun TOS de Falcon).
            cwd = Path(tmp)
            (cwd / "roms").mkdir()
            shutil.copy(ROOT / "roms" / "etos256uk.img", cwd / "roms")
            args[:2] = [str(Path(gui).resolve()), str(cwd / "roms" / "etos256uk.img")]
        if name in ("tos-install", "user-rom-selector", "user-rom-preset"):
            # Une image absente des dossiers roms/ : EmuTOS dont le dernier octet de remplissage change.
            data = bytearray(disk.read_bytes())
            data[-1] ^= 0x01
            disk.write_bytes(bytes(data))
        if name in ("paint-import", "paint-falcon-import"):
            disk = ROOT / "tests/reference/spec512_view.png"  # réponse au sélecteur d’images
        if name == "paint-spectrum":
            # Un plan rempli et la couleur 1 rouge à chaque recharge de palette.
            disk = disk_dir / "red.SPU"
            disk.write_bytes(bytes(160) + (b"\xff\xff" + bytes(6)) * 3980
                             + (bytes(2) + b"\x07\x00" + bytes(28)) * 597)
        done = subprocess.run(args, cwd=cwd, capture_output=True, text=True, timeout=180,
                              env=dict(os.environ, XDG_CONFIG_HOME=tmp, TMPDIR=tmp, NEOST_OPEN_FILE=str(disk),
                                       **CASE_ENV.get(name, {})))
        if name == "paint-spectrum":
            folder = Path(tmp) / "neost-harness/pictures"
            spu = list(folder.glob("*.SPU"))
            spc = list(folder.glob("*.SPC"))
            disks = list(folder.glob("*.st"))
            roundtrip = (len(spu) == len(spc) == len(disks) == 1 and spu[0].read_bytes() == disk.read_bytes()
                         and spc[0].read_bytes().startswith(b"SP") and disks[0].stat().st_size == 737280
                         and disks[0].name in done.stderr.split("state paint-cancelled:")[-1])
        shots = list(Path(tmp).glob("neost-harness/screenshots/*.png"))
        pictures = {p.name: p.read_bytes() for p in Path(tmp).glob("neost-harness/pictures/*")}
        videos = list(Path(tmp).glob("neost-harness/recordings/*.avi"))
        video = videos[0].read_bytes() if len(videos) == 1 else b""
        states = sorted(p.name for p in Path(tmp).glob("neost-harness/states/*"))
        megademo = megademo_check(Path(tmp)) if name == "welcome-megademo" else None
    log = done.stderr + done.stdout
    if os.environ.get("NEOST_GUI_LOG_DIR"):                 # journal complet de chaque parcours, pour enquêter
        log_dir = Path(os.environ["NEOST_GUI_LOG_DIR"])
        log_dir.mkdir(parents=True, exist_ok=True)
        (log_dir / f"{name}.log").write_text(log)
    errors = [l for l in log.splitlines() if "FAILED" in l and not any(e in l for e in EXPECTED_FAILED)]
    if "[harness] offscreen rendering, virtual audio" not in log:
        errors.append("le harnais n'a pas activé le rendu hors écran")
    if "(null output)" not in log or "(machine output)" in log:
        errors.append("la sortie audio de l'Atari doit rester virtuelle")
    if "[DriveSound] Silent run, no output device" not in log or "Independent mechanical effects output ready" in log:
        errors.append("les bruits du lecteur doivent rester sans sortie hôte")
    if done.returncode:
        errors.append(f"code {done.returncode}")
    if "journey-end" not in log.replace("script: state journey-end", ""):
        errors.append("le run s'est terminé avant la fin du script : allonger FRAMES")
    errors += [f"absent : {t}" for t in expected if t not in log]
    if name == "states-and-screenshot":
        if len(shots) != 1:
            errors.append(f"captures d'écran : {len(shots)} au lieu de 1")
        if states != ["slot2.state", "slot2.state.cfg", "slot2.state.png", "slot2.state.txt"]:
            errors.append(f"fichiers d'états : {states}")
        if log.count("save OK") != 2:
            errors.append("remplacer l'emplacement 2 n'a rien écrit")
    if name == "record-video":
        # RIFF complet, et des images non vides : plus d'une trame sur deux porte un JPEG entier.
        if video[:4] != b"RIFF" or int.from_bytes(video[4:8], "little") != len(video) - 8:
            errors.append(f"AVI absent ou tronqué ({len(video)} octets)")
        elif video.count(b"\xff\xd8\xff") < int.from_bytes(video[48:52], "little") // 2 or video.count(b"\xff\xd8\xff") < 30:
            errors.append("AVI presque sans image")
    errors += [f"présent : {t}" for t in forbidden if t in log]
    if megademo:
        errors.append(megademo)
    if name == "paint-spectrum" and not roundtrip:
        errors.append("export Spectrum ou confirmation de démarrage incorrecte")
    if name == "paint-import":
        states = paint_states(log)
        for tag, undo, redo, paused in [("preview",0,0,0), ("applied",1,0,1), ("reverted",0,1,1), ("restored",1,0,1)]:
            state = states.get("paint-" + tag, {})
            if tuple(state.get(k) for k in ("undo","redo","paused")) != tuple(map(str, (undo,redo,paused))):
                errors.append(f"import {tag} : historique ou pause incorrects")
    if name == "picture-shape":
        errors += shape_checks("\n".join(log.splitlines()).split("fenetre 12x", 1)[-1].split("\n", 1)[-1])
    if name == "paint-editor":
        errors += paint_checks(log)
    if name in VIDEO_PRG and any("state paint-native" in c for c in commands):
        errors += paint_native_checks(log, name)
    if name in ("paint-tt-export", "paint-falcon-import"):
        errors += paint_st_format_checks(log, name, pictures)
    if name == "debugger-keys":
        errors += debugger_checks(log)
    if name == "beam-inspector" and log.count("[beam] stop (reached)") != 4:
        errors.append(f"courses du faisceau arrivées : {log.count('[beam] stop (reached)')} sur 4")
    if name == "watch-keyboard":
        errors += keyboard_checks(log)
    if name == "debugger-edit":
        errors += edit_checks(log)
    if name == "debugger-assemble" and not dbg_states(log).get("assembled", {}).get("mem", "").startswith("30 3C 12 34 4E 71"):
        errors.append(f"octets assemblés : {dbg_states(log).get('assembled')}")
    if name == "debugger-views":
        errors += views_checks(log)
    if name == "profiler":
        # Une trame PAL du ST : 160 256 cycles à 8 MHz (512 × 313), STOP compris.
        runs = [(int(n), int(c)) for n, c in re.findall(r"\[profiler\] stopped: (\d+) instructions, (\d+) cycles", log)]
        if len(runs) != 2 or not 150000 <= runs[0][1] <= 170000 or runs[1][0] <= runs[0][0]:
            errors.append(f"(instructions, cycles) d'une trame puis de l'intervalle : {runs}")
    if name == "debugger-stepback":
        errors += stepback_checks(log)
    if name == "debugger-dwarf" and dict(re.findall(r"\[heatmap\] state (dwarf-\S+):.*? bp=(\d+)", log)).get("dwarf-bp") != "2":
        errors.append("fx.c:10 non ajouté à la liste des points d'arrêt")
    if name == "debugger-breaklist":
        wr = dict(re.findall(r"\[heatmap\] state (bl-\S+):.*? wr=(\d+)", log))
        if wr != {"bl-added": "1", "bl-disabled": "0", "bl-enabled": "1"}:
            errors.append(f"plage d'écriture armée, désarmée, réarmée : {wr}")
    if name == "paint-raster" and paint_states(log).get("paint-raster", {}).get("palwarn") != "1":
        errors.append("rasters de palette non signalés")
    if name.startswith("net-disk-"):
        nd = dict(re.findall(r"\[netdisk\] state (\S+): (.*)", log))
        want = {"net-disk-decline": {"net-offer": "advice=offer", "net-declined": "advice=none declined=1"},
                "net-disk-plug": {"net-plugged": "advice=none declined=0 asked=1 card=1"},
                "net-disk-port-taken": {"net-port": "advice=port-taken", "net-port-noted": "advice=none declined=1"}}[name]
        for tag, text in want.items():
            if text not in nd.get(tag, ""):
                errors.append(f"{tag} : « {nd.get(tag)} » sans « {text} »")
    if name in ("paint-ste-scroll", "paint-overscan"):
        st = paint_states(log).get("paint-shift", {})
        shown, left = (st.get("preview", "0/1").split("/") + ["1"])[:2]
        if st.get("undo") != "1" or shown == "0" or left != "0":
            errors.append(f"trait à l'arrêt : aperçu {st.get('preview')}, undo {st.get('undo')}")
    if name == "paint-raster":
        st = paint_states(log).get("paint-raster-line", {})
        if st.get("undo") != "1" or st.get("shown") != st.get("argb") or st.get("preview", "0/1").split("/")[1] != "0":
            errors.append(f"trait à l'arrêt sur les rasters : {st.get('shown')} au lieu de {st.get('argb')} "
                          f"(aperçu {st.get('preview')}, undo {st.get('undo')})")
    print(("ÉCHEC " if errors else "OK    ") + name + "".join(f"\n      {e}" for e in errors[:6]))
    return not errors


def megademo_check(tmp):
    """La Megademo a démarré : l'écran capturé n'est ni noir ni le bureau EmuTOS (fond vert, trois couleurs)."""
    shots = sorted(tmp.glob("megademo-*.ppm"))
    if not shots:
        return "capture de la Megademo absente"
    if os.environ.get("NEOST_GUI_SHOTS"):                  # à regarder
        shutil.copy(shots[-1], Path(SHOTS) / "welcome-megademo.ppm")
    data = shots[-1].read_bytes()
    head = data.split(b"\n", 3)
    w, h = map(int, head[1].split())
    px = head[3]
    centre = [px[(y * w + x) * 3:(y * w + x) * 3 + 3] for y in range(h // 4, 3 * h // 4, 2) for x in range(w // 4, 3 * w // 4, 2)]
    colours = len(set(centre))
    green = sum(1 for p in centre if p[1] > 160 and p[0] < 100 and p[2] < 100) / len(centre)
    if colours <= 8 or green > 0.3:
        return f"Megademo non démarrée : {colours} couleurs au centre, {green:.0%} de vert ({shots[-1].name})"
    return None


def debugger_checks(log):
    """Touches à l'Atari tant que l'écran a le focus, au débogueur seul ensuite ; un arrêt par pas, PC centré."""
    stk = dict(re.findall(r"\[heatmap\] state (\S+):.*? stkeys=(\d+)", log))
    e = []
    if len(stk) < 4:
        return [f"états absents : {sorted(stk)}"]
    if int(stk["screen-after"]) - int(stk["screen-before"]) < 3:
        e.append(f"écran au premier plan : Espace, F7, Tab ne sont pas allés à l'Atari ({stk})")
    if stk["dbg-keys"] != stk["dbg-paused"]:
        e.append(f"débogueur au premier plan : une touche est partie à l'Atari ({stk})")
    stops = re.findall(r"\[debugger\] stop pc=\$([0-9A-F]+) last=(-?\d+) focus=(\d)", log)
    if len(stops) < 4 or any(f != "1" for _, _, f in stops):
        e.append(f"arrêts : {stops}")
    # Après Tab, le curseur est revenu au PC du dernier arrêt, et la vue le suit.
    tabs = re.findall(r"\[debugger\] key Tab -> cursor=\$([0-9A-F]+) top=\$([0-9A-F]+) follow=(\d)", log)
    if not tabs or not stops or tabs[-1][0] != stops[-1][0] or tabs[-1][2] != "1":
        e.append(f"Tab ne ramène pas au PC : {tabs[-1:]} / {stops[-1:]}")
    elif int(tabs[-1][1], 16) >= int(tabs[-1][0], 16):
        e.append("PC non centré : aucune ligne au-dessus")
    return e


def dbg_states(log):
    """Lignes « dbgstate » du harnais : registres et octets de la vue mémoire, par étiquette."""
    return {tag: dict(re.findall(r"(\w+)=(\$?[0-9A-F-]+(?: [0-9A-F-]{2})*)", rest))
            for tag, rest in re.findall(r"\[heatmap\] dbgstate (\S+): (.*)", log)}


def edit_checks(log):
    st = dbg_states(log)
    e = []
    mem = st.get("mem-edited", {}).get("mem", "")
    if not mem.startswith("AB CD 5A"):
        e.append(f"octets écrits : {mem!r} au lieu de AB CD 5A")
    reg = st.get("reg-edited", {})
    if reg and int(reg["d0"][1:], 16) != (int(reg["a0"][1:], 16) + 0x10) & 0xFFFFFFFF:
        e.append(f"D0 ≠ A0+$10 : {reg}")
    if st.get("pc-edited", {}).get("pc") != "$00010000":
        e.append(f"PC non posé : {st.get('pc-edited')}")
    return e


def views_checks(log):
    """Vue mémoire sur A7, listing sur le PC ; fermées par « Play », rouvertes avec leur expression."""
    st = {t: (a7, v) for t, a7, v in re.findall(r"\[heatmap\] dbgstate (\S+): .*? a7=\$([0-9A-F]+) .*? views=(\S+)", log)}
    e = []
    a7, v = st.get("views-open", ("", ""))
    if f"m2@{int(a7 or '0', 16):X}:a7" not in v or "d2@" not in v or ":pc" not in v:
        e.append(f"vues ouvertes : {v} (a7=${a7})")
    if st.get("views-closed", ("", ""))[1] != "-":
        e.append(f"« Play » n'a pas fermé les vues : {st.get('views-closed')}")
    back = st.get("views-back", ("", ""))[1]
    if ":a7" not in back or ":pc" not in back:
        e.append(f"disposition rappelée sans ses vues : {back}")
    return e


def stepback_checks(log):
    st = {t: rest for t, rest in re.findall(r"\[heatmap\] dbgstate (\S+): (.*?) views=", log)}
    e = []
    # Trois instructions peuvent faire un tour de boucle et retrouver le PC de départ.
    # Comparer aussi les arrêts intermédiaires dans les deux sens.
    for step, back in (("sb-start", "sb-back"), ("sb-one", "sb-one-back"), ("sb-two", "sb-two-back")):
        if not st.get(step) or st[step] != st.get(back):
            e.append(f"retour sur {step} incorrect : {st.get(step)} / {st.get(back)}")
    if not st.get("sb-ahead") or all(st.get("sb-start") == st.get(t) for t in ("sb-one", "sb-two", "sb-ahead")):
        e.append("les trois pas n'ont rien changé")
    backs = re.findall(r"\[debugger\] step back to pc=\$\w+ \((\d+) instructions replayed", log)
    if len(backs) != 5 or int(backs[-2]) < 100 or int(backs[-1]) < 100:
        e.append(f"pas en arrière servis (les deux derniers rejouent une course) : {backs}")
    if not st.get("sb-keys") or st.get("sb-keys") == st.get("sb-keys-back"):
        e.append(f"course arrêtée par Ctrl+Alt+P, touche tapée : pas en arrière sans effet ({st.get('sb-keys')})")
    return e


def keyboard_checks(log):
    """Watch et inspecteur du faisceau ouverts : Tab et A partent à l'Atari, aucun champ ne prend le clavier."""
    st = {t: dict(kv.split("=", 1) for kv in rest.split() if "=" in kv)
          for t, rest in re.findall(r"\[heatmap\] state (\S+): (.*)", log)}
    need = ["wk-open", "wk-tab", "wk-a", "wk-typed", "bi-open", "bi-keys"]
    if any(t not in st for t in need):
        return [f"états absents : {sorted(st)}"]
    k = {t: int(st[t]["stkeys"]) for t in need}
    e = []
    if k["wk-tab"] != k["wk-open"] + 1 or st["wk-tab"]["wantkbd"] != "0":
        e.append(f"Watch ouverte : Tab a pris le champ au lieu d'aller à l'Atari ({k}, wantkbd={st['wk-tab']['wantkbd']})")
    if k["wk-a"] != k["wk-tab"] + 1 or st["wk-a"]["wantkbd"] != "0":
        e.append(f"Watch ouverte : A n'est pas allé à l'Atari ({k})")
    if int(st["wk-typed"].get("watch", -9)) != int(st["wk-a"].get("watch", -9)) + 1:
        e.append("champ de Watch cliqué : la saisie n'a pas ajouté de ligne")
    if k["bi-keys"] != k["bi-open"] + 2 or st["bi-keys"]["wantkbd"] != "0":
        e.append(f"inspecteur du faisceau au premier plan : Tab ou A n'est pas allé à l'Atari ({k})")
    return e


def paint_states(log):
    """Lignes « [paint] state TAG: clé=valeur … » du harnais, par étiquette."""
    states = {}
    for tag, rest in re.findall(r"\[paint\] state (\S+): (.*)", log):
        states[tag] = dict(kv.split("=", 1) for kv in rest.split() if "=" in kv)
    return states


def paint_native_checks(log, name):
    """TT et Falcon : 8 plans ou vrai-couleur, un trait posé, montré à l'arrêt tel que la RAM le dit."""
    st = paint_states(log).get("paint-native")
    if not st:
        return ["état paint-native absent"]
    want = VIDEO_PLANES.get(name, "8")
    e = []
    if st["planes"] != want or st["machine"] != VIDEO_PRG[name][0]:
        e.append(f"image de {st['planes']} plans sur {st['machine']}")
    if st["undo"] != "1" or st["px"] != ("65535" if want == "16" else "1"):
        e.append(f"trait absent : undo={st['undo']} px={st['px']}")
    if st["shown"] != st["argb"] or st["preview"] != "1/0":
        e.append(f"écran à l'arrêt : {st['shown']} au lieu de {st['argb']} (aperçu {st['preview']})")
    return e


def paint_st_format_checks(log, name, pictures):
    """TT et Falcon en résolution ST : le Degas exporté porte la palette montrée ; l'image importée
    s'applique, s'annule et revient, palette comprise."""
    e = []
    if name == "paint-tt-export":
        pi1 = [data for n, data in pictures.items() if n.endswith(".PI1")]
        if len(pi1) != 1 or len(pi1[0]) != 32034 or pi1[0][:2] != b"\0\0":
            return [f"Degas du TT absent ou mal formé : {sorted(pictures)}"]
        words = struct.unpack(">16H", pi1[0][2:34])
        if len(set(words)) < 4:
            e.append(f"palette Degas du TT sans couleurs : {words}")
        return e
    states = paint_states(log)
    for tag, undo, redo, paused in [("applied", 1, 0, 1), ("reverted", 0, 1, 1), ("restored", 1, 0, 1)]:
        state = states.get("paint-" + tag, {})
        if tuple(state.get(k) for k in ("undo", "redo", "paused", "machine")) != (str(undo), str(redo), str(paused), "falcon"):
            e.append(f"import Falcon {tag} : {state}")
    return e


def shape_checks(log):
    """Forme mesurée sur l'image affichée, et place reprise à chaque choix."""
    errors, seen = [], []
    for area_w, area_h, w, h, cols, rows in re.findall(
            r"\[scale\] fenetre (\d+)x(\d+), image (\d+)x(\d+) px ecran pour ([\d.]+) colonnes et ([\d.]+) lignes", log):
        area_w, area_h, w, h, cols, rows = map(float, (area_w, area_h, w, h, cols, rows))
        ratio = (w / cols * (640 if cols > 480 else 320)) / (h / rows * 200)   # moyenne résolution : 640 colonnes
        seen.append(round(ratio, 2))
        if abs(w - area_w) > 1 and abs(h - area_h) > 1:
            errors.append(f"forme {ratio:.2f} : image {w:.0f}x{h:.0f} plus petite que la place {area_w:.0f}x{area_h:.0f}")
    seen = [r for i, r in enumerate(seen) if i == 0 or r != seen[i - 1]]        # changement de résolution : même forme
    want = [1.40, 1.22, 1.33, 1.47, 1.50, 1.60, 1.78, 1.40, 1.60]
    if len(seen) != len(want) or any(abs(a - b) > 0.011 for a, b in zip(seen, want)):
        errors.append(f"formes affichées {seen} au lieu de {want}")
    return errors


def paint_checks(log):
    """Le trait est en RAM et à l'écran, il s'annule et revient ; les touches ne partent pas à l'Atari."""
    st = paint_states(log)
    want = ["paint-before", "paint-line", "paint-undone", "paint-redone", "paint-key", "paint-locked",
            "paint-running", "paint-unfocused", "paint-from-bitmap", "paint-reset"]
    missing = [t for t in want if t not in st]
    if missing:
        return [f"états absents : {missing}"]
    e = []
    before, line, undone, redone = st["paint-before"], st["paint-line"], st["paint-undone"], st["paint-redone"]
    if before["paused"] != "1" or line["paused"] != "1":
        e.append("la machine n'était pas à l'arrêt pendant le tracé")
    if before["hover"] != line["hover"] or before["hover"].startswith("-1"):
        e.append(f"pointeur hors de l'image ou déplacé : {before['hover']} / {line['hover']}")
    if line["px"] != line["colors"].split("/")[0] or line["px"] == before["px"]:
        e.append(f"RAM : pixel {line['px']} après le trait (avant {before['px']}, couleur {line['colors']})")
    if line["undo"] != "1":
        e.append(f"trait non noté : undo={line['undo']}")
    if line["shown"] != line["argb"] or line["preview"].split("/")[0] == "0":
        e.append(f"écran à l'arrêt : {line['shown']} au lieu de {line['argb']} (aperçu {line['preview']})")
    if undone["px"] != before["px"] or undone["redo"] != "1" or undone["shown"] != before["shown"]:
        e.append(f"annuler : pixel {undone['px']} (attendu {before['px']}), écran {undone['shown']}")
    if redone["px"] != line["px"] or redone["undo"] != "1" or redone["shown"] != line["argb"]:
        e.append(f"rétablir : pixel {redone['px']}, écran {redone['shown']}")
    key = st["paint-key"]
    if key["tool"] != "pencil" or key["stkeys"] != redone["stkeys"]:
        e.append(f"touche P : outil {key['tool']}, touches Atari {redone['stkeys']} -> {key['stkeys']}")
    if st["paint-locked"]["follow"] != "0":
        e.append("adresse non verrouillée")
    run = st["paint-running"]
    if run["paused"] != "0" or run["shown"] != line["argb"] or run["px"] != line["px"]:
        e.append(f"après la reprise : écran {run['shown']}, pixel {run['px']}")
    unf = st["paint-unfocused"]
    if unf["tool"] != "pencil" or int(unf["stkeys"]) <= int(run["stkeys"]):
        e.append(f"fenêtre sans le focus : outil {unf['tool']}, touches Atari {run['stkeys']} -> {unf['stkeys']}")
    fb = st["paint-from-bitmap"]
    if fb["follow"] != "1" or fb["open"] != "1":
        e.append("Open in Paint editor : l'éditeur ne suit pas l'écran du Bitmap explorer")
    if any(st[t]["palwarn"] != "0" for t in ("paint-before", "paint-running")):
        e.append("palette signalée changeante sur le bureau du TOS")
    if st["paint-reset"]["undo"] != "0" or st["paint-reset"]["redo"] != "0":
        e.append("reset : l'historique n'est pas vidé")
    return e


def labels_exist():
    """La recherche de Configuration cite des libellés : chacun doit encore s'afficher quelque part."""
    index = (ROOT / "src/gui/SettingsIndex.hpp").read_text()
    labels = re.findall(r'\{kCfg\w+, "([^"]+)"', index)
    code = "".join((ROOT / "src/gui" / f).read_text() for f in ("ConfigWindow.cpp", "MediaPages.cpp", "CrtUi.cpp"))
    lost = [l for l in labels if l not in code]
    print(("ÉCHEC " if lost or len(labels) < 30 else "OK    ") + f"settings-index ({len(labels)} libellés)"
          + "".join(f"\n      absent : {l}" for l in lost))
    return not lost and len(labels) >= 30


def interface_zoom(gui, initial):
    submenu = click("Display") + click("Interface")
    commands = ["state zoom-initial"] + submenu + click("Zoom in") + ["state zoom-increased"]
    commands += submenu + click("Zoom out") + ["state zoom-restored"]
    commands += submenu + ["item ##uiscale", "wait 2", "drag left 680 0 8", "wait 6", "state zoom-maximum"]
    commands += ["key ctrl+alt+0", "wait 6", "state zoom-reset"]
    commands += submenu + click("Zoom in") + submenu + click("Reset to 100 %") + ["state zoom-menu-reset"]
    expected = [f"state {tag}: ui={scale} " for tag, scale in (
        ("zoom-initial", initial), ("zoom-increased", initial + 10),
        ("zoom-restored", initial), ("zoom-maximum", 600),
        ("zoom-reset", 100), ("zoom-menu-reset", 100),
    )]
    return run(gui, "interface-zoom", commands, expected, [])


def main():
    gui = sys.argv[1] if len(sys.argv) > 1 else str(ROOT / "build" / "neost")
    if len(sys.argv) == 4 and sys.argv[2] == "--interface-zoom":
        return 0 if interface_zoom(gui, int(sys.argv[3])) else 1
    if len(sys.argv) == 4 and sys.argv[2] == "--only":     # un parcours : python3 tools/run_gui_windows.py build/neost --only NOM
        return 0 if run(gui, sys.argv[3], *CASES[sys.argv[3]]) else 1
    ok = [labels_exist()]
    with ThreadPoolExecutor(WORKERS) as pool:
        ok += pool.map(lambda item: run(gui, item[0], *item[1]), CASES.items())
    print(f"{sum(ok)}/{len(ok)} parcours d'interface")
    return 0 if all(ok) else 1


if __name__ == "__main__":
    sys.exit(main())
