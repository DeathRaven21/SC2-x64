#include "orig32.h"
#include "../bodystep_fixture.h"

namespace bodystep {
struct Original {
    U data[24]{},b=P(data);
    explicit Original(const Input& t) {
        Call(0x785b60,{b,P(t.params)},{P(t.gravity)});
        Call(0x785cd0,{0,0,0,0,0,P(t.pose)},{b});
        std::memcpy(data+18,t.velocity,12);
        std::memcpy(data+21,t.angular,12);
    }
    void Trace() { Dump(data+11,13); }
    void Axis(const Input& t) {
        U q[4]{};
        Call(0x787e30,{0,0,0,0,P(q)},{Bits(t.angular[0]),Bits(t.angular[1]),Bits(t.angular[2])});
        Dump(q,4);
    }
    void Linear(const Input& t) { Call(0x785db0,{b,0,P(t.force)},{Bits(t.dt)}); }
    void Angular(const Input& t) { Call(0x785ec0,{P(t.torque),0,0,0,0,b,Bits(t.dt)}); }
    void Forces(const Input& t) { Call(0x7863e0,{b,P(t.force)},{Bits(t.dt),P(t.torque)}); }
    void World(const Input& t) { Call(0x786500,{0,b,P(t.impulse),0,P(t.point)}); }
    void Local(const Input& t) { Call(0x7865f0,{0,0,0,0,0,b},{P(t.impulse),P(t.point)}); }
    void Fall(const Input& t) { Call(0x7860f0,{0,0,0,0,0,b},{Bits(t.dt),Bits(t.density)}); }
    void Tumble(const Input& t) { Call(0x786230,{P(t.angular),0,0,0,0,b,0,0,0,Bits(t.dt)}); }
    void Ballistic(const Input& t) { Call(0x7863b0,{b},{Bits(t.dt),P(t.angular),Bits(t.density)}); }
    void Parameters(const Input& t) { Call(0x785c50,{P(t.newParams),b});Dump(data+1,10); }
};
} // namespace bodystep
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return bodystep::Cases<bodystep::Original>(argc,argv);
}
