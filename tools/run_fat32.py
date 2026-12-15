#!/usr/bin/env python3
"""Pilote FAT32 de TOS (Anders Granlund) sous EmuTOS, sur disque ACSI, SCSI et IDE.

Le disque porte une table MBR : C: en FAT16 (type $04) avec AUTO\\FAT32.PRG puis
AUTO\\FAT32TST.PRG, D: en FAT32 (type $0C, grappes d'un secteur, plus de 65525 grappes).
EmuTOS démarre sur C: [D] emutos bios/bios.c:826 @ 40060e29, donne une lettre à D: sans
savoir la lire [D] emutos bios/disk.c:798 @ 40060e29, et publie à $516 la table AHDI 3.00
que le pilote parcourt [D] emutos bios/blkdev.c:112-161 @ 40060e29. Le pilote lit D: par
Rwabs physique [D] agranlund/tos-fat32 src/hdd.c:75 @ 1d06006b, et choisit ses trappes
par _longframe [D] src/asm.S:194 @ 1d06006b. Citations d'EmuTOS lues sur son master ; les
ROM du dépôt peuvent être antérieures : le banc juge les leurs.

FAT32TST.PRG, assemblé ici, fait 15 appels GEMDOS du TOS émulé : lecture d'un fichier
posé par l'hôte, Dcreate, Fcreate et Fwrite de sa copie, Fsfirst, Frename, Fdelete, un
fichier de 128 Ko, Dfree, puis Pexec d'un programme posé sur D: (code de retour 42).
Aucun raccourci d'émulateur, ni NatFeats ni lecteur --gemdos : tout descend au disque par
le bus, et le programme tournerait tel quel sur la machine. Il affiche chaque étape
(Cconws) et écrit C:\\RESULT.TXT : étape atteinte (0 = succès) et résultat de l'appel
fautif. Après un nombre fixe de trames, l'hôte relit ce fichier, puis D: par mtools, et
contrôle le volume par fsck.

Témoin : le même disque sans FAT32.PRG doit échouer à l'étape 1 (EmuTOS ne lit pas le
FAT32). Bus : ACSI du ST (68000, trappes à trame courte) et du TT, SCSI du TT et du
Falcon, IDE du Falcon (68030, trame longue : _longframe à $59E). L'image est en ordre
disque, comme une carte formatée sur PC ; sur l'IDE du Falcon, EmuTOS voit la signature MBR
inversée et inverse les octets [D] emutos bios/disk.c:582 et :867 @ 40060e29.

Le pilote est GPL-2.0+ : il est téléchargé à l'épingle, jamais versionné ici.
Sortie 77 (SKIP) si mtools manque ou si le pilote est introuvable.
"""
import argparse
import hashlib
import shutil
import struct
import subprocess
import sys
import tempfile
import urllib.request
from pathlib import Path

from steem_timing import Asm

ROOT = Path(__file__).resolve().parents[1]
HEADLESS = ROOT / "build" / ("neost-headless.exe" if sys.platform == "win32" else "neost-headless")
EXIT_SKIPPED = 77

DRIVER_COMMIT = "1d06006b0019a8a530c7baf82eee1c24251aabc4"
DRIVER_URL = f"https://raw.githubusercontent.com/agranlund/tos-fat32/{DRIVER_COMMIT}/fat32.prg"
DRIVER_SHA256 = "f454d1892678b7e6c12fba78fad94e08a804ad0c0bb7bcb7c884e94020978445"
DRIVER_CACHE = ROOT / "build" / "fat32" / "fat32.prg"

SECTOR = 512
C_START, C_SECTORS = 2048, 16384           # 8 Mo, FAT16 à grappes d'un secteur
D_START = C_START + C_SECTORS
D_SECTORS = 81920                          # 40 Mo : 80627 grappes, au-delà de 65525
BIG_CHUNKS = 32                            # 32 écritures de 4096 octets
HOST_TEXT = b"".join(b"NeoST FAT32 line %04d: the quick brown fox jumps over the lazy dog\r\n" % i
                     for i in range(40))   # 2,8 Ko : six grappes
