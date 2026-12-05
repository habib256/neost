#!/usr/bin/env python3
# =============================================================================
#  run_os_judges.py — systèmes et pilotes réels comme juges du TT030 et du Falcon030.
#
#  Hors paliers : les médias se téléchargent (logiciel libre ou gratuit), ne se
#  versionnent pas, et sont épinglés par leur SHA-256 (docs/TEST_SOFTWARE.md,
#  « TT et Falcon — systèmes et pilotes réels »). Un média absent rend le code 77.
#
#    --media DIR  dossier qui contient, au choix :
#      freemint-1-19-428c9f2f-tt_falcon_clones.zip   (FreeMiNT, GPL)
#      hddrdemo130_scsi.img                          (HDDRIVER 13.02 démo, hddriver.net)
#      loadbsd.ttp, netbsd-ATARITT.gz, sysinst.fs.gz (NetBSD 11.1/atari, BSD)
#
#  Cas :
#    mint-tt       FreeMiNT sous EmuTOS 512k, TT 4 + 16 Mio, SCSI 0
#    mint-falcon   FreeMiNT sous EmuTOS 512k, Falcon 14 Mio + 68882, IDE maître
#    hddriver      HDDRIVER démo : TT TOS 3.06 SCSI, Falcon TOS 4.04 SCSI et IDE
#    netbsd-tt     NetBSD 11.1 : noyau, ramdisk de sysinst depuis A:, shell, dd sur sd0
#
#  Juge FreeMiNT : `exec u:/bin/bash u:/c/test.sh` avant GEM= dans mint.cnf ; le script
#  écrit /c/result.txt, relu par mtools après le run : empreintes MD5 de binaires lus par
#  XHDI, écriture de 700 000 octets relue, et deux PRG forgés : MPOK lit un bloc Mxalloc,
#  MPBAD le relit après Mfree et doit mourir de SIGBUS (protection mémoire, PMMU).
#  Juge NetBSD : la copie par `dd` des secteurs 2000-2007 vers 2-9 de sd0, vue de l'hôte.
#
#  Le binaire du bash du paquet « tt_falcon_clones » exige un coprocesseur : le Falcon
#  tourne avec --fpu. Un harnais qui monte un disque l'écrit : tout se fait dans un
#  dossier temporaire.
# =============================================================================
from __future__ import annotations

import argparse
import gzip
import hashlib
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import zipfile

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HEADLESS = os.path.join(HERE, 'build', 'neost-headless')
ROMS = os.path.join(HERE, 'roms')
MAKE_HD = os.path.join(HERE, 'tools', 'make_hd_image.py')

PINS = {
    'freemint-1-19-428c9f2f-tt_falcon_clones.zip':
        '9858002a1d3b4e5ae4e75a184908f6b59a589f2d89e2961ce3d2bea880fe93de',
    'hddrdemo130_scsi.img': 'e03f3a4ce32eeaeaf9dc0c37b0d16d3a814b82c642c84ae8ad6d4e60513e61e7',
    'loadbsd.ttp': 'd8f8e725cb551e4fcd300385ea6e3bee4428aac1b6166e6f471ccc44b5716182',
    'netbsd-ATARITT.gz': '27443b09f45643f1caa885f8e048b67e2530b54492761a317787c90ed5226db9',
    'sysinst.fs.gz': '1408905b2806b95ed551d32c40f13242448c1c275a2f912800377c7128596d77',
}
SKIP = 77
MTOOLS_ENV = dict(os.environ, MTOOLS_SKIP_CHECK='1')   # MiNT pose le bit « sale » du FAT16


# --- PRG forgés ----------------------------------------------------------------------
def prg(code: bytes) -> bytes:
    if len(code) & 1:
        code += b'\0'
    return struct.pack('>HIIIIIIH', 0x601A, len(code), 0, 0, 0, 0, 0, 0) + code + b'\0' * 4


def words(*ws) -> bytes:
    return b''.join(struct.pack('>H', w & 0xFFFF) for w in ws)


