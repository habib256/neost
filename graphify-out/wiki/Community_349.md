# Community 349

> 24 nodes

## Key Concepts

- **.start()** (8 connections) — `src/audio/Audio.hpp`
- **Borne NeoST sur Raspberry Pi — démarrage direct sur l'émulateur** (8 connections) — `packaging/raspberry/README.md`
- **.setLatencyMs()** (5 connections) — `src/audio/Audio.hpp`
- **Mode kiosk — invariants d'implémentation (`gui/AppInit.cpp`, `gui/AppLoop.cpp`, `gui/KioskMenu.cpp`)** (5 connections) — `DEV.md`
- **2. Installation** (5 connections) — `packaging/raspberry/README.md`
- **.effectiveLatencyMs()** (4 connections) — `src/audio/Audio.hpp`
- **Borne Raspberry Pi : démarrage direct + latence audio réglable (2026-08-02)** (3 connections) — `CHANGELOG.md`
- **0. Avant tout : mesurer d'où viennent les coupures son** (3 connections) — `packaging/raspberry/README.md`
- **3bis. La sortie son — HDMI ou Bluetooth** (3 connections) — `packaging/raspberry/README.md`
- **4. Exploitation** (3 connections) — `packaging/raspberry/README.md`
- **Disposition installée** (3 connections) — `packaging/raspberry/README.md`
- **.clear()** (2 connections) — `src/audio/SampleRing.hpp`
- **.reset()** (2 connections) — `src/core/Pacing.hpp`
- **3. Réglages de la borne — `/etc/neost-kiosk.conf`** (2 connections) — `packaging/raspberry/README.md`
- **Bluetooth (`install_kiosk.sh --bluetooth-audio`)** (2 connections) — `packaging/raspberry/README.md`
- **Verrouillage pour une expo publique** (2 connections) — `packaging/raspberry/README.md`
- **1. Ce que la borne enlève, et ce que ça rapporte** (1 connections) — `packaging/raspberry/README.md`
- **2.a — Voie automatique : tout préparer sur la carte SD (recommandé)** (1 connections) — `packaging/raspberry/README.md`
- **2.b — Voie manuelle** (1 connections) — `packaging/raspberry/README.md`
- **5. Rattrapage — si la borne ne démarre plus** (1 connections) — `packaging/raspberry/README.md`
- **Fichiers de ce dossier** (1 connections) — `packaging/raspberry/README.md`
- **HDMI (défaut, `install_kiosk.sh` sans option)** (1 connections) — `packaging/raspberry/README.md`
- **Le binaire compte autant que le système** (1 connections) — `packaging/raspberry/README.md`
- **Survivre aux coupures de courant** (1 connections) — `packaging/raspberry/README.md`

## Relationships

- [Community 94](Community_94.md) (3 shared connections)
- [Community 575](Community_575.md) (3 shared connections)
- [Community 541](Community_541.md) (3 shared connections)
- [Community 483](Community_483.md) (2 shared connections)
- [Community 757](Community_757.md) (1 shared connections)
- [Community 645](Community_645.md) (1 shared connections)
- [Community 359](Community_359.md) (1 shared connections)
- [Community 462](Community_462.md) (1 shared connections)
- [Community 130](Community_130.md) (1 shared connections)
- [Community 412](Community_412.md) (1 shared connections)
- [Community 505](Community_505.md) (1 shared connections)
- [Community 232](Community_232.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `packaging/raspberry/README.md`
- `src/audio/Audio.hpp`
- `src/audio/SampleRing.hpp`
- `src/core/Pacing.hpp`

## Audit Trail

- EXTRACTED: 27 (61%)
- INFERRED: 17 (39%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*