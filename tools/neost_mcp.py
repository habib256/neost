#!/usr/bin/env python3
# =============================================================================
#  neost_mcp.py — pont MCP (Model Context Protocol) au-dessus de
#  `neost-headless --server`, pour qu'un agent de programmation lance un
#  programme Atari, s'arrête sur un symbole, lise registres et mémoire,
#  désassemble, avance et prenne une capture.
#
#  POURQUOI UN SCRIPT ET PAS UNE OPTION DU HEADLESS. Le serveur parle déjà un
#  protocole ligne à ligne, stable et vérifié (docs/SERVER.md § 5) ; MCP n'est
#  qu'un habillage JSON-RPC de ces commandes. En Python, bibliothèque standard
#  seule : ni analyseur JSON à ajouter au cœur C++, ni dépendance tierce, et le
#  pont peut copier les médias (l'émulateur écrit dans l'image montée) et
#  convertir la capture en base64 sans toucher à l'émulation. Le pont relance le
#  serveur à volonté : un plantage de l'un ne tue pas l'autre.
#
#  TRANSPORT. stdio seulement : un message JSON-RPC 2.0 par ligne sur stdin, une
#  réponse par ligne sur stdout, journaux sur stderr. AUCUNE socket n'est ouverte.
#  Spécification suivie : MCP révision 2025-06-18 (cycle de vie, outils) ; le pont
#  accepte aussi les révisions 2024-11-05, 2025-03-26 et 2025-11-25 annoncées par
#  le client et répond sinon avec 2025-06-18.
#
#  Usage : python3 tools/neost_mcp.py [--headless CHEMIN]
#  Configuration d'un client (exemple générique) : docs/SERVER.md § 12.
#
#  (c) 2026 VERHILLE Arnaud — projet NeoST.
# =============================================================================
from __future__ import annotations

import argparse
import base64
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SERVER_NAME = "neost-debugger"
SERVER_VERSION = "1.0.0"
LATEST = "2025-06-18"
KNOWN_VERSIONS = {"2024-11-05", "2025-03-26", "2025-06-18", "2025-11-25"}

# EmuTOS livré : la ROM par défaut de chaque machine (CLAUDE.md § Disquettes & ROM).
DEFAULT_ROMS = {
    "st": "etos192us.img", "megast": "etos192us.img",
    "ste": "etos256us.img", "megaste": "etos256us.img",
    "tt": "etos512us.img", "falcon": "etos512us.img",
}


def log(msg: str) -> None:
    print("[neost-mcp] " + msg, file=sys.stderr, flush=True)


class ToolError(Exception):
    """Erreur d'exécution d'un outil : rendue avec isError=true, pas en erreur JSON-RPC."""


def parse_fields(line: str) -> dict:
    """« ok a=1 b=2 » → {"a": "1", "b": "2"} ; les jetons sans « = » sont ignorés."""
    out = {}
    for tok in line.split()[1:]:
        if "=" in tok:
            k, v = tok.split("=", 1)
            out[k] = v
    return out


