#include "../src/moho/GameRules.h"
#include "../src/moho/ScmResource.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMesh.h"
#include "unitmesh_fixture.h"
namespace unitmesh {
using namespace Moho;
struct Native : RRuleGameRules {
    static void Setup() { ANIPOSE_RegisterTypes(); }
    static void Finish() {}
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    Sim sim;
    RUnitBlueprint bp{"AA",this};
    std::shared_ptr<RScmResource> mesh;
    Unit unit{&sim};
    explicit Native(const std::string& path)
        :mesh(RScmResource::Create(path.c_str(),gpg::CopyMemBuffer(file.data(),U(file.size())))) {
        Check(bool(mesh));
        sim.mRules=this;
        unit.mConstant.mBlueprint=&bp;
    }
    void Mesh(float scale,const Transform& value,bool clear,bool reset) {
        std::memcpy(&unit.mVariable.mTransform28,value.data,28);
        bp.mDisplay.mUniformScale=scale;
        unit.mVariable.mScmResource=mesh;
        SetUnitMesh(unit,RResId(clear?"":"missing"),nullptr,reset,1);
    }
    void Pose(const Transform& value,U count) {
        std::memcpy(&unit.mVariable.mTransform28,value.data,28);
        bp.mDisplay.mSimulationBones.assign(names,names+count);
        InitializeUnitPoses(unit);
    }
    void Record() {
        auto& p=unit.mActor->mPose;
        Check(p && unit.mActor->mPrevious==p && unit.mUnitVariable.mPoses[0]==p &&
              unit.mUnitVariable.mPoses[1]==p && p.use_count()==4);
        Emit(U(bool(unit.mVariable.mScmResource)));Emit(U(bool(p->mMesh)));
        Emit(&p->mTransform,7);Emit(floats::Bits(p->mScale));
        Emit(U(p->mBones.size()));
        for (auto& b:p->mBones) Emit(b.mFlags);
    }
};
} // namespace unitmesh
int main(int argc,char** argv) {
    return posetest::RunMeshes<unitmesh::Native>(argc,argv,unitmesh::Trace<unitmesh::Native>);
}
