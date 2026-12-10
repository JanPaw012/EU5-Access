using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;

namespace EU5Access {
    public sealed class Corpus {
        public readonly Dictionary<string, string> Names = new Dictionary<string, string>();
        public readonly HashSet<string> Texts = new HashSet<string>();
        public readonly List<Entry> Startup = new List<Entry>();
        public int GuiFiles, LocalizationFiles;
        static readonly Regex NamePattern = new Regex(@"\bname\s*=\s*""([^""\r\n]+)""", RegexOptions.Compiled);
        static readonly Regex LocPattern = new Regex(@"^\s*([A-Za-z0-9_.-]+):\s*(?:\d+\s*)?""((?:\\.|[^""\\])*)""", RegexOptions.Compiled);
        public static string Clean(string text) {
            text = Regex.Replace(text, "[\u0015\u0016][^ !]*[ !]?", "");
            text = Regex.Replace(text, @"#!|#[A-Za-z_][A-Za-z_0-9]*\s", "");
            return Regex.Replace(text.Replace("\\n", " "), @"\s+", " ").Trim();
        }
        public static Corpus Load(string root, CancellationToken token) {
            var corpus = new Corpus();
            // A source corpus for corroboration, NOT a GUI parser or visibility evaluator.
            foreach (string layer in new[] { "clausewitz", "jomini", "game" }) {
                foreach (string phase in new[] { "loading_screen", "main_menu" }) {
                    string gui = Path.Combine(root, layer, phase, "gui");
                    if (Directory.Exists(gui)) foreach (string path in Directory.EnumerateFiles(gui, "*.gui", SearchOption.AllDirectories)) {
                        token.ThrowIfCancellationRequested();
                        if (new FileInfo(path).Length > 4000000) continue;
                        string source = File.ReadAllText(path, Encoding.UTF8); corpus.GuiFiles++;
                        source = Regex.Replace(source, "\"(?:\\\\.|[^\"\\\\])*\"|#[^\\r\\n]*", m => m.Value.StartsWith("#") ? "" : m.Value);
                        foreach (Match m in NamePattern.Matches(source)) corpus.Names[m.Groups[1].Value] = path.Substring(root.Length).TrimStart('\\', '/');
                    }
                    foreach (string language in new[] { "english", "polish" }) {
                        string loc = Path.Combine(root, layer, phase, "localization");
                        if (!Directory.Exists(loc)) continue;
                        // Loading texts and menu/UI localisation; campaign events are deliberately omitted.
                        IEnumerable<string> files = Directory.EnumerateFiles(loc, "*_l_" + language + ".yml", SearchOption.AllDirectories)
                            .Where(p => phase == "loading_screen" || !p.Substring(loc.Length).Contains("\\events\\"));
                        foreach (string path in files) {
                            token.ThrowIfCancellationRequested();
                            if (new FileInfo(path).Length > 8000000) continue;
                            corpus.LocalizationFiles++;
                            foreach (string line in File.ReadLines(path, Encoding.UTF8)) {
                                Match m = LocPattern.Match(line); if (!m.Success) continue;
                                string key = m.Groups[1].Value, value = m.Groups[2].Value.Replace("\\\"", "\"");
                                string clean = Clean(value);
                                if (clean.Length >= 3 && clean.Length <= 4096) corpus.Texts.Add(clean);
                                if (key.StartsWith("HARDWARE_CHECKER_")) corpus.Startup.Add(new Entry {
                                    Area = "Pliki (nie ekran)", Label = key + " [" + language + "]",
                                    Details = value.Replace("\\n", Environment.NewLine) + Environment.NewLine + "Źródło: " + path.Substring(root.Length) + Environment.NewLine + "To możliwy tekst z pliku, nie wynik testera ani odczyt otwartego okna.", Evidence = "static_file"
                                });
                            }
                        }
                    }
                }
            }
            return corpus;
        }
    }
    public static class Fields {
        static readonly UTF8Encoding StrictUtf8 = new UTF8Encoding(false, true);
        public static string ReadString(byte[] bytes, int offset, Func<ulong, int, byte[]> read) {
            if (offset < 0 || offset > bytes.Length - 32) return null;
            ulong length = BitConverter.ToUInt64(bytes, offset + 16), capacity = BitConverter.ToUInt64(bytes, offset + 24);
            if (length == 0 || length > 4096 || capacity < 15 || capacity > 1048576 || length > capacity) return null;
            byte[] text; int start;
            if (capacity == 15) { text = bytes; start = offset; }
            else {
                ulong ptr = BitConverter.ToUInt64(bytes, offset);
                if (ptr < 65536 || ptr > 0x7fffffffffff) return null;
                text = read(ptr, (int)length + 1); start = 0;
                if (text == null || text.Length != (int)length + 1) return null;
            }
            if (text[start + (int)length] != 0) return null;
            try {
                string value = StrictUtf8.GetString(text, start, (int)length);
                if (value.Any(c => (char.IsControl(c) && c != '\n' && c != '\r' && c != '\t' && c != '\u0015' && c != '\u0016') || c == '\ufffd')) return null;
                return value;
            } catch (DecoderFallbackException) { return null; }
        }
        sealed class Candidate { public int Offset, Hits, Total; }
        public static int FindStringField(IEnumerable<byte[]> chunks, Func<string, bool> corroborates, Func<ulong, int, byte[]> read,
            int excluded, Report report, string field, CancellationToken token) {
            var sample = chunks.Take(12000).ToArray();
            var candidates = new List<Candidate>();
            var rejected = new List<Candidate>();
            if (sample.Length == 0) { report.Notes.Add(field + ": brak obiektów do analizy."); return -1; }
            int max = sample.Min(b => b.Length) - 32;
            for (int offset = 8; offset <= max; offset += 8) {
                token.ThrowIfCancellationRequested(); if (offset == excluded) continue;
                var values = new HashSet<string>();
                foreach (var chunk in sample) { var s = ReadString(chunk, offset, read); if (!String.IsNullOrWhiteSpace(s)) values.Add(s); }
                int hits = values.Count(corroborates);
                if (values.Count > 0) rejected.Add(new Candidate { Offset = offset, Hits = hits, Total = values.Count });
                if (hits >= 3 && hits >= values.Count * 0.5) candidates.Add(new Candidate { Offset = offset, Hits = hits, Total = values.Count });
            }
            candidates = candidates.OrderByDescending(c => c.Hits).ToList();
            report.Notes.Add(field + ": zbadano " + sample.Length + " obiektów, układ MSVC UTF-8, offsety co 8 bajtów do +0x" + max.ToString("X") + ".");
            report.Notes.Add(field + ": najlepsze wyniki przed progiem: " + (rejected.Count == 0 ? "brak poprawnych struktur ciągów" : String.Join("; ", rejected.OrderByDescending(c => c.Hits).ThenByDescending(c => c.Total).Take(8).Select(c => String.Format("+0x{0:X}: {1}/{2} zgodnych", c.Offset, c.Hits, c.Total)))));
            report.Notes.Add(field + ": " + (candidates.Count == 0 ? "brak wiarygodnego kandydata" : String.Join("; ", candidates.Take(5).Select(c => String.Format("+0x{0:X}: {1}/{2} różnych tekstów zgodnych z plikami", c.Offset, c.Hits, c.Total)))));
            if (candidates.Count == 0 || (candidates.Count > 1 && candidates[1].Hits >= candidates[0].Hits * 0.8)) {
                report.Notes.Add(field + ": nie przyjęto pola; za mało dowodów lub niejednoznaczny wynik."); return -1;
            }
            report.Notes.Add(field + ": pole heurystyczne, bez potwierdzenia widoczności i granic obiektów silnika.");
            return candidates[0].Offset;
        }
        public static int FindParent(Dictionary<ulong, byte[]> chunks, Func<ulong, int, byte[]> read, Report report, CancellationToken token) {
            // Corroborate parent pointers with independent, reciprocal child pointer arrays.
            var successes = new List<int>();
            for (int offset = 8; offset < 0x280; offset += 8) {
                token.ThrowIfCancellationRequested();
                var families = new Dictionary<ulong, HashSet<ulong>>();
                foreach (var item in chunks) {
                    ulong parent = BitConverter.ToUInt64(item.Value, offset);
                    if (parent == item.Key || !chunks.ContainsKey(parent)) continue;
                    if (!families.ContainsKey(parent)) families[parent] = new HashSet<ulong>();
                    families[parent].Add(item.Key);
                }
                if (families.Count < 5 || families.Sum(f => f.Value.Count) < chunks.Count * 0.4) continue;
                var sample = families.Where(f => f.Value.Count >= 2 && f.Value.Count <= 128).OrderByDescending(f => f.Value.Count).Take(8).ToArray();
                if (sample.Length < 3) continue;
                for (int childOffset = 8; childOffset < 0x280; childOffset += 8) {
                    int matches = 0;
                    foreach (var f in sample) {
                        ulong ptr = BitConverter.ToUInt64(chunks[f.Key], childOffset);
                        byte[] list = ptr < 65536 || ptr > 0x7fffffffffff ? null : read(ptr, f.Value.Count * 8);
                        if (list == null) continue;
                        var actual = new HashSet<ulong>();
                        for (int i = 0; i < list.Length; i += 8) actual.Add(BitConverter.ToUInt64(list, i));
                        if (actual.SetEquals(f.Value)) matches++;
                    }
                    if (matches >= 3 && matches >= sample.Length * 0.8) {
                        successes.Add(offset);
                        report.Notes.Add(String.Format("Kandydat relacji rodzic +0x{0:X}, tablica dzieci +0x{1:X}: zgodne {2}/{3} rodzin.", offset, childOffset, matches, sample.Length));
                        break;
                    }
                }
            }
            if (successes.Count != 1) { report.Notes.Add("Nie ustalono jednoznacznie relacji rodzic–dziecko. Wyniki pozostają niepogrupowane."); return -1; }
            return successes[0];
        }
        public static string Context(ulong address, int parentOffset, int nameOffset, Dictionary<ulong, byte[]> chunks, Func<ulong, int, byte[]> read) {
            if (parentOffset < 0 || nameOffset < 0) return "Brak potwierdzonego kontekstu okna";
            var names = new List<string>(); var seen = new HashSet<ulong>(); byte[] bytes;
            while (chunks.TryGetValue(address, out bytes) && names.Count < 12 && seen.Count < 64) {
                if (!seen.Add(address)) { names.Add("[cykl — kontekst niewiarygodny]"); break; }
                string name = ReadString(bytes, nameOffset, read);
                if (!String.IsNullOrWhiteSpace(name)) names.Add(name);
                address = BitConverter.ToUInt64(bytes, parentOffset);
            }
            return names.Count == 0 ? "Brak nazw w łańcuchu rodziców" : String.Join(" ← ", names);
        }
    }
}
