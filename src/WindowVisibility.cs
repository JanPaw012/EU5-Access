using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Linq;
using System.Threading;

namespace EU5Access {
    // A bounded, read-only A/B/C experiment. These values are hypotheses about
    // presentation, never proof that a window was visible, focused, or clickable.
    public sealed class WindowScalar {
        public int Offset { get; set; }
        public string Kind { get; set; }
        public ulong Raw { get; set; }
    }
    public sealed class WindowVisibilityNode {
        public ulong Address { get; set; }
        public ulong Vtable { get; set; }
        public ulong Parent { get; set; }
        public string Type { get; set; }
        public string Name { get; set; }
        public string Role { get; set; }
        public int ReadSize { get; set; }
        public uint? WordD8 { get; set; }
        public List<WindowScalar> Scalars { get; set; }
    }
    public sealed class WindowVisibilitySnapshot {
        public string Id { get; set; }
        public string Subject { get; set; }
        public string BaselineId { get; set; }
        public string PreviousId { get; set; }
        public string Phase { get; set; }
        public bool Usable { get; set; }
        public int Pid { get; set; }
        public long StartTicks { get; set; }
        public ulong Module { get; set; }
        public string Hash { get; set; }
        public List<WindowVisibilityNode> Nodes { get; set; }
    }
    public sealed class WindowVisibilityCandidate {
        public int Offset { get; set; }
        public string Kind { get; set; }
        public ulong A { get; set; }
        public ulong B { get; set; }
        public ulong C { get; set; }
    }
    public static class WindowVisibility {
        const string Area = "Widoczność okien — diagnostyka A/B/C";
        const int ParentOffset = 0xf0, ChildrenOffset = 0xf8, ChildCountOffset = 0x104;
        const int NameOffset = 0x198, MaxRead = 0x400, MinRead = 0x1b0;
        const int StateWordOffset = 0xd8;
        public const string SettingsSubject = "settings", AchievementsSubject = "achievements";
        const string Settings = "jomini_settings_window", Login = "login_window", Achievements = "achievements_window";
        const string Menu = "mainmenu_panel", Layer = "windows_layer";

        static bool ValidSubject(string subject) { return subject == SettingsSubject || subject == AchievementsSubject; }
        static string[] WindowNames(string subject) {
            if (subject == SettingsSubject) return new[] { Settings, Login, Achievements };
            if (subject == AchievementsSubject) return new[] { Achievements, Settings, Login };
            throw new ArgumentException("Nieznane okno badane.", "subject");
        }
        static string DisplaySubject(string subject) {
            return subject == AchievementsSubject ? "Osiągnięcia" : "Ustawienia";
        }
        static string ModePrefix(string subject) {
            return subject == AchievementsSubject ? "achievements-visibility-" : "window-visibility-";
        }

