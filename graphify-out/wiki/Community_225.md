# Community 225

> 28 nodes

## Key Concepts

- **Falcon030** (18 connections) — `docs/FALCON_BRINGUP.md`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.onHbl()** (5 connections) — `src/core/Machine.hpp`
- **.vblAtLine()** (5 connections) — `src/core/Videl.hpp`
- **VIDEL** (5 connections) — `docs/FALCON_BRINGUP.md`
- **VIDEL — `Videl.cpp` ↔ `falcon/videl.c` @ a03cd7c3 (ne pas réaligner)** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.restoreFalconLines()** (4 connections) — `src/io/Mfp.hpp`
- **Sonolumineszenz et Electric Night : la VBL du VIDEL au VBB (2026-12-09)** (4 connections) — `docs/CASE_STUDIES.md`
- **Falcon à 68040 générique** (4 connections) — `docs/FALCON_BRINGUP.md`
- **Audio CD** (2 connections) — `docs/FALCON_BRINGUP.md`
- **Démarrer jusqu’au bureau** (2 connections) — `docs/FALCON_BRINGUP.md`
- **Lecteur de CD-ROM** (2 connections) — `docs/FALCON_BRINGUP.md`
- **Sauvegardes d’état** (2 connections) — `docs/FALCON_BRINGUP.md`
- **Ce que montre le banc (2026-12-05)** (1 connections) — `docs/FALCON_BRINGUP.md`
- **Critères de clôture du premier jalon** (1 connections) — `docs/FALCON_BRINGUP.md`
- **Diagnostiquer un défaut intermittent dans Lockup** (1 connections) — `docs/FALCON_BRINGUP.md`
- **Disque IDE** (1 connections) — `docs/FALCON_BRINGUP.md`
- **Disque SCSI** (1 connections) — `docs/FALCON_BRINGUP.md`
- **EmuTOS 512 Kio** (1 connections) — `docs/FALCON_BRINGUP.md`
- **Falcon030 avec DFB1 à 50 MHz** (1 connections) — `docs/FALCON_BRINGUP.md`
- **Reproduire l’identification par TOS** (1 connections) — `docs/FALCON_BRINGUP.md`
- **Systèmes et pilotes réels** (1 connections) — `docs/FALCON_BRINGUP.md`
- **TOS 4.04 d'origine sur le 68040** (1 connections) — `docs/FALCON_BRINGUP.md`
- **Écarts connus, gardés** (1 connections) — `docs/FALCON_BRINGUP.md`
- **Crossbar — écarts de `crossbar.c` corrigés d'après la DevDoc** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 3 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (5 shared connections)
- [Community 167](Community_167.md) (3 shared connections)
- [Community 10](Community_10.md) (1 shared connections)
- [Community 13](Community_13.md) (1 shared connections)
- [Community 162](Community_162.md) (1 shared connections)
- [Community 292](Community_292.md) (1 shared connections)
- [Community 20](Community_20.md) (1 shared connections)
- [Community 176](Community_176.md) (1 shared connections)
- [Community 232](Community_232.md) (1 shared connections)
- [Community 128](Community_128.md) (1 shared connections)
- [Community 112](Community_112.md) (1 shared connections)
- [Community 133](Community_133.md) (1 shared connections)

## Source Files

- `docs/CASE_STUDIES.md`
- `docs/FALCON_BRINGUP.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Machine.hpp`
- `src/core/Videl.hpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 38 (70%)
- INFERRED: 16 (30%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*