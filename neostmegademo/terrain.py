"""Projection d'un couloir montagneux périodique. Une liste de segments par phase."""
from math import sin,cos,pi
from pathlib import Path
from struct import pack
import random
rng=random.Random(68000)
out=bytearray()
def clip(a,b):
    x,y=a
    dx,dy=b[0]-x,b[1]-y
    t0,t1=0,1
    for p,q in [(-dx,x),(dx,319-x),(-dy,y), (dy,179-y)]:
        if p<0:t0=max(t0,q/p)
        elif p>0:t1=min(t1,q/p)
        elif q<0:return
    if t0>t1:return
    u,v=round(x+t0*dx),round(y+t0*dy)
    w,z=round(x+t1*dx),round(y+t1*dy)
    if (u,v)!=(w,z):
        out.extend(pack('>HH',v*320+u,z*320+w))
stars=[(rng.randrange(320),rng.randrange(2,50)) for _ in range(90)]
# Le ciel est commun aux 28 phases. Seule la parallaxe des étoiles change.
for x,y in stars:out.extend(pack('>HH',x,y*320))
for y in range(14,58):
    if y>33 and y%4==0 or y>45 and y%2==0:continue
    w=round((22**2-(y-36)**2)**.5)
    clip((160-w,y),(160+w,y))
out.extend(b'\xff\xff')
for frame in range(28):
    out.extend(pack('>h',int(4*sin(frame*pi/14))))
    # Quatre rangées passent sous la caméra pendant un cycle.
    phase=frame/7
    last={}
    for row in range(11+int(phase),int(phase),-1):
        depth=row-phase+.3
        scale=175/depth
        pts={}
        for k in range(-13,14):
            angle=pi*row/2
            altitude=1.45-(1.46+.33*sin(k*1.25+angle)+.28*cos(k*2.7-angle*2))*min(1,abs(k/2.5)**2)
            altitude+=.055*sin(k*2.1+angle)
            x=160+scale*(k+.3*sin(angle))
            y=58+scale*altitude
            pts[k]=(x,y)
            if k-1 in pts:clip(pts[k-1],pts[k])
            if k in last:clip(last[k],pts[k])
        last=pts
    out.extend(b'\xff\xff')
Path('export/land.bin').write_bytes(out)
print(len(out))
