"""Planche des animaux sans machine émulée : apercu.py DÉBUT FIN PAS SORTIE.png
L'horloge va de 0 à 3999, soit mille trames par tableau.
apercu.py --controle vérifie seulement que rien ne sort de l'écran."""
import sys,subprocess,tempfile
from pathlib import Path
from PIL import Image
from faune3d import ANIMAUX,ciels
def rgb(c):return tuple((c>>k&7)*255//7 for k in (8,4,0))
controle=sys.argv[1:]==['--controle']
debut,fin,pas,sortie=(0,0,0,'') if controle else (*map(int,sys.argv[1:4]),sys.argv[4])
colonnes=int(sys.argv[5]) if len(sys.argv)>5 else 4
with tempfile.TemporaryDirectory() as d:
    subprocess.run(['cc','-O1','-fwrapv','-fsanitize=undefined,address','-o',d+'/a','apercu.c'],check=True)
    r=subprocess.run([d+'/a','export/faune.bin',str(debut),str(fin),str(pas),d+'/v'])
    if controle:sys.exit(r.returncode)
    vues=sorted(Path(d).glob('v*.pgm'))
    ciel=ciels()
    planche=Image.new('RGB',(322*colonnes,182*(-(-len(vues)//colonnes))))
    for i,f in enumerate(vues):
        t=int(f.stem[1:]);n=t//1000;q=t%1000
        im=Image.open(f).convert('RGB');src=Image.open(f).load();px=im.load()
        pal=[rgb(int(c,16)) for c in ANIMAUX[n]['palette'].split()]
        niveau=min(7,q//16,(999-q)//16)
        for y in range(180):
            fond=rgb(ciel[n*256+niveau*32+y//6])
            for x in range(320):px[x,y]=pal[src[x,y]] if src[x,y] else fond
        planche.paste(im,(322*(i%colonnes),182*(i//colonnes)))
    planche.save(sortie)
sys.exit(r.returncode)
