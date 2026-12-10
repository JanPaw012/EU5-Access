"""Read-only comparison of EU5's bounded loading-state diagnostic trace.

The format is defined by native/loading_probe.inc. This tool reports changing
fields; a change alone is not evidence that an element is currently visible.
"""

from __future__ import annotations

import argparse
from dataclasses import dataclass
from datetime import datetime, timedelta, timezone
from pathlib import Path
import re
import struct
import sys
from zoneinfo import ZoneInfo, ZoneInfoNotFoundError


MAGIC = b"EU5LDS1\0"
HEADER = struct.Struct("<8s8I")
RECORD_PREFIX = struct.Struct("<QQQ5QII")
OBJECT_NAMES = ("preloading", "loading_row", "loading_text", "ready_row", "ready_text")
OBJECT_BYTES = 0x500
MAX_RECORDS = 120
RECORD_BYTES = RECORD_PREFIX.size + len(OBJECT_NAMES) * OBJECT_BYTES
FILETIME_EPOCH = datetime(1601, 1, 1, tzinfo=timezone.utc)
CLOCK = re.compile(r"^\d{1,2}:\d{2}(?::\d{2}(?:\.\d{1,6})?)?$")


class TraceError(ValueError):
    """Invalid or incomplete diagnostic trace."""


@dataclass(frozen=True)
class Sample:
    sequence: int
    utc: datetime
    tick_ms: int
    panel: int
    addresses: tuple[int, ...]
    objects: tuple[bytes, ...]


@dataclass(frozen=True)
class Trace:
    pid: int
    samples: tuple[Sample, ...]


