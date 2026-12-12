# Community 481

> 47 nodes

## Key Concepts

- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (7 connections) — `CHANGELOG.md`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **10. RTC RP5C15 (Mega ST, Mega STE) — `Rtc.cpp` ↔ `rtc.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **11. FPU MC68881 (Mega STE) — `Fpu.cpp`, `SoftFloatX80.hpp`, `SoftFloatFpsp.hpp`, `SoftFloatDecimal.hpp` ↔ `fpp.c`, `softfloat/`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **14. TOS et configuration — `Machine.cpp` ↔ `tos.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **15. E/S : imprimante, joypads, joysticks — `Machine.cpp`, `StePads.hpp`, `JoystickInput.hpp` ↔ `psg.c`, `printer.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **Bus prêté à un DMA, BR/BG (2026-11-11)** (4 connections) — `docs/FX68K_BENCH.md`
- **.noteFifoFlush()** (3 connections) — `src/io/Fdc.hpp`
- **.registerWait()** (3 connections) — `src/io/Fdc.hpp`
- **SCSI du TT** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.acsiDmaTransfer()** (2 connections) — `src/io/Fdc.hpp`
- **.densityFactor()** (2 connections) — `src/io/Fdc.hpp`
- **.fifoPull()** (2 connections) — `src/io/Fdc.hpp`
- **.foundIdHasNoData()** (2 connections) — `src/io/Fdc.hpp`
- **.onAcsiIrq()** (2 connections) — `src/io/Fdc.hpp`
- **.onFdcEvent()** (2 connections) — `src/io/Fdc.hpp`
- **.writeTrackStx()** (2 connections) — `src/io/Fdc.hpp`
- **Annexe — où sont passées les anciennes sections** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 22 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (13 shared connections)
- [Community 71](Community_71.md) (6 shared connections)
- [Community 499](Community_499.md) (6 shared connections)
- [Community 79](Community_79.md) (6 shared connections)
- [Community 509](Community_509.md) (2 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 87](Community_87.md) (2 shared connections)
- [Community 272](Community_272.md) (2 shared connections)
- [Community 10](Community_10.md) (2 shared connections)
- [Community 103](Community_103.md) (2 shared connections)
- [Community 298](Community_298.md) (2 shared connections)
- [Community 27](Community_27.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 68 (60%)
- INFERRED: 46 (40%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*