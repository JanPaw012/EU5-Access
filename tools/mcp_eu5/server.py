"""EU5 Access diagnostic MCP, stdio only, Python standard library only.

MCP 2025-11-25 (initialization-based) tool capability. stdout is JSON-RPC only.
The independent DLL worker owns actions and their GUI acknowledgements.
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path
import sys

from bridge import ACTIONS, Bridge, valid_token
from winpipe import BridgeError, Provenance

SERVER_VERSION = "1.0.0"
VERSIONS = ("2024-11-05", "2025-03-26", "2025-06-18", "2025-11-25")
MAX_MCP_LINE = 16384
DEFAULT_EXE = Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe")
ROOT = Path(__file__).resolve().parents[2]
INSTRUCTIONS = (
    "Development diagnostics for an already running EU5 with the matching bridge Core. "
    "First read eu5_status, then use its exact session. Every action needs a fresh 32-hex request_id. "
    "Actions are independent: focus_game does not open a panel. Poll eu5_request_status for queued/dispatched "
    "actions; only acked proves the requested GUI state. Transport failure or timeout is not proof of no effect; "
    "query the same request_id and never retry the action with a new ID. The tools cannot launch EU5, "
    "start a campaign, operate accounts, send arbitrary input, or read private fields. "
    "A game launch still requires separate one-use human permission. Keep Ctrl+Shift+F12 available."
)


def schema(*required):
    properties = {}
    for name in required:
        properties[name] = {"type": "string", "pattern": "^[0-9a-fA-F]{32}$",
                            "description": "Exact session returned by eu5_status." if name == "session" else
                            "Unique 32 hexadecimal digits for this action; preserve it to query a lost response."}
    return {"type": "object", "properties": properties, "required": list(required), "additionalProperties": False}


def tool(name, description, fields=(), *, read_only=True):
    return {"name": f"eu5_{name}", "description": description, "inputSchema": schema(*fields),
            "annotations": {"readOnlyHint": read_only, "destructiveHint": False,
                            "idempotentHint": read_only, "openWorldHint": False}}


TOOLS = [
    tool("status", "Discover the single verified EU5 process and read bounded GUI status/session. Does not launch or focus the game."),
    tool("metadata", "Read fresh menu/Credits presence and diagnostic flags. No document, account, editor or save values.", ("session",)),
    tool("focus_game", "One explicit foreground request for the verified game HWND. Windows may refuse; needs_user_focus requires user focus. Does not open a panel.", ("session", "request_id"), read_only=False),
    tool("open_credits", "Request the existing validated menu ID8 action on the game thread. Requires focus and all ordinary guards. Poll receipt for actual GUI acknowledgement.", ("session", "request_id"), read_only=False),
    tool("back_from_credits", "Request the existing real Credits Back button on the game thread. Success needs both Credits parts closed and menu confirmed.", ("session", "request_id"), read_only=False),
    tool("request_status", "Query one action receipt without executing it again. Preserve the original session and request_id after transport loss/timeout.", ("session", "request_id")),
]
BY_NAME = {t["name"]: t for t in TOOLS}


class RpcError(Exception):
    def __init__(self, code, message):
        self.code, self.message = code, message


def strict_object(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError("duplicate member")
        result[key] = value
    return result


def parse_json(raw: bytes):
    return json.loads(raw.decode("utf-8"), object_pairs_hook=strict_object,
                      parse_constant=lambda value: (_ for _ in ()).throw(ValueError("invalid number")))


class Server:
    def __init__(self, bridge):
        self.bridge = bridge
        self.initialized = False
        self.ready = False
        self.protocol = None

    def result(self, result: dict, *, error=False):
        content = {"content": [{"type": "text", "text": json.dumps(result, ensure_ascii=False, separators=(",", ":"))}],
                   "isError": error}
        if self.protocol in ("2025-06-18", "2025-11-25"):
            content["structuredContent"] = result
        return content

    def handle(self, msg):
        rid = None
        notification = False
        try:
            if not isinstance(msg, dict) or msg.get("jsonrpc") != "2.0" or not isinstance(msg.get("method"), str):
                raise RpcError(-32600, "Invalid Request")
            notification = "id" not in msg
            rid = msg.get("id")
            if not notification and (isinstance(rid, bool) or not isinstance(rid, (int, str)) or
                                     isinstance(rid, str) and len(rid) > 128):
                rid = None
                raise RpcError(-32600, "Invalid request id")
            params = msg.get("params", {})
            if not isinstance(params, dict):
                raise RpcError(-32602, "Parameters must be an object")
            method = msg["method"]
            if notification:
                if method == "notifications/initialized" and self.initialized:
                    self.ready = True
                # Cancellation cannot roll back a command already accepted by the DLL.
                # All IPC is bounded; notifications produce no response or side effects.
                return None
            if method == "initialize":
                if self.initialized:
                    raise RpcError(-32600, "Already initialized")
                if not isinstance(params.get("protocolVersion"), str) or not isinstance(params.get("capabilities"), dict) or not isinstance(params.get("clientInfo"), dict):
                    raise RpcError(-32602, "Invalid initialization")
                requested = params["protocolVersion"]
                self.protocol = requested if requested in VERSIONS else VERSIONS[-1]
                self.initialized = True
                value = {"protocolVersion": self.protocol, "capabilities": {"tools": {"listChanged": False}},
                         "serverInfo": {"name": "eu5-access-diagnostics", "version": SERVER_VERSION},
                         "instructions": INSTRUCTIONS}
            elif method == "ping":
                value = {}
            elif method not in ("tools/list", "tools/call"):
                raise RpcError(-32601, "Method not found")
            elif not self.ready:
                raise RpcError(-32002, "Server not initialized")
            elif method == "tools/list":
                if params.get("cursor") is not None:
                    raise RpcError(-32602, "No pagination cursor is supported")
                value = {"tools": TOOLS}
            else:
                value = self.call_tool(params)
            return {"jsonrpc": "2.0", "id": rid, "result": value}
        except RpcError as exc:
            if notification:
                return None
            return {"jsonrpc": "2.0", "id": rid, "error": {"code": exc.code, "message": exc.message}}
        except Exception:
            # Fail closed; exceptions and request text can contain private or local values.
            if notification:
                return None
            return {"jsonrpc": "2.0", "id": rid, "error": {"code": -32603, "message": "Internal error"}}

    def call_tool(self, params):
        name = params.get("name")
        if not isinstance(name, str) or name not in BY_NAME:
            raise RpcError(-32602, "Unknown tool")
        args = params.get("arguments", {})
        required = set(BY_NAME[name]["inputSchema"]["required"])
        if not isinstance(args, dict) or set(args) != required or any(not valid_token(v) for v in args.values()):
            raise RpcError(-32602, "Invalid tool arguments")
        op = name.removeprefix("eu5_")
        normalized = {k: v.lower() for k, v in args.items()}
        try:
            if op == "status":
                result = self.bridge.status()
            else:
                result = self.bridge.call(op, **normalized)
            stale = result.get("state") == "snapshot" and not result.get("snapshot", {}).get("fresh")
            return self.result(result, error=stale or result.get("state") in {"rejected", "timeout", "cancelled", "not_found"})
        except BridgeError as exc:
            result = {"operation": op, "state": "outcome_unknown" if exc.may_have_sent and op in ACTIONS else "unavailable",
                      "reason": exc.code, **normalized}
            if exc.may_have_sent and op in ACTIONS:
                result["next_step"] = "Query eu5_request_status with this session and request_id; do not retry the action."
            return self.result(result, error=True)


def serve(server: Server, source, sink):
    while True:
        raw = source.readline(MAX_MCP_LINE + 1)
        if not raw:
            return 0
        if len(raw) > MAX_MCP_LINE:
            response = {"jsonrpc": "2.0", "id": None, "error": {"code": -32600, "message": "MCP frame too large"}}
            sink.write((json.dumps(response, separators=(",", ":")) + "\n").encode("utf-8"))
            sink.flush()
            return 2
        try:
            if not raw.endswith(b"\n"):
                raise ValueError()
            message = parse_json(raw)
            response = server.handle(message)
        except (ValueError, UnicodeError, RecursionError):
            response = {"jsonrpc": "2.0", "id": None, "error": {"code": -32700, "message": "Parse error"}}
        if response is not None:
            sink.write((json.dumps(response, ensure_ascii=False, separators=(",", ":")) + "\n").encode("utf-8"))
            sink.flush()


def main():
    parser = argparse.ArgumentParser(description="EU5 diagnostic MCP over stdio; does not launch EU5")
    parser.add_argument("--manifest", type=Path, default=ROOT / "build" / "inprocess-install.json")
    parser.add_argument("--game-exe", type=Path, default=DEFAULT_EXE)
    args = parser.parse_args()
    try:
        bridge = Bridge(Provenance(args.manifest.resolve(), args.game_exe.resolve()))
        return serve(Server(bridge), sys.stdin.buffer, sys.stdout.buffer)
    except (BridgeError, OSError):
        sys.stderr.write("EU5 diagnostic MCP unavailable.\n")
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
