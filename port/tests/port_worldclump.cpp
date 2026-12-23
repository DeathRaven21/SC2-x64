#include "worldview_native.h"
#include "worldclump_fixture.h"
#include "../src/moho/StrategicView.h"
#include "../src/moho/StrategicUnitListeners.h"
#include "../src/moho/UserFrame.h"
#include "../src/moho/UserWorldInput.h"
#include "../src/moho/MauiEvent.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace worldselect {
struct UIState { ScriptState ui; };
struct ClumpTest : UIState, Native {
    using Native::Native;
    LuaInitGroups groups;
    StrategicLayer foreground{},background{};
    StrategicView strategy{&orders};
    StrategicViewLuaBindings bindings{groups,strategy};
    // Keep the frame receiver's entity index separate from the test's
    // prepopulated unit table. Both use the same console view.
    UserOrderContext events{driver,db,view};
    std::unique_ptr<UserFrameReceiver> frames;
    std::unique_ptr<StrategicUnitListeners> listeners;
    bool dispatched=false;

    void CheckLinks(bool active) {
        for (auto* channel:{&frames->UnitCreated(),&frames->UnitRemoved()}) {
            auto* first=channel->First();
            CheckClump(bool(first)==active);
            if (first) CheckClump(!channel->Next(*first));
        }
    }

