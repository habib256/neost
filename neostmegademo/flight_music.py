"""« Courant ascendant », composition originale pour les trois voix du YM2149.
Une double croche dure six VBL. La piste se déroule sur 32 mesures à 125 BPM."""
from math import sin,pi
from pathlib import Path
from struct import pack
# Fondamentale, tierce, quinte, couleur et motif de réponse.
accords=[(38,3,7,10),(34,4,7,11),(41,4,7,9),(36,4,7,9),
         (38,3,7,10),(34,4,7,9),(31,3,7,10),(33,4,7,10)]
motifs=[
 [74,None,None,77,81,None,79,None,77,None,None,72,74,None,69,None],
 [70,None,74,None,77,None,None,81,None,79,77,None,74,None,None,None],
 [72,None,None,69,72,None,77,None,None,81,None,84,81,None,77,None],
 [79,None,None,None,76,None,72,None,67,None,72,None,76,77,79,None],
 [81,None,None,84,86,None,None,None,81,None,77,None,74,None,72,None],
 [70,None,None,72,74,None,77,None,81,None,None,82,81,None,77,None],
 [79,None,None,74,70,None,None,74,77,None,79,None,82,None,86,None],
 [85,None,None,81,76,None,73,None,69,None,73,None,76,79,81,85]]
def periode(note):
    return min(4095,max(1,round(135080/(440*2**((note-69)/12)))))
out=bytearray()
for mesure in range(32):
    partie=mesure//8
    indice=mesure%8
    base,t,q,s=accords[indice]
    for i in range(96):
        pas,v=divmod(i,6)
        # Grosse caisse accordée, puis basse syncopée.
        grave=base+[0,12,0,7,0,0,12,7,0,12,0,7,0,7,12,0][pas]
        if pas%4==0 and v<3:grave+=19-8*v
        va=[15,14,13,12,11,10][v]-(2 if pas%2 else 0)
        # Arpège et caisse claire partagent la deuxième voix.
        arp=[0,t,q,s,q,t,q,12][(i//(3 if partie==0 else 2))%8]
        medium=base+24+arp
        vb=[10,9,8,9,8,7][v]
        caisse=pas in (4,12) or (indice==7 and pas in (13,14,15))
        bruit=0
        mix=0x38
        if caisse and v<4:
            bruit=8+v*2;mix=0x28;medium=54-v*2;vb=14-v
        elif pas%2==0 and v==0:
            bruit=1;mix=0x2a;vb=10
        note=motifs[indice][pas]
        if note is not None:
            age=0
            aigu=note-(12 if partie==2 else 0)
        vc=max(5,13-age//2)
        if partie==0 and indice<2:vc=0
        if partie==3 and age>3:vc+=1
        pc=periode(aigu+(.16*sin(2*pi*age/7) if age>=5 else 0))
        out.extend(pack('<HHHBBBBB',periode(grave),periode(medium),pc,bruit,mix,va,vb,vc))
        age+=1
Path('export/vol.ymraw').write_bytes(out)

# Variante longue. Le motif reste calé à 125 BPM et change de registre à chaque tableau.
import struct
suite=bytearray()
# Les solides pleins ajoutent 42 noires après le papillon. La phase rythmique continue.
SOLIDES,AJOUT=18034,1008
for horloge in range(30000+AJOUT):
    pos=11*(horloge%3072)
    a,b,c,noise,mix,va,vb,vc=struct.unpack_from('<HHHBBBBB',out,pos)
    frame=horloge if horloge<SOLIDES else horloge-AJOUT
    if SOLIDES<=horloge<SOLIDES+AJOUT:
        # Basse doublée sur la noire, mélodie à l'octave une mesure sur deux.
        if horloge%24<12:a=min(4095,a*2)
        if horloge%192<96:c=max(1,c//2)
        if mix==56 and horloge%48>=24:b=max(1,b//2)
    elif frame<750:
        va=max(0,va-4)
        if frame<384:vc=0
    elif frame<1798:
        va=max(0,va-4)
        vb=max(0,vb-3)
    elif frame<3960:pass
    elif frame<4960:
        b=max(1,b//2) if mix==56 else b
        vc=max(0,vc-2)
    elif frame<7122:
        c=min(4095,c*2)
    elif frame<11058:
        if frame%24>=12:a=max(1,a//2)
        if 9042<=frame<10050 and mix==56:b=max(1,b//2)
    elif frame<13122:
        if frame%24>=12:c=max(1,c//2)
    elif frame<18034:
        va=max(0,va-(6,3,1,4)[max(0,(frame-14034)//1000)])
        if 15034<=frame<16034 and frame%48<24:b=min(4095,b*2)
        if 16034<=frame<17034 and mix==56:b=max(1,b//2)
        c=max(1,c//2)
    elif frame<20196:
        if frame%24>=12:a=max(1,a//2)
        if 9042<=frame<10050 and mix==56:b=max(1,b//2)
    elif frame<25108:
        if frame%48<24:c=min(4095,c*2)
    elif frame<29000:
        if mix==56:b=min(4095,b*2)
    else:
        fade=max(0,frame-29850)//10
        va,vb,vc=[max(0,x-fade) for x in (va,vb,vc)]
    suite.extend(pack('<HHHBBBBB',a,b,c,noise,mix,va,vb,vc))
Path('export/megademo.ymraw').write_bytes(suite)
# Adresses relatives dans les dictionnaires. Les volumes sont alignés sur six octets.
notes=bytearray()
partition=bytearray()
index={}
for i in range(0,len(suite),66):
    for l,r in [(0,2),(2,4),(4,6),(6,11)]:
        bloc=b''.join(suite[k+l:k+r]+bytes((r-l)%2) for k in range(i,i+66,11))
        if bloc not in index:
            index[bloc]=len(notes)
            notes.extend(bloc)
        partition.extend(pack('>h',index[bloc]))
Path('export/notes.bin').write_bytes(notes)
Path('export/partition.bin').write_bytes(partition)