class Machine:
    """Un processus neost-headless --server et ses fichiers temporaires."""

    def __init__(self, headless: Path):
        self.headless = headless
        self.proc: subprocess.Popen | None = None
        self.work: Path | None = None

    def running(self) -> bool:
        return self.proc is not None and self.proc.poll() is None

    def start(self, args: dict) -> str:
        # Conserver la session et ses emplacements tant que le remplaçant
        # n'a pas répondu et, le cas échéant, chargé le programme demandé.
        candidate = Machine(self.headless)
        try:
            description = candidate._boot(args)
        except Exception:
            candidate.stop()
            raise
        self.stop()
        self.proc, self.work = candidate.proc, candidate.work
        return description

    def _boot(self, args: dict) -> str:
        machine = str(args.get("machine", "st")).lower()
        if machine not in DEFAULT_ROMS:
            raise ToolError("machine must be one of " + ", ".join(sorted(DEFAULT_ROMS)))
        rom = args.get("rom") or str(ROOT / "roms" / DEFAULT_ROMS[machine])
        if not Path(rom).is_file():
            raise ToolError("ROM not found: " + rom)
        if not self.headless.is_file():
            raise ToolError("neost-headless not found: %s (build it first)" % self.headless)
        self.work = Path(tempfile.mkdtemp(prefix="neost-mcp-"))
        cmd = [str(self.headless), rom, "--machine", machine]
        if args.get("memory"):
            cmd += ["--mem", str(args["memory"])]
        # L'émulateur ÉCRIT dans l'image montée : toujours une copie, jamais l'original.
        disk = args.get("disk")
        if disk:
            src = Path(disk)
            if not src.is_file():
                raise ToolError("disk image not found: " + disk)
            copy = self.work / src.name
            shutil.copyfile(src, copy)
            cmd += ["--disk", str(copy), "--fastfdc"]
        else:
            cmd += ["--no-disk"]
        gemdos = None
        if args.get("gemdos_dir"):
            src = Path(args["gemdos_dir"])
            if not src.is_dir():
                raise ToolError("GEMDOS folder not found: " + str(src))
            gemdos = self.work / "C"
            shutil.copytree(src, gemdos)
        program = args.get("program")
        if program:
            src = Path(program)
            if not src.is_file():
                raise ToolError("program not found: " + program)
            if gemdos is None:
                gemdos = self.work / "C"
                gemdos.mkdir()
            name = src.name.upper()
            shutil.copyfile(src, gemdos / name)
            cmd += ["--auto", "C:\\" + name]
        if gemdos is not None:
            cmd += ["--gemdos", str(gemdos)]
        if args.get("symbols"):
            cmd += ["--symbols", str(args["symbols"])]
        cmd.append("--server")
        log("starting " + " ".join(cmd))
        env = dict(os.environ)
        env["XDG_CONFIG_HOME"] = str(self.work / "config")   # jamais la configuration de l'utilisateur
        self.proc = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                     stderr=subprocess.DEVNULL, text=True, bufsize=1, env=env)
        hello = self.cmd("hello")
        text = hello
        if program:
            # Attendre que le programme tourne, puis charger ses symboles à sa vraie
            # adresse (« symbols FICHIER auto » lit la page de base du processus courant).
            budget = int(args.get("boot_frames", 3000))
            # Vérifier aussi la dernière trame, sans dépasser un budget
            # qui ne serait pas un multiple de 25.
            remaining = budget
            while True:
                last = self.cmd("symbols %s auto" % (gemdos / name), check=False)
                if last.startswith("ok "):
                    break
                if remaining == 0:
                    raise ToolError("the program did not start within %d frames (%s)" % (budget, last))
                step = min(25, remaining)
                self.cmd("run %d" % step)
                remaining -= step
            f = parse_fields(last)
            text += "\nprogram %s running: TEXT at $%s, %s symbols loaded" % (
                name, f.get("base", "?"), f.get("count", "?"))
        return text

    def cmd(self, line: str, check: bool = True) -> str:
        if not self.running():
            raise ToolError("no machine running: call start_machine first")
        if "\n" in line or "\r" in line:
            raise ToolError("a command must fit on one line")
        assert self.proc and self.proc.stdin and self.proc.stdout
        self.proc.stdin.write(line + "\n")
        self.proc.stdin.flush()
        reply = self.proc.stdout.readline().rstrip("\n")
        if not reply:
            code = self.proc.poll()
            raise ToolError("the emulator stopped answering (exit code %s)" % code)
        if check and reply.startswith("err"):
            raise ToolError(reply[4:] if reply.startswith("err ") else reply)
        return reply

    def stop(self) -> None:
        if self.proc is not None:
            try:
                if self.running():
                    self.proc.stdin.write("quit\n")
                    self.proc.stdin.flush()
                self.proc.wait(timeout=10)
            except Exception:
                self.proc.kill()
                self.proc.wait()
            self.proc = None
        if self.work is not None:
            shutil.rmtree(self.work, ignore_errors=True)
            self.work = None


# ---------------------------------------------------------------------------
#  Les outils. Noms et descriptions en anglais (interface).
# ---------------------------------------------------------------------------
LOCATION = {"type": "string",
            "description": "Hex address ($FC0030, 0xFC0030 or FC0030) or a loaded symbol name"}

