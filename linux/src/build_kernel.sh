#!/bin/sh
# Reconstruit linux/hd/VMLINUX : Linux 7.3 + les deux correctifs d'Hatari + kernel.config.
#
#   linux/src/build_kernel.sh LINUX_SRC_DIR
#
# LINUX_SRC_DIR : linux-7.3 décompressé (https://cdn.kernel.org/pub/linux/kernel/v7.x/
# linux-7.3.tar.xz, SHA-256 87363c24…4953, cf. linux/README.md), sur un volume SENSIBLE À
# LA CASSE (le source Linux contient des fichiers qui ne diffèrent que par la casse).
#
# Linux : gcc-m68k-linux-gnu suffit (CROSS_COMPILE=m68k-linux-gnu-).
# macOS : brew install m68k-elf-gcc m68k-elf-binutils make gnu-sed bison flex ; les outils
# hôtes du noyau demandent alors trois rustines (elf.h, byteswap.h, copy_file_range) que ce
# script fournit dans un dossier temporaire.
set -eu
SRC=${1:?usage: build_kernel.sh LINUX_SRC_DIR}
HERE=$(cd "$(dirname "$0")" && pwd)
OUT="$HERE/../hd/VMLINUX"
cd "$SRC"

for p in "$HERE"/patches/000*.patch; do
    patch -p1 -N -s --dry-run < "$p" >/dev/null 2>&1 && patch -p1 -N -s < "$p"
done
cp "$HERE/kernel.config" .config

if [ "$(uname)" = Darwin ]; then
    CROSS=${CROSS_COMPILE:-m68k-elf-}
    for d in gnu-sed make bison flex; do
        PATH="$(brew --prefix "$d")/libexec/gnubin:$(brew --prefix "$d")/bin:$PATH"
    done
    export PATH
    INC=$(mktemp -d)
    # elf.h complet (musl, MIT) : macOS n'en a pas, scripts/mod en a besoin.
    ELF=$(find "$(brew --prefix)" -path '*musl/include/elf.h' 2>/dev/null | head -1)
    [ -n "$ELF" ] || { echo "elf.h introuvable : installer un elf.h (musl) et relancer" >&2; exit 1; }
    cp "$ELF" "$INC/elf.h"
    cat > "$INC/byteswap.h" <<'EOF'
#define bswap_16(x) __builtin_bswap16(x)
#define bswap_32(x) __builtin_bswap32(x)
#define bswap_64(x) __builtin_bswap64(x)
EOF
    cat > "$INC/darwin_shim.h" <<'EOF'
#include <fcntl.h>
#include <errno.h>
#include <sys/types.h>
#ifndef O_LARGEFILE
#define O_LARGEFILE 0
#endif
static inline ssize_t copy_file_range(int a, void *b, int c, void *d, size_t e, unsigned f)
{ (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; errno = ENOSYS; return -1; }
EOF
    HOST="HOSTCC=clang"
    HOSTFLAGS="-I$INC -D_UUID_T -D__GETHOSTUUID_H -include $INC/darwin_shim.h"
else
    CROSS=${CROSS_COMPILE:-m68k-linux-gnu-}
    HOST="HOSTCC=cc"
    HOSTFLAGS=""
fi

# La bannière du noyau est publiée : ni le nom de l'utilisateur, ni celui de sa machine.
export KBUILD_BUILD_USER=neost KBUILD_BUILD_HOST=neost
make ARCH=m68k CROSS_COMPILE="$CROSS" "$HOST" HOSTCFLAGS="$HOSTFLAGS" olddefconfig
make ARCH=m68k CROSS_COMPILE="$CROSS" "$HOST" HOSTCFLAGS="$HOSTFLAGS" -j"${JOBS:-2}" vmlinux
"${CROSS}strip" -o "$OUT" vmlinux
echo "$OUT"
