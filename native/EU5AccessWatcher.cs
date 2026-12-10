using System;
using System.Diagnostics;
using System.IO;
using System.Text;
using System.Threading;

namespace EU5AccessNative {
    // User-session watcher: launch the existing hidden host once for each EU5 PID.
    // It does not touch game files or block game startup.
    internal static class Watcher {
        static readonly string Root = AppDomain.CurrentDomain.BaseDirectory;
        static readonly string LogPath = Path.Combine(Root, "reports", "watcher-last.txt");
        static void Log(string value) {
            try {
                Directory.CreateDirectory(Path.GetDirectoryName(LogPath));
                File.AppendAllText(LogPath, DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss") + " " + value + Environment.NewLine, Encoding.Unicode);
            } catch { }
        }
        static bool LaunchHost(int pid) {
            string host = Path.Combine(Root, "EU5AccessAutoHost.exe");
            if (!File.Exists(host)) { Log("Brak EU5AccessAutoHost.exe."); return false; }
            var info = new ProcessStartInfo(host, "--startup " + pid) {
                UseShellExecute = false,
                CreateNoWindow = true,
                WindowStyle = ProcessWindowStyle.Hidden
            };
            using (var child = Process.Start(info)) { }
            return true;
        }
        static int Main(string[] args) {
            if (args.Length != 0) return 2;
            bool acquired;
            using (var instance = new Mutex(true, "Local\\EU5AccessWatcher", out acquired)) {
                if (!acquired) return 0;
                Log("Nasłuch startu EU5 uruchomiony.");
                int lastPid = 0;
                for (;;) {
                    try {
                        Process[] games = Process.GetProcessesByName("eu5");
                        if (games.Length == 1) {
                            int pid = games[0].Id;
                            if (pid != lastPid) {
                                Log("Wykryto eu5.exe PID " + pid + "; uruchamiam ukryty host.");
                                if (LaunchHost(pid)) lastPid = pid;
                            }
                        } else if (games.Length == 0) lastPid = 0;
                        else Log("Więcej niż jeden eu5.exe; pomijam automatyczny odczyt.");
                        foreach (Process game in games) game.Dispose();
                    } catch (Exception error) { Log("Błąd nasłuchu: " + error.Message); }
                    Thread.Sleep(1500);
                }
            }
        }
    }
}