TOOLS = [
    {"name": "start_machine",
     "description": "Start an emulated Atari (replacing any running one). Optionally autostart a TOS "
                    "program from a private GEMDOS drive C: and load its symbols at its load address. "
                    "Disk images and folders are copied first: the originals are never modified.",
     "inputSchema": {"type": "object", "properties": {
         "machine": {"type": "string", "enum": sorted(DEFAULT_ROMS), "description": "Machine model (default st)"},
         "rom": {"type": "string", "description": "TOS ROM path (default: bundled EmuTOS)"},
         "memory": {"type": "string", "description": "ST-RAM size, e.g. 1m, 4m"},
         "disk": {"type": "string", "description": "Floppy image for drive A (.st/.msa/.stx...)"},
         "gemdos_dir": {"type": "string", "description": "Host folder to mount as drive C: (copied)"},
         "program": {"type": "string", "description": "TOS executable (.PRG/.TOS) to autostart from C:"},
         "symbols": {"type": "string", "description": "Symbol file (nm-style) with absolute addresses"},
         "boot_frames": {"type": "integer", "minimum": 25, "maximum": 100000,
                         "description": "Frames to wait for the program to start (default 3000)"}},
         "additionalProperties": False}},
    {"name": "stop_machine", "description": "Stop the emulated machine and delete its temporary copies.",
     "inputSchema": {"type": "object", "properties": {}, "additionalProperties": False}},
    {"name": "machine_info", "description": "Version, machine, memory and mounted media of the running machine.",
     "inputSchema": {"type": "object", "properties": {}, "additionalProperties": False}},
    {"name": "set_breakpoint", "description": "Stop before the instruction at an address or symbol executes.",
     "inputSchema": {"type": "object", "properties": {"location": LOCATION}, "required": ["location"],
                     "additionalProperties": False}},
    {"name": "set_watchpoint",
     "description": "Stop after a memory access. Spec: ADDR|SYMBOL[:r|w|rw] (one byte; without a type, any "
                    "access including instruction fetches) or LO-HI[:r|w|rw] (hex range, inclusive).",
     "inputSchema": {"type": "object", "properties": {"spec": {"type": "string"}}, "required": ["spec"],
                     "additionalProperties": False}},
    {"name": "list_breakpoints", "description": "List breakpoints and watchpoints with their ids and hit counts.",
     "inputSchema": {"type": "object", "properties": {}, "additionalProperties": False}},
    {"name": "delete_breakpoint", "description": "Delete a breakpoint or watchpoint by id, or all of them.",
     "inputSchema": {"type": "object", "properties": {
         "id": {"type": "string", "description": "Breakpoint id from list_breakpoints, or 'all'"}},
         "required": ["id"], "additionalProperties": False}},
    {"name": "continue",
     "description": "Run until a breakpoint, a watchpoint or a CPU halt, at most max_frames frames "
                    "(default 3000, one minute at 50 Hz). Reports why and where it stopped.",
     "inputSchema": {"type": "object", "properties": {
         "max_frames": {"type": "integer", "minimum": 1, "maximum": 10000000}}, "additionalProperties": False}},
    {"name": "run_frames", "description": "Run a number of video frames (stops early on a breakpoint).",
     "inputSchema": {"type": "object", "properties": {
         "frames": {"type": "integer", "minimum": 0, "maximum": 10000000}}, "required": ["frames"],
         "additionalProperties": False}},
    {"name": "step", "description": "Execute CPU instructions one by one (breakpoints are ignored while stepping).",
     "inputSchema": {"type": "object", "properties": {
         "count": {"type": "integer", "minimum": 1, "maximum": 1000000}}, "additionalProperties": False}},
    {"name": "step_over", "description": "Step over a BSR/JSR call (a plain step for any other instruction).",
     "inputSchema": {"type": "object", "properties": {}, "additionalProperties": False}},
    {"name": "step_out", "description": "Run until the current subroutine or exception handler returns.",
     "inputSchema": {"type": "object", "properties": {}, "additionalProperties": False}},
    {"name": "read_registers", "description": "Read the CPU registers (PC, SR, D0-D7, A0-A7, USP, SSP...).",
     "inputSchema": {"type": "object", "properties": {}, "additionalProperties": False}},
    {"name": "read_memory",
     "description": "Read memory without side effects (I/O registers at $FF8000+ read as FF). "
                    "Returns hex bytes and, for 1, 2 or 4 bytes, the big-endian value.",
     "inputSchema": {"type": "object", "properties": {
         "location": LOCATION, "length": {"type": "integer", "minimum": 1, "maximum": 4096}},
         "required": ["location"], "additionalProperties": False}},
    {"name": "write_memory", "description": "Write bytes into RAM (never ROM, cartridge or I/O). All or nothing.",
     "inputSchema": {"type": "object", "properties": {
         "location": LOCATION, "hex": {"type": "string", "description": "Bytes in hex, e.g. 4E71"}},
         "required": ["location", "hex"], "additionalProperties": False}},
    {"name": "disassemble", "description": "Disassemble instructions (default: 8 from the PC).",
     "inputSchema": {"type": "object", "properties": {
         "location": LOCATION, "count": {"type": "integer", "minimum": 1, "maximum": 256}},
         "additionalProperties": False}},
    {"name": "load_symbols",
     "description": "Load a symbol table: an nm-style text file, or a TOS executable with DRI/GST symbols "
                    "relocated at base (hex) or 'auto' (the load address of the running program).",
     "inputSchema": {"type": "object", "properties": {
         "path": {"type": "string"}, "base": {"type": "string"}}, "required": ["path"],
         "additionalProperties": False}},
    {"name": "lookup_symbol", "description": "Address of a symbol, or the nearest symbol of a hex address.",
     "inputSchema": {"type": "object", "properties": {"name_or_address": {"type": "string"}},
                     "required": ["name_or_address"], "additionalProperties": False}},
    {"name": "screenshot", "description": "Capture the emulated screen as a PNG image.",
     "inputSchema": {"type": "object", "properties": {}, "additionalProperties": False}},
    {"name": "heatmap",
     "description": "Memory access heat map: 'on' starts recording, 'top' lists the most accessed cells "
                    "(kind r=read, w=write, x=execute, m=other bus masters), 'clear', 'off'.",
     "inputSchema": {"type": "object", "properties": {
         "action": {"type": "string", "enum": ["on", "off", "clear", "top"]},
         "count": {"type": "integer", "minimum": 1, "maximum": 1000},
         "kind": {"type": "string", "enum": ["r", "w", "x", "m"]}},
         "required": ["action"], "additionalProperties": False}},
    {"name": "press_key", "description": "Press or release an Atari key by its ST scancode (hex, e.g. 39 = space).",
     "inputSchema": {"type": "object", "properties": {
         "scancode": {"type": "string"}, "action": {"type": "string", "enum": ["make", "break"]}},
         "required": ["scancode", "action"], "additionalProperties": False}},
    {"name": "save_state", "description": "Save the machine state in an in-memory slot (0-63).",
     "inputSchema": {"type": "object", "properties": {"slot": {"type": "integer", "minimum": 0, "maximum": 63}},
                     "required": ["slot"], "additionalProperties": False}},
    {"name": "load_state", "description": "Restore a machine state saved with save_state.",
     "inputSchema": {"type": "object", "properties": {"slot": {"type": "integer", "minimum": 0, "maximum": 63}},
                     "required": ["slot"], "additionalProperties": False}},
]
SCHEMAS = {t["name"]: t["inputSchema"] for t in TOOLS}


