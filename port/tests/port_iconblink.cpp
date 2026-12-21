#include "../src/moho/ClientManager.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/LuaObject.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UserFrame.h"
#include "iconblink_fixture.h"

namespace iconblink {
using namespace Moho;
struct Manager final : CClientManagerImpl {
    Manager() : CClientManagerImpl(0,0,false) {}
    void Broadcast(const CMessage&) override { std::abort(); }
};
struct Rules final : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Events final : Listener<UserUnit*> {
    U count=0,id=0;
    float hp=0;
    void OnEvent(UserUnit* unit) override {
        ++count;
        id=unit->mId.value;
        hp=unit->mHealth;
    }
};
void Native(const Sample& s) {
    Manager manager;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB commands{0};
    SimConsoleContext selection;
    UserOrderContext orders{driver,commands,selection};
    Rules rules;
    orders.rules=&rules;
    RUnitBlueprint bp{"icon",&rules};
    UserFrameReceiver receiver(orders,128,128);
    Broadcaster<UserUnit*> listeners;
    Events events;
    listeners.Subscribe(events);
    U tick=s.start;
    for (const auto& beat:s.beat) {
        SimFrame f;
        f.mTick=tick;
        f.mFocusArmy=beat.focus;
        if (tick==s.start) {
            f.mNewArmies.resize(3);
            f.mResearchDefinitions.resize(3);
            for (U i=0;i<3;++i) f.mNewArmies[i].mIndex=i;
            auto& c=s.unit?f.mNewUnits.emplace_back().mEntity:f.mNewEntities.emplace_back();
            c.mEntity={s.id};
            c.mBlueprint=&bp;
        }
        auto& u=f.mUpdates.mEntities.emplace_back();
        u.mId={s.id};
        u.mData.mUnknown1C[0]=beat.health;
        u.mData.mUnknown1C[1]=s.beat[0].health;
        receiver.Apply(f,&listeners);
        auto& e=*receiver.Entries().at(s.id).object;
        Print(e.mHealth);
        Print(U(e.mLastDamageTick));
        Print(events.count);Print(events.id);Print(events.hp);
        ++tick;
    }
}
} // namespace iconblink

int main(int argc,char** argv) {
    return iconblink::Run(argc,argv,iconblink::Native);
}
