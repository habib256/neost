# Community 823

> 9 nodes

## Key Concepts

- **17. Falcon030 — socle, 68040, DSP56001, Crossbar, IDE et NVRAM, SCSI, VIDEL** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.onFalconScsiEvent()** (3 connections) — `src/io/Fdc.hpp`
- **DSP56001 — écarts de `dsp_cpu.c`/`dsp_core.c` corrigés d'après le manuel** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Falcon030 — refermés** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **SCSI du Falcon — `Fdc.cpp` (mode HDC), `Ncr5380.cpp` ↔ `ncr5380.c`, `hdc.c`, `fdc.c` (ne pas réaligner)** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Bande passante de la ST-RAM en True Color : NemBench 2.1 (écart voulu, ne pas réaligner)** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Crossbar — écarts de `crossbar.c` corrigés d'après la DevDoc** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **DSP56001 — débit du port hôte et du calcul interne : DSPBench 3.0b** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Falcon à 68040 générique — `Cpu68k.cpp`, `Bus.hpp` ↔ `tos.c`, `cpu/memory.c`, `ioMemTabFalcon.c` @ `36a8acf0`** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 12](Community_12.md) (2 shared connections)
- [Community 7](Community_7.md) (1 shared connections)
- [Community 64](Community_64.md) (1 shared connections)
- [Community 82](Community_82.md) (1 shared connections)
- [Community 3](Community_3.md) (1 shared connections)
- [Community 133](Community_133.md) (1 shared connections)
- [Community 131](Community_131.md) (1 shared connections)
- [Community 353](Community_353.md) (1 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 13 (76%)
- INFERRED: 4 (24%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*