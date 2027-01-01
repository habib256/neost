# =============================================================================
#  NeoST — Émulateur Atari ST "boîte à hack" pédagogique
#  Cible : compilation croisée CachyOS Linux (x86_64) / macOS Silicon (arm64)
#  Pile UI : GLFW3 + OpenGL + Dear ImGui (immediate mode), comme POM1/POM2.
#
#  Architecture : un cœur SANS GUI (neost_core) partagé par tous les frontends :
#    - neost            : fenêtré (GLFW/OpenGL/ImGui/miniaudio)
#    - neost-headless   : sans interface, traces déterministes pour diff MAME
#    - neost-web        : WebAssembly (Emscripten + WebGL), cf. wasm/
#    - APK Android      : SDL2 + GLES2, cf. packaging/android/
#  Plus neost_net (backends réseau hôte, hors cœur) et neost-selftest (logique pure).
#
#  (c) 2026 VERHILLE Arnaud — code généré dans le cadre du projet NeoST.
# =============================================================================
cmake_minimum_required(VERSION 3.20)

project(NeoST
    VERSION 0.8.0
    DESCRIPTION "Emulateur Atari ST orienté transparence matérielle"
    LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_STANDARD 99)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "" FORCE)
endif()

# Windows (MinGW-w64) : off_t y fait 32 bits par défaut, et `(off_t)lba * blockSize`
# (src/io/Acsi.cpp) écrivait sur le mauvais secteur au-delà de 4 Gio — vérifié par un
# static_assert(sizeof(off_t) == 8) en compilation croisée x86_64-w64-mingw32. Avec
# _FILE_OFFSET_BITS=64, off_t passe à 64 bits et fseeko/ftello deviennent
# fseeko64/ftello64. Posé AVANT toute cible : la propriété de répertoire est héritée
# par les sous-répertoires ajoutés ensuite.
if(MINGW)
    add_compile_definitions(_FILE_OFFSET_BITS=64)
endif()

# Cœur libretro SEUL (docs/LIBRETRO.md, « Construction par la chaîne de libretro ») : la
# configuration du buildbot de libretro (.gitlab-ci.yml) et de package_libretro.sh. Rien
# d'autre que neost_core et neost_libretro : ni GUI, GLFW, SDL2 (Android compris), ALSA,
# sockets, exécutables d'essai, ni téléchargement. Implique NEOST_PIC et NEOST_BUILD_LIBRETRO.
option(NEOST_LIBRETRO_ONLY "Ne configurer que le cœur libretro (buildbot de libretro)" OFF)
if(NEOST_LIBRETRO_ONLY)
    # Variables normales : option() les respecte (CMP0077) sans réécrire le cache.
    set(NEOST_PIC ON)
    set(NEOST_BUILD_LIBRETRO ON)
    set(NEOST_WITH_NET OFF)
endif()

# Ressources Windows (MinGW) : manifeste d'application qui passe la page de code du
# processus en UTF-8 (Windows 10 1903+), lié à neost et neost-headless. Raison et
# contenu : packaging/windows/neost.rc.
# Bibliothèque OBJET à part : windres ne reçoit ainsi ni les définitions des cibles
# (NEOST_VERSION="…" et ses guillemets) ni leurs options, et ne compile qu'une fois.
if(MINGW AND NOT NEOST_LIBRETRO_ONLY)
    enable_language(RC)
    add_library(neost_win_rc OBJECT packaging/windows/neost.rc)
    set_source_files_properties(packaging/windows/neost.rc PROPERTIES
        OBJECT_DEPENDS "${CMAKE_SOURCE_DIR}/packaging/windows/neost.manifest")
endif()
# Garder les drapeaux Release fournis par CMake, la toolchain ou l'appelant.
# Écraser CMAKE_CXX_FLAGS_RELEASE ici rendait par exemple
# -DCMAKE_CXX_FLAGS_RELEASE="-O0 -g" totalement inopérant.

# Version affichée par `--version` et par l'« À propos ». Les scripts d'empaquetage
# passent -DNEOST_VERSION_STR=<tag> pour que le binaire livré annonce la MÊME version
# que le nom du paquet : sans cela tous les paquets d'une release 1.2.3 se présentent
# comme la version figée du project() ci-dessus, et aucun rapport de bug utilisateur
# n'est rattachable à une release.
set(NEOST_VERSION_STR "${PROJECT_VERSION}" CACHE STRING "Version affichée par les binaires")

# ⚠ PIÈGE DE CACHE, déjà payé une fois. Étant une variable de CACHE, NEOST_VERSION_STR
# garde À JAMAIS la valeur du PREMIER `cmake -B build` : bumper le project() ci-dessus
# ne change rien, et `--version` ment jusqu'à ce qu'on repasse -D à la main. On mémorise
# donc le PROJECT_VERSION qui a servi de graine ; s'il a changé ET que la valeur en cache
# est toujours cette graine (donc personne ne l'a surchargée), on ré-ensemence.
# Un -DNEOST_VERSION_STR=<tag> explicite diffère de la graine : il est PRÉSERVÉ.
if(NOT NEOST_VERSION_SEED STREQUAL PROJECT_VERSION)
    if(NEOST_VERSION_SEED AND NEOST_VERSION_STR STREQUAL NEOST_VERSION_SEED)
        set(NEOST_VERSION_STR "${PROJECT_VERSION}" CACHE STRING "" FORCE)
        message(STATUS "NeoST: version ré-ensemencée ${NEOST_VERSION_SEED} -> ${PROJECT_VERSION}")
    endif()
    set(NEOST_VERSION_SEED "${PROJECT_VERSION}" CACHE INTERNAL "PROJECT_VERSION ayant ensemencé NEOST_VERSION_STR")
endif()

# Identité de build (commit git + empreinte des modifications + horodatage), regénérée À
# CHAQUE BUILD par cmake/BuildInfo.cmake — le fichier n'est réécrit (donc recompilé) que si
# l'identité change. Liée à neost et neost-headless : `--version` et `hello` l'annoncent.
set(NEOST_BUILD_INFO_CPP "${CMAKE_BINARY_DIR}/build_info.cpp")
execute_process(COMMAND "${CMAKE_COMMAND}" -DSRC_DIR=${CMAKE_SOURCE_DIR}
                        -DOUT=${NEOST_BUILD_INFO_CPP} -P "${CMAKE_SOURCE_DIR}/cmake/BuildInfo.cmake")
add_custom_target(neost_build_info_gen
    COMMAND "${CMAKE_COMMAND}" -DSRC_DIR=${CMAKE_SOURCE_DIR}
            -DOUT=${NEOST_BUILD_INFO_CPP} -P "${CMAKE_SOURCE_DIR}/cmake/BuildInfo.cmake"
    BYPRODUCTS "${NEOST_BUILD_INFO_CPP}"
    COMMENT "NeoST: refreshing build identity" VERBATIM)
add_library(neost_build_info STATIC "${NEOST_BUILD_INFO_CPP}")
target_include_directories(neost_build_info PUBLIC "${CMAKE_SOURCE_DIR}/src")
add_dependencies(neost_build_info neost_build_info_gen)

option(NEOST_WARN_STRICT "Compilation stricte (-Wall -Wextra -Wpedantic)"   ON)
# Réseau hôte : sockets réelles (modem Hayes, anneau MIDI). OFF → aucune socket
# n'est compilée — c'est le cas forcé des cibles WASM et Android, qui n'ont ni
# threads POSIX complets ni intérêt v1.
option(NEOST_WITH_NET "Extensions réseau : sockets hôte (modem Hayes, anneau MIDI)" ON)
if(EMSCRIPTEN OR ANDROID)
    set(NEOST_WITH_NET OFF)
endif()

set(NEOST_STRICT_OPTS "")
if(NEOST_WARN_STRICT)
    set(NEOST_STRICT_OPTS "-Wall;-Wextra;-Wpedantic")
endif()

# =============================================================================
#  Bibliothèque cœur — AUCUNE dépendance GUI (ni GL ni GLFW).
#  Contient la carte mère + le CPU (Moira, cycle-exact) + le traceur.
# =============================================================================
add_library(neost_core STATIC
    src/core/Bus.cpp
    src/core/NatFeats.cpp
    src/core/NfHostFs.cpp
    src/core/NfVdi.cpp
    src/io/Nova.cpp
    src/core/Shifter.cpp
    # A32 : Shifter.cpp portait SIX rôles en 2 917 lignes. Découpé par rôle —
    # la machine à états des bordures et le compteur vidéo ont leur fichier.
    src/core/VideoGlue.cpp
    src/core/VideoCounter.cpp
    src/core/ShifterMixed.cpp
    src/core/YM2149.cpp
    src/core/DmaSound.cpp
    src/core/AudioMix.cpp
    src/core/Crossbar.cpp   # matrice son du Falcon (lot C, hors machine)
    src/core/Videl.cpp      # puce vidéo du Falcon (lot A)
    src/core/Blitter.cpp
    src/core/Machine.cpp
    src/core/EmuFiber.cpp   # coroutine de runFrame (instruction garée, blit HOG)
    src/core/Rewind.cpp
    src/core/Tracer.cpp
    src/core/HeatMap.cpp      # carte de chaleur des accès mémoire (observation, hors état)
    src/core/HeatMapView.cpp  # carte de chaleur : dessin (niveaux, réduction, palette, disposition)
    src/core/Symbols.cpp
    src/io/Mfp.cpp
    src/io/Ikbd.cpp
    src/io/IkbdMcu.cpp
    src/io/Hd6301.cpp
    src/io/Fdc.cpp
    src/io/StxImage.cpp
    src/io/WrittenTrack.cpp
    src/io/IpfImage.cpp
    src/io/ScpImage.cpp src/io/KryoFlux.cpp
    src/io/Rtc.cpp
    src/io/FalconNvram.cpp
    src/io/TtRtc.cpp
    src/io/MidiAcia.cpp
    src/io/Fpu.cpp
    src/io/Dsp56001.cpp src/io/Dsp56001Ops.cpp src/io/Dsp56001Disasm.cpp src/io/Dsp56001Sci.cpp  # DSP du Falcon (cœur hors machine, lot B1)
    src/io/GemdosHd.cpp
    src/io/GemdosContent.cpp # contenu des fichiers ouverts par l'invité (garde des états)
    src/io/Acsi.cpp
    src/io/ImageUndo.cpp     # journal d'annulation des images de disque dur (Step Back)
    src/io/Ncr5380.cpp
    src/io/TtScsi.cpp
    src/io/FalconIde.cpp     # port IDE du Falcon030 (unités ATA, lot D)
    src/io/CdRom.cpp         # lecteur de CD-ROM MMC (ATAPI de l'IDE, cible SCSI)
    src/io/EscpPrinter.cpp   # imprimante matricielle ESC/P 9 aiguilles (Epson FX-80)
    src/io/CdImage.cpp       # image de disque compact (.iso, .cue/.bin/.wav : pistes, sessions)
    src/io/Scc.cpp
    src/io/MediaScan.cpp src/io/CompDisks.cpp
    src/io/FloppyCatalog.cpp  # catalogue d'une disquette, programme à lancer
    src/io/Ne2000.cpp
    src/io/UltraSatan.cpp
    src/io/Isp1160.cpp
    src/io/UsbDevice.cpp
    src/io/CartridgeKey.cpp
    src/io/PortDevices.cpp
    src/io/DongleTable.cpp
    src/core/Framing.cpp
    src/core/TosChoice.cpp src/core/TosLanguage.cpp src/core/FirmwareCatalog.cpp src/core/EmulationLevels.cpp    # TOS assorti à la machine choisie (page Machine)
    src/core/MachinePresets.cpp  # modèles vendus (barre d'outils, page web)
    src/core/BitmapView.cpp   # explorateur de bitmaps : RAM en plans ST → ARGB
    src/core/PaintModel.cpp   # éditeur de dessin : pixels posés en RAM, annuler et rétablir
    src/core/DebugReport.cpp  # vues texte du débogueur (68030, PMMU, FPU, puces TT/Falcon)
    src/core/DisasmNav.cpp    # débogueur : remonter le listing 68000/68030, vue centrée sur le PC
    src/core/BreakList.cpp src/core/WatchList.cpp src/core/M68kOperand.cpp   # débogueur : liste des points d'arrêt, Watch, opérandes
    src/core/DebugLaunch.cpp  # bureau : --break, --load (adresses, symboles, injection en RAM)
    src/core/BeamInspect.cpp  # inspecteur du faisceau : pixel ↔ faisceau, lignes, écritures
    src/core/DebugExpr.cpp    # débogueur : expressions (registres, symboles, [lecture])
    src/core/M68kAsm.cpp      # débogueur : assembleur d'une ligne 68000 (« Assemble here... »)
    src/core/Profiler.cpp     # débogueur : profileur (cycles et exécutions par adresse, observation)
    src/core/StepBack.cpp     # débogueur : revenir d'une instruction (ancrages et rejeu)
    src/core/ElfDebug.cpp     # débogueur : symboles et lignes DWARF d'un ELF 68000
    src/util/HostPath.cpp
    src/util/HostFile.cpp    # réécriture atomique d'un fichier de l'utilisateur (.msa, .wd1772)
    src/util/Utf8Io.cpp      # ouvertures de fichiers par chemin UTF-8 (Windows : API larges)
    src/util/Env.cpp         # porte des variables d'environnement (remplacée dans le module libretro)
    src/util/Crc32.cpp        # CRC des save-states (matériel ARMv8 ou découpage par 8)
    src/util/AviWriter.cpp    # AVI MJPEG et PCM (gui/VideoRecorder)
    src/util/Png.cpp          # encodeur PNG autonome (export de la carte de chaleur)
    src/util/Archive.cpp      # .zip, .7z et .gz lus sans bibliothèque système
    src/util/ArchiveDisks.cpp # leurs disquettes extraites une fois (GUI, borne)
    src/audio/DriveSoundMix.cpp  # bruits du lecteur en PCM (frontends à un seul flux)
    src/util/Log.cpp          # puits des journaux du cœur (stderr, ou libretro)
    src/util/ConfigPath.cpp   # A36 : où vit neost.cfg (règle testable)
    src/util/WorkstationStarter.cpp  # Workstation installée depuis le disque de départ du paquet
    src/util/RomProbe.cpp     # TOS ou disquette ? (argument positionnel du GUI, testable)
    src/gui/AppConfig.cpp)

