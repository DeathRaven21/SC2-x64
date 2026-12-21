#include "PlatformFault.h"
#include "CommandLine.h"
#include "gpg/Str.h"
#include <utility>

namespace Moho {

bool PLAT_BugReportsEnabled(const CommandLine& args) {
    return args.Find("/bugreport") || !args.Find("/nobugreport");
}

const char* PLAT_ExceptionName(uint32_t code) {
    switch (code) {
    case 0x80000002: return "EXCEPTION_DATATYPE_MISALIGNMENT";
    case 0x80000003: return "EXCEPTION_BREAKPOINT";
    case 0x80000004: return "EXCEPTION_SINGLE_STEP";
    case 0xc0000005: return "EXCEPTION_ACCESS_VIOLATION";
    case 0xc0000006: return "EXCEPTION_IN_PAGE_ERROR";
    case 0xc000001d: return "EXCEPTION_ILLEGAL_INSTRUCTION";
    case 0xc0000025: return "EXCEPTION_NONCONTINUABLE_EXCEPTION";
    case 0xc0000026: return "EXCEPTION_INVALID_DISPOSITION";
    case 0xc000008c: return "EXCEPTION_ARRAY_BOUNDS_EXCEEDED";
    case 0xc000008d: return "EXCEPTION_FLT_DENORMAL_OPERAND";
    case 0xc000008e: return "EXCEPTION_FLT_DIVIDE_BY_ZERO";
    case 0xc000008f: return "EXCEPTION_FLT_INEXACT_RESULT";
    case 0xc0000090: return "EXCEPTION_FLT_INVALID_OPERATION";
    case 0xc0000091: return "EXCEPTION_FLT_OVERFLOW";
    case 0xc0000092: return "EXCEPTION_FLT_STACK_CHECK";
    case 0xc0000093: return "EXCEPTION_FLT_UNDERFLOW";
    case 0xc0000094: return "EXCEPTION_INT_DIVIDE_BY_ZERO";
    case 0xc0000095: return "EXCEPTION_INT_OVERFLOW";
    case 0xc0000096: return "EXCEPTION_PRIV_INSTRUCTION";
    case 0xc00000fd: return "EXCEPTION_STACK_OVERFLOW";
    default: return "Unknown structured exception";
    }
}

int PLAT_ExceptionFilter(FaultHost& host,const CommandLine& args,const StructuredException& record,
                         std::string* description) {
    if (description) description->clear();
    if (PLAT_BugReportsEnabled(args)) {
        // Window, thread and reporting policy stay with the application.
        host.PrepareReport();
        host.Report(record);
        return 1;
    }
    if (record.code!=0x80000003) {
        auto text=gpg::STR_Printf("%s (0x%08x) at address 0x%08llx",
            PLAT_ExceptionName(record.code),record.code,
            static_cast<unsigned long long>(record.instruction));
        if (record.code==0xc0000005) {
            text+=gpg::STR_Printf("\n    attempted to %s memory at 0x%08llx",
                record.access ? "write" : "read",static_cast<unsigned long long>(record.address));
        }
        // The original builds this text and immediately destroys it.
        if (description) *description=std::move(text);
    }
    return 0;
}

void PLAT_SetExceptionFilter(FaultHost& host) { host.SetFilter(PLAT_ExceptionFilter); }

} // namespace Moho
