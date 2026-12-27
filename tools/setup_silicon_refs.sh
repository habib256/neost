#!/usr/bin/env bash
# =============================================================================
#  setup_silicon_refs.sh — Rapatrie RTL et documents primaires, À LEUR ÉPINGLE.
#
#  POURQUOI. Le TODO citait fx68k et MiSTery par numéro de ligne sans révision ni
#  copie locale : une citation qu'on ne pouvait ni vérifier ni dater. Ils forment
#  l'échelon `rtl` (docs/REFERENCE_LADDER.md), que rien ne rapatriait.
#
#  extern/fx68k et extern/mistery sont gitignorés, lus et JAMAIS liés au binaire
#  (GPL-3). Rien n'y est compilé ici. MAME (grade D, comme Hatari) n'entre dans
#  extern/mame que par les fichiers que le code cite, pour qu'une citation
#  `fichier:ligne @ révision` se rouvre. Idempotent ; une épingle ne bouge que par
#  décision humaine, car elle déplace toutes les citations de ligne.
#
#  (c) 2026 VERHILLE Arnaud — projet NeoST. Outil de test (domaine public).
# =============================================================================
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

FX68K_PIN=0602ee4627b10f301298f2673d826cdd6baa9327     # ijor/fx68k, 2021-02-16
MISTERY_PIN=a00deb5b4e964124987d80ae854163b3edbd7555   # gyurco/MiSTery, 2025-03-21
MAME_PIN=ce391499d37dc21a4cf8fba85e4b774698ff2945      # mamedev/mame, 2026-11-10

fetch() {  # <url> <dossier> <sha>
  [[ -d "$2/.git" ]] || git clone -q "$1" "$2"
  git -C "$2" cat-file -e "$3^{commit}" 2>/dev/null || git -C "$2" fetch -q origin
  git -C "$2" checkout -q --detach "$3"
}

fetch https://github.com/ijor/fx68k.git "$ROOT/extern/fx68k" "$FX68K_PIN"
fetch https://github.com/gyurco/MiSTery.git "$ROOT/extern/mistery" "$MISTERY_PIN"
# TG68K.C reste hors champ : autre cœur, sans rapport avec le 68000 de référence.
git -C "$ROOT/extern/mistery" submodule update -q --init gstmcu fdc1772 ikbd fx68k

# RTL seul (job CI des bancs) : les documents ne servent qu'à relire, et leurs sites tombent parfois.
if [[ "${1:-}" == "--rtl-only" ]]; then
  exit 0
fi

# MAME : dépôt de plusieurs Go, donc clone superficiel, sans blobs, réduit aux fichiers
# cités dans src/ (MFP, SCC, FDC, RTC, YM, IPF, RS-232, MMU et carte de l'Atari ST, FPU, MT-32).
fetch_sparse() {  # <url> <dossier> <sha> <chemins…>
  local url=$1 dir=$2 sha=$3; shift 3
  [[ -d "$dir/.git" ]] || { git init -q "$dir"; git -C "$dir" remote add origin "$url"; }
  git -C "$dir" sparse-checkout set --no-cone "$@"
  git -C "$dir" cat-file -e "$sha^{commit}" 2>/dev/null \
    || git -C "$dir" fetch -q --depth 1 --filter=blob:none origin "$sha"
  git -C "$dir" checkout -q --detach "$sha"
}
fetch_sparse https://github.com/mamedev/mame.git "$ROOT/extern/mame" "$MAME_PIN" \
  /src/devices/machine/mc68901.cpp /src/devices/machine/mc68901.h \
  /src/devices/machine/z80scc.cpp /src/devices/machine/z80scc.h \
  /src/devices/machine/wd_fdc.cpp /src/devices/machine/wd_fdc.h \
  /src/devices/machine/rp5c15.cpp /src/devices/machine/rp5c15.h \
  /src/devices/sound/ay8910.cpp /src/devices/sound/ay8910.h \
  /src/lib/formats/ipf_dsk.cpp /src/lib/formats/ipf_dsk.h \
  /src/devices/bus/rs232/rs232.cpp /src/devices/bus/rs232/rs232.h \
  /src/mame/atari/atarist.cpp /src/mame/atari/stmmu.cpp /src/mame/atari/stmmu.h \
  /src/devices/cpu/m68000/m68kfpu.cpp /src/mame/roland/roland_mt32.cpp

# Documents primaires (grade B), sous copyright : jamais versionnés, seules leur URL et
# leur empreinte le sont. Une empreinte qui change arrête le script : un autre scan change
# les numéros de page cités dans le code.
DOCS="$ROOT/extern/datasheets"
BITS=http://www.bitsavers.org/components
mkdir -p "$DOCS"
# shellcheck source=tools/lib_fetch_doc.sh
source "$ROOT/tools/lib_fetch_doc.sh"
# Un document en échec (site tombé, empreinte inattendue) n'arrête plus les suivants : ils
# sont tous tentés, la liste des manquants sort à la fin et le script rend 1.
MISSING=""
doc() {  # <fichier> <sha256> <url>
  fetch_doc "$DOCS/$1" "$2" "$3" || MISSING="$MISSING $1"
}
docgz() {  # <fichier> <sha256 du fichier décompressé> <url .gz>
  fetch_doc "$DOCS/$1" "$2" "$3" gz || MISSING="$MISSING $1"
}
doc MC68901_Jan84.pdf 5441a092562cc5b55bb167298030647622132e0061c0be8d976e25fb60ba959c \
    "$BITS/motorola/68000/MC68901_Multi-Function_Peripheral_Jan84.pdf"
doc MK68901.pdf 8a032fa12da2d0e15fb9f4ca8747d96fffb3d07321d55099464f8a00086a8c9b \
    https://www.komponenten.es.aau.dk/fileadmin/komponenten/Data_Sheet/Microprossor/MK68901.pdf
doc M68000UM_Rev8_1993.pdf e41cbe7e14dc7cb853f1185adb1dcd7043d2a2a3f43cdc909e0f6c146007a8e5 \
    "$BITS/motorola/68000/68000/M68000UM_AD_M68000_Microprocessor_Users_Manual_Rev8_1993.pdf"
doc MC68881_MC68882_UM_1987.pdf 4d3f90294ed05859032db7a2b8e03af03cc9f197a0b4274a7f49a6f252dc8381 \
    "$BITS/motorola/68000/68020/MC68881_MC68882_Floating-Point_Coprocessor_Users_Manual_1ed_1987.pdf"
doc YM2149_199209.pdf a4b946bf525fc1a7c6dec9e7662ce2342d3a3c627f980c7c3b1a396df7e91d20 \
    "$BITS/yamaha/YM2149_199209.pdf"
doc WD177X-00.pdf a2b267094ec9af10c0f4d68fbc5c6ea94ec873897ad9b129a2ff607ad7fe8388 \
    "https://hxc2001.com/download/datasheet/floppy/thirdparty/FDC/WesternDigital/WD%201773%20Floppy%20Disk%20Controller.pdf"
doc MC6850.pdf 294a8b9f557d03a2a7f4d736d060244f39216dad2d5479d2e47954feb4f34655 \
    https://docs.ampnuts.ru/eevblog.docs/Tektronix/TLA_Ensoniq/Datasheets/MC6850.pdf
doc Zilog_SCC_ESCC_UM.pdf 2a13683ee0e423ee3cdf2781a4ce6b4df65c1e069a269e4234fa6964b4a3bea0 \
    https://www.zilog.com/docs/serial/scc_escc_um.pdf
doc Zilog_PS0117.pdf feb4b46341bf20cab3ce5e555b02b7c13e1c2422cb12a9ba2dbfa121d0a34faa \
    https://www.zilog.com/docs/serial/ps0117.pdf
doc RP5C15_Ricoh.pdf b929eeb470dfc0df7b2673cd3810debe17d08e8e1f155126e6c274dc0fadcf3e \
    https://static.datasheets.com/doc/21798444-ricoh-rj5c15-ds.pdf