def argument_error(schema: dict, args: dict) -> str | None:
    """Contrôler le sous-ensemble de JSON Schema publié par les outils."""
    for key in schema.get("required", []):
        if key not in args:
            return f"Missing argument '{key}'"
    for key, value in args.items():
        spec = schema["properties"].get(key)
        if spec is None:
            return f"Unknown argument '{key}'"
        if spec["type"] == "integer":
            # JSON Schema admet 1.0, mais pas true (sous-classe de int en Python).
            if type(value) is not int and not (isinstance(value, float) and value.is_integer()):
                return f"Argument '{key}' must be an integer"
            if not spec["minimum"] <= value <= spec["maximum"]:
                return f"Argument '{key}' must be in {spec['minimum']}..{spec['maximum']}"
        elif not isinstance(value, str):
            return f"Argument '{key}' must be a string"
        if "enum" in spec and value not in spec["enum"]:
            return f"Invalid value for '{key}', expected one of " + ", ".join(spec["enum"])
    return None


def one_word(value, what: str) -> str:
    s = str(value).strip()
    if not s or any(c.isspace() for c in s):
        raise ToolError("%s must be a single word" % what)
    return s


def text(s: str) -> list:
    return [{"type": "text", "text": s}]


def stop_text(reply: str) -> str:
    """Réponse d'arrêt du serveur → une phrase, puis les champs bruts."""
    f = parse_fields(reply)
    why = f.get("stop")
    where = f.get("pc", "?") + (" <%s>" % f["sym"] if "sym" in f else "")
    msg = {
        "break": "Stopped at breakpoint %s before $%s" % (f.get("id", "?"), where),
        "watch": "Stopped by watchpoint %s: %s of $%s, PC now $%s" % (
            f.get("id", "?"), f.get("access", "?"), f.get("addr", "?"), f.get("pc", "?")),
        "step": "Stepped; PC is $%s" % where,
        "frames": "Frame budget exhausted without a stop; PC is $%s" % where,
        "halted": "The CPU is halted (double bus fault) at $%s" % where,
    }.get(why, "Ran; PC is $%s" % where if why is None else "Stopped (%s)" % why)
    return "%s (frame %s)\n%s" % (msg, f.get("frame", "?"), reply[3:] if reply.startswith("ok ") else reply)


