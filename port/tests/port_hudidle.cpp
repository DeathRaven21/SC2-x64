#include "worldview_native.h"
#include "../src/moho/HudIdleBuilders.h"
#include "../src/moho/UserResearch.h"
#include "../src/moho/UISceneConsole.h"
#include "../src/moho/UserWorldInput.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "uiscene_fixture.h"
#include "hudidle_fixture.h"

namespace hudidle {
using namespace Moho;
using namespace Moho::ui;
struct Native {
    Trial t;
    RRuleGameRules* rules;
    UserCommandDB commands{0};
    UserUnit units[Units];
    UserArmy army;
    uiscene::Memory io;
    SceneDisplay display;
    SceneRuntime runtime{io,display};
    HudControllerHost hud{runtime};
    HudIdleHost host{hud};
    Element widgets[Count];
    Scene scene;
    bool removed=false;
    HudIdleBuilders builders{host};
    Native(RRuleGameRules* catalog,Trial trial):t(trial),rules(catalog) {}
    static U Selection(const UserSelection& set) {
        Check(set.size()==1);return set.begin()->second.Get()->mId.value;
    }
    struct Camera : WorldCamera {
        float Distance() const override {return 54.5f;}
        void Orbit(float,float) override {}
        void Adjust(float) override {}
        void Pan(float,float) override {}
        void Reset() override {}
        void SetPointer(float,float) override {}
        void Zoom(float) override {}
        void SetStickStrength(float) override {}
        void CapturePointer(bool) override {}
        void FocusSelection(const UserSelection& set,bool track,float range,float seconds) override {
            Check(!track && range==Distance() && seconds==0);
            std::printf("F%u",Selection(set));
        }
    } camera;
    void Start() {
        if (t.Attach() && !t.Controller() && !t.Hidden()) host=HudIdleHost{};
        host.load=[this](const char* key,const char* name) {
            Check(!std::strcmp(key,"pc_hud_idle_builders") && !std::strcmp(name,"hud_idle_builders"));
            return &scene;
        };
        host.remove=[this](const char* name) {
            Check(!std::strcmp(name,"pc_hud_idle_builders") && runtime.actions.Size()==0);
            removed=true;
        };
        host.transitions.hide=[](Scene&){std::printf("-");};
        host.transitions.show=[](Scene&){std::printf("+");};
        host.focus=[](const UserSelection& set){std::printf("F%u",Selection(set));};
        host.submit=[](const UserSelection& set,bool stop) {
            Check(stop);std::printf("S%u ",Selection(set));
        };
        hud.controller=t.Controller();hud.hidden=t.Hidden();
        scene.visible=t.Visible();scene.active=t.Active();
        for (U i=0;i<Count;++i) {
            auto& w=widgets[i];
            w.name=names[i];w.visible=w.enabled=true;w.kind=Kind::Group;
            scene.AddLayer(w);
        }
        for (U i=0;i<Units;++i) {
            auto& unit=units[i];
            auto* bp=static_cast<RUnitBlueprint*>(rules->AtOrdinal(t.Ordinal(i)));
            unit.mId={i};unit.mBlueprint=bp;unit.mUnitVariable.mAttributes.mBlueprint=bp;
            army.SetIdleEngineer(unit,t.Engineer(i));army.SetIdleFactory(unit,t.Factory(i));
            if (i==2) army.SetIdleExperimental(unit,true);
        }
        auto& unit=units[0];
        unit.mQueue=std::make_unique<UserCommandQueue>(unit,commands);
        if (t.Busy()) {
            SSTICommandConstantData data;
            data.mId=37;data.mBlueprint=static_cast<REntityBlueprint*>(rules->AtOrdinal(0));
            unit.mQueue->Add(commands.Create(data,true,1),3);
        }
        if (t.Commander()) army.AddQuickSelect(&unit);
        unit.mDead=t.Dead();
        if (t.Attach()) builders.Attach(scene);
        else Check(builders.Initialize());
        Check(builders.Requested());
        if (!host.hud) { Check(builders.Panel()==&scene && !runtime.actions.Size());return; }
        Check(hud.idle.requested);
        if (t.Controller()) Check(!builders.Panel() && !runtime.actions.Size());
        else Check(runtime.actions.Size()==1 && builders.Panel()==&scene && hud.idle.scene==&scene);
    }
    void CheckEngineerCycle() {
        Start();
        // Make the lower entity ID occupy the higher address.
        std::swap(units[1].mId,units[2].mId);
        army.SetIdleEngineer(units[2],true);
        host.transitions={};
        U focused=0,submitted=0;
        host.focus=[&](const UserSelection& set) { focused=Selection(set); };
        host.submit=[&](const UserSelection& set,bool stop) {
            Check(stop);
            submitted=Selection(set);
        };
        builders.Update(&army,rules,false);
        for (U id:{1u,2u,1u}) {
            focused=submitted=0;
            builders.Invoke(widgets[1],nullptr);
            Check(focused==id && submitted==id);
        }
        Shutdown();
    }
    void Update(U frame) {
        units[0].mUnitVariable.mFlags68[2]=t.Idle()==bool(frame);
        army.mVariable.mFaction=t.Faction(frame);
        builders.Update(t.Missing() || t.Observer()?nullptr:&army,rules,t.Blocked(frame));
        std::printf("V%u%u ",U(scene.visible),U(builders.Requested()));
        if (t.Controller() || t.Missing() || t.Observer()) return;
        for (U i=0;i<6;++i) {
            auto k=3*i;
            std::printf("%u%u:%s:%x:%x:",U(widgets[k].visible),U(Enabled(i)),widgets[k].style.text.c_str(),
                        widgets[k+1].style.color,widgets[k+2].style.color);
            Image(widgets[k+2].style.textures[0]);
            if (i<5) std::printf("%u/%u ",U(builders.Group(i).size()),builders.Next(i));
        }
        std::printf("I%u ",U(widgets[18].visible));
    }
    void Expire() { WEAK_InvalidateAll(units[2].UserEntity::mWeakHead); }
    bool Enabled(U i) { return widgets[3*i+1].enabled; }
    void Click(U i) {
        if (!host.hud) { builders.Invoke(widgets[3*i+1],&camera);return; }
        MauiEvent event{};
        Check(runtime.actions.Dispatch(widgets[3*i+1],event,"GotoBuilder","idle builder callback"));
    }
    void Shutdown() {
        builders.Shutdown();
        Check(!builders.Panel() && !runtime.actions.Size() && !hud.idle.scene);
        Check(removed==(!t.Attach() && !t.Controller()));
        for (U i=0;i<5;++i) Check(builders.Group(i).empty());
        if (t.Commander()) army.RemoveQuickSelect(&units[0]);
    }
};
} // namespace hudidle
int main(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(hudidle::records);
    catalog.Publish();
    hudidle::Native(catalog.rules.get(),hudidle::Trial{1}).CheckEngineerCycle();
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) {
        hudidle::Trial t{unsigned(i)};
        hudidle::Native test(catalog.rules.get(),t);
        hudidle::Exercise(test,t);
    }
}
