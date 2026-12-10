using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Forms;

namespace EU5Access {
    public sealed class ProbeForm : Form {
        readonly TextBox status = new TextBox { Multiline = true, ReadOnly = true, Height = 100, Dock = DockStyle.Top, ScrollBars = ScrollBars.Vertical, AccessibleName = "Stan odczytu" };
        readonly TextBox root = new TextBox { Width = 600, AccessibleName = "Folder instalacji EU5" };
        readonly TabControl tabs = new TabControl { Dock = DockStyle.Fill, AccessibleName = "Obszary wyników" };
        readonly List<Button> buttons = new List<Button>();
        readonly Dictionary<string, ListBox> lists = new Dictionary<string, ListBox>();
        readonly Dictionary<string, List<Entry>> entries = new Dictionary<string, List<Entry>>();
        readonly Dictionary<string, TextBox> filters = new Dictionary<string, TextBox>();
        readonly Button cancel = new Button { Text = "&Przerwij odczyt", AutoSize = true, Enabled = false };
        CancellationTokenSource cancellation;
        bool busy;
        string lastReport;
        VisibilitySnapshot baseline;
        WindowVisibilitySnapshot windowMenuA;
        WindowVisibilitySnapshot windowSettingsB;
        WindowVisibilitySnapshot achievementsMenuA;
        WindowVisibilitySnapshot achievementsOpenB;
        MenuButtonStateSnapshot menuButtonA;
        public ProbeForm() {
            Text = "EU5 Access 0.6.4 — menu i stan okien (bez sterowania grą)"; Width = 1100; Height = 780;
            MinimumSize = new Size(800, 600); Font = new Font("Segoe UI", 11); KeyPreview = true;
            root.Text = Probe.DefaultRoot;
            status.Text = "Gotowe. F5: odczytaj okna uruchomionego EU5. Ctrl+F5: eksperymentalny odczyt pamięci. Shift+F5: sprawdź pliki bez gry. Program nie uruchamia EU5. Strzałki przeglądają wyniki; Enter otwiera szczegóły, bez aktywacji gry.";
            var bar = new FlowLayoutPanel { Dock = DockStyle.Top, AutoSize = true, WrapContents = true, TabIndex = 1 };
            AddButton(bar, "Odczytaj &okna (F5)", "windows"); AddButton(bar, "Odczytaj &pamięć (Ctrl+F5)", "memory"); AddButton(bar, "Sprawdź p&liki (Shift+F5)", "offline");
            AddButton(bar, "Stan A przed zmianą (F6)", "visibility-before"); AddButton(bar, "Stan B po zmianie (F7)", "visibility-after");
            AddButton(bar, "Liczba dzieci (F8)", "child-count");
            AddButton(bar, "Warstwy i okna (F9)", "scene-tree");
            AddButton(bar, "Menu A (F10)", "window-visibility-A");
            AddButton(bar, "Ustawienia B (F11)", "window-visibility-B");
            AddButton(bar, "Menu C (F12)", "window-visibility-C");
            AddButton(bar, "Menu A Osiągnięcia (Ctrl+F10)", "achievements-visibility-A");
            AddButton(bar, "Osiągnięcia B (Ctrl+F11)", "achievements-visibility-B");
            AddButton(bar, "Menu C Osiągnięcia (Ctrl+F12)", "achievements-visibility-C");
            AddButton(bar, "Stany okien (Ctrl+F9)", "window-layer-states");
            AddButton(bar, "Menu i okna (Ctrl+F8)", "menu-buttons");
            AddButton(bar, "Przyciski A (Ctrl+F6)", "menu-button-state-A");
            AddButton(bar, "Ustawienia B (Ctrl+F7)", "menu-button-state-B");
            status.Text = "Ctrl+F8: jeden odczyt listy menu i stanu okien. Przy rozpoznanych otwartych Ustawieniach lista przycisków zostanie wstrzymana. Program tylko czyta pamięć; Enter otwiera szczegóły.";
            cancel.Click += (s, e) => { if (cancellation != null) { cancellation.Cancel(); status.Text = "Przerywanie odczytu. Gra pozostaje bez zmian."; } }; bar.Controls.Add(cancel);
            var pathbar = new FlowLayoutPanel { Dock = DockStyle.Top, AutoSize = true, TabIndex = 0 };
            status.TabIndex = 2; tabs.TabIndex = 3;
            pathbar.Controls.Add(new Label { Text = "Folder instalacji EU5:", AutoSize = true }); pathbar.Controls.Add(root);
            foreach (string area in new[] { "Okna Windows", "Pamięć (kandydaci)", "Pliki (nie ekran)", "Klasy RTTI", "Diagnostyka ciągów", "Teksty eksperymentalne", "Nazwy eksperymentalne", "Widoczność — porównanie", "Drzewo dialogów", "Liczba dzieci — diagnostyka", "Warstwy i okna", "Widoczność okien — diagnostyka A/B/C", "Stany okien — diagnostyka", "Przyciski menu — diagnostyka", "Stany przycisków menu — diagnostyka A/B" }) {
                var page = new TabPage(area);
                var list = new ListBox { Dock = DockStyle.Fill, AccessibleName = area + ", lista wyników", IntegralHeight = false, TabIndex = 1 };
                var detail = new TextBox { Dock = DockStyle.Bottom, Height = 210, Multiline = true, ReadOnly = true, ScrollBars = ScrollBars.Both, AccessibleName = "Szczegóły wyniku", WordWrap = true, TabIndex = 2 };
                var filter = new TextBox { Dock = DockStyle.Top, AccessibleName = "Filtr wyników: wpisz nazwę, tekst lub kontekst; puste pole pokazuje wszystko", TabIndex = 0 };
                var filterLabel = new Label { Dock = DockStyle.Top, Text = "Filtr wyników (nazwa, tekst lub kontekst):", AutoSize = true };
                entries[area] = new List<Entry>(); filters[area] = filter;
                string capturedArea = area;
                filter.TextChanged += (s, e) => {
                    list.BeginUpdate(); list.Items.Clear();
                    foreach (var entry in entries[capturedArea])
                        if ((entry.Label + " " + entry.Details).IndexOf(filter.Text, StringComparison.OrdinalIgnoreCase) >= 0) list.Items.Add(entry);
                    if (list.Items.Count > 0) list.SelectedIndex = 0;
                    else detail.Text = "Brak wyników pasujących do filtra. Wyczyść pole filtra, aby pokazać wszystko.";
                    list.EndUpdate();
                };
                list.SelectedIndexChanged += (s, e) => { var entry = list.SelectedItem as Entry; detail.Text = entry == null ? "Brak wyników w tym obszarze." : entry.Details; };
                list.KeyDown += (s, e) => { if (e.KeyCode == Keys.Enter) { detail.Focus(); detail.Select(0, 0); e.Handled = e.SuppressKeyPress = true; } };
                detail.KeyDown += (s, e) => { if (e.KeyCode == Keys.Escape) { list.Focus(); e.Handled = e.SuppressKeyPress = true; } };
                page.Controls.Add(list); page.Controls.Add(detail); page.Controls.Add(filter); page.Controls.Add(filterLabel); tabs.TabPages.Add(page); lists.Add(area, list);
            }
            Controls.Add(tabs); Controls.Add(status); Controls.Add(bar); Controls.Add(pathbar);
            KeyDown += (s, e) => {
                if (e.KeyCode == Keys.F5) { Start(e.Control ? "memory" : e.Shift ? "offline" : "windows"); e.Handled = e.SuppressKeyPress = true; }
                if (e.KeyCode == Keys.F6 || e.KeyCode == Keys.F7) { Start(e.KeyCode == Keys.F6 ? "visibility-before" : "visibility-after"); e.Handled = e.SuppressKeyPress = true; }
                if (e.KeyCode == Keys.F8) { Start("child-count"); e.Handled = e.SuppressKeyPress = true; }
                if (e.KeyCode == Keys.F9) { Start("scene-tree"); e.Handled = e.SuppressKeyPress = true; }
            };
            FormClosing += (s, e) => { if (cancellation != null) cancellation.Cancel(); };
        }
        protected override bool ProcessCmdKey(ref Message message, Keys keyData) {
            if (keyData == (Keys.Control | Keys.F6) || keyData == (Keys.Control | Keys.F7)) {
                Start(keyData == (Keys.Control | Keys.F6) ? "menu-button-state-A" : "menu-button-state-B"); return true;
            }
            if (keyData == (Keys.Control | Keys.F8)) { Start("menu-buttons"); return true; }
            if (keyData == (Keys.Control | Keys.F9)) { Start("window-layer-states"); return true; }
            if (keyData == (Keys.Control | Keys.F10) || keyData == (Keys.Control | Keys.F11)
                || keyData == (Keys.Control | Keys.F12)) {
                Start(keyData == (Keys.Control | Keys.F10) ? "achievements-visibility-A"
                    : keyData == (Keys.Control | Keys.F11) ? "achievements-visibility-B" : "achievements-visibility-C");
                return true;
            }
            if (keyData == Keys.F10 || keyData == Keys.F11 || keyData == Keys.F12) {
                Start(keyData == Keys.F10 ? "window-visibility-A" : keyData == Keys.F11 ? "window-visibility-B" : "window-visibility-C");
                return true;
            }
            return base.ProcessCmdKey(ref message, keyData);
        }
        void AddButton(FlowLayoutPanel panel, string text, string mode) {
            var button = new Button { Text = text, AutoSize = true }; button.Click += (s, e) => Start(mode); panel.Controls.Add(button); buttons.Add(button);
        }
        async void Start(string mode) {
            if (busy) return;
            if (mode == "visibility-before") baseline = null;
            if (mode == "window-visibility-A") { windowMenuA = null; windowSettingsB = null; }
            if (mode == "window-visibility-B") windowSettingsB = null;
            if (mode == "achievements-visibility-A") { achievementsMenuA = null; achievementsOpenB = null; }
            if (mode == "achievements-visibility-B") achievementsOpenB = null;
            if (mode == "menu-button-state-A") menuButtonA = null;
            busy = true; cancellation = new CancellationTokenSource(); cancellation.CancelAfter(TimeSpan.FromMinutes(3));
            foreach (var button in buttons) button.Enabled = false; cancel.Enabled = true; root.Enabled = false;
            // Never leave an earlier snapshot presented as the new result, including on failure.
            foreach (var values in entries.Values) values.Clear();
            foreach (var filter in filters.Values) filter.Clear();
            foreach (var list in lists.Values) list.Items.Clear();
            status.Text = mode == "memory" ? "Trwa eksperymentalny odczyt pamięci. Może potrwać do 3 minut. Poprzednie wyniki wyczyszczono. Możesz przerwać przyciskiem Przerwij odczyt."
                : "Trwa odczyt. Poprzednie wyniki wyczyszczono. Gra nie jest uruchamiana ani modyfikowana.";
            string install = root.Text.Trim();
            try {
                CancellationToken token = cancellation.Token;
                Report report = await Task.Run(() => mode == "visibility-before" ? Probe.Memory(install, token, true)
                    : mode == "visibility-after" ? Visibility.After(install, baseline, token)
                    : mode == "child-count" ? Probe.Memory(install, token, false, null, true)
                    : mode == "scene-tree" ? Probe.Memory(install, token, false, null, false, true)
                    : mode == "window-visibility-A" ? Probe.Memory(install, token, false, null, false, false, true)
                    : mode == "window-visibility-B" ? Probe.WindowVisibilityLater(install, windowMenuA, null, "B", token)
                    : mode == "window-visibility-C" ? Probe.WindowVisibilityLater(install, windowMenuA, windowSettingsB, "C", token)
                    : mode == "achievements-visibility-A" ? Probe.Memory(install, token, achievementsBefore: true)
                    : mode == "achievements-visibility-B" ? Probe.WindowVisibilityLater(install, achievementsMenuA, null, "B", token, WindowVisibility.AchievementsSubject)
                    : mode == "achievements-visibility-C" ? Probe.WindowVisibilityLater(install, achievementsMenuA, achievementsOpenB, "C", token, WindowVisibility.AchievementsSubject)
                    : mode == "window-layer-states" ? Probe.Memory(install, token, allWindowStates: true)
                    : mode == "menu-buttons" ? Probe.Memory(install, token, menuButtons: true)
                    : mode == "menu-button-state-A" ? Probe.Memory(install, token, menuButtonStateBefore: true)
                    : mode == "menu-button-state-B" ? Probe.MenuButtonStateLater(install, menuButtonA, token)
                    : mode == "offline" ? Probe.Offline(install, token) : mode == "memory" ? Probe.Memory(install, token) : WindowProbe.RunIsolated(install, token));
                token.ThrowIfCancellationRequested();
                if (IsDisposed) return;
                lastReport = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "reports", DateTime.UtcNow.ToString("yyyyMMdd-HHmmss-fff") + "-" + mode + ".json");
                Reports.Save(report, lastReport);
                if (mode == "visibility-before" && report.Visibility != null && report.Visibility.UsableBaseline) baseline = report.Visibility;
                if (mode == "window-visibility-A" && report.WindowVisibility != null && report.WindowVisibility.Usable) windowMenuA = report.WindowVisibility;
                if (mode == "window-visibility-B" && report.WindowVisibility != null && report.WindowVisibility.Usable) windowSettingsB = report.WindowVisibility;
                if (mode == "achievements-visibility-A" && report.WindowVisibility != null && report.WindowVisibility.Usable) achievementsMenuA = report.WindowVisibility;
                if (mode == "achievements-visibility-B" && report.WindowVisibility != null && report.WindowVisibility.Usable) achievementsOpenB = report.WindowVisibility;
                if (mode == "menu-button-state-A" && report.MenuButtonStates != null && report.MenuButtonStates.Usable) menuButtonA = report.MenuButtonStates;
                foreach (var entry in report.Entries) { ListBox list; if (lists.TryGetValue(entry.Area, out list)) { entries[entry.Area].Add(entry); list.Items.Add(entry); } }
                foreach (var list in lists.Values) if (list.Items.Count > 0) list.SelectedIndex = 0;
                tabs.SelectedIndex = mode.StartsWith("menu-button-state-") ? 14 : mode == "menu-buttons" ? 13 : mode == "window-layer-states" ? 12 : mode.StartsWith("window-visibility-") || mode.StartsWith("achievements-visibility-") ? 11 : mode == "scene-tree" ? 10 : mode == "child-count" ? 9 : mode.StartsWith("visibility-") ? 8 : mode == "windows" ? 0 : mode == "memory" ? (lists["Teksty eksperymentalne"].Items.Count > 0 ? 5 : 1) : 2;
                status.Text = report.Summary + Environment.NewLine + (report.Complete ? "Koniec próby technicznej. Nie oznacza to potwierdzenia odczytu aktywnego menu." : "Uwaga: wynik niepełny.")
                    + Environment.NewLine + String.Join(Environment.NewLine, report.Notes) + Environment.NewLine + "Zapisano raport: " + lastReport;
                // Explicit completion focus makes the status reachable through standard NVDA controls.
                status.Focus(); status.Select(0, 0);
            } catch (OperationCanceledException) {
                if (!IsDisposed) { status.Text = "Odczyt przerwany lub przekroczył 3 minuty. Brak nowego wyniku. Możesz ponowić próbę. Gra pozostaje bez zmian."; status.Focus(); }
            } catch (Exception e) {
                if (!IsDisposed) {
                    var report = new Report { Mode = mode, Complete = false, Summary = "Nie udało się wykonać odczytu. " + e.Message };
                    report.Notes.Add(e.ToString());
                    string errorPath = null;
                    try { lastReport = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "reports", DateTime.UtcNow.ToString("yyyyMMdd-HHmmss-fff") + "-error.json"); Reports.Save(report, lastReport); errorPath = lastReport; }
                    catch (Exception saving) { report.Notes.Add("Nie zapisano raportu: " + saving.Message); }
                    status.Text = report.Summary + Environment.NewLine + String.Join(Environment.NewLine, report.Notes)
                        + (errorPath == null ? "" : Environment.NewLine + "Zapisano raport: " + errorPath);
                    status.Focus(); status.Select(0, 0);
                }
            } finally {
                cancellation.Dispose(); cancellation = null; busy = false;
                if (!IsDisposed) { foreach (var button in buttons) button.Enabled = true; cancel.Enabled = false; root.Enabled = true; }
            }
        }
    }
    public static class Program {
        [STAThread] public static int Main(string[] args) {
            try {
                if (!Environment.Is64BitProcess) throw new InvalidOperationException("Wymagany proces 64-bitowy.");
                if (args.Length == 3 && args[0] == "--window-worker") { WindowProbe.Worker(Int32.Parse(args[1]), args[2]); return 0; }
                if (args.Length == 2 && args[0] == "--self-test") { SelfTest.Run(args[1]); return 0; }
                if (args.Length >= 2 && (args[0] == "--offline" || args[0] == "--windows" || args[0] == "--memory" || args[0] == "--menu-buttons")) {
                    string root = args.Length >= 3 ? args[2] : Probe.DefaultRoot;
                    using (var cancel = new CancellationTokenSource(TimeSpan.FromMinutes(3))) {
                        Report report = args[0] == "--offline" ? Probe.Offline(root, cancel.Token)
                            : args[0] == "--memory" ? Probe.Memory(root, cancel.Token)
                            : args[0] == "--menu-buttons" ? Probe.Memory(root, cancel.Token, menuButtons: true)
                            : WindowProbe.RunIsolated(root, cancel.Token);
                        Reports.Save(report, args[1]); return report.Complete ? 0 : 2;
                    }
                }
                if (args.Length != 0) throw new ArgumentException("Nieznane argumenty programu.");
                Application.EnableVisualStyles(); Application.SetCompatibleTextRenderingDefault(false); Application.Run(new ProbeForm()); return 0;
            } catch (Exception e) {
                if (args.Length >= 2 && args[0].StartsWith("--")) {
                    try { Reports.Save(new Report { Mode = "error", Complete = false, Summary = e.ToString() }, args[args[0] == "--window-worker" ? 2 : 1]); } catch { }
                } else MessageBox.Show("Nie udało się uruchomić prototypu. " + e.Message, "EU5 Access", MessageBoxButtons.OK, MessageBoxIcon.Error);
                return 1;
            }
        }
    }
}