CHILD_CODE = 42
PROGRAM_BLOCK = 0x4000                     # page de base + code + tampon + pile
RESULT_LEN = 36                            # « FAT32TST step XXXXXXXX d0 XXXXXXXX\r\n »

# Une configuration par bus. L'image est en ordre disque, comme une carte formatée sur PC :
# sur l'IDE du Falcon, EmuTOS voit la signature MBR inversée et inverse les octets.
CONFIGS = {
    "st-acsi": ["roms/etos192uk.img", "--machine", "st", "--acsi"],
    "tt-acsi": ["roms/etos512uk.img", "--machine", "tt", "--acsi"],
    "tt-scsi": ["roms/etos512uk.img", "--machine", "tt", "--scsi"],
    "falcon-ide": ["roms/etos512uk.img", "--machine", "falcon", "--ide"],
    "falcon-scsi": ["roms/etos512uk.img", "--machine", "falcon", "--scsi"],
}
FRAMES = 1500


def skip(reason):
    print(f"SKIP fat32: {reason}", flush=True)
    sys.exit(EXIT_SKIPPED)


def driver(explicit):
    """FAT32.PRG à l'épingle : fichier donné, cache de build/, sinon téléchargement."""
    if explicit:
        data = explicit.read_bytes()
    elif DRIVER_CACHE.exists():
        data = DRIVER_CACHE.read_bytes()
    else:
        try:
            with urllib.request.urlopen(DRIVER_URL, timeout=60) as reply:
                data = reply.read()
        except OSError as error:
            skip(f"driver download failed ({error})")
        DRIVER_CACHE.parent.mkdir(parents=True, exist_ok=True)
        DRIVER_CACHE.write_bytes(data)
    digest = hashlib.sha256(data).hexdigest()
    if digest != DRIVER_SHA256:
        raise ValueError(f"Unexpected FAT32.PRG: sha256 {digest}")
    return data


def prg(words):
    """PRG sans relocation : le code n'adresse que relativement au PC."""
    text = b"".join(struct.pack(">H", w) for w in words)
    return struct.pack(">HI", 0x601A, len(text)) + bytes(16) + bytes(6) + text + bytes(4)


