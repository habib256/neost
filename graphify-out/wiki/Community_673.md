# Community 673

> 12 nodes

## Key Concepts

- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **.fdcToBusChained()** (6 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (5 connections) — `src/io/Fdc.hpp`
- **.setFalconWiring()** (4 connections) — `src/io/Mfp.hpp`
- **.onFalconScsiEvent()** (3 connections) — `src/io/Fdc.hpp`
- **.setPclkHz()** (2 connections) — `src/io/Scc.hpp`
- **SCSI du Falcon — `Fdc.cpp` (mode HDC), `Ncr5380.cpp` ↔ `ncr5380.c`, `hdc.c`, `fdc.c` (ne pas réaligner)** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Crossbar — écarts de `crossbar.c` corrigés d'après la DevDoc** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Falcon à 68040 générique — `Cpu68k.cpp`, `Bus.hpp` ↔ `tos.c`, `cpu/memory.c`, `ioMemTabFalcon.c` @ `36a8acf0`** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 12](Community_12.md) (11 shared connections)
- [Community 418](Community_418.md) (2 shared connections)
- [Community 6](Community_6.md) (1 shared connections)
- [Community 505](Community_505.md) (1 shared connections)
- [Community 818](Community_818.md) (1 shared connections)
- [Community 752](Community_752.md) (1 shared connections)
- [Community 131](Community_131.md) (1 shared connections)
- [Community 64](Community_64.md) (1 shared connections)
- [Community 539](Community_539.md) (1 shared connections)
- [Community 244](Community_244.md) (1 shared connections)
- [Community 136](Community_136.md) (1 shared connections)
- [Community 292](Community_292.md) (1 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`

## Audit Trail

- EXTRACTED: 24 (60%)
- INFERRED: 16 (40%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*