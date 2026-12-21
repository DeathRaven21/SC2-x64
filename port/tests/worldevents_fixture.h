#pragma once
#include "worldselect_fixture.h"
#include <string>

namespace worldselect {
inline std::string CursorCatalog() {
    std::string data=records;
    data.insert(data.find("'RALLYPOINT'"),"'FACTORY',");
    return data;
}
constexpr const char* modes=R"lua(
result=''
function import(path)
    assert(path=='/lua/ui/game/commandmode.lua')
    return {GetCommandMode=function()
        local list={
            {'',nil},{'order','RULEUCC_Move'},{'order','RULEUCC_Attack'},
            {'order','RULEUCC_Transport'},{'order','RULEUCC_CallTransport'},
            {'order','RULEUCC_Repair'},{'build','lifter'},{'build','engineer'},
            {'buildanchored','ground'},{'buildanchored','missing'},
            {'build','missing'},{'ping',nil},{'other',nil},{'ORDER','RULEUCC_Move'}
        }
        result=result..'G'
        local entry=list[code]
        return entry[1],{name=entry[2]}
    end}
end
)lua";

struct Click {
    U index,keys,id,code,target,caps[3],army,count;
    float point[3],feedback[2];
    bool valid;
    explicit Click(U i) : index(i) {
        code=1+i%14;
        keys=(i*0x143u)&0x7ff;
        const U ids[]{~0u,0xff123456,0,43,0x1200000};
        id=ids[(i/14)%5];
        valid=i%23!=0;
        target=(i/11)%4;
        army=i%19==0?1:i%29==0?2:0;
        count=(i/7)%6;
        for (U j=0;j<3;++j)
            caps[j]=((i/13+j)%4?0x200:0)|((i/17+j)%3?0x100:0);
        point[0]=12.f+(i%23)*.25f;
        point[1]=float(int(i%7)-3);
        point[2]=20.f+(i%17)*.5f;
        feedback[0]=float(i%640); feedback[1]=float(i%480);
    }
};

inline void CheckClick(bool condition,int line=__builtin_LINE()) {
    if (!condition) { std::fprintf(stderr,"worldevents line %d\n",line);std::abort(); }
}

template<class Driver,class Rules> void Clicks(Rules rules,U n) {
    Data grids;
    for (U i=0;i<n;++i) {
        Plan p(i);
        Click c(i);
        for (U j=0;j<3;++j) {
            p.units[j].category=j;
            p.units[j].selected=((i/5)>>j)&1;
        }
        Driver driver(grids,rules);
        driver.Apply(p);
        Show(i);
        driver.ClickEvents(c);
        std::puts("");
    }
}
} // namespace worldselect
