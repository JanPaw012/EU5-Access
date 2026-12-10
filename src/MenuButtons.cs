using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Linq;
using System.Threading;

namespace EU5Access {
    public sealed class MenuButtonItem {
        public int Order { get; set; }
        public string ChildPath { get; set; }
        public ulong Address { get; set; }
        public string Name { get; set; }
        public string Type { get; set; }
        public List<string> DescendantTexts { get; set; }
    }
    public sealed class MenuTextAnchor {
        public ulong ButtonAddress { get; set; }
        public ulong ButtonVtable { get; set; }
        public ulong ButtonParent { get; set; }
        public ulong TextAddress { get; set; }
        public ulong TextVtable { get; set; }
        public ulong TextParent { get; set; }
        public string Text { get; set; }
    }
    public sealed class MenuButtonsSnapshot {
        public bool Usable { get; set; }
        public int Pid { get; set; }
        public long StartTicks { get; set; }
        public ulong Module { get; set; }
        public string Hash { get; set; }
        public ulong MenuAddress { get; set; }
        public int NodesRead { get; set; }
        public List<MenuButtonItem> Buttons { get; set; }
        public MenuTextAnchor SettingsTextAnchor { get; set; }
    }
    public static class MenuButtons {
        const string Area = "Przyciski menu — diagnostyka";
        const int ParentOffset = 0xf0, NameOffset = 0x198, TextOffset = 0x3c8;
        sealed class Visit {
            public ulong Address, Parent;
            public int Depth;
            public string ChildPath;
        }
        sealed class SeenNode {
            public SceneNode Node;
            public string ChildPath;
        }
        static void Fail(Report report, string reason) {
            report.Complete = false;
            report.Summary = "Niepełny wykaz przycisków mainmenu_panel. " + reason
                + " Nie potwierdzono widoczności ani aktywności menu.";
            report.Notes.Add(reason);
        }
        static bool IsButton(SceneNode node) { return node.Type != null && node.Type.Contains("Button"); }
        static List<string> TextsUnderButton(SceneNode button, Dictionary<ulong, SeenNode> nodes,
            Dictionary<ulong, List<SeenNode>> children) {
            var result = new List<string>();
            var queue = new Queue<ulong>(); queue.Enqueue(button.Address);
            while (queue.Count > 0) {
                ulong at = queue.Dequeue(); SeenNode seen = nodes[at];
                if (at != button.Address && IsButton(seen.Node)) continue;
                if (!String.IsNullOrWhiteSpace(seen.Node.Text)) {
                    string clean = Corpus.Clean(seen.Node.Text);
                    if (!String.IsNullOrWhiteSpace(clean) && !result.Contains(clean)) result.Add(clean);
                }
                List<SeenNode> direct;
                if (children.TryGetValue(at, out direct)) foreach (var child in direct) queue.Enqueue(child.Node.Address);
            }
            return result;
        }
        public static void Run(Process process, ulong module, string hash,
            Dictionary<ulong, byte[]> chunks, Dictionary<ulong, string> classes,
            Func<ulong, int, byte[]> read, Report report, CancellationToken token) {
            report.Mode = "menu-buttons";
            var snapshot = new MenuButtonsSnapshot { Pid = process.Id,
                StartTicks = process.StartTime.ToUniversalTime().Ticks, Module = module, Hash = hash,
                Buttons = new List<MenuButtonItem>() };
            report.MenuButtons = snapshot;
            if (hash != ObservedStrings.BuildHash || chunks == null || classes == null) {
                Fail(report, "Brak stabilnego skanu dla znanej wersji EU5."); return;
            }
            var watch = Stopwatch.StartNew(); int calls = 0;
            Func<ulong, int, byte[]> bounded = (at, size) => {
                token.ThrowIfCancellationRequested();
                if (++calls > 15000 || watch.Elapsed.TotalSeconds > 30 || size < 0 || size > 4096)
                    throw new InvalidOperationException("Przekroczono limit odczytu gałęzi mainmenu_panel.");
                return read(at, size);
            };
            try {
                var anchors = chunks.Where(pair => ObservedStrings.Read(pair.Value, NameOffset, bounded, token) == "mainmenu_panel")
                    .Take(2).Select(pair => pair.Key).ToArray();
                if (anchors.Length != 1) throw new InvalidOperationException("Brak jednego mainmenu_panel w stabilnym skanie.");
                ulong rootAddress = 0, at = anchors[0]; var chain = new HashSet<ulong>();
                while (chain.Count < 64 && chain.Add(at)) {
                    byte[] scanned;
                    if (!chunks.TryGetValue(at, out scanned)) break;
                    if (ObservedStrings.Read(scanned, NameOffset, bounded, token) == "_root_"
                        && BitConverter.ToUInt64(scanned, ParentOffset) == 0) { rootAddress = at; break; }
                    at = BitConverter.ToUInt64(scanned, ParentOffset);
                }
                if (rootAddress == 0) throw new InvalidOperationException("Menu nie ma jednoznacznej ścieżki do _root_.");
                byte[] rootHeader, layerHeader, menuHeader;
                var root = WindowLayerStates.FocusedNode(rootAddress, 0, "_root_", chunks, classes, bounded, token, out rootHeader);
                var rootChildren = WindowLayerStates.FocusedChildren(root, rootHeader, chunks, bounded);
                var layer = WindowLayerStates.FocusedNode(WindowLayerStates.NamedChild(rootChildren, "_layer_", chunks, bounded, token),
                    root.Address, "_layer_", chunks, classes, bounded, token, out layerHeader);
                var layerChildren = WindowLayerStates.FocusedChildren(layer, layerHeader, chunks, bounded);
                var menu = WindowLayerStates.FocusedNode(WindowLayerStates.NamedChild(layerChildren, "mainmenu_panel", chunks, bounded, token),
                    layer.Address, "mainmenu_panel", chunks, classes, bounded, token, out menuHeader);
                if (menu.Address != anchors[0]) throw new InvalidOperationException("Gałąź menu nie odpowiada jedynemu mainmenu_panel.");
                var firstMenuChildren = WindowLayerStates.FocusedChildren(menu, menuHeader, chunks, bounded);

                var scannedAddresses = chunks.Keys.OrderBy(a => a).ToArray();
                var visited = new Dictionary<ulong, SeenNode>(); var buttonAddresses = new List<ulong>();
                var stack = new Stack<Visit>();
                stack.Push(new Visit { Address = menu.Address, Parent = layer.Address, Depth = 0, ChildPath = "" });
                while (stack.Count > 0) {
                    var current = stack.Pop();
                    if (current.Depth > 32 || visited.Count >= 512 || visited.ContainsKey(current.Address))
                        throw new InvalidOperationException("Cykl, głębokość lub limit węzłów w mainmenu_panel.");
                    byte[] header;
                    var node = WindowLayerStates.FocusedNode(current.Address, current.Parent,
                        current.Depth == 0 ? "mainmenu_panel" : null, chunks, classes, bounded, token, out header);
                    if (node.Type.Contains("Textbox")) {
                        int index = Array.BinarySearch(scannedAddresses, node.Address);
                        if (index < 0 || (index + 1 < scannedAddresses.Length
                            && scannedAddresses[index + 1] - node.Address < 0x400))
                            throw new InvalidOperationException("Brak bezpiecznego zakresu tekstu przy 0x" + node.Address.ToString("X") + ".");
                        byte[] first = bounded(node.Address, 0x400), second = bounded(node.Address, 0x400);
                        if (!SceneTree.StableFields(first, second, true)
                            || BitConverter.ToUInt64(first, 0) != node.Vtable
                            || BitConverter.ToUInt64(first, ParentOffset) != node.Parent)
                            throw new InvalidOperationException("Niestabilny tekst przy 0x" + node.Address.ToString("X") + ".");
                        string textA = ObservedStrings.Read(first, TextOffset, bounded, token);
                        string textB = ObservedStrings.Read(second, TextOffset, bounded, token);
                        if (textA != textB) throw new InvalidOperationException("Zmienny tekst przy 0x" + node.Address.ToString("X") + ".");
                        node.Text = textA;
                    }
                    var children = WindowLayerStates.FocusedChildren(node, header, chunks, bounded);
                    visited.Add(node.Address, new SeenNode { Node = node, ChildPath = current.ChildPath });
                    if (IsButton(node)) {
                        if (buttonAddresses.Count >= 200) throw new InvalidOperationException("Przekroczono limit 200 przycisków menu.");
                        buttonAddresses.Add(node.Address);
                    }
                    for (int i = children.Length - 1; i >= 0; i--)
                        stack.Push(new Visit { Address = children[i], Parent = node.Address, Depth = current.Depth + 1,
                            ChildPath = current.ChildPath == "" ? (i + 1).ToString() : current.ChildPath + "/" + (i + 1) });
                }
                if (buttonAddresses.Count == 0) throw new InvalidOperationException("W gałęzi mainmenu_panel nie odczytano przycisków.");
                byte[] endRootHeader, endLayerHeader, endMenuHeader;
                var endRoot = WindowLayerStates.FocusedNode(root.Address, 0, "_root_", chunks, classes, bounded, token, out endRootHeader);
                var endLayer = WindowLayerStates.FocusedNode(layer.Address, root.Address, "_layer_", chunks, classes, bounded, token, out endLayerHeader);
                var endMenu = WindowLayerStates.FocusedNode(menu.Address, layer.Address, "mainmenu_panel", chunks, classes, bounded, token, out endMenuHeader);
                if (!rootChildren.SequenceEqual(WindowLayerStates.FocusedChildren(endRoot, endRootHeader, chunks, bounded))
                    || !layerChildren.SequenceEqual(WindowLayerStates.FocusedChildren(endLayer, endLayerHeader, chunks, bounded))
                    || !firstMenuChildren.SequenceEqual(WindowLayerStates.FocusedChildren(endMenu, endMenuHeader, chunks, bounded)))
                    throw new InvalidOperationException("Zmieniła się ścieżka do mainmenu_panel podczas odczytu.");

                var byParent = visited.Values.GroupBy(n => n.Node.Parent).ToDictionary(g => g.Key, g => g.ToList());
                var items = new List<MenuButtonItem>();
                foreach (ulong address in buttonAddresses) {
                    var seen = visited[address];
                    items.Add(new MenuButtonItem { Order = items.Count + 1, ChildPath = seen.ChildPath,
                        Address = address, Name = seen.Node.Name, Type = seen.Node.Type,
                        DescendantTexts = TextsUnderButton(seen.Node, visited, byParent) });
                }
                snapshot.MenuAddress = menu.Address; snapshot.NodesRead = visited.Count;
                snapshot.Buttons = items; snapshot.Usable = true;
                var settingsButtons = visited.Values.Where(n => n.Node.Name == "settings_button"
                    && IsButton(n.Node)).ToArray();
                if (settingsButtons.Length == 1) {
                    var button = settingsButtons[0].Node;
                    var labels = visited.Values.Where(n => n.Node.Type.Contains("Textbox")
                        && !String.IsNullOrWhiteSpace(n.Node.Text) && IsUnderButton(n.Node, button.Address, visited)).ToArray();
                    if (labels.Length == 1) {
                        var label = labels[0].Node;
                        snapshot.SettingsTextAnchor = new MenuTextAnchor {
                            ButtonAddress = button.Address, ButtonVtable = button.Vtable, ButtonParent = button.Parent,
                            TextAddress = label.Address, TextVtable = label.Vtable, TextParent = label.Parent,
                            Text = Corpus.Clean(label.Text)
                        };
                    }
                }
                foreach (var item in items) {
                    string textLabel = item.DescendantTexts.Count == 0 ? null : String.Join(" | ", item.DescendantTexts);
                    string label = textLabel == null ? item.Name ?? "[bez odczytanej nazwy i tekstu]"
                        : textLabel + (item.Name == null ? "" : " [" + item.Name + "]");
                    report.Add(Area, item.Order + ". " + label + " — " + item.Type
                        + "; widoczność i aktywność nieustalone",
                        "Kolejność przejścia po dzieciach: " + item.Order + "; ścieżka indeksów dzieci: " + item.ChildPath
                        + "." + Environment.NewLine + "Nazwa obiektu: " + (item.Name ?? "[brak]")
                        + "; tekst potomka: " + (textLabel ?? "[brak]") + "; typ: " + item.Type
                        + "." + Environment.NewLine + "Adres: 0x" + item.Address.ToString("X")
                        + ". Widoczność, zasłonięcie, aktywność, fokus i kolejność wizualna NIEUSTALONE."
                        + " Enter w prototypie otwiera tylko szczegóły, nie uruchamia przycisku gry.",
                        "menu_button_connected_visibility_unknown");
                }
                report.Summary = "Odczytano " + items.Count + " przycisków w gałęzi mainmenu_panel ("
                    + visited.Count + " węzłów). Kolejność odpowiada tablicom dzieci, nie potwierdzonej kolejności na ekranie."
                    + " Widoczność i aktywność pozostają nieustalone.";
                report.Notes.Add("Sprawdzono tylko gałąź mainmenu_panel i ścieżkę do _root_. Teksty są odczytane ze stabilnych potomków, bez OCR."
                    + " Nie rozpoznano aktywnego okna; bez sterowania EU5 i bez surowych bloków pamięci.");
            } catch (InvalidOperationException ex) { Fail(report, ex.Message); }
        }
        static bool IsUnderButton(SceneNode node, ulong buttonAddress, Dictionary<ulong, SeenNode> visited) {
            ulong at = node.Parent;
            var seen = new HashSet<ulong>();
            while (at != 0 && seen.Add(at) && seen.Count <= 32) {
                if (at == buttonAddress) return true;
                SeenNode parent;
                if (!visited.TryGetValue(at, out parent) || IsButton(parent.Node)) return false;
                at = parent.Node.Parent;
            }
            return false;
        }
    }
}
