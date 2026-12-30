#!/usr/bin/env python3
# =============================================================================
#  run_all.py — Orchestrateur des suites de test NeoST par PALIERS.
#
#    --tier fast : P0 (auto-tests logique : glue + spec512) + P1 (verdicts série).
#                  Secondes, sans oracle ni disque externe → garde de commit / hook.
#    --tier full : fast + P2 (tous les étalons pixel + contrôle de provenance des réfs).
#                  Nécessite les disques/oracles présents (les optionnels absents = SKIP).
#
#    --install-hook / --uninstall-hook : (dé)installe un hook git pre-push (opt-in)
#                  qui lance « run_all.py --tier fast » avant chaque push.
#
#  Chaque étape est une sous-suite existante ; run_all agrège les codes de sortie.
#
#  (c) 2026 VERHILLE Arnaud — projet NeoST.
# =============================================================================
from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys
import time
from datetime import date
from pathlib import Path

from suite_result import PREFIX, parse_counts

ROOT = Path(__file__).resolve().parent.parent
# Suffixe .exe sous Windows : sans lui, le binaire est cherché sous un nom qui
# n'existe pas et la suite se déclare « non bâtie » — la seule plateforme livrée
# où les tests ne pouvaient pas tourner du tout.
_EXE = ".exe" if sys.platform == "win32" else ""
TOOLS = ROOT / "tools"
HEADLESS = ROOT / "build" / ("neost-headless" + _EXE)
SELFTEST = ROOT / "build" / ("neost-selftest" + _EXE)
GUI = ROOT / "build" / ("neost" + _EXE)


def selftest_ids() -> str:
    # A19 (audit 2026-08-27) : cette liste était CODÉE EN DUR — et elle avait produit
    # un ORPHELIN : serloop_selftest, présent au manifeste, n'était exécuté par AUCUN
    # palier, ni localement ni en CI, sans qu'aucun garde-fou puisse le voir (le refus
    # d'ID inconnu de run_etalons attrape les IDs SUPPRIMÉS, pas les oubliés).
    # Sélection PAR TYPE depuis etalons.json : un selftest ajouté au manifeste est
    # exécuté d'office.
    man = json.loads((TOOLS / "etalons.json").read_text())
    entries = man["etalons"] if isinstance(man, dict) and "etalons" in man else man
    ids = [e["id"] for e in entries if str(e.get("type", "")).endswith("_selftest")]
    if not ids:
        print("etalons.json : AUCUN *_selftest — manifeste cassé ?", file=sys.stderr)
        sys.exit(2)
    return ",".join(ids)


