#include "../src/moho/RuntimeEffect.h"
#include "../src/moho/Entity.h"
#include "fxaccess_fixture.h"

namespace fxaccess {
using namespace Moho;
struct Probe : CEffectImpl {
    Probe() {
        mParameters.resize(12,0);
        mTextures.resize(3);
    }
    void Changed(unsigned slot,unsigned count) override { fxaccess::Changed(slot,count); }
    void Notify(unsigned slot) {
        CEffectImpl::Changed(slot,3);
        CurveChanged(slot);
        Placed();
    }
};
struct Native {
    IEffect base;
    Probe probe;
    IEffect& effect=probe;
    Entity entity;
    SEfxCurve curve;
    const std::string* empty=probe.TextureName(0);
    void Defaults(const Case& c) {
        base.SetTexture(c.n,c.name);
        base.SetParameter(c.n,c.f[0]);
        base.SetVector(c.n,c.v);
        base.SetParameters(c.n,c.f,4);
        base.SetCurve(c.n,curve);
        base.Attach(entity);
        base.Attach(entity,-1);
        base.Update();
        Check(!base.TextureName(c.n) && !base.Texture(c.n) && !base.Curve(c.n));
        floats::Print(base.Parameter(c.n));
        floats::Print(base.Vector(c.n));
        floats::Print(base.Color(c.n));
        effect.SetCurve(c.n,curve);
        Check(!effect.Curve(c.n));
        effect.Update();
        probe.Notify(c.n);
    }
    void Parameters(const Case& c) {
        effect.SetParameter(c.slot,c.f[0]);
        floats::Print(probe.mParameters[c.slot]);
        floats::Print(effect.Parameter(c.slot));
        effect.SetParameters(c.slot,c.f,4);
        floats::Print(effect.Vector(c.slot));
        floats::Print(effect.Color(c.slot));
        effect.SetVector(c.slot,c.v);
        for (float x:probe.mParameters) floats::Print(x);
    }
    void Texture(const Case& c) {
        effect.SetTexture(c.texture,c.name);
        auto owner=effect.Texture(c.texture);
        auto* name=effect.TextureName(c.texture);
        Check(owner ? name==&owner->GetName() && owner->mRefCount==2 : name==empty);
        std::printf("[%s]",name->c_str());
        effect.SetTexture(c.texture,c.n&1 ? nullptr : "");
        Check(effect.TextureName(c.texture)==empty && !effect.Texture(c.texture));
        if (owner) {
            Check(owner->mRefCount==1);
            std::printf("[%s]",owner->GetName().c_str());
        }
    }
};
} // namespace fxaccess
int main(int argc,char** argv) { return fxaccess::Run<fxaccess::Native>(argc,argv); }
