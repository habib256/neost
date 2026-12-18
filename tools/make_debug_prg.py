#!/usr/bin/env python3
# =============================================================================
#  make_debug_prg.py — le petit programme TOS des bancs de débogage du serveur
#  (run_server_equiv.py, run_mcp_bridge.py) : assemblé ici à la main, sans
#  assembleur, avec une table de symboles DRI.
#
#      start:  nop
#      tick:   lea     counter(pc),a0    ; rechargé à chaque tour : XBIOS écrase A0
#              addq.l  #1,(a0)           ; une fois par tour de boucle
#              bsr.w   bump              ; un appel, pour « next » et « finish »
#              move.w  #37,-(sp)         ; Vsync (XBIOS 37)
#              trap    #14
#              addq.l  #2,sp
#              bra.s   tick
#      bump:   addq.w  #1,d7
#              rts
#      ; DATA
#      counter: dc.l   0
#      magic:   dc.l   'NEOS'
#
#  Un tour par trame : le compteur avance de 1 par VBL. Aucune relocation (tout
#  est relatif au PC). Symboles DRI : 14 octets, nom sur 8, type, valeur
#  rapportée au début de TEXT (convention Devpac). Les appels XBIOS
#  écrasent D0-D2 et A0-A2 : D7 et le compteur en mémoire survivent.
#  [B] Atari GEMDOS Reference Manual (1986), « Executable file format » : en-tête
#      $601A de 28 octets, table des symboles après DATA, relocation ensuite.
#
#  (c) 2026 VERHILLE Arnaud — projet NeoST.
# =============================================================================
from __future__ import annotations

import struct
import sys

TEXT = [
    0x4E71,                  # 0  start: nop
    0x41FA, 0x0016,          # 2  tick: lea counter(pc),a0   (26 - 4)
    0x5290,                  # 6  addq.l #1,(a0)
    0x6100, 0x000C,          # 8  bsr.w bump                 (22 - 10)
    0x3F3C, 0x0025,          # 12 move.w #37,-(sp)
    0x4E4E,                  # 16 trap #14
    0x548F,                  # 18 addq.l #2,sp
    0x60EC,                  # 20 bra.s tick                 (2 - 22)
    0x5247,                  # 22 bump: addq.w #1,d7
    0x4E75,                  # 24 rts
]
DATA = struct.pack(">II", 0, 0x4E454F53)
MAGIC = 0x4E454F53

# nom, type DRI, valeur (rapportée à TEXT)
DEFINED, GLOBAL, T_TEXT, T_DATA = 0x8000, 0x2000, 0x0200, 0x0400
SYMBOLS = [
    ("start", DEFINED | GLOBAL | T_TEXT, 0),
    ("tick", DEFINED | GLOBAL | T_TEXT, 2),
    ("bump", DEFINED | GLOBAL | T_TEXT, 22),
    ("counter", DEFINED | GLOBAL | T_DATA, 26),
    ("magic", DEFINED | GLOBAL | T_DATA, 30),
]
OFFSETS = {name: value for name, _, value in SYMBOLS}


def build_prg() -> bytes:
    text = b"".join(struct.pack(">H", w) for w in TEXT)
    syms = b"".join(name.encode("ascii").ljust(8, b"\0") + struct.pack(">HI", t, v)
                    for name, t, v in SYMBOLS)
    head = struct.pack(">HIIIIIIH", 0x601A, len(text), len(DATA), 0, len(syms), 0, 0, 0)
    return head + text + DATA + syms + struct.pack(">I", 0)   # pas de relocation


if __name__ == "__main__":
    if len(sys.argv) != 2:
        print("usage: make_debug_prg.py OUT.PRG", file=sys.stderr)
        sys.exit(2)
    with open(sys.argv[1], "wb") as f:
        f.write(build_prg())