# National Semiconductor, DP8390D/NS32490D NIC Network Interface Controller, juillet 1995 :
# le cœur de la NE2000 de l'EtherNEC et du NetUSBee. Copie de la documentation de Bochs.
docgz DP8390D.pdf 1447683959e5f164e5800fb2995e5df22f220da0ff675c105b4dd635b91991c5 \
    https://bochs.sourceforge.io/techspec/DP8390D.pdf.gz
# Realtek, RTL8019AS Full-Duplex Ethernet Controller with Plug and Play Function
# (RealPNP), Specification LS003.8 du 2000-08-20, 52 p. : la puce du NetUSBee et des
# cartes NE2000 courantes sur l'EtherNEC (page 3, identifiants $0A/$0B, CLDA).
# Copie de cours (Univ. Complutense de Madrid), à défaut d'une archive constructeur.
doc RTL8019AS_LS003.8_2000.pdf c6147648322daec48b200d0f2dfd4491d3690eac294e8d245dbd2191a989f62b \
    https://www.fdi.ucm.es/profesor/mendias/PSyD/docs/rtl8019as.pdf
# Hitachi, HD6301/HD6303 Series Handbook, 1989 (U07) : le microcontrôleur de l'IKBD.
doc HD6301_HD6303_Handbook_1989.pdf dbee534e751ccb9a84f91d59c9eb86547d0cd3a521dbfb681cacb0f930cb69a6 \
    "$BITS/hitachi/_dataBooks/1989_U07_HD6301_HD6303_Series_Handbook_1989.pdf"
# Transcription tierce du microcode du 68000 : même origine que fx68k, donc pas un témoin
# indépendant de lui. Chaque mot y dit quels accès bus la séquence fait, et dans quel ordre.
doc m68k_microcode_all.txt f678abb9ec4f32ac19a0b67cf7a9e5d1ab8c581e38588d2cdc5d17577e88eb8b \
    https://og.kervella.org/m68k/all.txt
# TT et Falcon (TODO § 10, « Fiches et oracle ») : la FPU MC68882 est déjà épinglée plus
# haut (MC68881_MC68882_UM_1987.pdf) ; le second MFP du TT est un MC68901, déjà là aussi.
# Motorola, MC68030 Enhanced 32-Bit Microprocessor User's Manual, 3ᵉ éd., 1990 : le CPU des deux.
doc MC68030_UM_3ed_1990.pdf ec2a2e6c926e4337b9bc982882ea247fe41eece15769a880dca4f9ebf08d185d \
    "$BITS/motorola/68000/68030/MC68030_Users_Manual_3ed_1990.pdf"
# Motorola, MC68030 Technical Summary (MC68030/D), 1991 : brochage, timings AC.
doc MC68030_Data_Sheet_1991.pdf 87534e555998a5fb48cbcc03dc1db7ec04ca8392980b2252b5b16a6002b9f287 \
    "$BITS/motorola/68000/68030/MC68030_Data_Sheet_1991.pdf"
# Motorola, M68040 User's Manual (M68040UM/AD Rév. 1, 1993 ; 040, EC040, LC040) : le
# 68040 générique du Falcon (docs/FALCON_BRINGUP.md § Falcon à 68040). Taille 17 233 053 o
# et URL revérifiées le 2026-12-05.
doc MC68040_Users_Manual_1993.pdf 93741393f70656941e413beb232c060a5e4e0218ea2adc2f5b392f9165454a7f \
    "$BITS/motorola/68000/68040/MC68040_Users_Manual_1993.pdf"
# Motorola, DSP56000/DSP56001 Digital Signal Processor User's Manual, 1990 : le DSP du Falcon.
doc DSP56000_DSP56001_UM_1990.pdf 036102ba475711350483c544d4f6cee05cfb711ee0c13683a50e859b218ae36a \
    "$BITS/motorola/56000/56000/1990_DSP56000_DSP56001_Users_Manual.pdf"
# Motorola, DSP56001 Technical Data (DSP56001/D), 1991 : brochage, port hôte, timings.
doc DSP56001_Data_Sheet_1991.pdf 34d3bb2e26a8f5d30cf2b588e60e0a457147e9c49ed8cb273bbb0b6fad5c58d3 \
    "$BITS/motorola/56000/56000/DSP56001_Data_Sheet_1991.pdf"
# NCR, 5380-53C80 SCSI Interface Chip Design Manual (SP-1051), mars 1986 : le SCSI du TT
# (Atari cite la L5380 de Logic Devices, compatible, épinglée plus bas).
doc NCR5380_53C80_Design_Manual_Mar86.pdf 8bf11ad5a6f25358917194b63f9c00d1f7ddaf3a76b3bae28bd9d721e9d19240 \
    "$BITS/ncr_symbios/scsi/5380/SP-1051_NCR_5380-53C80_SCSI_Interface_Chip_Design_Manual_Mar86.pdf"
# Motorola, MC146818A Real-Time Clock Plus RAM, Advance Information : horloge et NVRAM du
# TT et du Falcon. Copie de cours (specs Pintos), à défaut d'une archive constructeur ;
# copie identique, même empreinte : web.eecs.umich.edu/~ryanph/jhu/cs318/fall22/project/specs/.
doc MC146818A_RTC.pdf ab2a1a92080a6b1b5a66c24a25017a4bd6889a622993b695a79e95dfd88bbc7b \
    https://www.scs.stanford.edu/22wi-cs212/pintos/specs/mc146818a.pdf
# Dallas, DS12887 Real Time Clock, rév. 022798 : description complète du DS1287 du Falcon
# (sa fiche d'une page « 031794 » y renvoie) — registres A-D p. 8-10, DSE p. 9, RESET p. 4.
# Copie de cours (USF), à défaut d'une archive constructeur.
doc DS12887_Dallas_022798.pdf 3ace3b62ded780f331f8d11213e7a4b0f71e2fabfb3c9f06cf81bb7f2ddbda25 \
    https://www.cs.usfca.edu/~cruse/cs635/ds12887.pdf
# Brouillons ATA du comité T13 (t13.org les a retirés ; copies de web.archive.org, « id_ » =
# fichier brut). IDE du Falcon : ATA-1 X3T10/791D rév. 4c (brouillon d'ANSI X3.221-1994, sans
# numéros de page imprimés), puis ATA-2 X3T10/0948D rév. 4c et ATA-3 X3T13/2008D rév. 7b pour
# ce qu'il laisse ouvert (esclave absent, ordre des chaînes d'IDENTIFY).
WAYBACK=https://web.archive.org/web
doc ATA1_X3T10_791D_r4c.pdf 29a1568ee9fe200407986adcee933717edec5cc86f66fd365e16a94ca9c3e6a5 \
    "$WAYBACK/20200806032353id_/http://www.t13.org/documents/UploadedDocuments/project/d0791r4c-ATA-1.pdf"
doc ATA2_X3T10_0948D_r4c.pdf dadf5ed0ea0d00e5b85c7c0cde06757d2c10be969d9fc53058197e10608ef141 \
    "$WAYBACK/20061217005451id_/http://www.t13.org:80/Documents/UploadedDocuments/project/d0948r4c-ATA-2.pdf"
doc ATA3_X3T13_2008D_r7b.pdf fc9d1c42b0b3ef916c790bafed05e96d9eba3b221c0e0d3e914e6f948ddd0237 \
    "$WAYBACK/20061217005507id_/http://www.t13.org:80/Documents/UploadedDocuments/project/d2008r7b-ATA-3.pdf"
