# Community 764

> 13 nodes

## Key Concepts

- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **.fdcToBusChained()** (6 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (5 connections) — `src/io/Fdc.hpp`
- **.setFalconWiring()** (4 connections) — `src/io/Mfp.hpp`
- **.onFalconScsiEvent()** (3 connections) — `src/io/Fdc.hpp`
- **.setPclkHz()** (3 connections) — `src/io/Scc.hpp`
- **DSP56001 — écarts de `dsp_cpu.c`/`dsp_core.c` corrigés d'après le manuel** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **SCSI du Falcon — `Fdc.cpp` (mode HDC), `Ncr5380.cpp` ↔ `ncr5380.c`, `hdc.c`, `fdc.c` (ne pas réaligner)** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Crossbar — écarts de `crossbar.c` corrigés d'après la DevDoc** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Falcon à 68040 générique — `Cpu68k.cpp`, `Bus.hpp` ↔ `tos.c`, `cpu/memory.c`, `ioMemTabFalcon.c` @ `36a8acf0`** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 12](Community_12.md) (11 shared connections)
- [Community 49](Community_49.md) (2 shared connections)
- [Community 6](Community_6.md) (1 shared connections)
- [Community 593](Community_593.md) (1 shared connections)
- [Community 24](Community_24.md) (1 shared connections)
- [Community 423](Community_423.md) (1 shared connections)
- [Community 13](Community_13.md) (1 shared connections)
- [Community 64](Community_64.md) (1 shared connections)
- [Community 410](Community_410.md) (1 shared connections)
- [Community 705](Community_705.md) (1 shared connections)
- [Community 133](Community_133.md) (1 shared connections)
- [Community 131](Community_131.md) (1 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`

## Audit Trail

- EXTRACTED: 24 (56%)
- INFERRED: 19 (44%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*