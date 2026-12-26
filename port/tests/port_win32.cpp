#include "gpg/Win32.h"
#include <windows.h>
#include <cstdio>
static std::string Message(unsigned code) { return gpg::SystemErrorMessage(code); }
static void Name(const char* name) { gpg::NameCurrentThread(name); }
static void Disable() { gpg::DisableThreadNames(); }
#include "win32_script.inc"
// Observe a zero-flag software exception first. Windows on this machine
// adds 0x80 on native x64 but leaves the flags at zero under WOW64.
static DWORD baseline;
static LONG CALLBACK Observe(EXCEPTION_POINTERS* p) {
    auto* r = p->ExceptionRecord;
    if (r->ExceptionCode == 0xe0421200) {
        baseline = r->ExceptionFlags;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    constexpr unsigned words=sizeof(ULONG_PTR)==8?3:4;
    if (r->ExceptionCode == 0x406d1388 && r->NumberParameters == words) {
        auto* info = r->ExceptionInformation;
        Event(r->ExceptionCode,r->ExceptionFlags ^ baseline,unsigned(info[0]),reinterpret_cast<const char*>(info[1]),
              unsigned(info[2]),words==4?unsigned(info[3]):unsigned(uint64_t(info[2]) >> 32));
    }
    // Let the thread-name function itself handle the exception.
    return EXCEPTION_CONTINUE_SEARCH;
}
int main() {
    auto* observer = AddVectoredExceptionHandler(1,Observe);
    if (!observer) return 2;
    RaiseException(0xe0421200,0,0,nullptr);
    int rc = Run();
    RemoveVectoredExceptionHandler(observer);
    return rc;
}
