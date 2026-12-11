# Community 185

> 22 nodes

## Key Concepts

- **Refermés** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **dmaAddressMask()** (10 connections) — `src/io/Fdc.cpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **.mediaCopyBytes()** (6 connections) — `src/io/Fdc.hpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (6 connections) — `CHANGELOG.md`
- **Rewind::bytes()** (4 connections) — `src/core/Rewind.cpp`
- **.sectorsCountView()** (4 connections) — `src/io/StxImage.hpp`
- **hasStxSignature()** (4 connections) — `src/io/Fdc.cpp`
- **size_t** (4 connections)
- **Bus prêté à un DMA, BR/BG (2026-11-11)** (4 connections) — `docs/FX68K_BENCH.md`
- **.noteFifoFlush()** (3 connections) — `src/io/Fdc.hpp`
- **dmaMaskAddressHigh()** (3 connections) — `src/io/Fdc.cpp`
- **.indexCheckUpdate()** (2 connections) — `src/io/Fdc.hpp`
- **.registerWait()** (2 connections) — `src/io/Fdc.hpp`
- **.updateWriteSectors()** (2 connections) — `src/io/Fdc.hpp`
- **.updateWriteTrack()** (2 connections) — `src/io/Fdc.hpp`
- **size_t** (1 connections)
- **Scheduler** (1 connections)
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 37](Community_37.md) (14 shared connections)
- [Community 12](Community_12.md) (10 shared connections)
- [Community 9](Community_9.md) (5 shared connections)
- [Community 71](Community_71.md) (4 shared connections)
- [Community 41](Community_41.md) (3 shared connections)
- [Community 14](Community_14.md) (3 shared connections)
- [Community 174](Community_174.md) (2 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 27](Community_27.md) (1 shared connections)
- [Community 589](Community_589.md) (1 shared connections)
- [Community 171](Community_171.md) (1 shared connections)
- [Community 152](Community_152.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/core/Rewind.cpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/StxImage.hpp`

## Audit Trail

- EXTRACTED: 46 (57%)
- INFERRED: 35 (43%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*