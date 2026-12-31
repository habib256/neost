#!/usr/bin/env python3
"""retroarch_netplay.py — deux vrais RetroArch en réseau, empreintes d'état contrôlées.

RetroArch compare l'empreinte de l'état entier des deux joueurs, mais se tait quand la première
diffère : il coupe le contrôle, ou redemande l'état complet à chaque fois
(network/netplay/netplay_frontend.c:3227-3249, 1.22.2). Ce banc place un relais entre les deux et
découpe les commandes. Il fausse UN contrôle tardif : l'invité doit redemander l'état à celui-là,
et à aucun autre (sauf la reprise normale à l'arrivée).

    tools/retroarch_netplay.py --module build-libretro/neost_libretro.dylib disks/diskA.st

Tout reste sur 127.0.0.1 : annonce publique, NAT et relais de RetroArch coupés. Configurations et
sauvegardes dans un dossier temporaire ; le contenu est copié. Sans image ni son : macOS suspend
l'affichage d'une fenêtre masquée, et la partie avec. Menu rgui : ozone plante sans image (1.22.2), et
macOS demande alors, au lancement suivant, s'il faut rouvrir les fenêtres ; y répondre une fois. Code 0 = accord, 1 = écart, 2 = essai sans verdict.
(c) 2026 VERHILLE Arnaud — projet NeoST.
"""
import argparse
import shutil
import socket
import struct
import subprocess
import sys
import tempfile
import threading
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
# [D] RetroArch 1.22.2, network/netplay/netplay_private.h:116, 142, 145, 148
NICK, CRC, REQUEST_STATE, LOAD_STATE = 0x20, 0x40, 0x41, 0x42

CONFIG = """system_directory = "{w}/system"
savefile_directory = "{w}/saves"
savestate_directory = "{w}/states"
screenshot_directory = "{w}/shots"
libretro_info_path = "{w}/info"
playlist_directory = "{w}/playlists"
runtime_log_directory = "{w}/logs"
core_options_path = "{w}/neost.opt"
global_core_options = "true"
game_specific_options = "false"
content_runtime_log = "false"
content_runtime_log_aggregate = "false"
history_list_enable = "false"
config_save_on_exit = "false"
pause_nonactive = "false"
video_driver = "null"
menu_driver = "rgui"
audio_driver = "null"
vrr_runloop_enable = "true"
netplay_public_announce = "false"
netplay_nat_traversal = "false"
netplay_use_mitm_server = "false"
netplay_nickname = "{nick}"
netplay_check_frames = "{every}"
"""


