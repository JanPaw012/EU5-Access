// RTTI traversal informed by CK3-access/tools/ck3/memory.py (MIT).
// See THIRD_PARTY_NOTICES.md. No CK3 field offsets or scripts are used.
using System;
using System.Collections.Generic;
using System.IO;
using System.Security.Cryptography;
using System.Text;

namespace EU5Access {
    public sealed class PeImage {
        sealed class Section { public string Name; public uint Rva, Size, Raw, Flags; }
        readonly byte[] data;
        readonly List<Section> sections = new List<Section>();
        public readonly ulong ImageBase;
        public readonly uint Timestamp, ImageSize;
        public readonly string Sha256;
        public readonly Dictionary<uint, string> Widgets = new Dictionary<uint, string>();
        public PeImage(string path) : this(File.ReadAllBytes(path)) { }
        public PeImage(byte[] bytes) {
            data = bytes;
            if (data.Length < 64 || data[0] != 'M' || data[1] != 'Z') throw new InvalidDataException("Brak nagłówka MZ.");
            int pe = checked((int)U32(60));
            if (U32(pe) != 0x4550 || U16(pe + 4) != 0x8664 || U16(pe + 24) != 0x20b)
                throw new InvalidDataException("Wymagany plik PE x64.");
            int count = U16(pe + 6), optional = U16(pe + 20);
            if (count < 1 || count > 96 || optional < 112) throw new InvalidDataException("Nieprawidłowa tabela sekcji.");
            Timestamp = U32(pe + 8); ImageBase = U64(pe + 48); ImageSize = U32(pe + 80);
            for (int i = 0; i < count; i++) {
                int p = checked(pe + 24 + optional + i * 40); Check(p, 40);
                var s = new Section { Name = Encoding.ASCII.GetString(data, p, 8).TrimEnd('\0'), Rva = U32(p + 12),
                    Size = U32(p + 16), Raw = U32(p + 20), Flags = U32(p + 36) };
                if ((ulong)s.Raw + s.Size > (ulong)data.Length) throw new InvalidDataException("Sekcja poza plikiem.");
                sections.Add(s);
            }
            using (var sha = SHA256.Create()) Sha256 = BitConverter.ToString(sha.ComputeHash(data)).Replace("-", "").ToLowerInvariant();
            FindWidgets();
        }
        void Check(int at, int size) {
            if (at < 0 || size < 0 || at > data.Length - size) throw new InvalidDataException("Odczyt poza plikiem PE.");
        }
        ushort U16(int p) { Check(p, 2); return BitConverter.ToUInt16(data, p); }
        uint U32(int p) { Check(p, 4); return BitConverter.ToUInt32(data, p); }
        ulong U64(int p) { Check(p, 8); return BitConverter.ToUInt64(data, p); }
        int Offset(uint rva, uint size) {
            foreach (var s in sections)
                if (rva >= s.Rva && (ulong)rva + size <= (ulong)s.Rva + s.Size)
                    return checked((int)(s.Raw + rva - s.Rva));
            throw new InvalidDataException("RVA nie mieści się w sekcji pliku.");
        }
        string TypeName(uint rva) {
            int p = Offset(checked(rva + 16), 1), end = p;
            while (end < data.Length && end - p < 1024 && data[end] != 0) end++;
            if (end == data.Length || end - p == 1024) throw new InvalidDataException("Brak końca nazwy RTTI.");
            return Encoding.ASCII.GetString(data, p, end - p);
        }
        bool Executable(ulong va) {
            if (va < ImageBase) return false;
            ulong rva = va - ImageBase;
            foreach (var s in sections) if ((s.Flags & 0x20000000) != 0 && rva >= s.Rva && rva < (ulong)s.Rva + s.Size) return true;
            return false;
        }
        void FindWidgets() {
            var locators = new Dictionary<uint, string>();
            foreach (var s in sections) {
                if (s.Name != ".rdata") continue;
                for (uint p = 0; p + 24 <= s.Size; p += 4) {
                    int o = checked((int)(s.Raw + p));
                    uint col = s.Rva + p;
                    if (U32(o) != 1 || U32(o + 20) != col || U32(o + 4) != 0) continue;
                    try {
                        string own = TypeName(U32(o + 12));
                        int hierarchy = Offset(U32(o + 16), 16);
                        uint count = U32(hierarchy + 8);
                        if (count == 0 || count > 256) continue;
                        int array = Offset(U32(hierarchy + 12), count * 4);
                        for (uint i = 0; i < count; i++) {
                            int descriptor = Offset(U32(array + (int)i * 4), 4);
                            if (TypeName(U32(descriptor)) == ".?AVCPdxGuiWidget@@") { locators[col] = own; break; }
                        }
                    } catch (InvalidDataException) { } catch (OverflowException) { }
                }
                for (uint p = 0; p + 16 <= s.Size; p += 8) {
                    int o = checked((int)(s.Raw + p));
                    ulong va = U64(o); string name;
                    if (va >= ImageBase && va - ImageBase <= uint.MaxValue && locators.TryGetValue((uint)(va - ImageBase), out name) && Executable(U64(o + 8)))
                        Widgets[s.Rva + p + 8] = name.Replace(".?AV", "").Replace("@@", "");
                }
            }
        }
    }
}