# Étapes par palier : (identifiant de rejeu, libellé, [argv]). Exécutées dans l'ordre ; tout code ≠ 0 = échec.
FAST = [
    ("grade-census", "Grades A à F et révisions des citations D",
     [sys.executable, str(TOOLS / "grade_census.py")]),
    # Logique PURE, sans machine ni ROM (chemins hôte, parseurs, formats) : le seul
    # palier qui exerce la sémantique de chemins WINDOWS depuis un Mac ou une CI
    # Linux. Sans lui, l'issue #37 restait invisible partout où on développe.
    ("selftest", "P0 auto-test logique pure (hostpath — sémantiques POSIX ET Windows)",
     [str(SELFTEST)]),
    ("selftest-etalons", "P0 auto-tests logique (tous les *_selftest du manifeste etalons.json)",
     [sys.executable, str(TOOLS / "run_etalons.py"), "--only", selftest_ids()]),
    # A30 : fuzzing des parseurs d'images disquette. decodeMsa/decodeDim/StxImage
    # ::parse sont les seules fonctions qui digèrent un fichier venu de l'extérieur.
    # 20 000 itérations déterministes (graine fixe) — le verdict est reproductible,
    # et le job `sanitizers` de la CI rend le harnais MORDANT (ASan/UBSan).
    ("fuzz-disk", "Fuzzing des parseurs d'images disquette (.msa / .dim / .stx / .ipf, .wd1772, FDC)",
     [str(ROOT / "build" / ("neost-fuzz-disk" + _EXE))]),
    # A44 : fuzzing du chargement des états (état nu ST/STE/Mega STE, état avec média
    # borné par un résolveur : aucun fichier hors du dossier des disquettes n'est touché).
    # ROM factice, aucune dépendance ; 150 itérations par étage (~2 s).
    ("fuzz-state", "Fuzzing du chargement des états (état nu, état avec média, fichiers hors dossier)",
     [str(ROOT / "build" / ("neost-fuzz-state" + _EXE)), "--iters", "150"]),
    # Chasse du 2026-12-08 : feuilles .cue tirées d'une grammaire puis commandes SCSI et
    # ATAPI, et PTD semi-structurés de l'ISP1160. Graine fixe ; MORDANT sous ASan/UBSan.
    ("fuzz-devices", "Fuzzing du lecteur de CD (.cue, SCSI/ATAPI) et de l'USB du NetUSBee",
     [str(ROOT / "build" / ("neost-fuzz-devices" + _EXE)), "--iters", "300"]),
    # A20 : WRITE TRACK STX (reinterpretSaveTrack + round-trip .wd1772) sur une image
    # FORGÉE en mémoire — le seul test du parseur Pasti, resté EXCLUDE_FROM_ALL et
    # jamais lancé jusqu'à l'audit du 2026-08-27.
    ("stx-test", "P0 STX WRITE TRACK (image forgée, ré-interprétation + round-trip .wd1772)",
     [str(ROOT / "build" / ("neost-stx-test" + _EXE))]),
    # A27 : la boucle rapide était AVEUGLE au rendu — « avant de conclure, --tier
    # full » n'était qu'une discipline humaine, et des commits ont déjà sur-promis
    # sur cette base. Quatre étalons pixel COURTS (250-400 trames, ~2 s en parallèle),
    # quatre sous-systèmes distincts (bordures Glue, exceptions CPU, scroll STE,
    # blitter/ordonnanceur), TOUS sur ROM EmuTOS libre : le palier fast reste
    # prêt-à-purge (§ BLOQUANT RELEASE).
    ("pixels-fast", "Pixels rapides (overscan_top + trace_odd + scroll_8264 + blitter_timer)",
     [sys.executable, str(TOOLS / "run_etalons.py"), "--only",
      "overscan_top,trace_odd,scroll_8264,blitter_timer"]),
    # Les sept tests BLiTTER de Cyprian (exxosforum t=79), dont cinq jugés sur une image de son
    # STE réel : bloquants de release depuis la 0.7.5 (docs/RELEASE.md). EmuTOS 256 FR seul ici
    # (~7 s) ; la passe TOS 1.62 UK est au palier full. Archives versionnées dans
    # disks/etalons/cyprian/ (licence libre confirmée par Cyprian, 2026-12-10) : une archive
    # absente ou altérée y est un échec, plus un « non exécuté ».
    ("cyprian-blitter-etos", "Tests BLiTTER de Cyprian sur STE (photos d'un STE réel, EmuTOS 256 FR)",
     [sys.executable, str(TOOLS / "run_cyprian_blitter.py"), "--rom", "etos"]),
    # Intégrité des ANCRES de la doc (chantier A7). Instantané, aucune machine : la
    # convention du projet veut que le SYMBOLE fasse foi (les fichier:ligne dérivent),
    # or rien ne vérifiait qu'ils existent encore. Après le renommage
    # Blitter::stallCpu → billCycles, l'inventaire pointait dans le vide.
    ("check-doc-anchors", "Ancres de documentation (les symboles cités existent-ils encore ?)",
     [sys.executable, str(TOOLS / "check_doc_anchors.py")]),
    # Pictogrammes de l'interface : une icône se perd en SILENCE, de deux façons —
    # codepoint absent de la police d'icônes, ou revendiqué AUSSI par la police de
    # texte (DejaVu Sans occupe U+F000-F003, ImGui garde la 1re source qui sait
    # fournir le glyphe). Vécu le 2026-08-30 sur la note de la page MIDI. Logique
    # pure, sans machine ni ROM : sa place est ici.
    ("check-icon-glyphs", "Pictogrammes de l'interface (présents dans la police, non masqués)",
     [sys.executable, str(TOOLS / "check_icon_glyphs.py")]),
    # A26 : les ancres gardent les SYMBOLES, ceci garde les CHIFFRES — la dérive
    # constatée par l'audit (huit affirmations périmées corrigées à la main) était
    # précisément là où personne ne recompte.
    ("check-doc-claims", "Affirmations chiffrées de la doc (les nombres cités disent-ils encore vrai ?)",
     [sys.executable, str(TOOLS / "check_doc_claims.py")]),
    # Purge § BLOQUANT, pas 5 (2026-08-28) : les ancres gardent les symboles, les
    # chiffres gardent les nombres, ceci garde les LICENCES. Huit jobs de CI
    # vérifiaient que les fichiers de licence accompagnent les paquets ; aucun ne
    # lisait leur contenu, et GLFW — statique dans tous les paquets de bureau —
    # n'y était nommé nulle part.
    ("check-licenses", "Composants tiers livrés (chacun est-il nommé, avec sa licence ?)",
     [sys.executable, str(TOOLS / "check_licenses.py")]),
    # A34 : les ~83 verrous NEOST_* du cœur sont-ils tous CLASSÉS — comportement
    # d'émulation ou simple trace ? Un verrou de comportement non recensé, c'est
    # quelque chose qui peut changer l'émulation sans qu'aucun fichier ne le dise.
    ("check-env-locks", "Verrous NEOST_* du cœur (comportement d'émulation vs trace)",
     [sys.executable, str(TOOLS / "check_env_locks.py")]),
    # A37 : les trois numéros de version (CMakeLists, « Version courante », dernière
    # en-tête de release) disent-ils la même chose ? Et un numéro sauté est-il
    # expliqué ? Trois tags le même jour et une 0.5.3 disparue sans trace venaient
    # d'une seule cause : rien ne le vérifiait. Cf. docs/RELEASE.md.
    ("check-release", "Cohérence de version (CMakeLists ↔ CHANGELOG ↔ releases)",
     [sys.executable, str(TOOLS / "check_release.py")]),
    # Le .info du cœur libretro part tel quel dans libretro-core-info : RetroArch l'affiche
    # avant de charger le module. Extensions, version, licence SPDX et micrologiciels
    # doivent dire ce que dit le module (retro_get_system_info) et le projet.
    ("check-libretro-info", "Fichier .info du cœur libretro (module, version, licence SPDX)",
     [sys.executable, str(TOOLS / "check_libretro_info.py")]),
    # Auto-tests du HARNAIS lui-même (chantier A4). L'instrument produit TOUTE la
    # preuve du projet, et il avait des pannes silencieuses : trois « bloquants » sur
    # huit venaient de lui lors du balayage du 2026-08-25 (options de pilotage non
    # répétables). Un instrument non testé fabrique des bugs qui n'existent pas.
    ("check-headless-options", "Harnais headless (options de pilotage : répétabilité, durée d'appui, scancodes)",
     [sys.executable, str(TOOLS / "check_headless_options.py")]),
    # Un blit HOG de plusieurs trames : l'instruction est GARÉE à chaque fin de trame
    # (core/EmuFiber), à l'octet près comme d'un seul tenant ; état refusé, reset propre.
    ("check-hog-park", "Blit HOG de plusieurs trames (instruction garée, accord à l'octet, reset)",
     [sys.executable, str(TOOLS / "check_hog_park.py")]),
    ("check-game-replays", "Verdicts des rejeux (halt, captures manquantes, diagnostics séparés)",
     [sys.executable, str(TOOLS / "check_game_replays.py")]),
    ("check-gemdos-ab", "Verdicts GEMDOS A/B (sortie headless, journaux série et mesures Ptermres)",
     [sys.executable, str(TOOLS / "check_gemdos_ab.py")]),
    ("check-suite-result", "Bilan des sous-suites (cas exécutés, sautés et en échec)",
     [sys.executable, str(TOOLS / "check_suite_result.py")]),
    ("check-spec512-verdicts", "Verdicts Spectrum 512 (ROM absentes, couverture partielle, références préservées)",
     [sys.executable, str(TOOLS / "check_spec512_verdicts.py")]),
    ("check-perfbench", "Verdicts du banc de débit (mesures simulées)",
     [sys.executable, str(TOOLS / "check_perfbench.py")]),
    ("check-compare-titles", "Comparateur de titres (pixels RGB, boutons et déplacements datés)",
     [sys.executable, str(TOOLS / "check_compare_titles.py")]),
    ("selftests", "P1 verdicts série (cartouche diagnostic)",
     [sys.executable, str(TOOLS / "run_selftests.py")]),
    ("check-cyclebench", "Verdicts du banc de cycles (captures et périodes)",
     [sys.executable, str(TOOLS / "check_cyclebench.py")]),
    ("cyclebench", "Cycle-bench (auto-régression du modèle de cycle 68000)",
     [sys.executable, str(TOOLS / "run_cyclebench.py")]),
    # Round-trip save-state en CONFIG PAR DÉFAUT : la régression v10 (mem_ NE2000
    # vide → tout .state rejeté au chargement, F7 mort) a vécu des semaines sans
    # qu'aucun palier ne la voie — ce verdict la rend impossible à reproduire.
    ("save-state", "Save-state round-trip (config par défaut)",
     [str(HEADLESS), "roms/etos192us.img", "--frames", "30", "--save-state-test"]),
    # Le mode serveur (--server) doit rendre EXACTEMENT ce que rend la boucle
    # --frames : un pilote externe archive des cellules et rejoue des scripts au
    # tuyau ; une divergence entre les deux chemins fausserait toute son archive,
    # et silencieusement — les deux « marchent ». Verdict MUTATION-TESTÉ.
    ("server-equiv", "Serveur == boucle --frames (observation, entrées, écran, état exporté)",
     [sys.executable, str(TOOLS / "run_server_equiv.py")]),
    # Disquette changée à chaud par le serveur (insert/eject) et lecteur B débranché
    # (--drive-b off) : on vérifie ce que voit le TOS, à toutes les phases VBL — une
    # fenêtre de changement de média trop courte passait entre ses lectures de WPRT.
    ("check-server-media", "Serveur : disquette à chaud vue par le TOS, lecteur B débranché (_nflops = 1)",
     [sys.executable, str(TOOLS / "check_server_media.py")]),
    # Pont MCP (tools/neost_mcp.py) : le scénario complet d'un agent de programmation —
    # lancer un programme fabriqué par le banc, s'arrêter sur un symbole, lire une
    # variable, avancer, capturer l'écran — et les erreurs du protocole.
    ("mcp-bridge", "Pont MCP : programme lancé, arrêt sur symbole, variable lue, capture",
     [sys.executable, str(TOOLS / "run_mcp_bridge.py")]),
    # Disquette livrée dans TOUS les paquets : elle avait été écrasée par un test
    # d'écriture secteur et n'était plus lisible sous TOS (issue #38), sans qu'aucun
    # palier ne relise jamais cette image.
    ("check-demozoo", "Import de l’export PostgreSQL Demozoo",
     [sys.executable, str(TOOLS / "check_demozoo.py")]),
    ("check-atari-legend", "Import de l’export MariaDB Atari Legend",
     [sys.executable, str(TOOLS / "check_atari_legend.py")]),
    ("check-floppy-dats", "Import des catalogues de disquettes TOSEC et No-Intro",
     [sys.executable, str(TOOLS / "check_floppy_dats.py")]),
    ("check-hd-image", "Génération d’images ACSI (dossiers, donneur et publication)",
     [sys.executable, str(TOOLS / "check_hd_image.py")]),
    ("check-fat12-structure", "Contrôle structurel FAT12 (cas limites)",
     [sys.executable, str(TOOLS / "check_fat12_structure.py")]),
    # Serveur HTTP local : fetch_disk.py écrasait une image du dossier visé (dont les
    # étalons) et gardait une page d'erreur comme disquette.
    ("check-fetch-disk", "Téléchargement de disquettes face à un serveur hostile (tailles, noms, écrasements)",
     [sys.executable, str(TOOLS / "check_fetch_disk.py")]),
    # net_localdns.py répondait aux RÉPONSES DNS (boucle sur un paquet usurpé) et, comme
    # net_gateway80.py, servait tout le réseau ; appimage_ls.py décompressait sans borne.
    ("check-net-helpers", "Aides réseau et lecteur d’AppImage face à des entrées forgées (pairs, en-têtes, blocs)",
     [sys.executable, str(TOOLS / "check_net_helpers.py")]),
    # spec512_flicker_check.sh annonçait « 0 flicker » sans mesure (ImageMagick 7, ROM
    # absente) ; private_assets.sh extrayait n'importe quel chemin dans le dépôt.
    ("check-shell-tools", "Scripts shell : flicker Spectrum 512, traces beam-sync et restauration des médias privés",
     [sys.executable, str(TOOLS / "check_shell_tools.py")]),
    # check_release.py excusait tout numéro sauté dès que la section existait.
    ("check-release-cases", "Contrôle de version : un numéro sauté doit être nommé au CHANGELOG",
     [sys.executable, str(TOOLS / "check_release_cases.py")]),
    # Un programme GEMDOS imprime par Bconout sur PRN : sans BUSY basse dès le branchement,
    # EmuTOS n'émettait rien (2026-12-08). Octets bruts comparés, feuille relue en PNG.
    ("printer", "Imprimante FX-80 de bout en bout sous EmuTOS (BIOS, port parallèle, feuille relue)",
     [sys.executable, str(TOOLS / "run_printer.py")]),
    ("check-disk-assets", "Disquette livrée (disks/diskA.st : FAT12 valide, conforme au générateur)",
     [sys.executable, str(TOOLS / "check_disk_assets.py")]),
    # Détecteur de wakestate de Troed : longueur d'une ligne composée, sans Hatari ni disque privé.
    ("wsdetect", "WSDETECT (Troed/SYNC : longueur de ligne par wakestate et par machine)",
     [sys.executable, str(TOOLS / "run_wsdetect.py")]),
    # Reset à chaud (bouton Reset, Apply d'une config dans le GUI) : la trame repart sur la
    # grille de 4 cycles du bus RAM. Hors grille, Spectrum 512 sortait brouillé (2026-11-13).
    ("check-frame-grid", "Reset à chaud : début de trame sur la grille de 4 cycles du bus",
     [sys.executable, str(TOOLS / "check_frame_grid.py")]),
    # Retour arrière : média écrit, changé et éjecté annulé ; état à l'octet ; reprise identique.
    ("rewind", "Retour arrière (disquette restaurée, état à l'octet, reprise identique)",
     # --disk explicite : sans disquette, la partie « média éjecté puis rendu » est sautée.
     [str(HEADLESS), "roms/etos192fr.img", "--machine", "st", "--disk", "disks/diskA.st",
      "--disk-ro", "--frames", "400", "--rewind-test"]),
    # Relevés HWTST de tiers sur de vrais Mega STE : boucle registre à 8, 16 et 16 MHz + cache.
    ("hwtst-loop", "HWTST (vitesse Mega STE, horloge CPU et cadence DMA STE/Mega STE)",
     [sys.executable, str(TOOLS / "run_hwtst_loop.py")]),
    # Le vrai pilote ENEC.STX sur la NE2000, sans réseau.
    ("sting-boot", "STinG + ENEC.STX (le vrai pilote trouve la NE2000, hors réseau)",
     [sys.executable, str(TOOLS / "run_sting_boot.py")]),
    # Empreinte de l'état complet : deux passes et une reprise de save-state, mêmes empreintes.
    ("determinism", "Déterminisme de l'état complet (empreintes, reprise de save-state)",
     [sys.executable, str(TOOLS / "run_determinism.py")]),
    # Séquenceur MIDI de bout en bout : Cubase Lite (TOS 1.04, MROS) importe un SMF et
    # le joue ; ce qui sort de l'ACIA est comparé note à note au fichier (tempo, gigue,
    # vélocités, pédale). Couvre ACIA 6850 + Timer A + GEMDOS HD + midi_simplify.py.
    ("midi-sequencer", "Séquenceur MIDI (Cubase Lite joue un SMF → notes/tempo comparés)",
     [sys.executable, str(TOOLS / "run_midi_sequencer.py")]),
]

