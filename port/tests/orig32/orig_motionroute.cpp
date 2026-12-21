#include "unit_runtime.h"
#include "unit_weapon.h"
#include "../motionroute_fixture.h"

namespace motionroute {
struct Original {
    unit32::Unit unit;
    weaponunit32::Weapon gun;
    U bp[0x940/4]{},weapon[0x400/4]{},agent[0xe0/4]{},motion[0x168/4]{};
    U attacker[0x110/4]{0x1367f84},w=gun.Obj();
    Pose pose{};
    void Begin(const Data& d) {
        pose=d.pose;
        auto* u=unit.words;
        u[0x19c/4]=P(bp);
        std::memcpy(u+0xa0/4,&pose,sizeof pose);
        *reinterpret_cast<unsigned char*>(unit.Obj()+0x18c)=d.building;
        u[0x358/4]=d.movement;
        u[0x768/4]=d.present ? P(agent):0;
        u[0x848/4]=d.armed ? P(attacker):0;
        bp[0x218/4]=Bits(d.options.angle);
        bp[0x750/4]=Bits(d.duration);
        attacker[0x90/4]=P(&w);
        attacker[0x94/4]=P(&w)+4;
        weapon[0x13c/4]=d.slaved;
        weapon[0x10c/4]=Bits(d.options.arc);
        gun.words[0x48/4]=P(weapon);
        gun.words[0x5c/4]=d.valid ? 2:0;
        std::memcpy(gun.words+0x68/4,&d.target,12);
        agent[0xc/4]=Bits(d.agent.x);
        agent[0x10/4]=Bits(d.agent.z);
        agent[0x18/4]=d.flags;
        agent[0x38/4]=Bits(d.heading);
        agent[0x34/4]=Bits(d.current);
        motion[0]=unit.Obj();
        std::memcpy(motion+0xc/4,&d.normal,12);
        std::memcpy(motion+0x24/4,&d.direction,12);
        motion[0x90/4]=U(d.updating)|(U(d.turning)<<8);
        motion[0x128/4]=Bits(d.tick);
        std::memcpy(motion+0x12c/4,&d.start,sizeof(Pose));
        std::memcpy(motion+0x148/4,&d.end,sizeof(Pose));
    }
    static float Value(U bits) {
        float f;
        std::memcpy(&f,&bits,4);
        return f;
    }
    void Tick() {
        U result=Call(0x7bd120,{},{P(motion),P(&pose)})&255;
        std::memcpy(unit.words+0xa0/4,&pose,sizeof pose);
        Vector3 v;
        std::memcpy(&v,motion+0x24/4,12);
        U state=motion[0x90/4];
        Trace(result,pose,Value(agent[0x38/4]),v,Value(motion[0x128/4]),state&255,(state>>8)&255);
    }
};
} // namespace motionroute
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    for (unsigned f:{0x1098040,0x1098090,0x1098220}) Call(f);
    return motionroute::Run<motionroute::Original>(argc>1 ? std::atoi(argv[1]):4096);
}
