#!/usr/bin/env python3
# =============================================================================
#  run_os_judges.py — systèmes et pilotes réels comme juges du TT030 et des Falcon 030/040.
#
#  Hors paliers : les médias se téléchargent (logiciel libre ou gratuit), ne se
#  versionnent pas, et sont épinglés par leur SHA-256 (docs/TEST_SOFTWARE.md,
#  « TT et Falcon — systèmes et pilotes réels »). Un média absent rend le code 77.
#
#    --media DIR  dossier qui contient, au choix :
#      freemint-1-19-428c9f2f-tt_falcon_clones.zip   (FreeMiNT, GPL)
#      freemint-1-19-816d5f70-tt_falcon_clones.zip   (FreeMiNT, Falcon 040)
#      ENEC3.MIF                                     (pilote EtherNEC, T. Redelberger, GPL-2)
#      hddrdemo130_scsi.img                          (HDDRIVER 13.02 démo, hddriver.net)
#      loadbsd.ttp, netbsd-ATARITT.gz, sysinst.fs.gz (NetBSD 11.1/atari, BSD)
#
#  Cas :
#    mint-tt       FreeMiNT sous EmuTOS 512k, TT 4 + 16 Mio, SCSI 0
#    mint-falcon   FreeMiNT sous EmuTOS 512k, Falcon 14 Mio + 68882, IDE maître
#    mint-falcon040  FreeMiNT mint040, Falcon 040, IDE maître, TeraDesk
#    mint-netusbee   FreeMiNT mint040, Falcon 040, NetUSBee : ping et TCP, disque et clavier USB
#    hddriver      HDDRIVER démo : TT TOS 3.06 SCSI, Falcon TOS 4.04 SCSI et IDE
#    netbsd-tt     NetBSD 11.1 : noyau, ramdisk de sysinst depuis A:, shell, dd sur sd0
#
#  Juge FreeMiNT : `exec u:/bin/bash u:/c/test.sh` avant GEM= dans mint.cnf ; le script
#  écrit /c/result.txt, relu par mtools après le run : empreintes MD5 de binaires lus par
#  XHDI, écriture de 700 000 octets relue, et, sur les profils 030, deux PRG forgés : MPOK lit un bloc Mxalloc,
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
import socket
import struct
import subprocess
import sys
import tempfile
import threading
import zipfile

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HEADLESS = os.path.join(HERE, 'build', 'neost-headless')
ROMS = os.path.join(HERE, 'roms')
MAKE_HD = os.path.join(HERE, 'tools', 'make_hd_image.py')

