#pragma once
#include "float_fixture.h"
#include <cstdio>
#include <cstdlib>

namespace econvars {
using U=unsigned;
inline const char* names[]{
    "ui_econ_Hide","ui_econ_fltText","ui_econ_fltText_point",
    "ui_econ_fltText_dur","ui_econ_fltText_vel","ui_econ_fltText_offsetX_Mass",
    "ui_econ_fltText_offsetY_Mass","ui_econ_fltText_offsetZ_Mass","ui_econ_fltText_offsetX_Ener",
    "ui_econ_fltText_offsetY_Ener","ui_econ_fltText_offsetZ_Ener"};
inline void Check(bool ok) { if (!ok) std::abort(); }
template<class Host> int Run(int argc,char** argv) {
    Host host;
    for (auto* name:names) host.Describe(name);
    host.Values();
    auto n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        auto* name=names[i%11];
        char command[128];
        if (i%11<2) std::snprintf(command,sizeof command,"%s %d",name,int((i/11)%2));
        else if (i%11==2) std::snprintf(command,sizeof command,"%s %d",name,int(i*7%87)-12);
        else std::snprintf(command,sizeof command,"%s %.4f",name,double(int(i*97%500)-25)*.125);
        host.Set(command);
        host.Values();
    }
    return 0;
}
} // namespace econvars