# Les tests réseau utilisent des pairs locaux et des résolveurs simulés.
# Aucun accès Internet ; le build headless les compile quand NEOST_WITH_NET est actif.
_cache = ROOT / "build" / "CMakeCache.txt"
_net_off = _cache.exists() and "NEOST_WITH_NET:BOOL=OFF" in _cache.read_text()
NAT_STEPS = [
    ("nat-test", "NAT intégré : protocoles, fragments, IPv6 et redirections locales",
     [str(ROOT / "build" / ("neost-nat-test" + _EXE))]),
    ("resolver-test", "NAT : résolveur asynchrone, cache et durée de vie",
     [str(ROOT / "build" / ("neost-resolver-test" + _EXE))]),
    ("nat-adapter-test", "NAT : adaptateur NeoST, options et échecs de publication",
     [str(ROOT / "build" / ("neost-nat-adapter-test" + _EXE))]),
    # Anneau MIDI (extension NeoST, docs/EXTENSIONS.md) : orphelin jusqu'au 2026-11-11,
    # cité comme « contrôle local » sans qu'aucun palier ne le lance. Sockets hôte requis.
    ("midi-ring-test", "Anneau MIDI : datagrammes v1 séquencés, doublons et sources étrangères rejetés",
     [str(ROOT / "build" / ("neost-midi-ring-test" + _EXE))]),
    ("modem-test", "Modem Hayes : ATDT asynchrone, DTR (&D2/&D0), abandon, reset du PSG",
     [str(ROOT / "build" / ("neost-modem-test" + _EXE))]),
    ("nat-ne2000", "NAT à travers la NE2000 : ARP, DHCP et UDP loopback",
     [str(HEADLESS), "roms/etos192us.img", "--nat-selftest"]),
    ("nat-sting", "STinG + NAT : DNS localhost et HTTP sur serveur local",
     [sys.executable, str(TOOLS / "run_nat_sting.py")]),
]
if not _net_off:
    FAST[1:1] = NAT_STEPS

