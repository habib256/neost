"""Compresser en LZ4 les sections et la table de relogement du PRG assemblé."""
import ctypes as C
from ctypes.util import find_library
from pathlib import Path
import struct,sys,os,subprocess
lib=C.CDLL(find_library('lz4') or '/opt/homebrew/opt/lz4/lib/liblz4.dylib')
f=Path(sys.argv[1])
b=f.read_bytes()
t,d,z,n=struct.unpack_from('>4I',b,2)
assert b[:2]==b'\x60\x1a' and b[26:28]==bytes(2)
data=b[28:28+t+d]+b[28+t+d+n:]
assert len(data)<t+d+z
# Au-delà, TOS 2.06 et EmuTOS ne laissent plus assez de mémoire sur une machine de 1 Mo.
assert t+d+z<=944800,('programme trop grand',t+d+z)
buf=C.create_string_buffer(2*len(data))
size=lib.LZ4_compress_HC(data[::-1],buf,len(data),len(buf),12)
assert size
encoded=buf.raw[:size]
# Vérifier la décompression à rebours, y compris la marge de recouvrement.
i=j=0
def length(n):
    global i
    if n==15:
        while True:
            x=encoded[i];i+=1;n+=x
            if x!=255:break
    return n
while i<size:
    token=encoded[i];i+=1
    n=length(token>>4);i+=n;j+=n
    if i==size:break
    i+=2;j+=4+length(token&15)
    assert size-i<=len(data)+512-j
assert j==len(data)
Path('out/block.bin').write_bytes(encoded[::-1])
Path('out/lengths.i').write_text(f'RAW equ {len(data)}\nBODY equ {t+d}\nTOTAL equ {t+d+z}\n')
subprocess.run([os.environ.get('VASM','vasmm68k_mot'),'-quiet','-m68000','-Ftos','-nosym','-o',str(f),'unpack.s'],check=True)
print(f'{f}  {len(b)} -> {f.stat().st_size}')
