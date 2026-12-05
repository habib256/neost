# Community 605

> 14 nodes

## Key Concepts

- **run_falcon_sound.py** (28 connections) — `tools/run_falcon_sound.py`
- **main()** (15 connections) — `tools/run_falcon_sound.py`
- **lod()** (5 connections) — `tools/run_falcon_dsp.py`
- **write_audio_in()** (5 connections) — `tools/run_falcon_sound.py`
- **judge_adc()** (4 connections) — `tools/run_falcon_sound.py`
- **judge_ramp()** (3 connections) — `tools/run_falcon_sound.py`
- **sine_hz()** (3 connections) — `tools/run_falcon_sound.py`
- **wave** (3 connections)
- **Fichier .LOD (ASCII de Motorola) : P:0 = jmp $40, le programme en P:$40 ;…** (1 connections) — `tools/run_falcon_dsp.py`
- **Sinus de AIN_HZ à mi-échelle, WAV mono 16 bits à AIN_RATE Hz.** (1 connections) — `tools/run_falcon_sound.py`
- **Fréquence par passages à zéro (montants) et crête d'une voie.** (1 connections) — `tools/run_falcon_sound.py`
- **Carré du PSG sur les deux voies du tampon enregistré : rend (erreur, résumé).** (1 connections) — `tools/run_falcon_sound.py`
- **Rampe en dent de scie sur une voie, l'opposé sur l'autre ; `period` en…** (1 connections) — `tools/run_falcon_sound.py`
- **Falcon030 : un programme AUTO joue une rampe 16 bits stéréo par le DMA son du…** (1 connections) — `tools/run_falcon_sound.py`

## Relationships

- [Community 267](Community_267.md) (10 shared connections)
- [Community 399](Community_399.md) (6 shared connections)
- [Community 247](Community_247.md) (5 shared connections)
- [Community 3](Community_3.md) (4 shared connections)
- [Community 18](Community_18.md) (4 shared connections)
- [Community 100](Community_100.md) (1 shared connections)
- [Community 127](Community_127.md) (1 shared connections)
- [Community 26](Community_26.md) (1 shared connections)

## Source Files

- `tools/run_falcon_dsp.py`
- `tools/run_falcon_sound.py`

## Audit Trail

- EXTRACTED: 52 (100%)
- INFERRED: 0 (0%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*