# Boot GUI (A9a, audit 2026-08-27) : build/neost était à 0 % de couverture LOCALE —
# seul le job CI xvfb le lançait. 400 trames EmuTOS + capture non uniforme, en
# harnais (--run-frames, qui depuis A9a ne réécrit PAS neost.cfg : un test ne doit
# laisser aucune trace dans l'état utilisateur). Sauté ET DIT quand il n'y a pas
# d'affichage (CI sans xvfb) ou pas de cible GUI — jamais un faux vert silencieux.
_GUI_SHOT = ROOT / "tests" / "out" / "gui_boot.ppm"
GUI_STEPS = [
    ("gui-boot", "Boot GUI (400 trames EmuTOS, capture du framebuffer)",
     # La disquette est passée EXPLICITEMENT : sans elle, le GUI monte le lecteur A du
     # neost.cfg de l'utilisateur — un banc tiers y avait laissé une image qui rendait
     # une capture uniforme, et le palier accusait le boot (2026-09-23).
     # --no-config : rien d'autre ne vient du neost.cfg de la machine (un dossier GEMDOS
     # personnel se montait en C: pendant ce test, 2026-12-08).
     [str(GUI), "roms/etos192us.img", "disks/diskA.st", "--no-config", "--run-frames", "400",
      "--shot", str(_GUI_SHOT)]),
    ("gui-boot-image", "Boot GUI — la capture montre quelque chose",
     [sys.executable, str(TOOLS / "check_ppm_nonuniform.py"), str(_GUI_SHOT)]),
    ("check-gui-captures", "GUI — échec d’écriture des captures demandées",
     [sys.executable, str(TOOLS / "check_gui_captures.py"), str(GUI)]),
    ("gui-windows", "GUI — fenêtres, palette de commandes et dispositions, à la souris et au clavier",
     [sys.executable, str(TOOLS / "run_gui_windows.py"), str(GUI)]),
]
# Palier full seulement (~3 min) : la Workstation choisie dans le menu d'un paquet factice,
# sur un compte neuf, s'installe depuis le disque de départ, démarre FreeMiNT et son terminal,
# un fichier créé sous FreeMiNT survit au redémarrage, et Graphite s'installe à son tour.
# SKIP sans build/workstation ni mtools.
GUI_FULL_STEPS = [
    ("workstation-install", "Workstation : installation depuis le menu, services, persistance de C:",
     [sys.executable, str(TOOLS / "check_workstation_install.py"), "--gui", str(GUI)]),
    # Les gestes de la carte de chaleur (~2 min) n'étaient dans aucun palier : la fusion du
    # débogueur du 2026-12-18 en a cassé trois (liste des points d'arrêt renommée, ligne
    # choisie au lieu de la première ligne) sans qu'aucun banc ne le dise.
    ("heatmap-gestures", "Carte de chaleur — gestes à la souris et au clavier, liens vers le débogueur",
     [sys.executable, str(TOOLS / "run_heatmap_gestures.py"), "--gui", str(GUI)]),
]
# Sorties qu'une étape DOIT recréer : effacées avant l'étape, exigées après. Sans cela,
# un GUI qui sortait 0 sans rien capturer laissait l'étape suivante valider la capture
# d'un run précédent.
FRESH_OUTPUTS = {"gui-boot": _GUI_SHOT}


def gui_available() -> str | None:
    """None si le boot GUI peut tourner, sinon la raison du SKIP (recensée)."""
    if not GUI.exists():
        return "cible GUI non bâtie (cmake --build build)"
    # DISPLAY/WAYLAND_DISPLAY ne veulent rien dire hors X11/Wayland : macOS a Quartz,
    # Windows a toujours un bureau dans une session interactive. Sans cette exclusion,
    # le boot GUI était sauté sur DEUX des trois plateformes livrées — donc la cible
    # `neost` n'y était jamais lancée par la suite de tests.
    if sys.platform not in ("darwin", "win32") and not os.environ.get("DISPLAY") \
            and not os.environ.get("WAYLAND_DISPLAY"):
        return "pas d'affichage (DISPLAY/WAYLAND_DISPLAY absents — xvfb-run pour forcer)"
    return None
