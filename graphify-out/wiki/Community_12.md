# Community 12

> 147 nodes

## Key Concepts

- **Fdc** (340 connections) — `src/io/Fdc.hpp`
- **.nowCyc()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **.executeCommand()** (13 connections) — `src/io/Fdc.hpp`
- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **Refermés** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.setIntrqLine()** (10 connections) — `src/io/Fdc.hpp`
- **Fdc::onFalconScsiEvent()** (10 connections) — `src/io/Fdc.cpp`
- **Fdc::refreshDriveSide()** (10 connections) — `src/io/Fdc.cpp`
- **Fdc::falconScsiDma()** (9 connections) — `src/io/Fdc.cpp`
- **string** (9 connections)
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.cyclesPerRev()** (8 connections) — `src/io/Fdc.hpp`
- **.rescaleIndex()** (7 connections) — `src/io/Fdc.hpp`
- **.emitSound()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.fdcToBusChained()** (6 connections) — `src/io/Fdc.hpp`
- **.indexCheckUpdate()** (6 connections) — `src/io/Fdc.hpp`
- **.indexInit()** (6 connections) — `src/io/Fdc.hpp`
- **Fdc::indexCheckUpdate()** (6 connections) — `src/io/Fdc.cpp`
- **Fdc::indexInit()** (6 connections) — `src/io/Fdc.cpp`
- **.mountAcsi()** (6 connections) — `src/io/Fdc.hpp`
- **Fdc::rearmIndexWait()** (6 connections) — `src/io/Fdc.cpp`
- *... and 122 more nodes in this community*

## Relationships

- [Community 683](Community_683.md) (79 shared connections)
- [Community 19](Community_19.md) (78 shared connections)
- [Community 756](Community_756.md) (37 shared connections)
- [Community 438](Community_438.md) (23 shared connections)
- [Community 363](Community_363.md) (18 shared connections)
- [Community 418](Community_418.md) (10 shared connections)
- [Community 223](Community_223.md) (9 shared connections)
- [Community 57](Community_57.md) (8 shared connections)
- [Community 103](Community_103.md) (8 shared connections)
- [Community 548](Community_548.md) (8 shared connections)
- [Community 6](Community_6.md) (7 shared connections)
- [Community 711](Community_711.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 442 (77%)
- INFERRED: 135 (23%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*