<!--
  Brouillon du message de présentation du cœur à l'équipe libretro (anglais). Rien n'est
  envoyé : l'auteur relit, complète les chiffres marqués à vérifier et décide du canal
  (ticket libretro-super, forum, Discord #programming). Faits mesurés et limites seulement,
  aucune promesse. Là où le lieu l'exige, l'auteur écrit son message lui-même
  (docs/outreach.md, règles 4 et 5) : ce texte n'est alors qu'une liste de faits à reprendre.
-->

# NeoST core: request to add it to the libretro buildbot

Hello,

I would like to propose the NeoST core for the libretro buildbot and the core info
repository.

**What it is.** NeoST emulates the Atari ST, STE, Mega ST and Mega STE with a
cycle-exact 68000 (Moira), and the TT030 and Falcon030 with a 68030. The libretro core is
an adapter over the same C++ core as the NeoST desktop emulator. NeoST is developed with
the help of an AI coding assistant; the commits it co-wrote say so in a `Co-Authored-By`
line.

- Source: https://github.com/habib256/neost (GPL-3.0-or-later)
- Core info file: `src/libretro/neost_libretro.info` (SPDX licence, version taken from the
  project, `systemid = "atari_st"`, `database = "Atari - ST"`, all firmware optional)
- Build: `.gitlab-ci.yml` at the top of the repository, using the CMake templates of
  `libretro-infrastructure/ci-templates` with one option, `-DNEOST_LIBRETRO_ONLY=ON`
  (no SDL2, no GLFW, no network code, no downloads at build time). Targets: Windows x64
  (MXE), Linux x86_64 (backports image, GCC 14) and aarch64, macOS x86_64 and arm64,
  Android arm64-v8a, iOS and tvOS arm64.
- Documentation draft for libretro/docs: `packaging/libretro/libretro-docs-neost.md`

**What has been checked.**

- The project's own CI (GitHub Actions) builds the module on Linux x86_64 and aarch64,
  macOS (universal), Windows x86_64 and Android arm64, and runs a bench of
  197 cases through a ctypes frontend on each desktop host (`tools/run_libretro.py`):
  loading every content type, Disc Control, save states replayed frame for frame,
  run-ahead, netplay join, input mapping, non-ASCII paths.
- The iOS and tvOS modules were compiled with the 26.2 SDKs (minimum 13.0) without
  warnings; they have not been run on a device.
- In RetroArch 1.22.2 on macOS: save and load state, rewind, run-ahead (second instance),
  disk swapping through Disc Control, pause, quit and reload were exercised.
- Two RetroArch 1.22.2 instances in netplay on one Mac (ST, TT030 and Falcon030): every state
  check matched, and a check altered on purpose was detected (`tools/retroarch_netplay.py`).
- The core needs no BIOS (EmuTOS is built in), never writes to the content's folder
  (floppies, hard disks and program folders are copied once to the save directory), and
  ignores the environment variables the emulator uses for its own tests, so netplay
  peers emulate the same machine.

**Known limits.**

- `is_experimental` is currently `"true"` in the info file.
- The Windows module has not been run in RetroArch on Windows by me; it is built and
  benched by the CI.
- RetroAchievements has not been tested in RetroArch; the ST RAM is published through the
  memory map.
- The Android module is built by the CI; it has not been run in RetroArch on a device.
- Netplay: RetroArch does not send core options, so both players need the same options.
  A program started as C: keeps its files outside the state; both players need the same
  folder. The core warns when the two copies of C: were made from different contents, but
  not when only the game's own saves differ.
- The floppy drive sounds shipped in the zip come from Steem SSE (freeware, recorded by
  Stefan jL); no licence is written for the samples themselves.
- The libretro core shares its emulation with the desktop NeoST; compatibility notes
  and known issues are tracked in the repository (`TODO.md`).

As I understand the process, the buildbot reads cores from a mirror on
git.libretro.com. Could an administrator create one for this repository? The info file
(for `dist/info` in libretro-super) and the documentation page (for libretro/docs) are
drafted in the repository.

Thank you for your time.

VERHILLE Arnaud
