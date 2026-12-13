# =============================================================================
#  make_floppy.py — Génère une image disquette FAT12 720 Ko de test
#  (disks/diskA.st) avec des fichiers + un dossier, montable dans NeoST.
#  (c) 2026 VERHILLE Arnaud — projet NeoST.
# =============================================================================
import struct, os, sys
from pathlib import Path

SECT=512; SPT=9; SIDES=2; TRACKS=80
TOTAL=TRACKS*SIDES*SPT          # 1440
img=bytearray(TOTAL*SECT)

# --- Boot sector / BPB (offsets identiques DOS/Atari) ---
img[0x00:0x02]=b'\x60\x1c'      # BRA.S (non bootable, peu importe)
img[0x02:0x08]=b'NeoST '        # OEM
# Numéro de série 24 bits ($008-$00A) : le TOS s'en sert pour DÉTECTER le changement
# de disquette quand la ligne « disk changed » ne tranche pas. Laissé à zéro, il
# ressemblait à une disquette non formatée. Valeur FIXE (« NST ») : le dépôt versionne
# cette image, elle doit se regénérer octet pour octet (cf. tools/check_disk_assets.py).
img[0x08:0x0b]=b'NST'
struct.pack_into('<H',img,0x0b,SECT)   # octets/secteur
img[0x0d]=2                      # secteurs/cluster
struct.pack_into('<H',img,0x0e,1)      # secteurs reserves (boot)
img[0x10]=2                      # nb de FAT
struct.pack_into('<H',img,0x11,112)    # entrees racine
struct.pack_into('<H',img,0x13,TOTAL)  # total secteurs
img[0x15]=0xF9                   # media descriptor
struct.pack_into('<H',img,0x16,3)      # secteurs/FAT
struct.pack_into('<H',img,0x18,SPT)    # secteurs/piste
struct.pack_into('<H',img,0x1a,SIDES)  # faces
struct.pack_into('<H',img,0x1c,0)      # secteurs caches

RES=1; NFAT=2; SPF=3; NDIRS=112
fat1=RES*SECT
root=(RES+NFAT*SPF)*SECT
rootsects=(NDIRS*32+SECT-1)//SECT
data=(RES+NFAT*SPF+rootsects)*SECT     # debut zone data (cluster 2)

def set_fat(idx,val):
    for base in (fat1, fat1+SPF*SECT):
        off=base+idx*3//2
        if idx & 1:
            img[off]=(img[off]&0x0F)|((val<<4)&0xF0)
            img[off+1]=(val>>4)&0xFF
        else:
            img[off]=val&0xFF
            img[off+1]=(img[off+1]&0xF0)|((val>>8)&0x0F)

set_fat(0,0xFF9); set_fat(1,0xFFF)

DATE=(46<<9)|(5<<5)|31; TIME=(12<<11)
CLUSTER_BYTES = 2 * SECT
CLUSTER_LIMIT = 2 + (len(img) - data) // CLUSTER_BYTES
def cluster_off(c): return data+(c-2)*CLUSTER_BYTES

def add_file(directory, slot, name, ext, cluster, content):
    count = (len(content) + CLUSTER_BYTES - 1) // CLUSTER_BYTES
    next_cluster = cluster + count
    if next_cluster > CLUSTER_LIMIT:
        raise ValueError(f"{name}.{ext} ne tient pas sur la disquette")
    e=directory+slot*32
    img[e:e+8]=name.ljust(8).encode()[:8]
    img[e+8:e+11]=ext.ljust(3).encode()[:3]
    img[e+11]=0x20                       # archive
    struct.pack_into('<H',img,e+22,TIME)
    struct.pack_into('<H',img,e+24,DATE)
    struct.pack_into('<H',img,e+26,cluster if count else 0)
    struct.pack_into('<I',img,e+28,len(content))
    if count:
        o=cluster_off(cluster); img[o:o+len(content)]=content
        for current in range(cluster, next_cluster):
            set_fat(current, current + 1 if current + 1 < next_cluster else 0xFFF)
    return next_cluster

def add_dir(slot,name,cluster):
    e=root+slot*32
    img[e:e+8]=name.ljust(8).encode()[:8]
    img[e+8:e+11]=b'   '
    img[e+11]=0x10                       # directory
    struct.pack_into('<H',img,e+22,TIME)
    struct.pack_into('<H',img,e+24,DATE)
    struct.pack_into('<H',img,e+26,cluster)
    set_fat(cluster,0xFFF)
    # entrees . et ..
    o=cluster_off(cluster)
    img[o:o+11]=b'.          '; img[o+11]=0x10; struct.pack_into('<H',img,o+26,cluster)
    img[o+32:o+43]=b'..         '; img[o+32+11]=0x10; struct.pack_into('<H',img,o+32+26,0)

def atari_text(text):
    # L'écran ST Low offre 40 colonnes. Garder une colonne avant le retour.
    if any(len(line) > 39 for line in text.splitlines()):
        raise ValueError("Le texte doit tenir sur 39 colonnes en ST Low")
    return text.replace("\n", "\r\n").encode("ascii")


