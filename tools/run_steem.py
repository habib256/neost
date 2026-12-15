#!/usr/bin/env python3
"""Second témoin vidéo, Steem SSE 4.2.1 R2. Mires libres communes, un cœur par processus.

Deux mires : les barres de couleur (palette, verdict bloquant) et la mire de timing
(tools/steem_timing.py : dates du Timer B et de la HBL lues dans l'image). Un écart de
timing est rapporté, pas bloquant : Steem est de grade D comme NeoST, l'écart devient un
point à instruire (docs/STEEM_DIVERGENCES.md). `--hatari` compare localement la mire de
timing à Hatari (extern/hatari), troisième témoin."""
import argparse
import faulthandler
from itertools import groupby
import os
import sys
import threading
import time
from pathlib import Path
import shutil
import subprocess
import tempfile

from PIL import Image
from libretro_frontend import Core
from make_usatan_test import build_floppy
from run_libretro import bars_program, write_prg
import steem_timing

ROOT = Path(__file__).resolve().parents[1]


def probe(work, mire="bars"):
    program = work / f"{mire.upper()}.PRG"
    if mire == "bars":
        write_prg(program, bars_program(1024))
    else:
        steem_timing.write_prg(program, steem_timing.timing_program())
    disk = work / f"{mire}.st"
    disk.write_bytes(build_floppy(program.read_bytes(), mire.upper()))
    return disk


def rom_for(machine):
    return ROOT / "roms" / ("etos192uk.img" if machine == "st" else "etos256uk.img")


def neost(machine, work, output, mire="bars"):
    subprocess.run([ROOT / "build/neost-headless", rom_for(machine), "--machine", machine, "--mem", "1m",
                    "--disk", probe(work, mire), "--frames", "1200", "--screenshot", output],
                   cwd=work, timeout=120, check=True)


HATARI = ROOT / "extern/hatari/build/src/hatari"


def hatari(machine, work, output, mire="timing"):
    """Capture d'Hatari à la VBL 1200 (débogueur, comme tools/compare_titles.py)."""
    disk = probe(work, mire)
    shot = work / f"hatari-{machine}.ini"
    shot.write_text(f"screenshot {output}\n")
    start = work / "start.ini"
    start.write_text(f"b VBL = 1200 :once :trace :file {shot}\n")
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
    subprocess.run([HATARI, "--machine", machine, "--tos", rom_for(machine), "--monitor", "rgb",
                    "--memsize", "1024", "--cpu-exact", "on", "--compatible", "on", "--patch-tos", "off",
                    "--fast-boot", "off", "--fastfdc", "off", "--disk-a", disk, "--sound", "off",
                    "--fast-forward", "on", "--confirm-quit", "off", "--statusbar", "off",
                    "--drive-led", "off", "--frameskips", "0", "--alert-level", "fatal",
                    "--borders", "on", "--run-vbls", "1205", "--parse", start],
                   cwd=work, env=env, timeout=300, check=True, capture_output=True)
    if not Path(output).exists():
        raise RuntimeError("Hatari produced no screenshot")


def windows_report():
    """Fenêtres du processus (titre, classe et textes des contrôles) : une boîte de dialogue
    modale ouverte par le cœur bloque l'appel natif sans rien écrire sur la sortie."""
    if sys.platform != "win32":
        return
    import ctypes as C
    from ctypes import wintypes as W
    user32 = C.windll.user32
    pid = os.getpid()
    PROC = C.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)

    def text(hwnd):
        buf = C.create_unicode_buffer(512)
        user32.GetWindowTextW(hwnd, buf, 512)
        cls = C.create_unicode_buffer(128)
        user32.GetClassNameW(hwnd, cls, 128)
        return cls.value, buf.value

    def child(hwnd, _):
        print("    child", text(hwnd), flush=True)
        return True

    def top(hwnd, _):
        owner = W.DWORD()
        user32.GetWindowThreadProcessId(hwnd, C.byref(owner))
        if owner.value == pid:
            print("  window", text(hwnd), "visible" if user32.IsWindowVisible(hwnd) else "hidden", flush=True)
            user32.EnumChildWindows(hwnd, PROC(child), 0)
        return True
    print("Windows of this process:", flush=True)
    user32.EnumWindows(PROC(top), 0)


