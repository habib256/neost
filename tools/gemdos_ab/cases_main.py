#!/usr/bin/env python3
# Programme principal du banc : fichiers, dossiers, DTA, Fdatime, attributs, Fforce
# (par processus), Pexec (héritage du dossier courant, Pexec 3/4, Ptermres), fichiers
# ouverts détruits — et le lanceur de fuite mk_leak.
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen import *

def mk_main():
    d = Data()
    for n, s in [('f1', 'F1.TXT'), ('f3', 'F3.TXT'), ('ro', 'RO.TXT'), ('ro2', 'RO2.TXT'),
                 ('subd', 'SUBD'), ('subx', 'SUBX'), ('f2', 'SUBD\\F2.TXT'), ('f2r', 'F2.TXT'),
                 ('nodirx', 'NODIR\\X.TXT'), ('nofile', 'NOFILE.TXT'), ('nodir', 'NODIR'),
                 ('nodirsub', 'NODIR\\SUB'), ('all', '*.*'), ('star', '*'), ('fq', 'F?.TXT'),
                 ('suball', 'SUBD\\*.*'), ('dotdot', '..'), ('dot', '.'), ('back', '\\'),
                 ('bsubd', '\\SUBD'), ('dsubdot', '.\\SUBD\\.'), ('subf1', 'SUBD\\F1.TXT'),
                 ('noall', 'NOFILE.*'), ('nodirall', 'NODIR\\*.*'), ('tprg', 'T.PRG'),
                 ('noprg', 'NOFILE.PRG'), ('nodirprg', 'NODIR\\X.PRG'), ('out', 'OUT.TXT'),
                 ('digits', '0123456789'), ('abc', 'abc'), ('data4', 'data'), ('hello', 'hello'),
                 ('xyz', 'xyz'), ('empty', ''), ('dbsub', '\\SUBD\\'), ('g1', 'G1.TXT'), ('g2', 'G2.TXT'), ('g3', 'G3.TXT'), ('out4', 'OUT4.TXT')]:
        d.s(n, s)
    d.s('cmdP', b'\x01P'); d.s('cmdD', b'\x01D'); d.s('cmdQ', b'\x01Q'); d.s('cmdI', b'\x01I')
    d.s('btprg', '\\T.PRG'); d.s('h1', 'H1.TXT')
    d.s('submask', 'SUBD\\*.*'); d.s('out2', 'OUT2.TXT'); d.s('out3', 'OUT3.TXT')
    d.s('cmdF', b'\x01F'); d.s('cmdJ', b'\x01J'); d.s('cmdK', b'\x01K')
    d.b('buf', 64); d.b('dta1', 44); d.b('dta2', 44); d.b('dfb', 16); d.b('pb', 64)
    d.b('dtset', 4, bytes([0x60, 0x00, (10 << 1) | 0, (1 << 5) | 1]))   # 12:00:00, 1990-01-01
    d.b('dtget', 4)
    T = []
    def t(id, fn, args, **kw):
        kw.setdefault('save', 0xFFFF); T.append(dict(id=id, fn=fn, args=args, **kw))
    DTA1 = ('a', 'dta1', 21, 23); DTA2 = ('a', 'dta2', 21, 23)
    t(0x01, 0x19, [])                                          # Dgetdrv
    t(0x02, 0x3C, [A('f1'), W(0)], save=1)                     # Fcreate F1
    t(0x03, 0x40, [SW(1), L(10), A('digits')])
    t(0x04, 0x40, [SW(1), L(0), A('buf')])
    t(0x05, 0x42, [L(0), SW(1), W(1)])
    t(0x06, 0x42, [L(5), SW(1), W(0)])
    t(0x07, 0x42, [L(20), SW(1), W(0)])
    t(0x08, 0x42, [L(-1), SW(1), W(0)])
    t(0x09, 0x42, [L(0), SW(1), W(2)])
    t(0x0A, 0x42, [L(-3), SW(1), W(2)])
    t(0x0B, 0x42, [L(2), SW(1), W(2)])
    t(0x0C, 0x3F, [SW(1), L(100), A('buf')], dump=('a', 'buf', 0, 4))
    t(0x0D, 0x3F, [SW(1), L(10), A('buf')])
    t(0x0E, 0x42, [L(0), SW(1), W(0)])
    t(0x0F, 0x3F, [SW(1), L(-1), A('buf')], dump=('a', 'buf', 0, 4))
    t(0x10, 0x42, [L(0), SW(1), W(1)])
    t(0x11, 0x3E, [SW(1)])
    t(0x12, 0x3E, [SW(1)])                                     # double Fclose
    t(0x13, 0x3D, [A('f1'), W(0)], save=2)
    t(0x14, 0x40, [SW(2), L(3), A('abc')])                     # Fwrite sur mode 0
    t(0x15, 0x3E, [SW(2)])
    t(0x16, 0x3D, [A('nofile'), W(0)])
    t(0x17, 0x3D, [A('nodirx'), W(0)])
    t(0x18, 0x3C, [A('nodirx'), W(0)])
    t(0x19, 0x3C, [A('ro'), W(1)], save=3)                     # Fcreate RO
    t(0x1A, 0x40, [SW(3), L(4), A('data4')])
    t(0x1B, 0x3E, [SW(3)])
    t(0x1C, 0x43, [A('ro'), W(0), W(0)])
    t(0x1D, 0x3D, [A('ro'), W(2)], save=4)
    t(0x1E, 0x3E, [SW(4)])
    t(0x1F, 0x3D, [A('ro'), W(1)], save=4)
    t(0x20, 0x3E, [SW(4)])
    t(0x21, 0x3C, [A('ro'), W(0)], save=4)                     # Fcreate sur RO existant
    t(0x22, 0x3E, [SW(4)])
    t(0x23, 0x56, [W(0), A('ro'), A('ro2')])                   # Frename RO
    t(0x24, 0x56, [W(0), A('ro2'), A('ro')])
    t(0xC8, 0x3D, [A('ro'), W(0)], save=4)                     # Fopen RO mode 0
    t(0xC9, 0x3E, [SW(4)])
    t(0xCB, 0x41, [A('ro')])                                   # Fdelete RO
    t(0x25, 0x43, [A('f1'), W(0), W(0)])
    t(0x26, 0x43, [A('f1'), W(1), W(0x02)])
    t(0x27, 0x43, [A('f1'), W(0), W(0)])
    t(0x28, 0x43, [A('f1'), W(1), W(0x00)])
    t(0x29, 0x43, [A('nodirx'), W(0), W(0)])
    t(0x2A, 0x43, [A('nofile'), W(0), W(0)])
    t(0x2B, 0x39, [A('subd')])
    t(0x2C, 0x39, [A('subd')])
    t(0x2D, 0x39, [A('nodirsub')])
    t(0x2E, 0x43, [A('subd'), W(0), W(0)])
    t(0x2F, 0x43, [A('subd'), W(1), W(0x00)])
    t(0x30, 0x43, [A('subd'), W(0), W(0)])
    t(0x31, 0x3C, [A('f2'), W(0)], save=5)
    t(0x32, 0x40, [SW(5), L(5), A('hello')])
    t(0x33, 0x3E, [SW(5)])
    t(0x34, 0x3A, [A('subd')])                                 # Ddelete non vide
    t(0x35, 0x3A, [A('f1')])                                   # Ddelete fichier
    t(0xCC, 0x3C, [A('subd'), W(0)])                           # Fcreate sur un dossier
    t(0xCD, 0x39, [A('f1')])                                   # Dcreate sur un fichier
    t(0x100, 0x3D, [A('subd'), W(0)], save=4)                  # Fopen sur un dossier
    t(0x101, 0x41, [A('subd')])                                # Fdelete sur un dossier
    t(0xCE, 0x3D, [A('f1'), W(0)], save=4)
    t(0xCF, 0x42, [L(0), SW(4), W(3)])                         # Fseek mode 3
    t(0xD0, 0x3E, [SW(4)])
    t(0xD2, 0x1A, [A('dta1')])
    t(0xD3, 0x3C, [A('g1'), W(0)], save=4)                     # Fdatime sans écriture
    t(0xD4, 0x57, [A('dtset'), SW(4), W(1)])
    t(0xD5, 0x3E, [SW(4)])
    t(0xD6, 0x4E, [A('g1'), W(0)], dump=('a', 'dta1', 22, 8))
    t(0xD7, 0x3C, [A('g2'), W(0)], save=4)                     # Fdatime puis Fwrite
    t(0xD8, 0x57, [A('dtset'), SW(4), W(1)])
    t(0xD9, 0x40, [SW(4), L(3), A('xyz')])
    t(0xDA, 0x3E, [SW(4)])
    t(0xDB, 0x4E, [A('g2'), W(0)], dump=('a', 'dta1', 22, 8))
    t(0xDC, 0x3C, [A('g3'), W(0)], save=4)                     # Fwrite puis Fdatime
    t(0xDD, 0x40, [SW(4), L(3), A('xyz')])
    t(0xDE, 0x57, [A('dtset'), SW(4), W(1)])
    t(0xDF, 0x3E, [SW(4)])
    t(0xE0, 0x4E, [A('g3'), W(0)], dump=('a', 'dta1', 22, 8))
    t(0x36, 0x3A, [A('nodir')])
    t(0x37, 0x1A, [A('dta1')])                                 # Fsetdta
    t(0x38, 0x4E, [A('all'), W(0)], dump=DTA1)
    for i in range(6): t(0x39 + i, 0x4F, [], dump=DTA1)
    t(0x40, 0x4E, [A('all'), W(0x10)], dump=DTA1)
    for i in range(6): t(0x41 + i, 0x4F, [], dump=DTA1)
    t(0x48, 0x4E, [A('suball'), W(0x10)], dump=DTA1)
    for i in range(4): t(0x49 + i, 0x4F, [], dump=DTA1)
    t(0x4E, 0x4E, [A('star'), W(0x10)], dump=DTA1)
    t(0x4F, 0x4F, [], dump=DTA1)
    t(0x50, 0x4E, [A('fq'), W(0)], dump=DTA1)
    t(0x51, 0x4E, [A('noall'), W(0)])
    t(0x52, 0x4E, [A('nodirall'), W(0)])
    t(0x53, 0x4E, [A('all'), W(0x08)], dump=DTA1)
    t(0x54, 0x4E, [A('subd'), W(0x10)], dump=DTA1)
    t(0x55, 0x4E, [A('suball'), W(0)], dump=DTA1)             # DTA1 : SUBD\*.* fichiers
    t(0x56, 0x1A, [A('dta2')])
    t(0x57, 0x4E, [A('all'), W(0)], dump=DTA2)
    t(0x58, 0x1A, [A('dta1')])
    t(0x59, 0x4F, [], dump=DTA1)                               # suite de DTA1
    t(0x5A, 0x47, [A('pb'), W(0)], dump=('a', 'pb', 0, 8))     # Dgetpath
    t(0x5B, 0x3B, [A('subd')])
    t(0x5C, 0x47, [A('pb'), W(0)], dump=('a', 'pb', 0, 8))
    t(0x5D, 0x3D, [A('f2r'), W(0)], save=6)
    t(0x5E, 0x3E, [SW(6)])
    t(0x5F, 0x3B, [A('dotdot')])
    t(0x60, 0x47, [A('pb'), W(0)], dump=('a', 'pb', 0, 8))
    t(0x61, 0x3B, [A('nodir')])
    t(0x62, 0x3B, [A('f1')])                                   # Dsetpath sur un fichier
    t(0x63, 0x47, [A('pb'), W(0)], dump=('a', 'pb', 0, 8))
    t(0x64, 0x3B, [A('back')])
    t(0x65, 0x3B, [A('dsubdot')])
    t(0x66, 0x47, [A('pb'), W(0)], dump=('a', 'pb', 0, 8))
    t(0x67, 0x3B, [A('back')])
    t(0x68, 0x3B, [A('dbsub')])                                # "\SUBD\" (séparateur final)
    t(0x69, 0x47, [A('pb'), W(0)], dump=('a', 'pb', 0, 8))
    t(0x6A, 0x3B, [A('back')])
    t(0x102, 0x3B, [A('submask')])                             # Dsetpath "SUBD\*.*"
    t(0x103, 0x47, [A('pb'), W(0)], dump=('a', 'pb', 0, 8))
    t(0x104, 0x3B, [A('back')])
    t(0x105, 0x3B, [A('all')])                                 # Dsetpath "*.*"
    t(0x106, 0x47, [A('pb'), W(0)], dump=('a', 'pb', 0, 8))
    t(0x107, 0x3B, [A('back')])
    # Fdatime
    t(0x70, 0x3D, [A('f1'), W(2)], save=6)
    t(0x71, 0x57, [A('dtset'), SW(6), W(1)])
    t(0x72, 0x57, [A('dtget'), SW(6), W(0)], dump=('a', 'dtget', 0, 4))
    t(0x73, 0x42, [L(0), SW(6), W(2)])
    t(0x74, 0x40, [SW(6), L(3), A('xyz')])                     # écriture APRÈS Fdatime
    t(0x75, 0x3E, [SW(6)])
    t(0x76, 0x4E, [A('f1'), W(0)], dump=('a', 'dta1', 22, 8))
    # Frename
    t(0x78, 0x3C, [A('f3'), W(0)], save=7)
    t(0x79, 0x3E, [SW(7)])
    t(0x7A, 0x56, [W(0), A('f1'), A('f3')])                    # vers un existant
    t(0x7B, 0x56, [W(0), A('f1'), A('subf1')])                 # entre dossiers
    t(0x7C, 0x56, [W(0), A('subf1'), A('f1')])
    t(0x7D, 0x56, [W(0), A('subd'), A('subx')])                # dossier
    t(0x7E, 0x56, [W(0), A('subx'), A('subd')])
    t(0x7F, 0x56, [W(0), A('nofile'), A('f3')])
    # Fdelete fichier ouvert
    t(0x80, 0x3D, [A('f3'), W(0)], save=7)
    t(0x81, 0x41, [A('f3')])
    t(0x82, 0x3E, [SW(7)])
    t(0x83, 0x41, [A('nofile')])
    t(0x84, 0x41, [A('nodirx')])
    # Fforce / Fdup
    t(0x88, 0x3C, [A('out'), W(0)], save=9)
    t(0x89, 0x45, [W(1)], save=10)                             # Fdup(1)
    t(0x8A, 0x46, [W(1), SW(9)])                               # Fforce(1, fichier)
    t(0x8B, 0x40, [W(1), L(5), A('hello')])
    t(0x8C, 0x46, [W(1), SW(10)])                              # Fforce(1, sauvegarde)
    t(0x8D, 0x40, [W(1), L(3), A('xyz')])
    t(0x8E, 0x3E, [SW(9)])
    t(0x8F, 0x3E, [SW(10)])
    t(0x90, 0x3D, [A('out'), W(0)], save=9)
    t(0x91, 0x3F, [SW(9), L(16), A('buf')], dump=('a', 'buf', 0, 8))
    t(0x92, 0x3E, [SW(9)])
    # Fforce puis Fclose du handle sous-jacent : la redirection garde le fichier ouvert
    t(0x108, 0x3C, [A('out2'), W(0)], save=11)
    t(0x109, 0x45, [W(1)], save=12)                            # Fdup(1)
    t(0x10A, 0x46, [W(1), SW(11)])
    t(0x10B, 0x3E, [SW(11)])
    t(0x10C, 0x40, [W(1), L(3), A('abc')])
    t(0x10D, 0x46, [W(1), SW(12)])
    t(0x10E, 0x3E, [SW(12)])
    t(0x10F, 0x3D, [A('out2'), W(0)], save=11)
    t(0x110, 0x3F, [SW(11), L(16), A('buf')], dump=('a', 'buf', 0, 8))
    t(0x111, 0x3E, [SW(11)])
    # Fforce par processus : l'enfant rend sa sortie à CON, le parent reste redirigé
    t(0x112, 0x3C, [A('out3'), W(0)], save=11)
    t(0x113, 0x45, [W(1)], save=12)
    t(0x114, 0x46, [W(1), SW(11)])
    t(0x115, 0x4B, [W(0), A('tprg'), A('cmdF'), L(0)])
    t(0x116, 0x40, [W(1), L(5), A('hello')])
    t(0x117, 0x46, [W(1), SW(12)])
    t(0x118, 0x3E, [SW(12)])
    t(0x119, 0x3E, [SW(11)])
    t(0x11A, 0x3D, [A('out3'), W(0)], save=11)
    t(0x11B, 0x3F, [SW(11), L(16), A('buf')], dump=('a', 'buf', 0, 8))
    t(0x11C, 0x3E, [SW(11)])
    # Fforce(1, handle du TOS jamais ouvert) sous redirection : le TOS refuse (EIHNDL),
    # la sortie reste dans le fichier — la redirection hôte ne doit pas tomber non plus
    t(0x130, 0x3C, [A('out4'), W(0)], save=11)
    t(0x131, 0x45, [W(1)], save=12)                            # Fdup(1)
    t(0x132, 0x46, [W(1), SW(11)])
    t(0x133, 0x46, [W(1), W(40)])                              # handle 40 : fermé
    t(0x134, 0x40, [W(1), L(3), A('abc')])
    t(0x135, 0x46, [W(1), SW(12)])                             # retour à l'écran : accepté
    t(0x136, 0x40, [W(1), L(3), A('xyz')])
    t(0x137, 0x3E, [SW(12)])
    t(0x138, 0x3E, [SW(11)])
    t(0x139, 0x3D, [A('out4'), W(0)], save=11)
    t(0x13A, 0x3F, [SW(11), L(16), A('buf')], dump=('a', 'buf', 0, 8))
    t(0x13B, 0x3E, [SW(11)])
    # Héritage figé à la création : Pexec 3, Dsetpath du parent, puis Pexec 4
    t(0x120, 0x3B, [A('back')])
    t(0x121, 0x4B, [W(3), A('tprg'), A('cmdJ'), L(0)], save=13)
    t(0x122, 0x3B, [A('subd')])
    t(0x123, 0x4B, [W(4), L(0), SL(13), L(0)])
    t(0x124, 0x47, [A('pb'), W(0)], dump=('a', 'pb', 0, 8))
    t(0x125, 0x3B, [A('back')])
    # Fdelete d'un fichier ouvert par un AUTRE processus
    t(0x128, 0x3D, [A('g1'), W(0)], save=11)
    t(0x129, 0x4B, [W(0), A('tprg'), A('cmdK'), L(0)])
    t(0x12A, 0x3E, [SW(11)])
    t(0x12B, 0x4E, [A('g1'), W(0)])
    # Pexec
    t(0xA0, 0x4B, [W(0), A('noprg'), A('empty'), L(0)])
    t(0xA1, 0x4B, [W(0), A('nodirprg'), A('empty'), L(0)])
    t(0xA2, 0x4B, [W(0), A('f1'), A('empty'), L(0)])
    t(0xA4, 0x4B, [W(0), A('tprg'), A('cmdP'), L(0)])          # enfant : Dsetpath SUBD
    t(0xA5, 0x47, [A('pb'), W(0)], dump=('a', 'pb', 0, 8))
    t(0xA6, 0x3D, [A('f1'), W(0)], save=6)
    t(0xA7, 0x3E, [SW(6)])
    t(0xA8, 0x3B, [A('back')])
    t(0xA9, 0x4B, [W(0), A('tprg'), A('cmdD'), L(0)])          # enfant : Dsetdrv(1)
    t(0xAA, 0x19, [])
    t(0xAB, 0x3D, [A('f1'), W(0)], save=6)
    t(0xAC, 0x3E, [SW(6)])
    t(0xAD, 0x47, [A('pb'), W(0)], dump=('a', 'pb', 0, 8))
    # Héritage : l'enfant part du dossier du parent, son Dsetpath ne remonte pas
    t(0x93, 0x3B, [A('subd')])
    t(0x94, 0x4B, [W(0), A('btprg'), A('cmdI'), L(0)])         # enfant : Dgetpath, Dsetpath \
    t(0x95, 0x47, [A('pb'), W(0)], dump=('a', 'pb', 0, 8))     # parent : toujours \SUBD
    t(0x96, 0x3B, [A('back')])
    # Attributs caché / système / archive
    t(0xBC, 0x3C, [A('h1'), W(0x02)], save=6)                  # Fcreate caché
    t(0xBD, 0x3E, [SW(6)])
    t(0xBE, 0x43, [A('h1'), W(0), W(0)])
    t(0xBF, 0x4E, [A('h1'), W(0)], dump=('a', 'dta1', 21, 1))  # masque 0 : caché+archive listé ?
    t(0xC4, 0x43, [A('h1'), W(1), W(0x04)])                    # système seul
    t(0xC5, 0x43, [A('h1'), W(0), W(0)])
    t(0xC6, 0x4E, [A('h1'), W(0)])                             # masque 0 : système seul caché
    t(0xC7, 0x4E, [A('h1'), W(0x04)], dump=('a', 'dta1', 21, 1))
    t(0xCA, 0x41, [A('h1')])
    # Séparateur final (ou « \. ») derrière un FICHIER, jokers dans un nom à créer
    for n, v in [('w1', 'W1.TXT'), ('w2', 'W2.TXT'), ('w3', 'W3.TXT'), ('w9', 'W9.TXT'),
                 ('w1s', 'W1.TXT\\'), ('w2s', 'W2.TXT\\'), ('w3s', 'W3.TXT\\.'), ('w8s', 'W8.TXT\\'),
                 ('w1x', 'W1.TXT\\X.TXT'), ('subs', 'SUBD\\'), ('nods', 'NODIR\\'), ('newd', 'NEWD'),
                 ('newds', 'NEWD\\'), ('wxs', 'WX*'), ('wqd', 'W?D'), ('wq', 'W?.TXT'), ('ws', 'W*.TXT'),
                 ('sus', 'SU*')]:
        d.s(n, v)
    for i, f in enumerate(('w1', 'w2', 'w3')):
        t(0x140 + 3 * i, 0x3C, [A(f), W(0)], save=14)
        t(0x141 + 3 * i, 0x40, [SW(14), L(5), A('hello')])
        t(0x142 + 3 * i, 0x3E, [SW(14)])
    def kept(id, f):                                           # le fichier est-il intact ?
        t(id, 0x3D, [A(f), W(0)], save=14)
        t(id + 1, 0x3F, [SW(14), L(9), A('buf')])
        t(id + 2, 0x3E, [SW(14)])
    t(0x149, 0x3D, [A('w1s'), W(0)])                           # Fopen « W1.TXT\ »
    t(0x14A, 0x43, [A('w1s'), W(0), W(0)])                     # Fattrib
    t(0x14B, 0x3C, [A('w1s'), W(0)])                           # Fcreate
    kept(0x14C, 'w1')
    t(0x14F, 0x41, [A('w2s')])                                 # Fdelete
    kept(0x150, 'w2')
    t(0x153, 0x41, [A('w3s')])                                 # Fdelete « W3.TXT\. »
    kept(0x154, 'w3')
    t(0x157, 0x41, [A('w1x')])                                 # fichier pris pour un dossier
    t(0x158, 0x3D, [A('w1x'), W(0)])
    t(0x159, 0x3C, [A('w1x'), W(0)])
    t(0x15A, 0x43, [A('w1x'), W(0), W(0)])
    t(0x15B, 0x4E, [A('w1s'), W(0x10)])                        # Fsfirst
    t(0x15C, 0x4E, [A('nods'), W(0x10)])
    t(0x15D, 0x4E, [A('subs'), W(0x10)])
    t(0x15E, 0x56, [W(0), A('w1s'), A('w9')])                  # Frename, source
    kept(0x15F, 'w1')
    t(0x162, 0x56, [W(0), A('w1'), A('w8s')])                  # Frename, destination
    kept(0x163, 'w1')
    t(0x166, 0x39, [A('newds')])                               # Dcreate « NEWD\ »
    t(0x167, 0x3A, [A('newd')])
    t(0x168, 0x39, [A('wxs')])                                 # Dcreate avec un joker
    t(0x169, 0x39, [A('wqd')])
    t(0x16A, 0x56, [W(0), A('w1'), A('wq')])                   # Frename vers un joker
    kept(0x16B, 'w1')
    t(0x16E, 0x56, [W(0), A('nofile'), A('ws')])
    t(0x16F, 0x56, [W(0), A('subd'), A('sus')])
    t(0x170, 0x3C, [A('subs'), W(0)])                          # nom final vide ou pointé
    t(0x171, 0x3C, [A('dot'), W(0)])
    t(0x172, 0x3C, [A('dotdot'), W(0)])
    t(0x173, 0x3C, [A('back'), W(0)])
    t(0x174, 0x3D, [A('subs'), W(0)])
    t(0x175, 0x41, [A('subs')])
    t(0x176, 0x43, [A('subs'), W(0), W(0)])
    t(0x177, 0x39, [A('w1x')])
    t(0x178, 0x3A, [A('w1s')])
    for i, f in enumerate(('w1', 'w2', 'w3')): t(0x179 + i, 0x41, [A(f)])
    # Ddelete du dossier courant
    t(0xB0, 0x41, [A('f2')])
    t(0xB1, 0x3B, [A('subd')])
    t(0xB2, 0x3A, [A('bsubd')])
    t(0xB3, 0x47, [A('pb'), W(0)], dump=('a', 'pb', 0, 8))
    t(0xB4, 0x3B, [A('back')])
    t(0xB5, 0x3A, [A('subd')])
    t(0xB6, 0x36, [A('dfb'), W(0)], dump=('a', 'dfb', 0, 16))
    t(0xEE, 0x48, [L(-1)])                                     # Malloc(-1)
    t(0xF0, 0x4B, [W(3), A('tprg'), A('cmdQ'), L(0)], save=8, dump=('s', 8, 8, 24))
    t(0xF1, 0x4B, [W(3), A('tprg'), A('cmdQ'), L(0)], dump=('s', 8, 0x80, 4))
    t(0xF2, 0x48, [L(-1)])
    p = Prog(d)
    p.table('main', T)
    p.table('P', [dict(id=0xC1, fn=0x3B, args=[A('subd')]),
                  dict(id=0xC2, fn=0x47, args=[A('pb'), W(0)], dump=('a', 'pb', 0, 8)),
                  dict(id=0xC3, fn=0x4C, args=[W(7)])])
    p.table('D', [dict(id=0xD1, fn=0x0E, args=[W(5)]),
                  dict(id=0xD2, fn=0x4C, args=[W(9)])])
    p.table('Q', [dict(id=0xE1, fn=0x4C, args=[W(3)])])
    p.table('I', [dict(id=0x97, fn=0x47, args=[A('pb'), W(0)], dump=('a', 'pb', 0, 8)),
                  dict(id=0x98, fn=0x3B, args=[A('back')]),
                  dict(id=0x99, fn=0x4C, args=[W(4)])])
    p.table('R', [dict(id=0xE2, fn=0x31, args=[L(0x1000), W(5)])])   # Ptermres
    p.table('F', [dict(id=0x11D, fn=0x46, args=[W(1), W(0xFFFF)]),    # Fforce(1, CON)
                  dict(id=0x11E, fn=0x40, args=[W(1), L(3), A('xyz')]),
                  dict(id=0x11F, fn=0x4C, args=[W(6)])])
    p.table('J', [dict(id=0x126, fn=0x47, args=[A('pb'), W(0)], dump=('a', 'pb', 0, 8)),
                  dict(id=0x127, fn=0x4C, args=[W(2)])])
    p.table('K', [dict(id=0x12C, fn=0x41, args=[A('g1')]),
                  dict(id=0x12D, fn=0x4C, args=[W(1)])])
    return build(p)

