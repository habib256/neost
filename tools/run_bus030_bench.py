#!/usr/bin/env python3
"""Banc des cycles de bus du 68030 (Falcon, TT) : boucles chronométrées par la VBL.

Rejoue les tableaux de docs/FALCON_BRINGUP.md et docs/TT_BRINGUP.md § « Cycles de bus du
68030 ». Deux programmes forgés ici, lancés par le disque GEMDOS hôte (--gemdos/--auto) :

  BUS030.PRG    boucles de mesure ; chacune compte ses tours pendant 8 VBL, CACR posé
                explicitement ($3919 caches, $0019 sans cache de données, $0808 sans cache),
                résultat en $600 + 4 × i, « DONE » en $67C.
  ENTRACTE.PRG  la boucle de calibrage de la démo Entracte (EXA, 1996), copiée mot pour mot
                de son code dépacké ($1F400-$1F44B) : MFP coupé (IERA = IERB = 0), MMU
                coupée, `tst.w $468.w / bne.w / addq.w / bra.b` compté d'une VBL à la
                suivante, caches I et D actifs (CACR $3111, comme la démo en $1F2C2), routine
                alignée sur 16 octets comme en $1F400. La démo tourne sur un Falcon de série
                avec moniteur RGB (sa notice) et rend la main hors de 16 641-16 896 tours
                ($4100 < D0 ≤ $4200) : c'est le contrat du fer, grade [C] (logiciel réel).

Horloges par tour = durée de la trame (cycles de l'ordonnanceur à 8 MHz, ligne « frame
length » de neost-headless) × horloges du 68030 par cycle (2 au Falcon à 16 MHz, 4 au TT)
÷ tours par trame.

  python3 tools/run_bus030_bench.py                    # Falcon (TOS 4.04) et TT (TOS 3.06)
  python3 tools/run_bus030_bench.py --only entracte    # le seul juge chiffré venu du fer
  python3 tools/run_bus030_bench.py --only dsp-widths  # registre ↔ port, 8/16/32 bits, EmuTOS
  python3 tools/run_bus030_bench.py --machine tt

Code 0 si Entracte tombe dans sa fenêtre et que chaque banc a fini ; 1 sinon ; 77 sans
aucune ROM utilisable. Les TOS Atari sont privés : sans tos404.img, le Falcon passe par
EmuTOS 512 Kio (versionné), en RGB 50 Hz par la NVRAM.
"""
import argparse
import os
import re
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HEADLESS = ROOT / "build" / ("neost-headless.exe" if sys.platform == "win32" else "neost-headless")
ROMS = ROOT / "roms"

ENTRACTE_MIN, ENTRACTE_MAX = 0x4101, 0x4200     # [C] Entracte $1F2DA-$1F2E6 : bgt/ble


def w(*ws):
    return b"".join(struct.pack(">H", x & 0xFFFF) for x in ws)


SUPER = w(0x42A7, 0x3F3C, 0x0020, 0x4E41, 0x5C8F)   # Super(0)

