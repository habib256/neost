"""Aigle, cheval et papillon en volumes pleins. Seize poses par cycle.

Repère du modèle : x vers l'avant, y vers le bas, z vers le fond de profil. Les coordonnées tiennent dans un octet signé. Les pattes du cheval
sont calculées depuis la trajectoire des sabots, ce qui garantit les appuis.
"""
from math import sin,cos,pi,tau,hypot,sqrt,atan2,acos,radians
from struct import pack
POSES=16
SOL=60
APPUI=.24
FOULEE=62/APPUI          # distance parcourue par cycle, en unités du modèle
POINT,DOUBLE,TRAIT=1,2,4

def add(a,b):return tuple(x+y for x,y in zip(a,b))
def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def unit(a):
    n=sqrt(dot(a,a)) or 1
    return tuple(x/n for x in a)
def lerp(a,b,k):return a+(b-a)*k
def douce(k):
    k=min(1,max(0,k))
    return k*k*(3-2*k)

class Modele:
    """Sommets d'une pose. La topologie doit être identique à chaque pose."""
    def __init__(self):
        self.v=[];self.f=[]
    def point(self,*p):
        self.v.append(p);return len(self.v)-1
    def face(self,idx,mat,dehors=None,drapeaux=0,biais=0):
        """dehors : vecteur sortant, ou None pour garder l'ordre donné."""
        idx=list(idx)
        if len(idx)==3:idx.append(idx[2])
        self.f.append([idx,mat,drapeaux,biais,dehors])
    def pastille(self,p,cadre,encre,dehors):
        """Point de quatre pixels, visible si le triangle du cadre l'est."""
        self.f.append([[p,*cadre],encre,POINT,0,dehors])
    def fuseau(self,anneaux,n,mat,phase=0,bout=True,biais=0,teinte=None):
        """Volume tendu entre des anneaux (x,y,z,rayon vertical,rayon latéral).
        L'axe reste dans un plan sagittal."""
        rangs=[]
        for k,(x,y,z,ry,rz) in enumerate(anneaux):
            a=anneaux[max(0,k-1)];b=anneaux[min(len(anneaux)-1,k+1)]
            tx,ty=b[0]-a[0],b[1]-a[1]
            l=hypot(tx,ty) or 1
            ux,uy=ty/l,-tx/l
            rangs.append([self.point(x+ux*ry*cos(tau*(i+phase)/n),y+uy*ry*cos(tau*(i+phase)/n),
                                     z+rz*sin(tau*(i+phase)/n)) for i in range(n)])
        for k,(r,s) in enumerate(zip(rangs,rangs[1:])):
            axe=tuple((p+q)/2 for p,q in zip(anneaux[k][:3],anneaux[k+1][:3]))
            for i in range(n):
                j=(i+1)%n
                m=teinte(k,i) if teinte else mat
                self.face((r[i],r[j],s[j],s[i]),m,('axe',axe),0,biais)
        if bout and n<=4:
            c=anneaux[-1];d=anneaux[-2]
            self.face(rangs[-1],mat,sub(c[:3],d[:3]),0,biais)
        return rangs

# ---------------------------------------------------------------- Cheval
def os2(a,c,l1,l2,sens):
    """Articulation intermédiaire de deux os de a vers c."""
    dx,dy=c[0]-a[0],c[1]-a[1]
    d=hypot(dx,dy)
    if d>l1+l2-.2:
        k=(l1+l2-.2)/d
        dx*=k;dy*=k;d*=k
        c=(a[0]+dx,a[1]+dy)
    h=acos(max(-1,min(1,(l1*l1+d*d-l2*l2)/(2*l1*d))))
    t=atan2(dy,dx)+sens*h
    return (a[0]+l1*cos(t),a[1]+l1*sin(t)),c

def sabot(p,avant):
    """Position du sabot relative à la hanche, angle du paturon, appui."""
    debut,fin=(36,-26) if avant else (30,-32)
    if p<APPUI:
        s=p/APPUI
        return lerp(debut,fin,s),0,lerp(38,12,s)
    q=(p-APPUI)/(1-APPUI)
    v=-(debut-fin)/APPUI*(1-APPUI)*.42
    h=((2*q**3-3*q**2+1)*fin+(q**3-2*q**2+q)*v+(3*q**2-2*q**3)*debut+(q**3-q**2)*v)
    leve=(34 if avant else 30)*sin(pi*q**.8)**1.15
    if q<.3:ang=lerp(12,-95,douce(q/.3))
    elif q<.55:ang=-95
    else:ang=lerp(-95,38,douce((q-.55)/.45))
    return h,leve,ang

