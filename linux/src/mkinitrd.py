#!/usr/bin/env python3
# Construit linux/hd/INITRD.CPI : une initramfs « newc » minimale (BusyBox statique + /init).
#
# Écrite en Python pour ne demander ni root ni cpio : les nœuds /dev/console et /dev/tty0
# sont des entrées de l'archive, pas des fichiers de l'hôte.
#
#   python3 linux/src/mkinitrd.py BUSYBOX [SORTIE]
#
# BUSYBOX : /usr/bin/busybox du paquet Debian busybox-static (m68k), cf. linux/README.md.
import stat
import sys
from pathlib import Path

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
             for d in ("bin", "dev", "proc", "sys", "tmp", "root", "sbin", "usr", "usr/bin", "usr/sbin")]
    items += [
        ("dev/console", stat.S_IFCHR | 0o600, b"", (5, 1), 1),
        ("dev/tty0", stat.S_IFCHR | 0o620, b"", (4, 0), 1),
        ("bin/busybox", stat.S_IFREG | 0o755, busybox, (0, 0), 1),
        ("bin/sh", stat.S_IFLNK | 0o777, b"busybox", (0, 0), 1),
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
