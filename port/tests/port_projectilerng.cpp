#include "projectilerng_fixture.h"
#include "../src/moho/SimPrecision.h"
#include "../src/moho/ProjectileBlueprint.h"
#include "../src/moho/RandomStream.h"

namespace projectile {
using namespace Moho;
struct Native : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    RProjectileBlueprint shot{"initial",this};
    CRandomStream random;
    void Init(unsigned seed) { random=CRandomStream(seed); }
    void Draw(const Input& f) {
        shot.mDisplay.mUniformScale=f.values[0];
        shot.mDisplay.mMeshScaleRange=f.values[1];
        shot.mDisplay.mMeshScaleVelocity=f.values[2];
        shot.mDisplay.mMeshScaleVelocityRange=f.values[3];
        shot.mPhysics.mTurnRate=f.values[4];
        shot.mPhysics.mTurnRateRange=f.values[5];
        shot.mPhysics.mLifetime=f.values[6];
        shot.mPhysics.mLifetimeRange=f.values[7];
        shot.mPhysics.mInitialSpeed=f.values[8];
        shot.mPhysics.mInitialSpeedRange=f.values[9];
        shot.mPhysics.mMaxSpeed=f.values[10];
        shot.mPhysics.mMaxSpeedRange=f.values[11];
        shot.mPhysics.mAcceleration=f.values[12];
        shot.mPhysics.mAccelerationRange=f.values[13];
        shot.mPhysics.mPositionX=f.values[14];
        shot.mPhysics.mPositionY=f.values[15];
        shot.mPhysics.mPositionZ=f.values[16];
        shot.mPhysics.mPositionXRange=f.values[17];
        shot.mPhysics.mPositionYRange=f.values[18];
        shot.mPhysics.mPositionZRange=f.values[19];
        shot.mPhysics.mDirectionX=f.values[20];
        shot.mPhysics.mDirectionY=f.values[21];
        shot.mPhysics.mDirectionZ=f.values[22];
        shot.mPhysics.mDirectionXRange=f.values[23];
        shot.mPhysics.mDirectionYRange=f.values[24];
        shot.mPhysics.mDirectionZRange=f.values[25];
        shot.mPhysics.mRotationalVelocity=f.values[26];
        shot.mPhysics.mRotationalVelocityRange=f.values[27];
        auto& r=random.mTwister;
        using floats::Print;
        Print(shot.Position(r));
        Print(shot.Direction(r));
        Print(shot.Lifetime(r));
        Print(shot.InitialSpeed(r));
        Print(shot.MaxSpeed(r));
        Print(shot.Acceleration(r));
        Print(shot.TurnRate(r));
        Print(shot.MeshScale(r));
        Print(shot.MeshScaleVelocity(r));
        Print(shot.RotationalVelocity(random));
    }
    void Stream(bool full) {
        floats::Print(random.mTwister.mIndex);
        floats::Print(random.mSpare);
        floats::Print(int(random.mHasSpare));
        if (full) floats::Print(random.mTwister.mState);
    }
};
} // namespace projectile
int main(int argc,char** argv) {
    const int count=argc>1 ? std::atoi(argv[1]) : 8192;
    projectile::Run<projectile::Native>(count);
    Moho::SimPrecision worker;
    return projectile::Run<projectile::Native>(count);
}