def mp_probe(free_first: bool) -> bytes:
    """Mxalloc(16 Kio, ST) ; [Mfree] ; lecture du bloc ; Cconws ; Pterm0."""
    body = words(0x3F3C, 0, 0x2F3C, 0, 0x4000, 0x3F3C, 0x44, 0x4E41, 0x508F, 0x2E00, 0x2247)
    if free_first:
        body += words(0x2F00, 0x3F3C, 0x49, 0x4E41, 0x5C8F)
    body += words(0x2011)                                       # MOVE.L (A1),D0
    tail = words(0x3F3C, 9, 0x4E41, 0x5C8F, 0x4267, 0x4E41)
    return prg(body + words(0x487A, 2 + len(tail)) + tail + b'MP-READ-DONE\r\n\0')


def launcher(path: str, args: str) -> bytes:
    """PRG d'AUTO : Mshrink à 2 Kio, puis Pexec(0, path, args) et Pterm0."""
    name, cmd = path.encode() + b'\0', bytes([len(args)]) + args.encode() + b'\0'
    pre = [0x2A6F, 4, 0x4FFA, 0, 0x2F3C, 0, 0x0800, 0x2F0D, 0x4267, 0x3F3C, 0x4A, 0x4E41, 0x4FEF, 12]
    run = [0x42A7, 0x487A, 0, 0x487A, 0, 0x4267, 0x3F3C, 0x4B, 0x4E41, 0x4FEF, 16, 0x4267, 0x4E41]
    code = pre + run
    data = cmd + name + (b'\0' if (len(cmd) + len(name)) & 1 else b'')
    size = len(code) * 2
    code[3] = size + len(data) + 512 - 6                     # pile au-dessus des chaînes
    code[len(pre) + 2] = size - (len(pre) + 2) * 2
    code[len(pre) + 4] = size + len(cmd) - (len(pre) + 4) * 2
    return prg(words(*code) + data + bytes(512))


# --- outils --------------------------------------------------------------------------
def sha256(path: str) -> str:
    with open(path, 'rb') as f:
        return hashlib.sha256(f.read()).hexdigest()


def media(dir_: str, name: str) -> str | None:
    path = os.path.join(dir_, name)
    if not os.path.exists(path):
        print(f'SKIP: {name} absent from {dir_}')
        return None
    if sha256(path) != PINS[name]:
        print(f'SKIP: {name} does not match its pinned SHA-256')
        return None
    return path


def rom(name: str) -> str | None:
    path = os.path.join(ROMS, name)
    if not os.path.exists(path):
        print(f'SKIP: ROM {name} absent')
        return None
    return path


def headless(cwd: str, *args: str) -> str:
    r = subprocess.run([HEADLESS, *args], cwd=cwd, capture_output=True, text=True)
    return r.stdout + r.stderr


def make_image(tree: str, out: str, size_mb: int, donor: str | None = None) -> None:
    cmd = [sys.executable, MAKE_HD, tree, out, '--size-mb', str(size_mb), '--label', 'JUDGE']
    cmd += ['--driver-from', donor] if donor else ['--no-driver']
    subprocess.run(cmd, check=True, capture_output=True)


def mget(image: str, path: str) -> bytes | None:
    r = subprocess.run(['mcopy', '-i', f'{image}@@1024', '::' + path, '-'],
                       capture_output=True, env=MTOOLS_ENV)
    return r.stdout if r.returncode == 0 else None


# --- FreeMiNT -------------------------------------------------------------------------
MINT_SCRIPT = """exec > /c/result.txt 2>&1
echo BEGIN
cat /kern/cpuinfo
sysctl hw.model
/c/mpok.tos ; echo "mpok rc=$?"
/c/mpbad.tos ; echo "mpbad rc=$?"
md5sum {bins}
dd if={src} of=/c/wr.bin bs=1000 count=700
md5sum /c/wr.bin
sync
echo END
sync
"""
MINT_BINS = ('bash', 'cat', 'cp', 'dd', 'e2fsck', 'sysctl')


