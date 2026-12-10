using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Linq;
using System.Threading;

namespace EU5Access {
    public sealed class DialogTreeSnapshot {
        public VisibilityNode Root { get; set; }
        public bool Complete { get; set; }
        public List<VisibilityNode> Nodes { get; set; }
    }
    public static class DialogTree {
        const string Area = "Drzewo dialogów";
        public static VisibilityNode RootFromTester(IEnumerable<VisibilityNode> nodes) {
            var map = nodes.ToDictionary(n => n.Address);
            var candidates = new Dictionary<ulong, VisibilityNode>();
            foreach (var title in map.Values.Where(n => n.Text == "Tester sprzętu" || n.Text == "Hardware checker")) {
                var seen = new HashSet<ulong>(); var node = title;
                while (node != null && seen.Count < 64 && seen.Add(node.Address)) {
                    if (node.Name == "_tools_dialog_") { candidates[node.Address] = node; break; }
                    VisibilityNode parent; node = map.TryGetValue(node.Parent, out parent) ? parent : null;
                }
            }
            return candidates.Count == 1 ? candidates.Values.Single() : null;
        }
        public static void FinishBaseline(Report report) {
            var snapshot = report.Visibility;
            snapshot.UsableBaseline = snapshot.DialogTree != null && snapshot.DialogTree.Nodes.Any(n => n.Text == "Tester sprzętu" || n.Text == "Hardware checker");
            if (!snapshot.UsableBaseline) {
                report.Complete = false;
                report.Summary = "Nie przygotowano stanu A do porównania: brak potwierdzonej ścieżki do tytułu testera w drzewie. Zapisano diagnostykę. Pozostaw tester otwarty i przekaż nazwę raportu; nie wykonuj F7.";
            } else report.Summary = "Zapisano stan A i częściowe drzewo dialogów: " + snapshot.DialogTree.Nodes.Count + " obiektów. Zamknij tester tylko znanym sposobem, następnie wróć i naciśnij F7. Jeśli nie możesz go bezpiecznie zamknąć, przerwij próbę.";
        }
        public static bool SameStructure(byte[] a, byte[] b, bool textbox) {
            if (a == null || b == null || a.Length < 0x400 || b.Length < 0x400) return false;
            int[] offsets = textbox ? new[] { 0, 0xf0, 0xf8, 0x198, 0x1a0, 0x3c8, 0x3d0 } : new[] { 0, 0xf0, 0xf8, 0x198, 0x1a0 };
            return offsets.All(o => BitConverter.ToUInt64(a, o) == BitConverter.ToUInt64(b, o));
        }
        // The vector length is unknown. Validate only the prefix implied by freshly
        // scanned reciprocal parent links; never interpret absence as an empty window.
        public static DialogTreeSnapshot Read(Dictionary<ulong, byte[]> chunks, Dictionary<ulong, string> classes,
            Func<ulong, int, byte[]> read, Report report, CancellationToken token, VisibilityNode rootHint = null) {
            var timer = Stopwatch.StartNew(); int reads = 0;
            Func<ulong, int, byte[]> bounded = (p, n) => {
                token.ThrowIfCancellationRequested();
                if (++reads > 10000 || timer.Elapsed.TotalSeconds > 15) throw new InvalidOperationException("Limit odczytu drzewa dialogów.");
                return read(p, n);
            };
            var result = new DialogTreeSnapshot { Complete = false, Nodes = new List<VisibilityNode>() };
            KeyValuePair<ulong, byte[]>[] roots;
            try { roots = chunks.Where(p => ObservedStrings.Read(p.Value, 0x198, bounded, token) == "_tools_dialog_").ToArray(); }
            catch (InvalidOperationException ex) { report.Complete = false; report.Notes.Add(ex.Message + " Etap: wyszukiwanie korzenia."); return result; }
            report.Notes.Add("Korzenie _tools_dialog_: " + roots.Length + ".");
            foreach (var candidate in roots) report.Notes.Add("Kandydat kontenera: 0x" + candidate.Key.ToString("X") + "; rodzic: 0x" + BitConverter.ToUInt64(candidate.Value, 0xf0).ToString("X"));
            if (rootHint != null) {
                roots = roots.Where(p => p.Key == rootHint.Address && BitConverter.ToUInt64(p.Value, 0) == rootHint.Vtable
                    && BitConverter.ToUInt64(p.Value, 0xf0) == rootHint.Parent).ToArray();
                report.Notes.Add("Wybór przez łańcuch testera w A lub zachowaną tożsamość kontenera A w B: 0x" + rootHint.Address.ToString("X") + "; zgodne: " + roots.Length + ". Wybór nie dowodzi widoczności.");
            }
            if (roots.Length != 1) { report.Complete = false; report.Notes.Add("Nie znaleziono jednoznacznego kontenera _tools_dialog_; drzewo nieustalone."); return result; }
            var children = chunks.GroupBy(p => BitConverter.ToUInt64(p.Value, 0xf0)).ToDictionary(g => g.Key, g => g.Select(p => p.Key).ToArray());
            var queue = new Queue<Tuple<ulong, int>>(); queue.Enqueue(Tuple.Create(roots[0].Key, 0));
            var seen = new HashSet<ulong>();
            var validated = new Dictionary<ulong, byte[]>();
            try {
                while (queue.Count > 0) {
                    var item = queue.Dequeue(); ulong at = item.Item1;
                    if (item.Item2 > 32 || seen.Count >= 512 || !seen.Add(at)) { report.Notes.Add("Cykl lub limit drzewa: pominięto gałąź."); continue; }
                    byte[] original = chunks[at], a = bounded(at, 0x400), b = bounded(at, 0x400);
                    if (!SameStructure(a, b, classes[at].Contains("Textbox"))
                        || BitConverter.ToUInt64(a, 0) != BitConverter.ToUInt64(original, 0)
                        || BitConverter.ToUInt64(a, 0xf0) != BitConverter.ToUInt64(original, 0xf0)) {
                        report.Notes.Add("Odrzucono obiekt 0x" + at.ToString("X") + ": nieczytelne lub zmienione pola struktury/klasy/rodzica."); continue;
                    }
                    string name = ObservedStrings.Read(a, 0x198, bounded, token);
                    string text = classes[at].Contains("Textbox") ? ObservedStrings.Read(a, 0x3c8, bounded, token) : null;
                    if (name != ObservedStrings.Read(b, 0x198, bounded, token)
                        || (classes[at].Contains("Textbox") && text != ObservedStrings.Read(b, 0x3c8, bounded, token))) { report.Notes.Add("Zmienny tekst lub nazwa: 0x" + at.ToString("X")); continue; }
                    if (at == roots[0].Key && name != "_tools_dialog_") { report.Notes.Add("Nazwa korzenia zmieniła się od skanu."); continue; }
                    validated[at] = a;
                    result.Nodes.Add(new VisibilityNode { Address = at, Vtable = BitConverter.ToUInt64(a, 0), Parent = BitConverter.ToUInt64(a, 0xf0),
                        Name = name, Text = text, Type = classes[at], Role = "tree" });
                    ulong[] expected;
                    if (!children.TryGetValue(at, out expected)) continue;
                    if (expected.Length > 256) { report.Notes.Add("Limit 256 dzieci w jednej rodzinie."); continue; }
                    ulong ptr = BitConverter.ToUInt64(a, 0xf8);
                    byte[] x = bounded(ptr, expected.Length * 8), y = bounded(ptr, expected.Length * 8);
                    if (x == null || y == null || x.Length != expected.Length * 8 || !x.SequenceEqual(y)) { report.Notes.Add("Nieczytelna lub zmienna tablica dzieci: 0x" + at.ToString("X") + "; kandydaci: " + expected.Length); continue; }
                    var actual = Enumerable.Range(0, expected.Length).Select(i => BitConverter.ToUInt64(x, i * 8)).ToArray();
                    if (actual.Distinct().Count() != expected.Length || !new HashSet<ulong>(actual).SetEquals(expected)) {
                        report.Notes.Add("Niezgodna relacja dzieci kontenera 0x" + at.ToString("X") + "; kandydaci: " + expected.Length + "; zgodne adresy: " + actual.Intersect(expected).Count() + "; gałąź pominięta."); continue;
                    }
                    foreach (ulong child in actual) queue.Enqueue(Tuple.Create(child, item.Item2 + 1));
                }
                // Validate ancestors again after traversal; discard all dependent nodes
                // if a container or its observed child prefix changed during the read.
                var accepted = new HashSet<ulong>();
                foreach (var node in result.Nodes) {
                    var check = bounded(node.Address, 0x400);
                    if (!SameStructure(validated[node.Address], check, node.Type.Contains("Textbox"))) { report.Notes.Add("Końcowa kontrola struktury odrzucona: 0x" + node.Address.ToString("X")); continue; }
                    if (node.Name != ObservedStrings.Read(check, 0x198, bounded, token)
                        || (node.Type.Contains("Textbox") && node.Text != ObservedStrings.Read(check, 0x3c8, bounded, token))) { report.Notes.Add("Końcowa kontrola tekstu odrzucona: 0x" + node.Address.ToString("X")); continue; }
                    if (node.Address != roots[0].Key && !accepted.Contains(node.Parent)) { report.Notes.Add("Odrzucony przodek: 0x" + node.Address.ToString("X")); continue; }
                    ulong[] expected;
                    if (children.TryGetValue(node.Address, out expected) && expected.Length <= 256) {
                        var data = bounded(BitConverter.ToUInt64(check, 0xf8), expected.Length * 8);
                        if (data == null || data.Length != expected.Length * 8 || !new HashSet<ulong>(Enumerable.Range(0, expected.Length).Select(i => BitConverter.ToUInt64(data, i * 8))).SetEquals(expected)) { report.Notes.Add("Końcowa kontrola dzieci odrzucona: 0x" + node.Address.ToString("X") + "; kandydaci: " + expected.Length); continue; }
                    }
                    accepted.Add(node.Address);
                }
                result.Nodes = result.Nodes.Where(n => accepted.Contains(n.Address)).ToList();
            } catch (InvalidOperationException ex) { result.Nodes.Clear(); report.Notes.Add(ex.Message + " Odrzucono niedokończone drzewo."); }
            report.Complete = false;
            result.Root = result.Nodes.FirstOrDefault(n => n.Address == roots[0].Key);
            report.Notes.Add("Drzewo: odwiedzono " + seen.Count + ", przyjęto " + result.Nodes.Count + "; odczyty: " + reads + ".");
            report.Notes.Add("Drzewo częściowe: długość tablicy dzieci nieustalona; sprawdzono tylko prefiksy wynikające ze skanu. Brak elementu nie dowodzi jego usunięcia. Widoczność i modalność nieustalone.");
            foreach (var n in result.Nodes) report.Add(Area, n.Text ?? n.Name ?? n.Type,
                "Relacja strukturalna, widoczność NIEUSTALONA.\r\nTekst: " + n.Text + "\r\nNazwa: " + n.Name + "\r\nKlasa: " + n.Type
                + "\r\nAdres: 0x" + n.Address.ToString("X") + "; rodzic: 0x" + n.Parent.ToString("X"), "reciprocal_tree_partial_visibility_unknown");
            return result;
        }
        public static void Compare(DialogTreeSnapshot a, DialogTreeSnapshot b, Report report) {
            if (a == null || b == null) throw new InvalidOperationException("Brak drzewa A lub B; potrzebny nowy F6 wersją 0.5.2.");
            int added = 0, missing = 0;
            Func<VisibilityNode, VisibilityNode, bool> same = (x, y) => x.Address == y.Address && x.Vtable == y.Vtable && x.Parent == y.Parent && x.Name == y.Name && x.Text == y.Text;
            foreach (var n in b.Nodes.Where(n => !a.Nodes.Any(old => same(old, n)))) {
                added++; report.Add(Area, "Nowo odczytany: " + (n.Text ?? n.Name ?? n.Type), "Nowy w odczycie B; nie dowodzi utworzenia ani widoczności. Adres: 0x" + n.Address.ToString("X"), "tree_new_observation");
            }
            foreach (var n in a.Nodes.Where(n => !b.Nodes.Any(now => same(n, now)))) {
                missing++; report.Add(Area, "Nie odnaleziono ponownie: " + (n.Text ?? n.Name ?? n.Type), "Brak zgodnego obiektu w częściowym drzewie B. Nie dowodzi ukrycia ani usunięcia. Adres: 0x" + n.Address.ToString("X"), "tree_not_refound");
            }
            report.Summary = "Porównano drzewa dialogów A i B: " + b.Nodes.Count + " obiektów w B, " + added + " nowo odczytanych, " + missing + " nie odnaleziono ponownie. Odczyt częściowy; widoczność i modalność nieustalone. Sprawdź obszar Drzewo dialogów.";
        }
    }
}
