using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using System.Threading;

namespace EU5AccessNative {
    // Starts from EU5's VERSION.dll proxy. It never creates a console window.
    internal static class AutoHost {
        const string ExpectedHash = "c0db888da5e132cd6ab50c2c531c7cae419488bea0054cf8ac348616332683ef";
        const int ForegroundWaitMs = 600000;
        static readonly List<string> lines = new List<string>();
        static string Root { get { return AppDomain.CurrentDomain.BaseDirectory; } }
        static string ReportPath { get { return Path.Combine(Root, "reports", "autostart-last.txt"); } }

        [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
        [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr window, out uint processId);

        static void Log(string message) {
            lines.Add(DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss") + " " + message);
            Directory.CreateDirectory(Path.GetDirectoryName(ReportPath));
            File.WriteAllLines(ReportPath, lines, Encoding.Unicode);
        }

        static Process Game(int requestedPid) {
            if (requestedPid > 0) {
                Process selected = Process.GetProcessById(requestedPid);
                if (!String.Equals(selected.ProcessName, "eu5", StringComparison.OrdinalIgnoreCase)) {
                    selected.Dispose();
                    throw new InvalidOperationException("PID nie należy do eu5.exe.");
                }
                return selected;
            }
            Process[] found = Process.GetProcessesByName("eu5");
            if (found.Length != 1) throw new InvalidOperationException("Oczekiwano jednego eu5.exe, znaleziono " + found.Length + ".");
            return found[0];
        }

        static void VerifyGame(Process game) {
            string actual;
            using (var sha = SHA256.Create())
            using (var stream = File.OpenRead(game.MainModule.FileName))
                actual = BitConverter.ToString(sha.ComputeHash(stream)).Replace("-", "").ToLowerInvariant();
            if (actual != ExpectedHash) throw new InvalidOperationException("Nieznany SHA-256 eu5.exe; pominięto automatyczne ładowanie.");
        }

        static bool IsGameForeground(int pid) {
            IntPtr window = GetForegroundWindow();
            uint foregroundPid;
            return window != IntPtr.Zero && GetWindowThreadProcessId(window, out foregroundPid) != 0 && foregroundPid == (uint)pid;
        }

        static void WaitForGameForeground(Process game, int stableMs) {
            Stopwatch limit = Stopwatch.StartNew();
            Stopwatch stable = new Stopwatch();
            while (limit.ElapsedMilliseconds < ForegroundWaitMs) {
                game.Refresh();
                if (game.HasExited) throw new InvalidOperationException("EU5 zamknięto przed odczytem.");
                if (game.MainWindowHandle != IntPtr.Zero && IsGameForeground(game.Id)) {
                    if (!stable.IsRunning) stable.Start();
                    if (stable.ElapsedMilliseconds >= stableMs) return;
                } else stable.Reset();
                Thread.Sleep(500);
            }
            throw new TimeoutException("EU5 nie było na pierwszym planie przez 10 minut; pominięto odczyt.");
        }

        static void RunLoader(string option, int timeoutMs) {
            string loader = Path.Combine(Root, "EU5AccessLoader-v04.exe");
            if (!File.Exists(loader)) throw new FileNotFoundException("Brak loadera v04.", loader);
            var info = new ProcessStartInfo(loader, option) {
                UseShellExecute = false,
                CreateNoWindow = true,
                WindowStyle = ProcessWindowStyle.Hidden,
                RedirectStandardOutput = true,
                RedirectStandardError = true,
                StandardOutputEncoding = Encoding.UTF8,
                StandardErrorEncoding = Encoding.UTF8
            };
            using (var process = Process.Start(info)) {
                if (!process.WaitForExit(timeoutMs)) {
                    process.Kill();
                    throw new TimeoutException("Przekroczono limit etapu " + option + ".");
                }
                string output = process.StandardOutput.ReadToEnd().Trim();
                string error = process.StandardError.ReadToEnd().Trim();
                if (output.Length != 0) Log(option + ": " + output.Replace(Environment.NewLine, " | "));
                if (error.Length != 0) Log(option + " błąd: " + error.Replace(Environment.NewLine, " | "));
                if (process.ExitCode != 0) throw new InvalidOperationException("Etap " + option + " zakończył się kodem " + process.ExitCode + ".");
            }
        }

        static int Main(string[] args) {
            try {
                if (args.Length < 1 || args.Length > 2 || args[0] != "--startup") return 2;
                int requestedPid = 0;
                if (args.Length == 2 && (!Int32.TryParse(args[1], out requestedPid) || requestedPid <= 0)) return 2;
                Log("Automatyczne ładowanie rozpoczęte; bez okna terminalu.");
                using (var game = Game(requestedPid)) {
                    bool acquired;
                    using (var instance = new Mutex(true, "Local\\EU5AccessAutoHost-" + game.Id, out acquired)) {
                        if (!acquired) { Log("Host już pracuje dla tego PID; pomijam duplikat."); return 0; }
                    Log("PID " + game.Id + "; sprawdzam wersję gry.");
                    VerifyGame(game);
                    WaitForGameForeground(game, 5000);
                    Log("EU5 ma fokus. Rozpoczynam jeden skan bazowy menu.");
                    RunLoader("--scan-only", 195000);
                    RunLoader("--attach-prepared", 20000);
                    Log("DLL v03 działa w EU5. Czekam na stabilny fokus przed komunikatem NVDA.");
                    WaitForGameForeground(game, 1500);
                    Thread.Sleep(800);
                    if (!IsGameForeground(game.Id)) WaitForGameForeground(game, 1500);
                    RunLoader("--speak-settings", 10000);
                    Log("Przekazano etykietę do NVDA przy fokusie EU5.");
                    }
                }
                return 0;
            } catch (Exception error) {
                try { Log("Zatrzymano: " + error.Message); } catch { }
                return 1;
            }
        }
    }
}
