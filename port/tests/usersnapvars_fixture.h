#pragma once
#include "float_fixture.h"
#include <cstdio>
#include <cstdlib>

namespace usersnapvars {
using U=unsigned;
inline const char* names[]{"ren_SyncTerrainLOD","ren_TeamColorLookupCount","joy_maxSnapDistance","joy_resourcebuildrange"};
inline void Check(bool ok) { if (!ok) std::abort(); }
template<class Host> int Run(int argc,char** argv) {
    Host host;
    for (auto* name:names) host.Describe(name);
    host.Values();
    auto n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        auto* name=names[i%4];
        char command[128];
        if (i%4==1) std::snprintf(command,sizeof command,"%s %d",name,int(i*7%87)-12);
        else std::snprintf(command,sizeof command,"%s %.4f",name,double(int(i*97%500)-25)*.125);
        host.Set(command);
        host.Values();
    }
    return 0;
}
} // namespace usersnapvars
