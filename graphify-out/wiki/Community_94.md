# Community 94

> 95 nodes

## Key Concepts

- **Audio** (64 connections) — `src/audio/Audio.hpp`
- **.produceFrame()** (26 connections) — `src/audio/Audio.hpp`
- **mixEmulatedFrame()** (21 connections) — `src/core/AudioMix.cpp`
- **FalconAudio** (15 connections) — `src/core/AudioMix.hpp`
- **beamRunStep()** (10 connections) — `src/gui/BeamInspector.cpp`
- **FrameMixBuffers** (8 connections) — `src/core/AudioMix.hpp`
- **.start()** (8 connections) — `src/audio/Audio.hpp`
- **Borne NeoST sur Raspberry Pi — démarrage direct sur l'émulateur** (8 connections) — `packaging/raspberry/README.md`
- **.setLatencyMs()** (5 connections) — `src/audio/Audio.hpp`
- **.clearEvents()** (5 connections) — `src/core/DmaSound.hpp`
- **.clearEvents()** (5 connections) — `src/core/YM2149.hpp`
- **Débogueur du bureau : démarrer sur une scène, dispositions** (5 connections) — `DEV.md`
- **Mode kiosk — invariants d'implémentation (`gui/AppInit.cpp`, `gui/AppLoop.cpp`, `gui/KioskMenu.cpp`)** (5 connections) — `DEV.md`
- **2. Installation** (5 connections) — `packaging/raspberry/README.md`
- **Audio::Audio()** (4 connections) — `src/audio/Audio.cpp`
- **.effectiveLatencyMs()** (4 connections) — `src/audio/Audio.hpp`
- **.setDmaGate()** (4 connections) — `src/audio/Audio.hpp`
- **.setFalconSource()** (4 connections) — `src/audio/Audio.hpp`
- **function** (4 connections)
- **Inspecteur du faisceau (`gui/BeamInspector`, `core/BeamInspect`)** (4 connections) — `DEV.md`
- **.render()** (3 connections) — `src/audio/Mt32Synth.hpp`
- **.setTap()** (3 connections) — `src/audio/Audio.hpp`
- **Borne Raspberry Pi : démarrage direct + latence audio réglable (2026-08-02)** (3 connections) — `docs/archive/CHANGELOG_0.5_et_avant.md`
- **0. Avant tout : mesurer d'où viennent les coupures son** (3 connections) — `packaging/raspberry/README.md`
- **3bis. La sortie son — HDMI ou Bluetooth** (3 connections) — `packaging/raspberry/README.md`
- *... and 70 more nodes in this community*

## Relationships

- [Community 541](Community_541.md) (23 shared connections)
- [Community 727](Community_727.md) (11 shared connections)
- [Community 412](Community_412.md) (6 shared connections)
- [Community 350](Community_350.md) (5 shared connections)
- [Community 67](Community_67.md) (5 shared connections)
- [Community 13](Community_13.md) (5 shared connections)
- [Community 54](Community_54.md) (4 shared connections)
- [Community 133](Community_133.md) (4 shared connections)
- [Community 206](Community_206.md) (3 shared connections)
- [Community 200](Community_200.md) (3 shared connections)
- [Community 128](Community_128.md) (3 shared connections)
- [Community 165](Community_165.md) (3 shared connections)

## Source Files

- `DEV.md`
- `docs/archive/CHANGELOG_0.5_et_avant.md`
- `packaging/raspberry/README.md`
- `src/audio/Audio.cpp`
- `src/audio/Audio.hpp`
- `src/audio/GmSynth.hpp`
- `src/audio/Mt32Synth.hpp`
- `src/audio/SampleRing.hpp`
- `src/core/AudioMix.cpp`
- `src/core/AudioMix.hpp`
- `src/core/DmaSound.hpp`
- `src/core/Pacing.hpp`
- `src/core/YM2149.hpp`
- `src/gui/BeamInspector.cpp`

## Audit Trail

- EXTRACTED: 135 (65%)
- INFERRED: 73 (35%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*