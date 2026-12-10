using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Linq;
using System.Threading;

namespace EU5Access {
    public sealed class MenuButtonStateNode {
        public ulong Address { get; set; }
        public ulong Vtable { get; set; }
        public ulong Parent { get; set; }
        public string Type { get; set; }
        public string Name { get; set; }
        public string Role { get; set; }
        public int ReadSize { get; set; }
        public uint WordD8 { get; set; }
        public List<WindowScalar> Scalars { get; set; }
    }
    public sealed class MenuButtonStateChange {
        public ulong Address { get; set; }
        public string Name { get; set; }
        public string Role { get; set; }
        public int Offset { get; set; }
        public string Kind { get; set; }
        public ulong A { get; set; }
        public ulong B { get; set; }
    }
    public sealed class MenuButtonStateSnapshot {
        public string Id { get; set; }
        public string BaselineId { get; set; }
        public string Phase { get; set; }
        public bool Usable { get; set; }
        public int Pid { get; set; }
        public long StartTicks { get; set; }
        public ulong Module { get; set; }
        public string Hash { get; set; }
        public ulong MenuAddress { get; set; }
        public List<MenuButtonStateNode> Nodes { get; set; }
        public List<MenuButtonStateChange> Changes { get; set; }
    }
    public static class MenuButtonStates {
        const string Area = "Stany przycisków menu — diagnostyka A/B";
        const int ParentOffset = 0xf0, ChildrenOffset = 0xf8, ChildCountOffset = 0x104;
        const int NameOffset = 0x198, MinRead = 0x1b0, MaxRead = 0x400;
        static readonly string[] TargetNames = { "single_player_button", "settings_button", "exit_button" };
        static readonly string[] TargetLabels = { "Nowa gra", "Ustawienia", "Wyjdź" };

