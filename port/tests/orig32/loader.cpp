#include <float.h>
#include <cerrno>
#include "orig32.h"
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>

// eax/ecx/edx/ebx/esi/edi are loaded from *r, the stack arguments pushed last-to-first, then the call.
// Around the call, entry 0 of the thread's TLS array points at the original image's TLS block (see LoadOriginal).
__asm__(
    ".intel_syntax noprefix\n"
    ".globl _call_orig\n"
    "_call_orig:\n"
    "  push ebp\n  mov ebp, esp\n  push ebx\n  push esi\n  push edi\n  sub esp, 4\n"
    "  mov ecx, [_orig_tls_block]\n  test ecx, ecx\n  jz Lco_notls\n"
    "  mov eax, dword ptr fs:[0x2c]\n  mov edx, [eax]\n  mov [ebp-16], edx\n  mov [eax], ecx\n"
    "Lco_notls:\n"
    "  mov ecx, [ebp+20]\n  mov edx, [ebp+16]\n"
    "Lco_push:\n  test ecx, ecx\n  jz Lco_go\n  dec ecx\n  push dword ptr [edx+ecx*4]\n  jmp Lco_push\n"
    "Lco_go:\n"
    "  mov eax, [ebp+12]\n  mov ebx, [eax+12]\n  mov esi, [eax+16]\n  mov edi, [eax+20]\n"
    "  movd xmm0, [eax+24]\n  movd xmm1, [eax+28]\n  movd xmm2, [eax+32]\n  movd xmm3, [eax+36]\n  movd xmm4, [eax+40]\n  movd xmm5, [eax+44]\n"
    "  mov ecx, [eax+4]\n  mov edx, [eax+8]\n  mov eax, [eax]\n"
    "  call dword ptr [ebp+8]\n"
    "  mov ecx, [ebp+12]\n  mov [ecx], eax\n  mov [ecx+8], edx\n"
    "  movd [ecx+24], xmm0\n  movd [ecx+28], xmm1\n  movd [ecx+32], xmm2\n  movd [ecx+36], xmm3\n  movd [ecx+40], xmm4\n  movd [ecx+44], xmm5\n"
    "  cmp dword ptr [_orig_tls_block], 0\n  jz Lco_notls2\n"
    "  mov eax, dword ptr fs:[0x2c]\n  mov ecx, [ebp-16]\n  mov [eax], ecx\n"
    "Lco_notls2:\n"
    "  lea esp, [ebp-12]\n  pop edi\n  pop esi\n  pop ebx\n  pop ebp\n  ret\n"
    ".att_syntax\n");

// The runner itself links below 0x400000. Its zero-initialized data reserves
// the addresses needed for the supplied executable without file-backed padding.
static unsigned char imageStorage[0x1d00000];
extern "C" { uint8_t* orig_tls_block = nullptr; }
uint8_t* OrigTlsBlock() { return orig_tls_block; }
static void* __cdecl h_new(size_t n) { return malloc(n ? n : 1); }
static void __cdecl h_delete(void* p) { free(p); }

void HookJump(uint32_t addr, void* target) {
    uint8_t* p = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(addr));
    p[0] = 0xE9;
    int32_t rel = static_cast<int32_t>(P(target) - (addr + 5));
    memcpy(p + 1, &rel, 4);
}

