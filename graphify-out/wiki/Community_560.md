# Community 560

> 33 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **.setIntrqLine()** (10 connections) — `src/io/Fdc.hpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **Refermés** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (6 connections) — `CHANGELOG.md`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.setFdcLine()** (5 connections) — `src/io/Mfp.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **Bus prêté à un DMA, BR/BG (2026-11-11)** (4 connections) — `docs/FX68K_BENCH.md`
- **.acsiDmaTransfer()** (3 connections) — `src/io/Fdc.hpp`
- **.noteFifoFlush()** (3 connections) — `src/io/Fdc.hpp`
- **.dmaError()** (3 connections) — `src/io/Acsi.hpp`
- **Fdc::clearHdcIrq()** (3 connections) — `src/io/Fdc.cpp`
- **Fdc::fdcClearIrq()** (3 connections) — `src/io/Fdc.cpp`
- **Fdc::onAcsiIrq()** (3 connections) — `src/io/Fdc.cpp`
- **Patchs TOS : ce qu'ils contournent (audit du 2026-11-04)** (3 connections) — `docs/HATARI_AUTOMATION.md`
- **SCSI du TT** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.onAcsiIrq()** (2 connections) — `src/io/Fdc.hpp`
- **.byteCount()** (2 connections) — `src/io/Acsi.hpp`
- *... and 8 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (18 shared connections)
- [Community 499](Community_499.md) (16 shared connections)
- [Community 14](Community_14.md) (10 shared connections)
- [Community 103](Community_103.md) (9 shared connections)
- [Community 26](Community_26.md) (5 shared connections)
- [Community 548](Community_548.md) (5 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 195](Community_195.md) (4 shared connections)
- [Community 71](Community_71.md) (3 shared connections)
- [Community 27](Community_27.md) (2 shared connections)
- [Community 481](Community_481.md) (2 shared connections)
- [Community 191](Community_191.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_AUTOMATION.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 57 (44%)
- INFERRED: 74 (56%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*