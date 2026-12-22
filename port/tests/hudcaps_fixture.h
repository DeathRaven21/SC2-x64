#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace hudcaps {
using U=std::uint32_t;
template<class Host> int Compare(int argc,char** argv) {
    U count=argc>1 ? std::atoi(argv[1]):1024;
    for (const auto& name:{"RULEUCC_Dock","RULEUCC_Escort","RULEUCC_Invalid","RULEUCC_CallTransport",
                           "RULEUCC_Resurrect","RULEUCC_Pause","RULEUCC_OpenVendor","RULEUCC_FormAttack",
                           "ruleucc_move","RULEUCC_Guard ","RULEUCC_Mov",""}) {
        std::printf("%s %08x\n",name,Host::Cap(name));
    }
    U seed=0x705d9417;
    for (U i=0;i<count;++i) {
        seed=seed*1664525u+1013904223u;
        U bits=i<32?1u<<i:i==32?~0u:i==33?0:seed;
        std::printf("%08x ",bits);
        for (auto& name:Host::Names(bits)) std::printf("%s=%x ",name.c_str(),Host::Cap(name));
        std::puts("");
    }
    return 0;
}
} // namespace hudcaps
