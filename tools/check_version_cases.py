"""Cent variantes d'un dépôt minimal, sans modifier les vrais fichiers de version."""
import io
import tempfile
import unittest
from contextlib import redirect_stderr, redirect_stdout
from pathlib import Path
from unittest.mock import patch

import check_release as cr


BANNER = "> Latest release **0.8.1** (1 January 2027): [Notes](docs/release-notes/0.8.1.md)"
STATE = "- 0.8.1 writes **v116 save states**."
TOP = "## 0.8.1 — Correctifs (2027-01-01)"
CURRENT = "Version courante : **0.8.1**"
AFTER = "## Après la 0.8.1"
INDEX = "| [0.8.0](docs/archive/CHANGELOG_0.8.md#080) |"
ARCH = "## 0.8.0 — Première (2026-12-30)"
FILES = {
    "CMakeLists.txt": "project(NeoST VERSION 0.8.1 LANGUAGES CXX)",
    "CHANGELOG.md": f"{CURRENT}\n\n{AFTER}\n\n{TOP}\n\n## Versions archivées\n{INDEX}\n",
    "README.md": f"# NeoST 0.8.1 — Emulator\n\n{BANNER}\n\n{STATE}\n",
    "docs/release-notes/0.8.1.md": "# NeoST 0.8.1\n\nSaved states now use format 116.",
    "docs/archive/CHANGELOG_0.8.md": ARCH,
    "packaging/android/app/build.gradle": "android {\n versionCode 801\n versionName '0.8.1'\n}",
    "src/core/Machine.cpp": "static constexpr uint16_t kStateVersion = 116;",
}
CMAKE, LOG, README, NOTES, ARCHIVE, APK, MACHINE = FILES


class VersionCases(unittest.TestCase):
    def verify(self, changes, valid=False):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            for name, body in {**FILES, **changes}.items():
                if body is not None:
                    path = root / name
                    path.parent.mkdir(parents=True, exist_ok=True)
                    path.write_text(body, encoding="utf-8")
            output = io.StringIO()
            with patch.multiple(cr, ROOT=root, CMAKE=root/CMAKE, CHANGELOG=root/LOG, README=root/README,
                                NOTES=(root/NOTES).parent, ARCHIVES=(root/ARCHIVE).parent), \
                    redirect_stderr(output), redirect_stdout(output):
                result = cr.main()
            self.assertEqual(result == 0, valid, output.getvalue())

    def hole(self, body, valid=False):
        self.assertEqual(cr.undocumented(["0.7.3"], body), [] if valid else ["0.7.3"])


def replace(name, before, *values):
    assert before in FILES[name]
    return [({name: FILES[name].replace(before, value)},) for value in values]


SKIP = cr.SKIPPED_TITLE
CASES = {
    "missing": [({name: None},) for name in FILES] + [({name: ""},) for name in (NOTES, README, MACHINE)],
    "dates": replace(LOG, "2027-01-01", "2027-13-01", "2027-00-01", "2027-02-29", "2027-1-1", "later")
             + replace(LOG, " (2027-01-01)", "")
             + replace(README, " (1 January 2027)", "", " (01 January 2027)", " (1 Jan 2027)", " (2 January 2027)"),
    "readme": replace(README, BANNER, "", f"{BANNER}\n{BANNER}", f"<!-- {BANNER} -->",
                      BANNER.replace("0.8.1.md", "0.8.0.md"), BANNER.replace("**0.8.1", "**0.8.0"),
                      BANNER.split(":")[0] + "\n\nOld [notes](docs/release-notes/0.8.1.md)")
              + replace(README, STATE, "", STATE + "\n" + STATE, STATE.replace("0.8.1", "0.8.0"))
              + replace(README, "# NeoST 0.8.1", "# NeoST 0.8.0"),
    "states": replace(MACHINE, "116", "115", "0", "116x")
              + replace(README, "v116", "v115", "v117", "v0")
              + replace(NOTES, "116", "115", "117", "0", "1167"),
    "cmake": replace(CMAKE, "0.8.1", "0.8.0", "0.8.2", "0.8", "0.8.1.2", "0.8.1beta", "0.08.1")
             + replace(CMAKE, "project", "# project", "subproject")
             + replace(LOG, CURRENT, CURRENT + "\n" + CURRENT, "Version courante : **0.8.2**"),
    "android": replace(APK, "801", "800", "81", "8010", "801x", "801.5")
               + replace(APK, "versionCode", "// versionCode", "versionCode 801\n versionCode")
               + replace(APK, "versionName", "// versionName", "versionName '0.8.1'\n versionName")
               + replace(APK, "0.8.1", "0.8.2"),
    "live": replace(LOG, TOP, TOP + "\n" + TOP, TOP + "\n## 0.8.2 — Future (2027-02-01)",
                    TOP + "\n## 0.8.0 — Doublon", "## 0.8.1.2 — Test (2027-01-01)",
                    "## 0.8.1-beta — Test (2027-01-01)", TOP + "\n## 0.8.2 — En préparation")
            + replace(LOG, AFTER, "## Après la 0.8.0", AFTER + "\n" + AFTER,
                      "## 0.8.1 — En préparation", "## 0.8.0 — En préparation"),
    "archive": replace(LOG, INDEX, "", INDEX + "\n" + INDEX, INDEX.replace("0.8.md", "0.9.md"),
                       INDEX.replace("0.8.0", "0.7.9"), "<!-- " + INDEX + " -->")
               + replace(LOG, cr.INDEX_TITLE, "### Versions archivées", "## Versions archivées anciennes")
               + replace(ARCHIVE, ARCH, ARCH + "\n" + ARCH, ARCH.replace("0.8.0", "0.8.0.1"),
                         ARCH.replace("0.8.0", "0.8.1")),
    "hole": [(f"{SKIP}\n{x}",) for x in ("0.7.30", "10.7.3", "0.7.3.1", "0.7.3beta", "<!-- 0.7.3 -->")]
            + [(f"{prefix}\n0.7.3",) for prefix in ("#" + SKIP, "Voir " + SKIP, SKIP + " ailleurs")]
            + [(SKIP + "\nLa 0.7.3.", True), (SKIP + "\n**0.7.3**", True)],
    "valid": [({}, True), ({LOG: FILES[LOG].replace(AFTER, "")}, True),
              ({LOG: FILES[LOG].replace(AFTER, "## 0.8.2 — En préparation")}, True),
              ({MACHINE: FILES[MACHINE].replace("116", "117")}, True),
              ({README: FILES[README].replace("v116", "v115"), NOTES: FILES[NOTES].replace("116", "115")}, True),
              ({CMAKE: "project(NeoST\n VERSION 0.8.1\n LANGUAGES CXX)"}, True),
              ({README: FILES[README].replace("Notes", "What's new")}, True),
              ({LOG: FILES[LOG].replace("#080", "")}, True),
              ({APK: "// versionName '0.8.0'\n" + FILES[APK]}, True),
              ({CMAKE: "# project(NeoST VERSION 0.8.0)\n" + FILES[CMAKE]}, True)],
}

for group, cases in CASES.items():
    for index, case in enumerate(cases, 1):
        def test(self, g=group, values=case):
            with self.subTest(case=values):
                (self.hole if g == "hole" else self.verify)(*values)

        setattr(VersionCases, f"test_{group}_{index:02}", test)

if __name__ == "__main__":
    unittest.main()
