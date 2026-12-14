#!/usr/bin/env python3
"""Exécute le TOS de Hatari et les pilotes natifs du paquet FreeMiNT local."""
from pathlib import Path
import argparse
import hashlib
import shutil
import subprocess
import tempfile
import zipfile

import run_os_judges as osbench

ROOT = Path(__file__).resolve().parents[1]
HEADLESS = ROOT / 'build/neost-headless'


def run(work, *args):
    process = subprocess.run([HEADLESS, *args], cwd=work, stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT, timeout=300)
    log = process.stdout.decode('latin1')
    if process.returncode or 'CPU halted' in log:
        raise RuntimeError(log[-2000:])
    return log


def check_nf(work):
    shutil.copyfile(ROOT / 'extern/hatari/tests/natfeats/nf_ahcc.tos', work / 'NFTEST.TOS')
    args = [ROOT / 'roms/etos256uk.img', '--machine', 'ste', '--no-disk',
            '--gemdos', work, '--gemdos-ro', '--auto', 'NFTEST.TOS', '--frames', '450']
    log = run(work, *args, '--natfeats')
    for line in ['Emulator name:\nNeoST ', 'Invoking debugger...', 'Restoring fastforward',
                 '[natfeats] exit(0)']:
        if line not in log:
            raise RuntimeError(log[-1600:])
    if '[natfeats]' in run(work, *args):
        raise RuntimeError('NatFeats enabled without permission')
    print('PASS Hatari NFTEST.TOS on EmuTOS, opt-in and opt-out', flush=True)


def check_fvdi(work, archive):
    # Le pilote reste dans l'archive de l'utilisateur, la copie est jetable.
    digest = hashlib.sha256(archive.read_bytes()).hexdigest()
    if digest != '673620b17940ebd6d0d569d83ba17cfd06f86cea59a9db16eed6de0583bb5058':
        raise ValueError(f'Unexpected fVDI 020 snapshot: {digest}')
    c = work / 'fvdi'
    with zipfile.ZipFile(archive) as z:
        for name in ('auto/fvdi.prg', 'gemsys/aranym.sys', 'fvdiara.sys'):
            dest = c / ('fvdi.sys' if name == 'fvdiara.sys' else name)
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(z.read('fvdi/' + name))
    shot = work / 'fvdi.ppm'
    log = run(work, ROOT / 'roms/etos512uk.img', '--machine', 'tt', '--tt-ram', '4m',
              '--mem', '4m', '--gemdos', c, '--no-disk', '--fvdi', '--frames', '1100',
              '--screenshot', shot)
    with shot.open('rb') as ppm:
        header = [ppm.readline().strip() for _ in range(3)]
        data = ppm.read()
    if ('VDI video mode = 1024x768 32-bit' not in log or
            header != [b'P6', b'1024 768', b'255'] or len(data) != 1024 * 768 * 3 or
            len({data[i:i+3] for i in range(0, len(data), 3)}) < 3):
        raise RuntimeError(log[-1200:])
    print('PASS GEM, fVDI 1024x768x32', flush=True)


def check_mint(work):
    archive = ROOT / 'build/os-media/freemint-1-19-816d5f70-tt_falcon_clones.zip'
    tree = Path(osbench.mint_tree(archive, work, '1-19-816', True))
    system = tree / 'mint/1-19-816'
    shutil.copyfile(system / 'aranym/nfeth.xif', system / 'nfeth.xif')
    # Le noyau 040 standard est compilé sans WITH_NATIVE_FEATURES.
    # Installer le noyau 040 NatFeats intact sous le nom choisi par mintloader.
    with zipfile.ZipFile(archive) as z:
        (system / 'mint040.prg').write_bytes(z.read('mint/1-19-816/mintara.prg'))
    shutil.copyfile(system / 'aranym/aranym.xfs', system / 'aranym.xfs')
    shared = work / 'share'
    shared.mkdir()
    (shared / 'long filename.txt').write_text('NeoST HostFS guest read OK\n')
    (tree / 'test.sh').write_text('''exec > /c/result.txt 2>&1
echo BEGIN
echo CLIP_READ
cat /host/clipbrd/scrap.txt
echo CLIP_WRITE
echo NEW > /host/clipbrd/scrap.txt
echo CLIP_REDIRECT
cat /host/clipbrd/scrap.txt
echo CLIP_COPY
echo NFCLIP_OUT > /c/newclip.txt
cp /c/newclip.txt /host/clipbrd/scrap.txt
echo CLIP_REREAD
cat /host/clipbrd/scrap.txt
echo CLIP_DONE
ls -l /p
cat "/p/long filename.txt"
mkdir /p/testdir
echo GUEST_WRITE_OK > "/p/testdir/guest write.txt"
cat "/p/testdir/guest write.txt"
ifconfig eth0 addr 10.0.2.15 netmask 255.255.255.0 up && echo IFUP
route add default eth0 gw 10.0.2.2 && echo ROUTE
ifconfig eth0
ping -c 3 10.0.2.2 && echo PONG
ifconfig eth0
echo END
''')
    image = work / 'disk.img'
    osbench.make_image(str(tree), str(image), 24)
    log = run(work, ROOT / 'roms/etos512us.img', '--no-disk', '--machine', 'falcon',
              '--falcon-cpu', '68040', '--falcon-cpu-mhz', '32', '--mem', '14m',
              '--tt-ram', '64m', '--ide', image, '--hostfs', shared, '--hostfs-write', '--nf-ethernet',
              '--nf-clipboard-text', 'NFCLIP_IN\n',
              '--frames', '4400', '--screenshot', work / 'desktop.ppm')
    (work / 'boot.log').write_text(log)
    result = (osbench.mget(str(image), 'result.txt') or b'').decode('latin1')
    print(result, flush=True)
    expected = ['CLIP_READ\nNFCLIP_IN\nCLIP_WRITE', 'CLIP_REDIRECT\nNEW\nCLIP_COPY',
                'CLIP_REREAD\nNFCLIP_OUT\nCLIP_DONE',
                'NeoST HostFS guest read OK', 'GUEST_WRITE_OK', 'IFUP', 'ROUTE',
                '3 packets transmitted, 3 packets received', 'PONG', 'END']
    if not all(s in result.replace('\r', '') for s in expected):
        raise RuntimeError(log[-1400:])
    if (shared / 'testdir' / 'guest write.txt').read_bytes().replace(b'\r', b'') != b'GUEST_WRITE_OK\n':
        raise RuntimeError('Unexpected HostFS file contents')
    print('PASS FreeMiNT CLIPBRD, HostFS and NFETH')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--fvdi', type=Path, help='fvdi-latest-020.zip (57454496ec)')
    parser.add_argument('--mint', action='store_true')
    parser.add_argument('--keep', type=Path)
    opts = parser.parse_args()
    with tempfile.TemporaryDirectory() as temp:
        path = Path(temp)
        if opts.keep:
            path = opts.keep.resolve()
            path.mkdir()
        check_nf(path)
        if opts.fvdi:
            check_fvdi(path, opts.fvdi)
        if opts.mint:
            check_mint(path)
