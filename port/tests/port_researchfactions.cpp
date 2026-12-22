#include "researchfactions_fixture.h"
#include "../src/moho/ResearchFactions.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UserFrame.h"

namespace researchfactions {
using namespace Moho;
using namespace Moho::ui;
struct Rules final : RRuleGameRules {
    int next=0;
    EntityCategory stations;
    int NextBlueprintOrdinal() override { return next++; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    const EntityCategory& LookupCategory(const char* name) const override {
        if (std::string(name)=="RESEARCHSTATION") return stations;
        return RRuleGameRules::LookupCategory(name);
    }
};
struct Native {
    struct Manager : CClientManagerImpl {
        Manager():CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage&) override { std::abort(); }
    } manager;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB db{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    Rules rules;
    UserArmy army;
    std::unique_ptr<UserFrameReceiver> frames;
    std::unique_ptr<RUnitBlueprint> bp[slots];
    UserEntity units[slots];
    SpatialTreeEntry entries[slots];
    ResearchFactions state;
    Element widgets[4];
    Scene tree;
    explicit Native(Plan p) {
        orders.rules=&rules;
        view.army=p.focus;
        frames=std::make_unique<UserFrameReceiver>(orders,128,128);
        orders.player->armies={&army,&army};
        army.mVariable.mFaction=p.faction;
        state.current=p.current;
        for (U k=0;k<4;++k) {
            widgets[k].name=controls[k];
            tree.AddLayer(widgets[k]);
        }
        for (U k=0;k<slots;++k) {
            bp[k]=std::make_unique<RUnitBlueprint>("station"+std::to_string(k),&rules);
            bp[k]->mGeneral.mFactionName=blueprints[k];
            if (p.station>>k&1) rules.stations.Add(*bp[k]);
            units[k].mBlueprint=bp[k].get();
            units[k].mId={((p.owned>>k&1?U(p.focus):2u)<<20)|(k+1)};
            entries[k].Attach(frames->Scene(),&units[k],0x100,{{2,1,2},{3,2,3}});
        }
    }
    std::string faction;
    void Target(bool selected,U cursor,U mask) {
        view.selected.clear();
        for (U j=0;j<4;++j) if (mask>>j&1) view.selected[j].Set(&units[j]);
        orders.cursorTarget.Set(cursor<slots?&units[cursor]:nullptr);
        bool ok=state.Station(orders,selected,faction);
        Chosen(ok,faction.c_str());
        orders.cursorTarget.Set(nullptr);
        view.selected.clear();
    }
    void LoseFocus() { view.army=-1; }
    void Update(int direction) {
        state.Collect(orders);
        state.Groups(tree);
        if (direction) state.Cycle(direction>0);
        state.Logo(tree);
        faction=names[state.current];
        Print(U(state.available.size()),widgets[0].visible,widgets[1].visible,
              names[state.current],state.dirty,widgets[2].style.textures[0],widgets[3].style.textures[0]);
    }
};
}
int main(int argc,char** argv) { return researchfactions::Run<researchfactions::Native>(argc,argv); }