# Lecteur de CD-ROM (io/CdRom, ATAPI de l'IDE du Falcon, cible SCSI) : ATA/ATAPI-4 T13/1153D
# rév. 18 (jeu PACKET, signature, protocole du paquet), SFF-8020i rév. 2.6 (ATAPI des lecteurs de
# CD-ROM : INQUIRY, READ TOC, resets) et MMC X3T10/1048D rév. 10A (READ TOC/PMA/ATIP, page 2Ah,
# annexe B). Les chapitres 7, 8, 9 et 14 de SCSI-2 rév. 10L se lisent en HTML :
# https://www.staff.uni-mainz.de/tacke/scsi/SCSI2-14.html (et -07, -08, -09).
doc ATA_ATAPI4_T13_1153D_r18.pdf 7511f308566f5a4b5aa350186390e2ac978490b5f88bb37a03c2a455b0b13e6b \
    "$WAYBACK/2006id_/http://www.t13.org:80/Documents/UploadedDocuments/project/d1153r18-ATA-ATAPI-4.pdf"
doc SFF-8020i_r2.6.pdf 2f3133574e7f9150510a8cd5a09a4ed440b7020a2f3fa95084a3149fc3d448e4 \
    "$WAYBACK/2010id_/http://www.bswd.com/sff8020i.pdf"
doc MMC_X3T10_1048D_r10a.pdf d93ab0a2c93c22f448c2e4a725598db5dd469be6a839511e9bb19210b45b6540 \
    "$WAYBACK/2005id_/http://www.t10.org:80/ftp/t10/drafts/mmc/mmc-r10a.pdf"
# Documents Atari (scans sans couche texte), fichiers « original » d'archive.org : leurs
# dérivés (OCR, _text.pdf) sont régénérés par le site et changeraient d'empreinte.
ARCH=https://archive.org/download
# Atari Corp., TT030 Hardware Reference Manual, juin 1990 : carte mémoire, second MFP,
# SCSI, RTC, vidéo TT.
doc Atari_TT030_HW_Reference_Manual.pdf 93c17beebfc42517f1df3318f1c55c9f0ac68aadd07949369c0a0517d68063ee \
    "$ARCH/tos306uk/Atari-TT030-Hardware-Reference-Manual.pdf"
# Atari Corp., TT030 Computer Field Service Manual C302483-001 rév. B, §2.2.7 et §3.
doc Atari_TT030_Field_Service_Manual_RevB.pdf 242d88893112fc9c4f52f2962d1052db4da0447da4ec46cf82576ec41eefa55a \
    https://www.atariworld.org/files/docs/Atari_TT030_Service_Manual.pdf
# Atari Corp., schéma TT030/32, dessin C301762-001, 12 feuilles, cartouche « MAY 07, 1990 »
# (ingénieur John Horton), case REV : un seul caractère, lu « 1 » (aucune feuille ne porte
# « G ») ; archive.org date le même fichier du 8 août 1990. Scan bitonal à 66 ppp, sans texte :
# lire par recadrage, `pdftoppm -png -r 170 -f N -l N -x X -y Y -W L -H H`. Oscillateur U203
# (f. 2), shifter son U800 (f. 8), U309 et TAI (f. 3), GPIP du MFP2 (f. 6), SCC et DMAC (f. 9).
doc Atari_TT030_Schematic.pdf e9c28f0e8e88f624be3fe558c396bd019393c2e1794993e49124c11588f48fa5 \
    https://www.atariworld.org/files/docs/Atari_TT030_Schematic.pdf
# Même scan (p. 1-12) plus deux redessins CAO d'un tiers inconnu (cartouches allemands) : p. 13
# connecteur TT FAST RAM, p. 14 étage vidéo ECL. Les p. 13-14 ne sont pas d'Atari : [E].
doc Atari_TT030_Schematic_2_extra_pages_added_Aug_8_1990.pdf a289b0393e39dfcae7c10567347983f36312b3f6b9bb785aa58b6c88c7db19ed \
    "$ARCH/Atari_TT030_Schematic_2_extra_pages_added_Aug_8_1990/Atari_TT030_Schematic_2_extra_pages_added_Aug_8_1990.pdf"
# Atari Microsystems Corp., « Sub Assy. Drawing, TT030 32 Mhz », dessin CA400961 rév. K,
# 5/16/91, 2 feuilles : note 3 cavaliers (W101 « SPEED » du 68882, W601-W603 des EPROM),
# note 4 interrupteurs DIP du lecteur de disquette.
doc TT030_REV_K_Board_Settings_Schematic_May_16_1991.pdf 8b64d7d58386c67996d7e82d5271001fd9f3214390316fd22f6c685fa662aa5a \
    "$ARCH/TT030_REV_K_Board_Settings_Schematic_May_16_1991/TT030_REV_K_Board_Settings_Schematic_May_16_1991.pdf"
# Atari Microsystems Corp., reprises des cartes « REV B.1 & REV D », CA400961 rév. K, 8 p. non
# datées : RTC FIX et table 1 (fréquence du quartz du RTC), VME BUS FIX, ECO 1269/1322/1323.
doc TT030_Board_Rework_Schematic_undated.pdf 01cec25e54fdc285d3104be21d95fa9ac52968a5ddef48dead41a99e76d3b7b1 \
    "$ARCH/TT030_Board_Rework_Schematic_undated/TT030_Board_Rework_Schematic_undated.pdf"
# Atari Corp., Falcon030 Developer Documentation, 1ᵉʳ oct. 1992 : guide matériel (DSP et
# sous-système audio, matrice de connexion du Crossbar, ports), XBIOS son/vidéo/DSP.
doc Atari_Falcon030_DevDoc_1992-10-01.pdf 035d6bac88dd659b73d01e77d2bd539930c71944d56b34670ad297f3ee227bc9 \
    "$ARCH/Atari_Falcon030_Developer_Documentation_Oct_1_1992/Atari_Falcon030_Developer_Documentation_Oct_1_1992.pdf"
# Même documentation, édition du 25 janv. 1993 (120 p.) : pages révisées et outils DSP.
doc Atari_Falcon030_DevDoc_1993-01-25.pdf abf48cb4ec0010417f9ea9852d341a0c187f54025b969ce3dbef5355dfbaa623 \
    "$ARCH/Atari_Falcon030_Developer_Documentation_Jan_25_1993/Atari_Falcon030_Developer_Documentation_Jan_25_1993.pdf"
# Atari Corp., schéma de carte du Falcon030 rév. A (non daté, 15 feuilles, scan sans texte :
# `pdftoppm -r 200 -f N -l N`). F. 1 : oscillateurs ; f. 2 : MFP U31 (CLK = CLK4, DTACK → EDTACK,
# quartz 2,4576 MHz) ; f. 3 : COMBEL U56 (CLK4 broche 193, MFPCS 197), VIDEL.
doc Atari_Falcon030_Schematic_RevA.pdf 4b3764953757684c8c5ab77f4d198057052003f709a44e89d9c06fd59106eb67 \
    "$ARCH/Atari_Falcon030_Schematic_Rev_A_undated/Atari_Falcon030_Schematic_Rev_A_undated.pdf"
# Atari Corp., Falcon030 Service Guide C303062-001, 1ᵉʳ oct. 1992 (168 p.) : § 2.1.5.4 horloges
# du COMBO (16, 8, 4 MHz, 500 kHz), § 2.1.8 PAL U68/U63/U62 et GAL U44 (sans équations), § 2.3.3 MFP.
doc Atari_Falcon030_Service_Guide_C303062-001_1992.pdf 05c2d222a9efa2d79d2fa3fded58b9bd76472f6713a4b3147b036f82b0395a98 \
    "$ARCH/Atari_Falcon030_Service_Guide_P_C303062-001_Oct_1_1992/Atari_Falcon030_Service_Guide_P_C303062-001_Oct_1_1992.pdf"
