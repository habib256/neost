#!/usr/bin/env python3
"""Banc de performance d'un cœur libretro Atari ST/STE (docs/LIBRETRO.md, « Mesures »).

Ce que mesure le banc, par machine (ST 1 Mo, puis STE 1 Mo), sur plusieurs passes :

  · le coût d'une trame émulée (`retro_run`) : bureau au repos, chargement d'une
    disquette, programme actif ;
  · le temps jusqu'au bureau (trames et temps de cœur) ;
  · la taille d'un état (borne annoncée et contenu réel), le coût de
    `retro_serialize_size`, `retro_serialize` et `retro_unserialize` (dernier état
    sauvé, comme l'anticipation ; autre état, comme le retour arrière ou le netplay) ;
  · le coût d'une trame AFFICHÉE avec 1 et 2 trames d'anticipation (run-ahead à une
    instance de RetroArch : trame cachée, sauvegarde, N − 1 trames cachées, trame
    montrée, reprise) ;
  · la mémoire résidente du processus et la taille du module.

Contenus libres du dépôt seulement : EmuTOS (`roms/etos*.img`), `disks/diskA.st`
(régénérable par `tools/make_floppy.py`) et un programme : ChuChu Rocket (freeware) si
`hd/CHUCHU_L.gemdos/` est là, sinon le programme généré de `tools/run_libretro.py`
(`bars_program`), comme en CI. Le rapport nomme celui qui a tourné : les durées de l'un ne
se comparent pas à celles de l'autre. Il est recopié sur une disquette FAT12 non amorçable
comme le cas `fast_floppy`. Tout est recopié dans un dossier temporaire : rien du dépôt
n'est monté ni écrit.

Le module est un argument : le banc mesure n'importe quel cœur libretro qui accepte un
chemin de contenu. Les options et la disposition du dossier système de NeoST
(`system/neost/`) ne sont posées que pour NeoST ; un autre cœur reçoit EmuTOS en
`system/tos.img` et les options passées par `--option clé=valeur`.

Chaque passe tourne dans son propre processus (ctypes ne charge pas deux fois la même
bibliothèque) et rend, pour chaque grandeur, la MÉDIANE de ses itérations ; le tableau
donne la médiane des passes et leur étendue [min – max]. Les temps comptent le seul
appel au cœur (`perf_counter_ns` autour de l'appel ctypes) ; ils comprennent les
rappels du frontend, écrits en Python (une quinzaine par trame), que le banc garde
aussi légers que possible.

  python3 tools/libretro_bench.py [--module build-libretro/neost_libretro.dylib]
          [--passes 5] [--machines st,ste] [--json out.json] [--md out.md]
          [--baseline avant.json]

(c) 2026 VERHILLE Arnaud — projet NeoST.
"""

import argparse
import ctypes as C
import hashlib
import json
import multiprocessing as mp
import os
import platform
import shutil
import statistics
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CHUCHU = ROOT / "hd" / "CHUCHU_L.gemdos"   # freeware, hors dépôt (hd/ est ignoré par Git)
TOOLS = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS))

FREE_TOS = ["etos192us.img", "etos192fr.img", "etos256us.img", "etos256fr.img"]
# EmuTOS FR : 50 Hz, la cadence de la plupart des jeux ST. 192 Ko pour le ST, 256 Ko
# pour le STE (CLAUDE.md, « Disquettes & ROM »).
MACHINES = {
    "st": {"label": "ST 1 Mo", "tos": "etos192fr.img", "neost": {"neost_machine": "st"}},
    "ste": {"label": "STE 1 Mo", "tos": "etos256fr.img", "neost": {"neost_machine": "ste"}},
}
NEOST_COMMON = {"neost_ram": "1m", "neost_clock": "fixed"}


def default_module():
    for name in ("neost_libretro.dylib", "neost_libretro.so", "neost_libretro.dll"):
        for d in ("build-libretro", "build"):
            p = ROOT / d / name
            if p.exists():
                return p
    return ROOT / "build-libretro" / "neost_libretro.so"


