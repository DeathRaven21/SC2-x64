#include "Callstack.h"
#include "gpg/Str.h"
#include "gpg/TimedMutex.h"

namespace Moho {
namespace {
struct Symbols {
    gpg::TimedMutex mutex;
    CallstackHost* host=nullptr;
    bool ready=false;
};
Symbols& GetSymbols() {                                                       // 0x4ce420
    static Symbols symbols;
    return symbols;
}
} // namespace

void PLAT_InitSymbols(CallstackHost& host) {
    auto& symbols=GetSymbols();
    std::lock_guard lock(symbols.mutex);
    if (symbols.host) return;
    host.SetOptions(0x216);
    symbols.ready=host.Initialize(true);
    host.MarkProcess("GPG_MohoEngine_Mutex");
    symbols.host=&host;
}

void PLAT_ShutdownSymbols() {
    auto& symbols=GetSymbols();
    std::lock_guard lock(symbols.mutex);
    if (symbols.ready) symbols.host->Cleanup();
    symbols.ready=false;
    symbols.host=nullptr;
}

unsigned PLAT_GetCallStack(unsigned maxFrames,void** frames) {
    auto& symbols=GetSymbols();
    std::lock_guard lock(symbols.mutex);
    if (!symbols.ready || (!frames && maxFrames)) return 0;
    StackFrame walk;
    symbols.host->Capture(walk);
    unsigned count=0;
    while (count<maxFrames && symbols.host->Next(walk)) {
        if (!walk.instruction) continue;
        // The first nonzero frame is kept as returned. For subsequent
        // frames the executable steps back by the size of a direct CALL.
        if (count) walk.instruction-=5;
        frames[count++]=reinterpret_cast<void*>(walk.instruction);
    }
    return count;
}

bool PLAT_GetSymbol(uintptr_t address,StackSymbol& result) {
    auto& symbols=GetSymbols();
    std::lock_guard lock(symbols.mutex);
    if (!symbols.ready) return false;
    char name[234]{};
    uint32_t displacement=0;
    if (!symbols.host->Symbol(address,displacement,name,233)) return false;
    result.address=address;
    result.name=name;
    result.displacement=displacement;
    if (!symbols.host->Source(address,result.file,result.line,result.lineOffset)) {
        result.file="(Unknown)";
        result.line=0;
        result.lineOffset=0;
    }
    return true;
}

std::string PLAT_UndecorateSymbol(CallstackHost& host,const char* name,bool nameOnly) {
    if (!name) return {};
    std::lock_guard lock(GetSymbols().mutex);
    char text[1024]{};
    return host.Undecorate(name,text,1023,nameOnly ? 0x1000 : 0) ? text : name;
}

std::string PLAT_FormatCallstack(int count,void* const* frames) {
    std::string result;
    if (!frames) return result;
    for (int i=0;i<count;++i) {
        StackSymbol symbol;
        auto address=reinterpret_cast<uintptr_t>(frames[i]);
        if (PLAT_GetSymbol(address,symbol)) {
            result+=gpg::STR_Printf("\t%s + %d bytes (%s(%d) + %d bytes)\r\n",
                symbol.name.c_str(),int(symbol.displacement),symbol.file.c_str(),
                int(symbol.line),int(symbol.lineOffset));
        } else {
            // Preserve the minimum field width and retain high address bits.
            result+=gpg::STR_Printf("\tUnknown symbol (address 0x%08llx)\r\n",
                                    static_cast<unsigned long long>(address));
        }
    }
    return result;
}

} // namespace Moho