# GAL du Falcon030, archive de R. Czuba. Deux natures, deux grades (docs/REFERENCE_LADDER.md) :
# U44.JED est un relevé de la puce (« gelesen durch Lyndon Amsdon », mis en forme par GABI) :
# [C], comme un dump de ROM ; U44.LCR et les sources U62/U63/U68.GAL (« FALCON 030 V1.0 - May 30,
# 1997 », leurs .JED en sont assemblés par GAL-Assembler) et U67 sont des listings reconstruits
# par un tiers : [D]. U68 retarde AS de deux fronts (DLYAS) ; U63 fait DSACK1 du DTACK du COMBEL
# ou de celui du MFP, validé par DLYAS ; U62 fait LDS/UDS combinatoires ; U44 fait HACK.
doc F030_GALs_Czuba.zip bead7487ae15ca9834bea8eade6848f8313f958e74269866b9f5bf209cf27ed1 \
    "https://web.archive.org/web/20060508215118id_/http://www.czuba-tech.com/old/F030_GALs.zip"
# Les cinq GAL lues dans les puces par Lyndon Amsdon (« GAL 16V8, gelesen », GABI 1.02), 2002 : [C]. U62, U63 et U67
# confirment terme à terme les listings de Czuba. U68 porte la signature « F30_U68 », le nom que Czuba lui donne : peut-être
# une copie reprogrammée. U44 est le même fichier que ci-dessus. Les .LCI sont des relectures partielles : [D].
doc F030_GALs_Amsdon.zip 45f563b995068c8fa4761fb1d35b71839f2ffc4a0cbe11867a9815570bd65324 \
    "https://hardware.atari.org/files/gals.zip"
# Atari Corp., « Atari Computer System Interface (ACSI) », notes d'application, 27 sept. 1985
# (recueil « Atari ST GEM Programming » 1986, bitsavers, p. 943-) : protocole et chronogrammes
# du bus, dont l'IRQ de la cible relâchée au /CS suivant (p. 4-5 du document).
doc Atari_ACSI_AppNotes_1985.pdf a027f606fe71b0df5c33f2e86f38f20216a891bb1b4e613bdf3e8bf00e74f9fb \
    http://www.bitsavers.org/pdf/atari/ST/Atari_ST_GEM_Programming_1986/GEM_0942.pdf

# Atari, STE Developer Information Addendum, 25 mai 1989 (scan archive.org, sans couche texte ;
# l'OCR est STE_Developer_Addendum_May_25_1989_djvu.txt du même item) : registres et son DMA, dont
# la FIFO de quatre mots (§ « Additional Considerations »).
doc STE_Developer_Addendum_1989.pdf e7797ba85823faf068e1594878b9ccb064a6cf946117d27686b8c7f16d1de40e \
    https://archive.org/download/STE_Developer_Addendum_May_25_1989/STE_Developer_Addendum_May_25_1989.pdf

# Epson, « ESC/P Reference Manual », éd. de décembre 1997 (573 p.) : commandes des imprimantes
# 9 aiguilles (colonne « 9-Pin ESC/P »), densités graphiques, unités d'avance. Modèle de
# l'imprimante FX-80 (io/EscpPrinter). Fichier du support Epson.
doc Epson_ESCP_Reference_1997.pdf f076d01b522d5fb4f7c68493b90d4d26eb4558de855f44ca84ee0ec178db4787 \
    https://files.support.epson.com/pdf/general/escp2ref.pdf

# Documents Atari rapatriés le 2026-12-26 (scans d'archive.org, sauf mention ; sans couche texte, à lire en image).
# Blitter : manuel de l'utilisateur, éditions du 17 juin 1987 (28 p.) et du 25 janvier 1990 (27 p.).
doc Atari_BLiTTER_Manual_1987-06-17.pdf 0658761c265e2b2102945f99861393265cacaf6acf635cb42bd93460d617d436 \
    "$ARCH/User_Manual_for_the_Atari_ST_Bit-Block_Transfer_Processor_BLiTTER_Jun_17_1987/User_Manual_for_the_Atari_ST_Bit-Block_Transfer_Processor_BLiTTER_Jun_17_1987.pdf"
doc Atari_BLiTTER_Manual_1990-01-25.pdf 5ad42f0b3eb479abe11dbaafbb85159859d06e916ff34df670b04a410d1c931b \
    "$ARCH/User_Manual_for_the_Atari_ST_Bit-Block_Transfer_Processor_BLiTTER_Jan_25_1990/User_Manual_for_the_Atari_ST_Bit-Block_Transfer_Processor_BLiTTER_Jan_25_1990.pdf"
# Atari Corp., Engineering Hardware Specification of the Atari ST Computer System : édition du
# 7 janvier 1986 (38 p.), et celle du 24 janvier 1985 (16 p.), préliminaire.
doc Atari_ST_Engineering_HW_Spec_1986-01-07.pdf 93b1670a4fedd0e8b664a8ab276ea95a229adf95207bc0b5f16e4eb9f10e8efe \
    "$ARCH/Engineering_Hardware_Specification_of_the_Atari_ST_Computer_System_Jan_7_1986/Engineering_Hardware_Specification_of_the_Atari_ST_Computer_System_Jan_7_1986.pdf"
doc Atari_ST_Engineering_HW_Spec_1985-01-24.pdf b852026b061d15ecaf822de758683ebd61976c62fb08d5b9a757088bbe9f615b \
    "$ARCH/Engineering_Hardware_Specification_of_the_Atari_ST_Computer_System_Jan_24_1985/Engineering_Hardware_Specification_of_the_Atari_ST_Computer_System_Jan_24_1985.pdf"
# Atari Corp., Intelligent Keyboard (ikbd) Protocol, révision du 26 février 1985 (22 p.).
doc Atari_IKBD_Protocol_1985-02-26.pdf 7259088e2e335b36253515486956f4e2ba9b2a9fad05f6a2a80fb95a1ef34018 \
    "$ARCH/Intelligent_Keyboard_ikbd_Protocol_Feb_26_1985/Intelligent_Keyboard_ikbd_Protocol_Feb_26_1985.pdf"
# Manuels de service : 520ST/1040ST, STe (C302481-001 rév. A, août 1991 ; pages PNG dans un zip), SM124.
doc Atari_520ST_1040ST_Service_Manual.pdf 2bb10c3c2d0080dfc21d7cab0c5cfd3ad0411793ab533ea715b8f500a66c1da3 \
    "$ARCH/atari520st1040stservicemanual/Atari%20520ST%201040ST%20Service%20Manual.pdf"
doc Atari_STe_Field_Service_Manual_images.zip 56336134c6714785a7a14de8d3cfd96466d28322bb58b29b77fa1ad34a0cf68d \
    "$ARCH/Atari-STe-field-service-manual-revision-A/Atari_STe-Field_Service_Manual_images.zip"
doc Atari_SM124_Service_Manual_MT9.pdf 3f25dcdcfff62110ccb5bbc30b79c8e233867eceb2bf36951ffe01f9956ac08a \
    "$ARCH/sm-124-service-manual-mt-9/SM124_Service_Manual_MT-9.pdf"
doc Atari_SM124_Schematic_MT21.pdf fa5f0084ed88e6c5da0c19e7d798bc10b91c09ccc2c3858ef431ad16ee881250 \
    "$ARCH/atari-sm-124-schematic-1986-atari/Atari_SM124_Schematic_1986_Atari.pdf"
# Schémas de carte : 520ST (C070231), 1040ST (C070787 rév. C), Mega ST, Mega STE (rév. 2, 25 avril 1990).
doc Atari_520ST_Schematic_1985.pdf cabf194b2e9a57d0bf97ee4ced592507df8a07841a9c3cae84b9a2167ed585d2 \
    "$ARCH/Atari_520ST_Schematic_1985/Atari_520ST_Schematic_1985.pdf"
doc Atari_1040ST_Schematic_RevC_C070787.pdf fbb75588d612e28e6ebdc80dc8c7bc6b59fb130cbe2d3db72e3327f06386ad1a \
    "$ARCH/Atari_1040ST_Schematic_Rev_C_C070787_Dec_26_1986/Atari_1040ST_Schematic_Rev_C_C070787_Dec_26_1986.pdf"
