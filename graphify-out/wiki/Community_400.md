# Community 400

> 16 nodes

## Key Concepts

- **main()** (19 connections) — `tests/hayes_modem_logic.cpp`
- **.setRs232LineSink()** (5 connections) — `src/core/Machine.hpp`
- **.portALines()** (5 connections) — `src/core/YM2149.hpp`
- **.setConnectorForTest()** (4 connections) — `src/net/HayesModem.hpp`
- **.listenPort()** (4 connections) — `src/net/HayesModem.hpp`
- **.setPortALineSink()** (4 connections) — `src/core/YM2149.hpp`
- **.rxRoom()** (3 connections) — `src/net/HayesModem.cpp`
- **.hostRxRoom()** (3 connections) — `src/io/Scc.hpp`
- **TtLan::lanSelected()** (3 connections) — `src/headless/TtLan.cpp`
- **peerSeesEof()** (3 connections) — `tests/hayes_modem_logic.cpp`
- **.connected()** (2 connections) — `src/net/HayesModem.hpp`
- **.dataMode()** (2 connections) — `src/net/HayesModem.hpp`
- **.ringing()** (2 connections) — `src/net/HayesModem.hpp`
- **expect()** (2 connections) — `tests/hayes_modem_logic.cpp`
- **function** (2 connections)
- **Connector** (1 connections)

## Relationships

- [Community 56](Community_56.md) (10 shared connections)
- [Community 47](Community_47.md) (6 shared connections)
- [Community 255](Community_255.md) (3 shared connections)
- [Community 10](Community_10.md) (3 shared connections)
- [Community 402](Community_402.md) (3 shared connections)
- [Community 28](Community_28.md) (3 shared connections)
- [Community 136](Community_136.md) (1 shared connections)
- [Community 58](Community_58.md) (1 shared connections)
- [Community 13](Community_13.md) (1 shared connections)
- [Community 353](Community_353.md) (1 shared connections)
- [Community 227](Community_227.md) (1 shared connections)
- [Community 467](Community_467.md) (1 shared connections)

## Source Files

- `src/core/Machine.hpp`
- `src/core/YM2149.hpp`
- `src/headless/TtLan.cpp`
- `src/io/Scc.hpp`
- `src/net/HayesModem.cpp`
- `src/net/HayesModem.hpp`
- `tests/hayes_modem_logic.cpp`

## Audit Trail

- EXTRACTED: 26 (53%)
- INFERRED: 23 (47%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*