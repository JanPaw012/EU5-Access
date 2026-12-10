"""Protocol, bridge and Windows own-process IPC checks. Never starts or contacts EU5."""
from __future__ import annotations

import ctypes
from ctypes import wintypes as w
import io
import json
import os
from pathlib import Path
from types import SimpleNamespace
import subprocess
import sys
import threading
import time
import unittest
from unittest import mock
import uuid

from bridge import ACTIONS, Bridge, decode, encode
from client import single_call
from server import MAX_MCP_LINE, Server, parse_json, serve
from winpipe import BridgeError, CORE_BUILD, DB67_CORE_BUILD, DB67_EXE_SHA256, EXPECTED_EXE_SHA256, Identity, MAX_RESPONSE, PIPE_PREFIX, Provenance, WindowsAPI

SID = "0123456789abcdef" * 2
RID = "fedcba9876543210" * 2
IDENTITY = Identity(4321, "01DD123456789ABC", EXPECTED_EXE_SHA256, "B" * 64)


def reply(rid=RID, sid=SID, state="snapshot", reason="fresh", op="status", **change):
    data = dict(magic="EUD1", rid=rid, sid=sid, state=state, reason=reason, op=op, age="20",
                menu="2", view="1", document="1", paused="0", focused="1", busy="0", ready="1",
                pid=str(IDENTITY.pid), creation=IDENTITY.creation, core=CORE_BUILD)
    data.update(change)
    return ("\t".join(data.values()) + "\n").encode("ascii")


class FakeEndpoint:
    def __init__(self):
        self.calls = []
        self.mutations = 0
        self.error = None
        self.receipts = {}

    def discover_pid(self):
        return IDENTITY.pid

    def exchange(self, pid, request, expected=None):
        self.calls.append(request)
        _, rid, sid, op, target = request.decode().strip().split("\t")
        if self.error:
            raise self.error
        if sid not in ("-", SID):
            return reply(rid=rid, state="rejected", reason="session_mismatch", op=op), IDENTITY
        if op in ACTIONS:
            if rid not in self.receipts:
                self.mutations += 1
                self.receipts[rid] = op
            return reply(rid=rid, state="queued", reason="accepted", op=op), IDENTITY
        if op == "request_status":
            if target in self.receipts:
                return reply(rid=rid, state="acked", reason="confirmed", op=self.receipts[target]), IDENTITY
            return reply(rid=rid, state="not_found", reason="unknown_request", op=op), IDENTITY
        return reply(rid=rid, op=op), IDENTITY


