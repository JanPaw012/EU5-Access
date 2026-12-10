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
        public MenuTextAnchor SettingsTextAnchor { get; set; }
        public MenuButtonItem[] Buttons { get; set; }
    }
    internal sealed class MenuButtonItem {
        public ulong Address { get; set; }
        public string Name { get; set; }
        public string[] DescendantTexts { get; set; }
    }
    internal sealed class MenuTextAnchor {
        public ulong ButtonAddress { get; set; }
        public ulong ButtonVtable { get; set; }
        public ulong ButtonParent { get; set; }
        public ulong TextAddress { get; set; }
        public ulong TextVtable { get; set; }
        public ulong TextParent { get; set; }
        public string Text { get; set; }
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
        public ulong ButtonAddress, ButtonVtable, ButtonParent;
        public ulong TextAddress, TextVtable, TextParent;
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
        static string PreparedManifest() { return BuildPath(Path.Combine("reports", "dll-v04-prepared-last.txt")); }
        static string PreviousManifest() { return BuildPath(Path.Combine("reports", "dll-v03-prepared-last.txt")); }
        static bool OldDllLoaded(Process game) {
            return FindRemoteDll(game, Path.GetFullPath(BuildPath("EU5AccessNative-v01.dll"))) != null
                || FindRemoteDll(game, Path.GetFullPath(BuildPath("EU5AccessNative-v02.dll"))) != null;
        }
        static ulong Number(IntPtr value) { return unchecked((ulong)value.ToInt64()); }
        static IntPtr Pointer(ulong value) { return new IntPtr(unchecked((long)value)); }
        static Exception Win32(string action) { return new InvalidOperationException(action + ": kod Windows " + Marshal.GetLastWin32Error()); }
        [UnmanagedFunctionPointer(CallingConvention.Winapi)]
        delegate uint TestNvda();
        [UnmanagedFunctionPointer(CallingConvention.Winapi, CharSet = CharSet.Unicode)]
        delegate uint SpeakNvda([MarshalAs(UnmanagedType.LPWStr)] string text);

        static void SpeakWithNvda(string message) {
            string client = BuildPath(Path.Combine("third_party", Path.Combine("nvda-controller-client-2026.2",
                Path.Combine("x64", "nvdaControllerClient.dll"))));
            if (!File.Exists(client)) throw new FileNotFoundException("Brak oficjalnego klienta NVDA 2026.2 x64.", client);
            IntPtr library = Native.LoadLibraryExW(client, IntPtr.Zero, 0);
            if (library == IntPtr.Zero) throw Win32("LoadLibraryExW NVDA Controller Client");
            try {
                IntPtr testAddress = Native.GetProcAddress(library, "nvdaController_testIfRunning");
                IntPtr speakAddress = Native.GetProcAddress(library, "nvdaController_speakText");
                if (testAddress == IntPtr.Zero || speakAddress == IntPtr.Zero)
                    throw new InvalidOperationException("Pakiet Controller Client nie ma wymaganych eksportów.");
                var test = (TestNvda)Marshal.GetDelegateForFunctionPointer(testAddress, typeof(TestNvda));
                var speak = (SpeakNvda)Marshal.GetDelegateForFunctionPointer(speakAddress, typeof(SpeakNvda));
                uint ready = test();
                if (ready != 0) throw new InvalidOperationException("NVDA nie odpowiada; kod Controller Client " + ready + ".");
                uint result = speak(message);
                if (result != 0) throw new InvalidOperationException("NVDA odrzuciło komunikat; kod " + result + ".");
            } finally { Native.FreeLibrary(library); }
        }
        static void CheckControllerPackage() {
            string client = BuildPath(Path.Combine("third_party", Path.Combine("nvda-controller-client-2026.2",
                Path.Combine("x64", "nvdaControllerClient.dll"))));
            if (!File.Exists(client)) throw new FileNotFoundException("Brak pakietu NVDA Controller Client.", client);
            IntPtr library = Native.LoadLibraryExW(client, IntPtr.Zero, 0);
            if (library == IntPtr.Zero) throw Win32("LoadLibraryExW NVDA Controller Client");
            try {
                if (Native.GetProcAddress(library, "nvdaController_testIfRunning") == IntPtr.Zero
                    || Native.GetProcAddress(library, "nvdaController_speakText") == IntPtr.Zero)
                    throw new InvalidOperationException("Pakiet nie ma wymaganych eksportów NVDA.");
            } finally { Native.FreeLibrary(library); }
            Console.WriteLine("Pakiet Controller Client 2026.2 x64 załadował się i ma wymagane eksporty. Nie wysłano mowy.");
        }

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
                return new UTF8Encoding(false, true).GetString(buffer, 0, total);
            }
        }

        static string CallLoadedDll(int pid, string command) {
            try { return CallPipe(pid, command, 2000); }
            catch (TimeoutException) {
                throw new InvalidOperationException("Brak odpowiedzi modułu DLL w EU5. Najpierw uruchom »DLL - rozpocznij.cmd« przy potwierdzonym menu; jeśli już to zrobiłeś, przekaż komunikat z tamtej próby.");
            }
        }

        static DiagnosticReport RunBaseline(out string reportPath) {
            string probe = BuildPath("EU5AccessProbe-v064.exe");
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
            var anchor = menu.SettingsTextAnchor;
            if (anchor == null || menu.Buttons == null || anchor.ButtonAddress == 0 || anchor.TextAddress == 0
                || anchor.ButtonVtable == 0 || anchor.TextVtable == 0 || anchor.ButtonParent == 0 || anchor.TextParent == 0
                || String.IsNullOrWhiteSpace(anchor.Text) || Encoding.UTF8.GetByteCount(anchor.Text) > 90
                || menu.Buttons.Count(b => b.Address == anchor.ButtonAddress && b.Name == "settings_button"
                    && b.DescendantTexts != null && b.DescendantTexts.Contains(anchor.Text)) != 1)
                throw new InvalidOperationException("Raport nie zawiera jednoznacznej kotwicy tekstu Ustawień; nie ładuję nowej DLL.");
            return new NativeConfig { Magic = 0x45553541, Version = 3, Pid = (uint)game.Id,
                SettingsAddress = settings[0].Address, SettingsVtable = settings[0].Vtable, SettingsParent = settings[0].Parent,
                AchievementsAddress = achievements[0].Address, AchievementsVtable = achievements[0].Vtable,
                AchievementsParent = achievements[0].Parent,
                ButtonAddress = anchor.ButtonAddress, ButtonVtable = anchor.ButtonVtable, ButtonParent = anchor.ButtonParent,
                TextAddress = anchor.TextAddress, TextVtable = anchor.TextVtable, TextParent = anchor.TextParent };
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
            string dll = Path.GetFullPath(BuildPath("EU5AccessNative-v03.dll"));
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
                            ready = answer == "OK version=3 pid=" + game.Id;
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

        static void SpeakSettings(Process game) {
            DiagnosticReport report = ReadPreparedReport();
            VerifyBaseline(report, game);
            if (CallLoadedDll(game.Id, "PING") != "OK version=3 pid=" + game.Id)
                throw new InvalidOperationException("Nowa DLL nie odpowiada; uruchom fazę B po nowej fazie A.");
            string answer = CallLoadedDll(game.Id, "READ_LABEL");
            if (!answer.StartsWith("OK label=", StringComparison.Ordinal))
                throw new InvalidOperationException("DLL nie potwierdziła bieżącego kontekstu menu lub stabilnego tekstu: " + answer);
            string label = answer.Substring("OK label=".Length);
            if (label != report.MenuButtons.SettingsTextAnchor.Text)
                throw new InvalidOperationException("Bieżący tekst różni się od raportu A; nie przekazuję go do NVDA.");
            string spoken = "Z pamięci EU5: " + label + ". Widoczność przycisku nieustalona.";
            SpeakWithNvda(spoken);
            Console.WriteLine("NVDA: przekazano bieżący tekst kotwicy menu: " + label
                + ". To nie potwierdza widoczności ani aktywności przycisku.");
        }

        static void UpgradePreviousDll(Process game) {
            string nextDll = Path.GetFullPath(BuildPath("EU5AccessNative-v03.dll"));
            string previousDll = Path.GetFullPath(BuildPath("EU5AccessNative-v02.dll"));
            if (!File.Exists(nextDll)) throw new FileNotFoundException("Brak poprawionej DLL.", nextDll);
            if (FindRemoteDll(game, nextDll) != null)
                throw new InvalidOperationException("Poprawiona DLL już jest załadowana; użyj osobno polecenia mowy.");
            if (FindRemoteDll(game, previousDll) == null ||
                CallLoadedDll(game.Id, "PING") != "OK version=2 pid=" + game.Id)
                throw new InvalidOperationException("Nie znaleziono działającej DLL v02 w bieżącej sesji.");
            string oldManifest = PreviousManifest();
            if (!File.Exists(oldManifest)) throw new InvalidOperationException("Brak manifestu raportu A wersji poprzedniej.");
            string name = File.ReadAllText(oldManifest, Encoding.UTF8).Trim();
            if (name != Path.GetFileName(name) || !name.EndsWith("-dll-baseline.json", StringComparison.OrdinalIgnoreCase))
                throw new InvalidOperationException("Nieprawidłowa nazwa raportu A.");
            string reportPath = Path.Combine(BuildPath("reports"), name);
            DiagnosticReport report = ReadReport(reportPath);
            NativeConfig config = VerifyBaseline(report, game);
            string state = CallLoadedDll(game.Id, "READ");
            if (state != "OK settings=00004018 achievements=00024018"
                && state != "OK settings=FF304018 achievements=00024018")
                throw new InvalidOperationException("Bieżąca sygnatura nie odpowiada potwierdzonemu menu: " + state);
            if (CallLoadedDll(game.Id, "STOP") != "OK stopped")
                throw new InvalidOperationException("Stara DLL nie potwierdziła zatrzymania.");
            bool gone = false;
            for (int i = 0; i < 30; i++) {
                Thread.Sleep(100);
                game.Refresh();
                if (FindRemoteDll(game, previousDll) == null) { gone = true; break; }
            }
            if (!gone) throw new InvalidOperationException("Stara DLL nie została zwolniona; nie ładuję drugiej.");
            File.WriteAllText(PreparedManifest(), name, new UTF8Encoding(false));
            Attach(game, config);
            Console.WriteLine("Wymieniono DLL v02 na v03 w tym samym PID bez pełnego skanu.");
            SpeakSettings(game);
        }

        static void SelfTestInjection() {
            string targetPath = BuildPath("EU5AccessNativeTarget-v03.exe");
            if (!File.Exists(targetPath)) throw new FileNotFoundException("Brak procesu testowego.", targetPath);
            var info = new ProcessStartInfo(targetPath) { UseShellExecute = false,
                RedirectStandardOutput = true, CreateNoWindow = true };
            using (var target = Process.Start(info)) {
                try {
                    string line = target.StandardOutput.ReadLine();
                    string[] parts = line == null ? new string[0] : line.Split(' ');
                    if (parts.Length != 4) throw new InvalidOperationException("Proces testowy nie zwrócił adresów.");
                    ulong settings = UInt64.Parse(parts[0], CultureInfo.InvariantCulture);
                    ulong achievements = UInt64.Parse(parts[1], CultureInfo.InvariantCulture);
                    ulong button = UInt64.Parse(parts[2], CultureInfo.InvariantCulture);
                    ulong text = UInt64.Parse(parts[3], CultureInfo.InvariantCulture);
                    var config = new NativeConfig { Magic = 0x45553541, Version = 3, Pid = (uint)target.Id,
                        SettingsAddress = settings, SettingsVtable = 0x12345000, SettingsParent = 0x12346000,
                        AchievementsAddress = achievements, AchievementsVtable = 0x12345000, AchievementsParent = 0x12346000,
                        ButtonAddress = button, ButtonVtable = 0x12347000, ButtonParent = 0x12348000,
                        TextAddress = text, TextVtable = 0x12349000, TextParent = button };
                    Attach(target, config);
                    string answer = CallPipe(target.Id, "READ", 2000);
                    if (answer != "OK settings=00004018 achievements=00024018")
                        throw new InvalidOperationException("Błędny odczyt po zdalnym załadowaniu DLL: " + answer);
                    if (CallPipe(target.Id, "READ_LABEL", 2000) != "OK label=Ustawienia")
                        throw new InvalidOperationException("DLL nie odczytała tekstu menu w procesie testowym.");
                    if (CallPipe(target.Id, "STOP", 2000) != "OK stopped")
                        throw new InvalidOperationException("DLL nie potwierdziła zatrzymania.");
                    Console.WriteLine("Loader self-test: zdalne załadowanie, bieżący tekst menu i zatrzymanie DLL OK.");
                } finally {
                    if (!target.HasExited) { target.Kill(); target.WaitForExit(5000); }
                }
            }
        }

        public static int Main(string[] args) {
            try {
                if (!Environment.Is64BitProcess) throw new InvalidOperationException("Wymagany proces x64.");
                if (args.Length == 1 && args[0] == "--self-test-controller") { CheckControllerPackage(); return 0; }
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
                        if (FindRemoteDll(game, Path.GetFullPath(BuildPath("EU5AccessNative-v03.dll"))) != null || OldDllLoaded(game))
                            throw new InvalidOperationException("DLL jest już załadowana; nie przygotowuję ponownej fazy B.");
                        VerifyBaseline(ReadReport(path), game);
                        File.WriteAllText(PreparedManifest(), name, new UTF8Encoding(false));
                        Console.WriteLine("Przyjęto istniejący raport A dla PID " + game.Id + ". Bez skanu i bez ładowania DLL. Faza B jest gotowa.");
                        return 0;
                    }
                }
                if (args.Length != 1 || !new[] { "--attach", "--read", "--stop", "--scan-only", "--attach-prepared", "--speak-settings", "--upgrade-v02" }.Contains(args[0]))
                    throw new ArgumentException("Użycie: EU5AccessLoader-v04.exe --upgrade-v02 | --scan-only | --attach-prepared | --speak-settings | --read | --stop | --adopt-report plik.json | --inspect-report plik.json");
                using (var game = Game()) {
                    if (args[0] == "--upgrade-v02") { UpgradePreviousDll(game); return 0; }
                    if (args[0] == "--speak-settings") { SpeakSettings(game); return 0; }
                    if (args[0] == "--read") { ReadState(game.Id); return 0; }
                    if (args[0] == "--stop") { Console.WriteLine("DLL: " + CallLoadedDll(game.Id, "STOP")); return 0; }
                    string dll = Path.GetFullPath(BuildPath("EU5AccessNative-v03.dll"));
                    if (args[0] == "--scan-only") {
                        if (FindRemoteDll(game, dll) != null || OldDllLoaded(game))
                            throw new InvalidOperationException("DLL jest już załadowana; faza A wymaga sesji bez DLL.");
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
                        if (FindRemoteDll(game, dll) != null || OldDllLoaded(game))
                            throw new InvalidOperationException("DLL jest już załadowana; nie powtarzam fazy B.");
                        NativeConfig prepared = VerifyBaseline(ReadPreparedReport(), game);
                        Attach(game, prepared);
                        Console.WriteLine("Faza B gotowa. DLL załadowana do PID " + game.Id + " bez ponownego skanu i bez komendy READ. Zamknij Notatnik i sprawdź powrót do EU5.");
                        return 0;
                    }
                    try {
                        if (CallPipe(game.Id, "PING", 100) == "OK version=3 pid=" + game.Id) {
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