FULL = FAST + [
    ("video-sequences", "Vidéo ST et STE, trames consécutives et bordures",
     [sys.executable, str(TOOLS / "run_video_sequences.py")]),
    ("ikbd-menus", "HD6301 — menus à la souris et au joystick (ROM et disquettes privées)",
     [sys.executable, str(TOOLS / "run_ikbd_menus.py")]),
    ("previous-states", "Reprise des sauvegardes EmuTOS des versions publiées",
     [sys.executable, str(TOOLS / "run_previous_states.py")]),
    ("game-boots", "Démarrages ST et STE contre Hatari et contrôles visuels de référence",
     [sys.executable, str(TOOLS / "run_game_replay.py"), "--manifest", str(ROOT / "tests/replays/boots.json")]),
    ("game-replays", "Parties enregistrées contre Hatari (médias privés facultatifs)",
     [sys.executable, str(TOOLS / "run_game_replay.py")]),
    *[(f"tt-boot-{case}", f"TT030 TOS 3.06 ({case}, mémoire et bureau GEM)",
       [sys.executable, str(TOOLS / "run_tt_boot.py"), case])
      for case in ("uk", "de", "medium", "low", "high", "hd")],
    ("tt-probes", "TT030 cartouches de mesure (RAM, vidéo, DMA, IACK)",
     [sys.executable, str(TOOLS / "run_tt_probes.py")]),
    ("tt-lan", "TT030 port LAN, échange LLAP entre deux invités",
     [sys.executable, str(TOOLS / "run_tt_lan.py")]),
    ("tt-scsi", "TT030 SCSI NCR5380, DMA, interruptions et secteurs",
     [sys.executable, str(TOOLS / "run_tt_scsi.py")]),
    ("tt-serial", "TT030 ports série Serial 1 et Serial 2 (MFP2, SCC A selon PA7)",
     [sys.executable, str(TOOLS / "run_tt_serial.py")]),
    ("falcon-boot-402", "Falcon030 TOS 4.02, 1 Mio (menus du bureau GEM sans disque)",
     [sys.executable, str(TOOLS / "run_falcon_boot.py"), "402"]),
    ("falcon-boot-404", "Falcon030 TOS 4.04, 4 Mio (menus du bureau GEM sans disque)",
     [sys.executable, str(TOOLS / "run_falcon_boot.py"), "404"]),
    ("falcon-boot-404-mem-14m", "Falcon030 TOS 4.04, 14 Mio (mémoire haute et menu Desk)",
     [sys.executable, str(TOOLS / "run_falcon_boot.py"), "404", "--mem", "14m"]),
    ("falcon-boot-404-hd", "Falcon030 TOS 4.04, disquette HD 1,44 Mo (densité $FF860E)",
     [sys.executable, str(TOOLS / "run_falcon_boot.py"), "404", "--hd"]),
    ("falcon-dsp", "Falcon030 DSP56001 : XBIOS de TOS 4.04 (ExecBoot, chargeur .LOD, ExecProg, SetVectors, IOStream, BlkHandShake)",
     [sys.executable, str(TOOLS / "run_falcon_dsp.py")]),
    # Corpus facultatif (NEOST_DEMO_CORPUS, `run_falcon_demos.py --fetch DIR`) : sans lui, seuls les cas forgés jouent.
    # Hors du palier jusqu'au 2026-12-30 : Warum figé par un réglage du port du DSP y était passé inaperçu.
    ("falcon-demos", "Démos Falcon, TT et STE : lancement GEMDOS sous TOS 4, empreintes du corpus libre s'il est présent",
     [sys.executable, str(TOOLS / "run_falcon_demos.py"), "--jobs", "4"]),
    ("ste-dma-audio", "DMA son STE et Mega STE : boucles 50 kHz, Timer A et continuité du WAV",
     [sys.executable, str(TOOLS / "run_ste_dma_audio.py")]),
    ("falcon-sound", "Falcon030 Crossbar : rampes du DMA son et du SSI du DSP (devconnect) vers le DAC",
     [sys.executable, str(TOOLS / "run_falcon_sound.py")]),
    ("falcon-ide", "Falcon030 port IDE : sonde 68030, secteur racine TOS 4.04, C: sous EmuTOS 512k",
     [sys.executable, str(TOOLS / "run_falcon_ide.py")]),
    ("falcon-scsi", "Falcon030 SCSI 5380 par le DMA ST : sonde 68030, secteur racine TOS 4.04, C: sous EmuTOS 512k",
     [sys.executable, str(TOOLS / "run_falcon_scsi.py")]),
    # Pilote FAT32 de TOS (agranlund/tos-fat32, GPL, téléchargé à l'épingle) sous EmuTOS :
    # Rwabs physique, table AHDI de $516, trappes à trame courte (ST) et longue (TT, Falcon).
    # mtools ou pilote absents → SKIP recensé (77).
    ("fat32", "Pilote FAT32 de TOS sous EmuTOS : ACSI (ST, TT), SCSI (TT, Falcon), IDE (Falcon), relu par mtools et fsck",
     [sys.executable, str(TOOLS / "run_fat32.py")]),
    ("cdrom", "CD-ROM : ATAPI de l'IDE du Falcon, cible SCSI du TT et du Falcon (ISO 9660 parcourue par le 68030)",
     [sys.executable, str(TOOLS / "run_cdrom.py")]),
    ("falcon-state", "Falcon030 états : empreintes après reprise = exécution continue (DSP, son DMA, IDE, SCSI, VIDEL)",
     [sys.executable, str(TOOLS / "run_falcon_state.py"), "--quick"]),
    ("falcon-video", "Falcon030 VIDEL : modes posés par Setscreen (VGA, RGB, TV) et balayage, sous EmuTOS 512k et TOS 4.04",
     [sys.executable, str(TOOLS / "run_falcon_video.py"), "--quick"]),
    ("falcon040", "Falcon030 + 68040 générique (expérimental) : EmuTOS 512k, cookies, access error, fautes de page, FPU, RAM rapide, reprise d'état",
     [sys.executable, str(TOOLS / "run_falcon040.py")]),
    ("netusbee-boot", "NetUSBee USB4TOS (clavier, souris, fichiers disque via les pilotes réels)",
     [sys.executable, str(TOOLS / "run_netusbee_boot.py")]),
    # Traces temporelles contre Hatari : références publiques, pas d'oracle local
    # requis. La CI oracle vérifie séparément leur reproductibilité à l'épingle.
    ("test-timing-oracle", "Comparateur temporel (IRQ absentes, perdues ou dérivantes)",
     [sys.executable, str(TOOLS / "test_timing_oracle.py")]),
    ("timing-oracle", "Timings MFP, DMA et blitter (Hatari ; cadence FDC selon fiche WD1772)",
     [sys.executable, str(TOOLS / "run_timing_oracle.py")]),
    ("megaste-bus-oracle", "MegaSTE 16 MHz : bus et cache (Hatari, cartouche à 8 MHz voulue)",
     [sys.executable, str(TOOLS / "run_megaste_bus_oracle.py")]),
    ("megaste-blitter-checks", "MegaSTE blitter/IRQ : données, répétabilité et conservation des cycles bus",
     [sys.executable, str(TOOLS / "run_megaste_blitter_checks.py")]),
    # Programmes de la suite de tests d'Hatari (cycles, blitter, bus errors par
    # machine) avec leurs résultats attendus versionnés. Arbre Hatari absent → SKIP.
    ("hatari-suite", "Suite de tests d'Hatari (cycles, blitter, bus errors ST/MegaST/STE/MegaSTE)",
     [sys.executable, str(TOOLS / "run_hatari_suite.py")]),
    # Oracles FPU : CIR NeoST contre le vrai SoftFloat d'Hatari compilé (orphelins
    # jusqu'au 2026-10-20 : aucun palier ne les lançait).
    ("fpu-oracles", "Oracles FPU bit-exact (SoftFloat et FPSP d'Hatari compilés)",
     [sys.executable, str(TOOLS / "run_fpu_oracles.py")]),
    # Barrière de DÉBIT (chantier A6). Dans le palier FULL et non FAST : il mesure du
    # temps mur, donc il coûte quelques secondes et il est le seul verdict du dépôt
    # sensible à la charge de la machine. Il garde des RATIOS entre charges mesurées
    # dans le MÊME run (le boot nu sert d'étalon de vitesse), ce qui le rend
    # indépendant de la vitesse du runner — un seuil absolu en trames/s serait
    # instable sur une CI partagée, donc désarmé au bout de trois faux rouges.
    ("perfbench", "Banc de débit (coût relatif des chemins blitter et MFP)",
     [sys.executable, str(TOOLS / "run_perfbench.py")]),
    # A25 : l'OBJECTIF du projet (MegaSTE, suite Q du diagnostic Field Service 12/12)
    # était validé à la main — désormais rejoué ici (~14 s). Dépend du TOS 2.06 et de
    # la cartouche Atari : absents → SKIP recensé (politique rom_is_free), donc dans
    # FULL et jamais dans fast (qui doit rester prêt-à-purge, § BLOQUANT RELEASE).
    ("megaste-diag", "Diagnostic MegaSTE Field Service (suite Q rejouée, verdicts série)",
     [sys.executable, str(TOOLS / "run_megaste_diag.py")]),
    # Banc différentiel Moira↔fx68k (échelon rtl) : le cœur 68000 nu contre le RTL
    # cycle-exact, accès bus par accès bus, prise d'IPL et STOP compris. Verdicts posés
    # dans tests/reference/fx68k_bench.json : un verdict qui CHANGE fait échouer, dans les
    # deux sens. Verilator ou extern/fx68k absents → SKIP recensé (77).
    ("fx68k-bench", "Banc Moira↔fx68k (cycles bus du 68000 nu contre le RTL)",
     [sys.executable, str(TOOLS / "run_fx68k_bench.py")]),
    # GSTMCU (STE) simulé : écrans connus, dates des signaux, latence de DTACK par zone.
    ("gstmcu-bench", "Banc GSTMCU (écrans calculés, latence de DTACK par zone)",
     [sys.executable, str(TOOLS / "run_gstmcu_bench.py")]),
    # 68000 + GSTMCU (STE) : compteur vidéo relevé par le CPU, en boucle, en HBL et en VBL.
    ("stcpu-bench", "Banc CPU + GSTMCU (ce que le CPU voit du faisceau, contre les RTL)",
     [sys.executable, str(TOOLS / "run_stcpu_bench.py")]),
    # Images Spectrum 512 réelles contre la formule du format : aucun autre émulateur ni RTL en jeu.
    ("spec512-truth", "Images Spectrum 512 contre leur décodage (logiciel réel, 0 pixel faux)",
     [sys.executable, str(TOOLS / "run_spec512_truth.py")]),
    # Une écriture du CPU, la trame qui sort : NeoST contre les RTL, pixel par pixel.
    ("stcpu-counter", "Compteur vidéo du STE, bordure gauche ouverte et scroll fin (fx68k + GSTMCU)",
     [sys.executable, str(TOOLS / "run_stcpu_counter.py")]),
    ("stcpu-lines", "Lignes truquées du STE, entières et au pixel (image aléatoire)",
     [sys.executable, str(TOOLS / "run_stcpu_lines.py")]),
    ("stcpu-counter-write", "Compteur vidéo du STE réécrit en pleine ligne (image aléatoire, au pixel)",
     [sys.executable, str(TOOLS / "run_stcpu_counter_write.py")]),
    ("stcpu-shifter", "Shifter du STE, plein écran avec scroll fin (mots affichés, image aléatoire)",
     [sys.executable, str(TOOLS / "run_stcpu_shifter.py")]),
    ("stcpu-raster", "Banc au pixel (fx68k + GSTMCU, une impulsion 60 Hz à chaque date)",
     [sys.executable, str(TOOLS / "run_stcpu_raster.py")]),
    # Machine GLUE du STE contre le modèle : une impulsion à chaque phase de la ligne.
    ("glue-sweep", "Balayage GLUE STE contre le modèle GSTMCU (DE et octets par écriture)",
     [sys.executable, str(TOOLS / "run_glue_sweep.py")]),
    # Blitter de NeoST contre fx68k + stBlitter.sv : accès, données et dates. Sans Verilator ou
    # sans les RTL épinglés → SKIP recensé (77).
    ("stblitter-bench", "Banc blitter ↔ stBlitter.sv (accès et dates, contre le RTL)",
     [sys.executable, str(TOOLS / "run_stblitter_bench.py")]),
    # Les mêmes tests de Cyprian sous TOS 1.62 UK (privé) : même image au pixel qu'EmuTOS.
    ("ljbk-mmuupd", "Écriture en RAM pendant la ligne affichée (relevé de ljbk sur 1040 STF, programme local)",
     [sys.executable, str(TOOLS / "check_ljbk_mmuupd.py")]),
    ("ljbk-lines", "Lignes de 0 et 162 octets, STOP et bord gauche : verdicts de ljbk (STF) et MiggyMog (STE), programmes locaux",
     [sys.executable, str(TOOLS / "check_ljbk_lines.py")]),
    ("cyprian-blitter-tos", "Tests BLiTTER de Cyprian sur STE sous TOS 1.62 UK (même référence qu'EmuTOS)",
     [sys.executable, str(TOOLS / "run_cyprian_blitter.py"), "--rom", "tos"]),
    # CoreMark (portage de Christian Zietz, versionné) contre les scores de machines de série du
    # wiki de C. Zietz ([A], ~50 s) : ST et Mega STE dans ses trois modes, Falcon à 8 MHz. Les
    # écarts connus du 68030 à 16/32 MHz (TODO § 10, « Cycles de bus du 68030 ») s'affichent
    # sans faire échouer l'étape ; --strict les compte.
    ("ossc-overscan", "Bordures des STfm et STE contre les mesures OSSC",
     [sys.executable, str(TOOLS / "run_ossc_overscan.py")]),
    ("nembench", "Débits ST-RAM du Falcon et du TT contre NemBench",
     [sys.executable, str(TOOLS / "run_nembench.py")]),
    ("gembench", "GEMBench 6 contre les temps d'exxos (ST, STE, Mega STE à 8 et 16 MHz, TT, Falcon)",
     [sys.executable, str(TOOLS / "run_gembench.py")]),
    ("blittime", "Blitter, bus et cache du Mega STE contre les 390 mesures BLITTIME de DarkLord",
     [sys.executable, str(TOOLS / "run_blittime.py")]),
    ("coremark", "CoreMark contre les scores de machines de série (ST, Mega STE, Falcon, TT)",
     [sys.executable, str(TOOLS / "run_coremark.py")]),
    # Closure (Sync) trame par trame (EmuTOS, 8 s au repos) : le saut d'attente STOP gardait mal la
    # phase du 68000 et le grand logo sortait des trames noires ou brouillées isolées, qu'un
    # étalon d'UNE image ne voit pas (2026-11-12, docs/CLOSURE_CHANTIER.md § Cycle 7).
    ("closure-intro-guard", "Closure : grand logo sans trame isolée (300 trames, calage HBL constant)",
     [sys.executable, str(TOOLS / "run_closure_intro_guard.py")]),
    ("verify-refs", "P2 provenance des références",
     [sys.executable, str(TOOLS / "run_etalons.py"), "--verify-refs"]),
    ("pixels", "P2 étalons pixel (oracle + snapshots)",
     [sys.executable, str(TOOLS / "run_etalons.py")]),
]

