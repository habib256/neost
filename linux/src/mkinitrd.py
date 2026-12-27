#!/usr/bin/env python3
# Construit linux/hd/INITRD.CPI : une initramfs « newc » minimale (BusyBox statique + /init).
#
# Écrite en Python pour ne demander ni root ni cpio : les nœuds /dev/console et /dev/tty0
# sont des entrées de l'archive, pas des fichiers de l'hôte.
#
# Le serveur SSH n'est PAS dans l'archive : Dropbear et ses bibliothèques (5,5 Mio avec
# BusyBox) ne tiennent pas en RAM sur un Falcon030 de 14 Mio (« write error », -ENOSPC,
# au dépaquetage). Ils restent sur la partition FAT du disque (linux/hd/SSH), que /init
# monte en lecture seule : le noyau pagine les exécutables depuis le disque.
#
#   python3 linux/src/mkinitrd.py BUSYBOX [SORTIE]
#
# BUSYBOX : /usr/bin/busybox du paquet Debian busybox-static (m68k), cf. linux/README.md.
import stat
import sys
from pathlib import Path

# /init (ASCII : c'est un littéral bytes). Le réseau ne démarre que si NeoST a branché
# une interface Ethernet et le disque (tools/run_linux.py --net), aux adresses fixes du NAT de NeoST
# (docs/EXTENSIONS.md) : invité 10.0.2.15, passerelle 10.0.2.2. dropbear -B accepte root
# sans mot de passe : run_linux.py ne publie le port que sur 127.0.0.1 de l'hôte.
# Le ping vers la passerelle fait connaître l'adresse MAC de l'invité au NAT, qui
# n'accepte pas de connexion entrante avant (extern/nat/BuiltinNatBackend.cpp:683).
INIT = b"""#!/bin/busybox sh
/bin/busybox mkdir -p /proc /sys /dev /tmp /root
/bin/busybox --install -s /bin
mount -t proc proc /proc
mount -t sysfs sysfs /sys
mount -t devtmpfs devtmpfs /dev 2>/dev/null
MODEL=$(sed -n 's/^Model:[[:space:]]*//p' /proc/hardware)
clear
echo
echo "  NeoST - ${MODEL:-Atari} running Linux"
echo
uname -a
echo
grep -E '^(CPU|MMU|FPU|Clocking|BogoMips)' /proc/cpuinfo
echo
free -k
echo
if [ -e /sys/class/net/eth0 ]; then
    ip link set lo up
    ip addr add 10.0.2.15/24 dev eth0
    ip link set eth0 up
    ip route add default via 10.0.2.2
    echo nameserver 10.0.2.3 > /etc/resolv.conf
    ping -c 1 -W 5 10.0.2.2 >/dev/null 2>&1
    mkdir -p /mnt/c /dev/pts /var/run /etc/dropbear /lib
    mount -t devpts devpts /dev/pts
    mount -t vfat -o ro /dev/sda1 /mnt/c 2>/dev/null
    if [ -x /mnt/c/ssh/dropbear ]; then
        ln -s /mnt/c/ssh/ld.so.1 /lib/ld.so.1
        export LD_LIBRARY_PATH=/mnt/c/ssh
        echo "sshd: generating the host key..."
        /mnt/c/ssh/dropbearkey -t ed25519 -f /etc/dropbear/dropbear_ed25519_host_key >/dev/null 2>&1
        /mnt/c/ssh/dropbear -B -r /etc/dropbear/dropbear_ed25519_host_key -p 22 &&
            echo "sshd: dropbear listening on 10.0.2.15:22" > /dev/kmsg
    else
        echo "network up (10.0.2.15), no ssh: /dev/sda1 has no ssh/dropbear"
    fi
    echo
fi
export PS1='atari:\\w# ' HOME=/root
cd /root
exec setsid cttyhack /bin/sh
"""


def entry(ino: int, name: str, mode: int, data: bytes = b"", rdev=(0, 0), nlink: int = 1) -> bytes:
    fields = (ino, mode, 0, 0, nlink, 0, len(data), 0, 0, rdev[0], rdev[1], len(name) + 1, 0)
    b = ("070701" + "".join("%08X" % v for v in fields)).encode() + name.encode() + b"\0"
    b += b"\0" * (-len(b) % 4)
    return b + data + b"\0" * (-len(data) % 4)


def main() -> int:
    if len(sys.argv) < 2:
        print(__doc__ or "usage: mkinitrd.py BUSYBOX [OUT]", file=sys.stderr)
        return 2
    busybox = Path(sys.argv[1]).read_bytes()
    out = Path(sys.argv[2]) if len(sys.argv) > 2 else Path(__file__).resolve().parents[1] / "hd" / "INITRD.CPI"
    items = [(d, stat.S_IFDIR | 0o755, b"", (0, 0), 2)
             for d in ("bin", "dev", "proc", "sys", "tmp", "root", "sbin", "usr", "usr/bin", "usr/sbin", "etc")]
    items += [
        ("dev/console", stat.S_IFCHR | 0o600, b"", (5, 1), 1),
        ("dev/tty0", stat.S_IFCHR | 0o620, b"", (4, 0), 1),
        ("bin/busybox", stat.S_IFREG | 0o755, busybox, (0, 0), 1),
        ("bin/sh", stat.S_IFLNK | 0o777, b"busybox", (0, 0), 1),
        # Comptes pour Dropbear : root sans mot de passe, shell BusyBox.
        ("etc/passwd", stat.S_IFREG | 0o644, b"root::0:0:root:/root:/bin/sh\n", (0, 0), 1),
        ("etc/group", stat.S_IFREG | 0o644, b"root:x:0:\n", (0, 0), 1),
        ("etc/shells", stat.S_IFREG | 0o644, b"/bin/sh\n", (0, 0), 1),
        ("init", stat.S_IFREG | 0o755, INIT, (0, 0), 1),
    ]
    blob = b"".join(entry(i + 1, n, m, d, r, l) for i, (n, m, d, r, l) in enumerate(items))
    blob += entry(len(items) + 1, "TRAILER!!!", 0)
    blob += b"\0" * (-len(blob) % 512)
    out.write_bytes(blob)
    print(f"{out}: {len(blob)} bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
