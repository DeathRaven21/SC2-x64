#pragma once
#include "stock_world_input.h"

namespace stockpatrol {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;

// The stock orders module decides which buttons to enable from the selected
// commander's command data. Only the grid, cursor and presentation are inert.
constexpr const char* panel=R"lua(
local function noop() end
local construction=import('/lua/ui/game/construction.lua')
function construction.EnablePauseToggle() construction.canPause=true end
function construction.DisablePauseToggle() construction.canPause=false end
local grid={
    DestroyAllItems=noop,DestroyItem=noop,EndBatch=noop,
    GetDimensions=function() return 4,3 end,
    SetItem=function(self,item,col,row) self[(row-1)*4+col]=item end
}
local orders=import('/lua/ui/game/orders.lua')
orders.controls.orderButtonGrid=grid
orders.controls.bg={}
categories={}
function EntityCategoryFilterDown() return false end
function GetFireState() return 0 end
function commander:GetBlueprint() return bp end
function commander:IsAbilityEnabled() return false end
local cursor={}
function cursor:SetTexture(...) self.texture={...} end
function cursor:Reset() self.texture=nil end
function GetCursor() return cursor end
function choose(name)
    local selected=GetSelectedUnits()
    assert(selected[1]==commander and not selected[2] and not mode.GetCommandMode())
    local available,toggles,builds=GetUnitCommandData(selected)
    local buildable=EntityCategoryGetUnitList(builds)
    local found,power=false,false
    for _,v in ipairs(available) do if v==name then found=true end end
    for _,v in ipairs(buildable) do if v=='uub0702' then power=true end end
    assert(found and power and #available==11 and #buildable==10)
    orders.SetAvailableOrders(available,toggles,selected)
    for i=1,12 do
        local b=grid[i]
        if b and b._order==name then
            assert(b.disabled==false)
            b:OnClick({})
            return
        end
    end
    error('order missing '..name)
end
history={}
function UIIssuedCommand(order) table.insert(history,order) end
)lua";

inline void Run(Sim& sim,freshproduction::LocalClient& client) {
    stockworld::Session s(sim,client);
    s.Prepare(panel);
    auto& unit=*s.receiver.FindUnit({0});
    auto& actor=stockskirmish::Actor(sim,0);
    lua_newtable(s.L);
    lua_setglobal(s.L,"__blueprints");
    Require(unit.mBlueprint->GetLuaObject(s.L).Push(),"UI commander blueprint");
    lua_setglobal(s.L,"bp");
    s.Select(unit);
    Script(s.L,R"lua(
        choose('RULEUCC_Patrol')
        local command,data=mode.GetCommandMode()
        assert(command=='order' and data.name=='RULEUCC_Patrol')
    )lua");
    auto start=unit.mPosition,goal=start;
    goal.x+=8;
    auto hit=s.Aim(goal);
    Require(!hit.target.Get(),"patrol terrain");
    Require(s.input.Handle(s.event,s.cursorState),"patrol press");
    s.event.type=MET_ButtonRelease;
    s.event.modifiers=0;
    Require(!s.input.Handle(s.event,s.cursorState),"patrol release");
    Script(s.L,R"lua(
        assert(#history==2 and not mode.GetCommandMode())
        for i,order in ipairs(history) do
            assert(order.CommandType=='Patrol' and order.Clear==(i==1))
            assert(order.Units[1]==commander and not order.Units[2])
            assert(order.Target.Type=='Position')
        end
    )lua");
    auto distance=[](gpg::Vector3 a,gpg::Vector3 b) {
        return std::hypot(a.x-b.x,a.z-b.z);
    };
    auto& path=unit.mQueue->Commands();
    Require(path.size()==2 && !actor.mCommandQueue->Front(),"predict two patrol points");
    for (int i=0;i<2;++i) {
        auto* command=path[i].Get();
        Require(command && command->mPending && command->mConstant.mId==i &&
                command->Type()==UNITCOMMAND_Patrol && command->Contains(unit) &&
                distance(command->Target(s.orders.entities).Position(),i ? goal : start)<.1f,
                "predicted patrol point");
    }

    int previous=-1,changes=0;
    bool outbound=false,returned=false;
    for (int i=0;i<140;++i) {
        client.Advance();
        auto* active=actor.mCommandQueue->Front();
        auto* next=actor.mCommandQueue->Second();
        auto* visible=unit.mQueue->First();
        Require(active && next && visible && !visible->mPending &&
                unit.mQueue->Commands().size()==2 && unit.mQueue->Last()==s.db.Find(next->mConstant.mId),
                "patrol queue acknowledgement");
        int id=active->mConstant.mId;
        Require((id==0 || id==1) && next->mConstant.mId==1-id &&
                visible==s.db.Find(id) && visible->Type()==UNITCOMMAND_Patrol &&
                active->mVariable.mType==UNITCOMMAND_Patrol &&
                distance(active->mVariable.mTarget.mPosition,id ? goal : start)<.1f,
                "patrol queue rotation");
        if (previous>=0 && id!=previous) ++changes;
        previous=id;
        if (distance(unit.mPosition,goal)<2.f) outbound=true;
        if (outbound && distance(unit.mPosition,start)<2.f) returned=true;
    }
    Require(changes>=5 && returned,"patrol did not repeat");

    // Stop fires in idle command mode. Observe it at the same native boundary
    // as the regular right-click test, before any optional marker feedback.
    int stops=0;
    s.orders.onIssued=[&](const UserOrderContext::Units& list,const SUnitCommand& order,bool clear) {
        Require(clear && list.size()==1 && list.front()==&unit && order.mType==UNITCOMMAND_Stop &&
                order.mId==2,"stop notification");
        ++stops;
    };
    Script(s.L,"choose('RULEUCC_Stop')");
    s.orders.onIssued={};
    auto* stop=unit.mQueue->First();
    Require(stops==1 && stop && stop->mPending && stop->Type()==UNITCOMMAND_Stop &&
            stop==s.db.Find(2) && unit.mQueue->Commands().size()==1,"predicted stop");
    for (int i=0;i<30;++i) client.Advance();
    Require(!actor.mCommandQueue->Front() && !unit.mQueue->First() &&
            !s.db.Find(0) && !s.db.Find(1) && !s.db.Find(2),"stop did not retire route");
    Require(!lua_gettop(s.L),"UI stack after stop");
    std::printf("patrol 0 1 changes %d stop 2 retired tick %d\n",changes,sim.mTick);
}
} // namespace stockpatrol
