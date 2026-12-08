# Community 128

> 36 nodes

## Key Concepts

- **MidiRing** (40 connections) — `src/net/MidiRing.hpp`
- **main()** (11 connections) — `tests/midi_ring_logic.cpp`
- **.sendByte()** (6 connections) — `src/net/MidiRing.hpp`
- **ingestChecks()** (6 connections) — `tests/midi_ring_logic.cpp`
- **.encode()** (5 connections) — `src/net/MidiRing.hpp`
- **.tryPop()** (5 connections) — `src/net/MidiRing.hpp`
- **.flush()** (4 connections) — `src/net/MidiRing.hpp`
- **.poll()** (4 connections) — `src/net/MidiRing.hpp`
- **.open()** (3 connections) — `src/net/MidiRing.hpp`
- **MidiRing::close()** (3 connections) — `src/net/MidiRing.cpp`
- **putBe32()** (2 connections) — `src/net/MidiRing.cpp`
- **.close()** (1 connections) — `src/net/MidiRing.hpp`
- **.ok()** (1 connections) — `src/net/MidiRing.hpp`
- **vector** (1 connections)
- **deque** (1 connections)
- **string** (1 connections)
- **vector** (1 connections)
- **fd_** (1 connections) — `src/net/MidiRing.hpp`
- **haveOldSession_** (1 connections) — `src/net/MidiRing.hpp`
- **haveSrc_** (1 connections) — `src/net/MidiRing.hpp`
- **jitter_** (1 connections) — `src/net/MidiRing.hpp`
- **kDefaultListen** (1 connections) — `src/net/MidiRing.hpp`
- **kHeader** (1 connections) — `src/net/MidiRing.hpp`
- **kMaxPayload** (1 connections) — `src/net/MidiRing.hpp`
- **kRelatchMs** (1 connections) — `src/net/MidiRing.hpp`
- *... and 11 more nodes in this community*

## Relationships

- [Community 47](Community_47.md) (9 shared connections)
- [Community 140](Community_140.md) (4 shared connections)
- [Community 550](Community_550.md) (3 shared connections)
- [Community 67](Community_67.md) (3 shared connections)
- [Community 142](Community_142.md) (1 shared connections)
- [Community 214](Community_214.md) (1 shared connections)
- [Community 220](Community_220.md) (1 shared connections)
- [Community 18](Community_18.md) (1 shared connections)
- [Community 627](Community_627.md) (1 shared connections)

## Source Files

- `src/net/MidiRing.cpp`
- `src/net/MidiRing.hpp`
- `tests/midi_ring_logic.cpp`

## Audit Trail

- EXTRACTED: 48 (70%)
- INFERRED: 21 (30%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*