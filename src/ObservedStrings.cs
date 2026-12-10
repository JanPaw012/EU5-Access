using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Threading;

namespace EU5Access {
    // Hypotheses from the user's v0.2 report, NOT a validated engine layout.
    // These offsets must never be used to activate controls or on another executable.
    public static class ObservedStrings {
        public const string BuildHash = "c0db888da5e132cd6ab50c2c531c7cae419488bea0054cf8ac348616332683ef";
        const int NameOffset = 0x198, TextOffset = 0x3c8;
        static readonly Encoding StrictUtf8 = new UTF8Encoding(false, true);
        public static string Decode(byte[] bytes) {
            try {
                string text = StrictUtf8.GetString(bytes);
                if (String.IsNullOrWhiteSpace(text) || !text.Any(char.IsLetterOrDigit)) return null;
                if (text.Any(c => char.IsControl(c) && c != '\r' && c != '\n' && c != '\t' && c != '\u0015' && c != '\u0016')) return null;
                return text;
            } catch (DecoderFallbackException) { return null; }
        }
        public static string PointerText(ulong pointer, Func<ulong, int, byte[]> read, CancellationToken token) {
            if (pointer < 65536 || pointer > 0x7fffffffffff) return null;
            var bytes = new List<byte>();
            while (bytes.Count < 16384) {
                token.ThrowIfCancellationRequested();
                ulong at = pointer + (ulong)bytes.Count;
                int n = Math.Min(256, Math.Min(4096 - (int)(at & 4095), 16384 - bytes.Count));
                byte[] block = read(at, n);
                if (block == null || block.Length != n) return null;
                int zero = Array.IndexOf(block, (byte)0);
                if (zero >= 0) { bytes.AddRange(block.Take(zero)); return Decode(bytes.ToArray()); }
                bytes.AddRange(block);
            }
            return null; // Do not silently truncate a dialog.
        }
        public static string Read(byte[] bytes, int offset, Func<ulong, int, byte[]> read, CancellationToken token) {
            if (offset < 0 || offset > bytes.Length - 16) return null;
            // Observed short names occupy the field itself; longer ones use its first pointer.
            int zero = Array.IndexOf(bytes, (byte)0, offset, 16);
            string inline = zero > offset ? Decode(bytes.Skip(offset).Take(zero - offset).ToArray()) : null;
            ulong pointer = BitConverter.ToUInt64(bytes, offset);
            string indirect = PointerText(pointer, read, token);
            if (inline != null && indirect != null && inline != indirect) return null;
            return indirect ?? inline;
        }
        public static bool Fits(ulong address, int offset, ulong[] addresses) {
            int index = Array.BinarySearch(addresses, address);
            return index >= 0 && (index + 1 == addresses.Length || addresses[index + 1] - address >= (ulong)(offset + 16));
        }
        public static string Context(ulong at, int parent, Dictionary<ulong, byte[]> chunks, Dictionary<ulong, string> names) {
            var seen = new HashSet<ulong>(); var chain = new List<string>(); byte[] bytes;
            while (seen.Count < 64 && chunks.TryGetValue(at, out bytes)) {
                if (!seen.Add(at)) { chain.Add("[cykl: kontekst niewiarygodny]"); break; }
                string name; if (names.TryGetValue(at, out name)) chain.Add(name);
                if (parent < 0) break;
                at = BitConverter.ToUInt64(bytes, parent);
            }
            return (parent < 0 ? "Brak ustalonego rodzica. " : "") + String.Join(" ← ", chain);
        }
        public static int Run(string hash, Dictionary<ulong, byte[]> chunks, Dictionary<ulong, string> classes,
            Corpus corpus, Func<ulong, int, byte[]> read, Report report, CancellationToken token) {
            if (hash != BuildHash) { report.Notes.Add("Pominięto hipotezy z raportu v0.2: inny SHA-256 EXE."); return 0; }
            var names = new Dictionary<ulong, string>(); var addresses = chunks.Keys.OrderBy(a => a).ToArray();
            int skipped = 0, unstable = 0, texts = 0;
            foreach (var pair in chunks) {
                token.ThrowIfCancellationRequested();
                if (!Fits(pair.Key, NameOffset, addresses)) { skipped++; continue; }
                string name = Read(pair.Value, NameOffset, read, token);
                if (name != null && corpus.Names.ContainsKey(name)) names[pair.Key] = name;
            }
            int parent = names.Values.Distinct().Count() >= 5 ? Fields.FindParent(chunks, read, report, token) : -1;
            foreach (var pair in chunks) {
                token.ThrowIfCancellationRequested();
                string type = classes[pair.Key];
                if (type != "CPdxGuiTextbox" && type != "CPdxGuiUberTextbox") continue;
                if (!Fits(pair.Key, TextOffset, addresses)) { skipped++; continue; }
                string value = Read(pair.Value, TextOffset, read, token);
                if (value == null) continue;
                // Re-read field, vtable and contents. This checks stability, not visibility/liveness.
                byte[] fresh = read(pair.Key, TextOffset + 32);
                if (fresh == null || BitConverter.ToUInt64(fresh, 0) != BitConverter.ToUInt64(pair.Value, 0)
                    || !fresh.Skip(TextOffset).Take(16).SequenceEqual(pair.Value.Skip(TextOffset).Take(16))
                    || Read(fresh, TextOffset, read, token) != value) { unstable++; continue; }
                texts++;
                string context = Context(pair.Key, parent, chunks, names);
                string clean = Corpus.Clean(value);
                if (String.IsNullOrWhiteSpace(clean)) clean = "Tekst z oznaczeniami silnika";
                string label = clean.Length > 160 ? clean.Substring(0, 160) + "… (pełna treść w szczegółach)" : clean;
                report.Add("Teksty eksperymentalne", label,
                    "TEKST Z PAMIĘCI — widoczność i powiązanie z aktywnym dialogiem niepotwierdzone." + Environment.NewLine + Environment.NewLine
                    + value + Environment.NewLine + Environment.NewLine + "Kontekst heurystyczny: " + context
                    + Environment.NewLine + "Klasa: " + type + "; obiekt 0x" + pair.Key.ToString("X") + "; kandydat pola +0x3C8. Wartość zgodna w dwóch odczytach."
                    + Environment.NewLine + "Metadane +0x10/+0x14 względem pola (u32, znaczenie nieustalone): "
                    + BitConverter.ToUInt32(fresh, TextOffset + 16) + "/" + BitConverter.ToUInt32(fresh, TextOffset + 20),
                    "observed_offset_text_visibility_unknown");
            }
            foreach (var pair in names) report.Add("Nazwy eksperymentalne", pair.Value,
                "Nazwa z pamięci, zgodna z definicją GUI. Nie potwierdza widoczności, aktywności ani fokusu."
                + Environment.NewLine + "Kontekst heurystyczny: " + Context(pair.Key, parent, chunks, names)
                + Environment.NewLine + "Klasa: " + classes[pair.Key] + "; obiekt 0x" + pair.Key.ToString("X") + "; hipoteza pola +0x198."
                + Environment.NewLine + "Metadane +0x10/+0x14 względem pola (u32, znaczenie nieustalone): "
                + BitConverter.ToUInt32(chunks[pair.Key], NameOffset + 16) + "/" + BitConverter.ToUInt32(chunks[pair.Key], NameOffset + 20),
                "observed_offset_name_visibility_unknown");
            report.Notes.Add(String.Format("Hipotezy z raportu v0.2 dla zgodnego EXE: {0} nazw (+0x198), {1} tekstów (+0x3C8), {2} odrzuconych jako zmienne, {3} pól pominiętych z powodu kolejnego obiektu. To nadal odczyt eksperymentalny.", names.Count, texts, unstable, skipped));
            return texts;
        }
    }
}