        static bool SameSession(WindowVisibilitySnapshot a, int pid, long ticks, ulong module, string hash) {
            return a != null && a.Pid == pid && a.StartTicks == ticks && a.Module == module
                && String.Equals(a.Hash, hash, StringComparison.OrdinalIgnoreCase);
        }
        static WindowVisibilitySnapshot NewSnapshot(Process process, ulong module, string hash, string phase,
            string subject, string baselineId, string previousId) {
            return new WindowVisibilitySnapshot { Id = Guid.NewGuid().ToString("N"), Subject = subject, BaselineId = baselineId,
                PreviousId = previousId, Phase = phase, Usable = false, Pid = process.Id,
                StartTicks = process.StartTime.ToUniversalTime().Ticks, Module = module, Hash = hash,
                Nodes = new List<WindowVisibilityNode>() };
        }
        static void Fail(Report report, string reason) {
            report.Complete = false;
            report.Notes.Add(reason);
            report.Summary = "Nie zapisano użytecznego stanu porównania okien. " + reason
                + " Widoczność i modalność pozostają nieustalone.";
        }
        static SceneNode ExactlyOne(SceneTreeSnapshot scene, string name) {
            var matches = scene.Nodes.Where(n => n.Name == name).Take(2).ToArray();
            return matches.Length == 1 ? matches[0] : null;
        }
        static bool UnderRoot(SceneNode node, ulong root, Dictionary<ulong, SceneNode> map) {
            var seen = new HashSet<ulong>(); ulong at = node.Address;
            while (seen.Add(at)) {
                if (at == root) return true;
                SceneNode current;
                if (!map.TryGetValue(at, out current)) return false;
                at = current.Parent;
            }
            return false;
        }
        static bool Excluded(int offset, int size) {
            int end = offset + size;
            // Known vtable, relationship, child-array metadata and observed name.
            return offset < 8 || (offset < ChildrenOffset + 8 && end > ParentOffset)
                || (offset < ChildCountOffset + 4 && end > 0x100)
                || (offset < NameOffset + 0x20 && end > NameOffset);
        }
        static bool PlausibleFlagWord(uint bits) {
            int count = 0;
            while (bits != 0) { bits &= bits - 1; count++; if (count > 8) return false; }
            return true;
        }
        static bool LikelyPointer(ulong value) {
            return value >= 0x100000000 && value <= 0x7fffffffffff && value % 8 == 0
                && (value >> 32) >= 0x100 && (value & 0xffffffffUL) >= 0x10000;
        }
        static bool Alpha(uint bits) {
            float value = BitConverter.ToSingle(BitConverter.GetBytes(bits), 0);
            return !Single.IsNaN(value) && !Single.IsInfinity(value) && value >= 0f && value <= 1f
                && (value == 0f || value >= 0.001f);
        }
        static bool StableIdentity(byte[] a, byte[] b) {
            return a != null && b != null && a.Length >= MinRead && b.Length == a.Length
                && BitConverter.ToUInt64(a, 0) == BitConverter.ToUInt64(b, 0)
                && BitConverter.ToUInt64(a, ParentOffset) == BitConverter.ToUInt64(b, ParentOffset)
                && BitConverter.ToUInt64(a, ChildrenOffset) == BitConverter.ToUInt64(b, ChildrenOffset)
                && BitConverter.ToUInt32(a, ChildCountOffset) == BitConverter.ToUInt32(b, ChildCountOffset);
        }
        // Save narrowed scalar hypotheses; the focused +0xD8 word is captured separately.
        // No object byte array or text is serialized.
        public static List<WindowScalar> StableScalars(byte[] first, byte[] second, int length) {
            var scalars = new List<WindowScalar>();
            if (first == null || second == null || length < MinRead || first.Length < length || second.Length < length)
                return scalars;
            for (int word = 8; word + 4 <= length; word += 4) {
                if (Excluded(word, 4)) continue;
                uint a = BitConverter.ToUInt32(first, word), b = BitConverter.ToUInt32(second, word);
                ulong wholeA = BitConverter.ToUInt64(first, word & ~7);
                ulong wholeB = BitConverter.ToUInt64(second, word & ~7);
                if (!PlausibleFlagWord(a) || !PlausibleFlagWord(b)
                    || LikelyPointer(wholeA) || LikelyPointer(wholeB)) continue;
                for (int i = 0; i < 4; i++) {
                    int offset = word + i;
                    if (first[offset] == second[offset]) scalars.Add(new WindowScalar {
                        Offset = offset, Kind = "u8-bit", Raw = first[offset] });
                }
            }
            for (int offset = 8; offset + 4 <= length; offset += 4) {
                if (Excluded(offset, 4)) continue;
                int word = offset & ~7;
                ulong wa = BitConverter.ToUInt64(first, word), wb = BitConverter.ToUInt64(second, word);
                if (LikelyPointer(wa) || LikelyPointer(wb)) continue;
                uint a = BitConverter.ToUInt32(first, offset), b = BitConverter.ToUInt32(second, offset);
                if (a == b && Alpha(a)) scalars.Add(new WindowScalar {
                    Offset = offset, Kind = "float-alpha", Raw = a });
            }
            return scalars;
        }
        static WindowVisibilityNode ReadNode(WindowVisibilityNode expected, byte[] a, byte[] b,
            Func<ulong, int, byte[]> read, CancellationToken token) {
            if (a == null || b == null || a.Length != expected.ReadSize || b.Length != expected.ReadSize
                || !StableIdentity(a, b)
                || BitConverter.ToUInt64(a, 0) != expected.Vtable
                || BitConverter.ToUInt64(a, ParentOffset) != expected.Parent) return null;
            string nameA = ObservedStrings.Read(a, NameOffset, read, token);
            string nameB = ObservedStrings.Read(b, NameOffset, read, token);
            if (nameA != expected.Name || nameB != expected.Name) return null;
            uint? wordD8 = null;
            if (expected.Role == "target" || expected.Role == "control") {
                uint first = BitConverter.ToUInt32(a, StateWordOffset);
                uint second = BitConverter.ToUInt32(b, StateWordOffset);
                if (first != second)
                    throw new InvalidOperationException("Niestabilne słowo +0xD8 w " + expected.Name
                        + "; nie zapisano tej fazy pomiaru.");
                wordD8 = first;
            }
            return new WindowVisibilityNode { Address = expected.Address, Vtable = expected.Vtable,
                Parent = expected.Parent, Type = expected.Type, Name = expected.Name, Role = expected.Role,
                ReadSize = expected.ReadSize, WordD8 = wordD8, Scalars = StableScalars(a, b, expected.ReadSize) };
        }
        static List<WindowVisibilityNode> Capture(IList<WindowVisibilityNode> expected,
            Func<ulong, int, byte[]> read, Report report, CancellationToken token) {
            var watch = Stopwatch.StartNew(); int calls = 0;
            Func<ulong, int, byte[]> bounded = (at, size) => {
                token.ThrowIfCancellationRequested();
                if (++calls > 200 || watch.Elapsed.TotalSeconds > 15 || size < 0 || size > MaxRead)
                    throw new InvalidOperationException("Przekroczono limit pomiaru pięciu obiektów GUI.");
                return read(at, size);
            };
            var first = new Dictionary<ulong, byte[]>();
            var result = new List<WindowVisibilityNode>();
            try {
                foreach (var node in expected) first.Add(node.Address, bounded(node.Address, node.ReadSize));
                if (token.WaitHandle.WaitOne(300)) token.ThrowIfCancellationRequested();
                foreach (var node in expected) {
                    token.ThrowIfCancellationRequested();
                    var captured = ReadNode(node, first[node.Address], bounded(node.Address, node.ReadSize), bounded, token);
                    if (captured == null) {
                        report.Notes.Add("Niestabilna tożsamość lub nieczytelny obiekt " + node.Name
                            + " (0x" + node.Address.ToString("X") + ").");
                        return result;
                    }
                    result.Add(captured);
                }
            } catch (InvalidOperationException ex) {
                report.Notes.Add(ex.Message);
            }
            return result;
        }
        static bool WellFormed(IList<WindowVisibilityNode> nodes, string subject) {
            if (!ValidSubject(subject)) return false;
            if (nodes == null || nodes.Count != 5 || nodes.Any(n => n == null || n.Scalars == null
                || n.ReadSize < MinRead || n.ReadSize > MaxRead)) return false;
            var names = new HashSet<string>(nodes.Select(n => n.Name));
            string[] windowNames = WindowNames(subject);
            if (names.Count != 5 || !names.SetEquals(windowNames.Concat(new[] { Menu, Layer }))) return false;
            var target = nodes.Single(n => n.Name == windowNames[0]);
            var c1 = nodes.Single(n => n.Name == windowNames[1]);
            var c2 = nodes.Single(n => n.Name == windowNames[2]);
            var layer = nodes.Single(n => n.Name == Layer);
            return target.Role == "target" && c1.Role == "control" && c2.Role == "control"
                && target.Type == "CPdxGuiWindow" && c1.Type == target.Type && c2.Type == target.Type
                && target.Vtable == c1.Vtable && c1.Vtable == c2.Vtable
                && target.Parent == layer.Address && c1.Parent == layer.Address && c2.Parent == layer.Address
                && target.WordD8.HasValue && c1.WordD8.HasValue && c2.WordD8.HasValue
                && nodes.Select(n => n.Address).Distinct().Count() == 5;
        }
        static string HexD8(uint value) { return "0x" + value.ToString("X8"); }
        static string WordD8Values(WindowVisibilitySnapshot snapshot) {
            return String.Join(Environment.NewLine, WindowNames(snapshot.Subject).Select(name =>
                name + ": " + HexD8(snapshot.Nodes.Single(n => n.Name == name).WordD8.Value)));
        }
        static void AddWordD8Phase(Report report, WindowVisibilitySnapshot snapshot) {
            report.Add(Area, "Wąski odczyt u32 +0xD8 — " + snapshot.Phase,
                WordD8Values(snapshot) + Environment.NewLine
                + "Dwa odczyty tej fazy były zgodne. To wartości pola, nie potwierdzenie widoczności okien.",
                "window_visibility_d8_phase");
        }
        static string AddWordD8Comparison(Report report, WindowVisibilitySnapshot a,
            WindowVisibilitySnapshot b, WindowVisibilitySnapshot c) {
            string[] names = WindowNames(a.Subject);
            var target = new[] { a, b, c }.Select(s => s.Nodes.Single(n => n.Name == names[0]).WordD8.Value).ToArray();
            bool reversible = target[0] != target[1] && target[0] == target[2];
            int stableControls = 0;
            var lines = new List<string> {
                names[0] + ": " + String.Join(" → ", target.Select(HexD8))
                    + "; zmiana odwracalna: " + (reversible ? "tak" : "nie") + "."
            };
            foreach (string name in names.Skip(1)) {
                var values = new[] { a, b, c }.Select(s => s.Nodes.Single(n => n.Name == name).WordD8.Value).ToArray();
                bool stable = values[0] == values[1] && values[1] == values[2];
                if (stable) stableControls++;
                lines.Add(name + ": " + String.Join(" → ", values.Select(HexD8))
                    + "; stałe: " + (stable ? "tak" : "nie") + ".");
            }
            lines.Add("Kontrole stałe: " + stableControls + "/2. Wynik koreluje ze stanami podanymi przez użytkownika; nie dowodzi widoczności, zasłonięcia, modalności ani aktywności.");
            report.Add(Area, "Porównanie u32 +0xD8 — A/B/C", String.Join(Environment.NewLine, lines),
                "window_visibility_d8_comparison");
            return " Wąski pomiar +0xD8: " + (reversible ? "zmiana odwracalna" : "brak zmiany odwracalnej")
                + "; stałe kontrole " + stableControls + "/2. To diagnostyka, nie odczyt widoczności.";
        }
        public static void Before(Process process, ulong module, string hash, SceneTreeSnapshot scene,
            Dictionary<ulong, byte[]> chunks, Dictionary<ulong, string> classes,
            Func<ulong, int, byte[]> read, Report report, CancellationToken token, string subject = SettingsSubject) {
            if (!ValidSubject(subject)) throw new ArgumentException("Nieznane okno badane.", "subject");
            report.Mode = ModePrefix(subject) + "a";
            var snapshot = NewSnapshot(process, module, hash, "A", subject, null, null);
            report.WindowVisibility = snapshot;
            if (hash != ObservedStrings.BuildHash || scene == null || !scene.Complete
                || scene.Rejected != 0 || scene.MenuAnchors != 1 || scene.Nodes == null || scene.Root == 0) {
                Fail(report, "Brak pełnego drzewa menu dla znanej wersji EU5."); return;
            }
            var map = scene.Nodes.GroupBy(n => n.Address).ToDictionary(g => g.Key, g => g.First());
            if (map.Count != scene.Nodes.Count) { Fail(report, "Powtórzone adresy w drzewie sceny."); return; }
            var selected = WindowNames(subject).Concat(new[] { Menu, Layer })
                .Select(name => ExactlyOne(scene, name)).ToArray();
            if (selected.Any(n => n == null)) {
                Fail(report, "Nie znaleziono dokładnie jednego badanego okna, obu okien kontrolnych, menu i warstwy okien."); return;
            }
            var target = selected[0]; var c1 = selected[1]; var c2 = selected[2];
            var menu = selected[3]; var layer = selected[4];
            if (target.Type != "CPdxGuiWindow" || c1.Type != target.Type || c2.Type != target.Type
                || target.Vtable != c1.Vtable || c1.Vtable != c2.Vtable
                || target.Parent != layer.Address || c1.Parent != layer.Address || c2.Parent != layer.Address
                || !UnderRoot(layer, scene.Root, map) || !UnderRoot(menu, scene.Root, map)) {
                Fail(report, "Badane okno i kontrole nie należą do jednej potwierdzonej warstwy lub klasy."); return;
            }
            var addresses = chunks.Keys.OrderBy(a => a).ToArray();
            var planned = new List<WindowVisibilityNode>();
            string[] roles = { "target", "control", "control", "context", "context" };
            for (int i = 0; i < selected.Length; i++) {
                SceneNode n = selected[i]; byte[] original; string scannedType;
                if (!chunks.TryGetValue(n.Address, out original) || !classes.TryGetValue(n.Address, out scannedType)
                    || scannedType != n.Type || original.Length < MinRead
                    || BitConverter.ToUInt64(original, 0) != n.Vtable
                    || BitConverter.ToUInt64(original, ParentOffset) != n.Parent) {
                    Fail(report, "Skan i drzewo różnią się dla obiektu " + n.Name + "."); return;
                }
                int index = Array.BinarySearch(addresses, n.Address);
                ulong gap = index + 1 < addresses.Length ? addresses[index + 1] - n.Address : MaxRead;
                int size = (int)Math.Min((ulong)MaxRead, gap) & ~7;
                if (size < MinRead) { Fail(report, "Za mało miejsca na bezpieczny odczyt obiektu " + n.Name + "."); return; }
                planned.Add(new WindowVisibilityNode { Address = n.Address, Vtable = n.Vtable,
                    Parent = n.Parent, Type = n.Type, Name = n.Name, Role = roles[i], ReadSize = size });
            }
            int commonWindowSize = planned.Take(3).Min(n => n.ReadSize);
            foreach (var n in planned.Take(3)) n.ReadSize = commonWindowSize;
            var captured = Capture(planned, read, report, token);
            if (captured.Count != 5 || !WellFormed(captured, subject)) {
                Fail(report, "Nie utrzymano tożsamości pięciu wybranych obiektów w dwóch odczytach."); return;
            }
            snapshot.Nodes = captured; snapshot.Usable = true;
            AddWordD8Phase(report, snapshot);
            report.Summary = "Zapisano stan A pięciu podłączonych obiektów GUI dla: " + DisplaySubject(subject)
                + ". Stan ekranu wymaga potwierdzenia przez użytkownika. Po pewnym otwarciu badanego okna wykonaj pomiar B; sam odczyt nie otwiera okna.";
            report.Notes.Add("Odczytano dwa razy z odstępem co najmniej 300 ms: badane okno " + DisplaySubject(subject)
                + ", dwa okna kontrolne tej samej klasy, menu i warstwę okien."
                + " Wspólny rozmiar okien: 0x" + commonWindowSize.ToString("X")
                + ". Zapisano wąskie kandydaty skalarne oraz u32 +0xD8 trzech okien, niezależnie od filtra.");
            foreach (var node in captured) {
                report.Add(Area, "Stan A: " + node.Name,
                    "Rola: " + node.Role + "; klasa: " + node.Type + "; adres: 0x" + node.Address.ToString("X")
                    + "; rodzic: 0x" + node.Parent.ToString("X") + "; rozmiar odczytu: 0x" + node.ReadSize.ToString("X")
                    + "; zachowane pola u8: " + node.Scalars.Count(s => s.Kind == "u8-bit")
                    + "; float: " + node.Scalars.Count(s => s.Kind == "float-alpha") + "."
                    + Environment.NewLine + "To nie jest potwierdzenie widoczności.",
                    "window_visibility_a_sample");
            }
        }
        public static void Later(Process process, ulong module, string hash, WindowVisibilitySnapshot baseline,
            WindowVisibilitySnapshot priorB, string phase, Func<ulong, int, byte[]> read,
            Report report, CancellationToken token, string subject = SettingsSubject) {
            if (phase != "B" && phase != "C") throw new ArgumentException("Dozwolone fazy: B lub C.", "phase");
            if (!ValidSubject(subject)) throw new ArgumentException("Nieznane okno badane.", "subject");
            long ticks = process.StartTime.ToUniversalTime().Ticks;
            if (!SameSession(baseline, process.Id, ticks, module, hash) || !baseline.Usable
                || baseline.Phase != "A" || baseline.Subject != subject || !WellFormed(baseline.Nodes, subject))
                throw new InvalidOperationException("Brak zgodnego, użytecznego stanu A z tej sesji EU5.");
            if (phase == "B" && priorB != null) throw new InvalidOperationException("Faza B nie przyjmuje wcześniejszego stanu B.");
            if (phase == "C" && (!SameSession(priorB, process.Id, ticks, module, hash)
                || !priorB.Usable || priorB.Phase != "B" || priorB.BaselineId != baseline.Id
                || priorB.Subject != subject || !WellFormed(priorB.Nodes, subject)))
                throw new InvalidOperationException("Brak zgodnego, użytecznego stanu B dla fazy C.");
            report.Mode = ModePrefix(subject) + phase.ToLowerInvariant();
            var snapshot = NewSnapshot(process, module, hash, phase, subject, baseline.Id,
                phase == "C" ? priorB.Id : baseline.Id);
            report.WindowVisibility = snapshot;
            var captured = Capture(baseline.Nodes, read, report, token);
            if (captured.Count != 5 || !WellFormed(captured, subject)) {
                Fail(report, "Nie utrzymano tożsamości pięciu obiektów ze stanu A w fazie " + phase + "."); return;
            }
            snapshot.Nodes = captured; snapshot.Usable = true;
            AddWordD8Phase(report, snapshot);
            if (phase == "B") {
                report.Summary = "Zapisano stan B tych samych pięciu obiektów dla: " + DisplaySubject(subject)
                    + ". Po pewnym zamknięciu badanego okna wykonaj pomiar C."
                    + " Widoczność pozostaje nieustalona.";
                report.Notes.Add("Faza B czytała zachowane adresy bez ponownego skanu. Sama zmiana pól nie potwierdza otwarcia badanego okna.");
                return;
            }
            List<WindowVisibilityCandidate> candidates;
            try { candidates = FindCandidates(baseline, priorB, snapshot); }
            catch (InvalidOperationException ex) { Fail(report, ex.Message); snapshot.Usable = false; return; }
            foreach (var candidate in candidates.Take(64)) {
                string values = candidate.Kind == "float-alpha"
                    ? String.Format("{0:R} → {1:R} → {2:R}",
                        BitConverter.ToSingle(BitConverter.GetBytes((uint)candidate.A), 0),
                        BitConverter.ToSingle(BitConverter.GetBytes((uint)candidate.B), 0),
                        BitConverter.ToSingle(BitConverter.GetBytes((uint)candidate.C), 0))
                    : candidate.A + " → " + candidate.B + " → " + candidate.C;
                report.Add(Area, "Hipoteza " + candidate.Kind + " +0x" + candidate.Offset.ToString("X"),
                    "W badanym oknie " + DisplaySubject(subject) + ": A/B/C = " + values + ". Dwa okna kontrolne tej samej klasy bez zmian tego pola."
                    + Environment.NewLine + "To wyłącznie korelacja A=C≠B. Bez potwierdzenia stanów ekranu i powtórzenia nie jest to pole widoczności.",
                    "window_visibility_abc_hypothesis");
            }
            string focused = AddWordD8Comparison(report, baseline, priorB, snapshot);
            report.Summary = "Porównano A/B/C tych samych obiektów: " + candidates.Count
                + " hipotez pól zmieniających się tylko w B przy dwóch niezmiennych oknach kontrolnych."
                + focused + " Widoczność, modalność i aktywność nadal wymagają potwierdzenia.";
            foreach (string name in new[] { Menu, Layer }) {
                int comparable, changedAB, restored, changedAC;
                ContextChanges(baseline, priorB, snapshot, name, out comparable, out changedAB, out restored, out changedAC);
                report.Add(Area, "Kontekst: " + name,
                    "Porównywalne wąskie pola: " + comparable + "; zmiana A→B: " + changedAB
                    + "; A=C≠B: " + restored + "; różnica A→C: " + changedAC + "."
                    + Environment.NewLine + "Zmiany kontekstu nie potwierdzają widoczności ani zasłonięcia.",
                    "window_visibility_context_diagnostic");
            }
            report.Notes.Add("Uwzględniono tylko pojedynczy bit w bajcie 32-bitowego słowa z maksymalnie ośmioma ustawionymi bitami albo stabilną wartość float 0..1."
                + " Osobny odczyt całego u32 +0xD8 pomija ten filtr. Zapisano maksymalnie 64 ogólne hipotezy w obszarze diagnostyki. Bez surowych bloków pamięci.");
        }
        static void ContextChanges(WindowVisibilitySnapshot a, WindowVisibilitySnapshot b, WindowVisibilitySnapshot c,
            string name, out int comparable, out int changedAB, out int restored, out int changedAC) {
            var am = ScalarMap(a.Nodes.Single(n => n.Name == name));
            var bm = ScalarMap(b.Nodes.Single(n => n.Name == name));
            var cm = ScalarMap(c.Nodes.Single(n => n.Name == name));
            comparable = 0; changedAB = 0; restored = 0; changedAC = 0;
            foreach (var field in am) {
                WindowScalar vb, vc;
                if (!bm.TryGetValue(field.Key, out vb) || !cm.TryGetValue(field.Key, out vc)) continue;
                comparable++;
                if (field.Value.Raw != vb.Raw) changedAB++;
                if (field.Value.Raw != vb.Raw && field.Value.Raw == vc.Raw) restored++;
                if (field.Value.Raw != vc.Raw) changedAC++;
            }
        }
        static Dictionary<string, WindowScalar> ScalarMap(WindowVisibilityNode node) {
            var map = new Dictionary<string, WindowScalar>();
            foreach (var scalar in node.Scalars) {
                if (scalar == null || scalar.Offset < 8 || scalar.Offset >= node.ReadSize
                    || (scalar.Kind != "u8-bit" && scalar.Kind != "float-alpha")
                    || Excluded(scalar.Offset, scalar.Kind == "float-alpha" ? 4 : 1)
                    || (scalar.Kind == "float-alpha" && (scalar.Offset % 4 != 0
                        || scalar.Offset + 4 > node.ReadSize || scalar.Raw > UInt32.MaxValue || !Alpha((uint)scalar.Raw)))
                    || (scalar.Kind == "u8-bit" && scalar.Raw > Byte.MaxValue))
                    throw new InvalidOperationException("Uszkodzona lista pól skalarnych.");
                string key = scalar.Kind + ":" + scalar.Offset;
                if (map.ContainsKey(key)) throw new InvalidOperationException("Powtórzone pole skalarne.");
                map.Add(key, scalar);
            }
            return map;
        }
        static bool IdenticalNodes(WindowVisibilityNode a, WindowVisibilityNode b) {
            return a.Address == b.Address && a.Vtable == b.Vtable && a.Parent == b.Parent
                && a.Type == b.Type && a.Name == b.Name && a.Role == b.Role && a.ReadSize == b.ReadSize;
        }
        static bool OneBit(ulong a, ulong b) {
            ulong diff = a ^ b;
            return a <= 255 && b <= 255 && diff != 0 && (diff & (diff - 1)) == 0;
        }
        public static List<WindowVisibilityCandidate> FindCandidates(WindowVisibilitySnapshot a,
            WindowVisibilitySnapshot b, WindowVisibilitySnapshot c) {
            if (a == null || b == null || c == null || !a.Usable || !b.Usable || !c.Usable
                || !ValidSubject(a.Subject) || b.Subject != a.Subject || c.Subject != a.Subject
                || a.Phase != "A" || b.Phase != "B" || c.Phase != "C"
                || b.BaselineId != a.Id || c.BaselineId != a.Id || c.PreviousId != b.Id
                || !SameSession(a, b.Pid, b.StartTicks, b.Module, b.Hash)
                || !SameSession(a, c.Pid, c.StartTicks, c.Module, c.Hash)
                || !WellFormed(a.Nodes, a.Subject) || !WellFormed(b.Nodes, a.Subject) || !WellFormed(c.Nodes, a.Subject))
                throw new InvalidOperationException("Niezgodna tożsamość faz A/B/C.");
            var amap = a.Nodes.ToDictionary(n => n.Name);
            var bmap = b.Nodes.ToDictionary(n => n.Name);
            var cmap = c.Nodes.ToDictionary(n => n.Name);
            foreach (var name in amap.Keys) {
                if (!IdenticalNodes(amap[name], bmap[name]) || !IdenticalNodes(amap[name], cmap[name]))
                    throw new InvalidOperationException("Zmieniła się tożsamość obiektu " + name + ".");
                ScalarMap(amap[name]); ScalarMap(bmap[name]); ScalarMap(cmap[name]);
            }
            string[] names = WindowNames(a.Subject);
            var targetA = ScalarMap(amap[names[0]]); var targetB = ScalarMap(bmap[names[0]]); var targetC = ScalarMap(cmap[names[0]]);
            var controls = names.Skip(1).Select(name => new[] {
                ScalarMap(amap[name]), ScalarMap(bmap[name]), ScalarMap(cmap[name]) }).ToArray();
            var result = new List<WindowVisibilityCandidate>();
            foreach (var pair in targetA) {
                WindowScalar vb, vc;
                if (!targetB.TryGetValue(pair.Key, out vb) || !targetC.TryGetValue(pair.Key, out vc)
                    || pair.Value.Raw != vc.Raw || pair.Value.Raw == vb.Raw) continue;
                if (pair.Value.Kind == "u8-bit" && !OneBit(pair.Value.Raw, vb.Raw)) continue;
                if (pair.Value.Kind == "float-alpha"
                    && (!Alpha((uint)pair.Value.Raw) || !Alpha((uint)vb.Raw))) continue;
                bool controlsFixed = true;
                foreach (var control in controls) {
                    WindowScalar ca, cb, cc;
                    if (!control[0].TryGetValue(pair.Key, out ca)
                        || !control[1].TryGetValue(pair.Key, out cb)
                        || !control[2].TryGetValue(pair.Key, out cc)
                        || ca.Raw != cb.Raw || ca.Raw != cc.Raw) { controlsFixed = false; break; }
                }
                if (!controlsFixed) continue;
                result.Add(new WindowVisibilityCandidate { Offset = pair.Value.Offset, Kind = pair.Value.Kind,
                    A = pair.Value.Raw, B = vb.Raw, C = vc.Raw });
            }
            return result.OrderBy(r => r.Offset).ThenBy(r => r.Kind).ToList();
        }
    }
}
