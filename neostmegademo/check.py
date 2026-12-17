"""Contrôles des deux machines, sur captures NeoST PAL espacées de 37 VBL."""
import sys,wave,array
from pathlib import Path
from PIL import Image,ImageChops

scenes=[('title', 8), ('portrait', 25), ('art1', 45), ('flight', 66), ('coral', 89), ('vol', 109), ('water', 130), ('auto', 152), ('road', 168), ('coast', 202), ('art3', 231), ('caldera', 246), ('boss', 258), ('art4', 273), ('morph', 291), ('eagle', 307), ('horse', 328), ('butterfly', 352), ('solids', 366), ('monitor', 375), ('art5', 371), ('tunnel', 392), ('cosmos', 414), ('overscan', 466), ('art6', 513), ('cube', 536), ('art7', 572), ('credits', 590)]
# Les solides pleins ont décalé de 1008 trames tout ce qui suit le papillon.
AJOUT=1008
scenes=[(n,t+AJOUT/50 if n in ('art5','tunnel','cosmos','overscan','art6','cube','art7','credits') else t) for n,t in scenes]
def rendu(nom):
    """Image attendue d'une illustration : décodage de out/NOM.SPU par la règle du
    format, que Ligne512.s reproduit (regle.py). Niveaux ST 0 à 7 par composante."""
    import struct
    donnees=Path('out/'+nom+'.SPU').read_bytes()
    mots=struct.unpack('>16000H',donnees[:32000])
    palettes=struct.unpack('>9552H',donnees[32000:])
    sortie=bytearray()
    for y in range(199):
        for x in range(320):
            g=mots[(y+1)*80+(x>>4)*4:(y+1)*80+(x>>4)*4+4]
            c=sum((g[p]>>(15-(x&15))&1)<<p for p in range(4))
            x1=10*c+(-5 if c&1 else 1)
            v=palettes[y*48+c+(16 if x>=x1 else 0)+(16 if x>=x1+160 else 0)]
            sortie+=bytes((v>>8&7,v>>4&7,v&7))
    return bytes(sortie)
ILLUSTRATIONS={'art1':'ART1','vol':'vol','auto':'auto','art3':'ART3','art4':'ART4','art5':'ART5',
               'cosmos':'cosmos','art6':'ART6','art7':'ART7'}
ATTENDU={}

