# Community 101

> 34 nodes

## Key Concepts

- **main()** (54 connections) — `src/android/main_android.cpp`
- **switchRom()** (16 connections) — `src/android/main_android.cpp`
- **.frameCycles()** (12 connections) — `src/core/Machine.hpp`
- **string** (12 connections)
- **prepareData()** (9 connections) — `src/android/main_android.cpp`
- **applyOutput()** (8 connections) — `src/android/main_android.cpp`
- **loadDongles()** (8 connections) — `src/android/main_android.cpp`
- **writeFileAtomic()** (8 connections) — `src/android/main_android.cpp`
- **presentAudio()** (8 connections) — `src/libretro/neost_libretro.cpp`
- **.falconAudio()** (7 connections) — `src/core/Machine.hpp`
- **.setFalconOutput()** (7 connections) — `src/core/Machine.hpp`
- **Machine** (7 connections)
- **saveDongles()** (6 connections) — `src/android/main_android.cpp`
- **produceAudioFrame()** (6 connections) — `src/web/main_web.cpp`
- **.setTtSpeaker()** (5 connections) — `src/core/Machine.hpp`
- **copyAsset()** (5 connections) — `src/android/main_android.cpp`
- **produceAudioFrame()** (5 connections) — `src/android/main_android.cpp`
- **readAsset()** (5 connections) — `src/android/main_android.cpp`
- **readSmallFile()** (5 connections) — `src/android/main_android.cpp`
- **drainAudio()** (5 connections) — `src/libretro/neost_libretro.cpp`
- **App::soundOutputApply()** (4 connections) — `src/gui/App.cpp`
- **saveHw()** (4 connections) — `src/android/main_android.cpp`
- **saveRomChoice()** (4 connections) — `src/android/main_android.cpp`
- **cancelPendingInput()** (3 connections) — `src/android/main_android.cpp`
- **fileSize()** (3 connections) — `src/android/main_android.cpp`
- *... and 9 more nodes in this community*

## Relationships

- [Community 481](Community_481.md) (24 shared connections)
- [Community 93](Community_93.md) (8 shared connections)
- [Community 496](Community_496.md) (7 shared connections)
- [Community 175](Community_175.md) (7 shared connections)
- [Community 10](Community_10.md) (6 shared connections)
- [Community 214](Community_214.md) (6 shared connections)
- [Community 172](Community_172.md) (6 shared connections)
- [Community 121](Community_121.md) (4 shared connections)
- [Community 314](Community_314.md) (4 shared connections)
- [Community 174](Community_174.md) (3 shared connections)
- [Community 190](Community_190.md) (3 shared connections)
- [Community 248](Community_248.md) (3 shared connections)

## Source Files

- `src/android/main_android.cpp`
- `src/core/Machine.hpp`
- `src/gui/App.cpp`
- `src/libretro/neost_libretro.cpp`
- `src/web/main_web.cpp`

## Audit Trail

- EXTRACTED: 102 (59%)
- INFERRED: 71 (41%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*