#!/usr/bin/env python3
# =============================================================================
#  compare_sound.py — Passe sur le SON de vrais titres : NeoST contre l'Hatari épinglé.
#
#  POURQUOI. Les parcours et les étalons ne comparent que des images : un titre qui joue
#  faux, trop lentement ou plus du tout y reste vert. Outil de repérage, hors paliers : il
#  compare à Hatari (grade D) et ne prouve aucune fidélité.
#
#  COMMENT. Chaque émulateur reçoit sa propre copie de la même disquette. Hatari tire au hasard la
#  position angulaire de la disquette et filtre son mix (HPF sous-sonique, IIR LMC,
#  docs/HATARI_AUTOMATION.md) : une comparaison d'échantillons ne voudrait rien dire. On
#  compare donc l'ENVELOPPE, RMS par fenêtres de 40 ms sans composante continue, au meilleur
#  décalage dans ±--window secondes.
#
#  Verdicts : silent (muet des deux côtés), neost-silent / hatari-silent, ok (corrélation
#  >= --min-corr), diverge, inconclusive (corrélation indéfinie). Un « diverge » reste à
#  écouter : un titre qui tire sa musique au hasard ou change d'écran à une autre date
#  en donne aussi.
#
#  Usage : compare_sound.py SORTIE DISQUE... [--machine st] [--rom roms/etos192fr.img]
#            [--mem 1m] [--frames 2500] [--window 12] [--min-corr 0.7] [--jobs 6] [--launch]
#  --launch : démarre le plus gros programme de la racine (.PRG, .TOS, .APP) par --auto, pour
#  les titres qui attendent au bureau. .st et .msa seulement ; sans programme, le verdict est « no-program ».
#  Exige ffmpeg et l'Hatari épinglé ; code 77 sinon. Une erreur de capture rend 1.
#  Sortie : SORTIE/summary.json.
#
#  (c) 2026 VERHILLE Arnaud — projet NeoST.
# =============================================================================
from __future__ import annotations

import argparse
import array
import io
import json
import math
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import time
import wave
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from title_cmd import hatari_memsize, parse_mem  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
HEADLESS = ROOT / "build" / ("neost-headless.exe" if sys.platform == "win32" else "neost-headless")
HATARI = ROOT / "extern/hatari/build/src/hatari"
RATE = 8000           # l'enveloppe n'a pas besoin de plus
WINDOW = 320          # 40 ms à 8 kHz
SILENCE = 30.0        # RMS sur 32767 : sous ce seuil, une fenêtre est muette
MIN_ACTIVE = 0.02     # part de fenêtres sonores en dessous de laquelle un titre est muet


def envelope(wav: Path) -> list[float]:
    """RMS à 8 kHz, après retrait de la composante continue de chaque canal."""
    raw = subprocess.run(["ffmpeg", "-v", "error", "-i", str(wav), "-ar", str(RATE),
                          "-af", "aformat=channel_layouts=mono|stereo", "-c:a", "pcm_s16le",
                          "-f", "wav", "-"], capture_output=True, check=True).stdout
    samples = array.array("h")
    with wave.open(io.BytesIO(raw)) as decoded:
        channels = decoded.getnchannels()
        samples.frombytes(decoded.readframes(decoded.getnframes()))
    if sys.byteorder == "big":
        samples.byteswap()
    out = []
    step = WINDOW * channels
    for start in range(0, len(samples) - step + 1, step):
        energy = 0.0
        for ch in range(channels):
            block = samples[start + ch:start + step:channels]
            mean = sum(block) / WINDOW
            energy += sum((v - mean) ** 2 for v in block)
        out.append(math.sqrt(energy / step))
    return out