class ProtocolTests(unittest.TestCase):
    def test_executable_and_core_tag_are_a_pair(self):
        db67 = Identity(IDENTITY.pid, IDENTITY.creation, DB67_EXE_SHA256, IDENTITY.core_sha256)
        self.assertEqual(decode(reply(core=DB67_CORE_BUILD), RID, "-", "status", db67)["core_build"], DB67_CORE_BUILD)
        for raw, identity in ((reply(), db67), (reply(core=DB67_CORE_BUILD), IDENTITY),
                              (reply(), Identity(IDENTITY.pid, IDENTITY.creation, "A"*64, IDENTITY.core_sha256))):
            with self.subTest(identity=identity), self.assertRaisesRegex(BridgeError, "bridge_version_mismatch"):
                decode(raw, RID, "-", "status", identity)

    def test_exact_wire_and_decode(self):
        self.assertEqual(encode(RID, SID, "open_credits"), f"EUD1\t{RID}\t{SID}\topen_credits\t-\n".encode())
        value = decode(reply(), RID, "-", "status", IDENTITY)
        self.assertEqual(value["snapshot"]["menu"], "shown")
        self.assertNotIn("text", value)

    def test_invalid_frames_never_yield_partial_snapshot(self):
        invalid = [b"", reply()[:-1], reply()+b"x", reply()+reply(), b"x"*(MAX_RESPONSE+1),
                   reply(magic="EUD2"), reply(rid="0"*32), reply(sid="bad"), reply(state="success"),
                   reply(menu="3"), reply(paused="9"), reply(pid="1234"), reply(creation="0"*16),
                   reply(core="other"), reply(age="-1"), reply(age=str(2**32)), reply(reason="private@example.org"),
                   reply(op="open_credits"), reply().replace(b"snapshot", b"snap\x80shot")]
        for raw in invalid:
            with self.subTest(raw=raw[:30]), self.assertRaises(BridgeError):
                decode(raw, RID, "-", "status", IDENTITY)

    def test_wrong_session_refuses(self):
        with self.assertRaisesRegex(BridgeError, "session_identity_changed"):
            decode(reply(), RID, "a"*32, "status", IDENTITY)

    def test_dispatch_is_not_ack(self):
        self.assertNotEqual(decode(reply(state="dispatched", op="open_credits"), RID, SID, "open_credits", IDENTITY)["confirmation"], "game_gui_confirmed")
        self.assertEqual(decode(reply(state="acked", op="open_credits"), RID, SID, "open_credits", IDENTITY)["confirmation"], "game_gui_confirmed")

    def test_stale_snapshot_does_not_publish_cached_gui_flags(self):
        self.assertEqual(decode(reply(reason="stale"), RID, SID, "status", IDENTITY)["snapshot"], {"fresh":False})


class ProvenanceTests(unittest.TestCase):
    def setUp(self):
        self.exe = Path(r"C:\fixture\binaries\eu5.exe")
        self.api = mock.Mock()
        self.api.process.return_value = (123, str(self.exe), IDENTITY.creation)
        self.api.core_module_paths.return_value = [str(self.exe.parent / "EU5AccessCore.dll")]
        self.provenance = Provenance(Path("manifest.json"), self.exe, api=self.api)
        self.provenance.install_identity = mock.Mock(return_value=(EXPECTED_EXE_SHA256, "B"*64))

    def test_db67_manifest_is_exact_and_fresh(self):
        data={"Mode":"Active","ExeHash":DB67_EXE_SHA256,"Files":{name:"B"*64 for name in ("Core","Proxy","Controller","License")}}
        provenance=Provenance(Path("manifest.json"),self.exe,api=self.api)
        provenance._hash=lambda path:DB67_EXE_SHA256 if path.name=="eu5.exe" else "B"*64
        with mock.patch.object(Path,"stat",return_value=SimpleNamespace(st_size=500)):
            with mock.patch.object(Path,"read_text",return_value=json.dumps(data)):
                self.assertEqual(provenance.install_identity(), (DB67_EXE_SHA256, "B"*64))
                _, identity=provenance.verified_process(IDENTITY.pid)
                self.assertEqual(identity.exe_sha256, DB67_EXE_SHA256)
            data["ExeHash"]=EXPECTED_EXE_SHA256
            with mock.patch.object(Path,"read_text",return_value=json.dumps(data)), self.assertRaisesRegex(BridgeError, "exe_hash_mismatch"):
                provenance.install_identity()

    def test_path_module_and_creation_are_required(self):
        for field, value in [("path",r"C:\other\eu5.exe"),("modules",[]),
                             ("modules",[r"C:\other\EU5AccessCore.dll"]),
                             ("creation","0000000000000001")]:
            with self.subTest(field=field,value=value):
                self.api.process.return_value=(123,value if field=="path" else str(self.exe),
                                               value if field=="creation" else IDENTITY.creation)
                self.api.core_module_paths.return_value=value if field=="modules" else [str(self.exe.parent/"EU5AccessCore.dll")]
                with self.assertRaises(BridgeError):
                    self.provenance.verified_process(IDENTITY.pid, Identity(IDENTITY.pid,IDENTITY.creation,EXPECTED_EXE_SHA256,"B"*64))

    def test_manifest_unknown_or_mismatched_files_refuse(self):
        names={"Core":"EU5AccessCore.dll","Proxy":"VERSION.dll","Controller":"nvdaControllerClient.dll","License":"EU5Access-NVDA-license.txt"}
        data={"Mode":"Active","ExeHash":EXPECTED_EXE_SHA256,"Files":{name:"B"*64 for name in names}}
        provenance=Provenance(Path("manifest.json"),self.exe,api=self.api)
        provenance._hash=lambda path:EXPECTED_EXE_SHA256 if path.name=="eu5.exe" else "B"*64
        with mock.patch.object(Path,"stat",return_value=SimpleNamespace(st_size=500)):
            with mock.patch.object(Path,"read_text",return_value=json.dumps(data)):
                self.assertEqual(provenance.install(),"B"*64)
            data["Files"]["Unowned"]="B"*64
            with mock.patch.object(Path,"read_text",return_value=json.dumps(data)),self.assertRaises(BridgeError):
                provenance.install()
            del data["Files"]["Unowned"]
            data["Files"]["Core"]="C"*64
            with mock.patch.object(Path,"read_text",return_value=json.dumps(data)),self.assertRaises(BridgeError):
                provenance.install()


