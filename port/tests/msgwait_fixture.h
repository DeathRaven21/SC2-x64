#pragma once
#include <windows.h>
#include <cstdio>
#include <cstdint>
#include <cstdlib>

static void Check(bool ok) { if (!ok) std::abort(); }
static HANDLE Token(unsigned key) {
    // Use nonzero upper bits on the 64-bit runner.
    return reinterpret_cast<HANDLE>(static_cast<uintptr_t>(0x100000000ull + key));
}
static unsigned Key(HANDLE handle) {
    const unsigned key = static_cast<unsigned>(reinterpret_cast<uintptr_t>(handle));
    Check(handle == Token(key));
    return key;
}
static DWORD_PTR available, selected;
static bool querying = true;
static unsigned creates, closes, signals, waits, repeats, scenario;
static bool change, add;
static void Interleave();

static BOOL WINAPI Affinity(HANDLE process, PDWORD_PTR mask, PDWORD_PTR system) {
    Check(process == GetCurrentProcess());
    *mask = available;
    *system = ~DWORD_PTR{0};
    return querying;
}
static DWORD_PTR WINAPI Pin(HANDLE thread, DWORD_PTR mask) {
    Check(thread == GetCurrentThread() && !selected);
    selected = mask;
    return 1;
}
static HANDLE WINAPI Create(LPSECURITY_ATTRIBUTES attributes, BOOL manual, BOOL initial, LPCWSTR name) {
    Check(!attributes && !manual && !initial && !name);
    ++creates;
    return Token(0x100);
}
static BOOL WINAPI Close(HANDLE handle) {
    Check(handle == Token(0x100));
    ++closes;
    return TRUE;
}
static DWORD WINAPI FakeMessageWait(DWORD count, const HANDLE* handles, DWORD timeout,
                                DWORD wakeMask, DWORD flags) {
    Check(++waits <= 8 && count && handles[0] == Token(0x100));
    std::printf(" (%lu,%lu,%lx,%lx", count, timeout, wakeMask, flags);
    for (unsigned i = 0; i < count; ++i) std::printf(",%u", Key(handles[i]));
    std::putchar(')');
    if (change) {
        change = false;
        Interleave();
        return WAIT_OBJECT_0;
    }
    if (repeats) {
        --repeats;
        return WAIT_OBJECT_0;
    }
    const DWORD results[]{WAIT_TIMEOUT, WAIT_FAILED, WAIT_IO_COMPLETION,
                          WAIT_ABANDONED_0, count, 1};
    return results[scenario % 6];
}
