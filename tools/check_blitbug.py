#!/usr/bin/env python3
"""Compare la polarité GPIP3 de quatre cartes au verdict du BLITBUG original."""
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
ARCHIVE = ROOT / "extern/datasheets/atari-forum/05-BLITTST-BLITBUG/p506829/BLITBUG.zip"
SHA256 = "45716f7b9c863a4fe08b91fe666c3f9e1b0ff70e3949899a3d685f3ed313ffeb"


def measure(program, machine, integrated):
    with tempfile.TemporaryDirectory(prefix="neost-blitbug-") as tmp:
        drive = Path(tmp) / "C"
        drive.mkdir()
        (drive / "BLITBUG.PRG").write_bytes(program)
        dump = Path(tmp) / "ram.bin"
        subprocess.run([ROOT / "build/neost-headless", ROOT / "roms/etos256uk.img",
                        "--machine", machine, "--mem", "4m", "--no-disk", "--gemdos", drive,
                        "--auto", r"C:\BLITBUG.PRG", "--frames", "800",
                        "--dump-at", "799", "0", "4194304", dump],
                       env=dict(os.environ, NEOST_C302183=str(int(integrated))),
                       check=True, timeout=120, stdout=subprocess.DEVNULL)
        ram = dump.read_bytes()
    # La dernière chaîne du programme précède immédiatement la BSS (BLITBUG.S).
    # Vérifier la basepage GEMDOS pour écarter une copie restée dans un tampon.
    text, data = struct.unpack_from(">II", program, 2)
    end = 28 + text + data
    marker = program[end - 64:end]
    pos = ram.find(marker)
    while pos >= 0:
        bss = pos + len(marker)
        base = bss - text - data - 256
        if base >= 0 and struct.unpack_from(">I", ram, base + 24)[0] == bss:
            return struct.unpack_from(">Bx4H", ram, bss)
        pos = ram.find(marker, pos + 1)
    raise RuntimeError("BLITBUG basepage not found")


def main():
    if not ARCHIVE.exists() or hashlib.sha256(ARCHIVE.read_bytes()).hexdigest() != SHA256:
        raise SystemExit(f"Missing or unexpected archive: {ARCHIVE}")
    with zipfile.ZipFile(ARCHIVE) as archive:
        program = archive.read("BLITBUG.PRG")
    failures = 0
    for model in ("ste", "megaste"):
        for integrated in (False, True):
            ddr, before, high, low, after = measure(program, model, integrated)
            # BLITBUG.S, lignes 83–104 : majorité stricte pendant BUSY.
            ok = not (ddr & 8) and before == after == 200 * integrated and (
                low > high if integrated else high > low)
            print(f"{model} integrated={int(integrated)} GPIP3 high: {before}/200 "
                  f"{high}/{high + low} {after}/200 {'OK' if ok else 'FAIL'}")
            failures += not ok
    return int(bool(failures))


if __name__ == "__main__":
    raise SystemExit(main())
