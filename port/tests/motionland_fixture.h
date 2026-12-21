#pragma once
#include "motionroute_fixture.h"
namespace motionland {
using namespace motionroute;
inline constexpr const char* setup=R"lua(
result = ''
owner = {}
local function notify(code)
    return function(self,next,old)
        assert(self == owner)
        result = result .. code .. old .. '>' .. next .. ','
        return self, code
    end
end
owner.OnMotionHorzEventChange = notify('H')
owner.OnMotionVertEventChange = notify('V')
owner.OnMotionTurnEventChange = notify('T')
owner.OnMotionStateChange = notify('S')
)lua";
inline void Animation(const char* name,int slot,const char* detail,int value) {
    Check(name && *name && slot==-1 && value==-1);
    std::printf("(%s,%s)",name,detail ? detail:"");
}
struct Trial : Data {
    bool dead,animation;
    float interval;
    U state,turn,horizontal,vertical;
    std::uint8_t costs[dim*dim];
    std::uint16_t heights[(dim+1)*(dim+1)];
    explicit Trial(U i):Data(i) {
        dead=Next()%5==0;
        animation=Next()%3!=0;
        interval=.25f+Next()%14*.125f;
        state=Next()%4;turn=Next()%3;horizontal=Next()%2;vertical=Next()%5;
        agent={2+Next()%25*.5f,3,2+Next()%25*.5f};
        for (auto& x:heights) x=256+Next()%70;
        for (auto& x:costs) x=Next()%7 ? 1:255;
    }
};
inline void Raw(const void* data,U n) {
    for (U i=0;i<n;++i) {
        U value;
        std::memcpy(&value,static_cast<const char*>(data)+4*i,4);
        Word(value);
    }
}
template<class Driver> int Run(U n) {
    Driver d;
    for (U i=0;i<n;++i) {
        Trial t(i);
        Word(i);
        d.Begin(t);
        d.Tick(t.interval);
        d.Move(i%2==0);
        d.Move(i%2==0);
        d.Turn(2);
        d.Turn(1);
        d.State(2);
        d.State(3);
        d.Attach();
        d.Attach();
        d.Animate("Move","Left");
        d.Animate("",nullptr);
        d.Trace();
        std::puts("");
    }
    return 0;
}
} // namespace motionland
