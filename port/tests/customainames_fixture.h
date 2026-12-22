#pragma once
#include "customaiowners_fixture.h"

namespace customainames {
using namespace customaiowners;
inline constexpr char setup[]=R"lua(
function import(path)
    assert(path=="/lua/ui/lobby/aiNames.lua")
    calls=calls+1
    local list={"Ace","Ace","ace","Unit 12","AI_PLAYER","a very long player name","Alpha"}
    local groups={}
    for k,key in ipairs({"uef","cybran","illuminate"}) do
        local group={}
        groups[key]=group
        for j=1,(trial+k+calls)%10 do
            group[j*3]=list[(j+trial+k)%#list+1]
        end
        if trial%3==1 then group.tag="unusual" end
    end
    return {ainames=groups}
end
)lua";
struct Draws {
    U i,count=0,checksum=0;
    U Draw(U size) {
        U n=count++;
        checksum=checksum*131+size;
        if (!size) return 0;
        if (i%7==2) return 0;
        if (i%7==4) return n%100==99?1:0;
        if (i%7==5) return size;
        return (i*7919+n*31)%size;
    }
};
inline Draws draws{};
inline U Draw(U size) { return draws.Draw(size); }
inline void Group(U key,U size) { std::printf(" %08x/%u",key,size); }
inline void Name(const std::string& text,bool used) { Text(text);std::printf("=%u",U(used)); }

template<class Probe> int Run(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):512;
    Probe p;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        draws={i};
        p.Start(i);
        p.Script("calls=0;trial="+std::to_string(i));
        p.Load();
        p.Dump();
        int id=int(i%5)-1;
        for (U n=0;n<1+i%8;++n) {
            auto name=p.Pick(id);
            Text(name);
            if (n==3 && i%4) p.Release(id,name);
            if (n==6) p.Release(4,"missing reservation");
        }
        p.Dump();
        p.Release(id,"Unit 12");
        if (i%2) p.Load();
        p.Script(i%2?"assert(calls==6)":"assert(calls==3)");
        std::printf(" %u/%u",draws.count,draws.checksum);
        for (U n=0;n<3+i%17;++n) {
            U key=(i+n*13)%23-11;
            if (n==2) key=0x80000000;
            if (!n) key=0x7fffffff;
            p.Insert(key,n%3,(i+5*n)%3);
        }
        p.Assign((i/3)%3,i%3);
        p.Dump();
        U start=(i*113)%(p.Size()+1),end=(i*1777)%(p.Size()+1);
        if (start>end) std::swap(start,end);
        p.Erase(start,end);
        p.Dump();
        p.Stop(i);
        std::puts("");
    }
    return 0;
}
} // namespace customainames