# Community 503

> 11 nodes

## Key Concepts

- **main()** (8 connections) — `tests/nat_backend_test.cpp`
- **.open()** (7 connections) — `src/net/NatBackend.hpp`
- **NatBackend::available()** (6 connections) — `src/net/NatBackend.cpp`
- **nat_backend_test.cpp** (6 connections) — `tests/nat_backend_test.cpp`
- **.recv()** (4 connections) — `src/net/NatBackend.hpp`
- **.send()** (3 connections) — `src/net/NatBackend.hpp`
- **check()** (2 connections) — `tests/nat_backend_test.cpp`
- **vector** (1 connections)
- **Options** (1 connections)
- **natpacket** (1 connections)
- **socketcompat** (1 connections)

## Relationships

- [Community 40](Community_40.md) (5 shared connections)
- [Community 475](Community_475.md) (4 shared connections)
- [Community 275](Community_275.md) (4 shared connections)
- [Community 327](Community_327.md) (2 shared connections)
- [Community 588](Community_588.md) (1 shared connections)
- [Community 245](Community_245.md) (1 shared connections)
- [Community 397](Community_397.md) (1 shared connections)

## Source Files

- `src/net/NatBackend.cpp`
- `src/net/NatBackend.hpp`
- `tests/nat_backend_test.cpp`

## Audit Trail

- EXTRACTED: 21 (72%)
- INFERRED: 8 (28%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*