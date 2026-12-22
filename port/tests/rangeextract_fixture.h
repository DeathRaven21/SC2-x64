#pragma once
#include "worldselect_fixture.h"
#include <cstring>
#include <cstdlib>
#include <string>

namespace worldselect {
inline std::string RangeCatalog() {
    std::string catalog=records;
    catalog.insert(catalog.find("'RALLYPOINT'"),"'FACTORY',");
    catalog.insert(catalog.find("'TRANSPORTATION'"),"'OVERLAYMISC',");
    return catalog;
}
inline std::string CommandMode(U trial) {
    std::string setup=R"lua(
function import(path)
    return {GetCommandMode=function()
        local names={'RULEUCC_Jump','RULEUCC_Teleport','RULEUCC_Move'}
        return n==3 and 'build' or 'order',{name=names[n+1]}
    end}
end
n=)lua";
    return setup+std::to_string(trial%4);
}
inline void Verify(bool ok) { if (!ok) std::abort(); }
inline U WordOf(float x) { U bits; std::memcpy(&bits,&x,4); return bits; }
inline float Real(U word) { float x; std::memcpy(&x,&word,4); return x; }
struct Ranges {
    U trial;
    float p[3]{10.25f,52,72.5f},next[3]{-19.5f,-7,5.25f};
    float rate=(int(trial%9)-2)*.25f,fraction=(trial%17)*.0625f;
    U flags=(trial*13)&63,caps=(trial*79)&63;
    bool shifted=(trial/4)&1;
    float guard=trial%3?17.f:0,staging=trial%31==16 ? Real(0x7fc12211) : trial%4?0:20;
    float shield=trial%29==9?Real(0xffc00800):trial%6==0?14.f:trial%6==2?-5.f:0;
    bool stealth=trial%5==0,cloak=trial%7==0;
    U Sensor(U i) const {
        U v=trial*61+i*199;
        if (!(trial%19) || (v&7)==3) return 0;
        return trial%11==7 ? 0xffffffff-v : v%129;
    }
    U Count(U actor) const { return actor?3+trial%4:trial%3==2 || trial%8==0?0:trial%11; }
    struct Weapon {
        U kind;
        bool dummy,disabled,active;
        float effective,maximum,minimum,lo,hi;
    };
    Weapon Level(U actor,U index) const {
        U i=actor*17+index*53+trial;
        float h=i%67==23?Real(0x7fc30001):float(i%26)-4;
        return {1+i%5,i%6==2,i%7==3,i%4!=2,i%3==1?h+1.f:-1.f,h,
                i%11==4?Real(0x7f800000):i%47==12?Real(0xffc11223):float(i%5),float(i%7)-1,h+actor*2};
    }
};
template<class Driver,class Rules> void ExtractAll(Rules rules,U count) {
    Data grids;
    for (U i=0;i<count;++i) {
        Plan p(i);
        p.units[0].category=i%3;
        p.units[1].category=3;
        p.units[2].category=4;
        p.units[0].queued=true;
        grids.Apply(i);
        Driver driver(grids,rules);
        Show(i);
        driver.Apply(p);
        driver.Extract(Ranges{i});
        std::putchar('\n');
    }
}
} // namespace worldselect