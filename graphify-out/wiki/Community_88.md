# Community 88

> 101 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (23 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_transfer_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **dmaAddressMask()** (10 connections) — `src/io/Fdc.cpp`
- **.status()** (9 connections) — `src/io/Acsi.hpp`
- **.megaSteCacheFlushIfEnabled()** (9 connections) — `src/core/Bus.hpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **.triggerBusError()** (7 connections) — `src/core/Cpu68k.hpp`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **12. CPU 68000 et intégration — `Cpu68k.cpp`, `extern/moira` ↔ `cpu/newcpu.c`, `gencpu.c`, `hatari-glue.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.peripheralReset()** (6 connections) — `src/core/Bus.hpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.mode()** (5 connections) — `tests/acsi_transfer_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.acsiDmaTransfer()** (4 connections) — `src/io/Fdc.hpp`
- *... and 76 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (58 shared connections)
- [Community 103](Community_103.md) (18 shared connections)
- [Community 14](Community_14.md) (14 shared connections)
- [Community 243](Community_243.md) (8 shared connections)
- [Community 627](Community_627.md) (7 shared connections)
- [Community 548](Community_548.md) (6 shared connections)
- [Community 39](Community_39.md) (5 shared connections)
- [Community 200](Community_200.md) (5 shared connections)
- [Community 241](Community_241.md) (5 shared connections)
- [Community 176](Community_176.md) (5 shared connections)
- [Community 168](Community_168.md) (5 shared connections)
- [Community 233](Community_233.md) (5 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_sector_size_switch_logic.cpp`

## Audit Trail

- EXTRACTED: 152 (39%)
- INFERRED: 240 (61%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*