#include "simprecision_fixture.h"
#include "gpg/LuaNumbers.h"
#include <cmath>
#include "../src/moho/AimMath.h"
#include "../src/moho/Projectile.h"
#include "../src/moho/DebugDraw.h"
#include "../src/moho/LuaVectorMath.h"
#include "../src/moho/RotationMath.h"
#include "../src/moho/SharedRandom.h"
#include "../src/moho/SimPrecision.h"
#include "../src/moho/UnitMotion.h"

namespace simprecision {
void Compare(const Case& c) {
    using namespace Moho;
    using floats::Print;
    CMersenneTwister stream;
    stream.Seed(c.seed);
    Print(RandomRange(stream,c.a,c.b));
    draw::HeightField height{c.heights,4,3};
    Print(height.Sample(c.x,c.z));
    gpg::Vector3 v{c.vector[0],c.vector[1],c.vector[2]},w=v;
    Print(unsigned(draw::SetMagnitude(v,c.limit)));
    Print(v);
    Print(unsigned(draw::LimitMagnitude(w,c.limit)));
    Print(w);
    draw::Rotation q{c.rotation[0],c.rotation[1],c.rotation[2],c.rotation[3]};
    Print(MotionRotationVector(q));
    draw::Normalize(q);
    Print(q);
    // Include the spare Gaussian sample and a second pair after it.
    CRandomStream random(c.seed);
    for (int i=0;i<4;++i) Print(random.Gaussian());
    auto source=gpg::Vector3{c.vector[0],c.vector[1],c.vector[2]};
    auto dest=gpg::Vector3{c.rotation[0],c.rotation[1],c.rotation[2]};
    Print(Projectile::RedirectRotation(source,dest));
    Print(draw::ApproxAsin(c.rotation[1]));
    Print(draw::OrientFromDir(source));
    SPhysConstants constants;
    constants.mGravity.y=-4.9f;
    float high=-9,low=9;
    Print(unsigned(constants.BallisticAngles(source,dest,c.a,&high,&low)));
    Print(high);
    Print(low);
    Print(sc2_lua_pow(c.vector[0],2.f));
    Print(sc2_lua_pow(c.a,-3.f));
    Print(sc2_lua_pow(.01f+std::abs(c.b),c.rotation[1]));
}
} // namespace simprecision

int main(int argc,char** argv) {
    using Moho::SimPrecision;
    int count=argc>1 ? std::atoi(argv[1]) : 4096;
    if (SimPrecision::Single()) return 1;
    simprecision::Run(count);
    {
        SimPrecision worker;
        { SimPrecision nested; }
        if (!SimPrecision::Single()) return 1;
        simprecision::Run(count);
    }
    if (SimPrecision::Single()) return 1;
    return simprecision::Run(1);
}
