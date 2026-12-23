#include "worldview_native.h"
#include "../src/moho/HudSelection.h"
#include "../src/moho/UISceneConsole.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "uiscene_fixture.h"
#include "hudselection_fixture.h"

namespace hudselection {
using namespace Moho;
using namespace Moho::ui;
struct Native {
    Trial t;
    RRuleGameRules* rules;
    UserUnit units[24];
    worldselect::Native world;
    uiscene::Memory io;
    SceneDisplay display;
    SceneRuntime runtime{io,display};
    HudControllerHost hud{runtime};
    HudSelectionHost host{hud};
    Element widgets[ControlCount],parent;
    Scene scene;
    bool removed=false;
    SelectionBar bar;
    HudSelection controller{host,bar};
    Native(worldselect::Data& grid,RRuleGameRules* catalog,Trial trial)
        :t(trial),rules(catalog),world(grid,catalog) {}
    void Begin() {
        host.client=&world.orders;
        world.view.army=0;
        host.load=[this](const char* key,const char* name) {
            Verify(!std::strcmp(key,"hud_selection") && !std::strcmp(name,key));return &scene;
        };
        host.remove=[this](const char* name) {
            Verify(!std::strcmp(name,"hud_selection") && runtime.actions.Size()==0);removed=true;
        };
        host.command=[this](const UserUnit& u) {
            U i=u.mId.value;
            return HudUnitCommand{t.Command(i),RResId(t.Ability(i))};
        };
        host.commandIcon=Icon;
        host.sound=[](const char* s){std::printf("%c",std::strstr(s,"deselection")?'-':'+');};
        host.transitions.hide=[](Scene&){std::printf("-");};
        host.transitions.show=[](Scene&){std::printf("+");};
        host.submit=[](const UserSelection& entries,bool stop) {
            Verify(stop);
            U mask=0;
            for (auto& entry:entries) mask|=1u<<entry.first->mId.value;
            std::printf("S%x ",mask);
        };
        hud.controller=t.Controller();hud.hidden=t.Hidden();
        scene.visible=t.Visible();scene.active=t.Active();
        for (U i=0;i<ControlCount;++i) {
            auto& w=widgets[i];
            w.name=Name(i);w.visible=true;
            w.kind=Kind::Group;
            w.rect={L(i),20,R(i),48};
            if (i>=Button && i<Picture) w.selectionIndex=int(i-Button);
            if (i>=Target && i<LeftPC) {
                w.selectionIndex=int(i-Target);
                w.SetParent(&parent);
            }
            scene.AddLayer(w);
        }
        for (U i=0;i<t.Count();++i) {
            auto& unit=units[i];
            auto* bp=static_cast<RUnitBlueprint*>(rules->AtOrdinal(t.Ordinal(i)));
            unit.mId={i};unit.mBlueprint=bp;
            unit.mUnitVariable.mAttributes.mBlueprint=bp;
            world.view.selected.try_emplace(i,&unit);
        }
        if (t.Attach()) controller.Attach(scene);
        else Verify(controller.Initialize());
        Verify(runtime.actions.Size()==5 && controller.Panel()==&scene && hud.selection.scene==&scene);
    }
    void Refresh() {
        if (t.n%2) controller.Refresh(world.orders.Selected());
        else controller.Refresh();
    }
    void Start() { controller.StartNavigation(); }
    void Move(bool right) { controller.Move(right); }
    void Hover() {
        MauiEvent event{};
        auto& source=widgets[Target];
        Verify(runtime.actions.Dispatch(source,event,actions[3],"selection hover"));
        auto* unit=controller.Tooltip();
        std::printf("T%u ",unit?unit->mId.value+1:0);
        Verify(runtime.actions.Dispatch(source,event,actions[4],"selection tooltip leave"));
        Verify(!controller.Tooltip());
        if (t.Count()) {
            controller.SetTooltip(units);Verify(controller.Tooltip()==units);
            controller.SetTooltip(nullptr);
        }
        controller.SetFirst(controller.First());controller.Select(controller.Selected());
    }
    void Finish() {
        if (t.n%2) controller.Confirm();
        else controller.StopNavigation();
    }
    void PC() {
        auto click=[this](U action,U index,bool secondary) {
            // Also replay clicks through the stock painter's hit-test path.
            if (t.n/90%2 && action<=2) {
                if (action<2) {
                    auto& arrow=widgets[action?RightPC:LeftPC];
                    auto hit=bar.Hit(arrow.rect.x0+1,arrow.rect.y0+1);
                    Verify(hit.control==&arrow && controller.Activate(hit,secondary));
                } else {
                    auto hit=bar.Slots()[index];
                    Verify(controller.Activate(hit,secondary)==bool(hit.control));
                }
                return;
            }
            MauiEvent event{};event.keyCode=secondary?3:0;
            Verify(runtime.actions.Dispatch(widgets[Button+index],event,actions[action],"selection action"));
        };
        std::printf("pc%u ",U(scene.visible));
        if (!scene.visible) return;
        for (U i=0;i<t.n%8 && widgets[RightPC].visible;++i) click(1,0,false);
        if (t.n%3!=2 && widgets[LeftPC].visible) click(0,0,false);
        std::printf("%u %u%u ",bar.Offset(),U(widgets[LeftPC].visible),U(widgets[RightPC].visible));
        for (U j=0;j<10;++j) {
            Image(widgets[Picture+j].style.textures[0]);Image(widgets[Number+j].style.text);
        }
        U index=(t.n/9)%10;
        click(3,index,false);
        auto* unit=controller.Tooltip();
        std::printf("T%u ",unit?unit->mId.value+1:0);
        click(4,index,false);
        click(2,index,t.n%2);
    }
    void Report() {
        std::printf("[%u%u%u%u%u:%u,%u,%u,%d,%d",U(scene.visible),U(hud.selection.requested),
            U(runtime.ticks.navigation),U(controller.Navigating()),U(widgets[Nav].visible),
            bar.GroupCount(),controller.Selected(),controller.First(),controller.NavigationInset(),
            widgets[Right].rect.x0);
        for (U i=0;i<6;++i) {
            U mask=0;for (U j=0;j<10;++j) mask|=U(widgets[i*10+j].visible)<<j;
            std::printf(" %x",mask);
            for (U j:{4,6,7,8,9}) {
                auto& s=widgets[i*10+j].style;
                Image(j<8?s.textures[0]:s.text);
            }
        }
        std::printf("] ");
    }
    void End() {
        controller.Shutdown();
        Verify(removed!=t.Attach() && !controller.Panel() && !runtime.actions.Size() && !bar.GroupCount());
    }
};
} // namespace hudselection

int main(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::BarRecords().c_str());
    catalog.Publish();
    worldselect::Data grid;
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) {
        hudselection::Trial t{unsigned(i)};
        hudselection::Native test(grid,catalog.rules.get(),t);
        hudselection::Exercise(test,t);
    }
}
