#pragma once
#include <cstdint>
#include <string>

namespace Moho {

struct StackFrame {
    uintptr_t instruction=0,stack=0,frame=0;
    uintptr_t cursor=0;
};

struct StackSymbol {
    uintptr_t address=0;
    std::string name;
    uint32_t displacement=0;
    std::string file;
    uint32_t line=0,lineOffset=0;
};

// The host owns all platform-dependent unwinding and debug services. It
// must remain alive until PLAT_ShutdownSymbols completes, even after a
// failed initialization. All symbol service calls are serialized.
struct CallstackHost {
    virtual ~CallstackHost()=default;
    virtual void SetOptions(uint32_t)=0;
    virtual bool Initialize(bool loadModules)=0;
    virtual void MarkProcess(const char* name)=0;
    virtual void Cleanup()=0;
    virtual void Capture(StackFrame&)=0;                                      // 0x4ce490
    virtual bool Next(StackFrame&)=0;
    virtual bool Symbol(uintptr_t address,uint32_t& displacement,
                        char* name,unsigned capacity)=0;
    virtual bool Source(uintptr_t address,std::string& file,uint32_t& line,
                        uint32_t& displacement)=0;
    virtual bool Undecorate(const char* name,char* dest,unsigned capacity,uint32_t flags)=0;
};

void PLAT_InitSymbols(CallstackHost&);                                          // 0x4ce730
void PLAT_ShutdownSymbols();                                                   // 0x4ce820
unsigned PLAT_GetCallStack(unsigned maxFrames,void** frames);                  // 0x4ce8f0
bool PLAT_GetSymbol(uintptr_t address,StackSymbol&);                            // 0x4ceac0
std::string PLAT_UndecorateSymbol(CallstackHost&,const char* name,bool nameOnly); // 0x4cec80
std::string PLAT_FormatCallstack(int count,void* const* frames);               // 0x4cedc0

} // namespace Moho
