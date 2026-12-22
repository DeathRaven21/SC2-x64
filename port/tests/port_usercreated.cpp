#include "usercreated_fixture.h"
#include "ClientManager.h"
#include "GameRules.h"
#include "UserFrame.h"
#include "UserUnitVector.h"
#include <cstring>

namespace usercreated {
using namespace Moho;
struct Manager final : CClientManagerImpl {
    Manager() : CClientManagerImpl(0,0,false) {}
    void Broadcast(const CMessage&) override { std::abort(); }
};
struct Rules final : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};

// Each observer can inspect the entire frame by the time the first
// notification arrives. Hiding an entity follows these notifications.
struct Observer final : Listener<UserUnit*> {
    UserFrameReceiver* view=nullptr;
    U calls=0;
    void OnEvent(UserUnit* unit) override {
        Check(unit==view->FindUnit({calls?3u:7u}) && unit->mQueue);
        Check(view->FindUnit({3})->mHealth==13 && view->FindUnit({7})->mHealth==17);
        Check(view->Entries().count(0x2ff00010));
        ++calls;
    }
};
static void Receive() {
    Manager manager;
    CMarshaller send(manager);
    CSimDriver driver(send);
    UserCommandDB commands(0);
    SimConsoleContext view;
    UserOrderContext orders(driver,commands,view);
    Rules rules;
    orders.rules=&rules;
    Observer listener;
    {
        UserFrameReceiver receiver(orders,128,128);
        listener.view=&receiver;
        receiver.UnitCreated().Subscribe(listener);
        SimFrame initial;
        initial.mNewEntities.emplace_back().mEntity={0x2ff00010};
        receiver.Apply(initial);
        Check(!listener.calls);
        SimFrame frame;
        frame.mHiddenEntities.push_back({0x2ff00010});
        for (U id:{7u,3u}) frame.mNewUnits.emplace_back().mEntity.mEntity={id};
        for (U id:{3u,7u}) {
            auto& event=frame.mUpdates.mEntities.emplace_back();
            event.mId={id};
            event.mData.mUnknown1C[0]=float(id+10);
        }
        auto& sound=CUserSoundManagerImpl::Get();
        frame.mUpdates.mSounds.emplace_back("queued");
        auto& data=frame.mUpdates.mEntities.front().mData;
        data.mStrings=std::make_shared<STIStringMap>();
        data.mStrings->emplace("hum","ambient hum");
        receiver.Apply(frame);
        Check(receiver.Entries().at(3).ambient && !receiver.Entries().at(7).ambient);
        Check(sound.Requests().size()==1 && sound.Requests()[0].mName=="queued");
        Check(!sound.Processed());
        auto* handle=receiver.Entries().at(3).ambient.get();
        Check(listener.calls==2 && !receiver.Entries().count(0x2ff00010));
        SimFrame next;
        auto& update=next.mUpdates.mEntities.emplace_back();
        update.mId={3};
        update.mData.mStrings=std::make_shared<STIStringMap>();
        receiver.Apply(next);
        Check(sound.Requests().empty() && receiver.Entries().at(3).ambient.get()==handle);
        update.mData.mStrings.reset();
        receiver.Apply(next);
        Check(!receiver.Entries().at(3).ambient);
        receiver.Apply(SimFrame{});
        Check(listener.calls==2);
    }
    Check(!listener.Subscribed());
}

struct Native {
    struct Item final : Listener<UserUnit*> {
        Native* owner=nullptr;
        U index=0;
        void OnEvent(UserUnit* unit) override {
            Sent(index,unit->mId.value);
            if (index!=0) return;
            switch (trial%4) {
            case 1: Unsubscribe(); break;
            case 2: owner->items[1].Unsubscribe(); break;
            case 3: owner->channel.Subscribe(owner->items[3]); break;
            }
        }
    };
    UserUnit units[8];
    Broadcaster<UserUnit*> channel;
    Item items[4];
    std::vector<UserUnit*> values;
    static void Setup() {
        Receive();
        std::vector<UserUnit*> units;
        try { ReserveUserUnits(units,0x40000000); Check(false); }
        catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"vector<T> too long")); }
    }
    static void Finish() {}
    void Reserve(U n) { ReserveUserUnits(values,n); }
    U Capacity() const { return U(values.capacity()); }
    void Insert(const Step& step) {
        units[step.id].mId={step.id};
        auto slot=InsertUserUnit(values,step.at,step.alias?values[step.source]:units+step.id);
        Check(slot==values.begin()+step.at);
    }
    void Publish(U count) {
        Check(values.size()==count);
        for (U i=0;i<4;++i) {
            items[i].index=i;
            items[i].owner=this;
            if (i<3 && ((trial/4)&(1u<<i))) channel.Subscribe(items[i]);
        }
        for (auto* unit:values) {
            std::printf(" %u:",unit->mId.value);
            channel.Notify(unit);
        }
    }
};
} // namespace usercreated
int main(int argc,char** argv) { return usercreated::Run<usercreated::Native>(argc,argv); }