def call_tool(m: Machine, name: str, a: dict) -> list:
    if name == "start_machine":
        return text(m.start(a))
    if name == "stop_machine":
        m.stop()
        return text("machine stopped")
    if name == "machine_info":
        return text(m.cmd("hello")[3:])
    if name == "set_breakpoint":
        return text(m.cmd("break " + one_word(a["location"], "location"))[3:])
    if name == "set_watchpoint":
        return text(m.cmd("watch " + one_word(a["spec"], "spec"))[3:])
    if name == "list_breakpoints":
        return text(m.cmd("breaks")[3:])
    if name == "delete_breakpoint":
        return text(m.cmd("delete " + one_word(a["id"], "id"))[3:])
    if name == "continue":
        n = a.get("max_frames")
        return text(stop_text(m.cmd("cont" + ("" if n is None else " %d" % int(n)))))
    if name == "run_frames":
        return text(stop_text(m.cmd("run %d" % int(a["frames"]))))
    if name == "step":
        return text(stop_text(m.cmd("step %d" % int(a.get("count", 1)))))
    if name == "step_over":
        return text(stop_text(m.cmd("next")))
    if name == "step_out":
        return text(stop_text(m.cmd("finish")))
    if name == "read_registers":
        f = parse_fields(m.cmd("regs"))
        return text(json.dumps(f, indent=1))
    if name == "read_memory":
        loc = one_word(a["location"], "location")
        n = int(a.get("length", 16))
        target = parse_fields(m.cmd("sym " + loc))["addr"]      # symbole ou hexadécimal
        # peek résout déjà les symboles. Lui redonner le jeton initial évite
        # de réinterpréter une adresse formatée comme un autre nom.
        hexs = m.cmd("peek %s %d" % (loc, n))[3:]
        out = {"address": target, "length": n, "hex": hexs}
        if n in (1, 2, 4):
            out["value"] = "0x" + hexs
            out["unsigned"] = int(hexs, 16)
        return text(json.dumps(out))
    if name == "write_memory":
        return text(m.cmd("poke %s %s" % (one_word(a["location"], "location"), one_word(a["hex"], "hex")))[3:])
    if name == "disassemble":
        cmd = "disasm"
        if a.get("location") is not None:
            cmd += " " + one_word(a["location"], "location")
            if a.get("count") is not None:
                cmd += " %d" % int(a["count"])
        elif a.get("count") is not None:
            pc = parse_fields(m.cmd("regs"))["pc"]
            cmd += " %s %d" % (pc, int(a["count"]))
        return text("\n".join(m.cmd(cmd)[3:].split("|")))
    if name == "load_symbols":
        path = str(a["path"])
        if "\n" in path:
            raise ToolError("bad path")
        base = a.get("base")
        return text(m.cmd("symbols " + path + ("" if base is None else " " + one_word(base, "base")))[3:])
    if name == "lookup_symbol":
        return text(m.cmd("sym " + one_word(a["name_or_address"], "name_or_address"))[3:])
    if name == "screenshot":
        if m.work is None:
            raise ToolError("no machine running: call start_machine first")
        path = m.work / "shot.png"
        m.cmd("shot " + str(path))
        data = base64.b64encode(path.read_bytes()).decode("ascii")
        path.unlink()
        return [{"type": "image", "data": data, "mimeType": "image/png"}]
    if name == "heatmap":
        act = a["action"]
        if act == "top":
            cmd = "heat top %d" % int(a.get("count", 10)) + (" " + a["kind"] if a.get("kind") else "")
            rep = m.cmd(cmd)
            return text("\n".join(rep[3:].split("|")) if len(rep) > 2 else "(no access recorded)")
        if act not in ("on", "off", "clear"):
            raise ToolError("action must be on, off, clear or top")
        return text(m.cmd("heat " + act))
    if name == "press_key":
        if a["action"] not in ("make", "break"):
            raise ToolError("action must be make or break")
        return text(m.cmd("key %s %s" % (a["action"], one_word(a["scancode"], "scancode"))))
    if name == "save_state":
        return text(m.cmd("save %d" % int(a["slot"]))[3:])
    if name == "load_state":
        return text(m.cmd("load %d" % int(a["slot"]))[3:])
    raise KeyError(name)


