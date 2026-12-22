#include "skirmishoptionlist_fixture.h"
#include "../src/moho/SkirmishMenu.h"
#include "../src/moho/MauiEvent.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace skirmishoptionlist {
using namespace Moho;
struct Native {
    ScriptState vm;
    std::shared_ptr<GameSessionManager> session;
    ui::Scene scene;
    ui::Element items[Count],mic[8];
    ui::ListBox::Font font;
    SkirmishMenuHost host;
    SkirmishMenu lobby{host};
    Native() {
        Check(!vm.Run(script,"@optionlist"));
        Check(!vm.Run(("build("+std::to_string(trial.i)+")").c_str(),"@build"));
        GSMGameData game;
        game.mUnitCap=500;
        session=trial.Host()?GameSessionManager::Create(game,19):GameSessionManager::Create();
        if (!trial.Host()) {
            GSMPlayerData local;
            local.mUnknown10=19;
            session->NotifyJoin(true,0,game,local);
        }
        host.lua=vm.Get();
        host.session=session.get();
        host.viewWidth=trial.Width();
        host.viewHeight=trial.Height();
        host.applyOptions=[](GSMGameData& data,bool initial) {
            Apply(initial,data.mUnitCap);
            data.mUnitCap=768;
        };
        host.displayOptions=[](const GSMGameData& data) { Display(data.mUnitCap); };
        lobby.menu=&scene;
        for (U j=0;j<8;++j) {
            mic[j].name="p"+std::to_string(j+1)+"_micon";
            scene.AddLayer(mic[j]);
        }
        for (U j=0;j<Count;++j) {
            auto& e=items[j];
            e.name=names[j];
            e.visible=j!=List || trial.Visible();
            e.kind=j==List && trial.ListSource()?ui::Kind::List:ui::Kind::Button;
            if (j!=List || trial.HasList()) scene.AddLayer(e);
        }
        items[Label].rect={trial.Left(),23,trial.Left()+100,53};
        items[List].rect={18,16,198,156};
        items[List].userData=2;
        font.height=trial.Font();
        font.externalLeading=trial.Leading();
        lobby.optionList.font=&font;
        lobby.optionList.Append("stale");
        lobby.optionList.first=3;
        lobby.optionList.selected=5;
        lobby.LoadOptions();
    }
    void LookupOption() {
        auto* option=lobby.FindOption(trial.Option());
        Lookup(option?int(option-lobby.options.data()):-1,lobby.OptionKey(trial.Index()).c_str());
    }
    void Values() {
        for (auto& row:lobby.options) Value(row.selected);
        Check(!lua_gettop(vm.Get()));
    }
    void Act(SkirmishAction action,Id source,int key) {
        MauiEvent event;
        event.keyCode=key;
        bool result=lobby.Dispatch(action,items[source],event,trial.Argument());
        auto& list=items[List];
        auto r=list.rect;
        State(result,list.visible,items[Other].visible,list.userData,lobby.optionList.selected,
              lobby.optionList.first,r.x0,r.y0,r.x1,r.y1);
        for (auto& item:lobby.optionList.items) Choice(item.c_str());
        Values();
    }
    void Show() { Act(SkirmishAction::ShowGameOption,Label,trial.Key()); }
    void Select() {
        lobby.optionList.selected=trial.Selected();
        Act(SkirmishAction::GameOptionSelect,List,trial.SelectKey());
    }
    void Cycle(bool next) { lobby.CycleOption(trial.Option(),next);Values(); }
};
} // namespace skirmishoptionlist
int main(int argc,char** argv) {
    return skirmishoptionlist::Run<skirmishoptionlist::Native>(argc,argv);
}
