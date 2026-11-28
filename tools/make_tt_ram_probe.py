#!/usr/bin/env python3
"""Cartouche de diagnostic pré-TOS pour mesurer le décodage ST-RAM du TT030.

Capture sur le front descendant de STROBE Centronics, données D0–D7.
Le même flux sort avec --printer dans NeoST. Aucun verdict matériel embarqué.
"""
import argparse
from pathlib import Path

from timing_extended import Assembler


# [C] TOS 3.06 UK, $E0011A : tester $8 et $1008. Garder le même décalage
# dans les fenêtres d'extension, hors des huit octets de ROM au démarrage.
WINDOWS = (0x8, 0x1008, 0x200008, 0x800008)
CONFIGS = (None, 0x0A, 0x05)
REGISTERS = (0xFFFF8E09, 0xFFFF8E0B, 0xFFFF8961, 0xFFFF8001)
SIGNATURE = b"TTR1"


def cartridge():
    a = Assembler()

    def bus_error_setup():
        a.w(0x4FF8, 0x0C00)  # LEA $c00.w,SP ; pile hors des cellules sondées
        a.vector(0x0808, "bus_error")

    def output(register):
        a.byte(0x8800, 15)
        a.w(0x11C0 + register, 0x8802)  # MOVE.B Dn,PSG data
        a.byte(0x8800, 14)
        a.byte(0x8802, 0xDF)  # STROBE bas
        a.byte(0x8802, 0xFF)  # STROBE haut

    def access(label, address, value=None):
        # A5 désigne le point de reprise. En cas de BERR, on abandonne le
        # cadre 68030, sans RTE qui pourrait relancer le cycle en faute.
        a.branch(0x4BFA, label)  # LEA label(PC),A5
        a.w(0x7200)             # MOVEQ #0,D1 (accès acquitté)
        if value is None:
            a.w(0x1039)         # MOVE.B adresse.l,D0
            a.long(address)
        else:
            a.w(0x13FC, value)  # MOVE.B #valeur,adresse.l
            a.long(address)
        a.label(label)
        output(1)               # 0 = acquitté, 1 = erreur de bus
        if value is None:
            output(0)

    a.w(0x46FC, 0x2700, 0x7000)  # mode superviseur, IRQ masquées, D0=0
    a.w(0x4E7B, 0x0002)         # MOVEC D0,CACR : caches désactivés
    a.w(0x203C); a.long(0x0800)
    a.w(0x4E7B, 0x0801)         # MOVEC D0,VBR : libérer $8 pour le test de TOS
    bus_error_setup()
    a.byte(0x8800, 7)
    a.byte(0x8802, 0xFF)        # ports A et B en sortie, son coupé
    a.byte(0x8800, 14)
    a.byte(0x8802, 0xFF)
    for char in SIGNATURE:
        a.w(0x7000 + char)
        output(0)
    for i, address in enumerate(REGISTERS):
        access(f"reg_{i}", address)

    for phase, config in enumerate(CONFIGS):
        if config is not None:
            a.byte(0x8001, config)
            bus_error_setup()  # la banque visible à l'adresse du vecteur peut changer
        access(f"config_{phase}", 0xFFFF8001)
        access(f"base_{phase}", 0x800000)
        for source, address in enumerate(WINDOWS):
            for pattern in (0x5A, 0xA5):
                # Deux motifs complémentaires, quatre relectures après chaque
                # écriture. La trace brute garde les accès non acquittés.
                tag = f"p{phase}_s{source}_{pattern}"
                access(tag, address, pattern)
                for dest, other in enumerate(WINDOWS):
                    access(f"{tag}_r{dest}", other)
    a.w(0x707E)
    output(0)
    a.label("done")
    a.w(0x4E72, 0x2700)
    a.branch(0x6000, "done")
    a.label("bus_error")
    a.w(0x4FF8, 0x0C00, 0x7201, 0x7000, 0x4ED5)  # SP neuf, D1=1, D0=0, JMP (A5)
    return a.finish()[0]


def decode(data):
    record_size = 1 + len(WINDOWS) * 2  # écriture puis couples BERR/valeur lus
    size = len(SIGNATURE) + 2 * len(REGISTERS) + len(CONFIGS) * (4 + 2 * len(WINDOWS) * record_size) + 1
    if len(data) != size or not data.startswith(SIGNATURE) or data[-1] != 0x7E:
        raise ValueError(f"capture TTR1 incomplète ou invalide ({len(data)} octets, {size} attendus)")
    it = iter(data[len(SIGNATURE):-1])

    def fault():
        status = next(it)
        if status > 1:
            raise ValueError(f"statut de bus inconnu : {status}")
        return status == 1

    def read():
        failed, value = fault(), next(it)
        return "BERR" if failed else f"${value:02X}"

    lines = []
    for address in REGISTERS:
        lines.append(f"${address:08X} {read()}")
    for config in CONFIGS:
        phase = "entrée cartouche" if config is None else f"après écriture de ${config:02X}"
        lines.append(f"{phase}, FF8001 lu {read()}, $800000 lu {read()}")
        for source in WINDOWS:
            for pattern in (0x5A, 0xA5):
                result = "BERR" if fault() else "ACK"
                values = " ".join(f"${dest:06X}={read()}" for dest in WINDOWS)
                lines.append(f"  écriture ${source:06X} <- ${pattern:02X} {result}  {values}")
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    action = parser.add_mutually_exclusive_group(required=True)
    action.add_argument("--cart", type=Path, help="produire l'image cartouche de 64 Kio")
    action.add_argument("--decode", type=Path, help="décoder les octets Centronics capturés")
    args = parser.parse_args()
    if args.cart:
        args.cart.write_bytes(cartridge().ljust(65536, b"\xff"))
    else:
        try:
            print(decode(args.decode.read_bytes()))
        except ValueError as exc:
            parser.exit(1, f"{exc}\n")


if __name__ == "__main__":
    main()
