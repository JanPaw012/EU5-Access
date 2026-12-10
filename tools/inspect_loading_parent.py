"""Inspect the first complete, read-only EU5 loading-state snapshot.

The trace contains five 0x500-byte object copies, not the memory behind their
pointers. This tool does not open EU5 or dereference a name pointer.
"""

from __future__ import annotations

import argparse
from pathlib import Path
import struct
import sys

from analyze_loading_state import OBJECT_NAMES, TraceError, read_trace


EXPECTED_NAMES = (
    "preloading_widget",
    None,
    "loading_ingame_resources",
    None,
    "transition_ready_to_commit",
)
EXPECTED_PARENTS = (None, 0, 1, 0, 3)


def ascii_prefix(field: bytes) -> str | None:
    prefix = field.split(b"\0", 1)[0]
    if not prefix or len(prefix) == len(field):
        return None
    if any(byte < 0x20 or byte > 0x7E for byte in prefix):
        return None
    return prefix.decode("ascii")


def run() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path, help="loading-state-PID.bin")
    parser.add_argument("--expect-pid", type=int, help="odrzuć ślad innego procesu")
    parser.add_argument("--module-base", type=lambda value: int(value, 0),
                        help="opcjonalna podstawa eu5.exe z raportu sondy")
    args = parser.parse_args()
    try:
        trace = read_trace(args.trace)
        if args.expect_pid is not None and trace.pid != args.expect_pid:
            raise TraceError(f"PID śladu {trace.pid} różni się od {args.expect_pid}")
        if not trace.samples:
            raise TraceError("Ślad nie ma pełnej próbki")
        sample = trace.samples[0]
        print(f"PID {trace.pid}; próbka #{sample.sequence}; "
              f"UTC {sample.utc.isoformat(timespec='milliseconds')}; "
              f"panel=0x{sample.panel:X}")
        for index, name in enumerate(OBJECT_NAMES):
            blob = sample.objects[index]
            vtable = struct.unpack_from("<Q", blob, 0)[0]
            parent = struct.unpack_from("<Q", blob, 0xF0)[0]
            expected_index = EXPECTED_PARENTS[index]
            expected_parent = sample.panel if expected_index is None else sample.addresses[expected_index]
            field = blob[0x198:0x1D8]
            pointer = struct.unpack_from("<Q", field)[0]
            inline = ascii_prefix(field)
            print(f"{name}: address=0x{sample.addresses[index]:X} "
                  f"vtable=0x{vtable:X} parent=0x{parent:X} "
                  f"expected_parent=0x{expected_parent:X} "
                  f"parent_match={parent == expected_parent}")
            print(f"  name_expected={EXPECTED_NAMES[index] or '(row; no name required)'} "
                  f"name_field_hex={field.hex(' ')}")
            print(f"  name_inline_ascii={inline!r} name_pointer_candidate=0x{pointer:X} "
                  "(pointer target is not in this trace)")
            if args.module_base is not None:
                print(f"  vtable_rva=0x{vtable - args.module_base:X}")
        return 0
    except (OSError, TraceError) as exc:
        print(f"Błąd: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(run())
