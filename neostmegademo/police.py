"""Police originale de la NeoST Megademo : squelettes à pans coupés.

Chaque lettre est une suite de traits sur une grille de 2 unités de large et
4 de haut (ligne de base à 4, hauteur d'x à 1,4, jambage à 5). Le même dessin
donne toutes les tailles : seule l'épaisseur du trait change. Aucun fichier de
police n'est lu ; le dessin est celui de ce fichier.
"""
from PIL import Image,ImageDraw
from functools import lru_cache
from math import hypot

KX,KY,XT=.55,.8,1.4
def _octo(x0,y0,x1,y1,kx=KX,ky=KY):
    return [(x0+kx,y0),(x1-kx,y0),(x1,y0+ky),(x1,y1-ky),(x1-kx,y1),(x0+kx,y1),(x0,y1-ky),(x0,y0+ky),(x0+kx,y0)]
_C=[(2,KY),(2-KX,0),(KX,0),(0,KY),(0,4-KY),(KX,4),(2-KX,4),(2,4-KY)]
_P=[(0,4),(0,0),(2-KX,0),(2,KY*.8),(2,2.2-KY*.7),(2-KX,2.2),(0,2.2)]
k=KY*.6
TRAITS={
'A':[[(0,4),(0,KY),(KX,0),(2-KX,0),(2,KY),(2,4)],[(0,2.5),(2,2.5)]],
'B':[[(0,0),(2-KX,0),(2,KY*.8),(2,2-k),(2-KX*.7,2),(2,2+k),(2,4-KY*.8),(2-KX,4),(0,4),(0,0)],[(0,2),(2-KX*.7,2)]],
'C':[_C],
'D':[[(0,0),(2-KX,0),(2,KY),(2,4-KY),(2-KX,4),(0,4),(0,0)]],
'E':[[(2,0),(0,0),(0,4),(2,4)],[(0,2),(1.5,2)]],
'F':[[(2,0),(0,0),(0,4)],[(0,2),(1.5,2)]],
'G':[_C+[(2,2.2),(1.1,2.2)]],
'H':[[(0,0),(0,4)],[(2,0),(2,4)],[(0,2),(2,2)]],
'I':[[(1,0),(1,4)],[(.35,0),(1.65,0)],[(.35,4),(1.65,4)]],
'J':[[(2,0),(2,4-KY),(2-KX,4),(KX,4),(0,4-KY),(0,3)]],
'K':[[(0,0),(0,4)],[(2,0),(0,2.3)],[(.75,1.7),(2,4)]],
'L':[[(0,0),(0,4),(2,4)]],
'M':[[(0,4),(0,0),(1,2.1),(2,0),(2,4)]],
'N':[[(0,4),(0,0),(2,4),(2,0)]],
'O':[_octo(0,0,2,4)],
'P':[_P],
'Q':[_octo(0,0,2,4),[(1.1,2.9),(2.05,4.15)]],
'R':[_P,[(1,2.2),(2,4)]],
'S':[[(2,KY),(2-KX,0),(KX,0),(0,KY),(0,2-k),(KX,2),(2-KX,2),(2,2+k),(2,4-KY),(2-KX,4),(KX,4),(0,4-KY)]],
'T':[[(0,0),(2,0)],[(1,0),(1,4)]],
'U':[[(0,0),(0,4-KY),(KX,4),(2-KX,4),(2,4-KY),(2,0)]],
'V':[[(0,0),(1,4),(2,0)]],
'W':[[(0,0),(0,4),(1,1.9),(2,4),(2,0)]],
'X':[[(0,0),(2,4)],[(2,0),(0,4)]],
'Y':[[(0,0),(1,2.1),(2,0)],[(1,2.1),(1,4)]],
'Z':[[(0,0),(2,0),(0,4),(2,4)]],
'0':[_octo(0,0,2,4),[(.75,2.7),(1.25,1.3)]],
'1':[[(.3,1.1),(1.1,0),(1.1,4)],[(.3,4),(1.9,4)]],
'2':[[(0,KY),(KX,0),(2-KX,0),(2,KY),(2,1.7),(0,4),(2,4)]],
'3':[[(0,KY*.8),(KX,0),(2-KX,0),(2,KY),(2,2-k),(2-KX,2),(2,2+k),(2,4-KY),(2-KX,4),(KX,4),(0,4-KY*.8)],[(.8,2),(2-KX,2)]],
'4':[[(1.5,4),(1.5,0),(0,2.8),(2,2.8)]],
'5':[[(2,0),(0,0),(0,1.8),(2-KX,1.8),(2,1.8+KY),(2,4-KY),(2-KX,4),(KX,4),(0,4-KY)]],
'6':[[(2,KY),(2-KX,0),(KX,0),(0,KY),(0,4-KY),(KX,4),(2-KX,4),(2,4-KY),(2,1.9+KY*.6),(2-KX,1.9),(0,1.9)]],
'7':[[(0,0),(2,0),(.8,4)]],
'8':[[(KX,0),(2-KX,0),(2,KY*.8),(2,2-k),(2-KX,2),(2,2+k),(2,4-KY*.8),(2-KX,4),(KX,4),(0,4-KY*.8),(0,2+k),(KX,2),(0,2-k),(0,KY*.8),(KX,0)],[(KX,2),(2-KX,2)]],
'9':[[(0,4-KY),(KX,4),(2-KX,4),(2,4-KY),(2,KY),(2-KX,0),(KX,0),(0,KY),(0,2.1-KY*.6),(KX,2.1),(2,2.1)]],
'.':[[(.8,3.8),(1.2,3.8)]],
',':[[(1.1,3.7),(.7,4.5)]],
"'":[[(1.1,0),(.8,.9)]],
':':[[(.8,1.5),(1.2,1.5)],[(.8,3.6),(1.2,3.6)]],
'-':[[(.2,2.1),(1.8,2.1)]],
'+':[[(.2,2.1),(1.8,2.1)],[(1,1),(1,3.2)]],
'*':[[(1,1),(1,3.2)],[(.2,1.5),(1.8,2.7)],[(1.8,1.5),(.2,2.7)]],
'/':[[(1.8,0),(.2,4)]],
'!':[[(1,0),(1,2.6)],[(.85,3.8),(1.15,3.8)]],
'?':[[(0,KY),(KX,0),(2-KX,0),(2,KY),(2,1.5),(1,2.2),(1,2.7)],[(.85,3.8),(1.15,3.8)]],
'(':[[(1.5,0),(.7,KY),(.7,4-KY),(1.5,4)]],
')':[[(.5,0),(1.3,KY),(1.3,4-KY),(.5,4)]],
'&':[[(2,4),(.4,1.3),(.4,.7),(.9,0),(1.4,.7),(1.4,1.2),(0,2.9),(0,3.4),(.5,4),(1.1,4),(2,2.6)]],
'@':[[(2,2.9),(1.1,2.9),(1.1,1.5),(2,1.5),(2,KY),(2-KX,0),(KX,0),(0,KY),(0,4-KY),(KX,4),(2,4)]],
'a':[[(.2,XT),(2-KX,XT),(2,XT+k),(2,4)],[(2,2.6),(KX,2.6),(0,2.6+k*.7),(0,4-k*.7),(KX,4),(2,4)]],
'b':[[(0,0),(0,4),(2-KX,4),(2,4-k),(2,XT+k),(2-KX,XT),(0,XT)]],
'd':[[(2,0),(2,4),(KX,4),(0,4-k),(0,XT+k),(KX,XT),(2,XT)]],
'e':[[(0,2.75),(2,2.75),(2,XT+k),(2-KX,XT),(KX,XT),(0,XT+k),(0,4-k),(KX,4),(1.9,4)]],
'g':[[(2,4),(KX,4),(0,4-k),(0,XT+k),(KX,XT),(2,XT),(2,5-k),(2-KX,5),(.2,5)]],
'h':[[(0,0),(0,4)],[(0,XT),(2-KX,XT),(2,XT+k),(2,4)]],
'i':[[(1,XT),(1,4)],[(.85,.4),(1.15,.4)]],
'm':[[(0,4),(0,XT),(.75,XT),(1,XT+.5),(1,4)],[(1,XT+.5),(1.25,XT),(2-KX*.6,XT),(2,XT+k*.8),(2,4)]],
'n':[[(0,4),(0,XT),(2-KX,XT),(2,XT+k),(2,4)]],
'o':[_octo(0,XT,2,4,KX,k)],
'r':[[(0,4),(0,XT)],[(0,XT+k),(KX,XT),(2,XT)]],
's':[[(2,XT),(KX,XT),(0,XT+k*.7),(0,2.7-k*.5),(KX*.7,2.7),(2-KX*.7,2.7),(2,2.7+k*.5),(2,4-k*.7),(2-KX,4),(0,4)]],
't':[[(.7,.4),(.7,4-k),(.7+KX,4),(2,4)],[(0,XT),(1.7,XT)]],
'u':[[(0,XT),(0,4-k),(KX,4),(2,4)],[(2,XT),(2,4)]],
}
ETROITES={'I':.5,'1':.75,'.':.45,',':.45,"'":.45,':':.45,'!':.45,'i':.45,'(':.6,')':.6}

