"""Caldeira. Fonderie, magma et vaisseaux dessinés pour la palette ST."""
from PIL import Image,ImageDraw
from random import Random
from math import sin,cos,tau
from struct import pack
from pathlib import Path
rng=Random(138)
def canvas(w=16,h=16):
    im=Image.new('P',(w,h))
    return im,ImageDraw.Draw(im)

def planes(im):
    for y in range(im.height):
        row=[im.getpixel((x,y)) for x in range(16)]
        for p in range(4):yield sum(((c>>p)&1)<<(15-x) for x,c in enumerate(row))

# La fonderie est assemblée sur une boucle de 32 rangées. Les surfaces
# horizontales restent dans les tons 1 à 5 pour détacher les engins en vol.
tiles=[]
def decoupe(im,liste):
    for y in range(0,im.height,16):
        for x in range(0,im.width,16):
            liste.append(im.crop((x,y,x+16,y+16)))

def cadre(d,x,y,w,h,haut,fond,bas):
    d.rectangle((x,y,x+w-1,y+h-1),fond)
    d.line((x,y+h-2,x,y,x+w-2,y),haut)
    d.line((x+w-1,y,x+w-1,y+h-1,x,y+h-1),bas)

def anneau(d,x,y,r,teintes):
    for c in teintes:
        d.ellipse((x-r,y-r,x+r,y+r),c)
        r-=1

# Turbine encastrée, pales courbes autour du moyeu de bronze.
im,d=canvas(48,48)
cadre(d,0,0,48,48,4,2,1)
for x in (4,43):
    for y in (4,43):
        anneau(d,x,y,2,[1,4,2])
anneau(d,23,23,23,[1,4,3,2,1,1])
d.arc((1,1,45,45),192,306,5)
for i in range(12):
    a=tau*i/12
    def point(r,b):
        return 23+round(r*cos(a+b)),23+round(r*sin(a+b))
    d.polygon([point(6,0),point(17,.28),point(17,.63),point(12,.53),point(6,.27)],3)
    d.line((point(6,0),point(17,.28)),4)
    d.point(point(20,0),1)
anneau(d,23,23,8,[1,9,8,1,4,3,2,2,1])
d.arc((16,16,30,30),190,285,11)
decoupe(im,tiles)

# Grilles de refroidissement.
im,d=canvas(32,32)
cadre(d,0,0,32,32,4,2,1)
cadre(d,3,3,26,26,1,1,4)
for y in range(5,28,4):
    cadre(d,5,y,21,3,4,3,2)
    d.line((6,y,10,y),5)
d.line((15,4,15,27),2,2)
decoupe(im,tiles)
# Les plaques, les grilles et les turbines partagent le même joint en creux.
im,d=canvas()
cadre(d,0,0,16,16,3,2,1)
for x,y in [(2,2),(12,12)]:
    d.point((x,y),1)
    d.point((x,y+1),4)
tiles.append(im)

# Conduites continues. Une bride toutes les quatre rangées.
for k in range(2):
    im,d=canvas()
    d.rectangle((0,0,15,15),1)
    for x,c in enumerate([2,3,4,5,4,3,2,1,1,8,9,11,9,8,1]):
        d.line((x+1,0,x+1,15),c)
    if k:
        cadre(d,0,5,16,6,5,3,1)
        for x in (2,12):d.point((x,7),6)
    tiles.append(im)

# Les hachures suivent une phase continue, y compris au retour à la ligne 0.
im,d=canvas()
for x,c in enumerate([8,1,2,4,3,1,2,2,2,2,2,2,1,4,3,2]):
    d.line((x,0,x,15),c)
for y in range(16):
    for x in range(6,12):
        if (x+y)%8<4:d.point((x,y),9 if x>6 else 11)
tiles.extend([im,im.transpose(Image.Transpose.FLIP_LEFT_RIGHT)])

