#include "../src/moho/HudTop.h"
#include "../src/moho/ObjectiveHud.h"
#include "../src/moho/UISceneConsole.h"
#include "../src/moho/UserWorldInput.h"
#include "../src/moho/UserResearch.h"
#include "../src/moho/STIMap.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "uiscene_fixture.h"
#include "mauicontrol_native.h"
#include "hudtopsample_fixture.h"

namespace hudtopsample {
using namespace Moho;
using namespace Moho::ui;
struct Native {
    maui64::State vm;
    uiscene::Memory io;
    SceneDisplay display;
    SceneRuntime runtime{io,display};
    Scene scene;
    Element items[Count];
    ObjectiveHud objectives;
    WorldController input;
    std::unique_ptr<CMauiControl> mini;
    HudControllerHost hud{runtime};
    HudTopHost host{hud};
    std::unique_ptr<HudTop> top;
    STIMap terrain{width,height};
    UserCommandDB commands{0};
    UserUnit units[2];
    UserArmy army;
    Trial plan{};
    Native() {
        vm.Run("root={} function fill(e) e.ui_strings={x360_warning={network_lost='lost'}} "
               "e.ui_colors={units_maxed_out='ffe04022'} end");
        SceneScriptHost scripts;
        scripts.state=vm.vm.Get();
        scripts.loadFonts=[]{};
        scripts.script=[](lua_State* L,const char*,const LuaReference* env){
            lua_getglobal(L,"fill");
            Check(env->Push());
            Check(!lua_pcall(L,1,0,0));
            return true;
        };
        runtime.scripts.Initialize(scripts);
        Check(runtime.scripts.Color("units_maxed_out")==unitsColor);
        mini=std::make_unique<CMauiControl>(vm.Global("root"));
        host.objectives=&objectives;
        for (auto& unit:units) unit.mQueue=std::make_unique<UserCommandQueue>(unit,commands);
        // Use the monotonic counter's lower bound to reproduce exact sample
        // boundaries without a wall-clock delay in this isolated runner.
        gpg::time::gFrequency=1024;
        gpg::time::gSecondsPerTick=1.f/1024;
        gpg::time::gLastTicks=std::int64_t(1)<<60;
    }
    void Begin(Trial t) {
        plan=t;
        runtime.textures.ClearPending();
        scene=Scene{};
        for (U i=0;i<Count;++i) {
            auto& item=items[i];
            item.name=names[i];
            item.visible=i!=Info && i!=Back;
            item.style.color=original;
            item.style.text.clear();
            item.style.textures[0].clear();
            if (t.Present(i)) scene.AddLayer(item);
        }
        auto frame=t.Frame();
        auto& group=items[Group];
        group.rect={frame.x0,frame.y0,frame.x1,frame.y1};
        group.mUnknown18=0x23232323;group.mUnknown1C=0x456789ab;group.rotation=1.75f;
        auto& map=items[Map];
        map.rect={};map.rotation=0;map.mUnknown18=map.mUnknown1C=0;
        map.style.uv={0,0,1,1};
        items[Bar].style.fill=0;
        mini->SetHidden(t.HiddenMap());
        hud.controller=t.Pad();hud.replayMode=t.Replay();
        army.SetIdleEngineer(units[0],t.Engineer());army.SetIdleFactory(units[1],t.Factory());
        for (int j=0;j<2;++j) {
            units[j].mUnitVariable.mFlags68[2]=j==0?!t.IdleFirst():t.IdleFirst();
            if (t.Unit()) army.AddQuickSelect(units+j);
        }
        top=std::make_unique<HudTop>(host);
        top->Update({});
        top->NetworkLost();
        top->SetMini(t.Pad()?nullptr:mini.get());
        top->Attach(scene);
        if (t.Message()) top->Message(t.Notice());
    }
    void Advance(int step,int delta) {
        if (step==1 && plan.n%2==0) top->NetworkLost();
        auto r=plan.Area(step);
        Check(terrain.SetPlayableArea({r.x0,r.y0,r.x1,r.y1}));
        mini->SetHidden(plan.HiddenMap() && step<2);
        U n=plan.n+U(step);
        input.firstBlock=n%2;input.secondActive=n%5<3;input.secondBlock=n%3!=1;
        input.thirdBlock=n%4<2;
        objectives.added=n%7<3;
        auto& values=army.mVariable;
        for (U i=0;i<5;++i) values.mEconomy.mValues[i/3][i%3]=plan.Value(i,step);
        values.mValues17C[2]=plan.Value(5,step);values.mValues17C[3]=plan.Value(6,step);
        gpg::time::gLastTicks+=delta;
        top->Update({&terrain,plan.HasArmy()?&army:nullptr,&input,plan.Tick(step),plan.Fraction(step),n%3==0});
    }
    void Inspect() {
        U flags=0,colors[Count]{};
        std::string labels[Count];
        for (U i=0;i<Count;++i) {
            flags|=U(items[i].visible)<<i;
            colors[i]=items[i].style.color;
            labels[i]=(i==Idle || i==Obj)?items[i].style.textures[0]:items[i].style.text;
        }
        auto& map=items[Map];
        auto rect=map.rect;
        auto uv=map.style.uv;
        U words[]{U(rect.x0),U(rect.x1),U(rect.y0),U(rect.y1),map.mUnknown18,map.mUnknown1C,Bits(map.rotation)};
        U sample[]{Bits(uv.x0),Bits(uv.y0),Bits(uv.x1),Bits(uv.y1)};
        Print(flags,words,sample,Bits(items[Bar].style.fill),labels,colors);
    }
    void End() {
        top.reset();
        for (auto& unit:units) army.RemoveQuickSelect(&unit);
    }
};
} // namespace hudtopsample

int main(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    return hudtopsample::Run<hudtopsample::Native>(argc,argv);
}
