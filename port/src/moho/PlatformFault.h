#pragma once
#include <cstdint>
#include <string>

namespace Moho {
class CommandLine;

struct StructuredException {
    uint32_t code;
    uintptr_t instruction;
    uintptr_t access=0,address=0;
};

struct FaultHost {
    using Filter=int (*)(FaultHost&,const CommandLine&,const StructuredException&,std::string*);
    virtual ~FaultHost()=default;
    virtual void SetFilter(Filter)=0;
    virtual void PrepareReport()=0;
    virtual void Report(const StructuredException&)=0;
};

bool PLAT_BugReportsEnabled(const CommandLine&);                              // 0x4cdd50
const char* PLAT_ExceptionName(uint32_t code);                                // 0x4cf000
int PLAT_ExceptionFilter(FaultHost&,const CommandLine&,const StructuredException&,
                         std::string* description=nullptr);                   // 0x4cf200
void PLAT_SetExceptionFilter(FaultHost&);                                     // 0x4cf3c0

} // namespace Moho