def dismiss_dialogs(stop):
    """Ferme (OK) les boîtes de dialogue du processus et les inscrit au journal. Sur les
    machines Windows de GitHub, sans périphérique audio, retro_init de Steem ouvre
    « Steem Engine DirectSound Error / SOUND: CoCreateInstance error » et attend un clic
    (relevé le 2026-12-15, run 49524982465). Steem poursuit sans son : la comparaison n'en
    a pas besoin."""
    if sys.platform != "win32":
        return None
    import ctypes as C
    from ctypes import wintypes as W
    user32 = C.windll.user32
    pid = os.getpid()
    PROC = C.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
    WM_COMMAND, WM_CLOSE, BM_CLICK, IDOK = 0x0111, 0x0010, 0x00F5, 1
    seen = {}

    def text(hwnd, size=512):
        buf = C.create_unicode_buffer(size)
        user32.GetWindowTextW(hwnd, buf, size)
        return buf.value

    def scan():
        found = []

        def top(hwnd, _):
            owner = W.DWORD()
            user32.GetWindowThreadProcessId(hwnd, C.byref(owner))
            cls = C.create_unicode_buffer(64)
            user32.GetClassNameW(hwnd, cls, 64)
            if owner.value == pid and cls.value == "#32770" and user32.IsWindowVisible(hwnd):
                found.append(hwnd)
            return True
        user32.EnumWindows(PROC(top), 0)
        for hwnd in found:
            lines, buttons = [], []

            def child(h, _):
                lines.append(text(h))
                cls = C.create_unicode_buffer(32)
                user32.GetClassNameW(h, cls, 32)
                if cls.value == "Button":
                    buttons.append(h)
                return True
            user32.EnumChildWindows(hwnd, PROC(child), 0)
            key = (hwnd, text(hwnd))
            tries = seen.get(key, 0)
            if not tries:
                body = " / ".join(x.replace("\n", " ") for x in lines if x and x != "OK")
                print(f"Steem dialog dismissed: {text(hwnd)!r}: {body}", flush=True)
            seen[key] = tries + 1
            # Une MessageBox MB_OK ne donne pas forcément l'identifiant IDOK à son bouton :
            # cliquer le bouton, puis lui envoyer sa commande, puis fermer la fenêtre.
            for button in buttons:
                user32.PostMessageW(button, BM_CLICK, 0, 0)
                user32.PostMessageW(hwnd, WM_COMMAND, user32.GetDlgCtrlID(button), button)
            if tries >= 2:
                user32.PostMessageW(hwnd, WM_CLOSE, 0, 0)
                user32.PostMessageW(hwnd, WM_COMMAND, IDOK, 0)

    def loop():
        while not stop.is_set():
            scan()
            stop.wait(0.5)
    thread = threading.Thread(target=loop, daemon=True)
    thread.start()
    return thread


def watchdog(seconds, step):
    """Au-delà de `seconds`, dire où le processus est bloqué puis quitter en échec.
    ctypes relâche le GIL pendant l'appel natif : ce fil s'exécute quand même."""
    def fire():
        print(f"Steem: no progress after {seconds} s, last step: {step[0]}", flush=True)
        try:
            windows_report()
        finally:
            faulthandler.dump_traceback(all_threads=True)
            sys.stdout.flush()
            os._exit(3)
    timer = threading.Timer(seconds, fire)
    timer.daemon = True
    timer.start()
    return timer


