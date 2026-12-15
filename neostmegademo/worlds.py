"""Pixels indexés des reliefs du lac et des parois du vortex."""
from math import sin,cos,atan2,pi,hypot,sqrt
from random import Random

def lake():
    rng=Random(519)
    im=[[0]*320 for _ in range(94)]
    def rect(x,y,w,h,c):
        if x+w<=0 or x>=320:return
        for j in range(max(y,0),min(y+h,94)):
            for k in range(max(x,0),min(x+w,320)):im[j][k]=c
    def point(x,y,c):
        if 0<=x<320 and 0<=y<94:im[y][x]=c
    for y,row in enumerate(im):
        for x in range(320):
            dx=x-165;dy=y-63
            d=hypot(dx,dy)
            # Diffusion du halo en trame ordonnée.
            l=y/16+max(0,1.8-d/67)+((x^y)&1)*.34
            c=[4,5,6,7,8,9,10,11][min(7,int(l))]
            if d<47 and not (y>42 and (y-42)%6<=((y-42)//12)):
                c=15 if y<29 else 14 if y<41 else 13 if y<54 else 12 if y<67 else 11
            row[x]=c
    for _ in range(130):
        x=rng.randrange(320);y=rng.randrange(48)
        if im[y][x]<=7:point(x,y,rng.choice([1,3,7,8]))
    for x,y in [(31,19),(107,33),(244,10),(292,29)]:
        rect(x-2,y,5,1,7);rect(x,y-2,1,5,7);point(x,y,3)
    # Trois plans de pics avec des versants éclairés côté soleil.
    for layer,(base,col,lit) in enumerate([(77,7,10),(83,6,8),(89,5,7)]):
        heights=[]
        for x in range(320):
            h=abs(x-163)/160
            v=base-18*h-9*sin(x*.073+layer*2)-6*sin(x*.151+layer)-2*sin(x*.41)-rng.random()*2
            heights.append(round(v))
        for x,y in enumerate(heights):
            rect(x,y,1,94-y,col)
            s=1 if x<165 else -1
            if heights[(x+s)%320]>y:
                rect(x,y,1,2+rng.randrange(5),lit)
    # Silhouette urbaine, fenêtres de différentes températures et antennes.
    for _ in range(94):
        x=rng.randrange(320)
        h=int((.13+abs(x-165)/160)*rng.randrange(10,44))
        w=rng.randrange(3,10)
        y=93-h
        rect(x,y,w,h,4)
        rect(x if x>165 else x+w-1,y,1,h,6)
        for yi in range(y+2,91,3):
            for xi in range(x+1,x+w-1,2):
                if rng.randrange(3)==0:point(xi,yi,rng.choice([1,7,9,13]))
        if h>29:rect(x+1,y-6,1,6,4);point(x+1,y-6,12)
    for x,y in [(60,31),(269,39)]:
        rect(x-2,y+22,13,43,0);rect(x,y+15,9,55,0)
        rect(x+3,y,2,20,0);rect(x+1,y+11,6,2,0)
        rect(x+4,y,1,1,15);rect(x+1,y+17,7,1,10)
        for a in range(y+23,90,4):rect(x,a,7,1,6)
        rect(x+8,y+18,1,62,9)
    rect(0,92,320,2,0)
    for _ in range(124):
        rect(rng.randrange(320),91,rng.randrange(1,4),1,rng.choice([9,12,1,5]))
    return im

def vortex():
    # L'espace entre deux nervures décroît vers la fuite. La palette simule le voyage.
    im=[]
    for y in range(220):
        row=[]
        for x in range(320):
            u,v=x-159.5,(y-109.5)*1.13
            r=hypot(u,v)
            a=atan2(v,u)
            z=3800/(r+5)
            b=a*8/pi+z*.038+sin(r*.028)*.52
            p=b%1
            rail=min(p,1-p)
            h=z+1.6*cos(a*3+z*.08)+3*sin(a*2)
            q=(h+int(b)%2*6)%12
            c=4+int((h+2.8*sin(pi*p)+.5*sin(6*a))%12)
            if rail<.035:c=0
            elif rail<.065:c=2
            elif q<.38:c=0
            elif q<.53:c=1
            elif .13<p<.17 and 2<q<6:c=3
            if r<27 and ((x+y)&1):c=2
            if r<18:c=0 if r<14 else 2
            if 13<r<14:c=1
            row.append(c)
        im.append(row)
    return im
