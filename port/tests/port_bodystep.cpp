#include "bodystep_fixture.h"
#include "../src/moho/PhysBody.h"

namespace bodystep {
using namespace Moho;
template<class T> T Read(const float* values) {
    T result;
    std::memcpy(&result,values,sizeof(result));
    return result;
}
gpg::Vector3 Vec(const float* v) { return Read<gpg::Vector3>(v); }
struct Native {
    SPhysConstants constants;
    SPhysBody body;
    explicit Native(const Input& t) : body(&constants,Read<PhysBodyParameters>(t.params)) {
        constants.mGravity=Vec(t.gravity);
        body.SetTransform(Read<VTransform>(t.pose));
        body.mVelocity=Vec(t.velocity);
        body.mAngularMomentum=Vec(t.angular);
    }
    void Trace() {
        Dump(&body.mPosition,3);Dump(&body.mRotation,4);
        Dump(&body.mVelocity,3);Dump(&body.mAngularMomentum,3);
    }
    void Axis(const Input& t) {
        auto q=AngularStep(Vec(t.angular));
        Dump(&q,4);
    }
    void Linear(const Input& t) { body.AdvanceLinear(t.dt,Vec(t.force)); }
    void Angular(const Input& t) { body.AdvanceAngular(t.dt,Vec(t.torque)); }
    void Forces(const Input& t) { body.AdvanceForces(t.dt,Vec(t.force),Vec(t.torque)); }
    void World(const Input& t) { body.Impulse(Vec(t.impulse),Vec(t.point)); }
    void Local(const Input& t) { body.LocalImpulse(Vec(t.impulse),Vec(t.point)); }
    void Fall(const Input& t) { body.AdvanceFall(t.dt,t.density); }
    void Tumble(const Input& t) { body.AdvanceTumble(t.dt,Vec(t.angular)); }
    void Ballistic(const Input& t) { body.AdvanceBallistic(t.dt,Vec(t.angular),t.density); }
    void Parameters(const Input& t) {
        body.SetParameters(Read<PhysBodyParameters>(t.newParams));Dump(&body.mMass,10);
    }
};
} // namespace bodystep
int main(int argc,char** argv) { return bodystep::Cases<bodystep::Native>(argc,argv); }
