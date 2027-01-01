#!/usr/bin/env python3
"""
Compare ce qu'un séquenceur ST a RÉELLEMENT émis (journal `neost-headless --midi-dump`)
au morceau qu'on lui a donné (SMF), ou convertit ce journal en SMF pour l'ouvrir ailleurs.

    midi_compare.py LOG SRC.mid [--tol-ms 5] [--min-notes N]     → verdict PASS/FAIL
    midi_compare.py LOG --to-smf OUT.mid                          → SMF format 0 (1 tick = 0,1 ms)

Le journal est du texte `<cycle 68000> <octet hex>` (8 021 248 cycles/s). On le
reparse en messages (statut courant, SysEx, temps réel), on en tire les notes
(note-on vélocité > 0 … note-off ou note-on vélocité 0) et on compare à celles du
SMF source, dont les ticks sont convertis en secondes via la carte de tempo.

Ce que le verdict vérifie — et pourquoi :
  · même multiset (canal, hauteur) de notes, dans le même ORDRE de départ : une note
    manquante ou en trop = le séquenceur n'a pas tout lu (ou le convertisseur a cassé
    quelque chose) ;
  · vélocités identiques : Pianoteq s'en sert, un ST qui les raboterait s'entendrait ;
  · durées à `--dur-tol-ms` près (plus large : Cubase avance ses note-off d'un tick) ;
  · dérive de tempo : régression linéaire des départs émis sur les départs attendus
    → pente (1,0 = tempo exact) et gigue (écart-type des résidus). Cubase pilote son
    horloge par le Timer A du MFP : une pente fausse = MFP ou ACIA mal cadencés ;
  · pédale (CC64) : mêmes transitions, dans l'ordre.

Le départ absolu est libre (Play a été pressé « quand on a pu ») : on aligne sur la
première note.
"""
import argparse
import math
import re
import struct
import sys

# Horloge CPU du ST. Le dump headless l'ANNONCE dans son en-tête (« cpu_hz=… ») et
# read_log la lit de là : cette valeur n'est qu'un repli pour un fichier sans en-tête.
# Elle ne doit donc jamais diverger de neost::pacing::kCpuHzInt (src/core/Pacing.hpp),
# mais elle ne peut pas non plus l'inclure — c'est du Python.
CPU_HZ = 8021248.0


# ---------------------------------------------------------------------------
#  Journal headless → messages datés
# ---------------------------------------------------------------------------
def read_log(path: str):
    """[(secondes, octets du message)] — canal, SysEx complets, temps réel."""
    return read_capture(path)[0]


def read_capture(path: str):
    """Le dernier octet date la capture, même si son message est incomplet."""
    clock_seen = False
    msgs, running, pending, t0, sysex = [], 0, bytearray(), 0.0, None
    need = 0
    hz = CPU_HZ
    last_cycle = -1
    with open(path, encoding='utf-8', errors='replace') as fh:
        for lineno, line in enumerate(fh, 1):
            ln = line.strip()
            if not ln or ln.startswith('#'):
                # Le producteur annonce l'horloge de sa session.
                for field in ln.lstrip('#').split():
                    if not field.startswith("cpu_hz="):
                        continue
                    value = field[len("cpu_hz="):]
                    if (clock_seen or last_cycle >= 0 or not re.fullmatch(r"[0-9]+", value)
                            or not 1 <= int(value) < 2**63):
                        raise ValueError(f"{path}:{lineno}: invalid, duplicate or late MIDI clock")
                    hz = int(value)
                    clock_seen = True
                continue
            match = re.fullmatch(r"([0-9]+)\s+([0-9a-fA-F]{1,2})", ln)
            if not match:
                raise ValueError(f"{path}:{lineno}: invalid MIDI log entry")
            cycle, b = int(match[1]), int(match[2], 16)
            if cycle < last_cycle or cycle >= 2**63:
                raise ValueError(f"{path}:{lineno}: invalid or decreasing MIDI cycle")
            last_cycle = cycle
            t = cycle / hz
            if b >= 0xF8:                                   # temps réel : hors-bande
                msgs.append((t, bytes([b])))
                continue
            if sysex is not None:
                if b < 0x80:
                    sysex.append(b)
                    continue
                if b == 0xF7:
                    sysex.append(b)
                    msgs.append((t0, bytes(sysex)))
                    sysex = None
                    continue
                sysex = None
            if b & 0x80:
                # MIDI 1.0 Detailed Specification 4.2, A-3 : SysEx et System
                # Common annulent le statut de canal, le temps réel le préserve.
                running = b if b < 0xF0 else 0
                t0 = t
                pending.clear()
                if b == 0xF0:
                    sysex = bytearray([b])
                    continue
                pending.append(b)
                hi = b & 0xF0
                need = 1 if hi in (0xC0, 0xD0) else 2 if hi < 0xF0 else {0xF1: 1, 0xF2: 2, 0xF3: 1}.get(b, 0)
                if need == 0:
                    msgs.append((t, bytes(pending)))
                    pending.clear()
                continue
            if not pending:
                if not running:
                    continue
                pending.append(running)
                t0 = t
            pending.append(b)
            if len(pending) == 1 + need:
                msgs.append((t0, bytes(pending)))
                pending.clear()
    # Un octet temps réel peut s'intercaler dans un message daté de son début.
    msgs.sort(key=lambda event: event[0])
    return msgs, max(0, last_cycle) / hz


