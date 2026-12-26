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

#if defined(__MINGW32__) && defined(__i386__)
// Clang's i686 MinGW target cannot emit the __try filter below.
// Accept only this thread's matching debugger notification. A debugger
// or an existing vectored observer gets the first chance to handle it.
static thread_local const ULONG_PTR* naming=nullptr;
static LONG CALLBACK ThreadNameException(EXCEPTION_POINTERS* p) {
    const auto& event=*p->ExceptionRecord;
    if (naming && event.ExceptionCode==0x406d1388 && event.NumberParameters==4 &&
        event.ExceptionInformation[0]==0x1000 && event.ExceptionInformation[1]==naming[1] &&
        event.ExceptionInformation[2]==0xffffffffu && event.ExceptionInformation[3]==0)
        return EXCEPTION_CONTINUE_EXECUTION;
    return EXCEPTION_CONTINUE_SEARCH;
}
#endif

void NameCurrentThread(const char* name) {
    if (!namesEnabled.load()) return;
    // On Win64 the 32-bit thread ID and flags share a single ULONG_PTR.
    constexpr unsigned words=sizeof(ULONG_PTR)==8?3:4;
    const ULONG_PTR info[words] = {0x1000, reinterpret_cast<ULONG_PTR>(name), 0xffffffffu};
#if defined(__MINGW32__) && defined(__i386__)
    auto* handler=AddVectoredExceptionHandler(0,ThreadNameException);
    if (!handler) return;
    const auto* previous=naming;
    naming=info;
    RaiseException(0x406d1388,0,words,info);
    naming=previous;
    RemoveVectoredExceptionHandler(handler);
#else
    __try {
        RaiseException(0x406d1388,0,words,info);
    } __except (EXCEPTION_CONTINUE_EXECUTION) { // 0xb83c0c, 0xb83c10
    }
#endif
}
}
