#!/usr/bin/env python3
"""Fuzz de l'API libretro du module neost_libretro, graine fixe, rejouable.

Le banc (tools/run_libretro.py) joue chaque fonction comme RetroArch l'appelle ; ce
fuzz joue l'API comme un frontend maladroit, un réseau lent ou un fichier abîmé :

  reload    load/unload répétés dans UN processus, contenus mêlés, retro_reset,
            deinit/init : un contenu rechargé rend le même état à l'octet qu'au
            premier chargement (rien ne fuit d'un jeu au suivant).
  rollback  un état par trame, des retours en arrière au hasard (netplay, anticipation)
            avec des entrées qui changent : la trame rejouée rend la même image, la
            même RAM et le même état que la première fois.
  states    états tronqués, corrompus, d'une autre machine, d'un autre contenu : refus
            propre ou reprise valable, jamais de plantage ; un refus laisse la machine
            telle qu'elle était (la suite rejoue à l'identique).
  content   contenus invalides (fichier vide, archives abîmées, .m3u qui se cite
            lui-même, chemins absents ou unicode, retro_load_game(NULL)).
  disk      éjections, changements et ajouts de disquette en plein accès, états
            pris et repris au milieu.
  chaos     options changées à chaud (valeurs absurdes comprises), entrées extrêmes,
            ports et appareils au hasard, appels hors séquence.

Chaque étape tourne dans son propre processus (un module par processus, ctypes) : un
plantage dit l'étape et la dernière action journalisée. Médias libres du dépôt
seulement (cf. tools/run_libretro.py) ; tout est recopié dans un dossier temporaire.

  python3 tools/libretro_fuzz.py [--module M] [--seed N] [--steps N] [--only ÉTAPE]
  python3 tools/libretro_fuzz.py --module build-asan/neost_libretro.dylib --asan

`--asan` injecte le runtime ASan du compilateur dans le processus enfant (module bâti
avec -fsanitize=address,undefined) : macOS DYLD_INSERT_LIBRARIES, Linux LD_PRELOAD.

(c) 2026 VERHILLE Arnaud — projet NeoST.
"""
import argparse
import hashlib
import os
import random
import shutil
import subprocess
import sys
import tempfile
import traceback
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

STAGES = ["reload", "rollback", "states", "content", "disk", "chaos"]
PADS = ["B", "Y", "SELECT", "START", "UP", "DOWN", "LEFT", "RIGHT", "A", "X", "L", "R", "L2", "R2", "L3"]
# Options et valeurs : celles du module, plus des valeurs qu'aucun menu ne propose.
OPTIONS = {
    "neost_framing": ["adaptive", "active", "full", "", "bogus"],
    "neost_pad_a": ["up", "space", "fire", "x"],
    "neost_mouse_stick": ["enabled", "disabled", "maybe"],
    "neost_pointer": ["enabled", "disabled"],
    "neost_mouse_speed": ["50", "100", "300", "0", "-5", "99999999999", "abc"],
    "neost_drive_sound": ["enabled", "disabled"],
    "neost_drive_volume": ["0", "75", "200", "-100", "nan"],
    "neost_fast_floppy": ["enabled", "disabled"],
    "neost_machine": ["auto", "st", "ste", "megast", "megaste", "tt", "falcon", "zx81"],
    "neost_tos": ["auto", "etos192us.img", "etos256fr.img", "missing.img", "../../etc/passwd"],
    "neost_ram": ["auto", "512k", "1m", "2m", "4m", "10m", "14m", "7m"],
    "neost_tt_ram": ["0", "4m", "16m", "64m"],
    "neost_monitor": ["color", "mono", "ecl"],
    "neost_clock": ["host", "fixed"],
    "neost_autorun": ["enabled", "disabled"],
    "neost_midi_in": ["enabled", "disabled"],
}
STABLE = {"neost_clock": "fixed", "neost_drive_sound": "disabled", "neost_framing": "full"}


class Log:
    """Journal de l'enfant : la dernière ligne dit où il est mort s'il plante."""

    def __init__(self, path):
        self.f = open(path, "a", buffering=1, encoding="utf-8")

    def __call__(self, msg):
        self.f.write(msg + "\n")


def digest(b):
    return hashlib.sha1(b).hexdigest()[:12] if b is not None else None