def mint_tree(zip_path: str, work: str) -> str:
    tree = os.path.join(work, 'tree')
    with zipfile.ZipFile(zip_path) as z:
        z.extractall(tree)
    shutil.rmtree(os.path.join(tree, 'guides'), ignore_errors=True)
    sysdir = os.path.join(tree, 'mint', '1-19-428')
    for d in ('fonts', 'keyboard'):
        shutil.rmtree(os.path.join(sysdir, d), ignore_errors=True)
    gem = os.path.join(sysdir, 'sys-root', 'opt', 'GEM')
    for d in os.listdir(gem):
        if d not in ('teradesk', 'toswin2'):
            shutil.rmtree(os.path.join(gem, d))
    cnf = os.path.join(sysdir, 'mint.cnf')
    with open(cnf, 'rb') as f:
        s = f.read()
    s = s.replace(b'GEM=${SYSDIR}xaaes/xaloader.prg',
                  b'exec u:/bin/bash u:/c/test.sh\r\nGEM=${SYSDIR}xaaes/xaloader.prg', 1)
    with open(cnf, 'wb') as f:
        f.write(s)
    bins = ' '.join(f'/c/mint/1-19-428/sys-root/bin/{b}' for b in MINT_BINS)
    with open(os.path.join(tree, 'test.sh'), 'w', newline='\n') as f:
        f.write(MINT_SCRIPT.format(bins=bins, src='/c/mint/1-19-428/sys-root/bin/bash'))
    with open(os.path.join(tree, 'MPOK.TOS'), 'wb') as f:
        f.write(mp_probe(False))
    with open(os.path.join(tree, 'MPBAD.TOS'), 'wb') as f:
        f.write(mp_probe(True))
    return tree


def judge_mint(label: str, image: str, tree: str) -> bool:
    res = mget(image, 'result.txt')
    if res is None:
        print(f'FAIL: {label}: no result.txt (FreeMiNT did not run the script)')
        return False
    text = res.decode('latin-1')
    binroot = os.path.join(tree, 'mint', '1-19-428', 'sys-root', 'bin')
    want = {b: hashlib.md5(open(os.path.join(binroot, b), 'rb').read()).hexdigest() for b in MINT_BINS}
    got = dict((m.group(2), m.group(1)) for m in
               re.finditer(r'^([0-9a-f]{32})  /c/mint/1-19-428/sys-root/bin/(\S+)$', text, re.M))
    src = open(os.path.join(binroot, 'bash'), 'rb').read()[:700000]
    wr = re.search(r'^([0-9a-f]{32})  /c/wr\.bin$', text, re.M)
    checks = {
        'MD5 of the binaries read through XHDI': got == want,
        'file written then read back': bool(wr) and wr.group(1) == hashlib.md5(src).hexdigest(),
        'host copy of the written file': mget(image, 'wr.bin') == src,
        'own memory readable (MPOK rc=0)': 'mpok rc=0' in text,
        'freed block faults (MPBAD rc=138, SIGBUS)': 'mpbad rc=138' in text,
        'script complete': '\nEND' in text,
    }
    xa = mget(image, 'mint/1-19-428/xaaes/xa_boot.log')
    checks['XaAES launches its shell'] = bool(xa) and b'Launch shell' in xa
    bad = [k for k, ok in checks.items() if not ok]
    model = re.search(r'hw\.model = (.*)', text)
    bogo = re.search(r'BogoMIPS:\s*(\S+)', text)
    info = f"{model.group(1) if model else '?'}, BogoMIPS {bogo.group(1) if bogo else '?'}"
    if bad:
        print(f'FAIL: {label}: {"; ".join(bad)} ({info})')
        return False
    print(f'PASS: {label}: {info}; MD5 x{len(MINT_BINS)}, write, memory protection, XaAES')
    return True