def mk_leak(prefix):
    # Lancé depuis A:\AUTO (TOS 1.0x) : Pexec 0 d'un enfant sur C: puis sur A:.
    d = Data()
    d.s('c', prefix + '\\T.PRG'); d.s('a', 'A:\\T.PRG'); d.s('cmdQ', b'\x01Q'); d.s('cmdR', b'\x01R')
    T = []
    def t(id, fn, args): T.append(dict(id=id, fn=fn, args=args))
    t(0x10, 0x48, [L(-1)])
    for i in range(3):
        t(0x11 + 2 * i, 0x4B, [W(0), A('c'), A('cmdQ'), L(0)]); t(0x12 + 2 * i, 0x48, [L(-1)])
    for i in range(3):
        t(0x21 + 2 * i, 0x4B, [W(0), A('a'), A('cmdQ'), L(0)]); t(0x22 + 2 * i, 0x48, [L(-1)])
    # Ptermres : le bloc gardé doit rester alloué, depuis C: comme depuis A:
    t(0x31, 0x4B, [W(0), A('c'), A('cmdR'), L(0)]); t(0x32, 0x48, [L(-1)])
    t(0x33, 0x4B, [W(0), A('a'), A('cmdR'), L(0)]); t(0x34, 0x48, [L(-1)])
    p = Prog(d); p.table('main', T)
    return build(p)