# (nom, corps de boucle, caches) ; 'on' = CACR $3919, 'nodc' = $0019, 'off' = $0808.
# a0 = $700 et a1 = $710 (ST-RAM), a2 = $E00000 (ROM), a3/a4 = tampon du programme
# (TT-RAM sur TT : drapeaux de l'en-tête).
CASES = [
    ("empty",    b"",                    "on",   "vide (tout en cache)"),
    ("nop8",     w(*[0x4E71] * 8),       "on",   "8 x nop"),
    ("ram_ml",   w(0x2290),              "on",   "move.l (a0),(a1) en ST-RAM"),
    ("ram_rw4",  w(*[0x3410] * 4),       "nodc", "4 x move.w (a0),d2, sans cache D"),
    ("ram_rl4",  w(*[0x2410] * 4),       "nodc", "4 x move.l (a0),d2, sans cache D"),
    ("dc_rw4",   w(*[0x3410] * 4),       "on",   "4 x move.w (a0),d2, cache D touché"),
    ("dc_rl4",   w(*[0x2410] * 4),       "on",   "4 x move.l (a0),d2, cache D touché"),
    ("ram_wl4",  w(*[0x2282] * 4),       "on",   "4 x move.l d2,(a1)"),
    ("ram_ww4",  w(*[0x3282] * 4),       "on",   "4 x move.w d2,(a1)"),
    ("rom_rw4",  w(*[0x3412] * 4),       "nodc", "4 x move.w (a2),d2 en ROM"),
    ("rom_rl4",  w(*[0x2412] * 4),       "nodc", "4 x move.l (a2),d2 en ROM"),
    ("io_pal",   w(0x31C2, 0x8240),      "on",   "move.w d2,$ffff8240.w"),
    ("io_mfp",   w(0x1438, 0xFA01),      "on",   "move.b $fffffa01.w,d2"),
    ("io_psg",   w(0x1438, 0x8800),      "on",   "move.b $ffff8800.w,d2"),
    ("empty_nc", b"",                    "off",  "vide, sans aucun cache"),
    ("nop8_nc",  w(*[0x4E71] * 8),       "off",  "8 x nop, sans aucun cache"),
    ("fram_ml",  w(0x2893),              "on",   "move.l (a3),(a4), tampon du programme"),
    ("fram_rl4", w(*[0x2413] * 4),       "nodc", "4 x move.l (a3),d2, tampon, sans cache D"),
    ("dsp_isr",  w(0x1438, 0xA202),      "on",   "move.b $ffffa202.w,d2 (port hôte du DSP)"),
]
# Comparer les sources à destination et déroulage identiques. Repartir de la même adresse alignée sur 256
# à chaque tour : 32 octets tiennent dans le cache D, hors de la ligne du compteur VBL.
# Même MOVEA de préparation dans les témoins et dans le cas registre.
for name, opcode, cache, source in (
    ("dsp_ctl_i", None, "nodc", "témoin, cache I"),
    ("dsp_ctl_d", None, "on",   "témoin, caches I+D"),
    ("dsp_reg_i", 0x3A82, "nodc", "D2, cache I"),
    ("dsp_reg_d", 0x3A82, "on",   "D2, caches I+D"),
    ("dsp_ram",   0x3A9E, "nodc", "(A6)+ en ST-RAM, cache I"),
    ("dsp_cache", 0x3A9E, "on",   "(A6)+ dans le cache D chaud"),
):
    body = w(0x2C48)  # movea.l a0,a6
    if opcode is not None:
        body += w(*[opcode] * 16)
    CASES.append((name, body, cache, source))
# Flux séquentiel : 32 octets par tour dans un tampon de 1 Kio (> cache D du 030).
# LEA (A0,D3.W),A6 ; ADDI.W #32,D3 ; ANDI.W #$3E0,D3. Même coût dans le témoin.
stream_pointer = w(0x4DF0, 0x3000, 0x0643, 32, 0x0243, 0x03E0)
CASES.extend([
    ("dsp_ctl_s", stream_pointer, "on", "témoin du tampon circulaire, caches I+D"),
    ("dsp_ctl_n", stream_pointer, "nodc", "témoin du tampon circulaire, cache I"),
    ("dsp_flux_i", stream_pointer + w(*[0x3A9E] * 16), "nodc", "(A6)+ en flux, cache I"),
    ("dsp_stream", stream_pointer + w(*[0x3A9E] * 16), "on", "(A6)+ en flux, caches I+D"),
])
CACR = {"on": 0x3919, "nodc": 0x0019, "off": 0x0808}


def prg(text, ttram=False):
    """En-tête GEMDOS $601A ; drapeaux 7 (chargement, Malloc et pile en TT-RAM) si ttram."""
    while len(text) % 4:
        text += b"\0"
    head = struct.pack(">HIIIIIIH", 0x601A, len(text), 0, 0, 0, 0, 7 if ttram else 0, 0)
    return head + bytes(text) + b"\0\0\0\0"


def dsp_width_cases():
    # Même adresse de fin (TXL/RXL). L'adresse de début et le compteur de VBL
    # sont aussi préparés dans le témoin. Seul le cache d'instructions est actif.
    cases = []
    for width, start, read, write in [(8, 0xA207, 0x1415, 0x1A82),
                                      (16, 0xA206, 0x3415, 0x3A82),
                                      (32, 0xA204, 0x2415, 0x2A82)]:
        pointer = w(0x4BF8, start)
        for label, opcode in [('ctl', None), ('read', read), ('write', write)]:
            body = pointer if opcode is None else pointer + w(*[opcode] * 16)
            cases.append((f'{label}{width}', body, 'nodc', f'{label} {width} bits'))
    return cases


