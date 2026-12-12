# Community 624

> 8 nodes

## Key Concepts

- **main()** (8 connections) — `tests/nat_backend_test.cpp`
- **nat_backend_test.cpp** (6 connections) — `tests/nat_backend_test.cpp`
- **.recv()** (4 connections) — `src/net/NatBackend.hpp`
- **.send()** (3 connections) — `src/net/NatBackend.hpp`
- **check()** (2 connections) — `tests/nat_backend_test.cpp`
- **vector** (1 connections)
- **natpacket** (1 connections)
- **socketcompat** (1 connections)

## Relationships

- [Community 40](Community_40.md) (3 shared connections)
- [Community 49](Community_49.md) (3 shared connections)
- [Community 461](Community_461.md) (2 shared connections)
- [Community 475](Community_475.md) (1 shared connections)
- [Community 573](Community_573.md) (1 shared connections)

## Source Files

- `src/net/NatBackend.hpp`
- `tests/nat_backend_test.cpp`

## Audit Trail

- EXTRACTED: 13 (72%)
- INFERRED: 5 (28%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*