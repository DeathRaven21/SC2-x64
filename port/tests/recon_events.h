#pragma once
#include "reconcreate_fixture.h"
#include <string>

namespace reconevents {
using namespace reconcreate;
inline const char* callbacks=R"(
result=''
brain={}
function brain:OnIntelChange(blip,mask,gained)
    if self~=brain or not blip or not blip.OnLayerChange then result=result..'?' end
    result=result..(gained and '+' or '-')..mask
end
source={}
function source:OnDetectedBy(index)
    result=result..'D'..index
end
)";
inline void Snapshot(const void* digest,const char* events,const std::string& trace) {
    std::printf(" [%s] ",events);
    const auto* p=static_cast<const unsigned char*>(digest);
    for (int i=0;i<96;++i) std::printf("%02x",p[i]);
    std::printf(" %zu ",trace.size());
    for (auto c:trace) std::putchar(c=='\n'?'|':c);
    std::puts("");
}
template<class Driver> int RunChanges(int n) {
    for (U i=0;i<U(n);++i) {
        Case c{i};
        c.lightCount=0;
        std::printf("%u",i);
        Driver d(c);
        d.Update(i&127u,(i>>4)&15u,(i&32)!=0);
        d.Update(0,15u^(i&15u),(i&64)!=0);
        d.Update(0,i&15u,(i&1)!=0);
        d.Clear();
        d.Results();
    }
    return 0;
}
} // namespace reconevents
