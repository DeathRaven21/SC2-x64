#include "../src/moho/SelectionPass.h"
#include "../src/moho/SceneRender.h"
#include "../src/moho/Camera.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UserOrder.h"
#include "../src/moho/UserResearch.h"
#include "selectionpass_fixture.h"

namespace indicators {
using namespace Moho;
struct Trace final : draw::SelectionTarget {
    void View(const draw::Camera&) override {}
    void Select(const char* name) override { std::printf("tech %s ",name); }
    bool Load(const char* name) override { std::printf("tex %s ",name);return true; }
    void Bind() override { std::printf("bind "); }
    void Emit(const UserEntity& entity,float fraction,float scale) override {
        Event(entity.mId.value,fraction,scale);
    }
    void Flush() override { std::printf("flush "); }
};
struct Rules final : RRuleGameRules {
    EntityCategory selectable;
    int NextBlueprintOrdinal() override { return 3; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    const EntityCategory& LookupCategory(const char*) const override { return selectable; }
};
struct Native {
    struct Manager final : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage&) override { std::abort(); }
    } manager;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB db{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    Rules rules;
    RUnitBlueprint bp{"unit",&rules};
    UserArmyContext player{0};
    UserArmy armies[4];
    UserUnit units[7];
    draw::Camera camera;
    Trace trace;
    Native() {
        orders.player=&player;
        orders.rules=&rules;
        rules.selectable.Add(bp);
        for (U i=0;i<4;++i) {
            armies[i].mConstant.mIndex=i;
            player.armies.push_back(&armies[i]);
        }
        armies[0].mVariable.mSets[ALLIANCE_Ally].Add(2);
        armies[0].mVariable.mSets[ALLIANCE_Enemy].Add(1);
        for (U i=0;i<7;++i) {
            units[i].mId={ids[i]};
            units[i].mBlueprint=&bp;
        }
    }
    void Check(const Sample& t) {
        draw::SelectionPass pass;
        draw::SceneRenderSettings::selectBrackets=t.enabled;
        draw::SceneRenderSettings::selection.params.extraHighlight=t.extra;
        draw::SceneRenderSettings::selection.params.highlightScale=t.scale;
        orders.cursorTarget.Set(t.hover<0?nullptr:&units[t.hover]);
        view.army=t.focus ? 0 : ~0u;
        view.selected.clear();
        U slot=0;
        for (U i=0;i<7;++i) {
            units[i].mFlags698=(t.flags&(1u<<i))?16:0;
            units[i].mDead=!(t.selectable&(1u<<i));
            if (t.selected&(1u<<i)) view.selected[slot++].Set(&units[i]);
            if (t.additional&(1u<<i)) pass.AddAdditional(&units[i]);
            if (t.highlighted&(1u<<i)) pass.highlighted[ids[i]].Set(&units[i]);
        }
        for (U j=0;j<t.count;++j) {
            auto& p=t.pulses[j];
            auto& f=pass.flashes.emplace_back();
            if (p.source>=0) f.entity.Set(&units[p.source]);
            f.visible=p.visible;
            f.elapsed=p.elapsed;f.phase=p.phase;f.onTime=p.on;f.offTime=p.off;f.duration=p.duration;
        }
        for (U j=0;j<3;++j) {
            pass.DrawConfigured(trace,camera,orders,t.fraction,t.seconds);
            for (const auto& f:pass.flashes)
                State(f.entity.Get()?f.entity.Get()->mId.value:~0u,f.visible,f.elapsed,f.phase);
            std::printf("| ");
        }
    }
};
} // namespace indicators

int main(int argc,char** argv) {
    indicators::Native run;
    return indicators::Run(argc,argv,[&](const auto& t){ run.Check(t); });
}
