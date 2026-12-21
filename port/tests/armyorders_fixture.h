#pragma once
#include "ability_modifiers_fixture.h"
#include <string>

namespace armyorders {
using modifiers::Check;
using modifiers::U;
using modifiers::Show;
inline constexpr const char* slots[]={"alpha","slot-longer-than-sixteen","Alpha","","third","missing"};
inline constexpr const char* settings[]={"main","reserve","quiet","none","noName","invalid","inherited","finite"};
inline constexpr const char* calls[]={"a","b","c","d","e","f","g","h","indirect"};
inline constexpr const char* actors[]={"u1","u2","u3","u4","u5","u6","u7"};
inline constexpr const char* paths[]={"ability.lua","resource/sub/extra.lua",""};
inline constexpr const char* script=R"lua(
main={Blueprint='AlPha',InitialUses=0,MaxUses=0}
reserve={Blueprint='Beta\\Path',InitialUses='3',MaxUses=7.5}
quiet={Blueprint='empty'}
none={Blueprint='NONE'}
noName={InitialUses=5}
invalid={Blueprint=7}
inherited=setmetatable({}, {__index=main})
finite={Blueprint='Beta\\Path',InitialUses=3,MaxUses=8}
indirect=setmetatable({}, {__index={AbilitySlot='alpha'}})
a={AbilitySlot='alpha'}
b={AbilitySlot='slot-longer-than-sixteen'}
c={AbilitySlot='Alpha'}
d={AbilitySlot=''}
e={AbilitySlot='third'}
f={AbilitySlot='missing'}
g={AbilitySlot=1}
h={AbilityId='alpha'}
__blueprints={[0]={tag='X'},[1]={tag='Y'},[2]={tag='Z'}}
u1={id='1'} u2={id='2'} u3={id='3'} u4={id='4'} u5={id='5'} u6={id='6'} u7={id='7'}
result=''
table={insert=function(t,v) result=result..'+'..v.id; t[#t+1]=v end}
function import(path)
 result=result..'['..path..']'
 return { OnAbility=function(list,bp,phase)
     result=result..bp.tag..phase..#list
     for i=1,#list do result=result..list[i].id end
 end }
end
)lua";
inline U Lookup(const std::string& key) {
    std::printf("(%s)",key.c_str());
    return key=="alpha"?0:key=="beta/path"?1:key=="empty"?2:3;
}
struct Sample {
    U enabled,sets,size[3],id[7],member[3][8],tick;
    Sample(U i,floats::Random& r) {
        enabled=r.Next();sets=i%4;tick=r.Next()&0xffff;
        for (U k=0;k<7;++k) id[k]=((r.Next()&0xffff)<<3)+k;
        for (U j=0;j<sets;++j) {
            size[j]=(i%9==0)?7:r.Next()%9;
            for (U k=0;k<size[j];++k) member[j][k]=(i%9==0)?k:r.Next()%7;
        }
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    floats::Random r{0x810de0};
    for (U i=0;i<count;++i) {
        Sample sample(i,r);
        Driver d(sample);
        d.Add(0,0);d.Add(0,1);d.Add(1,(i&1)?1:7);d.Add(2,2);
        d.Add(3,3);d.Add(3,4);d.Add(3,5);d.Add(3,6);
        if (i&1) d.Add(3,1);
        if (i&2) d.Add(4,i%3);
        d.Add(1,4);
        d.ShowSlots();
        for (U j=0;j<6;++j) d.Find(j);
        d.Issue(1,0xff,0xff,0,0);
        d.Issue(1,1,0,0,0);
        d.Issue(1,1,1,3,0);
        d.Issue(0,1,1,0,0);
        d.Issue(2,1,1,0,0);
        for (U j=0;j<9;++j) d.Issue(1,i%8,i%8,0,j);
        d.ShowSlots();
        for (U j=0;j<4;++j) d.Issue(1,0,0,0,1);
        d.ShowSlots();d.Finish();
        std::putchar('\n');
    }
    return 0;
}
} // namespace armyorders
