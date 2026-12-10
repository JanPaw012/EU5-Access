using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Linq;
using System.Threading;

namespace EU5Access {
    public sealed class ChildCountFamily {
        public ulong Address { get; set; }
        public string Type { get; set; }
        public int ObservedChildren { get; set; }
        public byte[] Bytes { get; set; }
        public byte[] CheckBytes { get; set; }
    }
    public sealed class ChildCountHypothesis {
        public int Offset { get; set; }
        public string Kind { get; set; }
        public int Families { get; set; }
        public int DifferentSizes { get; set; }
        public int DifferentClasses { get; set; }
    }
    public static class ChildCount {
        const string Area = "Liczba dzieci — diagnostyka";
        // The prefix is known only from reverse parent links. A match is a hypothesis,
        // not a proof that the scan found every child or that this field is a length.
        public static List<ChildCountHypothesis> Find(IList<ChildCountFamily> families) {
            var result = new List<ChildCountHypothesis>();
            if (families.Count < 8 || families.Select(f => f.ObservedChildren).Distinct().Count() < 3
                || families.Select(f => f.Type).Distinct().Count() < 3) return result;
            for (int offset = 0x100; offset <= 0x180; offset += 4) {
                foreach (string kind in offset % 8 == 0 ? new[] { "u32-count", "u64-count", "end-pointer" } : new[] { "u32-count" }) {
                    if (!families.All(f => Matches(f, offset, kind))) continue;
                    result.Add(new ChildCountHypothesis { Offset = offset, Kind = kind, Families = families.Count,
                        DifferentSizes = families.Select(f => f.ObservedChildren).Distinct().Count(),
                        DifferentClasses = families.Select(f => f.Type).Distinct().Count() });
                }
            }
            return result;
        }
        public static bool Matches(ChildCountFamily f, int offset, string kind) {
            if (f.Bytes == null || f.CheckBytes == null || offset + 8 > f.Bytes.Length || offset + 8 > f.CheckBytes.Length
                || f.ObservedChildren < 1 || f.ObservedChildren > 256) return false;
            ulong begin = BitConverter.ToUInt64(f.Bytes, 0xf8);
            if (kind == "u32-count") return BitConverter.ToUInt32(f.Bytes, offset) == BitConverter.ToUInt32(f.CheckBytes, offset)
                && BitConverter.ToUInt32(f.Bytes, offset) == (uint)f.ObservedChildren;
            if (kind == "u64-count") return BitConverter.ToUInt64(f.Bytes, offset) == BitConverter.ToUInt64(f.CheckBytes, offset)
                && BitConverter.ToUInt64(f.Bytes, offset) == (ulong)f.ObservedChildren;
            if (kind == "end-pointer") return begin >= 65536 && begin <= 0x7fffffffffff - (ulong)f.ObservedChildren * 8
                && BitConverter.ToUInt64(f.Bytes, offset) == BitConverter.ToUInt64(f.CheckBytes, offset)
                && BitConverter.ToUInt64(f.Bytes, offset) == begin + (ulong)f.ObservedChildren * 8;
            return false;
        }
        static bool SameHeader(byte[] a, byte[] b) {
            return a != null && b != null && a.Length >= 0x200 && b.Length >= 0x200
                && BitConverter.ToUInt64(a, 0) == BitConverter.ToUInt64(b, 0)
                && BitConverter.ToUInt64(a, 0xf0) == BitConverter.ToUInt64(b, 0xf0)
                && BitConverter.ToUInt64(a, 0xf8) == BitConverter.ToUInt64(b, 0xf8);
        }
        static bool ReciprocalPrefix(byte[] a, byte[] b, ulong[] expected) {
            if (a == null || b == null || a.Length != expected.Length * 8 || !a.SequenceEqual(b)) return false;
            var actual = Enumerable.Range(0, expected.Length).Select(i => BitConverter.ToUInt64(a, 8 * i)).ToArray();
            return actual.Distinct().Count() == expected.Length && new HashSet<ulong>(actual).SetEquals(expected);
        }
        public static int? InterpretCount(byte[] a, byte[] b, ChildCountHypothesis hypothesis) {
            if (!SameHeader(a, b) || hypothesis.Offset + 8 > a.Length) return null;
            ulong raw = hypothesis.Kind == "u32-count" ? BitConverter.ToUInt32(a, hypothesis.Offset) : BitConverter.ToUInt64(a, hypothesis.Offset);
            ulong repeat = hypothesis.Kind == "u32-count" ? BitConverter.ToUInt32(b, hypothesis.Offset) : BitConverter.ToUInt64(b, hypothesis.Offset);
            if (raw != repeat) return null;
            ulong count = raw;
            if (hypothesis.Kind == "end-pointer") {
                ulong begin = BitConverter.ToUInt64(a, 0xf8);
                if (raw < begin || (raw - begin) % 8 != 0) return null;
                count = (raw - begin) / 8;
            }
            return count <= 256 ? (int?)count : null;
        }
        static bool FullArray(ulong parent, ulong begin, int count, Dictionary<ulong, byte[]> chunks,
            Func<ulong, int, byte[]> read) {
            if (count == 0) return true;
            if (begin < 65536 || begin > 0x7fffffffffff - (ulong)count * 8) return false;
            byte[] a = read(begin, count * 8), b = read(begin, count * 8);
            if (a == null || b == null || a.Length != count * 8 || !a.SequenceEqual(b)) return false;
            var seen = new HashSet<ulong>();
            for (int i = 0; i < count; i++) {
                ulong child = BitConverter.ToUInt64(a, i * 8); byte[] scanned;
                if (!seen.Add(child) || !chunks.TryGetValue(child, out scanned)
                    || BitConverter.ToUInt64(scanned, 0xf0) != parent) return false;
                byte[] current = read(child, 0x100);
                if (current == null || current.Length != 0x100 || BitConverter.ToUInt64(current, 0) != BitConverter.ToUInt64(scanned, 0)
                    || BitConverter.ToUInt64(current, 0xf0) != parent) return false;
            }
            return true;
        }
        public static List<ChildCountHypothesis> Run(Dictionary<ulong, byte[]> chunks, Dictionary<ulong, string> classes,
            Func<ulong, int, byte[]> read, Report report, CancellationToken token) {
            var watch = Stopwatch.StartNew(); int calls = 0;
            Func<ulong, int, byte[]> bounded = (at, size) => {
                token.ThrowIfCancellationRequested();
                if (++calls > 5000 || watch.Elapsed.TotalSeconds > 20) throw new InvalidOperationException("Limit diagnostyki liczby dzieci.");
                return read(at, size);
            };
            var groups = chunks.GroupBy(p => BitConverter.ToUInt64(p.Value, 0xf0))
                .Where(g => g.Key != 0 && chunks.ContainsKey(g.Key) && g.Count() >= 1 && g.Count() <= 128)
                .OrderByDescending(g => g.Count()).Take(96).ToArray();
            var families = new List<ChildCountFamily>(); int rejected = 0;
            try {
                foreach (var group in groups) {
                    token.ThrowIfCancellationRequested();
                    byte[] old = chunks[group.Key], a = bounded(group.Key, 0x200), b = bounded(group.Key, 0x200);
                    if (!SameHeader(a, b)
                        || BitConverter.ToUInt64(old, 0) != BitConverter.ToUInt64(a, 0)
                        || BitConverter.ToUInt64(old, 0xf8) != BitConverter.ToUInt64(a, 0xf8)) { rejected++; continue; }
                    ulong[] expected = group.Select(p => p.Key).ToArray();
                    ulong begin = BitConverter.ToUInt64(a, 0xf8);
                    byte[] x = bounded(begin, expected.Length * 8), y = bounded(begin, expected.Length * 8);
                    if (!ReciprocalPrefix(x, y, expected)) { rejected++; continue; }
                    families.Add(new ChildCountFamily { Address = group.Key, Type = classes[group.Key],
                        ObservedChildren = expected.Length, Bytes = a, CheckBytes = b });
                }
            } catch (InvalidOperationException ex) { report.Complete = false; report.Notes.Add(ex.Message + " Wnioski diagnostyczne pominięte."); families.Clear(); }
            var hypotheses = Find(families);
            report.Mode = "child-count"; report.Complete = false;
            report.Notes.Add("Wzajemnie zgodne rodziny: " + families.Count + "/" + groups.Length + "; odrzucone: " + rejected
                + "; różne liczby dzieci: " + families.Select(f => f.ObservedChildren).Distinct().Count()
                + "; różne klasy rodzica: " + families.Select(f => f.Type).Distinct().Count() + ".");
            report.Notes.Add("Hipotezy pola liczby/końca tablicy: " + hypotheses.Count + ". Wymagano co najmniej 8 rodzin, 3 liczebności i 3 klas; pełnej liczby dzieci nadal nie dowodzi sam skan.");
            foreach (var h in hypotheses.Take(20)) report.Add(Area, "Hipoteza +0x" + h.Offset.ToString("X") + " " + h.Kind,
                "Zgodność w " + h.Families + " rodzinach, " + h.DifferentSizes + " liczebnościach i " + h.DifferentClasses + " klasach. Hipoteza pola, bez potwierdzenia wszystkich dzieci."
                + Environment.NewLine + "u32/u64-count: liczba bez znaku. end-pointer: adres końca równy początek + 8 × liczba kandydatów.", "child_count_hypothesis");
            int roots = 0;
            foreach (var pair in chunks) {
                token.ThrowIfCancellationRequested();
                if (classes[pair.Key] != "CPdxGuiWidget" || ObservedStrings.Read(pair.Value, 0x198, bounded, token) != "_tools_dialog_") continue;
                roots++;
                byte[] a = bounded(pair.Key, 0x200), b = bounded(pair.Key, 0x200);
                if (!SameHeader(a, b) || BitConverter.ToUInt64(a, 0) != BitConverter.ToUInt64(pair.Value, 0)) {
                    report.Add(Area, "Kontener 0x" + pair.Key.ToString("X"), "Pola kontenera zmieniły się albo odczyt był niepełny. Nie przyjęto liczby dzieci.", "child_count_unstable"); continue;
                }
                var children = chunks.Where(p => BitConverter.ToUInt64(p.Value, 0xf0) == pair.Key).Select(p => p.Key).ToArray();
                var details = "Adres: 0x" + pair.Key.ToString("X") + "; kandydaci dzieci w skanie: " + children.Length
                    + "; wskaźnik tablicy +0xF8: 0x" + BitConverter.ToUInt64(a, 0xf8).ToString("X") + "."
                    + Environment.NewLine + "To odczyt pól kontenera, nie rozpoznanie aktywnego dialogu.";
                foreach (int offset in new[] { 0x100, 0x104, 0x108, 0x110 }) {
                    uint first = BitConverter.ToUInt32(a, offset), second = BitConverter.ToUInt32(b, offset);
                    details += Environment.NewLine + "Surowe u32 +0x" + offset.ToString("X") + ": " + first
                        + (first == second ? " (stabilne)" : " (zmienne; drugi odczyt " + second + ")");
                }
                foreach (var h in hypotheses.Take(20)) {
                    ulong raw = h.Kind == "u32-count" ? BitConverter.ToUInt32(a, h.Offset) : BitConverter.ToUInt64(a, h.Offset);
                    int? interpreted = InterpretCount(a, b, h);
                    if (!interpreted.HasValue) { details += Environment.NewLine + "+0x" + h.Offset.ToString("X") + " " + h.Kind + ": niestabilne lub poza zakresem 0–256"; continue; }
                    bool full = FullArray(pair.Key, BitConverter.ToUInt64(a, 0xf8), interpreted.Value, chunks, bounded);
                    details += Environment.NewLine + "+0x" + h.Offset.ToString("X") + " " + h.Kind + ": wartość 0x" + raw.ToString("X")
                        + "; kandydat liczby: " + interpreted.Value + "; " + (interpreted.Value == 0
                            ? "zero według hipotezy; brak niezależnego odczytu pustej tablicy"
                            : full ? "pełna tablica zgodna z rodzicami i klasami w tym odczycie"
                                : "pełna tablica niepotwierdzona")
                        + "; kandydaci skanu: " + children.Length;
                }
                report.Add(Area, "Kontener 0x" + pair.Key.ToString("X"), details, "child_count_container_diagnostic");
            }
            report.Summary = "Diagnostyka liczby dzieci: " + families.Count + " sprawdzonych rodzin, " + hypotheses.Count
                + " hipotez pól, " + roots + " kontenery _tools_dialog_. Wynik nie potwierdza widoczności ani pustego okna. Sprawdź obszar Liczba dzieci — diagnostyka.";
            return hypotheses;
        }
    }
}