# Moira et Cpu68k.cpp (qui inclut Moira.h) exigent C++20 (std::rotr/rotl,
# std::map::contains) ; le reste du cœur reste en C++17. Bibliothèque OBJET à part, pour
# demander la norme par CXX_STANDARD (CMake écrit l'option du compilateur : -std=c++20,
# -std=c++2a pour GCC 9, /std:c++20 pour MSVC) au lieu d'un « -std=c++20 » en dur. Ses
# objets entrent dans l'archive neost_core ; elle reçoit les mêmes définitions, chemins
# et options que le cœur (expressions $<TARGET_PROPERTY:neost_core,…>), donc le même code.
add_library(neost_moira OBJECT)
set_target_properties(neost_moira PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
target_include_directories(neost_moira PRIVATE $<TARGET_PROPERTY:neost_core,INCLUDE_DIRECTORIES>)
target_compile_definitions(neost_moira PRIVATE $<TARGET_PROPERTY:neost_core,COMPILE_DEFINITIONS>)
target_compile_options(neost_moira PRIVATE $<TARGET_PROPERTY:neost_core,COMPILE_OPTIONS>)
target_sources(neost_core PRIVATE $<TARGET_OBJECTS:neost_moira>)

set_source_files_properties(src/core/NatFeats.cpp PROPERTIES COMPILE_DEFINITIONS "NEOST_VERSION=\"${NEOST_VERSION_STR}\"")
target_include_directories(neost_core PUBLIC "${CMAKE_SOURCE_DIR}/src")
# stb_image (domaine public) : son décodeur deflate sert util/Archive.cpp.
target_include_directories(neost_core PRIVATE "${CMAKE_SOURCE_DIR}/extern/stb")
# Décodeur 7z du SDK LZMA (extern/lzma, 7-Zip 24.09, domaine public ; cf. son
# NEOST_VENDOR.md) : sert util/Archive.cpp. Décodage seul, PPMd compris, sans
# assembleur ni fil. Compilé dans neost_core : il hérite du PIC et de la visibilité
# cachée du module libretro.
set(NEOST_LZMA_SOURCES
    extern/lzma/7zAlloc.c extern/lzma/7zArcIn.c extern/lzma/7zBuf.c extern/lzma/7zCrc.c
    extern/lzma/7zCrcOpt.c extern/lzma/7zDec.c extern/lzma/7zStream.c extern/lzma/Bcj2.c
    extern/lzma/Bra.c extern/lzma/Bra86.c extern/lzma/BraIA64.c extern/lzma/CpuArch.c
    extern/lzma/Delta.c extern/lzma/Lzma2Dec.c extern/lzma/LzmaDec.c extern/lzma/Ppmd7.c
    extern/lzma/Ppmd7Dec.c)
target_sources(neost_core PRIVATE ${NEOST_LZMA_SOURCES})
set_source_files_properties(${NEOST_LZMA_SOURCES} PROPERTIES
    COMPILE_DEFINITIONS "Z7_PPMD_SUPPORT;Z7_EXTRACT_ONLY")
target_include_directories(neost_core PRIVATE "${CMAKE_SOURCE_DIR}/extern/lzma")

# Coroutine de runFrame (core/EmuFiber) : Android et les builds ASan prennent le
# dorsal « fil dédié » (pthread). NEOST_EMUFIBER_THREAD le force sur un bureau, pour
# vérifier sous Linux et macOS le dorsal qu'Android embarque.
option(NEOST_EMUFIBER_THREAD "Coroutine de runFrame sur un fil dédié (dorsal Android)" OFF)
if(NEOST_EMUFIBER_THREAD)
    set_property(SOURCE src/core/EmuFiber.cpp APPEND PROPERTY COMPILE_DEFINITIONS EMUFIBER_FORCE_THREAD=1)
endif()
if(NOT EMSCRIPTEN AND NOT WIN32)
    find_package(Threads REQUIRED)
    target_link_libraries(neost_core PUBLIC Threads::Threads)
    target_link_libraries(neost_moira PRIVATE Threads::Threads)
endif()

# Cœur en code indépendant de la position : la condition pour le lier dans une
# bibliothèque PARTAGÉE (cœur libretro .so/.dylib/.dll, docs/LIBRETRO.md). OFF par
# défaut : les exécutables n'en ont pas besoin. Avec, neost-shared-probe en fait la
# preuve : une bibliothèque partagée qui construit une Machine, joue une trame et
# sérialise un état autonome, liée SANS symbole non résolu, puis appelée par
# neost-shared-probe-run (job « Réseau hôte désactivé » de la CI, sous Linux x86_64,
# là où un cœur non PIC refuse de se lier).
option(NEOST_PIC "neost_core en code indépendant de la position (bibliothèques partagées)" OFF)
if(NEOST_PIC)
    # Visibilité cachée : la bibliothèque partagée n'exporte que ce qu'elle déclare
    # (les retro_* d'un cœur libretro), pas les milliers de symboles C++ du cœur.
    set_target_properties(neost_core neost_moira PROPERTIES POSITION_INDEPENDENT_CODE ON
        CXX_VISIBILITY_PRESET hidden C_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON)
    if(NOT NEOST_LIBRETRO_ONLY)
        add_library(neost-shared-probe SHARED tests/shared_probe.cpp)
        target_link_libraries(neost-shared-probe PRIVATE neost_core)
        set_target_properties(neost-shared-probe PROPERTIES
            CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON)
        if(NOT APPLE AND NOT WIN32)
            target_link_options(neost-shared-probe PRIVATE "-Wl,--no-undefined")
        endif()
        add_executable(neost-shared-probe-run tests/shared_probe_run.cpp)
        target_link_libraries(neost-shared-probe-run PRIVATE neost-shared-probe)
    endif()
endif()
# Cœur libretro (docs/LIBRETRO.md) : un cinquième frontend, adaptateur seul
# (src/libretro/). Exige le cœur PIC. Le module n'exporte que les retro_* (visibilité
# cachée, script de version sous ELF) ; son .info est recopié à côté.
option(NEOST_BUILD_LIBRETRO "Cœur libretro neost_libretro (exige NEOST_PIC)" OFF)
if(NEOST_BUILD_LIBRETRO)
    if(NOT NEOST_PIC)
        message(FATAL_ERROR "NEOST_BUILD_LIBRETRO exige -DNEOST_PIC=ON")
    endif()
    # EnvGate.cpp remplace util/Env.cpp de l'archive : les verrous NEOST_* du cœur sont
    # ignorés dans le module (netplay déterministe), sauf NEOST_LIBRETRO_ENV=1 (util/Env.hpp).
    add_library(neost_libretro SHARED src/libretro/neost_libretro.cpp src/libretro/Osk.cpp src/libretro/InputMap.cpp
        src/libretro/Cheats.cpp src/libretro/Aspect.cpp src/libretro/PlayerOptions.cpp src/libretro/EnvGate.cpp)
    target_link_libraries(neost_libretro PRIVATE neost_core)
    # Optimisation à l'édition de liens : le buildbot de libretro compile sans profil (PGO), et le chemin par
    # accès bus traverse Moira, Cpu68k, Bus et Scheduler. Mêmes images et mêmes états (docs/PERFORMANCE.md).
    # Une chaîne qui ne la sait pas faire bâtit le module sans elle. Un -flto déjà demandé (PGO) garde la main.
    # Par défaut avec Clang (macOS, iOS, tvOS, Android) et GCC sous Linux ; MinGW reste à essayer.
    set(NEOST_LTO_DEFAULT OFF)
    if((CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND NOT EMSCRIPTEN) OR (CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND NOT WIN32))
        set(NEOST_LTO_DEFAULT ON)
    endif()
    option(NEOST_LIBRETRO_LTO "Module libretro : optimisation à l'édition de liens" ${NEOST_LTO_DEFAULT})
    if(NEOST_LIBRETRO_LTO AND NOT "${CMAKE_CXX_FLAGS}" MATCHES "-flto|-fsanitize|-fprofile")
        include(CheckIPOSupported)
        check_ipo_supported(RESULT NEOST_LTO_OK OUTPUT NEOST_LTO_WHY LANGUAGES CXX)
        if(NEOST_LTO_OK)
            set_target_properties(neost_core neost_moira neost_libretro PROPERTIES
                INTERPROCEDURAL_OPTIMIZATION_RELEASE ON INTERPROCEDURAL_OPTIMIZATION_RELWITHDEBINFO ON)
        else()
            message(STATUS "Module libretro sans optimisation à l'édition de liens : ${NEOST_LTO_WHY}")
        endif()
    endif()
    # Profils d'entrée par jeu (data/libretro/input_profiles.txt), compilés dans le module
    # en chaîne brute : le cœur n'a pas d'autre fichier à livrer. Réécrit seulement s'il
    # change (configure_file), pour ne pas recompiler InputMap.cpp à chaque configuration.
    file(READ data/libretro/input_profiles.txt NEOST_INPUT_PROFILES)
    file(WRITE "${CMAKE_BINARY_DIR}/generated/libretro_generated/InputProfiles.inc.tmp"
        "R\"NEOSTPROFILES(${NEOST_INPUT_PROFILES})NEOSTPROFILES\"\n")
    configure_file("${CMAKE_BINARY_DIR}/generated/libretro_generated/InputProfiles.inc.tmp"
        "${CMAKE_BINARY_DIR}/generated/libretro_generated/InputProfiles.inc" COPYONLY)
    set(NEOST_EMBEDDED_TOS "${CMAKE_BINARY_DIR}/generated/libretro_generated/EmuTos.inc")
    add_custom_command(OUTPUT "${NEOST_EMBEDDED_TOS}"
        COMMAND "${CMAKE_COMMAND}" "-DROM_DIR=${CMAKE_CURRENT_SOURCE_DIR}/roms"
                "-DOUTPUT=${NEOST_EMBEDDED_TOS}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedEmuTOS.cmake"
        DEPENDS cmake/EmbedEmuTOS.cmake roms/etos192uk.img roms/etos256uk.img roms/etos512us.img
        VERBATIM)
    target_sources(neost_libretro PRIVATE "${NEOST_EMBEDDED_TOS}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS data/libretro/input_profiles.txt)
    target_include_directories(neost_libretro PRIVATE "${CMAKE_BINARY_DIR}/generated")
    target_compile_definitions(neost_libretro PRIVATE NEOST_VERSION_STR="${NEOST_VERSION_STR}")
    target_compile_options(neost_libretro PRIVATE ${NEOST_STRICT_OPTS})
    set_target_properties(neost_libretro PROPERTIES PREFIX "" OUTPUT_NAME neost_libretro
        CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON)
    if(APPLE)
        # Pendant de link.T pour ld64 : sans lui, la tranche x86_64 d'un module universel
        # exporte en plus les typeinfo de std::function (libc++), 19 symboles.
        target_link_options(neost_libretro PRIVATE
            "-Wl,-exported_symbols_list,${CMAKE_SOURCE_DIR}/src/libretro/exports.apple")
        set_property(TARGET neost_libretro APPEND PROPERTY LINK_DEPENDS
            "${CMAKE_SOURCE_DIR}/src/libretro/exports.apple")
    elseif(WIN32)
        # Une DLL que RetroArch charge seule : libgcc, libstdc++ et winpthread liés en
        # statique, comme le paquet Windows (packaging/windows/build_mingw.sh).
        if(MINGW)
            target_link_options(neost_libretro PRIVATE -static -static-libgcc -static-libstdc++)
        endif()
    else()
        target_link_options(neost_libretro PRIVATE
            "-Wl,--version-script=${CMAKE_SOURCE_DIR}/src/libretro/link.T" "-Wl,--no-undefined")
        # Image Linux du buildbot de libretro (.gitlab-ci.yml) : GCC 14 d'un dépôt tiers sur
        # Ubuntu 18.04, dont la libstdc++ manque à la plupart des hôtes. Liée dans le module,
        # elle reste cachée par link.T (seuls les retro_* sont exportés).
        option(NEOST_STATIC_LIBSTDCXX "Module libretro : libstdc++ et libgcc liées en statique" OFF)
        if(NEOST_STATIC_LIBSTDCXX AND NOT ANDROID)
            target_link_options(neost_libretro PRIVATE -static-libstdc++ -static-libgcc)
        endif()
        if(ANDROID)
            # Android 15+ peut utiliser des pages mémoire de 16 Kio.
            target_link_options(neost_libretro PRIVATE
                "-Wl,-z,max-page-size=16384" "-Wl,-z,common-page-size=16384")
        endif()
    endif()
    # Le .info à côté du module, sa version d'affichage prise à NEOST_VERSION_STR (la
    # source porte la version du project(), tools/check_libretro_info.py y veille).
    file(READ src/libretro/neost_libretro.info NEOST_LIBRETRO_INFO)
    string(REGEX REPLACE "display_version = \"[^\"]*\"" "display_version = \"${NEOST_VERSION_STR}\""
        NEOST_LIBRETRO_INFO "${NEOST_LIBRETRO_INFO}")
    file(WRITE "${CMAKE_BINARY_DIR}/neost_libretro.info" "${NEOST_LIBRETRO_INFO}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS src/libretro/neost_libretro.info)
endif()
# (Cpu68k.cpp est traité à part : il inclut l'en-tête tiers Moira.h → C++20 sans
#  -Wpedantic strict, cf. le bloc Moira plus bas.)
set_source_files_properties(
    src/io/UsbDevice.cpp
    src/core/NatFeats.cpp src/core/NfVdi.cpp src/core/NfHostFs.cpp src/io/Nova.cpp
    src/core/Bus.cpp src/core/Shifter.cpp src/core/VideoGlue.cpp
    src/io/FalconNvram.cpp src/io/TtRtc.cpp
    src/core/VideoCounter.cpp src/core/ShifterMixed.cpp src/core/YM2149.cpp src/core/DmaSound.cpp src/core/Crossbar.cpp src/core/Videl.cpp
    src/core/Blitter.cpp
    src/core/Machine.cpp src/core/EmuFiber.cpp src/core/Rewind.cpp src/core/Tracer.cpp src/core/Symbols.cpp src/io/Mfp.cpp src/io/Ikbd.cpp src/io/IkbdMcu.cpp src/io/Hd6301.cpp src/io/Fdc.cpp src/io/StxImage.cpp src/io/WrittenTrack.cpp src/io/IpfImage.cpp src/io/ScpImage.cpp src/io/KryoFlux.cpp src/io/Rtc.cpp src/io/MidiAcia.cpp src/io/Fpu.cpp src/io/GemdosHd.cpp src/io/GemdosContent.cpp src/io/Acsi.cpp src/io/ImageUndo.cpp src/io/Ncr5380.cpp src/io/TtScsi.cpp src/io/FalconIde.cpp src/io/CdRom.cpp src/io/CdImage.cpp src/io/EscpPrinter.cpp src/io/Scc.cpp src/io/MediaScan.cpp src/io/CompDisks.cpp src/io/FloppyCatalog.cpp src/audio/DriveSoundMix.cpp src/io/Ne2000.cpp src/io/UltraSatan.cpp src/io/Isp1160.cpp src/io/CartridgeKey.cpp src/io/PortDevices.cpp src/io/DongleTable.cpp src/core/Framing.cpp src/core/TosChoice.cpp src/core/TosLanguage.cpp src/core/MachinePresets.cpp src/core/BitmapView.cpp src/core/PaintModel.cpp src/core/HeatMapView.cpp src/util/HostPath.cpp src/util/HostFile.cpp src/util/Utf8Io.cpp src/util/Env.cpp src/util/Crc32.cpp src/util/Png.cpp src/util/AviWriter.cpp src/util/ArchiveDisks.cpp src/util/Log.cpp src/util/ConfigPath.cpp src/util/RomProbe.cpp src/gui/AppConfig.cpp src/core/DebugReport.cpp src/core/DisasmNav.cpp src/core/BreakList.cpp src/core/WatchList.cpp src/core/M68kOperand.cpp src/core/DebugLaunch.cpp src/core/BeamInspect.cpp src/core/DebugExpr.cpp src/core/M68kAsm.cpp src/core/Profiler.cpp src/core/StepBack.cpp src/core/ElfDebug.cpp
    PROPERTIES COMPILE_OPTIONS "${NEOST_STRICT_OPTS}")

# =============================================================================
#  neost_net — couche réseau hôte (HORS cœur : c'est ici que vivent sockets et
#  threads). Toujours bâtie ; les sources à sockets n'entrent que si
#  NEOST_WITH_NET.
# =============================================================================
add_library(neost_net STATIC src/net/NatBackend.cpp)
target_link_libraries(neost_net PUBLIC neost_core)

# NAT de NeoST (issu de POM2) : aucune dépendance libslirp/GLib, uniquement les API système.
if(NEOST_WITH_NET)
    set(NEOST_NAT_DIR "${CMAKE_SOURCE_DIR}/extern/nat")
    add_library(neost_nat STATIC
        ${NEOST_NAT_DIR}/BuiltinNatBackend.cpp ${NEOST_NAT_DIR}/NatPacket.cpp
        ${NEOST_NAT_DIR}/NatDhcp.cpp ${NEOST_NAT_DIR}/NatDns.cpp ${NEOST_NAT_DIR}/NatAllowlist.cpp
        ${NEOST_NAT_DIR}/NatUdp.cpp ${NEOST_NAT_DIR}/NatTcp.cpp
        ${NEOST_NAT_DIR}/NatHostSockets.cpp ${NEOST_NAT_DIR}/W5100NameResolver.cpp)
    target_include_directories(neost_nat PUBLIC "${NEOST_NAT_DIR}")
    target_compile_definitions(neost_nat PUBLIC NEOST_WITH_NET=1)
    find_package(Threads REQUIRED)
    target_link_libraries(neost_nat PUBLIC Threads::Threads)
    if(WIN32)
        target_link_libraries(neost_nat PUBLIC ws2_32 iphlpapi)
    else()
        target_link_libraries(neost_nat PUBLIC resolv)
    endif()
    target_link_libraries(neost_net PRIVATE neost_nat)
    add_executable(neost-nat-test ${NEOST_NAT_DIR}/tests/builtin_nat_test.cpp)
    target_link_libraries(neost-nat-test PRIVATE neost_nat)
    add_executable(neost-resolver-test ${NEOST_NAT_DIR}/tests/w5100_name_resolver_test.cpp)
    target_link_libraries(neost-resolver-test PRIVATE neost_nat)
    # Le test importé place aussi des appels dans assert() : actifs en Release.
    if(MSVC)
        target_compile_options(neost-resolver-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(neost-resolver-test PRIVATE -UNDEBUG)
    endif()
    add_executable(neost-nat-adapter-test tests/nat_backend_test.cpp)
    target_link_libraries(neost-nat-adapter-test PRIVATE neost_net neost_nat)
endif()
set(NEOST_NET_SRC)
if(NEOST_WITH_NET)
    target_sources(neost_net PRIVATE src/net/Socket.cpp
                                     src/net/HayesModem.cpp src/net/MidiRing.cpp)
    list(APPEND NEOST_NET_SRC src/net/Socket.cpp
                              src/net/HayesModem.cpp src/net/MidiRing.cpp)
    target_compile_definitions(neost_net PUBLIC NEOST_WITH_NET=1)
    find_package(Threads QUIET)
    if(Threads_FOUND)
        target_link_libraries(neost_net PUBLIC Threads::Threads)
    endif()
    if(WIN32)
        target_link_libraries(neost_net PUBLIC ws2_32)
    endif()
endif()
set_source_files_properties(${NEOST_NET_SRC}
    PROPERTIES COMPILE_OPTIONS "${NEOST_STRICT_OPTS}")
# Anneau MIDI (extension NeoST) : 20 octets par UDP sur 127.0.0.1, rendus dans l'ordre
# par l'ACIA MIDI au rythme du baud. Lancé par le palier fast (tools/run_all.py,
# étapes réseau) ; sans sockets hôte (NEOST_WITH_NET=OFF), il n'existe pas.
if(NEOST_WITH_NET)
    add_executable(neost-midi-ring-test tests/midi_ring_logic.cpp)
    target_link_libraries(neost-midi-ring-test PRIVATE neost_net)
    # Modem Hayes : ATDT asynchrone, DTR (&D), abandon de numérotation, reset du PSG,
    # contre un écouteur TCP sur 127.0.0.1.
    add_executable(neost-modem-test tests/hayes_modem_logic.cpp)
    target_link_libraries(neost-modem-test PRIVATE neost_net)
endif()

# --- Moira (cœur 68000 cycle-exact, MIT) — SEUL cœur CPU de NeoST ------------
# Vendorisé (plus un sous-module) car NeoST patche Moira — cf. extern/moira/NEOST_VENDOR.md.
# Upstream : https://github.com/dirkwhoffmann/Moira
# L'ancien cœur Musashi (rapide mais NON cycle-exact) a été retiré : Moira est
# désormais le seul cœur 68000, et il est REQUIS pour bâtir NeoST.
# Moira nécessite C++20 : ses sources ET Cpu68k.cpp vont dans neost_moira (cf. plus haut).
set(MOIRA_SRC_DIR "${CMAKE_SOURCE_DIR}/extern/moira/Moira")
set(MOIRA_BUILD_DIR "${CMAKE_BINARY_DIR}/generated/moira/Moira")
if(EXISTS "${MOIRA_SRC_DIR}/Moira.cpp")
    # Garder dans l'archive neost_core tous les objets du cœur, y compris les
    # sous-dossiers Cache/FPU/MMU. Les outils de diagnostic consultent cette copie.
    file(GLOB_RECURSE _moira_files CONFIGURE_DEPENDS RELATIVE "${MOIRA_SRC_DIR}"
        "${MOIRA_SRC_DIR}/*.h" "${MOIRA_SRC_DIR}/*.cpp")
    set(_moira_sources)
    foreach(_file IN LISTS _moira_files)
        configure_file("${MOIRA_SRC_DIR}/${_file}" "${MOIRA_BUILD_DIR}/${_file}" COPYONLY)
        if(_file MATCHES "[.]cpp$")
            list(APPEND _moira_sources "${MOIRA_BUILD_DIR}/${_file}")
        endif()
    endforeach()
    target_sources(neost_moira PRIVATE ${_moira_sources} src/core/Cpu68k.cpp)
    target_include_directories(neost_core PUBLIC "${MOIRA_BUILD_DIR}")
    # Les délégués de bus et d'instruction ainsi que la classe dérivée doivent
    # voir les mêmes options que les trois unités de décodage. DEFAULT est le
    # profil de compatibilité natif du Moira officiel.
    target_compile_definitions(neost_core PUBLIC NEOST_HAS_MOIRA=1
        MOIRA_PRECISE_TIMING=true MOIRA_EMULATE_ADDRESS_ERROR=true MOIRA_WILL_EXECUTE=true)
    # C++20 : par la bibliothèque objet neost_moira (plus haut). Cpu68k.cpp inclut Moira.h
    # (en-tête tiers) : compilé sans -Wpedantic strict.
else()
    message(FATAL_ERROR
        "Moira introuvable (extern/moira/Moira) — c'est le SEUL cœur 68000 de NeoST et il est requis. "
        "Moira est vendorisé (cf. extern/moira/NEOST_VENDOR.md) : restaurez-le depuis l'historique Git "
        "(git checkout -- extern/moira) ou réclonez le dépôt NeoST.")
endif()

if(NEOST_LIBRETRO_ONLY)
    return()   # cœur libretro seul : aucune autre cible (cf. l'option plus haut)
endif()

# =============================================================================
#  neost-headless — sans interface, pour les traces comparables à MAME.
# =============================================================================
# ALSA (Linux) : port MIDI VIRTUEL « NeoST MIDI OUT » auquel n'importe quel synthé
# logiciel s'abonne (FluidSynth, Qsynth, un DAW, un expandeur matériel). C'est
# l'équivalent du port CoreMIDI de macOS — sans lui, la sortie MIDI de l'ACIA
# n'atteignait RIEN sous Linux, et l'interface proposait une case morte.
# Optionnel : sans libasound, le port reste simplement indisponible.
if(UNIX AND NOT APPLE)
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(ALSA QUIET alsa)
    endif()
    if(ALSA_FOUND)
        message(STATUS "NeoST: ALSA ${ALSA_VERSION} trouvée — port MIDI virtuel disponible")
    else()
        message(STATUS "NeoST: ALSA absente — pas de port MIDI virtuel (paquet libasound2-dev)")
    endif()
endif()

# MidiInHost (et LUI SEUL des deux ponts MIDI hôtes) : --midi-in-device fait entrer
# un appareil réel dans le MIDI IN du ST. Le pendant sortant reste hors du headless —
# --midi-dump capture déjà ce que le ST émet, sans dépendre du matériel branché, et
# lier MidiOutHost tirerait AudioToolbox (synthé GM) dans une cible qui n'a pas d'audio.
add_executable(neost-headless src/headless/main_headless.cpp src/audio/MidiInHost.cpp src/headless/Server.cpp)
if(MINGW)
    target_sources(neost-headless PRIVATE $<TARGET_OBJECTS:neost_win_rc>)
endif()
if(NEOST_WITH_NET)
    target_sources(neost-headless PRIVATE src/headless/TtLan.cpp)
    # Tout binaire réclamé par le palier fast (tools/run_all.py) doit être ici : la CI ne
    # bâtit que des cibles nommées, et un oubli sort en « Build requis » (neost-modem-test,
    # 2026-11-11).
    add_dependencies(neost-headless neost-nat-test neost-resolver-test neost-nat-adapter-test
                     neost-midi-ring-test neost-modem-test)
endif()
target_link_libraries(neost-headless PRIVATE neost_net)  # neost_core via neost_net (PUBLIC)
if(APPLE)
    target_link_libraries(neost-headless PRIVATE "-framework CoreFoundation" "-framework CoreMIDI")
endif()
if(ALSA_FOUND)
    target_compile_definitions(neost-headless PRIVATE NEOST_MIDI_ALSA=1)
    target_include_directories(neost-headless PRIVATE ${ALSA_INCLUDE_DIRS})
    target_link_libraries(neost-headless PRIVATE ${ALSA_LINK_LIBRARIES})
endif()
# winmm (Windows) : appareils MIDI hôtes réels, donc --midi-list et --midi-in-device
# vivants. Rien à détecter — winmm fait partie de Windows depuis toujours.
if(WIN32)
    target_compile_definitions(neost-headless PRIVATE NEOST_MIDI_WINMM=1)
    target_link_libraries(neost-headless PRIVATE winmm)
endif()
target_compile_definitions(neost-headless PRIVATE NEOST_VERSION="${NEOST_VERSION_STR}")
target_link_libraries(neost-headless PRIVATE neost_build_info)
set_source_files_properties(src/headless/main_headless.cpp src/headless/Server.cpp
    PROPERTIES COMPILE_OPTIONS "${NEOST_STRICT_OPTS}")

# =============================================================================
#  neost-selftest — auto-test de la LOGIQUE PURE (chemins hôte, parseurs, formats).
#
#  Le pendant des auto-tests du headless pour tout ce qui n'a besoin NI de machine
#  NI de ROM. Bâti par défaut (pas EXCLUDE_FROM_ALL) et lancé par le palier `fast`
#  de tools/run_all.py : sans cela il pourrirait, comme tout test qu'aucun script
#  n'exécute. Ne dépend que de neost_core.
#
#  ⚠ Il exerce la sémantique de chemins WINDOWS depuis n'importe quelle plateforme
#  (hostpath::Style est un paramètre d'exécution) : c'est la seule façon d'attraper
#  sur un Mac ou une CI Linux la classe de bugs de l'issue #37.
# =============================================================================
# MidiInHost y entre pour son TAMPON DE GIGUE : le drainage vers l'ACIA (n'injecter
# que ce que le 6850 accepte, perdre le NEUF en saturation) est de la logique pure,
# testable sans le moindre appareil branché — et c'est précisément la partie qui
# casse silencieusement, un débordement de 6850 mangeant le statut d'un message.
# GmSynth y entre pour sa TABLE DE VÉRITÉ (banque livrée roms/gm + datation au
# cycle du rendu) : c'est le garde du synthé GM intégré des plateformes non-macOS.
# AppConfig y entre pour son ÉCRITURE : `writeConfigAtomic` est la seule partie de
# la chaîne neost.cfg qui touche le disque, et c'est là que le défaut d'A12 s'est
# logé (le dossier de destination n'était jamais créé) alors que la règle PURE
# d'A36, elle, était testée. Le fichier ne dépend pas d'ImGui — il compile tel quel
# contre neost_core.
# StKeysSymbolic y entre pour les TABLES CLAVIER PAR PAYS du TOS (caractère hôte →
# scancode ST) : sans GLFW, séparé de StKeys.cpp à cette fin.
add_executable(neost-selftest tests/selftest_logic.cpp
    tests/nova_logic.cpp tests/natfeats_logic.cpp tests/nfvdi_logic.cpp tests/nfhostfs_logic.cpp
    tests/libretro_frontier_logic.cpp tests/selftest_scc.cpp tests/scc_serial_logic.cpp
    tests/scc_rx_fifo_logic.cpp tests/ikbd_cpu_serial_logic.cpp
    tests/midi_serial_logic.cpp tests/ikbd_acia_format_logic.cpp
    tests/machine_midi_logic.cpp tests/mfp_serial_logic.cpp
    tests/midi_rx_logic.cpp tests/mfp_rx_timing_logic.cpp tests/scc_async_logic.cpp
    tests/mfp_tx_logic.cpp tests/midi_rx_phase_logic.cpp tests/scc_auto_enables_logic.cpp
    tests/machine_mfp_tx_logic.cpp tests/mfp_pulse_logic.cpp
    tests/mfp_clock_logic.cpp tests/midi_break_logic.cpp tests/scc_rts_logic.cpp
    tests/scc_sync_logic.cpp
    tests/ikbd_mouse_monitor_logic.cpp
    tests/mfp_rx_format_logic.cpp tests/midi_tx_format_logic.cpp tests/scc_tx_format_logic.cpp
    tests/scc_tx_enable_logic.cpp
    tests/mfp_rx_enable_logic.cpp tests/ikbd_pause_logic.cpp
    tests/mfp_usart_control_logic.cpp
    tests/scc_break_logic.cpp tests/ikbd_output_capacity_logic.cpp
    tests/scc_clock_logic.cpp tests/mfp_turnaround_logic.cpp
    tests/scc_brg_clock_logic.cpp tests/mfp_underrun_logic.cpp
    tests/fdc_force_interrupt_logic.cpp
    tests/scc_zero_count_logic.cpp tests/mfp_underrun_clear_logic.cpp tests/mfp_state_forgery_logic.cpp tests/fdc_live_media_logic.cpp
    tests/state_refusal_logic.cpp tests/state_lost_logic.cpp tests/cpu_glue_logic.cpp
    tests/fdc_mount_guard_logic.cpp
    tests/scc_rx_parity_logic.cpp tests/rtc_bank_logic.cpp
    tests/falcon_nvram_logic.cpp
    tests/tt_rtc_logic.cpp
    tests/falcon_ide_logic.cpp
    tests/falcon_scsi_logic.cpp
    tests/cdrom_logic.cpp
    tests/escp_printer_logic.cpp
    tests/tt_fpu_model_logic.cpp
    tests/dsp56001_logic.cpp
    tests/crossbar_logic.cpp
    tests/videl_logic.cpp
    tests/rtc_timer_logic.cpp tests/scc_ext_status_logic.cpp
    tests/rtc_long_elapsed_logic.cpp tests/rtc_elapsed_differential_logic.cpp tests/rtc_long_phase_logic.cpp
    tests/midi_tx_control_logic.cpp
    tests/midi_tx_reclock_logic.cpp tests/ikbd_tx_control_logic.cpp tests/scc_break_status_logic.cpp
    tests/midi_tx_phase_logic.cpp tests/ikbd_tx_phase_logic.cpp tests/scc_status_modes_logic.cpp
    tests/mfp_break_logic.cpp tests/scc_auto_echo_logic.cpp
    tests/stx_written_track_logic.cpp tests/stx_absent_track_logic.cpp
    tests/mfp_async_break_logic.cpp tests/scc_echo_receive_logic.cpp tests/tt_sdlc_logic.cpp tests/acsi_transfer_logic.cpp
    tests/scc_local_loopback_logic.cpp tests/mfp_gpip_lines_logic.cpp
    tests/fdc_media_change_logic.cpp tests/scc_eom_reset_logic.cpp tests/machine_timer_b_aer_logic.cpp
    tests/scc_channel_reset_logic.cpp tests/scc_mie_ius_logic.cpp
    tests/scc_ack_priority_logic.cpp tests/mfp_vector_register_logic.cpp
    tests/scc_rx_stop_logic.cpp tests/scc_echo_tx_clock_logic.cpp tests/scc_echo_brg_config_logic.cpp tests/scc_echo_brg_control_logic.cpp
    tests/bus_mmio_mirror_logic.cpp tests/acia_odd_byte_logic.cpp
    tests/blitter_reset_retention_logic.cpp tests/scc_extended_read_logic.cpp
    tests/acsi_write_destination_logic.cpp
    tests/acsi_large_bounds_logic.cpp tests/scc_rx_error_irq_logic.cpp tests/mfp_gpip_composite_logic.cpp
    tests/acsi_capacity_limit_logic.cpp tests/scc_rx_error_mode_logic.cpp
    tests/stx_deleted_track_logic.cpp tests/scc_first_error_reset_logic.cpp tests/dmasound_microwire_byte_logic.cpp
    tests/stx_sector_rewrite_logic.cpp tests/stx_data_crc_write_logic.cpp
    tests/stx_sector_dam_logic.cpp
    tests/stx_raw_track_overlay_logic.cpp
    tests/stx_raw_track_wrap_logic.cpp
    tests/stx_read_address_crc_logic.cpp tests/ipf_image_logic.cpp tests/scp_image_logic.cpp tests/ikbd_acia_init_logic.cpp
    tests/catalog_boundaries_logic.cpp
    tests/media_boundaries_logic.cpp
    tests/spectrum512_logic.cpp src/util/Spectrum512.cpp
    tests/ikbd_acia_reset_logic.cpp
    tests/ikbd_sci_reset_logic.cpp
    tests/dmasound_microwire_timing_logic.cpp
    tests/rtc_write_only_logic.cpp tests/midi_irq_timing_logic.cpp
    tests/ikbd_irq_timing_logic.cpp
    tests/gemdos_snapshot_logic.cpp tests/desktop_mouse_logic.cpp
    tests/fdc_track_id_location_logic.cpp tests/fdc_written_marks_logic.cpp
    tests/mfp_internal_loopback_logic.cpp tests/fdc_sector_size_switch_logic.cpp
    tests/mfp_rx_overrun_logic.cpp tests/mfp_rx_irq_timing_logic.cpp
    tests/mfp_mmio_decode_logic.cpp tests/psg_odd_write_logic.cpp tests/dmasound_mmio_state_logic.cpp
    tests/psg_reset_logic.cpp tests/ym_c10_noise_logic.cpp tests/blitter_rmw_logic.cpp tests/blitter_share_gap_logic.cpp tests/dio_ste_logic.cpp tests/ste_cmap_slot_logic.cpp tests/machine_fdc_media_vbl_logic.cpp
    tests/gemdos_drive_mapping_logic.cpp tests/acsi_partitions_logic.cpp
    tests/gemdos_directory_entries_logic.cpp tests/gemdos_dta_reuse_logic.cpp
    tests/gemdos_process_logic.cpp tests/gemdos_names_logic.cpp tests/gemdos_content_logic.cpp tests/media_writeback_logic.cpp tests/archive_total_logic.cpp tests/tt_scsi_overlay_logic.cpp
    tests/fdc_acsi_logic.cpp tests/fdc_register_logic.cpp tests/machine_scc_logic.cpp
    tests/cpu_stop_irq_logic.cpp
    tests/ym_movem_wait_logic.cpp
    tests/mfp_wait_logic.cpp
    tests/env_lookup_logic.cpp
    tests/megaste_pal_logic.cpp
    tests/acia_vpa_wait_logic.cpp
    tests/scc_state_pulse_logic.cpp
    tests/scc_board_lines_logic.cpp
    tests/ncr5380_registers_logic.cpp
    tests/tt_scc_clock_logic.cpp
    tests/scc_tx_ip_edge_logic.cpp
    tests/tt_audio_level_logic.cpp
    tests/tt_dmasound_clock_logic.cpp
    tests/tt_ciin_logic.cpp
    tests/bus030_logic.cpp
    tests/fpu_timing_logic.cpp
    tests/fastram_fastpath_logic.cpp
    tests/falcon_blitter_cpu030_logic.cpp
    tests/tt_scsi_dmac_logic.cpp
    tests/tt_ring_indicator_logic.cpp
    tests/tt_scsi_target_logic.cpp
    tests/tt_mmu030_logic.cpp
    tests/blitter_reset_instruction_logic.cpp
    tests/board_wiring_logic.cpp
    tests/fpu_unnormal_logic.cpp
    tests/ikbd_clock_rate_logic.cpp
    tests/ikbd_reset_window_logic.cpp
    tests/mfp_mode_change_logic.cpp
    tests/dmasound_state_bounds_logic.cpp
    tests/mmu_logic.cpp tests/heatmap_logic.cpp tests/heatmapview_logic.cpp tests/watchrange_logic.cpp tests/disasm_nav_logic.cpp tests/debugger_logic.cpp tests/breaklist_logic.cpp tests/debug_launch_logic.cpp src/gui/UserLayouts.cpp tests/beam_inspect_logic.cpp tests/debugger_tools_logic.cpp tests/operand_flow_logic.cpp tests/png_logic.cpp tests/fdc_selection_logic.cpp tests/mmio_fidelity_logic.cpp tests/shifter_pixels_logic.cpp tests/hd6301_logic.cpp tests/levels_logic.cpp tests/media_ui_logic.cpp
    tests/ikbd_response_logic.cpp tests/fdc_timing_logic.cpp tests/ikbd_monitor_logic.cpp
    tests/ikbd_keycode_logic.cpp tests/ikbd_sci_framing_logic.cpp tests/mfp_break_rx_logic.cpp
    tests/ikbd_monitor_machine_logic.cpp tests/ikbd_autosend_logic.cpp tests/touch_hold_logic.cpp tests/ikbd_held_logic.cpp tests/dmasound_mono_logic.cpp tests/shifter_state_geometry_logic.cpp
    tests/paint_model_logic.cpp tests/paint_image_logic.cpp src/util/PaintImage.cpp
    tests/host_frontend_logic.cpp src/audio/MidiInHost.cpp
    tests/stkeyboard_layout_logic.cpp src/gui/StKeyboardLayout.cpp tests/tos_language_logic.cpp tests/external_sync_logic.cpp
    src/audio/GmSynth.cpp src/gui/AppConfig.cpp src/gui/StKeysSymbolic.cpp
    src/libretro/InputMap.cpp src/libretro/Osk.cpp src/libretro/Cheats.cpp src/libretro/Aspect.cpp)
target_link_libraries(neost-selftest PRIVATE neost_core)
target_include_directories(neost-selftest PRIVATE "${CMAKE_SOURCE_DIR}/src"
    "${CMAKE_SOURCE_DIR}/extern/tsf"
    "${CMAKE_SOURCE_DIR}/extern/stb")   # tests/png_logic.cpp : relecture par stb_image
if(APPLE)
    # Le backend CoreMIDI est compilé dans le fichier, donc ses symboles doivent se
    # résoudre. Pas d'ALSA ici À DESSEIN : le test ne vise que le tampon de gigue, qui
    # vit hors des #if de backend — l'y lier n'ajouterait aucune couverture.
    target_link_libraries(neost-selftest PRIVATE "-framework CoreFoundation" "-framework CoreMIDI")
endif()
# Même raison sous Windows : le backend winmm est compilé DANS MidiInHost.cpp, ses
# symboles doivent donc se résoudre. Le test, lui, ne vise que le tampon de gigue et
# les fonctions pures (dont shortMessageLength, la table de vérité de winmm).
if(WIN32)
    target_compile_definitions(neost-selftest PRIVATE NEOST_MIDI_WINMM=1)
    target_link_libraries(neost-selftest PRIVATE winmm)
endif()
set_source_files_properties(tests/selftest_logic.cpp src/util/Spectrum512.cpp tests/spectrum512_logic.cpp
    PROPERTIES COMPILE_OPTIONS "${NEOST_STRICT_OPTS}")

# =============================================================================
#  neost-fuzz-disk — FUZZING des parseurs d'images disquette (chantier A30).
#
#  decodeMsa / decodeDim / StxImage::parse sont les seules fonctions du projet qui
#  digèrent un fichier venu de l'EXTÉRIEUR. Driver DÉTERMINISTE (PRNG semé), pas
#  libFuzzer : le clang d'Apple ne livre pas libclang_rt.fuzzer, un harnais
#  libFuzzer serait donc du code que personne n'exécute sur la plateforme de
#  développement. Bâti par défaut et lancé par le palier `fast` — la leçon d'A20
#  (un test qu'aucun script n'invoque est du code mort) s'applique ici aussi.
#  Il devient MORDANT dans le job `sanitizers` de la CI (ASan/UBSan).
# =============================================================================
add_executable(neost-fuzz-disk tests/fuzz_diskimage.cpp)
target_link_libraries(neost-fuzz-disk PRIVATE neost_core)
target_include_directories(neost-fuzz-disk PRIVATE "${CMAKE_SOURCE_DIR}/src")
set_source_files_properties(tests/fuzz_diskimage.cpp
    PROPERTIES COMPILE_OPTIONS "${NEOST_STRICT_OPTS}")

# neost-fuzz-state — FUZZING du chargement des états (A44) : état nu sur trois machines,
# état avec média borné par un résolveur. ROM factice, aucune dépendance. Palier `fast`.
add_executable(neost-fuzz-state tests/fuzz_state.cpp)
target_link_libraries(neost-fuzz-state PRIVATE neost_core)
target_include_directories(neost-fuzz-state PRIVATE "${CMAKE_SOURCE_DIR}/src")
set_source_files_properties(tests/fuzz_state.cpp
    PROPERTIES COMPILE_OPTIONS "${NEOST_STRICT_OPTS}")

# neost-fuzz-devices — FUZZING du lecteur de CD (feuilles .cue, commandes SCSI/ATAPI) et de
# l'USB du NetUSBee (ISP1160, périphériques). Fichiers temporaires seulement. Palier `fast`.
add_executable(neost-fuzz-devices tests/fuzz_devices.cpp)
target_link_libraries(neost-fuzz-devices PRIVATE neost_core)
target_include_directories(neost-fuzz-devices PRIVATE "${CMAKE_SOURCE_DIR}/src")
set_source_files_properties(tests/fuzz_devices.cpp
    PROPERTIES COMPILE_OPTIONS "${NEOST_STRICT_OPTS}")

# =============================================================================
#  neost-stx-test — test autonome de la ré-interprétation WRITE TRACK (StxImage).
#  Ne dépend QUE de StxImage (aucun GUI, aucun Moira). Lancer :
#    ./build/neost-stx-test "disks/stx/Rick Dangerous - Firebird (UK) (France).stx"
# =============================================================================
# A20 (2026-08-27) : EXCLUDE_FROM_ALL retiré — ce test était du code MORT (jamais
# compilé, jamais invoqué) pendant que StxImage.cpp (510 l. de parseur binaire exposé
# à des fichiers arbitraires) n'avait aucun autre test. Branché au palier fast de
# tools/run_all.py, sur une image STX FORGÉE (aucune dépendance à un disque commercial).
add_executable(neost-stx-test tests/stx_writetrack_test.cpp src/io/StxImage.cpp src/io/WrittenTrack.cpp
    src/util/HostFile.cpp   # réécriture du .wd1772
    src/util/Utf8Io.cpp     # ouverture par chemin UTF-8
    src/util/Log.cpp)   # journaux de StxImage (puits du cœur, cf. util/Log.hpp)
target_include_directories(neost-stx-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
# ⚠ Le test vérifie par assert() : le -DNDEBUG du profil Release les VIDERAIT tous
# (vert creux garanti). On les réactive pour CETTE cible uniquement.
target_compile_options(neost-stx-test PRIVATE -UNDEBUG)

# =============================================================================
#  neost-moira-bare — Moira NU sur une RAM plate : trace de ses cycles bus.
#  Pendant du pilote Verilator de fx68k (tools/fx68k_bench.cpp, bâti par
#  tools/run_fx68k_bench.py) : même programme, même modèle mémoire, même format de
#  trace, pour comparer le cœur de NeoST au RTL cycle-exact accès par accès (échelon
#  `rtl`, docs/REFERENCE_LADDER.md). Lie neost_core pour obtenir la copie de Moira
#  EXACTEMENT comme NeoST la compile (MoiraConfig.h de build/generated) ; n'utilise
#  ni Bus ni Machine. Inclut Moira.h → C++20, comme Cpu68k.cpp.
# =============================================================================
add_executable(neost-moira-bare tools/moira_bare_bench.cpp)
target_link_libraries(neost-moira-bare PRIVATE neost_core)
set_target_properties(neost-moira-bare PROPERTIES CXX_STANDARD 20)

# =============================================================================
#  neost-blitter-bare — Cpu68k + Blitter de NeoST, sans Machine, sur une RAM plate.
#  Pendant du pilote Verilator de fx68k + stBlitter (tools/stblitter_bench.cpp).
# =============================================================================
add_executable(neost-blitter-bare tools/blitter_bare_bench.cpp)
target_link_libraries(neost-blitter-bare PRIVATE neost_core)

# =============================================================================
#  neost-glue-bare — machine GLUE de NeoST seule, sur des écritures datées.
#  Pendant de « Vste_tb --glue » (tools/gstmcu_bench.cpp), comparés par tools/run_glue_sweep.py.
# =============================================================================
add_executable(neost-glue-bare tools/glue_bare_bench.cpp)
target_link_libraries(neost-glue-bare PRIVATE neost_core)

# =============================================================================
#  neost (Android) — bibliothèque native chargée par SDL2 (libneost.so).
#
#  Même logique que la branche EMSCRIPTEN ci-dessous : on réutilise neost_core
#  TEL QUEL et on ne construit QUE le frontend de la plateforme — jamais les
#  cibles de bureau, qui dépendent de GLFW et de l'OpenGL en mode immédiat,
#  absents d'Android. La couche plateforme (fenêtre, contexte GLES, tactile,
#  manettes, audio, cycle de vie) vient de SDL2, vendorisé dans extern/SDL2.
#
#  Ce fichier n'est PAS lancé à la main : c'est Gradle qui l'appelle, via
#  packaging/android (externalNativeBuild). Cf. packaging/android/README.md.
# =============================================================================
if(ANDROID)
    # OFF = on ne bâtit que le cœur (et neost-headless, défini plus haut) pour
    # arm64, sans SDL : c'est ainsi qu'on valide le CŒUR sur l'architecture cible
    # — sous qemu-aarch64 ou sur appareil — sans dépendre de la couche graphique.
    option(NEOST_ANDROID_APP "Android : bâtir l'application SDL (sinon cœur seul)" ON)
    set(NEOST_SDL_DIR "${CMAKE_SOURCE_DIR}/extern/SDL2" CACHE PATH "Source SDL2 (Android)")
    if(NOT NEOST_ANDROID_APP)
        return()
    endif()
    if(NOT EXISTS "${NEOST_SDL_DIR}/CMakeLists.txt")
        message(FATAL_ERROR
            "SDL2 absent de ${NEOST_SDL_DIR} — lancer packaging/android/fetch_sdl.sh")
    endif()
    add_subdirectory("${NEOST_SDL_DIR}" SDL2-build)

    # Dear ImGui pour le MENU (grammaire du menu borne). Backends SDL2 +
    # OpenGL3 : ce dernier sait produire du GLSL ES 1.00, donc il tourne sur le
    # contexte GLES2 de l'application.
    set(IMGUI_DIR "${CMAKE_SOURCE_DIR}/extern/imgui")
    if(NOT EXISTS "${IMGUI_DIR}/imgui.cpp")
        message(FATAL_ERROR "Dear ImGui absent (extern/imgui) — git submodule update --init")
    endif()

    # SDL charge « libSDL2.so » puis la bibliothèque de l'application ; le nom est
    # déclaré côté Java (NeoSTActivity.getLibraries) — ici, « neost ».
    add_library(neost SHARED
        src/android/main_android.cpp
        src/android/AndroidMenu.cpp
        src/gui/StKeysSymbolic.cpp   # clavier physique : tables par pays du TOS (sans GLFW)
        "${IMGUI_DIR}/imgui.cpp"
        "${IMGUI_DIR}/imgui_draw.cpp"
        "${IMGUI_DIR}/imgui_tables.cpp"
        "${IMGUI_DIR}/imgui_widgets.cpp"
        "${IMGUI_DIR}/backends/imgui_impl_sdl2.cpp"
        "${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp")
    target_include_directories(neost PRIVATE
        "${CMAKE_SOURCE_DIR}/src" "${IMGUI_DIR}" "${IMGUI_DIR}/backends")
    target_compile_definitions(neost PRIVATE IMGUI_IMPL_OPENGL_ES2=1)
    target_link_libraries(neost PRIVATE neost_core SDL2::SDL2 SDL2::SDL2main
                                        GLESv2 EGL android log)
    # -Wpedantic sur NOS sources seulement : ImGui et SDL ont leurs propres usages.
    set_source_files_properties(src/android/main_android.cpp src/android/AndroidMenu.cpp
        PROPERTIES COMPILE_OPTIONS "${NEOST_STRICT_OPTS}")
    return()   # sous Android on ne construit QUE le cœur + le frontend SDL
endif()

# =============================================================================
#  neost-web — frontend WebAssembly (Emscripten + GLFW3 port + WebGL).
#
#  Réutilise tel quel neost_core ; remplace l'OpenGL immédiat par un shader
#  WebGL et la boucle sleep par emscripten_set_main_loop. ROM + disquettes sont
#  servies à côté de la page (wasm/data/) et téléchargées à la demande. Construire avec emcmake :
#    emcmake cmake -B build-web -DCMAKE_BUILD_TYPE=Release
#    cmake --build build-web -j           # → wasm/index.html (+ .js/.wasm, data/)
#  puis servir le dossier en HTTP (les .wasm/.data ne se chargent pas en file://).
# =============================================================================
if(EMSCRIPTEN)
    # EXCEPTIONS : Moira SIGNALE les bus/address errors du 68000 en LANÇANT
    # (`throw moira::BusError` dans Cpu68k::raiseBusError, `DoubleFault`, et le
    # `catch` de Moira::processException). Emscripten neutralise les `catch` par
    # défaut : le premier `throw` appelait donc `__cxa_throw` → `abort()`, soit
    # « Aborted(undefined) » dans la console dès qu'un TOS sonde le matériel —
    # or sonder en provoquant des bus errors est EXACTEMENT la façon dont EmuTOS
    # détecte la machine. Le port web se coupait donc au boot, alors que le même
    # cœur tourne partout ailleurs. Utiliser les exceptions standard (try_table)
    # pour Moira, le cœur et la page, à la compilation comme au lien.
    target_compile_options(neost_core PUBLIC -fwasm-exceptions -sWASM_LEGACY_EXCEPTIONS=0)
    target_link_options(neost_core PUBLIC -fwasm-exceptions -sWASM_LEGACY_EXCEPTIONS=0)

    # gui/StKeys : clavier partagé bureau/web (A21) — seul fichier de gui/ compilé ici,
# il ne dépend que du GLFW d'Emscripten.
    add_executable(neost-web src/web/main_web.cpp src/gui/StKeys.cpp src/gui/StKeysSymbolic.cpp
        src/audio/GmSynth.cpp)
    target_link_libraries(neost-web PRIVATE neost_core)
    # EM_ASM d'Emscripten : $0, $1… et le JavaScript entre parenthèses font avertir clang sur
    # chaque bloc (36 à 0.7.7, propres à l'idiome, aucun ailleurs) ; seuls ces trois-là sont tus.
    set_source_files_properties(src/web/main_web.cpp PROPERTIES COMPILE_OPTIONS
        "${NEOST_STRICT_OPTS};-Wno-dollar-in-identifier-extension;-Wno-invalid-pp-token;-Wno-variadic-macro-arguments-omitted")
    target_include_directories(neost-web PRIVATE extern/tsf)
    set_target_properties(neost-web PROPERTIES
        OUTPUT_NAME "index" SUFFIX ".html"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/wasm")
    target_link_options(neost-web PRIVATE
        "-sUSE_GLFW=3"
        # IDBFS : C: et D: de la page gardés dans IndexedDB d'une visite à l'autre
        # (web/shell.html, « C: et D: gardés dans le navigateur »). Exporté aussi dans
        # EXPORTED_RUNTIME_METHODS : Emscripten 6.0.13 a retiré FS.filesystems.
        "-lidbfs.js"
        "-sALLOW_MEMORY_GROWTH=1"
        "-sEXPORTED_RUNTIME_METHODS=ccall,cwrap,callMain,FS,IDBFS,HEAPF32,addRunDependency,removeRunDependency"
        "-sEXPORTED_FUNCTIONS=_main,_neost_reset,_neost_hard_reset,_neost_set_mono,_neost_mount_disk,_neost_mount_disk_b,_neost_eject_disk,_neost_ws_set_fast,_neost_ws_shutdown,_neost_ws_shutdown_answer,_neost_ws_restart,_neost_set_ikbd_rom,_neost_remove_ikbd_rom,_neost_ikbd_lle,_neost_mount_hd,_neost_eject_hd,_neost_insert_cd,_neost_eject_cd,_neost_set_gemdos,_neost_set_autostart,_neost_load_tos,_neost_set_kbd_joystick,_neost_set_joy_deadzone,_neost_set_auto_zoom,_neost_audio_open,_neost_audio_close,_neost_audio_set_queued,_neost_set_volume,_neost_get_volume,_neost_set_rewind,_neost_rewind,_neost_web_tick,_neost_web_parked_frame,_neost_web_park_due,_neost_web_step_due,_neost_cart_key_label,_neost_port_device_count,_neost_port_device_label,_neost_set_cart_key,_neost_plug_port,_neost_press_port_button,_neost_get_dongles,_neost_set_dongles,_neost_get_cart_key,_neost_get_port_device,_neost_save_state,_neost_load_state,_neost_state_error,_neost_screenshot,_neost_set_mouse_capture,_neost_touch_mouse,_neost_touch_buttons,_neost_touch_tap,_neost_key_event,_neost_set_touch_joystick,_neost_tos_country,_neost_preset_count,_neost_preset_id,_neost_preset_label,_neost_preset_note,_neost_preset_query,_neost_preset_current,_neost_boot_rom,_neost_pick_boot_rom,_neost_midi_ready,_malloc,_free"
        # JSPI (blit HOG long, cf. src/web/main_web.cpp) : web/shell.html enveloppe
        # l'import env.neost_jspi_park et l'export neost_web_tick PAR LEUR NOM à
        # l'instanciation — les noms d'imports et d'exports ne doivent pas être minifiés.
        # DECLARE_ASM_MODULE_EXPORTS=0 est le réglage public qui coupe cette
        # minification (tools/link.py : MINIFY_WASM_EXPORT_NAMES = 0, réglage interne).
        "-sDECLARE_ASM_MODULE_EXPORTS=0"
        "SHELL:--shell-file ${CMAKE_SOURCE_DIR}/web/shell.html")
    # Le Web sert un disque libre neuf, téléchargé uniquement en mode Ocean.
    set(NEOST_OCEAN_IMAGE "${CMAKE_SOURCE_DIR}/wasm/ocean.img.gz")
    add_custom_command(OUTPUT "${NEOST_OCEAN_IMAGE}"
        COMMAND python3 "${CMAKE_SOURCE_DIR}/tools/build_web_ocean.py"
        DEPENDS tools/build_web_ocean.py tools/workstation.py tools/workstation_media.py
                tools/make_hd_image.py tools/workstation_style.py tools/workstation_wallpaper.py
                packaging/web/ocean-readme.txt roms/etos512us.img
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        VERBATIM)
    add_custom_target(neost-web-ocean DEPENDS "${NEOST_OCEAN_IMAGE}")
    add_dependencies(neost-web neost-web-ocean)
    # Le shell entre au LIEN : sans cette dépendance, une page modifiée seule n'était
    # pas régénérée (wasm/index.html restait l'ancien jusqu'au prochain .cpp touché).
    set_property(TARGET neost-web APPEND PROPERTY LINK_DEPENDS "${CMAKE_SOURCE_DIR}/web/shell.html")
    # Garde au lien : les ports Emscripten (GLFW…) livrent des fonctions non
    # implémentées sous forme de stubs abort("X not implemented.") qui se lient
    # SANS erreur. glfwGetKeyName en était un : la 1re lettre tapée tuait la page.
    # Tout stub de ce genre présent dans index.js fait échouer la construction.
    add_custom_command(TARGET neost-web POST_BUILD
        COMMAND ${CMAKE_COMMAND} -DJS=${CMAKE_SOURCE_DIR}/wasm/index.js
                -P ${CMAKE_SOURCE_DIR}/cmake/CheckWasmStubs.cmake
        VERBATIM)

    # Données de la page (2026-12-16, 0.7.8) : plus rien n'est embarqué par --preload-file.
    # index.data pesait 10,9 Mo compressés, tous téléchargés avant le premier écran (banque
    # MIDI 5,6 Mo, démos 3,7 Mo, six EmuTOS 0,9 Mo). Les fichiers sont maintenant copiés dans
    # wasm/data/ par tools/stage_web_data.py, avec un manifeste (taille, SHA-256, CRC-32,
    # URL versionnée) injecté dans wasm/index.html après le lien ; la page télécharge au
    # démarrage la ROM de la machine et la disquette de boot, le reste à la demande, et les
    # écrit dans le FS virtuel aux mêmes chemins (/roms, /disks). Pour un déploiement PUBLIC
    # (GitHub Pages / artefact web-wasm), seule la liste autorisée part (EmuTOS GPL, diskA
    # généré, démos gardées) — jamais les autres TOS ni les jeux sous copyright. En local
    # (défaut), on y ajoute ce que les menus de la page voient : les fichiers à la RACINE de
    # roms/ et de disks/ (cf. plus bas). Un fichier retiré de la liste quitte wasm/data/.
    option(NEOST_WEB_FREE_ONLY "WASM : ne servir que les ROM/disquettes du paquet" OFF)
    # Même NOM et même polarité que packaging/stage_free_data.sh, à dessein : le
    # bundle web est 100 % LIBRE PAR DÉFAUT depuis la purge du 2026-08-30, comme les
    # paquets bureau. Les TOS Atari ne sont plus suivis par git ; la CI ne les a plus.
    # NEOST_PACKAGE_NO_ATARI_TOS=0 les ré-embarque depuis des copies LOCALES
    # (gitignorées, cf. tools/private_assets.sh) — paquet personnel, jamais release.
    option(NEOST_PACKAGE_NO_ATARI_TOS "Paquet 100 % libre : aucun TOS Atari embarqué" ON)
    set(NEOST_WEB_PRELOAD
        roms/etos192us.img
        roms/etos192fr.img
        # EmuTOS 256 Ko : GPL lui aussi, et INDISPENSABLE au STE/Mega STE — sans lui
        # le frontend web se rabat sur l'EmuTOS 192 Ko, qui se présente en TOS 1.4 et
        # fait rétrograder la machine en ST (adjustMachineForTos).
        roms/etos256us.img
        roms/etos256fr.img
        # EmuTOS 512 Ko (GPL) : le TOS des profils TT030 et Falcon030. Le Bus refuse sur
        # ces profils toute image qui n'est pas une ROM 512 Ko liée en $E00000.
        roms/etos512us.img
        roms/etos512fr.img
        # Bruits du lecteur et leur crédit : jeu Epson SMD-480L de Steem SSE (défaut) et
        # jeu 3"½ de MAME (CC0, sa licence avec lui), au choix dans la page. Seul le jeu
        # choisi se télécharge (web/shell.html, DRIVE_SETS), après le démarrage.
        roms/drivesound/README.md
        roms/drivesound/epson_smd480l/drive_click.wav
        roms/drivesound/epson_smd480l/drive_seek.wav
        roms/drivesound/epson_smd480l/drive_spin.wav
        roms/drivesound/epson_smd480l/drive_startup.wav
        roms/drivesound/mame_35/LICENSE
        roms/drivesound/mame_35/35_spin_loaded.wav
        roms/drivesound/mame_35/35_spin_start_loaded.wav
        roms/drivesound/mame_35/35_spin_end.wav
        roms/drivesound/mame_35/35_step_1_1.wav
        roms/drivesound/mame_35/35_seek_6ms.wav
        roms/gm/README.md
        roms/gm/TimGM6mb.sf2
        disks/diskA.st
        disks/cubase_lite.st)
    if(NOT NEOST_PACKAGE_NO_ATARI_TOS)
        # TOS 1.02 UK / 1.62 UK : profils 520 ST et 1040 STE.
        list(APPEND NEOST_WEB_PRELOAD roms/tos102uk.img roms/tos162uk.img)
    endif()
    # Démos de démonstration : les trois productions demoscene que la purge du
    # 2026-08-30 a délibérément gardées. MÊME liste que packaging/stage_free_data.sh
    # pour les paquets bureau — les deux doivent rester d'accord.
    # Servies à plat sous /disks : le menu des disquettes ne liste que ce dossier.
    set(NEOST_WEB_DEMOS
        disks/etalons/cuddly_demos.msa
        disks/etalons/nocooper.msa
        disks/etalons/closure.msa)
    # Liste « source<TAB>chemin FS » lue par tools/stage_web_data.py ; « =chemin » : fichier
    # déjà servi dans wasm/ (démos Falcon, disque Ocean), seulement versionné.
    # Manquer une donnée doit se dire AU CONFIGURE, en nommant le fichier.
    set(neost_web_data_lines "")
    function(neost_web_data src dst)
        if(NOT EXISTS "${src}")
            message(FATAL_ERROR
                "WASM : donnée de la page absente : ${src} "
                "(TOS Atari ? ils sont hors dépôt — cf. tools/private_assets.sh)")
        endif()
        set(neost_web_data_lines "${neost_web_data_lines}${src}\t${dst}\n" PARENT_SCOPE)
    endfunction()

    foreach(item IN LISTS NEOST_WEB_PRELOAD)
        neost_web_data("${CMAKE_SOURCE_DIR}/${item}" "/${item}")
    endforeach()
    foreach(item IN LISTS NEOST_WEB_DEMOS)
        get_filename_component(demo_name "${item}" NAME)
        neost_web_data("${CMAKE_SOURCE_DIR}/${item}" "/disks/${demo_name}")
    endforeach()
    # Démos du catalogue d'étalons (2026-11-18), web SEULEMENT : chacune a été jouée sous
    # EmuTOS FR (le seul TOS du bundle public) dans la configuration que la page lui
    # applique (web/shell.html, table DEMOS : machine, RAM, EmuTOS 50 Hz). Celles qui
    # n'y tournent pas restent dehors : Infinite Live of the Blitter (retour au bureau),
    # The LoSTE Screens (bloqué sur LOADING), Punish Your Machine (parties du menu non
    # vérifiées). Les paquets bureau n'en ont pas besoin : on y pose son propre TOS.
    # Blue Period (Paradox, STE 2 Mo) retirée le 2026-11-25 à la demande du mainteneur.
    # Servies sous un nom simple (les noms sources ont des espaces).
    # NeoST Megademo retirée le 2026-12-31 à la demande du mainteneur ; elle reste dans les paquets bureau
    # (packaging/stage_free_data.sh, gardes de .github/workflows/release.yml).
    set(NEOST_WEB_CATALOG_DEMOS
        "Suretrip 49 percent - Checkpoint (ST 1MB).msa|suretrip49.msa"
        "The Overscan Demos - Paulo Simoes (ST 1MB).st|overscan_demos.st"
        "Ika I Compofylla - Newline (ST 1MB).st|ika_compofylla.st"
        "what.if.game - Sync (ST 4MB).st|whatifgame.st")
    foreach(entry IN LISTS NEOST_WEB_CATALOG_DEMOS)
        string(REPLACE "|" ";" pair "${entry}")
        list(GET pair 0 demo_src)
        list(GET pair 1 demo_dst)
        neost_web_data("${CMAKE_SOURCE_DIR}/disks/etalons/demos/${demo_src}" "/disks/${demo_dst}")
    endforeach()

    # Démos Falcon030 (2026-12-10, disks/etalons/falcon/README.txt) : archives .zip
    # ORIGINALES servies à côté de la page (wasm/demos/, publié tel quel par le job Pages).
    # La page les télécharge au lancement de la démo et en fait le lecteur C:
    # (web/shell.html, table DEMOS, champ hd).
    # Nettoie aussi le paquet d'une compilation web antérieure.
    file(REMOVE "${CMAKE_SOURCE_DIR}/wasm/demos/beams_v01.zip")
    set(NEOST_WEB_FALCON_DEMOS sono1_2.zip Lockup_v13.zip ELECTRIC.ZIP ENRAGE.ZIP doom-shareware.zip freemint-040.ide.gz)
    foreach(z IN LISTS NEOST_WEB_FALCON_DEMOS)
        set(z_src "${CMAKE_SOURCE_DIR}/disks/etalons/falcon/${z}")
        if(NOT EXISTS "${z_src}")
            message(FATAL_ERROR "WASM : démo Falcon absente : ${z_src}")
        endif()
        string(TOLOWER "${z}" z_dst)
        configure_file("${z_src}" "${CMAKE_SOURCE_DIR}/wasm/demos/${z_dst}" COPYONLY)
        set(neost_web_data_lines "${neost_web_data_lines}=demos/${z_dst}\n")
    endforeach()
    set(neost_web_data_lines "${neost_web_data_lines}=ocean.img.gz\n")

    # Build local : en plus, les fichiers à la RACINE de roms/ et de disks/ que les
    # menus listent (mêmes extensions que web/shell.html, populateSelect). Les
    # sous-dossiers (disks/st, disks/stx, disks/etalons…) restent dehors : les menus
    # ne les montreraient pas.
    if(NOT NEOST_WEB_FREE_ONLY)
        file(GLOB local_roms LIST_DIRECTORIES false CONFIGURE_DEPENDS
             RELATIVE "${CMAKE_SOURCE_DIR}" "${CMAKE_SOURCE_DIR}/roms/*")
        file(GLOB local_disks LIST_DIRECTORIES false CONFIGURE_DEPENDS
             RELATIVE "${CMAKE_SOURCE_DIR}" "${CMAKE_SOURCE_DIR}/disks/*")
        list(FILTER local_roms INCLUDE REGEX "\\.([iI][mM][gG]|[rR][oO][mM]|[tT][oO][sS]|[bB][iI][nN])$")
        list(FILTER local_disks INCLUDE REGEX "\\.([sS][tT]|[mM][sS][aA]|[dD][iI][mM]|[sS][tT][xX]|[iI][pP][fF])$")
        list(REMOVE_ITEM local_disks "disks/PDATS295.msa")
        set(local_items ${local_roms} ${local_disks})
        list(REMOVE_ITEM local_items ${NEOST_WEB_PRELOAD})   # déjà dans la liste
        foreach(item IN LISTS local_items)
            if(item MATCHES "\t|\n")
                message(WARNING "WASM : ${item} ignoré (tabulation ou saut de ligne dans le nom)")
                continue()
            endif()
            neost_web_data("${CMAKE_SOURCE_DIR}/${item}" "/${item}")
        endforeach()
    endif()

    set(NEOST_WEB_DATA_LIST "${CMAKE_BINARY_DIR}/web_data_list.txt")
    set(NEOST_WEB_MANIFEST "${CMAKE_BINARY_DIR}/web_manifest.json")
    file(WRITE "${NEOST_WEB_DATA_LIST}" "${neost_web_data_lines}")
    if(NOT EXISTS "${NEOST_WEB_MANIFEST}")
        file(WRITE "${NEOST_WEB_MANIFEST}" "{}")
    endif()
    # Toujours exécutée (copie seulement ce qui a changé) ; le manifeste n'est réécrit que
    # s'il change, et le lien en dépend : la page régénérée porte toujours le bon.
    add_custom_target(neost-web-data
        COMMAND python3 "${CMAKE_SOURCE_DIR}/tools/stage_web_data.py" stage
                --list "${NEOST_WEB_DATA_LIST}" --wasm-dir "${CMAKE_SOURCE_DIR}/wasm"
                --data-dir "${CMAKE_SOURCE_DIR}/wasm/data" --manifest "${NEOST_WEB_MANIFEST}"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        VERBATIM)
    add_dependencies(neost-web-data neost-web-ocean)
    add_dependencies(neost-web neost-web-data)
    set_property(TARGET neost-web APPEND PROPERTY LINK_DEPENDS "${NEOST_WEB_MANIFEST}")
    add_custom_command(TARGET neost-web POST_BUILD
        COMMAND python3 "${CMAKE_SOURCE_DIR}/tools/stage_web_data.py" finalize
                --html "${CMAKE_SOURCE_DIR}/wasm/index.html" --manifest "${NEOST_WEB_MANIFEST}"
        VERBATIM)
    # index.data d'une version antérieure : plus servi, plus produit.
    file(REMOVE "${CMAKE_SOURCE_DIR}/wasm/index.data")
    return()   # sous Emscripten on ne construit QUE le cœur + le frontend web
endif()

# =============================================================================
#  neost — frontend fenêtré (GLFW3 + OpenGL + ImGui + miniaudio).
#  Optionnel : si GLFW3/OpenGL sont absents (CI, machine sans pile graphique),
#  on construit quand même neost_core + neost-headless (l'outil de debug n°1).
# =============================================================================
find_package(glfw3 QUIET)
find_package(OpenGL QUIET)
find_package(Threads QUIET)

if(NOT glfw3_FOUND OR NOT OPENGL_FOUND)
    message(STATUS
        "GLFW3/OpenGL introuvables — frontend GUI 'neost' désactivé. "
        "neost_core + neost-headless restent disponibles "
        "(installer libglfw3-dev / mesa pour activer le GUI).")
    return()
endif()

# Munt (libmt32emu, LGPL 2.1) : Roland MT-32/CM-32L sur le MIDI OUT du GUI.
# VENDORISÉ dans extern/mt32emu (cf. son NEOST_VENDOR.md) — plus de find_package :
# la fonctionnalité dépendait d'un paquet système (brew install mt32emu /
# libmt32emu-dev) présent sur la machine du développeur et NULLE PART ailleurs, donc
# le MT-32 était silencieusement absent de tous les binaires livrés. Comme Moira, le
# code d'amont vit désormais dans l'arbre et se compile avec NeoST.
# APRÈS le garde-fou GLFW à dessein : seul le GUI s'en sert, et le compiler pour rien
# coûterait 26 fichiers aux cibles sans pile graphique (CI headless, Android, WASM).
# (Détection ALSA remontée AVANT les cibles : neost-headless et neost-selftest
#  compilent src/audio/MidiInHost.cpp et ont besoin d'ALSA_FOUND, or CMake
#  évalue ce fichier de haut en bas — la détection laissée ici rendait
#  --midi-in-device silencieusement mort sous Linux.)

add_subdirectory(extern/mt32emu)

add_executable(neost
    src/main.cpp
    src/audio/Audio.cpp
    src/audio/DriveSound.cpp
    src/gui/App.cpp
    src/gui/AppInit.cpp
    src/gui/AppLoop.cpp
    src/gui/ConfigWindow.cpp
    src/gui/LanguageMenu.cpp
    src/gui/CrtUi.cpp
    src/gui/Theme.cpp src/gui/Panels.cpp src/gui/RomsWindow.cpp src/gui/LevelsWindow.cpp src/gui/HelpWindows.cpp
    src/gui/WelcomeWindow.cpp src/gui/MessagesWindow.cpp src/gui/StateSlots.cpp src/gui/FileDialog.cpp src/gui/VideoRecorder.cpp src/gui/RewindWindow.cpp src/gui/CodeWheel.cpp
    src/gui/DebugWindows.cpp src/gui/ProfilerWindow.cpp
    src/gui/PaintFiles.cpp src/util/PaintImage.cpp src/util/Spectrum512.cpp src/util/SpectrumDisk.cpp
    src/gui/PaintEditor.cpp   # fenêtre Paint editor : dessiner dans la RAM
    src/gui/NetDiskNotice.cpp # « This disk needs the network card »
    src/gui/TosInstall.cpp    # TOS déposé : reconnu, rangé, modèles proposés
    src/gui/ChipWindows.cpp   # fenêtre Chips : vues des puces (DSP, VIDEL, PMMU, NVRAM…)
    src/gui/PrinterWindow.cpp # fenêtre Printer : FX-80 et aperçu de la feuille
    src/gui/HeatMapWindow.cpp
    src/gui/HeatMapCanvas.cpp
    src/gui/HeatMapHarness.cpp
    src/gui/ImGuiProbe.cpp
    src/gui/DockLayout.cpp
    src/gui/UserLayouts.cpp   # dispositions personnelles, « Previous layout »
    src/gui/BeamInspector.cpp # fenêtre Beam inspector (faisceau, lignes, écritures vidéo)
    src/gui/InputCallbacks.cpp
    src/gui/JoyMap.cpp
    src/gui/KioskMenu.cpp
    src/gui/StScreenView.cpp
    src/gui/WorkstationSession.cpp
    src/gui/OpenGLShader.cpp
    src/gui/UiCommon.cpp
    src/gui/MediaPages.cpp
    src/gui/CrtEffectStack.cpp
    src/gui/KeyboardWindow.cpp
    src/gui/StKeyboardLayout.cpp
    src/gui/StKeys.cpp
    src/gui/StKeysSymbolic.cpp
    src/audio/MidiOutHost.cpp
    src/audio/MidiInHost.cpp
    src/audio/Mt32Synth.cpp
    src/audio/GmSynth.cpp)
if(MINGW)
    target_sources(neost PRIVATE $<TARGET_OBJECTS:neost_win_rc>)
endif()
# TinySoundFont (extern/tsf, MIT, un seul header) : le synthé GM intégré des
# plateformes sans DLSMusicDevice — cf. audio/GmSynth et extern/tsf/NEOST_VENDOR.md.
target_include_directories(neost PRIVATE "${CMAKE_SOURCE_DIR}/extern/tsf" "${CMAKE_SOURCE_DIR}/extern/stb")
# Plus de branche « absent » : la bibliothèque est dans l'arbre, donc toujours là.
target_compile_definitions(neost PRIVATE NEOST_WITH_MT32=1)
if(ALSA_FOUND)
    target_compile_definitions(neost PRIVATE NEOST_MIDI_ALSA=1)
    target_include_directories(neost PRIVATE ${ALSA_INCLUDE_DIRS})
    target_link_libraries(neost PRIVATE ${ALSA_LINK_LIBRARIES})
endif()
target_link_libraries(neost PRIVATE MT32Emu::mt32emu)
# ${CMAKE_DL_LIBS} : miniaudio charge sa backend par dlopen ; avant la glibc
# 2.34 (bionic — l'image release Linux), libdl est séparée et doit être liée
# explicitement. Vide sur les systèmes où dlopen vit dans libc → sans effet.
# GLFW : la cible importée `glfw` de glfw3Config passe le chemin ABSOLU de la
# bibliothèque installée. Sous MinGW c'est l'import-lib de glfw3.dll, et un
# chemin explicite ne se laisse pas rattraper par -static — le paquet Windows
# ressortait donc avec une dépendance à glfw3.dll (attrapée par le garde de
# packaging/windows/build_mingw.sh). On passe alors par -lglfw3, que -static
# résout vers libglfw3.a, plus les bibliothèques système que GLFW statique et
# miniaudio réclament ; la liste exacte vient de pkg-config (NEOST_WIN_GLFW_LIBS,
# posé par le script de packaging) plutôt que d'une devinette de notre part.
if(WIN32 AND NEOST_WIN_GLFW_LIBS)
    separate_arguments(_neost_win_glfw NATIVE_COMMAND "${NEOST_WIN_GLFW_LIBS}")
    set(NEOST_GLFW_LINK ${_neost_win_glfw})
    message(STATUS "GLFW (Windows, statique) : ${NEOST_WIN_GLFW_LIBS}")
else()
    set(NEOST_GLFW_LINK glfw)
endif()
target_link_libraries(neost PRIVATE neost_net ${NEOST_GLFW_LINK} OpenGL::GL Threads::Threads ${CMAKE_DL_LIBS})
if(WIN32)
    # miniaudio (WASAPI) n'auto-lie ses dépendances COM que sous MSVC (#pragma
    # comment), jamais sous MinGW : sans elles, l'édition de liens échoue sur
    # CoInitializeEx / les IID. Inoffensif si déjà tirées par pkg-config.
    target_link_libraries(neost PRIVATE ole32 oleaut32 uuid winmm)
    # winmm sert ici DEUX fois : miniaudio ci-dessus, et le pont MIDI hôte
    # (destinations matérielles + sources, cf. audio/MidiWinmm.hpp) — plus la
    # résolution de minuteur à 1 ms sans laquelle la livraison horodatée du MIDI
    # serait quantifiée à ~15,6 ms.
    target_compile_definitions(neost PRIVATE NEOST_MIDI_WINMM=1)
endif()
target_compile_definitions(neost PRIVATE NEOST_VERSION="${NEOST_VERSION_STR}")
target_link_libraries(neost PRIVATE neost_build_info)
# Les modules d'interface sortis de main.cpp (A9) gardent la MÊME sévérité que lui :
# sans cette ligne, extraire du code aurait silencieusement désarmé -Wall/-Wextra
# sur les 2 400 lignes déplacées.
set_source_files_properties(src/main.cpp src/audio/DriveSound.cpp
    src/gui/App.cpp src/gui/AppInit.cpp src/gui/AppLoop.cpp
    src/gui/ConfigWindow.cpp src/gui/CrtUi.cpp
    src/gui/Theme.cpp src/gui/Panels.cpp src/gui/RomsWindow.cpp src/gui/LevelsWindow.cpp src/gui/HelpWindows.cpp
    src/gui/WelcomeWindow.cpp src/gui/MessagesWindow.cpp src/gui/StateSlots.cpp src/gui/FileDialog.cpp src/gui/VideoRecorder.cpp src/gui/RewindWindow.cpp src/gui/CodeWheel.cpp
    src/gui/DebugWindows.cpp src/gui/ProfilerWindow.cpp src/gui/PaintEditor.cpp src/gui/NetDiskNotice.cpp src/gui/TosInstall.cpp src/gui/PaintFiles.cpp src/util/PaintImage.cpp src/util/SpectrumDisk.cpp src/gui/ChipWindows.cpp src/gui/PrinterWindow.cpp src/gui/HeatMapWindow.cpp src/gui/HeatMapCanvas.cpp
    src/gui/HeatMapHarness.cpp src/gui/ImGuiProbe.cpp
    src/gui/DockLayout.cpp src/gui/UserLayouts.cpp src/gui/BeamInspector.cpp src/gui/InputCallbacks.cpp
    src/gui/JoyMap.cpp src/gui/KioskMenu.cpp src/gui/StScreenView.cpp src/gui/WorkstationSession.cpp
    PROPERTIES COMPILE_OPTIONS "${NEOST_STRICT_OPTS}")

if(WIN32)
    target_link_libraries(neost PRIVATE comdlg32)   # gui/FileDialog
endif()

# miniaudio (header-only, implémentation dans Audio.cpp).
target_include_directories(neost PRIVATE "${CMAKE_SOURCE_DIR}/extern/miniaudio")

if(APPLE)
    target_compile_definitions(neost PRIVATE GL_SILENCE_DEPRECATION=)  # vide, comme imgui (évite la redéfinition)
    target_link_libraries(neost PRIVATE
        "-framework CoreFoundation" "-framework CoreAudio"
        "-framework AudioToolbox"   "-framework AudioUnit"   "-framework CoreMIDI" "-framework AppKit")
    target_sources(neost PRIVATE src/gui/FileDialog_mac.mm src/gui/NfClipboard_mac.mm src/gui/OpenDocuments_mac.mm)
    add_executable(neost-clipboard-test EXCLUDE_FROM_ALL tests/nfclipboard_mac.mm src/gui/NfClipboard_mac.mm)
    target_link_libraries(neost-clipboard-test PRIVATE neost_core "-framework AppKit")
endif()

# --- Dear ImGui (GUI uniquement, obligatoire pour la cible neost) ------------
# Les menus et les fenêtres en dépendent : sans ImGui, il reste neost-headless.
set(IMGUI_DIR "${CMAKE_SOURCE_DIR}/extern/imgui")
if(EXISTS "${IMGUI_DIR}/imgui.cpp")
    target_sources(neost PRIVATE
        "${IMGUI_DIR}/imgui.cpp"
        "${IMGUI_DIR}/imgui_draw.cpp"
        "${IMGUI_DIR}/imgui_tables.cpp"
        "${IMGUI_DIR}/imgui_widgets.cpp"
        "${IMGUI_DIR}/backends/imgui_impl_glfw.cpp"
        "${IMGUI_DIR}/backends/imgui_impl_opengl2.cpp")
    target_include_directories(neost PRIVATE "${IMGUI_DIR}" "${IMGUI_DIR}/backends")
    # Crochets « test engine » d'ImGui : le harnais --heat-at trouve un bouton par son
    # libellé (gui/ImGuiProbe). ImGui ne les appelle que si TestEngineHookItems est
    # vrai, posé par le seul run piloté. Toute la cible voit la même définition.
    target_compile_definitions(neost PRIVATE IMGUI_ENABLE_TEST_ENGINE=1)
else()
    message(WARNING "extern/imgui absent : la cible neost ne compilera pas. git submodule update --init")
endif()

# =============================================================================
#  neost-menu-preview — aperçu BUREAU du menu Android (EXCLUDE_FROM_ALL).
#
#  Le menu Android ne dépend que d'ImGui et de io/MediaScan : on peut donc le
#  dessiner ici pour itérer sur sa mise en page SANS téléphone — c'est le seul
#  moyen de voir ce qu'on fait quand on n'a pas d'appareil sous la main.
#      cmake --build build --target neost-menu-preview
#      ./build/neost-menu-preview disks/st 2.0
# =============================================================================
if(EXISTS "${IMGUI_DIR}/imgui.cpp")
    add_executable(neost-menu-preview EXCLUDE_FROM_ALL
        tests/android_menu_preview.cpp
        src/android/AndroidMenu.cpp
        "${IMGUI_DIR}/imgui.cpp"
        "${IMGUI_DIR}/imgui_draw.cpp"
        "${IMGUI_DIR}/imgui_tables.cpp"
        "${IMGUI_DIR}/imgui_widgets.cpp"
        "${IMGUI_DIR}/backends/imgui_impl_glfw.cpp"
        "${IMGUI_DIR}/backends/imgui_impl_opengl2.cpp")
    target_include_directories(neost-menu-preview PRIVATE
        "${CMAKE_SOURCE_DIR}/src" "${IMGUI_DIR}" "${IMGUI_DIR}/backends")
    target_link_libraries(neost-menu-preview PRIVATE neost_core glfw ${OPENGL_LIBRARIES})
endif()