def test_program():
    a = Asm()
    texts = {}

    def string(name, text):
        texts[name] = text

    def say(name, text):
        string(name, f"fat32: {text}\r\n")
        a.pcrel(0x41FA, name)                             # lea texte(pc),a0
        a.pcrel(0x6100, "say")                            # bsr.w say

    def check(step, test, opcode):
        # moveq pose les codes de condition : l'étape d'abord, le test ensuite.
        a.w(0x7600 | step, *test)                         # moveq #étape,d3 ; test
        a.pcrel(opcode, "fail")                           # bcc.w fail

    def path(name, text):
        string(name, text)
        a.pcrel(0x487A, name)                             # pea chemin(pc)

    # Mshrink au bloc du programme, pile comprise : sans lui, le programme garde toute
    # la mémoire libre et le Pexec de l'étape 14 rend ENSMEM.
    a.w(0x2A6F, 4)                                        # movea.l 4(sp),a5 (page de base)
    a.pcrel(0x4FFA, "stacktop")                           # lea stacktop(pc),sp
    a.w(0x2F3C, 0, PROGRAM_BLOCK, 0x2F0D, 0x4267, 0x3F3C, 0x4A, 0x4E41, 0x4FEF, 12)

    # 1-3 : lire D:\HOST.TXT, posé par l'hôte.
    say("t1", "open D:\\HOST.TXT")
    a.w(0x3F3C, 0); path("p_host", "D:\\HOST.TXT"); a.w(0x3F3C, 0x3D, 0x4E41, 0x508F)
    check(1, [0x4A80], 0x6B00)                       # tst.l d0 ; bmi
    a.w(0x3800)                                           # move.w d0,d4
    say("t2", "read")
    a.pcrel(0x487A, "buf"); a.w(0x2F3C, 0, 4096, 0x3F04, 0x3F3C, 0x3F, 0x4E41, 0x4FEF, 12)
    check(2, [0x4A80], 0x6F00)                       # tst.l d0 ; ble
    a.w(0x2A00)                                           # move.l d0,d5
    say("t3", "close")
    a.w(0x3F04, 0x3F3C, 0x3E, 0x4E41, 0x588F); check(3, [0x4A80], 0x6600)
    # 4-7 : D:\NEOST\COPY.TXT, copie du fichier lu.
    say("t4", "Dcreate D:\\NEOST")
    path("p_dir", "D:\\NEOST"); a.w(0x3F3C, 0x39, 0x4E41, 0x5C8F); check(4, [0x4A80], 0x6600)
    say("t5", "Fcreate D:\\NEOST\\COPY.TXT")
    a.w(0x3F3C, 0); path("p_copy", "D:\\NEOST\\COPY.TXT"); a.w(0x3F3C, 0x3C, 0x4E41, 0x508F)
    check(5, [0x4A80], 0x6B00); a.w(0x3800)
    say("t6", "write the copy")
    a.pcrel(0x487A, "buf"); a.w(0x2F05, 0x3F04, 0x3F3C, 0x40, 0x4E41, 0x4FEF, 12)
    check(6, [0xB085], 0x6600)                       # cmp.l d5,d0 ; bne
    say("t7", "close the copy")
    a.w(0x3F04, 0x3F3C, 0x3E, 0x4E41, 0x588F); check(7, [0x4A80], 0x6600)
    # 8 : Fsfirst rend la taille écrite.
    say("t8", "Fsfirst D:\\NEOST\\COPY.TXT")
    a.w(0x3F3C, 0x2F, 0x4E41, 0x548F, 0x2840)             # Fgetdta ; movea.l d0,a4
    a.w(0x3F3C, 0); a.pcrel(0x487A, "p_copy"); a.w(0x3F3C, 0x4E, 0x4E41, 0x508F)
    check(8, [0x4A80], 0x6600)
    check(8, [0x202C, 26, 0xB085], 0x6600)           # move.l 26(a4),d0 ; cmp.l d5,d0
    # 9 : Frename.
    say("t9", "Frename COPY.TXT to RENAMED.TXT")
    path("p_renamed", "D:\\NEOST\\RENAMED.TXT"); a.pcrel(0x487A, "p_copy")
    a.w(0x3F3C, 0, 0x3F3C, 0x56, 0x4E41, 0x4FEF, 12); check(9, [0x4A80], 0x6600)
    # 10 : Fdelete d'un fichier posé par l'hôte.
    say("t10", "Fdelete D:\\DELME.TXT")
    path("p_delme", "D:\\DELME.TXT"); a.w(0x3F3C, 0x41, 0x4E41, 0x5C8F); check(10, [0x4A80], 0x6600)
    # 11-12 : D:\BIG.BIN, 32 fois 4096 octets 00..FF.
    say("t11", "write D:\\BIG.BIN (128 KB)")
    a.pcrel(0x41FA, "buf"); a.w(0x343C, 4095, 0x7200)     # lea buf(pc),a0 ; move.w #4095,d2 ; moveq #0,d1
    a.label("fill"); a.w(0x10C1, 0x5201); a.dbra(2, "fill")
    a.w(0x3F3C, 0); path("p_big", "D:\\BIG.BIN"); a.w(0x3F3C, 0x3C, 0x4E41, 0x508F)
    check(11, [0x4A80], 0x6B00); a.w(0x3800)
    a.w(0x3A3C, BIG_CHUNKS - 1)                           # move.w #31,d5
    a.label("big")
    a.pcrel(0x487A, "buf"); a.w(0x2F3C, 0, 4096, 0x3F04, 0x3F3C, 0x40, 0x4E41, 0x4FEF, 12)
    check(11, [0x0C80, 0, 4096], 0x6600)             # cmp.l #4096,d0 ; bne
    a.dbra(5, "big")
    say("t12", "close D:\\BIG.BIN")
    a.w(0x3F04, 0x3F3C, 0x3E, 0x4E41, 0x588F); check(12, [0x4A80], 0x6600)
    # 13 : Dfree de D: (lecteur 4), grappes libres non nulles.
    say("t13", "Dfree D:")
    a.w(0x3F3C, 4); a.pcrel(0x487A, "buf"); a.w(0x3F3C, 0x36, 0x4E41, 0x508F); check(13, [0x4A80], 0x6600)
    a.w(0x760D); a.pcrel(0x203A, "buf"); a.pcrel(0x6700, "fail")   # moveq #13,d3 ; move.l buf(pc),d0 ; beq
    # 14 : Pexec d'un programme posé sur D:.
    say("t14", "Pexec D:\\CHILD.PRG")
    a.w(0x42A7); a.pcrel(0x487A, "cmd"); path("p_child", "D:\\CHILD.PRG")
    a.w(0x3F3C, 0, 0x3F3C, 0x4B, 0x4E41, 0x4FEF, 16)
    check(14, [0x0C80, 0, CHILD_CODE], 0x6600)
    say("t15", "all steps passed")
    a.w(0x7600, 0x7000)                                   # moveq #0,d3 ; moveq #0,d0
    # Fin : d3 = étape (0 = succès), d0 = résultat de l'appel fautif. Le compte rendu va à
    # l'écran (Cconws) et dans C:\RESULT.TXT, relu par l'hôte : rien que GEMDOS.
    a.label("fail")
    a.w(0x2C00, 0x2203)                                   # move.l d0,d6 ; move.l d3,d1
    a.pcrel(0x41FA, "hexstep"); a.pcrel(0x6100, "hex8")
    a.w(0x2206)                                           # move.l d6,d1
    a.pcrel(0x41FA, "hexd0"); a.pcrel(0x6100, "hex8")
    a.pcrel(0x41FA, "result"); a.pcrel(0x6100, "say")
    a.w(0x3F3C, 0); path("p_result", "C:\\RESULT.TXT"); a.w(0x3F3C, 0x3C, 0x4E41, 0x508F)
    a.w(0x4A80); a.pcrel(0x6B00, "done"); a.w(0x3800)     # tst.l d0 ; bmi.w done ; move.w d0,d4
    a.pcrel(0x487A, "result"); a.w(0x2F3C, 0, RESULT_LEN, 0x3F04, 0x3F3C, 0x40, 0x4E41, 0x4FEF, 12)
    a.w(0x3F04, 0x3F3C, 0x3E, 0x4E41, 0x588F)             # Fclose
    a.label("done")
    a.w(0x3F03, 0x3F3C, 0x4C, 0x4E41)                     # Pterm(d3)
    # hex8 : d1 en 8 chiffres hexadécimaux vers (a0).
    a.label("hex8")
    a.w(0x7407); a.pcrel(0x43FA, "hexchars")              # moveq #7,d2 ; lea hexchars(pc),a1
    a.label("hex")
    a.w(0xE999, 0x7A0F, 0xCA01, 0x10F1, 0x5000)           # rol.l #4,d1 ; moveq #15,d5 ; and.b d1,d5 ; move.b 0(a1,d5.w),(a0)+
    a.dbra(2, "hex")
    a.w(0x4E75)
    a.label("say")
    a.w(0x2F08, 0x3F3C, 9, 0x4E41, 0x5C8F, 0x4E75)        # Cconws(a0) ; rts
    a.label("cmd"); a.w(0)                                # ligne de commande vide
    a.label("result"); a.w(*struct.unpack(">7H", b"FAT32TST step "))
    a.label("hexstep"); a.w(*struct.unpack(">6H", b"00000000 d0 "))
    a.label("hexd0"); a.w(*struct.unpack(">6H", b"00000000\r\n\0\0"))
    a.label("hexchars"); a.w(*struct.unpack(">8H", b"0123456789ABCDEF"))
    for name, text in texts.items():
        data = text.encode("ascii") + b"\0"
        data += b"\0" * (len(data) & 1)
        a.label(name)
        a.w(*struct.unpack(f">{len(data) // 2}H", data))
    a.label("buf"); a.w(*[0] * 2048)
    a.w(*[0] * 512); a.label("stacktop")                  # pile de 1 Ko
    words = a.finish()
    assert 0x100 + 2 * len(words) <= PROGRAM_BLOCK
    return prg(words)


