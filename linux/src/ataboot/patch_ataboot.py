#!/usr/bin/env python3
# Produit linux/hd/ATABOOT.TTP à partir de l'ataboot.ttp du paquet Debian atari-bootstrap
# 3.3-6.1 (m68k), par deux correctifs binaires. Debian livre le programme déjà compilé
# (m68k-atari-mint-gcc, absent des distributions courantes) : on corrige donc le binaire,
# octet par octet, en vérifiant chaque octet d'origine.
#
#   python3 linux/src/ataboot/patch_ataboot.py ENTRÉE [SORTIE]
#
# ENTRÉE : usr/lib/atari-bootstrap/ataboot.ttp du paquet, ou un ATABOOT.TTP déjà corrigé
# (le script est idempotent : un correctif déjà posé est reconnu et laissé tel quel).
#
# 1. prgflags (octets 22-25 de l'en-tête) à zéro : ni chargement ni allocation en
#    FastRAM. Avec le bit 2 posé, ataboot s'alloue en FastRAM au-dessus de 16 Mio et
#    l'adresse qu'il garde pour le déplaceur perd son octet de poids fort ($146C au lieu
#    de $0100146C), cf. linux/README.md. La FAQ Linux/m68k de l'Afterburner040 demande
#    aussi qu'ataboot ne tourne pas en TT-RAM [E] (FAQ linux-m68k AB040, 1997).
#
# 2. cpusha bc avant de couper les caches, sur 68040 et 68060. disable_cache()
#    (inline-funcs.h:47-55 du paquet) écrit CACR=0 sans vider le cache de données : en
#    mode « copy-back », des lignes du noyau recopié restent dans le cache et n'atteignent
#    jamais la mémoire. Le correctif amont ajoute la même instruction :
#    [A] pour le 68060 : constaté sur un Falcon CT60 par Miro Kropáček (liste debian-68k,
#        juillet 2026) ; correctif mikrosk/m68kboot c6408a2e (2026-07-16),
#        common/atari/inline-funcs.h:57-58.
#    [B] M68040 User's Manual (Motorola, 1993) § 4.1 Cache Operation, p. 4-5
#        (extern/datasheets/MC68040_Users_Manual_1993.pdf, sha256 93741393f7065694…) :
#        caches coupés, les accès les contournent sans toucher leur contenu ; CPUSH
#        recopie les lignes modifiées en mémoire, quel que soit l'état de CACR.
#    Le 68040 est couvert par analogie avec le 68060 : pas de mesure sur Afterburner040.
#
# disable_cache() est inline en deux endroits du binaire, sans place pour deux octets de
# plus : chaque site est réécrit À TAILLE ÉGALE (désassemblage dans les commentaires).
# Les adresses absolues de bi.cputype sont RELOGÉES par TOS au chargement : la table de
# relocation désigne les offsets TEXT+17d8 et TEXT+24ea, que les nouveaux codes gardent
# (vérifié par relocs() ci-dessous ; un premier essai qui les déplaçait lisait cputype à
# une mauvaise adresse et corrompait les octets voisins).
import hashlib
import struct
import sys
from pathlib import Path

HDR = 28                    # en-tête GEMDOS ; les adresses ci-dessous sont relatives au TEXT

# Site 1 : start_kernel (linuxboot.c:405), juste après « ori #$700,sr ». CACR, puis MMU
# coupée selon le CPU : 040/060 en 17fa (movec tc/itt0/itt1/dtt0/dtt1), 020/030 en 1810
# (pmove). Les drapeaux de « and », « subq » et « swap » choisissent la branche ; le zéro
# passe par a0 (suba et movec ne touchent pas les drapeaux, movec accepte un registre
# d'adresse) et sert aussi aux movec de la MMU. a0 est rechargé en 183c, d0 et d2 ne sont
# plus lus avant leur rechargement. cputype a UN bit CPU posé (linuxboot.c, get_cpu_infos).
SITE1_OLD = bytes.fromhex(
    "4280"            # 17d0 clr.l   d0
    "4e7b0002"        # 17d2 movec   d0,cacr
    "22390000e2a8"    # 17d6 move.l  bi.cputype,d1  (relogé en 17d8)
    "08010003"        # 17dc btst    #3,d1          (CPU_68060)
    "670e"            # 17e0 beq.s   17f0
    "7040" "4840"     # 17e2 moveq #$40,d0 ; swap d0
    "4e7b0002"        # 17e6 movec   d0,cacr        (CABC : vide le cache de branchement)
    "7000"            # 17ea moveq   #0,d0
    "4e7b0808"        # 17ec movec   d0,pcr
    "2001" "740c" "c082"  # 17f0 move.l d1,d0 ; moveq #12,d2 ; and.l d2,d0
    "6718"            # 17f6 beq.s   1810           (020/030)
    "7000"            # 17f8 moveq   #0,d0
    "4e7b0003" "4e7b0004" "4e7b0005" "4e7b0006" "4e7b0007")  # 17fa movec d0,tc…dtt1