def read_trace(path: Path) -> Trace:
    size = path.stat().st_size
    maximum = HEADER.size + MAX_RECORDS * RECORD_BYTES
    if size < HEADER.size or size > maximum:
        raise TraceError(f"Rozmiar pliku {size} B jest poza zakresem {HEADER.size}–{maximum} B")
    data = path.read_bytes()
    if len(data) != size:
        raise TraceError("Plik zmienił rozmiar podczas odczytu; spróbuj ponownie")
    magic, version, header_bytes, record_bytes, count, object_bytes, limit, pid, reserved = (
        HEADER.unpack_from(data)
    )
    expected = (MAGIC, 1, HEADER.size, RECORD_BYTES, len(OBJECT_NAMES), OBJECT_BYTES, MAX_RECORDS)
    actual = (magic, version, header_bytes, record_bytes, count, object_bytes, limit)
    if actual != expected or not pid or reserved:
        raise TraceError(f"Nieznany lub uszkodzony nagłówek: {actual!r}, pid={pid}, reserved={reserved}")
    payload = size - HEADER.size
    if payload % RECORD_BYTES:
        raise TraceError(f"Niepełny rekord na końcu pliku ({payload % RECORD_BYTES} B); spróbuj ponownie")
    records = payload // RECORD_BYTES
    if records > MAX_RECORDS:
        raise TraceError(f"Za dużo rekordów: {records}")
    samples = []
    previous_tick = -1
    for index in range(records):
        start = HEADER.size + index * RECORD_BYTES
        fields = RECORD_PREFIX.unpack_from(data, start)
        filetime, tick_ms, panel = fields[:3]
        addresses = tuple(fields[3:8])
        sequence, record_reserved = fields[8:10]
        if sequence != index or record_reserved or not panel or any(not item for item in addresses):
            raise TraceError(f"Nieprawidłowy rekord {index}: sekwencja/adresy/pola zastrzeżone")
        if tick_ms < previous_tick:
            raise TraceError(f"Czas monotoniczny cofnął się w rekordzie {index}")
        previous_tick = tick_ms
        try:
            utc = FILETIME_EPOCH + timedelta(microseconds=filetime // 10)
        except OverflowError as exc:
            raise TraceError(f"Nieprawidłowy FILETIME w rekordzie {index}") from exc
        if not 2020 <= utc.year <= 2100:
            raise TraceError(f"Nieprawdopodobny czas UTC w rekordzie {index}: {utc.isoformat()}")
        objects_start = start + RECORD_PREFIX.size
        objects = tuple(
            data[objects_start + part * OBJECT_BYTES:objects_start + (part + 1) * OBJECT_BYTES]
            for part in range(len(OBJECT_NAMES))
        )
        samples.append(Sample(sequence, utc, tick_ms, panel, addresses, objects))
    return Trace(pid, tuple(samples))


def parse_time(value: str, local_tz: timezone | ZoneInfo, midpoint: datetime) -> datetime:
    if CLOCK.fullmatch(value):
        try:
            local_clock = datetime.fromisoformat(f"2000-01-01T{value}").time()
        except ValueError as exc:
            raise TraceError(f"Niepoprawna godzina {value!r}") from exc
        day = midpoint.astimezone(local_tz).date()
        options = [datetime.combine(day + timedelta(days=shift), local_clock, local_tz)
                   for shift in (-1, 0, 1)]
        return min(options, key=lambda candidate: abs((candidate - midpoint).total_seconds()))
    try:
        parsed = datetime.fromisoformat(value.replace("Z", "+00:00"))
    except ValueError as exc:
        raise TraceError(f"Niepoprawny czas {value!r}; użyj HH:MM[:SS] albo ISO 8601") from exc
    return parsed if parsed.tzinfo is not None else parsed.replace(tzinfo=local_tz)


def parse_window(spec: str, local_tz: timezone | ZoneInfo, midpoint: datetime,
                 radius: float) -> tuple[datetime, datetime]:
    if ".." in spec:
        left, right = spec.split("..", 1)
        if not left or not right:
            raise TraceError(f"Niepełny przedział {spec!r}")
        start = parse_time(left, local_tz, midpoint)
        end = parse_time(right, local_tz, midpoint)
        if end < start and CLOCK.fullmatch(left) and CLOCK.fullmatch(right):
            end += timedelta(days=1)
        if end < start:
            raise TraceError(f"Koniec przedziału {spec!r} poprzedza początek")
        return start.astimezone(timezone.utc), end.astimezone(timezone.utc)
    center = parse_time(spec, local_tz, midpoint)
    delta = timedelta(seconds=radius)
    return (center - delta).astimezone(timezone.utc), (center + delta).astimezone(timezone.utc)


def candidate_changes(before: tuple[Sample, ...], after: tuple[Sample, ...]):
    """Return stable and disjoint 32-bit fields; no visibility interpretation."""
    stable = []
    disjoint = []
    for object_index, name in enumerate(OBJECT_NAMES):
        for offset in range(0, OBJECT_BYTES, 4):
            old = {struct.unpack_from("<I", sample.objects[object_index], offset)[0]
                   for sample in before}
            new = {struct.unpack_from("<I", sample.objects[object_index], offset)[0]
                   for sample in after}
            if len(old) == len(new) == 1 and old != new:
                stable.append((name, offset, old, new))
            elif old.isdisjoint(new):
                disjoint.append((name, offset, old, new))
    return stable, disjoint


def format_values(values: set[int]) -> str:
    if len(values) <= 5:
        return ",".join(f"0x{value:08X}" for value in sorted(values))
    return ",".join(f"0x{value:08X}" for value in sorted(values)[:5]) + f",… ({len(values)} wartości)"


def show_candidates(title: str, items: list[tuple[str, int, set[int], set[int]]],
                    maximum: int) -> None:
    print(f"{title}: {len(items)}")
    for name, offset, old, new in items[:maximum]:
        print(f"  {name}+0x{offset:03X}: {format_values(old)} -> {format_values(new)}")
    if len(items) > maximum:
        print(f"  … pominięto {len(items) - maximum}; zwiększ --max-candidates")


def local_timezone(name: str, utc_offset: str | None) -> timezone | ZoneInfo:
    if utc_offset is not None:
        match = re.fullmatch(r"([+-])(\d{2}):(\d{2})", utc_offset)
        if not match or int(match[2]) > 23 or int(match[3]) > 59:
            raise TraceError("--utc-offset wymaga formatu +HH:MM albo -HH:MM")
        minutes = int(match[2]) * 60 + int(match[3])
        return timezone(timedelta(minutes=minutes if match[1] == "+" else -minutes))
    try:
        return ZoneInfo(name)
    except ZoneInfoNotFoundError as exc:
        raise TraceError(f"Brak danych strefy {name!r}; podaj --utc-offset +02:00 albo czasy ISO z offsetem") from exc


def run() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path, help="loading-state-PID.bin")
    parser.add_argument("--before", help="czas środka lub START..END, gdy komunikat był widoczny")
    parser.add_argument("--after", help="czas środka lub START..END, gdy komunikat zniknął")
    parser.add_argument("--window", type=float, default=15.0,
                        help="półszerokość przedziału wokół czasu, w sekundach (domyślnie 15)")
    parser.add_argument("--timezone", default="Europe/Warsaw", help="strefa godzin lokalnych")
    parser.add_argument("--utc-offset", help="stały offset, gdy brak danych strefy, np. +02:00")
    parser.add_argument("--max-candidates", type=int, default=80,
                        help="maksymalna liczba wypisanych pól w każdej kategorii")
    args = parser.parse_args()
    try:
        if (args.before is None) != (args.after is None):
            raise TraceError("Podaj jednocześnie --before i --after")
        if not 0 <= args.window <= 86400 or args.max_candidates < 1:
            raise TraceError("--window musi być nieujemne, a --max-candidates dodatnie")
        local_tz = local_timezone(args.timezone, args.utc_offset)
        trace = read_trace(args.trace)
        print(f"PID {trace.pid}; próbek: {len(trace.samples)}/{MAX_RECORDS}; plik: {args.trace}")
        if not trace.samples:
            print("Brak próbek. Nagłówek jest poprawny, ale porównanie nie jest możliwe.")
            return 0
        for sample in trace.samples:
            local = sample.utc.astimezone(local_tz).isoformat(timespec="milliseconds")
            print(f"  #{sample.sequence:03d} {local} (UTC {sample.utc.isoformat(timespec='milliseconds')}) "
                  f"tick={sample.tick_ms} panel=0x{sample.panel:X}")
        if args.before is None:
            print("Podaj --before i --after, aby porównać próbki w oknach potwierdzonych OCR.")
            return 0
        midpoint = trace.samples[0].utc + (trace.samples[-1].utc - trace.samples[0].utc) / 2
        before_start, before_end = parse_window(args.before, local_tz, midpoint, args.window)
        after_start, after_end = parse_window(args.after, local_tz, midpoint, args.window)
        before = tuple(sample for sample in trace.samples if before_start <= sample.utc <= before_end)
        after = tuple(sample for sample in trace.samples if after_start <= sample.utc <= after_end)
        print(f"Przed: {len(before)} próbek w {before_start.isoformat()}..{before_end.isoformat()}")
        print(f"Po:    {len(after)} próbek w {after_start.isoformat()}..{after_end.isoformat()}")
        if not before or not after:
            raise TraceError("Jedno z okien nie zawiera próbek; dostosuj czas lub --window")
        if before[-1].sequence >= after[0].sequence:
            raise TraceError("Okna zachodzą na siebie lub są w odwrotnej kolejności")
        identity = {(sample.panel, sample.addresses) for sample in before + after}
        if len(identity) != 1:
            raise TraceError("Adresy porównywanych obiektów zmieniły się; nie porównuję obcych obiektów")
        stable, disjoint = candidate_changes(before, after)
        show_candidates("Stabilne, odmienne pola 32-bitowe", stable, args.max_candidates)
        show_candidates("Różne zbiory wartości (niestabilne w oknie)", disjoint, args.max_candidates)
        print("To są kandydaci do badania; różnica wartości nie dowodzi bieżącej widoczności GUI.")
        return 0
    except (OSError, TraceError) as exc:
        print(f"Błąd: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(run())
