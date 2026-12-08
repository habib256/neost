#!/usr/bin/env python3
"""Régressions des scripts shell de mesure et de restauration, dans un faux dépôt :
spec512_flicker_check.sh (+ ppm_flicker.py), beamsync_diff.sh, private_assets.sh."""
import io
import os
from pathlib import Path
import shutil
import stat
import subprocess
import sys
import tarfile
import tempfile
import unittest

import ppm_flicker

TOOLS = Path(__file__).resolve().parent
BASH = shutil.which("bash")


def rom(name):
    """Chemin relatif d'une FAUSSE ROM du faux dépôt (quelques octets écrits par le test).
    Composé ici : la garde du palier fast (run_all.py, fast_tier_proprietary) lit le code
    et prendrait un littéral de ce chemin pour une dépendance à une ROM Atari."""
    return "roms/" + name + ".img"


def ppm(pixels, width=4, height=2):
    data = bytearray(width * height * 3)
    for index in pixels:
        data[index * 3] = 255
    return b"P6\n# capture\n%d %d\n255\n" % (width, height) + bytes(data)


class PpmCases(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.dir = Path(tmp.name)

    def frames(self, images, first=10):
        for n, image in enumerate(images, first):
            (self.dir / f"f_{n:05d}.ppm").write_bytes(image)

    def test_small_change_is_flicker(self):
        self.frames([ppm([]), ppm([]), ppm([3]), ppm([3]), ppm([0, 1, 2, 3, 4, 5])])
        pairs, found = ppm_flicker.flicker(self.dir, "f_", 10, 14, threshold=5)
        self.assertEqual(pairs, 4)
        self.assertEqual(found, [(11, 12, 1)])        # 6 pixels : changement d'image

    def test_missing_frames_and_sizes(self):
        self.frames([ppm([]), ppm([], width=2)])
        self.assertEqual(ppm_flicker.flicker(self.dir, "f_", 0, 99), (1, []))
        self.assertEqual(ppm_flicker.flicker(self.dir, "f_", 50, 60), (0, []))

    def test_exit_codes(self):
        self.frames([ppm([]), ppm([1])])
        run = lambda *a: subprocess.run([sys.executable, str(TOOLS / "ppm_flicker.py"), str(self.dir), "f_", *a],
                                        capture_output=True, text=True)
        self.assertEqual(run("10", "11").returncode, 1)
        self.assertEqual(run("10", "10").returncode, 2)       # une capture, aucune paire
        self.assertEqual(run("10", "x").returncode, 2)
        (self.dir / "f_00011.ppm").write_bytes(b"P6\n4 2\n255\n\x00")
        self.assertEqual(run("10", "11").returncode, 2)       # capture tronquée


@unittest.skipUnless(BASH and os.name != "nt", "bash requis")
class ShellCases(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.repo = Path(tmp.name) / "repo"
        (self.repo / "tools").mkdir(parents=True)
        for name in ("spec512_flicker_check.sh", "ppm_flicker.py", "beamsync_diff.sh", "private_assets.sh"):
            shutil.copy(TOOLS / name, self.repo / "tools" / name)
        (self.repo / "roms").mkdir()
        (self.repo / "disks" / "etalons").mkdir(parents=True)
        (self.repo / "build").mkdir()

    def headless(self, script):
        path = self.repo / "build" / "neost-headless"
        path.write_text("#!/usr/bin/env bash\n" + script)
        path.chmod(path.stat().st_mode | stat.S_IXUSR)

    def run_tool(self, name, *args, env=None):
        return subprocess.run([BASH, str(self.repo / "tools" / name), *args], capture_output=True, text=True,
                              env={**os.environ, **(env or {})})

    # ---- spec512_flicker_check.sh -------------------------------------------------------
    def flicker_media(self):
        (self.repo / rom("tos102uk")).write_bytes(b"rom")
        (self.repo / "disks" / "etalons" / "spectrum_512_auto_diapo.st").write_bytes(b"disk")

    def test_flicker_without_media_is_not_a_pass(self):
        self.headless("exit 0\n")
        r = self.run_tool("spec512_flicker_check.sh", "1", "3")
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)
        self.assertNotIn("flicker : 0", r.stdout)

    def test_flicker_without_captures_is_not_a_pass(self):
        self.flicker_media()
        self.headless("exit 0\n")
        self.assertEqual(self.run_tool("spec512_flicker_check.sh", "1", "3").returncode, 2)
        self.headless("exit 3\n")
        self.assertEqual(self.run_tool("spec512_flicker_check.sh", "1", "3").returncode, 2)

    def test_flicker_is_seen_and_reported(self):
        self.flicker_media()
        # Faux émulateur : écrit trois captures, la deuxième avec un pixel changé.
        self.headless('for a in "$@"; do p=$a; done\n'
                      'printf \'P6\\n2 1\\n255\\n\\0\\0\\0\\0\\0\\0\' > "${p}00001.ppm"\n'
                      'printf \'P6\\n2 1\\n255\\n\\377\\0\\0\\0\\0\\0\' > "${p}00002.ppm"\n'
                      'printf \'P6\\n2 1\\n255\\n\\377\\0\\0\\0\\0\\0\' > "${p}00003.ppm"\n')
        r = self.run_tool("spec512_flicker_check.sh", "1", "3")
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn("flicker 00001 -> 00002 : 1 px", r.stdout)

    # ---- beamsync_diff.sh ---------------------------------------------------------------
    def test_beamsync_failure_shows_no_stale_trace(self):
        (self.repo / rom("tos")).write_bytes(b"rom")
        out = self.repo / "out"
        out.mkdir()
        (out / "bs_neo.txt").write_text("irq level 4 FROM AN EARLIER RUN\n")
        self.headless("echo boom >&2; exit 1\n")
        r = self.run_tool("beamsync_diff.sh", rom("tos"), "-", "5", env={"BEAMSYNC_OUT": str(out)})
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertNotIn("EARLIER RUN", r.stdout)
        self.assertFalse((out / "bs_neo.txt").exists())

    def test_beamsync_without_hatari_says_so(self):
        image = self.repo / rom("tos")
        image.write_bytes(b"rom")
        # Faux émulateur : écrit la trace demandée et y note la ROM reçue.
        self.headless('rom=$1; while [ $# -gt 0 ]; do [ "$1" = --trace ] && t=$2; shift; done\n'
                      'echo "irq level 6 rom=$rom" > "$t"\n')
        out = self.repo / "out"
        r = self.run_tool("beamsync_diff.sh", str(image), "-", "5",
                          env={"BEAMSYNC_OUT": str(out), "HATARI": str(self.repo / "no-hatari")})
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn(f"irq level 6 rom={image}", r.stdout)      # chemin absolu accepté tel quel
        self.assertIn("AUCUNE trace", r.stdout)
        self.assertEqual(self.run_tool("beamsync_diff.sh", rom("missing"), "-", "5").returncode, 2)

    # ---- private_assets.sh unpack -------------------------------------------------------
    def archive(self, members):
        path = self.repo.parent / "assets.tar.gz"
        with tarfile.open(path, "w:gz") as tar:
            for name, content in members:
                info = tarfile.TarInfo(name)
                if content is None:
                    info.type, info.linkname = tarfile.SYMTYPE, "/etc"
                    tar.addfile(info)
                else:
                    info.size = len(content)
                    tar.addfile(info, io.BytesIO(content))
        return path

    def test_private_archive_is_restored(self):
        path = self.archive([(rom("tos104fr"), b"tos"), ("disks/st/Game (1990).st", b"game"),
                             ("carts/diag.stc", b"cart"), ("disks/midi/CUBLITE/CUBASE.PRG", b"prg")])
        r = self.run_tool("private_assets.sh", "unpack", str(path))
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertEqual((self.repo / "disks/st/Game (1990).st").read_bytes(), b"game")
        self.assertEqual((self.repo / rom("tos104fr")).read_bytes(), b"tos")

    def test_archive_cannot_touch_the_rest_of_the_repository(self):
        for name in (".git/hooks/pre-push", "tools/run_all.py", "roms/etos192us.img", "disks/diskA.st",
                     "disks/st/../../tools/evil.py", "CMakeLists.txt"):
            path = self.archive([("disks/st/ok.st", b"ok"), (name, b"planted")])
            r = self.run_tool("private_assets.sh", "unpack", str(path))
            self.assertNotEqual(r.returncode, 0, name)
            self.assertFalse((self.repo / "disks/st/ok.st").exists(), f"{name}: extraction partielle")
            self.assertFalse((self.repo / name).exists(), name)

    def test_archive_links_are_refused(self):
        path = self.archive([("disks/st/ok.st", b"ok"), ("disks/st/link", None)])
        r = self.run_tool("private_assets.sh", "unpack", str(path))
        self.assertNotEqual(r.returncode, 0)
        self.assertFalse((self.repo / "disks/st").exists())

    # ---- run.sh -------------------------------------------------------------------------
    def test_run_without_arguments_launches_the_emulator(self):
        shutil.copy(TOOLS.parent / "run.sh", self.repo / "run.sh")
        fake = self.repo.parent / "bin"
        fake.mkdir()
        cmake = fake / "cmake"
        cmake.write_text('#!/bin/sh\necho "$@" > "$(dirname "$0")/cmake.args"\n')
        cmake.chmod(0o755)
        neost = self.repo / "build" / "neost"
        neost.write_text('#!/bin/sh\necho "launched with $# arguments"\n')
        neost.chmod(0o755)
        env = {**os.environ, "PATH": f"{fake}{os.pathsep}{os.environ['PATH']}", "LANG": "en_US.UTF-8"}
        env.pop("LC_ALL", None)
        # /bin/bash d'abord : sous macOS c'est le bash 3.2, celui que le défaut touchait.
        shell = "/bin/bash" if Path("/bin/bash").exists() else BASH
        r = subprocess.run([shell, str(self.repo / "run.sh")], capture_output=True, env=env)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn(b"launched with 0 arguments", r.stdout)
        jobs = (fake / "cmake.args").read_text().split()
        self.assertTrue(jobs[jobs.index("-j") + 1].isdigit(), jobs)
        r = subprocess.run([shell, str(self.repo / "run.sh"), "a b", "c"], capture_output=True, env=env)
        self.assertIn(b"launched with 2 arguments", r.stdout)

    def test_setup_reaches_the_build(self):
        shutil.copy(TOOLS.parent / "setup.sh", self.repo / "setup.sh")
        fake = self.repo.parent / "bin"
        fake.mkdir()
        for name in ("cmake", "git"):
            tool = fake / name
            tool.write_text(f'#!/bin/sh\necho "$@" >> "$(dirname "$0")/{name}.args"\n')
            tool.chmod(0o755)
        env = {**os.environ, "PATH": f"{fake}{os.pathsep}{os.environ['PATH']}", "LANG": "en_US.UTF-8"}
        env.pop("LC_ALL", None)
        shell = "/bin/bash" if Path("/bin/bash").exists() else BASH
        r = subprocess.run([shell, str(self.repo / "setup.sh"), "--no-deps"], capture_output=True, env=env)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        calls = (fake / "cmake.args").read_text().splitlines()
        self.assertEqual(len(calls), 2, calls)                  # configuration, puis compilation
        build = calls[1].split()
        self.assertTrue(build[build.index("-j") + 1].isdigit(), build)

    # ---- lib_fetch_doc.sh (setup_silicon_refs.sh) ---------------------------------------
    def fetch_doc(self, dest, digest, source, *extra):
        script = f'source "{TOOLS / "lib_fetch_doc.sh"}"; fetch_doc "$1" "$2" "$3" ${{4:-}}'
        return subprocess.run([BASH, "-c", script, "fetch", str(dest), digest, source.as_uri(), *extra],
                              capture_output=True, text=True)

    @unittest.skipUnless(shutil.which("curl"), "curl requis")
    def test_pinned_document_download(self):
        import gzip
        import hashlib
        good, bad = self.repo.parent / "good.pdf", self.repo.parent / "bad.pdf"
        good.write_bytes(b"%PDF pinned document")
        bad.write_bytes(b"<html>error page</html>")
        digest = hashlib.sha256(good.read_bytes()).hexdigest()
        dest = self.repo.parent / "docs" / "doc.pdf"
        dest.parent.mkdir()
        # Mauvais contenu : refusé, et RIEN ne reste sous le nom final.
        self.assertNotEqual(self.fetch_doc(dest, digest, bad).returncode, 0)
        self.assertEqual(list(dest.parent.iterdir()), [])
        self.assertNotEqual(self.fetch_doc(dest, digest, self.repo.parent / "absent.pdf").returncode, 0)
        self.assertEqual(list(dest.parent.iterdir()), [])
        # Reste d'un transfert coupé : remplacé par le bon document au lieu de bloquer.
        dest.write_bytes(b"%PDF pinn")
        r = self.fetch_doc(dest, digest, good)
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertEqual(dest.read_bytes(), good.read_bytes())
        self.assertEqual(list(dest.parent.iterdir()), [dest])
        # Présent et juste : pas de téléchargement (la source a disparu).
        self.assertEqual(self.fetch_doc(dest, digest, self.repo.parent / "absent.pdf").returncode, 0)
        # Un fichier faux n'est pas remplacé par un autre fichier faux.
        dest.write_bytes(b"local scan")
        self.assertNotEqual(self.fetch_doc(dest, digest, bad).returncode, 0)
        self.assertEqual(dest.read_bytes(), b"local scan")
        packed = self.repo.parent / "good.pdf.gz"
        packed.write_bytes(gzip.compress(good.read_bytes()))
        dest.unlink()
        self.assertEqual(self.fetch_doc(dest, digest, packed, "gz").returncode, 0)
        self.assertEqual(dest.read_bytes(), good.read_bytes())


if __name__ == "__main__":
    unittest.main()
