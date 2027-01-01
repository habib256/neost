# Community 823

> 10 nodes

## Key Concepts

- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **.fdcToBusChained()** (6 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (5 connections) — `src/io/Fdc.hpp`
- **DSP56001 — écarts de `dsp_cpu.c`/`dsp_core.c` corrigés d'après le manuel** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **SCSI du Falcon — `Fdc.cpp` (mode HDC), `Ncr5380.cpp` ↔ `ncr5380.c`, `hdc.c`, `fdc.c` (ne pas réaligner)** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Crossbar — écarts de `crossbar.c` corrigés d'après la DevDoc** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Falcon à 68040 générique — `Cpu68k.cpp`, `Bus.hpp` ↔ `tos.c`, `cpu/memory.c`, `ioMemTabFalcon.c` @ `36a8acf0`** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 12](Community_12.md) (6 shared connections)
- [Community 683](Community_683.md) (3 shared connections)
- [Community 61](Community_61.md) (1 shared connections)
- [Community 13](Community_13.md) (1 shared connections)
- [Community 64](Community_64.md) (1 shared connections)
- [Community 539](Community_539.md) (1 shared connections)
- [Community 3](Community_3.md) (1 shared connections)
- [Community 133](Community_133.md) (1 shared connections)
- [Community 131](Community_131.md) (1 shared connections)
- [Community 438](Community_438.md) (1 shared connections)
- [Community 136](Community_136.md) (1 shared connections)
- [Community 676](Community_676.md) (1 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 20 (56%)
- INFERRED: 16 (44%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*