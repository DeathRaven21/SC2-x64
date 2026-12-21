#pragma once
#include "constructionbar_fixture.h"

namespace worldselect {
constexpr const char* cargoScript=R"lua(
local mode={}
function mode.StartCommandMode(name,data)
    result=result..(name=='order' and data.name=='RULEUCC_Transport' and '+' or '?')
end
function mode.EndCommandMode(cancel)
    result=result..(cancel==false and '-' or '?')
end
function import(path)
    assert(path=='/lua/ui/game/commandmode.lua')
    return mode
end
)lua";

struct Manifest {
    static constexpr U capacity=24;
    U id[capacity+1]{},type[capacity]{},size=0;
    U selected=0,building=0,dead=0,carrier=8,offset=0;
    explicit Manifest(U n) {
        carrier=n%3==0?6:n%3==1?8:7;
        size=n%5==0?n%capacity:capacity;
        offset=n%4==1?n%7:0;
        for (U i=0;i<capacity;++i) {
            id[i]=100+i;
            type[i]=(n+13*i)%(1+n%16);
            if (n%4==2 && i%5==0) building|=1u<<i;
            if (n%7==2 && i%3==0) dead|=1u<<i;
            if (n%4 && (i+n)%6==1) selected|=1u<<i;
        }
        if (n%4==3 && size) id[size-1]=id[0];
        if (n%3==0) id[2]=0x123456; // not in this frame
        if (n%8==1) selected=0;
    }
};
} // namespace worldselect
