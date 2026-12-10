using System;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.IO.Pipes;
using System.Linq;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using System.Threading;
using System.Web.Script.Serialization;

namespace EU5AccessNative {
    internal sealed class WindowItem {
        public ulong Address { get; set; }
        public ulong Vtable { get; set; }
        public ulong Parent { get; set; }
        public string Name { get; set; }
        public uint WordD8 { get; set; }
    }
    internal sealed class WindowSnapshot {
        public bool Usable { get; set; }
        public int Pid { get; set; }
        public long StartTicks { get; set; }
        public ulong Module { get; set; }
        public string Hash { get; set; }
        public ulong LayerAddress { get; set; }
        public ulong MenuAddress { get; set; }
        public WindowItem[] Windows { get; set; }
    }
    internal sealed class MenuSnapshot {
        public bool Usable { get; set; }
        public int Pid { get; set; }
        public long StartTicks { get; set; }
        public ulong Module { get; set; }
        public string Hash { get; set; }
        public ulong MenuAddress { get; set; }
    }
    internal sealed class MenuContext {
        public bool Usable { get; set; }
        public bool ButtonsPresented { get; set; }
        public string Classification { get; set; }
    }
    internal sealed class DiagnosticReport {
        public bool Complete { get; set; }
        public string ProbeVersion { get; set; }
        public WindowSnapshot WindowLayerStates { get; set; }
        public MenuSnapshot MenuButtons { get; set; }
        public MenuContext MenuWindowContext { get; set; }
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct NativeConfig {
        public uint Magic, Version, Pid, Reserved;
        public ulong SettingsAddress, SettingsVtable, SettingsParent;
        public ulong AchievementsAddress, AchievementsVtable, AchievementsParent;
    }

