"""Dessins articulés, 320 points de contour par pose, coordonnées signées."""
from math import sin,cos,tau,hypot
from struct import pack

def pose(animal,t):
    lignes=[]
    def ligne(n,*p):
        longueurs=[hypot(x-u,y-v) for (x,y),(u,v) in zip(p,p[1:])]
        for j in range(n):
            pos=sum(longueurs)*j/(n-1)
            k=0
            while k<len(longueurs)-1 and pos>longueurs[k]:
                pos-=longueurs[k]
                k+=1
            r=pos/max(.001,longueurs[k])
            lignes.append(tuple(a+(b-a)*r for a,b in zip(p[k],p[k+1])))
    def cercle(n,x,y,a,b):
        lignes.extend((x+a*cos(tau*j/n),y+b*sin(tau*j/n)) for j in range(n))
    if animal==0:
        # Aigle de face. Les rémiges fléchissent après le coude.
        for s in [-1,1]:
            def aile(x,y):return s*x,y+(x/120)*(46*sin(t-x/85))
            ligne(74,*(aile(x,y) for x,y in [(8,-8),(35,-25),(57,-24),(94,-19),(124,-31),(106,-10),(124,-14),(100,0),(115,1),(87,11),(99,12),(69,19),(45,12),(15,12)]))
            for x in (47,65,84,102):
                ligne(9,aile(x-19,-12),aile(x,12-(x-55)*.32))
            ligne(24,(12*s,2),(10*s,22),(24*s,49),(0,43))
            ligne(15,(0,-18),(9*s,-14),(13*s,1),(0,17))
            cercle(4,5*s,-7,1,1)
        ligne(14,(-6,-2),(0,9),(6,-2))
    elif animal==1:
        # Cheval au galop, articulation des genoux et des jarrets.
        ligne(92,(-63,-14),(-54,-24),(-36,-27),(-14,-21),(12,-23),(37,-49),(55,-57),(63,-67),(64,-53),(73,-48),(90,-27),(85,-21),(72,-24),(61,-33),(53,-25),(48,1),(37,13),(15,11),(-10,16),(-40,11),(-55,15),(-65,2),(-63,-14))
        cercle(6,68,-44,2,2)
        for i in range(3):
            ligne(13,(55,-55+i*4),(34,-51+i*5),(19,-41+i*5),(4,-39+i*6))
            ligne(14,(-52,-16+i*4),(-80,-18+i*5),(-96,1+i*3+9*sin(t)),(-119,12+i*4+10*sin(t-.7)))
        for j in range(4):
            avant=j>=2
            a=t+(j%2)*1.25+(0 if avant else 2.85)
            x=(30 if avant else -49)+8*(j%2)
            coude=x+(12 if avant else -10)+17*cos(a)
            y=32-11*sin(a)
            pied=coude+24*cos(a+.8)
            h=y+27-13*max(0,sin(a+.8))
            ligne(32,(x-7,8),(coude-3,y),(pied-3,h),(pied-2,h+5),(pied+7,h+5),(pied+2,h),(coude+4,y),(x+8,5))
        ligne(13,(52,-31),(42,-23),(32,-4),(18,3))
    else:
        # Papillon, deux lobes et ocelles sur chaque aile.
        for s in (-1,1):
            k=s*(.76+.24*cos(t))
            ligne(76,*[(x*k,y) for x,y in [(4,-14),(33,-43),(74,-65),(111,-70),(103,-36),(89,-11),(56,4),(77,18),(82,41),(62,65),(32,58),(8,25),(4,-14)]])
            for x,y,r in [(68,-32,15),(49,34,11)]:
                cercle(21,x*k,y,r*k,r)
                cercle(10,x*k,y,5*k,5)
            ligne(13,(0,-20),(12*s,-43),(23*s,-49))
        cercle(18,0,1,5,28)
    assert len(lignes)==320,len(lignes)
    return b''.join(pack('bb',round(x),round(y)) for x,y in lignes)

def animation():
    return b''.join(pose(a,tau*i/12) for a in range(3) for i in range(12))
