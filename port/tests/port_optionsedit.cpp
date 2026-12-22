#include "optionsedit_fixture.h"
#include "../src/moho/OptionsMenu.h"
#include "../src/moho/MauiEvent.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace optionsedit {
using namespace Moho;
struct Native {
    ScriptState vm;
    OptionsMenuHost host;
    OptionsMenu menu{host};
    ui::Scene page;
    ui::Element widgets[Count];
    int states[Count]{};
    Native() {
        Check(!vm.Run(script,"@setup"));
        host.lua=vm.Get();
        host.selectionSound=Cue;
        host.refresh=[&](ui::Element& e) { Refresh(int(&e-widgets)); };
        host.highlight=[&](ui::Element& e,int n) {
            int& state=states[&e-widgets];
            bool changed=state!=n;
            state=n;
            return changed;
        };
        host.localize=Lookup;
        menu.menu=menu.page=&page;
        for (int j=0;j<Count;++j) {
            widgets[j].name=names[j];
            widgets[j].selectionIndex=j;
            page.AddLayer(widgets[j]);
        }
        widgets[Lock].parent=widgets+Owner;
        widgets[List].userData=3;
        for (int j=0;j<count;++j) {
            auto& v=menu.values.emplace_back();
            v.key=keys[j];
            v.group=groups[j];
            v.type=OptionsMenu::Type(types[j]);
            v.tooltip=tips[j];
            v.minimum=-18;v.maximum=72;
            v.defaultIndex=(j+1)%3;
            v.defaultNumber=11;
            if (j<5) {
                auto* e=widgets+Flag+j;
                e->userData=j;
                if (j==1) v.bar=e;
                else v.label=e;
            }
            lua_getglobal(vm.Get(),j==4?"absent":"update");
            v.update=LuaObject(vm.Get(),-1);
            lua_pop(vm.Get(),1);
            if (j!=1) for (int k=0;k<3;++k)
                v.choices.push_back({labels[k],strings[k],numbers[k],k!=0});
        }
    }
    void Start() {
        Check(!vm.Run("result=''","@reset"));
        host.controller=trial.Controller();
        host.fullscreen=trial.Fullscreen();
        menu.selected=widgets+trial.Selected();
        for (int j=0;j<Count;++j) {
            states[j]=trial.State(j);
            widgets[j].style.text="initial";
            widgets[j].enabled=true;
            widgets[j].visible=true;
        }
        for (int j=0;j<count;++j) {
            auto& v=menu.values[j];
            v.index=trial.Index(j);
            v.number=trial.Number(j);
            v.changed=false;
            v.pending=trial.Pending(j);
            v.increment=trial.Step();
        }
    }
    void Display() { menu.DisplayValues(); }
    void Mark(const char* key) { menu.MarkChanged(key); }
    void SelectNumber(int n,bool silent) { menu.SelectNumber("level",n,silent); }
    void Select(int j) { menu.SelectRow(&widgets[j]); }
    void Cycle(int row,bool previous) { menu.CycleRow(row,previous); }
    void Drag(float fill) { widgets[Bar].style.fill=fill;menu.ReadSlider(names[Bar]); }
    void Dispatch(Action action,const char* arg,int index) {
        menu.ListFor(widgets[List]).selected=index;
        MauiEvent event;
        event.keyCode=trial.KeyCode();
        constexpr OptionsAction actions[]{OptionsAction::Reset,OptionsAction::DropDown,
            OptionsAction::Decrement,OptionsAction::Increment,OptionsAction::Release};
        Check(menu.Dispatch(actions[action],event,widgets+List,arg));
    }
    void Dump() {
        Check(!lua_gettop(vm.Get()));
        std::printf(" |%d %08x",int(menu.selected-widgets),floats::Bits(widgets[Bar].style.fill));
        for (int j=0;j<Flag;++j) std::printf("%d",states[j]);
        std::printf(" %d%d",int(widgets[Tip].visible),int(widgets[Owner].enabled));
        for (int j:{Flag,Number,Text,Lock,Tip}) std::printf(" %s",widgets[j].style.text.c_str());
        for (auto& v:menu.values) Field(v.index,v.number,v.changed,v.pending);
    }
    void Result() {
        lua_getglobal(vm.Get(),"result");
        std::printf(" %s",lua_tostring(vm.Get(),-1));
        lua_pop(vm.Get(),1);
    }
};
} // namespace optionsedit
int main(int argc,char** argv) { return optionsedit::Run<optionsedit::Native>(argc,argv); }