def inspect(root,model):
    frames=sorted(root.glob('f*.ppm'))
    def label(f):
        return int(f.stem[1:])
    def read(f):
        with Image.open(f) as im:return im.convert('RGB')
    # Le bleu nuit apparaît au premier VBL de la partition.
    start=next(label(f) for f in frames if read(f).getpixel((40,10))==(0,0,34))
    print(model,'first title sample',start)
    assert start < (1900 if model=='ST' else 2394)
    assert len(frames)==(37500+AJOUT)//37 and all(label(f)==37*(k+1) and f.stat().st_size>=416*285*3
        for k,f in enumerate(frames)),(model,'missing capture')
    def shot(seconds):
        target=start+seconds*50
        return read(min(frames,key=lambda f:abs(label(f)-target)))
    rows=[]
    vues=set()
    for name,t in scenes:
        a,b=shot(t),shot(t+1)
        assert a.size==b.size==(416,285)
        region=(48,38,368,218)
        changed=ImageChops.difference(a.crop(region),b.crop(region)).getbbox()
        if name.startswith('art') or name in ('vol','auto','cosmos'):
            colors=len(a.crop((48,38,368,238)).getcolors(65536))
            assert colors>=120 and a.tobytes()==b.tobytes(),(model,name,colors)
            assert shot(t+4).tobytes()==a.tobytes(),(model,name,'duration')
            assert a.tobytes() not in vues,(model,name,'duplicate')
            vues.add(a.tobytes())
            # Chaque pixel est celui du convertisseur : 48 couleurs par ligne, à la
            # position que donne la règle du format .SPU.
            nom=ILLUSTRATIONS[name]
            if nom not in ATTENDU:ATTENDU[nom]=rendu(nom)
            vue=bytes(v//34 for v in a.crop((48,39,368,238)).tobytes())
            faux=sum(1 for i in range(0,len(vue),3) if vue[i:i+3]!=ATTENDU[nom][i:i+3])
            assert faux==0,(model,name,faux,'pixels')
            if name=='cosmos':
                # Partie gauche du boîtier, sur toute sa hauteur : un gris, à peine
                # bleuté comme l'original, sans point coloré (niveaux ST). Le liseré
                # cyan de l'original, au coin (72, 12) de l'image, reste hors cadre.
                for _,col in a.crop((121,52,133,129)).getcolors(65536):
                    r,g,b=(v//34 for v in col)
                    assert abs(r-g)<=1 and 0<=b-min(r,g)<=2,(model,'monitor',col)
                a.crop((48,38,368,238)).save('tests/1040-'+model+'.png')
            print(model,name,colors,'colors')
        else:assert changed,(model,name)
        def mask(im):
            r,g,b=im.crop(region).split()
            return ImageChops.subtract(r,b).point(lambda v:255 if v>60 else 0).histogram()[255]
        # Billes visibles : 389 à 1 321 pixels orangés depuis leur dégradé unique, 0 sans elles.
        if name=='flight':assert mask(a)>300
        if name=='coral':assert mask(a)>500
        if name=='water':
            # Le dernier reflet doit rester dans la palette du lac jusqu'au bord droit.
            for sec in range(119,142):
                last=shot(sec).crop((48,217,368,218))
                assert all(c not in {(34,170,238),(34,102,170),(102,238,238)}
                           for _,c in last.getcolors(320)),(model,sec)
            lake=(48,133,368,218)
            assert len(a.crop(lake).getcolors(65536))>=9
            assert a.crop(lake).tobytes()!=b.crop(lake).tobytes()
        if name=='road':
            sky=(48,38,368,101)
            # Les palmes traversent le ciel mais la ville doit rester fixe.
            ref=a.crop(sky)
            for sec in range(164,220):
                vue=shot(sec)
                diff=ImageChops.difference(ref,vue.crop(sky)).convert('L')
                assert diff.histogram()[0]>320*63*.84,(model,sec)
                assert vue.crop((48,186,368,217)).tobytes().count(bytes((102,68,136)))>1900
            assert len(a.crop((48,145,368,217)).getcolors(65536))>=7
        if name in ('caldera','boss'):
            assert len(a.crop(region).getcolors(65536))>=13
            assert a.crop(region).tobytes().count(bytes((238,136,34)))>1500
        if name=='tunnel':
            hist=a.crop(region).getcolors(65536)
            assert len(hist)>=12 and max(count for count,color in hist)<16000
        if name=='morph':
            assert len(a.crop(region).getcolors(65536))>=6
        if name in ('eagle','horse','butterfly','solids','monitor'):
            # Volumes pleins : compter les encres propres à l'animal, hors halos.
            from faune3d import ANIMAUX,ciels
            n=min(3,('eagle','horse','butterfly','solids','monitor').index(name))
            encres={tuple((int(c,16)>>k&7)*34 for k in (8,4,0)) for i,c in
                    enumerate(ANIMAUX[n]['palette'].split()) if i not in (0,2,6,15)}
            encres-={tuple((c>>k&7)*34 for k in (8,4,0)) for c in ciels()[256*n:256*n+256]}
            plein=sum(c for c,col in a.crop(region).getcolors(65536) if col in encres)
            assert plein>300,(model,name,plein)
            # Chaque bande du ciel garde sa teinte jusqu'au bord gauche, à toute date.
            for sec in range(t-3,t+(2 if name=='monitor' else 8)):
                vue=shot(sec)
                for y in range(38,218,6):
                    bande=vue.crop((48,y,56,y+6)).getcolors()
                    assert max(c for c,_ in bande)>=40,(model,name,sec,y,bande)
            print(model,name,plein,'solid pixels')
        if name=='overscan':
            for sec in range(424,501):
                bar=shot(sec+AJOUT/50).crop((48,258,368,259))
                assert bar.getpixel((0,0))!=(0,0,34) and len(bar.getcolors())==1,(model,sec)
        rows.append(a.crop((48,32,368,264)))
        print(model,name,'ok')
    animaux=Image.new('RGB',(640,540))
    for j,k in enumerate([307,312,328,333,349,352]):
        animaux.paste(shot(k).crop(region),(320*(j%2),180*(j//2)))
    animaux.save('tests/Bestiaire-'+model+'.png')
    corniche=Image.new('RGB',(640,540))
    for i,k in enumerate([163,176,185,194,207,218]):
        corniche.paste(shot(k).crop(region),(320*(i%2),180*(i//2)))
    corniche.save('tests/Corniche-'+model+'.png')
    # La photo utilise les 200 lignes. Après sa disparition, les marges
    # au-dessus et au-dessous du bandeau doivent rester bleu nuit.
    for f in frames:
        if 2730<=label(f)-start<4940:
            vue=read(f)
            for y in (218,232):
                assert vue.crop((48,y,368,y+6)).getcolors()==[(1920,(0,0,34))],(model,f,y)
    # Vérifier le sens du mouvement sur les colonnes communes à deux trames.
    for y,h,dx in [(54,36,-4),(101,22,-4),(151,16,2)]:
        def ruban(f):
            return read(f).crop((48,38+y,368,38+y+h))
        groupe=[f for f in frames if 21200<label(f)-start-AJOUT<25050]
        count=0
        for f,g in zip(groupe,groupe[1:]):
            d=(label(g)-label(f))*dx
            x=max(0,-d)
            a=ruban(f).crop((x,0,x+320-abs(d),h))
            b=ruban(g).crop((x+d,0,x+d+320-abs(d),h))
            if len(a.getcolors())>1 and a.tobytes()==b.tobytes():count+=1
        print(model,'scroll',dx,'matching pairs',count)
        assert count>20
    # Reconstruire les références depuis les données planaires du programme.
    # Retenir, parmi les vues du cube, la plus proche de chaque image de face.
    from PIL import ImageStat
    from artwork import palette,rgb
    packed=Path('export/faces.bin').read_bytes()
    def texture(i,phase=0):
        image=Image.new('RGB',(112,40 if i<4 else 64))
        for y in range(image.height):
            for x in range(112):
                if i<4:
                    # Les cinq autres phases du tunnel suivent les vues planes.
                    offset=(81536+(phase-1)*2240 if phase else i*16800+14560)+(x//8*40+y)*4
                    bits=packed[offset:offset+4]
                else:
                    offset=67200+(2*i-7)*3584+(y*7+x//16)*8+(x//8&1)
                    bits=packed[offset:offset+8:2]
                index=sum(((b>>(7-(x&7)))&1)<<j for j,b in enumerate(bits))
                image.putpixel((x,y),rgb(palette[index]))
        return image.resize((112,120),Image.Resampling.NEAREST)
    serrees=sorted((root/'cube').glob('f*.ppm'))
    assert len(serrees)==350,(model,'cube captures')
    candidats=[read(f).crop((160,68,272,188)) for f in serrees]
    board=Image.new('RGB',(372,264),(0,0,17))
    matches=[]
    for i,nom in enumerate(['pilot','lake','vortex','logo','car','ST']):
        references=[texture(i,k).resize((20,20)) for k in range(6 if nom=='vortex' else 1)]
        def erreur(view):
            petite=view.resize((20,20))
            return min(sum(ImageStat.Stat(ImageChops.difference(q,petite)).mean)/3 for q in references)
        meilleur=min(candidats,key=erreur)
        matches.append(candidats.index(meilleur))
        print(model,nom,'texture error',round(erreur(meilleur),1))
        assert erreur(meilleur)<35,(model,nom)
        board.paste(meilleur,(6+124*(i%3),6+132*(i//3)))
    assert len(set(matches))==6
    board.save('tests/Cube-'+model+'.png')
    # Comparer chaque colonne de pixels avec la fonte originale.
    from forge import layout,glyph
    from functools import lru_cache
    glyph=lru_cache(None)(glyph)
    def signature(img):
        return img.transpose(Image.Transpose.TRANSPOSE).tobytes()
    # Caler les silhouettes sur la première ouverture observée, la durée
    # de lecture dépendant du lecteur et de la position de la disquette.
    debut=next(label(f)-start for f in frames if 21080<label(f)-start-AJOUT<21250
               and read(f).getpixel((48,258))==(136,170,238))
    print(model,'first open border sample',debut)
    for w,h,y in [(32,36,54),(16,22,101)]:
        reel=Image.new('P',(16400,h))
        for x,a,b in layout():
            line=a if w==32 else b
            left=16*x-(len(line)//2*16 if w==16 else len(line)*16)
            for i,c in enumerate(line):reel.paste(glyph(c,w,h,w==32),(left+i*w,0))
        for i,(x,a,b) in enumerate(layout()):
            t=max(25,4*x-40)
            im=shot((debut+t-18)/50)
            sig=signature(im.crop((48,38+y,368,38+y+h)).convert('L').point(lambda v:255 if v>8 else 0))
            ref=signature(reel.crop((max(0,t*4-260),0,t*4+580,h)).point(lambda v:255 if v else 0))
            assert sig in ref and any(sig),(model,i,a,b,w)
    print(model,'32 centre scroll entries ok')
    # Le même logo retrouve sa seconde accroche à la boucle suivante.
    def accroche(t):
        return shot(t).crop((48,184,368,192)).convert('L').point(lambda v:255 if v>45 else 0).tobytes()
    # Le dégradé mobile du texte fait varier quelques pixels d'une trame à l'autre.
    assert any(accroche(7)) and accroche(608+AJOUT/50) in {accroche(5.5+k/2) for k in range(8)}
    assert shot(608+AJOUT/50).crop((48,63,368,168)).tobytes()!=shot(535+AJOUT/50).crop((48,63,368,168)).tobytes()
    assert mask(shot(666+AJOUT/50))>500
    assert read(frames[-1]).getpixel((200,150))==(0,238 if model=='ST' else 255,0)
    with wave.open(str(root/'sound.wav')) as w:
        for _,t in scenes:
            w.setpos(round((start+50*t)*w.getframerate()//50))
            samples=array.array('h',w.readframes(w.getframerate()))
            assert max(samples)-min(samples)>500
    print(model,'audio samples and GEM ok')
    return rows

if __name__=='__main__':
    for model,path in zip(['ST','STE'],sys.argv[1:]):
        if path=='-':continue
        views=inspect(Path(path),model)
        board=Image.new('RGB',(664,8+240*((len(views)+1)//2)),(6,6,24))
        for i,view in enumerate(views):
            board.paste(view,(8+328*(i%2),8+240*(i//2)))
        board.save('tests/NeoST-Megademo-'+model+'.png')