def child_program():
    return prg([0x3F3C, CHILD_CODE, 0x3F3C, 0x4C, 0x4E41])   # Pterm(42)


def mtools(*args, data=None):
    return subprocess.run(args, input=data, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                          check=True).stdout


def put(image, name, data, work):
    src = work / "put.tmp"
    src.write_bytes(data)
    mtools("mcopy", "-o", "-i", str(image), str(src), "::" + name)


def mbr():
    sector = bytearray(SECTOR)
    for slot, (kind, start, count) in enumerate(((0x04, C_START, C_SECTORS), (0x0C, D_START, D_SECTORS))):
        at = 0x1BE + 16 * slot
        sector[at + 4] = kind
        struct.pack_into("<II", sector, at + 8, start, count)
    sector[0x1BE] = 0x80                                  # C: active
    sector[510:512] = b"\x55\xAA"
    return bytes(sector)


def build_disk(work, with_driver, fat32_prg):
    c, d = work / "c.img", work / "d.img"
    for part, sectors in ((c, C_SECTORS), (d, D_SECTORS)):
        with part.open("wb") as f:
            f.truncate(sectors * SECTOR)
    mtools("mformat", "-i", str(c), "-T", str(C_SECTORS), "-h", "16", "-s", "32",
           "-H", str(C_START), "-c", "1", "-v", "NEOSTC", "::")
    mtools("mformat", "-i", str(d), "-F", "-T", str(D_SECTORS), "-h", "16", "-s", "32",
           "-H", str(D_START), "-c", "1", "-v", "NEOST32", "::")
    mtools("mmd", "-i", str(c), "::AUTO")
    # AUTO s'exécute dans l'ordre du répertoire : le pilote d'abord.
    if with_driver:
        put(c, "AUTO/FAT32.PRG", fat32_prg, work)
    put(c, "AUTO/FAT32TST.PRG", test_program(), work)
    put(d, "HOST.TXT", HOST_TEXT, work)
    put(d, "DELME.TXT", b"delete me\r\n", work)
    put(d, "CHILD.PRG", child_program(), work)
    disk = work / ("disk.img" if with_driver else "control.img")
    with disk.open("wb") as out:
        out.write(mbr())
        out.write(bytes((C_START - 1) * SECTOR))
        for part in (c, d):
            out.write(part.read_bytes())
            part.unlink()
    return disk