def cheval(p):
    m=Modele()
    ph=tau*p
    tangage=radians(5.5)*cos(ph-.5)
    saut=-4.2*cos(ph-tau*.86)
    def corps(x,y):
        c,s=cos(tangage),sin(tangage)
        return x*c+y*s,-x*s+y*c+saut
    def anneau(x,y,z,ry,rz):
        return (*corps(x,y),z,ry,rz)
    # Ombre au sol, resserrée pendant la suspension.
    r=1+.012*saut
    o=[m.point(x*r,SOL,z*r) for x,z in [(-70,0),(-44,-15),(-44,15),(34,-15),(34,15),(82,0)]]
    haut=(0,-1,0)
    m.face((o[0],o[1],o[2]),3,haut,0,60)
    m.face((o[1],o[3],o[4],o[2]),3,haut,0,60)
    m.face((o[3],o[5],o[4]),3,haut,0,60)
    flex=2.5*sin(ph+.6)
    m.fuseau([anneau(*a) for a in [(-58,-25,0,8,7),(-44,-22,0,20,16),(-4,-18-flex,0,18,16),
                                   (26,-16,0,22,16),(51,-24,0,9,7)]],6,0)
    # Encolure et tête, en contretemps du garrot.
    bal=radians(7)*sin(ph+.3)
    def cou(x,y):
        x-=36;y+=26
        c,s=cos(bal),sin(bal)
        return corps(36+x*c-y*s,-26+x*s+y*c)
    m.fuseau([(*cou(x,y),0,ry,rz) for x,y,ry,rz in [(35,-27,18,9),(54,-45,12.5,6.5),(69,-60,9,5)]],5,0,biais=-2)
    tete=m.fuseau([(*cou(x,y),0,ry,rz) for x,y,ry,rz in [(65,-64,7,5),(79,-56,9.5,6),(102,-36,5,4)]],4,0,phase=.5,biais=-4,
             teinte=lambda k,i:2 if i==3 and k else 0)
    for s in (-1,1):
        a,b,c=m.point(*cou(64,-69),s*5),m.point(*cou(71,-68),s*4),m.point(*cou(66,-82),s*5)
        m.face((a,b,c),0,None,DOUBLE,-6)
        m.pastille(m.point(*cou(78,-59),s*6),(tete[0][0 if s>0 else 1],tete[1][0 if s>0 else 1],tete[1][3 if s>0 else 2]),4,(0,0,s))
    # Crinière : quatre mèches dans le vent.
    meches=[]
    for k in range(5):
        x,y=37+8*k,-42-8*k
        w=4*sin(ph-.9*k)
        meches.append((m.point(*cou(x,y),0),m.point(*cou(x-17+3*(k&1),y-7+w),0)))
    for (a,b),(c,d) in zip(meches,meches[1:]):m.face((c,a,b,d),1,None,DOUBLE,-3)
    # Queue, l'onde part du bassin.
    q=[(-58,-32,4,3),(-86,-36+5*sin(ph-.9),7,4),(-115,-20+9*sin(ph-2.1),1.5,1)]
    m.fuseau([anneau(x,y,0,a,b) for x,y,a,b in q],3,1)
    # Galop : postérieurs, antérieurs, puis suspension.
    for avant,cote,dec in [(0,-1,0),(0,1,.11),(1,-1,.33),(1,1,.46)]:
        h,leve,ang=sabot((p-dec)%1,avant)
        z=cote*(8 if avant else 9)
        ax,ay=corps(36,-14) if avant else corps(-39,-20)
        hx=(36 if avant else -39)+h
        t=radians(ang)
        pied=(hx,SOL-leve)
        boulet=(pied[0]-11*sin(t),pied[1]-11*cos(t))
        if avant:
            c=radians(lerp(-24,18,(h+30)/70))
            coude=(ax+20*sin(c),ay+20*cos(c))
            genou,boulet=os2(coude,boulet,30,24,-1)
            prof=[(ax,ay-4,z,12,5),(*coude,z,8,5),(*genou,z,4,3.5)]
            bas=[(*genou,z,4.2,3.5),(*boulet,z,3,2.6)]
        else:
            c=radians(lerp(2,58,(h+36)/72))
            coude=(ax+30*sin(c),ay+30*cos(c))
            genou,boulet=os2(coude,boulet,31,27,1)
            prof=[(ax-1,ay-2,z,16,7),(*coude,z,10,6),(*genou,z,4.5,3.5)]
            bas=[(*genou,z,4.8,3.6),(*boulet,z,3,2.6)]
        # Le sabot reste posé à plat pendant tout l'appui.
        dx,dy=sin(t),cos(t)
        pied=(boulet[0]+11*dx,boulet[1]+11*dy)
        m.contact=getattr(m,'contact',[])+[((p-dec)%1<APPUI,pied)]
        bout=1 if cote<0 else 2
        m.fuseau(prof+bas[1:]+[(*pied,z,5.5,4.5)],3,0,phase=.5-.25*cote,biais=-1,teinte=lambda k,i:bout if k==3 else 0)
    return m

