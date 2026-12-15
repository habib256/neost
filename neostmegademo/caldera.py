"""Caldeira. Dalles de basalte, magma et vaisseaux dessinés pour la palette ST."""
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

# Chaque coin de dalle peut émerger de la lave. Les motifs de rive sont
# calculés dans le même repère sur les deux côtés d'une jointure.
tiles=[]
for code in range(16):
    im,d=canvas()
    for y in range(16):
        for x in range(16):
            val=sum((code>>k&1)*(x if k&1 else 16-x)*(y if k&2 else 16-y) for k in range(4))
            v=val+rng.randint(-9,9)
            if v<80:c=rng.choice([9,10,10,10,10,10,11])
            elif v<100:c=11
            elif v<112:c=12
            elif v<130:c=9
            elif v<155:c=8
            elif v<180:c=1
            elif v<193:c=5
            else:c=rng.choice([3,3,3,3,3,3,4])
            im.putpixel((x,y),c)
    tiles.append(im)
for k in range(8):
    im=tiles[15 if k<6 else 0].copy()
    d=ImageDraw.Draw(im)
    if k<6:
        for i in range(1+k%3):
            x,y=rng.randint(4,11),rng.randint(5,11)
            r=rng.randint(2,5)
            d.ellipse((x-r,y-r//2,x+r,y+r//2+2),1)
            d.ellipse((x-r,y-r//2-1,x+r,y+r//2),4,outline=2)
            d.line((x-r+1,y-r//2,x,y-r//2-1),5)
    else:
        d.ellipse((3,4,11,11),10,outline=9)
        d.arc((4,4,10,9),185,310,12)
        d.point((6,7),11)
    tiles.append(im)
def terrain(x,y):
    a=tau*y/32
    return abs(x-10-2.7*sin(a)-sin(3*a))<5.4+1.6*cos(a*2)+.55*sin(x*3+y*2) or (x in (1,18) and y%8 in (2,3))
grid=bytearray()
for y in range(32):
    for x in range(20):
        k=sum(int(terrain(x+(i&1),y+(i>>1)))<<i for i in range(4))
        if k==15 and rng.random()<.54:k=rng.randrange(16,22)
        if k==0 and rng.random()<.23:k=rng.randrange(22,24)
        grid.append(k)
sprites=[]
def split(im):
    for y in range(0,im.height,16):
        for x in range(0,im.width,16):sprites.append(im.crop((x,y,x+16,y+16)))
def mirror(im):
    im.paste(im.crop((0,0,im.width//2,im.height)).transpose(Image.Transpose.FLIP_LEFT_RIGHT),(im.width//2,0))
    split(im)
# Intercepteur bicolore, verrière et turbines.
im,d=canvas(32,32)
for x in [9,14]:
    d.polygon([(x-2,22),(x+2,22),(x,31)],14)
    d.line((x,21,x,28),7,2)
d.polygon([(0,23),(1,12),(4,16),(11,12),(15,0),(15,25),(8,23)],1)
d.polygon([(1,21),(2,15),(3,18),(12,10),(12,20)],14)
d.polygon([(3,20),(11,13),(10,18)],7)
d.polygon([(3,21),(11,18),(11,21)],13)
d.rectangle((7,13,11,24),1)
d.rectangle((8,13,10,22),6)
d.line((8,14,8,21),7)
d.rectangle((8,20,10,21),9)
d.line((9,9,9,15),11)
d.polygon([(12,21),(13,9),(15,2),(15,23)],7)
d.polygon([(13,17),(14,10),(15,8),(15,17)],13)
d.line((14,12,14,15),15)
d.line((14,20,15,20),9)
mirror(im)
for c in [9,14]:
    im,d=canvas()
    d.polygon([(0,1),(4,4),(7,1),(7,15),(3,10),(0,12)],1)
    d.polygon([(1,3),(5,6),(4,9),(1,10)],c)
    d.line((1,3,1,7),7)
    d.polygon([(4,6),(7,2),(7,13),(5,10)],c)
    d.line((5,6,7,3),7)
    d.rectangle((6,7,7,9),1)
    d.line((6,8,7,8),11)
    mirror(im)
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
# Bâtiment amiral à deux réacteurs rouges et double blindage.
im,d=canvas(64,48)
d.polygon([(0,4),(12,11),(22,7),(31,0),(31,46),(19,34),(12,37),(3,29)],1)
for x in (2,6,10,14):
    d.polygon([(x,x+5),(22,13),(22,25),(x+2,30)],5,outline=2)
    d.line((x,x+5,x+2,28),6)
d.rectangle((8,18,16,40),1)
d.rectangle((10,20,14,37),6)
d.line((11,20,11,37),7)
for y in [24,26,28,34]:d.line((9,y,15,y),2)
for r,c in [(10,1),(9,9),(8,8),(7,2),(6,6),(5,3),(4,9),(3,10),(2,11)]:
    d.ellipse((15-r,15-r,15+r,15+r),c)
d.polygon([(22,24),(26,6),(31,2),(31,44)],5,outline=1)
d.line((24,23,29,7),7,2)
d.polygon([(26,23),(31,14),(31,34)],8)
d.line((28,23,31,20),11,2)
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
