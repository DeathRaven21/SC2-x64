#include "../src/moho/WaterPass.h"
#include "waterpass_fixture.h"

namespace watertest {
using namespace Moho::draw;
struct Test {
    water::Quality quality;
    bool change=false;
    bool SetGlobalDefine(const std::string& key,const std::string& value,
                         const std::vector<std::string>& techniques) {
        if (techniques.size()!=1) std::abort();
        Define(key.c_str(),value.c_str(),techniques[0].c_str());
        return change;
    }
    void Recompile() { Print(22u); }
    void Projection(const Matrix4& m) { Print(m); }
    void Target() { Print(1u); }
    void Viewport(U w,U h) { Print(w); Print(h); }
    void Clear() { Print(2u); }
    void Clip(U index,const Vector3* point,const Vector3* normal,const Matrix4* matrix) {
        Plane(index,point,normal,matrix);
    }
    void Override(const char* name) { reversed=name!=nullptr; }
    bool reversed=false;
    void Cull(const Camera& camera) { Print(5u); Print(camera.matrices.viewProjection); }
    void Z(const Camera&) { Print(6u); }
    void Opaque(const Camera&) { Print(7u); }
    void Sky(const Camera& camera) { Print(8u); Print(camera.matrices.viewProjection); }
    void Models(const Camera& camera,const Vector4& lod,float elevation,U pass,U mask,U filter) {
        Group(camera.matrices.viewProjection,lod,elevation,pass);
        Print(mask);
        Print(filter);
    }
    void Blended(const Camera&) { Print(10u); }
    void ClearTextures() { if (reversed) std::abort(); Print(11u); }
    void ScreenOffset(float x,float y) { Print(x); Print(y); }
    void Samples(const Vector4* samples,U n) { Taps(samples,n); }
    void Filter() { Print(12u); }
    bool Good() const { return !reversed; }
    void Step(const Sample& s) {
        change=s.change;
        quality.Configure(*this,int(s.quality));
        Print(U(quality.value));
        auto taps=water::Gaussian(s.w,s.h,s.sigma,s.angle,s.gain,s.spacing);
        Taps(taps.data(),15);
        Camera main;
        main.matrices.view=s.view;
        main.matrices.projection=s.projection;
        main.matrices.viewProjection=s.combined;
        main.scaled=s.lod;
        water::Reflection plane;
        plane.terrain=(s.flags&1)!=0;
        plane.sky=(s.flags&2)!=0;
        plane.models=(s.flags&4)!=0;
        plane.Set(main,(s.flags&8)!=0,s.water,s.level);
        if (!plane.Draw(*this,s.w,s.h,main,s.shadow)) std::abort();
    }
};
} // namespace watertest
int main(int argc,char** argv) {
    return watertest::Exercise<watertest::Test>(argc>1?std::atoi(argv[1]):512);
}