def run(config, disk, work):
    """Compte rendu de FAT32TST.PRG, lu dans C:\\RESULT.TXT : (étape, d0) ou None."""
    rom, *args = CONFIGS[config]
    shot = work / f"{config}.ppm"
    process = subprocess.run([HEADLESS, ROOT / rom, *args, disk, "--no-disk",
                              "--frames", str(FRAMES), "--screenshot", shot],
                             cwd=work, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=600)
    log = process.stdout.decode("latin1")
    try:
        text = mtools("mtype", "-i", f"{disk}@@{C_START * SECTOR}", "::RESULT.TXT").decode("latin1")
    except subprocess.CalledProcessError:
        return None, f"no C:\\RESULT.TXT after {FRAMES} frames (screen: {shot.name})\n{log[-1200:]}"
    words = text.split()
    if len(words) != 5 or words[:2] != ["FAT32TST", "step"] or words[3] != "d0":
        return None, f"unreadable C:\\RESULT.TXT: {text!r}"
    step, d0 = int(words[2], 16), int(words[4], 16)
    d0 -= (d0 & 0x80000000) << 1
    return step, f"step {step}, d0 = {d0}"


def read_back(disk):
    image = f"{disk}@@{D_START * SECTOR}"
    files = {}
    for name in ("NEOST/RENAMED.TXT", "BIG.BIN", "HOST.TXT"):
        files[name] = mtools("mtype", "-i", image, "::" + name)
    listing = mtools("mdir", "-b", "-i", image, "::/").decode("latin1")
    return files, listing


