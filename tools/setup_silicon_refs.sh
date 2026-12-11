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
# (Atari y monte le LS5380 de Logic Devices, compatible ; cf. références du manuel TT).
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

echo "fx68k   ${FX68K_PIN:0:12}"
echo "MiSTery ${MISTERY_PIN:0:12} (gstmcu $(git -C "$ROOT/extern/mistery/gstmcu" rev-parse --short=12 HEAD))"
echo "MAME    ${MAME_PIN:0:12}"
