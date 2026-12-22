#include "usermesh_levels.h"
#include "../src/moho/UserMesh.h"
#include "../src/moho/ScmFactory.h"
#include "../src/moho/ScaResource.h"
#include "../src/moho/AnimControl.h"
#include <cstring>

namespace usermesh {
using namespace Moho;
struct Spec final : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Host final : ResourceFactoryHost {
    std::shared_ptr<RScmResource> files[3];
    std::string name;
    void Register(ResourceFactoryBase&) override { std::abort(); }
    void Unregister(ResourceFactoryBase&) override { std::abort(); }
    std::shared_ptr<void> Get(const char* path,ResourceWatcher* watcher,gpg::RType* type) override {
        Check(!watcher && type==gpg::RTYPE_Of<RScmResource>());
        name=path;
        for (U i=1;i<3;++i) if (name==Sample::paths[i]) return files[i];
        std::abort();
    }
};
struct Native {
    static void Setup() { SCM_RegisterReflection(); }
    static void Finish() { AnimControl::ClearBoneCache(); }
    static void Test(const Sample& s) {
        Spec spec;
        RMeshBlueprint model("unit",&spec);
        model.mLODReduceImmune=s.immune;
        Host host;
        for (U i=0;i<3;++i) {
            auto& level=model.mLODs.emplace_back();
            level.mMeshName=s.paths[i];
            level.mLODCutoff=s.cutoff[i];
            U sets=display.sets ? display.sets : 2;
            for (U set=0;set<sets;++set)
                level.mMaterialSets.emplace_back().mMaterials.resize(display.materials ? display.materials : set+1);
            LoadLevel(s,i);
            host.files[i]=RScmResource::Create(s.paths[i],gpg::CopyMemBuffer(file.data(),unsigned(file.size())));
            Check(bool(host.files[i]));
        }

        UserFrameReceiver::Record record;
        auto& data=record.data;
        data.mMesh=&model;
        data.mScmResource=host.files[0];
        data.mUnknown119=!s.hidden;
        data.mUnknown110=s.set;
        data.mUnknown0C={s.scale,s.scale,s.scale};
        record.pose.SetScale(data,nullptr);
        std::memcpy(&data.mTransform44,s.start,28);
        std::memcpy(&data.mTransform28,s.end,28);
        if (auto* bytes=ActiveClip()) {
            auto clip=std::make_shared<RScaResource>();
            Check(clip->Load(ClipPath().c_str(),gpg::CopyMemBuffer(bytes->data(),U(bytes->size()))));
            data.mUserAnimations.push_back({clip,7,1,1.f,false});
        }
        auto unit=std::make_unique<UserUnit>();
        for (U side=0;side<2;++side) {
            auto& p=unit->mPoses[side];
            p=std::make_shared<CAniPose>(s.scale,data.mScmResource);
            if (ActiveClip()) continue;
            for (U i=0;i<p->mBones.size();++i) {
                auto& bone=p->mBones[i];
                float b[7];
                bone.mFlags=std::uint8_t(s.Offset(i,side,b));
                std::memcpy(&bone.mOffset,b,28);
            }
        }
        record.object=std::move(unit);
        draw::Camera camera;
        std::memcpy(&camera.scaled,s.plane,sizeof s.plane);
        UserMeshOptions options;
        options.forceLOD=s.force;
        options.reduceLOD=s.reduce;
        UserMesh out;
        if (!trial) {
            RMeshBlueprint empty("empty",&spec);
            data.mMesh=&empty;
            Check(!out.Update(record,host,camera,s.tick,s.fraction,options));
            data.mMesh=&model;
        }
        if (!out.Update(record,host,camera,s.tick,s.fraction,options)) {
            Check(!out.resource && out.palette.empty() && out.sections.empty() && host.name.empty());
            std::printf("reject");
            return;
        }
        int index=out.lodIndex;
        Check(index>=0 && index<3 && out.resource==host.files[index]);
        Check(index ? host.name==s.paths[index] : host.name.empty());
        Check(out.lod==&model.mLODs[index] && out.pose.mMesh==data.mScmResource);
        std::printf("%d ",index);
        Words(&out.transform,28);
        auto& materials=out.lod->mMaterialSets[s.set].mMaterials;
        for (std::size_t i=0;i<out.sections.size();++i) {
            auto& part=out.sections[i];
            Check(part.material==&materials[std::min(i,materials.size()-1)]);
            Words(&part.geometry,20);
        }
        Words(out.palette.data(),48*out.palette.size());
        Check(!out.PaletteDirty() && out.PaletteSource()==out.resource && !out.palette.empty());
        auto before=out.resource.use_count();
        auto retained=out.PaletteSource();
        Check(retained.use_count()==before+1);
        out.SetPaletteSource(std::move(retained));
        Check(out.resource.use_count()==before);
        U first=0,changed=0;
        std::memcpy(&first,out.palette.data(),sizeof first);
        changed=first^0x12345;
        std::memcpy(out.palette.data(),&changed,sizeof changed);
        out.UpdatePalette(out.pose);
        Check(!std::memcmp(&changed,out.palette.data(),sizeof changed));
        out.SetPaletteSource({});
        Check(out.resource.use_count()==before-1);
        out.UpdatePalette(out.pose);
        Check(!std::memcmp(&first,out.palette.data(),sizeof first));
        Check(out.resource.use_count()==before);
        out.SetPaletteSource({});
        data.mUnknown119=false;
        Check(!out.Update(record,host,camera,s.tick,s.fraction,options));
        Check(!out.resource && out.sections.empty() && out.palette.empty());
    }
};
} // namespace usermesh

int main(int argc,char** argv) {
    return usermesh::RunLevels<usermesh::Native>(argc,argv);
}
