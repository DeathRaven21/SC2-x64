#pragma once
#include "constructionbar_fixture.h"

namespace worldselect {
inline std::string BuildRecords() {
    return BarRecords()+"RegisterUnitBlueprint{BlueprintId='mover',Categories={'NEEDMOBILEBUILD'}}\n";
}
constexpr const char* commandMode=R"lua(
result=''
local mode={}
function mode.GetCommandMode() result=result..'/get' return 'active',{} end
function mode.EndCommandMode() result=result..'/end' end
function mode.StartCommandMode(name,data)
    assert(name=='build' and type(data)=='table' and type(data.name)=='string')
    result=result..'/'..name..'/'..data.name
end
function import(name)
    assert(name=='/lua/ui/game/commandmode.lua')
    return mode
end
)lua";
struct OrderPlan {
    U n;
    U Target() const {
        const U ids[]{1,2,2,3,10,16,2,12};
        return ids[n%8];
    }
    U Motion() const { return n%8<3?0:1; }
    int Quantity() const {
        const int quantities[]{1,5,25,0,-1,7,3};
        return quantities[(n/7)%7];
    }
    U Slot() const { return (n*7)%10; }
    U Index() const { return (n/3)%10; }
    bool Button() const { return n%3!=1; }
    bool Wrapper() const { return (n/2)%3!=1; }
    bool Match(U i) const { return (n%11!=4 && i==Slot()) || (n%13==7 && i>2); }
    bool Present(U i) const { return i!=Slot() || n%17!=4; }
    bool Missing() const { return n%37==19; }
    bool NoControl() const { return n%31==7; }
    bool Current() const { return n%41!=10; }
    bool Single(U i) const { return (n+i)%5==1; }
    bool Locked(U i) const { return (n+i)%6==2; }
    bool Module(U i) const { return (n+i)%5!=3; }
    bool Alternate(U i) const { return (n+i)%5==0; }
    Plan Setup() const {
        auto p=Tray(n);
        for (U i=0;i<3;++i) {
            auto& unit=p.units[i];
            unit.selected=n%19!=17 && i<1+(n/8)%3;
            unit.category=(n+i)%9==5?0:1;
            unit.dead=(n+i)%13==6;
            unit.count=(n+i)%5==3;
            unit.orders[0]=2;
        }
        return p;
    }
};
inline void Sound(const char* name) { std::printf(" click=%s ",name); }
inline void Changed(U index) { std::printf(" off%u ",index); }
inline void State(bool enabled,const char* image) { std::printf(" %d:%s",enabled,image); }
inline void Labels(bool tip,bool box,const char* mark,const char* outcome) {
    std::printf(" tip%d box%d check=%s mode=%s\n",tip,box,mark,outcome);
}
} // namespace worldselect
