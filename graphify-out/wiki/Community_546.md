# Community 546

> 12 nodes

## Key Concepts

- **main()** (12 connections) — `tests/midi_ring_logic.cpp`
- **hostileChecks()** (8 connections) — `tests/midi_ring_logic.cpp`
- **.encode()** (6 connections) — `src/net/MidiRing.hpp`
- **.sendByte()** (6 connections) — `src/net/MidiRing.hpp`
- **.tryPop()** (6 connections) — `src/net/MidiRing.hpp`
- **ingestChecks()** (6 connections) — `tests/midi_ring_logic.cpp`
- **.poll()** (5 connections) — `src/net/MidiRing.hpp`
- **.flush()** (4 connections) — `src/net/MidiRing.hpp`
- **.open()** (4 connections) — `src/net/MidiRing.hpp`
- **MidiRing::close()** (3 connections) — `src/net/MidiRing.cpp`
- **putBe32()** (2 connections) — `src/net/MidiRing.cpp`
- **vector** (1 connections)

## Relationships

- [Community 40](Community_40.md) (10 shared connections)
- [Community 196](Community_196.md) (7 shared connections)
- [Community 120](Community_120.md) (4 shared connections)
- [Community 733](Community_733.md) (3 shared connections)
- [Community 319](Community_319.md) (2 shared connections)
- [Community 48](Community_48.md) (2 shared connections)
- [Community 128](Community_128.md) (1 shared connections)

## Source Files

- `src/net/MidiRing.cpp`
- `src/net/MidiRing.hpp`
- `tests/midi_ring_logic.cpp`

## Audit Trail

- EXTRACTED: 22 (48%)
- INFERRED: 24 (52%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*