using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;

namespace EU5Access {
    public static class SelfTest {
        static int count;
        static void Check(bool value, string name) { if (!value) throw new Exception("Test nieudany: " + name); count++; }
        static void Put(byte[] data, int offset, byte[] value) { Buffer.BlockCopy(value, 0, data, offset, value.Length); }
        static void U32(byte[] b, int p, uint n) { Put(b, p, BitConverter.GetBytes(n)); }
        static void U64(byte[] b, int p, ulong n) { Put(b, p, BitConverter.GetBytes(n)); }
        static void Sso(byte[] b, int p, string text) {
            byte[] value = Encoding.UTF8.GetBytes(text); Put(b, p, value); U64(b, p + 16, (ulong)value.Length); U64(b, p + 24, 15);
        }
        static byte[] FixturePe() {
            var b = new byte[0x800]; b[0] = (byte)'M'; b[1] = (byte)'Z'; U32(b, 60, 0x80);
            U32(b, 0x80, 0x4550); Put(b, 0x84, BitConverter.GetBytes((ushort)0x8664)); Put(b, 0x86, BitConverter.GetBytes((ushort)2));
            Put(b, 0x94, BitConverter.GetBytes((ushort)0xF0)); Put(b, 0x98, BitConverter.GetBytes((ushort)0x20b)); U64(b, 0xb0, 0x140000000); U32(b, 0xd0, 0x3000);
            int s = 0x188; Put(b, s, Encoding.ASCII.GetBytes(".text")); U32(b, s + 12, 0x1000); U32(b, s + 16, 0x200); U32(b, s + 20, 0x200); U32(b, s + 36, 0x60000020);
            s += 40; Put(b, s, Encoding.ASCII.GetBytes(".rdata")); U32(b, s + 12, 0x2000); U32(b, s + 16, 0x400); U32(b, s + 20, 0x400); U32(b, s + 36, 0x40000040);
            U32(b, 0x420, 1); U32(b, 0x42c, 0x2100); U32(b, 0x430, 0x2200); U32(b, 0x434, 0x2020);
            U64(b, 0x460, 0x140002020); U64(b, 0x468, 0x140001000);
            Put(b, 0x510, Encoding.ASCII.GetBytes(".?AVCPdxGuiWidget@@\0"));
            U32(b, 0x608, 1); U32(b, 0x60c, 0x2220); U32(b, 0x620, 0x2240); U32(b, 0x640, 0x2100);
            return b;
        }
        public static void Run(string output) {
            count = 0; var report = new Report { Mode = "self-test" };
            var fixture = FixturePe(); var pe = new PeImage(fixture);
            Check(pe.Widgets.Count == 1 && pe.Widgets[0x2068] == "CPdxGuiWidget", "RTTI: descriptor, inheritance, locator, primary vtable");
            var secondary = FixturePe(); U32(secondary, 0x424, 8); Check(new PeImage(secondary).Widgets.Count == 0, "exclude secondary base vtable");
            var badFunction = FixturePe(); U64(badFunction, 0x468, 0x140002100); Check(new PeImage(badFunction).Widgets.Count == 0, "vtable target must be executable");
            var badBase = FixturePe(); badBase[0x51a] = (byte)'X'; Check(new PeImage(badBase).Widgets.Count == 0, "reject unrelated base class");
            bool rejected = false; try { new PeImage(new byte[12]); } catch (InvalidDataException) { rejected = true; } Check(rejected, "truncated PE");
            rejected = false; var badRva = FixturePe(); U32(badRva, 0x430, 0xffffffff); Check(new PeImage(badRva).Widgets.Count == 0, "out of range hierarchy RVA");
            var bytes = new byte[0x100]; Sso(bytes, 8, "Zażółć");
            Check(Fields.ReadString(bytes, 8, (p, n) => null) == "Zażółć", "UTF8 SSO");
            U64(bytes, 8 + 16, 16); Check(Fields.ReadString(bytes, 8, (p, n) => null) == null, "invalid SSO length");
            bytes = new byte[64]; U64(bytes, 0, 0x100000); U64(bytes, 16, 16); U64(bytes, 24, 31);
            byte[] heap = Encoding.UTF8.GetBytes("0123456789abcdef\0");
            Check(Fields.ReadString(bytes, 0, (p, n) => p == 0x100000 && n == 17 ? heap : null) == "0123456789abcdef", "heap string");
            Check(Fields.ReadString(bytes, 0, (p, n) => null) == null, "unreadable pointer");
            heap[16] = 1; Check(Fields.ReadString(bytes, 0, (p, n) => heap) == null, "missing terminator");
            heap[16] = 0; heap[1] = 0xff; Check(Fields.ReadString(bytes, 0, (p, n) => heap) == null, "invalid UTF8");
            Check(Fields.ReadString(new byte[12], 0, (p, n) => null) == null, "short string object");
            Check(Corpus.Clean("#BOLD Ustawienia#!\\n  test") == "Ustawienia test", "markup and whitespace");
            var samples = new List<byte[]>(); var known = new HashSet<string>(new[] { "menu", "settings", "quit", "language" });
            foreach (string name in known) { var b = new byte[0x100]; Sso(b, 0x40, name); samples.Add(b); }
            Check(Fields.FindStringField(samples, known.Contains, (p, n) => null, -1, report, "fixture name", CancellationToken.None) == 0x40, "derive field using independent names");
            int at = 0; foreach (string name in known) Sso(samples[at++], 0x80, name);
            Check(Fields.FindStringField(samples, known.Contains, (p, n) => null, -1, report, "ambiguous", CancellationToken.None) == -1, "fail on ambiguous field");
            Check(Fields.FindStringField(samples.Take(2), known.Contains, (p, n) => null, -1, report, "insufficient", CancellationToken.None) == -1, "insufficient distinct evidence");
            var chunks = new Dictionary<ulong, byte[]>(); var arrays = new Dictionary<ulong, byte[]>();
            ulong root = 0x100000; chunks[root] = new byte[0x800]; var rootChildren = new byte[6 * 8];
            U64(chunks[root], 0x70, 0x900000); arrays[0x900000] = rootChildren;
            for (int family = 0; family < 6; family++) {
                ulong parent = 0x110000 + (ulong)family * 0x10000; var b = new byte[0x800]; chunks[parent] = b; U64(b, 0x40, root);
                U64(rootChildren, family * 8, parent); var children = new byte[32]; ulong listPtr = 0xa00000 + (ulong)family * 0x1000; arrays[listPtr] = children; U64(b, 0x70, listPtr);
                for (int child = 0; child < 4; child++) { ulong addr = parent + 0x1000 + (ulong)child * 0x1000; chunks[addr] = new byte[0x800]; U64(chunks[addr], 0x40, parent); U64(children, child * 8, addr); }
            }
            Func<ulong, int, byte[]> reader = (p, n) => arrays.ContainsKey(p) && arrays[p].Length == n ? arrays[p] : null;
            Check(Fields.FindParent(chunks, reader, report, CancellationToken.None) == 0x40, "reciprocal parent-child evidence");
            Check(Fields.FindParent(chunks, (p, n) => null, report, CancellationToken.None) == -1, "reject pointers without reciprocal evidence");
            IntPtr allocation = Marshal.AllocHGlobal(64);
            try {
                Marshal.WriteInt64(allocation, unchecked((long)0x1234567876543210));
                using (var memory = new ProcessMemory(Process.GetCurrentProcess().Id)) {
                    Check(BitConverter.ToUInt64(memory.Read((ulong)allocation.ToInt64(), 8), 0) == 0x1234567876543210, "real read-only process memory");
                    Check(memory.Read(1, 8) == null, "reject low pointer");
                    var scanReport = new Report();
                    var found = memory.Scan(new Dictionary<ulong, string> { { 0x1234567876543210, "fixture" } }, scanReport, CancellationToken.None, 8, 1024L * 1024 * 1024);
                    Check(found.ContainsKey((ulong)allocation.ToInt64()), "real MEM_PRIVATE scan finds allocated fixture");
                }
            } finally { Marshal.FreeHGlobal(allocation); }
            var stopped = new CancellationTokenSource(); stopped.Cancel(); bool cancelled = false;
            try { Fields.FindStringField(samples, known.Contains, (p, n) => null, -1, report, "cancel", stopped.Token); } catch (OperationCanceledException) { cancelled = true; }
            stopped.Dispose(); Check(cancelled, "cancellation");
            report.Add("Okna Windows", "Zażółć gęślą jaźń", "Tekst dialogu\r\nDrugi wiersz", "synthetic");
            string encoded = Reports.Serializer().Serialize(report); var decoded = Reports.Serializer().Deserialize<Report>(encoded);
            Check(decoded.Entries[0].Label == "Zażółć gęślą jaźń", "JSON Unicode roundtrip");
            Check(StringDiagnostics.Terminated(Encoding.UTF8.GetBytes("Zażółć\0"), 0, false) == "Zażółć", "diagnostic UTF8");
            Check(StringDiagnostics.Terminated(Encoding.Unicode.GetBytes("Tester sprzętu\0"), 0, true) == "Tester sprzętu", "diagnostic UTF16");
            Check(StringDiagnostics.Terminated(Encoding.UTF8.GetBytes("bez końca"), 0, false) == null, "diagnostic requires terminator");
            Check(StringDiagnostics.Terminated(new byte[] { 65, 66, 0xff, 0 }, 0, false) == null, "diagnostic rejects malformed UTF8");
            Check(StringDiagnostics.Terminated(new byte[] { 65, 0, 66, 0, 0, 0xd8, 0, 0 }, 0, true) == null, "diagnostic rejects malformed UTF16");
            var diagnosticCorpus = new Corpus(); diagnosticCorpus.Names["settings_button"] = "fixture.gui"; diagnosticCorpus.Texts.Add("Tester sprzętu");
            var objectBytes = new byte[0x800]; Put(objectBytes, 0x54, Encoding.UTF8.GetBytes("settings_button\0")); U64(objectBytes, 0x180, 0x900000);
            var pointed = new byte[512]; Put(pointed, 16, Encoding.Unicode.GetBytes("Tester sprzętu\0"));
            var diagnostic = new Report(); int pointerReads = 0;
            var diagnosticChunks = new Dictionary<ulong, byte[]> { { 0x200000, objectBytes } };
            var diagnosticClasses = new Dictionary<ulong, string> { { 0x200000, "CPdxGuiUberTextbox" } };
            StringDiagnostics.Run(diagnosticChunks, diagnosticClasses, diagnosticCorpus, (p, n) => { pointerReads++; return p == 0x900000 ? pointed : null; }, diagnostic, CancellationToken.None);
            Check(diagnostic.Entries.Any(e => e.Label == "Dopasowanie: settings_button" && e.Details.Contains("+0x54")), "diagnostic finds non-eight-aligned inline string");
            Check(diagnostic.Entries.Any(e => e.Label == "Dopasowanie: Tester sprzętu" && e.Details.Contains("wskaźnik +0x10 UTF-16LE")), "diagnostic finds pointer wrapper UTF16");
            Check(diagnostic.Entries.All(e => e.Evidence == "diagnostic_corpus_match_only"), "diagnostics never claim visible GUI fields");
            Check(pointerReads > 0 && pointerReads <= 20000, "diagnostic read budget");
            var emptyDiagnostic = new Report();
            StringDiagnostics.Run(diagnosticChunks, diagnosticClasses, new Corpus(), (p, n) => pointed, emptyDiagnostic, CancellationToken.None);
            Check(emptyDiagnostic.Entries.Count == 0, "no arbitrary memory strings in report");
            var diagnosticStop = new CancellationTokenSource(); diagnosticStop.Cancel(); cancelled = false;
            try { StringDiagnostics.Run(diagnosticChunks, diagnosticClasses, diagnosticCorpus, (p, n) => pointed, new Report(), diagnosticStop.Token); }
            catch (OperationCanceledException) { cancelled = true; }
            diagnosticStop.Dispose(); Check(cancelled, "diagnostic cancellation");
            string longText = "Tester sprzętu\n" + new string('a', 800) + " Zażółć gęślą jaźń";
            byte[] longBuffer = new byte[2048]; Put(longBuffer, 0, Encoding.UTF8.GetBytes(longText));
            ulong textStart = 0x90fff0;
            Func<ulong, int, byte[]> longReader = (p, n) => p >= textStart && p - textStart + (ulong)n <= (ulong)longBuffer.Length
                ? longBuffer.Skip((int)(p - textStart)).Take(n).ToArray() : null;
            Check(ObservedStrings.PointerText(textStart, longReader, CancellationToken.None) == longText, "long UTF8 text crossing page boundary");
            Check(ObservedStrings.PointerText(textStart, (p, n) => null, CancellationToken.None) == null, "unreadable experimental string");
            Check(ObservedStrings.PointerText(textStart, (p, n) => Enumerable.Repeat((byte)'a', n).ToArray(), CancellationToken.None) == null, "no silent truncation at 16 KiB");
            var shortField = new byte[32]; Put(shortField, 0, Encoding.UTF8.GetBytes("Ustawienia\0"));
            Check(ObservedStrings.Read(shortField, 0, (p, n) => null, CancellationToken.None) == "Ustawienia", "observed inline field");
            var pointerField = new byte[32]; U64(pointerField, 0, textStart);
            Check(ObservedStrings.Read(pointerField, 0, longReader, CancellationToken.None) == longText, "observed indirect field");
            Check(ObservedStrings.Decode(new byte[] { 65, 0xff }) == null, "observed malformed UTF8");
            Check(!ObservedStrings.Fits(0x100000, 0x3c8, new ulong[] { 0x100000, 0x100300 }), "skip field inside next object");
            var observedObject = new byte[0x800]; U64(observedObject, 0, 0x140000000); U64(observedObject, 0x3c8, textStart);
            Put(observedObject, 0x198, Encoding.UTF8.GetBytes("setting_title\0"));
            var observedCorpus = new Corpus(); observedCorpus.Names["setting_title"] = "fixture.gui";
            var observedChunks = new Dictionary<ulong, byte[]> { { 0x200000, observedObject } };
            var observedClasses = new Dictionary<ulong, string> { { 0x200000, "CPdxGuiUberTextbox" } };
            Func<ulong, int, byte[]> observedReader = (p, n) => p == 0x200000 ? observedObject.Take(n).ToArray() : longReader(p, n);
            var observedReport = new Report();
            Check(ObservedStrings.Run(ObservedStrings.BuildHash, observedChunks, observedClasses, observedCorpus, observedReader, observedReport, CancellationToken.None) == 1, "experimental extraction end to end");
            Check(observedReport.Entries.Any(e => e.Details.Contains(longText) && e.Evidence == "observed_offset_text_visibility_unknown"), "complete text with unknown visibility");
            var wrongBuildReport = new Report();
            Check(ObservedStrings.Run("different", observedChunks, observedClasses, observedCorpus, observedReader, wrongBuildReport, CancellationToken.None) == 0 && wrongBuildReport.Entries.Count == 0, "reject offsets for different executable");
            var changedObject = (byte[])observedObject.Clone(); U64(changedObject, 0x3c8, 0x12345678);
            Check(ObservedStrings.Run(ObservedStrings.BuildHash, observedChunks, observedClasses, observedCorpus, (p, n) => p == 0x200000 ? changedObject.Take(n).ToArray() : longReader(p, n), new Report(), CancellationToken.None) == 0, "reject field changed between reads");
            var va = new byte[0x198]; var vb = new byte[0x198]; va[0x100] = vb[0x100] = 8; vb[0x108] = 1;
            Check(Visibility.Stable(va, vb).ContainsKey("256") && !Visibility.Stable(va, vb).ContainsKey("264"), "visibility omits unstable bytes within phase");
            U64(va, 0x80, 0x123450000); U64(vb, 0x80, 0x123450000);
            Check(!Visibility.Stable(va, vb).ContainsKey("128"), "visibility omits pointer-like words");
            var before = new VisibilitySnapshot { Id = "fixture-A", Pid = 123, StartTicks = 999, Module = 0x140000000, Hash = "fixture", ParentOffset = 0xf0, Nodes = new List<VisibilityNode>() };
            before.Nodes.Add(new VisibilityNode { Address = 0x100000, Vtable = 0x140001000, Name = "dialog", Role = "dialog", StableBytes = new Dictionary<string, int> { { "256", 0 } } });
            before.Nodes.Add(new VisibilityNode { Address = 0x200000, Vtable = 0x140001000, Name = "control1", Role = "control", StableBytes = new Dictionary<string, int> { { "256", 0 } } });
            before.Nodes.Add(new VisibilityNode { Address = 0x300000, Vtable = 0x140001000, Name = "control2", Role = "control", StableBytes = new Dictionary<string, int> { { "256", 0 } } });
            var after = Reports.Serializer().Deserialize<VisibilitySnapshot>(Reports.Serializer().Serialize(before));
            after.Id = "fixture-B"; after.BaselineId = before.Id; after.Nodes[0].StableBytes["256"] = 8;
            var comparison = new Report(); Visibility.Compare(before, after, comparison);
            Check(comparison.Entries.Count == 1 && comparison.Entries[0].Label.Contains("kontrola bez zmian"), "stable change with two unchanged controls");
            Check(comparison.Entries[0].Evidence == "visibility_field_hypothesis", "no visibility classification from correlation");
            Check(!Visibility.SameSession(before, 123, 1000, before.Module, before.Hash), "PID reuse rejected by start time");
            Check(!Visibility.SameSession(before, 123, 999, before.Module, "different"), "different image rejected");
            after.StartTicks++; rejected = false;
            try { Visibility.Compare(before, after, new Report()); } catch (InvalidOperationException) { rejected = true; }
            Check(rejected, "compare rejects different session"); after.StartTicks--;
            after.Nodes[1].StableBytes["256"] = 8; comparison = new Report(); Visibility.Compare(before, after, comparison);
            Check(comparison.Entries.All(e => !e.Label.Contains("kontrola bez zmian")), "control changes invalidate corroboration");
            after.Nodes[0].Name = "reused"; comparison = new Report(); Visibility.Compare(before, after, comparison);
            Check(comparison.Entries.Count == 0 && !comparison.Complete, "reused object not classified as hidden");
            after.Nodes.RemoveAt(0); comparison = new Report(); Visibility.Compare(before, after, comparison);
            Check(comparison.Entries.Count == 0 && !comparison.Complete, "missing object is unknown not hidden");
            var snapshotReport = new Report { Visibility = before };
            Check(Reports.Serializer().Deserialize<Report>(Reports.Serializer().Serialize(snapshotReport)).Visibility.Nodes[0].StableBytes["256"] == 0, "snapshot JSON preserves scalar fields");
            rejected = false;
            try { Visibility.After(Probe.DefaultRoot, null, CancellationToken.None); } catch (InvalidOperationException) { rejected = true; }
            Check(rejected, "F7 without F6 rejected");
            var treeRoot = new byte[0x400]; U64(treeRoot, 0, 0x140001000); U64(treeRoot, 0xf8, 0x500000);
            Put(treeRoot, 0x198, Encoding.UTF8.GetBytes("_tools_dialog_\0"));
            var treeChild = new byte[0x400]; U64(treeChild, 0, 0x140002000); U64(treeChild, 0xf0, 0x100000);
            Put(treeChild, 0x3c8, Encoding.UTF8.GetBytes("OK\0"));
            var treeChunks = new Dictionary<ulong, byte[]> { { 0x100000, treeRoot }, { 0x200000, treeChild } };
            var treeClasses = new Dictionary<ulong, string> { { 0x100000, "CPdxGuiWidget" }, { 0x200000, "CPdxGuiUberTextbox" } };
            var childArray = BitConverter.GetBytes((ulong)0x200000);
            Func<ulong, int, byte[]> treeReader = (p, n) => p == 0x500000 ? childArray.Take(n).ToArray() : treeChunks.ContainsKey(p) ? treeChunks[p].Take(n).ToArray() : null;
            var treeReport = new Report(); var treeA = DialogTree.Read(treeChunks, treeClasses, treeReader, treeReport, CancellationToken.None);
            Check(treeA.Nodes.Count == 2 && treeA.Nodes[1].Text == "OK", "tree reciprocal child and text");
            Check(!treeReport.Complete && !treeA.Complete && treeReport.Entries.All(e => e.Evidence == "reciprocal_tree_partial_visibility_unknown"), "unknown vector length never claims complete visibility");
            childArray = BitConverter.GetBytes((ulong)0x300000);
            Check(DialogTree.Read(treeChunks, treeClasses, treeReader, new Report(), CancellationToken.None).Nodes.Count == 0, "reject inconsistent child array");
            childArray = BitConverter.GetBytes((ulong)0x200000);
            var stale = (byte[])treeChild.Clone(); U64(stale, 0, 0);
            Check(DialogTree.Read(treeChunks, treeClasses, (p, n) => p == 0x200000 ? stale.Take(n).ToArray() : treeReader(p, n), new Report(), CancellationToken.None).Nodes.Count == 1, "freed child rejected by vtable");
            var moved = (byte[])treeChild.Clone(); U64(moved, 0xf0, 0x300000);
            Check(DialogTree.Read(treeChunks, treeClasses, (p, n) => p == 0x200000 ? moved.Take(n).ToArray() : treeReader(p, n), new Report(), CancellationToken.None).Nodes.Count == 1, "changed parent rejected");
            int rootReads = 0;
            Check(DialogTree.Read(treeChunks, treeClasses, (p, n) => p == 0x100000 && ++rootReads >= 3 ? null : treeReader(p, n), new Report(), CancellationToken.None).Nodes.Count == 0, "lost ancestor removes dependent subtree");
            var emptyChunks = new Dictionary<ulong, byte[]> { { 0x100000, treeRoot } };
            var treeB = DialogTree.Read(emptyChunks, treeClasses, treeReader, new Report(), CancellationToken.None);
            comparison = new Report(); DialogTree.Compare(treeA, treeB, comparison);
            Check(comparison.Entries.Count == 1 && comparison.Entries[0].Evidence == "tree_not_refound", "missing child is not proof of deletion");
            var newChild = new VisibilityNode { Address = 0x300000, Parent = 0x100000, Vtable = 0x140002000, Text = "Nowy dialog" };
            treeB.Nodes.Add(newChild); comparison = new Report(); DialogTree.Compare(treeA, treeB, comparison);
            Check(comparison.Entries.Any(e => e.Evidence == "tree_new_observation" && e.Label.Contains("Nowy dialog")), "new dialog observation compared independently of old addresses");
            var treeRoundtrip = Reports.Serializer().Deserialize<DialogTreeSnapshot>(Reports.Serializer().Serialize(treeA));
            Check(treeRoundtrip.Nodes.Count == 2 && treeRoundtrip.Nodes[1].Text == "OK", "tree JSON roundtrip");
            var treeStop = new CancellationTokenSource(); treeStop.Cancel(); cancelled = false;
            try { DialogTree.Read(treeChunks, treeClasses, treeReader, new Report(), treeStop.Token); } catch (OperationCanceledException) { cancelled = true; }
            treeStop.Dispose(); Check(cancelled, "tree cancellation");
            var unrelated = (byte[])treeRoot.Clone(); unrelated[0x88]++;
            Check(DialogTree.SameStructure(treeRoot, unrelated, false), "unrelated scalar changes do not invalidate structure");
            unrelated[0xf8]++;
            Check(!DialogTree.SameStructure(treeRoot, unrelated, false), "child pointer changes still invalidate structure");
            int changingReads = 0;
            var fluctuatingTree = DialogTree.Read(treeChunks, treeClasses, (p, n) => {
                var fluctuatingBytes = treeReader(p, n); if (fluctuatingBytes != null && p == 0x100000) fluctuatingBytes[0x88] = (byte)++changingReads; return fluctuatingBytes;
            }, new Report(), CancellationToken.None);
            Check(fluctuatingTree.Nodes.Count == 2, "tree survives irrelevant changes across all validation passes");
            var failedBaseline = new Report { Visibility = new VisibilitySnapshot { DialogTree = new DialogTreeSnapshot { Nodes = new List<VisibilityNode>() } } };
            failedBaseline.Notes.Add("fixture rejection reason"); DialogTree.FinishBaseline(failedBaseline);
            var savedFailure = Reports.Serializer().Deserialize<Report>(Reports.Serializer().Serialize(failedBaseline));
            Check(!savedFailure.Visibility.UsableBaseline && savedFailure.Notes.Contains("fixture rejection reason") && savedFailure.Summary.Contains("nie wykonuj F7"), "failed baseline retains diagnostic report and blocks F7");
            failedBaseline.Visibility.DialogTree.Nodes.Add(new VisibilityNode { Name = "_tools_dialog_" }); DialogTree.FinishBaseline(failedBaseline);
            Check(!failedBaseline.Visibility.UsableBaseline, "container alone is not a tester baseline");
            failedBaseline.Visibility.DialogTree.Nodes.Add(new VisibilityNode { Text = "Tester sprzętu" }); DialogTree.FinishBaseline(failedBaseline);
            Check(failedBaseline.Visibility.UsableBaseline, "tester in validated tree permits baseline");
            var selectedRoot = treeA.Nodes[0];
            var testerTitle = new VisibilityNode { Address = 0x200000, Parent = selectedRoot.Address, Text = "Tester sprzętu" };
            var secondRoot = new VisibilityNode { Address = 0x300000, Name = "_tools_dialog_" };
            Check(DialogTree.RootFromTester(new[] { secondRoot, testerTitle, selectedRoot }) == selectedRoot, "select root from tester ancestry not name uniqueness");
            var secondTitle = new VisibilityNode { Address = 0x400000, Parent = secondRoot.Address, Text = "Hardware checker" };
            Check(DialogTree.RootFromTester(new[] { secondRoot, secondTitle, testerTitle, selectedRoot }) == null, "ambiguous tester roots rejected");
            Check(DialogTree.RootFromTester(new[] { new VisibilityNode { Address = 1, Parent = 1, Text = "Tester sprzętu" } }) == null, "cycle in tester ancestry terminates");
            treeChunks[0x300000] = (byte[])treeRoot.Clone(); treeClasses[0x300000] = "CPdxGuiWidget";
            var multipleRoots = DialogTree.Read(treeChunks, treeClasses, treeReader, new Report(), CancellationToken.None, selectedRoot);
            Check(multipleRoots.Nodes.Count == 2 && multipleRoots.Root.Address == selectedRoot.Address, "multiple named roots accept only validated selected subtree");
            Check(DialogTree.Read(treeChunks, treeClasses, treeReader, new Report(), CancellationToken.None).Nodes.Count == 0, "multiple roots without relationship remain ambiguous");
            var changedRootIdentity = new VisibilityNode { Address = selectedRoot.Address, Parent = selectedRoot.Parent, Vtable = selectedRoot.Vtable + 8 };
            Check(DialogTree.Read(treeChunks, treeClasses, treeReader, new Report(), CancellationToken.None, changedRootIdentity).Nodes.Count == 0, "changed root identity does not fall back to other named root");
            treeChunks.Remove(selectedRoot.Address);
            Check(DialogTree.Read(treeChunks, treeClasses, treeReader, new Report(), CancellationToken.None, selectedRoot).Nodes.Count == 0, "missing baseline root does not select replacement");
            Check(treeRoundtrip.Root != null && treeRoundtrip.Root.Address == selectedRoot.Address, "selected root identity survives JSON");
            var countFamilies = new List<ChildCountFamily>();
            var countChunks = new Dictionary<ulong, byte[]>(); var countClasses = new Dictionary<ulong, string>();
            var countArrays = new Dictionary<ulong, byte[]>();
            for (int i = 0; i < 12; i++) {
                int n = 1 + i % 4; ulong parentAddress = 0x1000000UL + (ulong)i * 0x10000;
                ulong arrayAddress = 0x3000000UL + (ulong)i * 0x10000;
                var parentBytes = new byte[0x800]; U64(parentBytes, 0, 0x140001000); U64(parentBytes, 0xf8, arrayAddress);
                U32(parentBytes, 0x100, 99); U32(parentBytes, 0x104, (uint)n);
                if (i == 0) Put(parentBytes, 0x198, Encoding.UTF8.GetBytes("_tools_dialog_\0"));
                countChunks[parentAddress] = parentBytes;
                countClasses[parentAddress] = i % 3 == 0 ? "CPdxGuiWidget" : i % 3 == 1 ? "CPdxGuiContainer" : "CPdxGuiWindow";
                var pointerBytes = new byte[n * 8];
                for (int j = 0; j < n; j++) {
                    ulong childAddress = parentAddress + 0x1000UL + (ulong)j * 0x100;
                    U64(pointerBytes, j * 8, childAddress);
                    var childBytes = new byte[0x800]; U64(childBytes, 0, 0x140002000); U64(childBytes, 0xf0, parentAddress);
                    countChunks[childAddress] = childBytes; countClasses[childAddress] = "CPdxGuiUberTextbox";
                }
                countArrays[arrayAddress] = pointerBytes;
                countFamilies.Add(new ChildCountFamily { Address = parentAddress, Type = countClasses[parentAddress],
                    ObservedChildren = n, Bytes = parentBytes, CheckBytes = (byte[])parentBytes.Clone() });
            }
            var countHypotheses = ChildCount.Find(countFamilies);
            Check(countHypotheses.Any(h => h.Offset == 0x104 && h.Kind == "u32-count"), "count hypothesis across varied reciprocal families");
            Check(countHypotheses.All(h => h.Offset == 0x104), "constant unrelated field not accepted as count");
            var countField = countHypotheses.Single(h => h.Offset == 0x104);
            Check(ChildCount.InterpretCount(countFamilies[0].Bytes, countFamilies[0].CheckBytes, countField) == 1, "validated field interpreted on nonempty family");
            var emptyCount = (byte[])countFamilies[0].Bytes.Clone(); U32(emptyCount, 0x104, 0);
            Check(ChildCount.InterpretCount(emptyCount, (byte[])emptyCount.Clone(), countField) == 0, "zero count requires stable calibrated field");
            Check(!ChildCount.InterpretCount(emptyCount, countFamilies[0].Bytes, countField).HasValue, "changing count is not interpreted");
            var vectorEndField = new ChildCountHypothesis { Offset = 0x100, Kind = "end-pointer" };
            var pointerLayout = (byte[])countFamilies[0].Bytes.Clone(); U64(pointerLayout, 0x100, 0x3000008);
            Check(ChildCount.InterpretCount(pointerLayout, (byte[])pointerLayout.Clone(), vectorEndField) == 1, "end pointer layout interpreted");
            U64(pointerLayout, 0x100, 0x3000003);
            Check(!ChildCount.InterpretCount(pointerLayout, pointerLayout, vectorEndField).HasValue, "unaligned end pointer rejected");
            var changedCount = (byte[])countFamilies[0].CheckBytes.Clone(); U32(changedCount, 0x104, 5); countFamilies[0].CheckBytes = changedCount;
            Check(!ChildCount.Find(countFamilies).Any(h => h.Offset == 0x104), "unstable candidate field rejected");
            countFamilies[0].CheckBytes = (byte[])countFamilies[0].Bytes.Clone();
            Check(ChildCount.Find(countFamilies.Take(7).ToList()).Count == 0, "insufficient independent families rejected");
            Func<ulong, int, byte[]> countReader = (p, n) => countChunks.ContainsKey(p) ? countChunks[p].Take(n).ToArray()
                : countArrays.ContainsKey(p) ? countArrays[p].Take(n).ToArray() : null;
            var countReport = new Report(); ChildCount.Run(countChunks, countClasses, countReader, countReport, CancellationToken.None);
            Check(countReport.Entries.Any(e => e.Evidence == "child_count_hypothesis" && e.Label.Contains("+0x104")), "end-to-end length diagnostic finds known field");
            Check(countReport.Entries.Any(e => e.Evidence == "child_count_container_diagnostic" && e.Details.Contains("Surowe u32 +0x104: 1")), "container preserves stable count observation");
            Check(!countReport.Complete && countReport.Summary.Contains("nie potwierdza widoczności"), "count diagnostic never claims visibility");
            var emptyContainer = new byte[0x800]; U64(emptyContainer, 0, 0x140001000);
            Put(emptyContainer, 0x198, Encoding.UTF8.GetBytes("_tools_dialog_\0"));
            countChunks[0x4000000UL] = emptyContainer; countClasses[0x4000000UL] = "CPdxGuiWidget";
            var zeroReport = new Report(); ChildCount.Run(countChunks, countClasses, countReader, zeroReport, CancellationToken.None);
            Check(zeroReport.Entries.Any(e => e.Evidence == "child_count_container_diagnostic" && e.Label.Contains("0x4000000")
                && e.Details.Contains("kandydat liczby: 0") && e.Details.Contains("brak niezależnego odczytu pustej tablicy")), "zero at calibrated field remains qualified candidate");
            U32(emptyContainer, 0x104, 1);
            var inconsistentReport = new Report(); ChildCount.Run(countChunks, countClasses, countReader, inconsistentReport, CancellationToken.None);
            Check(inconsistentReport.Entries.Any(e => e.Evidence == "child_count_container_diagnostic" && e.Label.Contains("0x4000000")
                && e.Details.Contains("pełna tablica niepotwierdzona")), "nonzero count without verified children remains unconfirmed");
            countChunks.Remove(0x4000000UL); countClasses.Remove(0x4000000UL);
            var invalidArrays = new Dictionary<ulong, byte[]>(countArrays);
            invalidArrays[0x3000000UL] = BitConverter.GetBytes(0x999999UL);
            var invalidReport = new Report(); ChildCount.Run(countChunks, countClasses,
                (p, n) => countChunks.ContainsKey(p) ? countChunks[p].Take(n).ToArray()
                    : invalidArrays.ContainsKey(p) ? invalidArrays[p].Take(n).ToArray() : null, invalidReport, CancellationToken.None);
            Check(invalidReport.Notes.Any(s => s.Contains("odrzucone: 1")), "reciprocal mismatch excluded from calibration");
            var countStop = new CancellationTokenSource(); countStop.Cancel(); cancelled = false;
            try { ChildCount.Run(countChunks, countClasses, countReader, new Report(), countStop.Token); }
            catch (OperationCanceledException) { cancelled = true; }
            countStop.Dispose(); Check(cancelled, "count diagnostic cancellation");
            ulong[] sceneAddresses = { 0x700000, 0x701000, 0x702000, 0x703000, 0x704000, 0x705000 };
            ulong[] sceneParents = { 0, 0x700000, 0x701000, 0x700000, 0x703000, 0x704000 };
            string[] sceneNames = { "_root_", "_layer_", "mainmenu_panel", "_tools_dialog_", "jomini_message", null };
            string[] sceneTypes = { "CPdxGuiWidget", "CPdxGuiWidget", "CPdxGuiWidget", "CPdxGuiWidget", "CPdxGuiWindow", "CPdxGuiUberTextbox" };
            ulong[][] sceneChildren = { new ulong[] { 0x701000, 0x703000 }, new ulong[] { 0x702000 }, new ulong[0],
                new ulong[] { 0x704000 }, new ulong[] { 0x705000 }, new ulong[0] };
            var sceneChunks = new Dictionary<ulong, byte[]>(); var sceneClasses = new Dictionary<ulong, string>();
            var sceneArrays = new Dictionary<ulong, byte[]>();
            for (int i = 0; i < sceneAddresses.Length; i++) {
                byte[] sceneBytes = new byte[0x800]; U64(sceneBytes, 0, 0x140001000UL + (ulong)i * 8);
                U64(sceneBytes, 0xf0, sceneParents[i]); U32(sceneBytes, 0x104, (uint)sceneChildren[i].Length);
                if (sceneNames[i] != null) Put(sceneBytes, 0x198, Encoding.UTF8.GetBytes(sceneNames[i] + "\0"));
                if (i == 5) Put(sceneBytes, 0x3c8, Encoding.UTF8.GetBytes("Logowanie na konto\0"));
                if (sceneChildren[i].Length > 0) {
                    ulong pointer = 0x900000UL + (ulong)i * 0x1000; U64(sceneBytes, 0xf8, pointer);
                    byte[] array = new byte[sceneChildren[i].Length * 8];
                    for (int j = 0; j < sceneChildren[i].Length; j++) U64(array, j * 8, sceneChildren[i][j]);
                    sceneArrays[pointer] = array;
                }
                sceneChunks[sceneAddresses[i]] = sceneBytes; sceneClasses[sceneAddresses[i]] = sceneTypes[i];
            }
            Func<ulong, int, byte[]> sceneReader = (p, n) => sceneChunks.ContainsKey(p) ? sceneChunks[p].Take(n).ToArray()
                : sceneArrays.ContainsKey(p) ? sceneArrays[p].Take(n).ToArray() : null;
            var sceneReport = new Report();
            Check(SceneTree.SelectRoot(sceneChunks, sceneReader, sceneReport, CancellationToken.None) == 0x700000, "menu ancestry selects main root");
            var scene = SceneTree.Read(sceneChunks, sceneClasses, sceneReader, sceneReport, CancellationToken.None);
            Check(scene.Complete && scene.Nodes.Count == 6 && scene.MenuAnchors == 1, "root traversal validates complete synthetic scene");
            Check(scene.Nodes.Any(n => n.Name == "_tools_dialog_" && n.Parent == 0x700000 && n.Depth == 1), "dialog and menu layer are root siblings");
            Check(sceneReport.Entries.Any(e => e.Label == "jomini_message" && e.Details.Contains("_root_ / _tools_dialog_ / jomini_message")), "window report keeps ancestor path");
            Check(sceneReport.Entries.All(e => e.Evidence == "root_tree_connected_visibility_unknown"), "connected tree never claims visibility");
            Check(Reports.Serializer().Deserialize<Report>(Reports.Serializer().Serialize(sceneReport)).SceneTree.Nodes.Count == 6, "scene snapshot JSON roundtrip");
            U64(sceneChunks[0x702000], 0xf8, 0xa00000); // An empty vector may retain allocation.
            Check(SceneTree.Read(sceneChunks, sceneClasses, sceneReader, new Report(), CancellationToken.None).Complete, "zero count accepts retained array pointer");
            U32(sceneChunks[0x700000], 0x104, 1);
            var shortRoot = SceneTree.Read(sceneChunks, sceneClasses, sceneReader, new Report(), CancellationToken.None);
            Check(!shortRoot.Complete && shortRoot.Rejected > 0 && shortRoot.Nodes.All(n => n.Name != "_tools_dialog_"), "count shorter than reciprocal scan marks tree partial");
            U32(sceneChunks[0x700000], 0x104, 2);
            var missingScene = new Dictionary<ulong, byte[]>(sceneChunks); missingScene.Remove(0x704000);
            var missingSceneReport = new Report();
            var missingTree = SceneTree.Read(missingScene, sceneClasses, sceneReader, missingSceneReport, CancellationToken.None);
            Check(!missingTree.Complete && missingSceneReport.Notes.Any(s => s.Contains("Brak wzajemnie zgodnego dziecka")), "missing scanned child rejected without hiding whole tree");
            var secondRootBytes = new byte[0x800]; U64(secondRootBytes, 0, 0x140009000);
            Put(secondRootBytes, 0x198, Encoding.UTF8.GetBytes("_root_\0")); U64(secondRootBytes, 0xf8, 0x990000); U32(secondRootBytes, 0x104, 1);
            var secondMenuBytes = new byte[0x800]; U64(secondMenuBytes, 0, 0x140009008); U64(secondMenuBytes, 0xf0, 0x710000);
            Put(secondMenuBytes, 0x198, Encoding.UTF8.GetBytes("mainmenu_panel\0"));
            sceneChunks[0x710000] = secondRootBytes; sceneChunks[0x711000] = secondMenuBytes;
            sceneClasses[0x710000] = sceneClasses[0x711000] = "CPdxGuiWidget";
            sceneArrays[0x990000] = BitConverter.GetBytes(0x711000UL);
            Check(SceneTree.SelectRoot(sceneChunks, sceneReader, new Report(), CancellationToken.None) == 0, "ambiguous menu roots rejected");
            sceneChunks.Remove(0x710000); sceneChunks.Remove(0x711000); sceneClasses.Remove(0x710000); sceneClasses.Remove(0x711000); sceneArrays.Remove(0x990000);
            int sceneReadCount = 0;
            var unstableScene = SceneTree.Read(sceneChunks, sceneClasses, (p, n) => {
                var data = sceneReader(p, n);
                if (p == 0x702000 && n == 0x400 && data != null && ++sceneReadCount == 2) U32(data, 0x104, 5);
                return data;
            }, new Report(), CancellationToken.None);
            Check(!unstableScene.Complete && unstableScene.MenuAnchors == 0, "unstable menu count blocks connected menu claim");
            var sceneStop = new CancellationTokenSource(); sceneStop.Cancel(); cancelled = false;
            try { SceneTree.Read(sceneChunks, sceneClasses, sceneReader, new Report(), sceneStop.Token); }
            catch (OperationCanceledException) { cancelled = true; }
            sceneStop.Dispose(); Check(cancelled, "scene tree cancellation");
            var visibilityBytesA = new byte[0x300]; var visibilityBytesB = new byte[0x300];
            U32(visibilityBytesA, 0x108, 0x3f800000); U32(visibilityBytesB, 0x108, 0x3f800000);
            U32(visibilityBytesA, 0x104, 5); U32(visibilityBytesB, 0x104, 5);
            var visibilityFields = WindowVisibility.StableScalars(visibilityBytesA, visibilityBytesB, 0x300);
            Check(visibilityFields.Any(s => s.Kind == "float-alpha" && s.Offset == 0x108 && s.Raw == 0x3f800000), "window visibility retains float beside child count");
            Check(!visibilityFields.Any(s => s.Offset == 0x104), "window visibility excludes child count metadata");
            U32(visibilityBytesA, 0xd4, 8); U32(visibilityBytesB, 0xd4, 8);
            U64(visibilityBytesA, 0x80, 0x3438348D200); U64(visibilityBytesB, 0x80, 0x3438348D200);
            visibilityFields = WindowVisibility.StableScalars(visibilityBytesA, visibilityBytesB, 0x300);
            Check(visibilityFields.Any(s => s.Kind == "u8-bit" && s.Offset == 0xd4 && s.Raw == 8),
                "window visibility retains flag in upper half of eight-byte word");
            Check(!visibilityFields.Any(s => s.Offset >= 0x80 && s.Offset < 0x88),
                "window visibility excludes likely address word");
            visibilityBytesB[0xd0] = 8;
            Check(!WindowVisibility.StableScalars(visibilityBytesA, visibilityBytesB, 0x300).Any(s => s.Kind == "u8-bit" && s.Offset == 0xd0), "window visibility excludes unstable within-phase bit");
            var windowA = new WindowVisibilitySnapshot { Id = "A", Subject = WindowVisibility.SettingsSubject,
                Phase = "A", Usable = true, Pid = 42, StartTicks = 1000,
                Module = 0x140000000, Hash = "fixture", Nodes = new List<WindowVisibilityNode>() };
            foreach (string windowName in new[] { "jomini_settings_window", "login_window", "achievements_window" }) {
                windowA.Nodes.Add(new WindowVisibilityNode { Address = (ulong)(0x100000 + windowA.Nodes.Count * 0x1000),
                    Parent = 0x500000, Vtable = 0x140001000, Type = "CPdxGuiWindow", Name = windowName,
                    Role = windowName == "jomini_settings_window" ? "target" : "control", ReadSize = 0x300, WordD8 = 0x4018,
                    Scalars = new List<WindowScalar> { new WindowScalar { Offset = 0xd0, Kind = "u8-bit", Raw = 0 },
                        new WindowScalar { Offset = 0x108, Kind = "float-alpha", Raw = 0 } } });
            }
            windowA.Nodes.Add(new WindowVisibilityNode { Address = 0x400000, Parent = 0x600000, Vtable = 0x140002000,
                Type = "CPdxGuiWidget", Name = "mainmenu_panel", Role = "context", ReadSize = 0x300, Scalars = new List<WindowScalar>() });
            windowA.Nodes.Add(new WindowVisibilityNode { Address = 0x500000, Parent = 0x600000, Vtable = 0x140002000,
                Type = "CPdxGuiWidget", Name = "windows_layer", Role = "context", ReadSize = 0x300, Scalars = new List<WindowScalar>() });
            var windowB = Reports.Serializer().Deserialize<WindowVisibilitySnapshot>(Reports.Serializer().Serialize(windowA));
            windowB.Id = "B"; windowB.Phase = "B"; windowB.BaselineId = "A"; windowB.PreviousId = "A";
            windowB.Nodes[0].WordD8 = 0x4000;
            windowB.Nodes[0].Scalars[0].Raw = 8; windowB.Nodes[0].Scalars[1].Raw = 0x3f800000;
            var windowC = Reports.Serializer().Deserialize<WindowVisibilitySnapshot>(Reports.Serializer().Serialize(windowA));
            windowC.Id = "C"; windowC.Phase = "C"; windowC.BaselineId = "A"; windowC.PreviousId = "B";
            var abc = WindowVisibility.FindCandidates(windowA, windowB, windowC);
            Check(abc.Count == 2 && abc.Any(s => s.Kind == "u8-bit" && s.Offset == 0xd0)
                && abc.Any(s => s.Kind == "float-alpha" && s.Offset == 0x108), "reversible window fields with same-class controls");
            windowB.Nodes[1].Scalars[0].Raw = 8;
            Check(WindowVisibility.FindCandidates(windowA, windowB, windowC).Count == 1, "changed control removes flag hypothesis");
            windowB.Nodes[1].Scalars[0].Raw = 0; windowB.Nodes[0].Scalars[0].Raw = 3;
            Check(WindowVisibility.FindCandidates(windowA, windowB, windowC).Count == 1, "multi-bit change is not a flag hypothesis");
            windowB.Nodes[0].Scalars[0].Raw = 8; windowC.Nodes[0].Address++;
            rejected = false; try { WindowVisibility.FindCandidates(windowA, windowB, windowC); }
            catch (InvalidOperationException) { rejected = true; }
            Check(rejected, "window identity change rejects A/B/C");
            windowC.Nodes[0].Address--; windowB.StartTicks++;
            rejected = false; try { WindowVisibility.FindCandidates(windowA, windowB, windowC); }
            catch (InvalidOperationException) { rejected = true; }
            Check(rejected, "window process restart rejects A/B/C");
            windowB.StartTicks--;
            var visibilityRoundtrip = Reports.Serializer().Deserialize<Report>(Reports.Serializer().Serialize(new Report { WindowVisibility = windowA }));
            Check(visibilityRoundtrip.WindowVisibility.Subject == WindowVisibility.SettingsSubject
                && visibilityRoundtrip.WindowVisibility.Nodes.Count == 5 && visibilityRoundtrip.WindowVisibility.Nodes[0].Scalars.Count == 2
                && visibilityRoundtrip.WindowVisibility.Nodes[0].WordD8 == 0x4018,
                "window visibility snapshot JSON roundtrip");
            var windowAddresses = new ulong[] { 0x700000, 0x701000, 0x702000, 0x703000, 0x704000, 0x705000 };
            var windowNames = new[] { "_root_", "windows_layer", "mainmenu_panel", "jomini_settings_window", "login_window", "achievements_window" };
            var windowParents = new ulong[] { 0, 0x700000, 0x700000, 0x701000, 0x701000, 0x701000 };
            var windowScene = new SceneTreeSnapshot { Root = 0x700000, Complete = true, MenuAnchors = 1, Nodes = new List<SceneNode>() };
            var windowChunks = new Dictionary<ulong, byte[]>(); var windowClasses = new Dictionary<ulong, string>();
            var windowStrings = new Dictionary<ulong, byte[]>();
            var windowArrays = new Dictionary<ulong, byte[]>();
            for (int i = 0; i < windowAddresses.Length; i++) {
                string type = i >= 3 ? "CPdxGuiWindow" : "CPdxGuiWidget";
                ulong vtable = i >= 3 ? 0x140001000UL : 0x140002000UL;
                windowScene.Nodes.Add(new SceneNode { Address = windowAddresses[i], Parent = windowParents[i], Vtable = vtable,
                    Type = type, Name = windowNames[i] });
                var data = new byte[0x800]; U64(data, 0, vtable); U64(data, 0xf0, windowParents[i]);
                if (windowNames[i].Length < 16) Put(data, 0x198, Encoding.UTF8.GetBytes(windowNames[i] + "\0"));
                else {
                    ulong pointer = 0x900000UL + (ulong)i * 0x1000; U64(data, 0x198, pointer);
                    var textBuffer = new byte[256]; Put(textBuffer, 0, Encoding.UTF8.GetBytes(windowNames[i] + "\0"));
                    windowStrings.Add(pointer, textBuffer);
                }
                windowChunks.Add(windowAddresses[i], data); windowClasses.Add(windowAddresses[i], type);
            }
            U32(windowChunks[0x703000], 0xd8, 0x4018);
            U64(windowChunks[0x704000], 0xd8, 0x0000012300014018UL);
            U32(windowChunks[0x705000], 0xd8, 0x24018);
            var windowChildren = new byte[24];
            U64(windowChildren, 0, 0x703000); U64(windowChildren, 8, 0x704000); U64(windowChildren, 16, 0x705000);
            windowArrays.Add(0xa00000, windowChildren);
            U64(windowChunks[0x701000], 0xf8, 0xa00000); U32(windowChunks[0x701000], 0x104, 3);
            windowScene.Nodes.Single(n => n.Name == "windows_layer").ChildCount = 3;
            windowScene.Nodes.Single(n => n.Name == "windows_layer").ChildrenVerified = true;
            Func<ulong, int, byte[]> windowRead = (p, n) => windowChunks.ContainsKey(p) ? windowChunks[p].Take(n).ToArray()
                : windowStrings.ContainsKey(p) ? windowStrings[p].Take(n).ToArray()
                : windowArrays.ContainsKey(p) ? windowArrays[p].Take(n).ToArray() : null;
            var windowBeforeReport = new Report();
            using (var self = Process.GetCurrentProcess()) {
                WindowVisibility.Before(self, 0x140000000, ObservedStrings.BuildHash, windowScene, windowChunks,
                    windowClasses, windowRead, windowBeforeReport, CancellationToken.None);
                Check(windowBeforeReport.WindowVisibility != null && windowBeforeReport.WindowVisibility.Usable
                    && windowBeforeReport.WindowVisibility.Nodes.Count == 5 && windowBeforeReport.Complete,
                    "window A captures five stable same-class and context objects: " + windowBeforeReport.Summary
                    + " / " + String.Join(" | ", windowBeforeReport.Notes));
                Check(windowBeforeReport.WindowVisibility.Nodes[1].WordD8 == 0x14018
                    && !windowBeforeReport.WindowVisibility.Nodes[1].Scalars.Any(s => s.Offset == 0xd8),
                    "focused D8 read survives scalar pointer-like filter in control");
                U32(windowChunks[0x703000], 0xd0, 8); U32(windowChunks[0x703000], 0x108, 0x3f800000);
                U32(windowChunks[0x703000], 0xd8, 0x4000);
                var windowBReport = new Report();
                WindowVisibility.Later(self, 0x140000000, ObservedStrings.BuildHash, windowBeforeReport.WindowVisibility,
                    null, "B", windowRead, windowBReport, CancellationToken.None);
                Check(windowBReport.WindowVisibility != null && windowBReport.WindowVisibility.Usable && windowBReport.Complete,
                    "window B rereads same stable objects");
                U32(windowChunks[0x703000], 0xd0, 0); U32(windowChunks[0x703000], 0x108, 0);
                U32(windowChunks[0x703000], 0xd8, 0x4018);
                var windowCReport = new Report();
                WindowVisibility.Later(self, 0x140000000, ObservedStrings.BuildHash, windowBeforeReport.WindowVisibility,
                    windowBReport.WindowVisibility, "C", windowRead, windowCReport, CancellationToken.None);
                Check(windowCReport.Complete && windowCReport.Entries.Any(e => e.Evidence == "window_visibility_abc_hypothesis"
                    && e.Label.Contains("+0xD0")), "window C records reversible hypothesis, not visibility classification");
                Check(windowCReport.Entries.Any(e => e.Evidence == "window_visibility_d8_comparison"
                    && e.Details.Contains("0x00004018 → 0x00004000 → 0x00004018")
                    && e.Details.Contains("Kontrole stałe: 2/2")),
                    "focused D8 comparison records multi-bit reversal and both controls");
                int inconsistentD8Reads = 0;
                Func<ulong, int, byte[]> inconsistentD8 = (p, n) => {
                    var data = windowRead(p, n);
                    if (p == 0x703000 && n >= 0xdc && ++inconsistentD8Reads == 2) U32(data, 0xd8, 0x4000);
                    return data;
                };
                var unstableD8Report = new Report();
                WindowVisibility.Before(self, 0x140000000, ObservedStrings.BuildHash, windowScene, windowChunks,
                    windowClasses, inconsistentD8, unstableD8Report, CancellationToken.None);
                Check(!unstableD8Report.Complete && !unstableD8Report.WindowVisibility.Usable
                    && unstableD8Report.Notes.Any(n => n.Contains("Niestabilne słowo +0xD8")),
                    "unstable focused D8 read does not create baseline");
                rejected = false;
                try { WindowVisibility.Later(self, 0x140000001, ObservedStrings.BuildHash, windowBeforeReport.WindowVisibility,
                    null, "B", windowRead, new Report(), CancellationToken.None); }
                catch (InvalidOperationException) { rejected = true; }
                Check(rejected, "window B rejects changed process module");
                var achievementsA = new Report();
                WindowVisibility.Before(self, 0x140000000, ObservedStrings.BuildHash, windowScene, windowChunks,
                    windowClasses, windowRead, achievementsA, CancellationToken.None, WindowVisibility.AchievementsSubject);
                Check(achievementsA.Complete && achievementsA.WindowVisibility.Usable
                    && achievementsA.WindowVisibility.Subject == WindowVisibility.AchievementsSubject
                    && achievementsA.WindowVisibility.Nodes.Single(n => n.Name == "achievements_window").Role == "target"
                    && achievementsA.WindowVisibility.Nodes.Single(n => n.Name == "jomini_settings_window").Role == "control",
                    "achievements baseline selects target and same-class controls");
                U32(windowChunks[0x705000], 0xd8, 0x24000);
                var achievementsB = new Report();
                WindowVisibility.Later(self, 0x140000000, ObservedStrings.BuildHash, achievementsA.WindowVisibility,
                    null, "B", windowRead, achievementsB, CancellationToken.None, WindowVisibility.AchievementsSubject);
                U32(windowChunks[0x705000], 0xd8, 0x24018);
                var achievementsC = new Report();
                WindowVisibility.Later(self, 0x140000000, ObservedStrings.BuildHash, achievementsA.WindowVisibility,
                    achievementsB.WindowVisibility, "C", windowRead, achievementsC, CancellationToken.None,
                    WindowVisibility.AchievementsSubject);
                Check(achievementsB.Complete && achievementsC.Complete
                    && achievementsC.Entries.Any(e => e.Evidence == "window_visibility_d8_comparison"
                        && e.Details.Contains("achievements_window: 0x00024018 → 0x00024000 → 0x00024018")
                        && e.Details.Contains("Kontrole stałe: 2/2")),
                    "achievements A/B/C reports focused reversal and both stable controls");
                rejected = false;
                try { WindowVisibility.Later(self, 0x140000000, ObservedStrings.BuildHash, achievementsA.WindowVisibility,
                    null, "B", windowRead, new Report(), CancellationToken.None, WindowVisibility.SettingsSubject); }
                catch (InvalidOperationException) { rejected = true; }
                Check(rejected, "achievements baseline cannot be reused for settings series");
                U32(windowChunks[0x703000], 0xd8, 0x4000);
                var layerStateReport = new Report();
                WindowLayerStates.Run(self, 0x140000000, ObservedStrings.BuildHash, windowScene,
                    windowChunks, windowRead, layerStateReport, CancellationToken.None);
                Check(layerStateReport.Complete && layerStateReport.WindowLayerStates.Usable
                    && layerStateReport.WindowLayerStates.Windows.Count == 3
                    && layerStateReport.WindowLayerStates.Windows.Single(w => w.Name == "jomini_settings_window").Match == WindowLayerStates.OpenMatch
                    && layerStateReport.WindowLayerStates.Windows.Single(w => w.Name == "achievements_window").Match == WindowLayerStates.MenuMatch
                    && layerStateReport.WindowLayerStates.Windows.Single(w => w.Name == "login_window").Match == WindowLayerStates.Unknown,
                    "window layer diagnostic classifies only two exact known signatures: " + layerStateReport.Summary);
                int layerD8Reads = 0;
                Func<ulong, int, byte[]> changingLayerD8 = (p, n) => {
                    var data = windowRead(p, n);
                    if (p == 0x705000 && n == 0x1c0 && ++layerD8Reads == 2) U32(data, 0xd8, 0x24000);
                    return data;
                };
                var unstableLayerReport = new Report();
                WindowLayerStates.Run(self, 0x140000000, ObservedStrings.BuildHash, windowScene,
                    windowChunks, changingLayerD8, unstableLayerReport, CancellationToken.None);
                Check(!unstableLayerReport.Complete && !unstableLayerReport.WindowLayerStates.Usable
                    && !unstableLayerReport.Entries.Any(e => e.Evidence == "window_layer_d8_diagnostic"),
                    "unstable layer D8 rejects all state entries");
                var focusedChunks = windowChunks.ToDictionary(p => p.Key, p => (byte[])p.Value.Clone());
                var focusedClasses = new Dictionary<ulong, string>(windowClasses);
                var focusedArrays = new Dictionary<ulong, byte[]>(windowArrays);
                var focusedLayer = new byte[0x800];
                U64(focusedLayer, 0, 0x140002000); U64(focusedLayer, 0xf0, 0x700000);
                U64(focusedLayer, 0xf8, 0xa01000); U32(focusedLayer, 0x104, 1);
                Put(focusedLayer, 0x198, Encoding.UTF8.GetBytes("_layer_\0"));
                focusedChunks.Add(0x706000, focusedLayer); focusedClasses.Add(0x706000, "CPdxGuiWidget");
                var focusedRootChildren = new byte[16]; U64(focusedRootChildren, 0, 0x701000); U64(focusedRootChildren, 8, 0x706000);
                var focusedMenuChildren = new byte[8]; U64(focusedMenuChildren, 0, 0x702000);
                focusedArrays.Add(0xa01000, focusedMenuChildren); focusedArrays.Add(0xa02000, focusedRootChildren);
                U64(focusedChunks[0x700000], 0xf8, 0xa02000); U32(focusedChunks[0x700000], 0x104, 2);
                U64(focusedChunks[0x702000], 0xf0, 0x706000);
                var unrelatedWindowNode = new byte[0x800]; U64(unrelatedWindowNode, 0, 0x140002000);
                Put(unrelatedWindowNode, 0x198, Encoding.UTF8.GetBytes("other\0"));
                focusedChunks.Add(0x707000, unrelatedWindowNode); focusedClasses.Add(0x707000, "CPdxGuiWidget");
                Func<ulong, int, byte[]> focusedRead = (p, n) => focusedChunks.ContainsKey(p) ? focusedChunks[p].Take(n).ToArray()
                    : windowStrings.ContainsKey(p) ? windowStrings[p].Take(n).ToArray()
                    : focusedArrays.ContainsKey(p) ? focusedArrays[p].Take(n).ToArray() : null;
                var focusedReport = new Report();
                WindowLayerStates.RunFocused(self, 0x140000000, ObservedStrings.BuildHash,
                    focusedChunks, focusedClasses, focusedRead, focusedReport, CancellationToken.None);
                Check(focusedReport.Complete && focusedReport.WindowLayerStates != null && focusedReport.WindowLayerStates.Usable
                    && focusedReport.WindowLayerStates.Windows.Count == 3,
                    "focused root-menu-window path reads direct windows despite unrelated object: " + focusedReport.Summary);
                U32(focusedChunks[0x700000], 0x104, 3);
                var badFocusedReport = new Report();
                WindowLayerStates.RunFocused(self, 0x140000000, ObservedStrings.BuildHash,
                    focusedChunks, focusedClasses, focusedRead, badFocusedReport, CancellationToken.None);
                Check(!badFocusedReport.Complete && !badFocusedReport.Entries.Any(e => e.Evidence == "window_layer_d8_diagnostic"),
                    "focused path rejects incomplete root children");
                U32(focusedChunks[0x700000], 0x104, 2);
                var menuFixtureChildren = new byte[16];
                U64(menuFixtureChildren, 0, 0x708000); U64(menuFixtureChildren, 8, 0x709000);
                focusedArrays.Add(0xa03000, menuFixtureChildren);
                U64(focusedChunks[0x702000], 0xf8, 0xa03000); U32(focusedChunks[0x702000], 0x104, 2);
                Action<ulong, ulong, string, string, ulong, uint> addMenuNode = (address, parent, type, name, childrenAt, childCount) => {
                    var data = new byte[0x800]; U64(data, 0, type.Contains("Button") ? 0x140004000UL : 0x140005000UL);
                    U64(data, 0xf0, parent); U64(data, 0xf8, childrenAt); U32(data, 0x104, childCount);
                    if (name != null) Put(data, 0x198, Encoding.UTF8.GetBytes(name + "\0"));
                    focusedChunks.Add(address, data); focusedClasses.Add(address, type);
                };
                addMenuNode(0x708000, 0x702000, "CPdxGuiUberButton", "settings_button", 0xa05000, 1);
                addMenuNode(0x709000, 0x702000, "CPdxGuiWidget", null, 0xa04000, 2);
                addMenuNode(0x70a000, 0x709000, "CPdxGuiUberButton", null, 0xa06000, 1);
                addMenuNode(0x70b000, 0x708000, "CPdxGuiUberTextbox", null, 0, 0);
                addMenuNode(0x70c000, 0x70a000, "CPdxGuiUberTextbox", null, 0, 0);
                addMenuNode(0x70d000, 0x709000, "CPdxGuiUberButton", null, 0, 0);
                Put(focusedChunks[0x70b000], 0x3c8, Encoding.UTF8.GetBytes("Ustawienia\0"));
                Put(focusedChunks[0x70c000], 0x3c8, Encoding.UTF8.GetBytes("Osiągnięcia\0"));
                var menuContainerChildren = new byte[16]; U64(menuContainerChildren, 0, 0x70a000); U64(menuContainerChildren, 8, 0x70d000);
                var settingsTextChild = new byte[8]; U64(settingsTextChild, 0, 0x70b000);
                var achievementsTextChild = new byte[8]; U64(achievementsTextChild, 0, 0x70c000);
                focusedArrays.Add(0xa04000, menuContainerChildren);
                focusedArrays.Add(0xa05000, settingsTextChild);
                focusedArrays.Add(0xa06000, achievementsTextChild);
                var menuButtonsReport = new Report();
                MenuButtons.Run(self, 0x140000000, ObservedStrings.BuildHash,
                    focusedChunks, focusedClasses, focusedRead, menuButtonsReport, CancellationToken.None);
                Check(menuButtonsReport.Complete && menuButtonsReport.MenuButtons != null && menuButtonsReport.MenuButtons.Usable
                    && menuButtonsReport.MenuButtons.Buttons.Count == 3
                    && menuButtonsReport.MenuButtons.Buttons[0].Name == "settings_button"
                    && menuButtonsReport.MenuButtons.Buttons[0].ChildPath == "1"
                    && menuButtonsReport.MenuButtons.Buttons[0].DescendantTexts.SequenceEqual(new[] { "Ustawienia" })
                    && menuButtonsReport.MenuButtons.Buttons[1].ChildPath == "2/1"
                    && menuButtonsReport.MenuButtons.Buttons[1].DescendantTexts.SequenceEqual(new[] { "Osiągnięcia" })
                    && menuButtonsReport.MenuButtons.Buttons[2].ChildPath == "2/2"
                    && menuButtonsReport.MenuButtons.Buttons[2].DescendantTexts.Count == 0,
                    "focused menu preserves child order, descendant text and unnamed buttons: " + menuButtonsReport.Summary);
                Check(menuButtonsReport.MenuButtons.SettingsTextAnchor != null
                    && menuButtonsReport.MenuButtons.SettingsTextAnchor.ButtonAddress == 0x708000
                    && menuButtonsReport.MenuButtons.SettingsTextAnchor.TextAddress == 0x70b000
                    && menuButtonsReport.MenuButtons.SettingsTextAnchor.TextParent == 0x708000
                    && menuButtonsReport.MenuButtons.SettingsTextAnchor.Text == "Ustawienia",
                    "settings text anchor is tied to its button and text object");
                U32(focusedChunks[0x702000], 0x104, 3);
                var incompleteMenuReport = new Report();
                MenuButtons.Run(self, 0x140000000, ObservedStrings.BuildHash,
                    focusedChunks, focusedClasses, focusedRead, incompleteMenuReport, CancellationToken.None);
                Check(!incompleteMenuReport.Complete && !incompleteMenuReport.MenuButtons.Usable
                    && !incompleteMenuReport.Entries.Any(e => e.Evidence == "menu_button_connected_visibility_unknown"),
                    "incomplete menu child list produces no button entries");
                U32(focusedChunks[0x702000], 0x104, 2);
                addMenuNode(0x70e000, 0x709000, "CPdxGuiUberButton", "single_player_button", 0xa07000, 1);
                U64(focusedChunks[0x70e000], 0x198, 0x930000);
                var newGameName = new byte[256]; Put(newGameName, 0, Encoding.UTF8.GetBytes("single_player_button\0"));
                windowStrings.Add(0x930000, newGameName);
                addMenuNode(0x70f000, 0x70e000, "CPdxGuiUberTextbox", null, 0, 0);
                addMenuNode(0x710000, 0x70d000, "CPdxGuiUberTextbox", null, 0, 0);
                Put(focusedChunks[0x70d000], 0x198, Encoding.UTF8.GetBytes("exit_button\0"));
                U64(focusedChunks[0x70d000], 0xf8, 0xa08000); U32(focusedChunks[0x70d000], 0x104, 1);
                Put(focusedChunks[0x70f000], 0x3c8, Encoding.UTF8.GetBytes("Nowa gra\0"));
                Put(focusedChunks[0x710000], 0x3c8, Encoding.UTF8.GetBytes("Wyjdź\0"));
                var extendedChildren = new byte[24];
                U64(extendedChildren, 0, 0x70a000); U64(extendedChildren, 8, 0x70d000); U64(extendedChildren, 16, 0x70e000);
                focusedArrays[0xa04000] = extendedChildren; U32(focusedChunks[0x709000], 0x104, 3);
                var newGameTextChild = new byte[8]; U64(newGameTextChild, 0, 0x70f000);
                var exitTextChild = new byte[8]; U64(exitTextChild, 0, 0x710000);
                focusedArrays.Add(0xa07000, newGameTextChild); focusedArrays.Add(0xa08000, exitTextChild);
                U32(focusedChunks[0x703000], 0xd8, 0x4018);
                var combinedMenu = new Report();
                MenuWindowContext.Run(self, 0x140000000, ObservedStrings.BuildHash,
                    focusedChunks, focusedClasses, focusedRead, combinedMenu, CancellationToken.None);
                Check(combinedMenu.Complete && combinedMenu.MenuWindowContext.Usable
                    && combinedMenu.MenuWindowContext.ButtonsPresented
                    && combinedMenu.MenuWindowContext.Classification == MenuWindowContext.MenuCandidate
                    && combinedMenu.MenuButtons.Buttons.Count == 4
                    && combinedMenu.Entries.Count(e => e.Evidence == "menu_button_connected_visibility_unknown") == 4,
                    "combined read presents structural buttons only with both known menu signatures");
                U32(focusedChunks[0x703000], 0xd8, 0x4000);
                var combinedOpen = new Report();
                MenuWindowContext.Run(self, 0x140000000, ObservedStrings.BuildHash,
                    focusedChunks, focusedClasses, focusedRead, combinedOpen, CancellationToken.None);
                Check(combinedOpen.Complete && combinedOpen.MenuWindowContext.Usable
                    && !combinedOpen.MenuWindowContext.ButtonsPresented
                    && combinedOpen.MenuWindowContext.Classification == MenuWindowContext.KnownWindowOpen
                    && combinedOpen.Entries.Count(e => e.Evidence == "menu_button_connected_visibility_unknown") == 0,
                    "combined read suppresses button list when settings signature is open");
                U32(focusedChunks[0x703000], 0xd8, 0x4019);
                var combinedUnknown = new Report();
                MenuWindowContext.Run(self, 0x140000000, ObservedStrings.BuildHash,
                    focusedChunks, focusedClasses, focusedRead, combinedUnknown, CancellationToken.None);
                Check(combinedUnknown.Complete && !combinedUnknown.MenuWindowContext.ButtonsPresented
                    && combinedUnknown.MenuWindowContext.Classification == MenuWindowContext.Indeterminate
                    && combinedUnknown.Entries.Count(e => e.Evidence == "menu_button_connected_visibility_unknown") == 0,
                    "combined read suppresses button list for unknown settings signature");
                U32(focusedChunks[0x703000], 0xd8, 0x4018);
                bool changedWindowsDuringMenu = false;
                Func<ulong, int, byte[]> changingContextRead = (p, n) => {
                    byte[] sampled = focusedRead(p, n);
                    if (!changedWindowsDuringMenu && p == 0x70f000 && n == 0x400) {
                        changedWindowsDuringMenu = true; U32(focusedChunks[0x703000], 0xd8, 0x4000);
                    }
                    return sampled;
                };
                var changedContext = new Report();
                MenuWindowContext.Run(self, 0x140000000, ObservedStrings.BuildHash,
                    focusedChunks, focusedClasses, changingContextRead, changedContext, CancellationToken.None);
                Check(changedWindowsDuringMenu && !changedContext.Complete
                    && !changedContext.MenuWindowContext.Usable
                    && changedContext.Entries.Count(e => e.Evidence == "menu_button_connected_visibility_unknown") == 0,
                    "combined read rejects a window-state change during menu traversal");
                var stateA = new Report();
                MenuButtonStates.Before(self, 0x140000000, ObservedStrings.BuildHash,
                    focusedChunks, focusedClasses, focusedRead, stateA, CancellationToken.None);
                Check(stateA.Complete && stateA.MenuButtonStates != null && stateA.MenuButtonStates.Usable
                    && stateA.MenuButtonStates.Nodes.Count == 5
                    && stateA.MenuButtonStates.Nodes.Count(n => n.Role == "target") == 3,
                    "button A retains three labeled targets, direct parents and menu: " + stateA.Summary);
                U32(focusedChunks[0x708000], 0xd8, 0x4000);
                var stateB = new Report();
                MenuButtonStates.Later(self, 0x140000000, ObservedStrings.BuildHash, stateA.MenuButtonStates,
                    focusedRead, stateB, CancellationToken.None);
                Check(stateB.Complete && stateB.MenuButtonStates.Usable
                    && stateB.MenuButtonStates.Changes.Any(c => c.Name == "settings_button"
                        && c.Offset == 0xd8 && c.Kind == "u32-focused" && c.A == 0 && c.B == 0x4000),
                    "button B reports focused word change without visibility claim: " + stateB.Summary);
                U64(focusedChunks[0x708000], 0xf0, 0x707000);
                var changedIdentity = new Report();
                MenuButtonStates.Later(self, 0x140000000, ObservedStrings.BuildHash, stateA.MenuButtonStates,
                    focusedRead, changedIdentity, CancellationToken.None);
                Check(!changedIdentity.Complete && !changedIdentity.MenuButtonStates.Usable
                    && changedIdentity.MenuButtonStates.Changes.Count == 0,
                    "button B rejects changed parent identity");
                windowScene.Nodes.RemoveAt(windowScene.Nodes.Count - 1);
                var incompleteWindows = new Report();
                WindowVisibility.Before(self, 0x140000000, ObservedStrings.BuildHash, windowScene, windowChunks,
                    windowClasses, windowRead, incompleteWindows, CancellationToken.None);
                Check(!incompleteWindows.Complete && incompleteWindows.WindowVisibility != null
                    && !incompleteWindows.WindowVisibility.Usable, "missing control blocks window baseline");
            }
            report.Summary = "Liczba zaliczonych testów: " + count + ". Dane syntetyczne i pamięć własnego procesu; bez uruchamiania EU5 i bez oceny NVDA.";
            Reports.Save(report, output);
        }
    }
}
