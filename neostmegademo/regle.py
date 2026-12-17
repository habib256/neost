"""Mesurer dans NeoST la règle de position de Ligne512.s, pour chaque état de réveil.

Usage : python3 regle.py <racine NeoST> [ATTENTE]
Construit out/REGLE.PRG et une disquette, capture l'écran sur ST (WS1 à WS4,
TOS 1.04), STE (TOS 1.62), et compare la position de chaque changement de couleur
à la règle du format .SPU. Écrit out/regle.txt : registre par pixel et par index,
-1 là où les machines ne s'accordent pas.
"""
import os,subprocess,sys,tempfile
from pathlib import Path
from PIL import Image

def spu(x,c):
    x1=10*c+(-5 if c&1 else 1)
    return c if x<x1 else (c+16 if x<x1+160 else c+32)

def construit(attente):
    vasm=os.environ.get('VASM') or ('.local/vasmm68k_mot' if Path('.local/vasmm68k_mot').exists() else 'vasmm68k_mot')
    subprocess.run([vasm,'-quiet','-m68000','-Ftos','-noesc','-no-opt',f'-DATTENTE512={attente}','-o','out/REGLE.PRG','Regle.s'],check=True)
    disk='out/regle.st'
    Path(disk).write_bytes(bytes(737280))
    subprocess.run(['mformat','-i',disk,'-a','-t','80','-h','2','-s','9','::'],check=True)
    subprocess.run(['mmd','-i',disk,'::AUTO'],check=True)
    subprocess.run(['mcopy','-i',disk,'out/REGLE.PRG','::AUTO/REGLE.PRG'],check=True)
    return disk

def mesure(neo,disk,machine,rom,ws):
    with tempfile.TemporaryDirectory() as tmp:
        copie=Path(tmp)/'d.st';copie.write_bytes(Path(disk).read_bytes())
        args=[f'{neo}/build/neost-headless',f'{neo}/roms/{rom}.img','--machine',machine,'--mem','1m',
              '--disk',str(copie),'--disk-ro','--frames','700','--screenshot',str(Path(tmp)/'s.ppm')]
        if ws:args+=['--wakestate',str(ws)]
        subprocess.run(args,check=True,capture_output=True)
        im=Image.open(Path(tmp)/'s.ppm').convert('RGB')
    w,h=im.size
    px=im.load()
    lignes=[y for y in range(h) if any(px[x,y]!=(0,0,0) for x in range(w))]
    top=lignes[0]
    left=min(x for x in range(w) if px[x,top]!=(0,0,0))
    regle={}
    for y in range(199):
        c=y%15+1
        row=[px[left+x,top+y] for x in range(320)]
        for x,(r,g,b) in enumerate(row):
            p=0 if r>g and r>b else (1 if g>b else 2)
            regle.setdefault((x,c),set()).add(c+16*p)
    return regle,(left,top)

if __name__=='__main__':
    neo=Path(sys.argv[1]).resolve()
    os.chdir(Path(__file__).parent)
    attente=int(sys.argv[2]) if len(sys.argv)>2 else 0
    disk=construit(attente)
    essais=[('st','tos104uk',ws) for ws in (1,2,3,4)]+[('ste','tos162uk',0)]
    tables={}
    for machine,rom,ws in essais:
        regle,origine=mesure(neo,disk,machine,rom,ws)
        nom=f'{machine} WS{ws}' if ws else machine
        ecarts=sorted((x,c) for (x,c),s in regle.items() if s!={spu(x,c)})
        print(nom,'origine',origine,'pixels hors règle .SPU',len(ecarts),ecarts[:12])
        tables[nom]=regle
    lignes=[]
    for x in range(320):
        rang=['0']
        for c in range(1,16):
            vus=set().union(*(t[(x,c)] for t in tables.values()))
            rang.append(str(vus.pop()) if len(vus)==1 else '-1')
        lignes.append(' '.join(rang))
    Path('out/regle.txt').write_text('\n'.join(lignes)+'\n')
