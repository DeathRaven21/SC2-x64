#include "orig32.h"
#include "../strategiccircle_fixture.h"

namespace strategiccircle {
struct Point { float x,y; };
struct Circle { Point center;float radius; };
Circle Test(const std::vector<Point>& points) {
    U owner[5]{};
    Circle result{{-8,2},13};
    Check(Call(0xc18810,{0,P(&result)})==P(&result));
    Check(result.center.x==-8 && result.center.y==2 && result.radius==13);
    result={};
    Check(Call(0xdad420,{0,P(owner)},{U(points.size()),P(points.data()),P(&result),Bits(1.e-5f)})==P(owner));
    Check(owner[0]==Bits(1.e-5f) && !owner[1] && owner[2]==0xdad8b0 &&
          owner[3]==0xdad910 && owner[4]==0xdada80);
    return result;
}
} // namespace strategiccircle
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0xefff41,reinterpret_cast<void*>(strategiccircle::Draw));
    return strategiccircle::Run<strategiccircle::Point>(argc,argv,strategiccircle::Test);
}
