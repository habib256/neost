"""Retouches des illustrations : planètes à anneau et clavier du 1040 ST.

Les deux dessins d'origine montraient l'anneau devant la planète sur tout son
tour, et un clavier de PC. Ce script repeint :
  - la planète et son anneau par le calcul (sphère éclairée, moitié arrière de
    l'anneau cachée, ombre de la planète sur l'anneau et de l'anneau sur la
    planète) dans cosmos.png et pilot.png ;
  - le champ de touches de cosmos.png, à la disposition d'un 1040 ST.
    [B] Atari 1040ST Owner's Manual (Atari Corp., 1986), « The Keyboard » :
        bloc principal, Help et Undo au-dessus des flèches, pavé numérique à
        parenthèses, Enter sur deux rangées.

Usage : python3 retouche.py ORIGINAUX/   (écrit cosmos.png et pilot.png ici)
Les originaux ne sont pas versionnés : le script a servi une fois.
"""
import sys
from math import sin,cos,sqrt,radians,exp,floor
from pathlib import Path
from random import Random
from PIL import Image,ImageDraw,ImageFont

BAYER=[[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]]

def bruit(seed):
    rng=Random(seed)
    g=[[rng.random() for _ in range(64)] for _ in range(64)]
    def n(x,y):
        xi,yi=floor(x),floor(y);fx,fy=x-xi,y-yi
        fx=fx*fx*(3-2*fx);fy=fy*fy*(3-2*fy)
        a=g[yi%64][xi%64];b=g[yi%64][(xi+1)%64];c=g[(yi+1)%64][xi%64];d=g[(yi+1)%64][(xi+1)%64]
        return a+(b-a)*fx+(c-a)*fy+(a-b-c+d)*fx*fy
    return n

