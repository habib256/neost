#!/usr/bin/env bash
# =============================================================================
#  write_info_plist.sh — Info.plist de NeoST.app (package_macos.sh, et un paquet
#  d'essai monté à la main pour vérifier l'association des fichiers).
#
#  Usage : write_info_plist.sh <NeoST.app> <version>
#
#  CFBundleDocumentTypes : les extensions de « Open a file... » (gui/AppLoop.cpp,
#  handleOpenFile), en rang « Alternate » : NeoST apparaît dans « Ouvrir avec » et le
#  dialogue « Choisir une application » sans prendre l'association d'une autre
#  application. Le fichier ouvert arrive par application:openURLs: (gui/OpenDocuments.hpp).
# =============================================================================
set -euo pipefail
APP="$1"
VERSION="$2"
# CFBundleVersion n'accepte qu'une suite de nombres séparés par des points : hors tag,
# VERSION vaut « dev-a1b2c3d » et produirait un plist non conforme.
PLIST_VER=$(printf '%s' "$VERSION" | grep -oE '^[0-9]+(\.[0-9]+)*' || true)
[ -n "$PLIST_VER" ] || PLIST_VER="0.0.0"

doc_type() {   # nom, rôle, extensions…
    local name="$1" role="$2"; shift 2
    printf '        <dict>\n            <key>CFBundleTypeName</key>      <string>%s</string>\n' "$name"
    printf '            <key>CFBundleTypeRole</key>      <string>%s</string>\n' "$role"
    printf '            <key>LSHandlerRank</key>         <string>Alternate</string>\n'
    printf '            <key>CFBundleTypeExtensions</key>\n            <array>'
    for ext in "$@"; do printf '<string>%s</string>' "$ext"; done
    printf '</array>\n        </dict>\n'
}

{
cat <<HEAD
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
    <key>CFBundleName</key>            <string>NeoST</string>
    <key>CFBundleDisplayName</key>     <string>NeoST</string>
    <key>CFBundleIdentifier</key>      <string>net.gistlabs.neost</string>
    <key>CFBundleVersion</key>         <string>${PLIST_VER}</string>
    <key>CFBundleShortVersionString</key> <string>${VERSION}</string>
    <key>CFBundleExecutable</key>      <string>neost</string>
    <key>CFBundleIconFile</key>        <string>neost</string>
    <key>CFBundlePackageType</key>     <string>APPL</string>
    <key>NSHighResolutionCapable</key> <true/>
    <key>CFBundleDocumentTypes</key>
    <array>
HEAD
# NeoST écrit dans les images de disquette et de disque dur montées : Editor.
doc_type "Atari floppy disk image" Editor st msa stx stt dim ipf ctr scp
doc_type "Atari hard disk image"   Editor hd acsi vhd raw scsi
doc_type "Archive of Atari disks"  Viewer zip 7z gz
doc_type "Atari ROM or cartridge image" Viewer stc img rom bin
cat <<TAIL
    </array>
</dict></plist>
TAIL
} > "$APP/Contents/Info.plist"
plutil -lint "$APP/Contents/Info.plist" >/dev/null