def correlation(a: list[float], b: list[float]) -> float | None:
    n = min(len(a), len(b))
    if n < 25:                                     # moins d'une seconde en commun
        return None
    a, b = a[:n], b[:n]
    if min(a) == max(a) or min(b) == max(b):
        return None
    ma, mb = sum(a) / n, sum(b) / n
    va = sum((x - ma) ** 2 for x in a)
    vb = sum((x - mb) ** 2 for x in b)
    if va == 0 or vb == 0:
        return None
    c = sum((x - ma) * (y - mb) for x, y in zip(a, b)) / math.sqrt(va * vb)
    # Près de ±1, l'arrondi ne doit ni franchir la borne ni départager
    # deux périodes identiques au détriment du plus long recouvrement.
    return math.copysign(1., c) if abs(c) >= 1. - 1e-14 else c


def best_shift(a: list[float], b: list[float], window_s: float) -> tuple[float, float] | None:
    """Meilleure corrélation de a et b, b décalé d'au plus window_s secondes."""
    if min(len(a), len(b)) < 25:
        return None
    # 8,04 s × 8000 / 320 donne 200,999… : inclure le candidat voisin
    # puis le comparer en secondes, dans la même unité que le résultat.
    limit = math.ceil(min(max(len(a), len(b)), window_s * RATE / WINDOW))
    if limit * WINDOW / RATE > window_s:
        limit -= 1
    best = None
    for shift in range(-min(limit, len(b) - 25), min(limit, len(a) - 25) + 1):
        c = correlation(a[shift:], b) if shift >= 0 else correlation(a, b[-shift:])
        if c is None:
            continue
        overlap = min(len(a) - max(shift, 0), len(b) + min(shift, 0))
        rank = (c, overlap, -abs(shift))
        if best is None or rank > best[0]:
            best = rank, shift
    return (best[0][0], best[1] * WINDOW / RATE) if best is not None else None


def floppy_bytes(disk: Path) -> bytes | None:
    """Image brute d'un .st ou d'un .msa (RLE par piste, marqueur $E5), None sinon."""
    data = disk.read_bytes()
    if disk.suffix.lower() == ".st":
        return data
    if disk.suffix.lower() != ".msa" or len(data) < 10:
        return None
    magic, sectors, side, first, last = struct.unpack_from(">5H", data)
    # Bornes de decodeMsa (src/io/Fdc.cpp). Pour --launch, ne pas
    # interpréter une piste partielle comme un secteur de démarrage.
    if magic != 0x0E0F or not 1 <= sectors <= 56 or side > 1 or not first <= last <= 86:
        return None
    out, at = bytearray(), 10
    length = sectors * 512
    for _ in range((last - first + 1) * (side + 1)):
        if at + 2 > len(data):
            return None
        size = int.from_bytes(data[at:at + 2], "big")
        at += 2
        end = at + size
        if end > len(data):
            return None
        if size == length:
            out += data[at:end]
            at = end
            continue
        target = len(out) + length
        while at < end:
            value = data[at]
            at += 1
            count = 1
            if value == 0xE5:
                if at + 3 > end:
                    return None
                value, count = struct.unpack_from(">BH", data, at)
                at += 3
            if not count or len(out) + count > target:
                return None
            out.extend(bytes([value]) * count)
        if len(out) != target:
            return None
    return bytes(out)


def main_program(disk: Path) -> str | None:
    """A:\\NOM du plus gros programme de la racine, ou None."""
    image = floppy_bytes(disk)
    if not image or len(image) < 1024:
        return None
    sector, spc, reserved, fats, entries, total = struct.unpack_from("<HBHBHH", image, 11)
    spf = int.from_bytes(image[22:24], "little")
    if sector not in (512, 1024, 2048, 4096) or not spc or not reserved or not fats or not spf or not entries:
        return None
    root = (reserved + fats * spf) * sector
    end = root + entries * 32
    data = (end + sector - 1) // sector * sector
    capacity = min(len(image), total * sector) - data
    clusters = capacity // (sector * spc)
    if clusters <= 0:
        return None
    best, size = None, 0
    for offset in range(root, end, 32):
        entry = image[offset:offset + 32]
        if len(entry) < 32 or entry[0] == 0:
            break
        if entry[0] == 0xE5 or entry[11] & 0x18:
            continue
        name, ext = entry[:8].decode("latin1").rstrip(" "), entry[8:11].decode("latin1")
        cluster, length = struct.unpack_from("<HI", entry, 26)
        # Écarter les entrées impossibles avant de classer par taille.
        if not 2 <= cluster < clusters + 2 or length > clusters * sector * spc:
            continue
        if not name or any(ord(c) < 32 or c in "/\\:" for c in name):
            continue
        if ext.upper() in ("PRG", "TOS", "APP") and length > size:
            best, size = f"A:\\{name}.{ext}", length
    return best