// Any fault while original code runs: say where, then exit (a silent crash tells nothing).
static LONG CALLBACK OnFault(EXCEPTION_POINTERS* e) {
    DWORD c = e->ExceptionRecord->ExceptionCode;
    if (c != EXCEPTION_ACCESS_VIOLATION && c != EXCEPTION_ILLEGAL_INSTRUCTION && c != EXCEPTION_INT_DIVIDE_BY_ZERO && c != EXCEPTION_STACK_OVERFLOW && c != EXCEPTION_BREAKPOINT && c != EXCEPTION_PRIV_INSTRUCTION) return EXCEPTION_CONTINUE_SEARCH;
    fflush(stdout);
    fprintf(stderr, "orig32: fault %08lx at eip %08lx", c, (unsigned long)e->ContextRecord->Eip);
    if (c == EXCEPTION_ACCESS_VIOLATION) fprintf(stderr, " (%s address %08lx)", e->ExceptionRecord->ExceptionInformation[0] ? "writing" : "reading", (unsigned long)e->ExceptionRecord->ExceptionInformation[1]);
    fprintf(stderr, "\n  eax %08lx ecx %08lx edx %08lx ebx %08lx esi %08lx edi %08lx ebp %08lx esp %08lx\n", e->ContextRecord->Eax, e->ContextRecord->Ecx, e->ContextRecord->Edx, e->ContextRecord->Ebx, e->ContextRecord->Esi, e->ContextRecord->Edi, e->ContextRecord->Ebp, e->ContextRecord->Esp);
    ExitProcess(9);
}

