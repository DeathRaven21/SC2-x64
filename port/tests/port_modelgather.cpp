#include "../src/moho/UserEntityPose.h"
#include "../src/moho/UserMeshSight.h"
#include "modelgather_fixture.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScmFactory.h"
#include "../src/moho/UserMesh.h"
#include "../src/moho/UnitModelSet.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/ResearchDB.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/SimEconomy.h"

namespace modelgather {
using namespace usermesh;
using namespace Moho;
struct Manager final : CClientManagerImpl {
    Manager() : CClientManagerImpl(0,0,false) {}
    void Broadcast(const CMessage&) override { std::abort(); }
};
struct Rules final : RRuleGameRules {
    EntityCategory selectable;
    const EntityCategory& LookupCategory(const char* name) const override {
        if (!std::strcmp(name,"SELECTABLE")) return selectable;
        return RRuleGameRules::LookupCategory(name);
    }
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Host final : ResourceFactoryHost {
    void Register(ResourceFactoryBase&) override { std::abort(); }
    void Unregister(ResourceFactoryBase&) override { std::abort(); }
    std::shared_ptr<void> Get(const char*,ResourceWatcher*,gpg::RType*) override { std::abort(); }
};
struct Side final : SimArmy {
    CEconomy economy;
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CEconomy* GetEconomy() override { return &economy; }
    CArmyStats* GetStats() override { return nullptr; }
};

// Verify the delivery path as well as the independently compared Intel-grid
// queries. The actors receive no new variable data while the grids change.
void VisibilityFrames(UserFrameReceiver& receiver,draw::UnitModelSet& scene,Host& host,
                      const draw::Camera& camera,RMeshBlueprint& mesh,
                      const std::shared_ptr<RScmResource>& resource) {
    STIMap terrain(32,32);
    Sim sim;
    EntityDB entities;
    CCommandDB commands{&sim};
    CResearchCmdDB research{&sim};
    CAiReconDBImpl recon;
    Side local,ally;
    SimFramePublisher frames{sim};
    sim.mCommandManager=&commands;
    sim.mResearchCommands=&research;
    sim.mEntities=&entities;
    sim.mArmies={&local,&ally};
    sim.mFocusArmy=0;
    local.mConstant.mIndex=0;
    local.mRecon=&recon;
    ally.mConstant.mIndex=1;
    ally.mVariable.mSets[ALLIANCE_Ally].Add(0);
    ally.mVariable.mPersonality="Human";
    for (auto* side:{&local,&ally})
        for (unsigned i=0;i<2;++i)
            side->mConstant.mGrids[i]=std::make_shared<CIntelGrid>(terrain,2);
    recon.mGrids[0]=local.mConstant.mGrids[0];
    recon.SetFogOfWar(true);
    EntId mobile{0x0ff00026},persistent{0x2ff00027};
    auto spawn=[&](SimFrame& f,EntId id) {
        f.mNewEntities.emplace_back().mEntity=id;
        auto& e=f.mUpdates.mEntities.emplace_back();
        e.mId=id;
        e.mData.mMesh=&mesh;
        e.mData.mScmResource=resource;
        e.mData.mVisibility=VIZMODE_Intel;
        e.mData.mTransform28.position=e.mData.mTransform44.position={2,0,2};
    };
    auto check=[&](bool a,bool b,unsigned keep,bool create=false) {
        ++sim.mTick;
        auto f=frames.Publish();
        if (create) {
            spawn(f,mobile);
            spawn(f,persistent);
        }
        Check(f.mFogOfWar==recon.FogOfWar());
        receiver.Apply(f);
        Check(receiver.localArmy==keep && receiver.FocusArmy()==sim.mFocusArmy);
        scene.Prepare(receiver,host,camera,1);
        Check((scene.Find(mobile.value)!=nullptr)==a);
        Check((scene.Find(persistent.value)!=nullptr)==b);
        Check(scene.Count()==unsigned(a)+unsigned(b));
    };
    // Establish the new army list and fog mode before the first sighting.
    receiver.Apply(frames.Publish());
    check(false,false,0,true);
    ally.mConstant.mGrids[0]->Cell(1,1)=1;
    check(true,true,0);
    ally.mConstant.mGrids[0]->Cell(1,1)=0;
    check(false,true,0);
    sim.mFocusArmy=~0u;
    check(false,true,0);
    ally.mVariable.mUnknown160=true;
    check(true,true,0);
    check(true,true,~0u);
    sim.mFocusArmy=0;
    check(false,true,0);
    recon.SetFogOfWar(false);
    check(true,true,0);
    recon.SetFogOfWar(true);
    check(false,true,0);
    auto hide=[&]() {
        auto f=frames.Publish();
        f.mHiddenEntities={mobile,persistent};
        receiver.Apply(f);
    };
    hide();
    check(false,false,0,true); // Reused IDs do not inherit a persistent sighting.
    local.mConstant.mGrids[1]->Cell(1,1)=1;
    check(false,true,0);
    hide();
    local.mConstant.mGrids[1]->Cell(1,1)=0;
    // Variable data arrives before the beat's new fog flag. Remembered
    // objects first seen with fog disabled survive its reactivation.
    recon.SetFogOfWar(false);
    receiver.Apply(frames.Publish());
    recon.SetFogOfWar(true);
    check(false,true,0,true);
    hide();
    scene.Prepare(receiver,host,camera,1);
    Check(!scene.Count());
}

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
        {
            UserEntity sample;
            RUnitBlueprint def("selectable",&rules);
            sample.mBlueprint=&def;
            Check(!sample.IsResurrectable() && sample.DisplayScale()==1.f);
            Check(!sample.IsSelectable(nullptr) && !sample.IsSelectable(&rules));
            rules.selectable.Add(def);
            Check(sample.IsSelectable(&rules));
            def.mBlueprintOrdinal=64;
            Check(!sample.IsSelectable(&rules));
        }
        RMeshBlueprint bp("pose",&rules);
        bp.mLODs.emplace_back().mMaterialSets.emplace_back().mMaterials.resize(1);

