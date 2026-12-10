using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Linq;
using System.Threading;

namespace EU5Access {
    public sealed class SceneNode {
        public ulong Address { get; set; }
        public ulong Parent { get; set; }
        public ulong Vtable { get; set; }
        public string Type { get; set; }
        public string Name { get; set; }
        public string Text { get; set; }
        public int ChildCount { get; set; }
        public int Depth { get; set; }
        public bool ChildrenVerified { get; set; }
    }
    public sealed class SceneTreeSnapshot {
        public ulong Root { get; set; }
        public int MenuAnchors { get; set; }
        public int Rejected { get; set; }
        public bool Complete { get; set; }
        public List<SceneNode> Nodes { get; set; }
    }
    public static class SceneTree {
        const string Area = "Warstwy i okna";
        const int ParentOffset = 0xf0, ChildrenOffset = 0xf8, CountOffset = 0x104;
        public static bool StableFields(byte[] a, byte[] b, bool textbox) {
            if (a == null || b == null || a.Length < 0x400 || b.Length < 0x400) return false;
            foreach (int offset in new[] { 0, ParentOffset, ChildrenOffset, 0x198, 0x1a0 })
                if (BitConverter.ToUInt64(a, offset) != BitConverter.ToUInt64(b, offset)) return false;
            if (BitConverter.ToUInt32(a, CountOffset) != BitConverter.ToUInt32(b, CountOffset)) return false;
            return !textbox || (BitConverter.ToUInt64(a, 0x3c8) == BitConverter.ToUInt64(b, 0x3c8)
                && BitConverter.ToUInt64(a, 0x3d0) == BitConverter.ToUInt64(b, 0x3d0));
        }
        public static ulong SelectRoot(Dictionary<ulong, byte[]> chunks, Func<ulong, int, byte[]> read,
            Report report, CancellationToken token) {
            var roots = new HashSet<ulong>(); int anchors = 0;
            foreach (var item in chunks) {
                token.ThrowIfCancellationRequested();
                if (ObservedStrings.Read(item.Value, 0x198, read, token) != "mainmenu_panel") continue;
                anchors++; ulong at = item.Key; var seen = new HashSet<ulong>();
                while (seen.Count < 64 && seen.Add(at)) {
                    byte[] bytes;
                    if (!chunks.TryGetValue(at, out bytes)) break;
                    string name = ObservedStrings.Read(bytes, 0x198, read, token);
                    if (name == "_root_" && BitConverter.ToUInt64(bytes, ParentOffset) == 0) { roots.Add(at); break; }
                    at = BitConverter.ToUInt64(bytes, ParentOffset);
                }
            }
            report.Notes.Add("Nazwy mainmenu_panel w skanie: " + anchors + "; korzenie _root_ w ich łańcuchach: " + roots.Count + ".");
            if (roots.Count != 1) { report.Complete = false; report.Notes.Add("Nie wybrano korzenia: brak jednoznacznego powiązania menu z _root_."); return 0; }
            return roots.Single();
        }
        static bool DescendantOf(SceneNode node, ulong ancestor, Dictionary<ulong, SceneNode> nodes) {
            var seen = new HashSet<ulong>(); ulong at = node.Address;
            while (seen.Add(at) && nodes.ContainsKey(at)) {
                if (at == ancestor) return true;
                at = nodes[at].Parent;
            }
            return false;
        }
        static string Path(SceneNode node, Dictionary<ulong, SceneNode> nodes) {
            var parts = new List<string>(); var seen = new HashSet<ulong>(); ulong at = node.Address;
            while (parts.Count < 64 && seen.Add(at) && nodes.ContainsKey(at)) {
                var current = nodes[at];
                parts.Add(current.Name ?? current.Text ?? current.Type);
                at = current.Parent;
            }
            parts.Reverse(); return String.Join(" / ", parts);
        }
        public static SceneTreeSnapshot Read(Dictionary<ulong, byte[]> chunks, Dictionary<ulong, string> classes,
            Func<ulong, int, byte[]> read, Report report, CancellationToken token) {
            var result = new SceneTreeSnapshot { Complete = false, Nodes = new List<SceneNode>() };
            var watch = Stopwatch.StartNew(); int calls = 0;
            Func<ulong, int, byte[]> bounded = (at, size) => {
                token.ThrowIfCancellationRequested();
                if (++calls > 15000 || watch.Elapsed.TotalSeconds > 30) throw new InvalidOperationException("Limit odczytu drzewa głównego.");
                return read(at, size);
            };
            ulong root;
            try { root = SelectRoot(chunks, bounded, report, token); }
            catch (InvalidOperationException ex) { report.Complete = false; report.Notes.Add(ex.Message + " podczas wyboru korzenia."); return result; }
            if (root == 0) return result;
            result.Root = root; result.Complete = true;
            var reverseCounts = chunks.GroupBy(p => BitConverter.ToUInt64(p.Value, ParentOffset))
                .ToDictionary(g => g.Key, g => g.Count());
            var queue = new Queue<Tuple<ulong, ulong, int>>(); queue.Enqueue(Tuple.Create(root, 0UL, 0));
            var seenNodes = new HashSet<ulong>(); var headerByAddress = new Dictionary<ulong, byte[]>();
            var notes = 0;
            Action<string> reject = reason => { result.Complete = false; result.Rejected++; if (notes++ < 25) report.Notes.Add(reason); };
            try {
                while (queue.Count > 0) {
                    token.ThrowIfCancellationRequested();
                    var current = queue.Dequeue(); ulong at = current.Item1;
                    if (current.Item3 > 64 || seenNodes.Count >= 3500 || !seenNodes.Add(at)) { reject("Cykl, głębokość lub limit węzłów przy 0x" + at.ToString("X")); continue; }
                    byte[] scanned; string type;
                    if (!chunks.TryGetValue(at, out scanned) || !classes.TryGetValue(at, out type)) { reject("Dziecko poza stabilnym skanem: 0x" + at.ToString("X")); continue; }
                    byte[] a = bounded(at, 0x400), b = bounded(at, 0x400);
                    bool textbox = type.Contains("Textbox");
                    if (!StableFields(a, b, textbox) || BitConverter.ToUInt64(a, 0) != BitConverter.ToUInt64(scanned, 0)
                        || BitConverter.ToUInt64(a, ParentOffset) != current.Item2) {
                        reject("Niestabilna klasa, rodzic lub pola węzła 0x" + at.ToString("X")); continue;
                    }
                    uint count = BitConverter.ToUInt32(a, CountOffset);
                    if (count > 256) { reject("Liczba dzieci ponad limit 256 przy 0x" + at.ToString("X")); continue; }
                    int reverseCount;
                    if (!reverseCounts.TryGetValue(at, out reverseCount)) reverseCount = 0;
                    if (count != reverseCount) reject("Liczba dzieci +0x104 i skan różnią się przy 0x" + at.ToString("X")
                        + ": pole " + count + ", skan " + reverseCount + ".");
                    string name = ObservedStrings.Read(a, 0x198, bounded, token);
                    string textValue = textbox ? ObservedStrings.Read(a, 0x3c8, bounded, token) : null;
                    if (name != ObservedStrings.Read(b, 0x198, bounded, token)
                        || (textbox && textValue != ObservedStrings.Read(b, 0x3c8, bounded, token))) {
                        reject("Zmienna nazwa lub tekst węzła 0x" + at.ToString("X")); continue;
                    }
                    var node = new SceneNode { Address = at, Parent = current.Item2, Vtable = BitConverter.ToUInt64(a, 0), Type = type,
                        Name = name, Text = textValue, ChildCount = (int)count, Depth = current.Item3, ChildrenVerified = count == 0 };
                    result.Nodes.Add(node); headerByAddress[at] = a;
                    if (count == 0) continue;
                    ulong begin = BitConverter.ToUInt64(a, ChildrenOffset);
                    if (begin < 65536 || begin > 0x7fffffffffff - (ulong)count * 8) { reject("Nieprawidłowa tablica dzieci 0x" + at.ToString("X")); continue; }
                    byte[] first = bounded(begin, (int)count * 8), second = bounded(begin, (int)count * 8);
                    if (first == null || second == null || first.Length != (int)count * 8 || !first.SequenceEqual(second)) {
                        reject("Niestabilna tablica dzieci 0x" + at.ToString("X")); continue;
                    }
                    var addresses = Enumerable.Range(0, (int)count).Select(i => BitConverter.ToUInt64(first, i * 8)).ToArray();
                    if (addresses.Distinct().Count() != (int)count) { reject("Powtórzony adres dziecka w 0x" + at.ToString("X")); continue; }
                    bool allKnown = true;
                    foreach (ulong child in addresses) {
                        byte[] childScan; string childType;
                        if (!chunks.TryGetValue(child, out childScan) || !classes.TryGetValue(child, out childType)
                            || BitConverter.ToUInt64(childScan, ParentOffset) != at) { allKnown = false; reject("Brak wzajemnie zgodnego dziecka 0x" + child.ToString("X") + " pod 0x" + at.ToString("X")); continue; }
                        queue.Enqueue(Tuple.Create(child, at, current.Item3 + 1));
                    }
                    node.ChildrenVerified = allKnown;
                }
                var nodeMap = result.Nodes.ToDictionary(n => n.Address);
                foreach (var node in result.Nodes.Where(n => n.Depth <= 1 || n.Name == "mainmenu_panel")) {
                    byte[] end = bounded(node.Address, 0x400);
                    if (!StableFields(headerByAddress[node.Address], end, node.Type.Contains("Textbox"))) reject("Końcowa kontrola nagłówka zmieniła się: 0x" + node.Address.ToString("X"));
                }
                result.MenuAnchors = result.Nodes.Count(n => n.Name == "mainmenu_panel");
                if (result.MenuAnchors == 0) reject("Nie potwierdzono podłączenia mainmenu_panel do korzenia; wynik nie stanowi odczytu głównego menu.");
                foreach (var node in result.Nodes.Where(n => n.Depth == 0 || n.Depth == 1 || n.Name == "mainmenu_panel"
                    || n.Name == "_tools_dialog_" || n.Name == "jomini_message" || n.Type.Contains("CPdxGuiWindow")).Take(200)) {
                    string label = node.Name ?? node.Text ?? node.Type + " 0x" + node.Address.ToString("X");
                    var textSamples = result.Nodes.Where(n => !String.IsNullOrWhiteSpace(n.Text) && DescendantOf(n, node.Address, nodeMap))
                        .Take(node.Name == "mainmenu_panel" ? 20 : 5).Select(n => Corpus.Clean(n.Text)).ToArray();
                    string details = "Podłączony w drzewie; widoczność, modalność, zasłonięcie i aktywność NIEUSTALONE."
                        + Environment.NewLine + "Ścieżka: " + Path(node, nodeMap)
                        + Environment.NewLine + "Klasa: " + node.Type + "; adres: 0x" + node.Address.ToString("X")
                        + "; rodzic: 0x" + node.Parent.ToString("X") + "; dzieci według +0x104: " + node.ChildCount
                        + "; lista i rodzice dzieci zgodne: " + node.ChildrenVerified
                        + (textSamples.Length == 0 ? "" : Environment.NewLine + "Przykładowe teksty potomków (maks. 20): " + String.Join(" | ", textSamples));
                    report.Add(Area, label, details, "root_tree_connected_visibility_unknown");
                }
            } catch (InvalidOperationException ex) { reject(ex.Message + " Przerwano przejście."); }
            if (notes > 25) report.Notes.Add("Dalsze odrzucenia pominięto w uwagach; łączna liczba: " + result.Rejected + ".");
            report.SceneTree = result;
            if (!result.Complete) report.Complete = false;
            int windows = result.Nodes.Count(n => n.Type.Contains("CPdxGuiWindow"));
            report.Summary = "Drzewo głównej warstwy: " + result.Nodes.Count + " podłączonych węzłów, " + windows
                + " okien GUI, " + result.MenuAnchors + " mainmenu_panel; " + result.Rejected + " odrzuconych relacji lub węzłów."
                + (result.MenuAnchors == 0 ? " Nie potwierdzono gałęzi menu." : " Sprawdź obszar Warstwy i okna.")
                + " Podłączenie nie potwierdza widoczności ani modalności.";
            report.Notes.Add("Korzeń wybrano przez łańcuch mainmenu_panel → _root_ i sprawdzono pełne listy dzieci według +0x104. Migawka nie jest atomowa; inne korzenie i procesy pozostają poza zakresem.");
            return result;
        }
    }
}
