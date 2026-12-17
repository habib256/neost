"""Motifs du final. L'Atari calcule les trajectoires et les chocs à chaque trame."""
import math,random,struct
from pathlib import Path
rng=random.Random(68000)
def planes(row):
    for x in range(0,len(row),16):
        for k in range(4):
            yield sum(((v>>k)&1)<<(15-i) for i,v in enumerate(row[x:x+16]))
def save(name,words):
    Path('export/'+name+'.bin').write_bytes(struct.pack('>'+str(len(words))+'H',*words))
screen=[[0]*320 for _ in range(200)]
for _ in range(160):
    x=rng.randrange(45)
    screen[rng.randrange(180)][rng.choice([x,319-x])]=rng.choice((4,5,6,7))
for x in (4,276):
    for y in (73,118):
        screen[y][x:x+40]=[2]*40
for x in range(320):
    screen[182][x]=4
    screen[197][x]=4
save('stage',[v for row in screen for v in planes(row)])
words=[]
for r in range(5,15):
    for y in range(2*r):
        row=[0]*32
        for x in range(2*r):
            u,v=(x+.5-r)/r,(y+.5-r)/r
            if u*u+v*v>=1:continue
            z=math.sqrt(1-u*u-v*v)
            light=(-.48*u-.65*v+.59*z)
            # Un seul dégradé, de l'ombre au reflet : les bandes horizontales du bas et le
            # liseré clair coupaient l'ombre en deux (vu sur un vrai 1040 STE le 2026-12-17).
            color=8+min(6,max(0,int(2.6+light*4.6)))
            if light>.92:color=15
            row[x]=color
        p=list(planes(row))
        words.extend([p[3],p[7]])
        for i in range(4):words.extend([p[i],p[4+i]])
save('orbs',words)
words=[]
for i in range(512):
    t=i*math.pi/64
    a=round(2+2*math.sin(t*5))
    b=round(1+math.cos(t*3))
    words.extend([0x467+min(3,a)*0x100+(b//2)*16,0x247+b*16,0x104+b*0x100+(a//2)*16])
save('raster',words)
# Rotation composée autour des trois axes. Un pas du moteur par image calculée.
words=[]
for i in range(384):
    t=i*math.pi/192
    a,b,c=t,2*t,t
    ca,cb,cc=map(math.cos,(a,b,c))
    sa,sb,sc=map(math.sin,(a,b,c))
    for f in [cc*cb,sc*cb,-sb,cc*sb*sa-sc*ca,sc*sb*sa+cc*ca,cb*sa,
              cc*sb*ca+sc*sa,sc*sb*ca-cc*sa,cb*ca]:
        words.append(round(256*f)&65535)
    words.append(round(50*math.sin(2*t))&65535)
    axes=[v if v<32768 else v-65536 for v in words[-10:]]
    sommets=[]
    for j in range(8):
        x,y,z=[sum((1 if j&(1<<k) else -1)*axes[3*k+h] for k in range(3))*14 for h in range(3)]
        sommets.append((160+axes[9]+int(x*109/(155*64+z)),90+int(y*109/(155*64+z))))
    for x,y in sommets:
        words.append(y*320+x)
    # Rectangle à effacer quand cet écran redevient libre.
    droite=max(x for x,y in sommets)//16+1
    gauche=min(x for x,y in sommets)//16
    assert droite-gauche<=12 and all(0<=y<180 for x,y in sommets)
    haut=max(0,min(y for x,y in sommets)-1)
    bas=min(179,max(y for x,y in sommets)+1)
    words.extend([haut*160+8*max(12,droite),bas-haut])
# Accélération dans le repère du cube. Différence de vitesses en 1/64.
    vitesse=lambda u:round(50*155/109*64*(math.sin(2*u)-math.sin(2*u-math.pi/96)))
    words[-11]=(words[-11]&255) | (((vitesse(t-math.pi/192)-vitesse(t))&255)<<8)
save('matrices',words)