def state_core(blob):
    """L'état NSTM sans le remplissage final (sa taille est inscrite à l'octet 10)."""
    if not blob:
        return blob
    return blob[:int.from_bytes(blob[10:14], "little")]


def snapshot(c):
    return digest(c.frame[2] if c.frame else None), digest(c.ram()), digest(c.save_state())


def set_inputs(c, rng, extreme=False):
    c.pad[0] = {p for p in PADS if rng.random() < 0.12}
    c.pad[1] = {p for p in PADS[:9] if rng.random() < 0.1}
    big = 32767 if extreme else 6
    c.mouse[0] = rng.choice([0, 0, rng.randint(-big, big), -32768 if extreme else 0])
    c.mouse[1] = rng.choice([0, 0, rng.randint(-big, big)])
    c.mouse[2] = rng.random() < 0.15
    c.mouse[3] = rng.random() < 0.08
    c.right_stick = [rng.choice([0, rng.randint(-32768, 32767)]) for _ in range(2)]
    c.keys = {rng.choice([13, 32, 97, 273, 282]) for _ in range(rng.randint(0, 2))} if rng.random() < 0.3 else set()


def clear_inputs(c):
    c.pad = {0: set(), 1: set()}
    c.mouse = [0, 0, False, False]
    c.right_stick = [0, 0]
    c.keys = set()
    c.pointer = None


def scripted(c, frames, seed):
    """Entrées fixées par la graine seule : le même script rejoué rend la même chose."""
    rng = random.Random(seed)
    out = []
    for _ in range(frames):
        set_inputs(c, rng)
        c.run(1)
        out.append(snapshot(c)[:2])
    clear_inputs(c)
    return out


# --- Étapes ----------------------------------------------------------------------------
def stage_reload(c, media, rng, steps, log, work):
    """Même contenu rechargé = même état, quoi qu'on ait chargé entre-temps."""
    contents = [media / "diskA.st", media / "PDATS295.msa", media / "two.m3u",
                media / "CHUCHU_L" / "CHUCHU.TOS", None, media / "CHUCHU_L.ZIP"]
    saves = work / "saves"

    def fresh(content, seed, frames=60):
        # Copies privées effacées : une disquette écrite par la partie précédente
        # changerait l'état sans que rien ait fui.
        shutil.rmtree(saves / "neost", ignore_errors=True)
        assert c.load(content), f"load {content} failed"
        trace = scripted(c, frames, seed)
        blob = c.save_state()
        assert blob, "serialize refused"
        c.lib.retro_unload_game()
        return trace, digest(state_core(blob))

    refs = {}
    for i, content in enumerate(contents):
        log(f"reference {content}")
        refs[i] = fresh(content, 1000 + i)
    for step in range(steps):
        i = rng.randrange(len(contents))
        what = rng.random()
        log(f"step {step}: content {contents[i]} op {what:.2f}")
        if what < 0.4:
            got = fresh(contents[i], 1000 + i)
            assert got == refs[i], (f"step {step}: {contents[i]} after other contents: state "
                                    f"{refs[i][1]} -> {got[1]}, frames {first_diff(refs[i][0], got[0])}")
        elif what < 0.6:
            # Un contenu joué n'importe comment, laissé chargé, puis un autre par-dessus
            # (retro_load_game sans unload : RetroArch ne le fait pas, un frontend si).
            assert c.load(contents[i]) or contents[i] is None
            for _ in range(rng.randint(1, 80)):
                set_inputs(c, rng, extreme=True)
                c.run(1)
            clear_inputs(c)
            if rng.random() < 0.5:
                c.lib.retro_reset()
                c.run(rng.randint(0, 5))
            if rng.random() < 0.5:
                c.lib.retro_unload_game()
        elif what < 0.75:
            # retro_reset : une remise sous tension rend l'état d'un premier chargement
            # (mêmes entrées ensuite).
            shutil.rmtree(saves / "neost", ignore_errors=True)
            assert c.load(contents[i]) or contents[i] is None
            for _ in range(rng.randint(1, 40)):
                set_inputs(c, rng)
                c.run(1)
            clear_inputs(c)
            c.lib.retro_reset()
            trace = scripted(c, 60, 1000 + i)
            # Pas d'égalité exigée avec la référence : retro_reset ne recharge ni la
            # disquette ni les verrous de l'adaptateur. Elle doit seulement tourner.
            assert trace, "no frame after reset"
            c.lib.retro_unload_game()
        elif what < 0.85:
            # deinit/init : RetroArch le fait sur les plates-formes à cœur statique.
            c.lib.retro_unload_game()
            c.lib.retro_deinit()
            c.lib.retro_set_environment(c._cb[0])
            c.lib.retro_init()
            got = fresh(contents[i], 1000 + i)
            assert got == refs[i], f"step {step}: {contents[i]} after deinit/init: {refs[i][1]} -> {got[1]}"
        else:
            # Même contenu deux fois de suite, sans unload entre les deux.
            shutil.rmtree(saves / "neost", ignore_errors=True)
            assert c.load(contents[i]) or contents[i] is None
            got = fresh(contents[i], 1000 + i)
            assert got == refs[i], f"step {step}: {contents[i]} loaded over itself: {refs[i][1]} -> {got[1]}"
    return f"{steps} steps over {len(contents)} contents, reloads identical"