# ---------------------------------------------------------------------------
#  SMF → messages datés (secondes), carte de tempo appliquée
# ---------------------------------------------------------------------------
def rd_vlq(b: bytes, i: int):
    v = 0
    for _ in range(4):
        if i >= len(b):
            raise ValueError("entier de longueur variable MIDI tronqué")
        c = b[i]
        i += 1
        v = (v << 7) | (c & 0x7F)
        if not c & 0x80:
            return v, i
    raise ValueError("entier de longueur variable MIDI sur plus de quatre octets")


def smf_track_events(track: bytes):
    j = tick = status = 0
    while j < len(track):
        dt, j = rd_vlq(track, j)
        tick += dt
        if j >= len(track):
            raise ValueError("événement MIDI absent après son délai")
        first = track[j]
        if first in (0xF0, 0xF7, 0xFF):
            meta = first == 0xFF
            if meta and j + 1 >= len(track):
                raise ValueError("méta-événement MIDI tronqué")
            kind = track[j + 1] if meta else None
            if meta and kind >= 0x80:
                raise ValueError("invalid MIDI meta-event type")
            # La spec SMF § 2 annule aussi le statut après un méta-événement.
            # Le corpus livré (blues/sweetho2.mid, piste 2) le réutilise après
            # ses textes FF 01 « Tambourn » ; conserver cette lecture historique.
            if kind != 0x01:
                status = 0
            length, start = rd_vlq(track, j + (2 if meta else 1))
            j = start + length
            if j > len(track):
                raise ValueError("données d'événement MIDI tronquées")
            if kind == 0x2F:
                if length != 0 or j != len(track):
                    raise ValueError("fin de piste MIDI invalide")
            if kind == 0x51:
                tempo = int.from_bytes(track[start:start + 3], 'big')
                if length < 3 or not tempo:
                    raise ValueError("tempo MIDI invalide")
            if meta:
                yield tick, bytes([0xFF, kind]) + wr_vlq(length) + track[start:j]
            if kind == 0x2F:
                return
            continue
        if first & 0x80:
            if first >= 0xF0:
                raise ValueError("statut système non encapsulé dans la piste MIDI")
            status = first
            j += 1
        if not status:
            raise ValueError("octet de données MIDI sans statut de canal")
        n = 1 if (status & 0xF0) in (0xC0, 0xD0) else 2
        fields = track[j:j + n]
        if len(fields) != n or any(v & 0x80 for v in fields):
            raise ValueError("données de canal MIDI invalides ou tronquées")
        yield tick, bytes([status]) + fields
        j += n
    raise ValueError("fin de piste MIDI absente")