def handle(m: Machine, msg: dict, state: dict):
    """Rend la réponse JSON-RPC, ou None pour une notification."""
    mid = msg.get("id")
    method = msg.get("method")
    is_note = "id" not in msg

    def result(r):
        return None if is_note else {"jsonrpc": "2.0", "id": mid, "result": r}

    def error(code, message):
        return None if is_note else {"jsonrpc": "2.0", "id": mid, "error": {"code": code, "message": message}}

    if msg.get("jsonrpc") != "2.0" or not isinstance(method, str):
        return error(-32600, "Invalid Request")
    params = msg.get("params", {})
    if not isinstance(params, dict):
        return error(-32602, "params must be an object")
    if method == "initialize":
        asked = params.get("protocolVersion")
        state["initialized"] = True
        return result({
            "protocolVersion": asked if asked in KNOWN_VERSIONS else LATEST,
            "capabilities": {"tools": {"listChanged": False}},
            "serverInfo": {"name": SERVER_NAME, "title": "NeoST Atari debugger", "version": SERVER_VERSION},
            "instructions": "Start with start_machine (optionally with a program to autostart), then "
                            "set_breakpoint on a symbol, continue, read_registers / read_memory / "
                            "disassemble, step, screenshot. All addresses are hex.",
        })
    if method.startswith("notifications/"):
        return None
    if method == "ping":
        return result({})
    if method == "tools/list":
        return result({"tools": TOOLS})
    if method == "tools/call":
        name = params.get("name")
        args = params.get("arguments", {})
        if not isinstance(name, str) or name not in SCHEMAS:
            return error(-32602, "Unknown tool: %s" % name)
        if not isinstance(args, dict):
            return error(-32602, "arguments must be an object")
        problem = argument_error(SCHEMAS[name], args)
        if problem:
            return error(-32602, f"{name}: {problem}")
        try:
            return result({"content": call_tool(m, name, args), "isError": False})
        except (ToolError, OSError) as e:
            return result({"content": text(str(e)), "isError": True})
        except (ValueError, TypeError, KeyError) as e:
            return result({"content": text("bad arguments: %s" % e), "isError": True})
    return error(-32601, "Method not found: %s" % method)


def main() -> int:
    ap = argparse.ArgumentParser(description="MCP bridge (stdio) to neost-headless --server")
    exe = "neost-headless.exe" if os.name == "nt" else "neost-headless"
    ap.add_argument("--headless", default=str(ROOT / "build" / exe))
    opts = ap.parse_args()
    m = Machine(Path(opts.headless))
    state: dict = {}
    try:
        for line in sys.stdin:
            line = line.strip()
            if not line:
                continue
            try:
                msg = json.loads(line)
            except json.JSONDecodeError:
                reply = {"jsonrpc": "2.0", "id": None, "error": {"code": -32700, "message": "Parse error"}}
            else:
                if isinstance(msg, list) or not isinstance(msg, dict):
                    reply = {"jsonrpc": "2.0", "id": None, "error": {"code": -32600, "message": "Invalid Request"}}
                else:
                    try:
                        reply = handle(m, msg, state)
                    except Exception as e:   # le pont ne meurt pas sur une requête
                        log("internal error: %r" % e)
                        reply = None if "id" not in msg else {
                            "jsonrpc": "2.0", "id": msg.get("id"),
                            "error": {"code": -32603, "message": "Internal error: %s" % e}}
            if reply is not None:
                sys.stdout.write(json.dumps(reply, separators=(",", ":")) + "\n")
                sys.stdout.flush()
    finally:
        m.stop()
    return 0


if __name__ == "__main__":
    sys.exit(main())
