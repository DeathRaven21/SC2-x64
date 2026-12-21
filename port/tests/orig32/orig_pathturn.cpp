#include "path_motion.h"

namespace pathturn {
struct Original : Body {
    U limits[16]{};
    void Dump(float speed) {
        for (U v:limits) Print(v);
        Print(CallSSE(0x7885c0,{0,0,0,0,P(limits)},{Bits(speed)}));
        Print(CallF(0x788700,{P(limits)}));
    }
    void Rotate(Vector3 from,Vector3 to,float angle) {
        U result[2]{};
        Require(Call(0x788180,{0,0,0,0,P(result)},
                     {Bits(from.x),Bits(from.z),Bits(to.x),Bits(to.z),Bits(angle)})==P(result));
        Print(result);
    }
    void Run(const Input& d) {
        Configure(d);
        U dest=P(limits);
        Require(Call(0x787f60,{P(&d.forward),P(&d.goal)},{dest,p,P(&d.from),Bits(d.cap)})==dest);
        Dump(d.speed);
        Call(0x787f90,{0,0,0,0,dest},{p,P(&d.goal),P(&d.from),P(&d.forward),Bits(d.cap*.2f),1});
        Dump(d.speed);
        for (U geometryOnly:{0,1}) {
            std::memset(limits,0,sizeof(limits));
            Require(Call(0x787e90,{p+0xa0,0,P(&d.goal)},{dest,p,Bits(d.cap),geometryOnly})==dest);
            Dump(d.speed);
        }
        Rotate(d.forward,d.goal-d.from,d.angle);
        Rotate(d.goal-d.from,d.forward,d.angle);
        float from[]{d.forward.x,d.forward.z},rotation[4]{},direction[2]{};
        Call(0x7887a0,{P(from),0,0,0,P(rotation)});
        Print(rotation);
        Require(Call(0x788830,{0,0,0,0,P(from),P(direction)})==P(direction));
        Print(direction);
        for (float limit:{0.f,d.speed,d.cap}) {
            auto v=d.forward;
            auto weights=d.goal-d.from;
            Call(0x788360,{P(&weights),0,0,0,P(&v)},{Bits(limit)});
            Print(v);
        }
    }
};
} // namespace pathturn
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return pathturn::Run<pathturn::Original>(argc,argv);
}