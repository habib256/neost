#!/usr/bin/env python3
"""Prépare le disque GEMDOS de Doom shareware pour le Falcon DFB1."""
import argparse
import hashlib
import re
import struct
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo


# Dossier du cache BMC : « WAD pattern hash » affiché par BadMooD au démarrage. Il suit les
# lumps des deux WAD (algorithme non relu) : 0202B492 avec les seuls titres, 0202F4BB avec
# les fonds d'intermission en 320, 384 et 416, 0202E329 en 320 et 384 (relevés dans NeoST le
# 2026-12-15). Un nom faux arrête le moteur sur « no BMC cache available ». Changer la liste
# des lumps oblige à relever le nouveau hash. Le contenu (textures de DOOM1.WAD) reste valable.
BMC_HASH = '0202E329'

MUSIC_TRACKS = [f'E1M{i}' for i in range(1, 10)] + ['WIB', 'INTRO', 'VICTOR', 'READ_M', 'GLOAD']


def shareware_resources(base):
    """Extrait les titres, les fonds d'intermission, les instruments et les partitions Falcon
    du premier épisode."""
    data = base.read('BM102U.WAD')
    count, directory = struct.unpack_from('<II', data, 4)
    resources = {}
    instruments = False
    tracks = {f'Z_{track}'.encode() for track in MUSIC_TRACKS}
    titles = {b'TITLE320', b'TITLE384', b'TITLE416'}
    # Fonds de l'écran de fin de niveau : le moteur les cherche dans ce PWAD, pas dans
    # DOOM1.WAD. Sans eux, rien n'efface la dernière vue du jeu et la bande du bas garde
    # l'illustration du titre (fin de E1M1 dans la page web, 2026-12-15). Largeurs
    # relevées dans NeoST avec DEFAULT.CFG : 320 en VGA (la démo web), 384 en RGB et en TV.
    # 416 n'est choisie qu'avec vga_highres_art 1, que DEFAULT.CFG laisse à 0 : omise.
    titles |= {f'INT{n}_{width}'.encode() for n in range(1, 10) for width in (320, 384)}
    for offset, size, name in struct.iter_unpack('<II8s', data[directory:directory + 16 * count]):
        name = name.rstrip(b'\0')
        if name == b'^S_INST':
            instruments = True
        elif name == b'^BMZ':
            instruments = False
        if instruments or name == b'^BADMOOD' or name in titles or name in tracks:
            resources[name] = data[offset:offset + size]
    if (titles | tracks | {b'^BADMOOD', b'DSBEEP', b'DSPBASS2'}) - resources.keys():
        raise ValueError('Ressources audiovisuelles BadMooD 2.01 manquantes')
    payload = bytearray()
    entries = bytearray()
    for name, data in resources.items():
        entries.extend(struct.pack('<II8s', 12 + len(payload), len(data), name))
        payload.extend(data)
    return struct.pack('<4sII', b'PWAD', len(resources), 12 + len(payload)) + payload + entries


