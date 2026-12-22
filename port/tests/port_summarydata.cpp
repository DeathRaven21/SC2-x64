#include "CampaignSummary.h"
#include "LuaTable.h"
#include "ObjectiveHud.h"
#include "ScriptState.h"
#include "summarydata_fixture.h"
extern "C" {
#include <lua.h>
}

namespace summarydata {
using namespace Moho;
struct Native {
    ScriptState vm;
    ui::Scene scene;
    ui::Element nodes[count];
    ui::SceneActions actions;
    ui::ObjectiveHud goals;
    CampaignSummaryHost h;
    CampaignSummary summary{h};
    Native() {
        h.actions=&actions;
        h.load=[this](const char*,const char*) { return &scene; };
        h.lua=vm.Get();
        h.objectives=&goals;
        h.text=[](const char* group,const char* key) {
            Check(!std::strcmp(group,"campaign_summary"));
            return lookup(key);
        };
        Check(!vm.Run(setup,"@summary"));
        // An absent argument differs from an explicit nil or function.
        Check(!LuaArgument(h.lua,1).IsPresent());
        lua_pushnil(h.lua);
        lua_getglobal(h.lua,"LOC");
        lua_getglobal(h.lua,"assert");
        lua_pushinteger(h.lua,1);
        lua_pushliteral(h.lua,"x");
        lua_pushboolean(h.lua,0);
        lua_newtable(h.lua);
        for (int i=1;i<=7;++i) Check(LuaArgument(h.lua,i).IsPresent());
        lua_settop(h.lua,0);
    }
    void Test(Trial t) {
        auto* L=h.lua;
        Check(!vm.Run(t.Script(),"@case"));
        lua_getglobal(L,"scenario");
        LuaObject scenario(L,-1);
        lua_pop(L,1);
        h.scenario=&scenario;
        h.controller=t.Pad();
        Check(summary.Initialize());
        summary.Capture();
        auto id=LuaRawField(summary.campaign,"marker");
        int marker=0;
        if (id.State()) { marker=id.PushArgument().ToInteger();LuaPop(L,1); }
        Profile(summary.operation.c_str(),summary.difficulty,summary.noNis,marker);
        goals.items.clear();
        for (int j=0;j<t.Goals();++j) {
            auto& item=goals.items.emplace_back(std::make_unique<ui::Objective>());
            item->title=t.Title(j);item->complete=t.Complete(j);
        }
        scene=ui::Scene{};
        for (int j=0;j<count;++j) {
            auto& node=nodes[j];
            node=ui::Element{};
            node.name=Control(j);
            if (t.Has(j)) scene.AddLayer(node);
            if (j%3) nodes[j-j%3].AddChild(&node);
        }
        summary.scroll=t.Scroll();
        summary.RenderObjectives();
        for (auto& node:nodes) std::printf(" %d%s",node.visible,node.style.text.c_str());
        summary.Shutdown();
        h.scenario=nullptr;
        Check(!lua_gettop(L));
    }
};
} // namespace summarydata

int main(int argc,char** argv) { return summarydata::Run<summarydata::Native>(argc,argv); }
