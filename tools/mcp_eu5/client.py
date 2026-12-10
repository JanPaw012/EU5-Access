"""One explicit call through the real stdio MCP protocol, for terminal diagnostics.

This starts only server.py, never EU5. A lost response is never retried.
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path
import queue
import subprocess
import sys
import threading
import uuid

from bridge import ACTIONS, valid_token
from server import MAX_MCP_LINE, parse_json


class ClientError(Exception):
    pass


def single_call(tool: str, arguments: dict, *, command=None, timeout=8.0):
    command = command or [sys.executable, "-B", str(Path(__file__).with_name("server.py"))]
    proc = subprocess.Popen(command, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
    responses = queue.Queue(maxsize=8)

    def read():
        while True:
            raw = proc.stdout.readline(MAX_MCP_LINE + 1)
            if not raw:
                responses.put(None)
                return
            if len(raw) > MAX_MCP_LINE:
                responses.put(False)
                return
            responses.put(raw)

    threading.Thread(target=read, daemon=True).start()

    def send(value):
        proc.stdin.write((json.dumps(value, separators=(",", ":")) + "\n").encode("utf-8"))
        proc.stdin.flush()

    def receive(rid):
        try:
            raw = responses.get(timeout=timeout)
            if not raw:
                raise ClientError("mcp_connection_lost")
            value = parse_json(raw)
            if not isinstance(value, dict) or value.get("jsonrpc") != "2.0" or value.get("id") != rid:
                raise ClientError("invalid_mcp_response")
            return value
        except queue.Empty:
            raise ClientError("mcp_timeout") from None
        except (ValueError, UnicodeError):
            raise ClientError("invalid_mcp_response") from None

    try:
        send({"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {
            "protocolVersion": "2025-11-25", "capabilities": {},
            "clientInfo": {"name": "eu5-one-shot-mcp-client", "version": "1.0.0"}}})
        init = receive(1)
        if init.get("result", {}).get("protocolVersion") != "2025-11-25":
            raise ClientError("mcp_initialization_failed")
        send({"jsonrpc": "2.0", "method": "notifications/initialized"})
        if tool == "list":
            request = {"jsonrpc": "2.0", "id": 2, "method": "tools/list", "params": {}}
        else:
            request = {"jsonrpc": "2.0", "id": 2, "method": "tools/call",
                       "params": {"name": "eu5_" + tool, "arguments": arguments}}
        send(request)
        return receive(2)
    finally:
        try:
            proc.stdin.close()
        except OSError:
            pass
        try:
            proc.wait(timeout=3)
        except subprocess.TimeoutExpired:
            # Only this helper's MCP child, never a game or unrelated process.
            proc.terminate()
            proc.wait(timeout=3)
        proc.stdout.close()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tool", choices=["list", "status", "metadata", "focus_game", "open_credits", "back_from_credits", "request_status"])
    parser.add_argument("--session")
    parser.add_argument("--request-id")
    args = parser.parse_args()
    data = {}
    if args.tool not in ("list", "status"):
        if not valid_token(args.session):
            parser.error("this tool requires --session with the exact 32-hex session from status")
        data["session"] = args.session.lower()
    elif args.session is not None:
        parser.error("this tool does not accept --session")
    if args.tool in ACTIONS or args.tool == "request_status":
        request_id = args.request_id or (uuid.uuid4().hex if args.tool in ACTIONS else None)
        if not valid_token(request_id):
            parser.error("request_status requires the original --request-id (32 hexadecimal digits)")
        data["request_id"] = request_id.lower()
    elif args.request_id is not None:
        parser.error("this tool does not accept --request-id")
    try:
        result = single_call(args.tool, data)
        print(json.dumps(result, ensure_ascii=False, indent=2))
        return int("error" in result or result.get("result", {}).get("isError", False))
    except (ClientError, OSError) as exc:
        reason = str(exc) if isinstance(exc, ClientError) else "mcp_process_failed"
        # The ID was fixed before write. Keep it even if the stdio child disappears.
        print(json.dumps({"state": "outcome_unknown" if args.tool in ACTIONS else "unavailable",
                          "reason": reason, "operation": args.tool, **data,
                          "next_step": "Query the same request_id; do not resend the action." if args.tool in ACTIONS else "Inspect server availability."}, indent=2))
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