class BridgeTests(unittest.TestCase):
    def setUp(self):
        self.endpoint = FakeEndpoint()
        self.bridge = Bridge(self.endpoint)

    def test_open_poll_and_reused_id_queries_only(self):
        self.bridge.status()
        self.assertEqual(self.bridge.call("open_credits", SID, RID)["state"], "queued")
        self.assertEqual(self.bridge.call("open_credits", SID, RID)["state"], "acked")
        self.assertEqual(self.endpoint.mutations, 1)
        self.assertIn(b"request_status", self.endpoint.calls[-1])

    def test_second_action_busy(self):
        self.bridge.call("open_credits", SID, RID)
        with self.assertRaisesRegex(BridgeError, "action_in_flight"):
            self.bridge.call("back_from_credits", SID, "a"*32)
        self.assertEqual(self.endpoint.mutations, 1)

    def test_timeout_after_write_retains_id_no_retry(self):
        self.bridge.status()
        self.endpoint.error = BridgeError("pipe_timeout", may_have_sent=True)
        with self.assertRaises(BridgeError):
            self.bridge.call("open_credits", SID, RID)
        self.assertEqual(self.bridge.pending[SID], RID)
        self.endpoint.error = None
        result = self.bridge.call("open_credits", SID, RID)
        self.assertEqual(result["state"], "not_found")
        self.assertEqual(self.endpoint.mutations, 0)
        self.assertIn(b"request_status", self.endpoint.calls[-1])

    def test_id_conflict(self):
        self.bridge.call("open_credits", SID, RID)
        with self.assertRaisesRegex(BridgeError, "request_id_conflict"):
            self.bridge.call("back_from_credits", SID, RID)

    def test_restart_mcp_still_backend_deduplicates(self):
        self.bridge.call("open_credits", SID, RID)
        Bridge(self.endpoint).call("open_credits", SID, RID)
        self.assertEqual(self.endpoint.mutations, 1)

    def test_reconnected_wrong_session_does_not_mutate(self):
        with self.assertRaises(BridgeError):
            self.bridge.call("open_credits", "a"*32, RID)
        self.assertEqual(self.endpoint.mutations, 0)


