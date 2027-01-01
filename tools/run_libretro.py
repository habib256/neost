#!/usr/bin/env python3
"""Banc du cœur libretro neost_libretro (docs/LIBRETRO.md).

Chaque cas tourne dans son propre processus (un module par processus, ctypes) et
rend OK ou FAIL avec ce qu'il a mesuré. Médias libres du dépôt seulement : EmuTOS
(roms/etos*), disks/diskA.st, disks/PDATS295.msa, et un programme généré ici
(bars_program). Tout est recopié dans un dossier temporaire : rien du dépôt n'est monté
ni écrit.

  python3 tools/run_libretro.py [--module build-libretro/neost_libretro.dylib] [--only NOM]

(c) 2026 VERHILLE Arnaud — projet NeoST.
"""

import argparse
import hashlib
import json
import multiprocessing as mp
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import time
import traceback
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent))

# Les mêmes pays que le paquet (package_libretro.sh).
FREE_TOS = ["etos192uk.img", "etos192us.img", "etos192fr.img", "etos256uk.img", "etos256us.img", "etos256fr.img"]


def default_module():
    for name in ("neost_libretro.dylib", "neost_libretro.so", "neost_libretro.dll"):
        for d in ("build-libretro", "build"):
            p = ROOT / d / name
            if p.exists():
                return p
    return ROOT / "build-libretro" / "neost_libretro.so"


def asan_python():
    """L'interpréteur à lancer sous ASan (module bâti avec -fsanitize=address). Sous
    macOS, le python3 d'un framework (Homebrew, python.org) relance Python.app en
    perdant DYLD_INSERT_LIBRARIES, et le runtime ASan arrive trop tard : on lance
    Python.app directement."""
    app = Path(sys.base_prefix) / "Resources" / "Python.app" / "Contents" / "MacOS" / "Python"
    return str(app) if sys.platform == "darwin" and app.exists() else sys.executable


def asan_env():
    """L'environnement d'un enfant sous ASan : runtime du compilateur injecté au
    lancement (un module bâti avec -fsanitize=address ne peut pas l'amener par dlopen)."""
    env = dict(os.environ)
    cxx = shutil.which("clang++") or shutil.which("c++") or "c++"
    rt = subprocess.run([cxx, "-print-resource-dir"], capture_output=True, text=True).stdout.strip()
    if sys.platform == "darwin":
        lib = Path(rt) / "lib" / "darwin" / "libclang_rt.asan_osx_dynamic.dylib"
        env["DYLD_INSERT_LIBRARIES"] = str(lib)
    else:
        lib = subprocess.run([cxx, "-print-file-name=libasan.so"], capture_output=True, text=True).stdout.strip()
        env["LD_PRELOAD"] = lib
    # Sortie par un code distinctif, sans abort() : sous macOS, un SIGABRT ouvre chez
    # l'utilisateur une fenêtre « Python a quitté de manière imprévue » et laisse un rapport
    # de plantage (abort_on_error vaut 1 par défaut sous Darwin, pour UBSan aussi). Code 86 pour
    # les deux (le runtime commun lit le dernier exitcode posé). Le cas
    # échoue toujours : code de sortie non nul, lu par run_case et libretro_fuzz.
    env.setdefault("ASAN_OPTIONS", "detect_leaks=0:abort_on_error=0:exitcode=86:halt_on_error=1:"
                                   "detect_container_overflow=0")
    env.setdefault("UBSAN_OPTIONS", "print_stacktrace=1:halt_on_error=1:abort_on_error=0:exitcode=86")
    return env


def sandbox(work):
    system = work / "system" / "neost"
    system.mkdir(parents=True)
    for t in FREE_TOS:
        shutil.copy(ROOT / "roms" / t, system / t)
    (work / "saves").mkdir()
    media = work / "media"
    media.mkdir()
    shutil.copy(ROOT / "disks" / "diskA.st", media / "diskA.st")
    shutil.copy(ROOT / "disks" / "PDATS295.msa", media / "PDATS295.msa")
    free_program(media)
    (media / "two.m3u").write_text("diskA.st|Boot disk\nPDATS295.msa|Public domain\n")
    return work / "system", work / "saves", media


def bars_program(size=300 * 1024):
    """Programme GEMDOS libre de `size` octets : seize couleurs en barres verticales,
    redessinées sans fin. Le bourrage donne au chargement depuis la disquette une durée
    mesurable."""
    w = [0x42A7, 0x3F3C, 0x0020, 0x4E41, 0x5C8F,   # Super(0)
         0x2078, 0x044E,                            # dessin : movea.l _v_bas_ad.w,a0
         0x43F8, 0x8240, 0x45FA, 0]                 # lea $FFFF8240.w,a1 ; lea palette(pc),a2
    palette = len(w) - 1
    w += [0x700F, 0x32DA, 0x51C8, 0xFFFC,           # moveq #15,d0 ; move.w (a2)+,(a1)+ ; dbra d0
          0x323C, 249, 0x45FA, 0]                   # move.w #249,d1 ; lea barres(pc),a2
    bars = len(w) - 1
    w += [0x701F, 0x20DA, 0x51C8, 0xFFFC,           # moveq #31,d0 ; move.l (a2)+,(a0)+ ; dbra d0
          0x51C9, 0xFFF2]                           # dbra d1,lea barres
    w += [0x6000, (2 * (5 - (len(w) + 1))) & 0xFFFF]   # bra.w dessin (mot 5)
    w[palette] = 2 * (len(w) - palette)
    w += [0x000, 0x700, 0x070, 0x007, 0x770, 0x707, 0x077, 0x777,
          0x300, 0x030, 0x003, 0x330, 0x303, 0x033, 0x333, 0x740]
    w[bars] = 2 * (len(w) - bars)
    w += [0xFFFF if colour >> plane & 1 else 0 for colour in range(16) for plane in range(4)]
    return w + [0x4E71] * (size // 2 - len(w))


def assert_bars(c):
    """Le programme généré tourne : ses seize couleurs à l'écran, sans redémarrage."""
    raw = c.frame[2]
    colours = {bytes(raw[i:i + 3]) for i in range(0, len(raw), 4)}
    assert len(colours) >= 16, f"{len(colours)} colours on screen"
    assert not any("restarted" in m for m in c.messages), c.messages


def free_program(media):
    """Dossier BARS_L/ et archive BARS_L.ZIP : programme, données et texte, comme un jeu
    GEMDOS distribué en ZIP. Le nom de l'archive commence par celui du programme."""
    import zipfile
    d = media / "BARS_L"
    d.mkdir()
    write_prg(d / "BARS.TOS", bars_program())
    (d / "BARS.DAT").write_bytes(bytes(i * 7 & 0xFF for i in range(20000)))
    (d / "BARS.TXT").write_bytes(b"NeoST libretro bench program\r\n")
    with zipfile.ZipFile(media / "BARS_L.ZIP", "w", zipfile.ZIP_DEFLATED) as z:
        for f in sorted(d.iterdir()):
            z.write(f, f.name)


def core(module, work, options=None, av_enable=3, language=0, saves_as=str, *, midi_ports="io"):
    """`saves_as` : forme sous laquelle le frontend donne le dossier des sauvegardes."""
    from libretro_frontend import Core
    system, saves, media = sandbox(work)
    return Core(module, system, saves_as(saves), options or {}, av_enable, language,
                midi_ports=midi_ports), media


def write_prg(path, words):
    """Programme GEMDOS minimal : en-tête $601A, texte = `words`, sans relocation."""
    text = b"".join(w.to_bytes(2, "big") for w in words)
    head = (0x601A).to_bytes(2, "big") + len(text).to_bytes(4, "big") + bytes(4 * 5) + bytes(2)
    path.write_bytes(head + text + bytes(4))   # relocation : long nul = aucune


def fat12_volume(files, *, high_density=False):
    """Volume FAT12 de 720 Kio ou 1 440 Kio, NON amorçable.
    `files` = {"NOM.EXT" ou "DOSSIER/NOM.EXT": octets} ; un niveau de dossiers."""
    import struct
    sectors, spt, fat_sectors, root_entries, cluster_sectors, media = (
        (2880, 18, 9, 224, 1, 0xF0) if high_density else (1440, 9, 3, 112, 2, 0xF9))
    cluster_bytes = cluster_sectors * 512
    img = bytearray(sectors * 512)
    img[0:2] = b"\x60\x1c"
    struct.pack_into("<HBHBHHBHHH", img, 0x0B, 512, cluster_sectors, 1, 2,
                     root_entries, sectors, media, fat_sectors, spt, 2)
    root = (1 + 2 * fat_sectors) * 512
    data = root + root_entries * 32

    def fat(idx, val):
        for base in (512, (1 + fat_sectors) * 512):
            off = base + idx * 3 // 2
            if idx & 1:
                img[off] = (img[off] & 0x0F) | ((val << 4) & 0xF0)
                img[off + 1] = (val >> 4) & 0xFF
            else:
                img[off] = val & 0xFF
                img[off + 1] = (img[off + 1] & 0xF0) | ((val >> 8) & 0x0F)
    fat(0, 0xF00 | media)
    fat(1, 0xFFF)
    state = {"cluster": 2}

    def entry(at, name, attr, cluster, size):
        base, _, ext = name.partition(".")
        img[at:at + 11] = (base.ljust(8) + ext.ljust(3)).encode()
        img[at + 11] = attr
        struct.pack_into("<HI", img, at + 26, cluster, size)

    def alloc(content):
        c = state["cluster"]
        n = max(1, (len(content) + cluster_bytes - 1) // cluster_bytes)
        off = data + (c - 2) * cluster_bytes
        img[off:off + len(content)] = content
        for k in range(n):
            fat(c + k, c + k + 1 if k + 1 < n else 0xFFF)
        state["cluster"] += n
        return c

    dirs, slot = {}, 0
    for path, content in files.items():
        folder, _, name = path.rpartition("/")
        if folder and folder not in dirs:
            c = alloc(bytes(cluster_bytes))
            entry(root + slot * 32, folder, 0x10, c, 0)
            slot += 1
            d = data + (c - 2) * cluster_bytes
            entry(d, ".", 0x10, c, 0)
            entry(d + 32, "..", 0x10, 0, 0)
            img[d:d + 11] = b".          "
            img[d + 32:d + 43] = b"..         "
            dirs[folder] = [d, 2]
        c = alloc(content)
        if folder:
            d, n = dirs[folder]
            entry(d + n * 32, name, 0x20, c, len(content))
            dirs[folder][1] += 1
        else:
            entry(root + slot * 32, name, 0x20, c, len(content))
            slot += 1
    return bytes(img)


def write_floppy(path, files, *, high_density=False):
    """Disquette FAT12 NON amorçable (cf. fat12_volume)."""
    path.write_bytes(fat12_volume(files, high_density=high_density))


def write_hard_disk(path, files):
    """Disque dur ACSI : secteur racine Atari (taille du disque à $1C2, table de partitions
    à $1C6 : drapeau, « GEM », début, taille, en grand-boutiste) et UNE partition FAT12
    au secteur 2. Non amorçable sous TOS Atari (pas de pilote) ; EmuTOS la monte seul."""
    import struct
    vol = fat12_volume(files)
    sectors = 2 + len(vol) // 512
    rootsec = bytearray(512)
    struct.pack_into(">I", rootsec, 0x1C2, sectors)
    rootsec[0x1C6] = 0x01
    rootsec[0x1C7:0x1CA] = b"GEM"
    struct.pack_into(">II", rootsec, 0x1CA, 2, len(vol) // 512)
    path.write_bytes(bytes(rootsec) + bytes(512) + vol)


SUPER = [0x42A7, 0x3F3C, 0x0020, 0x4E41, 0x5C8F]          # Super(0) : mode superviseur
READ_DMA_SOUND = [0x3038, 0x8900]                          # move.w $FFFF8900.w,d0
READ_BLITTER = [0x3038, 0x8A3C]                            # move.w $FFFF8A3C.w,d0
LOOP = [0x60FE]                                            # bra.s *


# --- Cas -------------------------------------------------------------------------------
def case_boot_pal(module, work):
    """Sans contenu : EmuTOS PAL choisi, 50 Hz annoncés d'emblée, aucune réannonce."""
    c, _ = core(module, work)
    assert c.load(None), "load failed"
    c.run(400)
    fps = c.av[3]
    assert abs(fps - 50.0527) < 0.01, f"fps {fps}"
    assert not c.av_infos, f"timing re-announced at boot: {c.av_infos}"
    assert c.frame[:2] == (320, 200), f"frame {c.frame[:2]}"
    assert c.av[2] == 1.4, f"aspect {c.av[2]}"      # SC1224
    assert c.lit_fraction() > 0.5, "desktop not drawn"
    assert "50 Hz" in c.messages[0], c.messages
    rate = c.audio_frames / 400
    assert abs(rate - 48000 / 50.0527) < 2, f"audio {rate}/frame"
    return f"{c.messages[0]} | {fps} Hz | {c.frame[0]}x{c.frame[1]} @ {c.av[2]} | {rate:.1f} samples/frame"


def case_boot_ntsc(module, work):
    """TOS US choisi par l'option : 60 Hz annoncés d'emblée, sans réinitialisation.

    Le quartz suit la ROM (Machine::resolveQuartz « auto ») : un ST américain a le quartz
    NTSC de 32,0424 MHz, d'où 8 010 600 / (263 × 508) = 59,958 Hz.
    """
    c, _ = core(module, work, {"neost_tos": "etos192us.img"})
    assert c.load(None)
    c.run(300)
    assert abs(c.av[3] - 59.9578) < 0.01, f"fps {c.av[3]}"
    assert not c.av_infos, f"timing re-announced: {c.av_infos}"
    return f"{c.messages[0]} | {c.av[3]} Hz"


def case_framing(module, work):
    """Cadrage : zone active 320x200, cadre PAL entier 416x285 bordé, annoncé par SET_GEOMETRY."""
    c, _ = core(module, work)
    assert c.load(None)
    c.run(300)
    assert c.frame[:2] == (320, 200), c.frame[:2]
    c.set_option("neost_framing", "full")
    c.run(10)
    assert c.frame[:2] == (416, 285), c.frame[:2]
    assert c.geometries and c.geometries[-1][:2] == (416, 285), c.geometries
    full = c.geometries[-1]
    c.set_option("neost_framing", "active")
    c.run(10)
    assert c.frame[:2] == (320, 200) and c.geometries[-1][:2] == (320, 200), c.geometries
    c.set_option("neost_framing", "adaptive")
    for margin, shape in (("25", (344, 220)), ("50", (368, 242)), ("75", (392, 263))):
        c.set_option("neost_overscan_margin", margin)
        c.run(10)
        assert c.frame[:2] == c.geometries[-1][:2] == shape, (margin, c.geometries)
    for crop in (240, 270):
        c.set_option("neost_framing", crop)
        c.run(10)
        assert c.frame[:2] == c.geometries[-1][:2] == (416, crop), (crop, c.geometries)
    c.set_option("neost_video_double", "both")
    c.run(10)
    assert c.frame[:2] == c.geometries[-1][:2] == (832, 540), c.geometries
    c.lib.retro_unload_game()

    c.set_option("neost_framing", "adaptive")
    c.set_option("neost_overscan_margin", "0")
    c.set_option("neost_video_double", "off")
    c.set_option("neost_aspect", "tv_pal")
    c.set_option("neost_crt_width", "110")
    c.set_option("neost_fast_boot", "disabled")
    c.set_option("neost_fast_floppy", "disabled")
    assert c.load(ROOT / "disks/etalons/overscan_top.st")
    c.run(100)
    assert c.frame[:2] == (320, 200), c.frame[:2]
    aspect_before = c.geometries[-1][2]
    c.run(300)
    assert c.frame[:2] == c.geometries[-1][:2]
    assert c.frame[0] == 320 and 200 < c.frame[1] < 240, c.geometries
    assert abs(c.geometries[-1][2] * c.frame[1] / 200 - aspect_before) < 1e-3, c.geometries
    c.set_option("neost_overscan_margin", "25")
    c.set_option("neost_video_double", "both")
    c.run(10)
    assert c.frame[:2] == c.geometries[-1][:2] == (688, 480), c.geometries
    c.set_option("neost_framing", "full")
    c.run(10)
    assert c.frame[:2] == c.geometries[-1][:2] == (832, 570), c.geometries
    c.close()
    return f"full {full[0]}×{full[1]}, adaptive margins, fixed crops and live overscan with CRT correction"


def case_mono(module, work):
    """Moniteur mono : 640x400, 71 Hz, aspect 1,6 du SM124."""
    c, _ = core(module, work, {"neost_monitor": "mono"})
    assert c.load(None)
    c.run(300)
    assert c.frame[:2] == (640, 400), c.frame[:2]
    fps = c.av_infos[-1][3] if c.av_infos else c.av[3]
    assert 70 < fps < 73, f"fps {fps}"
    assert (c.geometries[-1][2] if c.geometries else c.av[2]) == 1.6
    return f"640x400 @ {fps} Hz"


def case_floppy_private_copy(module, work):
    """Une disquette est copiée dans saves/neost/disks ; l'original n'est jamais écrit."""
    c, media = core(module, work)
    original = media / "diskA.st"
    before = hashlib.sha1(original.read_bytes()).hexdigest()
    assert c.load(original)
    c.run(600)
    copy, = (work / "saves" / "neost" / "disks").glob("img-*/diskA.st")
    assert copy.exists(), "no private copy"
    assert hashlib.sha1(original.read_bytes()).hexdigest() == before, "original written"
    return f"{c.messages[0]} | private copy {copy.name}"


def case_media_namesakes(module, work):
    """Deux jeux appellent leur disque pareil ; chaque état garde son support,
    dans la session locale et après transfert du même jeu chez un autre joueur."""
    import zipfile
    c, media = core(module, work)
    for tag in ("alpha", "bravo"):
        game = media / tag
        game.mkdir()
        marker = (tag * 32).encode()
        write_floppy(game / "Disk 1.st", {"PROOF.TXT": marker})
        write_hard_disk(game / "Games.hd", {"PROOF.TXT": marker})
        with zipfile.ZipFile(game / "pack.zip", "w") as z:
            z.write(game / "Disk 1.st", "Disk 1.st")
    for name in ("Disk 1.st", "pack.zip", "Games.hd"):
        for tag in ("alpha", "bravo"):
            assert c.load(media / tag / name)
            c.run(2)
            blob = c.save_state()
            assert blob
            if name != "Games.hd":
                assert (tag * 32).encode() in blob, (tag, name)
            if tag == "alpha":
                alpha = blob
            elif name == "Games.hd":
                assert not c.load_state(alpha), "wrong hard disk accepted an overlay"
            c.lib.retro_unload_game()
    own = work / "saves" / "neost" / "harddisks" / "by-image" / "Games.hd"
    assert sorted(p.read_bytes() for p in own.glob("img-*/img-*.hd")) == sorted(
        (media / t / "Games.hd").read_bytes() for t in ("alpha", "bravo"))
    assert c.load(media / "alpha" / "Disk 1.st")
    c.run(2)
    alpha = c.save_state()
    c.close()
    c2, media2 = core(module, work / "other")
    shutil.copy(media / "bravo" / "Disk 1.st", media2 / "Disk 1.st")
    assert c2.load(media2 / "Disk 1.st")
    assert not c2.load_state(alpha), "foreign state substituted a namesake disk"
    c2.lib.retro_unload_game()
    shutil.copy(media / "alpha" / "Disk 1.st", media2 / "Disk 1.st")
    assert c2.load(media2 / "Disk 1.st") and c2.load_state(alpha)
    c2.close()
    return "same-name floppies, archives and HDs isolated; original media recognised on another host"


def case_fast_floppy(module, work):
    """Chargement accéléré : un programme de 300 Kio copié sur une disquette non amorçable,
    lancé par l'autorun ; trames de l'hôte jusqu'à son premier écran coloré."""
    def frames_to_title(opts):
        c, media = core(module, work / opts["neost_fast_floppy"], opts)
        files = {p.name: p.read_bytes() for p in sorted((media / "BARS_L").iterdir())}
        write_floppy(media / "Bars.st", files)
        assert c.load(media / "Bars.st")
        assert "starts A:\\BARS.TOS" in c.messages[0], c.messages
        for n in range(1, 6000):
            c.run(1)
            if n % 10 == 0 and len(set(c.frame[2][i:i + 3] for i in range(0, len(c.frame[2]), 4 * 13))) > 8:
                return n
        return None
    fast = frames_to_title({"neost_fast_floppy": "enabled"})
    slow = frames_to_title({"neost_fast_floppy": "disabled"})
    assert fast and slow and fast < slow, f"fast {fast}, slow {slow}"
    return f"first coloured screen after {fast} host frames (fast) vs {slow} (exact speed)"


def case_fast_speed(module, work):
    """Vitesse de l'accélération : 2, 4 ou 8 trames de l'Atari au plus par trame de l'hôte, au
    démarrage comme au chargement ; la valeur par défaut est 8, et chaque vitesse raccourcit."""
    def boot(speed):
        opts = {"neost_tos": "etos256us.img", "neost_clock": "fixed"}
        c, _ = core(module, work / f"boot{speed}", {**opts, **({"neost_fast_speed": speed} if speed else {})})
        assert c.load(None)
        n = 0
        while int.from_bytes(c.ram()[0x4A6:0x4A8], "big") == 0 and n < 2000:
            c.run(1)
            n += 1
        c.close()
        return n

    def title(speed):
        c, media = core(module, work / f"load{speed}", {"neost_fast_speed": speed, "neost_clock": "fixed"})
        write_floppy(media / "Bars.st", {p.name: p.read_bytes() for p in sorted((media / "BARS_L").iterdir())})
        assert c.load(media / "Bars.st")
        for n in range(1, 6000):
            c.run(1)
            if n % 10 == 0 and len(set(c.frame[2][i:i + 3] for i in range(0, len(c.frame[2]), 4 * 13))) > 8:
                c.close()
                return n
        raise AssertionError(f"speed {speed}: no title")
    boots = {s: boot(s) for s in ("2", "4", "8")}
    assert boots["2"] > boots["4"] > boots["8"] == boot(None), boots
    titles = {s: title(s) for s in ("2", "4", "8")}
    assert titles["2"] > titles["4"] > titles["8"], titles
    return f"host frames at 2x/4x/8x: boot {list(boots.values())}, floppy title {list(titles.values())}"


def case_program(module, work):
    """Un .TOS démarre seul depuis son dossier, monté en C:."""
    c, media = core(module, work)
    assert c.load(media / "BARS_L" / "BARS.TOS")
    c.run(900)
    assert "C:" in c.messages[0], c.messages
    assert_bars(c)
    return c.messages[0]


def case_playlist(module, work):
    """Liste .m3u : deux disquettes, libellés, R3 passe à la suivante."""
    c, media = core(module, work)
    listing = media / "list"
    listing.mkdir()
    (media / "Disk images").mkdir()
    (media / "PDATS295.msa").rename(media / "Disk images" / "PDATS295.msa")
    (listing / "two.m3u").write_bytes(
        b"\xef\xbb\xbf#EXTM3U\r\n\t\r\n../diskA.st|Boot disk\r\n..\\Disk images\\PDATS295.msa|Public domain\r\n")
    assert c.load(listing / "two.m3u"), c.messages
    assert c.disk.get_num_images() == 2
    import ctypes as C
    buf = C.create_string_buffer(256)
    assert c.disk.get_image_label(0, buf, 256) and buf.value == b"Boot disk", buf.value
    c.run(100)
    c.pad[0] = {"R3"}
    c.run(2)
    c.pad[0] = set()
    c.run(2)
    assert c.disk.get_image_index() == 1, c.disk.get_image_index()
    assert any("Public domain" in m for m in c.messages), c.messages
    return c.messages[-1]


def case_playlist_edit(module, work):
    """Le retrait d'une disquette exige l'éjection préalable du tiroir."""
    c, media = core(module, work)
    assert c.load(media / "two.m3u")
    assert not c.disk.replace_image_index(0, None), "closed tray allowed removal"
    assert c.disk.get_num_images() == 2
    from libretro_frontend import Game
    assert c.disk.set_eject_state(True)
    assert not c.disk.replace_image_index(0, Game()), "missing replacement path removed a disk"
    assert c.disk.get_num_images() == 2 and c.disk.replace_image_index(0, None)
    assert c.disk.get_num_images() == 1 and c.disk.set_eject_state(False)
    assert b"PDATS295.msa" in c.save_state()
    return "removal refused with the tray closed; remaining disk mounted after ejection"


def case_playlist_hatarib(module, work):
    """Un ZST/M3U8 reprend les lecteurs, l'auto et la résolution de la liste."""
    import zipfile
    c, media = core(module, work, {"neost_autorun": "disabled", "neost_tos": "etos192fr.img",
                                   "neost_drive_b": "off", "neost_framing": "active"})
    marker = b"PLAY"
    program = media / "PLAY.PRG"
    write_prg(program, SUPER + [0x21FC, 0x504C, 0x4159, 0x0604] + LOOP)
    write_floppy(media / "Programs.st", {"PLAY.PRG": program.read_bytes(),
                                         "OTHER.PRG": program.read_bytes()})
    folder = media / "Games"
    folder.mkdir()
    shutil.copy(program, folder)
    (media / "Games.gem").touch()
    content = media / "Library.zst"
    with zipfile.ZipFile(content, "w", zipfile.ZIP_DEFLATED) as z:
        z.write(media / "diskA.st", "Autre.st")
        z.write(media / "Programs.st", "Programs.st")
        z.writestr("Collection.m3u8", "\ufeff#EXTM3U\r\n#BOOTA:2\r\n#BOOTB:1\r\n#RES:med\r\n"
                   "#AUTO:A:\\PLAY.PRG\r\nAutre.st | Autre\r\nPrograms.st | Démo\r\n")
    assert c.load(content), c.messages
    d = c.disk
    assert d.get_num_images() == 2 and d.get_image_index() == 1 and not d.get_eject_state()
    assert "B: Autre" in c.messages[0], c.messages
    c.run(1200)
    assert c.ram()[0x604:0x608] == marker, c.messages
    assert c.frame[:2] == (640, 200), c.frame[:2]
    state = c.save_state()
    assert state and c.load_state(state) and d.get_image_index() == 1
    c.lib.retro_unload_game()

    content = media / "From GEMDOS.m3u8"
    content.write_text("#BOOTA:0\n#BOOTB:1\n#AUTO:C:\\PLAY.PRG\nPrograms.st\nGames.gem\n")
    assert c.load(content), c.messages
    assert d.get_image_index() == d.get_num_images() == 1 and d.get_eject_state()
    c.run(1200)
    assert c.ram()[0x604:0x608] == marker, c.messages
    assert "GEMDOS: Games" in c.messages[-1], c.messages
    c.lib.retro_unload_game()
    outside = media / "Outside.zip"
    with zipfile.ZipFile(outside, "w") as z:
        z.writestr("Outside.m3u", f"{media / 'Games.gem'}\n")
    assert not c.load(outside), "an archived list mounted a GEMDOS folder outside the archive"
    c.close()
    return "ZST and UTF-8 M3U booted A:2, B:1 in ST medium; a second list started from GEMDOS with A empty"


def case_shared_firmware(module, work):
    """Le firmware system/tos.img déjà installé pour d'autres cœurs sert aussi à NeoST."""
    from libretro_frontend import Core
    system = work / "system"
    system.mkdir()
    shutil.copy(ROOT / "roms" / "etos192fr.img", system / "tos.img")
    c = Core(module, system, work / "saves", {"neost_tos": "system:tos.img"})
    assert "system:tos.img" in c.option_defs["neost_tos"]
    assert c.load(None), c.messages
    assert "EmuTOS FR" in c.messages[0] and 50 < c.av[3] < 51, (c.messages, c.av)
    c.run(30)
    blob = c.save_state()
    assert blob and c.load_state(blob)
    c.close()
    return "cold boot and state replay using only the frontend's existing system/tos.img"


def case_embedded_firmware(module, work):
    """Un module seul démarre chaque profil et écrit les mêmes états que la ROM externe."""
    from libretro_frontend import Core
    absent_system, absent_saves = work / "absent-system", work / "absent-saves"
    models = (("st", "Atari ST", "etos192uk.img"), ("megast", "Mega ST", "etos192uk.img"),
              ("ste", "Atari STE", "etos256uk.img"), ("megaste", "Mega STE", "etos256uk.img"),
              ("tt", "Atari TT030", "etos512us.img"), ("falcon", "Atari Falcon030", "etos512us.img"))
    for model, label, name in models:
        c = Core(module, absent_system, absent_saves,
                 {"neost_machine": model, "neost_clock": "fixed"})
        assert c.load(None), c.messages
        assert label in c.messages[0] and "(built-in)" in c.messages[0], c.messages
        assert ("EmuTOS US" if model in ("tt", "falcon") else "EmuTOS UK") in c.messages[0], c.messages
        c.run(120)
        state = c.save_state()
        assert state and c.load_state(state), model
        if model == "st":
            c.pad[0] = {"L3"}
            c.run(1)
            c.pad[0].clear()
            c.run(1)
            assert osk_flags(c)[0], "the keyboard did not open with embedded firmware"
        c.close()
        if model in ("st", "ste", "falcon"):
            external = work / model
            (external / "neost").mkdir(parents=True)
            shutil.copy(ROOT / "roms" / name, external / "neost" / name)
            c = Core(module, external, absent_saves,
                     {"neost_machine": model, "neost_clock": "fixed"})
            assert c.load(None) and "(built-in)" not in c.messages[0], c.messages
            assert c.load_state(state), model
            c.close()
    # Le paquet pose tous les pays : le choix automatique reste le britannique (QWERTY, 50 Hz).
    every = work / "every"
    (every / "neost").mkdir(parents=True)
    for name in FREE_TOS:
        shutil.copy(ROOT / "roms" / name, every / "neost")
    for model in ("st", "ste"):
        c = Core(module, every, absent_saves, {"neost_machine": model, "neost_clock": "fixed"})
        assert c.load(None) and "EmuTOS UK" in c.messages[0], c.messages
        assert 50 < c.av[3] < 51, c.av
        c.close()
    assert not absent_system.exists() and not absent_saves.exists()
    return "ST, Mega ST, STE, Mega STE, TT and Falcon boot without system files; external ROMs resume embedded-ROM states"


def case_reset_modes(module, work):
    """Les succès voient la mémoire, que le reset chaud préserve et le reset froid efface."""
    import ctypes as C
    c, media = core(module, work)
    assert c.load(media / "diskA.st")
    ptr = c.lib.retro_get_memory_data(2)
    assert c.achievements and c.memory_maps[-1] == (ptr, 1 << 20)
    addr = 0x80000
    c.set_option("neost_reset", "warm")
    C.c_uint8.from_address(ptr + addr).value = 0xA5
    c.lib.retro_reset()
    assert c.ram()[addr] == 0xA5
    c.set_option("neost_reset", "cold")
    c.lib.retro_reset()
    assert c.ram()[addr] == 0
    c.set_option("neost_p1_r2", "reset_warm")
    c.set_option("neost_p2_r3", "reset_cold")
    c.set_port(1, 1)
    ptr = c.lib.retro_get_memory_data(2)
    C.c_uint8.from_address(ptr + addr).value = 0xA5
    c.pad[0] = {"R2"}
    c.run()
    assert c.ram()[addr] == 0xA5
    c.pad[0].clear()
    c.pad[1] = {"R3"}
    c.run()
    assert c.ram()[addr] == 0
    C.c_uint8.from_address(ptr + addr).value = 0xA5
    c.run(3)
    assert c.ram()[addr] == 0xA5, "held button reset again"
    c.set_option("neost_reset", "warm")
    c.pad[1].clear()
    c.run()
    c.pad[0], c.pad[1] = {"R2"}, {"R3"}
    c.run()
    assert c.ram()[addr] == 0, "simultaneous resets did not give cold boot priority"
    c.close()
    return "ST-RAM map, warm/cold resets from frontend and both pads, cold precedence and held-button debounce"


def case_playlist_empty_slot(module, work):
    """Retirer le dernier disque sélectionné laisse le lecteur sans sélection."""
    import ctypes as C
    from libretro_frontend import Game
    c, media = core(module, work)
    assert c.load(media / "two.m3u")
    d = c.disk
    assert d.set_eject_state(True) and d.set_image_index(1)
    bad = Game(str(media / "wrong.hd").encode(), None, 0, None)
    assert not d.replace_image_index(1, C.byref(bad)), "hard disk accepted in the floppy playlist"
    assert d.replace_image_index(1, None)
    assert d.get_image_index() == d.get_num_images() == 1
    assert d.set_eject_state(False)
    saved = c.save_state()
    assert saved and c.load_state(saved)
    assert d.get_image_index() == 1 and not d.get_eject_state()
    return "removing the selected last disk closes and restores an empty tray"


def case_disk_control_drive_b(module, work):
    """Les deux tiroirs et leurs sélections se reprennent indépendamment."""
    c, media = core(module, work, {"neost_clock": "fixed"})
    assert c.load(media / "two.m3u")
    d = c.disk
    c.run(30)
    assert d.get_image_index() == 0 and not d.get_eject_state()
    c.set_option("neost_disk_control_drive", "b")
    assert d.get_eject_state() and d.get_image_index() == 2
    assert d.set_image_index(1) and d.set_eject_state(False)
    both = c.save_state()
    assert both and b"PDATS295.msa" in both
    assert d.set_eject_state(True)
    pending = c.save_state()
    assert pending
    assert d.set_image_index(0) and d.set_eject_state(False)
    c.set_option("neost_disk_control_drive", "a")
    assert d.get_image_index() == 2 and not d.get_eject_state(), "disk A was not moved to B"
    assert c.load_state(pending)
    assert d.get_image_index() == 0 and not d.get_eject_state(), "drive A lost its disk"
    c.set_option("neost_disk_control_drive", "b")
    assert d.get_image_index() == 1 and d.get_eject_state(), "drive B lost its pending selection"
    assert c.load_state(both)
    assert d.get_image_index() == 1 and not d.get_eject_state(), "drive B did not restore its mounted disk"
    trailer = pending.rfind(b"LRB2\0")
    assert trailer >= 0
    legacy = pending[:trailer] + b"LRB1\0" + pending[trailer + 5:]
    assert c.load_state(legacy)
    assert d.get_image_index() == 1 and d.get_eject_state(), "LRB1 lost drive B's pending disk"
    c.set_option("neost_disk_control_drive", "a")
    assert d.get_image_index() == 0 and not d.get_eject_state()
    c.close()
    return "A and B switched independently; moving a disk ejects it from the other drive; both trays restore"


def case_disk_control_pad_switch(module, work):
    """Le bouton A/B est relu à son front, et le lecteur sélectionné survit à la reprise."""
    opts = {"neost_drive_b": "next", "neost_p1_r2": "swap_disk_drives", "neost_clock": "fixed"}
    c, media = core(module, work, opts)
    assert c.load(media / "two.m3u")
    d = c.disk
    c.run(40)
    assert d.get_image_index() == 0
    c.pad[0] = {"R2"}
    c.run(6)
    assert d.get_image_index() == 1, "held toggle should switch only once"
    selected_b = c.save_state()
    c.pad[0].clear()
    c.run(1)
    c.pad[0] = {"R2"}
    c.run(1)
    assert d.get_image_index() == 0
    assert c.load_state(selected_b)
    c.run(4)
    assert d.get_image_index() == 1, "restoring while held should preserve B"
    c.set_option("neost_disk_control_drive", "b")
    assert d.get_image_index() == 1
    c.set_option("neost_disk_control_drive", "a")
    assert d.get_image_index() == 0, "an explicit frontend drive change should win"
    c.close()
    return "pad toggles A/B once per press, rollback preserves the selected drive, and menu changes take precedence"


def case_audio_sample_callback(module, work):
    """Le rappel échantillon rend les mêmes paires PCM que le rappel par blocs."""
    import ctypes as C
    from array import array
    from libretro_frontend import AUDIO, AUDIO_BATCH
    c, media = core(module, work)
    assert c.load(media / "diskA.st")
    c.run(30)
    state = c.save_state()
    pcm = bytearray()

    @AUDIO_BATCH
    def batch(data, frames):
        pcm.extend(C.string_at(data, frames * 4))
        return frames

    c.lib.retro_set_audio_sample_batch(batch)
    c.run(5)
    assert pcm and c.load_state(state)
    samples = array("h")

    @AUDIO
    def sample(left, right):
        samples.extend((left, right))

    c.lib.retro_set_audio_sample(sample)
    c.lib.retro_set_audio_sample_batch(AUDIO_BATCH())
    c.run(5)
    assert samples.tobytes() == pcm
    return f"{len(samples) // 2} stereo frames identical through either audio callback"


def case_audio_output_filter(module, work):
    """Les filtres agissent sur le PCM et conservent leur phase à la reprise."""
    import ctypes
    from array import array
    from libretro_frontend import AUDIO_BATCH

    c, media = core(module, work, {"neost_clock": "fixed"})
    # Voie A seule, 2 MHz / (16 × 16) ; elle produit aussi une composante continue.
    program = SUPER[:]
    for register, value in ((0, 16), (1, 0), (7, 0x3E), (8, 15)):
        program += [0x11FC, register, 0x8800, 0x11FC, value, 0x8802]
    write_prg(media / "TONE.PRG", program + LOOP)
    assert c.load(media / "TONE.PRG")
    c.run(900)
    dry_state = c.save_state()
    pcm = array("h")

    @AUDIO_BATCH
    def batch(data, frames):
        pcm.frombytes(ctypes.string_at(data, frames * 4))
        return frames

    c.lib.retro_set_audio_sample_batch(batch)

    def capture(hidden=0):
        c.av_enable = 0
        c.run(hidden)
        c.av_enable = 3
        del pcm[:]
        c.run(3)
        return pcm.tolist()

    dry = capture()
    c.set_option("neost_audio_lowpass", "3000")
    c.set_option("neost_audio_highpass", "120")
    assert c.load_state(dry_state)
    c.run(12)
    wet_state = c.save_state()
    wet = capture(2)
    assert len(dry) == len(wet) or abs(len(dry) - len(wet)) <= 2
    def swing(samples):
        return sum(abs(b - a) for a, b in zip(samples[::2], samples[2::2]))

    assert 0 < swing(wet) < swing(dry) * 0.65, (swing(wet), swing(dry))
    assert c.load_state(wet_state) and capture(2) == wet, "filtered samples changed after rollback"
    assert c.load_state(wet_state)
    c.run(2)
    assert capture() == wet, "hidden frames changed the filter history"
    assert c.load_state(dry_state)
    legacy = capture()
    c.run(2)
    assert c.load_state(dry_state) and capture() == legacy, "state without filter depends on previous output"
    c.close()
    return "filtered PCM replayed exactly across save/load and suppressed audio frames"


def case_video_formats(module, work):
    """Frontends 16 bits : pixels, pas de ligne et clavier virtuel, y compris sans duplication."""
    import ctypes as C
    from array import array
    from libretro_frontend import Core, ENV

    class VideoCore(Core):
        accepted = 1

        def _env(self, cmd, data):
            if cmd == ENV["SET_PIXEL_FORMAT"]:
                return C.cast(data, C.POINTER(C.c_int))[0] == self.accepted
            if cmd == ENV["GET_CAN_DUPE"]:
                return False
            return super()._env(cmd, data)

        def _video(self, data, width, height, pitch):
            step = 4 if self.accepted == 1 else 2
            assert pitch >= width * step
            self.frame = (width, height, b"".join(
                C.string_at(data + y * pitch, width * step) for y in range(height)))

    system, saves, media = sandbox(work)
    c = VideoCore(module, system, str(saves), {
        "neost_clock": "fixed", "neost_floppy_indicators": "status",
    })

    def frames(fmt, doubling):
        c.accepted = fmt
        c.set_option("neost_video_double", doubling)
        assert c.load(media / "diskA.st")
        c.av_enable = 3
        c.pad[0].clear()
        c.run(120)
        c.pad[0] = {"L3"}
        c.run(1)
        c.pad[0].clear()
        c.run(1)
        visible = c.frame
        c.av_enable = 0
        c.run(1)
        hidden = c.frame
        c.lib.retro_unload_game()
        return visible, hidden

    for doubling in ("off", "both"):
        normal = frames(1, doubling)
        for fmt in (2, None):
            fallback = frames(fmt, doubling)    # None : le frontend refuse les deux négociations
            for (w, h, raw), (fw, fh, actual) in zip(normal, fallback):
                assert (fw, fh) == (w, h)
                green_bits = 6 if fmt == 2 else 5
                pixels = array("I", raw)
                expected = array("H", (((p >> 19) & 31) << (green_bits + 5)
                                       | ((p >> (16 - green_bits)) & ((1 << green_bits) - 1)) << 5
                                       | (p >> 3) & 31 for p in pixels))
                assert actual == expected.tobytes()
    c.close()
    return "RGB565 and 0RGB1555 match XRGB8888 with native/doubled video, OSK and drive indicators"


def case_video_doubling(module, work):
    """Les pixels doublés suivent le tampon affiché. La sortie ne modifie aucun état invité."""
    from array import array
    c, media = core(module, work, {"neost_clock": "fixed", "neost_framing": "active",
                                  "neost_aspect": "square"})
    medium = media / "medium.m3u"
    write_floppy(media / "Desktop.st", {})
    medium.write_text("#RES:med\nDesktop.st\n")
    for content, source_width, doublings in (
            (None, 320, ("medium", "both")), (medium, 640, ("medium", "both"))):
        c.set_option("neost_video_double", "off")
        assert c.load(content)
        c.run(1200)
        state = c.save_state()
        assert state
        c.run(8)
        w, h, raw = c.frame
        assert (w, h) == (source_width, 200)
        assert len(set(array("I", raw))) >= 3, "missing desktop pixels"
        guest = c.save_state()
        for mode in doublings:
            c.set_option("neost_video_double", mode)
            assert c.load_state(state)
            c.run(8)
            if w == 320 and mode == "medium":
                assert c.frame == (w, h, raw)
            else:
                assert c.frame[:2] == (640, 400)
                assert c.geometries[-1] == (640, 400, 1.6), c.geometries
                output = c.frame[2]
                for y in range(h):
                    src = raw[y * w * 4:(y + 1) * w * 4]
                    if w == 320:
                        src = b"".join(src[i:i + 4] * 2 for i in range(0, len(src), 4))
                    assert output[y * 5120:(y + 1) * 5120] == src * 2, (mode, w, y)
            assert c.save_state() == guest, (content, mode)
        c.lib.retro_unload_game()

    c.set_option("neost_monitor", "mono")
    assert c.load(None)
    c.run(300)
    assert c.frame[:2] == (640, 400)
    c.close()
    return "low and medium both yield 640×400, pixel-exact repetition, unchanged mono and guest state"


def case_state_bounded_output(module, work):
    """Le sérialiseur refuse un tampon court sans écrire au-delà de sa capacité."""
    import ctypes as C
    c, media = core(module, work)
    assert c.load(media / "diskA.st")
    c.run(20)
    small = 64 * 1024
    sentinel = b"\x91" * 64
    buf = C.create_string_buffer(bytes(small) + sentinel)
    assert not c.lib.retro_serialize(buf, small), "serializer accepted the undersized buffer"
    assert buf.raw[small:small + len(sentinel)] == sentinel, "serializer overwrote the guard bytes"
    state = c.save_state()
    assert state, "serializer refused the full-sized buffer"
    assert c.load_state(state), "core refused a valid state after short-buffer rejection"
    return "short frontend buffer rejected, guard bytes intact, full state reloaded"


def case_state_replay(module, work):
    """Un état repris rejoue à l'identique (exécution anticipée, retour arrière, réseau)."""
    c, media = core(module, work)
    assert c.load(media / "diskA.st")
    c.run(500)
    blob = c.save_state()
    assert blob, "serialize refused"

    def scripted():
        hashes = []
        for i in range(120):
            c.pad[0] = {"RIGHT", "B"} if (i // 10) % 2 else {"LEFT"}
            c.mouse[0] = 3 if i % 7 == 0 else 0
            c.run(1)
            hashes.append((c.frame_hash(), hashlib.sha1(c.ram()).hexdigest()[:12]))
        c.pad[0] = set()
        c.mouse[0] = 0
        return hashes

    a = scripted()
    assert c.load_state(blob), "unserialize refused"
    b = scripted()
    assert a == b, f"diverged at frame {next(i for i in range(len(a)) if a[i] != b[i])}"
    return f"state {len(blob)} bytes, 120 frames replayed identically"


# Fin du tampon de retro_serialize (src/libretro/neost_libretro.cpp, kPacerTag puis
# kTrayTag) : « LRPACE1\0 » + double (fraction d'échantillon), puis « LRTRAY1 » +
# octet tiroir ouvert + uint32 index du disque, en petit-boutiste sur les hôtes livrés.
TRAY_BYTES, PACER_BYTES = 12, 16


def state_tail(blob):
    """Tiroir et fraction d'échantillon portés en fin d'état."""
    tray = blob[-TRAY_BYTES:]
    pacer = blob[-TRAY_BYTES - PACER_BYTES:-TRAY_BYTES]
    out = {}
    if tray[:7] == b"LRTRAY1":
        out["tray"] = ("open" if tray[7] else "closed", int.from_bytes(tray[8:12], "little"))
    if pacer[:8] == b"LRPACE1\0":
        out["carry"] = struct.unpack("<d", pacer[8:16])[0]
    return out


def state_diff(a, b):
    """Ce qui diffère entre deux états : la machine (NSTM) ou la fin du tampon."""
    if a == b:
        return "identical"
    if len(a) != len(b):
        return f"size {len(a)} -> {len(b)}"
    end = min(int.from_bytes(a[10:14], "little"), len(a))   # taille du NSTM (cf. legacy)
    chunk = 4096
    diff = [o for o in range(0, end, chunk) if a[o:min(o + chunk, end)] != b[o:min(o + chunk, end)]]
    parts = []
    if diff:
        first = next(i for i in range(diff[0], min(diff[0] + chunk, end)) if a[i] != b[i])
        parts.append(f"NSTM [0, {end}) differs in {len(diff)} block(s) of {chunk}, first byte at {first}")
    if a[end:] != b[end:]:
        parts.append(f"tail {state_tail(a)} -> {state_tail(b)}")
    return "; ".join(parts)


def case_state_audio_phase(module, work):
    """La fraction d'échantillon au moment de la sauvegarde survit au retour arrière."""
    # Démarrage et disquette accélérés (défauts) ; TOS américain, 60 Hz d'un bout à
    # l'autre : 799 et 800 échantillons alternent (à 50 Hz, 959,9… : un 958 par minute).
    c, media = core(module, work, {"neost_tos": "etos192us.img"})
    assert c.load(media / "diskA.st")
    c.run(150)
    state = c.save_state()
    assert state

    def next_blocks():
        lengths = []
        for _ in range(5):
            start = c.audio_frames
            c.run(1)
            lengths.append(c.audio_frames - start)
        return lengths, c.save_state()

    direct = next_blocks()
    assert len(set(direct[0])) > 1, "fixture did not exercise the fractional sample count"
    for n in range(2):
        assert c.load_state(state)
        replay = next_blocks()
        assert replay[0] == direct[0], f"audio blocks changed after load {n + 1}: {direct[0]} -> {replay[0]}"
        assert replay[1] == direct[1], f"state changed after load {n + 1}: {state_diff(direct[1], replay[1])}"

    # Format précédent : le NSTM et les 12 octets du tiroir, séparés par du remplissage nul.
    end = int.from_bytes(state[10:14], "little")
    legacy = state[:end] + bytes(len(state) - end - 12) + state[-12:]
    assert c.load_state(legacy)
    first = next_blocks()
    c.run(3)
    assert c.load_state(legacy) and next_blocks() == first, "legacy state depends on the previous audio phase"
    return f"audio blocks {direct[0]} and machine state replayed, legacy tray states supported"


def case_state_input_edges(module, work):
    """Les entrées passent au ST par leurs fronts : un état porte ceux que l'adaptateur a
    déjà envoyés. Un retour en arrière du netplay qui rejoue une trame où Espace (Y),
    Return (X), un bouton de souris et une touche du clavier relu s'enfoncent les renvoie,
    quoi qu'ait tenu la trame prédite."""
    c, media = core(module, work, {"neost_fast_floppy": "disabled"})
    assert c.load(media / "diskA.st")
    c.set_port(2, 3)                   # clavier du netplay : relu à chaque trame
    c.run(300)
    before = c.save_state()

    def press():
        c.pad[0] = {"Y", "X"}
        c.mouse[2] = True
        c.keys = {ord("a")}
        c.run(4)
        blob = c.save_state()
        c.pad[0], c.mouse[2], c.keys = set(), False, set()
        return blob

    first = press()
    # La trame prédite tenait les mêmes boutons : au retour en arrière, l'adaptateur doit
    # retrouver « rien de tenu » dans l'état, pas « tout tenu » de la dernière trame.
    c.pad[0], c.mouse[2], c.keys = {"Y", "X"}, True, {ord("a")}
    c.run(2)
    assert c.load_state(before)
    replay = press()
    assert replay == first, f"replayed presses differ: {state_diff(first, replay)}"
    return "presses replayed after a rollback: same state"


def case_state_save_dir_form(module, work):
    """Dossier des sauvegardes sous une forme non normale (« …/saves/. » ici ; sous
    Windows, « D:/…/saves » que le cœur complète de « \\ ») : une reprise d'état ne
    remonte pas la disquette sous un autre nom et rend le même état."""
    c, media = core(module, work, {"neost_fast_floppy": "disabled"}, saves_as=lambda p: f"{p}/.")
    assert c.load(media / "diskA.st")
    c.run(2)
    state = c.save_state()
    c.run(3)
    direct = c.save_state()
    assert state and direct and c.load_state(state)
    c.run(3)
    replay = c.save_state()
    d = c.disk
    assert d.get_num_images() == 1 and d.get_image_index() == 0, \
        f"playlist changed by the load: index {d.get_image_index()}/{d.get_num_images()}"
    assert replay == direct, f"state changed after load: {state_diff(direct, replay)}"
    return "same disk, same state after a load with a non-normal save directory"


def case_state_size_fixed(module, work):
    """retro_serialize_size ne change pas pendant la session : démarrage, programme, changement
    de disquette, remise à zéro. RetroArch fixe la taille de son retour arrière au chargement
    et n'enregistre plus rien si elle grandit."""
    for name in ("two.m3u", "OSKTYPE.PRG"):
        c, media = core(module, work / name.split(".")[0])
        write_prg(media / "OSKTYPE.PRG", OSK_TYPE_PRG)
        assert c.load(media / name)
        first = c.lib.retro_serialize_size()
        for f in range(90):
            c.run(10)
            assert c.lib.retro_serialize_size() == first, f"{name}: frame {f * 10}: {first} -> {c.lib.retro_serialize_size()}"
        assert c.save_state()
        if name == "two.m3u":
            c.disk.set_eject_state(True)
            assert c.lib.retro_serialize_size() == first
            assert c.disk.set_image_index(1) and c.disk.set_eject_state(False)
            c.run(50)
        c.lib.retro_reset()
        c.run(50)
        assert c.lib.retro_serialize_size() == first, name
        c.close()
        c.lib.retro_init()
    return f"state size fixed at {first} bytes through boot, program, disk change and reset"


def case_tt_state_size(module, work):
    """TT030 : taille d'état fixe du chargement au bureau, moniteur couleur ou monochrome (l'image
    présentée est dans l'état, vide au chargement). RetroArch arrête sinon son retour arrière."""
    from libretro_frontend import Core
    if not (ROOT / "roms" / "etos512uk.img").is_file():
        return "skipped: roms/etos512uk.img absent"
    sizes = []
    for monitor in ("color", "mono"):
        system, saves, _ = sandbox(work / monitor)
        shutil.copy(ROOT / "roms" / "etos512uk.img", system / "neost" / "etos512uk.img")
        c = Core(module, system, str(saves), {"neost_machine": "tt", "neost_monitor": monitor}, 3, 0)
        assert c.load(None), "load failed"
        assert "TT030" in c.messages[0], c.messages
        first = c.lib.retro_serialize_size()
        for f in range(20):
            c.run(20)
            now = c.lib.retro_serialize_size()
            assert now == first, f"{monitor}: frame {f * 20 + 20}: {first} -> {now}"
        blob = c.save_state()
        assert blob and c.load_state(blob), f"{monitor}: state refused"
        sizes.append(first)
        c.close()
        c.lib.retro_init()
    return f"color {sizes[0]} bytes, monochrome {sizes[1]} bytes, from loading to the desktop"


def case_falcon_short_frame(module, work):
    """Falcon030 : un programme qui raccourcit la trame en cours (VFT) finit une trame avant la
    dernière ligne de l'image. Chaque trame se sauve, et la reprise rejoue la même partie."""
    if not (ROOT / "roms" / "etos512us.img").is_file():
        return "skipped: roms/etos512us.img absent"
    c, media = core(module, work, {"neost_machine": "falcon", "neost_ram": "4m", "neost_clock": "fixed"})
    vsync = [0x3F3C, 37, 0x4E4E, 0x548F]
    body = [0x3A38, 0x82A2, 0x21FC, 0x1234, 0x5678, 0x0600]     # move.w $FFFF82A2.w,d5 ; témoin en $600
    start = len(body)
    for delay in (0x0900, 0x2F00, 0x1100, 0x1700, 0x3300):       # VFT court après un délai, puis rendu
        body += vsync + [0x3E3C, delay, 0x51CF, 0xFFFE, 0x31FC, 0x0140, 0x82A2] + vsync + [0x31C5, 0x82A2]
    body += [0x6000, -(2 * (len(body) - start) + 2) & 0xFFFF]
    write_prg(media / "VFT.PRG", SUPER + body)
    assert c.load(media / "VFT.PRG"), c.messages
    c.run(900)
    assert c.ram()[0x600:0x604] == bytes.fromhex("12345678"), "the program did not start"
    states = []
    for f in range(61):
        states.append(c.save_state())
        assert states[-1], f"frame {900 + f}: state refused"
        c.run(1)
    for f in range(59, -1, -7):
        assert c.load_state(states[f]), f"frame {900 + f}: reload refused"
        c.run(1)
        assert c.save_state() == states[f + 1], f"frame {900 + f}: the replay differs"
    return "61 frames saved through shortened frames, replays identical"


def case_falcon_state(module, work):
    """Falcon030 sous EmuTOS 512 Kio (libre) : option de machine, NVRAM du DS1287 en SAVE_RAM,
    taille d'état fixe du démarrage au bureau (l'image du VIDEL est dans l'état et change de
    taille avec le mode), état repris rejoué à l'identique."""
    from libretro_frontend import Core
    # roms/etos512us.img est versionnée depuis le 2026-12-04 ; un arbre qui ne l'a pas
    # (archive partielle) saute le cas en le disant, comme les autres bancs Falcon.
    if not (ROOT / "roms" / "etos512us.img").is_file():
        return "skipped: roms/etos512us.img absent"
    system, saves, _ = sandbox(work)
    shutil.copy(ROOT / "roms" / "etos512us.img", system / "neost" / "etos512us.img")   # avant l'inventaire du cœur
    c = Core(module, system, str(saves), {"neost_machine": "falcon", "neost_ram": "4m",
                                          "neost_tos": "etos512us.img"}, 3, 0)
    assert c.load(None), "load failed"
    assert "Falcon030" in c.messages[0], c.messages
    assert c.lib.retro_get_memory_size(0) == 50, c.lib.retro_get_memory_size(0)
    first = c.lib.retro_serialize_size()
    # RetroArch réserve cette taille dans son tampon de retour arrière (20 Mo par défaut).
    assert first < 9_500_000, f"a 4 MB Falcon announces {first} bytes"
    for f in range(40):
        c.run(30)
        assert c.lib.retro_serialize_size() == first, f"frame {f * 30}: {first} -> {c.lib.retro_serialize_size()}"
    assert c.lit_fraction() > 0.05, "desktop not drawn"
    blob = c.save_state()
    assert blob, "serialize refused"

    def frames():
        out = []
        for i in range(90):
            c.mouse[0] = 3 if i % 11 == 0 else 0
            c.run(1)
            out.append((c.frame_hash(), hashlib.sha1(c.ram()).hexdigest()[:12]))
        c.mouse[0] = 0
        return out

    a = frames()
    assert c.load_state(blob), "unserialize refused"
    b = frames()
    assert a == b, f"diverged at frame {next(i for i in range(len(a)) if a[i] != b[i])}"
    return f"{c.messages[0]} | state {len(blob)} bytes, fixed through boot; 90 frames replayed identically"


def case_ram_auto_by_machine(module, work):
    """Mémoire automatique : 4 Mo sur TT et Falcon, 1 Mo ailleurs. À 1 Mo, Sonolumineszenz et
    Electric Night ne démarraient pas sur le Falcon."""
    from libretro_frontend import Core
    sizes = {"st": 1024, "ste": 1024, "megaste": 1024, "tt": 4096, "falcon": 4096}
    for machine, kb in sizes.items():
        system, saves, _ = sandbox(work / machine)
        for rom in ("etos256uk.img", "etos512uk.img"):
            shutil.copy(ROOT / "roms" / rom, system / "neost" / rom)
        c = Core(module, system, str(saves), {"neost_machine": machine}, 3, 0)
        assert c.load(None), f"{machine}: load failed"
        assert f"{kb} KB" in c.messages[0], f"{machine}: {c.messages[0]}"
        c.close()
        c.lib.retro_init()
    return ", ".join(f"{m} {k} KB" for m, k in sizes.items())


def case_disk_control_initial(module, work):
    """set_initial_image n'est pas offert : un ST démarre sur sa première disquette. Offert et
    refusant, il faisait afficher une erreur à RetroArch (« Failed to set initial disc index »)
    au démarrage de tout contenu sans disquette."""
    c, media = core(module, work)
    assert c.load(media / "two.m3u")
    assert not c.disk.set_initial_image, "set_initial_image offered"
    return "no initial image offered to the frontend"


def case_disk_control_state(module, work):
    """Les états rétablissent le disque monté, le tiroir et la sélection en attente."""
    c, media = core(module, work)
    # Les deux postes doivent démarrer avec la même configuration de périphériques.
    # La disquette de bienvenue programme un démarrage automatique, même sans disque dur.
    write_floppy(media / "Desktop.st", {})
    playlist = media / "tray.m3u"
    playlist.write_text("Desktop.st|Desktop\nPDATS295.msa|Data\n")
    assert c.load(playlist)
    c.run(3)
    disk = c.disk
    first = c.save_state()
    assert first and disk.set_eject_state(True) and disk.set_image_index(1)
    pending = c.save_state()
    assert pending and disk.set_eject_state(False)
    second = c.save_state()
    assert second and disk.set_eject_state(True)
    assert disk.set_image_index(0xffffffff), "valid empty-drive index refused"
    assert disk.get_image_index() >= disk.get_num_images() and disk.set_eject_state(False)
    empty = c.save_state()
    assert empty

    def tray():   # c est relu à l'appel : vaut aussi pour le second poste
        d = c.disk
        return f"eject={d.get_eject_state()} index={d.get_image_index()}/{d.get_num_images()}"

    assert c.load_state(first)
    assert not disk.get_eject_state() and disk.get_image_index() == 0, f"first state: {tray()}"
    assert disk.set_eject_state(True) and b"Desktop.st" not in c.save_state()
    assert c.load_state(pending)
    assert disk.get_eject_state() and disk.get_image_index() == 1, f"pending state: {tray()}"
    assert disk.set_eject_state(False) and b"PDATS295.msa" in c.save_state()
    assert c.load_state(empty)
    assert not disk.get_eject_state() and disk.get_image_index() >= disk.get_num_images(), f"empty state: {tray()}"

    # Les anciens états contenaient seulement le NSTM, complété de zéros.
    def legacy(blob):
        size = int.from_bytes(blob[10:14], "little")
        return blob[:size] + bytes(len(blob) - size)

    assert c.load_state(legacy(pending))
    assert disk.get_eject_state() and disk.get_image_index() >= disk.get_num_images(), f"legacy pending: {tray()}"
    c.close()
    # Un autre poste range les disques de la même liste dans l'ordre inverse.
    # Sa copie privée du second support existe après résolution par le FDC.
    c, media = core(module, work / "peer")
    write_floppy(media / "Desktop.st", {})
    (media / "reverse.m3u").write_text("PDATS295.msa|Data\nDesktop.st|Desktop\n")
    assert c.load(media / "reverse.m3u") and c.load_state(first)
    assert c.disk.get_num_images() == 2 and c.disk.get_image_index() == 1, f"peer, first state: {tray()}"
    assert c.load_state(legacy(second))
    assert not c.disk.get_eject_state() and c.disk.get_image_index() == 0, f"peer, legacy second: {tray()}"
    c.close()
    return "mounted, pending and empty trays restored; legacy states and reordered peer playlist"


def case_runahead_hidden(module, work):
    """Trames cachées (anticipation) : pas de son ni d'image, le cadre reste celui de la trame montrée."""
    c, _ = core(module, work, av_enable=0)
    assert c.load(None)
    c.run(200)
    assert c.audio_frames == 0 and c.frame is None, (c.audio_frames, c.frame is None)
    c.av_enable = 3
    c.run(5)
    assert c.frame[:2] == (320, 200)
    return "hidden frames: no audio, no picture; shown frames as usual"


def case_audio_sample_rate(module, work):
    """Le débit déclaré reste le débit livré, y compris après une reprise d'état."""
    c, _ = core(module, work, {"neost_clock": "fixed", "neost_fast_boot": "disabled"})
    for rate in (11025, 16000, 22050, 32000, 44100, 48000, 96000):
        c.set_option("neost_audio_rate", rate)
        assert c.load(), c.messages
        c.run(1100)
        fps, announced = c.av[3:]
        assert announced == rate and all(a[4] == rate for a in c.av_infos)
        state = c.save_state()
        start = c.audio_frames
        c.run(100)
        samples = c.audio_frames - start
        assert abs(samples - 100 * rate / fps) <= 2, (rate, fps, samples)
        assert c.load_state(state)
        start = c.audio_frames
        c.run(100)
        assert c.audio_frames - start == samples, rate
        c.lib.retro_unload_game()
        c.av_infos.clear()
    c.close()
    return "seven rates from 11.025 to 96 kHz announced and delivered at the emulated rate"


def case_needs_ste(module, work):
    """Machine automatique : un programme qui lit le son DMA du STE sans gestionnaire
    de bus error redémarre seul en STE (docs/LIBRETRO.md)."""
    c, media = core(module, work)
    write_prg(media / "NEEDSTE.PRG", SUPER + READ_DMA_SOUND + LOOP)
    assert c.load(media / "NEEDSTE.PRG")
    c.run(1500)
    assert any("restarted as Atari STE" in m for m in c.messages), c.messages
    # La carte mémoire suit la Machine neuve (triches, succès).
    assert len(c.memory_maps) == 2, c.memory_maps
    assert c.memory_maps[-1] == (c.lib.retro_get_memory_data(2), c.lib.retro_get_memory_size(2)), c.memory_maps
    return c.messages[-1]


def case_restart_runahead(module, work):
    """Redémarrage automatique (autre machine, plus de RAM) sous anticipation : la trame
    anticipée redémarre, le frontend reprend l'état de la machine d'avant ; la reprise
    reconstruit cette machine, et la trame réelle redémarre à la même date qu'un jeu sans
    anticipation. Avant le 2026-12-03, la reprise était refusée (l'anticipation s'arrêtait,
    le netplay divergeait)."""
    import hashlib
    progs = {"NEEDSTE.PRG": SUPER + READ_DMA_SOUND + LOOP,
             "BIGMEM.PRG": [0x23FC, 0x4E4F, 0x5354, 0x0018, 0x0000, 0x4AFC] + LOOP,
             # Écriture perdue, puis ~20 trames d'attente avant le plantage (comme le
             # dépaqueteur de New Zealand Story) : les trames anticipées voient l'écriture
             # avant la trame réelle, et le compteur du Bus ne recule pas à la reprise.
             # move.l #$4E4F5354,$180000 ; move.l #$30000,d0 ; subq.l #1,d0 ; bne.s * ; illegal
             "LATEMEM.PRG": [0x23FC, 0x4E4F, 0x5354, 0x0018, 0x0000, 0x203C, 0x0003, 0x0000,
                             0x5380, 0x66FC, 0x4AFC] + LOOP}
    done = []
    for name, words in progs.items():
        c, media = core(module, work / name, {"neost_clock": "fixed"})
        write_prg(media / name, words)

        def play(ahead):
            assert c.load(media / name)
            seen = []
            for f in range(700):
                c.av_enable = 0 if ahead else 3
                c.run(1)
                seen.append((c.lib.retro_get_memory_size(2), hashlib.sha1(c.ram()).hexdigest()))
                if ahead:
                    s = c.save_state()
                    assert s, f"{name}: serialize refused at frame {f}"
                    for k in range(2):         # deux trames anticipées, la dernière montrée
                        c.av_enable = 3 if k else 0
                        c.run(1)
                    assert c.load_state(s), f"{name}: state of frame {f} refused after the run-ahead frames"
            c.av_enable = 3
            msgs = list(c.messages)
            c.lib.retro_unload_game()
            return seen, msgs

        plain, msgs = play(False)
        assert any("restarted" in m for m in msgs), msgs
        ahead, _ = play(True)
        bad = next((f for f in range(len(plain)) if plain[f] != ahead[f]), None)
        assert bad is None, f"{name}: run-ahead diverged at frame {bad}: {plain[bad][0]} -> {ahead[bad][0]} bytes"
        done.append(f"{name} ({plain[-1][0] >> 10} KB at the end)")
    return "automatic restarts replayed under run-ahead: " + ", ".join(done)


def case_memory_map_after_restart(module, work):
    """Un frontend qui garde le pointeur de la première carte mémoire (SET_MEMORY_MAPS) après
    un redémarrage automatique ne lit pas de mémoire libérée : l'ancienne RAM reste vivante
    jusqu'à la fin du contenu (vérifié sous --asan ; sans, la lecture ne fait que réussir)."""
    import ctypes
    c, media = core(module, work, {"neost_clock": "fixed"})
    write_prg(media / "BIGMEM.PRG", [0x23FC, 0x4E4F, 0x5354, 0x0018, 0x0000, 0x4AFC] + LOOP)
    assert c.load(media / "BIGMEM.PRG")
    first, length = c.memory_maps[0]
    for f in range(700):
        c.run(1)
        ctypes.string_at(first, 4096)            # rcheevos, triches : lecture à chaque trame
        ctypes.string_at(first + length - 4096, 4096)
    assert any("restarted" in m for m in c.messages), c.messages
    assert len(c.memory_maps) >= 2 and c.memory_maps[-1][0] == c.lib.retro_get_memory_data(2), c.memory_maps
    c.lib.retro_unload_game()
    return f"old map still readable after the restart ({length >> 10} KB -> {c.memory_maps[-1][1] >> 10} KB)"


def case_netplay_join_after_restart(module, work):
    """Netplay : l'hôte a redémarré seul en STE ; un invité qui rejoint ensuite (contenu
    chargé de neuf, donc ST) reçoit son état. En contexte netplay, l'invité reconstruit
    la machine de l'hôte et le suit trame pour trame. Un réglage explicite qui contredit
    l'état le fait refuser, sans toucher à la session de l'invité."""
    import hashlib
    def floppy(media):
        # Disquette à un programme (lancé seul) : pas de dossier GEMDOS, dont l'état nomme
        # le chemin de l'hôte.
        write_prg(media / "NEEDSTE.PRG", SUPER + READ_DMA_SOUND + LOOP)
        write_floppy(media / "Sound game.st", {"NEEDSTE.PRG": (media / "NEEDSTE.PRG").read_bytes()})
        return media / "Sound game.st"

    host, media = core(module, work / "host", {"neost_clock": "fixed"})
    assert host.load(floppy(media))
    host.run(1500)
    assert any("restarted as Atari STE" in m for m in host.messages), host.messages
    blob = host.save_state()
    assert blob
    ahead = []
    for _ in range(120):
        host.run(1)
        ahead.append(hashlib.sha1(host.ram()).hexdigest())
    host.lib.retro_unload_game()
    shutil.rmtree(work / "host" / "saves")   # deux machines : les copies de l'hôte ne sont pas chez l'invité

    guest, gmedia = core(module, work / "guest", {"neost_clock": "fixed"})
    assert guest.load(floppy(gmedia))
    guest.run(30)
    before = guest.save_state()
    guest.set_option("neost_ram", "auto")
    guest.set_option("neost_machine", "st")
    guest.savestate_context = 0                       # chargement ordinaire
    assert not guest.load_state(blob), "a state of another machine was accepted against the Machine option"
    assert any("needs Atari STE" in m for m in guest.messages), guest.messages
    guest.set_option("neost_machine", "auto")
    assert guest.save_state() == before, "a refused state changed the guest's session"
    guest.savestate_context = 3                       # RETRO_SAVESTATE_CONTEXT_ROLLBACK_NETPLAY
    assert guest.load_state(blob), "the guest refused the host's state after its automatic restart"
    for i, h in enumerate(ahead):
        guest.run(1)
        assert hashlib.sha1(guest.ram()).hexdigest() == h, f"guest diverged from the host at frame {i}"
    return f"guest rebuilt the host's machine after its restart and matched it for {len(ahead)} frames"


def case_state_after_auto_restart(module, work):
    """Un jeu que le module passe seul en STE : sauvegarder, quitter, relancer et recharger
    aussitôt (ou l'état automatique de RetroArch à l'ouverture). Refusé avant le 2027-01-01.
    Un état abîmé, ou celui d'un autre contenu, est refusé et la partie en cours revient intacte."""
    c, media = core(module, work, {"neost_clock": "fixed"})
    write_prg(media / "NEEDSTE.PRG", SUPER + READ_DMA_SOUND + LOOP)
    write_floppy(media / "Sound game.st", {"NEEDSTE.PRG": (media / "NEEDSTE.PRG").read_bytes()})
    c.savestate_context = 0
    assert c.load(media / "Sound game.st")
    c.run(1500)
    assert any("restarted as Atari STE" in m for m in c.messages), c.messages
    blob, ram = c.save_state(), c.ram()
    c.run(60)
    later = c.ram()
    for frames in (0, 40):                             # dès l'ouverture, puis en cours de démarrage
        c.lib.retro_unload_game()
        assert c.load(media / "Sound game.st")
        if frames:
            c.run(frames)
        assert c.load_state(blob), f"refused {frames} frames after loading: {c.messages[-1:]}"
        assert c.ram() == ram, "not the saved RAM"
        c.run(60)
        assert c.ram() == later, "diverged after the state"
    # État du même programme lancé depuis C: : la machine STE se reconstruit, puis l'état est refusé
    # (cette session n'a pas de C:). La partie ST en cours doit revenir.
    c.lib.retro_unload_game()
    assert c.load(media / "NEEDSTE.PRG")
    c.run(1500)
    foreign = c.save_state()
    assert foreign
    c.lib.retro_unload_game()
    assert c.load(media / "Sound game.st")
    c.run(200)
    before = c.ram()
    broken = bytearray(blob)
    broken[len(broken) // 3] ^= 0xFF
    assert not c.load_state(bytes(broken)), "a damaged state was accepted"
    assert c.ram() == before, "the refused state changed the session"
    assert not c.load_state(foreign), "a state of another content was accepted"
    assert c.ram() == before, "the session was lost with the refused state"
    c.run(5)
    return "the state of an automatically restarted game loads right after launch"


def case_blitter_ste(module, work):
    """Machine automatique : un programme qui touche au blitter sans gestionnaire redémarre
    en STE a priori (le plus répandu des ST à blitter, et sa palette de 4 bits)."""
    c, media = core(module, work)
    write_prg(media / "BLIT.PRG", SUPER + READ_BLITTER + LOOP)
    assert c.load(media / "BLIT.PRG")
    c.run(1500)
    assert any("Blitter: restarted as Atari STE" in m for m in c.messages), c.messages
    return c.messages[-1]


def case_blitter_megast_fallback(module, work):
    """Sans TOS pour STE dans le dossier système (EmuTOS 192 Ko seul), une faute du
    blitter redémarre en Mega ST, qui le porte aussi, au lieu d'échouer."""
    c, media = core(module, work, {"neost_embedded_tos": "disabled"})
    for t in ("etos256uk.img", "etos256us.img", "etos256fr.img"):
        (work / "system" / "neost" / t).unlink()
    write_prg(media / "BLIT.PRG", SUPER + READ_BLITTER + LOOP)
    assert c.load(media / "BLIT.PRG")
    c.run(1500)
    assert any("Blitter: restarted as Mega ST" in m for m in c.messages), c.messages
    return c.messages[-1]


def case_ram_sizes(module, work):
    """Les tailles physiques du ST et les banques mixtes se publient et se reprennent."""
    c, _ = core(module, work, {"neost_machine": "st", "neost_tos": "etos192fr.img",
                               "neost_clock": "fixed"})
    for key, kib, first_kib in (("256k", 256, 256), ("2176k", 2176, 2048), ("2560k", 2560, 2048)):
        c.set_option("neost_ram", key)
        assert c.load(), c.messages
        assert c.lib.retro_get_memory_size(2) == kib * 1024
        assert c.memory_maps[-1] == (c.lib.retro_get_memory_data(2), first_kib * 1024)
        c.run(1200)
        assert _be32(c.ram(), 0x42E) == kib * 1024, key  # phystop, déterminé par EmuTOS
        state = c.save_state()
        c.run()
        assert c.load_state(state) and c.save_state() == state
        c.lib.retro_unload_game()
    c.close()
    return "EmuTOS detected 256, 2176 and 2560 KiB; memory maps and rollback verified"


def case_playlist_hardware(module, work):
    """Le profil matériel d'une M3U voyage dans une archive et reste local au contenu."""
    from zipfile import ZipFile
    c, media = core(module, work, {"neost_clock": "fixed"})
    archive = media / "Workstation.zip"
    with ZipFile(archive, "w") as z:
        z.write(media / "diskA.st", "diskA.st")
        z.writestr("Boot.m3u", "\ufeff#NEOST-MACHINE: TT\r\n#NEOST-ST-RAM: 10m\r\n"
                              "#NEOST-TT-RAM: 12m\r\n#BOOTA:0\r\ndiskA.st\r\n")
    assert "8m" in c.option_defs["neost_tt_ram"]
    assert c.load(archive), c.messages
    assert c.lib.retro_get_memory_size(2) == 10 << 20 and c.disk.get_eject_state()
    c.run(1200)
    assert _be32(c.ram(), 0x5A4) == 0x01C00000, c.messages
    assert _be32(c.ram(), 0x5A8) == 0x1357BD13
    start = c.save_state()
    c.run(4)
    after = c.save_state()
    assert c.load_state(start)
    c.run(4)
    assert c.save_state() == after
    c.lib.retro_unload_game()

    c.set_option("neost_ram", "4m")
    c.set_option("neost_tt_ram", "8m")
    assert c.load(archive), c.messages
    c.run(1200)
    assert c.lib.retro_get_memory_size(2) == 4 << 20
    assert _be32(c.ram(), 0x5A4) == 0x01800000, c.messages
    assert not c.load_state(start), "state from different RAM configuration accepted"
    c.lib.retro_unload_game()

    c.set_option("neost_tt_ram", "auto")
    c.set_option("neost_ram", "auto")
    playlist = media / "Hardware.m3u"
    for settings, expected in (
            ("#NEOST-MACHINE:unknown", "#NEOST-MACHINE"),
            ("#NEOST-MACHINE:", "#NEOST-MACHINE"),
            ("#NEOST-MACHINE:st\n#NEOST-ST-RAM:8m", "#NEOST-ST-RAM"),
            ("#NEOST-MACHINE:st\n#NEOST-TT-RAM:8m", "#NEOST-TT-RAM"),
            ("#NEOST-MACHINE:tt\n#NEOST-TT-RAM:7m", "#NEOST-TT-RAM")):
        playlist.write_text(settings + "\ndiskA.st\n")
        assert not c.load(playlist) and expected in c.messages[-1], c.messages[-1]
    playlist.write_text("#NEOST-MACHINE:megaste\n#NEOST-ST-RAM:2m\ndiskA.st\n")
    c.set_option("neost_machine", "st")
    assert c.load(playlist) and c.messages[-1].startswith("Atari ST"), c.messages[-1]
    assert c.lib.retro_get_memory_size(2) == 2 << 20
    c.lib.retro_unload_game()
    c.set_option("neost_machine", "auto")
    assert c.load(media / "diskA.st"), c.messages
    assert c.lib.retro_get_memory_size(2) == 1 << 20 and c.messages[-1].startswith("Atari ST")
    c.lib.retro_unload_game()

    program = media / "NEEDSTE.PRG"
    write_prg(program, SUPER + READ_DMA_SOUND + LOOP)
    write_floppy(media / "Needs hardware.st", {"NEEDSTE.PRG": program.read_bytes()})
    playlist.write_text("#NEOST-MACHINE:st\n#AUTO:A:\\NEEDSTE.PRG\nNeeds hardware.st\n")
    c.messages.clear()
    assert c.load(playlist)
    c.run(1500)
    assert any("program needs the" in msg for msg in c.messages), c.messages
    assert not any("restarted as" in msg for msg in c.messages), c.messages
    c.close()
    return "zipped playlist booted TT with 10 MiB ST and 12 MiB TT; 8 MiB TT override, rollback, invalid mixes and isolation checked"


def case_video_wake_state(module, work):
    """WSDETECT mesure la ligne composée dans le vrai chemin vidéo du cœur libretro."""
    opts = {"neost_machine": "st", "neost_tos": "etos192fr.img", "neost_clock": "fixed",
            "neost_fast_boot": "disabled", "neost_fast_floppy": "disabled"}
    c, media = core(module, work, opts)
    disk = media / "Probe.st"
    # Remplacer la première comparaison de D4 par MOVE.W D4,$0604.W ; BRA.S *.
    # La sonde de Troed reste intacte jusqu'à la mesure, y compris toutes les bascules GLUE.
    pattern = bytes.fromhex("b87c00366722b87c00ce")
    image = (ROOT / "disks/wsdetect.st").read_bytes()
    assert pattern in image
    disk.write_bytes(image.replace(pattern, bytes.fromhex("31c4060460fe") + pattern[6:]))
    playlist = media / "Probe.m3u"
    playlist.write_text("#AUTO:A:\\WSDETECT.PRG\n#NEOST-WAKESTATE:2\nProbe.st\n")

    def measured(expected):
        for _ in range(20):
            c.run(80)
            raw = c.ram()
            got = int.from_bytes(raw[0x604:0x606], "big")
            if got:
                break
        assert got == expected, (got, expected, c.messages)

    states = {}
    for ws, expected in ((1, 162), (2, 54), (3, 206), (4, 204)):
        c.set_option("neost_st_wake", "auto" if ws == 2 else ws)
        assert c.load(playlist), c.messages
        measured(expected)
        state = c.save_state()
        assert state
        if states:
            assert not c.load_state(states[1]), "a fixed wake state accepted a different timing"
            assert c.save_state() == state, "rejecting the state changed the session"
        states[ws] = state
        c.lib.retro_unload_game()

    c.set_option("neost_st_wake", "random")
    assert c.load(playlist), c.messages
    picked = next(ws for ws in states if f"· WS{ws} ·" in c.messages[-1])
    other = next(ws for ws in states if ws != picked)
    assert c.load_state(states[other]), c.messages
    c.run(3)
    result = c.save_state()
    assert c.load_state(states[other])
    c.run(3)
    assert c.save_state() == result, "adopted wake state did not replay"
    c.lib.retro_reset()
    measured({1: 162, 2: 54, 3: 206, 4: 204}[other])
    c.lib.retro_unload_game()

    c.set_option("neost_st_wake", "1")
    c.set_option("neost_machine", "ste")
    c.set_option("neost_tos", "etos256fr.img")
    assert c.load(playlist), c.messages
    measured(180)
    c.close()
    return "WS1–4 measured 162/54/206/204 bytes, STE 180; playlist, fixed state rejection and random-mode replay checked"


def case_ram_auto(module, work):
    """Mémoire automatique : un programme écrit au-delà de 1 Mo ($180000, perdu) puis
    plante (instruction illégale, bombes du TOS) → redémarrage avec 2 Mo, une fois."""
    c, media = core(module, work)
    # move.l #$4E4F5354,$180000 ; illegal
    write_prg(media / "BIGMEM.PRG", [0x23FC, 0x4E4F, 0x5354, 0x0018, 0x0000, 0x4AFC] + LOOP)
    assert c.load(media / "BIGMEM.PRG")
    c.run(1500)
    assert any("restarted with 2 MB" in m for m in c.messages), c.messages
    assert c.lib.retro_get_memory_size(2) == 2 << 20, c.lib.retro_get_memory_size(2)
    assert sum("more memory" in m for m in c.messages) == 1, c.messages
    return c.messages[-1]


def case_ram_program_header(module, work):
    """Mémoire automatique : un programme dont le BSS dépasse la mémoire libre reçoit 4 Mo dès le
    départ et tourne ; un petit garde 1 Mo ; une taille choisie par le joueur reste."""
    def run(bss, opts):
        c, media = core(module, work / f"{bss}{len(opts)}", {"neost_clock": "fixed", **opts})
        p = media / "BIG.PRG"
        write_prg(p, SUPER + [0x21FC, 0x1234, 0x5678, 0x0600, 0x60FE])
        data = bytearray(p.read_bytes())
        data[10:14] = bss.to_bytes(4, "big")
        p.write_bytes(data)
        assert c.load(p), c.messages
        c.run(600)
        size, ran = c.lib.retro_get_memory_size(2), c.ram()[0x600:0x604] == bytes.fromhex("12345678")
        c.close()
        return size >> 20, ran
    got = [run(1_583_508, {}), run(900_000, {}), run(1000, {}), run(1_583_508, {"neost_ram": "1m"})]
    assert got == [(4, True), (4, True), (1, True), (1, False)], got
    return "1.5 MB and 900 KB of BSS: 4 MB; small program: 1 MB; chosen size kept"


def case_ram_probe_kept(module, work):
    """Un programme qui écrit au-delà de la RAM sans planter (il sonde, et vit avec la
    réponse) reste sur 1 Mo."""
    c, media = core(module, work)
    write_prg(media / "PROBE.PRG", [0x23FC, 0x4E4F, 0x5354, 0x0018, 0x0000] + LOOP)
    assert c.load(media / "PROBE.PRG")
    c.run(1500)
    assert not any("more memory" in m for m in c.messages), c.messages
    assert c.lib.retro_get_memory_size(2) == 1 << 20
    return "write beyond RAM without a crash: still 1 MB"


def bconout_midi(b):
    """Bconout(3, b) : un octet sur le port MIDI par le BIOS."""
    return [0x3F3C, b, 0x3F3C, 0x0003, 0x3F3C, 0x0003, 0x4E4D, 0x5C8F]


def case_midi_out(module, work):
    """MIDI OUT vers l'interface MIDI de RetroArch : note on envoyée par Bconout(3),
    reçue par le frontend avec des écarts en µs plausibles (31 250 bauds : 320 µs par
    octet au plus serré, 319,6 à 8,0106 MHz), une seule fois."""
    c, media = core(module, work, midi_ports="o")
    write_prg(media / "NOTE.PRG", bconout_midi(0x90) + bconout_midi(0x3C) + bconout_midi(0x64) + LOOP)
    assert c.load(media / "NOTE.PRG")
    boot = c.save_state()
    assert boot is not None
    c.set_option("neost_midi_out", "disabled")
    c.run(900)
    assert not c.midi_out and not c.midi_flushes
    assert c.load_state(boot)
    c.set_option("neost_midi_out", "enabled")
    c.run(900)
    assert [b for b, _ in c.midi_out] == [0x90, 0x3C, 0x64], c.midi_out
    assert all(300 <= d < 100000 for _, d in c.midi_out[1:]), c.midi_out
    assert c.midi_flushes >= 1
    return f"output-only frontend, live mute verified, deltas {[d for _, d in c.midi_out]} us"


def case_midi_hidden(module, work):
    """Trames cachées de l'anticipation (son coupé) : rien ne part vers le MIDI."""
    c, media = core(module, work, av_enable=1)
    write_prg(media / "NOTE.PRG", bconout_midi(0x90) + bconout_midi(0x3C) + bconout_midi(0x64) + LOOP)
    assert c.load(media / "NOTE.PRG")
    c.run(900)
    assert c.midi_out == [], c.midi_out
    return "unheard frames send no MIDI"


def case_midi_in(module, work):
    """Option MIDI IN : un octet de l'entrée MIDI de RetroArch arrive au ST par Bconin(3),
    qui le pose dans la couleur 0 ($041 : vert)."""
    c, media = core(module, work, options={"neost_midi_in": "enabled", "neost_midi_out": "disabled"},
                    midi_ports="i")
    # Bconin(3) ; move.w d0,$FFFF8240.w
    write_prg(media / "MIDIIN.PRG", SUPER + [0x3F3C, 0x0003, 0x3F3C, 0x0002, 0x4E4D, 0x588F,
                                             0x31C0, 0x8240] + LOOP)
    assert c.load(media / "MIDIIN.PRG")
    c.run(900)
    c.midi_in.append(0x41)
    c.run(100)
    w, h, raw = c.frame
    i = (h // 2 * w + w // 2) * 4
    r, g, b = raw[i + 2], raw[i + 1], raw[i]
    assert c.midi_in == [] and r < 40 and g > 100 and g > b, (c.midi_in, (r, g, b))
    return f"byte $41 read by Bconin(3): background ({r}, {g}, {b})"


def case_midi_loopback(module, work):
    """Un octet fait le tour de l'ACIA, y compris en trame cachée."""
    for ports in ("io", ""):
        c, media = core(module, work / (ports or "no-host"), av_enable=1,
                        options={"neost_midi_in": "loopback"}, midi_ports=ports)
        # Bconout(3, $41) ; Bconin(3) ; move.w d0,$600.w.
        read_back = [0x3F3C, 0x0003, 0x3F3C, 0x0002, 0x4E4D, 0x588F, 0x31C0, 0x0600]
        write_prg(media / "LOOPBACK.PRG", SUPER + bconout_midi(0x41) + read_back + LOOP)
        assert c.load(media / "LOOPBACK.PRG")
        boot = c.save_state()
        assert boot is not None
        c.midi_in.append(0x7F)
        c.run(900)
        received = c.ram()[0x600:0x602]
        assert received == b"\x00\x41", received.hex()
        assert c.load_state(boot)
        c.av_enable = 3
        c.run(900)
        assert c.ram()[0x600:0x602] == received
        assert c.midi_in == [0x7F] and not c.midi_out and not c.midi_flushes
        c.close()
    return "internal cable replays with or without a frontend MIDI interface"


def case_probe_kept(module, work):
    """Un programme qui pose son gestionnaire de bus error et sonde le STE reste sur ST."""
    c, media = core(module, work)
    # lea handler(pc),a0 ; move.l a0,$8.w ; lecture ; bra.s * ; handler: lea 14(sp),sp ; bra.s *
    words = SUPER + [0x41FA, 0x000C, 0x21C8, 0x0008] + READ_DMA_SOUND + LOOP + [0x4FEF, 0x000E] + LOOP
    write_prg(media / "PROBE.PRG", words)
    assert c.load(media / "PROBE.PRG")
    c.run(1500)
    assert not any("restarted" in m for m in c.messages), c.messages
    assert "Atari ST " in c.messages[0], c.messages
    return "probe caught by the program: still an Atari ST"


def case_autorun(module, work):
    """Disquette non amorçable à un seul programme : il démarre seul (io/FloppyCatalog)."""
    c, media = core(module, work)
    prg = media / "RED.PRG"
    write_prg(prg, SUPER + [0x31FC, 0x0700, 0x8240] + LOOP)   # move.w #$700,$FFFF8240.w : fond rouge
    write_floppy(media / "Red game.st", {"README.TXT": b"hello\r\n", "RED.PRG": prg.read_bytes()})
    assert c.load(media / "Red game.st")
    assert "starts A:\\RED.PRG" in c.messages[0], c.messages
    c.run(1500)
    # Couleur 0 passée au rouge : la moitié de la trame du bureau, au moins.
    w, h, raw = c.frame
    red = sum(1 for i in range(0, len(raw), 4) if raw[i + 2] > 200 and raw[i + 1] < 40 and raw[i] < 40)
    assert red > w * h * 0.3, f"{red} red pixels of {w * h}"
    return c.messages[0]


def case_autorun_runahead(module, work):
    """Démarrage automatique sous anticipation : chaque trame jouée cachée, état pris, une
    trame anticipée, état repris. L'INF virtuel que le TOS lit pour lancer le programme
    est dans l'état (v72) : l'anticipation ne le consomme pas pour la trame réelle, et
    la partie reste celle d'un jeu sans anticipation, trame après trame."""
    import hashlib
    results = {}
    for tos in ("etos192us.img", "etos256us.img"):
        c, media = core(module, work / tos, {"neost_tos": tos, "neost_clock": "fixed"})
        prg = media / "RED.PRG"
        write_prg(prg, SUPER + [0x31FC, 0x0700, 0x8240] + LOOP)
        write_floppy(media / "Red game.st", {"README.TXT": b"hello\r\n", "RED.PRG": prg.read_bytes()})
        assert c.load(media / "Red game.st")
        plain, states = [], {}
        for f in range(400):
            c.run(1)
            plain.append(hashlib.sha1(c.ram()).hexdigest())
            if 40 <= f <= 160 and f % 15 == 10:
                states[f] = c.save_state()
        # Retour en arrière long : un état pris après que le TOS a préparé l'INF (trame
        # ~56), repris une fois l'INF lu et refermé (programme lancé vers la trame 260).
        # Il doit relancer le programme ; sans l'INF dans l'état, il divergeait (263).
        for f in sorted(states):
            if not states[f]:
                continue
            assert c.load_state(states[f]), f"{tos}: state of frame {f} refused"
            for g in range(f + 1, 320):
                c.run(1)
                assert hashlib.sha1(c.ram()).hexdigest() == plain[g], \
                    f"{tos}: rollback to frame {f} after the program started diverged at frame {g}"
        c.lib.retro_unload_game()
        assert c.load(media / "Red game.st")
        refused = 0
        for f in range(400):
            c.av_enable = 0
            c.run(1)
            assert hashlib.sha1(c.ram()).hexdigest() == plain[f], f"{tos}: run-ahead diverged at frame {f}"
            s = c.save_state()
            if not s:
                refused += 1               # le bureau lit l'INF : l'état attend la trame suivante
                continue
            c.av_enable = 3
            c.run(1)
            assert c.load_state(s), f"{tos}: own state refused at frame {f}"
        c.av_enable = 3
        w, h, raw = c.frame if c.frame else (1, 1, b"")
        c.run(1100)
        w, h, raw = c.frame
        red = sum(1 for i in range(0, len(raw), 4) if raw[i + 2] > 200 and raw[i + 1] < 40 and raw[i] < 40)
        assert red > w * h * 0.3, f"{tos}: the program did not start under run-ahead ({red} red pixels)"
        results[tos] = refused
        c.lib.retro_unload_game()
    return "autostart under run-ahead identical to a plain run, frame by frame; states refused while the " \
           f"desktop read the INF: {results}"


def case_zip_program(module, work):
    """Un jeu GEMDOS zippé : l'arbre extrait une fois, le programme démarre sur C:."""
    c, media = core(module, work)
    assert c.load(media / "BARS_L.ZIP")
    assert "on C:" in c.messages[0] and "files on C:" in c.messages[0], c.messages
    c.run(900)
    assert_bars(c)
    return c.messages[0]


def case_zip_program_dates(module, work):
    """Dates d'un jeu GEMDOS zippé : celles de l'archive, pas du jour (GEMDOS les copie en RAM :
    deux joueurs n'avaient pas la même mémoire). Ce que le jeu date ensuite reste."""
    import zipfile
    c, media = core(module, work)
    program = next(p for p in sorted((media / "BARS_L").rglob("*")) if p.suffix.lower() in (".prg", ".tos"))
    dates = {"GAME.PRG": (1991, 7, 14, 12, 34, 56), "DATA/": (1990, 2, 3, 4, 5, 6),
             "DATA/LEVEL.DAT": (1992, 12, 31, 23, 59, 58), "SAVE/": (1989, 1, 2, 3, 4, 8),
             "GFX/PIC.PI1": (1993, 6, 1, 10, 0, 0)}
    with zipfile.ZipFile(media / "Dated.zip", "w", zipfile.ZIP_DEFLATED) as z:
        for name, when in dates.items():
            data = b"" if name.endswith("/") else program.read_bytes() if name.endswith("PRG") else b"NeoST"
            z.writestr(zipfile.ZipInfo(name, when), data)
    assert c.load(media / "Dated.zip"), c.messages
    root, = (work / "saves" / "neost" / "archives").glob("img-*/Dated")
    # Sans entrée dans l'archive, un dossier prend la date de son contenu le plus récent.
    want = {**dates, "GFX": dates["GFX/PIC.PI1"], ".": dates["GFX/PIC.PI1"]}
    def read(name):
        return tuple(time.localtime((root / name).stat().st_mtime)[:6])
    wrong = {n: (read(n), w) for n, w in want.items() if read(n) != w}
    assert not wrong, wrong
    c.run(60)
    c.lib.retro_unload_game()
    os.utime(root / "DATA/LEVEL.DAT", (10 ** 9, 10 ** 9))
    os.utime(root / "SAVE", (10 ** 9, 10 ** 9))
    assert c.load(media / "Dated.zip"), c.messages
    kept = [(root / n).stat().st_mtime for n in ("DATA/LEVEL.DAT", "SAVE")]
    assert kept == [10 ** 9] * 2, f"dates of an earlier session overwritten: {kept}"
    return f"{len(want)} dates from the archive, kept on reopening"


def case_zip_disks(module, work):
    """Un zip de deux disquettes : une liste, dans l'ordre des noms ; R3 passe à la suivante."""
    import zipfile
    c, media = core(module, work)
    with zipfile.ZipFile(media / "Two disks.zip", "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr("Extras/__MACOSX/Disk 1.st", b"metadata")
        z.write(media / "diskA.st", "Game (Disk 1 of 2).st")
        z.write(media / "PDATS295.msa", "Game (Disk 2 of 2).msa")
    assert c.load(media / "Two disks.zip")
    assert c.disk.get_num_images() == 2, c.disk.get_num_images()
    assert "2 disks in the archive" in c.messages[0], c.messages
    c.run(60)
    c.pad[0] = {"R3"}
    c.run(2)
    c.pad[0] = set()
    c.run(2)
    assert c.disk.get_image_index() == 1
    unpacked, = (work / "saves" / "neost" / "archives").glob("img-*/Two disks")
    assert (unpacked / "Game (Disk 1 of 2).st").exists(), list(unpacked.iterdir())
    return c.messages[0]


def case_gzip(module, work):
    """Une disquette .st.gz : décompressée une fois, montée en A:."""
    import gzip
    c, media = core(module, work)
    (media / "diskA.st.gz").write_bytes(gzip.compress((media / "diskA.st").read_bytes()))
    assert c.load(media / "diskA.st.gz")
    assert "A: diskA.st" in c.messages[0], c.messages
    c.run(300)
    return c.messages[0]


def case_sevenzip_disk(module, work):
    """Une disquette dans un .7z (bloc solide avec un README) : décompressée une fois par le
    SDK LZMA, montée en A:. bsdtar (libarchive) écrit l'archive : `tar` sous macOS et
    Windows, `libarchive-tools` sous Linux (la CI l'installe)."""
    import subprocess
    tool = shutil.which("bsdtar")
    if not tool and shutil.which("tar"):                   # macOS, Windows 10+ : tar EST bsdtar
        v = subprocess.run([shutil.which("tar"), "--version"], capture_output=True, text=True).stdout
        tool = shutil.which("tar") if "bsdtar" in v else None
    assert tool, "bsdtar not found (libarchive-tools): cannot write the .7z"
    c, media = core(module, work)
    pack = media / "pack"
    (pack / "VECTEST").mkdir(parents=True)
    shutil.copy(media / "diskA.st", pack / "VECTEST" / "VECTEST.ST")
    (pack / "VECTEST" / "README.TXT").write_text("free test disk\n")
    subprocess.run([tool, "--format", "7zip", "--options", "7zip:compression=lzma2", "-cf",
                    str(media / "Vectest.7z"), "-C", str(pack), "VECTEST"], check=True)
    assert c.load(media / "Vectest.7z")
    assert "1 disk in the archive" in c.messages[0], c.messages
    unpacked, = (work / "saves" / "neost" / "archives").glob("img-*/Vectest/VECTEST/VECTEST.ST")
    assert unpacked.read_bytes() == (media / "diskA.st").read_bytes()
    c.run(300)
    return c.messages[0]


def case_options_french(module, work):
    """RetroArch en français : options traduites (SET_CORE_OPTIONS_V2_INTL), anglais sinon."""
    c, _ = core(module, work, language=2)
    assert c.option_labels == ("local", "Machine (redémarrage)"), c.option_labels
    return f"french labels: {c.option_labels[1]}"


def case_fast_floppy_idle(module, work):
    """Lecteur vide (moteur jamais coupé, faute d'index) : pas d'accélération. Une touche
    tenue 4 trames donne UN caractère, comme sans accélération."""
    c, media = core(module, work)
    write_prg(media / "KEY.PRG", SUPER + [0x3F3C, 0x0001, 0x4E41, 0x548F, 0x31C0, 0x8240, 0x60F2])
    assert c.load(media / "KEY.PRG")
    c.run(900)
    c.key("a", True); c.run(4); c.key("a", False); c.run(20)
    # L'écho de Cconin s'écrit en haut à gauche, avant le titre « KEY.PRG » (x ≥ 120) :
    # un « q » fait une dizaine de points d'encre, une touche répétée en ferait dix fois plus.
    w, h, raw = c.frame
    ink = sum(1 for x in range(100) for y in range(1, 10)
              if raw[(y * w + x) * 4] < 40 and raw[(y * w + x) * 4 + 1] < 40)
    assert 0 < ink < 30, f"{ink} ink pixels in the echo line: the key repeated"
    return f"one echoed character ({ink} ink pixels), drive empty, motor on"


def case_fast_floppy_music(module, work):
    """Chargement accéléré : une lecture muette avance plusieurs trames de l'Atari par trame de
    l'hôte ; derrière un son du YM, une seule (une musique garderait son tempo). La cloche du
    TOS (enveloppe finie) ne ralentit rien, et le compte se rejoue après une reprise d'état."""
    ym = lambda reg, val: [0x11FC, reg, 0x8800, 0x11FC, val, 0x8802]          # move.b #n,$FF8800/02.w
    # Floprd(tampon $60000, lecteur A, piste 1, secteurs 1 à 9) sans fin.
    read = [0x3F3C, 9, 0x4267, 0x3F3C, 1, 0x3F3C, 1, 0x4267, 0x42A7, 0x2F3C, 6, 0,
            0x3F3C, 8, 0x4E4E, 0x4FEF, 0x0014, 0x60DC]
    setups = {
        "silent": ym(7, 0xFF) + ym(8, 0),
        "bell": ym(7, 0xFE) + ym(8, 0x10) + ym(13, 9),
        "tone": ym(7, 0xFE) + ym(8, 15),
        "buzzer": ym(7, 0xFE) + ym(8, 0x10) + ym(13, 10),
    }
    speeds = {}
    for name, setup in setups.items():
        c, media = core(module, work / name, {"neost_clock": "fixed"})
        prg = media / "TUNE.PRG"
        write_prg(prg, SUPER + [0x46FC, 0x2700] + setup + [0x46FC, 0x2300] + read)
        write_floppy(media / "Tune.st", {"TUNE.PRG": prg.read_bytes()})
        assert c.load(media / "Tune.st")
        c.run(1200)
        vbl = lambda: int.from_bytes(c.ram()[0x462:0x466], "big")
        blob, start = c.save_state(), vbl()
        c.run(100)
        speeds[name], after = (vbl() - start) / 100, c.ram()
        assert c.load_state(blob)
        c.run(100)
        assert c.ram() == after, f"{name}: the replay differs"
        c.close()
    assert speeds["silent"] > 3 and speeds["bell"] > 3, speeds
    assert 0.9 < speeds["tone"] < 1.1 and 0.9 < speeds["buzzer"] < 1.1, speeds
    return "Atari frames per host frame while reading: " + ", ".join(f"{k} {v:.1f}" for k, v in speeds.items())


def case_hard_disk(module, work):
    """Image de disque dur (.hd) : montée en ACSI 0, EmuTOS lit sa partition et lance
    C:\\AUTO\\RED.PRG au démarrage (fond rouge)."""
    c, media = core(module, work)
    prg = media / "RED.PRG"
    write_prg(prg, SUPER + [0x31FC, 0x0700, 0x8240] + LOOP)
    write_hard_disk(media / "Games.hd", {"AUTO/RED.PRG": prg.read_bytes(), "README.TXT": b"hd\r\n"})
    assert c.load(media / "Games.hd")
    assert "ACSI hard disk Games.hd" in c.messages[0], c.messages
    c.run(1500)
    w, h, raw = c.frame
    red = sum(1 for i in range(0, len(raw), 4) if raw[i + 2] > 200 and raw[i + 1] < 40 and raw[i] < 40)
    assert red > w * h * 0.3, f"{red} red pixels of {w * h}: C:\\AUTO not run"
    assert len(list((work / "saves" / "neost" / "harddisks").glob("by-image/Games.hd/img-*/img-*.hd"))) == 1
    return c.messages[0]


def hd_writer_prg(pattern):
    """C:\\AUTO : Rwabs écrit le secteur logique 1000 de C: (libre), fond vert, puis relit
    ce secteur en boucle dans un tampon en RAM (ce que le programme voit du disque)."""
    rw = lambda flag, disp: [0x3F3C, 0x0002, 0x3F3C, 1000, 0x3F3C, 0x0001, 0x487A, disp,
                             0x3F3C, flag, 0x3F3C, 0x0004, 0x4E4D, 0x4FEF, 0x000E]
    data_w, rbuf_w = 39, 39 + 256                       # indices de mots dans le texte
    words = (SUPER + rw(1, 2 * data_w - 24) + [0x31FC, 0x0070, 0x8240]
             + rw(0, 2 * rbuf_w - 60) + [0x60E0])          # bra.s vers la relecture (mot 23)
    assert len(words) == data_w
    words += [int.from_bytes(pattern[i:i + 2], "big") for i in range(0, 512, 2)] + [0] * 256
    return words


def case_hard_disk_state(module, work):
    """Disque dur dans l'état : les écritures vont au calque (la copie privée n'est pas
    écrite pendant la session), un état antérieur les défait, un état postérieur les porte
    chez un autre joueur (autre dossier : empreinte au nom), et la copie les reçoit à la
    fermeture du contenu."""
    import struct
    pattern = (b"NEOST-ACSI-OVERLAY" * 29)[:512]
    sector = (2 + 1000) * 512                             # secteur racine + réservé + logique 1000

    def disk_copy(w):
        copy, = (w / "saves" / "neost" / "harddisks").glob("by-image/Games.hd/img-*/img-*.hd")
        return copy.read_bytes()[sector:sector + 512]

    c, media = core(module, work, {"neost_fast_boot": "disabled"})
    prg = media / "HDW.PRG"
    write_prg(prg, hd_writer_prg(pattern))
    write_hard_disk(media / "Games.hd", {"AUTO/HDW.PRG": prg.read_bytes()})
    assert c.load(media / "Games.hd")
    c.run(100)
    before = c.save_state()
    c.run(1400)
    w, h, raw = c.frame
    green = sum(1 for i in range(0, len(raw), 4) if raw[i + 1] > 150 and raw[i + 2] < 60)
    assert green > w * h * 0.3, "C:\\AUTO\\HDW.PRG did not run"
    assert pattern in c.ram(), "the program did not read its sector back"
    assert disk_copy(work) == bytes(512), "the private copy was written during the session"
    after = c.save_state()
    assert c.load_state(before)
    c.close()
    assert disk_copy(work) == bytes(512), "a state taken before the write did not undo it"

    other = work / "player2"
    other.mkdir()
    c2, media2 = core(module, other)
    shutil.copy(media / "Games.hd", media2 / "Games.hd")
    assert c2.load(media2 / "Games.hd")
    c2.run(50)
    assert c2.load_state(after), "a player with its own copy refused the state"
    c2.run(30)
    assert pattern in c2.ram()
    c2.close()
    assert disk_copy(other) == pattern, "the writes did not reach the copy when the content closed"
    return f"state {len(after)} bytes; write undone by an earlier state, carried to another player"


def case_hard_disks_write_back(module, work):
    """Une cible sans copie privée ne change pas la persistance des autres cibles ACSI."""
    pattern = (b"NEOST-PRIVATE-TARGET" * 27)[:512]
    sector = (2 + 1000) * 512
    for fallback in ("Data.hd", "Boot.hd"):
        session = work / fallback
        session.mkdir()
        c, media = core(module, session)
        write_prg(media / "HDW.PRG", hd_writer_prg(pattern))
        boot = media / "Boot.hd"
        write_hard_disk(boot, {"AUTO/HDW.PRG": (media / "HDW.PRG").read_bytes()})
        write_hard_disk(media / "Data.hd", {"DATA.TXT": b"data"})
        (media / "disks.m3u").write_text("Boot.hd\nData.hd\n")
        copies = session / "saves" / "neost" / "harddisks" / "by-image"
        copies.mkdir(parents=True)
        (copies / fallback).touch()   # empêche de créer le répertoire de cette seule image
        assert c.load(media / "disks.m3u"), c.messages
        c.run(1500)
        assert pattern in c.ram(), "the guest did not read its write back"
        c.close()
        assert boot.read_bytes()[sector:sector + 512] == bytes(512), "original image changed"
        if fallback == "Data.hd":
            copy, = (copies / "Boot.hd").glob("img-*/img-*.hd")
            assert copy.read_bytes()[sector:sector + 512] == pattern, "write lost on the private copy"
    return "a target without a private copy keeps writes in memory without disabling persistence on another target"


def case_zip_hard_disk_state(module, work):
    """Un disque dur zippé garde une base commune quand sa copie reçoit les écritures."""
    import zipfile
    c, media = core(module, work)
    pattern = (b"NEOST-ZIPPED-HARD-DISK" * 25)[:512]
    write_prg(media / "HDW.PRG", hd_writer_prg(pattern))
    write_hard_disk(media / "Boot.hd", {"AUTO/HDW.PRG": (media / "HDW.PRG").read_bytes()})
    content = media / "Hard disk.zip"
    with zipfile.ZipFile(content, "w", zipfile.ZIP_DEFLATED) as z:
        z.write(media / "Boot.hd", "Boot.hd")
    assert c.load(content), c.messages
    before = c.save_state()
    assert before
    c.run(1500)
    assert pattern in c.ram()
    c.lib.retro_unload_game()
    saves = work / "saves" / "neost"
    extracted, = (saves / "archives").glob("img-*/*/Boot.hd")
    copy, = (saves / "harddisks").glob("by-image/Boot.hd/img-*/img-*.hd")
    assert extracted.read_bytes() == (media / "Boot.hd").read_bytes()
    assert pattern in copy.read_bytes()
    assert c.load(content)
    assert c.load_state(before), "earlier state refused after saving over the archive's disk"
    c.close()
    assert copy.read_bytes() == extracted.read_bytes()
    return "archive kept as the disk base; a state from before the write restored the private copy"


# C:\AUTO\DRV.PRG : Drvmap() (BIOS 10) rangé en $600, puis « DRV! » en $604. Le banc lit
# la RAM : C: (bit 2) et D: (bit 3) montés par EmuTOS depuis les disques durs.
DRVMAP_PRG = (SUPER + [0x3F3C, 0x000A, 0x4E4D, 0x548F,          # Drvmap()
                       0x21C0, 0x0600,                         # move.l d0,$600.w
                       0x21FC, 0x4452, 0x5621, 0x0604] + LOOP)  # move.l #'DRV!',$604.w


def drvmap(c):
    ram = c.ram()
    import struct
    return struct.unpack(">I", ram[0x600:0x604])[0] if ram[0x604:0x608] == b"DRV!" else None


def case_installed_hard_disks(module, work):
    """Deux images configurées, protection réelle du BIOS et copie privée persistante."""
    from libretro_frontend import Core
    system, saves, media = sandbox(work)
    disks = system / "neost" / "harddisks"
    disks.mkdir()
    pattern = (b"NEOST INSTALLED DISK" * 27)[:512]
    head = SUPER + [0x3F3C, 2, 0x3F3C, 1000, 0x3F3C, 1, 0x487A]
    tail = [0x3F3C, 1, 0x3F3C, 4, 0x4E4D, 0x4FEF, 14] + DRVMAP_PRG[len(SUPER):]
    words = head + [2 * (1 + len(tail))] + tail + list(struct.unpack(">256H", pattern))
    prg = media / "CHECK.PRG"
    write_prg(prg, words)
    boot = disks / "Work.ahd"
    other = disks / "Data.hd"
    write_hard_disk(boot, {"AUTO/CHECK.PRG": prg.read_bytes()})
    write_hard_disk(other, {"DATA.TXT": b"data"})
    (disks / "ignored.txt").touch()
    opts = {"neost_system_disk_1": boot.name, "neost_system_disk_2": other.name,
            "neost_system_disk_access": "protected", "neost_clock": "fixed"}
    c = Core(module, system, saves, opts)
    assert c.option_defs["neost_system_disk_1"] == ["none", other.name, boot.name]
    source = boot.read_bytes()
    far = (2 + 1000) * 512
    for mode in ("protected", "auto"):
        c.set_option("neost_system_disk_access", mode)
        assert c.load(media / "diskA.st"), c.messages
        assert "Work.ahd" in c.messages[-1] and "Data.hd (ID 1)" in c.messages[-1], c.messages
        c.run(1500)
        mounted = drvmap(c)
        assert mounted is not None and mounted & 0xC == 0xC, c.messages
        state = c.save_state()
        assert state and c.load_state(state)
        c.lib.retro_unload_game()
        copy, = (saves / "neost" / "harddisks" / "by-image" / boot.name).glob("img-*/img-*.ahd")
        assert copy.read_bytes()[far:far + 512] == (pattern if mode == "auto" else source[far:far + 512]), mode
        assert boot.read_bytes() == source
    c.set_option("neost_system_disk_2", boot.name)
    assert not c.load(media / "diskA.st") and "selected twice" in c.messages[-1], c.messages
    override = media / "Override.hd"
    write_prg(prg, DRVMAP_PRG)
    write_hard_disk(override, {"AUTO/CHECK.PRG": prg.read_bytes()})
    assert c.load(override), c.messages
    c.run(1500)
    assert drvmap(c) & 0xC == 4, "content hard disk should take precedence over both installed disks"
    c.close()
    return "two configured disks coexist with floppies; protected writes leave the copy intact, writable copies persist, and content overrides them"


def case_installed_gemdos(module, work):
    """Un dossier installé est protégé par défaut, inscriptible sur option."""
    from libretro_frontend import Core
    system, saves, media = sandbox(work)
    folder = system / "neost" / "harddisks" / "Workspace"
    folder.mkdir(parents=True)
    tail = [0x4267, 0x2F08, 0x3F3C, 0x003C, 0x4E41, 0x508F, 0x21C0, 0x0608,
            0x21FC, 0x4346, 0x494C, 0x0604] + LOOP
    name = b"C:\\WITNESS.TXT\0\0"
    words = SUPER + [0x41FA, 2 * (1 + len(tail))] + tail + list(struct.unpack(">8H", name))
    write_prg(folder / "MAKE.PRG", words)
    content = media / "work.m3u8"
    content.write_text("#BOOTA:0\n#AUTO:C:\\MAKE.PRG\ndiskA.st\n")
    c = Core(module, system, saves, {"neost_system_disk_1": folder.name})
    assert folder.name in c.option_defs["neost_system_disk_1"]
    for mode in ("auto", "writable"):
        c.set_option("neost_system_disk_access", mode)
        assert c.load(content) and "GEMDOS: Workspace" in c.messages[-1], c.messages
        c.run(1500)
        ram = c.ram()
        assert ram[0x604:0x608] == b"CFIL", c.messages
        status, = struct.unpack(">i", ram[0x608:0x60C])
        assert (status == -13) if mode == "auto" else (status >= 0), (mode, status)
        c.lib.retro_unload_game()
        assert (folder / "WITNESS.TXT").exists() == (mode == "writable")
    c.close()
    return "installed GEMDOS folder rejects Fcreate by default and writes through after explicit opt-in"


def emutos512_core(module, work, machine, options=None):
    """Cœur avec EmuTOS 512 Kio (TT ou Falcon) ; None si la ROM n'est pas déposée."""
    from libretro_frontend import Core
    if not (ROOT / "roms" / "etos512us.img").is_file():
        return None, None
    system, saves, media = sandbox(work)
    shutil.copy(ROOT / "roms" / "etos512us.img", system / "neost" / "etos512us.img")   # avant l'inventaire
    opts = {"neost_machine": machine, "neost_ram": "4m", "neost_tos": "etos512us.img"}
    opts.update(options or {})
    return Core(module, system, str(saves), opts, 3, 0), media


def swap_pairs(data):
    out = bytearray(data)
    out[0::2], out[1::2] = data[1::2], data[0::2]
    return bytes(out)


def case_tt_ram_option(module, work):
    """TT : neost_tt_ram propose les tailles du headless jusqu'à 1 024 Mio (cartes de tiers) ;
    64 Mio posés, EmuTOS 512 Kio voit la TT-RAM ($5A4 = fin de la TT-RAM, $5A8 = $1357BD13)."""
    c, media = emutos512_core(module, work, "tt", {"neost_tt_ram": "64m"})
    if c is None:
        return "skipped: roms/etos512us.img absent"
    assert c.load(None), c.messages
    values = c.option_defs.get("neost_tt_ram", [])
    assert values[-2:] == ["512m", "1024m"], values
    c.run(600)
    ram = c.ram()
    ramtop, valid = int.from_bytes(ram[0x5A4:0x5A8], "big"), int.from_bytes(ram[0x5A8:0x5AC], "big")
    assert (ramtop, valid) == (0x01000000 + (64 << 20), 0x1357BD13), f"ramtop ${ramtop:08X} ramvalid ${valid:08X}"
    c.close()
    return f"options up to {values[-1]}; 64m: ramtop ${ramtop:08X}, ramvalid ${valid:08X}"


def case_scsi_targets(module, work):
    """TT : une liste .m3u de deux disques SCSI monte les cibles 0 et 1 (copie privée
    chacune) ; EmuTOS en fait C: et D:. L'état se reprend avec les deux calques."""
    c, media = emutos512_core(module, work, "tt")
    if c is None:
        return "skipped: roms/etos512us.img absent"
    prg = media / "DRV.PRG"
    write_prg(prg, DRVMAP_PRG)
    write_hard_disk(media / "Boot.scsi", {"AUTO/DRV.PRG": prg.read_bytes()})
    write_hard_disk(media / "Data.scsi", {"DATA.TXT": b"data\r\n"})
    (media / "tt.m3u").write_text("Boot.scsi\nData.scsi\n")
    assert c.load(media / "tt.m3u"), c.messages
    msg = c.messages[0]
    assert "TT030" in msg and "SCSI hard disk Boot.scsi" in msg and "Data.scsi (ID 1)" in msg, msg
    c.run(1500)
    drives = drvmap(c)
    assert drives is not None, "C:\\AUTO\\DRV.PRG did not run"
    assert drives & 0b1100 == 0b1100, f"Drvmap ${drives:X}: C: and D: expected"
    copies = sorted(p.parent.parent.name for p in
                    (work / "saves" / "neost" / "harddisks").glob("by-image/*/img-*/img-*.scsi"))
    assert copies == ["Boot.scsi", "Data.scsi"], copies
    blob = c.save_state()
    assert blob and c.load_state(blob), "state with two SCSI targets refused"
    c.close()
    return f"{msg} | Drvmap ${drives:X}, two private copies, state replayed"


def case_falcon_ide(module, work):
    """Falcon : `.ide` va au port IDE. Une liste .m3u monte le maître (ordre du disque, vu
    « croisé » d'un PC) et l'esclave (format du 68030, reconnu) ; EmuTOS lance C:\\AUTO du
    maître. Écritures dans le calque porté par l'état ; la copie privée les reçoit à la
    fermeture, dans l'ordre du disque. Sortie écoutée « haut-parleur interne » choisie au
    passage (option neost_falcon_output)."""
    c, media = emutos512_core(module, work, "falcon", {"neost_falcon_output": "speaker"})
    if c is None:
        return "skipped: roms/etos512us.img absent"
    pattern = (b"NEOST-IDE-OVERLAY" * 31)[:512]
    sector = (2 + 1000) * 512
    prg = media / "HDW.PRG"
    write_prg(prg, hd_writer_prg(pattern))
    master = media / "Master.ide"
    write_hard_disk(master, {"AUTO/HDW.PRG": prg.read_bytes()})
    master.write_bytes(swap_pairs(master.read_bytes()))   # ordre du disque : vu « croisé » d'un PC
    write_hard_disk(media / "Slave.ide", {"DATA.TXT": b"data\r\n"})
    (media / "falcon.m3u").write_text("Master.ide\nSlave.ide\n")
    assert c.load(media / "falcon.m3u"), c.messages
    msg = c.messages[0]
    assert "Falcon030" in msg and "IDE master Master.ide" in msg and "IDE slave Slave.ide" in msg, msg

    def copy_of(name):
        f, = (work / "saves" / "neost" / "harddisks").glob(f"by-image/{name}/img-*/img-*.ide")
        return f

    c.run(1800)
    assert pattern in c.ram(), "C:\\AUTO\\HDW.PRG did not write and read back its sector"
    assert copy_of("Master.ide").read_bytes()[sector:sector + 512] == bytes(512), \
        "the private copy was written during the session"
    blob = c.save_state()
    assert blob and c.load_state(blob), "state with two IDE units refused"
    c.close()
    assert copy_of("Master.ide").read_bytes()[sector:sector + 512] == swap_pairs(pattern), \
        "the writes did not reach the copy when the content closed"
    return f"{msg} | sector written through the overlay, copy updated on close"


def case_falcon_ide_order(module, work):
    """Option neost_ide_order : une image `.ide` au format du 68030 est reconnue d'office
    (« 68030 byte order » dans l'annonce du montage) ; « Drive (ATA) » imposé la lit dans
    l'ordre du disque. EmuTOS reconnaît le câble croisé et monte C: dans les deux cas : le
    programme de C:\\AUTO écrit et relit son secteur."""
    pattern = (b"NEOST-IDE-ORDER!" * 32)[:512]
    seen = {}
    for order in ("auto", "ata"):
        w = work / order
        w.mkdir()
        c, media = emutos512_core(module, w, "falcon", {"neost_ide_order": order})
        if c is None:
            return "skipped: roms/etos512us.img absent"
        prg = media / "HDW.PRG"
        write_prg(prg, hd_writer_prg(pattern))
        write_hard_disk(media / "Cpu.ide", {"AUTO/HDW.PRG": prg.read_bytes()})   # format du 68030
        assert c.load(media / "Cpu.ide"), c.messages
        msg = c.messages[0]
        assert "IDE master Cpu.ide" in msg, msg
        c.run(1800)
        assert pattern in c.ram(), f"{order}: C:\\AUTO\\HDW.PRG did not write and read back its sector"
        c.close()
        seen[order] = "68030 byte order" in msg
    assert seen == {"auto": True, "ata": False}, f"68030 order announced: {seen}"
    return "auto: 68030 order recognised; ata: drive order forced; C:\\AUTO ran in both"


def case_cdrom_iso(module, work):
    """CD seul, avec deux disques SCSI sur TT, ou sur ATAPI derrière un IDE Falcon."""
    from run_cdrom import iso_image, WITNESS
    iso, _ = iso_image(WITNESS + bytes(2000))
    seen = []
    for name, machine in (("alone", "auto"), ("tt", "auto"), ("falcon", "auto"), ("st", "st")):
        w = work / name
        w.mkdir()
        if machine == "st":
            c, media = core(module, w, {"neost_machine": "st"})
        else:
            c, media = emutos512_core(module, w, machine, {"neost_cd_drive": "ide"} if name == "falcon" else None)
        if c is None:
            return "skipped: roms/etos512us.img absent"
        (media / "Disc.iso").write_bytes(iso)
        content = media / "Disc.iso"
        if name in ("tt", "falcon"):
            prg = media / "CHECK.PRG"
            write_prg(prg, DRVMAP_PRG)
            hd = "Boot.scsi" if name == "tt" else "Boot.ide"
            write_hard_disk(media / hd, {"AUTO/CHECK.PRG": prg.read_bytes()})
            content = media / "Hard disk and CD.m3u"
            if name == "tt":
                write_hard_disk(media / "Data.scsi", {"DATA.TXT": b"data\r\n"})
                content.write_text(f"{hd}\nData.scsi\nDisc.iso\n")
            else:
                content.write_text(f"{hd}\nDisc.iso\n")
        if name == "st":
            assert not c.load(content), "an Atari ST accepted a CD-ROM image"
            assert any("TT030 or Falcon030" in m for m in c.messages), c.messages
            c.close()
            seen.append("ST refused")
            continue
        assert c.load(content), c.messages
        msg = c.messages[0]
        want = "TT030" if name == "tt" else "Falcon030"
        cd_port = "IDE slave, ATAPI" if name == "falcon" else "SCSI ID 6"
        assert want in msg and f"CD-ROM Disc.iso ({cd_port})" in msg, msg
        if name == "tt":
            assert "SCSI hard disk Boot.scsi" in msg and "SCSI hard disk Data.scsi (ID 1)" in msg, msg
        if name in ("tt", "falcon"):
            c.run(1500)
            mask = drvmap(c)
            assert mask is not None and mask & 0xC == (0xC if name == "tt" else 4), (name, mask)
        else:
            c.run(300)
        blob = c.save_state()
        assert blob and c.load_state(blob), "state with a CD-ROM drive refused"
        c.close()
        seen.append(msg)
    return " | ".join(seen)


def case_cdrom_disc_control(module, work):
    """Disques compacts dans Disc Control : une liste .m3u de deux disques (`.cue` mixte, puis
    `.iso`) charge le Falcon030 avec le premier dans le lecteur SCSI ID 6 ; les deux sont des
    entrées « CD-ROM: » de Disc Control. Ouvrir, choisir le second, refermer le change ; un état
    pris avec le premier se reprend (le core remet le disque de l'état). Option neost_cd_drive
    « ide » : le lecteur est en ATAPI sur l'IDE maître."""
    import ctypes as C
    from run_cdrom import iso_image, audio_track, WITNESS
    iso, _ = iso_image(WITNESS + bytes(2000))
    seen = []
    for name, opts in (("scsi", {}), ("ide", {"neost_cd_drive": "ide"})):
        w = work / name
        w.mkdir()
        c, media = emutos512_core(module, w, "auto", opts)
        if c is None:
            return "skipped: roms/etos512us.img absent"
        (media / "data.iso").write_bytes(iso)
        (media / "audio.bin").write_bytes(audio_track())
        (media / "Disc1.cue").write_text('FILE "data.iso" BINARY\n  TRACK 01 MODE1/2048\n    INDEX 01 00:00:00\n'
                                         'FILE "audio.bin" BINARY\n  TRACK 02 AUDIO\n    INDEX 01 00:00:00\n')
        (media / "Disc2.iso").write_bytes(iso)
        (media / "game.m3u").write_text("Disc1.cue\n  Disc2.iso | Data Disc\n")
        assert c.load(media / "game.m3u"), c.messages
        msg = c.messages[0]
        where = "(IDE master, ATAPI)" if name == "ide" else "(SCSI ID 6)"
        assert "Falcon030" in msg and f"CD-ROM Disc1.cue {where}" in msg, msg
        d = c.disk
        assert d.get_num_images() == 2 and d.get_image_index() == 0 and not d.get_eject_state(), \
            f"{d.get_num_images()} images, index {d.get_image_index()}, ejected {d.get_eject_state()}"
        out = C.create_string_buffer(64)
        assert d.get_image_label(1, out, 64) and out.value == b"CD-ROM: Data Disc", out.value
        c.run(200)
        first = c.save_state()
        assert d.set_eject_state(True)
        empty = c.save_state()
        assert empty and empty != first
        assert d.set_image_index(1) and d.set_eject_state(False), "disc change refused"
        c.run(20)
        assert c.load_state(empty), "state with empty CD drive refused after insertion"
        assert d.get_eject_state() and d.get_image_index() == 0
        assert c.load_state(first), "state taken with the first disc refused after the change"
        assert d.get_image_index() == 0, f"index {d.get_image_index()} after the reload"
        press(c, 0, {"L3"}, hold=40)
        press(c, 0, {"X"})
        press(c, 0, {"Y"})   # B n'accepte aucun CD de la liste.
        press(c, 0, {"DOWN"})
        assert d.get_image_index() == d.get_num_images() and d.get_eject_state()
        press(c, 0, {"Y"})
        press(c, 0, {"A"})
        press(c, 0, {"DOWN"})
        press(c, 0, {"A"})
        assert d.get_image_index() == 1 and not d.get_eject_state(), "media menu did not change the CD"
        c.close()
        seen.append(f"{name}: {msg}")
    return " | ".join(seen) + " | disc changed, earlier state reloaded with its disc"


def case_falcon_cd_audio_in(module, work):
    """Une piste CD lue par le 68030, d'abord via Audio In, puis via le micro."""
    import zipfile
    from run_cdrom import (BASE, WITNESS, audio_body, audio_commands, audio_track,
                           iso_image, judge_audio, scsi_cart)
    c, media = emutos512_core(module, work, "auto", {"neost_cd_audio": "audioin"})
    if c is None:
        return "skipped: roms/etos512us.img absent"
    assert "audioin" in c.option_defs["neost_cd_audio"]
    iso, _ = iso_image(WITNESS + bytes(2000))
    blocks = len(iso) // 2048
    cmds = audio_commands(blocks)

    def psg_adc(a):
        a.byte(0x8938, 3)
        a.byte(0x8921, 3)

    code = scsi_cart(cmds, 6, True, audio_body(cmds), psg_adc)[4:]
    write_prg(media / "PLAY.PRG", SUPER + list(struct.unpack(f">{len(code) // 2}H", code)))
    write_floppy(media / "Boot.st", {"PLAY.PRG": (media / "PLAY.PRG").read_bytes()})
    cue = ('FILE "data.iso" BINARY\n  TRACK 01 MODE1/2048\n    INDEX 01 00:00:00\n'
           'FILE "audio.bin" BINARY\n  TRACK 02 AUDIO\n    INDEX 01 00:00:00\n')
    content = media / "Audio test (STE).zip"
    with zipfile.ZipFile(content, "w", zipfile.ZIP_DEFLATED) as z:
        z.write(media / "Boot.st", "Boot.st")
        z.writestr("CD/data.iso", iso)
        z.writestr("CD/audio.bin", audio_track(in_phase=True))
        z.writestr("CD/Album.cue", cue)
        z.writestr("CD/Play.m3u", "../Boot.st\nAlbum.cue | Test album\n")
    assert c.load(content), c.messages
    assert "Falcon030" in c.messages[0] and "Album.cue" in c.messages[0], c.messages
    assert c.disk.get_num_images() == 2
    c.measure_audio = True
    for _ in range(120):
        c.audio_energy = 0
        c.run(15)
        if c.audio_energy > 5_000_000:
            break
    assert c.audio_energy > 5_000_000, "no CD signal through Audio In at content load"
    loud = c.audio_energy
    c.set_option("neost_cd_audio", "mic")
    c.audio_energy = 0
    c.run(15)
    assert c.audio_energy < loud / 10, "microphone signal leaked into the PSG input"
    c.run(160)
    errors = judge_audio(c.ram()[BASE:], iso, blocks, False)
    assert not errors, errors
    return "zipped mixed-mode CD played through Falcon Audio In; switching to microphone silenced the PSG input"


def case_touch_pointer(module, work):
    """Option « Touch moves the GEM pointer » : un double tap sur l'icône du lecteur A du
    bureau EmuTOS ouvre sa fenêtre (zone blanche unie au milieu de l'écran)."""
    c, media = core(module, work, {"neost_pointer": "enabled"})
    disk = media / "Desktop.st"
    write_floppy(disk, {"TEST.TXT": b"NeoST\r\n"})
    assert c.load(disk)
    c.run(700)
    def white():
        w, h, raw = c.frame
        return sum(1 for y in range(60, 180) for x in range(60, 300)
                   if raw[(y * w + x) * 4] > 200 and raw[(y * w + x) * 4 + 1] > 200 and raw[(y * w + x) * 4 + 2] > 200)
    before = white()
    icon = (36 / 320, 30 / 200)          # icône « DISQUE A » d'EmuTOS FR, basse résolution
    c.touch(*icon, hold=2, after=2)
    c.touch(*icon, hold=2, after=120)
    after = white()
    assert after > before + 8000, f"white pixels {before} -> {after}: the window did not open"
    return f"double tap on drive A: {before} -> {after} white pixels (window open)"


def case_state_touch_replay(module, work):
    """Un toucher avant une reprise d'état ne change pas la trame rejouée : le pointeur
    (appui, file d'actions) est dans l'état, et c'est lui qui décide des trames
    accélérées. Options par défaut (démarrage et disquette accélérés), au démarrage puis
    au bureau GEM."""
    c, media = core(module, work, {"neost_pointer": "enabled"})
    assert c.load(media / "diskA.st")
    seen = []
    for warmup in (1, 400):
        c.run(warmup)
        start = c.save_state()

        def replay():
            c.pointer = None
            c.run(6)
            return c.save_state()

        direct = replay()
        for tap in ((0, 0), (-20000, -20000)):
            assert c.load_state(start)
            c.pointer = tap
            c.run(3)                       # trame prédite : le doigt est posé
            assert c.load_state(start)
            again = replay()
            assert again == direct, f"after {warmup} runs, touch {tap}: {state_diff(direct, again)}"
        seen.append(warmup)
    return f"touch then rollback replays the same frames at runs {seen}"


def case_state_touch_framing(module, work):
    """Un toucher vise le même point dans la session et chez qui reprend l'état sans avoir
    montré la même image : invité du netplay (aucune trame jouée, ou des trames cachées) et
    trame rejouée après un autre cadre. Avant le 2026-12-31, le toucher se convertissait avec
    le cadre de la dernière trame montrée, absent de l'état."""
    c, media = core(module, work, {"neost_pointer": "enabled"})
    disk = media / "Desktop.st"            # rien à lancer : la machine reste au bureau GEM
    write_floppy(disk, {"TEST.TXT": b"NeoST\r\n"})
    assert c.load(disk)
    c.run(700)
    start = c.save_state()

    def touched(point=(-20000, -20000)):
        c.pointer = point
        c.run(3)
        c.pointer = None
        c.run(3)
        return c.save_state()

    direct = touched()
    assert c.load_state(start)
    assert touched(None) != direct, "the touch did nothing: not on the GEM desktop"
    for name, frames, shown in (("no frame", 0, 3), ("hidden frames", 5, 2), ("boot frames", 5, 3)):
        c.lib.retro_unload_game()
        assert c.load(disk)
        c.av_enable = shown
        c.run(frames)
        c.av_enable = 3
        assert c.load_state(start), f"{name}: state refused"
        again = touched()
        assert again == direct, f"{name} before the state: {state_diff(direct, again)}"
    return "touch after a state: same frames whatever the session had shown"


def case_state_line_a_lookup(module, work):
    """Le tableau Line-A du bureau se cherche dans la RAM à chaque appel : une copie du
    tableau apparue pendant un toucher rend la réponse ambiguë (pointeur ignoré) dans la
    session comme après une reprise d'état. Un cache de la base (avant le 2026-12-03)
    gardait l'ancienne réponse dans la session et pas après la reprise."""
    import ctypes
    c, media = core(module, work, {"neost_pointer": "enabled"})
    assert c.load(media / "diskA.st")
    c.run(700)
    ram = c.ram()
    marker = bytes.fromhex("013f 00c7")
    pos = ram.find(marker)
    while pos >= 0 and ram[pos + 692:pos + 696] != bytes.fromhex("0004 00a0"):
        pos = ram.find(marker, pos + 1)
    assert pos >= 0, "GEM desktop not initialized"
    c.pointer = (-20000, -20000)
    c.run(4)                               # le toucher a la main : base trouvée
    table = c.ram()[pos:pos + 700]
    copy = 0x80000                         # TPA libre au bureau (1 Mo)
    ctypes.memmove(c.lib.retro_get_memory_data(2) + copy, table, len(table))
    start = c.save_state()
    c.pointer = (20000, 20000)
    c.run(4)
    direct = c.save_state()
    assert c.load_state(start)
    c.run(4)
    again = c.save_state()
    assert again == direct, f"duplicate Line-A table: {state_diff(direct, again)}"
    return "duplicate Line-A table: same answer in the session and after a load"


def case_host_input(module, work):
    """Les entrées locales se coupent sans désactiver la manette ni le clavier relu."""
    c, media = core(module, work, {"neost_clock": "fixed", "neost_fast_boot": "disabled"})
    disk = media / "diskA.st"
    assert c.load(disk)
    c.run(4)
    initial = c.save_state()
    assert initial

    def replay(enabled, mouse, stick):
        assert c.load_state(initial)
        c.set_option("neost_host_mouse", "enabled" if enabled else "disabled")
        c.mouse = mouse
        c.right_stick = [stick, 0]
        c.run(3)
        return c.save_state()

    idle = replay(False, [0, 0, False, False], 0)
    event = [9, -5, True, False]
    assert replay(False, event, 0) == idle
    assert replay(True, event, 0) != idle
    assert replay(False, event, 20000) != idle

    c.mouse = [0, 0, False, False]
    c.right_stick = [0, 0]
    c.set_option("neost_host_keyboard", "disabled")
    assert c.load_state(initial)
    c.run()
    c.key("SPACE", True)
    c.run(2)
    assert c.save_state() == idle

    from libretro_frontend import RETROK
    c.set_port(2, 3)                          # RETRO_DEVICE_KEYBOARD
    assert c.load_state(initial)
    c.keys.add(RETROK["SPACE"])
    c.run(3)
    assert c.save_state() != idle
    c.close()
    return "local keyboard and mouse filtered, gamepad mouse and polled keyboard active"


def case_mouse_source_tuning(module, work):
    """Mesure le mouvement reçu par GEM sur les deux manettes et la souris hôte."""
    opts = {"neost_clock": "fixed", "neost_fast_boot": "disabled", "neost_fast_floppy": "disabled",
            "neost_deadzone": "50", "neost_mouse_accel": "1", "neost_mouse_speed": "150",
            "neost_p1_l2": "mouse_slow", "neost_p1_r2": "mouse_fast", "neost_p2_l2": "mouse_slow"}
    c, _ = core(module, work, opts)
    mouse_device = next(dev for label, dev in c.controller_types[1] if label.startswith("Atari mouse"))
    c.set_port(1, mouse_device)
    assert c.load(None)
    c.run(1200)
    ram = c.ram()
    marker = bytes.fromhex("013f 00c7")
    pos = ram.find(marker)
    while pos >= 0 and ram[pos + 692:pos + 696] != bytes.fromhex("0004 00a0"):
        pos = ram.find(marker, pos + 1)
    assert pos >= 0, "missing GEM Line-A table"
    x_addr = pos + 90    # GCURX = VPLANES - 602, DEV_TAB = VPLANES - 692

    def cursor(offset=0):
        return int.from_bytes(c.ram()[x_addr + offset:x_addr + offset + 2], "big")

    start = c.save_state()
    assert start
    initial_x = cursor()

    def move(host=0, stick=0, pad1=(), pad2=()):
        assert c.load_state(start)
        c.mouse = [host, 0, False, False]
        c.right_stick = [stick, 0]
        c.pad[0], c.pad[1] = set(pad1), set(pad2)
        c.run(4)
        return cursor() - initial_x

    assert move(host=4, stick=-32768) == -24, "linked speeds changed an existing configuration"
    c.set_option("neost_mouse_host_speed", "200")
    c.set_option("neost_mouse_pad_speed", "100")
    assert move(host=4, stick=-32768) == 0
    assert move(host=4, stick=-32768, pad1=("L2",)) == 16
    assert move(host=4, stick=-32768, pad1=("R2",)) == -32
    assert move(host=4, stick=-32768, pad1=("L2", "R2")) == 0
    assert move(host=4, stick=-32768, pad1=("L2",), pad2=("LEFT",)) == 0
    assert move(host=4, stick=-32768, pad1=("L2",), pad2=("LEFT", "L2")) == 8
    assert move(stick=8192) == 0, "linked dead zone did not follow the joystick setting"
    c.set_option("neost_mouse_deadzone", "0")
    assert move(stick=8192) == 8
    c.set_option("neost_mouse_stick_shape", "radial")
    assert move(stick=-32768) == -32
    assert c.load_state(start)
    initial_y = cursor(2)
    c.right_stick = [-32768, -32768]
    c.run(4)
    assert (cursor() - initial_x, cursor(2) - initial_y) == (-22, -22)

    c.set_option("neost_mouse_pad_speed", "125")
    assert c.load_state(start)
    c.mouse = [0, 0, False, False]
    c.right_stick = [8192, 0]
    c.pad[0], c.pad[1] = {"L2"}, set()
    c.run()
    fractional = c.save_state()
    c.run(7)
    expected = c.save_state()
    assert c.load_state(fractional)
    c.av_enable = 0
    c.run(7)
    assert c.save_state() == expected, "fractional motion did not replay"
    c.av_enable = 3
    c.set_option("neost_p1_dpad", "mouse")
    c.set_option("neost_p1_left_stick", "mouse")
    c.set_option("neost_p1_right_stick", "none")
    c.set_option("neost_p2_right_stick", "mouse")
    c.set_option("neost_mouse_pad_speed", "100")
    assert move(stick=-32768, pad1=("RIGHT",)) == 16, "only the D-pad should move the mouse"
    c.left_stick[0] = [-32768, 0]
    c.right_sticks[1] = [8192, 0]
    assert move(stick=-32768, pad1=("RIGHT",)) == -8, "three assigned sources did not combine"
    c.close()
    return "independent mouse gains and dead zone, per-pad precision, fast movement and exact fractional replay"


def case_touch_mouse_handoff(module, work):
    """La souris relative reste disponible avant GEM et reprend le bouton au changement d'option."""
    # Démarrage accéléré coupé pour la fenêtre, pas pour le déterminisme : EmuTOS pose son
    # tableau Line-A dès la 3ᵉ trame émulée, avant que l'IKBD prenne la souris ; à huit
    # trames par retro_run, aucun retour à l'hôte ne tombe « avant GEM ». Les reprises
    # d'état avec un toucher, démarrage accéléré compris, sont dans libretro_fuzz.py.
    c, _ = core(module, work, {"neost_pointer": "enabled", "neost_fast_boot": "disabled"})
    assert c.load(None)
    c.run(2)
    initial = c.save_state()
    assert initial

    def early_frame(dx, pointer):
        c.lib.retro_unload_game()
        assert c.load(None)
        c.mouse[0], c.pointer = 0, None
        c.run(2)  # même géométrie publiée et même phase de sortie sonore à chaque essai
        assert c.load_state(initial)
        c.mouse[0], c.pointer = dx, pointer
        c.run(1)
        return c.save_state()

    idle = early_frame(0, None)
    moved = early_frame(7, None)
    assert moved and moved != idle, "relative motion was not visible in the machine state"
    assert early_frame(7, (0, 0)) == moved, "touch swallowed relative motion before GEM"
    c.mouse[0], c.pointer = 0, None
    c.run(700)

    # Tableau Line-A du bureau EmuTOS 320 × 200 : maxima X/Y, 4 plans, 160 octets par ligne.
    ram = c.ram()
    marker = bytes.fromhex("013f 00c7")
    pos = ram.find(marker)
    while pos >= 0 and ram[pos + 692:pos + 696] != bytes.fromhex("0004 00a0"):
        pos = ram.find(marker, pos + 1)
    assert pos >= 0, "GEM desktop not initialized"
    buttons = pos + 692 - 596

    def left_down():
        return bool(c.ram()[buttons + 1] & 1)

    c.pointer = (0, 0)
    c.run(10)
    assert left_down(), "touch did not press the GEM button"
    c.set_option("neost_pointer", "disabled")
    c.pointer = None
    c.run(10)
    assert not left_down(), "disabling touch left the GEM button pressed"

    c.mouse[2] = True
    c.run(5)
    assert left_down()
    c.set_option("neost_pointer", "enabled")
    c.pointer = (0, 0)
    c.run(5)
    c.pointer = None
    for _ in range(10):
        c.run(1)
        assert left_down(), "releasing touch lost a held physical button"
    c.mouse[2] = False
    c.run(5)
    assert not left_down()
    return "relative motion before GEM, touch disabled mid-press, physical press restored after touch"


def case_drive_sound(module, work):
    """Bruits du lecteur : un boot sur disquette (EmuTOS muet) porte nettement plus de son
    avec eux que sans ; les trames cachées de l'anticipation ne sonnent pas."""
    energies = {}
    for opt in ("enabled", "disabled"):
        c, media = core(module, work / opt, {"neost_drive_sound": opt, "neost_fast_floppy": "disabled"})
        shutil.copytree(ROOT / "roms" / "drivesound" / "epson_smd480l", work / opt / "system" / "neost" / "drivesound")
        assert c.load(media / "diskA.st")
        c.measure_audio = True
        c.run(400)
        energies[opt] = c.audio_energy / max(1, c.audio_frames)
    assert energies["enabled"] > 4 * max(energies["disabled"], 1.0), energies
    return f"mean |sample| with drive sounds {energies['enabled']:.0f}, without {energies['disabled']:.0f}"


def case_drive_sound_fast_floppy(module, work):
    """Chargement accéléré : le lecteur s'entend à la cadence d'un vrai, un tic d'index et un clic
    de tête par tour (5 tours par seconde à 300 tr/min), pas celle des huit trames de l'Atari tassées dans une."""
    import wave
    from array import array
    # Floprd(tampon $60000, lecteur A, piste 1, secteurs 1 à 9) sans fin, son coupé.
    read = [0x3F3C, 9, 0x4267, 0x3F3C, 1, 0x3F3C, 1, 0x4267, 0x42A7, 0x2F3C, 6, 0,
            0x3F3C, 8, 0x4E4E, 0x4FEF, 0x0014, 0x60DC]
    mute = [0x11FC, 7, 0x8800, 0x11FC, 0xFF, 0x8802, 0x11FC, 8, 0x8800, 0x11FC, 0, 0x8802]
    ticks, speeds = {}, {}
    for opt in ("enabled", "disabled"):
        c, media = core(module, work / opt, {"neost_fast_floppy": opt, "neost_clock": "fixed"})
        # Le seul bruit posé : 10 ms, pour compter les départs.
        sounds = work / opt / "system" / "neost" / "drivesound"
        sounds.mkdir(parents=True)
        with wave.open(str(sounds / "drive_click.wav"), "wb") as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(48000)
            w.writeframes(array("h", [30000] * 480).tobytes())
        prg = media / "TUNE.PRG"
        write_prg(prg, SUPER + [0x46FC, 0x2700] + mute + [0x46FC, 0x2300] + read)
        write_floppy(media / "Tune.st", {"TUNE.PRG": prg.read_bytes()})
        assert c.load(media / "Tune.st")
        c.run(1200)
        vbl = lambda: int.from_bytes(c.ram()[0x462:0x466], "big")
        start, frames, c.audio_record = vbl(), c.audio_frames, bytearray()
        c.run(400)
        speeds[opt] = (vbl() - start) / 400
        pcm = array("h"); pcm.frombytes(bytes(c.audio_record))
        left, rate = pcm[::2], (c.audio_frames - frames) / 8
        count, quiet = 0, 0
        for v in left:
            if abs(v) > 1500:
                count += quiet > rate / 200
                quiet = 0
            else:
                quiet += 1
        ticks[opt] = count / 8
        c.close()
    assert speeds["enabled"] > 3 and 0.9 < speeds["disabled"] < 1.1, speeds
    # À vitesse exacte : un tic d'index et un clic de tête par tour, soit une dizaine.
    assert 9 <= ticks["disabled"] <= 11 and 0.7 <= ticks["enabled"] / ticks["disabled"] <= 1.1, ticks
    return (f"drive noises per second: {ticks['enabled']:.1f} at {speeds['enabled']:.1f}x loading, "
            f"{ticks['disabled']:.1f} at exact speed")


def case_netplay_state_identical(module, work):
    """Netplay : RetroArch compare l'empreinte de l'état entier et sa taille. Deux joueurs dont
    les dossiers n'ont ni le même nom ni la même longueur produisent les mêmes octets, avec une
    disquette comme avec un C:, après l'état de l'hôte et des entrées communes."""
    report = []
    for kind in ("diskA.st", "BARS_L", "BARS_L.ZIP"):
        states, sizes, blob = [], [], None
        for who in ("a", "guest-with-a-much-longer-folder-name"):
            own = work / kind / who
            own.mkdir(parents=True)
            # Une copie du module par joueur : dlopen rend sinon la même instance.
            mine = own / Path(module).name
            shutil.copy(module, mine)
            c, media = core(mine, own)
            # Le même contenu pour les deux, dates comprises (l'archive du bac à sable date de l'instant).
            content = media / kind
            if blob is not None:
                source = work / kind / "a" / "media" / kind
                shutil.rmtree(content) if content.is_dir() else content.unlink()
                (shutil.copytree if source.is_dir() else shutil.copy2)(source, content)
            assert c.load(next(p for p in sorted(content.rglob("*")) if p.suffix.lower() in (".prg", ".tos"))
                          if content.is_dir() else content), c.messages
            sizes.append(c.lib.retro_serialize_size())
            if blob is None:
                c.run(300)
                blob = c.save_state()
                assert blob, "serialize refused"
            else:
                c.run(40)
                assert c.load_state(blob), c.messages
            seen = [c.save_state()]
            for i in range(120):
                c.pad[0] = {"RIGHT", "B"} if (i // 10) % 2 else {"LEFT"}
                c.run(1)
                if i % 40 == 39:
                    seen.append(c.save_state())
            c.pad[0] = set()
            assert all(seen), "serialize refused"
            # Sous Windows, le même dossier s'écrit avec « / » ou « \\ » : chercher sans les distinguer.
            blobs = b"".join(seen).replace(b"\\", b"/")
            at = blobs.find(str(own).encode().replace(b"\\", b"/"))
            assert at < 0, f"{kind}: a host folder is written in the state: {b''.join(seen)[at:at + 200]!r}"
            states.append(seen)
            c.lib.retro_unload_game()
        assert sizes[0] == sizes[1], f"{kind}: state sizes differ: {sizes}"
        for n, (x, y) in enumerate(zip(*states)):
            assert x == y, f"{kind}: state {n} differs by {sum(p != q for p, q in zip(x, y))} bytes"
        report.append(f"{kind} {sizes[0]}")
    return "identical states: " + ", ".join(report)


def case_netplay_restart_clock(module, work):
    """Netplay : les deux joueurs redémarrent seuls en STE à la même trame, mais pas à la même
    heure. L'horloge continue celle d'avant le redémarrage ; relue sur l'hôte, elle séparait
    les deux états."""
    ends, blob = [], None
    for who in ("host", "guest"):
        own = work / who
        own.mkdir(parents=True)
        mine = own / Path(module).name                # une instance par joueur
        shutil.copy(module, mine)
        c, media = core(mine, own, {"neost_fast_boot": "disabled"})
        write_prg(media / "NEEDSTE.PRG", SUPER + READ_DMA_SOUND + LOOP)
        write_floppy(media / "Sound game.st", {"NEEDSTE.PRG": (media / "NEEDSTE.PRG").read_bytes()})
        if blob is not None:
            shutil.copy2(work / "host" / "media" / "Sound game.st", media / "Sound game.st")
        assert c.load(media / "Sound game.st"), c.messages
        c.run(100)
        assert not any("restarted" in m for m in c.messages), "restarted before the state"
        if blob is None:
            blob = c.save_state()
            assert blob
        else:
            assert c.load_state(blob), c.messages
        time.sleep(2.1)                               # l'heure de l'hôte avance, pas la partie
        c.run(1400)
        assert any("restarted as Atari STE" in m for m in c.messages), c.messages
        ends.append(c.save_state())
        c.lib.retro_unload_game()
    assert all(ends) and len(ends[0]) == len(ends[1])
    assert ends[0] == ends[1], f"{sum(a != b for a, b in zip(*ends))} bytes differ after the restart"
    return "same state after an automatic restart, whatever the time of day"


def case_netplay_keyboard(module, work):
    """Port 3 « clavier pour le netplay » : la touche tenue est relue chaque trame ; un
    rappel clavier est alors ignoré (le netplay de RetroArch ne l'enverrait pas)."""
    c, media = core(module, work)
    # Super ; boucle : Cconin → d0 ; move.w d0,$FFFF8240.w (couleur 0 = code ASCII) ; bra
    write_prg(media / "KEY.PRG", SUPER + [0x3F3C, 0x0001, 0x4E41, 0x548F, 0x31C0, 0x8240, 0x60F2])
    assert c.load(media / "KEY.PRG")
    c.set_port(2, 3)                     # RETRO_DEVICE_KEYBOARD
    c.run(900)
    def colour0():
        # Couleur la plus présente : le fond (couleur 0, tramée avec du vert au bureau).
        from collections import Counter
        w, h, raw = c.frame
        return Counter((raw[i + 2], raw[i + 1], raw[i]) for i in range(0, len(raw), 4 * 7)).most_common(1)[0][0]
    before = colour0()
    c.key("b", True); c.run(5); c.key("b", False); c.run(20)   # rappel : ignoré
    assert colour0() == before, f"callback key reached the ST: {before} -> {colour0()}"
    c.keys = {ord("a")}; c.run(4); c.keys = set(); c.run(20)  # port 3 : « a » = $61
    after = colour0()
    assert after != before, f"polled key not seen: {after}"
    # Basculer vers le netplay pendant que Shift est tenu : la source quittée doit
    # relâcher Shift dans l'IKBD même si le frontend envoie le rappel après la bascule.
    c.set_port(2, 0)
    c.key("LSHIFT", True)
    c.tap("a")
    upper = colour0()
    assert upper != after, "Shift+a from the callback did not produce uppercase A"
    c.set_port(2, 3)
    c.key("LSHIFT", False)
    c.keys = {ord("a")}; c.run(4); c.keys = set(); c.run(20)
    assert colour0() == after, "callback Shift remained held on the netplay keyboard"
    return f"keyboard port: lowercase a {after}, callback Shift+A {upper}, lowercase a after switch"


def keyboard_modifiers(module, work, options=None):
    c, media = core(module, work, options)
    # Boucle : Kbshift(-1), puis écriture de l'octet d'état après la signature KBSHFT.
    write_prg(media / "MODS.PRG",
              [0x3F3C, 0xFFFF, 0x3F3C, 0x000B, 0x4E4D, 0x588F, 0x41FA, 0x000C,
               0x1080, 0x60EC, 0x4B42, 0x5348, 0x4654, 0xFFFF])
    assert c.load(media / "MODS.PRG")
    c.run(900)
    signature = b"KBSHFT"
    addr = c.ram().index(signature + b"\x00\xff") + len(signature)
    return c, lambda: c.ram()[addr]


def case_keyboard_alias(module, work):
    """Le BIOS doit voir Ctrl tant qu'au moins une des deux touches physiques reste tenue."""
    c, modifiers = keyboard_modifiers(module, work)
    c.key("LCTRL", True)
    c.key("RCTRL", True)
    c.run(5)
    assert modifiers() & 4, "BIOS did not report Ctrl"
    c.key("LCTRL", False)
    c.run(5)
    assert modifiers() & 4, "BIOS lost Ctrl while right Ctrl was still held"
    c.key("RCTRL", False)
    c.run(5)
    assert not modifiers() & 4, "BIOS kept Ctrl after both keys were released"
    return "Kbshift kept Ctrl until release of the last physical key"


def case_keyboard_shared_sources(module, work):
    """Le clavier et un bouton de manette tiennent la même touche Atari."""
    c, modifiers = keyboard_modifiers(module, work, {"neost_p1_r": "key_lshift"})
    def shift(expected, label):
        c.run(5)
        assert bool(modifiers() & 2) == expected, label

    c.key("LSHIFT", True)
    c.pad[0] = {"R"}
    shift(True, "Shift did not reach the BIOS")
    saved = c.save_state()
    c.key("LSHIFT", False)
    shift(True, "callback release cleared Shift while the pad still held it")
    assert c.load_state(saved)
    shift(True, "restore cleared Shift while the saved pad still held it")
    c.pad[0] = set()
    shift(False, "Shift stayed down after the last source released it")

    c.pad[0] = {"R"}
    shift(True, "pad did not hold Shift")
    pad_only = c.save_state()
    c.key("LSHIFT", True)
    assert c.load_state(pad_only)
    c.pad[0] = set()
    shift(True, "pad release cleared Shift while the physical key was down")
    c.pad[0] = {"R"}
    shift(True, "Shift lost before switching keyboard modes")
    c.set_port(2, 3)                         # RETRO_DEVICE_KEYBOARD
    c.key("LSHIFT", False)
    shift(True, "switching to netplay keyboard cleared a key held by the pad")
    c.keys = {304}                          # RETROK_LSHIFT
    c.pad[0] = set()
    shift(True, "handoff to the polled keyboard lost Shift")
    c.pad[0] = {"R"}
    c.keys = set()
    shift(True, "handoff from the polled keyboard lost Shift")
    c.pad[0] = set()
    shift(False, "Shift stayed down after both sources released")
    return "callback and netplay keyboard share Shift with a mapped pad, including after state load"


def case_osk_shared_key(module, work):
    """Le Shift du clavier virtuel est indépendant de la touche physique."""
    c, modifiers = keyboard_modifiers(module, work)
    press(c, 0, {"L3"})
    assert osk_flags(c) == (True, False)
    c.key("LSHIFT", True)
    press(c, 0, {"L"})
    assert modifiers() & 2, "Shift did not reach the BIOS"
    saved = c.save_state()
    c.key("LSHIFT", False)
    c.run(5)
    assert modifiers() & 2, "physical key release cleared virtual Shift"
    assert c.load_state(saved)
    c.run(5)
    assert modifiers() & 2, "state load released Shift still held by the virtual keyboard"
    press(c, 0, {"L"})
    assert not modifiers() & 2, "virtual Shift stayed down"
    c.key("LSHIFT", True)
    press(c, 0, {"L"})
    press(c, 0, {"SELECT"})
    assert modifiers() & 2, "closing the virtual keyboard released physical Shift"
    c.key("LSHIFT", False)
    c.run(5)
    assert not modifiers() & 2, "Shift stayed down after both sources released"
    return "virtual and physical Shift share one make/break pair"


def case_keyboard_shared_make(module, work):
    """Un bouton et la touche hôte qui se recouvrent ne tapent qu'un seul caractère."""
    c = osk_core(module, work, {"neost_p1_r": "key_a"})
    c.key("a", True)
    c.run(3)
    c.pad[0] = {"R"}
    c.run(3)
    c.key("a", False)
    c.pad[0] = set()
    c.run(15)
    assert osk_typed(c) == b"a", osk_typed(c)
    return "one character for the overlapping host key and mapped pad button"


def case_probe_restored(module, work):
    """Le motif de Wings of Death : poser un gestionnaire, sonder, remettre le vecteur du
    TOS dans la même trame. En fin de trame le vecteur est de nouveau en ROM ; seul celui
    EN VIGUEUR pendant la faute (Bus::lastMissingIoVector) dit que le programme la rattrape."""
    c, media = core(module, work)
    # move.l $8.w,a1 ; lea handler(pc),a0 ; move.l a0,$8.w ; lecture du son DMA ;
    # cont: move.l a1,$8.w ; bra.s * ; handler: lea 14(sp),sp ; bra.s cont
    words = SUPER + [0x2278, 0x0008, 0x41FA, 0x0010, 0x21C8, 0x0008] + READ_DMA_SOUND + \
        [0x21C9, 0x0008] + LOOP + [0x4FEF, 0x000E, 0x60F4]
    write_prg(media / "PROBE2.PRG", words)
    assert c.load(media / "PROBE2.PRG")
    c.run(1500)
    assert not any("restarted" in m or "needs" in m for m in c.messages), c.messages
    vec = int.from_bytes(c.ram()[8:12], "big") & 0xFFFFFF
    assert vec >= 0xE00000, f"vector not restored: ${vec:06X}"
    return f"probe with a handler, vector restored to ${vec:06X}: still an Atari ST"


def case_ste_name(module, work):
    """Le mot STE isolé dans le nom démarre en STE ; « Stellar » ne le fait pas."""
    c, media = core(module, work / "a")
    shutil.copy(media / "diskA.st", media / "racer_ste_v1.st")
    assert c.load(media / "racer_ste_v1.st")
    assert c.messages[0].startswith("Atari STE"), c.messages
    c.close()
    c, media = core(module, work / "b")
    shutil.copy(media / "diskA.st", media / "Stellar Steel.st")
    assert c.load(media / "Stellar Steel.st")
    assert c.messages[0].startswith("Atari ST "), c.messages
    return "racer_ste_v1.st → STE, Stellar Steel.st → ST"


def case_tos_fallback(module, work):
    """Repli de TOS : une disquette qui devait démarrer seule (programme dans \\AUTO) et
    n'offre rien d'autre laisse la machine au bureau — redémarrage avec un autre TOS,
    sans boucle (les TOS déjà essayés ne reviennent pas)."""
    c, media = core(module, work)
    quit_prg = media / "QUIT.PRG"
    write_prg(quit_prg, [0x4267, 0x4E41])          # clr.w -(sp) ; trap #1 : Pterm0
    write_floppy(media / "Boots.st", {"AUTO/QUIT.PRG": quit_prg.read_bytes(), "DATA.BIN": b"x" * 100})
    assert c.load(media / "Boots.st")
    c.run(3000)
    restarts = [m for m in c.messages if "did not start with" in m]
    assert len(restarts) == 1, c.messages
    # EmuTOS FR, même programme traduit et même fréquence, n'est pas essayé entre les deux.
    assert "EmuTOS UK" in restarts[0] and "restarted with EmuTOS US" in restarts[0], restarts
    return restarts[0]


def case_tos_fallback_running(module, work):
    """Un programme d'AUTO qui tourne n'est pas un échec : pas de redémarrage, même s'il garde l'écran et
    le tableau Line-A du TOS. Un vrai échec ne passe pas par l'EmuTOS de 512 Ko, le même en plus grand."""
    c, media = core(module, work, {"neost_clock": "fixed"})
    shutil.copy(ROOT / "roms" / "etos512uk.img", work / "system" / "neost")
    prg = media / "GAME.PRG"
    write_prg(prg, SUPER + [0x52B8, 0x0600, 0x60FA])          # addq.l #1,$600.w ; bra.s
    write_floppy(media / "Game.st", {"AUTO/GAME.PRG": prg.read_bytes(), "DATA.BIN": b"x" * 100})
    assert c.load(media / "Game.st"), c.messages
    c.run(1500)
    before = c.ram()[0x600:0x604]
    c.run(20)
    assert c.ram()[0x600:0x604] != before, "the AUTO program is not running"
    assert not any("did not start" in m for m in c.messages), c.messages
    c.lib.retro_unload_game()
    n = len(c.messages)
    assert c.load(boot_failure_floppy(media)), c.messages
    c.run(3000)
    got = [m for m in c.messages[n:] if "did not start" in m]
    assert len(got) == 1 and "restarted with EmuTOS US" in got[0], got
    return "a running AUTO program is left alone; a real failure skips the 512 KB build"


def case_tos_fallback_crash(module, work):
    """Un programme qui plante sous EmuTOS redémarre avec le TOS Atari installé, même français, une
    seule fois ; sans TOS Atari, ou TOS choisi par le joueur, rien ne redémarre."""
    def run(name, atari, opts):
        c, media = core(module, work / name, {"neost_clock": "fixed", **opts})
        if atari:
            shutil.copy(ROOT / "roms" / "tos104fr.img", work / name / "system" / "neost")
            c.close()
            from libretro_frontend import Core
            c = Core(module, work / name / "system", work / name / "saves", {"neost_clock": "fixed", **opts})
        write_prg(media / "CRASH.PRG", [0x4AFC] + LOOP)          # illegal
        assert c.load(media / "CRASH.PRG"), c.messages
        c.run(1500)
        got = [m for m in c.messages if "restarted" in m]
        c.close()
        return got
    assert not run("free", False, {})
    if not (ROOT / "roms" / "tos104fr.img").is_file():
        return "EmuTOS only: no restart; Atari ROM absent"
    got = run("atari", True, {})
    assert len(got) == 1 and "crashed with EmuTOS UK" in got[0] and "restarted with TOS 1.04 FR" in got[0], got
    assert not run("chosen", True, {"neost_tos": "etos192uk.img"})
    return got[0]


def case_sibling_disks(module, work):
    """Disquettes sœurs : « (Disk 1 of 2) »/« (Disk 2 of 2) » forment une liste ; un
    original et son crack (« [cr Elite] ») ne la forment pas."""
    c, media = core(module, work / "a")
    for n in ("Game (Disk 1 of 2).st", "Game (Disk 2 of 2).st", "Other (1991).st", "Other (1991)[cr Elite].st"):
        shutil.copy(media / "diskA.st", media / n)
    assert c.load(media / "Game (Disk 1 of 2).st")
    assert c.disk.get_num_images() == 2, c.disk.get_num_images()
    c.close()
    c, media = core(module, work / "b")
    for n in ("Other (1991).st", "Other (1991)[cr Elite].st"):
        shutil.copy(media / "diskA.st", media / n)
    assert c.load(media / "Other (1991).st")
    assert c.disk.get_num_images() == 1, c.disk.get_num_images()
    return "Disk 1/2 paired; original and crack kept apart"

def case_auto_insert_b(module, work):
    """La disquette sœur va dans B lors de l'insertion en A et se restaure avec l'état."""
    c, media = core(module, work, {"neost_auto_insert_b": "enabled", "neost_clock": "fixed"})
    names = ("Quest_a.st", "Quest_b.msa", "Demo (Disk 1 of 3).st", "Extra.st",
             "Demo (Disk 3 of 3).st", "Demo (Disk 2 of 3).st")
    for name in names:
        original = "PDATS295.msa" if name.endswith(".msa") else "diskA.st"
        shutil.copy(media / original, media / name)

    def drive(name):
        c.set_option("neost_disk_control_drive", name)
        return c.disk

    assert c.load(media / names[0])
    assert not drive("a").get_eject_state()
    assert drive("b").get_image_index() == 1 and not c.disk.get_eject_state()
    c.lib.retro_unload_game()

    playlist = media / "companions.m3u"
    entries = "\n".join(names) + "\n"
    playlist.write_text("#BOOTB:0\n" + entries)
    assert c.load(playlist)
    assert drive("b").get_eject_state() and c.disk.get_image_index() == len(names)
    before = c.save_state()

    def swap_in_a(index):
        disk = drive("a")
        assert disk.set_eject_state(True) and disk.set_image_index(index) and disk.set_eject_state(False)

    swap_in_a(2)
    assert drive("b").get_image_index() == 5 and not c.disk.get_eject_state()
    paired = c.save_state()
    swap_in_a(0)
    assert drive("b").get_image_index() == 5 and not c.disk.get_eject_state()
    assert c.load_state(before)
    assert drive("b").get_eject_state()
    swap_in_a(2)
    drive("b")
    assert paired and c.save_state() == paired

    assert c.load_state(before)
    assert drive("b").set_image_index(3)  # une sélection manuelle reste dans le tiroir ouvert
    swap_in_a(0)
    assert drive("b").get_image_index() == 3 and c.disk.get_eject_state()
    c.lib.retro_unload_game()

    # Deux images répondent au nom recherché. Le chargeur ne choisit pas entre elles.
    (media / "other").mkdir()
    shutil.copy(media / names[1], media / "other" / names[1])
    playlist.write_text(entries + "other/Quest_b.msa\n")
    assert c.load(playlist)
    assert drive("b").get_eject_state() and c.disk.get_image_index() == len(names) + 1
    c.close()
    return "lettered and numbered companions, boot override, hot insertion, rollback and ambiguous matches"


# --- lot A --- clavier virtuel et écran d'aide (src/libretro/Osk.cpp) ----------------------
# Programme témoin : Cconin en boucle, chaque caractère rangé après la signature OSKBUF.
#   lea buf(pc),a3 ; loop: move.w #1,-(sp) ; trap #1 ; addq.l #2,sp ; move.b d0,(a3)+ ;
#   bra.s loop ; « OSKBUF » ; buf: 64 octets nuls
OSK_TYPE_PRG = [0x47FA, 0x0014, 0x3F3C, 0x0001, 0x4E41, 0x548F, 0x16C0, 0x60F4,
                0x4F53, 0x4B42, 0x5546] + [0] * 32
OSK_BLOCK = 32          # « LROSK2\0 » + 24 octets, juste avant la fraction d'échantillon


def osk_typed(c):
    """Caractères rangés par le programme témoin (la plus longue des copies en RAM)."""
    ram, best, at = c.ram(), b"", 0
    while (at := ram.find(b"OSKBUF", at)) >= 0:
        at += 6
        got = ram[at:at + 64].split(b"\0", 1)[0]
        best = max(best, got, key=len)
    return best


def osk_parts(blob):
    """Machine (NSTM, sa taille est en tête) et bloc du clavier virtuel d'un état."""
    end = int.from_bytes(blob[10:14], "little")
    return blob[:end], blob[-TRAY_BYTES - PACER_BYTES - OSK_BLOCK:-TRAY_BYTES - PACER_BYTES]


def osk_core(module, work, options=None):
    """EmuTOS US (légendes et codes QWERTY), programme témoin lancé depuis C:."""
    c, media = core(module, work, {"neost_tos": "etos192us.img", "neost_fast_floppy": "disabled", "neost_clock": "fixed",
                                   **(options or {})})
    write_prg(media / "OSKTYPE.PRG", OSK_TYPE_PRG)
    assert c.load(media / "OSKTYPE.PRG")
    c.run(900)
    assert osk_typed(c) == b"", osk_typed(c)
    return c


def case_osk_one_shot(module, work):
    """La sélection seule est en pause et la frappe se ferme sans se répéter."""
    c = osk_core(module, work, {"neost_p1_r3": "osk_one_shot"})
    c.pad[0] = {"R3"}
    c.run(1)
    c.pad[0].clear()
    before = c.save_state()
    assert before and osk_flags(c)[0]
    c.run(15)
    assert osk_parts(c.save_state())[0] == osk_parts(before)[0], "selection did not pause the Atari"

    c.pad[0] = {"Y"}
    c.run(1)
    pulse = c.save_state()
    assert pulse and not osk_flags(c)[0], "the keyboard did not close on the key"
    c.run(70)
    assert osk_typed(c) == b" ", "the key repeated while the pad remained held"
    direct = osk_parts(c.save_state())[0]
    assert c.load_state(pulse)
    c.run(70)
    assert osk_parts(c.save_state())[0] == direct, "the release did not replay"

    c.pad[0].clear()
    c.run(1)
    assert c.load_state(before)
    c.run(1)
    c.pad[0] = {"SELECT"}
    c.run(1)
    assert not osk_flags(c)[0] and osk_typed(c) == b"", "cancel sent a key"
    c.close()
    return "a single key during a paused selection, deterministic release, and cancel leaves the program untouched"


def case_osk_timing(module, work):
    """Durée minimale de frappe et cadence du curseur, y compris au retour arrière."""
    c = osk_core(module, work, {"neost_osk_press": "4", "neost_osk_repeat_delay": "3",
                                "neost_osk_repeat_period": "2"})

    def block():
        return osk_parts(c.save_state())[1]

    c.pad[0] = {"L3"}
    c.run()
    c.pad[0].clear()
    c.run()
    c.pad[0] = {"A"}
    c.run()
    pulse = c.save_state()
    assert block()[20] == 0x1E and block()[25] >> 1 == 3
    c.pad[0].clear()
    c.run(3)
    assert block()[20] == 0x1E
    c.run()
    assert block()[20] == 0 and osk_typed(c) == b"a"
    direct = osk_parts(c.save_state())
    assert c.load_state(pulse)
    c.run(4)
    assert osk_parts(c.save_state()) == direct

    # Une sauvegarde de la version précédente n'a pas de délai d'appui restant.
    old = pulse.replace(b"LROSK2\0\0", b"LROSK1\0\0", 1)
    assert c.load_state(old)
    c.run()
    assert block()[20] == 0

    c.pad[0] = {"RIGHT"}
    cursors = []
    for _ in range(7):
        c.run()
        cursors.append(block()[11])
    assert cursors[0] == cursors[1] == cursors[2]
    assert cursors[3] != cursors[2] and cursors[4] == cursors[3]
    assert cursors[5] != cursors[4] and cursors[6] == cursors[5]
    legacy_repeat = bytearray(c.save_state())
    offset = len(legacy_repeat) - TRAY_BYTES - PACER_BYTES - OSK_BLOCK
    legacy_repeat[offset + 5] = ord("1")
    count = int.from_bytes(legacy_repeat[offset + 28:offset + 30], "little")
    legacy_repeat[offset + 28:offset + 30] = (count + 20).to_bytes(2, "little")
    c.run()
    expected = block()[11]
    assert expected != cursors[6]
    assert c.load_state(bytes(legacy_repeat))
    c.run()
    assert block()[11] == expected, "legacy repeat phase changed"
    c.set_option("neost_osk_repeat_delay", "0")
    c.run(12)
    assert block()[11] == expected
    c.close()
    return "minimum hold, custom direction repeat and legacy keyboard state verified"


def case_osk_layout(module, work):
    """Les légendes peuvent venir d'une autre ROM, les scancodes restent stables."""
    c = osk_core(module, work)
    assert "etos192fr.img" in c.option_defs["neost_osk_layout"]

    def show_and_type():
        play(c, osk_script()[:6])
        picture = c.frame_hash()
        c.pad[0] = {"A"}
        c.run()
        c.pad[0].clear()
        c.run(8)
        assert osk_typed(c) == b"a", "layout changed the guest key code"
        return picture

    us = show_and_type()
    c.lib.retro_unload_game()
    program = work / "media" / "OSKTYPE.PRG"
    pictures = {}
    for layout in ("builtin:st", "etos192uk.img", "etos192fr.img"):
        c.set_option("neost_osk_layout", layout)
        assert c.load(program)
        c.run(900)
        pictures[layout] = show_and_type()
        c.lib.retro_unload_game()
    assert pictures["etos192fr.img"] != us, "French override did not change the keyboard image"
    assert pictures["builtin:st"] != pictures["etos192fr.img"], "the built-in UK legends are French"
    assert pictures["builtin:st"] == pictures["etos192uk.img"], \
        "installed and built-in copies of the same ROM drew different layouts"
    c.close()
    return "UK legends from built-in or installed ROM, French from an installed one, unchanged Atari key codes"


def osk_script():
    """Entrées trame par trame : ouvrir (L3 bref), taper a, s, Shift collant + d, Espace,
    croix tenue 30 trames (répétition) puis B, Return, fermer par Select."""
    frames = []

    def hold(btns, n):
        frames.extend([frozenset(btns)] * n)
    hold({"L3"}, 3); hold((), 3)
    hold({"A"}, 3); hold((), 3)                                            # a (curseur initial)
    hold({"RIGHT"}, 2); hold((), 2); hold({"A"}, 3); hold((), 3)           # s
    hold({"L"}, 2); hold((), 2); hold({"RIGHT"}, 2); hold((), 2)
    hold({"A"}, 3); hold((), 3)                                            # D (Shift retombe)
    hold({"Y"}, 3); hold((), 3)                                            # Espace
    hold({"RIGHT"}, 30); hold((), 2); hold({"B"}, 3); hold((), 3)          # d → f g h j : j
    hold({"X"}, 3); hold((), 3)                                            # Return
    hold({"SELECT"}, 3); hold((), 30)                                      # fermer : pas d'Échap
    return frames


OSK_EXPECTED = b"asD j\r"


def play(c, frames, runahead=False):
    """Joue les entrées ; `runahead` imite l'anticipation à une instance de RetroArch :
    trame réelle cachée, état sauvé, trame d'avance montrée, état repris."""
    for pad in frames:
        c.pad[0] = set(pad)
        if runahead:
            c.av_enable = 0
            c.run(1)
            blob = c.save_state()
            assert blob
            c.av_enable = 3
            c.run(1)
            assert c.load_state(blob)
        else:
            c.run(1)
    c.pad[0] = set()


def case_osk_type(module, work):
    """Clavier virtuel à la manette : les touches arrivent au ST (Cconin), la croix ne va
    pas au joystick, Select referme sans taper Échap, le clavier est dessiné par-dessus."""
    c = osk_core(module, work)
    closed = c.frame
    play(c, osk_script()[:6])
    opened = c.frame
    assert opened[:2] == closed[:2], f"geometry changed: {closed[:2]} -> {opened[:2]}"
    assert opened[2] != closed[2], "keyboard not drawn"
    play(c, osk_script()[6:])
    got = osk_typed(c)
    assert got == OSK_EXPECTED, f"typed {got!r}, expected {OSK_EXPECTED!r}"
    return f"typed {got!r} through the IKBD; closed by Select without Esc"


def case_osk_runahead(module, work):
    """Anticipation (trames cachées puis reprise d'état à chaque trame) et trames toutes
    cachées : mêmes touches, même état final que sans anticipation. Les trois parties
    partent du même état, dans le même processus (l'état nomme les chemins du bac à sable)."""
    c = osk_core(module, work)
    start = c.save_state()
    results = {}
    for mode in ("direct", "runahead", "hidden"):
        assert c.load_state(start)
        c.av_enable = 0 if mode == "hidden" else 3
        play(c, osk_script(), runahead=mode == "runahead")
        c.av_enable = 3
        c.run(1)
        results[mode] = (osk_typed(c), osk_parts(c.save_state()), c.frame_hash())
    d = results["direct"]
    for mode in ("runahead", "hidden"):
        r = results[mode]
        assert r[0] == d[0] == OSK_EXPECTED, f"{mode}: typed {r[0]!r}, direct {d[0]!r}"
        # La borne de retro_serialize_size ne fait que croître (plus d'appels sous
        # anticipation) : comparer la machine (NSTM) et le bloc du clavier, pas la taille.
        assert r[1] == d[1], f"{mode}: state differs: {state_diff(d[1][0], r[1][0])}, keyboard {d[1][1] == r[1][1]}"
        assert r[2] == d[2], f"{mode}: picture differs"
    return f"typed {d[0]!r} identically with run-ahead and with hidden frames; same final state and picture"


def case_osk_state(module, work):
    """État sauvé clavier ouvert, curseur déplacé, Shift armé : la reprise rejoue les mêmes
    touches et les mêmes images ; le bloc LROSK2 est à sa place ; un état sans bloc se
    reprend clavier fermé."""
    c = osk_core(module, work)
    play(c, osk_script()[:6])                                  # ouvert
    c.pad[0] = {"RIGHT"}; c.run(2); c.pad[0] = set(); c.run(2)
    c.pad[0] = {"L"}; c.run(2); c.pad[0] = set(); c.run(2)
    blob = c.save_state()
    assert blob
    tail = blob[-TRAY_BYTES - PACER_BYTES - OSK_BLOCK:-TRAY_BYTES - PACER_BYTES]
    assert tail[:7] == b"LROSK2\0"[:7] and tail[8] == 1, f"keyboard block {tail[:12]!r}"

    def after():
        hashes = []
        for pad in [{"A"}] * 3 + [set()] * 3 + [{"RIGHT"}] * 2 + [set()] * 2 + [{"A"}] * 3 + [set()] * 20:
            c.pad[0] = pad
            c.run(1)
            hashes.append(c.frame_hash())
        return osk_typed(c), hashes
    first = after()
    assert first[0] == b"Sd", f"typed {first[0]!r}, expected b'Sd'"
    assert c.load_state(blob)
    second = after()
    assert second == first, f"replay differs: {first[0]!r} vs {second[0]!r}"
    # Ancien format : NSTM, zéros, fraction et tiroir — clavier fermé à la reprise.
    end = int.from_bytes(blob[10:14], "little")
    legacy = blob[:end] + bytes(len(blob) - end - TRAY_BYTES - PACER_BYTES) + blob[-TRAY_BYTES - PACER_BYTES:]
    assert c.load_state(legacy)
    c.run(1)
    closed_hash = c.frame_hash()
    assert c.load_state(blob)
    c.run(1)
    assert c.frame_hash() != closed_hash, "legacy state did not close the keyboard"
    return f"open keyboard state replayed ({first[0]!r}, {len(first[1])} identical frames); legacy state closes it"


def case_osk_closed_image(module, work):
    """Clavier ouvert puis refermé sans rien taper : l'Atari n'a rien vu — même image, même
    état, aucune annonce de géométrie ou de cadence de plus qu'en restant fermé."""
    c = osk_core(module, work)
    start = c.save_state()
    g0, a0 = len(c.geometries), len(c.av_infos)
    c.run(120)
    ref = (c.frame_hash(), c.save_state(), len(c.geometries) - g0, len(c.av_infos) - a0)
    assert c.load_state(start)
    g0, a0 = len(c.geometries), len(c.av_infos)
    play(c, [frozenset({"L3"})] * 3 + [frozenset()] * 40 + [frozenset({"L3"})] * 3 + [frozenset()] * 74)
    got = (c.frame_hash(), c.save_state(), len(c.geometries) - g0, len(c.av_infos) - a0)
    assert got[0] == ref[0], "picture differs after closing the keyboard"
    assert got[1] == ref[1], f"state differs: {state_diff(ref[1], got[1])}"
    assert got[2:] == ref[2:] == (0, 0), f"announcements {ref[2:]} vs {got[2:]}"
    return "open/close without typing: same picture, same state, no announcement"


def case_osk_pointer(module, work):
    """Toucher : une touche du clavier (Q, géométrie de Osk.cpp en 320 × 200) est frappée,
    le GEM ne reçoit ni déplacement ni clic ; deux doigts ouvrent et ferment le clavier."""
    c = osk_core(module, work, {"neost_pointer": "enabled"})
    c.fingers = 2
    c.touch(0.5, 0.2, hold=3, after=3)                          # deux doigts : ouvert
    c.fingers = 1
    opened = c.frame_hash()
    # Q : x = 2 + 6·316/94 .. 2 + 10·316/94 − 1 ; rangée 2 : y = 128 + 31 .. 128 + 40.
    c.touch(28 / 320, 163.5 / 200, hold=3, after=10)
    got = osk_typed(c)
    assert got == b"q", f"touch typed {got!r}"
    # La séparation oblique entre F1 et F2 passe de part et d'autre du même x.
    # L'octet 11 du bloc LROSK2 contient l'indice de la dernière touche visée.
    for y, index in ((138.5, 0), (144.5, 1)):
        c.touch(24.5 / 320, y / 200, hold=3, after=3)
        cursor = osk_parts(c.save_state())[1][11]
        assert cursor == index, f"touch at y={y}: cursor {cursor}, expected F{index + 1}"
    c.fingers = 2
    c.touch(0.5, 0.2, hold=3, after=3)                          # deux doigts : fermé
    c.fingers = 1
    assert c.frame_hash() != opened
    return "two-finger tap toggles the keyboard, Q types 'q', F1 and F2 follow their slanted edges"


def case_osk_help_pause(module, work):
    """Aide (L3 tenu) : l'émulation s'arrête (état, son) tant qu'elle est affichée, reprend
    à B ; sans l'option de pause, l'émulation continue sous l'aide."""
    c = osk_core(module, work)
    play(c, [frozenset({"L3"})] * 40 + [frozenset()] * 2)
    shot = c.frame_hash()
    before, audio = c.save_state(), c.audio_frames
    c.run(50)
    assert c.audio_frames == audio, "audio produced while paused"
    end = int.from_bytes(before[10:14], "little")
    assert c.save_state()[:end] == before[:end], "machine advanced while paused"
    assert c.frame_hash() == shot
    play(c, [frozenset({"B"})] * 2 + [frozenset()] * 3)
    c.run(20)
    assert c.audio_frames > audio, "emulation did not resume"
    assert osk_typed(c) == b"", f"help buttons reached the ST: {osk_typed(c)!r}"
    c.set_option("neost_help_pause", "disabled")
    play(c, [frozenset({"L3"})] * 40 + [frozenset()] * 2)
    audio = c.audio_frames
    c.run(20)
    assert c.audio_frames > audio, "paused despite the option"
    return "help pauses the machine and audio, B resumes; the option keeps it running"


def case_osk_media_menu(module, work):
    """Gestion des deux tiroirs à la manette pendant une pause sérialisée."""
    c, media = core(module, work, {"neost_help_pause": "disabled", "neost_clock": "fixed"})
    assert c.load(media / "two.m3u")
    d = c.disk
    c.run(120)
    press(c, 0, {"L3"}, hold=40)
    help_image = c.frame_hash()
    press(c, 0, {"X"})
    assert c.frame_hash() != help_image
    before, audio = c.save_state(), c.audio_frames
    c.run(10)
    assert osk_parts(c.save_state())[0] == osk_parts(before)[0] and c.audio_frames == audio
    press(c, 0, {"DOWN"})
    assert d.get_image_index() == 0 and not d.get_eject_state()

    press(c, 0, {"Y"})
    assert d.get_image_index() == 2 and d.get_eject_state()
    press(c, 0, {"UP"})
    assert d.get_image_index() == 1 and d.get_eject_state()
    pending = c.save_state()
    pending_image = c.frame_hash()
    press(c, 0, {"A"})
    assert d.get_image_index() == 1 and not d.get_eject_state()
    mounted = c.save_state()
    press(c, 0, {"B"})
    assert c.audio_frames > audio
    assert c.load_state(pending)
    c.run(1)
    assert d.get_image_index() == 1 and d.get_eject_state() and c.frame_hash() == pending_image
    press(c, 0, {"A"})
    assert c.save_state() == mounted
    press(c, 0, {"Y"})
    assert d.get_image_index() == 0 and not d.get_eject_state()
    press(c, 0, {"A"})
    press(c, 0, {"DOWN"})
    press(c, 0, {"DOWN"})
    press(c, 0, {"A"})
    assert d.get_image_index() == d.get_num_images() and not d.get_eject_state()
    c.close()
    return "A and B controlled while paused, pending B insertion restored and replayed, A closed empty"


def case_performance_counters(module, work):
    """Les mesures du frontend restent hors des états et séparent les appels cachés."""
    c, _ = core(module, work, {"neost_clock": "fixed"})
    assert c.load(None)
    c.run(300)
    boot = c.save_state()
    c.run(4)
    plain, expected = c.frame, c.save_state()
    assert boot and expected and c.load_state(boot)
    c.set_option("neost_performance_counters", "overlay")
    c.run(4)
    assert c.frame[:2] == plain[:2] and c.frame != plain
    assert c.save_state() == expected

    def show_performance():
        press(c, 0, {"L3"}, hold=40)
        press(c, 0, {"Y"})

    def text_mask(y):
        w, h, raw = c.frame
        assert (w, h) == (320, 200), (w, h)
        row = raw[y * w * 4:(y + 7) * w * 4]
        return tuple(i for i in range(0, len(row), 4) if row[i:i + 3] == b"\xec\xe6\xe4")

    show_performance()
    hidden_before, reset_before, restore_before = text_mask(44), text_mask(66), text_mask(90)
    paused = c.save_state()
    assert paused and c.load_state(paused)
    c.run(1)
    assert text_mask(90) != restore_before
    audio = c.audio_frames
    c.run(5)
    assert c.audio_frames == audio
    press(c, 0, {"B"})
    c.av_enable = 2
    c.run(10)
    c.av_enable = 3
    show_performance()
    assert text_mask(44) != hidden_before
    c.lib.retro_reset()
    c.run(1)
    assert text_mask(66) != reset_before
    c.close()
    return "overlay visible, same guest state with counters on/off, hidden calls, restore and reset measured"
# --- fin du lot A ---------------------------------------------------------------------


# --- lot B --- mappage des manettes, tir automatique, profils (src/libretro/InputMap.cpp) ----
# Programme témoin du joystick : passe en superviseur, met l'IKBD en mode événement
# joystick ($14 : les deux ports rapportés, souris coupée), détourne joyvec (Kbdvbase) et
# range chaque paquet après la signature JOYLOG : un octet de compte, puis par paquet
# l'en-tête et les deux octets du tampon d'EmuTOS (joystick 0, joystick 1), 60 au plus.
#   Super(0) ; Bconout(4, $14) ; Kbdvbase ; lea handler(pc),a1 ; move.l a1,24(a0) ; bra.s *
#   handler: sauve a1/d0 ; idx < 180 : log[idx..idx+2] = 0(a0), 1(a0), 2(a0) ; idx += 3 ; rts
JOY_LOG_PRG = [0x42A7, 0x3F3C, 0x0020, 0x4E41, 0x5C8F,
               0x3F3C, 0x0014, 0x3F3C, 0x0004, 0x3F3C, 0x0003, 0x4E4D, 0x5C8F,
               0x3F3C, 0x0022, 0x4E4E, 0x548F, 0x2040, 0x43FA, 0x0008, 0x2149, 0x0018, 0x60FE,
               0x2F09, 0x2F00, 0x43FA, 0x002A, 0x7000, 0x1011, 0x0C00, 0x00B4, 0x6412,
               0x5611, 0x1390, 0x0001, 0x13A8, 0x0001, 0x0002, 0x13A8, 0x0002, 0x0003,
               0x201F, 0x225F, 0x4E75,
               0x4A4F, 0x594C, 0x4F47] + [0] * 96
INPUT_BLOCK = 48        # « LRINPT1\0 » + 40 octets, juste avant le bloc du clavier virtuel


def joy_log(c):
    """Paquets joystick reçus par le programme témoin : [(port du ST, octet)], dans l'ordre."""
    ram = c.ram()
    at = ram.find(b"\x4e\x75JOYLOG")          # après le rts : pas le nom 8.3 du fichier
    assert at >= 0, "JOYLOG not in RAM"
    at += 8
    raw = ram[at + 1:at + 1 + ram[at]]
    out = []
    for k in range(0, len(raw), 3):
        hdr, j0, j1 = raw[k:k + 3]
        assert hdr in (0xFE, 0xFF), f"packet header {hdr:02x}"
        out.append((0, j0) if hdr == 0xFE else (1, j1))
    return out


def joy_core(module, work, options=None, profile=None, name="JOYLOG.PRG", prg=None):
    """EmuTOS US, programme témoin lancé depuis C:. `profile` : texte d'un
    input_profiles.txt posé dans le dossier système AVANT le chargement du cœur."""
    from libretro_frontend import Core
    system, saves, media = sandbox(work)
    if profile is not None:
        (system / "neost" / "input_profiles.txt").write_text(profile)
    opts = {"neost_tos": "etos192us.img", "neost_fast_floppy": "disabled", "neost_clock": "fixed", **(options or {})}
    c = Core(module, system, str(saves), opts, 3, 0)
    write_prg(media / name, prg or JOY_LOG_PRG)
    assert c.load(media / name)
    c.run(900)
    return c


def press(c, port, btns, hold=4, after=6):
    c.pad[port] = set(btns)
    c.run(hold)
    c.pad[port] = set()
    c.run(after)


def fire(port):
    return [(port, 0x80), (port, 0x00)]


def case_input_ports(module, work):
    """Joueur 1 → port 1 du ST (B tir, A haut), joueur 2 → port 0 ; l'option des ports
    les échange ; un bouton lié à « swap_ports » les échange en partie, et l'état le garde."""
    c = joy_core(module, work, {"neost_p1_select": "swap_ports"})
    assert joy_log(c) == [], joy_log(c)
    press(c, 0, {"B"})
    press(c, 0, {"A"})
    press(c, 1, {"B"})
    log = joy_log(c)
    assert log == fire(1) + [(1, 0x01), (1, 0x00)] + fire(0), f"normal ports: {log}"
    c.set_option("neost_ports", "swapped")
    c.run(1)
    press(c, 0, {"B"})
    press(c, 1, {"B"})
    log = joy_log(c)[6:]
    assert log == fire(0) + fire(1), f"swapped ports: {log}"
    c.set_option("neost_ports", "auto")
    c.run(1)
    press(c, 0, {"SELECT"})                 # échange à chaud
    assert any("swapped" in m for m in c.messages), c.messages[-3:]
    blob = c.save_state()
    tail = blob[-TRAY_BYTES - PACER_BYTES - OSK_BLOCK - INPUT_BLOCK:-TRAY_BYTES - PACER_BYTES - OSK_BLOCK]
    assert tail[:8] == b"LRINPT1\0" and tail[8] == 1, f"input block {tail[:12]!r}"
    press(c, 0, {"SELECT"})                 # retour à la normale…
    assert c.load_state(blob)               # … que l'état défait
    n = len(joy_log(c))
    press(c, 0, {"B"})
    log = joy_log(c)[n:]
    assert log == fire(0), f"after reload, player 1 should be on port 0: {log}"
    return "B fire / A up on port 1, player 2 on port 0; option and hot swap exchange them; the state keeps the swap"


def case_input_autofire(module, work):
    """Tir automatique : B tenu donne une alternance au rythme de l'option ; identique avec
    anticipation et trames cachées (compteur en trames émulées, sérialisé)."""
    c = joy_core(module, work, {"neost_p1_b": "autofire", "neost_autofire_rate": "4"})
    start = c.save_state()
    results = {}
    script = [frozenset({"B"})] * 40 + [frozenset()] * 10
    for mode in ("direct", "runahead", "hidden"):
        assert c.load_state(start)
        c.av_enable = 0 if mode == "hidden" else 3
        play(c, script, runahead=mode == "runahead")
        c.av_enable = 3
        c.run(1)
        blob = c.save_state()
        end = int.from_bytes(blob[10:14], "little")
        results[mode] = (joy_log(c), blob[:end], c.frame_hash())
    d = results["direct"]
    shots = d[0].count((1, 0x80))
    assert d[0] == fire(1) * shots, f"not a clean alternation on port 1: {d[0]}"
    assert 9 <= shots <= 11, f"{shots} shots in 40 frames at 1 per 4"
    for mode in ("runahead", "hidden"):
        r = results[mode]
        assert r[0] == d[0], f"{mode}: {r[0]} vs {d[0]}"
        assert r[1] == d[1], f"{mode}: state differs: {state_diff(d[1], r[1])}"
        assert r[2] == d[2], f"{mode}: picture differs"
    return f"{shots} shots in 40 frames held; identical with run-ahead and hidden frames"


def osk_flags(c):
    """(clavier ouvert, aide ouverte) lus dans le bloc LROSK2 d'un état."""
    blob = c.save_state()
    block = blob[-TRAY_BYTES - PACER_BYTES - OSK_BLOCK:-TRAY_BYTES - PACER_BYTES]
    assert block[:6] == b"LROSK2"
    return bool(block[8]), bool(block[9])


def descriptor(c, port, ident):
    from libretro_frontend import PAD
    for p, dev, idx, i, text in c.descriptors:
        if p == port and dev == 1 and i == PAD[ident]:
            return text
    return None


def case_input_keys(module, work):
    """Touches liées (Cconin du programme témoin) : Start = Espace par défaut, R réglé sur Q,
    L3 réglé sur Z (le clavier virtuel lâche alors L3), Select réglé sur le clavier virtuel
    (A y tape la touche du curseur, Select le referme sans Échap). Descripteurs à jour."""
    c = joy_core(module, work, {"neost_p1_r": "key_q"}, name="OSKTYPE.PRG", prg=OSK_TYPE_PRG)
    assert descriptor(c, 0, "R") == "Key Q", descriptor(c, 0, "R")
    assert descriptor(c, 0, "L3") == "On-screen keyboard (hold: help)", descriptor(c, 0, "L3")
    press(c, 0, {"START"})
    press(c, 0, {"R"})
    c.set_option("neost_p1_select", "osk")
    c.run(1)
    assert descriptor(c, 0, "SELECT") == "Virtual keyboard", descriptor(c, 0, "SELECT")
    c.set_option("neost_p1_l3", "none")
    c.run(1)
    press(c, 0, {"L3"}, hold=40)            # tenu : ni clavier ni aide, L3 n'est plus à eux
    assert osk_flags(c) == (False, False), f"L3 still opens the keyboard or the help: {osk_flags(c)}"
    c.set_option("neost_p1_l3", "key_z")
    c.run(1)
    assert descriptor(c, 0, "L3") == "Key Z", descriptor(c, 0, "L3")
    press(c, 0, {"L3"})
    press(c, 0, {"SELECT"})
    assert osk_flags(c) == (True, False), f"Select did not open the keyboard: {osk_flags(c)}"
    press(c, 0, {"A"})
    press(c, 0, {"SELECT"}, after=20)
    assert osk_flags(c) == (False, False), f"Select did not close the keyboard: {osk_flags(c)}"
    got = osk_typed(c)
    assert got == b" qza", f"typed {got!r}"
    return f"typed {got!r}: Start, R→Q, L3→Z, keyboard opened and closed by Select"


def case_input_direction_routes(module, work):
    """Les routes des quatre joueurs atteignent le clavier invité et tiennent sous reprise."""
    # Cconin du témoin OSK, avec SWAP D0 pour enregistrer le scancode.
    scancodes = OSK_TYPE_PRG[:]
    scancodes[1] = 0x0016
    scancodes.insert(6, 0x4840)
    scancodes[8] = 0x60F2
    profile = ("[Directions]\nmatch = osk type\n"
               "device3 = parallel\ndevice4 = parallel\n"
               "p1.dpad = wasd\np1.left_stick = cursor\np3.dpad = wasd\np4.left_stick = keypad\n")
    c = joy_core(module, work, {"neost_p2_right_stick": "keypad"},
                 name="OSKTYPE.PRG", prg=scancodes, profile=profile)
    c.set_port(2, 1)
    c.set_port(3, 1)
    assert descriptor(c, 0, "UP") == "WASD up"
    assert descriptor(c, 2, "DOWN") == "WASD down"
    press(c, 0, {"UP"})
    c.left_stick[0] = [32767, 0]
    c.run(4)
    c.left_stick.clear()
    c.run(6)
    c.right_sticks[1] = [32767, 0]
    c.run(4)
    c.right_sticks.clear()
    c.run(6)
    press(c, 2, {"DOWN"})
    c.left_stick[3] = [0, -32768]
    c.run(4)
    c.left_stick.clear()
    c.run(6)
    assert osk_typed(c) == bytes([0x11, 0x4D, 0x6C, 0x1F, 0x68]), osk_typed(c)

    c.set_option("neost_p1_dpad", "cursor")
    c.set_option("neost_p1_a", "key_up")
    c.run()
    assert descriptor(c, 0, "UP") == "Cursor keys up"
    c.pad[0] = {"UP", "A"}
    c.run(4)
    held = c.save_state()
    c.pad[0] = {"UP"}
    c.run(4)
    c.pad[0].clear()
    c.run(4)
    released = c.save_state()
    assert osk_typed(c)[-1:] == b"\x48" and len(osk_typed(c)) == 6
    assert c.load_state(held)
    c.pad[0] = {"UP"}
    c.run(4)
    c.pad[0].clear()
    c.run(4)
    assert c.save_state() == released, "directional key duplicated or stuck after reload"
    c.close()
    return "profiles and overrides routed four pads to cursor, WASD and keypad scancodes; shared keys replay exactly"


PROFILE_TEST = """\
[Witness]
match = osk type
p1.b = key_x Bomb
ports = swapped
source = bench
"""


def case_input_profile(module, work):
    """Profil du dossier système reconnu au nom du contenu : annonce, ports échangés, B
    tape X avec son libellé ; une option réglée à la main l'emporte ; l'option des
    profils les coupe ; l'aide reprend le mappage."""
    c = joy_core(module, work, profile=PROFILE_TEST, name="OSKTYPE.PRG", prg=OSK_TYPE_PRG)
    assert any("Input profile: Witness" in m for m in c.messages), c.messages[-3:]
    assert descriptor(c, 0, "B") == "Bomb (Key X)", descriptor(c, 0, "B")
    press(c, 0, {"B"})
    c.set_option("neost_p1_b", "key_c")
    c.run(1)
    assert descriptor(c, 0, "B") == "Key C", descriptor(c, 0, "B")
    press(c, 0, {"B"})
    c.set_option("neost_p1_b", "auto")
    c.set_option("neost_input_profiles", "disabled")
    c.run(1)
    assert descriptor(c, 0, "B") == "Fire", descriptor(c, 0, "B")
    press(c, 0, {"B"})
    got = osk_typed(c)
    assert got == b"xc", f"typed {got!r}"
    return f"profile matched by name; typed {got!r}; option wins, profiles can be switched off"


def case_input_devices(module, work):
    """Périphériques par port : la souris Atari au joueur 1 déplace le pointeur (pas de
    paquet joystick) ; le joystick revient ; « Turbo » tenu demande l'avance rapide."""
    c = joy_core(module, work, {"neost_p1_r2": "turbo"})
    from libretro_frontend import DEVICE_MOUSE
    c.set_port(0, 1 << 8 | DEVICE_MOUSE)                 # RETRO_DEVICE_SUBCLASS(MOUSE, 0)
    c.run(1)
    assert descriptor(c, 0, "B") == "Mouse left button", descriptor(c, 0, "B")
    press(c, 0, {"RIGHT", "UP"}, hold=10)
    assert all(port == 0 for port, _ in joy_log(c)), f"mouse sent joystick packets: {joy_log(c)}"
    n = len(joy_log(c))
    c.set_port(0, 1)                                      # automatique : joystick
    c.run(1)
    press(c, 0, {"B"})
    assert joy_log(c)[n:] == fire(1), joy_log(c)
    press(c, 0, {"R2"})
    assert [f for _, f in c.fastforward] == [True, False], c.fastforward
    c.set_option("neost_p1_dpad", "none")
    c.set_option("neost_p1_right_stick", "joystick")
    c.run()
    n = len(joy_log(c))
    press(c, 0, {"UP"})
    assert len(joy_log(c)) == n, "disabled D-pad moved the joystick"
    c.right_stick = [-32768, 0]
    c.run(4)
    c.right_stick = [0, 0]
    c.run(6)
    assert joy_log(c)[n:] == [(1, 0x04), (1, 0x00)], joy_log(c)[n:]
    return "mouse device moves no joystick; joystick back; held turbo toggles fast-forward"
# --- fin du lot B ---------------------------------------------------------------------


# --- Lot C : options du joueur, triches, lecteurs ---------------------------------------
def _cheat(c, index, enabled, code):
    import ctypes as C
    c.lib.retro_cheat_set.argtypes = [C.c_uint, C.c_bool, C.c_char_p]
    c.lib.retro_cheat_set(index, enabled, code.encode())


def _be32(raw, at):
    return int.from_bytes(raw[at:at + 4], "big")


def case_cheats(module, work):
    """Triches : écrites avant chaque trame émulée, conditionnelles, refusées si illisibles
    ou hors RAM, rejouées à l'identique après une reprise d'état, retirées par reset."""
    c, _ = core(module, work)
    assert c.load(None)
    c.run(300)
    assert _be32(c.ram(), 0x466) > 250, "_frclock not running"
    _cheat(c, 0, True, "$000466:00000000")          # _frclock remis à zéro avant chaque trame
    _cheat(c, 1, True, "000600:1234+000602=5A")
    cur = c.ram()[0x700]
    _cheat(c, 2, True, f"000700?{cur:02X}:{(cur ^ 0xA5):02X}")
    c.run(5)
    ram = c.ram()
    assert _be32(ram, 0x466) <= 2, f"_frclock {_be32(ram, 0x466)} despite the cheat"
    assert ram[0x600:0x603] == b"\x12\x34\x5A", ram[0x600:0x603].hex()
    assert ram[0x700] == cur ^ 0xA5, (ram[0x700], cur)
    n = len(c.messages)
    _cheat(c, 3, True, "zz:1")
    _cheat(c, 4, True, "F00000:01")                 # au-delà de la ST-RAM
    refused = [m for m in c.messages[n:] if "Cheat refused" in m]
    assert len(refused) == 2, c.messages[n:]
    state = c.save_state()
    c.run(5)
    after = c.save_state()
    assert c.load_state(state)
    c.run(5)
    assert c.save_state() == after, "cheat replay differs after a state load"
    c.lib.retro_cheat_reset()
    c.run(50)
    assert _be32(c.ram(), 0x466) > 40, "_frclock still held after retro_cheat_reset"
    return f"byte/word/long and conditional codes held, 2 refused ({refused[0]}), replayed, reset"


def case_french_messages(module, work):
    """RetroArch en français : les messages à l'écran du cœur passent en français."""
    c, _ = core(module, work, language=2)        # RETRO_LANGUAGE_FRENCH
    assert c.load(None)
    c.run(5)
    _cheat(c, 0, True, "zz")
    assert any("Triche refusée" in m for m in c.messages), c.messages
    return c.messages[-1]


def case_osd_errors_only(module, work):
    """Option « On-screen messages » sur Erreurs : le résumé du démarrage ne s'affiche
    plus, un avertissement si."""
    c, _ = core(module, work, {"neost_osd": "errors"})
    assert c.load(None)
    c.run(5)
    assert not c.messages, c.messages
    _cheat(c, 0, True, "zz")
    assert len(c.messages) == 1 and "Cheat refused" in c.messages[0], c.messages
    return "start-up summary hidden, warning shown"


def case_video_standard(module, work):
    """Norme vidéo imposée : un TOS US en PAL tourne à 50 Hz (quartz PAL), un TOS européen
    en NTSC à 60 Hz (quartz NTSC) ; la cadence annoncée tient (aucune réannonce)."""
    out = []
    for tos, std, fps, hz in (("etos192us.img", "pal", 50.0527, "50 Hz"),
                              ("etos192fr.img", "ntsc", 59.9578, "60 Hz")):
        c, _ = core(module, work / std, {"neost_tos": tos, "neost_video_standard": std})
        assert c.load(None)
        assert abs(c.av[3] - fps) < 0.01, (std, c.av[3])
        c.run(300)
        assert not c.av_infos, f"{std}: timing re-announced {c.av_infos}"
        assert hz in c.messages[0], c.messages
        assert c.lit_fraction() > 0.5, f"{std}: desktop not drawn"
        out.append(f"{tos} {std} {c.av[3]} Hz")
        c.close()
    return ", ".join(out)


def case_aspect_tv(module, work):
    """Les modes TV et le réglage de largeur changent la géométrie à chaud."""
    c, media = core(module, work, {"neost_aspect": "tv"})
    assert c.load(None)
    pal = c.av[2]
    assert 1.40 < pal < 1.55, pal
    c.run(300)
    geometry = c.frame[:2]
    c.av_infos.clear()
    c.set_option("neost_aspect", "tv_ntsc")
    c.run(5)
    assert c.geometries[-1][:2] == geometry and 1.15 < c.geometries[-1][2] < 1.30, c.geometries[-1]
    c.set_option("neost_aspect", "tv_pal")
    c.run(5)
    assert abs(c.geometries[-1][2] - pal) < 1e-3, c.geometries[-1]
    c.set_option("neost_crt_width", "110")
    c.run(5)
    assert abs(c.geometries[-1][2] - pal * 1.10) < 1e-3, c.geometries[-1]
    assert not c.av_infos, f"presentation changed emulated timing: {c.av_infos}"
    c.set_option("neost_crt_width", "100")
    c.set_option("neost_aspect", "monitor")
    c.run(5)
    assert c.geometries and abs(c.geometries[-1][2] - 1.4) < 1e-3, c.geometries
    c.lib.retro_unload_game()
    c.set_option("neost_aspect", "tv")
    c.set_option("neost_tos", "etos192us.img")
    assert c.load(None)
    ntsc = c.av[2]
    assert 1.15 < ntsc < 1.30 and ntsc < pal, (pal, ntsc)
    c.run(300)
    c.av_infos.clear()
    c.set_option("neost_aspect", "tv_pal")
    c.run(5)
    assert abs(c.geometries[-1][2] - pal) < 0.02 and not c.av_infos, (c.geometries[-1], c.av_infos)
    c.lib.retro_unload_game()

    playlist = media / "medium.m3u"
    write_floppy(media / "Desktop.st", {})
    playlist.write_text("#RES:med\nDesktop.st\n")
    c.set_option("neost_aspect", "square")
    c.set_option("neost_crt_width", "80")
    c.set_option("neost_framing", "active")
    assert c.load(playlist)
    c.run(1200)
    assert c.frame[:2] == (640, 200) and c.geometries[-1] == (640, 200, 3.2)
    picture = c.frame_hash()
    c.set_option("neost_aspect", "4:3")
    c.run(5)
    assert c.geometries[-1] == (640, 200, 1.3333)
    assert c.frame_hash() == picture, "aspect option changed the core's pixels"
    c.close()
    return f"TV 50 Hz {pal}, TV 60 Hz {ntsc}; fixed TV presets and CRT width tested live"


def _nflops_after_boot(c, path, frames=600):
    assert c.load(path), c.messages
    c.run(frames)
    return int.from_bytes(c.ram()[0x4A6:0x4A8], "big")


def case_drive_b(module, work):
    """Lecteur B : la deuxième disquette d'une liste y entre (« B: » au démarrage), et
    le TOS compte deux lecteurs ; débranché, il n'en compte qu'un."""
    c, media = core(module, work, {"neost_drive_b": "next"})
    n = _nflops_after_boot(c, media / "two.m3u")
    first = c.messages[0]
    assert "B: Public domain" in first, c.messages
    assert n == 2, f"_nflops {n} with drive B"
    c.close()
    c.set_option("neost_drive_b", "off")
    n_off = _nflops_after_boot(c, media / "diskA.st")
    assert n_off == 1, f"_nflops {n_off} with drive B disconnected"
    return f"{first} | _nflops 2, then 1 disconnected"


def _floppy_io_prg(pattern, *, drive=0, side=1, function=9):
    """Super, puis XBIOS 8 (lecture) ou 9 (écriture), piste 79, secteur 9.
    D0 est rangé à $600 et « DONE » à $604."""
    head = SUPER + [0x3F3C, 1, 0x3F3C, side, 0x3F3C, 79, 0x3F3C, 9, 0x3F3C, drive, 0x42A7, 0x487A]
    tail = [0x3F3C, function, 0x4E4E, 0x4FEF, 0x0014, 0x21C0, 0x0600, 0x21FC, 0x444F, 0x4E45, 0x0604] + LOOP
    ext = len(head) * 2                             # position du déplacement de pea d16(pc)
    data = (len(head) + 1 + len(tail)) * 2
    words = head + [data - ext] + tail
    words += [int.from_bytes(pattern[i:i + 2], "big") for i in range(0, 512, 2)]
    return words


def _floppy_probe_result(c):
    for _ in range(60):
        c.run(50)
        ram = c.ram()
        if ram[0x604:0x608] == b"DONE":
            return int.from_bytes(ram[0x600:0x604], "big", signed=True)
    raise AssertionError("floppy probe did not finish")


def case_floppy_drive_heads(module, work):
    """Un SF354 ignore la seconde face, indépendamment de la géométrie du média."""
    c, media = core(module, work, {"neost_clock": "fixed", "neost_drive_a_heads": "1"})
    folder = media / "probe"
    folder.mkdir()
    (media / "probe.gem").touch()
    write_floppy(media / "diskB.st", {})
    playlist = media / "heads.m3u"
    playlist.write_text("#BOOTA:1\n#BOOTB:2\n#AUTO:C:\\PROBE.PRG\ndiskA.st\ndiskB.st\nprobe.gem\n")
    for drive, side, operation, expected in ((0, 0, 8, 0), (0, 1, 8, -8), (0, 1, 9, -8), (1, 1, 8, 0)):
        write_prg(folder / "PROBE.PRG", _floppy_io_prg(bytes(512), drive=drive, side=side, function=operation))
        assert c.load(playlist), c.messages
        result = _floppy_probe_result(c)
        assert result == expected, (drive, side, operation, result, expected)
        c.lib.retro_unload_game()
    # L'entrée du programme se trouve au-delà des deux premiers secteurs
    # racine, sur la face sans tête de A:.
    dual = media / "Dual.st"
    files = {f"FILE{i:02}.TXT": b"data" for i in range(32)}
    files["GAME.PRG"] = (folder / "PROBE.PRG").read_bytes()
    write_floppy(dual, files)
    assert c.load(dual), c.messages
    assert "starts" not in c.messages[-1], "autorun read a directory entry on the inaccessible side"
    c.lib.retro_unload_game()
    c.set_option("neost_drive_a_heads", "2")
    assert c.load(dual) and "starts A:\\GAME.PRG" in c.messages[-1]
    c.close()
    return "side 1 readable on B, absent for sector read/write on single-sided A; side 0 still works"


def case_floppy_drive_a_disconnect(module, work):
    """Une M3U débranche A. Disc Control pilote B et la reprise conserve le tiroir."""
    c, media = core(module, work, {"neost_clock": "fixed"})
    folder = media / "probe"
    folder.mkdir()
    (media / "probe.gem").touch()
    write_prg(folder / "PROBE.PRG", _floppy_io_prg(bytes(512), drive=1, side=0, function=8))
    for disk in ("First.st", "Second.st"):
        write_floppy(media / disk, {})
    playlist = media / "B only.m3u"
    lines = "#AUTO:C:\\PROBE.PRG\nFirst.st | First\nSecond.st | Second\nprobe.gem\n"
    playlist.write_text("#NEOST-DRIVE-A:off\n" + lines)
    assert c.load(playlist), c.messages
    assert "B: First" in c.messages[-1], c.messages
    d = c.disk
    assert d.get_num_images() == 2 and d.get_image_index() == 0 and not d.get_eject_state()
    initial = c.save_state()
    assert _floppy_probe_result(c) == 0, c.messages
    assert d.set_eject_state(True) and d.set_image_index(1)
    pending = c.save_state()
    assert d.set_eject_state(False)
    assert c.load_state(pending) and d.get_eject_state() and d.get_image_index() == 1
    assert c.load_state(initial) and not d.get_eject_state() and d.get_image_index() == 0
    c.run()
    c.pad[0] = {"R3"}
    c.run()
    assert d.get_image_index() == 1
    c.pad[0].clear()
    c.lib.retro_unload_game()

    playlist.write_text("#NEOST-DRIVE-A:off\n#BOOTB:0\n" + lines)
    assert c.load(playlist)
    assert d.get_eject_state() and d.get_image_index() == d.get_num_images(), "explicit empty B ignored"
    c.lib.retro_unload_game()
    c.set_option("neost_drive_a", "on")
    assert c.load(playlist) and "A: First" in c.messages[-1]
    state_with_a = c.save_state()
    assert not c.load_state(initial), "B-only state restored with drive A connected"
    assert c.save_state() == state_with_a
    c.lib.retro_unload_game()

    c.set_option("neost_drive_a", "off")
    c.set_option("neost_drive_b", "off")
    assert c.load(media / "First.st"), c.messages
    assert d.get_eject_state()
    assert not d.set_image_index(0) and not d.set_eject_state(False)
    assert not c.load_state(initial), "B-only state restored with neither drive connected"
    c.lib.retro_unload_game()

    from run_cdrom import iso_image, WITNESS
    cd = media / "Optical.iso"
    cd.write_bytes(iso_image(WITNESS + bytes(2000))[0])
    playlist.write_text("First.st\nOptical.iso\n")
    assert c.load(playlist), c.messages
    assert d.get_num_images() == 2 and d.get_image_index() == 1 and not d.get_eject_state()
    optical = c.save_state()
    assert d.set_eject_state(True) and not d.set_image_index(0)
    assert d.set_image_index(1) and d.set_eject_state(False)
    assert c.load_state(optical) and not d.get_eject_state() and d.get_image_index() == 1
    c.close()
    return "B reads the startup floppy and keeps its tray on rollback; CD-ROM works with both floppy drives disconnected"


def case_floppy_selective_protection(module, work):
    """La languette déclarée suit le média après échange et reprise de l'état."""
    from ctypes import create_string_buffer
    c, media = core(module, work, {"neost_clock": "fixed"})
    folder = media / "probe"
    folder.mkdir()
    (media / "probe.gem").touch()
    pattern = (b"Protected disk probe!" * 32)[:512]
    write_prg(folder / "PROBE.PRG", _floppy_io_prg(pattern))
    protected = media / "Protected.st"
    writable = media / "Writable.st"
    write_floppy(protected, {})
    write_floppy(writable, {})
    playlist = media / "protect.m3u"
    entries = "#AUTO:C:\\PROBE.PRG\n#NEOST-READONLY\nProtected.st|Original\nWritable.st|Scores\nprobe.gem\n"
    playlist.write_text("#BOOTB:0\n" + entries)
    assert c.load(playlist), c.messages
    label = create_string_buffer(100)
    assert c.disk.get_image_label(0, label, len(label)) and b"write-protected" in label.value
    protected_state = c.save_state()
    assert _floppy_probe_result(c) == -13
    assert c.load_state(protected_state)
    disk = c.disk
    assert disk.set_eject_state(True) and disk.set_image_index(1) and disk.set_eject_state(False)
    assert _floppy_probe_result(c) == 0
    copy_root = work / "saves" / "neost" / "disks"
    score_copy, = copy_root.glob("img-*/Writable.st")
    assert score_copy.read_bytes()[-512:] == pattern and writable.read_bytes()[-512:] != pattern
    assert c.load_state(protected_state) and disk.get_image_index() == 0
    assert _floppy_probe_result(c) == -13, "protected flag lost on rollback"
    c.lib.retro_unload_game()

    playlist.write_text("#BOOTA:2\n#BOOTB:1\n" + entries)
    write_prg(folder / "PROBE.PRG", _floppy_io_prg(pattern, drive=1))
    assert c.load(playlist), c.messages
    assert _floppy_probe_result(c) == -13, "protected flag did not follow the floppy to drive B"
    c.lib.retro_unload_game()

    playlist.write_text("#BOOTA:1\n#BOOTB:2\n" + entries)
    assert c.load(playlist)
    c.set_option("neost_write_protect_b", "enabled")
    assert _floppy_probe_result(c) == -13, "live drive B write protection ineffective"
    copy, = copy_root.glob("img-*/Protected.st")
    assert copy.read_bytes() == protected.read_bytes()
    c.close()
    return "manifest protection survived drive changes and rollback, writable neighbor persisted; live B protection verified"


def case_floppy_write_options(module, work):
    """Languette de protection et écritures jetées : Flopwr réussit et atteint la copie
    privée par défaut ; protégée, il rend -13 (EWRPRO) ; jetées, il réussit mais la copie
    reste intacte à la fermeture. L'original n'est jamais écrit."""
    c, media = core(module, work)
    pattern = (b"NeoST-lot-C-" * 50)[:512]
    prg = media / "WRITE.PRG"
    write_prg(prg, _floppy_io_prg(pattern))
    last = 1439 * 512
    out = []
    for name, opts, want_d0, want_copy in (("Saved", {}, 0, True),
                                          ("Protected", {"neost_write_protect": "enabled"}, 0xFFFFFFF3, False),
                                          ("Discarded", {"neost_floppy_writes": "discard"}, 0, False)):
        disk = media / f"{name}.st"
        write_floppy(disk, {"WRITE.PRG": prg.read_bytes()})
        original = disk.read_bytes()
        c.set_option("neost_write_protect", "disabled")
        c.set_option("neost_floppy_writes", "save")
        for k, v in opts.items():
            c.set_option(k, v)
        assert c.load(disk), c.messages
        for _ in range(60):
            c.run(50)
            if c.ram()[0x604:0x608] == b"DONE":
                break
        ram = c.ram()
        assert ram[0x604:0x608] == b"DONE", f"{name}: program did not finish"
        d0 = _be32(ram, 0x600)
        c.close()
        copy, = (work / "saves" / "neost" / "disks").glob(f"img-*/{name}.st")
        written = copy.read_bytes()[last:last + 512] == pattern
        assert d0 == want_d0, f"{name}: Flopwr returned {d0:#x}"
        assert written == want_copy, f"{name}: private copy written={written}"
        assert disk.read_bytes() == original, f"{name}: original written"
        out.append(f"{name} d0={d0 - (1 << 32) if d0 >> 31 else d0} copy {'written' if written else 'intact'}")
    return ", ".join(out)


def diagnostic_cartridge(path, words):
    """ROM de diagnostic Atari, code superviseur à $FA0004."""
    words = [0xFA52, 0x235F, 0x46FC, 0x2700] + words
    path.write_bytes(struct.pack(f">{len(words)}H", *words))


def case_halt_recovery(module, work):
    """Un double bus fault arrête le MPU. STOP reste une instruction d'attente normale."""
    opts = {"neost_machine": "st", "neost_tos": "etos192fr.img", "neost_ram": "1m",
            "neost_clock": "fixed", "neost_fast_boot": "disabled", "neost_fast_floppy": "disabled"}
    c, media = core(module, work, opts)
    fault, stop = media / "fault.stc", media / "stop.stc"
    mark = [0x21FC, 0x4D41, 0x524B, 0x0604]
    # MOVEA.L #$2,SP puis ILLEGAL : la construction du cadre d'exception
    # écrit hors de la RAM au sommet de l'espace 24 bits.
    diagnostic_cartridge(fault, mark + [0x2E7C, 0, 0x0002, 0x4AFC] + LOOP)
    diagnostic_cartridge(stop, mark + [0x4E72, 0x2700] + LOOP)

    def restarts():
        return [s for s in c.messages if "Restarted after CPU halt at $" in s]

    assert c.load(fault), c.messages
    c.run(120)
    assert c.ram()[0x604:0x608] == b"MARK" and not restarts()
    c.set_option("neost_halt_reset_delay", "1")
    c.run(18)
    before = c.save_state()
    assert before and not restarts()
    start = len(restarts())
    for remaining in range(1, 61):
        c.run()
        if len(restarts()) > start:
            break
    assert 41 <= remaining <= 44 and len(restarts()) == start + 1, (remaining, c.messages)
    period = remaining + 18
    assert c.load_state(before)
    c.run(remaining - 1)
    assert len(restarts()) == start + 1
    c.run()
    assert len(restarts()) == start + 2, c.messages
    after = c.save_state()
    assert after and c.load_state(after)
    c.run(120)
    assert len(restarts()) == start + 2, "one-shot recovery repeated"
    c.lib.retro_reset()
    c.run(period + 2)
    assert len(restarts()) == start + 3, "manual reset did not re-arm recovery"
    c.set_option("neost_halt_reset_policy", "repeat")
    c.run(2 * period + 2)
    assert len(restarts()) == start + 5, c.messages
    assert c.load_state(before)
    c.av_enable = 0
    c.run(remaining)
    assert len(restarts()) == start + 5, "hidden frame published a restart message"
    c.av_enable = 3
    c.run(period + 2)
    assert len(restarts()) == start + 6, "hidden frame failed to advance recovery state"
    c.lib.retro_unload_game()

    assert c.load(stop), c.messages
    c.run(120)
    assert c.ram()[0x604:0x608] == b"MARK"
    assert len(restarts()) == start + 6, "ordinary STOP triggered crash recovery"
    c.close()
    return "double fault recovered after one emulated second, replayed at same frame; once, repeat, hidden frames and STOP checked"


def case_cartridge_with_media(module, work):
    """Une cartouche installée et une cartouche de M3U pilotent le même port réel."""
    from libretro_frontend import Core
    system, saves, media = sandbox(work)
    folder = system / "neost" / "cartridges"
    folder.mkdir()
    diagnostic_cartridge(folder / "installed.rom", [0x21FC, 0x494E, 0x5354, 0x0604] + LOOP)
    diagnostic_cartridge(media / "local.stc", [0x21FC, 0x4C4F, 0x434C, 0x0604] + LOOP)
    c = Core(module, system, saves, {"neost_system_cartridge": "installed.rom", "neost_clock": "fixed"})
    assert "installed.rom" in c.option_defs["neost_system_cartridge"]
    # La présence d'un PRG candidat à l'autorun ne doit pas écraser la cartouche.
    program = media / "GAME.PRG"
    write_prg(program, LOOP)
    write_floppy(media / "Game.st", {"GAME.PRG": program.read_bytes()})
    assert c.load(media / "Game.st"), c.messages
    c.run(30)
    assert c.ram()[0x604:0x608] == b"INST", c.messages
    first = c.save_state()
    assert first and c.disk.get_num_images() == 1
    c.lib.retro_unload_game()

    playlist = media / "combo.m3u8"
    playlist.write_text("local.stc\nGame.st\n")
    bundle = media / "combo.zip"
    from zipfile import ZipFile
    with ZipFile(bundle, "w") as archive:
        for path in (playlist, media / "Game.st", media / "local.stc"):
            archive.write(path, path.name)
    assert c.load(bundle), c.messages
    c.run(30)
    assert c.ram()[0x604:0x608] == b"LOCL", c.messages
    assert c.disk.get_num_images() == 1
    second = c.save_state()
    assert not c.load_state(first), "state from another cartridge accepted"
    assert c.load_state(second) and c.save_state() == second
    c.lib.retro_unload_game()

    playlist.write_text("local.stc\nlocal.stc\nGame.st\n")
    assert not c.load(playlist) and "Only one cartridge" in c.messages[-1]
    playlist.write_text("#AUTO:A:\\GAME.PRG\nlocal.stc\nGame.st\n")
    assert not c.load(playlist) and "cartridge port" in c.messages[-1]
    c.close()
    return "installed and zipped M3U cartridges boot with a floppy; port conflicts and foreign states refused"


def case_megaste_coprocessor(module, work):
    """Le CIR du 68881 répond à l'invité uniquement avec le socket peuplé."""
    c, media = core(module, work, {"neost_machine": "megaste", "neost_tos": "etos256fr.img",
                                    "neost_megaste_fpu": "enabled", "neost_clock": "fixed"})
    # Pile et vecteur de bus préparés avant move.w $FFFA40,d0.
    # Les deux chemins écrivent un témoin distinct, sans retour d'exception.
    probe = media / "FPUPROBE.stc"
    diagnostic_cartridge(probe, [0x2E7C, 0, 0x8000, 0x21FC, 0x00FA, 0x0024, 8,
                                 0x3038, 0xFA40, 0x21FC, 0x4650, 0x5521, 0x0604] + LOOP
                         + [0x21FC, 0x4D49, 0x5353, 0x0604] + LOOP)
    assert c.load(probe), c.messages
    c.run(40)
    assert c.ram()[0x604:0x608] == b"FPU!", c.messages
    assert any("Mega STE" in m for m in c.messages), c.messages
    state = c.save_state()
    c.run(2)
    assert c.load_state(state) and c.save_state() == state
    c.lib.retro_unload_game()
    c.set_option("neost_megaste_fpu", "disabled")
    assert c.load(probe)
    c.run(40)
    assert c.ram()[0x604:0x608] == b"MISS", "empty socket must cause a bus error"
    assert c.load_state(state), "the state must restore the installed FPU"
    c.lib.retro_reset()
    c.run(40)
    assert c.ram()[0x604:0x608] == b"FPU!", "FPU disappeared after restoring and restarting"
    c.close()
    return "MC68881 CIR read by guest code; empty socket caused a bus error; state refitted the FPU"


def case_personal_save_floppy(module, work):
    """Une disquette de sauvegarde formatée et persistante, isolée par contenu."""
    from ctypes import create_string_buffer
    c, media = core(module, work, {"neost_save_floppy": "enabled", "neost_drive_b": "empty",
                                  "neost_clock": "fixed"})
    game = media / "diskA.st"
    original = game.read_bytes()
    folder = media / "guest"
    folder.mkdir()
    (media / "guest.gem").touch()
    pattern = (b"NeoST save floppy " * 32)[:512]
    write_prg(folder / "WRITE.PRG", _floppy_io_prg(pattern))
    playlist = media / "game.m3u"
    playlist.write_text("#BOOTA:0\n#BOOTB:0\n#AUTO:C:\\WRITE.PRG\ndiskA.st\nguest.gem\n")

    assert c.load(playlist), c.messages
    disk = c.disk
    assert disk.get_num_images() == 2 and disk.get_image_index() == 2
    path_buf = create_string_buffer(4096)
    assert disk.get_image_path(1, path_buf, len(path_buf))
    save = Path(path_buf.value.decode())
    base = save.read_bytes()
    assert len(base) == 720 * 1024 and base[11:13] == b"\x00\x02"
    assert base[512:515] == base[2048:2051] == b"\xf9\xff\xff"
    assert sum(int.from_bytes(base[i:i + 2], "big") for i in range(0, 512, 2)) & 0xFFFF != 0x1234
    assert disk.set_eject_state(True) and disk.set_image_index(1) and disk.set_eject_state(False)
    for _ in range(60):
        c.run(50)
        if c.ram()[0x604:0x608] == b"DONE":
            break
    assert c.ram()[0x600:0x608] == b"\0\0\0\0DONE", "guest write failed"
    assert save.read_bytes()[-512:] == pattern and game.read_bytes() == original, "writeback"
    after_write = c.save_state()
    assert disk.set_eject_state(True) and disk.set_image_index(0) and disk.set_eject_state(False)
    assert c.load_state(after_write), "state with the save floppy"
    assert disk.get_image_index() == 1 and not disk.get_eject_state(), "restored tray"
    c.lib.retro_unload_game()

    assert c.load(playlist)
    assert save.read_bytes()[-512:] == pattern and disk.get_num_images() == 2, "persistence after reload"
    c.lib.retro_unload_game()
    assert c.load(game)
    assert disk.get_image_path(1, path_buf, len(path_buf))
    other = Path(path_buf.value.decode())
    assert other != save and other.read_bytes()[-512:] == bytes(512)
    c.lib.retro_unload_game()
    c.set_option("neost_save_floppy", "disabled")
    assert c.load(game) and disk.get_num_images() == 1
    c.close()
    return "formatted FAT12, guest write persisted, original intact, state and per-game isolation"


def case_fast_boot(module, work):
    """Démarrage accéléré : le TOS atteint ses lecteurs en moins de trames de l'hôte, et
    une reprise d'état pendant l'accélération se rejoue à l'identique."""
    c, _ = core(module, work, {"neost_tos": "etos256us.img", "neost_fast_floppy": "disabled"})
    runs = {}
    for mode in ("disabled", "enabled"):
        c.set_option("neost_fast_boot", mode)
        assert c.load(None)
        n = 0
        while int.from_bytes(c.ram()[0x4A6:0x4A8], "big") == 0 and n < 2000:
            c.run(1)
            n += 1
            if n == 2 and mode == "enabled":
                state = c.save_state()
                c.run(3)
                after = c.save_state()
                assert c.load_state(state)
                c.run(3)
                assert c.save_state() == after, "fast boot replay differs after a state load"
                assert c.load_state(state)
        runs[mode] = n
        c.close()
    assert runs["enabled"] < runs["disabled"], runs
    return f"host frames to the drives: {runs['disabled']} -> {runs['enabled']}"


def case_drive_leds(module, work):
    """Témoins (GET_LED_INTERFACE) : A s'allume pendant la lecture, B jamais ; éteints à
    la fermeture."""
    c, media = core(module, work, {"neost_fast_floppy": "disabled"})
    assert c.load(media / "diskA.st")
    seen = {0: 0, 1: 0}
    for _ in range(600):
        c.run(1)
        for k in seen:
            seen[k] += c.led.get(k, 0)
    assert seen[0] > 0 and seen[1] == 0, seen
    c.close()
    assert c.led.get(0) == 0 and c.led.get(1, 0) == 0, c.led
    return f"drive A lit {seen[0]} frames, drive B never"


def case_drive_overlay(module, work):
    """Les témoins vidéo suivent un accès réel et le tiroir, sans interface LED."""
    from libretro_frontend import Core, ENV

    class VideoOnlyIndicators(Core):
        def _env(self, cmd, data):
            if cmd in (ENV["GET_LED_INTERFACE"], ENV["GET_CAN_DUPE"]):
                return False
            return super()._env(cmd, data)

    system, saves, media = sandbox(work)
    c = VideoOnlyIndicators(module, system, saves, {
        "neost_floppy_indicators": "activity",
        "neost_fast_floppy": "disabled",
        "neost_fast_boot": "disabled",
        "neost_clock": "fixed",
    })
    folder = media / "probe"
    folder.mkdir()
    (media / "probe.gem").touch()
    write_floppy(media / "diskB.st", {})
    playlist = media / "lights.m3u"
    playlist.write_text("#BOOTA:1\n#BOOTB:2\n#AUTO:C:\\PROBE.PRG\ndiskA.st\ndiskB.st\nprobe.gem\n")

    def badge(drive):
        w, h, raw = c.frame
        assert (w, h) == (320, 200), (w, h)
        x = w - (26 - 12 * drive)
        return b"".join(raw[(y * w + x) * 4:(y * w + x + 11) * 4] for y in range(2, 12))

    def pixels(drive):
        raw = badge(drive)
        return {raw[i:i + 3] for i in range(0, len(raw), 4)}

    def color(r, g, b):
        return bytes((b, g, r))

    for drive, operation, mark in ((0, 8, color(110, 230, 160)), (1, 9, color(255, 115, 115))):
        write_prg(folder / "PROBE.PRG", _floppy_io_prg(bytes(512), drive=drive, function=operation))
        assert c.load(playlist)
        for _ in range(1600):
            c.run(1)
            if mark in pixels(drive):
                break
        else:
            raise AssertionError(f"missing operation {operation} on drive {drive}")
        assert mark not in pixels(1 - drive)
        assert _floppy_probe_result(c) == 0
        if drive == 0:
            c.lib.retro_unload_game()
    c.run(200)
    boot = c.save_state()
    assert boot is not None
    c.set_option("neost_floppy_indicators", "status")
    c.run(1)
    shown, mounted_a, mounted_b = c.frame, badge(0), badge(1)
    assert color(16, 20, 28) in pixels(0) and color(16, 20, 28) in pixels(1)
    after = c.save_state()
    assert c.load_state(boot)
    c.av_enable = 2
    c.run(1)
    assert c.frame != shown and color(16, 20, 28) not in pixels(0)
    assert c.save_state() == after
    c.av_enable = 3
    assert c.disk.set_eject_state(True)
    c.run(1)
    assert badge(0) != mounted_a and color(16, 20, 28) in pixels(0)
    c.set_option("neost_floppy_indicators", "off")
    c.run(1)
    assert color(16, 20, 28) not in pixels(0) and not c.led
    c.lib.retro_unload_game()
    c.set_option("neost_floppy_indicators", "status")
    c.set_option("neost_drive_b", "off")
    assert c.load(None)
    c.run(1)
    assert badge(1) != mounted_b and color(16, 20, 28) in pixels(1)
    c.close()
    return "A read, B write, ejected disk and hidden frame verified without a frontend LED interface"
# --- fin du lot C ---------------------------------------------------------------------


def case_osk_help_release(module, work):
    """Aide ouverte pendant qu'un bouton tient une touche du clavier virtuel : relâcher le
    bouton relâche la touche (avant le 2026-12-03 elle restait tenue, répétée par le TOS),
    pause de l'aide ou non."""
    hold = lambda btns, n: [frozenset(btns)] * n
    for pause in ("enabled", "disabled"):
        c = osk_core(module, work / pause, {"neost_help_pause": pause})
        play(c, hold({"L3"}, 3) + hold((), 3) + hold({"A"}, 3) + hold({"A", "START"}, 3) + hold((), 5)
             + hold({"B"}, 3) + hold((), 5))
        c.run(200)
        got = osk_typed(c)
        assert 1 <= len(got) <= 2, f"help pause {pause}: key stuck, typed {got!r}"
        c.close()
    return "a key held when help opens is released with its button"


def case_input_generic_analog(module, work):
    """Un frontend qui pose le type générique RETRO_DEVICE_ANALOG garde la manette."""
    c = joy_core(module, work)
    c.set_port(0, 5)
    press(c, 0, {"B"})
    got = joy_log(c)
    assert (1, 0x80) in got, f"fire lost with RETRO_DEVICE_ANALOG: {got}"
    return "RETRO_DEVICE_ANALOG reads as the default joypad"


def case_cheats_unload(module, work):
    """Les triches d'un contenu ne survivent ni à son déchargement ni à retro_deinit."""
    c, media = core(module, work)
    assert c.load(media / "diskA.st")
    c.run(5)
    _cheat(c, 0, True, "07F000:DEADBEEF")
    c.run(2)
    assert _be32(c.ram(), 0x7F000) == 0xDEADBEEF
    c.lib.retro_unload_game()
    assert c.load(media / "PDATS295.msa")
    c.run(5)
    assert _be32(c.ram(), 0x7F000) != 0xDEADBEEF, "cheat of the previous game applied"
    _cheat(c, 0, True, "07F000:DEADBEEF")
    c.close()
    c.lib.retro_init()
    assert c.load(media / "PDATS295.msa")
    c.run(5)
    assert _be32(c.ram(), 0x7F000) != 0xDEADBEEF, "cheat survived retro_deinit"
    return "cheats dropped at unload and deinit"


def case_siblings_many(module, work):
    """Plus de disquettes sœurs que la liste n'en garde : celle qu'on demande est montée."""
    import ctypes as C
    c, media = core(module, work)
    names = [f"Game {i}.{e}" for i in range(1, 10) for e in ("st", "msa", "dim")]
    for n in names:
        shutil.copy(media / "diskA.st", media / n)
    for n in names:
        assert c.load(media / n), n
        buf = C.create_string_buffer(512)
        assert c.disk.get_image_path(c.disk.get_image_index(), buf, 512)
        assert Path(buf.value.decode()).name == n, f"{n} asked, {buf.value.decode()} mounted"
        c.lib.retro_unload_game()
    return f"{len(names)} siblings, each mounted as asked"


def case_zip_odd_names(module, work):
    """Archive de disquettes aux noms que la liste .m3u lirait de travers (« # », « | »)."""
    import zipfile
    c, media = core(module, work)
    odd = [("#1 Game.st", "#2 Game.st")]
    if os.name != "nt":                             # « | » interdit dans un nom Windows
        odd.append(("Game|a.st", "Game|b.st"))
    for names in odd:
        with zipfile.ZipFile(media / "Multi.zip", "w") as z:
            for n in names:
                z.write(media / "diskA.st", n)
        assert c.load(media / "Multi.zip"), f"{names}: {c.messages[-1:]}"
        assert c.disk.get_num_images() == 2, names
        c.lib.retro_unload_game()
    return "names with # and | open"


def case_zip_interrupted(module, work):
    """Extraction d'archive interrompue (écriture refusée en cours de fichier) : rien de
    tronqué n'est gardé, le chargement suivant extrait l'image entière."""
    import zipfile
    if os.name == "nt":
        return "skipped on Windows (no RLIMIT_FSIZE)"
    import resource
    import signal
    signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
    c, media = core(module, work)
    with zipfile.ZipFile(media / "Game.zip", "w") as z:
        z.write(media / "diskA.st", "Game.st")
    soft, hard = resource.getrlimit(resource.RLIMIT_FSIZE)
    resource.setrlimit(resource.RLIMIT_FSIZE, (300000, hard))
    first = c.load(media / "Game.zip")
    resource.setrlimit(resource.RLIMIT_FSIZE, (soft, hard))
    assert not first, "a truncated extraction was loaded"
    assert c.load(media / "Game.zip"), c.messages
    got, = (work / "saves").rglob("Game.st")
    want = (media / "diskA.st").stat().st_size
    assert got.stat().st_size == want, f"cached image {got.stat().st_size} bytes, expected {want}"
    assert not list((work / "saves").rglob("*.part-*"))
    return "interrupted extraction leaves nothing; the next load unpacks the whole image"


def boot_failure_floppy(media):
    """Disquette qui devait démarrer seule (\\AUTO) et laisse la machine au bureau."""
    write_prg(media / "QUIT.PRG", [0x4267, 0x4E41])          # clr.w -(sp) ; trap #1 : Pterm0
    write_floppy(media / "Boots.st", {"AUTO/QUIT.PRG": (media / "QUIT.PRG").read_bytes(), "DATA.BIN": b"x" * 100})
    return media / "Boots.st"


def case_tos_fallback_runahead(module, work):
    """Repli de TOS sous anticipation, entre deux ROM de même version (EmuTOS UK et US,
    $0104) : l'état d'avant le redémarrage reconstruit l'ancienne machine et s'y charge."""
    import hashlib
    c, media = core(module, work, {"neost_clock": "fixed"})
    disk = boot_failure_floppy(media)

    def play(ahead):
        assert c.load(disk)
        seen, n = [], len(c.messages)
        for f in range(800):
            live = ahead and f >= 480                         # le repli vient vers la trame 550
            c.av_enable = 0 if live else 3
            c.run(1)
            if f >= 480:
                seen.append(hashlib.sha1(c.ram()).hexdigest())
            if live:
                s = c.save_state()
                assert s, f"serialize refused at frame {f}"
                for k in range(2):
                    c.av_enable = 3 if k else 0
                    c.run(1)
                assert c.load_state(s), f"state of frame {f} refused after the run-ahead frames"
        c.av_enable = 3
        msgs = c.messages[n:]
        c.lib.retro_unload_game()
        return seen, msgs
    plain, msgs = play(False)
    assert any("restarted with EmuTOS US" in m for m in msgs), msgs
    ahead, _ = play(True)
    bad = next((i for i in range(len(plain)) if plain[i] != ahead[i]), None)
    assert bad is None, f"run-ahead diverged at frame {480 + bad}"
    return "TOS fallback (same version, other ROM) replayed under run-ahead"


def case_netplay_join_after_tos_fallback(module, work):
    """Invité qui rejoint après le repli de TOS de l'hôte : même version, autre ROM — il
    prend la ROM de l'état. Un en-tête à la RAM absurde, ou un état abîmé, est refusé sans
    toucher à sa session."""
    import hashlib
    host, media = core(module, work / "host", {"neost_clock": "fixed"})
    assert host.load(boot_failure_floppy(media))
    host.run(900)
    assert any("restarted with EmuTOS US" in m for m in host.messages), host.messages
    blob = host.save_state()
    ahead = []
    for _ in range(60):
        host.run(1)
        ahead.append(hashlib.sha1(host.ram()).hexdigest())
    host.lib.retro_unload_game()
    shutil.rmtree(work / "host" / "saves")
    guest, gmedia = core(module, work / "guest", {"neost_clock": "fixed"})
    assert guest.load(boot_failure_floppy(gmedia))
    guest.run(30)
    guest.savestate_context = 3
    before = guest.save_state()
    for ram in (0x10, 0x10001, 5000001, 3 << 20):
        forged = bytearray(blob)
        forged[14 + 7:14 + 11] = ram.to_bytes(4, "little")
        assert not guest.load_state(bytes(forged)), f"RAM size {ram:#x} of a forged header accepted"
        assert guest.save_state() == before, f"RAM size {ram:#x}: guest session changed"
    broken = bytearray(blob)
    broken[14 + 5000] ^= 0xFF
    assert not guest.load_state(bytes(broken)) and guest.save_state() == before, "damaged state changed the session"
    assert guest.load_state(blob), "the guest refused the host's state after its TOS fallback"
    for i, h in enumerate(ahead):
        guest.run(1)
        assert hashlib.sha1(guest.ram()).hexdigest() == h, f"guest diverged from the host at frame {i}"
    return "guest takes the host's ROM after its fallback; forged RAM sizes and damaged states refused untouched"


def case_state_callback_key(module, work):
    """Touche tenue par le rappel clavier au moment de la sauvegarde (F2 de la sauvegarde
    rapide) : relâchée dans l'état repris si l'hôte ne la tient plus ; tenue encore, la
    reprise n'envoie rien et une reprise par trame joue comme sans reprise ; un redémarrage
    de la Machine pendant la tenue ne perd pas le relâchement."""
    c = osk_core(module, work)
    c.key("a", True)
    c.run(3)
    blob = c.save_state()
    c.key("a", False)
    c.run(100)
    assert osk_typed(c) == b"a"
    assert c.load_state(blob)
    c.run(200)
    got = osk_typed(c)
    assert 1 <= len(got) <= 2, f"key stuck after the state was loaded: {got!r}"
    c.tap("b")
    c.run(20)
    assert osk_typed(c) == got + b"b", osk_typed(c)

    start = c.save_state()
    script = [("c", True)] + [None] * 60 + [("c", False)] + [None] * 10 + [("LSHIFT", True), ("d", True)] + [None] * 4 \
        + [("d", False), ("LSHIFT", False)] + [None] * 30
    out = []
    for ahead in (False, True):
        assert c.load_state(start)
        for ev in script:
            if ev:
                c.key(*ev)
            c.av_enable = 0 if ahead else 3
            c.run(1)
            if ahead:
                s = c.save_state()
                for k in range(2):
                    c.av_enable = 3 if k else 0
                    c.run(1)
                assert c.load_state(s)
        c.av_enable = 3
        c.run(1)
        s = c.save_state()
        out.append((osk_typed(c), osk_parts(s)[0]))
    assert out[0][0] == out[1][0], (out[0][0], out[1][0])
    assert out[0][1] == out[1][1], f"run-ahead state differs: {state_diff(out[0][1], out[1][1])}"
    return f"typed {out[0][0]!r} with and without run-ahead; nothing stuck after a load"


def _flopwr_twice_prg(dev, first, second):
    """Flopwr de `first` (piste 79, face 1, secteur 9) du lecteur `dev`, « ONE! » à $604,
    attend $610 non nul, Flopwr de `second` (secteur 8), « TWO! » à $60C."""
    flop = lambda sec: [0x3F3C, 1, 0x3F3C, 1, 0x3F3C, 79, 0x3F3C, sec, 0x3F3C, dev, 0x42A7, 0x487A]
    tail = [0x3F3C, 9, 0x4E4E, 0x4FEF, 0x14]
    words = SUPER + [0x42B8, 0x0610] + flop(9)
    one = len(words)
    words += [0] + tail + [0x21C0, 0x600, 0x21FC, 0x4F4E, 0x4521, 0x604, 0x4AB8, 0x0610, 0x67FA] + flop(8)
    two = len(words)
    words += [0] + tail + [0x21C0, 0x608, 0x21FC, 0x5457, 0x4F21, 0x60C] + LOOP
    data = len(words) * 2
    words[one], words[two] = data - one * 2, data + 512 - two * 2
    for p in (first, second):
        words += [int.from_bytes(p[i:i + 2], "big") for i in range(0, 512, 2)]
    return words


def case_floppy_writes_toggle(module, work):
    """Écritures jetées puis gardées en cours de partie, en A puis en B : la copie privée
    reçoit la disquette entière, pas les seuls secteurs écrits ensuite. Un état pris
    écritures jetées ne coupe pas la recopie de la session qui le reprend."""
    import ctypes as C
    p1, p2 = (b"NeoST-toggle-1-" * 40)[:512], (b"neost-toggle-2-" * 40)[:512]
    for dev in (0, 1):
        w = work / str(dev)
        c, media = core(module, w, {"neost_floppy_writes": "discard", "neost_drive_b": "next"})
        write_prg(media / "W.PRG", _flopwr_twice_prg(dev, p1, p2))
        write_floppy(media / "Dsk 1.st", {"W.PRG": (media / "W.PRG").read_bytes()})
        write_floppy(media / "Dsk 2.st", {"X.TXT": b"hello"})
        copy = lambda: next((w / "saves" / "neost" / "disks").glob(f"img-*/Dsk {dev + 1}.st")).read_bytes()

        def until(tag, at):
            for _ in range(60):
                c.run(50)
                if c.ram()[at:at + 4] == tag:
                    return
            raise AssertionError(f"drive {dev}: {tag!r} not reached")
        assert c.load(media / "Dsk 1.st")
        until(b"ONE!", 0x604)
        assert copy()[1439 * 512:1440 * 512] == bytes(512), "discarded write reached the copy"
        blob = c.save_state()
        c.set_option("neost_floppy_writes", "save")
        c.run(2)
        assert copy()[1439 * 512:1440 * 512] == p1, f"drive {dev}: earlier write missing from the copy"
        assert c.load_state(blob)
        C.memmove(c.lib.retro_get_memory_data(2) + 0x613, b"\x01", 1)
        until(b"TWO!", 0x60C)
        c.close()
        got = copy()
        assert got[1439 * 512:1440 * 512] == p1 and got[1438 * 512:1439 * 512] == p2, f"drive {dev}: copy incomplete"
        assert got[1440 * 512 - 512 * 3:1440 * 512 - 1024] == bytes(512)
    return "discarded then saved: whole disk in the private copy, drives A and B"


def case_floppy_writes_conflict(module, work):
    """La réactivation des écritures et le secteur suivant respectent une copie privée modifiée."""
    import ctypes as C
    c, media = core(module, work, {"neost_floppy_writes": "discard"})
    write_prg(media / "W.PRG", _flopwr_twice_prg(0, b"A" * 512, b"B" * 512))
    write_floppy(media / "Dsk.st", {"W.PRG": (media / "W.PRG").read_bytes()})
    assert c.load(media / "Dsk.st")

    def until(tag, at):
        for _ in range(60):
            c.run(50)
            if c.ram()[at:at + 4] == tag:
                return
        raise AssertionError(f"{tag!r} not reached")

    until(b"ONE!", 0x604)
    path = next((work / "saves" / "neost" / "disks").glob("img-*/Dsk.st"))
    changed = path.read_bytes()[:-512] + b"X" * 512
    path.write_bytes(changed)
    c.set_option("neost_floppy_writes", "save")
    c.run(2)
    assert path.read_bytes() == changed, "toggle overwrote external changes"
    C.memmove(c.lib.retro_get_memory_data(2) + 0x613, b"\x01", 1)
    until(b"TWO!", 0x60C)
    c.close()
    assert path.read_bytes() == changed, "subsequent sector write overwrote external changes"
    return "external changes preserved across toggle and subsequent write"


def case_ctr_floppy(module, work):
    """La disquette CT Raw passe par le chargement, Disc Control et les états."""
    import zipfile
    from zlib import crc32

    def record(tag, body=b""):
        head = tag + struct.pack(">I", 12 + len(body))
        return head + struct.pack(">I", crc32(head + bytes(4) + body)) + body

    def pack(decoded, encoded):
        head = struct.pack(">4s4I", b"PACK", len(decoded), crc32(decoded), len(encoded), crc32(encoded))
        return head + struct.pack(">I", crc32(head + bytes(4))) + encoded

    track = b"\x92\x54" * 6250
    timing = pack(struct.pack(">I", 250), b"\xfa\0")
    flux = pack(track, struct.pack(">BH", 1, len(track)) + track)
    raw = struct.pack(">2I", len(timing), len(flux)) + timing + flux
    image = (record(b"CAPS") + record(b"DATA", struct.pack(">4I", len(raw), len(raw) * 8, 0, 1))
             + raw + record(b"TRCK", struct.pack(">4I", 0, 0, 0, 1)))
    c, media = core(module, work, {"neost_clock": "fixed"})
    plain = media / "Track.ctr"
    plain.write_bytes(image)
    assert c.load(plain), c.messages
    c.run(40)
    first = c.save_state()
    assert first and c.load_state(first)
    c.lib.retro_unload_game()
    with zipfile.ZipFile(media / "Track.zip", "w") as archive:
        archive.writestr("Track.ctr", image)
    playlist = media / "Raw.m3u"
    playlist.write_text("diskA.st\nTrack.zip | CT Raw\n")
    assert c.load(playlist), c.messages
    assert c.disk.set_eject_state(True) and c.disk.set_image_index(1) and c.disk.set_eject_state(False)
    second = c.save_state()
    assert c.disk.set_eject_state(True) and c.load_state(second)
    assert c.disk.get_image_index() == 1 and not c.disk.get_eject_state()
    broken = media / "Broken.ctr"
    broken.write_bytes(image[:-1])
    c.lib.retro_unload_game()
    assert not c.load(broken), "truncated CT Raw image was mounted"
    c.close()
    return "CT Raw mounted directly and from a zipped playlist entry; states restore it and truncated images are refused"


def scp_image(st, tracks, sectors=9, turns=2):
    """Image SCP (spécification v2.5) des premières pistes d'une .st : cellules MFM, puis intervalles de 25 ns."""
    import struct

    def crc(data):
        value = 0xFFFF
        for byte in data:
            value ^= byte << 8
            for _ in range(8):
                value = ((value << 1) ^ 0x1021 if value & 0x8000 else value << 1) & 0xFFFF
        return value

    out = bytearray(16 + 4 * 168)
    for index in range(tracks * 2):
        cells = []

        def put(data):
            for byte in data:
                for k in range(7, -1, -1):
                    bit = byte >> k & 1
                    cells.append(int(not bit and not (cells and cells[-1])))
                    cells.append(bit)

        def field(body):
            put(bytes(12))
            cells.extend(int(c) for c in f"{0x4489:016b}" * 3)
            put(body + crc(b"\xA1\xA1\xA1" + body).to_bytes(2, "big"))

        put(b"\x4E" * 60)
        for sector in range(sectors):
            at = (index * sectors + sector) * 512
            field(bytes([0xFE, index // 2, index % 2, sector + 1, 2]))
            put(b"\x4E" * 22)
            field(b"\xFB" + st[at:at + 512])
            put(b"\x4E" * 40)
        put(b"\x4E" * (6250 - len(cells) // 16))
        times = [80 * i + 40 for i, cell in enumerate(cells) if cell]
        flux = struct.pack(f">{len(times)}H", *(b - a for a, b in zip([0] + times, times)))
        start = len(out)
        struct.pack_into("<I", out, 16 + 4 * index, start)
        out += b"TRK" + bytes([index])
        for turn in range(turns):
            out += struct.pack("<3I", 80 * len(cells), len(times), 4 + 12 * turns + turn * len(flux))
        out += flux * turns
    struct.pack_into("<3s9BI", out, 0, b"SCP", 0x25, 0x15, turns, 0, tracks * 2 - 1, 1, 0, 0, 0, sum(out[16:]))
    return bytes(out)


def case_scp_floppy(module, work):
    """Capture SCP (SuperCard Pro) : le flux démarre un programme, directement et depuis un zip ; état repris ;
    les écritures vont au compagnon, jamais dans la capture ; fichier tronqué refusé."""
    import zipfile

    c, media = core(module, work, {"neost_clock": "fixed"})
    write_prg(media / "GAME.PRG", SUPER + [0x21FC, 0x4741, 0x4D45, 0x0604] + LOOP)
    write_floppy(media / "plain.st", {"GAME.PRG": (media / "GAME.PRG").read_bytes()})
    image = scp_image((media / "plain.st").read_bytes(), 4)
    (media / "plain.st").unlink()
    plain = media / "Flux.scp"
    plain.write_bytes(image)

    def started():
        for _ in range(60):
            c.run(50)
            if c.ram()[0x604:0x608] == b"GAME":
                return True
        return False

    assert c.load(plain), c.messages
    assert started(), "the program on the SCP floppy did not start"
    state = c.save_state()
    assert state and c.load_state(state)
    c.run(5)
    c.lib.retro_unload_game()
    assert plain.read_bytes() == image, "the capture was rewritten"
    with zipfile.ZipFile(media / "Packed.zip", "w", zipfile.ZIP_DEFLATED) as archive:
        archive.writestr("Flux.scp", image)
    assert c.load(media / "Packed.zip"), c.messages
    assert started(), "the program on the zipped SCP floppy did not start"
    c.lib.retro_unload_game()
    broken = media / "Broken.scp"
    broken.write_bytes(image[:-5000])
    assert not c.load(broken), "truncated SCP image was mounted"
    c.close()
    return "SCP flux boots a program, plain and zipped; state restored, capture untouched, truncated file refused"


def case_archive_as_disk(module, work):
    """Archive dans une liste .m3u ou choisie dans Disc Control : sa disquette est montée,
    pas les octets de l'archive ; sans disquette, l'insertion est refusée. L'état se
    reprend ailleurs, où l'archive n'a pas encore été extraite."""
    import ctypes as C
    import zipfile
    from libretro_frontend import Game

    def setup(w):
        c, media = core(module, w, {"neost_clock": "fixed"})
        write_prg(media / "GAME.PRG", SUPER + [0x21FC, 0x4741, 0x4D45, 0x0604] + LOOP)
        write_floppy(media / "Disk2.st", {"GAME.PRG": (media / "GAME.PRG").read_bytes()})
        with zipfile.ZipFile(media / "Disk2.zip", "w") as z:
            z.write(media / "Disk2.st", "Disk2.st")
        (media / "Disk2.st").unlink()
        with zipfile.ZipFile(media / "Text.zip", "w") as z:
            z.writestr("README.TXT", "nothing")
        (media / "z.m3u").write_text("Disk2.zip\ndiskA.st\n")
        return c, media
    c, media = setup(work / "a")
    assert c.load(media / "z.m3u"), c.messages
    for _ in range(40):
        c.run(50)
        if c.ram()[0x604:0x608] == b"GAME":
            break
    assert c.ram()[0x604:0x608] == b"GAME", "the zipped floppy of the playlist did not start"
    blob = c.save_state()
    assert blob and c.load_state(blob) and c.disk.get_image_index() == 0
    c.lib.retro_unload_game()
    assert c.load(media / "two.m3u")
    c.run(5)
    for name, want in (("Text.zip", False), ("Disk2.zip", True)):
        g = Game(str(media / name).encode(), None, 0, None)
        c.disk.set_eject_state(True)
        assert c.disk.replace_image_index(1, C.byref(g)) and c.disk.set_image_index(1)
        assert c.disk.set_eject_state(False) == want, f"{name}: insert returned {not want}"
    shutil.rmtree(work / "a" / "saves")
    guest, gmedia = setup(work / "b")
    shutil.copy(media / "Disk2.zip", gmedia / "Disk2.zip")   # la même archive (dates comprises)
    assert guest.load(gmedia / "z.m3u")
    shutil.rmtree(work / "b" / "saves")
    assert guest.load_state(blob), "state of a zipped floppy refused where it was not unpacked"
    return "zipped floppies mounted from a playlist and from Disc Control; a zip without floppy refused"


def case_autorun_other_disk(module, work):
    """« Restart » avec une autre disquette dans A : le programme de la première n'y est pas,
    le bureau s'ouvre (pas d'alerte « fichier introuvable ») ; la première remise, il repart."""
    c, media = core(module, work, {"neost_tos": "etos192us.img"})
    write_prg(media / "GAME.PRG", SUPER + [0x21FC, 0x4741, 0x4D45, 0x0604] + LOOP)
    write_floppy(media / "Dsk 1.st", {"GAME.PRG": (media / "GAME.PRG").read_bytes()})
    write_floppy(media / "Dsk 2.st", {"X.TXT": b"hello"})

    def swap(i):
        c.disk.set_eject_state(True)
        assert c.disk.set_image_index(i) and c.disk.set_eject_state(False)
        c.lib.retro_reset()
        c.run(900)
    assert c.load(media / "Dsk 1.st")
    c.run(900)
    assert c.ram()[0x604:0x608] == b"GAME"
    swap(1)
    with_disk2 = c.frame_hash()
    swap(0)
    assert c.ram()[0x604:0x608] == b"GAME", "disk 1 no longer starts its program"
    c.close()
    # Témoin : la même deuxième disquette chargée seule, qui n'a rien à lancer.
    c.lib.retro_init()
    shutil.copy(media / "Dsk 2.st", media / "Alone.st")
    assert c.load(media / "Alone.st")
    c.run(900)
    c.lib.retro_reset()
    c.run(900)
    assert c.frame_hash() == with_disk2, "the desktop of disk 2 differs from a plain boot (alert?)"
    return "autostart skipped on a disk without its program, back with the right one"


def case_hard_disk_old_state(module, work):
    """État de disque dur repris dans une AUTRE session, la copie privée écrite depuis : le
    disque redevient celui de l'état (secteur écrit après défait, à la fermeture aussi), un
    état d'après l'écriture le rend ; sauver, fermer et reprendre sans autre écriture joue."""
    pattern = (b"NEOST-ACSI-OVERLAY" * 29)[:512]
    sector = (2 + 1000) * 512

    def disk_copy(w):
        copy, = (w / "saves" / "neost" / "harddisks").glob("by-image/Games.hd/img-*/img-*.hd")
        return copy.read_bytes()[sector:sector + 512]
    c, media = core(module, work, {"neost_fast_boot": "disabled"})
    write_prg(media / "HDW.PRG", hd_writer_prg(pattern))
    write_hard_disk(media / "Games.hd", {"AUTO/HDW.PRG": (media / "HDW.PRG").read_bytes()})
    original = (media / "Games.hd").read_bytes()
    assert c.load(media / "Games.hd")
    c.run(100)
    before = c.save_state()
    c.run(1400)
    assert pattern in c.ram(), "C:\\AUTO\\HDW.PRG did not run"
    after = c.save_state()
    c.lib.retro_unload_game()
    assert disk_copy(work) == pattern

    assert c.load(media / "Games.hd")                 # session 2 : fermée sur l'état d'après
    assert c.load_state(after), "state refused in the next session"
    c.run(60)
    assert pattern in c.ram()
    c.lib.retro_unload_game()
    assert disk_copy(work) == pattern

    assert c.load(media / "Games.hd")                 # session 3 : fermée sur l'état d'avant
    assert c.load_state(before), "older state refused"
    c.run(3)
    c.lib.retro_unload_game()
    assert disk_copy(work) == bytes(512), "the later write survived under an earlier state"

    assert c.load(media / "Games.hd")                 # session 4 : l'état d'après, de nouveau
    assert c.load_state(after)
    c.run(60)
    assert pattern in c.ram()
    c.close()
    assert disk_copy(work) == pattern
    assert (media / "Games.hd").read_bytes() == original, "original image written"

    # Disque installé entre-temps (secteurs 1100 et 1101, sessions d'avant) : chaque état rend
    # le disque entier de SA session, chez soi comme chez un joueur à l'autre disque installé.
    path, = (work / "saves" / "neost" / "harddisks").glob("by-image/Games.hd/img-*/img-*.hd")

    def install(p, lba, byte):
        with open(p, "r+b") as f:
            f.seek(lba * 512)
            f.write(bytes([byte]) * 512)
    install(path, 1100, 0x11)
    install(path, 1101, 0x22)
    installed = path.read_bytes()
    c.lib.retro_init()
    assert c.load(media / "Games.hd")
    c.run(30)
    full = c.save_state()
    assert full and b"\x11" * 512 in full and b"\x22" * 512 in full, "state without the installed sectors"
    assert c.load_state(before)
    again = c.save_state()
    assert b"\x11" * 512 not in again, "older state still carries the newer installation"
    assert c.load_state(full)
    c.lib.retro_unload_game()
    assert path.read_bytes() == installed, "state of this session: the installed disk changed"
    assert c.load(media / "Games.hd") and c.load_state(before)
    c.close()
    assert path.read_bytes() == original, "older state: the disk is not as it was then"

    other = work / "player2"
    other.mkdir()
    g, gmedia = core(module, other)
    shutil.copy(media / "Games.hd", gmedia / "Games.hd")
    assert g.load(gmedia / "Games.hd")
    g.lib.retro_unload_game()
    gpath, = (other / "saves" / "neost" / "harddisks").glob("by-image/Games.hd/img-*/img-*.hd")
    install(gpath, 1101, 0x33)
    install(gpath, 1102, 0x44)
    assert g.load(gmedia / "Games.hd")
    g.run(10)
    assert g.load_state(full), "a player with another installed disk refused the state"
    assert osk_parts(g.save_state())[0][-600:] == osk_parts(full)[0][-600:], "the state's disk base is not taken over"
    g.close()
    assert gpath.read_bytes() == installed, "player 2 does not have the disk of the state"
    return "states restore their own whole disk in later sessions and for another player; the original is untouched"


def case_hard_disk_runahead(module, work):
    """Disque dur installé par des sessions d'avant, sous anticipation à une instance : les
    états n'en portent que le nom (petits), la partie joue comme sans anticipation à travers
    une écriture, et un tel état est refusé une fois le disque changé (contenu fermé, rouvert),
    jamais mêlé ; un état ordinaire, lui, se reprend."""
    import hashlib
    pattern = (b"NEOST-ACSI-OVERLAY" * 29)[:512]
    c, media = core(module, work, {"neost_clock": "fixed"})
    write_prg(media / "HDW.PRG", hd_writer_prg(pattern))
    write_hard_disk(media / "Games.hd", {"AUTO/HDW.PRG": (media / "HDW.PRG").read_bytes()})
    with open(media / "Games.hd", "r+b") as f:
        f.truncate(16 << 20)
    assert c.load(media / "Games.hd")
    c.lib.retro_unload_game()
    path, = (work / "saves" / "neost" / "harddisks").glob("by-image/Games.hd/img-*/img-*.hd")
    data = os.urandom(4 << 20)
    with open(path, "r+b") as f:
        f.seek(8 << 20)
        f.write(data)
    installed = path.read_bytes()

    def play(ahead):
        path.write_bytes(installed)
        assert c.load(media / "Games.hd")
        seen, sizes = [], set()
        for f in range(700):
            live = ahead and f >= 100
            c.av_enable = 0 if live else 3
            c.run(1)
            seen.append(hashlib.sha1(c.ram()).hexdigest())
            if live:
                c.savestate_context = 1
                s = c.save_state()
                assert s, f"serialize refused at frame {f}"
                sizes.add(int.from_bytes(s[10:14], "little"))
                for k in range(2):
                    c.av_enable = 3 if k else 0
                    c.run(1)
                assert c.load_state(s), f"state of frame {f} refused"
        c.av_enable, c.savestate_context = 3, None
        assert pattern in c.ram(), "C:\\AUTO\\HDW.PRG did not run"
        return seen, sizes
    plain, _ = play(False)
    c.lib.retro_unload_game()
    after = path.read_bytes()
    assert after != installed
    ahead, sizes = play(True)
    bad = next((i for i in range(len(plain)) if plain[i] != ahead[i]), None)
    assert bad is None, f"run-ahead diverged at frame {bad}"
    assert max(sizes) < 4 << 20, f"run-ahead state of {max(sizes)} bytes carries the installed disk"
    c.savestate_context = 1
    local = c.save_state()
    c.savestate_context = None
    full = c.save_state()
    assert int.from_bytes(full[10:14], "little") > int.from_bytes(local[10:14], "little") + (4 << 20)
    assert c.load_state(local) and c.load_state(full)
    c.lib.retro_unload_game()
    assert path.read_bytes() == after, "run-ahead left another disk"
    assert c.load(media / "Games.hd")                  # le secteur écrit est passé dans la base
    before = c.save_state()
    assert not c.load_state(local), "run-ahead state accepted over another disk"
    assert c.save_state() == before, "a refused state changed the session"
    assert c.load_state(full), "ordinary state refused in the next session"
    c.close()
    assert path.read_bytes() == after
    return f"run-ahead states of {max(sizes) >> 10} KB over a 4 MiB installation; same play, same disk; refused elsewhere"


def case_hard_disk_restart_runahead(module, work):
    """Écriture sur C: puis redémarrage automatique (plus de mémoire) sous anticipation : le
    disque rendu par la Machine d'avant change la base du montage ; l'état par référence
    retrouve la sienne, et la partie joue comme sans anticipation."""
    import hashlib
    pattern = (b"NEOST-ACSI-OVERLAY" * 29)[:512]
    # hd_writer_prg, sa relecture (mot 23) remplacée par bra.w vers une écriture au-delà de
    # 1 Mo puis un plantage : move.l #$4E4F5354,$180000 ; illegal.
    prg = hd_writer_prg(pattern)
    prg[23:25] = [0x6000, (len(prg) - 24) * 2]
    prg += [0x23FC, 0x4E4F, 0x5354, 0x0018, 0x0000, 0x4AFC] + LOOP
    c, media = core(module, work, {"neost_clock": "fixed", "neost_fast_boot": "disabled"})
    write_prg(media / "HDW.PRG", prg)
    write_hard_disk(media / "Games.hd", {"AUTO/HDW.PRG": (media / "HDW.PRG").read_bytes()})
    out = []
    for ahead in (False, True):
        assert c.load(media / "Games.hd")
        path, = (work / "saves" / "neost" / "harddisks").glob("by-image/Games.hd/img-*/img-*.hd")
        # Un secteur des sessions d'avant : la base n'est pas vide, son seul nom ne suffit pas.
        c.lib.retro_unload_game()
        disk = bytearray((media / "Games.hd").read_bytes())
        disk[1100 * 512:1101 * 512] = bytes([0x11]) * 512
        path.write_bytes(disk)
        assert c.load(media / "Games.hd")
        seen, n = [], len(c.messages)
        for f in range(800):
            c.av_enable = 0 if ahead else 3
            c.run(1)
            seen.append((c.lib.retro_get_memory_size(2), hashlib.sha1(c.ram()).hexdigest()))
            if ahead:
                c.savestate_context = 1
                s = c.save_state()
                assert s
                for k in range(2):
                    c.av_enable = 3 if k else 0
                    c.run(1)
                assert c.load_state(s), f"state of frame {f} refused"
        c.av_enable, c.savestate_context = 3, None
        assert any("more memory" in m for m in c.messages[n:]), c.messages[n:]
        c.lib.retro_unload_game()
        disk[1002 * 512:1003 * 512] = pattern
        assert path.read_bytes() == disk, "another disk after the session"
        out.append(seen)
    bad = next((i for i in range(len(out[0])) if out[0][i] != out[1][i]), None)
    assert bad is None, f"run-ahead diverged at frame {bad}: {out[0][bad]} -> {out[1][bad]}"
    return "write then automatic restart replayed under run-ahead"


def case_hard_disk_standalone(module, work):
    """Copie privée ouverte elle-même (pas d'original à comparer) : un état se reprend tant
    que le disque n'a pas changé, il est refusé ensuite, jamais mêlé."""
    pattern = (b"NEOST-ACSI-OVERLAY" * 29)[:512]
    c, media = core(module, work, {"neost_fast_boot": "disabled"})
    write_prg(media / "HDW.PRG", hd_writer_prg(pattern))
    write_hard_disk(media / "Games.hd", {"AUTO/HDW.PRG": (media / "HDW.PRG").read_bytes()})
    assert c.load(media / "Games.hd")
    c.lib.retro_unload_game()
    path, = (work / "saves" / "neost" / "harddisks").glob("by-image/Games.hd/img-*/img-*.hd")
    assert c.load(path)
    c.run(50)
    blob = c.save_state()
    assert c.load_state(blob)
    c.lib.retro_unload_game()
    assert c.load(path) and c.load_state(blob), "state refused over an unchanged disk"
    c.run(1400)
    assert pattern in c.ram()
    c.lib.retro_unload_game()
    assert c.load(path)
    assert not c.load_state(blob), "state accepted over a changed disk"
    c.run(1)
    return "state accepted over the same disk only"


# Chemins non ASCII (accents, cyrillique, japonais). RetroArch passe des chemins UTF-8 ;
# sous Windows le CRT étroit lit la page ANSI, d'où neost::u8 (util/Utf8Io.hpp). Joués
# aussi par le job Windows de la CI (release.yml, libretro-windows).
UNICODE_ROOT = "Jeux é ü 日本 Ж"


def unicode_core(module, work):
    """Dossiers system et saves sous un nom non ASCII, médias de même."""
    from libretro_frontend import Core
    root = work / UNICODE_ROOT
    system, saves, media = sandbox(root)
    return Core(module, system, str(saves)), media, root


def case_unicode_floppy(module, work):
    """Disquette à nom accentué et japonais : copie privée sous saves/ non ASCII, état repris."""
    c, media, root = unicode_core(module, work)
    floppy = media / "Disquette é 日本.st"
    (media / "diskA.st").rename(floppy)
    assert c.load(floppy), c.messages
    c.run(200)
    copy, = (root / "saves" / "neost" / "disks").glob("img-*/Disquette é 日本.st")
    blob = c.save_state()
    assert blob and c.load_state(blob)
    return f"A: {copy.name}, {len(blob)} byte state"


def case_unicode_playlist(module, work):
    """Liste .m3u non ASCII qui nomme des disquettes non ASCII."""
    c, media, _ = unicode_core(module, work)
    (media / "diskA.st").rename(media / "Démarrage Ж.st")
    (media / "PDATS295.msa").rename(media / "Données 日本.msa")
    (media / "Liste ü.m3u").write_text("Démarrage Ж.st|Boot\nDonnées 日本.msa|Data\n", encoding="utf-8")
    assert c.load(media / "Liste ü.m3u"), c.messages
    assert c.disk.get_num_images() == 2, c.disk.get_num_images()
    c.run(60)
    assert c.disk.set_eject_state(True) and c.disk.set_image_index(1) and c.disk.set_eject_state(False)
    c.run(10)
    return c.messages[0]


def case_unicode_archive(module, work):
    """Archive .zip non ASCII, disquette non ASCII dedans : extraite sous saves/ non ASCII."""
    import zipfile
    c, media, root = unicode_core(module, work)
    with zipfile.ZipFile(media / "Archive ö 日本.zip", "w", zipfile.ZIP_DEFLATED) as z:
        z.write(media / "diskA.st", "Jeu ñ Ж.st")
    assert c.load(media / "Archive ö 日本.zip"), c.messages
    c.run(60)
    unpacked = list((root / "saves" / "neost" / "archives").glob("img-*/*/Jeu ñ Ж.st"))
    assert unpacked, list((root / "saves" / "neost" / "archives").rglob("*"))
    return c.messages[0]


def case_unicode_hard_disk(module, work):
    """Disque dur non ASCII : copie privée, écriture de l'Atari gardée, état repris."""
    pattern = (b"NEOST-UTF8-DISK" * 35)[:512]
    c, media, root = unicode_core(module, work)
    write_prg(media / "HDW.PRG", hd_writer_prg(pattern))
    disk = media / "Disque ø Ж.hd"
    write_hard_disk(disk, {"AUTO/HDW.PRG": (media / "HDW.PRG").read_bytes()})
    before = disk.read_bytes()
    assert c.load(disk), c.messages
    c.run(1400)
    assert pattern in c.ram()
    blob = c.save_state()
    assert blob and c.load_state(blob)
    c.lib.retro_unload_game()
    copies = list((root / "saves" / "neost" / "harddisks").glob("by-image/Disque ø Ж.hd/img-*/img-*.hd"))
    assert copies, list((root / "saves").rglob("*"))
    assert disk.read_bytes() == before, "the original hard disk was written"
    return f"{len(copies)} private copy, original intact"


def case_unicode_program(module, work):
    """Programme dans un dossier non ASCII : monté en C:, il démarre."""
    c, media, _ = unicode_core(module, work)
    folder = media / "Programme ñ 日本"
    (media / "BARS_L").rename(folder)
    assert c.load(folder / "BARS.TOS"), c.messages
    c.run(900)
    assert_bars(c)
    return c.messages[0]


# Dossier de contenu du joueur : un programme lancé en C: n'écrit jamais à sa place.
def writer_prg(name="OUT.TXT"):
    """Fcreate(name), Fwrite de « NEST », Fclose, puis attente sans fin."""
    raw = name.encode("ascii") + b"\0"
    raw += b"\0" * (len(raw) & 1)
    w = [0x3F3C, 0, 0x487A, 46, 0x3F3C, 0x3C, 0x4E41, 0x508F, 0x3600,   # Fcreate(nom, 0) ; d3 = handle
         0x487A, 40 + len(raw) - 8, 0x2F3C, 0, 4, 0x3F03, 0x3F3C, 0x40, 0x4E41,   # Fwrite(d3, 4, data)
         0x4FEF, 12, 0x3F03, 0x3F3C, 0x3E, 0x4E41, 0x588F, 0x60FE]       # Fclose(d3) ; bra.s *
    assert len(w) == 26
    return w + [int.from_bytes(raw[i:i + 2], "big") for i in range(0, len(raw), 2)] + [0x4E45, 0x5354]   # nom, "NEST"


def folder_snapshot(folder):
    return {str(f.relative_to(folder)): f.read_bytes() for f in sorted(folder.rglob("*")) if f.is_file()}


def writer_folder(media, name="WRITER"):
    d = media / name
    d.mkdir()
    write_prg(d / "WRITER.PRG", writer_prg())
    (d / "DATA.BIN").write_bytes(bytes(range(256)) * 8)
    return d


def gemdos_asm(build):
    """Petit assembleur : `build(W, pcrel)` pose les mots, `pcrel(op, label)` un opcode
    suivi d'un déplacement PC-relatif vers `label`. Rend les mots et la table des étiquettes
    à remplir (dict nom → indice) par `build`."""
    w, fix, labels = [], [], {}

    def W(*xs):
        w.extend(xs)

    def pcrel(op, label):
        W(op)
        fix.append((len(w), label))
        W(0)
    build(W, pcrel, labels, w)
    for at, label in fix:
        w[at] = (2 * (labels[label] - at)) & 0xFFFF
    return w


def append_prg(times=150, name=b"LOG"):
    """Fcreate(« LOG »), puis `times` fois, une par trame : Fopen(LOG, 2), Fseek(0, h, 2),
    Fwrite de 4 octets, Fclose, Vsync. Le fichier finit à 4 × `times` octets."""
    def build(W, pcrel, labels, w):
        W(0x3F3C, 0); pcrel(0x487A, "name"); W(0x3F3C, 0x3C, 0x4E41, 0x508F, 0x3600)       # Fcreate
        W(0x3F03, 0x3F3C, 0x3E, 0x4E41, 0x588F)                                            # Fclose
        W(0x3E3C, times - 1)                                                               # move.w #n-1,d7
        loop = len(w)
        W(0x3F3C, 2); pcrel(0x487A, "name"); W(0x3F3C, 0x3D, 0x4E41, 0x508F, 0x3600)        # Fopen(name, 2)
        W(0x3F3C, 2, 0x3F03, 0x2F3C, 0, 0, 0x3F3C, 0x42, 0x4E41, 0x4FEF, 10)                 # Fseek(0, h, 2)
        pcrel(0x487A, "data"); W(0x2F3C, 0, 4, 0x3F03, 0x3F3C, 0x40, 0x4E41, 0x4FEF, 12)     # Fwrite
        W(0x3F03, 0x3F3C, 0x3E, 0x4E41, 0x588F)                                            # Fclose
        W(0x3F3C, 37, 0x4E4E, 0x548F)                                                      # Vsync
        W(0x51CF, (2 * (loop - len(w) - 1)) & 0xFFFF)                                      # dbra d7
        W(0x60FE)
        z = name + bytes(2 - len(name) % 2)                                                # nom, NUL compris
        labels["name"] = len(w); W(*(int.from_bytes(z[i:i + 2], "big") for i in range(0, len(z), 2)))
        labels["data"] = len(w); W(0x4142, 0x4344)
    return gemdos_asm(build)


def readback_prg():
    """Sans fin : écrit le compteur d7 dans « CNT », deux Vsync, le relit ; un écart compte
    dans d6, recopié derrière la marque « MISM » (cf. readback_mismatches)."""
    def build(W, pcrel, labels, w):
        W(0x7E00, 0x7C00)                                                                  # d7 = d6 = 0
        loop = len(w)
        W(0x3F3C, 0); pcrel(0x487A, "name"); W(0x3F3C, 0x3C, 0x4E41, 0x508F, 0x3600)       # Fcreate
        pcrel(0x41FA, "buf"); W(0x2087)                                                    # buf = d7
        pcrel(0x487A, "buf"); W(0x2F3C, 0, 4, 0x3F03, 0x3F3C, 0x40, 0x4E41, 0x4FEF, 12)     # Fwrite
        W(0x3F03, 0x3F3C, 0x3E, 0x4E41, 0x588F)                                            # Fclose
        W(0x3F3C, 37, 0x4E4E, 0x548F, 0x3F3C, 37, 0x4E4E, 0x548F)                           # Vsync × 2
        W(0x3F3C, 0); pcrel(0x487A, "name"); W(0x3F3C, 0x3D, 0x4E41, 0x508F, 0x3600)        # Fopen
        pcrel(0x487A, "rd"); W(0x2F3C, 0, 4, 0x3F03, 0x3F3C, 0x3F, 0x4E41, 0x4FEF, 12)      # Fread
        W(0x3F03, 0x3F3C, 0x3E, 0x4E41, 0x588F)                                            # Fclose
        pcrel(0x203A, "rd"); W(0xB087, 0x6702, 0x5286)                                     # écart : d6 + 1
        pcrel(0x41FA, "mism"); W(0x2086)
        W(0x5287, 0x3F3C, 37, 0x4E4E, 0x548F)                                              # d7 + 1 ; Vsync
        W(0x6000, (2 * (loop - len(w) - 1)) & 0xFFFF)                                      # bra.w
        labels["name"] = len(w); W(0x434E, 0x5400)                                         # « CNT »
        labels["buf"] = len(w); W(0, 0)
        labels["rd"] = len(w); W(0, 0)
        W(0x4D49, 0x534D)                                                                  # « MISM »
        labels["mism"] = len(w); W(0, 0)
    return gemdos_asm(build)


def tree_prg(rounds=40):
    """`rounds` fois, un appel par trame : Dcreate(D), Fcreate(D\\F) + Fwrite + Fclose,
    Frename(D\\F, D\\G), Fattrib(D\\G, lecture seule) puis rendu, Fdelete(D\\G),
    Ddelete(D), Fcreate(KEEP) + Fwrite du tour. Chaque refus compte dans d6, recopié derrière
    « MISM » à la fin ; l'arbre final : KEEP seul."""
    def build(W, pcrel, labels, w):
        def check():
            W(0x4A80, 0x6A02, 0x5286, 0x3F3C, 37, 0x4E4E, 0x548F)        # tst.l d0 ; bpl ; d6+1 ; Vsync

        def create_write(name):
            W(0x3F3C, 0); pcrel(0x487A, name); W(0x3F3C, 0x3C, 0x4E41, 0x508F, 0x3600)
            check()
            pcrel(0x41FA, "buf"); W(0x2087)
            pcrel(0x487A, "buf"); W(0x2F3C, 0, 4, 0x3F03, 0x3F3C, 0x40, 0x4E41, 0x4FEF, 12)
            check()
            W(0x3F03, 0x3F3C, 0x3E, 0x4E41, 0x588F)
            check()
        W(0x7C00, 0x3E3C, rounds - 1)                                     # d6 = 0 ; d7 = rounds - 1
        loop = len(w)
        pcrel(0x487A, "dir"); W(0x3F3C, 0x39, 0x4E41, 0x5C8F); check()    # Dcreate
        create_write("f")
        pcrel(0x487A, "g"); pcrel(0x487A, "f"); W(0x3F3C, 0, 0x3F3C, 0x56, 0x4E41, 0x4FEF, 12); check()   # Frename
        for attr in (1, 0):
            W(0x3F3C, attr, 0x3F3C, 1); pcrel(0x487A, "g"); W(0x3F3C, 0x43, 0x4E41, 0x4FEF, 10); check()  # Fattrib
        pcrel(0x487A, "g"); W(0x3F3C, 0x41, 0x4E41, 0x5C8F); check()      # Fdelete
        pcrel(0x487A, "dir"); W(0x3F3C, 0x3A, 0x4E41, 0x5C8F); check()    # Ddelete
        create_write("keep")
        W(0x51CF, (2 * (loop - len(w) - 1)) & 0xFFFF)                      # dbra d7
        pcrel(0x41FA, "mism"); W(0x2086, 0x60FE)                           # résultat ; bra.s *
        labels["dir"] = len(w); W(0x4400)                                  # « D »
        labels["f"] = len(w); W(0x445C, 0x4600)                            # « D\F »
        labels["g"] = len(w); W(0x445C, 0x4700)                            # « D\G »
        labels["keep"] = len(w); W(0x4B45, 0x4550, 0)                      # « KEEP »
        labels["buf"] = len(w); W(0, 0)
        W(0x4D49, 0x534D)
        labels["mism"] = len(w); W(0xFFFF, 0xFFFF)                         # -1 tant que pas fini
    return gemdos_asm(build)


def readback_mismatches(c):
    ram = c.ram()
    at = ram.find(b"MISM")
    assert at >= 0, "readback program not found in RAM"
    return int.from_bytes(ram[at + 4:at + 8], "big")


def case_gemdos_runahead_writes(module, work):
    """Anticipation, retour arrière : les écritures des trames défaites sur C: le sont aussi
    (journal de GemdosHd). Un ajout en fin de fichier n'est fait qu'une fois, une relecture ne
    voit jamais le futur, et un état repris rend au fichier sa taille d'alors."""
    c, media = core(module, work, {"neost_clock": "fixed", "neost_fast_boot": "disabled"})
    c.savestate_context = 1                     # RUNAHEAD_SAME_INSTANCE
    d = media / "APPEND"
    d.mkdir()
    write_prg(d / "APPEND.PRG", append_prg())
    assert c.load(d / "APPEND.PRG"), c.messages
    for f in range(1100):
        c.run(1)
        if f > 150:
            s = c.save_state()
            c.run(2)
            assert c.load_state(s), f
    log, = (work / "saves" / "neost" / "programs").glob("img-*/APPEND/LOG")
    assert log.stat().st_size == 600, f"LOG is {log.stat().st_size} bytes instead of 600 (frames replayed twice)"
    c.lib.retro_unload_game()
    # Retour arrière : un état pris à mi-course rend au fichier sa taille d'alors.
    log.unlink()
    assert c.load(d / "APPEND.PRG"), c.messages
    c.run(260)
    middle, size = c.save_state(), log.stat().st_size
    c.run(300)
    assert log.stat().st_size > size
    c.savestate_context = 0
    assert c.load_state(middle)
    assert log.stat().st_size == size, (log.stat().st_size, size)
    c.run(400)
    assert log.stat().st_size == 600, log.stat().st_size
    c.lib.retro_unload_game()
    # Relecture : écrire, attendre deux trames, relire ; l'anticipation ne la change pas.
    c.savestate_context = 1
    r = media / "READBACK"
    r.mkdir()
    write_prg(r / "READBACK.PRG", readback_prg())
    assert c.load(r / "READBACK.PRG"), c.messages
    for f in range(900):
        c.run(1)
        if f > 150:
            s = c.save_state()
            c.run(2)
            assert c.load_state(s), f
    assert readback_mismatches(c) == 0, f"{readback_mismatches(c)} reads saw the future"
    c.lib.retro_unload_game()
    # Dossiers, renommage, attributs et destructions, sous anticipation : aucun refus, et
    # l'arbre final de la session sans anticipation.
    t = media / "TREE"
    t.mkdir()
    write_prg(t / "TREE.PRG", tree_prg())
    assert c.load(t / "TREE.PRG"), c.messages
    for f in range(1500):
        c.run(1)
        if f > 150:
            s = c.save_state()
            c.run(3)
            assert c.load_state(s), f
    copy, = [p.parent for p in (work / "saves" / "neost" / "programs").glob("img-*/TREE/TREE.PRG")]
    tree = sorted(str(p.relative_to(copy)) for p in copy.rglob("*"))
    assert readback_mismatches(c) == 0, f"{readback_mismatches(c)} GEMDOS calls refused under run-ahead"
    assert tree == ["KEEP", "TREE.PRG"] and (copy / "KEEP").read_bytes() == bytes(4), (tree, (copy / "KEEP").read_bytes())
    return "appends written once, reads never see the future, a state restores the file size"


def core_again(module, work, options):
    """Un cœur de plus sur le bac à sable déjà posé par `core`."""
    from libretro_frontend import Core
    return Core(module, work / "system", work / "saves", options)


def case_gemdos_manual_load_keeps(module, work):
    """Le joueur écrit dans C:, puis reprend un état de la session pris AVANT : le fichier
    revient à son instant (comme la disquette et le disque dur), mais ce que le programme
    avait écrit est d'abord copié dans saves/neost/undone ; jamais sous anticipation. Sans
    dossier de sauvegardes, rien ne peut être gardé : rien n'est défait."""
    c, media = core(module, work, {"neost_clock": "fixed", "neost_fast_boot": "disabled"})
    d = media / "APPEND"
    d.mkdir()
    write_prg(d / "APPEND.PRG", append_prg())
    undone = work / "saves" / "neost" / "undone"
    for ctx in (0, None):                 # NORMAL (emplacement, retour arrière), contexte non géré
        c.savestate_context = ctx
        assert c.load(d / "APPEND.PRG"), c.messages
        c.run(260)
        log, = (work / "saves" / "neost" / "programs").glob("img-*/APPEND/LOG")
        middle, size = c.save_state(), log.stat().st_size
        c.run(300)
        written = log.read_bytes()
        assert len(written) > size
        assert c.load_state(middle)
        assert log.stat().st_size == size, (log.stat().st_size, size)
        kept = sorted(undone.glob("APPEND/*/LOG"))
        assert kept and kept[-1].read_bytes() == written, (ctx, kept)
        assert any("kept in" in m for m in c.messages), c.messages
        c.lib.retro_unload_game()
        shutil.rmtree(undone)
        log.unlink()
    # Retour arrière tenu quelques secondes (un état par trame, repris à rebours, une trame
    # rejouée après chacun comme RetroArch) : le présent est gardé une fois, dans un seul
    # dossier, pas chacune des versions que les trames rejouées écrivent de nouveau.
    import time
    c.savestate_context = 0
    assert c.load(d / "APPEND.PRG"), c.messages
    c.run(200)
    states = []
    for f in range(160):
        states.append(c.save_state())
        c.run(1)
    log, = (work / "saves" / "neost" / "programs").glob("img-*/APPEND/LOG")
    present = log.read_bytes()
    for st in reversed(states):
        assert c.load_state(st)
        c.run(1)
        time.sleep(0.02)
    kept = list(undone.glob("APPEND/*/LOG"))
    assert [k.read_bytes() for k in kept] == [present], [len(k.read_bytes()) for k in kept]
    # Une reprise plus tard est un autre épisode : son propre dossier.
    time.sleep(2.5)
    c.run(100)
    again = log.read_bytes()
    assert c.load_state(states[0])
    kept = sorted(undone.glob("APPEND/*/LOG"))
    assert len(kept) == 2 and kept[-1].read_bytes() == again, [len(k.read_bytes()) for k in kept]
    c.lib.retro_unload_game()
    shutil.rmtree(undone)
    log.unlink(missing_ok=True)
    # Ce qu'une reprise a rendu n'est pas écrit par le programme : une seconde reprise, plus
    # tard et sans trame jouée entre les deux, n'a rien à garder (un seul dossier).
    assert c.load(d / "APPEND.PRG"), c.messages
    c.run(200)
    early = c.save_state()
    c.run(60)
    later = c.save_state()
    c.run(60)
    assert c.load_state(later)
    time.sleep(2.5)
    assert c.load_state(early)
    kept = sorted(undone.glob("APPEND/*/LOG"))
    assert len(kept) == 1, [str(k.relative_to(undone)) for k in kept]
    c.lib.retro_unload_game()
    shutil.rmtree(undone)
    log.unlink(missing_ok=True)
    # Anticipation : les trames défaites seront rejouées, rien n'est gardé.
    c.savestate_context = 1
    assert c.load(d / "APPEND.PRG"), c.messages
    for f in range(400):
        c.run(1)
        if f > 150:
            s = c.save_state()
            c.run(2)
            assert c.load_state(s), f
    assert not undone.exists(), sorted(undone.rglob("*"))
    c.lib.retro_unload_game()
    c.close()
    # Dossier d'origine : la copie va dans les sauvegardes, jamais à côté du programme.
    c = core_again(module, work, {"neost_clock": "fixed", "neost_fast_boot": "disabled", "neost_gemdos_writes": "original"})
    c.savestate_context = 0
    assert c.load(d / "APPEND.PRG"), c.messages
    c.run(260)
    middle = c.save_state()
    c.run(300)
    written = (d / "LOG").read_bytes()
    assert c.load_state(middle) and len((d / "LOG").read_bytes()) < len(written)
    kept, = undone.glob("APPEND/*/LOG")
    assert kept.read_bytes() == written and sorted(p.name for p in d.iterdir()) == ["APPEND.PRG", "LOG"]
    c.close()
    (d / "LOG").unlink()
    # Sans dossier de sauvegardes, rien ne peut être gardé : rien n'est défait.
    from libretro_frontend import Core
    bare = Core(module, work / "system", "", {"neost_clock": "fixed", "neost_gemdos_writes": "original"})
    bare.savestate_context = 0
    assert bare.load(d / "APPEND.PRG"), bare.messages
    bare.run(260)
    middle = bare.save_state()
    bare.run(300)
    written = (d / "LOG").read_bytes()
    assert bare.load_state(middle)
    assert (d / "LOG").read_bytes() == written, "a file was taken back with nowhere to keep it"
    bare.close()
    return "a manual load keeps what it takes back in saves/neost/undone; run-ahead keeps nothing"


def append_each_prg(times, names):
    """Comme append_prg, sur chacun des fichiers `names` à chaque trame (« A »×4, « B »×4…)."""
    def build(W, pcrel, labels, w):
        for i in range(len(names)):
            W(0x3F3C, 0); pcrel(0x487A, f"n{i}"); W(0x3F3C, 0x3C, 0x4E41, 0x508F, 0x3600)   # Fcreate
            W(0x3F03, 0x3F3C, 0x3E, 0x4E41, 0x588F)                                        # Fclose
        W(0x3E3C, times - 1)
        loop = len(w)
        for i in range(len(names)):
            W(0x3F3C, 2); pcrel(0x487A, f"n{i}"); W(0x3F3C, 0x3D, 0x4E41, 0x508F, 0x3600)    # Fopen(n, 2)
            W(0x3F3C, 2, 0x3F03, 0x2F3C, 0, 0, 0x3F3C, 0x42, 0x4E41, 0x4FEF, 10)             # Fseek(0, h, 2)
            pcrel(0x487A, f"d{i}"); W(0x2F3C, 0, 4, 0x3F03, 0x3F3C, 0x40, 0x4E41, 0x4FEF, 12) # Fwrite
            W(0x3F03, 0x3F3C, 0x3E, 0x4E41, 0x588F)                                        # Fclose
        W(0x3F3C, 37, 0x4E4E, 0x548F)                                                      # Vsync
        W(0x51CF, (2 * (loop - len(w) - 1)) & 0xFFFF, 0x60FE)                              # dbra d7 ; bra.s *
        for i, n in enumerate(names):
            z = n + bytes(2 - len(n) % 2)
            labels[f"n{i}"] = len(w); W(*(int.from_bytes(z[j:j + 2], "big") for j in range(0, len(z), 2)))
            labels[f"d{i}"] = len(w); W(0x4141 + 0x101 * i, 0x4141 + 0x101 * i)
    return gemdos_asm(build)


def case_gemdos_keep_nested(module, work):
    """Reprise d'un état : deux fichiers de même nom dans deux dossiers de C: (A\\LOG, B\\LOG)
    sont gardés chacun sous son chemin, même quand les sauvegardes sont atteintes par un lien
    symbolique (/var sous macOS, /sdcard sous Android). Avant, le chemin relatif au montage
    passait par « .. », le repli sur le seul nom les confondait, et le second était effacé
    sans copie."""
    real = work / "real"
    real.mkdir()
    base = work / "link"
    try:
        base.symlink_to(real, target_is_directory=True)
    except OSError:                     # Windows sans le droit des liens : sans lien
        base = real
    c, media = core(module, base, {"neost_clock": "fixed"})
    c.savestate_context = 0
    d = media / "TWO"
    (d / "A").mkdir(parents=True)
    (d / "B").mkdir()
    write_prg(d / "TWO.PRG", append_each_prg(300, [b"A\\LOG", b"B\\LOG"]))
    assert c.load(d / "TWO.PRG"), c.messages
    c.run(260)
    middle = c.save_state()
    c.run(200)
    copy, = (base / "saves" / "neost" / "programs").glob("img-*/TWO")
    present = {n: (copy / n / "LOG").read_bytes() for n in "AB"}
    assert c.load_state(middle)
    assert all(len((copy / n / "LOG").read_bytes()) < len(present[n]) for n in "AB"), "nothing was taken back"
    undone = base / "saves" / "neost" / "undone"
    kept = {p.parent.name: p.read_bytes() for p in undone.rglob("LOG")}
    assert kept == present, ({k: len(v) for k, v in kept.items()}, {k: len(v) for k, v in present.items()})
    return "A\\LOG and B\\LOG kept apart through a symlinked save folder"


def big_and_small_prg(rounds=40):
    """Fcreate « BIG » et « A », puis `rounds` fois, une par trame : 512 Kio ajoutés à BIG
    (la RAM depuis l'adresse 0), puis 4 octets à A."""
    def build(W, pcrel, labels, w):
        for n in ("big", "a"):
            W(0x3F3C, 0); pcrel(0x487A, n); W(0x3F3C, 0x3C, 0x4E41, 0x508F, 0x3600)       # Fcreate
            W(0x3F03, 0x3F3C, 0x3E, 0x4E41, 0x588F)                                        # Fclose
        W(0x3E3C, rounds - 1)
        loop = len(w)
        for n, size in (("big", None), ("a", 4)):
            W(0x3F3C, 2); pcrel(0x487A, n); W(0x3F3C, 0x3D, 0x4E41, 0x508F, 0x3600)        # Fopen(n, 2)
            W(0x3F3C, 2, 0x3F03, 0x2F3C, 0, 0, 0x3F3C, 0x42, 0x4E41, 0x4FEF, 10)            # Fseek(0, h, 2)
            if size is None:
                W(0x2F3C, 0, 0, 0x2F3C, 0x0008, 0x0000)                                    # depuis 0, 512 Kio
            else:
                pcrel(0x487A, "d"); W(0x2F3C, 0, size)
            W(0x3F03, 0x3F3C, 0x40, 0x4E41, 0x4FEF, 12)                                    # Fwrite
            W(0x3F03, 0x3F3C, 0x3E, 0x4E41, 0x588F)                                        # Fclose
        W(0x3F3C, 37, 0x4E4E, 0x548F)                                                      # Vsync
        W(0x51CF, (2 * (loop - len(w) - 1)) & 0xFFFF, 0x60FE)
        labels["big"] = len(w); W(0x4249, 0x4700)                                          # « BIG »
        labels["a"] = len(w); W(0x4100)                                                    # « A »
        labels["d"] = len(w); W(0x4142, 0x4344)
    return gemdos_asm(build)


def case_gemdos_rollback_all_or_nothing(module, work):
    """Une reprise qui ne peut pas retenir le présent d'un fichier (devenu plus gros que la
    borne du journal) ne défait RIEN : avant, A revenait à l'état et BIG restait au présent
    (l'intervalle du rétablissement se cassait en route), l'hôte à moitié défait."""
    c, media = core(module, work, {"neost_clock": "fixed"})
    c.savestate_context = 0
    d = media / "BIGW"
    d.mkdir()
    write_prg(d / "BIGW.PRG", big_and_small_prg())
    assert c.load(d / "BIGW.PRG"), c.messages
    big = None
    for _ in range(900):
        c.run(1)
        found = list((work / "saves" / "neost" / "programs").glob("img-*/BIGW/BIG"))
        if found and found[0].stat().st_size >= 5 * 512 * 1024:
            big = found[0]
            break
    assert big, "BIG never reached 2.5 MiB"
    small = big.parent / "A"
    state = c.save_state()
    c.run(4)
    present = {"BIG": big.read_bytes(), "A": small.read_bytes()}
    assert len(present["BIG"]) > 4 << 20
    assert c.load_state(state)
    after = {"BIG": big.read_bytes(), "A": small.read_bytes()}
    assert after == present, {k: (len(present[k]), len(after[k])) for k in after}
    return "nothing taken back when one file cannot be kept"


def case_gemdos_second_instance(module, work):
    """Anticipation à deux instances (RetroArch « second instance ») : la seconde reçoit
    les états de la première (contexte RUNAHEAD_SAME_BINARY) sur le même dossier C: ; ce
    qu'elle y écrit en avance ne doit jamais atteindre la première."""
    from libretro_frontend import Core
    system, saves, media = sandbox(work)
    copy = work / "second" / module.name
    copy.parent.mkdir()
    shutil.copy(module, copy)
    for prg, name in ((readback_prg(), "READBACK"), (append_prg(), "APPEND"), (tree_prg(), "TREE")):
        d = media / name
        d.mkdir()
        write_prg(d / f"{name}.PRG", prg)
        first = Core(module, system, saves, {"neost_clock": "fixed"})
        second = Core(copy, system, saves, {"neost_clock": "fixed"})
        assert first.lib._handle != second.lib._handle, "the second copy shares the first's globals"
        assert first.load(d / f"{name}.PRG") and second.load(d / f"{name}.PRG")
        first.savestate_context = second.savestate_context = 2   # RUNAHEAD_SAME_BINARY
        for f in range(1500 if name == "TREE" else 1100):
            first.run(1)
            if f > 150:
                assert second.load_state(first.save_state()), f
                second.run(3)
        if name == "TREE":
            copy, = [p.parent for p in (saves / "neost" / "programs").glob("img-*/TREE/TREE.PRG")]
            tree = sorted(str(p.relative_to(copy)) for p in copy.rglob("*"))
            assert readback_mismatches(first) == 0 and tree == ["KEEP", "TREE.PRG"], (readback_mismatches(first), tree)
        elif name == "READBACK":
            assert readback_mismatches(first) == 0, f"{readback_mismatches(first)} reads saw the second instance"
        else:
            log, = (saves / "neost" / "programs").glob("img-*/APPEND/LOG")
            assert log.stat().st_size == 600, f"LOG is {log.stat().st_size} bytes instead of 600"
        second.close()
        first.close()
    return "the second instance's writes never reach the first"


def case_second_instance_media(module, work):
    """Seconde instance de l'anticipation avec une disquette et un disque dur : ses trames en
    avance n'atteignent pas les copies privées, communes aux deux instances, ni en cours de
    route (disquette) ni à sa destruction (calque du disque dur), même détruite la dernière.
    Les copies finissent identiques à celles d'une session sans seconde instance."""
    from libretro_frontend import Core
    images = {}
    for run in ("solo", "pair"):
        system, saves, media = sandbox(work / run)
        copy = work / run / "second" / module.name
        copy.parent.mkdir()
        shutil.copy(module, copy)
        a, c = work / run / "a.prg", work / run / "c.prg"
        write_prg(a, append_prg(3000, b"A:\\LOG"))
        write_prg(c, append_prg(3000, b"C:\\LOG"))
        write_floppy(media / "w.st", {"APPEND.PRG": a.read_bytes()})
        (media / "w.m3u").write_text("#AUTO:A:\\APPEND.PRG\nw.st\n")
        write_hard_disk(media / "Boot.hd", {"AUTO/APPEND.PRG": c.read_bytes()})
        for content, frames in (("w.m3u", 1100), ("Boot.hd", 900)):
            first = Core(module, system, saves, {"neost_clock": "fixed", "neost_fast_boot": "disabled"})
            second = Core(copy, system, saves, {"neost_clock": "fixed", "neost_fast_boot": "disabled"}) if run == "pair" else None
            assert first.load(media / content), first.messages
            if second:
                assert second.load(media / content)
                first.savestate_context = second.savestate_context = 2   # RUNAHEAD_SAME_BINARY
            for f in range(frames):
                first.run(1)
                if second and f > 150:
                    assert second.load_state(first.save_state()), f
                    second.run(3)
            first.close()
            if second:
                second.close()
        images[run] = [p.read_bytes() for p in sorted((saves / "neost").rglob("*"))
                       if p.suffix in (".st", ".hd") and p.is_file()]
    assert len(images["solo"]) == 2 and images["solo"][0].count(b"ABCD") > 2, [len(i) for i in images["solo"]]
    for solo, pair in zip(images["solo"], images["pair"]):
        assert solo == pair, f"LOG appends: {solo.count(b'ABCD')} alone, {pair.count(b'ABCD')} with a second instance"
    # Une seconde instance qui devient la principale (elle produit un état, ou en reçoit un
    # hors anticipation) rend de nouveau ses écritures à l'hôte, celles d'avant comprises :
    # la disquette finit comme après 600 trames d'une instance seule.
    system, saves, media = work / "pair" / "system", work / "pair" / "saves", work / "pair" / "media"
    finals = {}
    for promote in ("solo", "serialize", "load"):
        shutil.rmtree(saves / "neost" / "disks")
        first = Core(module, system, saves, {"neost_clock": "fixed", "neost_fast_boot": "disabled"})
        assert first.load(media / "w.m3u")
        if promote == "solo":
            first.run(600)
            first.close()
        else:
            second = Core(work / "pair" / "second" / module.name, system, saves, {"neost_clock": "fixed", "neost_fast_boot": "disabled"})
            assert second.load(media / "w.m3u")
            first.savestate_context = second.savestate_context = 2
            first.run(200)
            assert second.load_state(first.save_state())
            first.close()
            second.run(100)
            second.savestate_context = 0
            if promote == "serialize":
                assert second.save_state()
            else:
                assert second.load_state(second.save_state())
            second.run(300)
            second.close()
        disk, = (saves / "neost" / "disks").glob("img-*/w.st")
        finals[promote] = disk.read_bytes()
    for promote in ("serialize", "load"):
        assert finals[promote] == finals["solo"], (promote, finals[promote].count(b"ABCD"), finals["solo"].count(b"ABCD"))
    return "floppy and hard disk copies identical with or without a second instance; a promoted one writes again"


def case_autostart_state_new_instance(module, work):
    """Un état pris pendant le démarrage d'un programme lancé par l'INF virtuel (liste
    « #AUTO: »), repris par une instance qui n'a pas démarré elle-même (seconde instance de
    l'anticipation, autre session, invité du netplay) : la machine suit la même trajectoire.
    Avant, le nom de l'INF manquait à cette instance, le bureau ne le trouvait plus et le
    programme n'était jamais lancé (divergence 20 trames après la reprise)."""
    from libretro_frontend import Core
    system, saves, media = sandbox(work)
    copy = work / "second" / module.name
    copy.parent.mkdir()
    shutil.copy(module, copy)
    a = work / "a.prg"
    write_prg(a, append_prg(3000, b"A:\\LOG"))
    write_floppy(media / "w.st", {"APPEND.PRG": a.read_bytes()})
    (media / "w.m3u").write_text("#AUTO:A:\\APPEND.PRG\nw.st\n")
    first = Core(module, system, saves, {"neost_clock": "fixed"})
    second = Core(copy, system, saves, {"neost_clock": "fixed"})
    assert first.load(media / "w.m3u") and second.load(media / "w.m3u")
    first.run(200)
    assert second.load_state(first.save_state())
    for f in range(120):
        first.run(1)
        second.run(1)
        assert first.ram() == second.ram(), f"diverged {f + 1} frames after the state"
    assert second.save_state().count(b"ABCD") > 2, "the program never wrote"
    return "same frames after a state taken while the desktop was reading the virtual INF"


def twonames_prg():
    """Fcreate « A\\x84.DAT » (« 1111 »), puis « A\\x94.DAT » (« 2222 »), relit le premier
    derrière la marque « RESU ». Deux noms Atari distincts (Ä et ö du jeu de l'Atari)."""
    def build(W, pcrel, labels, w):
        for name, data in (("n1", "b1"), ("n2", "b2")):
            W(0x3F3C, 0); pcrel(0x487A, name); W(0x3F3C, 0x3C, 0x4E41, 0x508F, 0x3600)     # Fcreate
            pcrel(0x487A, data); W(0x2F3C, 0, 4, 0x3F03, 0x3F3C, 0x40, 0x4E41, 0x4FEF, 12)  # Fwrite
            W(0x3F03, 0x3F3C, 0x3E, 0x4E41, 0x588F)                                        # Fclose
        W(0x3F3C, 0); pcrel(0x487A, "n1"); W(0x3F3C, 0x3D, 0x4E41, 0x508F, 0x3600)          # Fopen
        pcrel(0x487A, "rd"); W(0x2F3C, 0, 4, 0x3F03, 0x3F3C, 0x3F, 0x4E41, 0x4FEF, 12)      # Fread
        W(0x3F03, 0x3F3C, 0x3E, 0x4E41, 0x588F, 0x60FE)
        labels["n1"] = len(w); W(0x4184, 0x2E44, 0x4154, 0)                               # « A\x84.DAT »
        labels["n2"] = len(w); W(0x4194, 0x2E44, 0x4154, 0)                               # « A\x94.DAT »
        labels["b1"] = len(w); W(0x3131, 0x3131)
        labels["b2"] = len(w); W(0x3232, 0x3232)
        W(0x5245, 0x5355)                                                                  # « RESU »
        labels["rd"] = len(w); W(0, 0)
    return gemdos_asm(build)


def case_gemdos_high_byte_names(module, work):
    """Deux noms GEMDOS qui ne diffèrent que par un octet ≥ $80 désignent deux fichiers, créés
    sur l'hôte en UTF-8 : « A\x84.DAT » devient « Aä.DAT », « A\x94.DAT » « Aö.DAT » (jeu de
    caractères de l'Atari, ATARIST.TXT). Avant la 0.7.9, l'octet brut partait tel quel : refusé
    par macOS et Windows ; sous Windows, u8::widen avait même rendu les deux en
    « A\uFFFD.DAT » (relecture « 2222 »)."""
    import unicodedata
    c, media = core(module, work)
    d = media / "NAMES"
    d.mkdir()
    write_prg(d / "NAMES.PRG", twonames_prg())
    assert c.load(d / "NAMES.PRG"), c.messages
    c.run(900)
    ram = c.ram()
    at = ram.find(b"RESU")
    assert at >= 0, "program not found in RAM"
    got = ram[at + 4:at + 8]
    copy, = (work / "saves" / "neost" / "programs").glob("img-*/NAMES")
    names = sorted(unicodedata.normalize("NFC", p.name) for p in copy.iterdir())
    assert got == b"1111", f"the first name read {got!r} ({names})"
    assert "A\u00e4.DAT" in names and "A\u00f6.DAT" in names, f"host names {names}"
    assert (copy / "A\u00e4.DAT").read_bytes() == b"1111", "Aä.DAT does not hold what the program wrote"
    return f"read back {got!r}, host names {names}"


def case_gemdos_accented_host_name(module, work):
    """Un fichier hôte au nom accentué, écrit en forme décomposée (NFD, ce que rend macOS),
    s'ouvre depuis le programme sous son nom Atari : « CAFÉ.TXT » est « CAF\x90.TXT »."""
    import unicodedata

    def build(W, pcrel, labels, w):
        W(0x3F3C, 0); pcrel(0x487A, "name"); W(0x3F3C, 0x3D, 0x4E41, 0x508F, 0x3600)     # Fopen(name, 0)
        pcrel(0x487A, "rd"); W(0x2F3C, 0, 4, 0x3F03, 0x3F3C, 0x3F, 0x4E41, 0x4FEF, 12)    # Fread 4
        W(0x3F03, 0x3F3C, 0x3E, 0x4E41, 0x588F, 0x60FE)                                  # Fclose
        z = b"CAF\x90.TXT\0\0"
        labels["name"] = len(w); W(*(int.from_bytes(z[i:i + 2], "big") for i in range(0, len(z), 2)))
        W(0x5245, 0x5355)                                                                # « RESU »
        labels["rd"] = len(w); W(0, 0)
    c, media = core(module, work)
    d = media / "CAFE"
    d.mkdir()
    write_prg(d / "CAFE.PRG", gemdos_asm(build))
    (d / unicodedata.normalize("NFD", "CAF\u00c9.TXT")).write_bytes(b"CAFE")
    assert c.load(d / "CAFE.PRG"), c.messages
    c.run(900)
    ram = c.ram()
    at = ram.find(b"RESU")
    assert at >= 0, "program not found in RAM"
    got = ram[at + 4:at + 8]
    assert got == b"CAFE", f"CAF\\x90.TXT read {got!r}"
    return f"CAF\\x90.TXT read {got!r}"


def case_stale_copy_stages(module, work):
    """Une copie privée interrompue (processus tué) laisse « <clé>.tmp-N » : effacé à la copie
    suivante s'il a plus d'une heure ; un plus récent (autre instance en train de copier)
    reste."""
    import os
    c, media = core(module, work)
    d = writer_folder(media)
    assert c.load(d / "WRITER.PRG"), c.messages
    c.lib.retro_unload_game()
    programs = work / "saves" / "neost" / "programs"
    copy, = programs.glob("img-*")
    shutil.rmtree(copy)
    old, recent = programs / (copy.name + ".tmp-0"), programs / (copy.name + ".tmp-7")
    for stage in (old, recent):
        (stage / "WRITER").mkdir(parents=True)
    os.utime(old, (1, 1))
    assert c.load(d / "WRITER.PRG"), c.messages
    assert not old.exists() and recent.exists(), sorted(p.name for p in programs.iterdir())
    assert copy.is_dir()
    return "stale stage removed, recent one kept"


def case_gemdos_state_other_player(module, work):
    """Un programme sur C: (copie privée), en netplay entre deux joueurs : chacun monte la
    copie sous SON dossier de sauvegardes. L'état de l'hôte se reprend chez l'invité et les
    deux machines restent égales. Avant, la racine absolue de C: inscrite dans l'état devait
    être la même : refusé (« drive root … changed »), le netplay ne démarrait pas ; de même
    pour les états du module 0.7.8, qui montait le dossier du joueur."""
    from libretro_frontend import Core
    cores = []
    for who in ("host", "guest"):
        system, saves, media = sandbox(work / who)
        d = media / "APPEND"
        d.mkdir()
        write_prg(d / "APPEND.PRG", append_prg(3000))
        mod = module
        if who == "guest":
            mod = work / who / "lib" / module.name
            mod.parent.mkdir()
            shutil.copy(module, mod)
        c = Core(mod, system, saves, {"neost_clock": "fixed"})
        c.savestate_context = 3                     # ROLLBACK_NETPLAY
        assert c.load(d / "APPEND.PRG"), c.messages
        cores.append(c)
    host, guest = cores
    assert host.lib._handle != guest.lib._handle
    # Même C: des deux côtés (les fichiers de l'hôte sont hors de l'état : un C: différent
    # ferait diverger, limite écrite dans docs/LIBRETRO.md).
    host.run(300)
    guest.run(300)
    assert guest.load_state(host.save_state()), "the guest refused the host's state"
    host.run(300)
    guest.run(300)
    assert host.ram() == guest.ram(), "host and guest diverged"
    assert not any("differs" in m for m in guest.messages), guest.messages
    # Un invité dont le dossier a un fichier de plus (autre version, autres sauvegardes) :
    # l'état se reprend, mais les fichiers hors de l'état diffèrent ; l'écran le dit.
    system, saves, media = sandbox(work / "other")
    d = media / "APPEND"
    d.mkdir()
    write_prg(d / "APPEND.PRG", append_prg(3000))
    (d / "README.TXT").write_bytes(b"another copy")
    mod = work / "other" / "lib" / module.name
    mod.parent.mkdir()
    shutil.copy(module, mod)
    other = Core(mod, system, saves, {"neost_clock": "fixed"})
    other.savestate_context = 3
    assert other.load(d / "APPEND.PRG"), other.messages
    other.run(300)
    state = host.save_state()
    assert other.load_state(state) and other.load_state(state), "the guest refused the host's state"
    warned = [m for m in other.messages if "differs from the host" in m]
    assert len(warned) == 1, other.messages
    return "guest took the host's state with C: under its own save folder; another copy is named"


def case_content_folder_untouched(module, work):
    """Un .PRG qui écrit : son dossier reste identique octet pour octet, le fichier va dans
    la copie privée (saves/neost/programs), retrouvée au chargement suivant."""
    c, media = core(module, work)
    d = writer_folder(media)
    before = folder_snapshot(d)
    assert c.load(d / "WRITER.PRG"), c.messages
    c.run(900)
    assert folder_snapshot(d) == before, sorted(folder_snapshot(d))
    out, = (work / "saves" / "neost" / "programs").glob("img-*/WRITER/OUT.TXT")
    assert out.read_bytes() == b"NEST", out.read_bytes()
    c.lib.retro_unload_game()
    assert c.load(d / "WRITER.PRG") and out.exists()
    copies = list((work / "saves" / "neost" / "programs").glob("img-*"))
    assert len(copies) == 1, copies
    return "folder unchanged, OUT.TXT in the private copy"


def case_content_folder_original_option(module, work):
    """Écritures du dossier du programme = Dossier d'origine : la conduite d'avant."""
    c, media = core(module, work, {"neost_gemdos_writes": "original"})
    d = writer_folder(media)
    assert c.load(d / "WRITER.PRG"), c.messages
    c.run(900)
    assert (d / "OUT.TXT").read_bytes() == b"NEST"
    assert not (work / "saves" / "neost" / "programs").exists()
    return "OUT.TXT written next to the program"


def case_content_folder_too_large(module, work):
    """Dossier trop gros pour une copie : C: en lecture seule, rien d'écrit, message à l'écran."""
    c, media = core(module, work)
    d = writer_folder(media)
    junk = d / "JUNK"
    junk.mkdir()
    for i in range(4100):
        (junk / f"F{i:05d}.DAT").write_bytes(b"")
    before = folder_snapshot(d)
    assert c.load(d / "WRITER.PRG"), c.messages
    c.run(900)
    assert folder_snapshot(d) == before
    assert any("read-only" in m for m in c.messages), c.messages
    return [m for m in c.messages if "read-only" in m][0]


def case_content_gem_folder(module, work):
    """Marqueur .gem : le dossier voisin est copié puis monté ; l'original reste tel quel."""
    c, media = core(module, work)
    d = writer_folder(media, "GAME")
    (media / "GAME.gem").write_bytes(b"")
    before = folder_snapshot(d)
    assert c.load(media / "GAME.gem"), c.messages
    c.run(300)
    copy, = (work / "saves" / "neost" / "programs").glob("img-*/GAME")
    assert folder_snapshot(copy) == before and folder_snapshot(d) == before
    return c.messages[0]


def case_content_gemdos(module, work):
    """`.gemdos` : le dossier de Batocera, le même avec « / » final, l'archive d'un disque dur
    (tout sur C:, même avec une disquette dedans), le dossier zippé et la ligne de liste."""
    import zipfile
    c, media = core(module, work)
    d = media / "GAME.gemdos"
    (d / "SAVE").mkdir(parents=True)
    write_prg(d / "WRITER.PRG", writer_prg("SAVE\\OUT.TXT"))
    before = folder_snapshot(d)
    (media / "LIST.m3u").write_text("#AUTO:C:\\WRITER.PRG\nGAME.gemdos\n")
    (media / "ARCH.m3u").write_text("#AUTO:C:\\WRITER.PRG\nDRIVE.gemdos\n")

    def pack(path, prefix, disk):
        with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
            z.writestr(prefix + "SAVE/", b"")
            z.write(d / "WRITER.PRG", prefix + "WRITER.PRG")
            if disk:
                z.write(media / "diskA.st", prefix + "FILES/C.ST")
    pack(media / "DRIVE.gemdos", "", True)
    pack(media / "WRAPPED.zip", "INNER.gemdos/", True)
    saves = work / "saves" / "neost"
    for content in (str(d), str(d) + "/"):
        assert c.load(content), c.messages
        assert "GEMDOS: GAME.gemdos" in c.messages[-1], c.messages
        c.run(60)
        c.lib.retro_unload_game()
    copy, = (saves / "programs").glob("img-*/GAME.gemdos")
    assert not (copy / "SAVE" / "OUT.TXT").exists()
    assert c.load(media / "LIST.m3u"), c.messages
    c.run(900)
    assert (copy / "SAVE" / "OUT.TXT").read_bytes() == b"NEST"
    c.lib.retro_unload_game()
    assert folder_snapshot(d) == before
    packed = (media / "DRIVE.gemdos").read_bytes()
    assert c.load(media / "DRIVE.gemdos"), c.messages
    assert "GEMDOS: DRIVE.gemdos (2 files on C:)" in c.messages[-1] and "A:" not in c.messages[-1], c.messages
    c.lib.retro_unload_game()
    root, = (saves / "archives").glob("*/DRIVE")
    assert (root / "FILES" / "C.ST").is_file() and (root / "SAVE").is_dir()
    assert c.load(media / "ARCH.m3u"), c.messages
    c.run(900)
    assert (root / "SAVE" / "OUT.TXT").read_bytes() == b"NEST"
    c.lib.retro_unload_game()
    assert (media / "DRIVE.gemdos").read_bytes() == packed
    assert c.load(media / "WRAPPED.zip"), c.messages
    assert "C: WRAPPED.zip" in c.messages[-1], c.messages
    c.lib.retro_unload_game()
    (media / "BAD.gemdos").write_bytes(b"not an archive")
    assert not c.load(media / "BAD.gemdos")
    c.close()
    return "folder, trailing slash, hard disk archive, zipped folder and playlist entries mount on C:; originals untouched"


def case_content_folder_empty_dir(module, work):
    """Copie privée fidèle : un dossier livré vide (« SAVE ») existe dans la copie, où le
    programme écrit SAVE\\OUT.TXT ; fichiers et dossiers gardent leur date d'origine."""
    c, media = core(module, work)
    d = media / "SAVER"
    (d / "SAVE").mkdir(parents=True)
    write_prg(d / "SAVER.PRG", writer_prg("SAVE\\OUT.TXT"))
    (d / "DATA.BIN").write_bytes(b"x" * 64)
    old = 978_307_200                                   # 2001-01-01, une date qui ne vient pas de la copie
    for f in (d / "DATA.BIN", d / "SAVER.PRG", d / "SAVE"):
        os.utime(f, (old, old))
    assert c.load(d / "SAVER.PRG"), c.messages
    c.run(900)
    copy, = (work / "saves" / "neost" / "programs").glob("img-*/SAVER")
    assert (copy / "SAVE" / "OUT.TXT").is_file(), sorted(str(p.relative_to(copy)) for p in copy.rglob("*"))
    assert (copy / "SAVE" / "OUT.TXT").read_bytes() == b"NEST"
    assert not (d / "SAVE" / "OUT.TXT").exists()
    dates = {n: int((copy / n).stat().st_mtime) for n in ("DATA.BIN", "SAVER.PRG")}
    assert dates == {"DATA.BIN": old, "SAVER.PRG": old}, dates
    return "SAVE\\OUT.TXT written in the copy; file dates kept"


def case_content_folder_updated(module, work):
    """Le joueur met son dossier à jour : nouvelle copie, où passent les fichiers que le
    jeu a écrits dans l'ancienne (créés, ou modifiés là où la mise à jour n'a pas touché) ;
    un fichier changé des deux côtés reste dans l'ancienne, et un message dit où."""
    c, media = core(module, work)
    d = writer_folder(media)
    (d / "README.TXT").write_bytes(b"v1")            # livré, jamais écrit par le jeu
    programs = work / "saves" / "neost" / "programs"
    assert c.load(d / "WRITER.PRG"), c.messages
    c.run(900)
    first, = programs.glob("img-*/WRITER/OUT.TXT")
    first = first.parent
    c.lib.retro_unload_game()
    (first / "DATA.BIN").write_bytes(b"SAVED")        # le jeu récrit un fichier livré
    (first / "SLOT").mkdir()
    (first / "SLOT" / "1.SAV").write_bytes(b"slot")   # et en crée un dans un dossier neuf
    (d / "PATCH.DAT").write_bytes(b"v2")              # mise à jour : un fichier ajouté
    (d / "README.TXT").write_bytes(b"v2")             # et un fichier livré changé, que le jeu n'a pas écrit
    seen = len(c.messages)
    assert c.load(d / "WRITER.PRG"), c.messages
    assert "Folder changed: saved files carried over to its new copy" in c.messages[seen:], c.messages[seen:]
    second, = [p.parent for p in programs.glob("img-*/WRITER/PATCH.DAT")]
    assert second != first
    got = {n: (second / n).read_bytes() for n in ("OUT.TXT", "DATA.BIN", "SLOT/1.SAV", "PATCH.DAT", "README.TXT")}
    assert got == {"OUT.TXT": b"NEST", "DATA.BIN": b"SAVED", "SLOT/1.SAV": b"slot", "PATCH.DAT": b"v2",
                   "README.TXT": b"v2"}, got
    assert (first / "DATA.BIN").read_bytes() == b"SAVED" and (first / "OUT.TXT").read_bytes() == b"NEST"
    c.lib.retro_unload_game()
    # Seconde mise à jour qui change DATA.BIN : la version du jeu ne l'écrase pas.
    (d / "DATA.BIN").write_bytes(b"new data v3")
    seen = len(c.messages)
    assert c.load(d / "WRITER.PRG"), c.messages
    where = f"saves/neost/programs/{second.parent.name}/WRITER"
    notes = [m for m in c.messages[seen:] if m.endswith(where)]
    assert notes, c.messages[seen:]
    third, = [p.parent for p in programs.glob("img-*/WRITER/DATA.BIN") if p.read_bytes() == b"new data v3"]
    assert (third / "OUT.TXT").read_bytes() == b"NEST" and (third / "SLOT" / "1.SAV").read_bytes() == b"slot"
    assert (second / "DATA.BIN").read_bytes() == b"SAVED"
    c.lib.retro_unload_game()
    # Un autre jeu dans un dossier du même nom n'est pas une mise à jour du premier.
    (media / "elsewhere").mkdir()
    other = writer_folder(media / "elsewhere")
    (other / "OTHER.DAT").write_bytes(b"other game")
    seen = len(c.messages)
    assert c.load(other / "WRITER.PRG"), c.messages
    assert not any("New copy" in m or "carried" in m for m in c.messages[seen:]), c.messages[seen:]
    mine, = [p.parent for p in programs.glob("img-*/WRITER/OTHER.DAT")]
    assert not (mine / "OUT.TXT").exists() and not (mine / "SLOT").exists()
    return notes[0]


def case_state_other_tos(module, work):
    """État pris avec un autre EmuTOS (le français intégré à la 0.7.8 : mêmes octets
    qu'etos192fr.img). TOS en automatique : la machine de l'état se reconstruit avec ce fichier.
    TOS choisi : refusé, et l'écran dit lequel le relirait. Fichier absent : refusé."""
    from libretro_frontend import Core
    system, saves, media = sandbox(work)
    c = Core(module, system, saves, {"neost_tos": "etos192fr.img", "neost_clock": "fixed"})
    assert c.load(media / "diskA.st"), c.messages
    c.run(300)
    blob, ram = c.save_state(), c.ram()
    c.close()
    c = Core(module, system, saves, {"neost_clock": "fixed"})
    assert c.load(media / "diskA.st") and "EmuTOS UK" in c.messages[-1], c.messages
    c.run(5)
    assert c.load_state(blob) and c.ram() == ram, c.messages
    c.run(5)
    c.close()
    c = Core(module, system, saves, {"neost_tos": "etos192uk.img", "neost_clock": "fixed"})
    assert c.load(media / "diskA.st") and "EmuTOS UK" in c.messages[-1], c.messages
    c.run(5)
    before = c.ram()
    assert not c.load_state(blob) and c.ram() == before
    assert c.messages[-1] == "State saved with etos192fr.img: choose it in the TOS option", c.messages
    c.close()
    (system / "neost" / "etos192fr.img").unlink()
    c = Core(module, system, saves, {"neost_clock": "fixed"})
    assert c.load(media / "diskA.st")
    c.run(5)
    assert not c.load_state(blob)
    assert c.messages[-1] == "State refused: it was saved with another TOS ROM", c.messages
    return "loaded with the TOS option on automatic; etos192fr.img named otherwise; another ROM when none matches"


def case_archive_empty_dir(module, work):
    """Programme dans une archive avec un dossier vide (« GAME/SAVE/ ») : le dossier est
    créé à l'extraction, et le programme y écrit SAVE\\OUT.TXT."""
    import zipfile
    c, media = core(module, work)
    prg = media / "GAME.PRG"
    write_prg(prg, writer_prg("SAVE\\OUT.TXT"))
    with zipfile.ZipFile(media / "Game.zip", "w") as z:
        z.write(prg, "GAME/GAME.PRG")
        z.writestr("GAME/SAVE/", b"")
    prg.unlink()
    assert c.load(media / "Game.zip"), c.messages
    c.run(900)
    out = list((work / "saves" / "neost" / "archives").rglob("GAME/SAVE/OUT.TXT"))
    assert len(out) == 1 and out[0].read_bytes() == b"NEST", \
        sorted(str(p) for p in (work / "saves" / "neost" / "archives").rglob("*"))
    return "SAVE\\OUT.TXT written in the unpacked folder"


def case_archive_stale_parts(module, work):
    """Extraction interrompue (processus tué) : « GAME.PRG.part-0 » reste à côté du fichier
    publié ensuite sous un autre numéro, visible en C:. Effacé au chargement suivant s'il a
    plus d'une heure ; un plus récent (autre instance en train d'extraire) reste."""
    import zipfile
    c, media = core(module, work)
    prg = media / "GAME.PRG"
    write_prg(prg, writer_prg())
    with zipfile.ZipFile(media / "Game.zip", "w") as z:
        z.write(prg, "GAME/GAME.PRG")
    prg.unlink()
    assert c.load(media / "Game.zip"), c.messages
    c.lib.retro_unload_game()
    game, = (work / "saves" / "neost" / "archives").rglob("GAME/GAME.PRG")
    old, recent = game.parent / "GAME.PRG.part-0", game.parent / "GAME.PRG.part-1"
    for part in (old, recent):
        part.write_bytes(b"half")
    os.utime(old, (1, 1))
    assert c.load(media / "Game.zip"), c.messages
    assert not old.exists() and recent.exists() and game.is_file(), sorted(p.name for p in game.parent.iterdir())
    return "stale .part-N removed, recent one kept"


def case_options_order(module, work):
    """Ordre d'affichage des options (orderOptions) : dans chaque catégorie, ce qui sert à
    tous les modèles et à la manette d'abord (machine, TOS, RAM… ; ports, stick… ;
    disquettes rapides, lecteurs…)."""
    c, _ = core(module, work)
    keys = list(c.option_defs)
    for group in (["neost_machine", "neost_tos", "neost_ram", "neost_video_standard", "neost_monitor",
                   "neost_reset", "neost_clock"],
                  ["neost_ports", "neost_left_stick", "neost_autofire_rate"],
                  ["neost_fast_floppy", "neost_fast_boot", "neost_fast_speed", "neost_drive_a", "neost_drive_b",
                   "neost_disk_control_drive", "neost_autorun", "neost_gemdos_writes"]):
        at = [keys.index(k) for k in group if k in keys]
        assert len(at) == len(group), [k for k in group if k not in keys]
        assert at == sorted(at), [keys[i] for i in sorted(at)]
    return f"{len(keys)} options, groups in order"


def case_tos_uk_order(module, work):
    """Choix automatique, paquet EmuTOS 256 et 512 britanniques : le STE prend le 256 Ko,
    comme avec un seul pays installé (même version 2.06, l'ordre des noms départage)."""
    def sysvars(roms):
        sub = work / "-".join(r[4:7] for r in roms)
        system, _, media = sandbox(sub)
        for f in (system / "neost").iterdir():
            f.unlink()
        for r in roms:
            shutil.copy(ROOT / "roms" / r, system / "neost" / r)
        from libretro_frontend import Core
        c = Core(module, system, sub / "saves", {"neost_clock": "fixed", "neost_machine": "ste"})
        assert c.load(media / "diskA.st"), c.messages
        c.run(400)
        ram = c.ram()[0x400:0x1000]
        c.close()
        return ram
    if not (ROOT / "roms" / "etos512uk.img").is_file():
        return "skipped: roms/etos512uk.img absent"
    only256 = sysvars(["etos256uk.img"])
    only512 = sysvars(["etos512uk.img"])
    assert only256 != only512, "the two ROMs leave the same system variables: the case cannot tell them apart"
    both = sysvars(["etos256uk.img", "etos512uk.img"])
    assert both == only256, "STE started with etos512uk.img"
    return "STE: etos256uk.img chosen before etos512uk.img"


def case_tos_english(module, work):
    """TOS automatique, toujours en anglais : EmuTOS au bureau, même avec des TOS Atari installés ;
    pour un contenu, le TOS Atari britannique s'il y est, sinon EmuTOS, jamais l'allemand ni le français."""
    from libretro_frontend import Core

    def label(roms, content):
        sub = work / "-".join([r[:8] for r in roms] + [str(content)])
        system, saves, media = sandbox(sub)
        for f in (system / "neost").iterdir():
            f.unlink()
        for r in roms:
            shutil.copy(ROOT / "roms" / r, system / "neost")
        c = Core(module, system, saves, {"neost_clock": "fixed", "neost_machine": "st"})
        assert c.load(media / "diskA.st" if content else None), c.messages
        text = c.messages[0]
        c.close()
        return text
    assert "EmuTOS UK" in label(["etos192fr.img", "etos192us.img"], False)
    assert "EmuTOS UK" in label(["etos192fr.img", "etos192us.img"], True)
    atari = ["tos104de.img", "tos104fr.img", "tos104uk.img"]
    if not all((ROOT / "roms" / r).is_file() for r in atari + ["tos104us.img"]):
        return "EmuTOS UK before FR and US; Atari ROMs absent"
    assert "TOS 1.04 UK" in label(atari, True) and "EmuTOS UK" in label(atari, False)
    assert "EmuTOS UK" in label(atari[:2] + ["tos104us.img"], True)
    return "desktop: EmuTOS UK; content: TOS 1.04 UK, or EmuTOS UK without it"


def case_fast_boot_empty_drive(module, work):
    """Programme de C: sous un TOS Atari, lecteur A vide : les attentes du lecteur et du disque dur
    (35 s d'écran blanc sous TOS 1.04, 84 s de barre sous TOS 2.06) passent par le démarrage
    accéléré, et une reprise d'état pendant ces attentes se rejoue à l'identique."""
    from libretro_frontend import Core

    def run(rom, machine, mode):
        system, saves, media = sandbox(work / f"{machine}{mode}")
        shutil.copy(ROOT / "roms" / rom, system / "neost")          # avant le cœur, qui liste les TOS
        c = Core(module, system, saves, {"neost_machine": machine, "neost_tos": rom,
                                         "neost_clock": "fixed", "neost_fast_boot": mode})
        body = SUPER + [0x21FC, 0x1234, 0x5678, 0x0600, 0x60FE]          # témoin en $600, boucle
        write_prg(media / "MARK.PRG", body)
        assert c.load(media / "MARK.PRG") and "EmuTOS" not in c.messages[0], c.messages
        for n in range(1, 6000):
            if n == 120 and mode == "enabled":
                state = c.save_state()
                assert state, "state refused during the wait"
                c.run(5)
                after = c.save_state()
                assert c.load_state(state)
                c.run(5)
                assert c.save_state() == after, f"{machine}: the replay of the wait differs"
                assert c.load_state(state)
            c.run(1)
            if c.ram()[0x600:0x604] == bytes.fromhex("12345678"):
                c.close()
                return n
        raise AssertionError(f"{machine} {mode}: the program never started")
    roms = {"st": "tos104uk.img", "megaste": "tos206uk.img"}
    if not all((ROOT / "roms" / r).is_file() for r in roms.values()):
        return "skipped: roms/tos104uk.img or tos206uk.img absent"
    out = []
    for machine, rom in roms.items():
        slow, fast = run(rom, machine, "disabled"), run(rom, machine, "enabled")
        assert fast * 4 < slow, f"{machine}: {slow} -> {fast} host frames"
        out.append(f"{machine} {slow} -> {fast}")
    return "host frames to the program: " + ", ".join(out)


def case_first_contact(module, work):
    """Premier contact à la manette, sans TOS installé ni contenu : EmuTOS intégré démarre,
    le message de chargement dit où sont le clavier et l'aide, une seule fois par session."""
    from libretro_frontend import Core
    (work / "system").mkdir()
    (work / "saves").mkdir()
    c = Core(module, work / "system", work / "saves")
    assert c.load(None), c.messages
    assert "EmuTOS" in c.messages[0] and "L3: keyboard, hold for help" in c.messages[0], c.messages
    c.run(10)
    c.lib.retro_unload_game()
    assert c.load(None) and "L3" not in c.messages[-1], c.messages
    return c.messages[0]


# Verrous NEOST_* du cœur : ignorés par le module (util/Env.hpp, libretro/EnvGate.cpp),
# sauf NEOST_LIBRETRO_ENV=1. Un verrou de comportement posé dans l'environnement du
# frontend désynchronisait deux joueurs en netplay.
ENV_LOCKS = {"NEOST_WS": "1", "NEOST_YM_MIXING": "1", "NEOST_NO_SNAP": "1", "NEOST_SHIFTER_STATE": "1",
             "NEOST_IACK_MFP": "16", "NEOST_RAM_SLOT": "0"}


def _env_probe(module, work, env):
    """Processus neuf (le cœur lit certains verrous au chargement) : 300 trames de la
    disquette de démonstration, empreinte de l'image, du son et de la RAM."""
    import hashlib
    os.environ.update(env)
    work = Path(work)
    c, media = core(module, work, {"neost_clock": "fixed"})
    c.measure_audio = True
    assert c.load(media / "diskA.st"), c.messages
    c.run(300)
    h = hashlib.sha1(bytes(c.frame[2]))
    h.update(str(c.audio_energy).encode())
    h.update(bytes(c.ram()))
    c.close()
    return h.hexdigest()


def case_env_ignored(module, work):
    """Même émulation avec ou sans verrous NEOST_* dans l'environnement ; avec
    NEOST_LIBRETRO_ENV=1, les verrous reprennent effet (porte des bancs)."""
    ctx = mp.get_context("spawn")
    # Sous --asan, l'enfant doit recevoir le runtime comme le cas lui-même. dyld retire
    # DYLD_INSERT_LIBRARIES de l'environnement du cas : l'enfant chargeait le module sans
    # ASan (« Interceptors are not working »), mourait, et le Pool attendait sans fin (cas
    # bloqué 1 500 s). Le banc marque --asan (LIBRETRO_BENCH_ASAN) ; l'attente est bornée.
    if os.environ.get("LIBRETRO_BENCH_ASAN"):
        ctx.set_executable(asan_python())
        os.environ.update(asan_env())
    got = {}
    for name, env in (("plain", {}), ("locked", ENV_LOCKS), ("allowed", {**ENV_LOCKS, "NEOST_LIBRETRO_ENV": "1"})):
        d = work / name
        d.mkdir()
        with ctx.Pool(1) as pool:
            got[name] = pool.apply_async(_env_probe, (module, str(d), env)).get(timeout=240)
    assert got["locked"] == got["plain"], "a NEOST_* lock changed the emulation in the module"
    assert got["allowed"] != got["plain"], "NEOST_LIBRETRO_ENV=1 did not let the locks through"
    return "locks ignored; NEOST_LIBRETRO_ENV=1 lets them through"


def _fd_count():
    for d in ("/dev/fd", "/proc/self/fd"):
        if os.path.isdir(d):
            return len(os.listdir(d))
    return None


def _live_heap_kb():
    """Octets alloués et non rendus (pas la mémoire résidente, que l'allocateur garde) :
    malloc_zone_statistics sous macOS, mallinfo2 de la glibc sous Linux ; None ailleurs."""
    import ctypes as C
    try:
        if sys.platform == "darwin":
            class Stats(C.Structure):
                _fields_ = [("blocks", C.c_uint), ("in_use", C.c_size_t), ("max", C.c_size_t), ("alloc", C.c_size_t)]
            st = Stats()
            C.CDLL("/usr/lib/libSystem.B.dylib").malloc_zone_statistics(None, C.byref(st))
            return st.in_use // 1024
        if sys.platform.startswith("linux"):
            class Info2(C.Structure):
                _fields_ = [(n, C.c_size_t) for n in ("arena", "ordblks", "smblks", "hblks", "hblkhd", "usmblks",
                                                     "fsmblks", "uordblks", "fordblks", "keepcost")]
            libc = C.CDLL(None)
            libc.mallinfo2.restype = Info2
            info = libc.mallinfo2()
            return (info.uordblks + info.hblkhd) // 1024
    except (OSError, AttributeError):
        return None
    return None


def case_load_unload_cycles(module, work):
    """Chargements, déchargements, deinit et init répétés : ni descripteur de fichier ni
    mémoire perdus (même nombre de descripteurs ; tas vivant stable après chauffe)."""
    import zipfile
    c, media = core(module, work)
    with zipfile.ZipFile(media / "Two.zip", "w", zipfile.ZIP_DEFLATED) as z:
        z.write(media / "diskA.st", "Game (Disk 1 of 2).st")
        z.write(media / "PDATS295.msa", "Game (Disk 2 of 2).msa")
    write_hard_disk(media / "Games.hd", {"README.TXT": b"NeoST\r\n"})
    contents = [media / "diskA.st", media / "two.m3u", media / "Two.zip", media / "BARS_L" / "BARS.TOS",
                media / "Games.hd", None]

    def cycle(n):
        for _ in range(n):
            for item in contents:
                assert c.load(item), (item, c.messages[-1:])
                c.run(20)
                assert c.save_state()
                c.lib.retro_unload_game()
            c.lib.retro_deinit()
            c.lib.retro_init()
    cycle(3)
    fds = _fd_count()
    # Le tas oscille par paliers de 2,7 Mio d'un tour à l'autre, sans tendance (cause non trouvée ; 360 chargements relevés sous macOS le
    # 2026-12-30 : 8 à 16 Mio). Une fuite relève aussi le minimum : comparer ceux des quatre premiers et des quatre
    # derniers tours, distants de 48 chargements : la marge de 4 Mio voit une perte de 85 Kio par chargement.
    heaps = []
    for _ in range(12):
        cycle(1)
        heaps.append(_live_heap_kb())
    fds2 = _fd_count()
    assert fds == fds2, f"file descriptors {fds} -> {fds2}"
    # Sous ASan, la quarantaine garde les blocs rendus : le tas vivant n'y dit rien.
    if None in heaps:
        return f"72 loads: {fds} fds before and after, live heap not measured"
    heap, heap2 = min(heaps[:4]), min(heaps[-4:])
    if "ASAN_OPTIONS" not in os.environ:
        assert heap2 - heap < 4096, f"live heap floor grew by {heap2 - heap} KiB over 48 loads"
    return f"72 loads: {fds} fds before and after, live heap floor {heap} -> {heap2} KiB"


# Cas limites à la frontière du frontend.
def case_playlist_remove_pending_middle(module, work):
    c, media = core(module, work)
    (media / "three.m3u").write_text("diskA.st\nPDATS295.msa\ndiskA.st|Third\n")
    assert c.load(media / "three.m3u")
    d = c.disk
    assert d.set_eject_state(True) and d.set_image_index(1)
    c.set_option("neost_disk_control_drive", "b")
    assert d.set_image_index(1) and d.replace_image_index(1, None)
    assert d.get_image_index() == 1, "the edited tray did not select the successor"
    c.set_option("neost_disk_control_drive", "a")
    assert d.get_image_index() == d.get_num_images(), "A selected the successor of the deleted entry"
    assert d.set_eject_state(False)
    state = c.save_state()
    assert state and c.load_state(state) and d.get_image_index() == d.get_num_images()
    return "the edited tray advances while the other tray drops the removed selection"


def case_playlist_unassigned_slot(module, work):
    import ctypes as C
    from libretro_frontend import Game
    c, media = core(module, work)
    assert c.load(media / "two.m3u")
    d = c.disk
    assert d.set_eject_state(True) and d.add_image_index()
    slot = d.get_num_images() - 1
    assert not d.set_image_index(slot), "selected a slot before assigning an image"
    out = C.create_string_buffer(1024)
    assert not d.get_image_path(slot, out, len(out))
    assert not d.get_image_label(slot, out, len(out))
    game = Game(str(media / "diskA.st").encode(), None, 0, None)
    assert d.replace_image_index(slot, C.byref(game))
    assert d.set_image_index(slot) and d.set_eject_state(False)
    return "an added slot becomes selectable after assignment"


def case_playlist_short_buffers(module, work):
    import ctypes as C
    c, media = core(module, work)
    assert c.load(media / "two.m3u")
    # Le chemin est rendu avec les séparateurs de l'hôte : sous Windows (Python MSYS2, qui
    # écrit « / »), le comparer octet à octet au chemin du banc échouait sans rien dire. La
    # longueur exacte se lit donc dans la réponse du cœur, et le chemin se compare en chemin.
    for lookup, same in ((c.disk.get_image_path, lambda v: Path(os.fsdecode(v)) == media / "diskA.st"),
                         (c.disk.get_image_label, lambda v: v == b"Boot disk")):
        full = C.create_string_buffer(4096)
        assert lookup(0, full, len(full)), "text not returned in a large buffer"
        assert same(full.value), f"unexpected text {full.value!r}"
        size = len(full.value)
        out = C.create_string_buffer(size + 1)
        assert not lookup(0, out, size), "truncated text reported as complete"
        assert lookup(0, out, size + 1) and out.value == full.value, "exact-size buffer refused"
    return "both disk strings report a short buffer and fit at the exact size"


def case_playlist_cd_without_drive(module, work):
    import ctypes as C
    from libretro_frontend import Game
    from run_cdrom import iso_image, WITNESS
    c, media = core(module, work, {"neost_machine": "st"})
    assert c.load(media / "two.m3u")
    path = media / "disc.iso"
    path.write_bytes(iso_image(WITNESS + bytes(2000))[0])
    game = Game(str(path).encode(), None, 0, None)
    d = c.disk
    assert d.set_eject_state(True)
    assert not d.replace_image_index(0, C.byref(game)), "accepted a CD without a CD drive"
    assert d.set_eject_state(False), "the previous image was lost"
    return "a CD replacement is refused while the floppy remains selectable"


def case_siblings_relative_path(module, work):
    c, media = core(module, work)
    shutil.copyfile(media / "diskA.st", media / "Game Disk 1.st")
    shutil.copyfile(media / "PDATS295.msa", media / "Game Disk 2.msa")
    old_cwd = Path.cwd()
    try:
        os.chdir(media)
        assert c.load("Game Disk 2.msa")
        assert c.disk.get_num_images() == 2, "relative path lost the sibling beside it"
        assert c.disk.get_image_index() == 1
    finally:
        os.chdir(old_cwd)
    return "a bare relative filename finds its siblings and keeps its selected index"


def case_playlist_hotkey_single_image(module, work):
    c, media = core(module, work, {"neost_p1_r3": "next_disk"})
    (media / "empty-a.m3u").write_text("#BOOTA: 0\ndiskA.st\n")
    assert c.load(media / "empty-a.m3u")
    d = c.disk
    assert d.get_image_index() == 1 and d.get_eject_state()
    press(c, 0, {"R3"})
    assert d.get_image_index() == 0 and not d.get_eject_state(), "hotkey ignored the only eligible disk"
    return "the next-disk shortcut inserts the sole disk into an empty tray"


def case_cheats_spaced_operators(module, work):
    c, _ = core(module, work)
    assert c.load(None)
    c.run(300)
    prev = c.ram()[0x600]
    _cheat(c, 0, True, f"0x600 ? ${prev:02X} : $5A + $601 = $A5 602:FF")
    c.run(2)
    assert c.ram()[0x600:0x603] == b"\x5a\xa5\xff", c.messages
    return "spaces around comparison and assignment operators preserve multi-code parsing"


def case_av_query_after_frequency_change(module, work):
    import ctypes as C
    from libretro_frontend import AvInfo
    c, media = core(module, work, {"neost_tos": "etos192fr.img", "neost_aspect": "tv"})
    write_prg(media / "SYNC.PRG", SUPER + [0x11FC, 0, 0x820A] + LOOP)
    assert c.load(media / "SYNC.PRG") and 49 < c.av[3] < 51
    c.run(400)
    assert c.av_infos and 59 < c.av_infos[-1][3] < 61, c.av_infos
    info = AvInfo()
    c.lib.retro_get_system_av_info(C.byref(info))
    assert round(info.timing.fps, 4) == c.av_infos[-1][3], "query returned the boot frequency"
    assert round(info.geometry.aspect, 4) == c.av_infos[-1][2], "query returned the boot TV aspect"
    start = len(c.av_infos)
    c.run(4)
    assert len(c.av_infos) == start, "query triggered a duplicate timing announcement"
    return "a GET after the program changes frequency preserves the announced timing and TV aspect"


def case_mouse_held_across_reset(module, work):
    c, _ = core(module, work, {"neost_clock": "fixed", "neost_fast_boot": "disabled",
                              "neost_fast_floppy": "disabled"})
    assert c.load(None)
    c.run(300)
    c.mouse[2] = True
    c.run(1)
    held = c.save_state()
    machine = {}
    for down in (False, True):
        assert c.load_state(held)
        c.mouse[2] = down
        c.lib.retro_reset()
        c.run(12)
        machine[down], _ = osk_parts(c.save_state())
    assert machine[True] != machine[False], "held and released mouse buttons produced identical guest states"
    return "a stationary mouse button held across a reset reaches the guest"


def case_mouse_released_after_state(module, work):
    """Un état pris bouton de souris enfoncé, rechargé bouton lâché : l'adaptateur garde dans
    l'état le bouton qu'il a envoyé (g_s.mouseL) et envoie le relâchement dès la première
    trame, comme la session qui le lâche sans recharger (TODO § 3.6, passe 9 du 2026-12-17)."""
    c, _ = core(module, work, {"neost_clock": "fixed", "neost_fast_boot": "disabled",
                              "neost_fast_floppy": "disabled"})
    assert c.load(None)
    c.run(300)
    c.mouse[2] = True
    c.run(4)
    held = c.save_state()
    machine = {}
    for name, reload, down in (("continued", False, False), ("reloaded", True, False), ("kept", True, True)):
        if reload:
            assert c.load_state(held)
        c.mouse[2] = down
        c.run(12)
        machine[name], _ = osk_parts(c.save_state())
    assert machine["kept"] != machine["continued"], "the held button left no trace in the guest"
    assert machine["reloaded"] == machine["continued"], "a state reloaded with the button released keeps it held"
    return "a button held in a state is released on the first frame after a reload"


def case_playlist_retry_missing_floppy(module, work):
    c, media = core(module, work, {"neost_clock": "fixed"})
    (media / "retry.m3u").write_text("diskA.st\nmissing.st\n")
    assert c.load(media / "retry.m3u")
    d = c.disk
    assert d.set_eject_state(True) and d.set_image_index(1)
    assert not d.set_eject_state(False)
    assert d.get_eject_state() and d.get_image_index() == 1
    shutil.copyfile(media / "diskA.st", media / "missing.st")
    assert d.set_eject_state(False) and d.get_image_index() == 1
    return "a failed close preserves the pending selection for retry"


# --- Vrai processeur du clavier (option neost_ikbd, docs/LLE_HLE.md) -----------------------
# La ROM du HD6301 appartient à Atari : jamais dans le dépôt ni dans un paquet. Le banc la lit
# sur place (roms/ikbd.rom de l'utilisateur, ignorée par Git, ou LIBRETRO_BENCH_IKBD_ROM) et
# la copie dans le dossier système du bac à sable, effacé avec lui. Sans elle, les cas qui la
# demandent sont sautés. Reconnue comme dans le cœur (Ikbd::isMcuRom) : 4 096 octets, CRC-32.
IKBD_ROM_SIZE, IKBD_ROM_CRC = 4096, 0x0296915D


def ikbd_rom():
    import zlib
    env = os.environ.get("LIBRETRO_BENCH_IKBD_ROM")
    for p in ([Path(env)] if env else []) + [ROOT / "roms" / "ikbd.rom", ROOT / "roms" / "IKBD.ROM",
                                              ROOT / "extern" / "mistery" / "IKBD.ROM"]:
        if p.is_file() and p.stat().st_size == IKBD_ROM_SIZE:
            data = p.read_bytes()
            if zlib.crc32(data) & 0xFFFFFFFF == IKBD_ROM_CRC:
                return data
    return None


IKBD_SKIP = "skipped: keyboard ROM absent (roms/ikbd.rom or LIBRETRO_BENCH_IKBD_ROM)"


def put_ikbd_rom(work, data):
    """Pose la ROM dans system/neost du bac à sable (créé par sandbox)."""
    (work / "system" / "neost" / "ikbd.rom").write_bytes(data)


def nstm_size(blob):
    return int.from_bytes(blob[10:14], "little")


def case_ikbd_rom_missing(module, work):
    """Option « Keyboard processor: Real » sans ROM, puis avec un fichier qui n'est pas la ROM :
    message à l'écran, clavier simulé gardé (état de même taille que le simulé), le bureau
    démarre."""
    c, media = core(module, work, {"neost_clock": "fixed"})
    assert c.load(media / "diskA.st")
    c.run(5)
    ref = nstm_size(c.save_state())
    c.lib.retro_unload_game()
    c.set_option("neost_ikbd", "real")
    assert c.load(media / "diskA.st"), c.messages
    c.run(5)
    assert any("Keyboard ROM not found" in m for m in c.messages), c.messages
    assert nstm_size(c.save_state()) == ref, ("the fallback state is not the simulated keyboard's", nstm_size(c.save_state()), ref)
    c.lib.retro_unload_game()
    (work / "system" / "neost" / "ikbd.rom").write_bytes(bytes(IKBD_ROM_SIZE))
    c.messages.clear()
    assert c.load(media / "diskA.st"), c.messages
    c.run(5)
    assert any("is not the 4 KB HD6301V1" in m for m in c.messages), c.messages
    assert nstm_size(c.save_state()) == ref, (nstm_size(c.save_state()), ref)
    # Option changée en cours de partie, sans ROM utilisable : même retour.
    c.set_option("neost_ikbd", "simulated")
    c.run(1)
    c.messages.clear()
    c.set_option("neost_ikbd", "real")
    c.run(300)
    assert any("is not the 4 KB HD6301V1" in m for m in c.messages), c.messages
    assert not any("real HD6301" in m for m in c.messages), c.messages
    return "missing and wrong ROM: message shown, simulated keyboard kept, at load and on option change"


def case_ikbd_real_keyboard(module, work):
    """Vrai 6301 : le clavier virtuel tape au programme témoin (Cconin) à travers la ROM du
    clavier ; mêmes touches, même état et même image avec anticipation et trames cachées."""
    rom = ikbd_rom()
    if rom is None:
        return IKBD_SKIP
    from libretro_frontend import Core
    system, saves, media = sandbox(work)
    put_ikbd_rom(work, rom)
    c = Core(module, system, str(saves), {"neost_tos": "etos192us.img", "neost_fast_floppy": "disabled",
                                         "neost_clock": "fixed", "neost_ikbd": "real"}, 3, 0)
    write_prg(media / "OSKTYPE.PRG", OSK_TYPE_PRG)
    assert c.load(media / "OSKTYPE.PRG")
    assert any("real HD6301" in m for m in c.messages), c.messages
    c.run(900)
    assert osk_typed(c) == b"", osk_typed(c)
    start = c.save_state()
    results = {}
    for mode in ("direct", "runahead", "hidden"):
        assert c.load_state(start)
        c.av_enable = 0 if mode == "hidden" else 3
        play(c, osk_script(), runahead=mode == "runahead")
        c.av_enable = 3
        c.run(1)
        results[mode] = (osk_typed(c), osk_parts(c.save_state()), c.frame_hash())
    d = results["direct"]
    assert d[0] == OSK_EXPECTED, f"typed {d[0]!r}, expected {OSK_EXPECTED!r}"
    for mode in ("runahead", "hidden"):
        r = results[mode]
        assert r[0] == d[0], f"{mode}: typed {r[0]!r}"
        assert r[1] == d[1], f"{mode}: state differs: {state_diff(d[1][0], r[1][0])}"
        assert r[2] == d[2], f"{mode}: picture differs"
    return f"typed {d[0]!r} through the real keyboard processor; identical with run-ahead and hidden frames"


def case_ikbd_real_joystick(module, work):
    """Vrai 6301 : la commande $14 (événements joystick) passe par la ROM ; B du joueur 1 tire
    sur le port 1, celui du joueur 2 sur le port 0."""
    rom = ikbd_rom()
    if rom is None:
        return IKBD_SKIP
    from libretro_frontend import Core
    system, saves, media = sandbox(work)
    put_ikbd_rom(work, rom)
    c = Core(module, system, str(saves), {"neost_tos": "etos192us.img", "neost_fast_floppy": "disabled",
                                         "neost_clock": "fixed", "neost_ikbd": "real"}, 3, 0)
    write_prg(media / "JOYLOG.PRG", JOY_LOG_PRG)
    assert c.load(media / "JOYLOG.PRG")
    c.run(900)
    assert joy_log(c) == [], joy_log(c)
    press(c, 0, {"B"})
    press(c, 0, {"A"})
    press(c, 1, {"B"})
    log = joy_log(c)
    assert log == fire(1) + [(1, 0x01), (1, 0x00)] + fire(0), f"packets: {log}"
    return f"{len(log)} joystick packets from the real keyboard processor, ports as in simulated mode"


def case_ikbd_real_mouse(module, work):
    """Vrai 6301 : la souris relative déplace le pointeur GEM (image changée), rejouée à
    l'identique depuis un état ; le toucher (pointeur absolu) ouvre la fenêtre du lecteur A."""
    rom = ikbd_rom()
    if rom is None:
        return IKBD_SKIP
    c, media = core(module, work, {"neost_pointer": "enabled", "neost_ikbd": "real"})
    put_ikbd_rom(work, rom)
    disk = media / "Desktop.st"
    write_floppy(disk, {"TEST.TXT": b"NeoST\r\n"})
    assert c.load(disk)
    assert any("real HD6301" in m for m in c.messages), c.messages
    c.run(700)
    start = c.save_state()

    def moved(dx):
        assert c.load_state(start)
        out = []
        for i in range(40):
            c.mouse[0] = dx if i < 20 else 0
            c.run(1)
            out.append(c.frame_hash())
        c.mouse[0] = 0
        return out

    still, right, again = moved(0), moved(4), moved(4)
    assert still[-1] != right[-1], "the relative mouse did not move the GEM pointer"
    assert right == again, "the mouse did not replay identically from the state"
    assert c.load_state(start)

    def white():
        w, h, raw = c.frame
        return sum(1 for y in range(60, 180) for x in range(60, 300)
                   if raw[(y * w + x) * 4] > 200 and raw[(y * w + x) * 4 + 1] > 200 and raw[(y * w + x) * 4 + 2] > 200)
    c.run(1)
    before = white()
    icon = (36 / 320, 30 / 200)
    c.touch(*icon, hold=2, after=2)
    c.touch(*icon, hold=2, after=120)
    after = white()
    assert after > before + 8000, f"white pixels {before} -> {after}: the window did not open"
    return f"relative mouse moved the pointer and replayed; double tap opened drive A ({before} -> {after} white pixels)"


def case_ikbd_state_modes(module, work):
    """États et changement de mode : l'état du vrai 6301 est dans l'état sauvegardé (plus
    long) ; la taille annoncée reste fixe ; un état pris dans un mode se reprend dans l'autre
    (la machine change de mode) et rejoue exactement la suite prise d'origine ; sans ROM, un
    état du vrai processeur est refusé sans toucher la session."""
    rom = ikbd_rom()
    if rom is None:
        return IKBD_SKIP
    c, media = core(module, work, {"neost_clock": "fixed", "neost_ikbd": "real"})
    put_ikbd_rom(work, rom)
    assert c.load(media / "diskA.st")
    size = c.lib.retro_serialize_size()
    c.run(400)

    def follow():
        out = []
        for i in range(90):
            c.mouse[0] = 2 if i % 9 == 0 else 0
            c.pad[0] = {"B"} if (i // 15) % 2 else set()
            c.run(1)
            out.append((c.frame_hash(), hashlib.sha1(c.ram()).hexdigest()[:12]))
        c.mouse[0], c.pad[0] = 0, set()
        return out

    real = c.save_state()
    real_after = follow()
    c.set_option("neost_ikbd", "simulated")
    c.run(1)
    assert any("Keyboard: simulated" in m for m in c.messages), c.messages
    simulated = c.save_state()
    simulated_after = follow()
    assert nstm_size(real) > nstm_size(simulated), (nstm_size(real), nstm_size(simulated))
    assert c.lib.retro_serialize_size() == size, "state size changed with the keyboard processor"
    # Machine simulée, état du vrai processeur : repris, même suite.
    assert c.load_state(real), "the real-keyboard state was refused in simulated mode"
    assert follow() == real_after, "the converted state did not replay the original run"
    # Machine maintenant réelle, état simulé : repris, même suite.
    assert c.load_state(simulated), "the simulated state was refused in real mode"
    assert follow() == simulated_after, "the converted state did not replay the original run"
    assert c.lib.retro_serialize_size() == size
    c.lib.retro_unload_game()
    # Sans ROM : l'état du vrai processeur est refusé, la session reste telle quelle.
    (work / "system" / "neost" / "ikbd.rom").unlink()
    c.messages.clear()
    assert c.load(media / "diskA.st")
    c.run(30)
    before = c.save_state()
    assert not c.load_state(real), "a real-keyboard state was accepted without the ROM"
    assert any("needs the keyboard ROM" in m for m in c.messages), c.messages
    assert c.save_state() == before, "the refused state changed the session"
    c.run(5)
    return (f"real-keyboard state {nstm_size(real) - nstm_size(simulated)} bytes longer, size fixed at {size}; "
            "both directions converted and replayed 90 frames exactly; refused cleanly without the ROM")


def case_ikbd_netplay(module, work):
    """Netplay : l'hôte joue avec le vrai 6301 ; l'invité, réglé en simulé mais avec la ROM,
    reçoit l'état de l'hôte, passe au vrai processeur et le suit trame pour trame."""
    rom = ikbd_rom()
    if rom is None:
        return IKBD_SKIP
    host, media = core(module, work / "host", {"neost_clock": "fixed", "neost_ikbd": "real"})
    put_ikbd_rom(work / "host", rom)
    assert host.load(media / "diskA.st")
    host.run(400)
    blob = host.save_state()
    assert blob
    ahead = []
    for i in range(120):
        host.pad[0] = {"B"} if (i // 10) % 2 else set()
        host.mouse[0] = 3 if i % 7 == 0 else 0
        host.run(1)
        ahead.append(hashlib.sha1(host.ram()).hexdigest())
    host.lib.retro_unload_game()
    shutil.rmtree(work / "host" / "saves")

    guest, gmedia = core(module, work / "guest", {"neost_clock": "fixed"})
    put_ikbd_rom(work / "guest", rom)
    assert guest.load(gmedia / "diskA.st")
    guest.run(30)
    guest.savestate_context = 3                       # RETRO_SAVESTATE_CONTEXT_ROLLBACK_NETPLAY
    assert guest.load_state(blob), "the guest refused the host's real-keyboard state"
    for i, h in enumerate(ahead):
        guest.pad[0] = {"B"} if (i // 10) % 2 else set()
        guest.mouse[0] = 3 if i % 7 == 0 else 0
        guest.run(1)
        assert hashlib.sha1(guest.ram()).hexdigest() == h, f"guest diverged from the host at frame {i}"
    return f"simulated guest took the host's real-keyboard state and matched it for {len(ahead)} frames"


CASES = {n[5:]: f for n, f in sorted(globals().items()) if n.startswith("case_")}


def _worker(case, module, work):
    try:
        verdict = True, case(module, work)
    except AssertionError as e:
        verdict = False, f"assertion: {e}"
    except Exception:
        verdict = False, traceback.format_exc(limit=3)
    (work / "result.json").write_text(json.dumps(verdict), encoding="utf-8")


def run_case(case, module, timeout=300, asan=False):
    # Le parent possède le répertoire : il le nettoie aussi si le cœur plante
    # ou dépasse le délai avant d'avoir rendu son verdict.
    with tempfile.TemporaryDirectory(prefix=f"neost-lr-{case.__name__}-") as tmp:
        work = Path(tmp)
        ctx = mp.get_context("spawn")
        if asan:
            ctx.set_executable(asan_python())
        p = ctx.Process(target=_worker, args=(case, module, work))
        p.start()
        try:
            p.join(timeout)
            if p.exitcode is None:
                return False, f"timeout after {timeout}s"
            if p.exitcode:
                return False, f"process exit {p.exitcode}"
            result = work / "result.json"
            if not result.is_file():
                return False, "process exited without a verdict"
            return json.loads(result.read_text(encoding="utf-8"))
        finally:
            if p.is_alive():
                p.kill()
            p.join()
            p.close()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--module", type=Path, default=default_module())
    ap.add_argument("--only", choices=sorted(CASES))
    ap.add_argument("--json", type=Path)
    ap.add_argument("--asan", action="store_true",
                    help="module bâti avec -fsanitize=address : injecter le runtime ASan dans chaque cas")
    args = ap.parse_args()
    if not args.module.exists():
        print(f"module not found: {args.module} (cmake -DNEOST_LIBRETRO_ONLY=ON)")
        return 2
    if args.asan:
        os.environ.update(asan_env())
        os.environ["LIBRETRO_BENCH_ASAN"] = "1"      # cf. case_env_ignored
    results, failed = {}, 0
    for name in ([args.only] if args.only else CASES):
        # Sous ASan, un cas va 3 à 5 fois moins vite : second_instance_media (deux instances,
        # 4 000 trames) dépassait les 300 s du délai ordinaire.
        ok, detail = run_case(CASES[name], args.module.resolve(), timeout=1200 if args.asan else 300, asan=args.asan)
        results[name] = {"ok": ok, "detail": detail}
        failed += not ok
        print(f"{'OK  ' if ok else 'FAIL'} {name:24s} {detail}")
    if args.json:
        args.json.write_text(json.dumps(results, indent=2))
    # Un cas sauté (ROM absente, autre système) compte comme passé : le dire, nommément.
    skipped = sorted(n for n, r in results.items() if r["ok"] and str(r["detail"]).startswith("skipped"))
    print(f"\n{len(results) - failed}/{len(results)} passed" + (f", {len(skipped)} skipped: {', '.join(skipped)}" if skipped else ""))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