def bus030_prg(tt, widths=False):
    cases = [c for c in CASES if not (tt and c[0].startswith("dsp"))]
    if widths:
        cases = dsp_width_cases()
    assert len(cases) * 4 <= 0x7C  # réserver $67C au témoin DONE
    code = bytearray(SUPER)
    code += w(0x4238, 0xFA07, 0x4238, 0xFA09)            # MFP : IERA = IERB = 0
    if widths:
        # PMMU coupée dans les deux émulateurs ; le cache D reste coupé durant les accès au port.
        code += w(0x42A7, 0xF017, 0x4000, 0x588F)        # clr.l -(sp) ; pmove (sp),tc ; addq.l #4,sp
    code += w(0x4E7A, 0x7002)                            # movec cacr,d7
    code += w(0x41F8, 0x0700, 0x43F8, 0x0710)            # lea $700.w,a0 ; lea $710.w,a1
    code += w(0x45F9, 0x00E0, 0x0000)                    # lea $e00000,a2
    buf_fix = len(code) + 2
    code += w(0x47FA, 0)                                 # lea buf(pc),a3 (corrigé plus bas)
    code += w(0x200B, 0x5680, 0x0240, 0xFFFC, 0x2640)    # a3 aligné sur 4
    code += w(0x49EB, 0x0010)                            # lea 16(a3),a4
    for i, (name, body, cache, _) in enumerate(cases):
        if name == "dsp_ctl_i":
            code += w(0x200B, 0x0680, 0, 255, 0x0280, 0xFFFF, 0xFF00, 0x2040)  # a0 = tampon aligné sur 256
            code += w(0x7600)                            # moveq #0,d3 (position du flux)
            code += w(0x4BF8, 0xA206)                    # lea $ffffa206.w,a5 (TXM/TXL)
        code += w(0x203C, 0, CACR[cache], 0x4E7B, 0x0002)  # move.l #cacr,d0 ; movec d0,cacr
        code += w(0x2238, 0x0466)                        # move.l $466.w,d1
        code += w(0xB2B8, 0x0466, 0x67FA)                # w: cmp.l $466.w,d1 ; beq w
        code += w(0x2238, 0x0466, 0x5081, 0x7000)        # move.l $466,d1 ; addq.l #8,d1 ; moveq #0,d0
        loop = len(code)
        code += body
        code += w(0x5280, 0xB2B8, 0x0466)                # addq.l #1,d0 ; cmp.l $466.w,d1
        disp = loop - (len(code) + 2)
        assert -128 <= disp < 0
        code += w(0x6600 | (disp & 0xFF))                # bne loop
        code += w(0x21C0, 0x0600 + 4 * i)                # move.l d0,$600+4i.w
    code += w(0x2007, 0x0080, 0x0000, 0x0808, 0x4E7B, 0x0002)   # CACR d'origine, vidé
    code += w(0x21FC, 0x444F, 0x4E45, 0x067C)            # move.l #'DONE',$67c.w
    code += w(0x60FE)                                    # bra *
    while len(code) % 4:
        code += b"\0"
    struct.pack_into(">h", code, buf_fix, len(code) - buf_fix)
    code += bytes(64 if tt else 1024 + 255)
    return prg(code, ttram=tt), cases


