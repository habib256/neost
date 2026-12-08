#!/usr/bin/env python3
"""Régressions de fetch_disk.py et fetch_etalons.py face à un serveur hostile ou fautif.

Le serveur est local (127.0.0.1, port choisi par le système) : aucun accès au réseau.
"""
import contextlib
import http.server
import io
from pathlib import Path
import tempfile
import threading
import unittest
import zipfile

import fetch_disk as fd
import fetch_etalons as fe


def zip_of(members, compression=zipfile.ZIP_DEFLATED):
    buf = io.BytesIO()
    with zipfile.ZipFile(buf, "w", compression) as zf:
        for name, data in members:
            zf.writestr(name, data)
    return buf.getvalue()


class Handler(http.server.BaseHTTPRequestHandler):
    pages = {}

    def do_GET(self):
        body, headers = self.pages.get(self.path.split("?")[0], (None, {}))
        if body is None:
            self.send_error(404)
            return
        self.send_response(200)
        self.send_header("Content-Length", str(len(body)))
        for key, value in headers.items():
            self.send_header(key, value)
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, *args):
        pass


class FetchCases(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        cls.base = f"http://127.0.0.1:{cls.server.server_address[1]}"
        threading.Thread(target=cls.server.serve_forever, daemon=True).start()

    @classmethod
    def tearDownClass(cls):
        cls.server.shutdown()
        cls.server.server_close()

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.dest = Path(tmp.name)
        Handler.pages = {}

    def fetch(self, path, body, headers=None):
        Handler.pages[path] = (body, headers or {})
        with contextlib.redirect_stdout(io.StringIO()):
            return [Path(p) for p in fd.download(self.base + path, str(self.dest))]

    def test_existing_image_is_never_overwritten(self):
        (self.dest / "diskA.st").write_bytes(b"reference")
        saved = self.fetch("/game.zip", zip_of([("diskA.st", b"downloaded")]))
        self.assertEqual((self.dest / "diskA.st").read_bytes(), b"reference")
        self.assertEqual([p.read_bytes() for p in saved], [b"downloaded"])
        self.assertNotEqual(saved[0].name, "diskA.st")

    def test_direct_image_does_not_overwrite(self):
        (self.dest / "demo.st").write_bytes(b"reference")
        saved = self.fetch("/demo.st", b"downloaded")
        self.assertEqual((self.dest / "demo.st").read_bytes(), b"reference")
        self.assertEqual([p.read_bytes() for p in saved], [b"downloaded"])

    def test_namesakes_in_one_archive_are_both_kept(self):
        saved = self.fetch("/two.zip", zip_of([("a/disk.st", b"one"), ("b/disk.st", b"two")]))
        self.assertEqual(sorted(p.read_bytes() for p in saved), [b"one", b"two"])
        self.assertEqual(len({p.name for p in saved}), 2)

    def test_oversized_member_is_not_extracted(self):
        bomb = zip_of([("bomb.st", bytes(fd.MAX_IMAGE + 1)), ("ok.st", b"small")])
        saved = self.fetch("/bomb.zip", bomb)
        self.assertEqual([p.read_bytes() for p in saved], [b"small"])
        self.assertEqual([p.name for p in self.dest.iterdir()], ["ok.st"])

    def test_member_paths_stay_in_the_destination(self):
        archive = zip_of([("../up.st", b"a"), ("..\\..\\back.st", b"b"), ("/abs/root.st", b"c"), (".st", b"d")])
        saved = self.fetch("/slip.zip", archive)
        self.assertEqual(sorted(p.read_bytes() for p in saved), [b"a", b"b", b"c"])
        for p in saved:
            self.assertEqual(p.parent.resolve(), self.dest.resolve())
            self.assertNotIn("..", p.name)
        self.assertEqual(len(list(self.dest.iterdir())), 3)

    def test_error_page_is_not_saved_as_a_disk(self):
        with self.assertRaises(ValueError):
            self.fetch("/download.php", b"<html>Not found</html>")
        self.assertEqual(list(self.dest.iterdir()), [])

    def test_content_disposition_names_the_image(self):
        saved = self.fetch("/download.php", b"image", {"Content-Disposition": 'attachment; filename="../Demo.MSA"'})
        self.assertEqual([p.name for p in saved], ["Demo.MSA"])

    def test_oversized_download_is_refused(self):
        limit, fd.MAX_DOWNLOAD = fd.MAX_DOWNLOAD, 1000
        self.addCleanup(setattr, fd, "MAX_DOWNLOAD", limit)
        with self.assertRaises(ValueError):
            self.fetch("/huge.zip", bytes(2000))
        self.assertEqual(list(self.dest.iterdir()), [])

    def test_local_file_urls_are_refused(self):
        secret = self.dest / "secret.st"
        secret.write_bytes(b"private")
        out = self.dest / "out"
        out.mkdir()
        with self.assertRaises(ValueError), contextlib.redirect_stdout(io.StringIO()):
            fd.download(secret.as_uri(), str(out))
        self.assertEqual(list(out.iterdir()), [])

    def test_direct_link_with_query_is_direct(self):
        self.assertTrue(fd.is_direct_link("https://example.invalid/a/Game.ZIP?dl=1"))
        self.assertFalse(fd.is_direct_link("https://example.invalid/page.st/index.html"))

    def test_page_links_keep_http_only(self):
        links = fd.candidate_links("https://example.invalid/rom/page",
                                   ["/files/a.zip", "file:///etc/passwd.st", "javascript:download()",
                                    "https://other.invalid/b.st", "/files/a.zip", "ftp://x.invalid/c.st"])
        self.assertEqual(links, ["https://example.invalid/files/a.zip", "https://other.invalid/b.st"])


class EtalonCases(unittest.TestCase):
    def test_only_a_new_file_is_adopted(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "aaa.st").write_bytes(b"another reference")
            before = fe.images_in(root)
            dest = root / "wanted.st"
            with contextlib.redirect_stdout(io.StringIO()):
                self.assertFalse(fe.adopt_download(dest, before))
            self.assertEqual((root / "aaa.st").read_bytes(), b"another reference")
            self.assertFalse(dest.exists())
            (root / "zzz.msa").write_bytes(b"downloaded")
            with contextlib.redirect_stdout(io.StringIO()):
                self.assertTrue(fe.adopt_download(dest, before))
            self.assertEqual(dest.read_bytes(), b"downloaded")
            self.assertEqual((root / "aaa.st").read_bytes(), b"another reference")


if __name__ == "__main__":
    unittest.main()
