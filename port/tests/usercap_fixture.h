#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace usercap {
constexpr const char* suffixes[]={
    "Move","Stop","Attack","Guard","Patrol","KillSelf","RetaliateToggle","Repair","Capture",
    "Transport","CallTransport","Nuke","EMP","Teleport","Ferry","SiloBuildAntiNuke",
    "SiloBuildRedirectNuke","SiloBuildNuke","SiloBuildEMP","Sacrifice","Pause","Dive",
    "Reclaim","Dock","Jump","Escort","Resurrect","OpenVendor","Script","Ability",
    "FormAttack","Invalid"
};
template<class Run> void Test(int n,Run run) {
    constexpr int count=sizeof(suffixes)/sizeof(suffixes[0]);
    for (int i=0;i<n;++i) {
        auto name=std::string("RULEUCC_")+suffixes[i%count];
        std::string expr="result=GetUnitCommandFromCommandCap('"+name+"'";
        if (i/count%2) expr+=",{},false";
        expr+=")";
        auto result=run(expr);
        std::printf("%s %s\n",name.c_str(),result.c_str());
    }
}
} // namespace usercap