# Code d'Entracte en $1F400-$1F44B (relu sur le programme dépacké, TOS 4.04, trame 1553).
ENTRACTE_ROUTINE = [
    0x2F38, 0xFA06,          # move.l $fffffa06.w,-(sp)
    0x41F8, 0xFA07,          # lea $fffffa07.w,a0
    0x7000,                  # moveq #0,d0
    0x0188, 0x0000,          # movep.w d0,0(a0)       : IERA = IERB = 0
    0x41F8, 0x0080,          # lea $80.w,a0
    0xF010, 0x4200,          # pmove tc,(a0)
    0x0210, 0x007F,          # andi.b #$7f,(a0)       : TC.E = 0
    0xF010, 0x4000,          # pmove (a0),tc
    0x4278, 0x0468,          # clr.w $468.w
    0x4A78, 0x0468,          # tst.w $468.w
    0x67FA,                  # beq.s *-4              : attend une VBL
    0x4278, 0x0468,          # clr.w $468.w
    0x7000,                  # moveq #0,d0
    0x4A78, 0x0468,          # loop: tst.w $468.w     ($1F42E)
    0x6600, 0x0006,          # bne.w fin
    0x5240,                  # addq.w #1,d0
    0x60F4,                  # bra.s loop
    0x41F8, 0x0080,          # fin: lea $80.w,a0
    0x0010, 0x0080,          # ori.b #$80,(a0)
    0xF010, 0x4000,          # pmove (a0),tc
    0x21DF, 0xFA06,          # move.l (sp)+,$fffffa06.w
    0x4E75,                  # rts
]


def entracte_prg():
    """Copie la routine sur une adresse multiple de 16 (comme $1F400), vide les caches, pose
    CACR = $3111 comme la démo, appelle la routine ; D0 en $600, « DONE » en $604."""
    n = len(ENTRACTE_ROUTINE)
    code = bytearray(SUPER)
    fix_buf = len(code) + 2
    code += w(0x43FA, 0)                                 # lea buf(pc),a1 (corrigé)
    code += w(0x2009, 0x0680, 0x0000, 0x000F,            # move.l a1,d0 ; add.l #15,d0
              0x0280, 0xFFFF, 0xFFF0, 0x2240)            # and.l #-16,d0 ; movea.l d0,a1
    code += w(0x2449)                                    # movea.l a1,a2
    fix_src = len(code) + 2
    code += w(0x41FA, 0)                                 # lea routine(pc),a0 (corrigé)
    code += w(0x323C, n - 1)                             # move.w #n-1,d1
    code += w(0x34D8, 0x51C9, 0xFFFC)                    # move.w (a0)+,(a2)+ ; dbf d1,*-2
    code += w(0x203C, 0x0000, 0x3919, 0x4E7B, 0x0002)    # caches vidés (CI, CD)
    code += w(0x203C, 0x0000, 0x3111, 0x4E7B, 0x0002)    # CACR = $3111 (Entracte $1F2C2)
    code += w(0x4E91)                                    # jsr (a1)
    code += w(0x21C0, 0x0600)                            # move.l d0,$600.w
    code += w(0x21FC, 0x444F, 0x4E45, 0x0604)            # move.l #'DONE',$604.w
    code += w(0x60FE)                                    # bra *
    while len(code) % 4:
        code += b"\0"
    struct.pack_into(">h", code, fix_src, len(code) - fix_src)
    code += w(*ENTRACTE_ROUTINE)
    while len(code) % 4:
        code += b"\0"
    struct.pack_into(">h", code, fix_buf, len(code) - fix_buf)
    code += bytes(2 * n + 16)
    return prg(code)


def falcon_nvram_hex(boot_mode):
    """NVRAM d'usine de NeoST, mode de démarrage `boot_mode` (cf. run_falcon_demos.py)."""
    b = [0] * 64
    b[22], b[23], b[30] = 0x11, ord("."), 0x87
    b[28], b[29] = boot_mode >> 8, boot_mode & 0xFF
    total = sum(b[14:62]) & 0xFF
    b[62], b[63] = (~total) & 0xFF, total
    return "".join(f"{x:02X}" for x in b[14:64])


def machines(which, falcon_rom=None):
    out = []
    if which in ("falcon", "both"):
        rom = falcon_rom or ROMS / "tos404.img"
        if not rom.exists():
            rom = ROMS / "etos512us.img"
        if rom.exists():
            out.append(("falcon", rom, 2))
    if which in ("tt", "both"):
        rom = ROMS / "tos306uk.img"
        if rom.exists():
            out.append(("tt", rom, 4))
    return out


