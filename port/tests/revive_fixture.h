#pragma once
#include "addweapon_script.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

namespace revive {
using U=std::uint32_t;
inline void Show(U n) { std::printf("%x,",n); }
inline U Raw(float n) { U word;std::memcpy(&word,&n,4);return word; }
inline U index=0;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"revive trial %u line %d\n",index,line);std::abort(); }
}
constexpr const char* names[]={"SILO","REBUILDER","CAPTURE","PODSTAGINGPLATFORM","AIRSTAGINGPLATFORM",
                              "TELEPORTATION","TELEPORTATIONTERMINUS","POD"};
inline U Key(const char* name) {
    for (U i=0;i<8;++i) if (!std::strcmp(names[i],name)) { Show(0xa0+i);return i; }
    std::fprintf(stderr,"unknown category %s",name);std::abort();
}
constexpr auto script=R"lua(
result=''
actor=unit
function actor:OnHealthChanged(n,old) result=result..'H'..n..'/'..old end
function actor:OnResurrected(who,why,hp)
  result=result..(self==actor and 'R' or '!')..(who==actor and 'S' or 'N')..why..hp
end
function actor:OnMotionVertEventChange(n,old) result=result..'V'..n..old end
function import(name)
 result=result..name
 return { Navigator={__index={}} }
end
)lua";
struct Sample {
    U type,shape,mask,layer,count,wait,manual;
    float rate,seconds;
    bool dead,destroyed,build,carrier,dummy,animation,prior,self,queues;
    float fraction;
    explicit Sample(U n) {
        auto seed=U(n*0x3c6ef35f+0x9e3779b1);
        auto next=[&](){seed=seed*1664525u+1013904223u;return seed>>9;};
        type=n%11;shape=n%3;mask=next()&255;layer=1u<<(next()%5);
        dead=n%19!=0;destroyed=n%23==1;
        build=(next()&3)==0;carrier=(next()&3)==0;dummy=next()&1;
        animation=next()&1;prior=n%3==2;self=next()&1;queues=next()&1;
        fraction=float(int(next()%23)-3)/16.f;
        count=next()%4;wait=next();manual=next();rate=1.25f;seconds=.3f;
    }
};
template<class Engine> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):1024;
    Engine run;
    for (index=0;index<count;++index) {
        std::printf("%u ",index);
        run.Test(Sample(index));
    }
    return 0;
}
} // namespace revive
