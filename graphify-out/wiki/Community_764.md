# Community 764

> 27 nodes

## Key Concepts

- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **Fdc::onFalconScsiEvent()** (10 connections) — `src/io/Fdc.cpp`
- **dmaAddressMask()** (10 connections) — `src/io/Fdc.cpp`
- **Fdc::falconScsiDma()** (9 connections) — `src/io/Fdc.cpp`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fdcToBusChained()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **.falconScsiDmaReady()** (5 connections) — `src/io/Fdc.hpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **diskDmaCapacity()** (5 connections) — `src/io/Fdc.cpp`
- **3.4 Son — YM2149, DMA STE, Microwire** (5 connections) — `TODO.md`
- **size_t** (4 connections)
- **.onFalconScsiEvent()** (3 connections) — `src/io/Fdc.hpp`
- **.updateReadAddress()** (3 connections) — `src/io/Fdc.hpp`
- **.writeTrackBuffer()** (3 connections) — `src/io/Fdc.hpp`
- **.markDmaRangeError()** (3 connections) — `src/io/Acsi.hpp`
- **.setPclkHz()** (3 connections) — `src/io/Scc.hpp`
- **dmaMaskAddressHigh()** (3 connections) — `src/io/Fdc.cpp`
- **DSP56001 — écarts de `dsp_cpu.c`/`dsp_core.c` corrigés d'après le manuel** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **SCSI du Falcon — `Fdc.cpp` (mode HDC), `Ncr5380.cpp` ↔ `ncr5380.c`, `hdc.c`, `fdc.c` (ne pas réaligner)** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Crossbar — écarts de `crossbar.c` corrigés d'après la DevDoc** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 2 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (20 shared connections)
- [Community 248](Community_248.md) (16 shared connections)
- [Community 264](Community_264.md) (6 shared connections)
- [Community 548](Community_548.md) (5 shared connections)
- [Community 103](Community_103.md) (5 shared connections)
- [Community 6](Community_6.md) (4 shared connections)
- [Community 756](Community_756.md) (2 shared connections)
- [Community 49](Community_49.md) (2 shared connections)
- [Community 71](Community_71.md) (2 shared connections)
- [Community 546](Community_546.md) (2 shared connections)
- [Community 48](Community_48.md) (1 shared connections)
- [Community 24](Community_24.md) (1 shared connections)

## Source Files

- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Scc.hpp`

## Audit Trail

- EXTRACTED: 63 (56%)
- INFERRED: 50 (44%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*