def make_disk(base, accel, wad, notice, output, drive_export=None):
    if hashlib.sha256(wad).hexdigest() != '1d7d43be501e67d927e415e0b8f3e29c3bf33075e859721816f652a526cac771':
        raise ValueError('DOOM1.WAD shareware 1.9 attendu')
    prefix = 'platforms/dfb1_50/'
    program = bytearray(accel.read(prefix + 'badmood.tos'))
    if hashlib.sha256(program).hexdigest() != '49ed02834ecadc408bb66388fa1efdb0ab067d0d74fbebdb0d1529271e75aed1':
        raise ValueError('BadMooD 2.01 DFB1 attendu')
    # Adaptation de cet exécutable au seul IWAD identifié ci-dessus.
    # BRA.S vers le traitement TEXTURE1 seul ; DOOM1.WAD ne contient pas TEXTURE2.
    program[0x5D120:0x5D122] = bytes.fromhex('601c')
    # La boucle PNAMES parcourt aussi 187 noms sans données dans le shareware.
    # TEXTURE1 n'utilise aucun de ces noms. Y appeler directement la recherche
    # optionnelle ($5B684) : elle renvoie zéro pour leurs cases dans la table.
    program[0x5D29C:0x5D29E] = bytes.fromhex('e3e8')
    # Réservation de la table des textures composites (MULU #128 au lieu de #64).
    # Les descripteurs de cet IWAD dépassent le budget moyen de 64 octets.
    program[0x5D142:0x5D144] = bytes.fromhex('0080')
    # Mode shareware : poursuivre vers le calcul du hash BMC sans l'attente clavier
    # du message invitant à installer le jeu commercial (déplacement du BNE.W).
    program[0x9218:0x921A] = bytes.fromhex('0016')
    # Charger le PWAD des titres aussi en shareware, puis laisser le moteur choisir
    # sa résolution Falcon. Les autres pages et le menu gardent le mode shareware.
    program[0x912C:0x9130] = bytes.fromhex('4e714e71')
    program[0x82DC:0x82DE] = bytes.fromhex('4e71')
    cfg = accel.read(prefix + 'std.cfg').replace(b'key_fire 0\t', b'key_fire 0x9d\t')
    # VGA standard, colonnes pleine largeur pour le canevas du navigateur.
    cfg = cfg.replace(b'xdetaillevel 1', b'xdetaillevel 0')
    cfg = cfg.replace(b'vga_refresh_tweaks 1', b'vga_refresh_tweaks 0')
    # Le lecteur web raccorde le port MIDI Atari à sa banque General MIDI.
    cfg = cfg.replace(b'music_replay_mode 1', b'music_replay_mode 2')
    files = {
        'BM102U.WAD': shareware_resources(base), 'DOOM1.WAD': wad, 'BADMOOD.TOS': program, 'DEFAULT.CFG': cfg,
        'DOOM-LIC.TXT': notice, 'ACCEL.TXT': accel.read('accel.txt'),
        'CREDITS.TXT': (b'BadMooD 2.01 by Doug Little and contributors.\r\n'
                        b'https://www.leonik.net/dml/sec_bm.py\r\n'
                        b'DFB1 executable adapted for Doom shareware 1.9 by NeoST.\r\n'
                        b'Doom shareware by id Software. See DOOM-LIC.TXT.\r\n'),
    }
    for name in ('shppaddb', 'shppquan', 'shppsubb'):
        files[name.upper()] = base.read(name)
    # Le moteur construit ses ressources à la demande dans ces répertoires.
    for name in ('FLT/', 'SPR/', 'TEX/', 'MUS/', 'VALID.TAG'):
        files[f'BMC/{BMC_HASH}/' + name] = b''
    # Le lecteur MIDI ouvre directement les pistes NKT de BadMooD et leurs banques
    # BNK dans le cache. Reprendre celles de BM201_base pour ce titre et cet épisode.
    for track in MUSIC_TRACKS:
        for extension in ('BNK', 'NKT'):
            name = f'MUS/D_{track}.{extension}'
            files[f'BMC/{BMC_HASH}/' + name] = base.read('BMC/02029157/' + name)
    if drive_export:
        with ZipFile(drive_export) as drive:
            if drive.read('C/DOOM1.WAD') != wad or drive.read('C/BADMOOD.TOS') != program:
                raise ValueError('Le cache doit provenir de cette installation shareware')
            for name in drive.namelist():
                match = re.fullmatch(r'C/BMC/(?:02029169|0202B492|0202F4BB|0202E329)/((?:TEX|SPR|FLT)/[A-Za-z0-9_]{1,8}\.BM[TF])', name)
                if match:
                    files[f'BMC/{BMC_HASH}/' + match[1]] = drive.read(name)
    with ZipFile(output, 'w') as archive:
        for name, data in sorted(files.items()):
            archive.writestr(ZipInfo(name), data, compress_type=ZIP_DEFLATED)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ('base', 'accel', 'wad', 'notice', 'output'):
        parser.add_argument(arg, type=Path)
    parser.add_argument('--drive-export', type=Path, help='export C:/D: au moment de la capture du titre')
    args = parser.parse_args()
    with ZipFile(args.base) as base, ZipFile(args.accel) as accel:
        make_disk(base, accel, args.wad.read_bytes(), args.notice.read_bytes(), args.output, args.drive_export)