doc Atari_Mega_ST_Schematic.pdf 40e9e827951962e4fb5554b529d1a740fc9d84995c1eaea762bde50f326fb3df \
    "$ARCH/Atari_Mega_ST_Schematic_1986_Atari/Atari_Mega_ST_Schematic_1986_Atari.pdf"
doc Atari_Mega_STE_Schematic_Rev2_1990-04-25.pdf db28103077566c6af59ee70bbd6428d35d77510399560a0111c96f8e2571d2d0 \
    "$ARCH/Atari_Mega_STE_Schematic_Rev_2_Apr_25_1990/Atari_Mega_STE_Schematic_Rev_2_Apr_25_1990.pdf"
# Mega ST et Mega STE : carte SFP004 (1988), kits du coprocesseur et du lecteur 1,44 Mo, manuel, VME.
doc Atari_SFP004_1988.pdf 7101419d395437ef36ffb640a8833480943de7c3d578258eb8bda9058b7ec2ab \
    "$ARCH/Atari_68881_Co-Processor_SFP004_1988/Atari_68881_Co-Processor_SFP004_1988.pdf"
doc Atari_Mega_STE_Coprocessor_Kit_1991.pdf 5a47ef934731c476cec0280fa97187d50a170634b0bdeb2b5ae0da35b4c24420 \
    "$ARCH/Atari_MEGA_STE_Coprocessor_Installation_Kit_1991/Atari_MEGA_STE_Coprocessor_Installation_Kit_1991.pdf"
doc Atari_Mega_STE_HD_Floppy_Kit_1991.pdf 052916f314d42e4619d6bfa26b9f16e67465eaeadebefedb8d6c82c14f57d7a1 \
    "$ARCH/Atari_MEGA_STE_1.44_Megabyte_Floppy_Drive_Installation_Manual_1991/Atari_MEGA_STE_1.44_Megabyte_Floppy_Drive_Installation_Manual_1991.pdf"
doc Atari_Mega_STE_Owners_Manual_RevB_1991.pdf 85eceba6bbc5a4f33e24efed600fa5132f7955264183286af56d57a67cdc4fa6 \
    "$ARCH/Mega_STE_Owners_Manual_C302016-001_REV._B_1991/Mega_STE_Owners_Manual_C302016-001_REV._B_1991.pdf"
doc Atari_VME_Expansion_1991-07-19.pdf c6d114dfc765883dbec08d2dee3e7dec849d945eb80e3e76f031a8c13497ddb4 \
    "$ARCH/rearc_atari-st-e-tt-toolkit-b1-91-atari-vme-expansion-for-tt-030-and-mega-ste-products-1991-07-19/Atari%20ST%28E%29-TT%20Toolkit%20-%20B1-91%20Atari%20VME%20Expansion%20for%20TT030%20and%20Mega%20STE%20Products%20%281991-07-19%29%28Atari%29%28US%29.pdf"
# Logiciel d'Atari : notes de version des TOS, GEMDOS, BIOS et AHDI.
doc Atari_STE_TOS_Release_Notes_1990-01-12.pdf 9dee7f8ad43ab981c057b6c7234938fd4f5dd14e88e5d85d09e6d7ffb58009c3 \
    "$ARCH/STE_TOS_Release_Notes_Jan_12_1990/STE_TOS_Release_Notes_Jan_12_1990.pdf"
doc Atari_Rainbow_TOS_Release_Notes_1989-08-07.pdf 6e83e9cb501b87d73a7bcfc5a35ab197e1bc37eb31fbda703ac7c01f37d5f56b \
    "$ARCH/Rainbow_TOS_Release_Notes_Aug_7_1989/Rainbow_TOS_Release_Notes_Aug_7_1989.pdf"
doc Atari_TT030_TOS_Release_Notes_3ed_1991-09-06.pdf ce2545bdf19a9ad6b7df72b42f01b1663567b1d6e9c234a16db10ffddda29fd3 \
    "$ARCH/rearc_atari-st-e-tt-toolkit-b1-42-tt-030-tos-release-notes-3rd-ed.-1991-09-06/Atari%20ST%28E%29-TT%20Toolkit%20-%20B1-42%20TT030%20TOS%20Release%20Notes%203rd%20Ed.%20%281991-09-06%29%28Atari%29%28US%29.pdf"
doc Atari_GEMDOS_Reference_Manual_1990-03-07.pdf bcaae034058bbf08523493eaef8f5db277dd5ec6690bae877d4069b92649da11 \
    "$ARCH/rearc_atari-st-e-tt-toolkit-b1-20-atari-gemdos-reference-manual-1990-03-07/Atari%20ST%28E%29-TT%20Toolkit%20-%20B1-20%20Atari%20GEMDOS%20Reference%20Manual%20%281990-03-07%29%28Atari%29%28US%29.pdf"
doc Atari_Hitchhikers_Guide_BIOS_1990-03-05.pdf 695044037008ac671db276085d96d30a180771093dc0904c80b75863b470dd5f \
    "$ARCH/rearc_atari-st-e-tt-toolkit-b1-30-a-hitchhikers-guide-to-the-bios-1990-03-05/Atari%20ST%28E%29-TT%20Toolkit%20-%20B1-30%20A%20Hitchhikers%20Guide%20to%20the%20BIOS%20%281990-03-05%29%28Atari%29%28US%29.pdf"
doc Atari_AHDI_3.00_Release_Notes_1989-05-04.pdf 5d2542a7e6ace5845fba5541f61e9d5adee295024476d73f7a6ae3afa5c6e5ca \
    "$ARCH/rearc_atari-st-e-tt-toolkit-b1-60-ahdi-3.00-release-notes-1989-05-04/Atari%20ST%28E%29-TT%20Toolkit%20-%20B1-60%20AHDI%203.00%20Release%20Notes%20%281989-05-04%29%28Atari%29%28US%29.pdf"
# Falcon030 et son prototype Sparrow, publiés par M. Kropáček (mikrosk.github.io/sparrow) : fichiers
# internes d'Atari (VIDEL.A05, COMBO.A07, COOKBOOK.VTG, SDMA.DOC, source des diagnostics), schémas et
# spécifications. PRÉLIMINAIRES : ils décrivent une intention, pas la puce livrée.
doc Atari_Techpubs_Sparrow.zip 39e4605f4410fc4a9e4d1b15dd497d215fc99f946191ed16a2d3b7c866f15249 \
    "https://mikrosk.github.io/sparrow/techpubs/TECHPUBS.zip"
doc Sparrow_Schematics_1991-03-12.pdf 67ef9acdab23ba07703bc68c597952cde00729b65704596daaef44e359e58a42 \
    "https://mikrosk.github.io/sparrow/sparrow_schematics_19910312.pdf"
doc Sparrow_Schematics_1992-01-19.pdf 7ac20641810f3734287a063952b2c4175cd4ee29c0f88ee2c8d2681cf27d8c2a \
    "https://mikrosk.github.io/sparrow/sparrow_schematics_19920119.pdf"
doc Sparrow_Specification_1991-12-18.html c486c4b678fbe72ce8d203b615a5842022cc7ed3bdf055b2686324ff9ee80772 \
    "https://mikrosk.github.io/sparrow/sparrow_specification_19911218.html"
doc Falcon_Specification_1991-12-03.pdf ddb2f2f08f6f6201b509a76b6536f65321cfd0b8575291a2cb5d6e62baa0f4a2 \
    "https://mikrosk.github.io/sparrow/falcon_specification_19911203.pdf"
doc Falcon_Specification_1992-08-26.html 94dfa6e5289be0d2e1b91a21511a827a2d486b0daa7dcb51736a8d7b17b357e8 \
    "https://mikrosk.github.io/sparrow/falcon_specification_19920826.html"
# Son : National LMC1992 (TL/H/10789, décembre 1994) ; Crystal Audio Databook 1994 (CS4216, p. 4-77 et suiv.).
doc LMC1992_TLH10789_1994-12.pdf 624a6635a803afa6b3e91e97e2749f2e3a0a62e94aa4a697c877d8475f5dac6c \
    "https://www.farnell.com/datasheets/33122.pdf"