SITE1_NEW = bytes.fromhex(
    "91c8"            # 17d0 suba.l  a0,a0
    "4e71" "4e71"     # 17d2 nop ; nop
    "22390000e2a8"    # 17d6 move.l  bi.cputype,d1  (relogé en 17d8, inchangé)
    "700c" "c081"     # 17dc moveq #12,d0 ; and.l d1,d0   Z = 020/030
    "6712"            # 17e0 beq.s   17f4
    "f4f8"            # 17e2 cpusha  bc             ← le correctif
    "5180"            # 17e4 subq.l  #8,d0          Z = 060
    "660c"            # 17e6 bne.s   17f4           (040, Z=0)
    "7040" "4840"     # 17e8 moveq #$40,d0 ; swap d0      Z=0
    "4e7b0002"        # 17ec movec   d0,cacr        (CABC, comme l'original)
    "4e7b8808"        # 17f0 movec   a0,pcr
    "4e7b8002"        # 17f4 movec   a0,cacr        (caches coupés, tous CPU)
    "6716"            # 17f8 beq.s   1810           (020/030 : Z=1 depuis l'and)
    "4e7b8003" "4e7b8004" "4e7b8005" "4e7b8006" "4e7b8007")  # 17fa movec a0,tc…dtt1

# Site 2 : get_medusa_bank_sizes (linuxboot.c:958), appelée sur 040/060 seulement (elle
# exécute ensuite movec dtt0 sans condition) : cpusha sans test. Faute de place, le 060
# écrit CACR=$400000 en une fois (caches coupés ET cache de branchement vidé) après PCR=0,
# au lieu de CACR=0, CACR=$400000, PCR=0. [F] Équivalence déduite du rôle des bits
# ([B] M68060 User's Manual (Motorola, 1994) § 5.2 Cache Control Register, p. 5-5 :
# EBC bit 23, CABC bit 22 ; extern/datasheets, sha256 bd87e22f4357eeb4…), non mesurée ;
# ne concerne que Medusa/Hades à 68060, que NeoST n'émule pas. d0 et a0 sont rechargés plus loin (24fe, 2514).
SITE2_OLD = bytes.fromhex(
    "4280" "4e7b0002"                 # 24e0 clr.l d0 ; movec d0,cacr
    "083900030000e2ab" "670e"         # 24e6 btst #3,bi.cputype+3 (relogé en 24ea) ; beq.s 24fe
    "7040" "4840" "4e7b0002"          # 24f0 moveq #$40,d0 ; swap d0 ; movec d0,cacr
    "7000" "4e7b0808")                # 24f8 moveq #0,d0 ; movec d0,pcr
SITE2_NEW = bytes.fromhex(
    "f4f8"                            # 24e0 cpusha bc   ← le correctif
    "4280" "91c8"                     # 24e2 clr.l d0 ; suba.l a0,a0
    "083900030000e2ab" "6708"         # 24e6 btst #3,bi.cputype+3 (relogé en 24ea) ; beq.s 24f8
    "7040" "4840"                     # 24f0 moveq #$40,d0 ; swap d0
    "4e7b8808"                        # 24f4 movec a0,pcr
    "4e7b0002"                        # 24f8 movec d0,cacr   (0, ou $400000 sur 060)
    "4e71")                           # 24fc nop

SITES = [(0x17D0, SITE1_OLD, SITE1_NEW, [0x17D8]), (0x24E0, SITE2_OLD, SITE2_NEW, [0x24EA])]


def relocs(d: bytes) -> list[int]:
    """Offsets TEXT relogés par TOS (table de relocation GEMDOS, après les symboles)."""
    text, data, _bss, syms = struct.unpack(">IIII", d[2:18])
    r = HDR + text + data + syms
    off = struct.unpack(">I", d[r:r + 4])[0]
    out, i = ([off] if off else []), r + 4
    while off and d[i]:
        if d[i] == 1:
            off += 254
        else:
            off += d[i]
            out.append(off)
        i += 1
    return out


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: patch_ataboot.py INPUT [OUTPUT]", file=sys.stderr)
        return 2
    src = Path(sys.argv[1])
    out = Path(sys.argv[2]) if len(sys.argv) > 2 else Path(__file__).resolve().parents[2] / "hd" / "ATABOOT.TTP"
    d = bytearray(src.read_bytes())
    if d[:2] != b"\x60\x1a" or int.from_bytes(d[2:6], "big") != 52444:
        sys.exit(f"{src}: not the ataboot.ttp of atari-bootstrap 3.3-6.1 (header)")
    d[22:26] = b"\0\0\0\0"
    fix = relocs(d)
    for addr, old, new, keep in SITES:
        assert len(old) == len(new), hex(addr)
        inside = [f for f in fix if addr <= f < addr + len(old)]
        if inside != keep:
            sys.exit(f"{src}: relocations at TEXT+{addr:04x} are {[hex(f) for f in inside]}, expected {keep}")
        for f in keep:   # l'opérande relogé reste à sa place, octet pour octet
            assert new[f - addr:f - addr + 4] == old[f - addr:f - addr + 4], hex(f)
        at = HDR + addr
        cur = bytes(d[at:at + len(old)])
        if cur == new:
            continue
        if cur != old:
            sys.exit(f"{src}: unexpected bytes at TEXT+{addr:04x}; refusing to patch")
        d[at:at + len(old)] = new
    out.write_bytes(d)
    print(f"{out}: sha256 {hashlib.sha256(d).hexdigest()}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