# Un canal de lave de trois tuiles de large. Deux courants possibles
# entre chaque paire de rives. Le déplacement et sa dérivée s’annulent
# sur chaque bord de tuile : on peut combiner les variantes librement.
for variante in (-1,1):
    im,d=canvas(48,16)
    for y in range(16):
        for x in range(48):
            bord=x%16 in (0,15) or y in (0,15)
            vague=0 if bord else variante*(sin(tau*(x+.5)/32)*sin(tau*(y+.5)/32))**2
            a=tau*x/48+vague*.52
            b=tau*y/16+vague*1.6
            v=sin(4*a+sin(b)*.7)+.65*cos(7*a+.6*sin(b+2*a))
            v+=.38*sin(11*a+b)+(0 if bord else rng.uniform(-.35,.35))
            if x<3 or x>44:v-=.8
            im.putpixel((x,y),8 if v<-.8 else 9 if v<.36 else 10 if v<1.38 else 11)
    decoupe(im,tiles)
assert len(tiles)==24
# Toute variante doit présenter exactement les mêmes pixels en périphérie.
for i in range(18,21):
    for x in range(16):
        for p in ((x,0),(x,15),(0,x),(15,x)):
            assert tiles[i].getpixel(p)==tiles[i+3].getpixel(p)

def canal():
    return [18+i+3*rng.randrange(2) for i in range(3)]
grid=bytearray()
for y in range(32):
    tuyau=14+int(y%4==0)
    grid.extend(canal()+[16,tuyau]+[13]*10
                +[tuyau,17]+canal())
# Varier les travées au fil du défilement. Les coordonnées sont relatives
# à l’axe du pont, avec les conduites en -6 et +5.
for rang,modules in enumerate([
    [(-4,0),(2,9)],
    [(-3,9),(0,9),(3,9)],
    [(-4,0),(2,0)],
    [(-1,9)],
    [(-4,9),(1,0)],
    [(-4,9),(3,9)],
    [(-1,0)],
    [(-3,9),(2,9)],
]):
    for x,base in modules:
        n=3 if base==0 else 2
        for j in range(n):
            for i in range(n):
                grid[20*(4*rang+j)+10+x+i]=base+n*j+i
assert len(grid)==640 and set(grid)==set(range(24))
# Jointures verticales des conduites, retour 31 → 0 compris.
for y in range(32):
    for x in (4,15):
        haut=tiles[grid[20*(y-1)+x]]
        bas=tiles[grid[20*y+x]]
        assert haut.crop((0,15,16,16)).tobytes()==bas.crop((0,0,16,1)).tobytes()

