#pragma once
#include "mapplacement_fixture.h"
#include <initializer_list>
namespace motionroute {
using namespace placement;
struct Quat { float w,x,y,z; };
struct Pose { Quat rotation; Vector3 position; };
static_assert(sizeof(Pose)==28);
struct Options { float angle,arc; };
// Distinct (AttackAngle,SlavedToBodyArcRange) pairs in the supplied bp.scd.
constexpr Options observed[]{{0,1},{80,135},{0,10},{0,130},{60,130},{35,155},{60,115},
                             {0,50},{10,1},{0,175},{0,65},{60,140},{60,10},{0,40}};
struct Data {
    U seed,movement,flags;
    bool present,building,updating,turning,armed,valid,slaved;
    float heading,current,tick,duration;
    Options options;
    Pose pose,start,end;
    Vector3 normal,direction,agent,target;
    U Next() { seed=seed*1664525+1013904223; return seed>>8; }
    float Scalar() { return float(int(Next()%65537)-32768)*.0101f; }
    Vector3 Vec() { return {Scalar(),Scalar(),Scalar()}; }
    Quat Rotation() {
        constexpr Quat values[]{{1,0,0,0},{0,0,-1,0},{.8f,0,.6f,0},{-.5f,.5f,.5f,-.5f},
                                {.70710677f,0,-.70710677f,0},{.6f,0,0,.8f}};
        return values[Next()%6];
    }
    explicit Data(U i) : seed(i*0xabce781u) {
        movement=Next()%11;
        flags=i%5 ? (Next()&2):Next()%4;
        present=i%11!=1;
        building=i%29==5;
        updating=Next()%2;
        turning=Next()%2;
        armed=i%4!=2;
        valid=i%9!=1;
        slaved=i%7!=1;
        heading=Scalar()*.01f;
        current=Scalar()*.01f;
        tick=i%6==0 ? float(1+Next()%4):0;
        duration=float(1+Next()%5)*.25f;
        options=observed[Next()%14];
        pose={Rotation(),Vec()}; start={Rotation(),Vec()}; end={Rotation(),Vec()};
        direction=i%5 ? Vec():Vector3{0,7,0};
        agent=Vec(); target=i%23==0 ? pose.position:Vec();
        constexpr Vector3 axes[]{{0,1,0},{0,.6f,.8f},{.6f,.8f,0},{0,-1,0},{0,.9999f,0}};
        normal=axes[Next()%5];
    }
};
inline void Trace(U result,const Pose& p,float heading,Vector3 dir,float tick,bool update,bool turning) {
    Word(result);
    for (float x:{p.rotation.w,p.rotation.x,p.rotation.y,p.rotation.z}) Word(Bits(x));
    Point(p.position);
    Word(Bits(heading));
    Point(dir);
    Word(Bits(tick));
    Word(update);Word(turning);
}
template<class Driver> int Run(U n) {
    Driver driver;
    for (U i=0;i<n;++i) {
        Data d(i);
        driver.Begin(d);
        for (U j=0;j<4;++j) {
            Word(i);Word(j);
            driver.Tick();
            std::puts("");
        }
    }
    return 0;
}
} // namespace motionroute
