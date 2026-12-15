"""Mobilier de la corniche, dessiné à cinq distances. -1 indique la transparence."""
from PIL import Image,ImageDraw
from math import sin,pi
from pathlib import Path
from struct import pack
from random import Random

def dessin(k,w,h):
    im=Image.new('I',(32,h),-1)
    d=ImageDraw.Draw(im)
    x=16
    l=x-w//2
    r=l+w-1
    if k==0:
        # Palmier à contre-jour et liserés du couchant.
        # La couronne est indépendante du tronc, allongé à chaque trame.
        cy=round(h*.42)
        for dx,dy,b in [(-.48,.24,.20),(.46,.29,.26),(-.42,-.19,.14),(.42,-.22,.13),
                        (-.33,.46,.24),(.29,.44,.19),(-.17,-.37,.07),(.14,-.38,.06)]:
            for i in range(w):
                t=i/w
                a=round(15+dx*w*t)
                y=round(cy+h*(dy*t-b*sin(pi*t)))
                length=int(h*.25*sin(pi*t)*(1 if i%5 else .50))
                d.line((a,y,a+int(dx*length),y+length),1)
                d.point((a,y),2 if i%6 else 3)
        d.ellipse((14,cy,17,cy+2),2)
    else:
        bottom=h-1
        for a in (x-w//4,x+w//4):
            d.line((a,bottom,a,h-1),2)
        d.rectangle((l,0,r,bottom),0,outline=2)
        d.line((l+1,1,r-1,1),3)
        if k==1 and w>=24:
            font=('9DBB9','F8E8F','69996','78E1E','F4444')
            for j,rows in enumerate(font):
                for y,bits in enumerate(rows):
                    for i in range(4):
                        if int(bits,16)&(8>>i):d.point((x-12+5*j+i,bottom//2-2+y),3)
        elif k==1:
            if w>=14:
                for j,rows in enumerate(('74717','72222')):
                    for y,bits in enumerate(rows):
                        for i in range(3):
                            if int(bits,16)&(4>>i):d.point((x-3+4*j+i,bottom//2-2+y),3)
            else:
                d.line((x-1,2,x+1,2),3)
                d.line((x,2,x,4),3)
        else:
            for a in (x-w//4,x+w//8):
                d.line((a,2,a+w//6,bottom//2,a,bottom-1),3,max(1,w//9))
    return im

data=bytearray()
index=bytearray()
cache=0
limites=bytearray()
for k,heights in enumerate(((7,10,13,16,19),(4,6,8,10,12),(4,5,7,9,10))):
    for w,h in zip(((12,16,22,28,32) if k==0 else (8,12,16,24,32)),heights):
        im=dessin(k,w,h)
        # Deux mots pour les petites formes, trois pour celles du premier plan.
        n=2 if w<=16 else 3
        phases=16
        index.extend(pack('>HHHH',len(data),cache,h,n))
        for y in range(h):
            row=[im.getpixel((x,y)) for x in range(32)]
            if n==2:row=row[8:24]+[-1]*16
            for bit in (4,1,2):
                v=sum((int(c>=0 and (bit==4 or (c&bit)!=0)))<<(31-x) for x,c in enumerate(row))
                data.extend(pack('>I',v))
        # Éviter les bandes vides de part et d’autre des troncs et des panneaux.
        for phase in range(16):
            shift=(phase*(16//phases))%16
            for col in range(3):
                left=16*col-shift+(8 if n==2 else 0)
                active=[y for y in range(h) if any(im.getpixel((x,y))>=0 for x in range(max(0,left),min(32,left+16)))]
                debut=min(active,default=0)
                fin=max(active,default=-1)+1
                limites.extend((debut,fin-debut))
        cache+=h*phases*n*6
print('Scenery cache',cache)
assert cache<=311040-273728
Path('export/riviera.bin').write_bytes(index+data+limites)
Path('out/tailles.i').write_text(f'Bornes equ Modeles+{len(index)+len(data)}\n')