def case_mint(dir_: str, falcon: bool) -> int:
    z = media(dir_, 'freemint-1-19-428c9f2f-tt_falcon_clones.zip')
    etos = rom('etos512us.img')
    if not z or not etos:
        return SKIP
    with tempfile.TemporaryDirectory(prefix='neost-os-') as work:
        tree = mint_tree(z, work)
        image = os.path.join(work, 'disk.img')
        make_image(tree, image, 24)
        if falcon:
            args = ['--machine', 'falcon', '--mem', '14m', '--fpu', '--ide', image, '--frames', '7000']
            label = 'FreeMiNT, Falcon EmuTOS, IDE'
        else:
            args = ['--machine', 'tt', '--mem', '4m', '--tt-ram', '16m', '--scsi', image, '--frames', '4500']
            label = 'FreeMiNT, TT EmuTOS, SCSI'
        headless(work, etos, '--no-disk', *args)
        return 0 if judge_mint(label, image, tree) else 1


# --- HDDRIVER -------------------------------------------------------------------------
def case_hddriver(dir_: str) -> int:
    img = media(dir_, 'hddrdemo130_scsi.img')
    if not img:
        return SKIP
    runs = []
    if rom('tos306uk.img'):
        runs.append(('TT TOS 3.06, SCSI 0', 'tos306uk.img',
                     ['--machine', 'tt', '--mem', '4m', '--tt-ram', '4m', '--scsi'], False))
    if rom('tos404.img'):
        runs.append(('Falcon TOS 4.04, SCSI 0', 'tos404.img', ['--machine', 'falcon', '--mem', '4m', '--scsi'], False))
        runs.append(('Falcon TOS 4.04, IDE master', 'tos404.img', ['--machine', 'falcon', '--mem', '4m', '--ide'], True))
    if not runs:
        return SKIP
    fails = 0
    with tempfile.TemporaryDirectory(prefix='neost-os-') as work:
        for label, tos, args, swap in runs:
            disk = os.path.join(work, 'hd.img')
            data = bytearray(open(img, 'rb').read())
            if swap:                                     # ordre des octets d'un disque IDE
                data[0::2], data[1::2] = data[1::2], data[0::2]
            open(disk, 'wb').write(data)
            out = headless(work, os.path.join(ROMS, tos), '--no-disk', *args, disk, '--frames', '2000',
                           '--key-hold', '5', '--scancode-at', '800', '39',
                           '--probe', 'drvbits=4c2:4', '--probe', 'bootdev=446:2', '--probe-every', '1999')
            m = re.findall(r'drvbits=0x([0-9a-f]+) bootdev=0x([0-9a-f]+)', out)
            drv, boot = (int(m[-1][0], 16), int(m[-1][1], 16)) if m else (0, 0)
            if drv & 4 and boot == 2:
                print(f'PASS: HDDRIVER 13.02 demo, {label}: C: mounted (_drvbits ${drv:08X}), _bootdev = C:')
            else:
                print(f'FAIL: HDDRIVER 13.02 demo, {label}: _drvbits ${drv:08X}, _bootdev {boot}')
                fails += 1
    return 1 if fails else 0


# --- NetBSD ---------------------------------------------------------------------------
US = {**dict(zip('1234567890', range(2, 12))), **dict(zip('qwertyuiop', range(0x10, 0x1A))),
      **dict(zip('asdfghjkl', range(0x1E, 0x27))), **dict(zip('zxcvbnm', range(0x2C, 0x33))),
      ' ': 0x39, '\n': 0x1C, '-': 0x0C, '=': 0x0D, '.': 0x34, '/': 0x35}


def typed(frame: int, text: str) -> list[str]:
    out = []
    for i, ch in enumerate(text):
        out += ['--scancode-at', str(frame + 4 * i), f'{US[ch]:02x}']
    return out


