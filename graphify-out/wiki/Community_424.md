# Community 424

> 32 nodes

## Key Concepts

- **.readControl()** (11 connections) — `src/io/Scc.hpp`
- **SCC Z85C30 (Mega STE, TT, Falcon)** (9 connections) — `docs/IMPLEMENTED.md`
- **.doIACK()** (7 connections) — `src/io/Scc.hpp`
- **.readDataReg()** (7 connections) — `src/io/Scc.hpp`
- **SCC et SCU — écarts voulus (ne pas réaligner)** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **SCC : correspondance du manuel Zilog UM0109 et de MAME avec le code** (7 connections) — `docs/IMPLEMENTED.md`
- **.specialMask()** (6 connections) — `src/io/Scc.hpp`
- **.handleRead()** (5 connections) — `src/io/Scc.hpp`
- **Mega ST / Mega STE — RTC, SCU, cache, SCC** (5 connections) — `docs/IMPLEMENTED.md`
- **.popRx()** (4 connections) — `src/io/Scc.hpp`
- **.processIack()** (4 connections) — `src/io/Scc.hpp`
- **.read8()** (4 connections) — `src/io/Scc.hpp`
- **.updateRR2()** (4 connections) — `src/io/Scc.hpp`
- **.sendingCrc()** (4 connections) — `src/io/Scc.hpp`
- **.setLineIRQ()** (4 connections) — `src/io/Scc.hpp`
- **.reset()** (4 connections) — `src/io/Scu.hpp`
- **9. SCC Z85C30 et SCU (Mega STE) — `Scc.cpp`, `Scu.hpp` ↔ `scc.c`, `scu_vme.c`** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **SCC et SCU — refermés** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRequestA()** (3 connections) — `src/io/Scc.hpp`
- **.syncState()** (3 connections) — `src/io/Scu.hpp`
- **SCC : registres, décodage et validation** (3 connections) — `docs/IMPLEMENTED.md`
- **Scc::getVectorStatus()** (2 connections) — `src/io/Scc.cpp`
- **Scc::processIack()** (2 connections) — `src/io/Scc.cpp`
- **Scc::updateIRQ()** (2 connections) — `src/io/Scc.cpp`
- **SCC et SCU — écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 7 more nodes in this community*

## Relationships

- [Community 608](Community_608.md) (18 shared connections)
- [Community 818](Community_818.md) (12 shared connections)
- [Community 452](Community_452.md) (8 shared connections)
- [Community 641](Community_641.md) (2 shared connections)
- [Community 666](Community_666.md) (2 shared connections)
- [Community 676](Community_676.md) (2 shared connections)
- [Community 27](Community_27.md) (2 shared connections)
- [Community 710](Community_710.md) (1 shared connections)
- [Community 49](Community_49.md) (1 shared connections)
- [Community 3](Community_3.md) (1 shared connections)
- [Community 665](Community_665.md) (1 shared connections)
- [Community 541](Community_541.md) (1 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/io/Scc.cpp`
- `src/io/Scc.hpp`
- `src/io/Scu.hpp`

## Audit Trail

- EXTRACTED: 43 (48%)
- INFERRED: 46 (52%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*