# --- Le frontend allégé -------------------------------------------------------------------
def light_core_class():
    """Sous-classe de libretro_frontend.Core dont l'image et le son ne coûtent rien :
    l'image n'est pas recopiée (pointeur gardé, lu seulement quand le banc regarde),
    le son n'est que compté."""
    from libretro_frontend import Core

    class LightCore(Core):
        def __init__(self, *a, **kw):
            self.vid = None            # (pointeur, largeur, hauteur, pas) de la dernière image
            self.callbacks = 0
            super().__init__(*a, **kw)

        def _env(self, cmd, data):
            self.callbacks += 1
            return super()._env(cmd, data)

        def _video(self, data, width, height, pitch):
            self.callbacks += 1
            if data:
                self.vid = (data, width, height, pitch)

        def _audio(self, data, frames):
            self.callbacks += 1
            self.audio_frames += frames
            return frames

        def _input(self, port, device, index, ident):
            self.callbacks += 1
            return 0

        def pixels(self, step, *, without_footer=False):
            """Un pixel sur `step` de la dernière image (XRGB, 24 bits utiles)."""
            if not self.vid:
                return []
            ptr, w, h, pitch = self.vid
            if without_footer:
                h -= h // 8
            raw = C.string_at(ptr, pitch * (h - 1) + w * 4)
            words = memoryview(raw).cast("I")
            per_row = pitch // 4
            out = []
            for y in range(0, h, 3):
                out.extend(v & 0xFFFFFF for v in words[y * per_row:y * per_row + w:step])
            return out

        def frame_digest(self, *, without_footer=False):
            if not self.vid:
                return None
            ptr, w, h, pitch = self.vid
            if without_footer:
                h -= h // 8
            return hashlib.blake2b(C.string_at(ptr, pitch * (h - 1) + w * 4), digest_size=8).digest() + \
                bytes([w & 255, w >> 8, h & 255, h >> 8])

    return LightCore


def sandbox(work, machine, is_neost):
    """Dossiers système, sauvegardes et médias, tous dans `work`."""
    from run_libretro import free_program, write_floppy
    system = work / "system"
    (system / "neost" / "drivesound").mkdir(parents=True)
    for t in FREE_TOS:
        shutil.copy(ROOT / "roms" / t, system / "neost" / t)
    # Bruits du lecteur à l'endroit où le module les cherche (system/neost/drivesound).
    for wav in (ROOT / "roms" / "drivesound" / "epson_smd480l").glob("*.wav"):
        shutil.copy(wav, system / "neost" / "drivesound" / wav.name)
    # Autres cœurs (hatari, hatariB) : un TOS en system/tos.img.
    shutil.copy(ROOT / "roms" / MACHINES[machine]["tos"], system / "tos.img")
    saves = work / "saves"
    saves.mkdir()
    media = work / "media"
    media.mkdir()
    shutil.copy(ROOT / "disks" / "diskA.st", media / "diskA.st")
    program = media / "program"
    if CHUCHU.exists():
        shutil.copytree(CHUCHU, program)
    else:
        free_program(media)
        (media / "BARS_L").rename(program)
    write_floppy(media / "program.st", {p.name: p.read_bytes() for p in sorted(program.iterdir())})
    return system, saves, media


# --- Mesures ------------------------------------------------------------------------------
def timed(fn, *args):
    t0 = time.perf_counter_ns()
    r = fn(*args)
    return (time.perf_counter_ns() - t0) / 1e6, r


