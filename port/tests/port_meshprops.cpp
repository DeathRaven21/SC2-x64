#include "meshprops_fixture.h"
#include "../src/moho/UnitVisibility.h"
#include "../src/moho/ScmFactory.h"
#include "../src/moho/UnitBlueprint.h"

namespace meshprops {
using namespace Moho;
struct Spec final : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Host final : ResourceFactoryHost {
    void Register(ResourceFactoryBase&) override { std::abort(); }
    void Unregister(ResourceFactoryBase&) override { std::abort(); }
    std::shared_ptr<void> Get(const char*,ResourceWatcher*,gpg::RType*) override { std::abort(); }
};
struct Native {
    static void Setup() {}
    static void Finish() {}
    static void Test(const Sample& s) {
        Spec spec;
        Host host;
        RMeshBlueprint bp("prop",&spec);
        bp.mLODs.emplace_back().mMaterialSets.emplace_back().mMaterials.resize(1);
        bp.mCastShadow=(trial&2)!=0;
        s.GenerateLevel(0);
        auto scm=RScmResource::Create("prop.scm",gpg::CopyMemBuffer(file.data(),unsigned(file.size())));
        Check(bool(scm));
        Props p(s);
        UserFrameReceiver::Record record;
        record.object=std::make_unique<UserEntity>();
        record.constant.mUnknown0C=(trial&1)!=0;
        auto& d=record.data;
        d.mMesh=&bp;
        d.mScmResource=scm;
        std::memcpy(&d.mTransform44,p.start,28);
        std::memcpy(&d.mTransform28,p.end,28);
        std::memcpy(&d.mUnknown0C,p.axes,12);
        record.pose.SetScale(d,nullptr);
        d.mUVManipulators.resize(unsigned(p.uv.size()),{});
        if (!p.uv.empty()) std::memcpy(d.mUVManipulators.mStart,p.uv.data(),p.uv.size()*sizeof(Props::UV));
        auto model=std::make_unique<UserMesh>();
        draw::UnitVisibility view(128,128);
        draw::Camera camera;
        camera.scaled={};
        camera.world.Reset();
        d.mUnknown119=false;
        Check(!model->Update(record,host,camera,s.tick,s.fraction));
        d.mUnknown119=true;
        Check(model->Update(record,host,camera,s.tick,s.fraction));
        Check(!model->Animated() && model->PrimaryModel()==scm && model->palette.empty());
        Check(!model->pose.mMesh && !model->pose.mBoneCount);
        auto axes=model->Scale();
        Words(&axes,12);
        Words(&model->transform,28);
        std::printf("%u ",unsigned(model->castShadow));
        std::printf("%u ",unsigned(model->manipulators.size()));
        for (auto& u:model->manipulators) Words(&u,28);
        view.Set({model.get(),&bp,false},d.mTransform44,d.mTransform28);
        auto result=view.Query(camera);
        Check(result.size()==1 && result[0].mesh==model.get() && !result[0].animated);
        draw::UnitQueue queue;
        view.Build(queue,camera,s.tick,s.fraction,1,0);
        Check(queue.groups.size()==1);
        std::printf("%d",queue.groups.front().key.water);
        RUnitBlueprint entity("refit",&spec);
        SpatialTree spatial;
        spatial.Resize(128,128);
        if (Selection(s,0).active) record.entry.Attach(spatial,record.object.get(),0x100,record.bounds);
        for (U phase=0;phase<8;++phase) {
            Selection t(s,phase);
            record.object->mBlueprint=t.present ? &entity : nullptr;
            entity.mSelectionMeshScaleX=t.values[0];
            entity.mSelectionMeshScaleY=t.values[1];
            entity.mSelectionMeshScaleZ=t.values[2];
            entity.mSelectionMeshOffsetX=t.values[3];
            entity.mSelectionMeshOffsetY=t.values[4];
            entity.mSelectionMeshOffsetZ=t.values[5];
            record.RefreshSelection(t.fraction);
            Words(&record.selectionScale,12);
            Words(&record.selectionOffset,12);
            if (t.active) Words(&record.bounds,24);
            std::printf(" %08x",Bits(record.pose.Fraction()));
        }
        record.entry.Detach();
        view.Remove(*model);
        model.reset();
        Check(view.Query(camera).empty() && scm.use_count()==2);
    }
};
} // namespace meshprops

int main(int argc,char** argv) {
    return usermesh::Run<meshprops::Native>(argc,argv);
}