    U refreshes=0;
    void Init(U i) {
        dispatched=(i&1)!=0;
        events.rules=orders.rules;
        frames=std::make_unique<UserFrameReceiver>(events,16,16);
        listeners=std::make_unique<StrategicUnitListeners>(strategy);
        {
            WorldOrderServices services;
            UserWorldInput input(world,services,units[0]);
            listeners->Attach(input);
            listeners->Attach(input);
            CheckLinks(true);
            listeners->Detach(input);
            CheckLinks(false);
            if (dispatched) listeners->Attach(input);
        }
        if (!dispatched) listeners->Attach(*frames);
        CheckLinks(true);
        auto* L=ui.Get();
        view.lua=L;
        view.army=0;
        groups.user.Apply(L);
        CheckClump(!ui.Run("a={};b={};c={}","@test"));
        army.mPersonality=Personality(i);
        for (U j=0;j<3;++j) {
            auto& u=units[j];
            u.mBlueprint=static_cast<REntityBlueprint*>(orders.rules->AtOrdinal(Category(i,j)));
            u.mBeingBuilt=(i>>(j+2))&1;
            u.mDead=(i>>(j+5))&1;
            if (i%11==10 && !j) u.mId.value|=1u<<20;
            if (j!=2) u.mBuilder.Set(units+2);
            lua_getglobal(L,j==0?"a":j==1?"b":"c");
            CheckClump(u.Attach(LuaObject(L,-1)));
            lua_settop(L,0);
            Show(strategy.Eligible(u));
        }
        orders.allowEndMode=[](bool endMode){Show(5000+endMode);return false;};
        strategy.onChange=[&](StrategicView::Change event,const StrategicClump& clump) {
            switch (event) {
            case StrategicView::Change::Create: Show(1000+clump.id);break;
            case StrategicView::Change::Count: Show(2000+clump.id);Show(clump.ReadyCount());break;
            case StrategicView::Change::Destroy: Show(3000+clump.id);break;
            case StrategicView::Change::Visibility: break;
            case StrategicView::Change::Refresh: ++refreshes;break;
            case StrategicView::Change::Highlight: Show(6000+clump.id);Show(21);break;
            case StrategicView::Change::Unhighlight: Show(6000+clump.id);Show(23);break;
            }
        };
        strategy.onHide=[&](StrategicLayer& layer){ Show(&layer==&foreground?4010:4020); };
        foreground={bool(i&1),bool(i&2)};
        background={bool(i&4),bool(i&8)};
        strategy.fading=true;
        strategy.showClumps=!(i%2);
    }
    void Enable(U i) {
        CheckClump(!ui.Run("UIEnableStrategicView(true); UIIssuedCommand{}","@test"));
        Summary();
        strategy.foreground=&foreground;
        strategy.background=&background;
        CheckClump(!ui.Run("UIEnableStrategicView(true)","@test"));
        if (i%4==2) strategy.HideBackground();
        if (i%8==7) CheckClump(!ui.Run("UIEnableStrategicView(false)","@test"));
    }
    void Issue(U mask) { CheckClump(!ui.Run(issued[mask],"@test")); }
    void Created(U index) {
        if (dispatched) frames->UnitCreated().Notify(units+index);
        else strategy.Created(units[index]);
    }
    void Expire(U index) { WEAK_InvalidateAll(static_cast<UserEntity&>(units[index]).mWeakHead); }
    void Remove(U index) {
        if (dispatched) frames->UnitRemoved().Notify(units+index);
        else strategy.Removed(units[index]);
    }
    void Summary() {
        Show(strategy.Active()+2*strategy.Requested()+4*strategy.fading+
             8*foreground.visible+16*background.visible);
        Show(strategy.Clumps().size());
        for (auto& g:strategy.Clumps()) {
            Show(g.id);Show(g.builder!=nullptr);Show(g.visible);
            Show(g.ReadyCount());Show(g.units.size());
            for (auto& u:units) Show(g.Contains(u));
            for (auto& other:strategy.Clumps()) {
                Show(g.Matches(other.units,false));Show(g.Matches(other.units,true));
            }
        }
        CheckClump(!lua_gettop(ui.Get()));
    }
    void ReportPick() {
        auto selected=orders.Selected();
        U mask=0;
        for (U j=0;j<3;++j) mask|=U(selected.count(units+j))<<j;
        Show(mask);
        for (const auto& group:strategy.Clumps()) {
            Show(group.AllReadySelected(selected));
            Show(group.highlighted);
        }
    }
    void Pick(U i) {
        const auto& groups=strategy.Clumps();
        if (groups.empty()) return;
        bool gamepad=(i&1)!=0;
        U first=groups.front().id,last=groups.back().id;
        ReportPick();
        strategy.Select(first,false,gamepad);ReportPick();
        strategy.Select(last,true,gamepad);ReportPick();
        strategy.UpdateHighlights(orders.Selected(),!gamepad);ReportPick();
        strategy.Deselect(first,gamepad);ReportPick();
        strategy.UpdateHighlights(orders.Selected(),gamepad);ReportPick();
        strategy.Select(999,true,gamepad);ReportPick();
        strategy.Select(999,false,gamepad);ReportPick();
        U j=0;
        for (auto& item:groups) {
            auto next=Place(i,j++);
            auto* g=strategy.Find(item.id);
            g->screenX=next.x;g->screenY=next.y;g->visible=next.visible;g->hover=next.hover;
        }
        for (int x:{0,20,61,710,805}) {
            auto* nearest=strategy.Nearest(x,x>650?600:x==61?80:0);
            Show(nearest?nearest->id:0);
        }
        strategy.SelectVisible(800,600,gamepad);ReportPick();
        refreshes=0;
        strategy.ClearHover();
        strategy.ClearHover();
        Show(refreshes);
        for (auto& g:groups) Show(g.hover);
        MauiEvent event;
        event.modifiers=(i&2)?1:0;
        U polls=0;
        Show(strategy.HandleClick(first,event,gamepad,[&]()->std::optional<unsigned char> {
            return static_cast<unsigned char>(++polls==1?255-Trigger(i):Trigger(i));
        }));
        Show(polls);ReportPick();
    }
    void End() {
        if (!dispatched) listeners->Detach();
        listeners.reset();
        CheckLinks(false);
        strategy.Enable(false);
        strategy.HideBackground();
        Summary();
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::strategicUnits);
    catalog.Publish();
    worldselect::CheckStrategy<worldselect::ClumpTest>(catalog.rules.get(),argc>1?std::atoi(argv[1]):1024);
}