HOOK_BODY = ("#!/bin/sh\n"
             "# Hook NeoST (opt-in via tools/run_all.py --install-hook) : garde de push.\n"
             "exec python3 tools/run_all.py --tier fast\n")


def git_hooks_dir() -> Path | None:
    try:
        out = subprocess.run(["git", "rev-parse", "--git-path", "hooks"],
                             cwd=ROOT, capture_output=True, text=True, check=True)
        d = (ROOT / out.stdout.strip()).resolve()
        d.mkdir(parents=True, exist_ok=True)
        return d
    except Exception as e:
        print(f"git introuvable / hors dépôt : {e}", file=sys.stderr)
        return None


def install_hook(remove: bool) -> int:
    d = git_hooks_dir()
    if not d:
        return 2
    hook = d / "pre-push"
    if remove:
        if hook.exists() and "run_all.py --tier fast" in hook.read_text(errors="ignore"):
            hook.unlink()
            print(f"hook pre-push retiré : {hook}")
        else:
            print("aucun hook NeoST à retirer.")
        return 0
    if hook.exists() and "run_all.py --tier fast" not in hook.read_text(errors="ignore"):
        print(f"⚠ un pre-push existe déjà (non-NeoST) : {hook} — non écrasé.", file=sys.stderr)
        return 1
    hook.write_text(HOOK_BODY)
    hook.chmod(0o755)
    print(f"hook pre-push installé : {hook}\n  → lance « run_all.py --tier fast » avant chaque push.")
    return 0


