// orig32: a 32-bit test runner that executes functions of the ORIGINAL game exe in place.
// The runner links at 0x100000 and reserves zero-initialized storage across the
// original image range at 0x400000. Only the supplied sections are read. The
// game entry point and static initializers never run. Tests supply their own
// imports. Only the allocator fixture retains the original page heap.
// Purpose: differential tests - the same script runs against the 64-bit port and against the original code, and
// the two transcripts must be identical.
#pragma once
#include <cstdint>
#include <initializer_list>

// The standalone runners run from port/build. An explicit second argument overrides this.
inline const char* OriginalPath(int argc, char** argv) {
    return argc > 2 ? argv[2] : "../../../SC2 Game Copy/bin/SupremeCommander2.exe";
}

struct Regs {
    uint32_t eax = 0, ecx = 0, edx = 0, ebx = 0, esi = 0, edi = 0;
    uint32_t xmm0 = 0, xmm1 = 0, xmm2 = 0, xmm3 = 0, xmm4 = 0, xmm5 = 0; // low 32 bits for scalar SSE arguments and results
};
static_assert(sizeof(Regs) == 48);

// Copy the original exe's sections to their own addresses inside this process. Returns false on error.
bool LoadOriginal(const char* exePath);
// Only for the isolated page heap fixture. Retain the four page allocator
// methods so the test can supply their virtual memory and lock imports.
bool LoadOriginalAllocator(const char* exePath);
// The loading thread's copy of the original image's thread-local block (null when the image has none).
uint8_t* OrigTlsBlock();

// Call an original function with any register / stack convention. `args` are pushed so that args[0] is the first
// stack argument. The stack pointer is restored whether or not the callee pops its arguments. On return r->eax and
// r->edx hold the callee's eax / edx.
extern "C" uint32_t __cdecl call_orig(uint32_t fn, Regs* r, const uint32_t* args, uint32_t nargs);

inline uint32_t Call(uint32_t fn, Regs r = Regs{}, std::initializer_list<uint32_t> stack = {}) {
    call_orig(fn, &r, stack.begin(), static_cast<uint32_t>(stack.size()));
    return r.eax;
}
// Return the raw bits when the result convention is scalar SSE instead of x87.
inline uint32_t CallSSE(uint32_t fn, Regs r = {}, std::initializer_list<uint32_t> stack = {}) {
    call_orig(fn, &r, stack.begin(), static_cast<uint32_t>(stack.size()));
    return r.xmm0;
}
// Same, for functions that return 64 bits in edx:eax.
inline uint64_t Call64(uint32_t fn, Regs r = Regs{}, std::initializer_list<uint32_t> stack = {}) {
    call_orig(fn, &r, stack.begin(), static_cast<uint32_t>(stack.size()));
    return (static_cast<uint64_t>(r.edx) << 32) | r.eax;
}
// The same entry seen with a double return type: for original functions that return a floating-point value in st(0).
extern "C" double __cdecl call_orig_fp(uint32_t fn, Regs* r, const uint32_t* args, uint32_t nargs) __asm__("_call_orig");
inline double CallF(uint32_t fn, Regs r = Regs{}, std::initializer_list<uint32_t> stack = {}) {
    return call_orig_fp(fn, &r, stack.begin(), static_cast<uint32_t>(stack.size()));
}
// Point an import-table slot of the original (the loader does not resolve imports) at a function of this program.
inline void SetImport(uint32_t slot, void* target) { *reinterpret_cast<void**>(static_cast<uintptr_t>(slot)) = target; }
inline uint32_t P(const void* p) { return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p)); }

// Overwrite the start of an original function with a jump to `target`.
void HookJump(uint32_t addr, void* target);
