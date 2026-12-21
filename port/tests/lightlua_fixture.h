#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace lightlua {
using U=unsigned;
inline void Require(bool b) { if (!b) std::abort(); }
inline constexpr char init[]=R"lua(
unit={} entity={}
function check(i)
    local index=i%21-4.75
    local a=CreateLight(i/8,3.75,-5,7,8,9,i+0.25,index,1.5,1.25,-1)
    local b=CreateLight(i%33,-i,i,false,1,'3.5',2,0)
    assert(type(a)=='number' and type(b)=='number' and b~=a)
    if i%2==0 then assert(select('#',DestroyLight(a))==0) end
    if i%3==0 then DestroyLight(b) DestroyLight(b) end
    if i%5==0 then DestroyLight(-1) DestroyLight(3.75) end
    local owner=i%5==0 and entity or unit
    local bone=({-4,-2,0,1.75,false,'-2',13})[i%8+1]
    local c=CreateAttachLight(owner,bone,1+i,2.5,-1,'2.75',-3)
    local d=CreateAttachLight(owner,-1,false,index)
    local e=CreateAttachLight(owner,0,i,-1,3,4,5)
    assert(type(c)=='number' and c~=d and c~=e)
    assert(select('#',DestroyAttachLight(owner,d))==0)
    if i%2==0 then DestroyAttachLight(owner,d) end
    if i%3==0 then DestroyAttachLight(owner,c) end
    if i%4==0 then DestroyAttachLight(entity,e) end
    result=a..'/'..b..'/'..c..'/'..d..'/'..e
end
)lua";

inline void DumpCount(U bytes) { std::printf(" [%x]",bytes); }
inline void Dump(const void* p,unsigned count) {
    for (unsigned i=0;i<count;++i) {
        unsigned word;
        std::memcpy(&word,static_cast<const char*>(p)+i*4,4);
        std::printf(" %x",word);
    }
}
template<class T> int Cases(int argc,char** argv) {
    T driver;
    int count=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<count;++i) {
        std::printf("%d",i);
        driver.Play("check("+std::to_string(i)+")",unsigned(i)%4);
        std::puts("");
    }
    return 0;
}
} // namespace lightlua