class Bench:
    def __init__(self, core, out):
        self.c = core
        self.out = out
        self.size = 0
        self.buf = None

    def put(self, key, samples):
        """Une grandeur de la passe : médiane, moyenne et nombre d'itérations."""
        if not samples:
            return
        self.out[key] = {"median": statistics.median(samples), "mean": statistics.fmean(samples),
                         "n": len(samples)}

    def run(self, av=3):
        self.c.av_enable = av
        ms, _ = timed(self.c.lib.retro_run)
        return ms

    def frames(self, n, av=3):
        return [self.run(av) for _ in range(n)]

    def ensure_buffer(self):
        size = self.c.lib.retro_serialize_size()
        if size > self.size:
            self.size = size
            self.buf = C.create_string_buffer(size)
        return self.size

    def serialize(self):
        """Dans le tampon gardé, comme RetroArch : la borne n'est relue qu'en cas de refus
        (RETRO_SERIALIZATION_QUIRK_CORE_VARIABLE_SIZE)."""
        if self.buf is None:
            self.ensure_buffer()
        ms, ok = timed(self.c.lib.retro_serialize, self.buf, self.size)
        if not ok:
            self.ensure_buffer()
            ms, ok = timed(self.c.lib.retro_serialize, self.buf, self.size)
        return ms, bool(ok)

    def unserialize(self, blob):
        ms, ok = timed(self.c.lib.retro_unserialize, blob, self.size)
        return ms, bool(ok)

    def led(self):
        return self.c.led.get(0)

    def wait_desktop(self, limit=3000, stable=200):
        """Trames jusqu'au bureau : une image d'au moins trois couleurs (ni l'écran uni du
        démarrage, ni le sablier), inchangée pendant `stable` trames — l'écran d'accueil
        d'EmuTOS reste ~150 trames. Rend (trames, temps de cœur en ms) au début de la
        plage stable, ou (None, temps) faute de bureau. Ignore le bas de l'image :
        une barre d'état colorée sur un fond de démarrage uni imite sinon le bureau."""
        times, last, since, ok = [], None, 0, False
        for n in range(1, limit + 1):
            times.append(self.run())
            if n % 5:
                continue
            d = self.c.frame_digest(without_footer=True)
            if d == last and ok:
                since += 5
                if since >= stable:
                    k = n - since
                    return k, sum(times[:k])
            else:
                px = self.c.pixels(29, without_footer=True)
                ok = len(set(px)) >= 3
                since, last = 0, d
        return None, sum(times)

    def wait_title(self, limit=6000):
        """Trames de l'hôte jusqu'au premier écran coloré du programme (plus de huit
        couleurs, comme le cas fast_floppy de run_libretro.py). Rend aussi les temps des
        trames de chargement : témoin du lecteur allumé, passé le démarrage du TOS."""
        times, loading = [], []
        for n in range(1, limit + 1):
            ms = self.run()
            times.append(ms)
            if n > 300 and self.led():
                loading.append(ms)
            if n % 10 == 0 and len(set(self.c.pixels(13, without_footer=True))) > 8:
                return n, times, loading
        return None, times, loading

    def wait_drive_quiet(self, quiet=150, limit=3000):
        """Après le titre, le jeu relit la disquette par moments : attendre que le témoin
        du lecteur reste éteint `quiet` trames (600 trames sans témoin du tout)."""
        if not self.c.led:
            self.frames(600)
            return
        off = 0
        for _ in range(limit):
            self.run()
            off = 0 if self.led() else off + 1
            if off >= quiet:
                return

    def states(self, prefix, iters):
        """Taille, serialize_size, serialize, unserialize (dernier état / autre état)."""
        c = self.c
        sizes = [timed(c.lib.retro_serialize_size)[0] for _ in range(iters // 4 or 1)]
        self.put(prefix + "serialize_size_ms", sizes)
        self.ensure_buffer()
        self.out[prefix + "state_bound_bytes"] = self.size
        ms, ok = self.serialize()
        if not ok:
            self.out[prefix + "serialize_failed"] = True
            return
        raw = self.buf.raw
        if raw[:4] == b"NSTM":                    # conteneur NeoST : longueur réelle à +10
            self.out[prefix + "state_bytes"] = int.from_bytes(raw[10:14], "little")
        other = C.create_string_buffer(raw, self.size)   # « autre état » : celui-ci, avant
        self.frames(30)
        ser, unser, unser_other = [], [], []
        for _ in range(iters):
            self.run()
            ms, ok = self.serialize()
            if not ok:
                continue
            ser.append(ms)
            ms, ok = self.unserialize(self.buf)
            if ok:
                unser.append(ms)
        # Autre état : un blob plus ancien que le dernier sauvé (retour arrière, netplay).
        self.serialize()
        for _ in range(iters):
            ms, ok = self.unserialize(other)
            if ok:
                unser_other.append(ms)
        self.put(prefix + "serialize_ms", ser)
        self.put(prefix + "unserialize_last_ms", unser)
        self.put(prefix + "unserialize_other_ms", unser_other)
        if len(unser_other) < iters:
            self.out[prefix + "unserialize_other_refused"] = iters - len(unser_other)

    def runahead(self, prefix, n, displayed):
        """Run-ahead à une instance (RetroArch runahead.c) : trame 0 cachée puis sauvée,
        trames 1..n−1 cachées, trame n montrée, reprise de l'état sauvé. Rend le coût
        d'une trame affichée."""
        per = []
        for _ in range(displayed):
            t0 = time.perf_counter_ns()
            self.c.av_enable = 0
            self.c.lib.retro_run()
            self.c.lib.retro_serialize(self.buf, self.size)
            for _ in range(n - 1):
                self.c.lib.retro_run()
            self.c.av_enable = 3
            self.c.lib.retro_run()
            self.c.lib.retro_unserialize(self.buf, self.size)
            per.append((time.perf_counter_ns() - t0) / 1e6)
        self.put(prefix + f"runahead{n}_ms", per)


def load_1min():
    """Charge moyenne de l'hôte sur 1 min, ou None : os.getloadavg n'existe pas sous Windows."""
    try:
        return os.getloadavg()[0]
    except (AttributeError, OSError):
        return None


def windows_memory():
    """(mémoire résidente, pic) du processus sous Windows, en octets, ou (None, None)."""
    class Counters(C.Structure):  # PROCESS_MEMORY_COUNTERS (psapi.h)
        _fields_ = [("cb", C.c_uint32), ("PageFaultCount", C.c_uint32)] + [
            (n, C.c_size_t) for n in (
                "PeakWorkingSetSize", "WorkingSetSize", "QuotaPeakPagedPoolUsage", "QuotaPagedPoolUsage",
                "QuotaPeakNonPagedPoolUsage", "QuotaNonPagedPoolUsage", "PagefileUsage", "PeakPagefileUsage")]
    k32 = C.WinDLL("kernel32")
    k32.GetCurrentProcess.restype = C.c_void_p
    query = k32.K32GetProcessMemoryInfo
    query.argtypes = [C.c_void_p, C.POINTER(Counters), C.c_uint32]
    c = Counters(cb=C.sizeof(Counters))
    if not query(k32.GetCurrentProcess(), C.byref(c), c.cb):
        return None, None
    return c.WorkingSetSize, c.PeakWorkingSetSize


def rss_now():
    """Mémoire résidente courante du processus, en octets (ps : portable macOS/Linux)."""
    if sys.platform == "win32":
        return windows_memory()[0]
    try:
        out = subprocess.run(["ps", "-o", "rss=", "-p", str(os.getpid())], capture_output=True, text=True)
        return int(out.stdout.strip()) * 1024
    except Exception:
        return None


def rss_peak():
    if sys.platform == "win32":
        return windows_memory()[1]
    import resource  # absent sous Windows
    v = resource.getrusage(resource.RUSAGE_SELF).ru_maxrss
    return v if sys.platform == "darwin" else v * 1024


def worker(module, machine, work, params, result_path):
    out = {}
    try:
        out["rss_before_module"] = rss_now()
        LightCore = light_core_class()
        probe = C.CDLL(str(module))
        from libretro_frontend import SystemInfo
        info = SystemInfo()
        probe.retro_get_system_info(C.byref(info))
        name = info.name.decode()
        is_neost = name == "NeoST"
        out["core"] = f"{name} {info.version.decode()}"
        system, saves, media = sandbox(work, machine, is_neost)
        opts = dict(params["options"])
        if is_neost:
            opts.update(NEOST_COMMON)
            opts.update(MACHINES[machine]["neost"])
            opts["neost_tos"] = MACHINES[machine]["tos"]
        c = LightCore(module, system, saves, opts)
        b = Bench(c, out)
        it = params["iters"]
        fr = params["frames"]

        # 1. Démarrage sans contenu, jusqu'au bureau, puis le bureau au repos.
        assert c.load(None), "load without content failed"
        out["fps"] = c.av[3]
        k, ms = b.wait_desktop()
        out["desktop_frames"] = k
        out["desktop_core_ms"] = ms
        cb0 = c.callbacks
        b.put("idle_frame_ms", b.frames(fr))
        out["callbacks_per_frame"] = (c.callbacks - cb0) / fr
        b.states("idle_", it)
        b.runahead("idle_", 1, fr)
        b.runahead("idle_", 2, fr)
        out["rss_after_desktop"] = rss_now()
        c.lib.retro_unload_game()

        # 2. Le bureau avec une disquette dans le lecteur (disks/diskA.st).
        assert c.load(media / "diskA.st"), "load diskA.st failed"
        k, ms = b.wait_desktop()
        out["desktop_disk_frames"] = k
        out["desktop_disk_core_ms"] = ms
        c.lib.retro_unload_game()

        # 3. Chargement d'un programme depuis la disquette (autorun), chargement accéléré,
        #    puis les états avec une disquette de 720 Ko montée, lecteur au repos.
        assert c.load(media / "program.st"), "load program.st failed"
        k, times, loading = b.wait_title()
        out["title_host_frames"] = k
        if k is not None:
            out["title_core_ms"] = sum(times)
        b.put("loading_fast_frame_ms", loading)
        b.wait_drive_quiet()
        b.states("disk_", it)
        c.lib.retro_unload_game()

        # 4. Programme actif : le même programme lancé depuis C: (GEMDOS), à son
        #    écran titre. Pas de disquette : en démonstration, le jeu relit la sienne
        #    par moments, et chaque retro_run ferait alors jusqu'à huit trames.
        if is_neost:
            assert c.load(next((media / "program").glob("*.TOS"))), "load program failed"
            k, _, _ = b.wait_title()
            out["program_title_frames"] = k
            if k is not None:
                b.frames(100)
                b.put("program_frame_ms", b.frames(fr))
                b.states("program_", it)
                b.runahead("program_", 1, fr)
                b.runahead("program_", 2, fr)
                out["rss_after_program"] = rss_now()
            c.lib.retro_unload_game()

        # 5. Le chargement à vitesse exacte : une trame émulée par retro_run, FDC actif.
        if is_neost:
            c.set_option("neost_fast_floppy", "disabled")
            c.options_changed = False
            assert c.load(media / "program.st")
            k, times, loading = b.wait_title(limit=8000)
            out["title_exact_frames"] = k
            if k is not None:
                out["title_exact_core_ms"] = sum(times)
            b.put("loading_exact_frame_ms", loading)
            c.lib.retro_unload_game()
        out["rss_peak"] = rss_peak()
        c.lib.retro_deinit()
    except AssertionError as e:
        out["error"] = f"assertion: {e}"
    except Exception as e:   # noqa: BLE001 — le parent rapporte l'erreur
        import traceback
        out["error"] = traceback.format_exc(limit=4)
    Path(result_path).write_text(json.dumps(out))


def run_pass(module, machine, params):
    with tempfile.TemporaryDirectory(prefix=f"neost-bench-{machine}-") as tmp:
        work = Path(tmp)
        result = work / "result.json"
        (work / "w").mkdir()
        p = mp.get_context("spawn").Process(target=worker, args=(module, machine, work / "w", params, result))
        p.start()
        p.join(params["timeout"])
        if p.is_alive():
            p.kill()
            p.join()
            return {"error": f"timeout after {params['timeout']} s"}
        if not result.is_file():
            return {"error": f"process exit {p.exitcode} without a result"}
        return json.loads(result.read_text())


# --- Rapport ------------------------------------------------------------------------------
ROWS = [
    # (clé, libellé, unité, type)  type : t = temps {median,...}, v = valeur, m = octets → Mo
    ("desktop_frames", "Trames jusqu'au bureau, lecteur vide", "trames", "v"),
    ("desktop_core_ms", "Temps de cœur jusqu'au bureau, lecteur vide", "ms", "v"),
    ("desktop_disk_frames", "Trames jusqu'au bureau, disks/diskA.st", "trames", "v"),
    ("desktop_disk_core_ms", "Temps de cœur jusqu'au bureau, diskA.st", "ms", "v"),
    ("idle_frame_ms", "Trame émulée, bureau au repos", "ms", "t"),
    ("program_frame_ms", "Trame émulée après le lancement du programme (NeoST, C:)", "ms", "t"),
    ("loading_exact_frame_ms", "Trame émulée, chargement disquette (vitesse exacte)", "ms", "t"),
    ("loading_fast_frame_ms", "retro_run, chargement disquette accéléré (≤ 8 trames)", "ms", "t"),
    ("title_host_frames", "Trames de l'hôte jusqu'au titre (program.st, accéléré)", "trames", "v"),
    ("title_core_ms", "Temps de cœur jusqu'au titre (accéléré)", "ms", "v"),
    ("title_exact_frames", "Trames jusqu'au titre (vitesse exacte)", "trames", "v"),
    ("title_exact_core_ms", "Temps de cœur jusqu'au titre (vitesse exacte)", "ms", "v"),
    ("idle_state_bytes", "État, contenu réel (bureau, lecteur vide)", "octets", "v"),
    ("idle_state_bound_bytes", "État, borne annoncée (bureau)", "octets", "v"),
    ("disk_state_bytes", "État, contenu réel (disquette 720 Ko montée)", "octets", "v"),
    ("disk_state_bound_bytes", "État, borne annoncée (disquette)", "octets", "v"),
    ("program_state_bytes", "État, contenu réel (programme sur C:)", "octets", "v"),
    ("idle_serialize_size_ms", "retro_serialize_size (bureau)", "ms", "t"),
    ("idle_serialize_ms", "retro_serialize (bureau)", "ms", "t"),
    ("idle_unserialize_last_ms", "retro_unserialize, dernier état (bureau)", "ms", "t"),
    ("idle_unserialize_other_ms", "retro_unserialize, autre état (bureau)", "ms", "t"),
    ("disk_serialize_size_ms", "retro_serialize_size (disquette)", "ms", "t"),
    ("disk_serialize_ms", "retro_serialize (disquette)", "ms", "t"),
    ("disk_unserialize_last_ms", "retro_unserialize, dernier état (disquette)", "ms", "t"),
    ("disk_unserialize_other_ms", "retro_unserialize, autre état (disquette)", "ms", "t"),
    ("program_serialize_ms", "retro_serialize (programme)", "ms", "t"),
    ("program_unserialize_last_ms", "retro_unserialize, dernier état (programme)", "ms", "t"),
    ("idle_runahead1_ms", "Trame affichée, anticipation 1 (bureau)", "ms", "t"),
    ("idle_runahead2_ms", "Trame affichée, anticipation 2 (bureau)", "ms", "t"),
    ("program_runahead1_ms", "Trame affichée, anticipation 1 (programme)", "ms", "t"),
    ("program_runahead2_ms", "Trame affichée, anticipation 2 (programme)", "ms", "t"),
    ("callbacks_per_frame", "Rappels du frontend par trame (bureau)", "", "v"),
    ("rss_after_desktop", "Mémoire résidente, bureau (processus Python compris)", "Mo", "m"),
    ("rss_after_program", "Mémoire résidente, programme actif", "Mo", "m"),
    ("rss_peak", "Mémoire résidente, pic du processus", "Mo", "m"),
    ("rss_module", "Mémoire résidente due au module (bureau − avant chargement)", "Mo", "m"),
]


def scalar(entry, key):
    """Valeur d'une passe : médiane des itérations pour un temps, valeur sinon."""
    v = entry.get(key)
    if isinstance(v, dict):
        return v["median"]
    return v


def aggregate(passes, key):
    vals = [scalar(p, key) for p in passes if scalar(p, key) is not None]
    if not vals:
        return None
    return {"median": statistics.median(vals), "min": min(vals), "max": max(vals), "passes": len(vals)}


def fmt(agg, unit, kind):
    if agg is None:
        return "—"
    scale = 1 / 2**20 if kind == "m" else 1
    med, lo, hi = agg["median"] * scale, agg["min"] * scale, agg["max"] * scale
    if unit == "octets":
        return f"{med:,.0f}".replace(",", " ") + ("" if lo == hi else f" [{lo:,.0f} – {hi:,.0f}]".replace(",", " "))
    if unit == "trames" or unit == "":
        d = 0 if unit == "trames" else 1
        s = f"{med:.{d}f}"
        return s if lo == hi else f"{s} [{lo:.{d}f} – {hi:.{d}f}]"
    d = 3 if med < 10 else (1 if med < 1000 else 0)
    return f"{med:.{d}f} [{lo:.{d}f} – {hi:.{d}f}]"


def module_sizes(module):
    sizes = {"module_bytes": module.stat().st_size}
    strip = shutil.which("strip")
    if strip:
        with tempfile.TemporaryDirectory() as tmp:
            copy = Path(tmp) / module.name
            shutil.copy(module, copy)
            args = [strip, "-x", str(copy)] if sys.platform == "darwin" else [strip, "--strip-unneeded", str(copy)]
            if subprocess.run(args, capture_output=True).returncode == 0:
                sizes["module_stripped_bytes"] = copy.stat().st_size
    return sizes


def markdown(report, baseline=None):
    machines = report["machines"]
    before, after = report["load_before"], report["load_after"]
    load = ("Charge de l'hôte non mesurée (Windows)." if before is None or after is None else
            f"Charge de l'hôte (moyenne sur 1 min) : {before:.1f} au début, {after:.1f} à la fin.")
    lines = [f"Banc `tools/libretro_bench.py` — {report['date']}, {report['host']}, "
             f"{report['passes']} passes, module `{report['module']}` ({report['core']}).",
             f"{load} Médiane des passes [min – max] ; chaque passe "
             "donne la médiane de ses itérations. Programme : "
             f"{report.get('program', 'ChuChu Rocket')}.", ""]
    head = "| Grandeur | Unité | " + " | ".join(MACHINES[m]["label"] for m in machines)
    sep = "|---|---|" + "---|" * len(machines)
    if baseline:
        head = "| Grandeur | Unité | " + " | ".join(f"{MACHINES[m]['label']} avant | {MACHINES[m]['label']} après"
                                                    for m in machines)
        sep = "|---|---|" + "---|---|" * len(machines)
    lines += [head + " |", sep]
    for key, label, unit, kind in ROWS:
        cells = []
        for m in machines:
            now = report["aggregate"][m].get(key)
            if baseline:
                before = baseline["aggregate"].get(m, {}).get(key)
                cells.append(fmt(before, unit, kind))
            cells.append(fmt(now, unit, kind))
        if all(c == "—" for c in cells):
            continue
        lines.append(f"| {label} | {'Mo' if kind == 'm' else unit} | " + " | ".join(cells) + " |")
    def octets(n):
        return f"{n:,}".replace(",", " ")

    def sizes(sz):
        s = f"{octets(sz['module_bytes'])} octets"
        if "module_stripped_bytes" in sz:
            s += f", {octets(sz['module_stripped_bytes'])} dépouillé (`strip`)"
        return s
    lines.append("")
    lines.append(f"Module : {sizes(report['module_sizes'])}.")
    if baseline:
        lines.append(f"Avant : {sizes(baseline['module_sizes'])}.")
    for m in machines:
        errs = [p["error"] for p in report["raw"][m] if "error" in p]
        if errs:
            lines.append(f"\n⚠ {MACHINES[m]['label']} : {len(errs)} passe(s) en erreur : {errs[0]}")
    return "\n".join(lines) + "\n"


def host_label():
    cpu = platform.processor() or platform.machine()
    if sys.platform == "darwin":
        r = subprocess.run(["sysctl", "-n", "machdep.cpu.brand_string"], capture_output=True, text=True)
        cpu = r.stdout.strip() or cpu
    return f"{platform.system()} {platform.machine()}, {cpu}, {os.cpu_count()} cœurs"


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--module", type=Path, default=default_module())
    ap.add_argument("--passes", type=int, default=5)
    ap.add_argument("--machines", default="st,ste")
    ap.add_argument("--frames", type=int, default=300, help="trames mesurées par régime")
    ap.add_argument("--iters", type=int, default=100, help="sauvegardes/reprises par passe")
    ap.add_argument("--option", action="append", default=[], help="clé=valeur passée au cœur")
    ap.add_argument("--timeout", type=int, default=900)
    ap.add_argument("--json", type=Path)
    ap.add_argument("--md", type=Path)
    ap.add_argument("--baseline", type=Path, help="JSON d'un banc précédent : colonnes avant/après")
    args = ap.parse_args()
    module = args.module.resolve()
    if not module.exists():
        print(f"module not found: {module} (cmake -DNEOST_LIBRETRO_ONLY=ON)")
        return 2
    machines = [m for m in args.machines.split(",") if m]
    for m in machines:
        if m not in MACHINES:
            print(f"unknown machine {m} (st, ste)")
            return 2
    params = {"iters": args.iters, "frames": args.frames, "timeout": args.timeout,
              "options": dict(o.split("=", 1) for o in args.option)}
    report = {"date": time.strftime("%Y-%m-%d"), "host": host_label(), "passes": args.passes,
              "module": str(module), "module_sizes": module_sizes(module),
              "program": "ChuChu Rocket" if CHUCHU.exists() else "bars_program (run_libretro.py)",
              "load_before": load_1min(), "machines": machines, "raw": {}, "aggregate": {}}
    for m in machines:
        report["raw"][m] = []
        for i in range(args.passes):
            r = run_pass(module, m, params)
            if r.get("rss_after_desktop") and r.get("rss_before_module"):
                r["rss_module"] = r["rss_after_desktop"] - r["rss_before_module"]
            report["raw"][m].append(r)
            report["core"] = r.get("core", report.get("core", "?"))
            frame = scalar(r, "idle_frame_ms")
            print(f"[{m} pass {i + 1}/{args.passes}] "
                  + (r["error"].splitlines()[-1] if "error" in r else
                     f"idle frame {frame:.3f} ms, serialize {scalar(r, 'idle_serialize_ms'):.3f} ms, "
                     f"unserialize {scalar(r, 'idle_unserialize_last_ms'):.3f} ms"), flush=True)
        good = [p for p in report["raw"][m] if "error" not in p]
        report["aggregate"][m] = {key: aggregate(good, key) for key, *_ in ROWS}
    report["load_after"] = load_1min()
    baseline = json.loads(args.baseline.read_text()) if args.baseline else None
    md = markdown(report, baseline)
    print()
    print(md)
    if args.json:
        args.json.write_text(json.dumps(report, indent=1))
    if args.md:
        args.md.write_text(md)
    return 1 if any("error" in p for m in machines for p in report["raw"][m]) else 0


if __name__ == "__main__":
    sys.exit(main())
