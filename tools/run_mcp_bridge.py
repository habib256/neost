#!/usr/bin/env python3
# =============================================================================
#  run_mcp_bridge.py — clôture de l'item « Serveur MCP » du TODO : un agent de
#  programmation, vu du côté du protocole, rejoue un scénario complet à travers
#  tools/neost_mcp.py :
#
#    initialize → notifications/initialized → tools/list
#    → start_machine (programme fabriqué par make_debug_prg.py, lancé de C:)
#    → set_breakpoint « tick » → continue → read_registers (PC == tick)
#    → read_memory « counter » → continue → le compteur a avancé d'un tour
#    → step_over l'appel → disassemble → screenshot (PNG en base64)
#    + les erreurs : outil inconnu (erreur JSON-RPC), adresse refusée (isError),
#      méthode inconnue, ligne qui n'est pas du JSON — le pont survit à tout.
#
#  Aucune ROM propriétaire : EmuTOS livré et un programme assemblé par le banc.
#  Câblé au palier `fast` de run_all.py.
#
#  (c) 2026 VERHILLE Arnaud — projet NeoST.
# =============================================================================
from __future__ import annotations

import base64
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
from make_debug_prg import MAGIC, OFFSETS, build_prg  # noqa: E402

HEADLESS = ROOT / "build" / ("neost-headless.exe" if os.name == "nt" else "neost-headless")
EXPECTED_TOOLS = {
    "start_machine", "stop_machine", "machine_info", "set_breakpoint", "set_watchpoint",
    "list_breakpoints", "delete_breakpoint", "continue", "run_frames", "step", "step_over",
    "step_out", "read_registers", "read_memory", "write_memory", "disassemble", "load_symbols",
    "lookup_symbol", "screenshot", "heatmap", "press_key", "save_state", "load_state",
}

ok = fail = 0


def check(what, got, want):
    global ok, fail
    if got == want:
        ok += 1
        print("  OK   " + what)
    else:
        fail += 1
        print("  FAIL %s\n         obtenu  %r\n         attendu %r" % (what, got, want))


class Bridge:
    def __init__(self, env):
        self.p = subprocess.Popen([sys.executable, str(ROOT / "tools" / "neost_mcp.py"),
                                   "--headless", str(HEADLESS)],
                                  stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                                  text=True, bufsize=1, env=env)
        self.next_id = 1

    def send_raw(self, line):
        self.p.stdin.write(line + "\n")
        self.p.stdin.flush()

    def read(self):
        line = self.p.stdout.readline()
        if not line:
            raise RuntimeError("the bridge closed its output")
        return json.loads(line)

    def request(self, method, params=None):
        mid = self.next_id
        self.next_id += 1
        msg = {"jsonrpc": "2.0", "id": mid, "method": method}
        if params is not None:
            msg["params"] = params
        self.send_raw(json.dumps(msg))
        r = self.read()
        if r.get("id") != mid:
            raise RuntimeError("answer id %r for request %d" % (r.get("id"), mid))
        return r

    def notify(self, method):
        self.send_raw(json.dumps({"jsonrpc": "2.0", "method": method}))

    def call(self, name, **args):
        return self.request("tools/call", {"name": name, "arguments": args})

    def close(self):
        self.p.stdin.close()
        return self.p.wait(timeout=60)


def text_of(r):
    return "\n".join(c.get("text", "") for c in r["result"]["content"] if c["type"] == "text")