def rampe(couleurs,t,x,y,cell):
    """Couleur de la rampe à la position t, tramée entre deux teintes voisines."""
    t=min(.9999,max(0,t))*(len(couleurs)-1)
    i=int(t)
    seuil=(BAYER[(y//cell)&3][(x//cell)&3]+.5)/16
    return couleurs[i+1 if t-i>seuil else i]

def planete(im,cx,cy,R,a,k,theta,devant,rampe_p,rampe_a,lumiere,cell,seed,
            ancien,fond,premier_plan,bandes=7.0,halo=None,zone=None,trous=(.72,.76)):
    """Repeint la planète (centre cx,cy, rayon R) et son anneau (demi-grand axe a,
    aplatissement k, incliné de theta). devant=+1 : l'arc du bas est devant."""
    px=im.load()
    W,H=im.size
    n=bruit(seed)
    c,s=cos(theta),sin(theta)
    lx,ly,lz=lumiere
    ll=sqrt(lx*lx+ly*ly+lz*lz);lx,ly,lz=lx/ll,ly/ll,lz/ll
    # Repère de l'anneau : e1 le long du grand axe, e2 vers l'observateur côté « devant ».
    e1=(c,s,0.0)
    e2=(-s*k*devant,c*k*devant,sqrt(1-k*k))
    N=(e1[1]*e2[2]-e1[2]*e2[1],e1[2]*e2[0]-e1[0]*e2[2],e1[0]*e2[1]-e1[1]*e2[0])
    LN=lx*N[0]+ly*N[1]+lz*N[2]
    rin,rout=a*.62,a
    def profil(r):
        """Opacité et éclat de l'anneau selon le rayon (bandes et divisions)."""
        t=(r-rin)/(rout-rin)
        if t<0 or t>1:return 0,0
        if trous[0]<t<trous[1]:return 0,0
        if .30<t<.335 or .52<t<.535 or .9<t<.915:return 0,0
        e=.5+.3*sin(t*23)*sin(t*7+1)+.2*sin(t*61+2)
        if t>trous[1]:e*=.8
        if t<.3:e*=.7
        return 1,.35+.65*max(0,e)
    x0,x1=max(0,int(cx-a*1.08)),min(W,int(cx+a*1.08))
    y0,y1=max(0,int(cy-R*1.25)),min(H,int(cy+R*1.25))
    if zone:x0,y0,x1,y1=max(x0,zone[0]),max(y0,zone[1]),min(x1,zone[2]),min(y1,zone[3])
    for y in range(y0,y1):
        for x in range(x0,x1):
            o=px[x,y]
            if premier_plan(x,y,o):continue
            dx,dy=x-cx,y-cy
            d2=dx*dx+dy*dy
            u=dx*c+dy*s;v=(-dx*s+dy*c)*devant
            r=sqrt(u*u+(v/k)**2)
            dans=d2<R*R
            ton,eclat=profil(r)
            col=None
            # Anneau visible : l'arc de devant partout, l'arc arrière hors du disque.
            if ton and (v>0 or not dans):
                w=v/k
                P=(u*e1[0]+w*e2[0],u*e1[1]+w*e2[1],u*e1[2]+w*e2[2])
                pl=P[0]*lx+P[1]*ly+P[2]*lz
                qx,qy,qz=P[0]-pl*lx,P[1]-pl*ly,P[2]-pl*lz
                ombre=pl<0 and qx*qx+qy*qy+qz*qz<R*R
                e=eclat*(.22 if ombre else 1)
                col=rampe(rampe_a,e,x,y,cell)
            elif dans:
                nx,ny=dx/R,dy/R
                nz=sqrt(max(0,1-nx*nx-ny*ny))
                lam=max(0,nx*lx+ny*ly+nz*lz)
                # Latitude dans le repère de l'anneau : les bandes suivent l'équateur.
                lat=nx*e2[0]/k*0+(-nx*s+ny*c)*sqrt(1-k*k)*1.0-nz*k*devant
                tour=n(u/R*3.1+9,lat*4.2)*.9+n(u/R*7+3,lat*11)*.35
                b=.5+.5*sin(lat*bandes*3.14159+tour*2.4)
                b=.62+.38*b+.12*(n(x/9,y/9)-.5)
                t=(lam**.75)*b+.035
                # Ombre de l'anneau sur la planète.
                S=(nx*R,ny*R,nz*R)
                if abs(LN)>1e-6:
                    tt=-(S[0]*N[0]+S[1]*N[1]+S[2]*N[2])/LN
                    if tt>0:
                        Q=(S[0]+tt*lx,S[1]+tt*ly,S[2]+tt*lz)
                        if profil(sqrt(Q[0]**2+Q[1]**2+Q[2]**2))[0]:t*=.5
                # Liseré clair du limbe éclairé.
                if nz<.28 and lam>.2:t=min(1,t+.25*(.28-nz)/.28)
                col=rampe(rampe_p,t,x,y,cell)
            elif ancien(x,y,o):
                col=fond(x,y,o)
            if col is None:
                if halo and d2<(R*1.22)**2:
                    col=o
                else:continue
            if halo and not dans and not(ton and (v>0 or not dans)):
                g=exp(-(sqrt(d2)-R)/(R*.07))*max(0,.35-(dx*lx+dy*ly)/R*.65)
                if g>.02:col=tuple(min(255,int(col[i]+halo[i]*g)) for i in range(3))
            px[x,y]=col

def cosmos(src):
    im=Image.open(src).convert('RGB')
    px=im.load()
    rng=Random(4)
    def nebuleuse(x,y,o):
        r,g,b=o
        return y>262 and ((r>g+20 and b>100) or (b-g>=60 and b>140) or (r>150 and g>150 and b>150 and y>330))
    def ancien(x,y,o):
        r,g,b=o
        if (x-1385)**2+(y-185)**2<200**2:return True
        # Hors du disque : seulement dans l'ellipse de l'ancien anneau.
        u=(x-1385)*.9627-(y-185)*.2706;v=(x-1385)*.2706+(y-185)*.9627
        return (u/410)**2+(v/125)**2<1 and g>r+18 and g>48 and b-g<70
    def fond(x,y,o):
        v=rng.random()
        if v<.0010:return (235,245,255)
        if v<.0030:return (90,110,200)
        return (8,8,44) if (x//3+y//3)&1 else (10,10,52)
    bleu=[(4,8,40),(3,30,66),(0,62,92),(0,98,120),(0,138,150),(22,182,190),(70,222,222),(150,250,244),(228,255,252)]
    anneau=[(0,44,74),(0,92,116),(0,150,160),(40,206,208),(120,244,238),(226,255,252)]
    planete(im,1385,185,180,372,.27,radians(-15.7),1,bleu,anneau,(-.6,-.3,.78),3,11,
            ancien,fond,nebuleuse,halo=(0,150,170))
    clavier(im)
    return im

def pilot(src):
    im=Image.open(src).convert('RGB')
    px=im.load()
    W,H=im.size
    # Couleur du ciel par rangée, prise à droite de l'ancien anneau.
    ciel={}
    for y in range(H):
        v=[px[x,y] for x in range(0,760,3) if px[x,y][2]>px[x,y][0]+25 and px[x,y][1]<px[x,y][0]+12]
        if v:
            v.sort(key=lambda c:c[0]+c[1]+c[2])
            ciel[y]=v[len(v)//2]
        elif y-1 in ciel:ciel[y]=ciel[y-1]
    def montagne(x,y,o):
        r,g,b=o
        return y>694 and b>r+40 and g>r+8
    def ancien(x,y,o):
        r,g,b=o
        if not(x<760 and 470<y<800):return False
        if r>b-10 and r>110:return True
        c=ciel.get(y)
        return c is not None and r-c[0]>16 and (x>190 or y>=622) and 560<y<790 and not(g>r+8)
    def fond(x,y,o):
        return ciel.get(y,o)
    orange=[(96,34,84),(150,52,88),(200,80,84),(232,112,80),(244,150,90),(250,186,116),(255,216,150),(255,238,196)]
    anneau=[(120,48,92),(190,92,96),(232,140,104),(248,188,132),(255,226,170),(255,244,214)]
    planete(im,355,668,182,384,.19,radians(-15.8),1,orange,anneau,(-.62,-.5,.6),7,5,
            ancien,fond,montagne,bandes=6.0,zone=(0,470,760,800))
    return im

# ---------------------------------------------------------------------------
# Clavier de cosmos.png. Les touches du dessin sont gardées : seuls changent le
# bloc du curseur (Help et Undo larges, Insert, flèche, Clr Home, puis les trois
# flèches, comme sur un 1040 ST) et les légendes fausses.
def clavier(im):
    px=im.load()
    d=ImageDraw.Draw(im)
    rng=Random(7)
    try:
        police=lambda n:ImageFont.truetype(str(Path(__file__).resolve().parent.parent/'fonts'/'DejaVuSans.ttf'),n)
        police(10)
    except OSError:police=lambda n:ImageFont.load_default()
    ENCRE=(44,40,58)
    def lum(c):return (c[0]*3+c[1]*6+c[2])/10
    def efface(cx,cy,w,h):
        """Efface une légende : l'encre est ce qui est sombre sans toucher le bord
        de la fenêtre (les flancs de la touche, eux, le touchent). Rend son centre."""
        x0,y0=cx-w//2,cy-h//2
        L=[[lum(px[x0+i,y0+j]) for i in range(w)] for j in range(h)]
        tri=sorted(v for r in L for v in r)
        face=tri[len(tri)*3//4]
        noir=[[L[j][i]<face-26 for i in range(w)] for j in range(h)]
        bord=[[False]*w for _ in range(h)]
        pile=[(i,j) for i in range(w) for j in range(h) if (i in(0,w-1) or j in(0,h-1)) and noir[j][i]]
        while pile:
            i,j=pile.pop()
            if bord[j][i]:continue
            bord[j][i]=True
            for a,b in((i+1,j),(i-1,j),(i,j+1),(i,j-1)):
                if 0<=a<w and 0<=b<h and noir[b][a] and not bord[b][a]:pile.append((a,b))
        encre={(i,j) for i in range(w) for j in range(h) if noir[j][i] and not bord[j][i]}
        if not encre:return cx,cy
        large=set()
        for i,j in encre:
            for a in range(-2,3):
                for b in range(-2,3):
                    if 0<=i+a<w and 0<=j+b<h and not bord[j+b][i+a]:large.add((i+a,j+b))
        clair=lambda i,j:0<=i<w and 0<=j<h and (i,j) not in large and not noir[j][i]
        for i,j in sorted(large):
            a=i
            while a>=0 and not clair(a,j):a-=1
            b=i
            while b<w and not clair(b,j):b+=1
            v=[px[x0+k,y0+j] for k in (a,b) if 0<=k<w]
            if not v:
                v=[px[x0+i,y0+k] for k in range(h) if clair(i,k)][:1] or [(226,222,222)]
            px[x0+i,y0+j]=tuple(sum(c[n] for c in v)//len(v) for n in range(3))
        xs=[i for i,_ in encre];ys=[j for _,j in encre]
        return x0+(min(xs)+max(xs))//2,y0+(min(ys)+max(ys))//2
    def texte(cx,cy,s,n=14):
        f=police(n)
        l,t,r,b=d.textbbox((0,0),s,font=f)
        x,y=cx-(l+r)/2,cy-(t+b)/2
        d.text((x,y),s,fill=ENCRE,font=f);d.text((x+1,y),s,fill=ENCRE,font=f)
    def fleche(cx,cy,dx,dy):
        d.line([(cx-6*dx,cy-6*dy),(cx+6*dx,cy+6*dy)],fill=ENCRE,width=3)
        tx,ty=cx+7*dx,cy+7*dy
        d.polygon([(tx,ty),(tx-6*dx-5*dy,ty-6*dy-5*dx),(tx-6*dx+5*dy,ty-6*dy+5*dx)],fill=ENCRE)
    def legende(cx,cy,s,w=30,h=24,n=14):
        cx,cy=efface(cx,cy,w,h);texte(cx,cy,s,n)
    def elargie(boite,largeur):
        """Touche élargie : les deux bords gardés, le milieu étiré."""
        t=im.crop(boite);c=11
        out=Image.new('RGB',(largeur,t.height))
        out.paste(t.crop((0,0,c,t.height)),(0,0))
        out.paste(t.crop((t.width-c,0,t.width,t.height)),(largeur-c,0))
        out.paste(t.crop((c,0,t.width-c,t.height)).resize((largeur-2*c,t.height),Image.Resampling.BILINEAR),(c,0))
        return out
    # Touches reprises du dessin, légendes de la rangée 1 effacées avant l'étirement.
    efface(905,669,46,26);efface(993,669,46,26)
    gauche=im.crop((892,758,939,800));bas=im.crop((939,758,986,800));droite=im.crop((986,758,1034,800))
    help_=elargie((880,656,929,694),70);undo=elargie((971,656,1021,694),70)
    # Rangée 1 : Help et Undo.
    im.paste(help_,(880,656));im.paste(undo,(951,656))
    texte(915,668,'Help',13);texte(986,668,'Undo',13)
    # Rangée 2 : Insert, flèche haut, Clr Home.
    legende(909,701,'Insert',w=52,h=24,n=12)
    efface(952,701,40,24);fleche(953,701,0,-1)
    efface(997,701,46,24);texte(997,700,'Clr',13)
    # Rangées 3 et 4 : le boîtier, puis les trois flèches sous la rangée 2.
    gris=[px[x,y] for x in range(864,874) for y in range(730,800)]
    gris=[c for c in gris if lum(c)>150] or gris
    gris=tuple(sum(c[i] for c in gris)//len(gris) for i in range(3))
    for y in range(723,806):
        for x in range(876,1040):
            v=rng.randrange(-4,5)
            px[x,y]=tuple(max(0,min(255,gris[i]+v)) for i in range(3))
    sombre=px[881,695]
    d.rectangle([880,721,1028,766],fill=sombre)
    im.paste(gauche,(882,724));im.paste(bas,(931,724));im.paste(droite,(979,724))
    # Pavé numérique : ( ) / * puis 7 8 9 -, 4 5 6 +, 1 2 3 Enter.
    for cx,t in zip((1058,1100,1142),'()/'):texte(cx,669,t)
    legende(1185,668,'*',n=17)
    legende(1147,699,'9',n=15)
    legende(1192,701,'-',n=17)
    legende(1202,735,'+',n=17)
    efface(1217,786,30,30);texte(1217,786,'Ent',12)
    # Rangée du bas, clavier britannique : \ Z X C V B N M , . /
    for cx,t in zip((231,276,323,371,416,461,506,555,598,643,689),'\\ZXCVBNM,./'):
        legende(cx,769,t,w=32,h=24,n=14)

if __name__=='__main__':
    src=Path(sys.argv[1])
    cosmos(src/'cosmos.png').save('cosmos.png')
    pilot(src/'pilot.png').save('pilot.png')