def run_neost(disk: Path, args, wav: Path) -> None:
    # Le lecteur reçoit une copie même si les écritures sont désactivées.
    copy = wav.parent / ("neost" + disk.suffix)
    shutil.copyfile(disk, copy)
    proc = subprocess.run([str(HEADLESS), args.rom, "--machine", args.machine, "--mem", args.mem,
                           "--disk", str(copy), "--disk-ro", "--frames", str(args.frames), "--sound-dump", str(wav),
                           *(["--auto", args.auto] if args.auto else [])],
                          cwd=ROOT, capture_output=True, timeout=900, check=True)
    if b"CPU halted" in proc.stderr:
        raise RuntimeError("NeoST CPU halted during audio capture")


def run_hatari(disk: Path, args, work: Path, wav: Path) -> None:
    copy = work / ("h" + disk.suffix)                # un programme peut écrire sur son disque
    shutil.copyfile(disk, copy)
    config = work / "hatari.cfg"
    config.write_text(f"[Sound]\nszYMCaptureFileName = {wav}\n")
    fifo = work / "cmd.fifo"
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", HATARI_SEED="1", HOME=str(work))
    with (work / "hatari.log").open("w") as log:
        proc = subprocess.Popen([str(HATARI), "--configfile", str(config), "--machine", args.machine,
                                 "--tos", str(ROOT / args.rom), "--monitor", "rgb", "--memsize", hatari_memsize(args.mem),
                                 "--cpu-exact", "on", "--compatible", "on", "--patch-tos", "off", "--fast-boot", "off",
                                 "--fastfdc", "off", "--disk-a", str(copy), "--sound", "48000", "--fast-forward", "on",
                                 "--confirm-quit", "off", "--statusbar", "off", "--drive-led", "off", "--frameskips", "0",
                                 "--alert-level", "fatal", "--run-vbls", str(args.frames), "--cmd-fifo", str(fifo),
                                 *(["--auto", args.auto] if args.auto else [])],
                                stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT, env=env, cwd=work)
    # Ouverture non bloquante : tant qu'Hatari n'a pas ouvert sa fifo, ENXIO, et un open
    # bloquant attendrait à jamais un Hatari mort avant d'y arriver.
    try:
        deadline = time.monotonic() + 30
        while proc.poll() is None and time.monotonic() < deadline:
            try:
                fd = os.open(fifo, os.O_WRONLY | os.O_NONBLOCK)
            except OSError:
                time.sleep(0.02)
                continue
            try:
                os.write(fd, b"hatari-shortcut recsound\n")
            finally:
                os.close(fd)
            break
        status = proc.wait(timeout=900)
    except BaseException:
        proc.kill()
        proc.wait()
        raise
    if status:
        raise subprocess.CalledProcessError(status, str(HATARI))


