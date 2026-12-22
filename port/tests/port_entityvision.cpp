#include "entityvision_fixture.h"
#include "UserFrame.h"
#include "GameRules.h"
#include "ClientManager.h"
#include "EntitySensorWord.h"

namespace entityvision {
using namespace Moho;
struct Manager final : CClientManagerImpl {
    Manager() : CClientManagerImpl(0,0,false) {}
    void Broadcast(const CMessage&) override { std::abort(); }
};
struct Rules final : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Native {
    Manager manager;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB commands{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,commands,view};
    Rules rules;
    VisionDB vision{256,256};
    std::unique_ptr<UserFrameReceiver> receiver;
    SimFrame frame;
    explicit Native(const Sample& s) {
        orders.rules=&rules;
        receiver=std::make_unique<UserFrameReceiver>(orders,256,256);
        receiver->fogOfWar=s.fog;
        frame.mFocusArmy=s.focus;
        if (s.unit) {
            auto& unit=frame.mNewUnits.emplace_back();
            unit.mEntity.mEntity={s.id};
            unit.mUnit.mUnknown0C=s.hidden;
        } else frame.mNewEntities.emplace_back().mEntity={s.id};
        frame.mNewArmies.emplace_back().mIndex=0;
        frame.mResearchDefinitions.emplace_back();
        auto& army=frame.mUpdates.mArmies.emplace_back();
        army.mSets[ALLIANCE_Ally].Add(0);
        army.mSets[ALLIANCE_Ally].Add(2);
        frame.mUpdates.mEntities.emplace_back().mId={s.id};
    }
    void Receive(const Step& step) {
        receiver->vision=step.present ? &vision : nullptr;
        frame.mFogOfWar=step.fog;
        auto& event=frame.mUpdates.mEntities.front();
        auto& data=event.mData;
        data.mUnknown114=step.built;
        std::memcpy(&data.mTransform44.position,step.from,12);
        std::memcpy(&data.mTransform28.position,step.to,12);
        std::memcpy(data.mAttributes.mWords,step.values,sizeof(step.values));
        U enabled=0;
        for (U i=0;i<13;++i) enabled|=U(EntitySensorEnabled(data.mAttributes,EIntel(i+1)))<<i;
        Print(enabled);
        receiver->Apply(frame);
        auto* unit=receiver->FindUnit(event.mId);
        auto& handle=unit ? unit->mVision : receiver->Entries().at(event.mId.value).vision;
        Record(handle ? handle->Get() : nullptr);
        frame.mNewEntities.clear();
        frame.mNewUnits.clear();
        frame.mNewArmies.clear();
        frame.mResearchDefinitions.clear();
    }
    void Close(const Sample&) {
        receiver.reset();
        Check(visiontest::Tree(&vision.Root())==5);
    }
};
} // namespace entityvision

int main(int argc,char** argv) {
    return entityvision::Run<entityvision::Native>(argc,argv);
}