def adversarial_checks(b, work):
    """100 cas au tuyau, avec des attentes indépendantes du schéma publié."""
    # Chaque outil refuse un champ inconnu, même si les autres champs sont valides.
    required = {
        "set_breakpoint": {"location": "100"}, "set_watchpoint": {"spec": "100:w"},
        "delete_breakpoint": {"id": "all"}, "run_frames": {"frames": 0},
        "read_memory": {"location": "100"}, "write_memory": {"location": "100", "hex": "01"},
        "load_symbols": {"path": "absent.nm"}, "lookup_symbol": {"name_or_address": "abc"},
        "heatmap": {"action": "top"}, "press_key": {"action": "make", "scancode": "39"},
        "save_state": {"slot": 0}, "load_state": {"slot": 0},
    }

    def invalid(name, args):
        response = b.request("tools/call", {"name": name, "arguments": args})
        check(f"{name} {args!r}", response.get("error", {}).get("code"), -32602)

    for name in sorted(EXPECTED_TOOLS):
        args = required.get(name, {})
        invalid(name, dict(args, unexpected=True))
        for key in args:
            invalid(name, {k: v for k, v in args.items() if k != key})

    # Python accepte int(True) et tronque les flottants. Ni l'un ni l'autre
    # ne doit devenir une commande, même quand aucune machine ne tourne.
    for name, key, lo, hi in [
        ("start_machine", "boot_frames", 25, 100000), ("continue", "max_frames", 1, 10000000),
        ("run_frames", "frames", 0, 10000000), ("step", "count", 1, 1000000),
        ("read_memory", "length", 1, 4096), ("disassemble", "count", 1, 256),
        ("heatmap", "count", 1, 1000), ("save_state", "slot", 0, 63), ("load_state", "slot", 0, 63),
    ]:
        for value in (lo - 1, hi + 1, True, lo + 0.5):
            invalid(name, {**required.get(name, {}), key: value})

    for name, key, value in [
        ("start_machine", "disk", False), ("start_machine", "rom", []),
        ("set_breakpoint", "location", 123), ("set_watchpoint", "spec", None),
        ("delete_breakpoint", "id", 1), ("write_memory", "hex", 10),
        ("load_symbols", "path", {}), ("press_key", "scancode", 39),
        ("start_machine", "machine", "unknown"), ("heatmap", "action", "reset"),
        ("heatmap", "kind", "rw"), ("press_key", "action", "down"),
    ]:
        invalid(name, {**required.get(name, {}), key: value})
    for value in (False, 0, "", []):
        invalid("machine_info", value)
        check(f"params {value!r}", b.request("tools/list", value).get("error", {}).get("code"), -32602)
    for value in ([], {}):
        invalid(value, {})

    # Une machine témoin par cas : un échec ne doit pas contaminer le suivant.
    for key in ("rom", "disk", "gemdos_dir", "program"):
        b.call("start_machine")
        b.call("write_memory", location="1234", hex="CAFE")
        result = b.call("start_machine", **{key: str(work / "absent")})
        read = b.call("read_memory", location="1234", length=2)
        check("remplacement refusé, RAM préservée : " + key,
              (result["result"]["isError"], "CAFE" in text_of(read)), (True, True))

    # L'adresse déjà résolue peut elle-même être le nom d'un autre symbole.
    symbols = work / "double.nm"
    symbols.write_text("00001234 T counter\n00002346 T 001234\n", encoding="ascii")
    b.call("start_machine", symbols=str(symbols))
    b.call("write_memory", location="counter", hex="ABCD")
    b.call("write_memory", location="$2346", hex="FFFF")
    read = json.loads(text_of(b.call("read_memory", location="counter", length=2)))
    check("lecture sans seconde résolution", (read["address"], read["hex"]), ("001234", "ABCD"))
    b.call("stop_machine")


