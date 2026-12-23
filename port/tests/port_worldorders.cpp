#include "worldview_native.h"
#include "../src/moho/CommandLine.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/HeightMap.h"
#include "worldorders_fixture.h"
#include <algorithm>

namespace worldselect {
struct Inputs : Native {
    using Native::Native;
    void CheckArmies() {
        UserEntity target;
        auto check=[&](U armyIndex,U id,bool expected) {
            view.army=armyIndex;
            target.mId={id};
            if (world.MatchesArmy(target)!=expected) std::abort();
        };
        check(0,0xf0000000u,false);
        check(0,12,true);
        check(0,0xff0000cu,false);
        check(~0u,0xff0000cu,true);
        check(~0u,12,false);
        check(2,0x20000cu,false);
        orders.armies.push_back(nullptr);
        check(1,0x10000cu,false);
        orders.armies.pop_back();
    }
    static void Read(UserCommandQueue* q) {
        if (!q) { Show(0);return; }
        Show(unsigned(q->Commands().size()));
        for (auto& cmd:q->Commands()) {
            Show(cmd.Get()->mConstant.mId);
            Show(cmd.Get()->Type());
        }
    }
    void Dispatch(const Event& e,std::uint16_t* samples,ScriptState& ui) {
        CheckArmies();
        view.army=e.observer?~0u:0;
        auto flag=std::make_shared<bool>(false);
        orders.refresh=flag;
        orders.onIssued=[](const auto& units,const SUnitCommand&,bool) {
            Show(0xc01);
            for (auto* unit:units) Show(unit->mId.value);
        };
        orders.endCommandMode=[] { Show(0xe0d); };
        const char* argv[]{"client","/reverserightclickmode"};
        CommandLine args(e.reverse?2:1,argv);
        HeightMap heights(side,side);
        std::copy_n(samples,(side+1)*(side+1),heights.Data());
        STIMap map(heights);
        map.SetWater(e.water,8);
        WorldOrderServices s;
        s.map=&map;s.options=&args;
        for (U i=0;i<3;++i)
            if (e.cargo&(1u<<i)) s.cargo.try_emplace(units+i,units+i);
        if (e.expired) {
            UserEntity passenger;
            s.cargo.try_emplace(&passenger,&passenger);
        }
        s.controller=e.controller;
        s.hasWorldView=e.hasWorld;
        s.dragging=e.dragging;
        s.formationId=0x456;
        s.orientation={e.formation[0],e.formation[1],e.formation[2],e.formation[3]};
        s.scale=e.formation[4];s.spacing=e.formation[5];
        s.sound=Text;
        view.lua=ui.Get();
        if ((e.action==4 || e.secondAction==4) && e.replaceLast) {
            for (auto& unit:units) {
                unit.mLayer=LAYER_Land;
                unit.mUnitVariable.mWeapons.resize(1);
                auto& weapon=unit.mUnitVariable.mWeapons[0];
                weapon.mLayer=ELayer(31);
                weapon.mUnknown12C=true;
                weapon.mUnknown124=128.f;
            }
        }
        WorldOrderEvent event;
        event.kind=WorldOrderEvent::Kind(e.kind);
        event.action=ERuleBPUnitCommandCaps(e.action);
        event.position={e.position[0],e.position[1],e.position[2]};
        event.feedback={e.feedback[0],e.feedback[1],e.feedback[2]};
        if (e.target>=0) event.target.Set(&units[e.target]);
        if (e.target>=0) {
            auto& u=units[e.target];
            u.mHidden=e.hidden;
            u.mBeingBuilt=e.underConstruction;
            u.mUnitVariable.mAttributes.mCommandCaps=ERuleBPUnitCommandCaps(e.load?0x200:0);
            if (e.neutral) {
                orders.entities.erase(u.mId.value);
                u.mId.value|=0xff00000u;
                orders.entities.emplace(u.mId.value,&u);
            }
        }
        event.modifiers=e.modifiers;
        event.commandId=e.id;
        Show(CommandForAction(event.action));
        world.mCheckPath=true;
        if (e.secondAction) {
            auto next=event;
            next.action=ERuleBPUnitCommandCaps(e.secondAction);
            next.position.x=26.5f;
            next.modifiers^=1;
            world.DispatchPair(event,e.input,next,e.secondInput,s);
        } else world.Dispatch(event,s,e.replaceLast);
        lua_getglobal(ui.Get(),"result");
        if (lua_objlen(ui.Get(),-1)) {
            Text(lua_tostring(ui.Get(),-1));
            lua_pushliteral(ui.Get(),"");
            lua_setglobal(ui.Get(),"result");
        }
        lua_pop(ui.Get(),1);
        if (e.expired) Show(U(s.cargo.size()));
        Show(*flag);
        Show(s.dragging);Show(s.formationId);
        U bits[6]{};
        std::memcpy(bits,&s.orientation,16);
        std::memcpy(bits+4,&s.scale,4);
        std::memcpy(bits+5,&s.spacing,4);
        for (auto v:bits) Show(v);
        for (auto& unit:units) { Read(unit.mQueue.get());Read(unit.mFactoryQueue.get()); }
    }
};
} // namespace worldselect
int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::dispatchRecords);
    catalog.Publish();
    Moho::ScriptState ui;
    if (ui.Run(worldcursor::setup,"@cursor")) return 3;
    worldselect::DispatchOrders<worldselect::Inputs>(catalog.rules.get(),argc>1?std::atoi(argv[1]):512,ui);
}
