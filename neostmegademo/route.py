"""Corniche. Caméra sur une trajectoire en trois dimensions, 50 pas par seconde."""
from math import sin,tau
from struct import pack
from pathlib import Path

def hauteur(t):
    return .77*sin(tau*t/336)+.22*sin(tau*t/168+.7)+.095*sin(tau*t/112-1.1)

def axe(t):
    # La tangente au point de vue donne le cap. Les sommets éloignés
    # décrivent les prochains virages et non une extrapolation du premier.
    return 41*sin(tau*t/336+.8)+11*sin(tau*t/168-.4)+3.6*sin(tau*t/112)

def profil(t):
    cap=(axe(t+18)-axe(t-2))/20
    bas=180
    lignes=[(255,0)]*108
    pieds=[0]*8
    z0=16
    x0=axe(t)
    h0=hauteur(t+z0)
    # Balayage du proche vers le lointain, sans redessiner une crête.
    for j in range(2400,116,-1):
        q=j/24
        z=1600/q
        y=max(72,round(81+q+(h0-hauteur(t+z))*q*.89))
        if y>=bas:continue
        w=round(q*.75)
        x=round(69*((axe(t+z)-x0)/z-cap))
        x=max(-74,min(74,x))
        b=int((t+z)//7)%2
        for k in range(y,bas):lignes[k-72]=(2*w+b,x)
        bas=y
    # Position dans le monde, puis occultation selon le premier plan.
    for i in range(4):
        z=44-t%28+i*28
        q=1600/z
        y=round(81+q+(h0-hauteur(t+z))*q*.89)
        # La position latérale est projetée à la profondeur de l’objet.
        # Ne jamais déduire le centre d’une ligne voisine en sommet de côte.
        px=round(69*((axe(t+z)-x0)/z-cap))
        # La ligne visible peut appartenir à une crête plus proche.
        yy=min(179,max(72,y))
        visible=lignes[yy-72][0]
        pieds[i]=0 if visible!=255 and visible//2>q*.75+5 else yy
        pieds[4+i]=max(-74,min(74,px))&255
    assert all(v==255 or 8<=v<150 for v,_ in lignes)
    assert 72<=bas<=98 and lignes[-1][0]!=255
    # La dérive du conducteur ne doit pas faire sortir la fenêtre de 320 pixels.
    assert all(abs(x)+(v//2+3)//4<=79 for v,x in lignes if v!=255)
    return b''.join(pack('>Bb',v,x) for v,x in lignes),bytes(pieds)

def teinte(x,w,b):
    # Le bitume et les accotements gardent une teinte constante.
    # Seuls les vibreurs et le marquage au sol renseignent la vitesse.
    r=round(1.52*w)
    d=abs(x)
    # Trottoir en retrait, revers ombré, vibreurs et filet blanc continu.
    # Les largeurs sont mesurées depuis le même bord arrondi.
    u=d-r
    if u>0:
        if u>round(r*.265):
            # Bandes d’herbe dans la pénombre et balises réfléchissantes.
            if w>11 and abs(u-round(r*.34))<=max(1,r//60):return 3 if b else 1
            if b and w>=14 and u>r*.38 and u<r*.47:return 2
            if b and w>=18 and r*.53<u<r*.55:return 1
            return 0
        if u>round(r*.235):return 2 if b and w>=14 else 0
        if u>round(r*.155):return 1
        if u>round(r*.108):return 0
        if u>round(r*.077):return 2 if b else 1
        return 3 if b else 2
    if w>=10 and u>=-max(1,r//48):return 0
    if w>=9 and u>=-max(2,r//25):return 3
    if b and d<=max(0,r//65) and w>9:return 3
    return 1

# Dictionnaire des mots planaires, développé en mémoire pendant le lac.
dico={}
indices=[]
for w in range(4,75):
    for b in range(2):
        for x in range(-240,240,16):
            row=[teinte(x+i,w,b) for i in range(16)]
            mot=tuple(sum(((v>>p)&1)<<(15-i) for i,v in enumerate(row)) for p in range(2))
            indices.append(dico.setdefault(mot,len(dico)))
print('Road tiles',len(dico))
Path('export/piste.bin').write_bytes(b''.join(bytes([i]) if i<253 else bytes([253+i//256,i%256]) for i in indices))
Path('export/virages.bin').write_bytes(b''.join(pack('>HH',*mot) for mot in dico))
with open('export/profils.bin','wb') as f,open('export/pieds.bin','wb') as m:
    for t in range(336):
        p,v=profil(t)
        f.write(p)
        m.write(v)

# Plans fixes du sol. Le tramage adoucit les transitions de profondeur.
with open('export/nuances.bin','wb') as f:
    for y in range(82):
        row=[]
        for x in range(16):
            seuil=((0,8,2,10),(12,4,14,6),(3,11,1,9),(15,7,13,5))[y%4][x%4]
            row.append(min(3,(y*48//81+seuil)//16))
        for p in range(2):
            f.write(pack('>H',sum(((v>>p)&1)<<(15-i) for i,v in enumerate(row))))

# Neuf passages. Les courbes s’ouvrent progressivement et se renversent.
# Un pas de table déplace le point le plus éloigné d’un pixel au maximum.
from math import cos
Path('export/caps.bin').write_bytes(bytes(round(80+80*cos(tau*t/1512)) for t in range(3024)))