def main() -> int:
    if not HEADLESS.exists():
        print("  ÉCHEC : %s absent (compiler d'abord)" % HEADLESS)
        return 1
    work = Path(tempfile.mkdtemp(prefix="neost-mcp-bench-"))
    prg = work / "dbgtest.prg"
    prg.write_bytes(build_prg())
    env = dict(os.environ, XDG_CONFIG_HOME=str(work / "config"), TMPDIR=str(work),
               TEMP=str(work), TMP=str(work))
    b = Bridge(env)
    print("Pont MCP : scénario d'un agent")
    try:
        r = b.request("initialize", {"protocolVersion": "2025-06-18", "capabilities": {},
                                     "clientInfo": {"name": "bench", "version": "0"}})
        res = r.get("result", {})
        check("initialize : version, capacité tools, serverInfo",
              (res.get("protocolVersion"), "tools" in res.get("capabilities", {}), "name" in res.get("serverInfo", {})),
              ("2025-06-18", True, True))
        b.notify("notifications/initialized")       # une notification n'a pas de réponse
        tools = b.request("tools/list")["result"]["tools"]
        check("tools/list : les outils attendus", {t["name"] for t in tools}, EXPECTED_TOOLS)
        check("tools/list : chaque outil a une description et un schéma objet",
              all(t.get("description") and t["inputSchema"].get("type") == "object" for t in tools), True)

        adversarial_checks(b, work)
        r = b.call("start_machine", program=str(prg))
        check("start_machine : programme lancé, symboles chargés",
              (r["result"]["isError"], "5 symbols loaded" in text_of(r)), (False, True))
        base = int(text_of(r).split("TEXT at $")[1].split(",")[0], 16)

        # Mesurer le premier sondage réussi, sans figer la durée de boot
        # d'EmuTOS. Le même budget doit suffire, dernière trame comprise.
        status = text_of(b.call("run_frames", frames=0))
        budget = int(re.search(r"\bframe=(\d+)", status)[1])
        r = b.call("start_machine", program=str(prg), boot_frames=budget)
        check("programme reconnu à la borne du budget", r["result"]["isError"], False)
        b.call("save_state", slot=63)
        copies = set(work.glob("neost-mcp-*"))
        r = b.call("start_machine", program=str(prg), boot_frames=26)
        check("délai dépassé, ancien emplacement conservé",
              (r["result"]["isError"], b.call("load_state", slot=63)["result"]["isError"]), (True, False))
        check("seule la copie active reste après échec",
              (len(copies), set(work.glob("neost-mcp-*")) == copies), (1, True))

        r = b.call("set_breakpoint", location="tick")
        check("set_breakpoint sur un symbole", r["result"]["isError"], False)
        r = b.call("continue")
        check("continue : arrêt sur le point d'arrêt", text_of(r).startswith("Stopped at breakpoint 1 before $%06X <tick>"
                                                                            % (base + OFFSETS["tick"])), True)
        regs = json.loads(text_of(b.call("read_registers")))
        check("read_registers : PC == tick", int(regs["pc"], 16), base + OFFSETS["tick"])
        c1 = json.loads(text_of(b.call("read_memory", location="counter", length=4)))["unsigned"]
        b.call("continue")
        c2 = json.loads(text_of(b.call("read_memory", location="counter", length=4)))["unsigned"]
        check("read_memory d'une variable : +1 entre deux arrêts", c2 - c1, 1)
        magic = json.loads(text_of(b.call("read_memory", location="magic", length=4)))
        check("read_memory : valeur connue", magic["unsigned"], MAGIC)

        b.call("delete_breakpoint", id="all")
        b.call("step", count=2)                       # lea, addq → sur le bsr
        r = b.call("step_over")
        check("step_over : PC après l'appel", "PC is $%06X" % (base + 12) in text_of(r), True)
        dis = text_of(b.call("disassemble", location="tick", count=4)).splitlines()
        check("disassemble : 4 lignes, <tick> et bsr", (len(dis), "<tick>" in dis[0], "bsr" in dis[2]),
              (4, True, True))

        r = b.call("screenshot")
        img = r["result"]["content"][0]
        data = base64.b64decode(img.get("data", ""))
        check("screenshot : contenu image PNG", (img["type"], img.get("mimeType"), data[:8]),
              ("image", "image/png", b"\x89PNG\r\n\x1a\n"))

        # Erreurs : deux natures, comme le veut la spécification.
        r = b.request("tools/call", {"name": "no_such_tool", "arguments": {}})
        check("outil inconnu : erreur JSON-RPC -32602", r.get("error", {}).get("code"), -32602)
        r = b.call("set_breakpoint", location="nowhere_symbol")
        check("adresse refusée : résultat isError", r["result"]["isError"], True)
        r = b.call("write_memory", location="FC0000", hex="00")
        check("écriture en ROM refusée : isError", r["result"]["isError"], True)
        check("méthode inconnue : -32601", b.request("resources/list").get("error", {}).get("code"), -32601)
        b.send_raw("this is not json")
        check("ligne illisible : -32700", b.read().get("error", {}).get("code"), -32700)
        check("ping", b.request("ping").get("result"), {})
        r = b.call("stop_machine")
        check("stop_machine", text_of(r), "machine stopped")
        check("copies supprimées à l’arrêt", list(work.glob("neost-mcp-*")), [])
        r = b.call("read_registers")
        check("sans machine : isError explicite", (r["result"]["isError"], "start_machine" in text_of(r)), (True, True))
        check("le pont sort proprement à la fin de stdin", b.close(), 0)
    except Exception as e:     # un pont muet est un échec, avec sa cause
        check("scénario sans exception", repr(e), None)
        b.p.kill()
    shutil.rmtree(work, ignore_errors=True)
    print("[mcp-bridge] %d OK, %d FAIL" % (ok, fail))
    return 0 if fail == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
