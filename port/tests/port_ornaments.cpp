#include "ornaments_fixture.h"
#include "../src/moho/UserOrnaments.h"
#include "../src/moho/ScmFactory.h"

namespace ornaments {
using namespace Moho;
struct Spec final : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Host final : ResourceFactoryHost {
    std::shared_ptr<RScmResource> file;
    void Register(ResourceFactoryBase&) override { std::abort(); }
    void Unregister(ResourceFactoryBase&) override { std::abort(); }
    std::shared_ptr<void> Get(const char* path,ResourceWatcher* watcher,gpg::RType* type) override {
        Check(!watcher && type==gpg::RTYPE_Of<RScmResource>() && !std::strcmp(path,"model.scm"));
        return file;
    }
};
struct Native {
    static void Setup() {}
    static void Test(const Sample& s) {
        Host host;
        host.file=RScmResource::Create("model.scm",gpg::CopyMemBuffer(file.data(),unsigned(file.size())));
        Check(bool(host.file));
        Spec spec;
        RMeshBlueprint bp("ornament",&spec);
        auto& level=bp.mLODs.emplace_back();
        level.mMeshName="model.scm";
        level.mMaterialSets.emplace_back().mMaterials.resize(1);
        SSTIEntityVariableData data;
        if (s.HasMesh()) data.mScmResource=host.file;
        std::memcpy(&data.mTransform28,s.end,28);
        UserMesh parent;
        parent.pose=CAniPose(s.scale,host.file);
        UserOrnaments objects;
        draw::Camera camera;
        camera.scaled={};
        for (unsigned phase=0;phase<3;++phase) {
            unsigned tick=s.tick+2*phase;
            std::memcpy(&parent.transform,s.root,28);
            if (phase) parent.transform.position.x+=3;
            parent.pose.SetTransform(parent.transform);
            data.mUnknown119=!s.Hidden(phase);
            data.mOrnaments.resize(s.Count(phase));
            for (unsigned i=0;i<data.mOrnaments.size();++i) {
                auto& d=data.mOrnaments[i];
                d.mId=s.Id(phase,i);
                d.mMesh=s.Missing(i) ? nullptr : &bp;
                d.mBone=unsigned(s.Bone(int(parent.pose.mBones.size()),phase,i));
                d.mScale=s.Scale(phase,i);
                d.mUnknown2C=s.Effect(phase,i);
                d.mUnknown30=s.Shown(phase,i);
                d.mUnknown31=s.Lock(phase,i);
                float a[7];
                s.Offset(phase,i,a);
                std::memcpy(&d.mTransform,a,28);
            }
            objects.Sync(data,&parent,host,tick);
            std::vector<draw::UnitQueue::Object> queue;
            objects.Collect(parent,host,camera,tick+1,s.fraction,queue);
            Check(objects.Size()==data.mOrnaments.size());
            unsigned count=0;
            for (unsigned i=0;i<objects.Size();++i) {
                const auto& o=objects[i];
                std::printf("%u %d %d ",o.id,o.bone,int(o.keepOrientation));
                Words(&o.offset,28);
                floats::Print(Bits(o.model.scale));
                if (!o.blueprint) {
                    Check(!o.visible && !o.model.resource);
                    continue;
                }
                std::printf("%d ",int(o.visible));
                floats::Print(Bits(o.model.effect));
                Words(&o.motion.Bounds(),24);
                if (!o.visible) continue;
                Check(count<queue.size());
                auto& q=queue[count++];
                Check(q.mesh==&o.model && !q.animated && q.blueprint==&bp && q.textureSet==0);
                Check(o.model.resource==host.file && !o.model.sections.empty());
                Check(q.primaryColor==~0u && q.secondaryColor==~0u);
                Words(&o.model.transform,28);
            }
            Check(count==queue.size());
            draw::UnitQueue batches;
            batches.Build(queue,0,0);
            for (auto& g:batches.groups) Check(!g.key.animated);
        }
        if (trial&1) data.mOrnaments.clear();
        objects.Sync(data,trial&1?&parent:nullptr,host,s.tick+6);
        Check(!objects.Size());
    }
};
} // namespace ornaments

int main(int argc,char** argv) {
    return ornaments::Run<ornaments::Native>(argc,argv);
}