# ----------------------------------------------------------------- Aigle
def aigle(p):
    m=Modele()
    ph=tau*p
    saut=5*sin(ph+.4)
    def anneau(x,y,ry,rz):return (x,y+saut,0,ry,rz)
    m.fuseau([anneau(*a) for a in [(-34,3,4,6),(-16,3,10,11),(8,1,12,12),(24,-2,8,8)]],6,0)
    tete=m.fuseau([anneau(*a) for a in [(22,-2,8.5,8.5),(34,-5,8,7.5),(43,-5,4.5,4)]],6,3,biais=-2)
    m.fuseau([anneau(*a) for a in [(42,-5,4,3.2),(50,-4,3.4,2.2),(54,2,.8,.6)]],4,4,phase=.5,biais=-3)
    for s in (-1,1):
        m.pastille(m.point(39,-8+saut,s*7),(tete[0][0],tete[1][0],tete[1][1 if s>0 else 5]),1,(0,0,s))
        a=[m.point(x,y+saut,s*z) for x,y,z in [(-6,12,4),(-20,12,3),(-24,15,6),(-8,17,7)]]
        m.face(a,4,(0,1,0),DOUBLE,2)
    # Queue en éventail, cinq rectrices.
    for k in range(5):
        a0,a1=[radians(-27+10.8*(k+d)) for d in (0,1.12)]
        y=3+abs(k-2)*1.1
        a=[m.point(-30+0*a0,3+saut,8*sin(a0)),m.point(-30,3+saut,8*sin(a1)),
           m.point(-30-38*cos(a1),y+saut*.2+3,40*sin(a1)),m.point(-30-38*cos(a0),y+saut*.2+3,40*sin(a0))]
        m.face(a,3,('haut',),DOUBLE,0)
    # Le poignet suit l'épaule avec retard. La main se replie en remontant.
    bras=radians(6+33*sin(ph))
    main=bras*.75+radians(30*sin(ph-1.05))
    repli=max(0,cos(ph))*.9
    for s in (-1,1):
        def aile(x,r):
            """Distance r le long de l'aile, position x dans la corde."""
            e=min(r,50)
            z=8+e*cos(bras)*(1-.10*repli);y=-4-e*sin(bras)
            if r>50:
                z+=(r-50)*cos(main)*(1-.16*repli);y-=(r-50)*sin(main)
                x-=(r-50)*.34*repli
            return m.point(x,y+saut-.05*x,s*z)
        bord=[aile(x,r) for x,r in [(15,0),(24,26),(27,50),(21,73)]]
        mil=[aile(x,r) for x,r in [(3,0),(8,26),(11,50),(9,73)]]
        fuite=[aile(x,r) for x,r in [(-18,0),(-24,26),(-21,50),(-11,73)]]
        for a,b,mat in [(bord,mil,0),(mil,fuite,1)]:
            for i in range(3):m.face((a[i],a[i+1],b[i+1],b[i]),mat,('haut',),DOUBLE,0)
        # Six rémiges primaires séparées au bout de la main.
        for k in range(6):
            u=k/5
            x0=lerp(21,-9,u);a=radians(lerp(20,-52,u));l=lerp(46,27,u)+(5 if k in(1,2) else 0)
            c=(x0-3*u,73-5*u)
            lx,lr=sin(a),cos(a)
            f=[aile(c[0]+3,c[1]),aile(c[0]+l*.6*lx+4,c[1]+l*.6*lr),aile(c[0]+l*lx,c[1]+l*lr),aile(c[0]-4,c[1])]
            m.face(f,1,('haut',),DOUBLE,1)
    return m

