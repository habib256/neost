"""Encodage de l'illustration et des six faces dans la palette ST commune."""
from PIL import Image
from pathlib import Path
import math
from worlds import lake,vortex
from lettering import glyph
palette=[0x001,0x577,0x026,0x777,0x102,0x215,0x336,0x547,
         0x301,0x512,0x733,0x754,0x766,0x134,0x157,0x775]
def rgb(v):return tuple(((v>>s)&7)*34 for s in (8,4,0))
def convert(im):
    pal=Image.new('P',(1,1))
    pal.putpalette([x for k in palette for x in rgb(k)])
    return im.convert('RGB').quantize(palette=pal,dither=Image.Dither.NONE)
def mini(grid,pal):
    pic=Image.new('RGB',(320,len(grid)))
    pic.putdata([rgb(pal[i]) for row in grid for i in row])
    return convert(pic)
def construct(letter,planes,save):
    pilot=convert(Image.open('pilot.png').resize((320,180),Image.Resampling.LANCZOS))
    def mark(im,s,x,y,k,dy):
        for d in [2,0]:
            for i,c in enumerate(s):
                for v in range(7*k):
                    for u in range(8*k):
                        if glyph(c,v//k,letter)&(128>>(u//k)):
                            im.putpixel((x+u+i*8*k+d,y+v+d),4 if d else dy[v*7//(7*k)])
    def mot(im,texte,x,y,haut,large,rampe,clair,sombre):
        # Rubik (licence OFL, polices/Rubik-OFL.txt), graisse 900. Chrome par rangée, filet clair
        # en haut, sombre en bas ; un liseré sombre et une ombre adoucissent les bords.
        from PIL import ImageFont,ImageDraw
        f=ImageFont.truetype(str(Path(__file__).resolve().parent/'polices'/'Rubik-wght.ttf'),haut*11)
        f.set_variation_by_axes([900])
        l,t,r,b=f.getbbox(texte)
        src=Image.new('L',(r-l+8,b-t+8))
        ImageDraw.Draw(src).text((4-l,4-t),texte,font=f,fill=255)
        src=src.crop(src.getbbox())
        cap=f.getbbox('N')
        m=src.resize((large,round(src.height*haut/(cap[3]-cap[1]))),Image.Resampling.LANCZOS)
        corps={(u,v) for u in range(m.width) for v in range(m.height) if m.getpixel((u,v))>=128}
        bord={(u+a,v+b) for u,v in corps for a in (-1,0,1) for b in (-1,0,1)}-corps
        for d in (3,2):
            for u,v in corps:im.putpixel((x+u+d,y+v+d),4)
        for u,v in bord:im.putpixel((x+u,y+v),4)
        for u,v in corps:
            col=rampe[min(len(rampe)-1,v*len(rampe)//haut)]
            if (u,v-1) not in corps:col=clair
            elif (u,v+1) not in corps:col=sombre
            im.putpixel((x+u,y+v),col)
    mot(pilot,'NeoST',10,16,28,124,[3,1,1,14,14,2,2,4,9,10,11,12,12,3],3,6)
    mot(pilot,'Megademo',11,52,15,126,[15,15,15,11,11,10,10,9,9],3,8)
    def planar(pic):
        return [v for j in range(pic.height) for v in planes([pic.getpixel((x,j)) for x in range(pic.width)])]
    save('pilote',planar(pilot))
    sky=lake()
    sky+=sky[-1:7:-1]
    sunset=mini(sky,[1,0x577,0x235,0x777,0x102,0x213,0x325,0x436,0x635,0x735,0x743,0x753,0x764,0x775,0x776,0x777])
    tube=mini(vortex(),[1,0x577,0x246,0x777,1,0x103,0x214,0x425,0x636,0x746,0x777,0x477,0x157,0x036,0x024,0x012])
    title=Image.new('P',(160,160),0)
    for i in range(1,159):
        for y in [12,16,144,148]:title.putpixel((i,y),14 if y%3 else 7)
    mark(title,'NeoST',1,41,4,[3,1,14,6,7,12,3])
    mark(title,'Megademo',16,88,2,[3,15,12,11,10,11,12])
    strips=bytearray()
    for face in [pilot.crop((137,0,317,180)),sunset.crop((74,0,254,180)),tube.crop((50,0,270,220)),title]:
        for n in range(1,15):
            small=face.resize((n*8,40),Image.Resampling.NEAREST)
            for x in range(n):
                for y in range(40):
                    row=[small.getpixel((x*8+i,y)) for i in range(8)]
                    for plane in range(4):
                        strips.append(sum(((c>>plane)&1)<<(7-i) for i,c in enumerate(row)))
    assert len(strips)==67200
    # Les quatre vues du tangage sont lues en lignes de sept mots.
    # L’arrière du cube est retourné après le demi-tour vertical.
    car=convert(Image.open('auto.png').convert('RGB').resize((112,64),Image.Resampling.LANCZOS))
    atari=convert(Image.open('cosmos.png').convert('RGB').resize((112,64),Image.Resampling.LANCZOS))
    for face in [pilot.crop((137,0,317,180)),car,tube.crop((50,0,270,220)).transpose(Image.Transpose.ROTATE_180),atari]:
        im=face.resize((112,64),Image.Resampling.NEAREST)
        for y in range(64):
            for x in range(0,112,16):
                for plane in range(4):
                    v=sum(((im.getpixel((x+i,y))>>plane)&1)<<(15-i) for i in range(16))
                    strips.extend(v.to_bytes(2,'big'))
    assert len(strips)==67200+4*64*56
    # Le vortex miniature utilise six phases de la vraie palette du tunnel.
    couleurs=[1,0x577,0x246,0x777,1,0x103,0x214,0x425,0x636,0x746,0x777,0x477,0x157,0x036,0x024,0x012]
    source=vortex()
    for k in range(2,12,2):
        vue=mini(source,couleurs[:4]+couleurs[4+k:]+couleurs[4:4+k])
        vue=vue.crop((50,0,270,220)).resize((112,40),Image.Resampling.NEAREST)
        for x in range(0,112,8):
            for y in range(40):
                for plane in range(4):
                    strips.append(sum(((vue.getpixel((x+i,y))>>plane)&1)<<(7-i) for i in range(8)))
    Path('export/faces.bin').write_bytes(strips)
