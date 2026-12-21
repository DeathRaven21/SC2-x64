#include "entityser_fixture.h"
#include "../src/moho/UnitArchive.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/AiAttacker.h"
#include "../src/moho/AiBuilder.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/AiTransport.h"
#include "../src/moho/CommandCosts.h"
#include "../src/moho/CommandDispatch.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitCreate.h"
#include "../src/moho/UnitInitialization.h"
#include "../src/moho/UnitLifecycle.h"
#include "gpg/Archive.h"

namespace entityser {
using namespace Moho;
using namespace gpg;
struct Native {
    SpatialDB grid{32,32};
    STIMap terrain{32,32};
    BitArray2D mask{32,32};
    BuildOccupancy map{terrain,mask,mask,&grid};
    Sim sim;
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 1; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    } spec;
    RUnitBlueprint bp{"test-unit",&spec};
    Native() {
        UNIT_RegisterArchive();
        SER_RunHelpers();
        sim.mOccupancy=&map;
        auto* t=RTYPE_Of<Unit>();
        Check(t && t->GetName()==std::string("Unit") && t->mVersion==2 && t->mSerLoad && t->mSerSave);
    }
    template<class T,class Archive> static void Pointer(Archive& a) {
        std::unique_ptr<T> p;
        archive_fields::TransferOwned(a,p);
        Check(!p);
        if constexpr (std::is_same_v<Archive,BinaryWriteArchive>) {
            auto* t=RTYPE_Of<T>();
            Check(t && REF_UpcastStatic({&p,t},t).mObj==&p);
            Check(!REF_UpcastStatic({nullptr,t},t).mObj);
        }
    }
    template<class Archive> static void Helpers(Archive& a) {
        DListNode ring,node;
        node.MoveToTailOf(&ring);
        node.Unlink();
        Check(ring.Empty() && node.Empty() && ring.mPrev==&ring && node.mPrev==&node);
        Pointer<CUnitCommandQueue>(a);
        Pointer<CUnitCommandIL>(a);
        Pointer<IFormationInstance>(a);
        Pointer<CEconStorage>(a);
        Pointer<CAniActor>(a);
        Pointer<IAiAttacker>(a);
        Pointer<IAiCommandDispatch>(a);
        Pointer<IAiCommandILDispatch>(a);
        Pointer<IAiBuilder>(a);
        Pointer<IAiSiloBuild>(a);
        Pointer<IAiTransport>(a);
        Pointer<IAiNavigator>(a);
        Pointer<CUnitMotion>(a);
    }
    void Populate(Unit& unit,U i) {
        unit.mConstant.mEntity={i+1};
        unit.mConstant.mBlueprint=&bp;
        unit.mUnknown1D8=i%6;
        unit.mLastBuildTick=int(i*7)-1;
        unit.mUnitConstant.mValues[1]=Scalar(i);
        unit.mCaptureRate=Scalar(i+1);
        unit.mTerrainType=static_cast<unsigned char>(i);
        auto& s=unit.EnsureLifecycle();
        for (U j=0;j<2;++j) if (i&(1u<<j)) {
            auto& q=j?s.mAlternateQueue:s.mCommandQueue;
            q=std::make_unique<CUnitCommandQueue>(&unit);
            (j?unit.mAlternateQueue:unit.mCommandQueue)=q.get();
            q->mType=EUnitCommandType(i%9);
            q->mLastType=EUnitCommandType(j+1);
            q->mUnknown24=i+500*j;
            q->ResetDirty();
        }
        if (i&4) {
            s.mCommandIL=std::make_unique<CUnitCommandIL>(&unit);
            unit.mCommandIL=s.mCommandIL.get();
        }
        auto& g=*unit.mGuardState;
        unit.mEconomy.mConsumptionFraction=Scalar(i+4);
        unit.mTransportLoad=Scalar(i+5);
        s.mUnknown820=int(i*19)-7;
        g.position={Scalar(i+2),Scalar(i+3),Scalar(i+4)};
        g.goalMargin=Scalar(i+9);
        s.mInfoCache.mUnknown8A4=Scalar(i+10);
        s.mInfoCache.mUnknown8A8={Scalar(i+11),Scalar(i+12),Scalar(i+13)};
        s.mInfoCache.mUnknown898=i*41;
        s.mInfoCache.mUnknown89C=i&1;
        g.scanTick=int(i*17)-117;
        auto bit=[i](U k) { return bool(i&(1u<<(k%9))); };
        unit.mEconomy.mConsumptionActive=bit(0x9a9);
        s.mUnknown9AA=bit(0x9aa);
        s.mEngineer=bit(0x9ad);
        s.mNaval=bit(0x9ae);
        unit.mUnknown9AF=bit(0x9af);
        s.mGridBasedMotion=bit(0x9b0);
        unit.mUnknown9B1=bit(0x9b1);
        unit.mUnknown9B3=bit(0x9b3);
        unit.mEconomy.mProductionActive=bit(0x9b4);
        unit.mUnit890.Set(&unit);
        if (i&1) unit.mRelatedUnit.Set(&unit);
        unit.mUnit890.Set(nullptr);
        Check(!unit.mUnit890.Get() && unit.mRelatedUnit.Get()==(i&1?&unit:nullptr));
        if (i&2) unit.mUnit77C.Set(&unit);
        if (i&4) unit.mUnit784.Set(&unit);
        if (i&8) unit.mBuildTarget.Set(&unit);
        if (i&16) unit.mAttackTarget.Set(&unit);
        if (i&32) unit.mUnit890.Set(&unit);
        g.targets.resize(i%33);
        for (U j=0;j<g.targets.size();++j) if (j%3) g.targets[j].Set(&unit);
    }
    void Save(FILE* f,U i) {
        Check(!ActiveUnitInstances());
        Unit unit(sim,0x100);
        CountUnitInstance(unit);
        InitializeUnitConstants(unit.mUnitConstant);
        Populate(unit,i);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegisterOwned(REF_MakeDynamic(&sim));
        a.PreRegisterOwned(REF_MakeDynamic(&bp));
        RRef owner{};
        auto ref=REF_MakeDynamic(&unit);
        if (i%4==0) a.WritePointer(ref,kTrackOwned,&owner);
        else {
            SerSaveConstructResult result;
            ref.mType->mSerSaveConstructArgs(&a,&unit,i%3,&owner,&result);
            Check(result.mState==kTrackUnowned && result.mSaveFields);
            a.PreRegisterOwned(ref);
            ref.mType->mSerSave(&a,&unit,i%3,&owner);
        }
        a.WritePointer(ref,kTrackUnowned,&owner);
        if (i%13==0) Helpers(a);
        Check(ActiveUnitInstances()==1);
    }
    void Load(FILE* f,U i) {
        Check(!ActiveUnitInstances());
        std::unique_ptr<Unit> unit;
        {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            a.PreRegister(REF_MakeDynamic(&sim));
            a.PreRegister(REF_MakeDynamic(&bp));
            RRef owner{};
            auto* type=RTYPE_Of<Unit>();
            if (i%4==0) {
                auto* info=a.ReadPointer(&owner);
                Check(info->mObj && info->mType==type);
                info->mState=kTrackOwned;
                unit.reset(static_cast<Unit*>(info->mObj));
            } else {
                SerConstructResult result;
                type->mSerLoadConstruct(&a,i%3,&owner,&result);
                Check(result.mObj && result.mType==type && result.mState==kTrackUnowned && result.mLoadFields);
                unit.reset(static_cast<Unit*>(result.mObj));
                a.PreRegister(REF_MakeDynamic(unit.get()));
                type->mSerLoad(&a,unit.get(),i%3,&owner);
            }
            Check(a.ReadPointer(&owner)->mObj==unit.get());
            if (i%13==0) Helpers(a);
        }
        Check(unit->mSim==&sim && unit->GetUnitBlueprint()==&bp && unit->GetId().value==i+1);
        Check(unit->mLastBuildTick==int(i*7)-1 && unit->mUnitConstant.mValues[1]==Scalar(i));
        Check(unit->mCaptureRate==Scalar(i+1) && unit->mTerrainType==i%256);
        Check(ActiveUnitInstances()==1 && unit->mUnknown9B2);
        auto& s=unit->EnsureLifecycle();
        for (U j=0;j<2;++j) {
            auto* q=j?unit->mAlternateQueue:unit->mCommandQueue;
            Check(q==(j?s.mAlternateQueue:s.mCommandQueue).get() && bool(q)==bool(i&(1u<<j)));
            if (q) {
                Check(q->mUnit==unit.get() && q->mType==EUnitCommandType(i%9));
                Check(q->mLastType==EUnitCommandType(j+1) && q->mUnknown24==i+500*j && q->Dirty());
            }
        }
        auto* il=unit->mCommandIL;
        Check(il==s.mCommandIL.get() && bool(il)==bool(i&4) && (!il || il->mUnit==unit.get()));
        auto& g=*unit->mGuardState;
        Check(unit->mUnknown1D8==int(i%6) && s.mUnknown820==int(i*19)-7 && unit->mEconomy.mConsumptionFraction==Scalar(i+4));
        Check(unit->mTransportLoad==Scalar(i+5) && s.mInfoCache.mUnknown898==i*41 && g.scanTick==int(i*17)-117);
        Check(g.position.x==Scalar(i+2) && g.position.y==Scalar(i+3) && g.position.z==Scalar(i+4));
        Check(g.goalMargin==Scalar(i+9) && s.mInfoCache.mUnknown8A4==Scalar(i+10));
        Check(s.mInfoCache.mUnknown8A8.x==Scalar(i+11) && s.mInfoCache.mUnknown8A8.z==Scalar(i+13));
        auto bit=[i](U k){ return bool(i&(1u<<(k%9))); };
        Check(unit->mEconomy.mConsumptionActive==bit(0x9a9) && s.mUnknown9AA==bit(0x9aa));
        Check(s.mEngineer==bit(0x9ad) && s.mNaval==bit(0x9ae) && unit->mUnknown9AF==bit(0x9af));
        Check(s.mGridBasedMotion==bit(0x9b0) && unit->mUnknown9B1==bit(0x9b1));
        Check(unit->mUnknown9B3==bit(0x9b3) && unit->mEconomy.mProductionActive==bit(0x9b4));
        Check(unit->mRelatedUnit.Get()==(i&1?unit.get():nullptr) && unit->mUnit77C.Get()==(i&2?unit.get():nullptr));
        Check(unit->mUnit784.Get()==(i&4?unit.get():nullptr) && unit->mBuildTarget.Get()==(i&8?unit.get():nullptr));
        Check(unit->mAttackTarget.Get()==(i&16?unit.get():nullptr) && unit->mUnit890.Get()==(i&32?unit.get():nullptr));
        Check(g.targets.size()==i%33);
        for (U j=0;j<g.targets.size();++j) Check(g.targets[j].Get()==(j%3?unit.get():nullptr));
        unit.reset();
        Check(!ActiveUnitInstances());
    }
};
} // namespace entityser
int main(int argc,char** argv) {
    return entityser::Run<entityser::Native>(argc>1?std::atoi(argv[1]):512);
}