# -------------------------------------------------------------- Papillon
def papillon(p):
    m=Modele()
    # Abaissement rapide, remontée lente.
    u=p/.4 if p<.4 else 1-(p-.4)/.6
    def angle(p,r):
        p=(p-.09*r)%1
        k=douce(p/.4) if p<.4 else 1-douce((p-.4)/.6)
        return radians(lerp(74,-24,k))
    saut=7*cos(tau*(p-.08))
    def anneau(x,y,ry,rz):return (x,y+saut+.12*x*sin(tau*p),0,ry,rz)
    m.fuseau([anneau(*a) for a in [(-42,6,1.5,1.5),(-26,4,4,4),(-6,1,3.5,3.5),(6,0,6,6),(19,0,5,5),(27,0,3.5,4)]],4,1,phase=.5)
    for s in (-1,1):
        a=m.point(25,-2+saut,s*2);b=m.point(44,-14+saut,s*13);c=m.point(54,-13+saut,s*21)
        m.face((a,b,b),0,None,TRAIT,-2);m.face((b,c,c),0,None,TRAIT,-2)
        def aile(x,z,retard=0):
            r=z/105+retard
            t=angle(p,r)
            return m.point(x,-2+saut-z*sin(t),s*(3+z*cos(t)))
        cadres=[]
        def voilure(racine,interieur,bord,retard,couleurs):
            R=aile(*racine,retard)
            I=[aile(x,z,retard) for x,z in interieur]
            B=[aile(x,z,retard) for x,z in bord]
            cadres.append((R,I[1],I[-2]))
            for k in range(len(I)-1):
                m.face((R,I[k],I[k+1]),couleurs[k],('haut',),DOUBLE,0)
                m.face((I[k],B[k],B[k+1],I[k+1]),1,('haut',),DOUBLE,0)
        voilure((4,0),[(30,30),(52,66),(43,74),(22,74),(5,64),(-4,38)],[(36,32),(74,92),(62,101),(30,97),(3,86),(-10,50)],0,[0,0,4,0,0])
        voilure((-4,0),[(-7,36),(-12,62),(-31,66),(-47,52),(-44,20)],[(-8,46),(-12,80),(-38,84),(-62,64),(-57,18)],.12,[0,4,0,0])
        # Ocelles du revers, visibles seulement quand l'aile se referme.
        for x,z,r,ret,cadre in [(38,56,9,0,0),(-18,52,10,.12,1),(-36,42,8,.12,1)]:
            o=[aile(x+r*i,z+r*j,ret) for i,j in [(1,0),(0,1),(-1,0),(0,-1)]]
            m.face(o,5,('bas',),0,-3)
            m.pastille(aile(x,z,ret),cadres[cadre],4,('bas',))
        # Points clairs du bord, sur le dessus.
        for x,z,ret,cadre in [(58,84,0,0),(30,86,0,0),(-26,75,.12,1)]:
            m.pastille(aile(x,z,ret),cadres[cadre],15,('haut',))
    return m