def steem(machine, work, output, folder, mire="bars"):
    step = ["start"]
    t0 = time.monotonic()

    def at(name):
        step[0] = name
        print(f"Steem [{time.monotonic() - t0:6.1f} s] {name}", flush=True)
    dog = watchdog(int(os.environ.get("NEOST_STEEM_WATCHDOG", "240")), step)
    stop_dialogs = threading.Event()
    dismiss_dialogs(stop_dialogs)
    print("Steem folder:", sorted(str(p.relative_to(folder)) for p in folder.rglob("*")), flush=True)
    system = work / "system"
    shutil.copytree(folder / "system", system)
    saves = work / "saves"
    saves.mkdir()
    module = folder / "cores/Steem64_libretro.dll"
    options = dict(sse_screen_type="Colour", sse_screen_frequency="50", sse_st_ram="1MB",
                   sse_st_type="STF" if machine == "st" else "STE", sse_st_os="Emu",
                   sse_osd="Off", sse_drivesound="Off")
    if sys.platform == "win32":
        # RetroArch initialise COM avant de charger un cœur ; Steem le suppose et crée son
        # objet DirectSound par CoCreateInstance, qui échouait ici (« SOUND: CoCreateInstance
        # error », puis lecture d'un pointeur nul). Appartement monothread, comme une fenêtre.
        import ctypes as C
        hr = C.windll.ole32.CoInitializeEx(None, 0x2)
        print(f"Steem: CoInitializeEx -> {hr & 0xFFFFFFFF:#010x}", flush=True)
    at(f"loading {module.name} (retro_init)")
    core = Core(module, system, saves, options)
    at("retro_get_system_info")
    info = core.info()
    print(info.name, info.version, options, flush=True)
    at(f"retro_load_game {mire}")
    if b"steem" not in info.name.lower() or not core.load(probe(work, mire)):
        raise RuntimeError("Steem did not load the test disk")
    try:
        for done in range(0, 1200, 100):
            at(f"retro_run frames {done}-{done + 99}")
            core.run(100)
        if not core.frame:
            raise RuntimeError("No video from Steem")
        at(f"frame {core.frame[0]}x{core.frame[1]}")
        core.write_ppm(output)
        if mire == "timing":
            # Interruptions servies, lues dans la RAM du cœur : disent pourquoi une image
            # resterait sans bascule (Timer B ou HBL jamais servis).
            if core.lib.retro_get_memory_data(2) and core.lib.retro_get_memory_size(2):
                print("Steem timing counters:", steem_timing.counters(core.ram()), flush=True)
            else:
                print("Steem timing counters: system RAM not exposed by the core", flush=True)
    finally:
        at("retro_deinit")
        core.close()
        dog.cancel()
        stop_dialogs.set()
        for line in core.messages[-10:]:
            print("Steem message:", line, flush=True)


