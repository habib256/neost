# Community 400

> 10 nodes

## Key Concepts

- **main()** (18 connections) — `tests/hayes_modem_logic.cpp`
- **.listenPort()** (4 connections) — `src/net/HayesModem.hpp`
- **.rxRoom()** (3 connections) — `src/net/HayesModem.cpp`
- **.hostRxRoom()** (3 connections) — `src/io/Scc.hpp`
- **dialCmd()** (3 connections) — `tests/hayes_modem_logic.cpp`
- **peerSeesEof()** (3 connections) — `tests/hayes_modem_logic.cpp`
- **.connected()** (2 connections) — `src/net/HayesModem.hpp`
- **.dataMode()** (2 connections) — `src/net/HayesModem.hpp`
- **.ringing()** (2 connections) — `src/net/HayesModem.hpp`
- **expect()** (2 connections) — `tests/hayes_modem_logic.cpp`

## Relationships

- [Community 56](Community_56.md) (5 shared connections)
- [Community 291](Community_291.md) (5 shared connections)
- [Community 100](Community_100.md) (3 shared connections)
- [Community 496](Community_496.md) (2 shared connections)
- [Community 48](Community_48.md) (1 shared connections)
- [Community 214](Community_214.md) (1 shared connections)
- [Community 175](Community_175.md) (1 shared connections)
- [Community 88](Community_88.md) (1 shared connections)
- [Community 227](Community_227.md) (1 shared connections)
- [Community 241](Community_241.md) (1 shared connections)
- [Community 28](Community_28.md) (1 shared connections)
- [Community 39](Community_39.md) (1 shared connections)

## Source Files

- `src/io/Scc.hpp`
- `src/net/HayesModem.cpp`
- `src/net/HayesModem.hpp`
- `tests/hayes_modem_logic.cpp`

## Audit Trail

- EXTRACTED: 16 (48%)
- INFERRED: 17 (52%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*