def compare(disk: Path, args) -> dict:
    result = {"disk": disk.name, "path": str(disk.resolve())}
    if args.launch:
        try:
            program = main_program(disk)
        except OSError as error:
            return {**result, "verdict": "error", "detail": str(error)}
        if not program:
            return {**result, "verdict": "no-program"}
        args = argparse.Namespace(**{**vars(args), "auto": program})
        result["auto"] = program
    with tempfile.TemporaryDirectory(prefix="neost-sound-") as tmp:
        work = Path(tmp)
        neost_wav, hatari_wav = work / "n.wav", work / "h.wav"
        try:
            run_neost(disk, args, neost_wav)
            run_hatari(disk, args, work, hatari_wav)
            if not hatari_wav.exists():
                return {**result, "verdict": "error", "detail": "no Hatari WAV"}
            a, b = envelope(neost_wav), envelope(hatari_wav)
        except (OSError, EOFError, wave.Error, RuntimeError, subprocess.SubprocessError) as error:
            return {**result, "verdict": "error", "detail": str(error)[:200]}
    for source, samples in (("NeoST", a), ("Hatari", b)):
        if not samples:
            return {**result, "verdict": "error", "detail": f"{source} WAV has no complete audio window"}
    active_a = sum(v > SILENCE for v in a) / len(a)
    active_b = sum(v > SILENCE for v in b) / len(b)
    result.update(neost_s=round(len(a) * WINDOW / RATE, 1), hatari_s=round(len(b) * WINDOW / RATE, 1),
                  neost_active=round(active_a, 3), hatari_active=round(active_b, 3))
    if active_a < MIN_ACTIVE or active_b < MIN_ACTIVE:
        verdict = ("silent" if active_a < MIN_ACTIVE and active_b < MIN_ACTIVE
                   else "neost-silent" if active_a < MIN_ACTIVE else "hatari-silent")
        return {**result, "verdict": verdict}
    match = best_shift(a, b, args.window)
    if match is None:
        return {**result, "verdict": "inconclusive", "detail": "no varied envelopes over a common second"}
    corr, shift = match
    loud_a = [v for v in a if v > SILENCE]
    loud_b = [v for v in b if v > SILENCE]
    result["level_ratio"] = round((sum(loud_a) / len(loud_a)) / (sum(loud_b) / len(loud_b)), 3)
    return {**result, "corr": round(corr, 3), "shift_s": round(shift, 2),
            "verdict": "ok" if corr >= args.min_corr else "diverge"}


def main() -> int:
    ap = argparse.ArgumentParser(description="Enveloppe sonore de vrais titres, NeoST contre Hatari")
    ap.add_argument("out", type=Path)
    ap.add_argument("disks", nargs="+", type=Path)
    ap.add_argument("--machine", default="st")
    ap.add_argument("--rom", default="roms/etos192fr.img")
    ap.add_argument("--mem", type=parse_mem, default="1m",
                    help="NeoST label (512k, 1m, 2m, 4m…) or legacy 0/1/2/4 MiB")
    ap.add_argument("--frames", type=int, default=2500)
    ap.add_argument("--window", type=float, default=12.0)
    ap.add_argument("--min-corr", type=float, default=0.7)
    ap.add_argument("--jobs", type=int, default=6)
    ap.add_argument("--launch", action="store_true")
    args = ap.parse_args()
    if args.jobs <= 0 or args.frames <= 0:
        ap.error("--jobs and --frames must be positive")
    if not math.isfinite(args.window) or args.window < 0:
        ap.error("--window must be finite and nonnegative")
    if not -1 <= args.min_corr <= 1:
        ap.error("--min-corr must be between -1 and 1")
    args.auto = None
    if not HATARI.exists() or not HEADLESS.exists() or not shutil.which("ffmpeg"):
        print("SKIP: Hatari, neost-headless or ffmpeg missing")
        return 77
    args.out.mkdir(parents=True, exist_ok=True)
    disks = [d.resolve() for d in args.disks]
    with ThreadPoolExecutor(args.jobs) as pool:
        results = list(pool.map(lambda d: compare(d, args), disks))
    (args.out / "summary.json").write_text(json.dumps(results, indent=1, ensure_ascii=False) + "\n")
    counts: dict[str, int] = {}
    for r in results:
        counts[r["verdict"]] = counts.get(r["verdict"], 0) + 1
        if r["verdict"] != "ok":
            print(r)
    print("SOUND:", counts)
    return 1 if "error" in counts else 0


if __name__ == "__main__":
    sys.exit(main())
