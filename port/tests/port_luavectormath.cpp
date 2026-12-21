#include "lua_vector_vm.h"
#include "../src/moho/LuaVectorMath.h"
#include "luavectormath_fixture.h"

namespace luavectors {
using namespace Moho::draw;
struct NativeMath : Native {
    NativeMath() : Native(LuaVectorMathBindings,26) {
        RegisterLuaVectorMath(L);
        // The x86 numeric non-table path can dereference the float as a
        // pointer. Invalid vector inputs must fail safely on the port.
        Run("local ok,msg=pcall(VLength,1) assert(not ok and "
            "string.find(msg,'Attempt to index non-table value',1,true))");
        for (float v:{Pi,TwoPi,HalfPi,InvPi,InvTwoPi,RadiansPerDegree,DegreesPerRadian})
            floats::Print(v);
        std::puts("");
    }
    void ArcSine(float x) {
        floats::Print(Asin(x));
        lua_getglobal(L,"math");
        lua_getfield(L,-1,"asin");
        lua_pushnumber(L,x);
        Check(!lua_pcall(L,1,1,0) && lua_gettop(L)==2);
        floats::Print(float(lua_tonumber(L,-1)));
        lua_pop(L,2);
    }
    void Helpers(Sample s) {
        auto a=Load<gpg::Vector3>(s.a),b=Load<gpg::Vector3>(s.b);
        auto xy=Load<Point2>(s.a),uv=Load<Point2>(s.b);
        auto q=Load<Rotation>(s.q);
        floats::Print(Acos(s.cosine));
        floats::Print(double(Sine(s.angle)));
        floats::Print(double(Cosine(s.angle)));
        floats::Print(AxisAngle(b,s.angle));
        floats::Print(AxisAngle(b,s.angle));
        floats::Print(RotateY(q));
        floats::Print(RotateZ(q));
        floats::Print(RotateX(q));
        floats::Print(LengthSq(xy));
        floats::Print(DistanceSq(xy,uv));
        floats::Print(LengthSqXZ(a));
        floats::Print(DistanceSqXZ(a,b));
        floats::Print(LengthXZ(a));
        floats::Print(DistanceXZ(a,b));
        floats::Print(Length(xy));
        floats::Print(Distance(xy,uv));
        floats::Print(DistanceSq(a,b));
        floats::Print(unsigned(SetMagnitude(a,s.magnitude)));
        floats::Print(a);
    }
};
} // namespace luavectors

int main(int argc,char** argv) {
    return luavectors::TestMath<luavectors::NativeMath>(argc>1 ? std::atoi(argv[1]) : 128);
}
