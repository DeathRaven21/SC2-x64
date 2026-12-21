#include "weaponvelocity_fixture.h"
#include "../src/moho/WeaponBlueprint.h"
#include "../src/moho/RandomStream.h"

namespace weaponvelocity {
using namespace Moho;
struct Native : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    RWeaponBlueprint weapon{"test",this};
    CRandomStream random;
    void Init(unsigned seed) { random=CRandomStream(seed); }
    double Draw(float speed,float spread,float limit,float distance,bool vary) {
        weapon.mMuzzleVelocity=speed;
        weapon.mMuzzleVelocityRandom=spread;
        weapon.mMuzzleVelocityReduceDistance=limit;
        return weapon.MuzzleVelocity(distance,vary ? &random : nullptr);
    }
    void Stream(bool full) {
        floats::Print(random.mTwister.mIndex);
        floats::Print(random.mSpare);
        floats::Print(int(random.mHasSpare));
        if (full) floats::Print(random.mTwister.mState);
    }
};
} // namespace weaponvelocity
int main(int argc,char** argv) {
    return weaponvelocity::Run<weaponvelocity::Native>(argc>1 ? std::atoi(argv[1]) : 8192);
}
