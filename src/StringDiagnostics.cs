using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Linq;
using System.Text;
using System.Threading;

namespace EU5Access {
    // Exploration only: a corpus match is NOT an accepted field or a visible control.
    public static class StringDiagnostics {
        static readonly Encoding Utf8 = new UTF8Encoding(false, true);
        static readonly Encoding Utf16 = new UnicodeEncoding(false, false, true);
        public static string Terminated(byte[] bytes, int offset, bool wide) {
            if (bytes == null || offset < 0 || offset >= bytes.Length) return null;
            int step = wide ? 2 : 1, end = offset;
            if (bytes[offset] < 32 && (!wide || offset + 1 >= bytes.Length || bytes[offset + 1] == 0)) return null;
            while (end + step <= bytes.Length && end - offset <= 512) {
                if (bytes[end] == 0 && (!wide || bytes[end + 1] == 0)) break;
                end += step;
            }
            if (end + step > bytes.Length || end - offset > 512 || end - offset < 3 * step) return null;
            try {
                string value = (wide ? Utf16 : Utf8).GetString(bytes, offset, end - offset);
                if (value.Any(c => char.IsControl(c) && c != '\r' && c != '\n' && c != '\t')) return null;
                return value;
            } catch (DecoderFallbackException) { return null; }
        }
        public static void Run(Dictionary<ulong, byte[]> chunks, Dictionary<ulong, string> classes,
            Corpus corpus, Func<ulong, int, byte[]> read, Report report, CancellationToken token) {
            var watch = Stopwatch.StartNew(); var cache = new Dictionary<ulong, byte[]>();
            var seen = new HashSet<string>(); int objects = 0, matches = 0, reads = 0;
            bool limited = false;
            // Evenly spread samples within each class rather than the first contiguous heap pool.
            var sample = new List<KeyValuePair<ulong, byte[]>>();
            foreach (var group in chunks.GroupBy(p => classes[p.Key]).OrderByDescending(g => g.Key.Contains("Textbox") || g.Key.Contains("Window") || g.Key.Contains("Button"))) {
                var items = group.OrderBy(p => p.Key).ToArray(); int n = Math.Min(32, items.Length);
                for (int i = 0; i < n; i++) sample.Add(items[i * items.Length / n]);
            }
            Action<ulong, string, int, string, string> record = (address, type, offset, layout, value) => {
                if (String.IsNullOrWhiteSpace(value)) return;
                string clean = Corpus.Clean(value);
                bool name = corpus.Names.ContainsKey(value), text = corpus.Texts.Contains(clean);
                if (!name && !text) return;
                string key = type + "|" + offset + "|" + layout + "|" + value;
                if (!seen.Add(key) || matches >= 300) return;
                matches++;
                report.Add("Diagnostyka ciągów", "Dopasowanie: " + clean,
                    "Eksperymentalne dopasowanie do korpusu, NIE odczyt aktywnej opcji. Nie ustalono pola ani widoczności. Może pochodzić z sąsiedniej alokacji lub definicji."
                    + Environment.NewLine + "Wartość z pamięci: " + value + Environment.NewLine + "Klasa: " + type
                    + Environment.NewLine + "Obiekt: 0x" + address.ToString("X") + "; offset +0x" + offset.ToString("X") + "; wariant: " + layout
                    + Environment.NewLine + "Zgodność: " + (name ? "nazwa GUI; " : "") + (text ? "tekst lokalizacji" : ""), "diagnostic_corpus_match_only");
            };
            foreach (var item in sample) {
                token.ThrowIfCancellationRequested();
                if (objects >= 768 || watch.Elapsed.TotalSeconds >= 20 || reads >= 20000 || matches >= 300) { limited = true; break; }
                objects++; string type = classes[item.Key]; byte[] b = item.Value;
                for (int offset = 8; offset < b.Length; offset += 4) {
                    token.ThrowIfCancellationRequested();
                    if (watch.Elapsed.TotalSeconds >= 20 || reads >= 20000 || matches >= 300) { limited = true; break; }
                    record(item.Key, type, offset, "inline UTF-8", Terminated(b, offset, false));
                    record(item.Key, type, offset, "inline UTF-16LE", Terminated(b, offset, true));
                    if (offset % 8 != 0 || offset > b.Length - 8) continue;
                    ulong pointer = BitConverter.ToUInt64(b, offset);
                    if (pointer < 65536 || pointer > 0x7fffffffffff) continue;
                    byte[] target;
                    if (!cache.TryGetValue(pointer, out target)) {
                        reads++; target = read(pointer, 512);
                        if (target == null && reads < 20000) { reads++; target = read(pointer, 64); }
                        cache[pointer] = target;
                    }
                    if (target == null) continue;
                    // One pointer hop only; inspect possible wrapper headers, not an arbitrary graph.
                    for (int inner = 0; inner < Math.Min(64, target.Length); inner += 4) {
                        record(item.Key, type, offset, "wskaźnik +0x" + inner.ToString("X") + " UTF-8", Terminated(target, inner, false));
                        record(item.Key, type, offset, "wskaźnik +0x" + inner.ToString("X") + " UTF-16LE", Terminated(target, inner, true));
                    }
                }
            }
            report.Notes.Add(String.Format("Diagnostyka ciągów v0.2: {0}/{1} próbkowanych obiektów, {2} odczytów wskaźników, {3} dopasowań do korpusu, {4:F1} s. Bez uznawania dopasowań za pola GUI.", objects, sample.Count, reads, matches, watch.Elapsed.TotalSeconds));
            report.Notes.Add("Zakres diagnostyki: do 32 obiektów na klasę, 768 łącznie; offsety co 4 bajty; UTF-8/UTF-16LE; jeden poziom wskaźnika; nie zapisuje surowych bloków pamięci.");
            if (limited) report.Notes.Add("Diagnostyka ciągów ograniczona limitem 20 s / 20000 odczytów / 300 dopasowań / 768 obiektów. Brak dopasowania niczego nie wyklucza.");
        }
    }
}