@lru_cache(maxsize=None)
def masque(c,w,h,trait,jambage=False):
    """Pixels (x,y) du caractère dans une boîte w x h, trait de `trait` pixels.
    jambage=True : la boîte descend jusqu'à 5 unités (g)."""
    if c not in TRAITS:return frozenset()
    S=8
    im=Image.new('L',(w*S,h*S))
    d=ImageDraw.Draw(im)
    large=w*ETROITES.get(c,1)
    large=max(trait,large)
    x0=(w-large)/2
    haut=5 if jambage else 4
    def pt(p):
        return ((x0+trait/2+p[0]*(large-trait)/2)*S,(trait/2+p[1]*(h-trait)/haut)*S)
    r=trait*S/2
    for ligne in TRAITS[c]:
        pts=[pt(p) for p in ligne]
        for a,b in zip(pts,pts[1:]):
            dx,dy=b[0]-a[0],b[1]-a[1]
            n=hypot(dx,dy) or 1
            ux,uy=dx/n*r,dy/n*r
            # Trait à bouts carrés, prolongé d'une demi-épaisseur : les angles se ferment.
            d.polygon([(a[0]-ux-uy,a[1]-uy+ux),(b[0]+ux-uy,b[1]+uy+ux),(b[0]+ux+uy,b[1]+uy-ux),(a[0]-ux+uy,a[1]-uy-ux)],fill=255)
    petit=im.resize((w,h),Image.Resampling.BOX)
    return frozenset((x,y) for x in range(w) for y in range(h) if petit.getpixel((x,y))>=120)

if __name__=='__main__':
    # Planche de contrôle : python3 police.py planche.png
    import sys
    texte=['ABCDEFGHIJKLM','NOPQRSTUVWXYZ','0123456789','.,\':-+*/!?()&@','abdeghimnostu','NeoST Megademo']
    out=Image.new("RGB",(15*34+8,len(texte)*3*44),(10,10,30))
    y=4
    for w,h,t in ((32,36,7),(16,22,4),(8,8,2)):
        for ligne in texte:
            for i,c in enumerate(ligne):
                for p in masque(c,w-2,h-2,t):out.putpixel((4+i*(w+2)+p[0],y+p[1]),(230,230,240))
            y+=h+6
    out.crop((0,0,out.width,y)).resize((out.width*2,y*2),Image.Resampling.NEAREST).save(sys.argv[1])
