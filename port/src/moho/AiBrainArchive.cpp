#include "AiBrainArchive.h"
#include "AiBrainCollections.h"
#include "AiBrainSkirmishState.h"
#include "AiPersonalityArchive.h"
#include "AiSkirmishConditionsArchive.h"
#include "AiSkirmishStrategicManager.h"
#include "AiStrategyArchive.h"
#include "ArchiveFields.h"
#include "CAiBrain.h"
#include "NeuralNetworkLinks.h"
#include "PlatoonTaskArchive.h"
#include "PositionQueryArchive.h"
#include "SimArmyReflect.h"
#include "SimReflect.h"
#include <stdexcept>

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

void Construct(ReadArchive*,int,RRef*,SerConstructResult* out) {              // 0x62b580
    out->SetUnowned(REF_MakeDynamic(new CAiBrain),0);
}

void Networks(WriteArchive& a,AiBrainSkirmishState& state,int version) {
    if (version<2) {
        NeuralNetworkRefs named;
        for (auto& item:state.mNetworks) named.emplace(item.first,item.second.get());
        Field(a,named);
        return;
    }
    a.WriteUInt(unsigned(state.mNetworks.size()));
    for (auto& item:state.mNetworks) {
        a.WriteString(item.first);
        TransferOwned(a,item.second);
    }
}

void Networks(ReadArchive& a,AiBrainSkirmishState& state,int version) {
    auto& models=state.mNetworks;
    if (version<2) {
        NeuralNetworkRefs named;
        Field(a,named);
        models.clear();
        // An old map entry is an unowned reference on the wire. Only
        // networks retained by the map become the brain's responsibility.
        for (auto& entry:named) {
            auto& model=models[entry.first];
            if (!entry.second) continue;
            for (auto& p:a.mPointers) {
                if (p.mObj!=entry.second || p.mType!=RTYPE_Of<NeuralNetwork>()) continue;
                if (p.mState!=kTrackUnowned) break;
                p.mState=kTrackOwned;
                model.reset(entry.second);
                break;
            }
            if (!model) throw std::runtime_error("invalid legacy neural network owner");
        }
        return;
    }
    // Version 2 assigns by name, preserving any unrelated existing keys.
    unsigned count=0;
    a.ReadUInt(&count);
    for (unsigned i=0;i<count;++i) {
        std::string name;
        a.ReadString(&name);
        RRef owner{};
        auto* p=a.ReadPointer(&owner);
        auto& model=models[name];
        if (!p->mObj) {
            model.reset();
            continue;
        }
        auto* network=static_cast<NeuralNetwork*>(REF_UpcastStatic(
            {p->mObj,p->mType},RTYPE_Of<NeuralNetwork>()).mObj);
        if (!network || p->mState!=kTrackUnowned)
            throw std::runtime_error("invalid neural network owner");
        p->mState=kTrackOwned;
        model.reset(network);
    }
}

template<class T> void OwnedField(ReadArchive& a,std::unique_ptr<T>& storage,T*& slot) {
    TransferOwned(a,storage);
    slot=storage.get();
}
template<class T> void OwnedField(WriteArchive& a,const std::unique_ptr<T>& storage,T* slot) {
    RRef owner{};
    a.WritePointer(REF_MakeDynamic(slot?slot:storage.get()),kTrackOwned,&owner);
}

template<class Archive> void Fields(Archive* a,void* p,int version,RRef*) { // 0x63ad20, 0x63b180
    auto& brain=*static_cast<CAiBrain*>(p);
    auto& state=*brain.mSkirmish;
    constexpr bool reading=std::is_same_v<Archive,ReadArchive>;
    Field(*a,static_cast<CScriptObject&>(brain));
    for (auto** slot:{&brain.mArmy,&brain.mCurrentEnemy}) {
        RRef owner{};
        if constexpr (reading) ReadSimArmy(*a,*slot,&owner);
        else WriteSimArmy(*a,*slot,&owner);
    }
    CAiPersonality* profile=nullptr;
    if constexpr (!reading) profile=dynamic_cast<CAiPersonality*>(brain.mPersonality);
    OwnedField(*a,state.mPersonality,profile);
    if constexpr (reading) brain.mPersonality=profile;
    auto text=[&](std::string& s) {
        if constexpr (reading) a->ReadString(&s);
        else a->WriteString(s);
    };
    text(brain.mCurrentPlan);
    if (version>0) text(brain.mVictoryCondition);
    Field(*a,brain.mAttackVectors);
    Field(*a,brain.mBuildSites);
    RRef owner{};
    if constexpr (reading) ReadSim(*a,brain.mSim,&owner);
    else WriteSim(*a,brain.mSim,&owner);
    for (unsigned i=0;i<6;++i) OwnedField(*a,state.mStages[i],brain.mTaskStages[i]);
    Field(*a,brain.mAttackCategory);
    TransferOwned(*a,state.mPositionQuery);
    TransferOwned(*a,state.mStrategic);
    if constexpr (reading) brain.mCommandSpending=state.mStrategic.get();
    TransferOwned(*a,state.mConditions);
    Networks(*a,state,version);
}
} // namespace

void BRAIN_RegisterArchive() {
    CAiBrain::RegisterReflection();
    ARMY_RegisterSim();
    PERSONALITY_RegisterArchive();
    BRAIN_RegisterCollections();
    PLATOON_RegisterTasks();
    ENTITYCATEGORY_RegisterReflection();
    NEURAL_RegisterLinks();
    POSITION_RegisterArchive();
    CONDITION_RegisterArchive();
    STRATEGY_RegisterArchive();
    static SerConstructHelper<CAiBrain> create(                               // 0x106cab0
        Construct,[](void* p){delete static_cast<CAiBrain*>(p);});
    static SerSaveLoadHelper<CAiBrain> fields(Fields<ReadArchive>,Fields<WriteArchive>);
}
} // namespace Moho