static bool LoadTestImage(const char* exePath,bool originalAllocator) {
    // A failed differential test must exit unattended, including an accidental
    // call into the INT3 padding between two original functions.
    SetErrorMode(GetErrorMode() | SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    AddVectoredExceptionHandler(1, OnFault);
    _controlfp(_PC_53, _MCW_PC);      // x87 precision as the MSVC runtime sets it at start-up (see README: open question about Direct3D)
    // The supported SC2 build has exactly six sections. Stream them directly into
    // the reserved test range rather than holding a second 20 MB image in a vector.
    std::unique_ptr<FILE, decltype(&fclose)> file(fopen(exePath, "rb"), &fclose);
    if (!file) { fprintf(stderr, "orig32: cannot open %s\n", exePath); return false; }
    auto read = [&](long pos, void* out, size_t n) {
        if (pos < 0 || fseek(file.get(), pos, SEEK_SET) != 0) return false;
        size_t bytes = fread(out, 1, n, file.get());
        if (bytes == n) return true;
        if (ferror(file.get())) {
            DWORD code = GetLastError();
            fprintf(stderr, "orig32: read error at file offset %lx (errno %d, Win32 %lu)\n",
                    static_cast<unsigned long>(pos + bytes), errno, code);
        }
        return false;
    };
    IMAGE_DOS_HEADER dos{};
    IMAGE_NT_HEADERS32 nt{};
    IMAGE_SECTION_HEADER sections[6]{};
    if (!read(0, &dos, sizeof dos) || dos.e_magic != IMAGE_DOS_SIGNATURE ||
        !read(dos.e_lfanew, &nt, sizeof nt) || nt.Signature != IMAGE_NT_SIGNATURE ||
        nt.FileHeader.Machine != IMAGE_FILE_MACHINE_I386 || nt.FileHeader.NumberOfSections != 6 ||
        nt.FileHeader.SizeOfOptionalHeader != sizeof nt.OptionalHeader ||
        nt.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC ||
        nt.OptionalHeader.ImageBase != 0x400000 || nt.OptionalHeader.SizeOfImage != 0x1988000 ||
        !read(dos.e_lfanew + sizeof nt, sections, sizeof sections)) {
        fprintf(stderr, "orig32: expected the supplied SC2 executable\n");
        return false;
    }
    const uint32_t base = nt.OptionalHeader.ImageBase, imageSize = nt.OptionalHeader.SizeOfImage;
    const auto start = P(imageStorage);
    if (start > base + 0x1000 || base + imageSize - start > sizeof imageStorage) {
        fprintf(stderr, "orig32: image storage at %x does not cover the game sections\n", start);
        return false;
    }
    void* m = reinterpret_cast<void*>(static_cast<uintptr_t>(base));
    for (const auto& s : sections) {
        const uint32_t rva = s.VirtualAddress, size = s.Misc.VirtualSize;
        const uint32_t n = s.SizeOfRawData < size ? s.SizeOfRawData : size;
        if (rva < 0x1000 || rva > imageSize || size > imageSize - rva ||
            (n && !read(s.PointerToRawData, static_cast<uint8_t*>(m) + rva, n))) {
            fprintf(stderr, "orig32: invalid or truncated SC2 section at %x\n", rva);
            return false;
        }
    }
    file.reset();
    for (const auto& s : sections) {
        if (!(s.Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue;
        DWORD old;
        if (!VirtualProtect(static_cast<uint8_t*>(m) + s.VirtualAddress, s.Misc.VirtualSize,
                            PAGE_EXECUTE_READWRITE, &old)) {
            fprintf(stderr, "orig32: VirtualProtect failed %lu\n", GetLastError());
            return false;
        }
    }
    // the game's allocator entry points -> this process's heap
    HookJump(0xefa0e2, reinterpret_cast<void*>(h_new));       // operator new[]
    HookJump(0xefe00e, reinterpret_cast<void*>(h_new));       // operator new
    HookJump(0xefe003, reinterpret_cast<void*>(h_delete));    // operator delete[]
    if (!originalAllocator) {
        HookJump(0xbbc7a0, reinterpret_cast<void*>(h_new));       // the allocator's malloc (called directly by gpg::MemBuffer)
        HookJump(0xbbb780, reinterpret_cast<void*>(h_new));
        HookJump(0xbbb770, reinterpret_cast<void*>(h_delete));    // the allocator's free behind operator delete
        HookJump(0xbbc8a0, reinterpret_cast<void*>(h_delete));    // small-block free used directly by inlined destructors
    }
    // Thread-local storage of the original image, for the thread that loads it (tests are single-threaded).
    // Original code reads fs:[0x2c][0] (the exe's TLS index is always 0, and the compiler relied on that), which in
    // this process is the test program's own TLS block. call_orig therefore swaps entry 0 to a copy of the
    // original image's TLS template for the duration of every call into original code. Consequence: a host
    // function called back from original code runs with the original's block in place and must not use
    // thread_local variables of its own (that includes throwing C++ exceptions).
    const auto tlsRva = nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_TLS].VirtualAddress;
    if (tlsRva != 0xfb86f8) { fprintf(stderr, "orig32: unexpected SC2 TLS directory\n"); return false; }
    if (tlsRva) {
        uint32_t* dir = reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(m) + tlsRva);   // start, end, &index, callbacks, zero fill
        if (dir[0] != 0x1bc2000 || dir[1] != 0x1d5442c || dir[2] != 0x1687654 || dir[4] != 0) {
            fprintf(stderr, "orig32: unexpected SC2 TLS layout\n");
            return false;
        }
        uint32_t rawSize = dir[1] - dir[0], total = rawSize + dir[4];
        uint8_t* block = static_cast<uint8_t*>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, total + 16));
        if (!block) { fprintf(stderr, "orig32: cannot allocate %u TLS bytes\n", total + 16); return false; }
        memcpy(block, reinterpret_cast<void*>(static_cast<uintptr_t>(dir[0])), rawSize);
        *reinterpret_cast<uint32_t*>(static_cast<uintptr_t>(dir[2])) = 0;
        void*** slot = reinterpret_cast<void***>(reinterpret_cast<uint8_t*>(NtCurrentTeb()) + 0x2c);
        if (!*slot) *slot = static_cast<void**>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(void*)));   // this program has no TLS of its own
        if (!*slot) {
            HeapFree(GetProcessHeap(), 0, block);
            fprintf(stderr, "orig32: cannot allocate TLS slot\n");
            return false;
        }
        orig_tls_block = block;
    }
    FlushInstructionCache(GetCurrentProcess(), m, imageSize);
    return true;
}

bool LoadOriginal(const char* exePath) { return LoadTestImage(exePath,false); }
bool LoadOriginalAllocator(const char* exePath) { return LoadTestImage(exePath,true); }
