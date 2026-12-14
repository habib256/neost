 _   _            ____  _____
| \ | | ___  ___ / ___||_   _|
|  \| |/ _ \/ _ \\___ \  | |
| |\  |  __/ (_) |___) | | |
|_| \_|\___|\___/|____/  |_|

Welcome to NeoST Workstation
============================

NeoST emulates the Atari ST, Mega ST, STE, Mega STE, TT030 and Falcon030.
Ocean boots an Atari Falcon with a 68040, 14 MiB of ST-RAM and 64 MiB of
fast RAM. You are using the TeraDesk desktop in 1440 x 900, 32-bit colour.

Try the desktop
---------------
1. Open System on the desktop to see drive C: and this README.
2. Browse your files in TeraDesk. Use File > Show to read text files.
3. Use the model menu in the browser to switch machines.

The browser starts from a fresh copy of the Ocean disk. Changes are lost
when you reload or close the page. The native NeoST Workstation has
separate options for persistent disks, host folders, clipboard and Ethernet.

Sources and credits
-------------------
NeoST emulator and Workstation installer (GPLv3 or later)
https://github.com/habib256/neost

Moira CPU core (MIT)
https://github.com/dirkwhoffmann/Moira

EmuTOS 1.4, the firmware that boots the Falcon
https://emutos.sourceforge.io/
https://github.com/emutos/emutos

FreeMiNT 1.19, the operating system
https://github.com/freemint/freemint/tree/816d5f70

XaAES, the graphical environment included in FreeMiNT
https://github.com/freemint/freemint/tree/816d5f70/xaaes

TeraDesk 4.08, the GEM desktop
https://github.com/freemint/teradesk/tree/8035b6e1

fVDI, the graphics driver used for the high-resolution desktop
https://github.com/freemint/fvdi/tree/57454496

The Web bundle includes the guest source archives and the fVDI full-height
patch in ocean-sources/. See licenses/THIRD-PARTY.txt for the other NeoST
libraries and their licences.

NeoST (c) 2026 Arnaud Verhille
https://habib256.github.io/neost/