        static MenuButtonStateSnapshot NewSnapshot(Process process, ulong module, string hash, string phase, string baselineId) {
            return new MenuButtonStateSnapshot { Id = Guid.NewGuid().ToString("N"), BaselineId = baselineId,
                Phase = phase, Pid = process.Id, StartTicks = process.StartTime.ToUniversalTime().Ticks,
                Module = module, Hash = hash, Nodes = new List<MenuButtonStateNode>(),
                Changes = new List<MenuButtonStateChange>() };
        }
        static void Fail(Report report, string reason) {
            report.Complete = false;
            report.Summary = "Nie uzyskano użytecznego pomiaru przycisków menu. " + reason;
            report.Notes.Add("Widoczność, aktywność, fokus i możliwość aktywacji pozostają nieustalone.");
        }
        static ulong ScalarRaw(byte[] bytes, WindowScalar scalar) {
            return scalar.Kind == "float-alpha" ? BitConverter.ToUInt32(bytes, scalar.Offset) : bytes[scalar.Offset];
        }
        static MenuButtonStateNode CaptureNode(MenuButtonStateNode expected, byte[] first, byte[] second,
            Func<ulong, int, byte[]> read, CancellationToken token, bool baseline) {
            int size = expected.ReadSize;
            if (first == null || second == null || first.Length != size || second.Length != size
                || size < MinRead || size > MaxRead
                || BitConverter.ToUInt64(first, 0) != expected.Vtable || BitConverter.ToUInt64(second, 0) != expected.Vtable
                || BitConverter.ToUInt64(first, ParentOffset) != expected.Parent || BitConverter.ToUInt64(second, ParentOffset) != expected.Parent
                || BitConverter.ToUInt64(first, ChildrenOffset) != BitConverter.ToUInt64(second, ChildrenOffset)
                || BitConverter.ToUInt32(first, ChildCountOffset) != BitConverter.ToUInt32(second, ChildCountOffset)
                || ObservedStrings.Read(first, NameOffset, read, token) != expected.Name
                || ObservedStrings.Read(second, NameOffset, read, token) != expected.Name)
                return null;
            uint d8 = BitConverter.ToUInt32(first, 0xd8);
            if (d8 != BitConverter.ToUInt32(second, 0xd8)) return null;
            List<WindowScalar> scalars;
            if (baseline) scalars = WindowVisibility.StableScalars(first, second, size);
            else {
                scalars = new List<WindowScalar>();
                foreach (var scalar in expected.Scalars) {
                    if (scalar.Offset < 0 || scalar.Offset + (scalar.Kind == "float-alpha" ? 4 : 1) > size
                        || (scalar.Kind != "float-alpha" && scalar.Kind != "u8-bit")) return null;
                    ulong a = ScalarRaw(first, scalar), b = ScalarRaw(second, scalar);
                    if (a != b) return null;
                    scalars.Add(new WindowScalar { Offset = scalar.Offset, Kind = scalar.Kind, Raw = a });
                }
            }
            return new MenuButtonStateNode { Address = expected.Address, Vtable = expected.Vtable,
                Parent = expected.Parent, Type = expected.Type, Name = expected.Name, Role = expected.Role,
                ReadSize = size, WordD8 = d8, Scalars = scalars };
        }
        static List<MenuButtonStateNode> Capture(IList<MenuButtonStateNode> planned,
            Func<ulong, int, byte[]> read, CancellationToken token, bool baseline) {
            var watch = Stopwatch.StartNew(); int calls = 0;
            Func<ulong, int, byte[]> bounded = (at, size) => {
                token.ThrowIfCancellationRequested();
                if (++calls > 240 || watch.Elapsed.TotalSeconds > 20 || size < 0 || size > MaxRead)
                    throw new InvalidOperationException("Przekroczono limit wąskiego pomiaru przycisków menu.");
                return read(at, size);
            };
            var first = new Dictionary<ulong, byte[]>();
            foreach (var node in planned) first.Add(node.Address, bounded(node.Address, node.ReadSize));
            if (token.WaitHandle.WaitOne(300)) token.ThrowIfCancellationRequested();
            var result = new List<MenuButtonStateNode>();
            foreach (var node in planned) {
                var captured = CaptureNode(node, first[node.Address], bounded(node.Address, node.ReadSize), bounded, token, baseline);
                if (captured == null) throw new InvalidOperationException("Niestabilny lub nieczytelny obiekt 0x"
                    + node.Address.ToString("X") + " (" + (node.Name ?? node.Role) + ").");
                result.Add(captured);
            }
            return result;
        }
        static bool WellFormed(MenuButtonStateSnapshot snapshot) {
            if (snapshot == null || !snapshot.Usable || snapshot.Nodes == null || snapshot.Nodes.Count < 5
                || snapshot.Nodes.Count > 7 || snapshot.Nodes.Select(n => n.Address).Distinct().Count() != snapshot.Nodes.Count)
                return false;
            var targets = snapshot.Nodes.Where(n => n.Role == "target").ToArray();
            return targets.Length == 3 && targets.Select(n => n.Name).Distinct().Count() == 3
                && targets.Select(n => n.Name).OrderBy(s => s).SequenceEqual(TargetNames.OrderBy(s => s))
                && targets.All(n => n.Type != null && n.Type.Contains("Button")
                    && snapshot.Nodes.Any(p => p.Address == n.Parent && (p.Role == "parent" || p.Role == "menu")))
                && snapshot.Nodes.Count(n => n.Role == "menu" && n.Address == snapshot.MenuAddress && n.Name == "mainmenu_panel") == 1
                && snapshot.Nodes.All(n => n.Scalars != null && n.ReadSize >= MinRead && n.ReadSize <= MaxRead);
        }
        public static void Before(Process process, ulong module, string hash,
            Dictionary<ulong, byte[]> chunks, Dictionary<ulong, string> classes,
            Func<ulong, int, byte[]> read, Report report, CancellationToken token) {
            report.Mode = "menu-button-state-A";
            var snapshot = NewSnapshot(process, module, hash, "A", null);
            report.MenuButtonStates = snapshot;
            if (hash != ObservedStrings.BuildHash || chunks == null || classes == null) {
                Fail(report, "Brak stabilnego skanu znanej wersji EU5."); return;
            }
            var menuReport = new Report();
            MenuButtons.Run(process, module, hash, chunks, classes, read, menuReport, token);
            if (!menuReport.Complete || menuReport.MenuButtons == null || !menuReport.MenuButtons.Usable) {
                Fail(report, "Nie odczytano pełnej gałęzi mainmenu_panel.");
                report.Notes.AddRange(menuReport.Notes); return;
            }
            var selected = new List<MenuButtonItem>();
            for (int i = 0; i < TargetNames.Length; i++) {
                var matches = menuReport.MenuButtons.Buttons.Where(b => b.Name == TargetNames[i]
                    && b.Type != null && b.Type.Contains("Button") && b.DescendantTexts.Contains(TargetLabels[i])).Take(2).ToArray();
                if (matches.Length != 1) {
                    var named = menuReport.MenuButtons.Buttons.Where(b => b.Name == TargetNames[i]).Take(3).ToArray();
                    Fail(report, "Nie znaleziono jednoznacznie: " + TargetLabels[i] + ". Kandydaci po nazwie: "
                        + named.Length + "; teksty: " + String.Join(" | ", named.Select(b => String.Join(", ", b.DescendantTexts))) + ".");
                    return;
                }
                selected.Add(matches[0]);
            }
            snapshot.MenuAddress = menuReport.MenuButtons.MenuAddress;
            var addresses = chunks.Keys.OrderBy(a => a).ToArray();
            var roles = new Dictionary<ulong, string>();
            foreach (var button in selected) roles.Add(button.Address, "target");
            foreach (var button in selected) {
                byte[] bytes = chunks[button.Address];
                ulong parent = BitConverter.ToUInt64(bytes, ParentOffset);
                if (!chunks.ContainsKey(parent)) { Fail(report, "Brak bezpośredniego rodzica przycisku " + button.Name + "."); return; }
                if (!roles.ContainsKey(parent)) roles.Add(parent, "parent");
            }
            if (!roles.ContainsKey(snapshot.MenuAddress)) roles.Add(snapshot.MenuAddress, "menu");
            else roles[snapshot.MenuAddress] = "menu";
            var planned = new List<MenuButtonStateNode>();
            foreach (var pair in roles) {
                byte[] bytes; string type;
                if (!chunks.TryGetValue(pair.Key, out bytes) || !classes.TryGetValue(pair.Key, out type) || bytes.Length < MinRead) {
                    Fail(report, "Brak stabilnego obiektu 0x" + pair.Key.ToString("X") + "."); return;
                }
                int index = Array.BinarySearch(addresses, pair.Key);
                ulong gap = index + 1 < addresses.Length ? addresses[index + 1] - pair.Key : MaxRead;
                int size = (int)Math.Min((ulong)MaxRead, gap) & ~7;
                if (size < MinRead) { Fail(report, "Za mały bezpieczny zakres przy 0x" + pair.Key.ToString("X") + "."); return; }
                planned.Add(new MenuButtonStateNode { Address = pair.Key, Vtable = BitConverter.ToUInt64(bytes, 0),
                    Parent = BitConverter.ToUInt64(bytes, ParentOffset), Type = type,
                    Name = ObservedStrings.Read(bytes, NameOffset, read, token), Role = pair.Value, ReadSize = size });
            }
            try { snapshot.Nodes = Capture(planned, read, token, true); }
            catch (InvalidOperationException ex) { Fail(report, ex.Message); return; }
            snapshot.Usable = true;
            if (!WellFormed(snapshot)) { snapshot.Usable = false; Fail(report, "Niepełna tożsamość przycisków lub rodziców."); return; }
            foreach (var node in snapshot.Nodes)
                report.Add(Area, node.Role + ": " + (node.Name ?? node.Type),
                    "Adres: 0x" + node.Address.ToString("X") + "; rodzic: 0x" + node.Parent.ToString("X")
                    + "; stabilne kandydaty skalarne: " + node.Scalars.Count
                    + "; u32 +0xD8: 0x" + node.WordD8.ToString("X8") + ". Brak interpretacji widoczności i aktywności.",
                    "menu_button_state_A_diagnostic");
            report.Summary = "Zapisano stan A " + snapshot.Nodes.Count + " obiektów: trzech podpisanych przycisków, ich rodziców i menu."
                + " Po potwierdzeniu otwarcia Ustawień wykonaj Ctrl+F7; prototyp nie otwiera okna.";
            report.Notes.Add("Stan menu podczas A wymaga niezależnego potwierdzenia. Dwa odczyty co najmniej 300 ms; bez surowych bloków pamięci i bez sterowania EU5.");
        }
        public static void Later(Process process, ulong module, string hash, MenuButtonStateSnapshot baseline,
            Func<ulong, int, byte[]> read, Report report, CancellationToken token) {
            report.Mode = "menu-button-state-B";
            var snapshot = NewSnapshot(process, module, hash, "B", baseline == null ? null : baseline.Id);
            report.MenuButtonStates = snapshot;
            if (!WellFormed(baseline) || baseline.Phase != "A" || baseline.Pid != process.Id
                || baseline.StartTicks != process.StartTime.ToUniversalTime().Ticks || baseline.Module != module
                || !String.Equals(baseline.Hash, hash, StringComparison.OrdinalIgnoreCase)) {
                Fail(report, "Brak zgodnego stanu A z tej samej sesji EU5."); return;
            }
            snapshot.MenuAddress = baseline.MenuAddress;
            try { snapshot.Nodes = Capture(baseline.Nodes, read, token, false); }
            catch (InvalidOperationException ex) { Fail(report, ex.Message); return; }
            snapshot.Usable = true;
            if (!WellFormed(snapshot)) { snapshot.Usable = false; Fail(report, "Nie utrzymano tożsamości badanych obiektów."); return; }
            snapshot.Changes = Compare(baseline, snapshot);
            foreach (var node in snapshot.Nodes) {
                var before = baseline.Nodes.Single(n => n.Address == node.Address);
                var changes = snapshot.Changes.Where(c => c.Address == node.Address).ToArray();
                string detail = "Adres: 0x" + node.Address.ToString("X") + "; u32 +0xD8: 0x" + before.WordD8.ToString("X8")
                    + " → 0x" + node.WordD8.ToString("X8") + "; zmienione kandydaty: " + changes.Length + ".";
                foreach (var change in changes.Take(20)) detail += Environment.NewLine + "+0x" + change.Offset.ToString("X")
                    + " (" + change.Kind + "): 0x" + change.A.ToString("X") + " → 0x" + change.B.ToString("X");
                if (changes.Length > 20) detail += Environment.NewLine + "Dalsze zmiany zapisano w JSON.";
                detail += Environment.NewLine + "Zmiana A/B koreluje z chwilami pomiaru, ale nie dowodzi widoczności ani aktywności.";
                report.Add(Area, node.Role + ": " + (node.Name ?? node.Type) + " — " + changes.Length + " zmian", detail,
                    "menu_button_state_AB_diagnostic");
            }
            report.Summary = "Porównano A/B tych samych " + snapshot.Nodes.Count + " obiektów menu: "
                + snapshot.Changes.Count + " zmienionych kandydatów skalarnych. Widoczność i aktywność nadal nieustalone.";
            report.Notes.Add("B odczytał zachowane adresy bez ponownego skanu. Stan ekranu w A i B wymaga niezależnego potwierdzenia."
                + " Pomiar obejmuje wybrane pola skalarne i +0xD8; brak zmiany nie wyklucza innego mechanizmu.");
        }
        public static List<MenuButtonStateChange> Compare(MenuButtonStateSnapshot a, MenuButtonStateSnapshot b) {
            var result = new List<MenuButtonStateChange>();
            foreach (var after in b.Nodes) {
                var before = a.Nodes.Single(n => n.Address == after.Address);
                if (before.WordD8 != after.WordD8)
                    result.Add(new MenuButtonStateChange { Address = after.Address, Name = after.Name, Role = after.Role,
                        Offset = 0xd8, Kind = "u32-focused", A = before.WordD8, B = after.WordD8 });
                var map = after.Scalars.ToDictionary(s => s.Kind + ":" + s.Offset);
                foreach (var old in before.Scalars) {
                    WindowScalar current;
                    if (!map.TryGetValue(old.Kind + ":" + old.Offset, out current))
                        throw new InvalidOperationException("Niepełny odczyt pól obiektu 0x" + after.Address.ToString("X") + ".");
                    if (old.Raw != current.Raw)
                        result.Add(new MenuButtonStateChange { Address = after.Address, Name = after.Name, Role = after.Role,
                            Offset = old.Offset, Kind = old.Kind, A = old.Raw, B = current.Raw });
                }
            }
            return result;
        }
    }
}
