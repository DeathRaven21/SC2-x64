#pragma once
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>

namespace effectcalls {
using U=unsigned;
inline constexpr char init[]=R"lua(
left={} right={} handle={}
function check(n)
    result=''
    local function note(...)
        result=result..select('#',...)..':'
        local v=...
        if v==handle then result=result..'H'
        elseif type(v)=='table' then
            for _,entry in ipairs(v) do result=result..(entry==handle and 'H' or 'B') end
        else result=result..tostring(v) end
        result=result..'|'
    end
    local army=({0,1,8,-2,1.5,false,'ARMY_7'})[n%8+1]
    local name=n%5==1 and 'skip' or 'effect/'..n
    local b=({-2,-1,0,1,13,2.5,false})[n%8+1]
    note(CreateEmitterAtEntity(left,army,name))
    note(CreateEmitterOnEntity(right,army,name))
    note(CreateEmitterAtBone(right,b,army,name))
    note(CreateAttachedEmitter(left,b,army,name))
    note(CreateAttachedEmitter(right,b,army,name,false))
    note(CreateAttachedEmitter(right,b,army,name,false,77))
    note(CreateAttachedEmitter(right,b,army,name,nil))
    note(CreateEmittersOnEntity(left,army,{'a','skip','b'},true))
    note(CreateEmittersOnEntity(right,army,{'a','skip'},false))
    note(CreateEmittersOnEntity(right,army,{'a'}))
    local batch={'m','n','o'}
    local scale=({0,1.25,-2,'0.75',false,0.125,2.5})[n%8+1]
    local offset={n%11-3.25,1.5,-2}
    for _,emit in ipairs({CreateAttachedEmitters,CreateEmittersAtBone}) do
        note(emit(left,b,army,{'a','skip','b'},true))
        note(emit(right,b,army,{'skip','c'},false))
        note(emit(left,b,army,batch))
        note(emit(right,b,army,batch,false,scale))
        note(emit(left,b,army,batch,true,scale,offset))
        note(emit(right,b,army,batch,false,nil,offset))
        note(emit(left,b,army,{},true,scale))
        note(emit(left,b,army,{'point',[7]='sparse'},true,1,{1,0/0,3}))
        note(emit(left,b,army,{'last'},false,0,offset,77))
    end
    note(CreateEmittersAtEntity(left,army,{'a','skip','b'},true))
    note(CreateEmittersAtEntity(right,army,{'a','skip'},false))
    note(CreateEmittersAtEntity(right,army,batch))
    note(CreateEmittersAtEntity(right,army,batch,true,scale,offset))
    note(CreateEmittersAtEntity(left,army,batch,false,scale,offset))
    note(CreateEmittersAtEntity(left,army,{'last'},false,0,offset,79))
    note(CreateLightParticle(left,b,army,scale,n/16-3.75,name,'ramp_'..n))
    note(CreateLightParticle(right,b,army,n-8,scale,nil,false))
    note(CreateLightParticle(right,-1,1,1.25,0,17,9))
    note(CreateLightParticle(left,-2,army,2,5,'particle/long/filename'..n,'gradient/long/filename'..n))
    note(CreateAttachedBeam(left,b,army,n/16-3.75,scale,name))
    note(CreateBeamToEntityBone(left,b,right,n%9-3,army,scale,name))
    note(CreateEmitterPositionVector({n/16,-4.75,2},{1,'-2',n-3},army,name))
    note(CreateTrail(right,b,army,name))
    local bp=n%4==1 and 'Missing' or 'Beam/FILE.bp'
    note(CreateBeamEmitter(bp,army))
    note(CreateBeamEmitterOnEntity(n%3==1 and right or left,b,army,bp))
    note(CreateBeamEmitterOnEntity({},b,7,bp)) -- creation fails before entity lookup
    note(CreateBeamEntityToEntity(left,b,right,n%7-2,n%11-2,bp))
    note(AttachBeamEntityToEntity(left,b,right,n%7-2,n%11-2,n%4==1 and 'Missing' or 'Beam/FILE.bp'))
end
)lua";

inline U Bits(float value) {
    U result;
    std::memcpy(&result,&value,4);
    return result;
}
inline float Parameter(U slot) {
    if (slot>2) std::abort();
    std::printf(" p%u",slot);
    return slot==0 ? .25f:slot==1 ? -.5f:3.f;
}
inline void Parameter(U slot,float value) {
    std::printf(" s%u/%08x",slot,Bits(value));
}
inline void Parameters(U slot,const float* values,U count) {
    std::printf(" v%u/%u",slot,count);
    if (count!=3) std::abort();
    for (U j=0;j<count;++j) std::printf("/%08x",Bits(values[j]));
}
inline void Light(const float* p,const char* texture,const char* ramp,float size,float life,int army) {
    std::printf(" L%08x/%08x/%08x/%s/%s/%08x/%08x/%d",Bits(p[0]),Bits(p[1]),Bits(p[2]),
                texture,ramp,Bits(size),Bits(life),army);
}
inline bool Record(char kind,int which,int bone,const char* name,int army,bool flag) {
    std::printf(" %c%d/%d/%s/%d/%d",kind,which,bone,name,army,flag);
    return std::string(name)!="skip";
}
inline bool Pair(int first,int last,int army,bool bp) {
    std::printf(" b%d/%d/%d/%d",first,last,army,bp);
    return bp && army!=7;
}
template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    U count=argc>1?std::atoi(argv[1]):128;
    for (U i=0;i<count;++i) {
        auto result=d.Play("check("+std::to_string(i)+")");
        std::puts(result.c_str());
    }
    return 0;
}
} // namespace effectcalls