doc Crystal_Audio_Databook_1994.pdf 59e163faf47e28b664c4db602a46ebb1ceba1c03e4e73f43b75fb3a90996c808 \
    "http://www.bitsavers.org/components/crystalSemiconductor/_dataBooks/1994_Crystal_Semiconductor_Audio_Databook.pdf"
# Périphériques : Hayes 44-012 (1993), MIDI 1.0 (96.1, 3e éd.), Tseng ET4000 (1990), Epson FX-80 (1984),
# ISP1160/01 rév. 07 (2009), Jaguar rév. 8 (2001), CDRWIN 3.8 (1er novembre 2000).
doc Hayes_44-012_Technical_Reference_1993.pdf 18b5ad386961be69189b98a875609b4359f476a9c9746699d9007e3cebab81ad \
    "$ARCH/Hayes44012TechnicalReferenceForHayesModemUsers1993/Hayes_44-012_Technical_Reference_For_Hayes_Modem_Users_1993.pdf"
doc MIDI_1.0_Detailed_Specification_96-1-3.pdf e08bc18bdd6590af61a847a6bd29e86e98bfbf04d750bc07062ae97062cdfd78 \
    "$ARCH/Complete_MIDI_1.0_Detailed_Specification_96-1-3/Complete_MIDI_1.0_Detailed_Specification_96-1-3.pdf"
doc Tseng_ET4000_Graphics_Controller_1990.pdf db23f00af4e83256d746dbcb9869926ed1e4e0dbde40e21a9b338e43038f9304 \
    "$ARCH/bitsavers_tsengLabsTicsController1990_11230195/Tseng_Labs_ET4000_Graphics_Controller_1990.pdf"
doc Epson_FX-80_User_Manual_1984.pdf 31acdd7e31c9bab7ad7f289afbfa6dcdf731d1597f49d369978d58b378d17285 \
    "$ARCH/Epson_FX-80_Printer_User_Manual_1984_Epson_America_Inc/Epson_FX-80_Printer_User_Manual_1984_Epson_America_Inc.pdf"
doc ISP1160_Rev07_2009.pdf a799abc8427f89d3587e798391de9ad5a205c693cd477da06323252532d59917 \
    "https://www.farnell.com/datasheets/1500468.pdf"
doc Jaguar_Technical_Reference_v8.pdf 63aacc7fc7b56f7561731b2462c8ae2c6a4888ec12a2e74a936eef11512b5d4e \
    "$ARCH/jag_v8/jag_v8.pdf"
doc CDRWIN_User_Guide.pdf 37155b02152dd75858891152f3c8292a9583f9281b1e5b770943dc421b1c9021 \
    "https://web.archive.org/web/2003id_/http://www.goldenhawk.com/download/cdrwin.pdf"

# Récepteur RS-232 1489 (TI SN75189, SLLS095D, 1998) ; puces et règles citées par le Falcon et le modem :
# TI TVP5146 (SLES084C, 2007), 47 CFR § 68.306 (édition de 1998).
doc SN75189_MC1489_SLLS095D_1998.pdf 994cc9c389a2d8380f2cc1220c1fd523ca8701fe00bbe48656d0179c5773924a \
    https://www.ti.com/lit/ds/symlink/sn75189.pdf
doc TI_TVP5146_SLES084C_2007-08.pdf be964377b0c0ffd9752e7beafe90670f8ed34a7a847f144238a9ae1c230695b9 \
    https://www.ti.com/lit/ds/symlink/tvp5146.pdf
doc CFR_1998_title47_sec68-306.pdf 1f357365fcce7ac9697280cf5ed9631b0c5c5874f6e62b7829abef31e5b96fd4 \
    https://www.govinfo.gov/content/pkg/CFR-1998-title47-vol3/pdf/CFR-1998-title47-vol3-sec68-306.pdf
# Atari, ACSI/DMA Integration Guide, 28 juin 1991 (48 p.).
doc Atari_ACSI_DMA_Integration_Guide_1991-06-28.pdf 04b48f6c61156001cb367c19dee2eda5091828535a12a7c0cca2ddb69f933902 \
    "$ARCH/ACSI_DMA_Guide_6-28-1991/ACSI_DMA_Guide_6-28-1991.pdf"
# Western Digital, WD1772-02, Storage Management Products Handbook, 1986, p. 1-27 à 1-51 : le livre
# entier pèse 384 Mo, seules les 25 pages de la puce sont prises (vue NN = page 1-(NN-24)).
mkdir -p "$DOCS/WD1772-02_Handbook_1986"
WDH="Western%20Digital%20Corporation%20Storage%20Management%20Products%20Handbook%201986"
while IFS=: read -r nn sum; do
  nn="${nn// /}"
  doc "WD1772-02_Handbook_1986/p1-$((10#$nn - 24)).jpg" "$sum" \
      "$ARCH/western-digital-corporation-storage-management-products-handbook-1986/${WDH}_jp2.zip/${WDH}_jp2%2F${WDH}_00${nn}.jp2?ext=jpg"
done <<'PAGES'
  51:93c9eba96bdbfdca0edabc3747aec7f80c739c2fe6f70c66fe3b6ff1b3ae3023
  52:badae16bc809b4fd7992078fb7f7d7e920048c4e3b016a8f44f3d70a5b9fd6bd
  53:38d1009d832e56a79b467dce8c9b1f7474701df7394b7f936db8a4db88250796
  54:637aac7fe302f457513ac356e4d8db35285a94a7c7c2d6fe237a530f4952e5b2
  55:6c93110c60af20b4b1d2b0ca4686c761b548a6104d0caf8871fe7fd6b3bef9e9
  56:e435531725682257ba0b94d0e07944350ac158012bf059a14aab6ac19d23e4dc
  57:9f0b40f0ed328bab0babbf511f54676a2a74bdf7522939eb784688ba4e58b42a
  58:534e9b977087b6ae57b940dcd7cf8f6838d53f884357b4e79502f5290a9d17b9
  59:bfcc05d48ddc9cd288cd06e45f5e608f29d93c7a03e3ef0e4d99762bf909445e
  60:92d7f669c15a127a5dd7e52890d85239c0030507a200dd17ab63824d5a83fef4
  61:82e1b8628c968dd04e4379de6687d34e93967e7b8fc233c8c31936b0e9254d10
  62:5501c6424e56520fc285b8c4e8aa1a081840232e382d66e7d7bbe6ceaa2c4c88
  63:95db941f154534e60464fa2e4d6a72ac8852884c5d645575d214405dfa5edf5b
  64:83e8f09b0509125a77e55695cbc349b709ca90b3ceeb8041e02199e111160b2b
  65:adb6ba948d64de9183a8ef3b5fbc743ea11bbd5df25559921b4cb3bf8a29fa9f
  66:c65deab69d18d9b876d0dd997b2c3499fcf36206e414fc0c102295af2544bb65
  67:5cbe85b252a5269997ec973471f3d0691123cf9566b56391b967a2cb9042ce70
  68:45c1af3a871741c83e448b5b6bad1571b446f959c788958c03377bf388d7d9fa
  69:e7b8b39d14891f1d04110a891d209b280618af04a658ba944ccb13358eafae1d
  70:61275abba7abc66e89008561e55693196f0d16fc87330f4a2438d969f49ac4dd
  71:c47a9edf293d0a9d79091eee18f8c54fa06578bd149317dd8791df92b2a4616f
  72:80b49873918030bc9ac36ffe25a4dfe1a2f86b89fc2c623eda581169e39fb813
  73:58959a792156d0339f97da8a6c5b809f3715e78f5599185ff8664434bb6ec83f
  74:bc97d638fa38172f86f1631b6dc6a65a63faa5b8bfdf19e496a03f06fc47f810
  75:17b9c1cec15da9beb3a63ebceb45b85c68dedd95f23aee9e67d2845530453257
