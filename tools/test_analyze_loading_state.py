"""Synthetic format check; no EU5 process or game files are accessed."""

from datetime import datetime, timedelta, timezone
from pathlib import Path
import struct
from tempfile import TemporaryDirectory
import unittest

import analyze_loading_state as analyzer


def synthetic_record(sequence: int, utc: datetime, loading_row_value: int) -> bytes:
    delta = utc - analyzer.FILETIME_EPOCH
    filetime = (delta.days * 86400 + delta.seconds) * 10_000_000 + delta.microseconds * 10
    objects = [bytearray(analyzer.OBJECT_BYTES) for _ in analyzer.OBJECT_NAMES]
    struct.pack_into("<I", objects[1], 0xD8, loading_row_value)
    prefix = analyzer.RECORD_PREFIX.pack(filetime, 1000 + sequence * 1000,
                                         0x100000, 0x101000, 0x102000, 0x103000,
                                         0x104000, 0x105000, sequence, 0)
    return prefix + b"".join(objects)


class TraceTests(unittest.TestCase):
    def test_two_windows_expose_changed_field_without_classifying_it(self):
        utc = datetime(2026, 9, 29, 1, 29, tzinfo=timezone.utc)
        header = analyzer.HEADER.pack(analyzer.MAGIC, 1, analyzer.HEADER.size,
                                      analyzer.RECORD_BYTES, 5, analyzer.OBJECT_BYTES,
                                      analyzer.MAX_RECORDS, 4321, 0)
        data = (header + synthetic_record(0, utc, 0x00004038) +
                synthetic_record(1, utc + timedelta(minutes=1), 0x00004028))
        with TemporaryDirectory() as directory:
            path = Path(directory) / "loading-state-4321.bin"
            path.write_bytes(data)
            trace = analyzer.read_trace(path)
            self.assertEqual(2, len(trace.samples))
            self.assertEqual(4321, trace.pid)
            stable, disjoint = analyzer.candidate_changes(trace.samples[:1], trace.samples[1:])
            self.assertIn(("loading_row", 0xD8, {0x00004038}, {0x00004028}), stable)
            self.assertEqual([], disjoint)
            local_tz = timezone(timedelta(hours=2))
            midpoint = utc + timedelta(seconds=30)
            first = analyzer.parse_window("03:29:00", local_tz, midpoint, 15)
            second = analyzer.parse_window("03:30:00", local_tz, midpoint, 15)
            self.assertTrue(first[0] <= trace.samples[0].utc <= first[1])
            self.assertTrue(second[0] <= trace.samples[1].utc <= second[1])
            path.write_bytes(data[:-1])
            with self.assertRaisesRegex(analyzer.TraceError, "Niepełny rekord"):
                analyzer.read_trace(path)


if __name__ == "__main__":
    unittest.main()
