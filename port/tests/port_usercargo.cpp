#include "userlist_native.h"
#include "usercargo_fixture.h"
#include "GameRules.h"
#include "UserFrame.h"
#include "UserOrderLua.h"

namespace userlist {
struct Cargo : Native {
    struct Rules final : RRuleGameRules {
        int NextBlueprintOrdinal() override { return 1; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } rules;
    LuaInitGroups orderGroups;
    UserOrderLuaBindings orderBindings{orderGroups,orders};
    std::unique_ptr<UserFrameReceiver> frame;
    Cargo() {
        auto* L=ui.Get();
        orderGroups.user.Apply(L);
        orders.rules=&rules;
        orders.entities.clear();
        frame=std::make_unique<UserFrameReceiver>(orders,128,128);
        SimFrame initial;
        initial.mNewArmies.resize(1);
        initial.mResearchDefinitions.resize(1);
        for (U j=0;j<3;++j) initial.mNewUnits.emplace_back().mEntity.mEntity={12+j};
        initial.mNewEntities.emplace_back().mEntity={20};
        frame->Apply(initial);
        Check(!ui.Run(init,"@cargo"));
        for (U j=0;j<3;++j) {
            lua_getglobal(L,j==0?"a":j==1?"b":"c");
            Check(frame->FindUnit({12+j})->Attach(LuaObject(L,-1)));
            lua_pop(L,1);
        }
    }
    void Test(U i) {
        Loads f{i};
        SimFrame update;
        update.mFocusArmy=f.Focus();
        for (U j=0;j<3;++j) {
            auto& e=update.mUpdates.mEntities.emplace_back();
            e.mId={12+j};
            e.mData.mUnknown114=f.Building(j);
            e.mData.mUnknown115=f.Dead(j);
            auto& entries=e.mData.mAttachments;
            entries.resize(f.Size(j),{});
            for (U k=0;k<f.Size(j);++k) entries[k].mEntity={f.Id(j,k)};
        }
        frame->Apply(update);
        UserArmy army;
        for (U k=0;k<f.Avatars();++k) {
            U j=f.Entry(k);
            if (j<3) army.AddQuickSelect(frame->FindUnit({12+j}));
            else {
                UserUnit expired;
                army.AddQuickSelect(&expired);
            }
        }
        UserArmyContext player(0);
        player.armies={&army,nullptr};
        view.frames=f.Active()?frame.get():nullptr;
        orders.player=f.Active()?&player:nullptr;
        Session(f.Active());
        Submit(cargoScript);
        orders.player=&frame->Player();
        view.frames=frame.get();
    }
};
} // namespace userlist
int main(int argc,char** argv) { return userlist::Run<userlist::Cargo>(argc,argv); }