        UserFrameReceiver receiver(orders,128,128);
        State::GenerateCurrent();
        auto resource=RScmResource::Create("/shape.scm",gpg::CopyMemBuffer(file.data(),unsigned(file.size())));
        Check(bool(resource));
        bp.mCastShadow=(trial&4)!=0;
        EntId id{0x2ff00010};
        SimFrame frame;
        frame.mTick=s.tick;
        auto& constant=frame.mNewEntities.emplace_back();
        constant.mEntity=id;
        constant.mUnknown0C=(trial&2)!=0;
        auto& e=frame.mUpdates.mEntities.emplace_back();
        e.mId=id;
        auto& d=e.mData;
        UserMesh model;
        draw::UnitModelSet scene(128,128);
        draw::Camera camera;
        camera.scaled={};
        camera.world.Reset();
        Rebuild(camera.world);
        camera.inverseView.row[2][2]=-1;
        Host host;
        UserMeshSight sight{receiver.Player(),~0u,~0u,false};
        bool shown=false;
        for (U phase=0;phase<8;++phase) {
            State v(s,phase);
            d.mMesh=v.present ? &bp : nullptr;
            d.mScmResource=v.present ? resource : nullptr;
            d.mUnknown110=v.material;
            d.mUnknown119=v.drawable;
            d.mUnknown11A=v.animated;
            d.mVisibility=v.visible?VIZMODE_Always:VIZMODE_Never;
            std::memcpy(&d.mUnknown0C,v.axes,12);
            std::memcpy(&d.mTransform44,s.start,28);
            std::memcpy(&d.mTransform28,s.end,28);
            d.mUnknown1C[0]=v.hp;
            d.mUnknown1C[1]=v.maximum;
            d.mUnknown116=(trial+phase)&1u;
            receiver.ApplyAt(frame,s.fraction);
            Check(receiver.Entries().at(id.value).object->Flag15E()==d.mUnknown116);
            Words(&receiver.Entries().at(id.value).bounds,24);
            frame.mNewEntities.clear();
            scene.Prepare(receiver,host,camera,s.fraction);
            draw::UnitQueue queue;
            scene.Build(queue,1,0);
            std::printf(" g%u ",U(scene.Count()));
            Check(scene.Count()==queue.groups.size());
            if (scene.Count()) {
                auto& key=queue.groups[0].key;
                Check(scene.Find(id.value)==queue.groups[0].models[0]);
                std::printf("%u/%d/%d ",unsigned(key.animated),key.textureSet,key.water);
            } else Check(!scene.Find(id.value));
            const auto& record=receiver.Entries().at(id.value);
            auto* current=scene.LookupMesh(*record.object);
            Check(bool(current)==v.present);
            if (scene.Count()) Check(current==scene.Find(id.value));
            UserEntity replacement;
            replacement.mId=id;
            Check(!scene.LookupMesh(replacement));
            const auto* poses=UserEntityPoses(record.object.get());
            Check(poses && model.Bind(record)==v.present);
            sight.Update(shown,*record.object,record.data,v.present);
            if (v.present) Check(model.body->shown==shown);
            if (!v.present) {
                Check(!model.PrimaryModel() && !(*poses)[0] && !(*poses)[1]);
                std::putchar('-');
                continue;
            }
            float ends[2]{};
            for (unsigned i=0;i<2;++i) {
                Check(bool((*poses)[i])==model.Animated());
                if ((*poses)[i]) ends[i]=(*poses)[i]->mScale;
            }
            auto axes=model.Scale();
            Summary(model.Animated(),!shown,model.castShadow,model.materialSet,&axes.x,
                    model.health,U(model.pose.mBoneCount),ends);
        }
        model.Release();
        frame.mUpdates.mEntities.clear();
        frame.mHiddenEntities.push_back(id);
        receiver.Apply(frame);
        scene.Prepare(receiver,host,camera,s.fraction);
        Check(!scene.Count() && !scene.Find(id.value));
        Check(receiver.Entries().empty() && resource.use_count()==1);

