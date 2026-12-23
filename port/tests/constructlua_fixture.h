#pragma once
#include "constructorder_fixture.h"
#include "constructtick_fixture.h"

namespace worldselect {
struct LuaPlan : OrderPlan {
    explicit LuaPlan(U seed):OrderPlan{seed} {}
    bool Pad() const { return n%7==3; }
    bool Active() const { return n%5<3; }
    bool Focus() const { return n%11!=4; }
    bool PresentArmy() const { return n%13!=5; }
    bool Checked(U i) const { return ((n*37)>>i)&1; }
    bool Visible(U i) const { return ((n*11+i)%7)!=0; }
    bool Included(U i) const { return i<2 || (n+i)%13!=8; }
    U Id(U i) const { return i+1; }
    U Placement() const { return n%3==2; }
    Plan Setup() const {
        Plan p=OrderPlan::Setup();
        for (auto& unit:p.units) unit.count=0;
        return p;
    }
    static std::string Name(U i) {
        if (!i) return "pause_queue";
        if (i==1) return "pause_check";
        return i<5?"rb_tab_"+std::to_string(i-1):"buildmode_tab"+std::to_string(i-4);
    }

    std::string Calls() const {
        const char* tabs[]{"1","'2'","3","4","'1'","2","'3'","'absent'"};
        auto arg=tabs[(n/3)%8];
        return std::string(
            "result=UIIsConstructionEnabled() and 'active' or 'inactive'\n"
            "assert(UIConstructionOnQueueChanged()==nil)\n"
            "assert(UIShowConstructionKeyBindings()==nil)\n"
            "result=result..'/'..UIGetSelectedConstructionTabIndex()\n"
            "assert(UISelectConstructionTab(")+arg+")==nil)\n"
            "result=result..'/'..UIGetSelectedConstructionTabIndex()\n";
    }
    std::string Pause() const {
        const char* actions[]{"UIPauseConstructionUnit","UIPauseAllConstructionUnits","UIUnPauseAllConstructionUnits"};
        std::string result;
        for (U i=0;i<3;++i) result+=std::string("assert(")+actions[(n+i)%3]+"()==nil)\n";
        return result;
    }
    std::string Build() const {
        const char* amount[]{",1",",5",",25",",0",",7.75",",-3.5",",nil","",",'23'",",'invalid'"};
        return std::string("assert(UIBuildUnit('product10'")+amount[(n/5)%10]+")==nil)";
    }
};

inline void Report(U mask,U tab,const char* result) {
    std::printf(" builders=%u tab=%u result=%s\n",mask,tab,result);
}
} // namespace worldselect