PAGES

# Sources du 2026-12-26, lues page à page contre le code (docs/REFERENCE_LADDER.md).
# Logic Devices, L5380/53C80 : le 5380 que cite Atari pour le TT et le Falcon.
doc Logic_L5380_53C80_LDS5380-I_1997.pdf 54a869ac27d9e8db4ff269ab8ac9a1134dc329d786330f7bfcf144419400d334 \
    "http://cholla.mmto.org/computers/reverse/maclab/53c80ds.pdf"
# VLSI Technology, ASLP Data Book, 1988 : VL1772-02, p. 105-126.
doc VLSI_ASLP_Databook_1988.pdf 6b15bbc0f94d02f119805e1c8ce9f814793c4c2fe55038c5910ae15983ea62fe \
    "https://archive.org/download/1988vlsidatabookocrbm/1988_VLSI_Databook_ocrbm.pdf"
# J. Louis-Guérin, Atari Floppy Disk Copy Protection rév. 1.4 : pistes relevées au KryoFlux.
doc Atari_Copy_Protection_JLG_r1.4_2015.pdf d0847edc6c2db3f9a2bccf29473061b365e15d898ac74bfa29c5fdc556929c5c \
    "http://info-coach.fr/atari/documents/_mydoc/Atari-Copy-Protection.pdf"
# J. Cwik (ijor), ST DMA chip FIFO buffers, 2025 : lecture de microphotographies.
doc Cwik_ST_DMA_FIFO_2025.pdf b4c4727e26f218a28e7f0b3754cd828c5a8becb22e71be17c537f208293f503e \
    "https://www.exxosforum.co.uk/forum/download/file.php?id=39944"
# Pioneer, CD-ROM SCSI-2 Command Set V3.1, 1997.
doc Pioneer_CDROM_SCSI2_V3.1_1997.pdf 5aafd815c01087a14f7e99540d6bfd01f0431f275fe3e43a6fa8bd2f492f991e \
    "http://bitsavers.informatik.uni-stuttgart.de/pdf/pioneer/cdrom/OB-U0077C_CD-ROM_SCSI-2_Command_Set_V3.1_19970626.pdf"
# Atari, « Atari ST interfacing WD1772 Controller », non daté.
doc Atari_Toolkit_B1-75a_WD1772_interfacing.pdf 18ec37f1c3945725788b04b20fef8df125bbd0e58415bb2884a220943541ee85 \
    "https://archive.org/download/rearc_atari-st-e-tt-toolkit-b1-75a-atari-st-interfacing-wd-1772-controller-19xx/Atari%20ST(E)-TT%20Toolkit%20-%20B1-75a%20Atari%20ST%20interfacing%20WD1772%20Controller%20(19xx)(Atari)(US).pdf"
# Yamaha, YM3439 SSGC, 1991.06 : le PSG du Falcon.
doc YM3439_199106.pdf f3db2845d8de30d52dab128a2718a2130a6b3d8c9794e783d078c28e31da6e3b \
    "http://bitsavers.informatik.uni-stuttgart.de/components/yamaha/YM3439_199106.pdf"
# General Instrument, AY-3-8910/8912 PSG Data Manual, févr. 1979 : cité par le manuel du TT.
doc GI_AY-3-8910_Data_Manual_1979-02.pdf 1a563c12d34f673843fbaa2b0999ddf7ebf2ac57c0b9477cf2db4fbd10bfe50f \
    "https://archive.org/download/rearc_atari-st-e-tt-toolkit-b1-73-ay-3-8910-8912-psg-data-manual-1979-02/Atari%20ST(E)-TT%20Toolkit%20-%20B1-73%20AY-3-8910-8912%20Programmable%20Sound%20Generator%20Data%20Manual%20(1979-02)(General%20Instrument)(US).pdf"
# National, MF4, TL/H/5064, déc. 1994 : filtre du son DMA.
doc MF4_TLH5064_1994-12.pdf be8c939cb2639070214d15c531c6894e3700d722442e79e00416166e0e2165b3 \
    "https://media.digikey.com/pdf/Data%20Sheets/National%20Semiconductor%20PDFs/MF4(Dec94).pdf"
# Ricoh, General-Purpose IC Data Book, 1993 : manuel d’application du RP5C15.
doc Ricoh_General_Purpose_IC_Databook_1993.pdf 128c28c72f864f3fdbf796c4a3b285e4149d90ba4c0854695583d874f50037de \
    "https://archive.org/download/bitsavers_ricohdataBlPurposeICDataBook_22319823/1993_Ricoh_General-Purpose_IC_Data_Book.pdf"
# AMD, Am8530H/Am85C30 SCC Technical Manual, 07513D, 1992.
doc AMD_Am85C30_Technical_Manual_07513D_1992.pdf 4aae10b319e09a4069e0c40aa442c9b0fd5070e02fded525e20b8e00da0a9467 \
    "https://archive.org/download/bitsavers_amddataShe85C30SCCTechnicalManual_8011299/1992_AMD_Am8530H_Am85C30_SCC_Technical_Manual.pdf"
# Zilog, Z8530 SCC Technical Manual, 00-2057-03, sept. 1986.
doc Zilog_Z8530_Technical_Manual_1986-09.pdf 82401324df9b5a587bf5c8d9ab8e4632595dd08906ffb9ff12372fdc81b0b33a \
    "https://archive.org/download/bitsavers_zilogdataBUSSCCZ8530SCCSerialCommunicationsControl_13081094/00-2057-03_Z8030_Z-BUS_SCC_Z8530_SCC_Serial_Communications_Controller_Technical_Manual_Sep1986.pdf"
# Hitachi, Data Book U70, 1985 : HD6850, schéma de l’overrun (fig. 14, p. 514).
doc Hitachi_U70_Databook_1985.pdf e4fc73d8c2078bd0f0796d21a749f6f4e00b9abbcec60f94e8c960812e1534c5 \
    "https://archive.org/download/bitsavers_hitachidati816BitMultiChipMicrocomputerDataBook_52200893/1985_U70_Hitachi_8_16-Bit_Multi-Chip_Microcomputer_Data_Book.pdf"
# SGS-Thomson, TS68HC901.
doc TS68HC901_SGS-Thomson.pdf a093254c4c850aa05462bd8195244b76c4739d117813c487bbacb4da221b4d62 \
    "https://archive.org/download/manuallib-id-2634711/2634711.pdf"
# Mostek, MK68901, déc. 1982.
doc Mostek_MK68901_1982-12.pdf 3598c321d8530bcbbac26843dadeb308711463ce63e5130d576b226439b9ab15 \
    "https://archive.org/download/rearc_atari-st-e-tt-toolkit-b1-71-mk-68901-mfp-1982-12/Atari%20ST(E)-TT%20Toolkit%20-%20B1-71%20Chip%20specifications%20MK68901%20MFP%20(1982-12)(Mostek)(US).pdf"
# Epson, FX-80 User’s Manual, P8294014-0, 1983.
doc Epson_FX-80_User_Manual_1983.pdf 217b874fb317958600c176d7c56ead5c5ccc18b598b785adee45709bd259053f \
    "http://bitsavers.informatik.uni-stuttgart.de/pdf/epson/printer/P8294014-0_FX80_Users_Manual_1983.pdf"
# Bellcore, SR-2275, 1997 : sonnerie et occupation du modem.
doc Bellcore_SR-2275_Issue3_1997.pdf 2360d183380660457f8b7538ca9736ed1dc9d42bb9112b2d5d9790d2d1dba7b4 \
    "https://archive.org/download/BellCore_BellCore_Notes_On_The_Network/BellCore_BellCore_Notes_On_The_Network.pdf"
# UIT-R BR.780-2 : code temporel, pour le MTC.
doc ITU-R_BR.780-2_2005.pdf 2d9da448b280e38ccd6d8c019e3500b8823c58f8a1805f9b995d2686d6f20ec7 \
    "https://www.itu.int/dms_pubrec/itu-r/rec/br/R-REC-BR.780-2-200504-W!!PDF-E.pdf"