        if (!trial) VisibilityFrames(receiver,scene,host,camera,bp,resource);
        UserArmy team;
        team.mVariable.mPlayerColor=0x87394521+trial;
        team.mVariable.mPlayerColor2=0xfe669977-trial;
        RUnitBlueprint unit("test",&rules);
        unit.mDisplay.mUniformScale=s.scale;
        UserFrameReceiver::Record record;
        record.constant.mUnknown0C=(trial&1)!=0;
        record.object=std::make_unique<UserUnit>();
        record.object->mBlueprint=&unit;
        auto& data=record.data;
        data.mMesh=&bp;
        data.mScmResource=resource;
        std::memcpy(&data.mTransform44,s.start,28);
        std::memcpy(&data.mTransform28,s.end,28);
        record.pose.SetScale(data,&unit);
        Check(Bits(record.object->DisplayScale())==Bits(record.pose.Scale().x));
        RefreshUserPoses(*record.object,{},data,record.pose.Scale().x);
        Check(model.Bind(record,(trial&8)?&team:nullptr) && model.Animated());
        auto scale=model.Scale();
        UnitSummary(model.body->primaryColor,model.body->secondaryColor,model.castShadow,&scale.x);
        for (const auto& pose:*UserEntityPoses(record.object.get())) {
            Check(bool(pose));
            End(&pose->mTransform,pose->mScale);
        }
        auto& subject=static_cast<UserUnit&>(*record.object);
        auto& current=*subject.mPoses[1];
        VTransform root{};
        Check(model.SampleAttachment(record,s.tick,s.fraction,-1,root));
        Check(model.body->endpoints==subject.mPoses && model.body->poseDirty);
        auto& sampled=model.ResolvePose(s.tick);
        Check(!model.body->poseDirty);
        Words(&sampled.mTransform,28);
        Words(&sampled.mBones[0].mOffset,28);
        sampled.mTransform.position.x=31.25f;
        floats::Print(Bits(model.ResolvePose(s.tick).mTransform.position.x));
        for (U phase=0;phase<12;++phase) {
            Contact f(phase);
            subject.mUnitVariable.mMovement=ERuleBPUnitMovementType(f.movement);
            subject.mFlags698=f.flags;
            data.mVisibility=EVisibilityMode(f.mode);
            data.mUnknown119=f.enable;
            current.mTransform.position.x=f.x;
            current.mBones[0].mOffset.position.x=-f.x;
            model.ApplyUnitVisibility(subject,data);
            Check(model.RefreshPose(s.tick)==(model.body->frozen?nullptr:&model.pose));
            ShowFrame(model.body->shown,model.body->frozen,&model.pose.mTransform,
                      &model.pose.mBones[0].mOffset);
        }
        model.Release();
        record.object.reset();
        Check(resource.use_count()==2);
    }
};
} // namespace modelgather

int main(int argc,char** argv) {
    return usermesh::Run<modelgather::Native>(argc,argv);
}