def smf_tracks(data: bytes, path: str):
    # Standard MIDI-File Format Spec. 1.1, § 2 : formats 0/1 sur une ligne de
    # temps commune, pistes indépendantes en format 2, chunks bornés par leur en-tête.
    if len(data) < 14 or data[:4] != b'MThd':
        raise ValueError(f"{path}: en-tête MThd absent ou tronqué")
    hlen, fmt, ntracks, div = struct.unpack_from('>IHHh', data, 4)
    if hlen < 6 or hlen + 8 > len(data):
        raise ValueError(f"{path}: longueur MThd invalide")
    if fmt not in (0, 1):
        raise ValueError(f"{path}: format MIDI {fmt} non géré (attendu 0 ou 1)")
    if ntracks == 0 or (fmt == 0 and ntracks != 1):
        raise ValueError(f"{path}: nombre de pistes MIDI invalide")
    if div <= 0:
        raise ValueError(f"{path}: division MIDI nulle ou SMPTE non gérée")
    i = 8 + hlen
    tracks = []
    while i < len(data):
        if i + 8 > len(data):
            raise ValueError(f"{path}: en-tête de chunk MIDI tronqué")
        kind, length = struct.unpack_from('>4sI', data, i)
        start = i + 8
        i = start + length
        if i > len(data):
            raise ValueError(f"{path}: chunk MIDI tronqué ({kind!r})")
        if kind == b'MTrk':
            tracks.append(data[start:i])
    if len(tracks) != ntracks:
        raise ValueError(f"{path}: {ntracks} pistes MIDI déclarées, {len(tracks)} présentes")
    return div, tracks


def read_smf(path: str):
    with open(path, 'rb') as fh:
        div, tracks = smf_tracks(fh.read(), path)
    raw, tempos = [], []
    for number, track in enumerate(tracks, 1):
        try:
            for tick, ev in smf_track_events(track):
                if ev[:2] == b'\xff\x51':
                    _, start = rd_vlq(ev, 2)
                    tempos.append((tick, int.from_bytes(ev[start:start + 3], 'big')))
                elif ev[0] != 0xff:
                    raw.append((tick, ev))
        except ValueError as exc:
            raise ValueError(f"{path}: piste {number}: {exc}") from exc
    raw.sort(key=lambda event: event[0])
    # ticks → secondes, tempo par morceaux (défaut 120 bpm = 500 000 µs/noire)
    tempos.sort(key=lambda event: event[0])     # à tick égal, le dernier tempo de la piste prend effet
    out, cur_tick, cur_sec, cur_us, ti = [], 0, 0.0, 500000, 0
    for tick, msg in raw:
        while ti < len(tempos) and tempos[ti][0] <= tick:
            cur_sec += (tempos[ti][0] - cur_tick) * cur_us / 1e6 / div
            cur_tick, cur_us = tempos[ti]; ti += 1
        out.append((cur_sec + (tick - cur_tick) * cur_us / 1e6 / div, msg))
    return out


# ---------------------------------------------------------------------------
#  Messages → notes / pédale
# ---------------------------------------------------------------------------
def notes_of(msgs):
    """[(t_on, canal, note, vel, durée)] dans l'ordre des note-on ; CC64 à part."""
    notes, open_, pedal = [], {}, []
    for t, m in msgs:
        hi, ch = m[0] & 0xF0, m[0] & 0x0F
        if hi == 0x90 and m[2] > 0:
            key = (ch, m[1])
            if key in open_:                                  # re-déclenchée : clôt l'ancienne
                idx = open_.pop(key); notes[idx][4] = t - notes[idx][0]
            open_[key] = len(notes); notes.append([t, ch, m[1], m[2], None])
        elif hi == 0x80 or (hi == 0x90 and m[2] == 0):
            idx = open_.pop((ch, m[1]), None)
            if idx is not None:
                notes[idx][4] = t - notes[idx][0]
        elif hi == 0xB0 and m[1] == 64:
            pedal.append((t, ch, 1 if m[2] >= 64 else 0))
    return [tuple(n) for n in notes], pedal


# ---------------------------------------------------------------------------
#  Journal → SMF format 0 (1 tick = 0,1 ms : tempo 1 s/noire, 10 000 ticks/noire)
# ---------------------------------------------------------------------------
def wr_vlq(v: int) -> bytes:
    if not 0 <= v <= 0x0FFFFFFF:
        raise ValueError(f"délai ou longueur MIDI hors plage : {v}")
    out = bytearray([v & 0x7F]); v >>= 7
    while v:
        out.append((v & 0x7F) | 0x80); v >>= 7
    return bytes(reversed(out))


