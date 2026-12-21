#include "gpg/Win32.h"
#include "gpg/Str.h"
#include <windows.h>
#include <atomic>
#include <memory>

namespace gpg {
std::string SystemErrorMessage(uint32_t code) {
    wchar_t* msg = nullptr;
    auto n = FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM,
                            nullptr, code, 0x400, reinterpret_cast<wchar_t*>(&msg), 0, nullptr);
    if (!n) return STR_Printf("Unknown error 0x%08x", static_cast<unsigned>(code));
    std::unique_ptr<wchar_t,decltype(&LocalFree)> text(msg,LocalFree);
    return STR_WideToUtf8(text.get()); // includes the original CR/LF
}

static std::atomic<bool> namesEnabled{true}; // 0x151ffa6
void DisableThreadNames() { namesEnabled.store(false); }

void NameCurrentThread(const char* name) {
    if (!namesEnabled.load()) return;
    // Win64 debugger wire layout: type and padding, name pointer,
    // then 32-bit thread id and flags sharing one ULONG_PTR.
    const ULONG_PTR info[] = {0x1000, reinterpret_cast<ULONG_PTR>(name), 0xffffffffu};
    __try {
        RaiseException(0x406d1388, 0, 3, info);
    } __except (EXCEPTION_CONTINUE_EXECUTION) { // 0xb83c0c, 0xb83c10
    }
}
}
