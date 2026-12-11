# Community 272

> 66 nodes

## Key Concepts

- **main()** (54 connections) — `src/android/main_android.cpp`
- **runDueFrames()** (33 connections) — `src/gui/AppLoop.cpp`
- **.mouseEvent()** (21 connections) — `src/core/Machine.hpp`
- **.keyEvent()** (16 connections) — `src/core/Machine.hpp`
- **.enabled()** (12 connections) — `src/io/Isp1160.hpp`
- **string** (12 connections)
- **.frameCycles()** (11 connections) — `src/core/Machine.hpp`
- **Machine::syncDsp()** (9 connections) — `src/core/Machine.cpp`
- **prepareData()** (9 connections) — `src/android/main_android.cpp`
- **applyOutput()** (8 connections) — `src/android/main_android.cpp`
- **loadDongles()** (8 connections) — `src/android/main_android.cpp`
- **writeFileAtomic()** (8 connections) — `src/android/main_android.cpp`
- **drawKeyboardWindow()** (8 connections) — `src/gui/KeyboardWindow.cpp`
- **keyboardWindowReleaseAll()** (8 connections) — `src/gui/KeyboardWindow.cpp`
- **presentAudio()** (8 connections) — `src/libretro/neost_libretro.cpp`
- **App::midiInApply()** (7 connections) — `src/gui/App.cpp`
- **.setFalconOutput()** (7 connections) — `src/core/Machine.hpp`
- **currentDongles()** (7 connections) — `src/android/main_android.cpp`
- **kioskPageKeys()** (7 connections) — `src/gui/AppLoop.cpp`
- **Machine** (7 connections)
- **.setStePadInput()** (6 connections) — `src/core/Bus.hpp`
- **.device()** (6 connections) — `src/io/Isp1160.hpp`
- **.falconAudio()** (6 connections) — `src/core/Machine.hpp`
- **.setJoysticks()** (6 connections) — `src/core/Machine.hpp`
- **saveDongles()** (6 connections) — `src/android/main_android.cpp`
- *... and 41 more nodes in this community*

## Relationships

- [Community 136](Community_136.md) (29 shared connections)
- [Community 65](Community_65.md) (25 shared connections)
- [Community 10](Community_10.md) (20 shared connections)
- [Community 397](Community_397.md) (10 shared connections)
- [Community 718](Community_718.md) (9 shared connections)
- [Community 327](Community_327.md) (9 shared connections)
- [Community 58](Community_58.md) (9 shared connections)
- [Community 174](Community_174.md) (7 shared connections)
- [Community 461](Community_461.md) (7 shared connections)
- [Community 220](Community_220.md) (5 shared connections)
- [Community 27](Community_27.md) (5 shared connections)
- [Community 86](Community_86.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/android/main_android.cpp`
- `src/audio/MidiInHost.hpp`
- `src/audio/MidiOutHost.hpp`
- `src/core/Bus.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/gui/App.cpp`
- `src/gui/AppLoop.cpp`
- `src/gui/InputCallbacks.cpp`
- `src/gui/KeyboardWindow.cpp`
- `src/io/Dsp56001.hpp`
- `src/io/Isp1160.hpp`
- `src/libretro/neost_libretro.cpp`

## Audit Trail

- EXTRACTED: 154 (47%)
- INFERRED: 171 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*