# -------------------------------------------------------------- Solides
CLES=[0,4,8,12,15]          # cube, sphère, étoile, torsade, moniteur
def solide(p):
    """Cube de 3 x 3 cases par face, déformé d'une figure à la suivante."""
    m=Modele()
    pose=round(p*POSES)
    i=max(k for k in range(5) if CLES[k]<=pose)
    k=0 if i==4 else (pose-CLES[i])/(CLES[i+1]-CLES[i])
    def forme(n,c):
        x,y,z=c
        if n==0:return tuple(50*v for v in c)
        if n==1:return tuple(70*v for v in unit(tuple(v*(1.25-.25*v*v) for v in c)))
        if n==2:
            coin=sum(abs(v)==1 for v in c)
            return tuple((34,38,44,62)[coin]*v/max(1,(1,1,1.1,1)[coin]) for v in c) if coin>1 else tuple(36*v for v in c)
        if n==3:
            a=y*pi/4;r=40-9*abs(y)
            return ((x*cos(a)-z*sin(a))*r,76*y,(x*sin(a)+z*cos(a))*r)
        # Moniteur : dalle en retrait, cuve resserrée vers l'arrière.
        g=lambda v:v if abs(v)==1 else .8*3*v
        if x==1:return (34 if abs(y)<1 and abs(z)<1 else 42,46*g(y),58*g(z))
        f={-1:.55,-1/3:.8,1/3:1}[x]
        return ({-1:-50,-1/3:-18,1/3:8}[x],46*f*y,58*f*z)
    rang={}
    def sommet(c):
        if c not in rang:
            a,b=forme(i,c),forme(min(4,i+1),c)
            rang[c]=m.point(*(lerp(u,v,douce(k)) for u,v in zip(a,b)))
        return rang[c]
    pas=(-1,-1/3,1/3,1)
    for axe in range(3):
        for s in (1,-1):
            for u in range(3):
                for v in range(3):
                    q=[]
                    for a,b in ((u,v),(u+1,v),(u+1,v+1),(u,v+1)):
                        c=[pas[a],pas[b]];c.insert(axe,s);q.append(sommet(tuple(c)))
                    milieu=(u==1)+(v==1)
                    mat=(3 if axe==0 and s==1 else 2) if milieu==2 else milieu
                    m.face(q,mat,('axe',(0,0,0)))
    # La dalle passe en tête : faune.h y écrit NeoST.
    m.f.sort(key=lambda f:f[1]!=3)
    return m

def gemme(p):
    """Satellite de huit faces, élancé à la pose 0 et aplati à mi-cycle."""
    m=Modele()
    k=(1+cos(tau*p))/2
    h,l=lerp(52,84,k),lerp(78,50,k)
    v=[m.point(*q) for q in [(0,-h,0),(0,h,0),(l,0,0),(0,0,l),(-l,0,0),(0,0,-l)]]
    for i in range(4):
        for j in range(2):m.face((v[j],v[2+i],v[2+(i+1)%4]),2+((i+j)&1),('axe',(0,0,0)))
    return m

# ------------------------------------------------------------- Compilation
def oriente(model,reference):
    """Ordonner les sommets et noter la normale sortante d'une pose."""
    normales=[]
    for (idx,mat,dr,biais,dehors),ordre in zip(model.f,reference):
        a,b,c,d=[model.v[idx[k]] for k in ordre]
        if dr&POINT:a=b
        n=cross(sub(c,a),sub(d,b))
        normales.append(unit(tuple(-x for x in n)))
    return normales

def sens(model):
    """Permutation pour chaque face, choisie une fois pour toutes les poses."""
    ordres=[]
    for idx,mat,dr,biais,dehors in model.f:
        a,b,c,d=[model.v[k] for k in idx]
        if dr&POINT:a=b
        n=tuple(-x for x in cross(sub(c,a),sub(d,b)))
        centre=tuple(sum(t)/4 for t in zip(a,b,c,d))
        if dehors is None:garde=True
        elif dehors[0]=='axe':garde=dot(n,sub(centre,dehors[1]))>0
        elif dehors[0]=='haut':garde=n[1]<0
        elif dehors[0]=='bas':garde=n[1]>0
        else:garde=dot(n,dehors)>0
        if dr&POINT:ordres.append((0,1,2,3) if garde else (0,1,3,2));continue
        ordres.append((0,1,2,3) if garde else (2,1,0,3) if idx[2]!=idx[3] else (1,0,2,3))
    return ordres

def octet(v):
    v=round(v)
    assert -128<=v<=127,v
    return v&255

