#include "../src/moho/ConstructionKeys.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UIScene.h"
#include "constructkeys_fixture.h"
extern "C" {
#include <lua.h>
}

namespace constructkeys {
using namespace Moho;
static void Case(Trial t) {
    ScriptState vm,uiData;
    Check(!vm.Run(t.Init(),"@fixture") && !uiData.Run(t.Init(),"@fixture"));
    ui::Scene panel,hud;
    ui::Element elements[Count],child[Count];
    for (U i=0;i<Count;++i) {
        auto& item=elements[i];
        item.name=Key(i);
        item.visible=t.Shown(i);
        child[i].visible=!t.Shown(i);
        item.children.push_back(child+i);
        item.checked=t.Checked(i);
        item.style.text="seed";
        if (t.Present(i)) (i==Background?hud:panel).AddLayer(item);
    }
    ui::construction::SlotNames ids{};
    for (U i=0;i<10;++i) ids[i]=t.Unit(i);
    std::printf("%u",t.n);
    ui::construction::BuildModeLabels(t.Split()?uiData.Get():vm.Get(),vm.Get(),panel,
                                      t.Hud()?&hud:nullptr,t.Builder()?"builder":nullptr,ids);
    for (U i=0;i<Count;++i) Report(elements[i].visible,child[i].visible,elements[i].style.text.c_str());
    std::puts("");
    Check(!lua_gettop(vm.Get()) && !lua_gettop(uiData.Get()));
    Check(!vm.Run(t.Split()?"assert(trace=='mi',trace)":"assert(trace=='dmi',trace)","@check"));
    Check(!uiData.Run(t.Split()?"assert(trace=='d',trace)":"assert(trace=='',trace)","@check"));
}
} // namespace constructkeys
int main(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<count;++i) constructkeys::Case({unsigned(i)});
}