class McpTests(unittest.TestCase):
    def setUp(self):
        self.endpoint = FakeEndpoint()
        self.server = Server(Bridge(self.endpoint))

    def initialize(self, version="2025-11-25"):
        result = self.server.handle({"jsonrpc":"2.0", "id":1, "method":"initialize", "params":{
            "protocolVersion":version, "capabilities":{}, "clientInfo":{"name":"tests", "version":"1"}}})
        self.server.handle({"jsonrpc":"2.0", "method":"notifications/initialized"})
        return result

    def call(self, name="eu5_status", args=None):
        return self.server.handle({"jsonrpc":"2.0", "id":2, "method":"tools/call", "params":{
            "name":name, "arguments":args or {}}})

    def test_handshake_list_and_status(self):
        self.assertEqual(self.initialize()["result"]["protocolVersion"], "2025-11-25")
        listing = self.server.handle({"jsonrpc":"2.0", "id":2, "method":"tools/list"})
        self.assertEqual(len(listing["result"]["tools"]), 6)
        value = self.call()["result"]
        self.assertFalse(value["isError"])
        self.assertEqual(value["structuredContent"]["session"], SID)

    def test_legacy_client_uses_text_content(self):
        self.initialize("2025-03-26")
        result = self.call()["result"]
        self.assertNotIn("structuredContent", result)
        self.assertIn("content", result)

    def test_unknown_version_negotiates_supported(self):
        self.assertEqual(self.initialize("2099-01-01")["result"]["protocolVersion"], "2025-11-25")

    def test_no_actions_before_initialized(self):
        self.assertEqual(self.call()["error"]["code"], -32002)
        self.assertFalse(self.endpoint.calls)

    def test_bad_args_unknown_tools_and_notifications_no_side_effect(self):
        self.initialize()
        for name, args in [("eu5_status", {"private":"value"}), ("eu5_open_credits", {"session":SID}),
                           ("eu5_open_credits", {"session":SID,"request_id":True}), ("launch_game", {})]:
            self.assertIn("error", self.call(name,args))
        self.assertIsNone(self.server.handle({"jsonrpc":"2.0","method":"tools/call","params":{"name":"eu5_open_credits","arguments":{"session":SID,"request_id":RID}}}))
        self.assertIsNone(self.server.handle({"jsonrpc":"2.0","method":"unknown_notification"}))
        self.assertFalse(self.endpoint.calls)

    def test_post_write_timeout_returns_original_identity_and_unknown(self):
        self.initialize()
        self.call()
        self.endpoint.error = BridgeError("pipe_timeout", may_have_sent=True)
        result = self.call("eu5_open_credits", {"session":SID,"request_id":RID})["result"]
        self.assertTrue(result["isError"])
        self.assertEqual(result["structuredContent"]["request_id"], RID)
        self.assertEqual(result["structuredContent"]["state"], "outcome_unknown")

    def test_duplicate_json_keys_and_oversized_frame(self):
        with self.assertRaises(ValueError):
            parse_json(b'{"method":"tools/call","method":"ping"}')
        sink = io.BytesIO()
        self.assertEqual(serve(self.server, io.BytesIO(b"x"*(MAX_MCP_LINE+1)), sink),2)
        self.assertEqual(json.loads(sink.getvalue())["error"]["code"], -32600)
        self.assertFalse(self.endpoint.calls)

    def test_stdin_parse_failure_no_secret_echo(self):
        sink = io.BytesIO()
        serve(self.server, io.BytesIO(b'{"private": "do-not-echo",}\n'), sink)
        self.assertNotIn(b"do-not-echo", sink.getvalue())

    def test_actual_stdio_subprocess(self):
        command = [sys.executable,"-B",str(Path(__file__).resolve()),"--stdio-fixture"]
        value = single_call("status",{},command=command)
        self.assertEqual(value["result"]["structuredContent"]["session"], SID)
        listing = single_call("list",{},command=command)
        self.assertEqual(len(listing["result"]["tools"]),6)


