"""Graphismes du spectacle. Les couleurs 1, 2 et 4 suivent les rasters."""
from finalgen import *
from math import sin,cos,pi
# Bas de casse pour le nom de l’émulateur, le lien et la dédicace.
petites={
'm':[0,0,108,126,126,102,102,0],
'a':[0,0,60,6,62,102,62,0],'b':[96,96,124,102,102,102,124,0],
'd':[6,6,62,102,102,102,62,0],'e':[0,0,60,102,126,96,60,0],
'g':[0,62,102,102,62,6,60,0],'h':[96,96,124,102,102,102,102,0],
'i':[24,0,56,24,24,24,60,0],'n':[0,0,124,102,102,102,102,0],
'o':[0,0,60,102,102,102,60,0],'r':[0,0,108,118,96,96,96,0],
's':[0,0,62,96,60,6,124,0],'t':[16,48,124,48,48,54,28,0],
'u':[0,0,102,102,102,102,62,0]}
def letter(c,j):
    if c in petites:return petites[c][j]
    i=ord(c)-32
    return 255-font[i//16*128+i%16+j*16]
# Logo incliné, biseau et réflexion de l'horizon.
screen=[[0]*320 for _ in range(200)]
for _ in range(280):
    screen[rng.randrange(180)][rng.randrange(320)]=rng.choice((1,2,4,7))
for y in (17,20,131,134):
    for x in range(20,300):
        screen[y][x]=1 if y%2 else 4
def label(text,y,col,sx=1,sy=1):
    for i,c in enumerate(text):
        for j in range(8*sy):
            for k in range(8*sx):
                if letter(c,j//sy)&(128>>(k//sx)):
                    screen[y+j][160-len(text)*4*sx+i*8*sx+k]=col
label('ATARI  ST  /  STE  /  TT  /  FALCON',27,1)
label('Megademo',109,15,3,2)
label('habib256.github.io/neost/',164,14)
mask=set()
for y in range(56):
    for i,c in enumerate('NeoST'):
        for x in range(56):
            if letter(c,y//8)&(128>>(x//7)):
                mask.add((20+i*56+x+(26-y)//3,y+40))
for d in range(6,0,-1):
    for x,y in mask:screen[y+d][x+d]=8+(6-d)//2
for x,y in mask:
    h=y-40
    k=[14,13,12,11,12,14,15,8,9,10,11,12,13,14][h//4]
    if (x-1,y-1) not in mask:k=15
    elif (x+1,y+1) not in mask:k=9
    elif (x-y)%109<4:k=15
    screen[y][x]=k
save('title',[v for row in screen for v in planes(row)])
from lettering import glyph
from artwork import construct
construct(letter,planes,save)
# Tables partagées avec spectacle.c, mots signés gros-boutistes.
w=[round(127*sin(i*pi/128))&65535 for i in range(256)]
for c in range(32,128):
    w.extend(glyph(chr(c),y,letter) for y in range(8))
def string(s):
    s=s.ljust(40)
    w.extend(ord(a)<<8|ord(b) for a,b in zip(s[::2],s[1::2]))
for s in ['PLAY THE ATARI ST IN YOUR BROWSER','NeoST   /   FREE AND OPEN SOURCE','A TRIBUTE TO THE ST AND STE SCENE',
          'NeoST   /   THE ATARI ST EMULATOR','PLAY IN YOUR BROWSER','OR DOWNLOAD NeoST FOR YOUR DESKTOP',
          'NeoST Megademo','COURANT ASCENDANT  /  YM2149','RESPECT TO THE ATARI SCENE',
          'YOU TOOK THE ST BEYOND ITS BORDERS','WITHOUT YOU THIS DEMO WOULD NOT EXIST','TRY NeoST NOW   /   SPACE TO EXIT',
          'T H A N K   Y O U   -   S T   +   S T E','NeoST Megademo   *   BEYOND THE BORDER',
          '','','','',
          'NeoST','02   /   LIQUID CHROME','03   /   AFTERSHOCK','04   /   PHASE SHIFT','05   /   WORMHOLE','06   /   MEMORY CUBE']:
    assert len(s)<=40
    string(s.center(40))
assert len(w)==1504
# Les mêmes particules parcourent six surfaces ordonnées, sans mélange aléatoire.
from worlds import lake,vortex
logo=[]
for n,c in enumerate('NeoST'):
    for y in range(7):
        for x in range(8):
            if letter(c,y)&(128>>x):logo.append((n*8+x-19.5,y-3))
for shape in range(6):
    for i in range(320):
        a,b=i//8*pi/20,i%8*pi/4
        if shape==0:
            x,y,z=(81+23*cos(b))*cos(a), (46+17*cos(b))*sin(a),28*sin(b)+25*sin(2*a)
        elif shape==1:
            r=57+22*cos(3*a)+9*cos(b)
            x,y,z=1.38*r*cos(2*a),.88*r*sin(2*a),38*sin(3*a)+12*sin(b)
        elif shape==2:
            u=i%160//4*pi/10+(i//160)*pi
            x,y,z=(i%160//4-19.5)*6,48*sin(u)+8*sin(b*2),49*cos(u)+8*cos(2*b)
        elif shape==3:
            u,v=i//16*pi/10,(i%16-7.5)*pi/16
            x,y,z=75*cos(v)*cos(u),75*sin(v),75*cos(v)*sin(u)
        elif shape==4:
            u=i*pi/160
            r=70+43*cos(5*u)
            x,y,z=r*cos(u),r*.64*sin(u),44*sin(5*u)
        else:
            u,v=logo[i%len(logo)]
            x,y,z=u*6.4,v*12+(i//len(logo)-.5)*5,0
        w.extend((round(x)&65535,round(y)&65535,round(z)&65535))
for view in (lake(),vortex()):
    for row in view:w.extend(planes(row))
# Masques de lueurs sur deux mots, pour chaque niveau et chaque alignement.
for level in range(5):
    for x in range(16):
        for y in range(-3,4):
            row=[0]*32
            for j in range(-3,4):
                d=j*j+y*y
                c=0
                if d<=level*1.35:c=[4,4,8,2,2][level]
                if d<=level*.56:c=[4,8,10,6,6][level]
                if level==4 and (not j or not y):c=6 if d<5 else 2
                if not d:c=[8,10,11,15,15][level]
                row[((x-3)%16)+3+j]=c
            w.extend(planes(row))
save('tables',w)
# Ruban spécifique au spectacle, indépendant du vol autonome.
texte=Path('scroll.txt').read_text().strip()+'        '
assert all(32<=ord(c)<128 for c in texte)
colonnes=bytearray()
for c in map(chr,range(32,128)):
    for bit in range(7,-1,-1):
        colonnes.append(sum(((glyph(c,j,letter)>>bit)&1)<<(7-j) for j in range(8)) if c in texte else 0)
Path('export/colonnes.bin').write_bytes(colonnes)
Path('export/megademo.raw').write_bytes(texte.encode('ascii'))

save('encres',[65535 if c&(1<<k) else 0 for c in ([5,6,7,15,14,13,12,10,9,10,11,7,6,5,6,7]*2) for k in range(4)])