def run(machine, rom, tmp, prog_name, frames, dump_len):
    d = tmp / machine
    args = [str(HEADLESS)]
    if machine == "falcon":
        cfg = tmp / "falcon.cfg"
        # NVRAM $00A2 : ST basse PAL (50 Hz), comme run_falcon_demos.py.
        cfg.write_text(f"falcon_nvram={falcon_nvram_hex(0x00A2)}\n")
        args += [str(rom), "--from-cfg", str(cfg), "--machine", "falcon", "--mem", "4m",
                 "--monitor", "rgb"]
    else:
        # TOS 3.06 : Espace saute le test de la TT-RAM (cf. run_tt_boot.py).
        args += [str(rom), "--machine", "tt", "--tt-ram", "4m", "--scancode-at", "800", "39"]
    out = tmp / f"{machine}-{prog_name}.bin"
    args += ["--no-disk", "--gemdos", str(d), "--gemdos-ro", "--auto", "C:\\" + prog_name,
             "--frames", str(frames), "--dump-at", str(frames - 1), "600", str(dump_len), str(out)]
    r = subprocess.run(args, capture_output=True, text=True, timeout=1800)
    log = r.stdout + r.stderr
    m = re.search(r"frame length: (\d+) cycles", log)
    hz = re.search(r"video: \S+ @ (\d+) Hz", log)
    data = out.read_bytes() if out.exists() else b""
    return data, int(m.group(1)) if m else 0, int(hz.group(1)) if hz else 0, log