def to_smf(msgs, path: str):
    trk = bytearray(b'\x00\xFF\x51\x03' + (1000000).to_bytes(3, 'big'))
    last = 0
    for t, m in msgs:
        if m[0] >= 0xF8:
            continue                                          # temps réel : pas dans un SMF
        tick = int(round(t * 10000))
        trk += wr_vlq(tick - last); last = tick
        if m[0] == 0xF0:
            trk += b'\xF0' + wr_vlq(len(m) - 1) + m[1:]
        elif m[0] >= 0xF0:
            trk += b'\xF7' + wr_vlq(len(m)) + m
        else:
            trk += m
    trk += b'\x00\xFF\x2F\x00'
    with open(path, 'wb') as fh:
        fh.write(b'MThd' + struct.pack('>IHHH', 6, 0, 1, 10000))
        fh.write(b'MTrk' + struct.pack('>I', len(trk)) + trk)


# ---------------------------------------------------------------------------
#  Verdict
# ---------------------------------------------------------------------------
def linfit(xs, ys):
    n = len(xs)
    if n < 2:
        return 1.0, 0.0, 0.0
    mx, my = sum(xs) / n, sum(ys) / n
    sxx = sum((x - mx) ** 2 for x in xs)
    slope = sum((x - mx) * (y - my) for x, y in zip(xs, ys)) / sxx if sxx else 1.0
    icpt = my - slope * mx
    res = [y - (slope * x + icpt) for x, y in zip(xs, ys)]
    return slope, icpt, (sum(r * r for r in res) / n) ** 0.5


def pedal_changes(events, start, end):
    """Comparer les changements d'état CC64 par canal, pas les renvois à l'identique."""
    held = set()
    changes = []
    initial = None
    for t, channel, value in events:
        if t >= start - .001 and initial is None:
            initial = held.copy()
        if t > end + .001:
            break
        if (channel in held) == bool(value):
            continue
        if value:
            held.add(channel)
        else:
            held.discard(channel)
        if t >= start - .001:
            changes.append((channel, value))
    return held if initial is None else initial, changes


