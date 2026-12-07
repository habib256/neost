#!/usr/bin/env python3
"""Chronomètre une course de Vector Rally sur NeoST et hatariB.

Extraire VECRALLY.ST depuis disks/VECRALLY-V.1.7z, puis passer cette image
et les modules à comparer. Chaque passe reprend le début de la même course
pour chaque module, puis maintient Espace pour accélérer. Les passes alternent
l'ordre des modules et excluent la remise en place de l'état.
"""

import argparse
import ctypes as C
import shutil
import statistics
import tempfile
from contextlib import ExitStack
from pathlib import Path

from libretro_bench import Bench, NEOST_COMMON, light_core_class, sandbox
from libretro_frontend import RETROK, SystemInfo


class RaceCore(light_core_class()):
    def _input(self, port, device, index, ident):
        # hatariB consulte le port 0 pour vérifier les touches du callback.
        if device == 3 and port in (0, 2):
            return int(ident in self.keys)
        return super()._input(port, device, index, ident)

    def accelerate(self, down):
        (self.keys.add if down else self.keys.discard)(RETROK["SPACE"])
        self.key("SPACE", down)


def score(core):
    """Vérifie le S de SCORE dans le HUD et rend les pixels du compteur."""
    if core.vid is None:
        raise ValueError("Le cœur ne produit aucune image")
    ptr, width, height, pitch = core.vid
    if (width, height) != (320, 200):
        raise ValueError(f"Image inattendue en course ({width} × {height})")
    pixels = memoryview(C.string_at(ptr, pitch * 8 + width * 4)).cast("I")
    stride = pitch // 4
    background = pixels[0] & 0xFFFFFF
    glyph = tuple("".join("#" if (pixel & 0xFFFFFF) != background else "."
                          for pixel in pixels[y * stride + 9:y * stride + 15])
                  for y in range(2, 9))
    if glyph != (".####.", "##..##", "##....", ".####.", "....##", "##..##", ".####."):
        raise ValueError("Le HUD de Vector Rally n'est pas visible")
    return tuple(tuple(pixels[y * stride + 55:y * stride + 104]) for y in range(2, 9))


def start_race(module, disk, work, cleanup):
    lib = C.CDLL(str(module))
    info = SystemInfo()
    lib.retro_get_system_info(C.byref(info))
    name = info.name.decode()
    if name == "NeoST":
        options = dict(NEOST_COMMON, neost_machine="ste", neost_tos="etos256fr.img",
                       neost_fast_floppy="disabled", neost_fast_boot="disabled")
    elif name.lower() == "hatarib":
        options = dict(hatarib_machine=2, hatarib_memory=1024, hatarib_tos="<tos.img>",
                       hatarib_emutos_framerate=1, hatarib_borders=0, hatarib_statusbar=0,
                       hatarib_fast_floppy=0, hatarib_samplerate=48000, hatarib_prefetch=1,
                       hatarib_cycle_exact=1, hatarib_patchtos=0)
    else:
        raise ValueError(f"Cœur sans réglages de course ({name})")
    system, saves, media = sandbox(work, "ste", name == "NeoST")
    shutil.copyfile(disk, media / "VECRALLY.ST")
    playlist = media / "vector.m3u"
    playlist.write_text("#AUTO:A:\\VRALLY.PRG\nVECRALLY.ST\n", encoding="ascii")
    core = RaceCore(module, system, saves, options)
    cleanup.callback(core.close)
    if not core.load(playlist):
        raise ValueError(f"{module} refuse la liste M3U")
    core.run(4000)
    core.accelerate(True)
    core.run(10)
    core.accelerate(False)
    core.run(200)
    initial_score = score(core)
    state = core.save_state()
    if state is None:
        raise ValueError(f"{module} ne sauvegarde pas la course")
    fps = core.av_infos[-1][-1] if core.av_infos else core.av[3]
    if abs(fps - 50) > 0.1 or core.av[-1] != 48000:
        raise ValueError(f"Cadence inattendue pour {module} ({fps:g} Hz, {core.av[-1]:g} Hz audio)")
    print(f"{module} ({name} {info.version.decode()}, {fps:g} Hz, {core.av[-1]:g} Hz audio)",
          flush=True)
    return Bench(core, {}), state, initial_score


def measure(race):
    bench, state, initial_score = race
    core = bench.c
    if not core.load_state(state):
        raise ValueError("La reprise de la course a échoué")
    core.accelerate(True)
    core.run(30)
    times = bench.frames(120)
    core.accelerate(False)
    if score(core) == initial_score:
        raise ValueError("Le score du pilote n'a pas progressé")
    return statistics.median(times)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disk", type=Path, help="image disque VECRALLY.ST de Vector Rally v1.0")
    parser.add_argument("modules", nargs="+", type=Path)
    parser.add_argument("--passes", type=int, default=7)
    args = parser.parse_args()
    modules = [path.resolve() for path in args.modules]
    if args.passes < 1 or len(set(modules)) != len(modules):
        parser.error("Il faut au moins une passe et des chemins de modules distincts")
    try:
        with ExitStack() as cleanup:
            races = []
            for module in modules:
                work = cleanup.enter_context(tempfile.TemporaryDirectory(prefix="neost-race-"))
                races.append(start_race(module, args.disk, Path(work), cleanup))
            samples = [[] for _ in races]
            for trial in range(args.passes):
                order = range(len(races))
                for i in order if trial % 2 == 0 else reversed(order):
                    samples[i].append(measure(races[i]))
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")
    for module, times in zip(modules, samples):
        print(f"{module}\t{statistics.median(times):.4f} [{min(times):.4f} – {max(times):.4f}] ms")


if __name__ == "__main__":
    main()
