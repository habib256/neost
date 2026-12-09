# Community 136

> 152 nodes

## Key Concepts

- **Frame** (72 connections) — `src/gui/AppLoop.cpp`
- **App** (47 connections)
- **saveConfig()** (40 connections) — `src/gui/App.cpp`
- **appLoop()** (28 connections) — `src/gui/AppLoop.cpp`
- **.mouseEvent()** (21 connections) — `src/core/Machine.hpp`
- **runKioskMenu()** (20 connections) — `src/gui/AppLoop.cpp`
- **drawStatusBar()** (19 connections) — `src/gui/AppLoop.cpp`
- **.switchKioskMode()** (18 connections) — `src/gui/App.hpp`
- **.mountedPath()** (18 connections) — `src/io/Fdc.hpp`
- **drawSideWindows()** (18 connections) — `src/gui/AppLoop.cpp`
- **appShutdown()** (17 connections) — `src/gui/AppLoop.cpp`
- **drawMenuBar()** (17 connections) — `src/gui/AppLoop.cpp`
- **KioskNav** (16 connections) — `src/gui/AppLoop.cpp`
- **.keyEvent()** (16 connections) — `src/core/Machine.hpp`
- **drawDesktopChrome()** (16 connections) — `src/gui/AppLoop.cpp`
- **.colorMonitor()** (14 connections) — `src/io/Mfp.hpp`
- **applyRequests()** (14 connections) — `src/gui/AppLoop.cpp`
- **consumeConfigRequests()** (13 connections) — `src/gui/AppLoop.cpp`
- **consumeStorageRequests()** (12 connections) — `src/gui/AppLoop.cpp`
- **drawToolbar()** (12 connections) — `src/gui/AppLoop.cpp`
- **loadQuickState()** (11 connections) — `src/gui/AppLoop.cpp`
- **applyHostRequests()** (10 connections) — `src/gui/AppLoop.cpp`
- **consumeMachineRequests()** (10 connections) — `src/gui/AppLoop.cpp`
- **pollMidiDevices()** (10 connections) — `src/gui/AppLoop.cpp`
- **kioskScanDisks()** (10 connections) — `src/gui/KioskMenu.cpp`
- *... and 127 more nodes in this community*

## Relationships

- [Community 42](Community_42.md) (64 shared connections)
- [Community 550](Community_550.md) (62 shared connections)
- [Community 10](Community_10.md) (18 shared connections)
- [Community 175](Community_175.md) (17 shared connections)
- [Community 62](Community_62.md) (16 shared connections)
- [Community 1](Community_1.md) (12 shared connections)
- [Community 58](Community_58.md) (10 shared connections)
- [Community 189](Community_189.md) (8 shared connections)
- [Community 94](Community_94.md) (7 shared connections)
- [Community 158](Community_158.md) (7 shared connections)
- [Community 287](Community_287.md) (6 shared connections)
- [Community 373](Community_373.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `extern/moira/Moira/FPU/FpuEnv.h`
- `src/audio/Audio.hpp`
- `src/core/Bus.hpp`
- `src/core/Machine.hpp`
- `src/core/Rewind.hpp`
- `src/gui/App.cpp`
- `src/gui/App.hpp`
- `src/gui/AppLoop.cpp`
- `src/gui/InputCallbacks.cpp`
- `src/gui/JoyMap.cpp`
- `src/gui/KeyboardWindow.cpp`
- `src/gui/KioskMenu.cpp`
- `src/gui/NavRepeat.hpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/main.cpp`
- `src/util/DesktopPointer.hpp`

## Audit Trail

- EXTRACTED: 343 (54%)
- INFERRED: 295 (46%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*