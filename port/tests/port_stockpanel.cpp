#include "stock_frame_view.h"
#include "stock_build_input.h"
#include "stock_cursor.h"
#include "../src/moho/UnitOverlay.h"
#include "../src/moho/UserPanel.h"

namespace stockframe {
CD3DDeviceResources* device=nullptr;
gal::DeviceD3D9* renderer=nullptr;

// The keyboard hints still come from buildmode and buildmodedata. No PC
// buttons, tab controller or mouse gestures are supplied by this fixture.
constexpr const char* setup=R"lua(
local function loadmodule(name)
    name=string.lower(name)
    if name=='/lua/ui/game/tabs.lua' then return {} end
    if name=='/lua/ui/game/buildmodedata.lua' then
        local content=setmetatable({},{__index=_G})
        doscript(name,content)
        return content
    end
    return import(name)
end
local hints=setmetatable({import=loadmodule},{__index=_G})
doscript('/lua/ui/game/buildmode.lua',hints)
function checkPanel(unit,id,blueprint)
    local selected=GetSelectedUnits()
    assert(#selected==1 and selected[1]==unit)
    local actor=selected[1]
    assert(actor:GetEntityId()==id and actor:GetUnitId()==blueprint)
    local bp=actor:GetBlueprint()
    assert(bp.BlueprintId==blueprint and bp==GetUnitBlueprintByName(blueprint))
    assert(actor:GetArmy()==1 and not actor:IsDead())
    assert(actor:GetHealth()>0 and actor:GetHealth()<=actor:GetMaxHealth())
    assert(actor:GetBuildRate()>0 and actor:GetRepairRate()>=0)
    assert(actor:GetMissileInfo().nukeSiloBuildCount==0)
    local actions,toggles,canBuild=GetUnitCommandData(selected)
    assert(#actions>0 and toggles)
    local keys=hints.GetUnitKeys(bp.BlueprintId,1)
    assert(keys.uub0702=='E')
    local matches=EntityCategoryFilterDown(canBuild,{'uub0702',blueprint})
    assert(#matches==1 and matches[1]=='uub0702')
    assert(GetUnitBlueprintByName(matches[1]).BlueprintId==matches[1])
    assert(actor:IsInCategory('COMMAND')==(actor==commander))
    assert(EntityCategoryContains(categories.COMMAND,actor)==(actor==commander))
    local leaders=EntityCategoryFilterDown(categories.COMMAND,{commander,engineer})
    assert(#leaders==1 and leaders[1]==commander)
end
)lua";

void Check(stockworld::Session& s) {
    View v(s,*renderer,*device);
    draw::UnitOverlay overlay(v.library);
    auto* commander=s.receiver.FindUnit({0});
    auto* engineer=s.receiver.FindUnit({1});
    Require(commander && engineer,"missing commander or engineer");
    stockskirmish::Script(s.L,"commander.name='Commander'; engineer.name='Engineer'");
    UserPanel panel(s.L,s.orders);
    stockskirmish::Script(s.L,setup);
    {
        MauiCursorUI pointer(*device,overlay);
        if (!pointer.Attach(s.widget,s.input,s.world,s.services,s.cursorState,stockcursor::setup,&s.orders))
            throw std::runtime_error(pointer.Error());
        panel.AttachUnits();
        s.Select(*commander);
        stockskirmish::Script(s.L,"checkPanel(commander,'0','uul0001')");
        s.Select(*engineer);
        stockskirmish::Script(s.L,"checkPanel(engineer,'1','uul0002')");
        Require(!lua_gettop(s.L),"command panel evaluation left values on the stack");
    }
    // A removed viewport cannot invalidate the player bindings.
    stockskirmish::Script(s.L,"checkPanel(engineer,'1','uul0002');assert(commander.name=='Commander' and engineer.name=='Engineer')");
    int products=0;
    for (auto& [id,entry]:s.orders.entities) {
        auto* u=dynamic_cast<UserUnit*>(entry);
        if (!u || !u->mBlueprint || u->mBlueprint->mBlueprintId!="uub0702") continue;
        Require(u->Table().Push(),"missing new facility table");
        lua_setglobal(s.L,"facility");
        stockskirmish::Script(s.L,"assert(not facility:IsDead() and facility:GetBlueprint()==GetUnitBlueprintByName('uub0702'))");
        ++products;
    }
    Require(products>=2,"missing power generators");
    std::printf("player panel power E commander 0 engineer 1 complete %d\n",products);
}

void Observe(Sim& sim,freshproduction::LocalClient& client) {
    stockbuild::WithSession(sim,client,Check);
}
} // namespace stockframe

int main(int argc,char** argv) {
    using namespace stockframe;
    if (argc!=3) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Display display;
        renderer=&display.Open();
        UserUnit::RegisterReflection();
        CDiskWatchHost watch;
        D3DResourceCalls calls;
        calls.watch=&watch;
        calls.resources=&ResourceManager::Get();
        calls.read=DISK_CopyFile;
        CD3DDeviceResources resources(calls);
        device=&resources;
        return stockskirmish::Run(false,Observe,argv[1],argv[2],device);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Stock panel check failed at %s\n",e.what());
        return 1;
    }
}