class Relay:
    def __init__(self, port, spoil):
        self.port, self.spoil = port, spoil
        self.events = []                                   # (nature, trame) dans l'ordre d'arrivée
        self.listener = socket.socket()
        self.listener.bind(("127.0.0.1", 0))
        self.listener.listen(1)
        self.listener.settimeout(30)
        self.guest_port = self.listener.getsockname()[1]
        threading.Thread(target=self.serve, daemon=True).start()

    def serve(self):
        try:
            guest, _ = self.listener.accept()
            host = socket.create_connection(("127.0.0.1", self.port))
        except OSError:
            return
        for s in (guest, host):
            s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        threading.Thread(target=self.pipe, args=(host, guest), daemon=True).start()
        self.pipe(guest, host)

    def pipe(self, src, dst):
        buf, framed, checks = b"", False, 0
        try:
            while data := src.recv(65536):
                buf += data
                if not framed:                             # l'en-tête de connexion précède NICK
                    k = buf.find(struct.pack(">II", NICK, 32))
                    dst.sendall(buf if k < 0 else buf[:k])
                    buf = b"" if k < 0 else buf[k:]
                    framed = k >= 0
                while len(buf) >= 8:
                    cmd, size = struct.unpack(">II", buf[:8])
                    if len(buf) < 8 + size:
                        break
                    msg, buf = buf[:8 + size], buf[8 + size:]
                    if cmd == CRC:
                        frame, value = struct.unpack(">II", msg[8:16])
                        checks += 1
                        if checks == self.spoil:
                            msg = msg[:12] + struct.pack(">I", value ^ 1)
                        self.events.append(("spoiled" if checks == self.spoil else "check", frame))
                    elif cmd == REQUEST_STATE:
                        self.events.append(("request", None))
                    elif cmd == LOAD_STATE:
                        self.events.append(("state", None))
                    dst.sendall(msg)
        except OSError:
            pass
        for s in (src, dst):
            try:
                s.shutdown(socket.SHUT_RDWR)
            except OSError:
                pass


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("content")
    ap.add_argument("--module", required=True)
    ap.add_argument("--retroarch", default="/Applications/RetroArch.app/Contents/MacOS/RetroArch")
    ap.add_argument("--option", action="append", default=[], help="neost_machine=tt")
    ap.add_argument("--every", type=int, default=10, help="frames between two checks")
    ap.add_argument("--spoil", type=int, default=12, help="number of the check made wrong on purpose")
    ap.add_argument("--host-lead", type=float, default=5, help="seconds before the guest starts")
    ap.add_argument("--logs", help="folder that receives both RetroArch logs")
    ap.add_argument("--seconds", type=float, default=30, help="give up after this time")
    a = ap.parse_args()
    if not Path(a.retroarch).is_file():
        print(f"RetroArch not found: {a.retroarch}", file=sys.stderr)
        return 2
    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        port = s.getsockname()[1]
    players = []
    with tempfile.TemporaryDirectory(prefix="neost-ra-", ignore_cleanup_errors=True) as tmp:
        relay = Relay(port, a.spoil)
        try:
            # Deux noms de longueurs différentes : l'état ne doit rien garder du dossier.
            for nick, link in (("host", ["--host", "--port", str(port)]),
                               ("guest-with-a-longer-folder", ["--connect", "127.0.0.1", "--port", str(relay.guest_port)])):
                w = Path(tmp) / nick
                for d in ("system/neost", "saves", "states", "shots", "info", "logs", "playlists", "media"):
                    (w / d).mkdir(parents=True)
                for rom in ROOT.glob("roms/etos*uk.img"):
                    shutil.copy(rom, w / "system" / "neost")
                shutil.copy(ROOT / "src/libretro/neost_libretro.info", w / "info")
                core = shutil.copy(a.module, w)
                content = shutil.copy2(a.content, w / "media")
                (w / "neost.opt").write_text("".join('{} = "{}"\n'.format(*o.split("=", 1)) for o in a.option))
                (w / "ra.cfg").write_text(CONFIG.format(w=w, nick=nick, every=a.every))
                players.append(subprocess.Popen(
                    [a.retroarch, "--config", str(w / "ra.cfg"), "-L", str(core), "--verbose",
                     "--log-file", str(w / "ra.log"), *link, str(content)],
                    stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL))
                if nick == "host":
                    time.sleep(a.host_lead)
            end = time.time() + a.seconds
            while time.time() < end and all(p.poll() is None for p in players):
                kinds = [k for k, _ in relay.events]
                if "spoiled" in kinds and len(kinds) - kinds.index("spoiled") >= 6:
                    break
                time.sleep(0.2)
        finally:
            logged = any(Path(tmp).glob("*/ra.log"))
            for p in players:
                p.terminate()
            for p in players:
                try:
                    p.wait(10)
                except subprocess.TimeoutExpired:
                    p.kill()
                    p.wait()
            if a.logs:
                Path(a.logs).mkdir(parents=True, exist_ok=True)
                for log in Path(tmp).glob("*/ra.log"):
                    shutil.copy(log, Path(a.logs) / f"{log.parent.name}.log")
    events = list(relay.events)
    kinds = [k for k, _ in events]
    if "spoiled" not in kinds:
        if not logged:
            print("RetroArch never started: macOS may be asking whether to reopen its windows")
        print(f"NO VERDICT: {kinds.count('check')} checks seen, {a.spoil} needed")
        return 2
    cut = kinds.index("spoiled")
    # Première demande : l'arrivée du second joueur, avant le deuxième contrôle.
    second = [i for i, k in enumerate(kinds) if k == "check"][1]
    extra = kinds[second:cut].count("request")
    caught = kinds[cut:].count("request")
    print(f"{kinds[:cut].count('check')} checks before the wrong one (every {a.every} frames, from frame "
          f"{next(f for k, f in events if k == 'check')}): {extra} state requests; after the wrong one: {caught}")
    if extra or caught != 1:
        print("FAIL: " + ("the players' states differ" if extra else
                          "RetroArch had stopped checking" if not caught else "the states differ after a reload"))
        return 1
    print("OK: identical states, checks active")
    return 0


if __name__ == "__main__":
    sys.exit(main())
