using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Diagnostics;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;

namespace EU5Access {
    public static class Native {
        [StructLayout(LayoutKind.Sequential)] public struct Region {
            public IntPtr Base, AllocationBase; public uint AllocationProtect;
            public UIntPtr Size; public uint State, Protect, Type;
        }
        [DllImport("kernel32.dll", SetLastError = true)] public static extern IntPtr OpenProcess(uint access, bool inherit, int pid);
        [DllImport("kernel32.dll", SetLastError = true)] public static extern bool ReadProcessMemory(IntPtr h, IntPtr at, byte[] bytes, UIntPtr size, out UIntPtr read);
        [DllImport("kernel32.dll", SetLastError = true)] public static extern UIntPtr VirtualQueryEx(IntPtr h, IntPtr at, out Region region, UIntPtr size);
        [DllImport("kernel32.dll")] public static extern bool CloseHandle(IntPtr h);
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)] public static extern bool QueryFullProcessImageName(IntPtr h, int flags, StringBuilder path, ref int size);
        public delegate bool EnumProc(IntPtr window, IntPtr param);
        [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc proc, IntPtr param);
        [DllImport("user32.dll")] public static extern bool EnumChildWindows(IntPtr parent, EnumProc proc, IntPtr param);
        [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr window, out uint pid);
        [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr window);
        [DllImport("user32.dll")] public static extern bool IsWindowEnabled(IntPtr window);
        [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
        [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern int GetClassName(IntPtr window, StringBuilder text, int max);
        [DllImport("user32.dll", CharSet = CharSet.Unicode, SetLastError = true)] public static extern IntPtr SendMessageTimeout(IntPtr window, uint message, UIntPtr wparam, StringBuilder text, uint flags, uint timeout, out UIntPtr result);
        public static string ClassName(IntPtr window) {
            var text = new StringBuilder(256); GetClassName(window, text, text.Capacity); return text.ToString();
        }
        public static string WindowText(IntPtr window) {
            var text = new StringBuilder(8192); UIntPtr result;
            if (SendMessageTimeout(window, 0xD, (UIntPtr)text.Capacity, text, 2, 100, out result) == IntPtr.Zero) return "";
            return text.ToString();
        }
        public static Process FindGame(string expectedPath) {
            var matches = new List<Process>();
            foreach (var p in Process.GetProcessesByName("eu5")) {
                IntPtr h = OpenProcess(0x1000, false, p.Id);
                if (h == IntPtr.Zero) { p.Dispose(); throw new Win32Exception(Marshal.GetLastWin32Error(), "Nie można sprawdzić procesu EU5."); }
                try {
                    int size = 32768; var text = new StringBuilder(size);
                    if (!QueryFullProcessImageName(h, 0, text, ref size)) throw new Win32Exception(Marshal.GetLastWin32Error());
                    if (String.Equals(Path.GetFullPath(text.ToString()), Path.GetFullPath(expectedPath), StringComparison.OrdinalIgnoreCase)) matches.Add(p);
                    else p.Dispose();
                } finally { CloseHandle(h); }
            }
            if (matches.Count > 1) { foreach (var p in matches) p.Dispose(); throw new InvalidOperationException("Działa kilka procesów EU5. Pozostaw jeden proces i powtórz odczyt."); }
            return matches.Count == 0 ? null : matches[0];
        }
    }
    public sealed class ProcessMemory : IDisposable {
        readonly IntPtr handle;
        public ProcessMemory(int pid) {
            // Query + read only. No write, injection, debug privilege or remote execution.
            handle = Native.OpenProcess(0x410, false, pid);
            if (handle == IntPtr.Zero) throw new Win32Exception(Marshal.GetLastWin32Error(), "Odmowa odczytu pamięci EU5.");
        }
        public byte[] Read(ulong at, int size) {
            if (at < 65536 || at > 0x7fffffffffff || size < 0 || size > 0x200000) return null;
            var bytes = new byte[size]; UIntPtr read;
            if (!Native.ReadProcessMemory(handle, new IntPtr((long)at), bytes, (UIntPtr)size, out read) || read.ToUInt64() != (ulong)size) return null;
            return bytes;
        }
        public Dictionary<ulong, string> Scan(Dictionary<ulong, string> tables, Report report, CancellationToken token, int seconds, long maxBytes) {
            var found = new Dictionary<ulong, string>();
            var watch = Stopwatch.StartNew(); long scanned = 0, attempted = 0, failed = 0; ulong address = 65536;
            var buffer = new byte[1024 * 1024];
            while (address < 0x7fffffff0000) {
                token.ThrowIfCancellationRequested();
                if (watch.Elapsed.TotalSeconds >= seconds || attempted >= maxBytes || found.Count >= 100000) { report.Complete = false; break; }
                Native.Region region;
                if (Native.VirtualQueryEx(handle, new IntPtr((long)address), out region, (UIntPtr)Marshal.SizeOf(typeof(Native.Region))) == UIntPtr.Zero) {
                    int error = Marshal.GetLastWin32Error();
                    // ERROR_INVALID_PARAMETER marks the end of the user address space.
                    if (error != 87) { report.Complete = false; report.Notes.Add("VirtualQueryEx przerwane: błąd " + error); }
                    break;
                }
                ulong start = (ulong)region.Base.ToInt64(), size = region.Size.ToUInt64();
                if (size == 0 || start + size <= address) { report.Complete = false; break; }
                uint protection = region.Protect & 0xff;
                bool readable = protection == 2 || protection == 4 || protection == 8 || protection == 0x20 || protection == 0x40 || protection == 0x80;
                if (region.State == 0x1000 && region.Type == 0x20000 && (region.Protect & 0x100) == 0 && readable) {
                    for (ulong offset = 0; offset < size; offset += (ulong)buffer.Length) {
                        token.ThrowIfCancellationRequested();
                        if (watch.Elapsed.TotalSeconds >= seconds || attempted >= maxBytes || found.Count >= 100000) { report.Complete = false; break; }
                        int length = (int)Math.Min((ulong)buffer.Length, size - offset); UIntPtr read;
                        attempted += length;
                        if (!Native.ReadProcessMemory(handle, new IntPtr((long)(start + offset)), buffer, (UIntPtr)length, out read)) { failed++; continue; }
                        int got = (int)read.ToUInt64(); scanned += got;
                        for (int i = 0; i + 8 <= got; i += 8) {
                            string type;
                            if (tables.TryGetValue(BitConverter.ToUInt64(buffer, i), out type)) found[start + offset + (ulong)i] = type;
                        }
                    }
                }
                address = start + size;
            }
            if (failed > 0) report.Complete = false;
            report.Notes.Add(String.Format("Skan MEM_PRIVATE: {0:F1} MiB odczytane, {1} nieudanych bloków, {2:F1} s. Limit: {3} s / {4} MiB / 100000 kandydatów.", scanned / 1048576.0, failed, watch.Elapsed.TotalSeconds, seconds, maxBytes / 1048576));
            if (!report.Complete) report.Notes.Add("Skan niepełny. Brak elementu w wynikach nie oznacza jego nieobecności.");
            return found;
        }
        public void Dispose() { Native.CloseHandle(handle); }
    }
}