# Purge § BLOQUANT RELEASE, pas 2 (2026-08-28). Une sous-suite qui n'a pas pu tourner
# faute d'un fichier NON REDISTRIBUABLE (TOS Atari, cartouche Field Service, Cubase
# Lite) sort 77 : ni 0 ni 1. Avant, elle sortait 0 — son SKIP était imprimé au milieu
# de centaines de lignes puis englouti par un « TOUS LES PALIERS OK » final. Le bilan
# doit dire ce qui n'a PAS été vérifié : c'est tout le sujet du « vert creux ».
# Le 77 est réservé à ce qui est réellement privé (TOS Atari, disquettes commerciales,
# arbre Hatari, outils RTL) : une ROM EmuTOS versionnée ou un binaire de build/ absents
# sont une CASSE du dépôt, et l'outil sort 2 (échec), jamais 77.
EXIT_SKIPPED = 77


# Verrou de la purge (§ BLOQUANT RELEASE, pas 2) : le palier `fast` ne doit RE-acquérir
# aucune dépendance propriétaire en douce. Le couplage d'origine — un `roms/tos102uk.img`
# codé en dur dans deux outils du palier — est précisément ce qui rendait le nettoyage
# juridique « impossible sans casser la CI ». On relit donc le CODE des outils que le
# palier lance (les commentaires sont ignorés : ils racontent l'histoire, ils n'ouvrent
# pas de fichier) et les chemins de ROM passés en argument.
FREE_ROM_RE = re.compile(r'"roms/(?!etos)[^"]+\.img"|"roms"\s*/\s*"(?!etos)[^"]+\.img"')


def fast_tier_proprietary(steps) -> list[str]:
    hits = []
    for _, label, cmd in steps:
        for arg in cmd:
            if arg.startswith("roms/") and not Path(arg).name.startswith("etos"):
                hits.append(f"{label} : ROM propriétaire en argument ({arg})")
        for arg in cmd:
            src = Path(arg)
            if src.suffix != ".py" or not src.exists():
                continue
            text = src.read_text(errors="replace")
            # Un outil a le DROIT de nommer un fichier propriétaire s'il sait s'en
            # passer : la marque en est la constante EXIT_SKIPPED (sortie 77, SKIP
            # recensé remonté au bilan). C'est un fil-piège, pas une preuve — la
            # preuve, c'est le test du chemin de SKIP, fait à la main le 2026-08-28
            # sur run_midi_sequencer.py et run_megaste_diag.py.
            if "EXIT_SKIPPED" in text:
                continue
            for n, line in enumerate(text.splitlines(), 1):
                if line.lstrip().startswith("#"):
                    continue
                m = FREE_ROM_RE.search(line)
                if m:
                    hits.append(f"{src.name}:{n} : ROM propriétaire codée en dur "
                                f"({m.group(0)}) — le palier `fast` doit rester libre "
                                "(migrer sur EmuTOS, ou politique de SKIP recensé)")
    return hits


# A38 : chaque contrôle du palier fast est inscrit, avec son dernier déclenchement
# RÉEL. Le registre vit à côté des étapes ; une étape non inscrite est refusée.
GUARDS = TOOLS / "fast_guards.json"


def check_guard_registry(labels) -> int:
    reg = json.loads(GUARDS.read_text())["guards"]
    # Les étapes NAT restent inscrites lorsque le build coupe le réseau hôte.
    expected = set(labels) | {label for _, label, _ in NAT_STEPS}
    missing = sorted(label for label in expected if label not in reg)
    stale = [label for label in reg if label not in expected]
    for label in missing:
        print(f"✗ étape fast absente de {GUARDS.name} : {label}", file=sys.stderr)
    for label in stale:
        print(f"✗ {GUARDS.name} inscrit une étape qui n'existe plus : {label}", file=sys.stderr)
    return 2 if missing or stale else 0


def report_guards(durations) -> None:
    """Mur du palier, puis les contrôles à rejustifier (information, jamais un échec)."""
    data = json.loads(GUARDS.read_text())
    limit = data["review_after_days"]
    total = sum(durations.values())
    print(f"\nMur du palier fast : {total:.1f} s, {len(durations)} étapes ; les plus lentes :")
    for label, seconds in sorted(durations.items(), key=lambda kv: -kv[1])[:5]:
        print(f"    {seconds:6.1f} s  {label}")
    review = []
    for label in durations:
        entry = data["guards"][label]
        catch = entry["last_real_catch"]
        ref = date.fromisoformat(catch["date"] if catch else entry["since"])
        age = (date.today() - ref).days
        if age > limit:
            review.append((age, label, "dernier déclenchement" if catch else "posé"))
    if review:
        print(f"Contrôles sans déclenchement réel depuis plus de {limit} jours "
              f"(à rejustifier ou retirer, cf. {GUARDS.name}) :")
        for age, label, what in sorted(review, reverse=True):
            print(f"    {label} — {what} il y a {age} jours")


