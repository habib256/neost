"""Trois palettes par ligne, communes à quatre lignes consécutives."""
import ctypes as C
from ctypes.util import find_library
from pathlib import Path
import struct
from PIL import Image,ImageOps

lib=C.CDLL(find_library('lz4') or '/opt/homebrew/opt/lz4/lib/liblz4.dylib')
def bloc(name,data):
    buf=C.create_string_buffer(2*len(data))
    n=lib.LZ4_compress_HC(data,buf,len(data),len(buf),12)
    assert n
    Path('out/'+name+'.lz').write_bytes(struct.pack('>I',n)+buf.raw[:n])
    print(name,len(data),n)

def tableau(name,source):
    im=ImageOps.fit(source.convert("RGB"),(320,199),Image.Resampling.LANCZOS)
    bits=bytearray(160)
    encres=bytearray()
    # Le premier registre reste noir dans les bordures. La transition des
    # autres se décale de quatre pixels par mot écrit par le MOVEM.
    for y in range(0,199,4):
        pal=[]
        for l,r in [(0,111),(74,278),(238,320)]:
            zone=im.crop((l,y,r,min(y+4,199)))
            # Gris partagés sur toute la hauteur du boîtier. Conserver
            # la même encre de part et d’autre des bascules du Shifter.
            cadre=name=='cosmos' and 8<=y<=96 and l<205
            q=zone.quantize(10 if cadre else 15)
            rgb=q.getpalette()
            colors=[(0,0,0)]
            if cadre:colors.extend([(1,1,2),(2,2,3),(3,3,4),(4,4,5),(5,5,6)])
            for count,k in sorted(q.getcolors(),reverse=True):
                c=tuple(round(n*7/255) for n in rgb[3*k:3*k+3])
                if c not in colors:colors.append(c)
            for count,col in sorted(zone.getcolors(2048),reverse=True):
                if len(colors)==16:break
                c=tuple(round(n*7/255) for n in col)
                if c not in colors:colors.append(c)
            colors.extend([(0,0,0)]*(16-len(colors)))
            encres.extend(struct.pack('>16H',*[a*256+b*16+c for a,b,c in colors]))
            pal.append([tuple(round(v*255/7) for v in c) for c in colors])
        for v in range(y,min(y+4,199)):
            words=[0]*4
            for x in range(320):
                r,g,b=im.getpixel((x,v))
                # La coque satinée doit rester neutre même au voisinage
                # des nébuleuses roses et de la phosphorescence du tube.
                coque=(name=='cosmos' and 9<=v<=96 and 71<=x<=201
                       and not (86<=x<=188 and 21<=v<=87)
                       and max(r,g,b)-min(r,g,b)<65)
                best=10**7
                for k in range(16):
                    u=x-4*k
                    if coque and k>5:continue
                    if k and not coque and (abs(u-61)<9 or abs(u-225)<9):continue
                    a,h,c=pal[(u>=61)+(u>=225)][k]
                    cost=2*(r-a)**2+3*(g-h)**2+2*(b-c)**2
                    if cost<best:best=cost;idx=k
                for p in range(4):words[p]=words[p]*2+((idx>>p)&1)
                if x%16==15:
                    bits.extend(struct.pack('>4H',*words))
                    words=[0]*4
    assert len(bits)==32000 and len(encres)==4800
    Path('out/'+name+'.PIC').write_bytes(bits+encres)

def raw(n):return Path('export/'+n+'.bin').read_bytes()
for name in ['faces','title']:bloc(name,raw(name))
bloc('fontes',b''.join(map(raw,['fonte','flux','rail0','rail1'])))
bloc('faune',raw('faune'))
for name in ['vol','auto','cosmos']:tableau(name,Image.open(name+'.png'))
for j,planche in enumerate(['depart','retour']):
    sheet=Image.open(planche+'.png')
    w,h=sheet.width//2,sheet.height//2
    for i in range(4):
        x,y=i%2*w,i//2*h
        tableau('ART'+str(j*4+i),sheet.crop((x+4,y+4,x+w-4,y+h-4)))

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