def make_reader(pages):
    # TOS sans relocation. Chaque page appelle Cconws, puis Cnecin.
    # LEA (d16,PC),A0 pointe sur la page, et Échap saute à Pterm0.
    code = bytearray()
    strings = bytearray()
    addresses = []
    escape_branches = []

    def words(*values):
        code.extend(struct.pack(f">{len(values)}H", *values))

    for index, page in enumerate(pages, 1):
        if len(page.splitlines()) > 20:
            raise ValueError("Une page du lecteur dépasse 20 lignes")
        addresses.append((len(code) + 2, len(strings)))
        prompt = "Any key: next page | Esc: exit" if index < len(pages) else "Press any key to return to GEM"
        strings.extend(b"\x1bE" + atari_text(f"{page.rstrip()}\n\n{prompt}\n") + b"\0")
        words(0x41FA, 0, 0x2F08, 0x3F3C, 9, 0x4E41, 0x5C8F)  # LEA, Cconws
        words(0x3F3C, 8, 0x4E41, 0x548F)                     # Cnecin
        words(0x0C00, 27, 0x6700, 0)                         # CMPI.B, BEQ.W
        escape_branches.append(len(code) - 2)

    exit_offset = len(code)
    words(0x4267, 0x4E41)  # CLR.W -(SP), TRAP #1 (Pterm0)
    for address in escape_branches:
        struct.pack_into(">h", code, address, exit_offset - address)
    for address, offset in addresses:
        struct.pack_into(">h", code, address, len(code) + offset - address)

    # L'en-tête 0x601A déclare le texte, les données et le drapeau absolu.
    return struct.pack(">H6IH", 0x601A, len(code), len(strings), 0, 0, 0, 0, 1) + code + strings


readme = r""" _   _            ____  _____
| \ | | ___  ___ / ___||_   _|
|  \| |/ _ \/ _ \\___ \  | |
| |\  |  __/ (_) |___) | | |
|_| \_|\___|\___/|____/  |_|

Welcome to NeoST
================

This floppy is ready to use in drive A.
Run README.TOS to read this guide.
NEOST.TXT has the emulator overview.

Try the rotating wireframe cube:
1. Select ST Low in the GEM desktop.
2. Open PROGS and run CUBE3D.TOS.
3. Press Space to return to GEM.

NeoST (c) 2026 Arnaud Verhille
https://github.com/habib256/neost
"""

about = (
"""About NeoST
===========

NeoST emulates the Atari ST, Mega ST,
STE, Mega STE, TT030 and Falcon030.
EmuTOS is included so you can boot to
the GEM desktop and open this floppy.

Video and sound
---------------
The ST's 68000 CPU uses the Moira core.
NeoST models video timing so demos can
change colours during a scanline, open
the borders and scroll the display.
Sound includes the YM2149, STE DMA
audio and the Falcon's DSP and audio
routing. Video and sound features
depend on the selected Atari model.
""",
"""Disks and controls
-----------------
Mount floppy images in drives A and B.
NeoST can also use hard disk images
and share a host folder as a GEMDOS
drive. Keyboard, mouse and joystick
input let you use Atari software.

Snapshots and debugging
-----------------------
Save states let you resume a session
later. The desktop has a debugger
with breakpoints, memory inspection
and a map of memory access activity.
NeoST also runs in a web browser and
has a headless build for scripted runs.
""",
"""On this floppy
--------------
Open PROGS and run CUBE3D.TOS in ST Low
to see a cube rotate in perspective.
Press Space to return to GEM.

NeoST is free software under GPLv3.
https://github.com/habib256/neost
""",
)

next_cluster = add_file(root, 0, 'README', 'TXT', 2, atari_text(readme))
next_cluster = add_file(root, 1, 'NEOST', 'TXT', next_cluster, atari_text("\n".join(about)))
progs_cluster = next_cluster
add_dir(2, 'PROGS', progs_cluster)
next_cluster = add_file(root, 3, 'README', 'TOS', progs_cluster + 1, make_reader((readme, *about)))

# Réutiliser la démo GODLIB déjà livrée dans le dossier GEMDOS.
cube = Path(__file__).resolve().parents[1] / "gemdos/DEMOS/CUBE3D.TOS"
add_file(cluster_off(progs_cluster), 2, 'CUBE3D', 'TOS', next_cluster, cube.read_bytes())

# Contrat des générateurs (cf. ensure_disk/ensure_rom_asset) : argv[1] = chemin de
# sortie. Il était IGNORÉ — câblé en disk_generate sur un autre chemin, l'outil
# écrivait disks/diskA.st et l'appelant ne trouvait jamais son fichier.
_out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(
    os.path.dirname(__file__), '..', 'disks', 'diskA.st')
os.makedirs(os.path.dirname(os.path.abspath(_out)), exist_ok=True)
with open(_out,'wb') as f:
    f.write(img)
print(_out, ":", len(img), "octets,", TOTAL, "secteurs, SPT", SPT, "faces", SIDES)
