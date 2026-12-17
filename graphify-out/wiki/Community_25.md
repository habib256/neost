# Community 25

> 70 nodes

## Key Concepts

- **MidiAcia** (57 connections) — `src/io/MidiAcia.hpp`
- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **.setRxSource()** (12 connections) — `src/io/MidiAcia.hpp`
- **.write8()** (12 connections) — `src/io/MidiAcia.hpp`
- **7. IKBD / ACIA / MIDI (acia.c, ikbd.c, midi.c)** (11 connections) — `docs/HATARI_MAPPING.md`
- **.reset()** (10 connections) — `src/io/MidiAcia.hpp`
- **.serialize()** (10 connections) — `src/io/MidiAcia.hpp`
- **.advanceTx()** (9 connections) — `src/io/MidiAcia.hpp`
- **10. GEMDOS HD / cartouche / RTC / SCU / joysticks (gemdos.c, cart.c, rtc.c, scu_vme.c, joy.c)** (8 connections) — `docs/HATARI_MAPPING.md`
- **MidiAcia::onRxPace()** (7 connections) — `src/io/MidiAcia.cpp`
- **.setMidiSinkTimed()** (7 connections) — `src/io/MidiAcia.hpp`
- **.peripheralReset()** (6 connections) — `src/core/Bus.hpp`
- **.emitTx()** (6 connections) — `src/io/MidiAcia.hpp`
- **.raiseIfReady()** (6 connections) — `src/io/MidiAcia.hpp`
- **.txBitCycles()** (6 connections) — `src/io/MidiAcia.hpp`
- **9. CPU / cycles / ordonnanceur (cycInt.c, cycles.c, clocks_timings.c, hatari-glue.c, newcpu.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **.nextTxEdge()** (5 connections) — `src/io/MidiAcia.hpp`
- **App::midiRingApply()** (5 connections) — `src/gui/App.cpp`
- **MidiAcia::armRxPace()** (5 connections) — `src/io/MidiAcia.cpp`
- **.setScheduler()** (5 connections) — `src/io/MidiAcia.hpp`
- **.armRxPace()** (4 connections) — `src/io/MidiAcia.hpp`
- **.txData()** (4 connections) — `src/io/MidiAcia.hpp`
- **.destinations()** (4 connections) — `src/audio/MidiOutHost.hpp`
- **.setAciaLineMidi()** (4 connections) — `src/io/Mfp.hpp`
- **MidiAcia::onTxEmpty()** (4 connections) — `src/io/MidiAcia.cpp`
- *... and 45 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (19 shared connections)
- [Community 319](Community_319.md) (13 shared connections)
- [Community 592](Community_592.md) (10 shared connections)
- [Community 165](Community_165.md) (8 shared connections)
- [Community 9](Community_9.md) (5 shared connections)
- [Community 292](Community_292.md) (5 shared connections)
- [Community 44](Community_44.md) (3 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 405](Community_405.md) (2 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 71](Community_71.md) (2 shared connections)
- [Community 541](Community_541.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/EXTENSIONS.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `src/audio/MidiOutHost.hpp`
- `src/core/Bus.hpp`
- `src/gui/App.cpp`
- `src/io/GemdosHd.hpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `src/io/MidiAcia.hpp`

## Audit Trail

- EXTRACTED: 112 (55%)
- INFERRED: 93 (45%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*