def compare(log_path, smf_path, tol_ms, min_notes, max_notes, dur_tol_ms):
    if not all(math.isfinite(v) and v >= 0 for v in (tol_ms, dur_tol_ms)):
        raise ValueError("MIDI tolerances must be finite and non-negative")
    if min_notes < 1 or max_notes < 0 or (max_notes and min_notes > max_notes):
        raise ValueError("expected 1 <= min-notes <= max-notes (0 for unlimited max-notes)")
    got_msgs, last_time = read_capture(log_path)
    want_msgs = read_smf(smf_path)
    got, got_ped = notes_of(got_msgs)
    want, want_ped = notes_of(want_msgs)
    if max_notes:
        want = want[:max_notes]; got = got[:max_notes]
    fails = []
    print(f"source : {len(want)} notes, {len(want_ped)} pédale | émis : {len(got)} notes, "
          f"{len(got_ped)} pédale, {sum(1 for _, m in got_msgs if m[0] == 0xF0)} SysEx")
    if len(got) < min_notes:
        fails.append(f"moins de {min_notes} notes émises ({len(got)})")
    n = min(len(got), len(want))
    if len(got) != len(want):
        fails.append(f"nombre de notes : attendu {len(want)}, émis {len(got)}")
    pitch_bad = [(i, w, g) for i, (w, g) in enumerate(zip(want, got)) if (w[1], w[2]) != (g[1], g[2])]
    if pitch_bad:
        i, w, g = pitch_bad[0]
        fails.append(f"{len(pitch_bad)} notes hors ordre/hauteur ; 1re à #{i} : attendu "
                     f"ch{w[1]} n{w[2]}, émis ch{g[1]} n{g[2]}")
    vel_bad = sum(1 for w, g in zip(want, got) if w[3] != g[3])
    if vel_bad:
        fails.append(f"{vel_bad} vélocités différentes")
    if n >= 2:
        slope, _icpt, jitter = linfit([w[0] for w in want[:n]], [g[0] for g in got[:n]])
        print(f"tempo  : pente {slope:.5f} (1 = exact), gigue σ {jitter * 1000:.2f} ms")
        # Une origine tardive perd quelques bits lors du centrage des dates.
        span = want[n - 1][0] - want[0][0]
        epsilon = 4 * math.ulp(max(want[n - 1][0], got[n - 1][0])) / span if span else 0
        if not 0.995 - epsilon <= slope <= 1.005 + epsilon:
            fails.append(f"pente de tempo {slope:.4f} (tolérance ±0,5 %)")
        if jitter * 1000 > tol_ms:
            fails.append(f"gigue σ {jitter * 1000:.2f} ms > {tol_ms} ms")
    # Durées : Cubase Lite avance ses note-off d'un tick (−1,6 à −5 ms mesurés).
    # Une seule note suffit à mesurer sa durée. En mode préfixe, une dernière
    # note tenue peut dépasser la capture ; le journal date chaque message émis.
    dur_bad = []
    for w, g in zip(want, got):
        if w[4] is None:
            continue
        # Quelques ULP des dates absolues se perdent en soustrayant les départs.
        rounding = 4 * math.ulp(max(1.0, w[0] + w[4], g[0] + (g[4] or 0)))
        tolerance = dur_tol_ms / 1000 + .002 * w[4] + rounding
        if g[4] is None:
            if not max_notes or last_time - g[0] > w[4] + tolerance:
                dur_bad.append((w, g))
        elif abs(w[4] - g[4]) > tolerance:
            dur_bad.append((w, g))
    if dur_bad:
        w, g = dur_bad[0]
        observed = "note-off absent" if g[4] is None else f"{g[4] * 1000:.1f} ms"
        fails.append(f"{len(dur_bad)} durées hors tolérance ; ex. n{w[2]} attendu "
                     f"{w[4] * 1000:.1f} ms, émis {observed}")
    # Avant la première note, ignorer le reset de lecture du séquenceur. En mode
    # morceau entier, couvrir aussi la tenue des dernières notes. En mode préfixe,
    # les événements suivants peuvent appartenir à des notes hors comparaison.
    if n:
        w0, w1 = want[0][0], want[n - 1][0]
        g0, g1 = got[0][0], got[n - 1][0]
        if not max_notes:
            w1 = max(note[0] + (note[4] or 0) for note in want[:n])
            g1 = max(note[0] + (note[4] or 0) for note in got[:n])
        w_initial, wp = pedal_changes(want_ped, w0, w1)
        g_initial, gp = pedal_changes(got_ped, g0, g1)
        if w_initial != g_initial:
            fails.append("CC64: different pedal states at the first note")
        if wp != gp:
            k = next((i for i, (a, b) in enumerate(zip(wp, gp)) if a != b), min(len(wp), len(gp)))
            fails.append(f"pédale CC64 : {len(wp)} transitions attendues, {len(gp)} émises, "
                         f"1re différence à #{k}")
    for f in fails:
        print("FAIL:", f)
    print("PASS" if not fails else "FAIL")
    return 0 if not fails else 1


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[1])
    ap.add_argument('log')
    ap.add_argument('src', nargs='?', help="SMF donné au séquenceur")
    ap.add_argument('--to-smf', metavar='OUT', help="écrit le journal en SMF et sort")
    ap.add_argument('--tol-ms', type=float, default=5.0, help="tolérance de gigue des note-on (défaut 5)")
    ap.add_argument('--dur-tol-ms', type=float, default=12.0,
                    help="tolérance sur les durées (défaut 12 : Cubase avance ses note-off d'un tick)")
    ap.add_argument('--min-notes', type=int, default=1)
    ap.add_argument('--max-notes', type=int, default=0,
                    help="ne comparer que les N premières notes (lecture tronquée)")
    a = ap.parse_args()
    if a.to_smf:
        msgs = read_log(a.log); to_smf(msgs, a.to_smf)
        print(f"{len(msgs)} messages -> {a.to_smf}")
        return 0
    if not a.src:
        ap.error("SRC.mid requis sans --to-smf")
    return compare(a.log, a.src, a.tol_ms, a.min_notes, a.max_notes, a.dur_tol_ms)


if __name__ == '__main__':
    try:
        sys.exit(main())
    except (OSError, ValueError) as exc:
        print(f"ERREUR : {exc}", file=sys.stderr)
        sys.exit(2)
