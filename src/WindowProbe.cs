using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Threading;
using System.Windows.Automation;

namespace EU5Access {
    public static class WindowProbe {
        public static Report RunIsolated(string root, CancellationToken token) {
            using (var game = Native.FindGame(Probe.Executable(root))) {
                if (game == null) return new Report { Mode = "windows", Complete = false, Summary = "EU5 nie jest uruchomione w wybranej instalacji. Brak okien do odczytu. Narzędzie nie uruchamia gry." };
                string temp = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "reports", "worker-" + Guid.NewGuid().ToString("N") + ".json");
                var info = new ProcessStartInfo(Process.GetCurrentProcess().MainModule.FileName,
                    "--window-worker " + game.Id + " \"" + temp + "\"") { UseShellExecute = false, CreateNoWindow = true, WindowStyle = ProcessWindowStyle.Hidden };
                using (var worker = Process.Start(info)) {
                    var clock = Stopwatch.StartNew(); bool timeout = false;
                    try {
                        while (!worker.WaitForExit(100)) {
                            token.ThrowIfCancellationRequested();
                            if (clock.Elapsed.TotalSeconds > 12) { timeout = true; worker.Kill(); worker.WaitForExit(3000); break; }
                        }
                        Report report = File.Exists(temp) ? Reports.Load(temp) : new Report { Mode = "windows", Complete = false, Summary = "Nie udało się odczytać okien Windows. Spróbuj ponownie po zakończeniu ładowania." };
                        if (timeout) { report.Complete = false; report.Notes.Add("UI Automation przekroczyło limit 12 sekund. Zakończono wyłącznie własny proces odczytu; zachowano wcześniejsze wyniki Win32, jeśli były dostępne."); }
                        else if (worker.ExitCode != 0) { report.Complete = false; report.Notes.Add("Pomocniczy proces odczytu zakończył się błędem: " + worker.ExitCode); }
                        return report;
                    } finally {
                        if (!worker.HasExited) { worker.Kill(); worker.WaitForExit(3000); }
                        if (File.Exists(temp)) File.Delete(temp);
                        if (File.Exists(temp + ".writing")) File.Delete(temp + ".writing");
                    }
                }
            }
        }
        public static void Worker(int pid, string output) {
            var report = new Report { Mode = "windows" }; var windows = new List<IntPtr>();
            report.Notes.Add("PID: " + pid + ". Źródła: Win32 i UI Automation. Widoczność według Windows nie dowodzi braku zasłonięcia. Nie odczytuje okien launchera ani innych procesów.");
            Native.EnumWindows((window, unused) => { uint owner; Native.GetWindowThreadProcessId(window, out owner); if (owner == pid && Native.IsWindowVisible(window)) windows.Add(window); return true; }, IntPtr.Zero);
            var clock = Stopwatch.StartNew(); int nativeCount = 0;
            foreach (var window in windows) {
                string title = Native.WindowText(window); string cls = Native.ClassName(window);
                report.Add("Okna Windows", String.IsNullOrEmpty(title) ? "Okno bez tytułu: " + cls : title,
                    "Tytuł okna z Win32. Klasa: " + cls + ". " + (Native.GetForegroundWindow() == window ? "Okno na pierwszym planie w chwili odczytu." : "Okno nie jest na pierwszym planie.") + " Sam tytuł nie oznacza odczytu zawartości menu.", "win32_window_title");
                Native.EnumChildWindows(window, (child, unused) => {
                    uint owner; Native.GetWindowThreadProcessId(child, out owner);
                    if (++nativeCount > 2000 || clock.Elapsed.TotalSeconds > 4) { report.Complete = false; return false; }
                    if (owner != pid || !Native.IsWindowVisible(child)) return true;
                    string childClass = Native.ClassName(child);
                    // Never read edit/password fields or arbitrary custom messages.
                    if (childClass != "Static" && childClass != "Button" && childClass != "SysLink") return true;
                    string text = Native.WindowText(child);
                    if (!String.IsNullOrWhiteSpace(text)) report.Add("Okna Windows", text,
                        "Okno: " + title + Environment.NewLine + "Kontrolka Win32: " + childClass + Environment.NewLine + "Stan: " + (Native.IsWindowEnabled(child) ? "włączona" : "wyłączona") + Environment.NewLine + "Odczyt WM_GETTEXT; bez aktywacji kontrolki.", "win32_control_text");
                    return true;
                }, IntPtr.Zero);
            }
            report.Summary = "Odczyt Windows: " + windows.Count + " okien EU5, " + report.Entries.Count + " wpisów. Sam tytuł okna nie potwierdza odczytu menu.";
            Reports.Save(report, output); // Preserve the native dialog result before any provider can hang.
            int nodes = 0, content = 0;
            foreach (var window in windows) {
                try {
                    var pending = new Stack<KeyValuePair<AutomationElement, int>>();
                    pending.Push(new KeyValuePair<AutomationElement, int>(AutomationElement.FromHandle(window), 0));
                    while (pending.Count > 0) {
                        if (++nodes > 2000 || clock.Elapsed.TotalSeconds > 10) { report.Complete = false; break; }
                        var item = pending.Pop(); var element = item.Key; var current = element.Current;
                        if (current.ProcessId != pid) continue;
                        if (!current.IsPassword && !current.IsOffscreen && !String.IsNullOrWhiteSpace(current.Name)) {
                            if (item.Value > 0) content++;
                            report.Add("Okna Windows", current.Name,
                                "UI Automation: " + current.ControlType.ProgrammaticName + Environment.NewLine + "Stan: " + (current.IsEnabled ? "włączona" : "wyłączona")
                                + Environment.NewLine + "Fokus klawiatury: " + current.HasKeyboardFocus + Environment.NewLine + "AutomationId: " + current.AutomationId
                                + Environment.NewLine + "IsOffscreen=false; nie sprawdzono zasłonięcia. Migawka, bez wykonywania akcji.", "uia_name");
                        }
                        if (item.Value >= 24) { report.Complete = false; continue; }
                        var children = new List<AutomationElement>();
                        var child = TreeWalker.RawViewWalker.GetFirstChild(element);
                        while (child != null && children.Count < 2000 && clock.Elapsed.TotalSeconds < 10) { children.Add(child); child = TreeWalker.RawViewWalker.GetNextSibling(child); }
                        if (child != null) report.Complete = false;
                        for (int i = children.Count - 1; i >= 0; i--) pending.Push(new KeyValuePair<AutomationElement, int>(children[i], item.Value + 1));
                    }
                } catch (Exception e) { report.Complete = false; report.Notes.Add("UI Automation: " + e.GetType().Name + ": " + e.Message); }
            }
            report.Summary = "Odczyt Windows: " + windows.Count + " okien, " + report.Entries.Count + " wpisów; nazw potomnych kontrolek UI Automation: " + content + ".";
            if (content == 0) report.Notes.Add("Brak nazw potomnych kontrolek UI Automation. Dla menu rysowanego przez silnik potrzebny może być odczyt pamięci. Teksty klasycznych dialogów mogą być dostępne przez Win32.");
            if (!report.Complete) report.Notes.Add("Odczyt niepełny: limit czasu/liczby kontrolek, zmiana okna lub błąd dostawcy.");
            Reports.Save(report, output);
        }
    }
}