PINS = {
    'freemint-1-19-428c9f2f-tt_falcon_clones.zip':
        '9858002a1d3b4e5ae4e75a184908f6b59a589f2d89e2961ce3d2bea880fe93de',
    'freemint-1-19-816d5f70-tt_falcon_clones.zip':
        'd3fbff3c42b936ad56312d85cd79c8ccec98ea8f4855d94b94e39805b38c601e',
    'ENEC3.MIF': 'a1387636211ea096b4a478fc26343771c4965447698be7d56c9b9f6e296e9d37',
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


def headless(cwd: str, *args: str) -> subprocess.CompletedProcess:
    return subprocess.run([HEADLESS, *args], cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)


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
{mpbad}
md5sum {bins}
dd if={src} of=/c/wr.bin bs=1000 count=700
md5sum /c/wr.bin
echo END
"""
MINT_DESKTOP_WATCH = """(
    until (( SECONDS >= 90 )); do
        for proc in /proc/desktop.[0-9]*; do
            if test -e "$proc"; then
                echo "$proc" > /c/desktop.txt
                exit
            fi
        done
    done
) </dev/null >/dev/null 2>&1 &
"""
MINT_BINS = ('bash', 'cat', 'cp', 'dd', 'e2fsck', 'sysctl')


def mint_tree(zip_path: str, work: str, version: str, falcon040: bool) -> str:
    tree = os.path.join(work, 'tree')
    with zipfile.ZipFile(zip_path) as z:
        z.extractall(tree)
    shutil.rmtree(os.path.join(tree, 'guides'), ignore_errors=True)
    sysdir = os.path.join(tree, 'mint', version)
    if falcon040:
        # Laisser le chargeur AUTO choisir son noyau, en excluant tout repli sur le 030.
        for name in os.listdir(sysdir):
            if name.startswith('mint') and name.endswith('.prg') and name != 'mint040.prg':
                os.remove(os.path.join(sysdir, name))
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
    guest_bin = f'/c/mint/{version}/sys-root/bin'
    bins = ' '.join(f'{guest_bin}/{b}' for b in MINT_BINS)
    with open(os.path.join(tree, 'test.sh'), 'w', newline='\n') as f:
        mpbad = '' if falcon040 else '/c/mpbad.tos ; echo "mpbad rc=$?"'
        f.write(MINT_SCRIPT.format(bins=bins, src=f'{guest_bin}/bash', mpbad=mpbad))
        if falcon040:
            # Observer le processus dans procfs après le retour du script à MiNT.
            f.write(MINT_DESKTOP_WATCH)
    with open(os.path.join(tree, 'MPOK.TOS'), 'wb') as f:
        f.write(mp_probe(False))
    if not falcon040:
        with open(os.path.join(tree, 'MPBAD.TOS'), 'wb') as f:
            f.write(mp_probe(True))
    return tree


def judge_mint(label: str, image: str, tree: str, version: str, falcon040: bool) -> bool:
    res = mget(image, 'result.txt')
    if res is None:
        print(f'FAIL: {label}: no result.txt (FreeMiNT did not run the script)')
        return False
    text = res.decode('latin-1')
    binroot = os.path.join(tree, 'mint', version, 'sys-root', 'bin')
    want = {b: hashlib.md5(open(os.path.join(binroot, b), 'rb').read()).hexdigest() for b in MINT_BINS}
    got = dict((m.group(2), m.group(1)) for m in
               re.finditer(rf'^([0-9a-f]{{32}})  /c/mint/{version}/sys-root/bin/(\S+)$', text, re.M))
    src = open(os.path.join(binroot, 'bash'), 'rb').read()[:700000]
    wr = re.search(r'^([0-9a-f]{32})  /c/wr\.bin$', text, re.M)
    checks = {
        'MD5 of the binaries read through XHDI': got == want,
        'file written then read back': bool(wr) and wr.group(1) == hashlib.md5(src).hexdigest(),
        'host copy of the written file': mget(image, 'wr.bin') == src,
        'own memory readable (MPOK rc=0)': 'mpok rc=0' in text,
        'script complete': '\nEND' in text,
    }
    xa = mget(image, f'mint/{version}/xaaes/xa_boot.log')
    if falcon040:
        checks['FreeMiNT identifies the Falcon 040'] = 'hw.model = Atari Falcon (68040 CPU/FPU)' in text
        checks['XaAES selects TeraDesk'] = br"Launch shell 'u:\opt\GEM\teradesk\desktop.prg'" in (xa or b'')
        observed = mget(image, 'desktop.txt') or b''
        checks['TeraDesk process observed'] = bool(re.fullmatch(rb'/proc/desktop\.[0-9]+', observed.strip(), re.I))
    else:
        checks['XaAES launches its shell'] = bool(xa) and b'Launch shell' in xa
        checks['freed block faults (MPBAD rc=138, SIGBUS)'] = 'mpbad rc=138' in text
    bad = [k for k, ok in checks.items() if not ok]
    model = re.search(r'hw\.model = (.*)', text)
    bogo = re.search(r'BogoMIPS:\s*(\S+)', text)
    info = f"{model.group(1) if model else '?'}, BogoMIPS {bogo.group(1) if bogo else '?'}"
    if bad:
        print(f'FAIL: {label}: {"; ".join(bad)} ({info})')
        return False
    detail = 'XaAES, TeraDesk' if falcon040 else 'memory protection, XaAES'
    print(f'PASS: {label}: {info}; MD5 x{len(MINT_BINS)}, write, {detail}')
    return True


def case_mint(dir_: str, machine: str) -> int:
    falcon040 = machine == 'falcon040'
    revision = '816d5f70' if falcon040 else '428c9f2f'
    version = f'1-19-{revision[:3]}'
    z = media(dir_, f'freemint-1-19-{revision}-tt_falcon_clones.zip')
    etos = rom('etos512us.img')
    if not z or not etos:
        return SKIP
    with tempfile.TemporaryDirectory(prefix='neost-os-') as work:
        tree = mint_tree(z, work, version, falcon040)
        image = os.path.join(work, 'disk.img')
        make_image(tree, image, 24)
        if falcon040:
            args = ['--machine', 'falcon', '--falcon-cpu', '68040', '--falcon-cpu-mhz', '32',
                    '--mem', '14m', '--tt-ram', '64m', '--ide', image, '--frames', '7000']
            label = 'FreeMiNT mint040, Falcon 040 EmuTOS, IDE'
        elif machine == 'falcon':
            args = ['--machine', 'falcon', '--mem', '14m', '--fpu', '--ide', image, '--frames', '7000']
            label = 'FreeMiNT, Falcon EmuTOS, IDE'
        else:
            args = ['--machine', 'tt', '--mem', '4m', '--tt-ram', '16m', '--scsi', image, '--frames', '4500']
            label = 'FreeMiNT, TT EmuTOS, SCSI'
        result = headless(work, etos, '--no-disk', *args)
        if result.returncode or 'CPU halted' in result.stdout:
            print(f'FAIL: {label}: headless returned {result.returncode}\n{result.stdout[-1000:]}')
            return 1
        return 0 if judge_mint(label, image, tree, version, falcon040) else 1


# --- FreeMiNT et NetUSBee -------------------------------------------------------------
# Le port de l'hôte est celui d'un serveur TCP ouvert par le banc ; le NAT joint la boucle
# locale de l'hôte par 10.0.2.2 (--nat-allow-loopback). Aucun accès à Internet.
NETUSBEE_SCRIPT = """exec > /c/result.txt 2>&1
echo BEGIN
ifconfig en0 addr 10.0.2.15 netmask 255.255.255.0 up ; echo "ifconfig rc=$?"
route add default en0 gw 10.0.2.2 ; echo "route rc=$?"
ifconfig en0
ping -c 3 10.0.2.2 ; echo "ping rc=$?"
exec 3<>/dev/tcp/10.0.2.2/{port} && cat /c/netdata.bin >&3 && dd bs=1 count=32 <&3 ; echo " tcp rc=$?"
exec 3>&-
cp /c/netdata.bin /{drive}/usbmint.bin ; echo "usb write rc=$?"
md5sum /{drive}/usbmint.bin
echo WAITKEY
read -n 1 -t 60 key < /dev/console ; echo "key=$key"
echo END
"""
NETUSBEE_DATA = 40000
USB_MODULES = ('usb.km', 'loader.prg', 'netusbee.ucd', 'storage.udd', 'keyboard.udd')


class TcpPeer(threading.Thread):
    """Reçoit NETUSBEE_DATA octets puis répond leur MD5 (32 caractères)."""

    def __init__(self):
        super().__init__(daemon=True)
        self.server = socket.create_server(('127.0.0.1', 0))
        self.port = self.server.getsockname()[1]
        self.received = b''

    def run(self):
        try:
            link, _ = self.server.accept()
            with link:
                link.settimeout(300)
                while len(self.received) < NETUSBEE_DATA:
                    chunk = link.recv(4096)
                    if not chunk:
                        return
                    self.received += chunk
                link.sendall(hashlib.md5(self.received).hexdigest().encode())
        except OSError:
            pass


def case_mint_netusbee(dir_: str, keep: str | None = None) -> int:
    import make_usatan_hd
    label = 'FreeMiNT mint040, Falcon 040, NetUSBee'
    z = media(dir_, 'freemint-1-19-816d5f70-tt_falcon_clones.zip')
    xif = media(dir_, 'ENEC3.MIF')
    etos = rom('etos512us.img')
    if not z or not xif or not etos:
        return SKIP
    data = bytes((i * 31 + (i >> 8) * 7) & 0xFF for i in range(NETUSBEE_DATA))
    with tempfile.TemporaryDirectory(prefix='neost-os-') as work:
        tree = mint_tree(z, work, '1-19-816', True)
        sysdir = os.path.join(tree, 'mint', '1-19-816')
        shutil.copy(xif, os.path.join(sysdir, 'enec3.xif'))
        usb = os.path.join(sysdir, 'usb')
        for name in os.listdir(usb):
            if name not in USB_MODULES:
                os.remove(os.path.join(usb, name))
        cnf = os.path.join(sysdir, 'mint.cnf')
        text = open(cnf, 'rb').read()
        assert text.count(b'#exec ${SYSDIR}usb/loader.prg') == 1
        text = text.replace(b'#exec ${SYSDIR}usb/loader.prg', b'')
        text = text.replace(b'exec u:/bin/bash u:/c/test.sh',
                            b'exec ${SYSDIR}usb/loader.prg\r\nexec u:/bin/bash u:/c/test.sh', 1)
        open(cnf, 'wb').write(text)
        peer = TcpPeer()
        with open(os.path.join(tree, 'test.sh'), 'w', newline='\n') as f:
            f.write(NETUSBEE_SCRIPT.format(port=peer.port, drive='d'))
        with open(os.path.join(tree, 'netdata.bin'), 'wb') as f:
            f.write(data)
        image, stick = os.path.join(work, 'disk.img'), os.path.join(work, 'usb.img')
        make_image(tree, image, 24)
        open(stick, 'wb').write(make_usatan_hd.build())
        peer.start()
        keys = [a for f in range(1500, 7000, 150) for a in ('--keys-at', str(f), 'n')]
        extra = ['--shot-every', '1000', os.path.join(keep, 'mint-')] if keep else []
        result = headless(work, etos, '--no-disk', '--machine', 'falcon', '--falcon-cpu', '68040',
                          '--falcon-cpu-mhz', '32', '--mem', '14m', '--tt-ram', '64m', '--ide', image,
                          '--netusbee', '--nat', '--nat-allow-loopback', '--usb1', 'keyboard',
                          '--usb2', 'disk:' + stick, *keys, '--frames', '7000', *extra)
        if keep:
            open(os.path.join(keep, 'headless.log'), 'w').write(result.stdout)
        if result.returncode or 'CPU halted' in result.stdout:
            print(f'FAIL: {label}: headless returned {result.returncode}\n{result.stdout[-1000:]}')
            return 1
        out = (mget(image, 'result.txt') or b'').decode('latin-1')
        if keep:
            open(os.path.join(keep, 'result.txt'), 'w').write(out)
            shutil.copy(stick, keep)
        want = hashlib.md5(data).hexdigest()
        checks = {
            'ENEC3.XIF interface up': 'ifconfig rc=0' in out and 'route rc=0' in out,
            'ping through the NAT gateway': 'ping rc=0' in out,
            'TCP upload received by the host': peer.received == data,
            'TCP answer received by MiNT': f'{want}' in out.split('usb write')[0] and 'tcp rc=0' in out,
            'USB disk written and read back': f'{want}  /d/usbmint.bin' in out,
            'host copy of the USB file': usb_file(stick, 'USBMINT.BIN') == data,
            'USB keyboard key': 'key=n' in out,
            'script complete': '\nEND' in out,
        }
        bad = [k for k, ok in checks.items() if not ok]
        if bad:
            print(f'FAIL: {label}: {"; ".join(bad)}\n{out}')
            return 1
        print(f'PASS: {label}: ENEC3.XIF ping x3, {len(data)} bytes over TCP; USB disk and keyboard')
        return 0


def usb_file(image: str, name: str) -> bytes | None:
    """Fichier de la racine de la clé USB (partition GEM FAT16 de make_usatan_hd)."""
    import make_usatan_hd
    r = subprocess.run(['mcopy', '-i', f'{image}@@{make_usatan_hd.PART_START * 512}', '::' + name, '-'],
                       capture_output=True, env=MTOOLS_ENV)
    return r.stdout if r.returncode == 0 else None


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
            m = re.findall(r'drvbits=0x([0-9a-f]+) bootdev=0x([0-9a-f]+)', out.stdout)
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
        # Relevé de nouveau le 2026-12-30, une capture toutes les 400 trames : le ramdisk finit entre
        # 10000 et 10400, soit 2 400 trames plus tard. Toutes les touches qui suivent en sont décalées.
        # Chaque touche part au moins 300 trames après son invite (1 000 après la lecture du
        # ramdisk, la phase la plus sensible à la cadence du 68030) : avant le 2026-12-05, les
        # marges n'étaient que de 135 à 150 trames (menu, shell, root device). Le harnais ne sait
        # pas reconnaître une invite : le texte du TT est dessiné en pixels, et le tampon des
        # messages du noyau n'est pas en ST-RAM ; une invite d'init plus tardive de 1 000 trames
        # ferait échouer le juge (code 1), sans faux PASS. Le lecteur B est débranché : avec deux
        # unités, fddone() de NetBSD 11.1 (atari/dev/fd.c) lit la file d'une unité jamais ouverte.
        keys = ['--keys-at', '3000', 'md2a', '--scancode-at', '3030', '1c', '--scancode-at', '3150', '1c',
                '--scancode-at', '3200', '1c', '--scancode-at', '11400', '1c', '--keys-at', '12275', '3',
                '--scancode-at', '12305', '1c', '--scancode-at', '12850', '2d', '--scancode-at', '12880', '1c']
        keys += typed(13200, 'dd if=/dev/rsd0c of=/dev/rsd0c skip=2000 seek=2 count=8\n')
        headless(work, etos, '--machine', 'tt', '--mem', '4m', '--tt-ram', '16m', '--no-disk',
                 '--drive-b', 'off', '--scsi', disk, '--disk-at', '1500', floppy, '--disk-ro',
                 *keys, '--frames', '14000')
        after = open(disk, 'rb').read()
        if after[2 * 512:10 * 512] == before[2000 * 512:2008 * 512] != before[2 * 512:10 * 512]:
            print('PASS: NetBSD 11.1 ATARITT: kernel, sysinst ramdisk from A:, init, shell; '
                  'dd copied sd0 sectors 2000-2007 to 2-9 through ncrscsi')
            return 0
        print('FAIL: NetBSD 11.1 ATARITT: sd0 sectors 2-9 not copied (kernel, init or shell stopped)')
        return 1


def main() -> int:
    ap = argparse.ArgumentParser(description='Real systems and drivers as judges of the TT030 and Falcon 030/040')
    ap.add_argument('--media', required=True, help='folder with the downloaded media')
    ap.add_argument('--only', choices=('mint-tt', 'mint-falcon', 'mint-falcon040', 'mint-netusbee', 'hddriver', 'netbsd-tt'), action='append')
    ap.add_argument('--keep', help='existing folder for the mint-netusbee log, captures and USB image')
    args = ap.parse_args()
    if not os.path.exists(HEADLESS):
        print(f'SKIP: {HEADLESS} not built')
        return SKIP
    cases = {
        'mint-tt': lambda: case_mint(args.media, 'tt'),
        'mint-falcon': lambda: case_mint(args.media, 'falcon'),
        'mint-falcon040': lambda: case_mint(args.media, 'falcon040'),
        'mint-netusbee': lambda: case_mint_netusbee(args.media, args.keep),
        'hddriver': lambda: case_hddriver(args.media),
        'netbsd-tt': lambda: case_netbsd(args.media),
    }
    codes = [fn() for name, fn in cases.items() if not args.only or name in args.only]
    if any(c not in (0, SKIP) for c in codes):
        return 1
    return 0 if any(c == 0 for c in codes) else SKIP


if __name__ == '__main__':
    sys.exit(main())