# Teintes du plus sombre au plus clair. Les indices 2, 6 et 15 sont communs
# aux halos des lumières, dont les masques s'ajoutent sans créer d'autre teinte.
ANIMAUX=[
 dict(nom='aigle',pose=aigle,
      palette='001 100 205 311 421 532 547 643 754 200 446 557 667 630 752 777',
      mats=[[1,9,3,4,5],[1,1,9,3,4],[9,3,4,5,7],[10,11,12,15],[13,13,14,14],[1]],
      revers={0:2,1:2,3:3,4:4}),
 dict(nom='cheval',pose=cheval,
      palette='001 200 205 310 100 420 547 531 524 642 754 201 312 435 657 777',
      mats=[[1,3,5,7,9,10],[4,11,11,12],[13,14,15],[4]],
      revers={0:0,1:1}),
 dict(nom='papillon',pose=papillon,
      palette='001 013 205 024 000 036 547 047 101 157 210 321 532 643 750 777',
      mats=[[1,3,5,7,9],[4,8,8],[10,11,12,13],[10,10,11,11],[3,5,7,9,15],[14],[15]],
      revers={0:2,1:3,4:2}),
 dict(nom='solide',pose=solide,
      palette='001 302 205 504 715 023 547 035 057 267 102 213 325 436 657 777',
      mats=[[11,12,13,14],[10,11,12,13],[1,3,4],[5,7,8,9]],
      revers={}),
]
# La gemme partage la palette et le ciel des solides.
GEMME=dict(ANIMAUX[3],nom='gemme',pose=gemme)
# 256 directions par paires symétriques en z : l'indice impair est le reflet.
def directions():
    d=[]
    for i in range(128):
        z=(i+.5)/128
        r=sqrt(1-z*z);t=i*pi*(3-sqrt(5))
        d+=[(r*cos(t),r*sin(t),z),(r*cos(t),r*sin(t),-z)]
    return d
DIRECTIONS=directions()
def proche(n):
    return max(range(256),key=lambda i:dot(n,DIRECTIONS[i]))

def compile_animal(a):
    poses=[a['pose'](i/POSES) for i in range(POSES)]
    ref=poses[0]
    # Les traits et les pastilles se rangent après les faces pleines.
    for q in poses:q.f.sort(key=lambda f:f[2]&(POINT|TRAIT))
    assert all(len(q.v)==len(ref.v) and [f[:4] for f in q.f]==[f[:4] for f in ref.f] for q in poses)
    # Choisir le sens des faces sur la pose la plus plate, ailes ouvertes.
    ordres=sens(min(poses,key=lambda q:sum(abs(v[1]) for v in q.v)))
    nf=len(ref.f);plein=sum(not f[2]&(POINT|TRAIT) for f in ref.f)
    # Ranger les sommets : couples symétriques, sommets seuls, puis reflets.
    traj=[tuple(round(c) for q in poses for c in q.v[i]) for i in range(len(ref.v))]
    miroir={}
    libres={}
    for i,t in enumerate(traj):
        r=tuple(-c if k%3==2 else c for k,c in enumerate(t))
        if any(t[2::3]) and libres.get(r):
            j=libres[r].pop();miroir[j]=i
        else:libres.setdefault(t,[]).append(i)
    couples=sorted(miroir);reflets=[miroir[i] for i in couples]
    seuls=[i for i in range(len(traj)) if i not in miroir and i not in set(reflets)]
    ordre=couples+seuls+reflets
    rang={v:k for k,v in enumerate(ordre)}
    nv,nh,ns=len(ordre),len(couples)+len(seuls),len(couples)
    assert nv<=240 and nf<=200,(nv,nf)
    faces=bytearray()
    for (idx,mat,dr,biais,_),o in zip(ref.f,ordres):
        faces+=bytes([rang[idx[k]] for k in o])+bytes([mat,a['revers'].get(mat,mat),dr,biais&255])
    pts=bytearray()
    for i in ordre[:nh]:
        for c in range(3):
            avant=0
            for p in range(POSES):
                v=traj[i][3*p+c];assert -128<=v<=127,v
                pts.append((v-avant)&255);avant=v
    norm=[oriente(q,ordres) for q in poses]
    nor=bytes(proche(norm[p][f]) for f in range(nf) for p in range(POSES))
    # 320 lumières réparties sur les arêtes, au prorata de leur longueur.
    aretes={}
    for idx,mat,dr,biais,_ in ref.f:
        if biais==60 or dr&POINT:continue
        for i,j in zip(idx,idx[1:]+idx[:1]):
            if i!=j:aretes[min(i,j),max(i,j)]=sqrt(dot(sub(ref.v[i],ref.v[j]),sub(ref.v[i],ref.v[j])))
    total=sum(aretes.values());lum=[];reste=0
    for (i,j),l in sorted(aretes.items(),key=lambda e:ref.v[e[0][0]][0]):
        reste+=l*320/total
        n=int(reste+1e-6);reste-=n
        lum+=[(rang[i],rang[j],round(64*(k+.5)/n)) for k in range(n)]
    lum=(lum+lum[:2])[:320]
    assert len(lum)==320
    mats=b''.join(bytes([len(m)]+m+[0]*(7-len(m))) for m in a['mats'])
    print(a['nom'],nv,'sommets dont',ns,'reflets',plein,'faces')
    # Boîte englobante de chaque pose, pour n'effacer que le nécessaire.
    boites=bytearray()
    for q in poses:
        for c in range(3):
            l=[round(v[c]) for v in q.v];boites+=bytes([octet(min(l)),octet(max(l))])
    return boites+bytes([nv,nh,ns,nf,plein,len(a['mats'])])+bytes(faces)+mats+bytes(pts)+nor+b''.join(bytes(l[k] for l in lum) for k in range(3))