def run_step(cmd) -> tuple[int, tuple[int, int] | None]:
    """Recopie le journal et recueille le décompte facultatif de la sous-suite."""
    counts = None
    invalid = False
    env = dict(os.environ, PYTHONUNBUFFERED="1")   # sortie au fil de l'eau malgré le tube
    with subprocess.Popen(cmd, cwd=ROOT, stdout=subprocess.PIPE, env=env,
                          text=True, errors="replace", bufsize=1) as proc:
        for line in proc.stdout:
            sys.stdout.write(line)
            sys.stdout.flush()
            if line.startswith(PREFIX):
                try:
                    if counts is not None:
                        raise ValueError("duplicate result")
                    counts = parse_counts(line)
                except ValueError as exc:
                    print(f"Invalid NEOST_RESULT: {exc}", file=sys.stderr)
                    invalid = True
    if invalid:
        return 1, None
    return proc.returncode, counts


def run_tier(steps, skipped=(), *, tier="fast", selected=None) -> int:
    failures = []
    skipped = list(skipped)
    partial = []
    durations = {}
    case_summary = []
    for step_id, label, cmd in steps:
        print(f"\n########## {label} ##########", flush=True)
        start = time.monotonic()
        fresh = FRESH_OUTPUTS.get(step_id)
        if fresh is not None:
            fresh.unlink(missing_ok=True)
        rc, counts = run_step(cmd)
        if fresh is not None and rc == 0 and not fresh.is_file():
            print(f"  {fresh.relative_to(ROOT)} non recréé par l'étape")
            rc = 1
        durations[label] = time.monotonic() - start
        if counts is not None:
            executed, omitted = counts
            status = "OK" if rc == 0 else "ÉCHEC"
            if rc == EXIT_SKIPPED:
                status = "PARTIELLE" if executed else "SAUTÉE"
            case_summary.append(f"  {label} — {executed} exécutés, {omitted} sautés ({status})")
        if rc == EXIT_SKIPPED and counts is not None and counts[0]:
            partial.append(label)
            print(f"  → PARTIELLE, recensée ({label})")
        elif rc == EXIT_SKIPPED:
            skipped.append(label)
            print(f"  → SAUTÉE, recensée ({label})")
        elif rc != 0:
            failures.append((step_id, label))
            print(f"  → ÉCHEC ({label})")
    print("\n" + ("=" * 60))
    if case_summary:
        print("Bilan par cas")
        print("\n".join(case_summary))
    if tier == "fast" and selected is None:
        report_guards(durations)
    if partial:
        print(f"⚠ {len(partial)} étape(s) PARTIELLE(S) (motifs dans le journal de chaque étape) :")
        for label in partial:
            print(f"    · {label}")
    if skipped:
        print(f"⚠ {len(skipped)} étape(s) NON EXÉCUTÉE(S) (motifs dans le journal de chaque étape) :")
        for label in skipped:
            print(f"    · {label}")
    if failures:
        print(f"ÉCHEC — {len(failures)} étape(s) à rejouer depuis la racine du dépôt")
        for step_id, label in failures:
            print(f"  {label}\n    python3 tools/run_all.py --tier {tier} --step {step_id}")
        return 1
    verdict = "TOUS LES PALIERS OK" if selected is None else f"Rejeu terminé ({selected})"
    print(verdict + (" — COUVERTURE AMPUTÉE (voir les étapes partielles ou sautées)"
                                   if skipped or partial else ""))
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description="Orchestrateur des tests NeoST par paliers")
    ap.add_argument("--tier", choices=("fast", "full"), default="fast")
    ap.add_argument("--headless", action="store_true", help="ne lancer aucun processus graphique")
    actions = ap.add_mutually_exclusive_group()
    actions.add_argument("--step", metavar="ID", help="rejoue une étape du palier avec ses prérequis")
    actions.add_argument("--install-hook", action="store_true", help="installe le hook git pre-push")
    actions.add_argument("--uninstall-hook", action="store_true")
    args = ap.parse_args()

    if args.install_hook or args.uninstall_hook:
        return install_hook(args.uninstall_hook)

    steps = list(FAST if args.tier == "fast" else FULL)
    gui_steps = GUI_STEPS + (GUI_FULL_STEPS if args.tier == "full" else [])
    if args.step is not None:
        candidates = steps + gui_steps
        if not any(step_id == args.step for step_id, _, _ in candidates):
            ap.error(f"étape inconnue pour le palier {args.tier} : {args.step}. "
                     "Étapes disponibles : " + ", ".join(step_id for step_id, _, _ in candidates))
        wanted = {args.step}
        if args.step == "gui-boot-image":
            wanted.add("gui-boot")  # La capture doit provenir de ce rejeu.
        steps = [step for step in steps if step[0] in wanted]
        gui_steps = [step for step in gui_steps if step[0] in wanted]
    skipped = []
    if gui_steps:
        reason = "mode --headless" if args.headless else gui_available()
        if reason is None:
            steps += gui_steps
        else:
            print(f"⚠ Boot GUI SAUTÉ (recensé) : {reason}")
            skipped.append(f"{args.step or 'Boot GUI'} ({reason})")
    # Binaires requis DÉDUITS des étapes, jamais listés à la main : la liste codée en
    # dur avait déjà divergé. A20 (2026-08-27) a ajouté `neost-stx-test` au palier ET
    # à la liste, mais les quatre jobs de CI qui lancent run_all ne bâtissaient que
    # `neost-headless neost-selftest` — ils sortaient donc en 2 « Build requis » avant
    # le moindre test. Corrigé côté CI le 2026-08-28, et rendu IMPOSSIBLE ici : la
    # liste se recalcule depuis les commandes qu'on est sur le point de lancer.
    needed = []
    for _, _label, cmd in steps:
        for arg in cmd:
            q = Path(arg)
            if q.parent == (ROOT / "build") and q not in needed:
                needed.append(q)
    for binary in needed:
        if not binary.exists():
            print(f"Build requis : cmake --build build  ({binary} absent)", file=sys.stderr)
            return 2

    hits = fast_tier_proprietary(FAST)
    if hits:
        print("✗ le palier `fast` a RE-acquis une dépendance propriétaire :",
              file=sys.stderr)
        for h in hits:
            print(f"    {h}", file=sys.stderr)
        return 2
    if args.tier == "fast":
        rc = check_guard_registry([label for _, label, _ in FAST + GUI_STEPS])
        if rc:
            return rc
    return run_tier(steps, skipped, tier=args.tier, selected=args.step)


if __name__ == "__main__":
    sys.exit(main())