    internal static class Native {
        internal const uint ProcessAccess = 0x0002 | 0x0400 | 0x0008 | 0x0010 | 0x0020;
        internal const uint MemCommit = 0x1000, MemReserve = 0x2000, MemRelease = 0x8000, PageReadWrite = 0x04;
        internal const uint WaitObject0 = 0, WaitTimeout = 0x102;
        [DllImport("kernel32.dll", SetLastError = true)] internal static extern IntPtr OpenProcess(uint access, bool inherit, int pid);
        [DllImport("kernel32.dll", SetLastError = true)] internal static extern bool CloseHandle(IntPtr handle);
        [DllImport("kernel32.dll", SetLastError = true)] internal static extern IntPtr VirtualAllocEx(IntPtr process, IntPtr address, UIntPtr size, uint allocation, uint protect);
        [DllImport("kernel32.dll", SetLastError = true)] internal static extern bool VirtualFreeEx(IntPtr process, IntPtr address, UIntPtr size, uint freeType);
        [DllImport("kernel32.dll", SetLastError = true)] internal static extern bool WriteProcessMemory(IntPtr process, IntPtr address, byte[] bytes, UIntPtr size, out UIntPtr written);
        [DllImport("kernel32.dll", SetLastError = true)] internal static extern IntPtr CreateRemoteThread(IntPtr process, IntPtr attributes, UIntPtr stack,
            IntPtr start, IntPtr parameter, uint flags, out uint threadId);
        [DllImport("kernel32.dll", SetLastError = true)] internal static extern uint WaitForSingleObject(IntPtr handle, uint milliseconds);
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)] internal static extern IntPtr GetModuleHandleW(string name);
        [DllImport("kernel32.dll", CharSet = CharSet.Ansi, SetLastError = true)] internal static extern IntPtr GetProcAddress(IntPtr module, string name);
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)] internal static extern IntPtr LoadLibraryExW(string path, IntPtr file, uint flags);
        [DllImport("kernel32.dll", SetLastError = true)] internal static extern bool FreeLibrary(IntPtr module);
    }

    internal static class Program {
        const string ExpectedHash = "c0db888da5e132cd6ab50c2c531c7cae419488bea0054cf8ac348616332683ef";
        static string BuildPath(string name) { return Path.Combine(AppDomain.CurrentDomain.BaseDirectory, name); }
        static string PreparedManifest() { return BuildPath(Path.Combine("reports", "dll-prepared-last.txt")); }
        static ulong Number(IntPtr value) { return unchecked((ulong)value.ToInt64()); }
        static IntPtr Pointer(ulong value) { return new IntPtr(unchecked((long)value)); }
        static Exception Win32(string action) { return new InvalidOperationException(action + ": kod Windows " + Marshal.GetLastWin32Error()); }

        static Process Game() {
            var processes = Process.GetProcessesByName("eu5");
            if (processes.Length != 1) throw new InvalidOperationException("Wymagany dokładnie jeden działający eu5.exe; znaleziono " + processes.Length + ".");
            return processes[0];
        }

        static string CallPipe(int pid, string command, int timeout) {
            using (var pipe = new NamedPipeClientStream(".", "EU5Access-" + pid, PipeDirection.InOut, PipeOptions.None)) {
                pipe.Connect(timeout);
                pipe.ReadMode = PipeTransmissionMode.Message;
                byte[] request = Encoding.ASCII.GetBytes(command);
                pipe.Write(request, 0, request.Length);
                pipe.Flush();
                byte[] buffer = new byte[256];
                int total = 0, count;
                do {
                    count = pipe.Read(buffer, total, buffer.Length - total);
                    if (count <= 0) throw new IOException("Moduł DLL zakończył odpowiedź przedwcześnie.");
                    total += count;
                    if (total == buffer.Length && !pipe.IsMessageComplete) throw new IOException("Odpowiedź DLL przekroczyła limit.");
                } while (!pipe.IsMessageComplete);
                return Encoding.ASCII.GetString(buffer, 0, total);
            }
        }

        static string CallLoadedDll(int pid, string command) {
            try { return CallPipe(pid, command, 2000); }
            catch (TimeoutException) {
                throw new InvalidOperationException("Brak odpowiedzi modułu DLL w EU5. Najpierw uruchom »DLL - rozpocznij.cmd« przy potwierdzonym menu; jeśli już to zrobiłeś, przekaż komunikat z tamtej próby.");
            }
        }

        static DiagnosticReport RunBaseline(out string reportPath) {
            string probe = BuildPath("EU5AccessProbe-v063.exe");
            if (!File.Exists(probe)) throw new FileNotFoundException("Brak dotychczasowego czytnika.", probe);
            string folder = BuildPath("reports");
            Directory.CreateDirectory(folder);
            reportPath = Path.Combine(folder, DateTime.UtcNow.ToString("yyyyMMdd-HHmmss-fff") + "-dll-baseline.json");
            var info = new ProcessStartInfo(probe, "--menu-buttons \"" + reportPath + "\"");
            info.UseShellExecute = false;
            info.CreateNoWindow = true;
            using (var probeProcess = Process.Start(info)) {
                if (!probeProcess.WaitForExit(190000)) {
                    probeProcess.Kill();
                    throw new TimeoutException("Pełny odczyt przygotowujący DLL przekroczył 190 s.");
                }
            }
            if (!File.Exists(reportPath)) throw new InvalidOperationException("Czytnik nie zapisał raportu: " + reportPath);
            Console.WriteLine("Raport bazowy: " + reportPath);
            return ReadReport(reportPath);
        }

        static DiagnosticReport ReadPreparedReport() {
            string manifest = PreparedManifest();
            if (!File.Exists(manifest))
                throw new InvalidOperationException("Brak przygotowanego raportu. Najpierw uruchom »DLL - diagnoza A.cmd« przy menu.");
            string name = File.ReadAllText(manifest, Encoding.UTF8).Trim();
            if (name != Path.GetFileName(name) || !name.EndsWith("-dll-baseline.json", StringComparison.OrdinalIgnoreCase))
                throw new InvalidOperationException("Nieprawidłowa nazwa przygotowanego raportu.");
            string path = Path.Combine(BuildPath("reports"), name);
            if (!File.Exists(path)) throw new FileNotFoundException("Brak przygotowanego raportu.", path);
            Console.WriteLine("Raport przygotowany: " + path);
            return ReadReport(path);
        }

        static DiagnosticReport ReadReport(string path) {
            var serializer = new JavaScriptSerializer { MaxJsonLength = 32000000 };
            return serializer.Deserialize<DiagnosticReport>(File.ReadAllText(path, Encoding.UTF8));
        }

        static NativeConfig VerifyBaseline(DiagnosticReport report, Process game) {
            if (report == null || !report.Complete || report.WindowLayerStates == null || report.MenuButtons == null
                || report.MenuWindowContext == null || !report.WindowLayerStates.Usable || !report.MenuButtons.Usable
                || !report.MenuWindowContext.Usable)
                throw new InvalidOperationException("Raport jest niepełny lub nie ma stabilnego drzewa menu i okien; DLL nie zostanie załadowana.");
            var windows = report.WindowLayerStates;
            var menu = report.MenuButtons;
            if (windows.Pid != game.Id || menu.Pid != game.Id || windows.Pid != menu.Pid
                || windows.StartTicks != game.StartTime.ToUniversalTime().Ticks || windows.StartTicks != menu.StartTicks
                || windows.Module != Number(game.MainModule.BaseAddress) || windows.Module != menu.Module
                || windows.MenuAddress == 0 || windows.MenuAddress != menu.MenuAddress
                || windows.Hash != ExpectedHash || menu.Hash != ExpectedHash)
                throw new InvalidOperationException("Tożsamość procesu, modułu lub menu różni się od raportu; DLL nie zostanie załadowana.");
            string actualHash;
            using (var sha = SHA256.Create())
            using (var file = File.OpenRead(game.MainModule.FileName))
                actualHash = BitConverter.ToString(sha.ComputeHash(file)).Replace("-", "").ToLowerInvariant();
            if (actualHash != ExpectedHash) throw new InvalidOperationException("SHA-256 bieżącego eu5.exe jest nieznane; DLL nie zostanie załadowana.");
            if (windows.Windows == null) throw new InvalidOperationException("Brak listy okien w raporcie.");
            var settings = windows.Windows.Where(w => w.Name == "jomini_settings_window").ToArray();
            var achievements = windows.Windows.Where(w => w.Name == "achievements_window").ToArray();
            if (settings.Length != 1 || achievements.Length != 1 || settings[0].Vtable == 0
                || settings[0].Vtable != achievements[0].Vtable || settings[0].Parent != windows.LayerAddress
                || achievements[0].Parent != windows.LayerAddress)
                throw new InvalidOperationException("Okna Ustawień i Osiągnięć nie mają oczekiwanej tożsamości.");
            bool standardMenu = report.MenuWindowContext.ButtonsPresented
                && report.MenuWindowContext.Classification == "known_windows_menu_signature"
                && settings[0].WordD8 == 0x00004018 && achievements[0].WordD8 == 0x00024018;
            bool confirmedVariant = !report.MenuWindowContext.ButtonsPresented
                && report.MenuWindowContext.Classification == "indeterminate"
                && settings[0].WordD8 == 0xFF304018 && achievements[0].WordD8 == 0x00024018;
            if (!standardMenu && !confirmedVariant)
                throw new InvalidOperationException("Brak jednej z dwóch dokładnie potwierdzonych sygnatur menu; DLL nie zostanie załadowana.");
            if (confirmedVariant)
                Console.WriteLine("Dokładny wariant +0xD8 z potwierdzonego menu 28.09: FF304018/00024018. Nie oznacza to ogólnej widoczności przycisków.");
            return new NativeConfig { Magic = 0x45553541, Version = 1, Pid = (uint)game.Id,
                SettingsAddress = settings[0].Address, SettingsVtable = settings[0].Vtable, SettingsParent = settings[0].Parent,
                AchievementsAddress = achievements[0].Address, AchievementsVtable = achievements[0].Vtable,
                AchievementsParent = achievements[0].Parent };
        }

        static ProcessModule ModuleContaining(Process process, IntPtr function) {
            ulong address = Number(function);
            foreach (ProcessModule module in process.Modules) {
                ulong start = Number(module.BaseAddress);
                if (address >= start && address - start < (ulong)module.ModuleMemorySize) return module;
            }
            throw new InvalidOperationException("Nie znaleziono lokalnego modułu funkcji systemowej.");
        }

        static IntPtr RemoteFunction(Process game, string moduleName, string functionName) {
            IntPtr localModule = Native.GetModuleHandleW(moduleName);
            if (localModule == IntPtr.Zero) throw Win32("GetModuleHandleW");
            IntPtr localFunction = Native.GetProcAddress(localModule, functionName);
            if (localFunction == IntPtr.Zero) throw Win32("GetProcAddress");
            ProcessModule owner = ModuleContaining(Process.GetCurrentProcess(), localFunction);
            ProcessModule remote = game.Modules.Cast<ProcessModule>().SingleOrDefault(m =>
                String.Equals(m.ModuleName, owner.ModuleName, StringComparison.OrdinalIgnoreCase));
            if (remote == null) throw new InvalidOperationException("Brak modułu systemowego w procesie EU5: " + owner.ModuleName);
            return Pointer(Number(remote.BaseAddress) + Number(localFunction) - Number(owner.BaseAddress));
        }

        static byte[] Bytes(NativeConfig config) {
            int size = Marshal.SizeOf(typeof(NativeConfig));
            IntPtr memory = Marshal.AllocHGlobal(size);
            try {
                Marshal.StructureToPtr(config, memory, false);
                var bytes = new byte[size];
                Marshal.Copy(memory, bytes, 0, size);
                return bytes;
            } finally { Marshal.FreeHGlobal(memory); }
        }

        static void WriteRemote(IntPtr process, IntPtr address, byte[] bytes) {
            UIntPtr written;
            if (!Native.WriteProcessMemory(process, address, bytes, (UIntPtr)bytes.Length, out written)
                || written.ToUInt64() != (ulong)bytes.Length) throw Win32("WriteProcessMemory");
        }

        static IntPtr Allocate(IntPtr process, byte[] bytes) {
            IntPtr remote = Native.VirtualAllocEx(process, IntPtr.Zero, (UIntPtr)bytes.Length,
                Native.MemReserve | Native.MemCommit, Native.PageReadWrite);
            if (remote == IntPtr.Zero) throw Win32("VirtualAllocEx");
            try { WriteRemote(process, remote, bytes); return remote; }
            catch { Native.VirtualFreeEx(process, remote, UIntPtr.Zero, Native.MemRelease); throw; }
        }

        static void RunRemoteThread(IntPtr process, IntPtr function, IntPtr parameter, bool wait) {
            uint threadId;
            IntPtr thread = Native.CreateRemoteThread(process, IntPtr.Zero, UIntPtr.Zero,
                function, parameter, 0, out threadId);
            if (thread == IntPtr.Zero) throw Win32("CreateRemoteThread");
            try {
                if (wait && Native.WaitForSingleObject(thread, 10000) != Native.WaitObject0)
                    throw new TimeoutException("Zdalny LoadLibraryW nie zakończył się w 10 s.");
            } finally { Native.CloseHandle(thread); }
        }

        static ProcessModule FindRemoteDll(Process game, string path) {
            foreach (ProcessModule module in game.Modules)
                if (String.Equals(Path.GetFullPath(module.FileName), path, StringComparison.OrdinalIgnoreCase)) return module;
            return null;
        }

        static IntPtr ExportRva(string path) {
            IntPtr local = Native.LoadLibraryExW(path, IntPtr.Zero, 1); // DONT_RESOLVE_DLL_REFERENCES
            if (local == IntPtr.Zero) throw Win32("LoadLibraryExW DLL");
            try {
                IntPtr function = Native.GetProcAddress(local, "EU5AccessStart");
                if (function == IntPtr.Zero) throw Win32("GetProcAddress EU5AccessStart");
                return Pointer(Number(function) - Number(local));
            } finally { Native.FreeLibrary(local); }
        }

        static void Attach(Process game, NativeConfig config) {
            string dll = Path.GetFullPath(BuildPath("EU5AccessNative-v01.dll"));
            if (!File.Exists(dll)) throw new FileNotFoundException("Brak DLL EU5 Access.", dll);
            IntPtr handle = Native.OpenProcess(Native.ProcessAccess, false, game.Id);
            if (handle == IntPtr.Zero) throw Win32("OpenProcess eu5.exe");
            try {
                ProcessModule loaded = FindRemoteDll(game, dll);
                if (loaded == null) {
                    byte[] path = Encoding.Unicode.GetBytes(dll + "\0");
                    IntPtr remotePath = Allocate(handle, path);
                    try { RunRemoteThread(handle, RemoteFunction(game, "kernel32.dll", "LoadLibraryW"), remotePath, true); }
                    finally { Native.VirtualFreeEx(handle, remotePath, UIntPtr.Zero, Native.MemRelease); }
                    for (int i = 0; i < 25 && loaded == null; i++) {
                        Thread.Sleep(100);
                        game.Refresh();
                        loaded = FindRemoteDll(game, dll);
                    }
                    if (loaded == null) throw new InvalidOperationException("EU5 nie załadował DLL; moduł nie jest widoczny w procesie.");
                }
                IntPtr start = Pointer(Number(loaded.BaseAddress) + Number(ExportRva(dll)));
                IntPtr remoteConfig = Allocate(handle, Bytes(config));
                bool ready = false;
                try {
                    RunRemoteThread(handle, start, remoteConfig, false);
                    for (int i = 0; i < 50; i++) {
                        try {
                            string answer = CallPipe(game.Id, "PING", 100);
                            ready = answer == "OK version=1 pid=" + game.Id;
                            if (ready) break;
                        } catch (TimeoutException) { }
                        Thread.Sleep(100);
                    }
                    if (!ready) throw new InvalidOperationException("DLL została załadowana, ale nie odpowiada na PING.");
                } finally {
                    if (ready) Native.VirtualFreeEx(handle, remoteConfig, UIntPtr.Zero, Native.MemRelease);
                }
            } finally { Native.CloseHandle(handle); }
        }

        static void ReadState(int pid) {
            var timer = Stopwatch.StartNew();
            string answer = CallLoadedDll(pid, "READ");
            timer.Stop();
            Console.WriteLine("DLL: " + answer + "; czas odpowiedzi " + timer.ElapsedMilliseconds + " ms.");
            if (!answer.StartsWith("OK settings=", StringComparison.Ordinal))
                Console.WriteLine("Nie potwierdzono stanu; adresy lub wartości mogły się zmienić.");
            else if (answer == "OK settings=00004018 achievements=00024018")
                Console.WriteLine("Sygnatura zgodna z wcześniejszym pomiarem przy menu; widoczność innych warstw nieustalona.");
            else if (answer == "OK settings=FF304018 achievements=00024018")
                Console.WriteLine("Dokładna sygnatura zgodna z potwierdzonym menu 28.09; widoczność innych warstw nieustalona.");
            else if (answer == "OK settings=00004000 achievements=00024018")
                Console.WriteLine("Sygnatura zgodna z wcześniejszym pomiarem otwartych Ustawień; modalność nieustalona.");
            else if (answer == "OK settings=FF304000 achievements=00024018")
                Console.WriteLine("Dokładna sygnatura zgodna z potwierdzonymi otwartymi Ustawieniami 28.09; modalność nieustalona.");
            else Console.WriteLine("Nieznana sygnatura okien; nie klasyfikuję ekranu.");
        }

        static void SelfTestInjection() {
            string targetPath = BuildPath("EU5AccessNativeTarget.exe");
            if (!File.Exists(targetPath)) throw new FileNotFoundException("Brak procesu testowego.", targetPath);
            var info = new ProcessStartInfo(targetPath) { UseShellExecute = false,
                RedirectStandardOutput = true, CreateNoWindow = true };
            using (var target = Process.Start(info)) {
                try {
                    string line = target.StandardOutput.ReadLine();
                    string[] parts = line == null ? new string[0] : line.Split(' ');
                    if (parts.Length != 2) throw new InvalidOperationException("Proces testowy nie zwrócił adresów.");
                    ulong settings = UInt64.Parse(parts[0], CultureInfo.InvariantCulture);
                    ulong achievements = UInt64.Parse(parts[1], CultureInfo.InvariantCulture);
                    var config = new NativeConfig { Magic = 0x45553541, Version = 1, Pid = (uint)target.Id,
                        SettingsAddress = settings, SettingsVtable = 0x12345000, SettingsParent = 0x12346000,
                        AchievementsAddress = achievements, AchievementsVtable = 0x12345000, AchievementsParent = 0x12346000 };
                    Attach(target, config);
                    string answer = CallPipe(target.Id, "READ", 2000);
                    if (answer != "OK settings=00004018 achievements=00024018")
                        throw new InvalidOperationException("Błędny odczyt po zdalnym załadowaniu DLL: " + answer);
                    if (CallPipe(target.Id, "STOP", 2000) != "OK stopped")
                        throw new InvalidOperationException("DLL nie potwierdziła zatrzymania.");
                    Console.WriteLine("Loader self-test: zdalne załadowanie, odczyt i zatrzymanie DLL OK.");
                } finally {
                    if (!target.HasExited) { target.Kill(); target.WaitForExit(5000); }
                }
            }
        }

        public static int Main(string[] args) {
            try {
                if (!Environment.Is64BitProcess) throw new InvalidOperationException("Wymagany proces x64.");
                if (args.Length == 1 && args[0] == "--self-test-inject") { SelfTestInjection(); return 0; }
                if (args.Length == 2 && args[0] == "--inspect-report") {
                    var report = ReadReport(args[1]);
                    if (report == null || report.WindowLayerStates == null || report.MenuButtons == null
                        || report.MenuWindowContext == null || report.WindowLayerStates.Windows == null)
                        throw new InvalidOperationException("Raport nie zawiera wymaganych sekcji.");
                    Console.WriteLine("Raport " + report.ProbeVersion + ": Complete=" + report.Complete
                        + ", PID=" + report.WindowLayerStates.Pid + ", okna=" + report.WindowLayerStates.Windows.Length
                        + ", kontekst=" + report.MenuWindowContext.Classification + ". Bez wstrzykiwania DLL.");
                    return 0;
                }
                if (args.Length == 2 && args[0] == "--adopt-report") {
                    string path = Path.GetFullPath(args[1]);
                    string folder = Path.GetFullPath(BuildPath("reports"));
                    string name = Path.GetFileName(path);
                    if (!String.Equals(Path.GetDirectoryName(path), folder, StringComparison.OrdinalIgnoreCase)
                        || !name.EndsWith("-dll-baseline.json", StringComparison.OrdinalIgnoreCase))
                        throw new InvalidOperationException("Można przyjąć tylko raport bazowy z katalogu build\\reports.");
                    using (var game = Game()) {
                        if (FindRemoteDll(game, Path.GetFullPath(BuildPath("EU5AccessNative-v01.dll"))) != null)
                            throw new InvalidOperationException("DLL jest już załadowana; nie przygotowuję ponownej fazy B.");
                        VerifyBaseline(ReadReport(path), game);
                        File.WriteAllText(PreparedManifest(), name, new UTF8Encoding(false));
                        Console.WriteLine("Przyjęto istniejący raport A dla PID " + game.Id + ". Bez skanu i bez ładowania DLL. Faza B jest gotowa.");
                        return 0;
                    }
                }
                if (args.Length != 1 || !new[] { "--attach", "--read", "--stop", "--scan-only", "--attach-prepared" }.Contains(args[0]))
                    throw new ArgumentException("Użycie: EU5AccessLoader-v02.exe --attach | --read | --stop | --scan-only | --attach-prepared | --adopt-report plik.json | --inspect-report plik.json");
                using (var game = Game()) {
                    if (args[0] == "--read") { ReadState(game.Id); return 0; }
                    if (args[0] == "--stop") { Console.WriteLine("DLL: " + CallLoadedDll(game.Id, "STOP")); return 0; }
                    string dll = Path.GetFullPath(BuildPath("EU5AccessNative-v01.dll"));
                    if (args[0] == "--scan-only") {
                        if (FindRemoteDll(game, dll) != null)
                            throw new InvalidOperationException("DLL jest już załadowana; faza A wymaga nowej sesji EU5 bez DLL.");
                        string manifest = PreparedManifest();
                        if (File.Exists(manifest)) File.Delete(manifest);
                        Console.WriteLine("Faza A: jeden skan menu, bez ładowania DLL i bez odczytu przez DLL.");
                        string reportPath;
                        DiagnosticReport report = RunBaseline(out reportPath);
                        VerifyBaseline(report, game);
                        File.WriteAllText(manifest, Path.GetFileName(reportPath), new UTF8Encoding(false));
                        Console.WriteLine("Faza A gotowa. DLL nie została załadowana. Zamknij Notatnik i sprawdź powrót do EU5 przed fazą B.");
                        return 0;
                    }
                    if (args[0] == "--attach-prepared") {
                        if (FindRemoteDll(game, dll) != null)
                            throw new InvalidOperationException("DLL jest już załadowana; nie powtarzam fazy B.");
                        NativeConfig prepared = VerifyBaseline(ReadPreparedReport(), game);
                        Attach(game, prepared);
                        Console.WriteLine("Faza B gotowa. DLL załadowana do PID " + game.Id + " bez ponownego skanu i bez komendy READ. Zamknij Notatnik i sprawdź powrót do EU5.");
                        return 0;
                    }
                    try {
                        if (CallPipe(game.Id, "PING", 100) == "OK version=1 pid=" + game.Id) {
                            Console.WriteLine("DLL już działa w bieżącym EU5; bez ponownego skanu.");
                            ReadState(game.Id); return 0;
                        }
                    } catch (TimeoutException) { }
                    Console.WriteLine("Nie wykryto aktywnej DLL. Rozpoczynam jednorazowy pełny odczyt menu; może potrwać kilkadziesiąt sekund.");
                    string freshReportPath;
                    var baseline = RunBaseline(out freshReportPath);
                    NativeConfig config = VerifyBaseline(baseline, game);
                    Attach(game, config);
                    Console.WriteLine("DLL załadowana do PID " + game.Id + ". Nie zmieniono plików gry.");
                    ReadState(game.Id);
                    return 0;
                }
            } catch (Exception error) {
                Console.Error.WriteLine("EU5 Access DLL: " + error.Message);
                return 1;
            }
        }
    }
}