def donnees():
    """Bloc lu par prepare() dans faune.h : uniquement des octets."""
    b=bytearray(2)                      # témoin remis à zéro par chaque décompression
    for i in range(257):b+=pack('>H',round(16384*sin(i*tau/1024)))
    for d in DIRECTIONS:b+=bytes(octet(127*c) for c in d)
    for a in ANIMAUX+[GEMME]:b+=compile_animal(a)
    assert len(b)<=32768,len(b)
    return bytes(b)

def ciels():
    """Dégradés de la couleur zéro : 4 tableaux, 8 niveaux, 30 bandes et 2 mots."""
    def degrade(*etapes):
        bandes=[]
        for i in range(30):
            for (a,ca),(b,cb) in zip(etapes,etapes[1:]):
                if a<=i<=b:
                    k=(i-a)/(b-a)
                    bandes.append([lerp(int(x),int(y),k) for x,y in zip(ca,cb)]);break
        return bandes
    vues=[degrade((0,'002'),(12,'214'),(22,'413'),(29,'731')),
          degrade((0,'002'),(6,'213'),(9.4,'632'),(9.9,'742'),(10,'101'),(29,'313')),
          degrade((0,'001'),(12,'102'),(21,'213'),(29,'425')),
          degrade((0,'001'),(14,'101'),(29,'302'))]
    mots=[]
    for v in vues:
        for n in range(8):
            for k,c in enumerate(v):
                q=[round(lerp(base,x,n/7)) for base,x in zip((0,0,1),c)]
                mots.append(q[0]<<8|q[1]<<4|q[2])
            mots+=[1,1]             # retour au bleu nuit sous la ligne 180
    return mots

def sources():
    """Palettes et dégradés au format de l'assembleur."""
    l=['PaletteFaune']
    for a in ANIMAUX:l.append('    dc.w '+','.join('$'+c for c in a['palette'].split()))
    l.append('CielFaune')
    c=ciels()
    for i in range(0,len(c),32):
        # Couples : hauteur de la bande suivante moins une étape, teinte à y poser.
        # Le timer B recharge son compteur à l'échéance, il faut donc une bande d'avance.
        v=c[i:i+30];debuts=[0]+[k for k in range(1,30) if v[k]!=v[k-1]]
        haut=[6*(b-a) for a,b in zip(debuts,debuts[1:]+[30])]
        mots=[v[0],haut[0]]
        for k in range(1,len(debuts)):mots+=[v[debuts[k]],haut[k]]
        mots+=[1,0]
        assert len(mots)<=32*2
        mots+=[1,0]*((64-len(mots))//2)
        for j in range(0,64,16):l.append('    dc.w '+','.join('$%03x'%x for x in mots[j:j+16]))
    return '\n'.join(l)+'\n'

def construit():
    from pathlib import Path
    Path('export/faune.bin').write_bytes(donnees())
    Path('out/faune.i').write_text(sources())

if __name__=='__main__':
    # Contrôle des appuis : sabot au sol pendant l'appui, jamais dessous.
    pire=[0,0]
    for i in range(POSES*4):
        for pose,(x,y) in cheval(i/POSES/4).contact:
            pire[0]=max(pire[0],abs(y-SOL)) if pose else pire[0]
            pire[1]=max(pire[1],y-SOL)
    print('appui : écart %.2f, sous le sol %.2f'%tuple(pire))
    assert pire[0]<2.5 and pire[1]<1.5
    construit()