def signature(path):
    # La mire répète 16 barres de 16 pixels. Le recadrage et le doublement
    # de pixels de l'hôte ne doivent pas changer le verdict sur la palette.
    with Image.open(path) as source:
        im = source.convert("RGB")
    rows = []
    # 320 px par ligne, motif de 256 px : seule une ligne sur quatre
    # commence sur le noir. Chaque zone doit contenir au moins une période.
    for y in range(im.height // 3, 2 * im.height // 3):
        pixels = [im.getpixel((x, y)) for x in range(im.width)]
        runs = [(rgb, len(list(group))) for rgb, group in groupby(pixels)]
        # Les 15 barres non noires doivent se suivre à pas constant.
        for start in range(1, len(runs)-14):
            band = runs[start:start+15]
            step = band[0][1]
            if step not in (16, 32, 48, 64) or any(n != step for _, n in band):
                continue
            if runs[start-1][0] != (0, 0, 0) or runs[start-1][1] < step:
                continue
            if len({c for c, _ in band} | {(0, 0, 0)}) != 16:
                continue
            rows.append(tuple(c for c, _ in band))
            break
    if len(rows) < im.height // 24:
        raise ValueError(f"{path}: missing bars")
    if len(set(rows)) != 1:
        raise ValueError(f"{path}: inconsistent scanlines")
    # Aligner les niveaux de blanc (238 ou 255 suivant la conversion).
    white = max(max(rgb) for rgb in rows[0])
    if white < 220:
        raise ValueError(f"{path}: insufficient contrast")
    return tuple(tuple(round(v * 255 / white) for v in rgb) for rgb in rows[0])


def compare(left, right):
    a, b = signature(left), signature(right)
    # Tolérance du comparateur sur les composantes normalisées sur 255.
    delta = max(abs(x-y) for p, q in zip(a, b) for x, y in zip(p, q))
    print(f"{left.name} vs {right.name}: max RGB delta = {delta}")
    if delta > 8:
        raise ValueError(f"Different palettes: {a} versus {b}")


def report_timing(machine, witness, left, right):
    """Écarts de la mire de timing : affichés, ajoutés au résumé du job GitHub."""
    gaps = steem_timing.compare(left, right)
    verdict = "same dates" if not gaps else "; ".join(gaps)
    print(f"timing {machine}, NeoST vs {witness}: {verdict}")
    summary = os.environ.get("GITHUB_STEP_SUMMARY")
    if summary:
        a, b = steem_timing.signature(left), steem_timing.signature(right)
        with open(summary, "a", encoding="utf-8") as f:
            f.write(f"### Timing probe, {machine.upper()}: NeoST vs {witness}\n\n"
                    "| Interrupt | NeoST | " + witness + " |\n|---|---|---|\n")
            for zone in ("timer_b", "hbl"):
                f.write(f"| {zone} | {a[zone]} | {b[zone]} |\n")
            f.write(f"\n{verdict}\n\n")
    return gaps


def steem_capture(machine, folder, output, mire):
    """Une capture Steem dans un processus neuf : le module ne se recharge pas dans le même
    processus (second retro_init : « access violation writing 0x0 », run 49540266078)."""
    subprocess.run([sys.executable, str(Path(__file__).resolve()), machine, str(output.parent),
                    "--steem", str(folder), "--capture", mire, "--capture-to", str(output)],
                   check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("machine", choices=("st", "ste"))
    parser.add_argument("output", type=Path)
    parser.add_argument("--steem", type=Path, help="Extracted libretro_steemsse folder")
    parser.add_argument("--hatari", action="store_true",
                        help="Compare the timing probe with Hatari (extern/hatari) instead of Steem")
    parser.add_argument("--capture", choices=("bars", "timing"), help=argparse.SUPPRESS)
    parser.add_argument("--capture-to", type=Path, help=argparse.SUPPRESS)
    args = parser.parse_args()
    out = args.output.resolve()
    out.mkdir(exist_ok=True, parents=True)
    first = out / f"neost-{args.machine}.ppm"
    second = out / f"steem-{args.machine}.ppm"
    timing = out / f"neost-timing-{args.machine}.ppm"
    # Steem garde TRACE.txt ouvert jusqu'à la fin du processus : nettoyage best effort.
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        if args.steem and args.capture:
            steem(args.machine, Path(tmp), args.capture_to, args.steem.resolve(), args.capture)
        elif args.steem:
            folder = args.steem.resolve()
            steem_capture(args.machine, folder, second, "bars")
            compare(first, second)
            # La mire de timing ne bloque pas : l'écart est un point à instruire.
            other = out / f"steem-timing-{args.machine}.ppm"
            steem_capture(args.machine, folder, other, "timing")
            report_timing(args.machine, "Steem SSE", timing, other)
        elif args.hatari:
            other = out / f"hatari-timing-{args.machine}.png"
            hatari(args.machine, Path(tmp), other)
            report_timing(args.machine, "Hatari", timing, other)
        else:
            neost(args.machine, Path(tmp), first)
            print(args.machine, signature(first))
            with tempfile.TemporaryDirectory() as tmp2:
                neost(args.machine, Path(tmp2), timing, "timing")
            print(args.machine, "timing", steem_timing.signature(timing))


if __name__ == "__main__":
    main()
