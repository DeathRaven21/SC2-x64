#include "../src/moho/DecalBuffer.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/SimBeat.h"
#include "../src/moho/SimulationControl.h"
#include "decal_fixture.h"

namespace decal {
using namespace Moho;

struct Recon : CAiReconDBImpl {
    U index=0;
    bool FogOfWar() const override { return Fog(index); }
    unsigned Visibility(gpg::Rect2i a,float level,unsigned request) const override {
        return decal::Visibility(index,a.x0,a.y0,a.x1,a.y1,level,request);
    }
    using CAiReconDBImpl::Visibility;
};
struct Army : SimArmy {
    Recon recon;
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};

gpg::Vector3 V(F v) { return {v[0],v[1],v[2]}; }
void Print(const SDecalInfo& info) {
    for (auto v:{info.mPosition,info.mSize,info.mRotation}) {
        Add(Bits(v.x));Add(Bits(v.y));Add(Bits(v.z));
    }
    for (auto& text:info.mTextures) Name(text);
    Add(info.mLimitedVisibility);Add(Bits(info.mLodParam));Add(info.mExpires);
    Name(info.mType);Add(info.mId);Add(info.mArmy);Add(info.mSortOrder);
}
struct Services : SimBeatServices {
    void BindRules(Sim&) override { std::abort(); }
    void UpdatePaths(int) override { std::abort(); }
    void UpdateRecon(IAiReconDB&,unsigned) override { std::abort(); }
    void AfterRecon() override { std::abort(); }
    void AfterEntities() override { std::abort(); }
    void UpdateChecksum(Sim&) override { std::abort(); }
};
struct Native {
    ScriptState vm;
    Sim sim;
    Army armies[4]{};
    CDecalBuffer buffer{sim};
    Services services;
    Native() {
        sim.mLua=vm.Get();
        CScriptObject::Register(sim.mLua);
        services.UpdateDecals(sim);
        SIM_Control(sim).decals=&buffer;
        CDecalHandle blank;
        auto ref=blank.GetDerivedObjectRef();
        Require(ref.mObj==&blank && ref.mType==gpg::RTYPE_Of<CDecalHandle>());
        Print(blank.mInfo);
        Require(std::string(ref.mType->GetName())=="CDecalHandle");
        auto funcs=ref.mType->mFuncs;
        auto value=ref.mType->NewRef();
        Require(value.mType==ref.mType && value.mObj);
        value.Delete();
        alignas(CDecalHandle) unsigned char bytes[sizeof(CDecalHandle)]{};
        reinterpret_cast<gpg::RRef*(*)(gpg::RRef*,void*)>(funcs[3])(&value,bytes);
        Require(value.mType==ref.mType && value.mObj==bytes);
        reinterpret_cast<void(*)(void*)>(funcs[5])(value.mObj);
        for (U i=0;i<Armies();++i) {
            auto& army=armies[i];
            army.mConstant.mIndex=Index(i);
            army.mConstant.mCivilian=Civilian(i);
            for (U j=0;j<4;++j)
                if (Allies(i)&(1u<<j)) army.mVariable.mSets[ALLIANCE_Ally].Add(j);
            army.recon.index=i;army.mRecon=&army.recon;
            sim.mArmies.push_back(&army);
        }
    }
    void Create(const Input& in) {
        SDecalInfo info;
        info.mPosition=V(in.pos);info.mSize=V(in.size);info.mRotation=V(in.rotation);
        info.mTextures={in.texture,in.secondary};info.mType=in.type;
        info.mLodParam=in.lod;info.mLimitedVisibility=in.limited;
        info.mExpires=in.expiry;info.mArmy=in.owner;info.mSortOrder=in.order;info.mId=123;
        auto rect=info.Bounds();
        for (float f:{rect.x0,rect.y0,rect.x1,rect.y1}) Add(Bits(f));
        sim.mTick=tick;
        auto* item=buffer.Add(info);
        Print(item->mInfo);
        Require(item->Table().State()==sim.mLua);
    }
    void Remove(U id) {
        CDecalHandle* item=nullptr;
        for (auto* p=buffer.mHandles.mNext;p!=&buffer.mHandles;p=p->mNext) {
            auto* q=static_cast<CDecalHandle*>(p);
            if (q->mInfo.mId==id) item=q;
        }
        buffer.Destroy(item);
    }
    void Step(U f) {
        sim.mTick=tick;
        sim.mPreviousFocusArmy=f;
        services.UpdateDecals(sim);
    }
    void Snapshot() const {
        Add(buffer.mIds.mNextId);
        Add(buffer.mExpires.size());Add(CDecalHandle::InstanceCount());
        for (auto* p=buffer.mHandles.mNext;p!=&buffer.mHandles;p=p->mNext) {
            auto* q=static_cast<CDecalHandle*>(p);
            Add(q->mInfo.mId);Add(q->mVisible);Add(q->mCreatedAt);Add(q->mPublished);
        }
        Add(buffer.mAdded.size());Add(buffer.mRemoved.size());
    }
    void Exchange() {
        std::vector<SDecalInfo> added;
        std::vector<U> removed;
        buffer.Exchange(added,removed);
        Add(added.size());Add(removed.size());
        for (auto& item:added) Print(item);
        for (U id:removed) Add(id);
        Require(buffer.mAdded.empty() && buffer.mRemoved.empty());
    }
    static void Check() { Require(!CDecalHandle::InstanceCount() && !CScriptObject::InstanceCount()); }
};
} // namespace decal
int main(int argc,char** argv) {
    Moho::CDecalHandle::RegisterReflection();
    gpg::SER_RunHelpers();
    return decal::Run<decal::Native>(argc>1?std::atoi(argv[1]):256);
}