def run_hatari_widths(executable, rom, tmp, program):
    drive = tmp / "hatari"
    auto = drive / "AUTO"
    auto.mkdir(parents=True)
    (auto / "WIDTH.PRG").write_bytes(program)
    # CycleCounter compte les horloges du CPU. Mesurer huit VBL dans la
    # boucle terminale : même unité et même fenêtre que le compteur invité.
    setup = tmp / "start.ini"
    setup.write_text("b VBL = #2400 :once :trace :file first.ini\n"
                     "b VBL = #2408 :once :trace :file last.ini\n")
    (tmp / "first.ini").write_text("e CycleCounter\n")
    (tmp / "last.ini").write_text("e CycleCounter\nsavebin result.bin $600 $80\n")
    cmd = [executable, "--machine", "falcon", "--cpulevel", "3", "--cpuclock", "16",
           "--cpu-exact", "on", "--compatible", "on", "--mmu", "on", "--dsp", "emu",
           "--fpu", "none", "--tos", rom.resolve(), "--memsize", "4", "--monitor", "rgb",
           "--harddrive", drive, "--protect-hd", "on", "--fast-forward", "on",
           "--confirm-quit", "off", "--alert-level", "fatal", "--parse", setup,
           "--run-vbls", "2410"]
    result = subprocess.run(cmd, cwd=tmp, capture_output=True, timeout=180,
                            env=dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy"))
    log = (result.stdout + result.stderr).decode("latin-1")
    counts = re.findall(r"> e CycleCounter\s+= [^\n]*?#(\d+) \(dec\)", log)
    data = tmp / "result.bin"
    if result.returncode or len(counts) != 2 or not data.exists():
        raise ValueError(f"Hatari width benchmark did not complete: {log[-1200:]}")
    elapsed = (int(counts[1]) - int(counts[0])) & 0xFFFFFFFF
    return data.read_bytes(), elapsed


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--machine", choices=("falcon", "tt", "both"), default="both")
    ap.add_argument("--only", choices=("bench", "entracte", "dsp-widths"), help="sélection du banc invité")
    ap.add_argument("--frames", type=int, default=0, help="trames de la course (défaut : selon la ROM)")
    ap.add_argument("--headless", type=Path, help="autre binaire neost-headless (A/B)")
    ap.add_argument("--falcon-rom", type=Path, help="ROM du Falcon (défaut : tos404.img, sinon EmuTOS 512)")
    ap.add_argument("--hatari", type=Path, help="rejouer dsp-widths avec le binaire Hatari indiqué")
    a = ap.parse_args()
    if a.hatari and a.only != "dsp-widths":
        ap.error("--hatari requires --only dsp-widths")
    if a.only == "dsp-widths":
        if a.machine == "tt":
            ap.error("dsp-widths requires a Falcon")
        a.machine = "falcon"
    global HEADLESS
    if a.headless:
        HEADLESS = a.headless.resolve()
    if not a.hatari and not HEADLESS.exists():
        print(f"neost-headless absent : {HEADLESS}")
        return 1
    falcon_rom = a.falcon_rom
    if a.only == "dsp-widths" and falcon_rom is None:
        falcon_rom = ROMS / "etos512us.img"
    todo = machines(a.machine, falcon_rom)
    if not todo:
        print("SKIP : aucune ROM (tos404.img, etos512us.img, tos306uk.img)")
        return 77
    ok = True
    with tempfile.TemporaryDirectory(prefix="neost-bus030-") as t:
        tmp = Path(t)
        for machine, rom, clk in todo:
            (tmp / machine).mkdir()
            bench, cases = bus030_prg(machine == "tt", widths=a.only == "dsp-widths")
            (tmp / machine / "BUS030.PRG").write_bytes(bench)
            (tmp / machine / "ENTRACTE.PRG").write_bytes(entracte_prg())
            emutos = rom.name.startswith("etos")
            print(f"== {machine} ({rom.name}), {clk} horloges du 68030 par cycle de 8 MHz")
            if a.only in (None, "entracte") and machine == "falcon":
                frames = a.frames or (1200 if emutos else 1600)
                data, fc, hz, log = run(machine, rom, tmp, "ENTRACTE.PRG", frames, 8)
                if len(data) < 8 or data[4:8] != b"DONE":
                    print(f"ENTRACTE : pas fini en {frames} trames ({hz} Hz)")
                    ok = False
                else:
                    d0 = struct.unpack(">I", data[:4])[0] & 0xFFFF
                    inside = ENTRACTE_MIN <= d0 <= ENTRACTE_MAX
                    per = fc * clk / d0 if d0 else 0
                    print(f"ENTRACTE : D0 = ${d0:04X} = {d0} tours ({per:.2f} horloges/tour, "
                          f"trame de {fc} cycles à {hz} Hz) ; fenêtre du fer {ENTRACTE_MIN}-"
                          f"{ENTRACTE_MAX} : {'PASS' if inside else 'FAIL'}")
                    ok &= inside
            if a.only != "entracte":
                frames = a.frames or (2600 if machine == "falcon" else 3000)
                if a.hatari:
                    data, window = run_hatari_widths(a.hatari.resolve(), rom, tmp, bench)
                    print(f"Hatari : {window} horloges CPU en huit VBL")
                else:
                    data, fc, hz, log = run(machine, rom, tmp, "BUS030.PRG", frames, 128)
                    window = fc * clk * 8
                    print(f"BUS030 : trame de {fc} cycles à {hz} Hz")
                if len(data) < 128 or data[0x7C:0x80] != b"DONE":
                    print("BUS030 : témoin DONE absent")
                    ok = False
                    continue
                print(f"  {'cas':9s} {'tours/trame':>11s} {'horl./tour':>10s}  boucle (+ addq.l/cmp.l $466.w/bne)")
                clocks = {}
                for i, (name, _, _, label) in enumerate(cases):
                    v = struct.unpack(">I", data[4 * i:4 * i + 4])[0]
                    if not v or not window:
                        raise ValueError(f"{name}: missing iteration count or frame timing")
                    per = window / v
                    clocks[name] = per
                    print(f"  {name:9s} {v // 8:11d} {per:10.2f}  {label}")
                if a.only == "dsp-widths":
                    print("  Horloges CPU par accès, après soustraction du témoin :")
                    for width in (8, 16, 32):
                        for op in ("read", "write"):
                            delta = clocks[f"{op}{width}"] - clocks[f"ctl{width}"]
                            print(f"  {op}{width}: {delta / 16:.2f}")
                elif machine == "falcon":
                    print("  TX DSP, horloges par mot après soustraction du témoin de même cache :")
                    for name, control in (("dsp_reg_i", "dsp_ctl_i"), ("dsp_reg_d", "dsp_ctl_d"),
                                          ("dsp_ram", "dsp_ctl_i"), ("dsp_cache", "dsp_ctl_d"),
                                          ("dsp_flux_i", "dsp_ctl_n"), ("dsp_stream", "dsp_ctl_s")):
                        print(f"  {name:9s} {(clocks[name] - clocks[control]) / 16:.2f}")
    print("BANC BUS030 OK" if ok else "BANC BUS030 : ÉCHEC")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
