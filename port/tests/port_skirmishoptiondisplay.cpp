#include "skirmishoptiondisplay_fixture.h"
#include "../src/moho/SkirmishMenu.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace skirmishoptiondisplay {
using namespace Moho;
struct Native {
    ScriptState vm;
    ui::Scene scene;
    ui::Element items[Count],mic[8];
    ui::ListBox::Font font;
    SkirmishMenuHost host;
    SkirmishMenu lobby{host};
    SkirmishSetup::Map map;
    Native() {
        Check(!vm.Run(script,"@options"));
        Check(!vm.Run(trial.Build().c_str(),"@build"));
        host.lua=vm.Get();
        host.controller=trial.Controller();
        host.localize=Localize;
        host.displayMap=[&] { Preview(lobby.name.c_str()); };
        lobby.menu=&scene;
        for (U j=0;j<8;++j) {
            mic[j].name="p"+std::to_string(j+1)+"_micon";
            scene.AddLayer(mic[j]);
        }
        for (U j=0;j<Count;++j) {
            auto& item=items[j];
            item.name=Name(j);
            item.style.text="old";
            if (trial.Has(j)) scene.AddLayer(item);
        }
        auto& list=lobby.mapList;
        list.element=&items[MapList];
        list.element->rect={10,10,140,int(trial.Height()+10)};
        font.height=13.5f;
        font.externalLeading=2.5f;
        list.font=&font;
        for (U j=0;j<11;++j) list.Append(trial.Title(j).c_str());
        list.selected=-1;
        list.first=trial.FirstRow();
        map.name=trial.Row()>10?"Missing":trial.Title(trial.Row());
        if (trial.Map()) lobby.map=&map;
        lobby.LoadOptions();
        lobby.name="map_before";
    }
    void Copy(U row) {
        auto& source=lobby.options.at(row);
        auto copied=source;
        Check(copied.values.data()!=source.values.data());
        Value(copied.index); Value(copied.initial); Value(copied.selected);
        Label(copied.label); Label(copied.help); Label(copied.key); Label(copied.pref);
        Label(copied.controllerOverride);
        for (auto& item:copied.values) {
            Label(item.key); Label(item.name); Label(item.help);
        }
        copied.values.front().name="changed";
        Check(source.values.front().name!="changed");
    }
    void Display() {
        GSMGameData game;
        game.mVictory=trial.Victory();
        game.mUnitCap=trial.UnitCap();
        game.mSpawn=trial.Spawn();
        game.mUnknown138=trial.Delay();
        game.mUnknown100=trial.Fog();
        game.mUnknownD8=trial.Speed();
        game.mUnknownDC=trial.Enabled(6);
        game.mUnknownD0=trial.Enabled(7);
        game.mUnknown154=trial.Enabled(8);
        game.mUnknown11C=trial.Prebuilt();
        lobby.DisplayOptions(game);
        State(lobby.mapList.selected,lobby.mapList.first,lobby.name.c_str());
        for (auto& option:lobby.options) Value(option.selected);
        for (U j=First;j<MapList;++j) Label(items[j].style.text);
        Check(!lua_gettop(vm.Get()));
    }
};
} // namespace skirmishoptiondisplay
int main(int argc,char** argv) {
    return skirmishoptiondisplay::Run<skirmishoptiondisplay::Native>(argc,argv);
}
