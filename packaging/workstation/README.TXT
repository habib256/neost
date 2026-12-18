 _   _            ____  _____
| \ | | ___  ___ / ___||_   _|
|  \| |/ _ \/ _ \\___ \  | |
| |\  |  __/ (_) |___) | | |
|_| \_|\___|\___/|____/  |_|

Welcome to NeoST Workstation
============================

This Atari Falcon has a 68040, 14 MiB of ST-RAM and 64 MiB of fast RAM.
It runs FreeMiNT, the XaAES desktop environment and TeraDesk with fVDI
in 32-bit colour. This disk is yours: NeoST keeps it in your user data
folder and never replaces it.

Terminal
--------
TOSWIN2 starts with the desktop and opens bash, with the usual tools
(ls, cp, mv, ping, ifconfig...). QED is the text editor.

Services
--------
P:        the Shared folder of this Workstation on your computer
          (open Host Files on the desktop). Files you put there appear
          here, and files saved here appear on your computer.
Clipboard XaAES shares text with the clipboard of your computer
          (a local C:\CLIPBRD when this service is off).
Network   eth0 uses the built-in NAT of NeoST (DNS 10.0.2.3).
MIDI      the Falcon MIDI port goes to the MIDI output set in NeoST.

Change these in NeoST under Computer > Workstation. Quit applications
before you close NeoST, then keep a copy of workstation.img.

Sources and credits
-------------------
NeoST emulator (GPLv3 or later)
https://github.com/habib256/neost

EmuTOS 1.4 (GPLv2 or later)
https://github.com/emutos/emutos

FreeMiNT 1.19 and XaAES (GPLv2), with the programs of its snapshot
(bash, GNU coreutils, TOSWIN2, QED and others keep the licences and
notices stored with them on this disk)
https://github.com/freemint/freemint/tree/816d5f70

TeraDesk 4.08 (GPLv2 or later)
https://github.com/freemint/teradesk/tree/8035b6e1

fVDI (GPLv2 or later)
https://github.com/freemint/fvdi/tree/57454496

The ARAnyM driver of fVDI is changed to show the full desktop height.
The source archives and this patch are published next to each NeoST
release as NeoST-<version>-workstation-sources.zip.