def first_diff(a, b):
    for k, (x, y) in enumerate(zip(a, b)):
        if x != y:
            return f"first at frame {k}"
    return "same frames" if len(a) == len(b) else f"length {len(a)} vs {len(b)}"


def stage_rollback(c, media, rng, steps, log, work, content="two.m3u", frames=None):
    """Netplay et anticipation : un état par trame, des retours en arrière au hasard ;
    chaque trame rejouée avec les mêmes entrées rend la même image, RAM et état."""
    frames = frames or max(120, steps * 6)
    assert c.load(media / content if content else None)
    c.set_port(2, 3)        # clavier du netplay : relu à chaque trame
    c.run(rng.randint(30, 200))
    inputs, states, after = [], [], []
    irng = random.Random(rng.random())
    for f in range(frames):
        blob = c.save_state()
        assert blob, f"serialize refused at frame {f}"
        states.append(blob)
        set_inputs(c, irng)
        inputs.append((dict((k, set(v)) for k, v in c.pad.items()), list(c.mouse), list(c.right_stick), set(c.keys)))
        c.run(1)
        after.append((digest(c.frame[2]), digest(c.ram())))
    states.append(c.save_state())
    rollbacks = 0
    for step in range(steps):
        k = rng.randrange(frames)
        n = rng.randint(1, min(12, frames - k))
        hidden = rng.random() < 0.5
        log(f"rollback {step}: to frame {k}, replay {n}, hidden={hidden}")
        assert c.load_state(states[k]), f"unserialize of frame {k} refused"
        for j in range(k, k + n):
            pad, mouse, stick, keys = inputs[j]
            c.pad, c.mouse, c.right_stick, c.keys = pad, mouse, stick, keys
            # Anticipation : la trame cachée ne montre rien ; la dernière est montrée.
            c.av_enable = 2 if (hidden and j < k + n - 1) else 3
            c.run(1)
            ram = digest(c.ram())
            if ram != after[j][1]:
                raise AssertionError(f"rollback to {k}: RAM diverged at frame {j} "
                                     f"(replay {j - k + 1}/{n}); state {state_report(states[j + 1], c.save_state())}")
            if c.av_enable == 3 and digest(c.frame[2]) != after[j][0]:
                raise AssertionError(f"rollback to {k}: picture diverged at frame {j}")
        c.av_enable = 3
        got = c.save_state()
        if not same_state(got, states[k + n]):
            raise AssertionError(f"rollback to {k}, {n} frames: state differs: {state_report(states[k + n], got)}")
        rollbacks += 1
    clear_inputs(c)
    c.set_port(2, 0)
    return f"{frames} frames with a state each, {rollbacks} rollbacks replayed identically ({content})"


# Fin du tampon d'état écrite par l'adaptateur (neost_libretro.cpp) : bloc des entrées
# (« LRINPT1 », 50 octets), fraction d'échantillon (16), tiroir (12).
TAIL = 50 + 16 + 12


