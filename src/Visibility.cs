using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Threading;

namespace EU5Access {
    public sealed class VisibilityNode {
        public ulong Address { get; set; }
        public ulong Vtable { get; set; }
        public string Type { get; set; }
        public string Name { get; set; }
        public string Text { get; set; }
        public ulong Parent { get; set; }
        public string Role { get; set; }
        public Dictionary<string, int> StableBytes { get; set; }
    }
    public sealed class VisibilitySnapshot {
        public DialogTreeSnapshot DialogTree { get; set; }
        public bool UsableBaseline { get; set; }
        public string Id { get; set; }
        public string BaselineId { get; set; }
        public int Pid { get; set; }
        public long StartTicks { get; set; }
        public ulong Module { get; set; }
        public string Hash { get; set; }
        public string Stage { get; set; }
        public int ParentOffset { get; set; }
        public List<VisibilityNode> Nodes { get; set; }
    }
    public static class Visibility {
        public static bool SameSession(VisibilitySnapshot a, int pid, long ticks, ulong module, string hash) {
            return a != null && a.Pid == pid && a.StartTicks == ticks && a.Module == module && a.Hash == hash;
        }
        public static Dictionary<string, int> Stable(byte[] a, byte[] b) {
            var result = new Dictionary<string, int>();
            // Scalar bytes before the observed name field; omit vtable and pointer-like words.
            int size = Math.Min(0x198, Math.Min(a.Length, b.Length));
            for (int word = 8; word + 8 <= size; word += 8) {
                ulong x = BitConverter.ToUInt64(a, word), y = BitConverter.ToUInt64(b, word);
                if ((x >= 65536 && x <= 0x7fffffffffff) || (y >= 65536 && y <= 0x7fffffffffff)) continue;
                for (int i = word; i < word + 8; i++) if (a[i] == b[i]) result[i.ToString()] = a[i];
            }
            return result;
        }
        static IEnumerable<ulong> Ancestors(ulong at, Dictionary<ulong, byte[]> chunks, int parent) {
            var seen = new HashSet<ulong>(); byte[] b;
            while (seen.Count < 64 && seen.Add(at) && chunks.TryGetValue(at, out b)) {
                yield return at; at = BitConverter.ToUInt64(b, parent);
            }
        }
        static VisibilityNode Capture(ulong address, string type, string role, int parent, byte[] a, byte[] b,
            Func<ulong, int, byte[]> read, CancellationToken token) {
            if (a == null || b == null || a.Length < 0x400 || b.Length < 0x400 || BitConverter.ToUInt64(a, 0) != BitConverter.ToUInt64(b, 0)) return null;
            string nameA = ObservedStrings.Read(a, 0x198, read, token), nameB = ObservedStrings.Read(b, 0x198, read, token);
            string textA = type.Contains("Textbox") ? ObservedStrings.Read(a, 0x3c8, read, token) : null;
            string textB = type.Contains("Textbox") ? ObservedStrings.Read(b, 0x3c8, read, token) : null;
            if (nameA != nameB || textA != textB || BitConverter.ToUInt64(a, parent) != BitConverter.ToUInt64(b, parent)) return null;
            return new VisibilityNode { Address = address, Vtable = BitConverter.ToUInt64(b, 0), Type = type,
                Name = nameB, Text = textB, Parent = BitConverter.ToUInt64(b, parent), Role = role, StableBytes = Stable(a, b) };
        }
        static List<VisibilityNode> ReadNodes(Dictionary<ulong, string> selected, Dictionary<ulong, string> classes, int parent,
            Func<ulong, int, byte[]> read, CancellationToken token, Report report) {
            var first = new Dictionary<ulong, byte[]>();
            foreach (ulong at in selected.Keys) { token.ThrowIfCancellationRequested(); first[at] = read(at, 0x400); }
            if (token.WaitHandle.WaitOne(250)) token.ThrowIfCancellationRequested();
            var result = new List<VisibilityNode>();
            foreach (ulong at in selected.Keys) {
                token.ThrowIfCancellationRequested();
                var node = Capture(at, classes[at], selected[at], parent, first[at], read(at, 0x400), read, token);
                if (node != null) result.Add(node);
                else { report.Complete = false; report.Notes.Add("Pominięto niestabilny lub nieczytelny obiekt 0x" + at.ToString("X")); }
            }
            return result;
        }
        public static void Before(Process process, ulong module, string hash, Dictionary<ulong, byte[]> chunks,
            Dictionary<ulong, string> classes, Func<ulong, int, byte[]> read, Report report, CancellationToken token) {
            if (hash != ObservedStrings.BuildHash) throw new InvalidOperationException("Pomiar widoczności nie jest przygotowany dla tego pliku EU5.");
            int parent = Fields.FindParent(chunks, read, report, token);
            if (parent < 0) throw new InvalidOperationException("Nie ustalono rodzica kontrolek. Nie zapisano punktu odniesienia.");
            var target = new HashSet<ulong>(); var control = new HashSet<ulong>();
            foreach (var pair in chunks) {
                token.ThrowIfCancellationRequested();
                string name = ObservedStrings.Read(pair.Value, 0x198, read, token);
                string text = classes[pair.Key].Contains("Textbox") ? ObservedStrings.Read(pair.Value, 0x3c8, read, token) : null;
                if (text == "Tester sprzętu" || text == "Hardware checker") target.UnionWith(Ancestors(pair.Key, chunks, parent));
                if (name == "settings_button" || name == "exit_button" || name == "mainmenu_panel") control.UnionWith(Ancestors(pair.Key, chunks, parent));
            }
            target.ExceptWith(control); // Shared ancestors cannot be a control for their own dialog.
            if (target.Count == 0 || control.Count == 0) throw new InvalidOperationException("Nie znaleziono osobno testera sprzętu i menu kontrolnego. Pozostaw tester otwarty; nie zapisano punktu odniesienia.");
            var selected = target.ToDictionary(a => a, a => "dialog");
            foreach (ulong at in control) selected[at] = "control";
            var nodes = ReadNodes(selected, classes, parent, read, token, report);
            int oldCount = nodes.Count;
            nodes = nodes.Where(n => n.Vtable == BitConverter.ToUInt64(chunks[n.Address], 0)).ToList();
            if (nodes.Count != oldCount) { report.Complete = false; report.Notes.Add("Odrzucono obiekty, których tablica klasy zmieniła się od skanu."); }
            if (!nodes.Any(n => n.Role == "dialog" && (n.Text == "Tester sprzętu" || n.Text == "Hardware checker")) || !nodes.Any(n => n.Role == "control"))
                throw new InvalidOperationException("Nie udało się ponownie odczytać tytułu testera i grupy kontrolnej. Powtórz F6 bez zamykania dialogu.");
            report.Visibility = new VisibilitySnapshot { Id = Guid.NewGuid().ToString("N"), Stage = "before", Pid = process.Id,
                StartTicks = process.StartTime.ToUniversalTime().Ticks, Module = module, Hash = hash, ParentOffset = parent, Nodes = nodes };
            report.Mode = "visibility-before";
            report.Summary = "Zapisano stan A — przed zmianą. Teraz zamknij tester tylko znanym, pewnym sposobem; następnie wróć do prototypu i naciśnij F7. Nie restartuj gry ani prototypu. Jeśli nie możesz bezpiecznie zamknąć dialogu, przerwij test.";
            report.Notes.Add("Grupa dialogu: " + nodes.Count(n => n.Role == "dialog") + "; grupa kontrolna: " + nodes.Count(n => n.Role == "control") + ". Dwa odczyty w odstępie co najmniej 250 ms. Sam znaleziony tytuł nie dowodzi widoczności.");
            report.Notes.Add("Badane tylko stabilne bajty +0x8..+0x197 z pominięciem słów podobnych do wskaźników. Filtr może pominąć również pola liczbowe; brak zmiany nie wyklucza widoczności.");
        }
        public static Report After(string root, VisibilitySnapshot baseline, CancellationToken token) {
            if (baseline == null) throw new InvalidOperationException("Najpierw wykonaj F6 przy otwartym testerze sprzętu.");
            return Probe.Memory(root, token, false, baseline);
        }
        public static void Compare(VisibilitySnapshot a, VisibilitySnapshot b, Report report) {
            if (!SameSession(a, b.Pid, b.StartTicks, b.Module, b.Hash) || a.ParentOffset != b.ParentOffset || b.BaselineId != a.Id)
                throw new InvalidOperationException("Niezgodna tożsamość migawek; porównanie odrzucone.");
            var after = b.Nodes.ToDictionary(n => n.Address); var paired = new List<KeyValuePair<VisibilityNode, VisibilityNode>>(); int lost = 0;
            foreach (var old in a.Nodes) {
                VisibilityNode now;
                if (!after.TryGetValue(old.Address, out now) || old.Vtable != now.Vtable || old.Name != now.Name || old.Text != now.Text || old.Parent != now.Parent) { lost++; continue; }
                paired.Add(new KeyValuePair<VisibilityNode, VisibilityNode>(old, now));
            }
            int candidates = 0;
            foreach (var pair in paired.Where(p => p.Key.Role == "dialog")) {
                foreach (var field in pair.Key.StableBytes) {
                    int now;
                    if (!pair.Value.StableBytes.TryGetValue(field.Key, out now) || now == field.Value) continue;
                    var controls = paired.Where(p => p.Key.Role == "control" && p.Key.StableBytes.ContainsKey(field.Key) && p.Value.StableBytes.ContainsKey(field.Key)).ToArray();
                    bool witnessed = controls.Length >= 2 && controls.All(p => p.Key.StableBytes[field.Key] == p.Value.StableBytes[field.Key]);
                    candidates++;
                    report.Add("Widoczność — porównanie", "Zmiana +0x" + Int32.Parse(field.Key).ToString("X") + (witnessed ? " — kontrola bez zmian" : " — brak niezależnego potwierdzenia"),
                        "Hipoteza pola, NIE wynik widoczny/ukryty. Wymaga powtórzenia i próby odwrotnej."
                        + Environment.NewLine + "Obiekt: 0x" + pair.Key.Address.ToString("X") + "; " + pair.Key.Type + "; nazwa: " + pair.Key.Name + "; tekst: " + pair.Key.Text
                        + Environment.NewLine + "Bajt: " + field.Value + " → " + now + "; XOR: 0x" + (field.Value ^ now).ToString("X")
                        + "; porównywalne kontrole: " + controls.Length + "; bez zmian: " + witnessed,
                        "visibility_field_hypothesis");
                }
            }
            if (lost > 0) { report.Complete = false; report.Notes.Add(lost + " obiektów zniknęło, zmieniło tożsamość lub było nieczytelnych. Nie oznaczono ich jako ukryte."); }
            report.Summary = "Porównano stan A i B: " + paired.Count + " porównywalnych obiektów, " + candidates + " zmian stabilnych bajtów. Widoczność nadal wymaga weryfikacji. Raport zapisany; przekaż jego nazwę.";
            report.Notes.Add("Stan A: " + a.Id + ". Nie ustalono modalności, zasłonięcia, geometrii ani aktywności przycisków. Brak zmian nie dowodzi braku mechanizmu widoczności.");
        }
    }
}

