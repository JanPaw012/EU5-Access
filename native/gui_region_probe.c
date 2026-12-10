/* One-shot, read-only VirtualQueryEx check of an already observed GUI address. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    HANDLE process;
    MEMORY_BASIC_INFORMATION region;
    uintptr_t address;
    DWORD pid;
    uintptr_t cursor;
    unsigned long long small_count = 0, small_bytes = 0, all_count = 0, all_bytes = 0;
    unsigned long long small_before = 0, small_bytes_before = 0, bytes_before = 0;
    unsigned long long buckets[7] = {0}, bucket_bytes[7] = {0}, bucket_before[7] = {0};
    if (argc != 3) return 1;
    pid = (DWORD)strtoul(argv[1], NULL, 10);
    address = (uintptr_t)_strtoui64(argv[2], NULL, 16);
    process = OpenProcess(PROCESS_QUERY_INFORMATION, FALSE, pid);
    if (!process) return 2;
    if (VirtualQueryEx(process, (LPCVOID)address, &region, sizeof(region)) != sizeof(region)) {
        CloseHandle(process);
        return 3;
    }
    printf("pid=%lu address=%llX base=%llX size=%llu state=%08lX type=%08lX protect=%08lX\n",
           (unsigned long)pid, (unsigned long long)address,
           (unsigned long long)(uintptr_t)region.BaseAddress,
           (unsigned long long)region.RegionSize,
           (unsigned long)region.State, (unsigned long)region.Type,
           (unsigned long)region.Protect);
    cursor = 0x10000u;
    while (cursor < 0x00007FFFFFFFFFFFULL) {
        MEMORY_BASIC_INFORMATION item;
        uintptr_t end;
        DWORD access;
        if (VirtualQueryEx(process, (LPCVOID)cursor, &item, sizeof(item)) != sizeof(item)) break;
        end = (uintptr_t)item.BaseAddress + item.RegionSize;
        if (end <= cursor) break;
        access = item.Protect & 0xffu;
        if (item.State == MEM_COMMIT && item.Type == MEM_PRIVATE &&
            !(item.Protect & (PAGE_GUARD | PAGE_NOACCESS)) &&
            (access == PAGE_READONLY || access == PAGE_READWRITE ||
             access == PAGE_WRITECOPY || access == PAGE_EXECUTE_READ ||
             access == PAGE_EXECUTE_READWRITE || access == PAGE_EXECUTE_WRITECOPY)) {
            ++all_count;
            all_bytes += item.RegionSize;
            if ((uintptr_t)item.BaseAddress < address) bytes_before += item.RegionSize;
            {
                unsigned bucket = item.RegionSize < 1024u * 1024u ? 0 :
                    item.RegionSize < 8u * 1024u * 1024u ? 1 :
                    item.RegionSize < 16u * 1024u * 1024u ? 2 :
                    item.RegionSize < 20u * 1024u * 1024u ? 3 :
                    item.RegionSize < 24u * 1024u * 1024u ? 4 :
                    item.RegionSize <= 32u * 1024u * 1024u ? 5 : 6;
                ++buckets[bucket];
                bucket_bytes[bucket] += item.RegionSize;
                if ((uintptr_t)item.BaseAddress < address) ++bucket_before[bucket];
            }
            if (item.RegionSize <= 32u * 1024u * 1024u) {
                ++small_count;
                small_bytes += item.RegionSize;
                if ((uintptr_t)item.BaseAddress < address) {
                    ++small_before;
                    small_bytes_before += item.RegionSize;
                }
            }
        }
        cursor = end;
    }
    printf("regions=%llu bytes=%llu before_panel_bytes=%llu small_32MiB_regions=%llu small_bytes=%llu small_before_panel=%llu small_bytes_before=%llu\n",
           all_count, all_bytes, bytes_before, small_count, small_bytes, small_before,
           small_bytes_before);
    for (unsigned i = 0; i < 7; ++i)
        printf("bucket%u count=%llu bytes=%llu before=%llu\n",
               i, buckets[i], bucket_bytes[i], bucket_before[i]);
    CloseHandle(process);
    return 0;
}