sprites=[]
def split(im):decoupe(im,sprites)
def mirror(im):
    im.paste(im.crop((0,0,im.width//2,im.height)).transpose(Image.Transpose.FLIP_LEFT_RIGHT),(im.width//2,0))
    split(im)
# Demi-coques en indices hexadécimaux. Les filets noirs séparent le
# blindage des nacelles, même au passage au-dessus du métal clair.
def coque(lignes):
    im,d=canvas(len(lignes[0])*2,len(lignes))
    for y,ligne in enumerate(lignes):
        assert len(ligne)==im.width//2
        for x,c in enumerate(ligne):im.putpixel((x,y),int(c,16))
    mirror(im)

coque([
    '0000000000000001',
    '0000000000000017',
    '0000000000000017',
    '0000000100000167',
    '0000001700000157',
    '0000001700001756',
    '000000160000164d',
    '00000117100174de',
    '0010011610016de7',
    '0010011410175df7',
    '0171017610164dfe',
    '0161177651763dee',
    '01761765417643dd',
    '0167177641765433',
    '0156176541766677',
    '01fe164321754556',
    '017f174321763dde',
    '1766176541764eef',
    '17551776417657ff',
    '1643176531655667',
    '153d174321443456',
    '14de143211331334',
    '137f111111111222',
    '17111dfffed10111',
    '11000ef77fe00000',
    '00000ef77fe00000',
    '00000def7ed00000',
    '000000ef7e000000',
    '000000defe000000',
    '0000000ee0000000',
    '0000000de0000000',
    '00000000d0000000'])
# Scarabées de cuivre et chasseurs à ailes en faucille.
coque([
    '00100000','01710011','01b117bb','01a11ba9',
    '1791b981','1b817817','1a81b81b','1981a817',
    '1811981a','17161811','1b167bbb','1a119aaa',
    '19001989','11000198','00000019','00000001'])
coque([
    '10000000','17100000','16710011','15671017',
    '14561176','13451754','1143171e','1713171f',
    '16111717','15161111','14176176','13116165',
    '11001154','10000143','00000014','00000001'])
for k in range(4):
    im,d=canvas()
    for i in range(14):
        a=tau*i/14
        r=(2+k*1.6)*rng.uniform(.6,1)
        x,y=round(7+r*cos(a)),round(7+r*sin(a))
        radius=3 if k<3 else 1
        d.ellipse((x-radius,y-radius,x+radius,y+radius),9,outline=8)
        d.point((x,y),11)
    if k<3:
        d.ellipse((2,2,13,13),11,outline=10)
        d.ellipse((3+k,3+k,12-k,12-k),7)
    split(im)
im,d=canvas()
for x in [2,13]:
    d.rectangle((x-1,4,x+1,13),14)
    d.line((x,2,x,11),7)
split(im)
im,d=canvas()
d.ellipse((4,4,11,11),9,outline=1)
d.ellipse((5,5,9,9),11)
d.point((7,7),7)
split(im)
# Cuirassé à pinces. Deux chambres de combustion enchâssées dans les ailes.
im,d=canvas(64,48)
d.polygon([(0,3),(15,9),(31,0),(31,47),(21,33),(10,39),(1,29)],1)
for x in (2,6,10,14):
    d.polygon([(x,x+3),(23,11),(22,25),(x+1,30)],4,outline=2)
    d.line((x,x+3,x+1,26),6)
    d.line((x+1,26,x+1,29),9)
for x,y,h in [(4,20,17),(12,23,20)]:
    cadre(d,x,y,8,h,1,1,1)
    for i,c in enumerate([4,7,6,5,4,2]):
        d.line((x+1+i,y+2,x+1+i,y+h-3),c)
    for j in (5,8,11):d.line((x,y+j,x+7,y+j),1)
    d.line((x+2,y+h-2,x+5,y+h-2),11)
d.polygon([(18,17),(24,4),(31,0),(31,47),(22,35)],3,outline=1)
d.line((20,17,25,5,31,2),6,2)
for y in range(10,36,5):
    d.line((22,y,31,y+5),1,3)
    d.line((22,y,31,y+5),5)
d.polygon([(25,21),(31,11),(31,44)],9,outline=1)
d.line((26,21,31,13),12)
d.line((26,22,31,39),8,2)
d.polygon([(28,24),(31,18),(31,33)],1)
d.line((29,24,31,21),11,2)
d.line((31,23,31,28),12)
anneau(d,13,16,12,[1,5,3,2,1,9,8,1,9,10,11,12])
for r,c in [(11,7),(9,4),(7,12),(4,11)]:
    d.arc((13-r,16-r,13+r,16+r),195,295,c)
for i in range(8):
    a=tau*i/8
    x,y=13+round(10*cos(a)),16+round(10*sin(a))
    d.point((x,y-1),6)
    d.point((x,y),1)
mirror(im)
# Plasmas cerclés, fléchette, missile, éclats et éclair d’impact.
for edge,core in [(13,15),(8,11)]:
    im,d=canvas()
    d.ellipse((3,3,12,12),1)
    d.ellipse((4,4,11,11),edge,outline=core)
    d.ellipse((6,6,9,9),7)
    d.point((7,6),core)
    split(im)
im,d=canvas()
d.polygon([(7,1),(12,7),(8,14),(3,7)],9,outline=1)
d.polygon([(7,3),(10,7),(8,11),(6,7)],11)
d.line((8,5,8,8),7)
split(im)
im,d=canvas()
d.polygon([(8,0),(12,11),(8,9),(4,11)],13,outline=1)
d.line((8,2,8,10),7,2)
d.line((8,10,8,15),10,2)
d.point((8,11),12)
split(im)
for c in [11,15]:
    im,d=canvas()
    d.line((6,10,10,6),1,3)
    d.line((6,10,10,6),c)
    d.point((9,7),7)
    split(im)
im,d=canvas()
for i in range(8):
    a=tau*i/8
    d.line((8,8,round(8+8*cos(a)),round(8+8*sin(a))),11,2)
d.ellipse((3,3,12,12),7)
split(im)
im,d=canvas()
d.ellipse((1,1,14,14),4,outline=1)
d.ellipse((3,3,12,12),2,outline=6)
d.polygon([(3,7),(7,4),(12,7),(7,12)],14)
d.ellipse((6,6,9,9),7)
split(im)
assert len(sprites)==32

data=bytes(grid)+b''.join(pack('>64H',*planes(im)) for im in tiles+sprites)
Path('export/caldera.bin').write_bytes(data)
