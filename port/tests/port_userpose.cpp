#include "usermesh_fixture.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScmFactory.h"
#include "../src/moho/UnitModelSet.h"
#include "../src/moho/UserEntityPose.h"

namespace userpose {
using namespace usermesh;
using namespace Moho;
struct Manager final : CClientManagerImpl {
    Manager() : CClientManagerImpl(0,0,false) {}
    void Broadcast(const CMessage&) override { std::abort(); }
};
struct Rules final : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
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
        Manager manager;
        CMarshaller send(manager);
        CSimDriver driver(send);
        UserCommandDB commands(0);
        SimConsoleContext view;
        UserOrderContext orders(driver,commands,view);
        Rules rules;
        orders.rules=&rules;
        RMeshBlueprint bp("pose",&rules);
        bp.mLODs.emplace_back().mMaterialSets.emplace_back().mMaterials.resize(1);
        Host host;
        UserFrameReceiver receiver(orders,128,128);
        s.GenerateLevel(0);
        auto model=RScmResource::Create("pose.scm",gpg::CopyMemBuffer(file.data(),unsigned(file.size())));
        Check(bool(model));
        SimFrame frame;
        EntId id{0x2ff00010};
        frame.mTick=s.tick;
        frame.mNewEntities.emplace_back().mEntity=id;
        auto& e=frame.mUpdates.mEntities.emplace_back();
        e.mId=id;
        auto& d=e.mData;
        d.mMesh=&bp;
        d.mScmResource=model;
        d.mUnknown0C={s.scale,s.scale,s.scale};
        d.mUnknown11A=(trial&1)!=0;
        d.mUnknown60=(int(trial%8)-2)*.5f;
        std::memcpy(&d.mTransform44,s.start,28);
        std::memcpy(&d.mTransform28,s.end,28);
        auto pose=std::make_shared<CAniPose>(s.scale,model);
        pose->SetTransform(d.mTransform28);
        for (unsigned i=0;i<pose->mBones.size();++i) {
            auto& b=pose->mBones[i];
            float raw[7];
            b.mFlags=std::uint8_t(s.Offset(i,trial%2,raw));
            std::memcpy(&b.mOffset,raw,28);
        }
        frame.mEntityPoses.emplace_back(EntId{0x2ff00100},pose);
        frame.mEntityPoses.emplace_back(id,pose);
        receiver.Apply(frame);
        frame.mEntityPoses.clear();
        Check(pose.use_count()==3);
        const auto& record=receiver.Entries().at(id.value);
        draw::UnitModelSet models(128,128);
        draw::Camera camera;
        camera.scaled={};
        camera.world.Reset();
        camera.world.Rebuild();
        models.Prepare(receiver,host,camera,s.fraction);
        auto viewModel=models.Inspect(record);
        auto* mesh=viewModel.model;
        Check(mesh && mesh->Animated() && mesh->resource);
        Check(pose.use_count()==5 && mesh->body->endpoints[0]==pose && mesh->body->endpoints[1]==pose);
        Words(&mesh->transform,28);
        auto& current=(*UserEntityPoses(record.object.get()))[1];
        for (unsigned mode=0;mode<4;++mode) {
            current=mode&1 ? pose : nullptr;
            viewModel.model=mode&2 ? mesh : nullptr;
            for (auto name:{"joint_0","joint_1","joint_4","JOINT_2","absent"})
                std::printf("%d ",viewModel.FindBone(name));
            for (int i=-2;i<=int(mesh->pose.mBones.size());++i) {
                auto world=viewModel.World(i);
                Words(&world,28);
            }
            auto sphere=viewModel.Sphere();
            Words(&sphere,16);
            record.pose.Invalidate();
            for (float f:{s.fraction,.5f,1.f}) {
                auto box=viewModel.Bounds(f);
                Words(&box,60);
            }
        }
        auto other=std::make_shared<CAniPose>(*pose);
        frame.mUpdates.mEntities.clear();
        frame.mNewEntities.clear();
        frame.mEntityPoses.emplace_back(id,other);
        receiver.Apply(frame);
        frame.mEntityPoses.clear();
        // Delivery replaces the actor pair. Preparing the render set
        // releases the preceding model pair and retains the new one.
        Check(pose.use_count()==3 && other.use_count()==3);
        models.Prepare(receiver,host,camera,s.fraction);
        Check(pose.use_count()==1 && other.use_count()==5);
        frame.mHiddenEntities.push_back(id);
        frame.mEntityPoses.emplace_back(id,pose);
        receiver.Apply(frame);
        frame.mEntityPoses.clear();
        models.Prepare(receiver,host,camera,s.fraction);
        Check(pose.use_count()==1 && other.use_count()==1 && receiver.Entries().empty());
    }
};
} // namespace userpose

int main(int argc,char** argv) {
    return usermesh::Run<userpose::Native>(argc,argv);
}
