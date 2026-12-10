using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Linq;
using System.Threading;

namespace EU5Access {
    public sealed class WindowLayerStateItem {
        public ulong Address { get; set; }
        public ulong Vtable { get; set; }
        public ulong Parent { get; set; }
        public string Name { get; set; }
        public uint WordD8 { get; set; }
        public string Match { get; set; }
    }
    public sealed class WindowLayerStateSnapshot {
        public bool Usable { get; set; }
        public int Pid { get; set; }
        public long StartTicks { get; set; }
        public ulong Module { get; set; }
        public string Hash { get; set; }
        public ulong LayerAddress { get; set; }
        public ulong MenuAddress { get; set; }
        public int DirectChildren { get; set; }
        public List<WindowLayerStateItem> Windows { get; set; }
    }
    public static class WindowLayerStates {
        const string Area = "Stany okien — diagnostyka";
        const int ParentOffset = 0xf0, ChildrenOffset = 0xf8, CountOffset = 0x104;
        const int NameOffset = 0x198, WordOffset = 0xd8, ReadSize = 0x1c0;
        public const string MenuMatch = "known_menu_signature", OpenMatch = "known_open_signature", Unknown = "unknown";

        public static string MatchKnown(string name, uint word) {
            if (name == "jomini_settings_window") {
                if (word == 0x00004018) return MenuMatch;
                if (word == 0x00004000) return OpenMatch;
            }
            if (name == "achievements_window") {
                if (word == 0x00024018) return MenuMatch;
                if (word == 0x00024000) return OpenMatch;
            }
            return Unknown;
        }
        static string Description(string match) {
            return match == MenuMatch ? "wartość zgodna z pomiarem przy menu"
                : match == OpenMatch ? "wartość zgodna z pomiarem po otwarciu tego okna"
                : "stan nieustalony";
        }
        static void Fail(Report report, string reason) {
            report.Complete = false;
            report.Summary = "Niepełny odczyt okien windows_layer. " + reason
                + " Nie ustalono aktywnego okna ani dostępności menu.";
            report.Notes.Add(reason);
        }
        static bool SameLayer(byte[] a, byte[] b, SceneNode layer) {
            return a != null && b != null && a.Length == 0x108 && b.Length == a.Length
                && BitConverter.ToUInt64(a, 0) == layer.Vtable && BitConverter.ToUInt64(b, 0) == layer.Vtable
                && BitConverter.ToUInt64(a, ParentOffset) == layer.Parent
                && BitConverter.ToUInt64(b, ParentOffset) == layer.Parent
                && BitConverter.ToUInt64(a, ChildrenOffset) == BitConverter.ToUInt64(b, ChildrenOffset)
                && BitConverter.ToUInt32(a, CountOffset) == layer.ChildCount
                && BitConverter.ToUInt32(b, CountOffset) == layer.ChildCount;
        }
        static byte[] ChildArray(byte[] header, SceneNode layer, Func<ulong, int, byte[]> read) {
            ulong pointer = BitConverter.ToUInt64(header, ChildrenOffset);
            int bytes = layer.ChildCount * 8;
            if (pointer < 65536 || pointer > 0x7fffffffffffUL - (ulong)bytes) return null;
            return read(pointer, bytes);
        }
        internal static SceneNode FocusedNode(ulong at, ulong parent, string expectedName,
            Dictionary<ulong, byte[]> chunks, Dictionary<ulong, string> classes,
            Func<ulong, int, byte[]> read, CancellationToken token, out byte[] header) {
            byte[] scanned, a = read(at, ReadSize), b = read(at, ReadSize);
            string type;
            if (!chunks.TryGetValue(at, out scanned) || !classes.TryGetValue(at, out type)
                || a == null || b == null || a.Length != ReadSize || b.Length != ReadSize
                || BitConverter.ToUInt64(a, 0) != BitConverter.ToUInt64(scanned, 0)
                || BitConverter.ToUInt64(b, 0) != BitConverter.ToUInt64(scanned, 0)
                || BitConverter.ToUInt64(a, ParentOffset) != parent
                || BitConverter.ToUInt64(b, ParentOffset) != parent
                || BitConverter.ToUInt64(a, ChildrenOffset) != BitConverter.ToUInt64(b, ChildrenOffset)
                || BitConverter.ToUInt32(a, CountOffset) != BitConverter.ToUInt32(b, CountOffset)
                || BitConverter.ToUInt32(a, CountOffset) > 256)
                throw new InvalidOperationException("Niestabilny węzeł ścieżki 0x" + at.ToString("X") + ".");
            string name = ObservedStrings.Read(a, NameOffset, read, token);
            if (name != ObservedStrings.Read(b, NameOffset, read, token)
                || name != ObservedStrings.Read(scanned, NameOffset, read, token)
                || (expectedName != null && name != expectedName))
                throw new InvalidOperationException("Niestabilna nazwa węzła ścieżki 0x" + at.ToString("X") + ".");
            header = a;
            return new SceneNode { Address = at, Parent = parent, Vtable = BitConverter.ToUInt64(a, 0),
                Type = type, Name = name, ChildCount = (int)BitConverter.ToUInt32(a, CountOffset) };
        }
        internal static ulong[] FocusedChildren(SceneNode node, byte[] header, Dictionary<ulong, byte[]> chunks,
            Func<ulong, int, byte[]> read) {
            int reverse = chunks.Count(pair => BitConverter.ToUInt64(pair.Value, ParentOffset) == node.Address);
            if (node.ChildCount != reverse)
                throw new InvalidOperationException("Licznik i skan dzieci różnią się pod 0x" + node.Address.ToString("X") + ".");
            if (node.ChildCount == 0) { node.ChildrenVerified = true; return new ulong[0]; }
            byte[] a = ChildArray(header, node, read), b = ChildArray(header, node, read);
            if (a == null || b == null || a.Length != node.ChildCount * 8 || !a.SequenceEqual(b))
                throw new InvalidOperationException("Niestabilna lista dzieci pod 0x" + node.Address.ToString("X") + ".");
            ulong[] addresses = Enumerable.Range(0, node.ChildCount).Select(i => BitConverter.ToUInt64(a, i * 8)).ToArray();
            if (addresses.Distinct().Count() != node.ChildCount || addresses.Any(at =>
                !chunks.ContainsKey(at) || BitConverter.ToUInt64(chunks[at], ParentOffset) != node.Address))
                throw new InvalidOperationException("Niepełna lista dzieci pod 0x" + node.Address.ToString("X") + ".");
            node.ChildrenVerified = true;
            return addresses;
        }
        internal static ulong NamedChild(ulong[] children, string name, Dictionary<ulong, byte[]> chunks,
            Func<ulong, int, byte[]> read, CancellationToken token) {
            ulong[] matches = children.Where(at => ObservedStrings.Read(chunks[at], NameOffset, read, token) == name).Take(2).ToArray();
            if (matches.Length != 1)
                throw new InvalidOperationException("Nie znaleziono jednoznacznego " + name + " w potwierdzonej liście dzieci.");
            return matches[0];
        }
        public static void RunFocused(Process process, ulong module, string hash,
            Dictionary<ulong, byte[]> chunks, Dictionary<ulong, string> classes,
            Func<ulong, int, byte[]> read, Report report, CancellationToken token) {
            report.Mode = "window-layer-states";
            if (hash != ObservedStrings.BuildHash || chunks == null || classes == null) {
                Fail(report, "Brak stabilnego skanu dla znanej wersji EU5."); return;
            }
            var watch = Stopwatch.StartNew(); int calls = 0;
            Func<ulong, int, byte[]> bounded = (at, size) => {
                token.ThrowIfCancellationRequested();
                if (++calls > 15000 || watch.Elapsed.TotalSeconds > 30 || size < 0 || size > 4096)
                    throw new InvalidOperationException("Przekroczono limit wyboru warstwy okien.");
                return read(at, size);
            };
            try {
                var anchors = chunks.Where(pair => ObservedStrings.Read(pair.Value, NameOffset, bounded, token) == "mainmenu_panel")
                    .Take(2).Select(pair => pair.Key).ToArray();
                if (anchors.Length != 1)
                    throw new InvalidOperationException("Brak jednego mainmenu_panel w stabilnym skanie.");
                ulong rootAddress = 0, at = anchors[0]; var chain = new HashSet<ulong>();
                while (chain.Count < 64 && chain.Add(at)) {
                    byte[] scanned;
                    if (!chunks.TryGetValue(at, out scanned)) break;
                    if (ObservedStrings.Read(scanned, NameOffset, bounded, token) == "_root_"
                        && BitConverter.ToUInt64(scanned, ParentOffset) == 0) { rootAddress = at; break; }
                    at = BitConverter.ToUInt64(scanned, ParentOffset);
                }
                if (rootAddress == 0) throw new InvalidOperationException("Menu nie ma jednoznacznej ścieżki do _root_.");
                byte[] rootHeader, layerHeader, windowsHeader, menuHeader;
                var root = FocusedNode(rootAddress, 0, "_root_", chunks, classes, bounded, token, out rootHeader);
                var rootChildren = FocusedChildren(root, rootHeader, chunks, bounded);
                var layer = FocusedNode(NamedChild(rootChildren, "_layer_", chunks, bounded, token), root.Address,
                    "_layer_", chunks, classes, bounded, token, out layerHeader);
                var layerChildren = FocusedChildren(layer, layerHeader, chunks, bounded);
                var menu = FocusedNode(NamedChild(layerChildren, "mainmenu_panel", chunks, bounded, token), layer.Address,
                    "mainmenu_panel", chunks, classes, bounded, token, out menuHeader);
                if (menu.Address != anchors[0]) throw new InvalidOperationException("Gałąź menu nie odpowiada jedynemu mainmenu_panel.");
                FocusedChildren(menu, menuHeader, chunks, bounded);
                var windowsLayer = FocusedNode(NamedChild(rootChildren, "windows_layer", chunks, bounded, token), root.Address,
                    "windows_layer", chunks, classes, bounded, token, out windowsHeader);
                var windowChildren = FocusedChildren(windowsLayer, windowsHeader, chunks, bounded);
                var focused = new SceneTreeSnapshot { Root = root.Address, MenuAnchors = 1, Complete = true,
                    Nodes = new List<SceneNode> { root, layer, menu, windowsLayer } };
                foreach (ulong child in windowChildren) {
                    byte[] childHeader;
                    focused.Nodes.Add(FocusedNode(child, windowsLayer.Address, null, chunks, classes, bounded, token, out childHeader));
                }
                report.Notes.Add("Ograniczono przejście do potwierdzonych list dzieci _root_, _layer_, mainmenu_panel i windows_layer; pominięto inne poddrzewa.");
                Run(process, module, hash, focused, chunks, bounded, report, token);
            } catch (InvalidOperationException ex) { Fail(report, ex.Message); }
        }
        public static void Run(Process process, ulong module, string hash, SceneTreeSnapshot scene,
            Dictionary<ulong, byte[]> chunks, Func<ulong, int, byte[]> read, Report report, CancellationToken token) {
            report.Mode = "window-layer-states";
            var snapshot = new WindowLayerStateSnapshot { Pid = process.Id,
                StartTicks = process.StartTime.ToUniversalTime().Ticks, Module = module, Hash = hash,
                Windows = new List<WindowLayerStateItem>() };
            report.WindowLayerStates = snapshot;
            if (hash != ObservedStrings.BuildHash || scene == null || !scene.Complete || scene.Rejected != 0
                || scene.MenuAnchors != 1 || scene.Nodes == null || chunks == null) {
                Fail(report, "Brak pełnego drzewa menu dla znanej wersji EU5."); return;
            }
            var layers = scene.Nodes.Where(n => n.Name == "windows_layer").Take(2).ToArray();
            var menus = scene.Nodes.Where(n => n.Name == "mainmenu_panel").Take(2).ToArray();
            if (menus.Length != 1) { Fail(report, "Nie znaleziono jednego mainmenu_panel w badanej ścieżce."); return; }
            snapshot.MenuAddress = menus[0].Address;
            if (layers.Length != 1 || layers[0].Type == null || !layers[0].ChildrenVerified) {
                Fail(report, "Nie znaleziono jednoznacznej warstwy okien z pełną listą dzieci."); return;
            }
            SceneNode layer = layers[0]; snapshot.LayerAddress = layer.Address;
            var direct = scene.Nodes.Where(n => n.Parent == layer.Address).ToArray();
            var windows = direct.Where(n => n.Type == "CPdxGuiWindow").OrderBy(n => n.Address).ToArray();
            snapshot.DirectChildren = direct.Length;
            if (layer.ChildCount != direct.Length || layer.ChildCount > 256 || windows.Length == 0 || windows.Length > 64
                || windows.Select(n => n.Address).Distinct().Count() != windows.Length) {
                Fail(report, "Niepełna lub nadmierna lista bezpośrednich okien windows_layer."); return;
            }
            ulong[] addresses = chunks.Keys.OrderBy(a => a).ToArray();
            foreach (var window in windows) {
                byte[] scanned; int index = Array.BinarySearch(addresses, window.Address);
                ulong gap = index >= 0 && index + 1 < addresses.Length ? addresses[index + 1] - window.Address : ReadSize;
                if (!chunks.TryGetValue(window.Address, out scanned) || index < 0 || gap < ReadSize
                    || scanned.Length < ReadSize || BitConverter.ToUInt64(scanned, 0) != window.Vtable
                    || BitConverter.ToUInt64(scanned, ParentOffset) != layer.Address) {
                    Fail(report, "Skan nie pozwala bezpiecznie odczytać okna 0x" + window.Address.ToString("X") + "."); return;
                }
            }
            var watch = Stopwatch.StartNew(); int calls = 0;
            Func<ulong, int, byte[]> bounded = (at, size) => {
                token.ThrowIfCancellationRequested();
                if (++calls > 300 || watch.Elapsed.TotalSeconds > 15 || size < 0 || size > 4096)
                    throw new InvalidOperationException("Przekroczono limit odczytu okien windows_layer.");
                return read(at, size);
            };
            try {
                byte[] layerA = bounded(layer.Address, 0x108);
                var first = new Dictionary<ulong, byte[]>();
                foreach (var window in windows) first.Add(window.Address, bounded(window.Address, ReadSize));
                if (token.WaitHandle.WaitOne(300)) token.ThrowIfCancellationRequested();
                var samples = new List<WindowLayerStateItem>();
                foreach (var window in windows) {
                    byte[] a = first[window.Address], b = bounded(window.Address, ReadSize);
                    if (a == null || b == null || a.Length != ReadSize || b.Length != ReadSize
                        || BitConverter.ToUInt64(a, 0) != window.Vtable || BitConverter.ToUInt64(b, 0) != window.Vtable
                        || BitConverter.ToUInt64(a, ParentOffset) != layer.Address
                        || BitConverter.ToUInt64(b, ParentOffset) != layer.Address
                        || BitConverter.ToUInt64(a, ChildrenOffset) != BitConverter.ToUInt64(b, ChildrenOffset)
                        || BitConverter.ToUInt32(a, CountOffset) != BitConverter.ToUInt32(b, CountOffset))
                        throw new InvalidOperationException("Niestabilna tożsamość okna 0x" + window.Address.ToString("X") + ".");
                    string nameA = ObservedStrings.Read(a, NameOffset, bounded, token);
                    string nameB = ObservedStrings.Read(b, NameOffset, bounded, token);
                    if (nameA != window.Name || nameB != window.Name)
                        throw new InvalidOperationException("Niestabilna nazwa okna 0x" + window.Address.ToString("X") + ".");
                    uint wordA = BitConverter.ToUInt32(a, WordOffset), wordB = BitConverter.ToUInt32(b, WordOffset);
                    if (wordA != wordB)
                        throw new InvalidOperationException("Niestabilne u32 +0xD8 w oknie 0x" + window.Address.ToString("X") + ".");
                    samples.Add(new WindowLayerStateItem { Address = window.Address, Vtable = window.Vtable,
                        Parent = layer.Address, Name = window.Name, WordD8 = wordA,
                        Match = MatchKnown(window.Name, wordA) });
                }
                byte[] layerB = bounded(layer.Address, 0x108);
                if (!SameLayer(layerA, layerB, layer))
                    throw new InvalidOperationException("Zmieniła się struktura windows_layer podczas pomiaru.");
                byte[] childrenA = ChildArray(layerA, layer, bounded);
                byte[] childrenB = ChildArray(layerB, layer, bounded);
                if (childrenA == null || childrenB == null || childrenA.Length != layer.ChildCount * 8
                    || !childrenA.SequenceEqual(childrenB))
                    throw new InvalidOperationException("Zmieniła się lista dzieci windows_layer podczas pomiaru.");
                var actual = Enumerable.Range(0, layer.ChildCount)
                    .Select(i => BitConverter.ToUInt64(childrenA, i * 8)).ToArray();
                if (actual.Distinct().Count() != layer.ChildCount
                    || !new HashSet<ulong>(actual).SetEquals(direct.Select(n => n.Address)))
                    throw new InvalidOperationException("Lista dzieci windows_layer różni się od potwierdzonego drzewa.");
                snapshot.Windows = samples; snapshot.Usable = true;
                foreach (var item in samples) report.Add(Area,
                    (item.Name ?? "Okno 0x" + item.Address.ToString("X")) + ": " + Description(item.Match),
                    "u32 +0xD8: 0x" + item.WordD8.ToString("X8") + "; niski wzorzec 0x18: 0x"
                    + (item.WordD8 & 0x18).ToString("X2") + "." + Environment.NewLine
                    + "Adres: 0x" + item.Address.ToString("X") + "; rodzic: windows_layer 0x" + layer.Address.ToString("X")
                    + ". Dwa odczyty zgodne. " + Description(item.Match)
                    + ". To porównanie z dwiema wcześniejszymi próbami, nie potwierdzenie widoczności, zasłonięcia ani aktywności.",
                    "window_layer_d8_diagnostic");
                report.Summary = "Odczytano u32 +0xD8 dla " + samples.Count + " okien bezpośrednio pod windows_layer: "
                    + samples.Count(s => s.Match == OpenMatch) + " wartości zgodnych z wcześniejszym otwarciem, "
                    + samples.Count(s => s.Match == MenuMatch) + " zgodnych z wcześniejszym menu, "
                    + samples.Count(s => s.Match == Unknown) + " nieustalonych. Nie ustalono aktywnego okna ani dostępności menu.";
                report.Notes.Add("Migawka ograniczona do jednego potwierdzonego windows_layer i jego bezpośrednich CPdxGuiWindow."
                    + " Inne warstwy, nakładki, modalność, fokus i zasłonięcie pozostają poza zakresem. Bez surowych bloków pamięci.");
            } catch (InvalidOperationException ex) { Fail(report, ex.Message); }
        }
    }
}
