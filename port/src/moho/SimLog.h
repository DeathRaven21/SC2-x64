#pragma once
#include <cstdio>
#include <string>

namespace Moho {
class Sim;

// A host enabling /synclog supplies the prepared session directory.
// A FILE* supplied directly by a host is never rotated or closed here.
struct SimLogFiles {
    std::string directory;
    bool keepAll=false;
    std::FILE* (*open)(const char*,const char*)=std::fopen;
    int (*close)(std::FILE*)=std::fclose;
    int (*remove)(const char*)=std::remove;
};
void SIM_OpenLog(Sim&,const SimLogFiles&);                                    // 0x873fb6
void SIM_RotateLog(Sim&);                                                     // 0x87e6a0
void SIM_CloseLog(Sim&);                                                      // 0x8784ba
void SIM_Log(Sim&,const char* format,...);                                     // 0x878df0
} // namespace Moho
