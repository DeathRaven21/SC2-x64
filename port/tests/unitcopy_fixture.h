#pragma once
#include <cstring>

namespace unitcopy {
using appwin::Check;
using appwin::U;
constexpr const char* names[]={"CopySelectedUnitsToClipboard","ExecutePasteBuffer"};
constexpr const char script[]=R"(
count=0
function CreateUnitAtMouse(name,army,x,z,a)
    count=count+1
    assert(type(name)=='string' and type(a)=='number')
end
)";
struct Entity {
    const char* name;
    U id,army;
    bool prop,active,expired;
    float pose[7];
};
struct Plan {
    static constexpr unsigned size=9;
    Entity items[size]{};
    bool enabled,session;
    explicit Plan(U n) {
        session=n%13!=0;
        enabled=n%3!=0;
        U s=n+123;
        auto next=[&] { return (s=s*1664525u+1013904223u)>>8; };
        for (U i=0;i<size;++i) {
            auto& e=items[i];
            e.name=i%2?"uax0001":"units/Long_Test_Blueprint";
            e.army=next()%6;
            e.id=(e.army<<20)|(size-i);
            e.active=n%15!=0 && (next()&3);
            e.prop=n%11==0 || (next()%5==0);
            e.expired=n%17==0 || next()%6==0;
            for (U j=0;j<4;++j) e.pose[j]=float(int(next()%2001)-1000)*.001f;
            if ((n+i)%3==0) {
                e.pose[0]=1;
                e.pose[1]=e.pose[2]=e.pose[3]=0;
            }
            for (U j=4;j<7;++j) e.pose[j]=float(int(next()%32768)-14000)/32;
        }
    }
};

template<class T> int Run(int argc,char** argv) {
    const unsigned n=argc>1?std::atoi(argv[1]):512;
    appwin::Start();
    appwin::Bind(false);
    T h;
    for (U i=0;i<n;++i) {
        appwin::trial=i%23==2?3:0;
        appwin::memory.clear();
        std::printf("%u ",i);
        Plan p(i);
        h.RemoveLinks(i);
        h.Copy(p);
        std::printf(" /");
        if (i%9==4) appwin::source=L"invalid lua";
        else if (i%7==1) appwin::source=L"count=count+17";
        else if (appwin::memory.empty()) appwin::source=L"count=count+5";
        else appwin::source.assign(appwin::memory.data());
        h.Paste();
        Check(!appwin::open && !appwin::locked && !appwin::owned);
        std::puts("");
    }
    return 0;
}
} // namespace unitcopy