@unittest.skipUnless(os.name == "nt", "Windows named pipes")
class WindowsPipeTests(unittest.TestCase):
    def setUp(self):
        self.api = WindowsAPI()
        k = self.api.k
        k.CreateNamedPipeW.argtypes = [w.LPCWSTR,w.DWORD,w.DWORD,w.DWORD,w.DWORD,w.DWORD,w.DWORD,ctypes.c_void_p]
        k.CreateNamedPipeW.restype = w.HANDLE
        k.ConnectNamedPipe.argtypes = [w.HANDLE,ctypes.c_void_p]
        k.ConnectNamedPipe.restype = w.BOOL
        k.DisconnectNamedPipe.argtypes = [w.HANDLE]
        k.DisconnectNamedPipe.restype = w.BOOL
        k.FlushFileBuffers.argtypes = [w.HANDLE]
        k.FlushFileBuffers.restype = w.BOOL
        self.received = []

    def pipe_fixture(self, *, delay=0, response=b"EUD1\n", read_expected=True):
        name = PIPE_PREFIX + "test." + uuid.uuid4().hex
        handle = self.api.k.CreateNamedPipeW(name, 3 | 0x00080000, 4 | 2 | 8, 1, 4096, 4096, 1000, None)
        self.assertNotEqual(handle, self.api.INVALID_HANDLE)
        finished = threading.Event()
        def run():
            try:
                if not self.api.k.ConnectNamedPipe(handle,None) and ctypes.get_last_error()!=535:
                    return
                buffer=ctypes.create_string_buffer(512)
                count=w.DWORD()
                self.api.k.ReadFile(handle,buffer,512,ctypes.byref(count),None)
                if count.value:
                    self.received.append(buffer.raw[:count.value])
                if read_expected:
                    time.sleep(delay)
                    data=ctypes.create_string_buffer(response)
                    if self.api.k.WriteFile(handle,data,len(response),ctypes.byref(count),None):
                        # Disconnect discards unread output. Retain this own-process
                        # fixture until the client reads it or closes after timeout.
                        self.api.k.FlushFileBuffers(handle)
            finally:
                self.api.k.DisconnectNamedPipe(handle)
                self.api.close(handle)
                finished.set()
        thread=threading.Thread(target=run,daemon=True)
        thread.start()
        return name,finished

    def test_real_pipe_roundtrip_and_peer_validation(self):
        name,finished=self.pipe_fixture()
        called=[]
        result=self.api.exchange(os.getpid(),b"request\n",validate_peer=lambda:called.append(True),pipe_name=name)
        self.assertEqual(result,b"EUD1\n")
        self.assertEqual(self.received,[b"request\n"])
        self.assertEqual(called,[True])
        self.assertTrue(finished.wait(2))

    def test_peer_pid_mismatch_never_writes(self):
        name,finished=self.pipe_fixture(read_expected=False)
        with self.assertRaisesRegex(BridgeError,"pipe_peer_mismatch") as cm:
            self.api.exchange(os.getpid()+1,b"request\n",validate_peer=lambda:None,pipe_name=name)
        self.assertFalse(cm.exception.may_have_sent)
        self.assertTrue(finished.wait(2))
        self.assertEqual(self.received,[])

    def test_timeout_after_write_is_unknown(self):
        name,finished=self.pipe_fixture(delay=.2)
        with self.assertRaises(BridgeError) as cm:
            self.api.exchange(os.getpid(),b"request\n",validate_peer=lambda:None,pipe_name=name,timeout_ms=50)
        self.assertTrue(cm.exception.may_have_sent)
        self.assertTrue(finished.wait(2))
        self.assertEqual(self.received,[b"request\n"])

    def test_oversized_response_is_refused(self):
        name,finished=self.pipe_fixture(response=b"a"*(MAX_RESPONSE+1)+b"\n")
        with self.assertRaises(BridgeError):
            self.api.exchange(os.getpid(),b"request\n",validate_peer=lambda:None,pipe_name=name)
        self.assertTrue(finished.wait(2))


if __name__ == "__main__":
    if sys.argv[1:] == ["--stdio-fixture"]:
        raise SystemExit(serve(Server(Bridge(FakeEndpoint())),sys.stdin.buffer,sys.stdout.buffer))
    unittest.main()
