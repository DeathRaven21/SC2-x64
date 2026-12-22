#include "userlist_native.h"
#include "userarea_fixture.h"
#include "GameRules.h"
#include "STIMap.h"
#include "Sim.h"
#include "UIConsole.h"
#include "UserEntityPose.h"
#include "UserFrame.h"
#include "UserMesh.h"
#include "UserSessionLua.h"
#include "UserWorldInput.h"

namespace userlist {
struct Playable : Native {
    struct Rules final : RRuleGameRules {
        int NextBlueprintOrdinal() override { return 1; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } rules;
    LuaInitGroups methods;
    UserSessionLuaBindings bind{methods,orders};
    STIMap map{128,128};
    WorldOrderServices services;
    UserWorldView world{orders};
    UserWorldInput input{world,services,units[0]};
    Sim sim;
    UserMesh mesh[3];
    std::unique_ptr<UserFrameReceiver> frame;
    Playable() {
        methods.user.Apply(ui.Get());
        services.map=&map;
        orders.playable=&map.PlayableArea();
        orders.entities.clear();
        orders.rules=&rules;
        frame=std::make_unique<UserFrameReceiver>(orders,128,128);
        SimFrame initial;
        for (U id:{12,13}) initial.mNewUnits.emplace_back().mEntity.mEntity={id};
        initial.mNewEntities.emplace_back().mEntity={20};
        frame->Apply(initial);
    }
    void Test(U i) {
        Area s{i};
        Session(s.Active());
        SimFrame update;
        for (U j=0;j<3;++j) {
            auto& e=update.mUpdates.mEntities.emplace_back();
            e.mId={s.Id(j)};
            e.mData.mUnknown119=s.Enabled(j);
            e.mData.mVisibility=EVisibilityMode(s.Mode(j));
            auto& b=mesh[j].body.emplace();
            b.shown=s.Shown(j);
            b.frozen=s.Frozen(j);
        }
        frame->Apply(update);
        for (U j=0;j<2;++j) {
            auto& unit=*frame->FindUnit({s.Id(j)});
            unit.mUnitVariable.mMovement=ERuleBPUnitMovementType(s.Motion(j));
            unit.mFlags698=s.Flags(j);
        }
        auto& other=dynamic_cast<UserFrameEntity&>(*orders.entities.at(20));
        other.mModelShown=s.Previous();
        U seen=0;
        UIConsole::Session binding(UIConsole::Get(),sim,view,[&](const UserEntity& e) -> UserMesh* {
            U j=seen++;
            Check(j<3 && e.mId.value==s.Id(j));
            return s.Model(j) ? mesh+j : nullptr;
        });
        char command[160];
        s.Script(command);
        Check(!ui.Run(command,"@area") && !lua_gettop(ui.Get()));
        Check(seen==(s.Active()?3u:0u));
        U visible=0,frozen=0;
        for (U j=0;j<3;++j) {
            visible|=U(mesh[j].body->shown)<<j;
            frozen|=U(mesh[j].body->frozen)<<j;
        }
        auto r=*orders.playable;
        s.Report(r.x0,r.y0,r.x1,r.y1,visible,frozen,other.mModelShown);
    }
};
} // namespace userlist
int main(int argc,char** argv) { return userlist::Run<userlist::Playable>(argc,argv); }
