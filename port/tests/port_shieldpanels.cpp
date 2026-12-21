#include "shieldpanels_fixture.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/MeshBlueprint.h"
#include "../src/moho/RandomStream.h"
#include "../src/moho/Shield.h"

namespace shieldpanels {
using namespace Moho;
struct Native final : RRuleGameRules {
    RMeshBlueprint first{"first",this},second{"second",this};
    Sim sim;
    Shield s{sim};
    CRandomStream random;
    U missing;
    explicit Native(const Sample& q) : random(q.seed),missing((q.seed>>6)&6) {
        sim.mRules=this;sim.mRandom=&random;sim.mTick=int(q.tick);
        random.mTwister.mIndex=int(q.start);
        s.mVariable.mUnknown0C.z=q.scale;s.mActive=true;
    }
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    RMeshBlueprint* FindMesh(const RResId& id) override {
        auto k=id.mName=="first"?1u:2u;
        Show(k);
        return missing&(1u<<k) ? nullptr:k==1?&first:&second;
    }
    U Mesh(RMeshBlueprint* p) { return p==&first?1:p==&second?2:p?3:0; }
    void Vector() {
        auto& v=s.mPanels;
        PanelDef a[3]{};
        for (U i=0;i<3;++i) { a[i].mOrnament=7+i;a[i].mActive=true; }
        v.InsertRange(v.end(),a,a+1);v.InsertRange(v.end(),a+1,a+2);
        v.resize(16,a[2]);v.resize(5,a[1]);
        v.InsertRange(v.begin()+1,a,a+2);v.InsertRange(v.end()-1,a,a+3);
        Show(U(v.size()));
        for (auto& p:v) Show(p.mOrnament);
        v.reserve(32);Show(U(v.capacity()));
        v.EraseRange(v.begin()+1,v.begin()+4);
        Show(U(v.size()));
        for (auto& p:v) Show(p.mOrnament);
        v.ResetStorage();v.reserve(5);v.ResetStorage();
        Check(v.empty() && v.capacity()==1);
    }
    void Create() { s.CreatePanels(RResId("first"),RResId("second")); }
    void Impact(const float* p,U tick) {
        sim.mTick=int(tick);
        s.OnPanelImpact({p[0],p[1],p[2]});
    }
    void Tick(U tick) { sim.mTick=int(tick);Check(s.Update()==1); }
    void Clear() { s.DeactivatePanels(); }
    void Trace(bool all) {
        Show(U(s.mPanels.capacity()));Show(U(random.mTwister.mIndex));Show(s.mHasPanels);
        Show(!sim.mDirty.Empty());s.mDirty.Unlink();
        auto rotation=[](const Quaternionf& q) {
            Show(Bits(q.w));Show(Bits(q.x));Show(Bits(q.y));Show(Bits(q.z));
        };
        for (auto& p:s.mPanels) {
            if (all) { rotation(p.mRotation);Show(Mesh(p.mMesh)); }
            Show(p.mOrnament);Show(p.mTick);Show(p.mActive);
        }
        auto& ornaments=s.mVariable.mOrnaments;
        Show(U(ornaments.size()));
        if (all) for (auto& o:ornaments) {
            Show(Mesh(o.mMesh));rotation(o.mTransform.rotation);
            auto pos=o.mTransform.position;Show(Bits(pos.x));Show(Bits(pos.y));Show(Bits(pos.z));
            Show(o.mId);Show(o.mBone);Show(Bits(o.mScale));Show(Bits(o.mUnknown2C));
            Show(U(o.mUnknown30)|(U(o.mUnknown31)<<8));
        }
    }
};
} // namespace shieldpanels
int main(int argc,char** argv) { return shieldpanels::Cases<shieldpanels::Native>(argc,argv); }