def state_report(a, b):
    """Écart entre deux états : la machine (NSTM), puis la fin du tampon (adaptateur).
    La borne de retro_serialize_size ne fait que croître : on compare à taille égale."""
    from run_libretro import state_diff
    if a and b and len(a) != len(b):
        n = min(len(a), len(b))
        a, b = state_core(a) + bytes(n - len(state_core(a)) - TAIL) + a[-TAIL:], \
            state_core(b) + bytes(n - len(state_core(b)) - TAIL) + b[-TAIL:]
    return state_diff(a, b)


def same_state(a, b):
    """Égalité de deux états au remplissage près (borne qui a crû entre les deux)."""
    return a is not None and b is not None and state_core(a) == state_core(b) and a[-TAIL:] == b[-TAIL:]


def stage_states(c, media, rng, steps, log, work):
    """États abîmés ou étrangers : refus propre, ou reprise d'un état valable."""
    from run_libretro import write_prg, SUPER, READ_DMA_SOUND, LOOP
    # Des états d'ailleurs : autre contenu, autre machine (mono, STE, 4 Mo).
    foreign = {}
    for name, opts, content in [("pdats", {}, "PDATS295.msa"), ("mono", {"neost_monitor": "mono"}, "diskA.st"),
                                ("ste", {"neost_machine": "ste"}, "diskA.st"),
                                ("ram4m", {"neost_ram": "4m"}, "diskA.st"), ("nogame", {}, None)]:
        c.options.update({k: v.encode() for k, v in opts.items()})
        assert c.load(media / content if content else None)
        c.run(40)
        foreign[name] = c.save_state()
        c.lib.retro_unload_game()
        for k in opts:
            c.options[k] = STABLE.get(k, "auto").encode() if k != "neost_monitor" else b"color"
    assert c.load(media / "diskA.st")
    c.run(120)
    good = c.save_state()
    assert good

    assert c.load_state(good)
    reference = scripted(c, 8, 7)

    def check_intact(label):
        """Après une tentative refusée depuis `good`, la machine rejoue comme depuis `good`."""
        got = scripted(c, 8, 7)
        assert got == reference, f"{label}: refused state changed the machine ({first_diff(reference, got)})"

    size = len(good)
    end = int.from_bytes(good[10:14], "little")
    cases = []
    for cut in sorted({0, 1, 4, 13, 14, 15, 40, end // 2, end - 5, end - 1, end, size - 1}):
        cases.append((f"truncated to {cut}", good[:cut]))
    cases.append(("empty-but-sized", bytes(size)))
    cases.append(("huge padding", good + bytes(1 << 20)))
    cases.append(("total length beyond buffer", good[:10] + (size + 100).to_bytes(4, "little") + good[14:]))
    cases.append(("inner length beyond buffer", good[:6] + (0xFFFFFF00).to_bytes(4, "little") + good[10:]))
    cases.append(("version 0", good[:4] + b"\0\0" + good[6:]))
    cases.append(("version 99", good[:4] + b"\x63\0" + good[6:]))
    for name, blob in foreign.items():
        if blob:
            cases.append((f"from {name}", blob))
            cases.append((f"from {name}, truncated", blob[:len(blob) // 3]))
    for k in range(steps):
        b = bytearray(good)
        for _ in range(rng.randint(1, 8)):
            pos = rng.randrange(min(len(b), end + 64))
            b[pos] = rng.randrange(256)
        cases.append((f"flipped #{k}", bytes(b)))
    accepted = refused = 0
    for label, blob in cases:
        log(f"state case {label} ({len(blob)} bytes)")
        assert c.load_state(good), f"{label}: good state refused"
        ok = c.load_state(blob) if blob else bool(c.lib.retro_unserialize(None, 0))
        if ok:
            accepted += 1
            c.run(3)                             # un état accepté doit tourner
            assert c.load_state(good), f"{label}: good state refused after an accepted one"
        else:
            refused += 1
            check_intact(label)
    # Un état de la même session doit toujours repasser.
    assert c.load_state(good)
    return f"{len(cases)} damaged or foreign states: {refused} refused cleanly, {accepted} accepted and run"


def stage_content(c, media, rng, steps, log, work):
    """Contenus invalides : refus ou démarrage, jamais de plantage ; un contenu valable
    se charge ensuite comme d'habitude."""
    bad = work / "bad"
    bad.mkdir()
    zipdata = (media / "CHUCHU_L.ZIP").read_bytes()
    files = {
        "empty.st": b"", "empty.msa": b"", "empty.stx": b"", "empty.ipf": b"", "empty.dim": b"",
        "tiny.st": b"\x60", "random.st": rng.randbytes(737280), "odd.st": rng.randbytes(1000),
        "random.msa": b"\x0e\x0f" + rng.randbytes(4000), "random.stx": b"RSY\0" + rng.randbytes(5000),
        "random.ipf": b"CAPS" + rng.randbytes(5000), "random.dim": b"\x42\x42" + rng.randbytes(9000),
        "empty.zip": b"", "corrupt.zip": zipdata[:len(zipdata) // 2], "flipped.zip": flip(zipdata, rng, 30),
        "random.zip": b"PK\x03\x04" + rng.randbytes(3000), "empty.gz": b"", "corrupt.gz": b"\x1f\x8b\x08\0" + rng.randbytes(200),
        "random.7z": b"7z\xbc\xaf\x27\x1c" + rng.randbytes(2000), "empty.7z": b"",
        "empty.m3u": b"", "comments.m3u": b"# nothing\n\n   \n", "missing.m3u": b"nowhere.st\n../../nope.msa|Label\n",
        "self.m3u": b"self.m3u\nself.m3u\n", "dir.m3u": b".\n..\n",
        "garbage.prg": rng.randbytes(500), "empty.prg": b"", "empty.hd": b"", "random.hd": rng.randbytes(4096),
        "empty.stc": b"", "random.stc": rng.randbytes(1000), "noext": b"hello",
        "empty.scsi": b"", "empty.acsi": b"",
        "café ünïcødé 日本.st": (media / "diskA.st").read_bytes(),
        "emoji 🎮.m3u": "café ünïcødé 日本.st|Disque é\n".encode(),
        "bom.m3u": b"\xef\xbb\xbfdiskA.st\r\n",
    }
    for name, data in files.items():
        (bad / name).write_bytes(data)
    shutil.copy(media / "diskA.st", bad / "diskA.st")
    (bad / "loop1.m3u").write_text("loop2.m3u\n")
    (bad / "loop2.m3u").write_text("loop1.m3u\n")
    (bad / "adir.st").mkdir()
    paths = [bad / n for n in files] + [bad / "loop1.m3u", bad / "adir.st", bad / "does-not-exist.st",
                                        work / "no" / "such" / "dir" / "x.msa", None, bad]
    results = {}
    order = paths + [rng.choice(paths) for _ in range(steps)]
    for p in order:
        log(f"content {p}")
        ok = c.load(p)
        results[str(p.name if p else None)] = ok
        if ok:
            for _ in range(rng.randint(1, 30)):
                set_inputs(c, rng)
                c.run(1)
            blob = c.save_state()
            if blob:
                assert c.load_state(blob), f"{p}: own state refused"
        else:
            # Après un refus : pas de machine, et toute l'API reste sûre.
            c.run(2)
            assert c.lib.retro_serialize_size() == 0, f"{p}: refused content left a machine"
            c.lib.retro_reset()
            assert not c.lib.retro_unserialize(None, 0)
        c.lib.retro_unload_game()
        # Un contenu valable passe toujours ensuite.
        if rng.random() < 0.2:
            assert c.load(media / "diskA.st"), f"diskA.st refused after {p}"
            c.run(5)
            c.lib.retro_unload_game()
    refused = sorted(k for k, v in results.items() if not v)
    return f"{len(order)} loads of {len(paths)} invalid or odd contents; refused: {', '.join(refused)}"


def flip(data, rng, n):
    b = bytearray(data)
    for _ in range(n if b else 0):
        b[rng.randrange(len(b))] = rng.randrange(256)
    return bytes(b)


def stage_disk(c, media, rng, steps, log, work):
    """Disquettes changées, éjectées, ajoutées en plein accès ; états pris au milieu."""
    from libretro_frontend import Game
    c.options[b"neost_fast_floppy".decode()] = rng.choice([b"enabled", b"disabled"])
    assert c.load(media / "two.m3u")
    d = c.disk
    saved = []
    for step in range(steps):
        op = rng.randrange(12)
        log(f"disk step {step}: op {op}, index {d.get_image_index()}/{d.get_num_images()} eject {d.get_eject_state()}")
        if op == 0:
            d.set_eject_state(rng.random() < 0.5)
        elif op == 1:
            d.set_image_index(rng.choice([0, 1, 2, 5, 0xFFFFFFFF, rng.randrange(1 << 32)]))
        elif op == 2:
            g = rng.choice([None, Game(str(media / "PDATS295.msa").encode(), None, 0, None),
                            Game(b"", None, 0, None), Game(str(work / "nope.st").encode(), None, 0, None)])
            d.replace_image_index(rng.randrange(4), C_ptr(g))
        elif op == 3:
            add = C_fn(d.add_image_index)
            if add:
                add()
        elif op == 4:
            c.pad[0] = {"R3"}
            c.run(1)
            c.pad[0] = set()
        elif op == 5:
            blob = c.save_state()
            if blob:
                saved.append(blob)
        elif op == 6 and saved:
            c.load_state(rng.choice(saved))
        elif op == 7:
            buf = (bytearray(64))
            import ctypes as C
            out = C.create_string_buffer(rng.choice([1, 2, 64]))
            d.get_image_path(rng.randrange(5), out, len(out))
            d.get_image_label(rng.randrange(5), out, len(out))
            del buf
        elif op == 8:
            c.lib.retro_reset()
        else:
            # Laisser le FDC travailler : boot, lecture de répertoire, demandes du TOS.
            for _ in range(rng.randint(1, 60)):
                set_inputs(c, rng)
                c.run(1)
    clear_inputs(c)
    c.run(10)
    return f"{steps} disk-control operations during accesses, {len(saved)} states taken"


def C_ptr(game):
    import ctypes as C
    from libretro_frontend import Game
    return C.pointer(game) if game is not None else C.POINTER(Game)()


def C_fn(ptr):
    import ctypes as C
    if not ptr:
        return None
    return C.CFUNCTYPE(C.c_bool)(ptr)


def stage_chaos(c, media, rng, steps, log, work):
    """Options à chaud, entrées extrêmes, ports au hasard, appels hors séquence."""
    import ctypes as C
    L = c.lib
    # Hors séquence, sans contenu : rien ne doit tomber.
    log("no content API")
    L.retro_run()
    L.retro_reset()
    assert L.retro_serialize_size() == 0
    assert not L.retro_serialize(None, 0)
    assert not L.retro_unserialize(None, 0)
    assert not L.retro_get_memory_data(2) and L.retro_get_memory_size(2) == 0
    L.retro_get_memory_data(99)
    L.retro_cheat_reset()
    L.retro_cheat_set(0, True, b"bogus")
    L.retro_set_controller_port_device(9999, 3)
    L.retro_unload_game()
    for step in range(steps):
        op = rng.random()
        if op < 0.05 or c.lib.retro_serialize_size() == 0:
            content = rng.choice([media / "diskA.st", media / "two.m3u", None, media / "CHUCHU_L" / "CHUCHU.TOS"])
            log(f"chaos {step}: load {content}")
            c.load(content)
        elif op < 0.25:
            k = rng.choice(list(OPTIONS))
            v = rng.choice(OPTIONS[k])
            log(f"chaos {step}: option {k}={v}")
            c.set_option(k, v)
        elif op < 0.30:
            port, dev = rng.randrange(6), rng.choice([0, 1, 2, 3, 5, 6, 0x101, 0x203, 0xFFFFFFFF])
            log(f"chaos {step}: port {port} device {dev:#x}")
            L.retro_set_controller_port_device(port, dev)
        elif op < 0.36:
            kc = rng.choice([0, 1, 13, 32, 97, 273, 300, 323, 324, 400, 1 << 16, 0xFFFFFFFF])
            log(f"chaos {step}: key {kc:#x}")
            c.keyboard(rng.random() < 0.6, kc, rng.randrange(1 << 32), rng.randrange(1 << 16))
        elif op < 0.42:
            log(f"chaos {step}: pointer")
            c.pointer = (rng.choice([-0x8000, -0x7FFF, 0, 0x7FFF, rng.randint(-0x8000, 0x7FFF)]),
                         rng.choice([-0x8000, -0x7FFF, 0, 0x7FFF, rng.randint(-0x8000, 0x7FFF)]))
            c.run(rng.randint(1, 4))
            c.pointer = None
        elif op < 0.48:
            log(f"chaos {step}: serialize into a short buffer")
            n = L.retro_serialize_size()
            short = max(0, n - rng.choice([1, 13, 1 << 20, n]))
            buf = C.create_string_buffer(max(short, 1))
            L.retro_serialize(buf, short)
        elif op < 0.52:
            log(f"chaos {step}: reset")
            L.retro_reset()
        elif op < 0.55:
            log(f"chaos {step}: av info, region, system info")
            from libretro_frontend import AvInfo
            av = AvInfo()
            L.retro_get_system_av_info(C.byref(av))
            assert av.geometry.base_width > 0 and av.geometry.base_height > 0
            L.retro_get_region()
        elif op < 0.58:
            log(f"chaos {step}: unload")
            L.retro_unload_game()
        else:
            c.av_enable = rng.choice([0, 1, 2, 3, 3, 3])
            n = rng.randint(1, 30)
            log(f"chaos {step}: run {n} av={c.av_enable}")
            for _ in range(n):
                set_inputs(c, rng, extreme=True)
                c.run(1)
            c.av_enable = 3
    clear_inputs(c)
    return f"{steps} random calls (options, ports, keys, pointer, short buffers, resets)"


# --- Processus ----------------------------------------------------------------------------
def child(stage, module, work, seed, steps):
    from run_libretro import core
    log = Log(work / "progress.log")
    rng = random.Random(f"{seed}:{stage}")
    c, media = core(Path(module), work, dict(STABLE))
    fn = globals()[f"stage_{stage}"]
    try:
        detail = fn(c, media, rng, steps, log, work)
    except AssertionError as e:
        print(f"FAIL {e}")
        return 1
    except Exception:
        print("FAIL " + traceback.format_exc(limit=4))
        return 1
    log("close")
    c.close()
    print(f"OK   {detail}")
    return 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--module", type=Path)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--steps", type=int, default=40)
    ap.add_argument("--only", choices=STAGES, action="append")
    ap.add_argument("--asan", action="store_true", help="injecter le runtime ASan dans l'enfant")
    ap.add_argument("--keep", action="store_true", help="garder les dossiers de travail")
    ap.add_argument("--child", choices=STAGES)
    ap.add_argument("--work", type=Path)
    a = ap.parse_args()
    if a.child:
        return child(a.child, a.module, a.work, a.seed, a.steps)
    from run_libretro import default_module
    module = (a.module or default_module()).resolve()
    if not module.exists():
        print(f"module not found: {module}")
        return 2
    from run_libretro import asan_env, asan_python
    env = asan_env() if a.asan else None
    failed = 0
    for stage in a.only or STAGES:
        work = Path(tempfile.mkdtemp(prefix=f"neost-fuzz-{stage}-"))
        try:
            r = subprocess.run([asan_python() if a.asan else sys.executable, __file__, "--child", stage, "--module", str(module), "--work", str(work),
                                "--seed", str(a.seed), "--steps", str(a.steps)], capture_output=True, text=True, env=env)
            verdict = [ln for ln in r.stdout.splitlines() if ln.startswith(("OK", "FAIL"))]
            if r.returncode or not verdict or verdict[-1].startswith("FAIL"):
                failed += 1
                last = (work / "progress.log").read_text().splitlines()[-1:] if (work / "progress.log").exists() else []
                why = verdict[-1] if verdict else f"process exit {r.returncode}"
                print(f"FAIL {stage:9s} {why}\n     last action: {last[0] if last else '-'}")
                tail = [ln for ln in r.stderr.splitlines() if not ln.startswith(("[", "  "))][-25:]
                san = [ln for ln in r.stderr.splitlines() if "ERROR: AddressSanitizer" in ln or "runtime error" in ln
                       or ln.lstrip().startswith("#")]
                for ln in (san or tail)[:40]:
                    print("     " + ln)
            else:
                print(f"OK   {stage:9s} {verdict[-1][5:]}")
        finally:
            if not a.keep:
                shutil.rmtree(work, ignore_errors=True)
            else:
                print(f"     kept {work}")
    print(f"\nseed {a.seed}, steps {a.steps}: {len(a.only or STAGES) - failed}/{len(a.only or STAGES)} stages passed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
