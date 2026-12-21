#include "orig32.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

using U = uint32_t;
static int live;
static bool otherThread;
static struct { U opened, closed; } handles;
struct Pending { U proc, argument; };
static std::vector<Pending> pending;
static void Check(bool ok) { if (!ok) std::abort(); }
static void Register() { Call(0x417a30); }
static bool IsCurrent() { return (Call(0x417a40) & 0xff) != 0; }
static unsigned ThreadId() { return Call(0x417a60); }
static void Delivered(unsigned key);

static U __stdcall Current() { return otherThread ? 0x223344 : 0x667788; }
static U __stdcall Open(U access, U inherit, U id) {
    Check(access == 0x10 && !inherit);
    if (!id || id != 0x667788) return 0;
    return ++handles.opened;
}
static U __stdcall Queue(U proc, U handle, U arg) {
    Check(proc == 0x417a70 && handle == handles.opened);
    pending.push_back({proc, arg});
    return 1;
}
static U __stdcall Close(U handle) {
    Check(++handles.closed == handle);
    return 1;
}
static void __cdecl Manage(U* from, U* to, int op) {
    if (!op) {
        std::memcpy(to, from, 24);
        ++live;
    } else {
        Check(op == 2);
        --live;
    }
}
static void __cdecl Invoke(U* arg) { Delivered(*arg); }
static bool Post(unsigned key, unsigned id, bool other) {
    static U table[]{P(reinterpret_cast<void*>(Manage)), P(reinterpret_cast<void*>(Invoke))};
    otherThread = other;
    if (other) Check(!IsCurrent());
    const unsigned initial = pending.size();
    ++live;
    Call(0x417b00, {}, {P(table), 0, key, 0, 0, 0, 0, 0, id});
    Check(handles.opened == handles.closed);
    otherThread = false;
    return pending.size() != initial;
}
static void Drain() {
    for (auto p : pending) Call(p.proc, {}, {p.argument});
    pending.clear();
}
#include "../threadpost_script.inc"

int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    SetImport(0x10c5588, reinterpret_cast<void*>(Current));
    SetImport(0x10c5584, reinterpret_cast<void*>(Open));
    SetImport(0x10c5580, reinterpret_cast<void*>(Queue));
    SetImport(0x10c55bc, reinterpret_cast<void*>(Close));
    return Run(argc > 1 ? std::atoi(argv[1]) : 512);
}
