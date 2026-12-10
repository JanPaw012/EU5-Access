using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Linq;
using System.Threading;

namespace EU5Access {
    public sealed class MenuWindowContextSnapshot {
        public bool Usable { get; set; }
        public bool ButtonsPresented { get; set; }
        public string Classification { get; set; }
        public string Reason { get; set; }
        public ulong MenuAddress { get; set; }
        public int ButtonCount { get; set; }
        public int WindowCount { get; set; }
    }
    public static class MenuWindowContext {
        const string ButtonArea = "Przyciski menu — diagnostyka";
        public const string MenuCandidate = "known_windows_menu_signature";
        public const string KnownWindowOpen = "known_window_open_signature";
        public const string Indeterminate = "indeterminate";

        static void Fail(Report report, string reason) {
            report.Complete = false;
            report.Summary = "Nie połączono listy menu ze stanem okien. " + reason
                + " Nie przedstawiono przycisków jako bieżącego menu.";
            report.Notes.Add(reason);
        }
        static bool SameWindows(WindowLayerStateSnapshot a, WindowLayerStateSnapshot b) {
            if (a == null || b == null || !a.Usable || !b.Usable || a.Pid != b.Pid
                || a.StartTicks != b.StartTicks || a.Module != b.Module || a.Hash != b.Hash
                || a.LayerAddress != b.LayerAddress || a.MenuAddress != b.MenuAddress
                || a.DirectChildren != b.DirectChildren || a.Windows == null || b.Windows == null
                || a.Windows.Count != b.Windows.Count) return false;
            var left = a.Windows.OrderBy(w => w.Address).ToArray();
            var right = b.Windows.OrderBy(w => w.Address).ToArray();
            for (int i = 0; i < left.Length; i++)
                if (left[i].Address != right[i].Address || left[i].Vtable != right[i].Vtable
                    || left[i].Parent != right[i].Parent || left[i].Name != right[i].Name
                    || left[i].WordD8 != right[i].WordD8 || left[i].Match != right[i].Match) return false;
            return true;
        }
        public static string Classify(WindowLayerStateSnapshot windows) {
            if (windows == null || !windows.Usable || windows.Windows == null) return Indeterminate;
            var settings = windows.Windows.Where(w => w.Name == "jomini_settings_window").Take(2).ToArray();
            var achievements = windows.Windows.Where(w => w.Name == "achievements_window").Take(2).ToArray();
            if (settings.Length != 1 || achievements.Length != 1) return Indeterminate;
            if (settings[0].Match == WindowLayerStates.OpenMatch
                || achievements[0].Match == WindowLayerStates.OpenMatch) return KnownWindowOpen;
            if (settings[0].Match == WindowLayerStates.MenuMatch
                && achievements[0].Match == WindowLayerStates.MenuMatch) return MenuCandidate;
            return Indeterminate;
        }
        static string Explain(WindowLayerStateSnapshot windows, string classification) {
            if (classification == KnownWindowOpen) {
                var open = windows.Windows.Where(w => w.Match == WindowLayerStates.OpenMatch
                    && (w.Name == "jomini_settings_window" || w.Name == "achievements_window"))
                    .Select(w => w.Name == "jomini_settings_window" ? "Ustawienia" : "Osiągnięcia");
                return "Sygnatura po otwarciu okna: " + String.Join(", ", open) + ".";
            }
            if (classification == MenuCandidate)
                return "Sygnatury okien Ustawień i Osiągnięć zgodne z wcześniejszym pomiarem przy menu.";
            return "Stan Ustawień lub Osiągnięć nie pasuje do obu potwierdzonych sygnatur menu; nie rozpoznano bieżącego kontekstu.";
        }
        public static void Run(Process process, ulong module, string hash,
            Dictionary<ulong, byte[]> chunks, Dictionary<ulong, string> classes,
            Func<ulong, int, byte[]> read, Report report, CancellationToken token) {
            report.Mode = "menu-buttons";
            var context = new MenuWindowContextSnapshot();
            report.MenuWindowContext = context;
            var first = new Report();
            WindowLayerStates.RunFocused(process, module, hash, chunks, classes, read, first, token);
            if (!first.Complete || first.WindowLayerStates == null || !first.WindowLayerStates.Usable) {
                Fail(report, "Pierwszy odczyt windows_layer jest niepełny.");
                report.Notes.AddRange(first.Notes); return;
            }
            var menu = new Report();
            MenuButtons.Run(process, module, hash, chunks, classes, read, menu, token);
            if (!menu.Complete || menu.MenuButtons == null || !menu.MenuButtons.Usable) {
                Fail(report, "Odczyt gałęzi mainmenu_panel jest niepełny.");
                report.Notes.AddRange(menu.Notes); return;
            }
            var last = new Report();
            WindowLayerStates.RunFocused(process, module, hash, chunks, classes, read, last, token);
            if (!last.Complete || !SameWindows(first.WindowLayerStates, last.WindowLayerStates)
                || first.WindowLayerStates.MenuAddress != menu.MenuButtons.MenuAddress) {
                Fail(report, "Stan okien lub tożsamość menu zmieniły się podczas odczytu przycisków.");
                report.Notes.AddRange(last.Notes); return;
            }
            report.MenuButtons = menu.MenuButtons;
            report.WindowLayerStates = last.WindowLayerStates;
            context.Usable = true;
            context.MenuAddress = menu.MenuButtons.MenuAddress;
            context.ButtonCount = menu.MenuButtons.Buttons.Count;
            context.WindowCount = last.WindowLayerStates.Windows.Count;
            context.Classification = Classify(last.WindowLayerStates);
            context.ButtonsPresented = context.Classification == MenuCandidate;
            context.Reason = Explain(last.WindowLayerStates, context.Classification);
            report.Entries.AddRange(last.Entries);
            report.Add(ButtonArea,
                context.ButtonsPresented ? "Kontekst: lista strukturalna menu" : "Lista przycisków nieprzedstawiona",
                context.Reason + Environment.NewLine
                + "Okna odczytano przed i po liście; ich adresy, tożsamości i u32 +0xD8 były takie same."
                + " To nie potwierdza bieżącej widoczności, braku zasłonięcia, fokusu ani aktywności przycisków."
                + (context.ButtonsPresented ? " Poniżej lista strukturalna bez aktywacji gry."
                    : " W pamięci zidentyfikowano " + context.ButtonCount + " przycisków, lecz nie umieszczono ich w liście wyników."),
                "menu_window_context_diagnostic");
            if (context.ButtonsPresented) report.Entries.AddRange(menu.Entries);
            report.Summary = context.ButtonsPresented
                ? "Połączono listę " + context.ButtonCount + " przycisków menu z " + context.WindowCount
                    + " oknami. Znane sygnatury Ustawień i Osiągnięć odpowiadają wcześniejszemu menu; aktywność, inne nakładki i widoczność nieustalone."
                : "Połączono odczyty menu i " + context.WindowCount + " okien. " + context.Reason
                    + " Nie przedstawiono " + context.ButtonCount + " przycisków jako bieżącego menu.";
            report.Notes.Add("Jedna pełna migawka kandydatów GUI; dwa wąskie odczyty windows_layer obejmują odczyt gałęzi menu."
                + " Migawka nie jest atomowa i nie sprawdza innych modalnych warstw. Bez OCR, sterowania grą i surowych bloków pamięci.");
            report.Notes.AddRange(menu.Notes);
            report.Notes.AddRange(last.Notes);
        }
    }
}