# National, AN-858 : bouclages du DP8390.
doc National_AN-858.pdf 035e3d9ac16928b85fbc70753225b450a2ecb03a331c03ec085fe8041d2964df \
    "http://bitsavers.informatik.uni-stuttgart.de/components/national/_appNotes/AN-0858.pdf"
# OpenHCI 1.0a : reset USB de l’ISP1160.
doc OpenHCI_1.0a_1999.pdf 588a27e934e3fd17ade596321d482ffb2269db17576293cd646065abd59f2a98 \
    "https://www.cs.usfca.edu/~cruse/cs698s10/hcir1_0a.pdf"
# Atari, Monitor Summary Specifications, 14 mai 1986 : zones actives des SM124 et SC1224.
doc Atari_Monitor_Summary_1986-05-14.pdf b543f7c754b606f560eca9b0e8c0078911c876dddfb7446fcffa1b746b722d5e \
    "https://archive.org/download/rearc_atari-st-e-tt-toolkit-b1-76-atari-monitor-summary-specifications-1986-05-14/Atari%20ST(E)-TT%20Toolkit%20-%20B1-76%20Atari%20Monitor%20Summary%20Specifications%20(1986-05-14)(Atari)(US).pdf"
# Atari, équations des PAL du Mega STE (Atari HQ Archive #1, TECHDOCS/MSTE/PALS) : U12, U407, UB01, U2, UA03, U11, U904.
doc Atari_MegaSTE_PAL_CCTL.DOC be03e46ee6c7973aeb95d1ea9a9af12cb3c9dad7eedb3965047da1cf4e820822 \
    "https://archive.org/download/atari-hq-archive-1/Atari%20HQ%20Archive%20%231.iso/Documents/Atari/TECHDOCS/MSTE/PALS/CCTL.DOC"
doc Atari_MegaSTE_PAL_CLKCTL16.DOC 5c387199cf795a8f5c448b5d1e87f3aa9b9356efcff1c1b9c117e2539f1a27cb \
    "https://archive.org/download/atari-hq-archive-1/Atari%20HQ%20Archive%20%231.iso/Documents/Atari/TECHDOCS/MSTE/PALS/CLKCTL16.DOC"
doc Atari_MegaSTE_PAL_FPUCTL.DOC e8ba46d3814c160447dcefc0082a3f089acccca89b9308870fab2132ba63e347 \
    "https://archive.org/download/atari-hq-archive-1/Atari%20HQ%20Archive%20%231.iso/Documents/Atari/TECHDOCS/MSTE/PALS/FPUCTL.DOC"
doc Atari_MegaSTE_PAL_RSTBS.DOC 88e66a5971a40a385c70b3229b35e17d8739be05ad069a0a1b6ed591bcc479da \
    "https://archive.org/download/atari-hq-archive-1/Atari%20HQ%20Archive%20%231.iso/Documents/Atari/TECHDOCS/MSTE/PALS/RSTBS.DOC"
doc Atari_MegaSTE_PAL_SCCCTL.DOC ca57650bcd0eda3830453e15446ff3d375d64711db2ed864a45a8afbbb20f37e \
    "https://archive.org/download/atari-hq-archive-1/Atari%20HQ%20Archive%20%231.iso/Documents/Atari/TECHDOCS/MSTE/PALS/SCCCTL.DOC"
doc Atari_MegaSTE_PAL_SYSCTL.DOC ccf64bcf8541cdefd5d0656018092751c95dfef672d446ceba46ef089fe7cde7 \
    "https://archive.org/download/atari-hq-archive-1/Atari%20HQ%20Archive%20%231.iso/Documents/Atari/TECHDOCS/MSTE/PALS/SYSCTL.DOC"
doc Atari_MegaSTE_PAL_VME2.DOC f1c996e736eb9636697f841c588fdc3fdfa542445a4812c0e31955928296e6f9 \
    "https://archive.org/download/atari-hq-archive-1/Atari%20HQ%20Archive%20%231.iso/Documents/Atari/TECHDOCS/MSTE/PALS/VME2.DOC"

# Falcon030 : Toolkit développeur v1.1 (1er févr. 1993), état des ordres de modification (1993).
doc Atari_Falcon030_Toolkit_v1.1_1993-02-01.pdf 312d19df21f764b8dfaf96f49e6283d14a8156cc5d6c652ab5702a7d343599f8 \
    "https://archive.org/download/rear_atarifalcon030toolkitdeveloperdocumentationv1.1_19930201/Atari%20Falcon030%20Toolkit%20-%20Developer%20Documentation%20v1.1%20%281993-02-01%29%28Atari%29%28US%29.pdf"
doc Atari_Falcon030_ECO_Status_1993.pdf e8ce301f8611e5a61d398068665437189f91d15f71700d5bd602a86efc2fd436 \
    https://mikrosk.github.io/clockpatch/ECOSTATX.pdf
# CD-R multi-vitesse : équivalent public du Livre Orange, partie II.
doc ECMA-394_CD-R_2010.pdf a17af0914a55f09fb0a13daa150b1e5d714662e713fa7e0819895aeddc955a50 \
    https://ecma-international.org/wp-content/uploads/ECMA-394_1st_edition_december_2010.pdf

doc ASICs-new.zip 89512ee7d588b60d1ea964e048152a66c04672560c216862ff7e9f797ca06097 \
    https://www.chzsoft.de/asic-web/ASICs-new.zip
if [[ -n "$MISSING" ]]; then
  echo "documents manquants ou d'empreinte inattendue :$MISSING" >&2
  exit 1
fi
# Cette archive Atari épinglée contient des séparateurs DOS dans son répertoire
# central et Unix dans ses en-têtes locaux. Info-ZIP extrait avec avertissement (1).
mkdir -p "$DOCS/asic"
(
    cd "$DOCS/asic"
    unzip -qo ../ASICs-new.zip 2>unzip.log || {
        rc=$?
        if [[ $rc != 1 ]]; then cat unzip.log >&2; exit "$rc"; fi
    }
    for piece in 4081/DWG/pdf/ST4081S.PDF TXL/DWG/SMOD.TXT 4081.ORG/DWG/4081GATE.DOC; do
        [[ -s "Atari_ASICs/ASIC/4081_COMBO/$piece" ]] || { echo "$piece missing" >&2; exit 1; }
    done
    [[ -s Atari_ASICs/ASIC/4051/SIM/4082C.OPF ]] || { echo "4082C.OPF missing" >&2; exit 1; }
)

mkdir -p "$DOCS/Atari_STe_Field_Service_Manual" "$DOCS/techpubs"
unzip -qo "$DOCS/Atari_STe_Field_Service_Manual_images.zip" -d "$DOCS/Atari_STe_Field_Service_Manual"
# L'archive publiée a huit entrées illisibles sur 710 (décalages faux, relevé le 2026-12-26) :
# unzip rend 2. Les pièces citées dans le code, elles, doivent être là.
unzip -qo "$DOCS/Atari_Techpubs_Sparrow.zip" -d "$DOCS/techpubs" 2>"$DOCS/techpubs/unzip.log" || true
chmod -R u+rwX "$DOCS/techpubs"   # l'archive porte des droits sans lecture
for piece in VIDEL.A05 COMBO.A07 COOKBOOK.VTG SDMA.DOC DIAGS/INIT.S DIAGS/VIDEO.S; do
  [[ -s "$DOCS/techpubs/WP/SPARROW/$piece" ]] || { echo "techpubs : $piece manquant" >&2; exit 1; }
done

echo "fx68k   ${FX68K_PIN:0:12}"
echo "MiSTery ${MISTERY_PIN:0:12} (gstmcu $(git -C "$ROOT/extern/mistery/gstmcu" rev-parse --short=12 HEAD))"
echo "MAME    ${MAME_PIN:0:12}"
