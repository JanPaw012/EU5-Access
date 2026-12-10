"""Translate the deliberately small DLL protocol into public diagnostic metadata."""
from __future__ import annotations

from dataclasses import asdict
import re
import uuid

from winpipe import BridgeError, Identity, MAX_RESPONSE, SUPPORTED_BUILDS

HEX32 = re.compile(r"^[0-9a-fA-F]{32}$")
HEX16 = re.compile(r"^[0-9a-fA-F]{16}$")
REASON = re.compile(r"^[a-z][a-z0-9_]{0,63}$")
OPS = {"status", "metadata", "open_credits", "back_from_credits", "focus_game", "request_status"}
ACTIONS = {"open_credits", "back_from_credits", "focus_game"}
STATES = {"snapshot", "queued", "validating", "dispatched", "acked", "rejected", "timeout", "cancelled", "not_found"}
PENDING = {"queued", "validating", "dispatched"}
GUI = {0: "unknown", 1: "hidden", 2: "shown"}


def valid_token(value) -> bool:
    return isinstance(value, str) and HEX32.fullmatch(value) is not None


def encode(request_id: str, session: str, op: str, target: str = "-") -> bytes:
    if not valid_token(request_id) or (session != "-" and not valid_token(session)) or op not in OPS:
        raise BridgeError("invalid_wire_request")
    if target != "-" and not valid_token(target):
        raise BridgeError("invalid_wire_request")
    if op == "request_status" and target == "-":
        raise BridgeError("invalid_wire_request")
    if op != "request_status" and target != "-":
        raise BridgeError("invalid_wire_request")
    return f"EUD1\t{request_id.lower()}\t{session.lower()}\t{op}\t{target.lower()}\n".encode("ascii")


def decode(raw: bytes, request_id: str, session: str, op: str, identity: Identity) -> dict:
    try:
        if len(raw) > MAX_RESPONSE or raw.count(b"\n") != 1 or not raw.endswith(b"\n"):
            raise ValueError()
        parts = raw[:-1].decode("ascii").split("\t")
        if len(parts) != 17:
            raise ValueError()
        magic, rid, sid, state, reason, actual_op, age, menu, view, document, paused, focused, busy, ready, pid, creation, core = parts
        if magic != "EUD1" or not valid_token(rid) or rid.lower() != request_id.lower() or not valid_token(sid):
            raise ValueError()
        if session != "-" and sid.lower() != session.lower():
            raise BridgeError("session_identity_changed", may_have_sent=True)
        if state not in STATES or REASON.fullmatch(reason) is None or actual_op not in OPS:
            raise ValueError()
        if op != "request_status" and actual_op != op:
            raise ValueError()
        if op == "request_status" and actual_op not in ACTIONS and state != "not_found" and state != "rejected":
            raise ValueError()
        numerals = [age, menu, view, document, paused, focused, busy, ready, pid]
        if any(not x.isascii() or not x.isdigit() or len(x) > 10 for x in numerals):
            raise ValueError()
        age_i, menu_i, view_i, doc_i, paused_i, focused_i, busy_i, ready_i, pid_i = map(int, numerals)
        if age_i > 0xFFFFFFFF or any(x not in GUI for x in (menu_i, view_i, doc_i)):
            raise ValueError()
        if any(x not in (0, 1) for x in (paused_i, focused_i, busy_i, ready_i)):
            raise ValueError()
        if pid_i != identity.pid or not HEX16.fullmatch(creation) or creation.upper() != identity.creation:
            raise BridgeError("process_identity_changed", may_have_sent=True)
        if core != SUPPORTED_BUILDS.get(identity.exe_sha256):
            raise BridgeError("bridge_version_mismatch", may_have_sent=True)
        result = {"session": sid.lower(), "request_id": request_id.lower(), "operation": actual_op,
                  "state": state, "reason": reason, "age_ms": age_i,
                  "process": asdict(identity), "core_build": core}
        if state == "snapshot" and reason == "fresh":
            result["snapshot"] = {"menu": GUI[menu_i], "credits_view": GUI[view_i],
                                  "credits_document": GUI[doc_i], "paused": bool(paused_i),
                                  "focused": bool(focused_i), "busy": bool(busy_i), "ready": bool(ready_i),
                                  "fresh": True}
        elif state == "snapshot":
            result["snapshot"] = {"fresh": False}
        if state == "acked":
            result["confirmation"] = "game_gui_confirmed"
        elif state == "dispatched":
            result["confirmation"] = "event_dispatched_gui_not_yet_confirmed"
        elif state == "timeout":
            result["confirmation"] = "outcome_unconfirmed_do_not_retry"
        elif state == "not_found":
            result["confirmation"] = "no_receipt_not_proof_of_no_effect"
        return result
    except (ValueError, UnicodeError):
        raise BridgeError("invalid_wire_response", may_have_sent=True) from None


class Bridge:
    def __init__(self, provenance):
        self.provenance = provenance
        self.sessions: dict[str, Identity] = {}
        self.receipts: dict[tuple[str, str], dict] = {}
        self.pending: dict[str, str] = {}

    def _wire(self, op: str, session: str, request_id: str, target: str = "-") -> dict:
        expected = self.sessions.get(session)
        pid = expected.pid if expected else self.provenance.discover_pid()
        request = encode(request_id, session, op, target)
        raw, identity = self.provenance.exchange(pid, request, expected)
        result = decode(raw, request_id, session, op, identity)
        if result["session"] not in self.sessions and len(self.sessions) >= 8:
            # Session capacity is fail closed; never evict an uncertain command to admit another.
            raise BridgeError("client_session_capacity", may_have_sent=op in ACTIONS)
        self.sessions[result["session"]] = identity
        return result

    def status(self) -> dict:
        return self._wire("status", "-", uuid.uuid4().hex)

    def _known_session(self, session: str):
        if session not in self.sessions:
            # A one-shot MCP client may reconnect. Read-only handshake binds the supplied session;
            # it never accepts a replacement session or sends an action on a mismatch.
            result = self._wire("status", session, uuid.uuid4().hex)
            if result["state"] != "snapshot":
                raise BridgeError("session_not_ready")

    def call(self, op: str, session: str, request_id: str | None = None) -> dict:
        self._known_session(session)
        if op in ACTIONS:
            assert request_id is not None
            key = (session, request_id)
            if key in self.receipts:
                receipt = self.receipts[key]
                if receipt["operation"] != op:
                    raise BridgeError("request_id_conflict")
                # Existing IDs are queried, never retransmitted as a mutation.
                return self.call("request_status", session, request_id)
            if session in self.pending:
                raise BridgeError("action_in_flight")
            if sum(1 for sid, _ in self.receipts if sid == session) >= 128:
                raise BridgeError("client_receipt_capacity")
            self.receipts[key] = {"operation": op}
            self.pending[session] = request_id
            try:
                result = self._wire(op, session, request_id)
            except BridgeError as exc:
                if not exc.may_have_sent:
                    self.pending.pop(session, None)
                raise
            if result["state"] not in PENDING:
                self.pending.pop(session, None)
            return result
        if op == "request_status":
            assert request_id is not None
            result = self._wire(op, session, uuid.uuid4().hex, request_id)
            result["query_request_id"] = result["request_id"]
            result["request_id"] = request_id
            if result["state"] not in PENDING and self.pending.get(session) == request_id:
                self.pending.pop(session, None)
            return result
        if op == "metadata":
            return self._wire(op, session, uuid.uuid4().hex)
        raise BridgeError("unknown_operation")
