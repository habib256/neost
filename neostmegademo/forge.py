"""Lettrage arcade biseauté sur quatre plans."""
from PIL import Image,ImageDraw
from pathlib import Path
from struct import pack
def glyph(c,w,h,gold):
    # Masque de haute résolution puis taille fixe au pixel, avec une chasse
    # réduite pour les hampes. Aucun fichier de police sur la disquette.
    from PIL import ImageFont
    # Nunito (licence OFL, polices/Nunito-OFL.txt), graisse 1000 : lue dans le dépôt.
    font=ImageFont.truetype(str(Path(__file__).resolve().parent/'polices'/'Nunito-wght.ttf'),112)
    font.set_variation_by_axes([1000])
    out=Image.new('P',(w,h))
    if c==' ':return out
    big=w==32
    src=Image.new('L',(180,180))
    ImageDraw.Draw(src).text((4,4),c,font=font,fill=255,anchor='lt')
    if c=='*':
        # Étoile à six branches tracée ici : celle de la police s'empâte à cette taille.
        from math import sin,cos,pi
        src=Image.new('L',(180,180))
        for k in range(3):
            dx,dy=70*sin(k*pi/3),70*cos(k*pi/3)
            ImageDraw.Draw(src).line((90-dx,90-dy,90+dx,90+dy),fill=255,width=24)
    shape=src.crop(src.getbbox())
    width=w-(5 if big else 3)
    height=h-(6 if big else 4)
    if c in 'I1.':width=round(width*(.45 if c=='I' else .67))
    if c=='.':height=width//2
    if c=='-':height=max(2,height//5)
    if c in '+*':height=width=round(width*.8)
    if c in 'aeonru':height=round(height*.79)
    y0=(h-height-2)//2 if c in '-+*' else h-height-(4 if big else 3)
    x0=(w-width-2)//2
    mask=shape.resize((width,height),Image.Resampling.LANCZOS)
    body={(x+x0,y+y0) for x in range(width) for y in range(height) if mask.getpixel((x,y))>=116}
    # Profondeur violette, double filet et reflet de l'horizon.
    for depth in range(4 if big else 2,0,-1):
        for x,y in body:
            out.putpixel((x+(depth+1)//2,y+depth),4 if depth>1 else (11 if gold else 5))
    for x,y in body:
        u=(y-y0)*16//height
        ramp=[15,14,14,14,13,13,13,12,11,15,14,13,13,12,12,13] if gold else [9,8,8,8,7,7,7,6,5,9,8,7,7,6,6,7]
        col=ramp[u]
        light=15 if gold else 9
        if (x+y//2)%19 in (2,3) and u<8:col=min(light,col+1)
        if (x,y-1) not in body:col=light
        elif (x,y+1) not in body:col=12 if gold else 6
        elif (x-1,y) not in body:col=14 if gold else 8
        elif (x+1,y) not in body:col=11 if gold else 5
        elif big and (x,y-2) not in body:col=light-1
        elif big and (x+2,y) not in body:col=12 if gold else 6
        out.putpixel((x,y),col)
    return out

def strips(img):
    for x in range(0,img.width,16):
        for y in range(img.height):
            row=[img.getpixel((x+j,y)) for j in range(16)]
            for p in range(4):yield sum(((v>>p)&1)<<(15-j) for j,v in enumerate(row))

def layout():
    refs=[r.split('|') for r in Path('references.txt').read_text().splitlines()]
    refs.insert(30,['VERHILLE Arnaud','SPECIAL GREETINGS'])
    widths=[max(len(a),(len(b)+1)//2) for a,b in refs]
    rest=500-sum(widths)
    assert rest>=64
    pos=0
    for i,((a,b),n) in enumerate(zip(refs,widths)):
        width=n+(i+1)*rest//32-i*rest//32
        yield 2*pos+width,a,b
        pos+=width

def build():
    rows=[[' ']*1022,[' ']*1022]
    # Deux mots par capitale, un mot par petite lettre.
    rows[0]=[(' ',0)]*1022
    for x,a,b in layout():
        rows[0][x-len(a):x+len(a)]=[(c,k) for c in a for k in (0,1)]
        rows[1][x-len(b)//2:x-len(b)//2+len(b)]=list(b)
    rows[1]=[(c,0) for c in rows[1]]
    line='    YM HEROES   *   MAD MAX   *   BIG ALEC   *   TAO   *   SCAVENGER   *   JESS   *   505   *   DMA-SC   *   XIA   *   NeoST   '
    rows.append([(c,0) for c in (line*5)[:522]])
    data,indices=[],[]
    offset=0
    with open('out/forge.i','w') as f:
        for i,(row,w,h,p) in enumerate(zip(rows,[32,16,16],[36,22,16],[4,4,8])):
            chars=sorted(set(c for c,k in row))
            assert all(c.isascii() and c.isprintable() for c in chars)
            print(f'Police{i} equ {len(data)*2}\nCache{i} equ {offset}\nTexte{i} equ {len(indices)*2}',file=f)
            for c in chars:data.extend(strips(glyph(c,w,h,i==0)))
            indices.extend((chars.index(c)*(w//16)+k)*p*h*4 for c,k in row)
            offset+=len(chars)*(w//16)*p*h*16
            print(f'FinCache{i} equ {offset}',file=f)
        assert offset<=311040,offset
    for name,words in [('fonte',data),('flux',indices)]:
        Path('export/'+name+'.bin').write_bytes(pack('>'+str(len(words))+'H',*words))

    # Traverse d'acier, ailettes et cabochons de cuivre.
    for j,title in enumerate(['THANK YOU','NeoST']):
        im=Image.new('P',(320,36))
        d=ImageDraw.Draw(im)
        for y,c in enumerate([4,7,5,4,0,10,13,11,10]):
            d.line((0,y,319,y),c)
        for side in range(2):
            for x in range(0,158-len(title)*(10 if j==0 else 8)):
                for y in range(10,36):
                    r=abs(y-22)
                    k=(x+r)%14
                    v=0
                    if r<10 and x>r and x+r<155-len(title)*(10 if j==0 else 8):
                        v=[4,5,7,8,7,6,5,4,4,4][r] if k<10 else 0
                    if abs(x-18)+r<14:v=[9,9,14,13,12,11,10,15,12,10,6,9,5,4][abs(x-18)+r]
                    im.putpixel((319-x if side else x,y),v)
        if not j:
            for i,c in enumerate(title):im.paste(glyph(c,20,25,True),(70+20*i,11))
        if j:im=im.transpose(Image.Transpose.FLIP_TOP_BOTTOM)
        if j:
            im.paste(0,(118,0,202,26))
            for i,c in enumerate(title):im.paste(glyph(c,16,19,True),(120+16*i,4))
        Path('export/rail%d.bin'%j).write_bytes(pack('>2880H',*(v for y in range(36) for v in strips(im.crop((0,y,320,y+1))))))

if __name__=='__main__':build()