def case_netbsd(dir_: str) -> int:
    paths = [media(dir_, n) for n in ('loadbsd.ttp', 'netbsd-ATARITT.gz', 'sysinst.fs.gz')]
    etos = rom('etos512us.img')
    if not all(paths) or not etos:
        return SKIP
    loadbsd, kernel, sysinst = paths
    with tempfile.TemporaryDirectory(prefix='neost-os-') as work:
        tree = os.path.join(work, 'tree')
        os.makedirs(os.path.join(tree, 'AUTO'))
        shutil.copy(loadbsd, os.path.join(tree, 'LOADBSD.TTP'))
        with gzip.open(kernel) as g, open(os.path.join(tree, 'NETBSD'), 'wb') as f:
            shutil.copyfileobj(g, f)
        with open(os.path.join(tree, 'AUTO', 'NBLAUNCH.PRG'), 'wb') as f:
            f.write(launcher('C:\\LOADBSD.TTP', '-b C:\\NETBSD'))
        disk, floppy = os.path.join(work, 'sd0.img'), os.path.join(work, 'sysinst.st')
        make_image(tree, disk, 12)
        with gzip.open(sysinst) as g, open(floppy, 'wb') as f:
            shutil.copyfileobj(g, f)
        before = open(disk, 'rb').read()
        # Dates des invites relevées le 2026-12-05 (empreinte d'écran toutes les 25 trames,
        # binaire du lot fin) : root device 2650 ; ses trois questions suivantes sont
        # immédiates ; ramdisk lu jusqu'à ~7800 (un secteur sur douze attend un tour,
        # docs/TT_BRINGUP.md), puis l'invite d'init ; clavier ~475 trames après sa réponse,
        # menu sysinst ~245 après, shell aussitôt, dd fini ~250 trames après la commande.
        # Chaque touche part au moins 300 trames après son invite (1 000 après la lecture du
        # ramdisk, la phase la plus sensible à la cadence du 68030) : avant le 2026-12-05, les
        # marges n'étaient que de 135 à 150 trames (menu, shell, root device). Le harnais ne sait
        # pas reconnaître une invite : le texte du TT est dessiné en pixels, et le tampon des
        # messages du noyau n'est pas en ST-RAM ; une invite d'init plus tardive de 1 000 trames
        # ferait échouer le juge (code 1), sans faux PASS. Le lecteur B est débranché : avec deux
        # unités, fddone() de NetBSD 11.1 (atari/dev/fd.c) lit la file d'une unité jamais ouverte.
        keys = ['--keys-at', '3000', 'md2a', '--scancode-at', '3030', '1c', '--scancode-at', '3150', '1c',
                '--scancode-at', '3200', '1c', '--scancode-at', '9000', '1c', '--keys-at', '9875', '3',
                '--scancode-at', '9905', '1c', '--scancode-at', '10450', '2d', '--scancode-at', '10480', '1c']
        keys += typed(10800, 'dd if=/dev/rsd0c of=/dev/rsd0c skip=2000 seek=2 count=8\n')
        headless(work, etos, '--machine', 'tt', '--mem', '4m', '--tt-ram', '16m', '--no-disk',
                 '--drive-b', 'off', '--scsi', disk, '--disk-at', '1500', floppy, '--disk-ro',
                 *keys, '--frames', '11600')
        after = open(disk, 'rb').read()
        if after[2 * 512:10 * 512] == before[2000 * 512:2008 * 512] != before[2 * 512:10 * 512]:
            print('PASS: NetBSD 11.1 ATARITT: kernel, sysinst ramdisk from A:, init, shell; '
                  'dd copied sd0 sectors 2000-2007 to 2-9 through ncrscsi')
            return 0
        print('FAIL: NetBSD 11.1 ATARITT: sd0 sectors 2-9 not copied (kernel, init or shell stopped)')
        return 1


def main() -> int:
    ap = argparse.ArgumentParser(description='Real systems and drivers as judges of the TT030 and Falcon030')
    ap.add_argument('--media', required=True, help='folder with the downloaded media')
    ap.add_argument('--only', choices=('mint-tt', 'mint-falcon', 'hddriver', 'netbsd-tt'), action='append')
    args = ap.parse_args()
    if not os.path.exists(HEADLESS):
        print(f'SKIP: {HEADLESS} not built')
        return SKIP
    cases = {
        'mint-tt': lambda: case_mint(args.media, False),
        'mint-falcon': lambda: case_mint(args.media, True),
        'hddriver': lambda: case_hddriver(args.media),
        'netbsd-tt': lambda: case_netbsd(args.media),
    }
    codes = [fn() for name, fn in cases.items() if not args.only or name in args.only]
    if any(c not in (0, SKIP) for c in codes):
        return 1
    return 0 if any(c == 0 for c in codes) else SKIP


if __name__ == '__main__':
    sys.exit(main())
