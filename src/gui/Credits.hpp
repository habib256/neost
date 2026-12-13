// =============================================================================
//  Credits — les personnes et les projets sur lesquels NeoST repose (fenêtre Thank you).
//
//  Un nom est ici parce qu'un fichier du dépôt ou une page citée dit pourquoi. Ajouter de même : jamais de nom ni de
//  rôle de mémoire. Pour un projet, les auteurs ne sont nommés que si une source du dépôt les nomme.
//    Atari, GEM, MiNT : Wikipedia (Atari ST, Atari TOS, MiNT), lues le 2026-12-13.
//    Mesures et captures : docs/HARDWARE_SOURCES.md. Émulateurs, RTL, composants : README, packaging/licenses,
//    docs/REFERENCE_LADDER.md, en-têtes des sources, extern/hatari/doc/authors.txt. Démos : disks/etalons/demos/README.txt.
//  L'interface sait dessiner le latin étendu (DejaVu Sans).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

struct CreditLine {
    enum Kind { Name, Title, Note, Space } kind;
    const char* text;                       // Name : « Nom|rôle », le rôle est facultatif
};

inline constexpr CreditLine kCredits[] = {
    {CreditLine::Title, "NeoST"},
    {CreditLine::Note,  "an Atari ST, STE, TT and Falcon emulator"},
    {CreditLine::Name,  "Arnaud Verhille"},
    {CreditLine::Space, ""},
    {CreditLine::Note,  "stands on the work of the people below."},
    {CreditLine::Note,  "Thank you."},
    {CreditLine::Space, ""}, {CreditLine::Space, ""},

    {CreditLine::Title, "The machine"},
    {CreditLine::Note,  "\"America, we built it for you\""},
    {CreditLine::Name,  "Shiraz Shivji|led the design of the 520 ST"},
    {CreditLine::Name,  "Jack Tramiel|Atari Corporation"},
    {CreditLine::Name,  "Sam Tramiel|president of Atari"},
    {CreditLine::Name,  "Leonard Tramiel|oversaw the operating system"},
    {CreditLine::Name,  "Digital Research|GEM"},
    {CreditLine::Name,  "Eric Smith|MiNT"},
    {CreditLine::Space, ""}, {CreditLine::Space, ""},

    {CreditLine::Title, "The free system"},
    {CreditLine::Note,  "NeoST starts without any Atari ROM because of them"},
    {CreditLine::Name,  "the EmuTOS team"},
    {CreditLine::Name,  "the FreeMiNT team"},
    {CreditLine::Name,  "Christian Zietz|CoreMark figures, hardware notes"},
    {CreditLine::Name,  "Thorsten Otto|the m68k-atari-mint toolchain"},
    {CreditLine::Space, ""}, {CreditLine::Space, ""},

    {CreditLine::Title, "Emulators that came before"},
    {CreditLine::Note,  "read, compared, and sometimes adapted"},
    {CreditLine::Name,  "Hatari|NeoST's first reference"},
    {CreditLine::Name,  "Thomas Huth|started it"},
    {CreditLine::Name,  "Nicolas Pomar\xC3\xA8" "de|cycles, borders, measurements on real STFs"},
    {CreditLine::Name,  "Eero Tamminen|debugging tools, documentation"},
    {CreditLine::Name,  "Laurent Sallafranque|DSP and Falcon sound"},
    {CreditLine::Name,  "David Savinkoff|YM2149 and LMC1992 models"},
    {CreditLine::Name,  "Jean-Baptiste Berlioz|the first cycle-accurate BLiTTER"},
    {CreditLine::Name,  "the ARAnyM team|DSP56001 core"},
    {CreditLine::Name,  "Russell and Anthony Hayward|Steem"},
    {CreditLine::Name,  "Steven Seagal|Steem SSE, the commented keyboard ROM"},
    {CreditLine::Name,  "Olivier Galibert and the MAME team|IPF images, chip references"},
    {CreditLine::Space, ""}, {CreditLine::Space, ""},

    {CreditLine::Title, "Silicon, read and rebuilt"},
    {CreditLine::Name,  "Jorge Cwik (ijor)|fx68k, the opened Shifter"},
    {CreditLine::Name,  "Till Harbaum|MiST"},
    {CreditLine::Name,  "Gyorgy Szombathelyi|MiSTery, the STE chipset"},
    {CreditLine::Name,  "Tsuyoshi Hasegawa|HD63701 core"},
    {CreditLine::Space, ""}, {CreditLine::Space, ""},

    {CreditLine::Title, "Real machines, measured"},
    {CreditLine::Note,  "the judges NeoST answers to"},
    {CreditLine::Name,  "Anders Eriksson and Dead Hackers Society|the VideoDB, border captures"},
    {CreditLine::Name,  "Troed of Sync|wake-up states, sync scrolling, Closure"},
    {CreditLine::Name,  "Paulo Simoes (ljbk)|HWTST, overscan and hard scrolling"},
    {CreditLine::Name,  "Cyprian|BLiTTER tests and photographs"},
    {CreditLine::Name,  "Gareth Morris (gwEm)|YM2149 volume measurements"},
    {CreditLine::Name,  "Dbug of Defence Force|VibeCoding, filmed on his STE"},
    {CreditLine::Name,  "Buckethead|reports from a real 1040 STe"},
    {CreditLine::Space, ""}, {CreditLine::Space, ""},

    {CreditLine::Title, "Demos that show the way"},
    {CreditLine::Note,  "if a demo runs on the silicon, NeoST has to run it"},
    {CreditLine::Name,  "The Carebears|The Cuddly Demos"},
    {CreditLine::Name,  "Sync|Closure, The LoSTE Screens, what.if.game"},
    {CreditLine::Name,  "1984|No Cooper"},
    {CreditLine::Name,  "Omega|Omega Demo"},
    {CreditLine::Name,  "Light|E605"},
    {CreditLine::Name,  "MCS|Delirious Demos IV"},
    {CreditLine::Name,  "The Rodents|Big Wobble"},
    {CreditLine::Name,  "Delta Force|Punish Your Machine"},
    {CreditLine::Name,  "Equinox|Virtual Escape"},
    {CreditLine::Name,  "ICE|Kryos"},
    {CreditLine::Name,  "Paradox|Pacemaker, Blue Period"},
    {CreditLine::Name,  "Newline|Ika I Compofylla"},
    {CreditLine::Name,  "Checkpoint|Suretrip 49%"},
    {CreditLine::Name,  "Overlanders, ST Connexion, Legacy|Froggies Over The Fence"},
    {CreditLine::Name,  "Bushwackers|Transbeauce 2"},
    {CreditLine::Name,  "Avena, Dune, Mystic Bytes|Falcon030"},
    {CreditLine::Name,  "no-fragments, Fujiology, pouet.net, Demozoo, scene.org|kept them alive"},
    {CreditLine::Space, ""}, {CreditLine::Space, ""},

    {CreditLine::Title, "Inside NeoST"},
    {CreditLine::Name,  "Dirk W. Hoffmann|Moira, the 68000 family"},
    {CreditLine::Name,  "the Munt team|MT-32 and CM-32L"},
    {CreditLine::Name,  "Omar Cornut and contributors|Dear ImGui"},
    {CreditLine::Name,  "the GLFW developers|windows and input"},
    {CreditLine::Name,  "David Reid|miniaudio"},
    {CreditLine::Name,  "Sean Barrett|stb_image"},
    {CreditLine::Name,  "Bernhard Schelling|TinySoundFont"},
    {CreditLine::Name,  "Tim Brechbill|TimGM6mb"},
    {CreditLine::Name,  "Igor Pavlov|LZMA SDK"},
    {CreditLine::Name,  "Font Awesome and DejaVu|icons and letters"},
    {CreditLine::Space, ""}, {CreditLine::Space, ""},

    {CreditLine::Note,  "and to everyone who still switches one on."},
    {CreditLine::Space, ""},
};
