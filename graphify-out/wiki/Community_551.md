# Community 551

> 9 nodes

## Key Concepts

- **main()** (8 connections) — `tests/nat_backend_test.cpp`
- **NatBackend::available()** (6 connections) — `src/net/NatBackend.cpp`
- **nat_backend_test.cpp** (6 connections) — `tests/nat_backend_test.cpp`
- **.recv()** (4 connections) — `src/net/NatBackend.hpp`
- **.send()** (3 connections) — `src/net/NatBackend.hpp`
- **check()** (2 connections) — `tests/nat_backend_test.cpp`
- **vector** (1 connections)
- **natpacket** (1 connections)
- **socketcompat** (1 connections)

## Relationships

- [Community 40](Community_40.md) (4 shared connections)
- [Community 820](Community_820.md) (4 shared connections)
- [Community 377](Community_377.md) (3 shared connections)
- [Community 541](Community_541.md) (1 shared connections)
- [Community 405](Community_405.md) (1 shared connections)
- [Community 757](Community_757.md) (1 shared connections)

## Source Files

- `src/net/NatBackend.cpp`
- `src/net/NatBackend.hpp`
- `tests/nat_backend_test.cpp`

## Audit Trail

- EXTRACTED: 18 (78%)
- INFERRED: 5 (22%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*