def fsck(disk, work):
    """Contrôle du volume FAT32 extrait : fsck_msdos (macOS) ou fsck.fat (Linux)."""
    tool = shutil.which("fsck_msdos") or shutil.which("fsck.fat")
    if not tool:
        return "fsck not available"
    part = work / "d.check"
    with disk.open("rb") as f:
        f.seek(D_START * SECTOR)
        part.write_bytes(f.read(D_SECTORS * SECTOR))
    process = subprocess.run([tool, "-n", str(part)], stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    part.unlink()
    text = process.stdout.decode("latin1")
    if process.returncode:
        raise RuntimeError(f"{Path(tool).name} rejects the FAT32 volume:\n{text}")
    return f"{Path(tool).name} clean"


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--driver", type=Path, help="FAT32.PRG (sha256 checked); default: download")
    parser.add_argument("--configs", default=",".join(CONFIGS), help="among " + ", ".join(CONFIGS))
    parser.add_argument("--keep", type=Path, help="keep the disk images in this folder")
    args = parser.parse_args()
    if not HEADLESS.exists():
        skip("neost-headless not built")
    if not all(shutil.which(tool) for tool in ("mformat", "mcopy", "mtype", "mmd", "mdir")):
        skip("mtools not installed")
    fat32_prg = driver(args.driver)
    failures = 0
    with tempfile.TemporaryDirectory() as temp:
        work = Path(temp)
        if args.keep:
            work = args.keep.resolve()
            work.mkdir(parents=True, exist_ok=True)
        for config in args.configs.split(","):
            control = build_disk(work, False, fat32_prg)
            step, detail = run(config, control, work)
            control.unlink()
            if step != 1:
                failures += 1
                print(f"FAIL fat32 {config} control: {detail}; expected step 1 without the driver")
                continue
            print(f"PASS fat32 {config} control: EmuTOS alone stops at step 1 ({detail})", flush=True)
            disk = build_disk(work, True, fat32_prg)
            step, detail = run(config, disk, work)
            if step != 0:
                failures += 1
                print(f"FAIL fat32 {config}: {detail}")
                continue
            files, listing = read_back(disk)
            pattern = bytes(range(256)) * 16 * BIG_CHUNKS
            problems = []
            if files["NEOST/RENAMED.TXT"] != HOST_TEXT:
                problems.append("NEOST/RENAMED.TXT differs from HOST.TXT")
            if files["BIG.BIN"] != pattern:
                problems.append(f"BIG.BIN: {len(files['BIG.BIN'])} bytes, contents differ")
            names = {line.strip().upper() for line in listing.splitlines()}
            if any(name.endswith("DELME.TXT") for name in names):
                problems.append("DELME.TXT still present")
            try:
                mtools("mtype", "-i", f"{disk}@@{D_START * SECTOR}", "::NEOST/COPY.TXT")
                problems.append("NEOST/COPY.TXT still present after Frename")
            except subprocess.CalledProcessError:
                pass
            verdict = fsck(disk, work)
            if not args.keep:
                disk.unlink()
            if problems:
                failures += 1
                print(f"FAIL fat32 {config}: " + "; ".join(problems))
                continue
            print(f"PASS fat32 {config}: 15 GEMDOS steps through FAT32.PRG, host read-back OK, {verdict}",
                  flush=True)
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
