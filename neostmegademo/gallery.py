"""Illustrations Spectrum 512 et blocs compressés du spectacle.

Chaque illustration passe par le convertisseur de NeoST (src/util/Spectrum512,
outil out/spectrum512) : 48 couleurs par ligne, règle de position du format .SPU,
celle que Ligne512.s produit (mesurée par regle.py). Sur le disque, huit pistes
par image : les palettes compactées (format décrit dans Spectrum.s, Palettes512)
et les bits des lignes 174 à 199, préparés pendant la lecture, puis les lignes 1
à 173. La continuité entre lignes est réglée image par image pour que les
palettes tiennent dans la place restante.
"""
import ctypes as C
from ctypes.util import find_library
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import struct,subprocess,tempfile
from PIL import Image,ImageOps

lib=C.CDLL(find_library('lz4') or '/opt/homebrew/opt/lz4/lib/liblz4.dylib')
def bloc(name,data):
    buf=C.create_string_buffer(2*len(data))
    n=lib.LZ4_compress_HC(data,buf,len(data),len(buf),12)
    assert n
    Path('out/'+name+'.lz').write_bytes(struct.pack('>I',n)+buf.raw[:n])
    print(name,len(data),n)

PISTES=8*4608
BITS=199*160
PLACE=PISTES-BITS

def flux(palettes):
    """Palettes compactées, lues par Palettes512 (Spectrum.s)."""
    bits=[]
    octets=bytearray()
    def couleur(w):
        r,g,b=w>>8&7,w>>4&7,w&7
        octets.append(r<<5|g<<2|b>>1)
        bits.append(b&1)
    for y in range(199):
        for s in range(48):
            if s%16==0:
                assert palettes[y*48+s]==0
                continue
            w=palettes[y*48+s]
            assert w&0xf888==0
            if y==0:couleur(w)
            elif w==palettes[y*48+s-48]:bits.append(0)
            else:
                bits.append(1)
                couleur(w)
    bits+=[0]*(-len(bits)%32)
    champ=bytes(int(''.join(map(str,bits[i:i+8])),2) for i in range(0,len(bits),8))
    return struct.pack('>H',2+len(champ))+champ+octets

def relit(donnees):
    """Décodage de référence, identique à Palettes512."""
    debut=struct.unpack('>H',donnees[:2])[0]
    octets=iter(donnees[debut:])
    bits=(b>>(7-k)&1 for b in donnees[2:debut] for k in range(8))
    def couleur():
        v=next(octets)
        return (v>>5)<<8|(v>>2&7)<<4|(v&3)<<1|next(bits)
    sortie=[]
    for y in range(199):
        for s in range(48):
            if s%16==0:sortie.append(0)
            elif y==0 or next(bits):sortie.append(couleur())
            else:sortie.append(sortie[-48])
    return sortie

def convertit(source,spu,keep):
    subprocess.run(['out/spectrum512','--keep',str(keep),source,spu],check=True)
    donnees=Path(spu).read_bytes()
    return donnees,flux(struct.unpack('>9552H',donnees[32000:]))

def tableau(name,source):
    im=ImageOps.fit(source.convert("RGB"),(320,199),Image.Resampling.LANCZOS)
    with tempfile.TemporaryDirectory() as tmp:
        ppm=str(Path(tmp)/'source.ppm')
        im.save(ppm)
        spu='out/'+name+'.SPU'
        # Garder le plus de fidélité possible : la plus petite continuité qui tient.
        bas,haut=None,200
        while True:
            donnees,f=convertit(ppm,spu,haut)
            if len(f)<=PLACE:break
            bas,haut=haut,haut*2
        retenu=(haut,donnees,f)
        if bas is not None:
            for _ in range(5):
                milieu=(bas+haut)//2
                donnees,f=convertit(ppm,spu,milieu)
                if len(f)<=PLACE:haut,retenu=milieu,(milieu,donnees,f)
                else:bas=milieu
        keep,donnees,f=retenu
    Path(spu).write_bytes(donnees)
    palettes=struct.unpack('>9552H',donnees[32000:])
    assert relit(f)==list(palettes)
    assert donnees[:160]==bytes(160)
    # Deux premières pistes : palettes puis fin des bits (lignes 174 à 199),
    # préparées pendant la lecture. Six suivantes : lignes 1 à 173.
    bits=donnees[160:32000]
    Path('out/'+name+'.PIC').write_bytes(f.ljust(PLACE,b'\0')+bits[6*4608:]+bits[:6*4608])
    print(name,'continuité',keep,'palettes',len(f),'octets sur',PLACE)

def raw(n):return Path('export/'+n+'.bin').read_bytes()
for name in ['faces','title']:bloc(name,raw(name))
bloc('fontes',b''.join(map(raw,['fonte','flux','rail0','rail1'])))
bloc('faune',raw('faune'))
travaux=[(name,Image.open(name+'.png')) for name in ['vol','auto','cosmos']]
# Les planches portent quatre vues chacune ; six sont montrées.
for j,planche in enumerate(['depart','retour']):
    sheet=Image.open(planche+'.png')
    w,h=sheet.width//2,sheet.height//2
    for i in range(4):
        if j*4+i in (0,2):continue
        x,y=i%2*w,i//2*h
        travaux.append(('ART'+str(j*4+i),sheet.crop((x+4,y+4,x+w-4,y+h-4))))
with ThreadPoolExecutor(3) as ex:
    list(ex.map(lambda t:tableau(*t),travaux))

# Spécialiser le bandeau par couleur. Un registre nul remplace les quatre
# masquages par mot et l'écriture à rebours dispense des déplacements.
lignes=[]
motifs={}
for plans in struct.iter_unpack('>4H',raw('encres')):
    assert set(plans)<={0,65535}
    nom=motifs.setdefault(plans,'Teinte'+str(len(motifs)))
    lignes.append('    dc.l '+nom)
for plans,nom in motifs.items():
    lignes.extend([nom,'    rept 20','    roxl.w -(a1)','    move.w (a1),d2'])
    for plan in reversed(plans):
        lignes.append('    move.w '+('d2' if plan else 'd4')+',-(a0)')
    lignes.extend(['    endr','    rts'])
Path('out/encres.i').write_text('\n'.join(lignes)+'\n')
