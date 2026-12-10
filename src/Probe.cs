using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Threading;

namespace EU5Access {
    public static class Probe {
        public const string DefaultRoot = @"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V";
        public static string Executable(string root) { return Path.Combine(root, "binaries", "eu5.exe"); }
        public static Report Offline(string root, CancellationToken token) {
            var report = new Report { Mode = "offline" };
            var pe = new PeImage(Executable(root)); token.ThrowIfCancellationRequested();
            var corpus = Corpus.Load(root, token);
            report.Summary = String.Format("Sprawdzono pliki bez uruchamiania gry. Znaleziono {0} tablic klas GUI. To nie jest odczyt ekranu.", pe.Widgets.Count);
            report.Notes.Add("Plik: " + Executable(root)); report.Notes.Add("SHA-256: " + pe.Sha256);
            report.Notes.Add("FileVersion: " + FileVersionInfo.GetVersionInfo(Executable(root)).FileVersion + " (zasób PE, nie potwierdzenie wersji wydania gry).");
            report.Notes.Add(String.Format("Korpus: {0} plików GUI, {1} nazw, {2} plików lokalizacji PL/EN. Wyszukiwanie nazw i tekstów nie interpretuje dziedziczenia GUI ani warunków widoczności.", corpus.GuiFiles, corpus.Names.Count, corpus.LocalizationFiles));
            foreach (var pair in pe.Widgets.OrderBy(p => p.Value)) report.Add("Klasy RTTI", pair.Value, "RVA: 0x" + pair.Key.ToString("X") + ". Klasa pochodna CPdxGuiWidget, nie żywy obiekt interfejsu.", "pe_rtti");
            foreach (var pair in corpus.Names.Where(p => p.Value.EndsWith("frontend_mainview.gui") || p.Value.EndsWith("dialogs.gui") || p.Key == "initial_language_window").OrderBy(p => p.Key))
                report.Add("Pliki (nie ekran)", pair.Key, "Nazwa w definicji GUI: " + pair.Value + ". Nie potwierdza utworzenia ani widoczności kontrolki.", "static_file");
            report.Entries.AddRange(corpus.Startup);
            return report;
        }
        public static Report Memory(string root, CancellationToken token, bool visibilityBefore = false, VisibilitySnapshot baseline = null, bool childCounts = false, bool sceneTree = false, bool windowVisibilityBefore = false, bool achievementsBefore = false, bool allWindowStates = false, bool menuButtons = false, bool menuButtonStateBefore = false) {
            var report = new Report { Mode = "memory" };
            using (var process = Native.FindGame(Executable(root))) {
                if (process == null) { report.Summary = "EU5 nie jest uruchomione w wybranej instalacji. Narzędzie nie uruchamia gry. Brak odczytu pamięci."; report.Complete = false; return report; }
                var pe = new PeImage(Executable(root));
                if (pe.Widgets.Count == 0) throw new InvalidOperationException("Brak rozpoznanych tablic klas GUI. Nie można wykonać skanu obiektów.");
                var corpus = Corpus.Load(root, token); token.ThrowIfCancellationRequested();
                ulong module = (ulong)process.MainModule.BaseAddress.ToInt64();
                if (baseline != null && (!Visibility.SameSession(baseline, process.Id, process.StartTime.ToUniversalTime().Ticks, module, pe.Sha256) || baseline.DialogTree == null || baseline.DialogTree.Root == null || !baseline.UsableBaseline))
                    throw new InvalidOperationException("Brak zgodnego drzewa A z tej sesji. Wykonaj nowy F6 wersją 0.5.4.");
                if ((visibilityBefore || baseline != null || childCounts || sceneTree || windowVisibilityBefore || achievementsBefore || allWindowStates || menuButtons || menuButtonStateBefore) && pe.Sha256 != ObservedStrings.BuildHash)
                    throw new InvalidOperationException("Odczyt drzewa nie jest przygotowany dla tego pliku EU5.");
                report.Notes.Add("PID: " + process.Id + "; SHA-256 pliku: " + pe.Sha256);
                using (var memory = new ProcessMemory(process.Id)) {
                    byte[] dos = memory.Read(module, 64);
                    if (dos == null) throw new IOException("Nie można odczytać nagłówka procesu.");
                    uint headerOffset = BitConverter.ToUInt32(dos, 60);
                    if (headerOffset > 1048576) throw new IOException("Nieprawidłowy nagłówek procesu.");
                    byte[] header = memory.Read(module + headerOffset, 88);
                    if (header == null || BitConverter.ToUInt32(header, 0) != 0x4550 || BitConverter.ToUInt32(header, 8) != pe.Timestamp || BitConverter.ToUInt32(header, 80) != pe.ImageSize)
                        throw new IOException("Plik na dysku nie odpowiada nagłówkowi uruchomionego procesu. Powtórz po ponownym uruchomieniu gry.");
                    var tables = pe.Widgets.ToDictionary(p => module + p.Key, p => p.Value);
                    var found = memory.Scan(tables, report, token, 60, 16L * 1024 * 1024 * 1024);
                    var chunks = new Dictionary<ulong, byte[]>(); int unstable = 0;
                    foreach (var pair in found) {
                        token.ThrowIfCancellationRequested();
                        byte[] bytes = memory.Read(pair.Key, 0x800);
                        string actual;
                        if (bytes == null || !tables.TryGetValue(BitConverter.ToUInt64(bytes, 0), out actual) || actual != pair.Value) { unstable++; continue; }
                        chunks[pair.Key] = bytes;
                    }
                    report.Notes.Add(String.Format("Znaleziono {0} kandydatów na obiekty, {1} można ponownie odczytać; {2} zmienionych lub nieczytelnych.", found.Count, chunks.Count, unstable));
                    if (unstable > 0) report.Complete = false;
                    if (chunks.Count > 12000) { report.Complete = false; report.Notes.Add("Pola ciągów wyznaczane na próbce maksymalnie 12000 obiektów."); }
                    if (chunks.Count == 0) { report.Summary = "Brak kandydatów na obiekty GUI. Gra może być w trakcie ładowania albo ta metoda nie pasuje do jej struktur."; return report; }
                    if (sceneTree || windowVisibilityBefore || achievementsBefore || allWindowStates || menuButtons || menuButtonStateBefore) {
                        report.Mode = menuButtonStateBefore ? "menu-button-state-A" : menuButtons ? "menu-buttons" : allWindowStates ? "window-layer-states" : achievementsBefore ? "achievements-visibility-A" : windowVisibilityBefore ? "window-visibility-A" : "scene-tree";
                        if (Fields.FindParent(chunks, memory.Read, report, token) != 0xf0) {
                            report.Complete = false;
                            report.Summary = "Nie potwierdzono relacji rodzic–dziecko. Nie odczytano drzewa głównej warstwy.";
                            return report;
                        }
                        var calibration = new Report();
                        var hypotheses = ChildCount.Run(chunks, found, memory.Read, calibration, token);
                        report.Notes.AddRange(calibration.Notes);
                        report.Entries.AddRange(calibration.Entries);
                        if (hypotheses.Count != 1 || hypotheses[0].Offset != 0x104 || hypotheses[0].Kind != "u32-count") {
                            report.Complete = false;
                            report.Summary = "Nie potwierdzono jednoznacznie liczby dzieci +0x104 w bieżącej sesji. Zapisano diagnostykę; drzewa nie odczytano.";
                            return report;
                        }
                        report.Notes.Add("W bieżącej sesji ponownie potwierdzono jedyną hipotezę liczby dzieci: u32 +0x104 w " + hypotheses[0].Families
                            + " rodzinach, " + hypotheses[0].DifferentSizes + " liczebnościach i " + hypotheses[0].DifferentClasses + " klasach.");
                        if (menuButtons) {
                            if (!report.Complete) {
                                report.Summary = "Skan obiektów GUI jest niepełny. Nie odczytano przycisków mainmenu_panel.";
                                report.Notes.Add("Brak wpisu nie dowodzi braku przycisku.");
                            } else MenuWindowContext.Run(process, module, pe.Sha256, chunks, found, memory.Read, report, token);
                            return report;
                        }
                        if (menuButtonStateBefore) {
                            if (!report.Complete) {
                                report.Summary = "Skan obiektów GUI jest niepełny. Nie zapisano stanu A przycisków menu.";
                                report.Notes.Add("Powtórz Ctrl+F6 przy ustabilizowanym menu; nie wykonuj Ctrl+F7 bez użytecznego A.");
                            } else MenuButtonStates.Before(process, module, pe.Sha256, chunks, found, memory.Read, report, token);
                            return report;
                        }
                        if (allWindowStates) {
                            if (!report.Complete) {
                                report.Summary = "Skan obiektów GUI jest niepełny. Nie odczytano stanów okien windows_layer.";
                                report.Notes.Add("Nie interpretuj brakujących okien jako zamkniętych.");
                            } else WindowLayerStates.RunFocused(process, module, pe.Sha256, chunks, found, memory.Read, report, token);
                            return report;
                        }
                        var scene = SceneTree.Read(chunks, found, memory.Read, report, token);
                        if (report.SceneTree == null) {
                            report.Complete = false;
                            report.Summary = "Nie wybrano jednoznacznego korzenia głównego menu. Zapisano diagnostykę; nie ustalono podłączonych okien.";
                        } else if (windowVisibilityBefore || achievementsBefore) {
                            if (!report.Complete) {
                                report.Summary = "Skan lub drzewo menu są niepełne. Nie zapisano stanu A do pomiaru widoczności okien.";
                                report.Notes.Add(achievementsBefore
                                    ? "Powtórz Ctrl+F10 przy ustabilizowanym menu; nie wykonuj Ctrl+F11 bez użytecznego stanu A."
                                    : "Powtórz F10 przy ustabilizowanym menu; nie wykonuj F11 bez użytecznego stanu A.");
                            } else WindowVisibility.Before(process, module, pe.Sha256, scene, chunks, found, memory.Read,
                                report, token, achievementsBefore ? WindowVisibility.AchievementsSubject : WindowVisibility.SettingsSubject);
                        }
                        return report;
                    }
                    if (childCounts) {
                        if (Fields.FindParent(chunks, memory.Read, report, token) != 0xf0) {
                            report.Mode = "child-count"; report.Complete = false;
                            report.Summary = "Nie potwierdzono relacji rodzic–dziecko dla diagnostyki długości tablicy. Zapisano raport bez interpretacji pól.";
                            return report;
                        }
                        ChildCount.Run(chunks, found, memory.Read, report, token);
                        return report;
                    }
                    if (visibilityBefore) {
                        Visibility.Before(process, module, pe.Sha256, chunks, found, memory.Read, report, token);
                        if (report.Visibility.ParentOffset != 0xf0) throw new InvalidOperationException("Niepotwierdzony offset rodzica drzewa.");
                        var selectedRoot = DialogTree.RootFromTester(report.Visibility.Nodes);
                        if (selectedRoot == null) {
                            report.Notes.Add("Brak jednoznacznego kontenera w łańcuchu rodziców testera.");
                            report.Visibility.DialogTree = new DialogTreeSnapshot { Nodes = new List<VisibilityNode>() };
                        } else report.Visibility.DialogTree = DialogTree.Read(chunks, found, memory.Read, report, token, selectedRoot);
                        DialogTree.FinishBaseline(report);
                        return report;
                    }
                    if (baseline != null) {
                        if (Fields.FindParent(chunks, memory.Read, report, token) != 0xf0) throw new InvalidOperationException("Nie potwierdzono relacji rodzica w stanie B.");
                        report.Mode = "visibility-after";
                        report.Visibility = new VisibilitySnapshot { Id = Guid.NewGuid().ToString("N"), BaselineId = baseline.Id, Stage = "after",
                            Pid = process.Id, StartTicks = process.StartTime.ToUniversalTime().Ticks, Module = module, Hash = pe.Sha256,
                            ParentOffset = 0xf0, Nodes = new List<VisibilityNode>(), DialogTree = DialogTree.Read(chunks, found, memory.Read, report, token, baseline.DialogTree.Root) };
                        DialogTree.Compare(baseline.DialogTree, report.Visibility.DialogTree, report);
                        return report;
                    }
                    int name = Fields.FindStringField(chunks.Values.Select(b => b.Take(0x400).ToArray()), s => corpus.Names.ContainsKey(s), memory.Read, -1, report, "Nazwa", token);
                    int text = Fields.FindStringField(chunks.Where(p => found[p.Key].Contains("Textbox")).Select(p => p.Value), s => corpus.Texts.Contains(Corpus.Clean(s)), memory.Read, name, report, "Tekst", token);
                    int parent = name < 0 ? -1 : Fields.FindParent(chunks, memory.Read, report, token);
                    foreach (var pair in chunks) {
                        token.ThrowIfCancellationRequested();
                        string type = found[pair.Key];
                        string widgetName = name < 0 ? null : Fields.ReadString(pair.Value, name, memory.Read);
                        string value = text < 0 || !type.Contains("Textbox") ? null : Fields.ReadString(pair.Value, text, memory.Read);
                        if (String.IsNullOrWhiteSpace(widgetName) && String.IsNullOrWhiteSpace(value)) continue;
                        byte[] check = memory.Read(pair.Key, 8);
                        if (check == null || BitConverter.ToUInt64(check, 0) != BitConverter.ToUInt64(pair.Value, 0)) { report.Complete = false; continue; }
                        string label = String.IsNullOrWhiteSpace(value) ? widgetName : Corpus.Clean(value);
                        string context = Fields.Context(pair.Key, parent, name, chunks, memory.Read);
                        string details = "Kandydat z pamięci; widoczność, aktywność i kolejność NIEUSTALONE. To migawka, nie bieżący fokus gry." + Environment.NewLine
                            + "Tekst: " + (value ?? "[brak]") + Environment.NewLine + "Nazwa: " + (widgetName ?? "[brak]") + Environment.NewLine
                            + "Klasa: " + type + Environment.NewLine + "Kontekst heurystyczny: " + context + Environment.NewLine + "Adres: 0x" + pair.Key.ToString("X");
                        report.Add("Pamięć (kandydaci)", label, details, "memory_candidate_visibility_unknown");
                        if (report.Entries.Count >= 10000) { report.Complete = false; report.Notes.Add("Osiągnięto limit 10000 wyników prezentacji."); break; }
                    }
                    foreach (var group in found.GroupBy(p => p.Value).OrderByDescending(g => g.Count()).Take(30)) report.Notes.Add(group.Key + ": " + group.Count());
                    report.Summary = report.Entries.Count == 0
                        ? "Znaleziono obiekty GUI, ale nie ustalono pól nazw lub tekstu. Odczyt treści dialogu niepotwierdzony. Raport zawiera diagnostykę."
                        : String.Format("Odczytano {0} kandydatów z pamięci EU5. Widoczność nieustalona: wyniki mogą obejmować zamknięte okna i nieaktualne obiekty. Nie można jeszcze sterować menu.", report.Entries.Count);
                    if (name < 0 || text < 0) {
                        int experimentalTexts = ObservedStrings.Run(pe.Sha256, chunks, found, corpus, memory.Read, report, token);
                        report.Summary += " Odczyt eksperymentalny v0.3: " + experimentalTexts + " tekstów. Ich widoczność pozostaje nieustalona; sprawdź obszar Teksty eksperymentalne.";
                        StringDiagnostics.Run(chunks, found, corpus, memory.Read, report, token);
                        report.Summary += " Wykonano diagnostykę ciągów v0.2; zapisano wyniki do dalszej analizy. Dopasowania diagnostyczne nie potwierdzają odczytu dialogu.";
                    }
                }
            }
            return report;
        }
        public static Report MenuButtonStateLater(string root, MenuButtonStateSnapshot baseline, CancellationToken token) {
            if (baseline == null || !baseline.Usable)
                throw new InvalidOperationException("Najpierw wykonaj Ctrl+F6 przy samym menu głównym.");
            var report = new Report { Mode = "menu-button-state-B" };
            using (var process = Native.FindGame(Executable(root))) {
                if (process == null) {
                    report.Complete = false;
                    report.Summary = "EU5 nie jest uruchomione w wybranej instalacji. Nie odczytano fazy B.";
                    return report;
                }
                var pe = new PeImage(Executable(root)); token.ThrowIfCancellationRequested();
                if (pe.Sha256 != ObservedStrings.BuildHash)
                    throw new InvalidOperationException("Pomiar przycisków nie jest przygotowany dla tego pliku EU5.");
                ulong module = (ulong)process.MainModule.BaseAddress.ToInt64();
                report.Notes.Add("PID: " + process.Id + "; SHA-256 pliku: " + pe.Sha256);
                using (var memory = new ProcessMemory(process.Id)) {
                    byte[] dos = memory.Read(module, 64);
                    if (dos == null) throw new IOException("Nie można odczytać nagłówka procesu.");
                    uint headerOffset = BitConverter.ToUInt32(dos, 60);
                    if (headerOffset > 1048576) throw new IOException("Nieprawidłowy nagłówek procesu.");
                    byte[] header = memory.Read(module + headerOffset, 88);
                    if (header == null || BitConverter.ToUInt32(header, 0) != 0x4550
                        || BitConverter.ToUInt32(header, 8) != pe.Timestamp
                        || BitConverter.ToUInt32(header, 80) != pe.ImageSize)
                        throw new IOException("Plik na dysku nie odpowiada nagłówkowi uruchomionego procesu.");
                    MenuButtonStates.Later(process, module, pe.Sha256, baseline, memory.Read, report, token);
                }
            }
            return report;
        }
        public static Report WindowVisibilityLater(string root, WindowVisibilitySnapshot baseline, WindowVisibilitySnapshot priorB,
            string phase, CancellationToken token, string subject = WindowVisibility.SettingsSubject) {
            bool achievements = subject == WindowVisibility.AchievementsSubject;
            if (baseline == null) throw new InvalidOperationException("Najpierw wykonaj " + (achievements ? "Ctrl+F10" : "F10") + " przy menu głównym.");
            if (phase != "B" && phase != "C") throw new ArgumentException("Nieznana faza pomiaru okien.");
            if (phase == "C" && priorB == null) throw new InvalidOperationException("Najpierw wykonaj "
                + (achievements ? "Ctrl+F11 po otwarciu Osiągnięć." : "F11 po otwarciu Ustawień."));
            var report = new Report { Mode = (achievements ? "achievements-visibility-" : "window-visibility-") + phase };
            using (var process = Native.FindGame(Executable(root))) {
                if (process == null) {
                    report.Complete = false;
                    report.Summary = "EU5 nie jest uruchomione w wybranej instalacji. Nie odczytano fazy " + phase + ".";
                    return report;
                }
                var pe = new PeImage(Executable(root)); token.ThrowIfCancellationRequested();
                if (pe.Sha256 != ObservedStrings.BuildHash) throw new InvalidOperationException("Pomiar okien nie jest przygotowany dla tego pliku EU5.");
                ulong module = (ulong)process.MainModule.BaseAddress.ToInt64();
                report.Notes.Add("PID: " + process.Id + "; SHA-256 pliku: " + pe.Sha256);
                using (var memory = new ProcessMemory(process.Id)) {
                    byte[] dos = memory.Read(module, 64);
                    if (dos == null) throw new IOException("Nie można odczytać nagłówka procesu.");
                    uint headerOffset = BitConverter.ToUInt32(dos, 60);
                    if (headerOffset > 1048576) throw new IOException("Nieprawidłowy nagłówek procesu.");
                    byte[] header = memory.Read(module + headerOffset, 88);
                    if (header == null || BitConverter.ToUInt32(header, 0) != 0x4550 || BitConverter.ToUInt32(header, 8) != pe.Timestamp || BitConverter.ToUInt32(header, 80) != pe.ImageSize)
                        throw new IOException("Plik na dysku nie odpowiada nagłówkowi uruchomionego procesu. Powtórz po ponownym uruchomieniu gry.");
                    WindowVisibility.Later(process, module, pe.Sha256, baseline, priorB, phase, memory.Read, report, token, subject);
                }
            }
            return report;
        }
    }
}
