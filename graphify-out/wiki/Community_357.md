# Community 357

> 44 nodes

## Key Concepts

- **.mouseEvent()** (23 connections) — `src/core/Machine.hpp`
- **InputCallbacks.cpp** (21 connections) — `src/gui/InputCallbacks.cpp`
- **.switchKioskMode()** (19 connections) — `src/gui/App.hpp`
- **.applyHostInput()** (12 connections) — `src/core/Machine.hpp`
- **.desktopMouseMove()** (10 connections) — `src/core/Machine.hpp`
- **applyHostRequests()** (10 connections) — `src/gui/AppLoop.cpp`
- **feedMouse()** (9 connections) — `src/gui/AppLoop.cpp`
- **App::toggleFullscreen()** (8 connections) — `src/gui/App.cpp`
- **.setJoysticks()** (8 connections) — `src/core/Machine.hpp`
- **.reset()** (8 connections) — `src/util/DesktopPointer.hpp`
- **.mountedCartPath()** (7 connections) — `src/core/Bus.hpp`
- **hostCursorPos()** (7 connections) — `src/gui/InputCallbacks.cpp`
- **onKey()** (7 connections) — `src/gui/InputCallbacks.cpp`
- **inputTap_** (7 connections) — `src/core/Machine.hpp`
- **GLFWwindow** (7 connections)
- **.setStePadInput()** (6 connections) — `src/core/Bus.hpp`
- **onMouseButton()** (6 connections) — `src/gui/InputCallbacks.cpp`
- **.setLatencyMs()** (5 connections) — `src/audio/Audio.hpp`
- **.setParallelJoysticks()** (5 connections) — `src/core/Machine.hpp`
- **.setStePads()** (5 connections) — `src/core/Machine.hpp`
- **hostButtonDown()** (5 connections) — `src/gui/InputCallbacks.cpp`
- **hostKeyDown()** (5 connections) — `src/gui/InputCallbacks.cpp`
- **Mode kiosk — invariants d'implémentation (`gui/AppInit.cpp`, `gui/AppLoop.cpp`, `gui/KioskMenu.cpp`)** (5 connections) — `DEV.md`
- **15. E/S : imprimante, joypads, joysticks — `Machine.cpp`, `StePads.hpp`, `JoystickInput.hpp` ↔ `psg.c`, `printer.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.setStePadAnalog()** (4 connections) — `src/core/Bus.hpp`
- *... and 19 more nodes in this community*

## Relationships

- [Community 541](Community_541.md) (25 shared connections)
- [Community 10](Community_10.md) (10 shared connections)
- [Community 67](Community_67.md) (8 shared connections)
- [Community 42](Community_42.md) (6 shared connections)
- [Community 314](Community_314.md) (5 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 1](Community_1.md) (3 shared connections)
- [Community 242](Community_242.md) (3 shared connections)
- [Community 7](Community_7.md) (3 shared connections)
- [Community 228](Community_228.md) (3 shared connections)
- [Community 61](Community_61.md) (3 shared connections)
- [Community 428](Community_428.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/audio/Audio.hpp`
- `src/core/Bus.hpp`
- `src/core/Machine.hpp`
- `src/gui/App.cpp`
- `src/gui/App.hpp`
- `src/gui/AppLoop.cpp`
- `src/gui/InputCallbacks.cpp`
- `src/io/Ikbd.hpp`
- `src/util/DesktopPointer.hpp`

## Audit Trail

- EXTRACTED: 86 (45%)
- INFERRED: 105 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*