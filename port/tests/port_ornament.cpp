#include "../src/moho/EntityOrnament.h"
#include "../src/moho/Entity.h"
#include "../src/moho/MeshBlueprint.h"
#include "ornament_fixture.h"

namespace ornament {
using namespace Moho;
struct Native {
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    } spec;
    Sim sim;
    Entity e{&sim};
    RMeshBlueprint mesh{"mesh",&spec};
    void Axes(float y,float p,float r) { floats::Print(OrnamentAxes(y,p,r)); }
    U Add(int bone,float scale,float extra,bool flag,bool valid) {
        return AddOrnament(e,valid?&mesh:nullptr,bone,scale,extra,flag);
    }
    bool Remove(U id) { return RemoveOrnament(e,id); }
    bool Offset(U id,float* p) { return OffsetOrnament(e,id,{p[0],p[1],p[2]}); }
    bool Rotate(U id,float* q) { return RotateOrnament(e,id,{q[0],q[1],q[2],q[3]}); }
    bool Transform(U id,float* t) {
        return TransformOrnament(e,id,{{t[0],t[1],t[2],t[3]},{t[4],t[5],t[6]}});
    }
    bool ShowOne(U id) { return ShowOrnament(e,id,true); }
    bool Hide(U id) { return ShowOrnament(e,id,false); }
    void Set(U id,float value) { SetOrnamentValue(e,id,value); }
    void Show() {
        Emit(!e.mDirty.Empty());
        e.mDirty.Unlink();
        Verify(sim.mDirty.Empty());
        auto& v=e.mVariable.mOrnaments;
        Emit(v.size());
        for (auto& o:v) {
            Verify(o.mMesh==&mesh);
            floats::Print(o.mTransform);
            Emit(o.mId);Emit(o.mBone);Emit(Bits(o.mScale));Emit(Bits(o.mUnknown2C));
            Emit(o.mUnknown30);Emit(o.mUnknown31);
        }
    }
};
} // namespace ornament
int main(int argc,char** argv) { return ornament::Cases<ornament::Native>(argc,argv); }
