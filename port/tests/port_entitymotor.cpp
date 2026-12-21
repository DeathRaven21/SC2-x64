#include "../src/moho/EntityMotor.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/SimConsole.h"
#include "entitymotor_fixture.h"

namespace motor {
using namespace Moho;
struct Native {
    struct Spec final : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    } spec;
    Sim sim;
    RUnitBlueprint bp{"tree",&spec};
    HeightMap heights{8,8};
    STIMap map{heights};
    float* vars[4]{};
    Native() {
        sim.mMap=&map;
        Terrain(heights.Data());
        SIM_RegisterVariables();
        U index=0;
        for (auto* name:{"tree_AccelFactor","tree_SpringFactor","tree_DampFactor","tree_UprootFactor"})
            vars[index++]=static_cast<float*>(CSimConCommand::Find(name)->AsVariable()->Instance(sim).Value());
    }
    void Run(const Data& data,U) {
        for (int j=0;j<4;++j) *vars[j]=data.vars[j];
        Entity e(&sim);
        e.mConstant.mBlueprint=&bp;
        bp.mSizeX=data.size;
        std::memcpy(&e.mVariable.mTransform28,&data.pose,sizeof data.pose);
        e.mPendingCoords=e.mVariable.mTransform28;
        e.mPendingScale=.25f;
        {
            MotorFallDown fall;
            MotorSinkAway sink;
            Check(MotorFallDown::InstanceCount()==1 && MotorSinkAway::InstanceCount()==1);
            fall.Attach(e);
            sink.Attach(e);
            auto push=[&](const Push& p){ fall.Push({p.x,p.y,p.z},p.strength,p.uproot); };
            auto trace=[&](){
                Pose p;
                std::memcpy(&p,&e.mPendingCoords,sizeof p);
                Print(fall.mHeading,fall.mAngle,fall.mSpeed,fall.mUprooted,p,e.mPendingScale,!e.mDirty.Empty());
                e.mVariable.mTransform28=e.mPendingCoords;
            };
            push(data.a);
            if (data.two) push(data.b);
            for (U j=0;j<4;++j) {
                if (j==2 && !data.two) push(data.b);
                fall.Tick(e);
                trace();
            }
            sink.mSpeed=data.speed;
            sink.Tick(e);
            trace();
        }
        Check(!MotorFallDown::InstanceCount() && !MotorSinkAway::InstanceCount());
    }
};
} // namespace motor
int main(int argc,char** argv) { return motor::Cases<motor::Native>(argc,argv); }
