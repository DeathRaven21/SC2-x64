#include "UserOrderLua.h"
#include "AniLuaInternal.h"
#include "CategoryLua.h"
#include "CategoryMap.h"
#include "ClientManager.h"
#include "GameRules.h"
#include "UnitBlueprint.h"
#include "UserOrder.h"
#include "IdleBuilderList.h"
#include "DockPlatform.h"
#include "UserBuildOptions.h"
#include "UserResearch.h"
#include "UserWorldInput.h"
#include "Localization.h"
#include "LuaTableInsert.h"
#include "gpg/Sort.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace Moho {
namespace {
EUnitCommandType CommandType(lua_State* L,int slot) {                          // 0x7d9280
    EUnitCommandType type=UNITCOMMAND_None;
    auto value=gpg::REF_Make(&type);
    if (auto* name=LuaArgument(L,slot).ToString()) value.mType->SetLexical(value,name);
    return type;
}

bool Option(lua_State* L,int slot,bool fallback) {
    LuaArgument arg(L,slot);
    return !arg.IsPresent() || arg.IsNil()?fallback:arg.ToBoolean();
}

template<class E> void PushCapabilities(lua_State* L,unsigned mask,unsigned count) {
    lua_createtable(L,int(count),0);
    int key=0;
    for (unsigned i=0;i<count;++i) {
        unsigned bit=1u<<i;
        if (!(mask&bit)) continue;
        E cap=E(bit);
        auto ref=gpg::REF_Make(&cap);
        lua_pushstring(L,ref.mType->GetLexical(ref).c_str());
        lua_rawseti(L,-2,++key);
    }
}

int GetUnitCommandData(lua_State* L) {                                         // 0xa3f140
    auto* client=static_cast<UserOrderContext*>(LuaBindingContext(L));
    if (!client || !client->rules) return 0;
    unsigned commands=0,toggles=0;
    EntityCategory builds;
    builds.mHelper.mRules=client->rules;
    int count=lua_istable(L,1) ? int(lua_objlen(L,1)) : 0;
    for (int i=1;i<=count;++i) {
        lua_rawgeti(L,1,i);
        auto* unit=RequireScriptObject<UserUnit>(L,-1,true);
        lua_pop(L,1);
        auto options=BuildOptions(*client,unit,commands,toggles);
        if (i==1) builds=options;
        else builds*=options;
    }
    PushCapabilities<ERuleBPUnitCommandCaps>(L,commands,31);
    PushCapabilities<ERuleBPUnitToggleCaps>(L,toggles,9);
    if (!MakeLuaCategory(L,builds).PushArgument(L).IsPresent())
        throw LuaRuntimeError("cannot push buildable categories");
    return 3;
}

int GetUnitCommandFromCommandCap(lua_State* L) {                              // 0xa3f9f0
    auto action=RULEUCC_Invalid;
    auto cap=gpg::REF_Make(&action);
    if (auto* token=LuaArgument(L,1).ToString()) cap.mType->SetLexical(cap,token);
    auto type=CommandForAction(action);
    auto command=gpg::REF_Make(&type);
    lua_pushstring(L,command.mType->GetLexical(command).c_str());
    return 1;
}

int IssueDockCommand(lua_State* L) {                                           // 0xa3fb50
    auto* client=static_cast<UserOrderContext*>(LuaBindingContext(L));
    if (!client || !client->rules || client->view.army>=client->armies.size() ||
        !client->armies[client->view.army]) return 0;
    bool clear=LuaArgument(L,1).ToBoolean();
    UserSelection aircraft;
    UserEntity* first=nullptr;
    float x=0,z=0;
    for (auto& entry:client->view.selected) {
        auto* entity=entry.second.Get();
        if (!first) first=entity;
        auto* unit=dynamic_cast<UserUnit*>(entity);
        if (!unit || !(unit->mUnitVariable.mAttributes.mCommandCaps&RULEUCC_Dock)) continue;
        auto* last=unit->mQueue ? unit->mQueue->Last() : nullptr;
        auto position=clear || !last ? unit->mPosition : last->Target(client->entities).Position();
        x+=position.x;
        z+=position.z;
        aircraft.try_emplace(unit,unit);
    }
    if (aircraft.empty()) return 0;
    float invCount=1.f/float(aircraft.size());
    x*=invCount;
    z*=invCount;

    auto category=client->rules->LookupCategory("AIRSTAGINGPLATFORM");
    DockPlatforms platforms;
    bool found=false;
    for (auto& entry:client->entities) {
        auto* unit=dynamic_cast<UserUnit*>(entry.second);
        if (!unit || ((unit->mId.value>>20)&255)!=client->view.army || unit->mBeingBuilt ||
            unit->mDead || !unit->mBlueprint ||
            !category.mSet.Contains(unsigned(unit->mBlueprint->mBlueprintOrdinal))) continue;
        found=true;
        if (unit->mLayer==LAYER_Sub || unit->mLayer==LAYER_Seabed || !unit->IsQueueIdle()) continue;
        auto* bp=unit->mBlueprint->AsUnit();
        if (!bp || bp->mTransport.mStorageSlots<=0) continue;
        unsigned capacity=unsigned(bp->mTransport.mStorageSlots);
        if (capacity<=unit->mAttachmentCount) continue;
        float dx=unit->mPosition.x-x,dz=unit->mPosition.z-z;
        AppendDockPlatform(platforms,{unit->mId,dx*dx+dz*dz,capacity-unit->mAttachmentCount});
    }
    if (platforms.empty()) {
        if (auto* unit=dynamic_cast<UserUnit*>(first))
            client->driver.UnitCommand(unit->mId,found?"PlayBusyStagingPlatformsVO":"PlayNoStagingPlatformsVO","play");
        return 0;
    }

    auto dock=[&](UserSelection& units,EntId id) {
        SUnitCommand order(UNITCOMMAND_Dock);
        order.mTarget={STITARGET_Entity,id,{}};
        client->Issue(units,order,clear,false);
    };
    gpg::Sort(platforms.begin(),platforms.end(),[](auto& a,auto& b) {
        return a.distanceSquared<b.distanceSquared;
    });
    if (platforms.front().slots>=aircraft.size()) {
        dock(aircraft,platforms.front().id);
        return 0;
    }

    // When the nearest platform cannot fit the group, share aircraft among
    // platforms less than 100 units beyond it. Oversubscribe proportionally.
    float radius=std::sqrt(platforms.front().distanceSquared)+100.f;
    unsigned total=0;
    DockPlatforms nearby;
    for (auto& platform:platforms) {
        if (platform.distanceSquared<radius*radius) {
            AppendDockPlatform(nearby,platform);
            total+=platform.slots;
        }
    }
    if (!total) return 0;
    gpg::Sort(nearby.begin(),nearby.end(),[](auto& a,auto& b) {
        return a.slots!=b.slots ? a.slots>b.slots : a.distanceSquared<b.distanceSquared;
    });
    float scale=std::max(1.f,float(aircraft.size())/float(total));
    for (auto& platform:nearby) {
        unsigned count=unsigned(std::ceil(float(platform.slots)*scale));
        UserSelection group;
        while (!aircraft.empty() && group.size()<count) {
            auto node=aircraft.extract(aircraft.begin());
            if (node.mapped().Get()) group.insert(std::move(node));
        }
        if (group.empty()) break;
        dock(group,platform.id);
    }
    return 0;
}

int IssueCommand(lua_State* L) {                                               // 0xa405f0
    auto* client=static_cast<UserOrderContext*>(LuaBindingContext(L));
    if (!client || client->view.army>=client->armies.size() || !client->armies[client->view.army])
        return 0;
    auto type=CommandType(L,1);
    if (type==UNITCOMMAND_None) return 0;
    SUnitCommand order(type);
    if (!lua_isnoneornil(L,2)) order.mData=LuaObject(L,2);
    auto selection=client->Selected();
    client->Issue(selection,order,Option(L,3,true),Option(L,4,false));
    return 0;
}

int IssueUnitCommand(lua_State* L) {                                           // 0xa40830
    auto* client=static_cast<UserOrderContext*>(LuaBindingContext(L));
    if (!client || client->view.army>=client->armies.size() || !client->armies[client->view.army])
        return 0;
    if (!lua_istable(L,1)) throw LuaRuntimeError("Expected a table of units");
    UserOrderContext::Units units;
    lua_pushnil(L);
    while (lua_next(L,1)) {
        units.push_back(RequireScriptObject<UserUnit>(L,-1));
        lua_pop(L,1);
    }
    auto type=CommandType(L,2);
    if (type==UNITCOMMAND_None) return 0;
    SUnitCommand order(type);
    if (lua_gettop(L)>=3) order.mData=LuaObject(L,3);
    // 0xa40a13 checks slot four for presence but converts slot three.
    // With a supplied clear argument the payload's truth value controls it.
    bool clear=lua_isnoneornil(L,4) || LuaArgument(L,3).ToBoolean();
    client->Issue(units,order,clear,false);
    return 0;
}

int IssueBlueprintCommand(lua_State* L) {                                      // 0xa40b40
    auto* client=static_cast<UserOrderContext*>(LuaBindingContext(L));
    if (!client || !client->rules) return 0;
    auto type=CommandType(L,1);
    auto* name=LuaArgument(L,2).ToString();
    auto* blueprint=name?client->rules->FindEntity(RResId(name)):nullptr;
    int count=LuaArgument(L,3).ToInteger();
    bool clear=Option(L,4,false);
    if (!blueprint || type==UNITCOMMAND_None) return 0;
    SUnitCommand order(type);
    order.mBlueprint=blueprint;
    if (type==UNITCOMMAND_BuildFactory) {
        // The game repeats each factory's batch before visiting the next
        // selected unit. Every repetition receives its own ID and clear flag.
        auto selection=client->Selected();
        for (auto& entry:selection) {
            auto* unit=dynamic_cast<UserUnit*>(entry.second.Get());
            if (!unit || unit->mDead || !unit->HasCategory(client->rules,"FACTORY")) continue;
            UserSelection one;
            one.try_emplace(unit,unit);
            for (int i=0;i<count;++i) client->Issue(one,order,clear,false);
        }
    } else {
        for (int i=0;i<count;++i) {
            auto selection=client->Selected();
            client->Issue(selection,order,clear,false);
        }
    }
    return 0;
}

unsigned ResearchWord(lua_State* L,int index) {
    // Conversion uses a truncated signed qword and retains its low 32 bits.
    float n=LuaArgument(L,index).ToNumber();
    return n>=-0x1p63f && n<0x1p63f ? unsigned(std::int64_t(n)) : 0;
}

int IssueResearchCommand(lua_State* L) {                                       // 0xa40eb0
    auto* client=static_cast<UserOrderContext*>(LuaBindingContext(L));
    if (!client || !client->player) return 0;
    auto* army=client->player->Army(client->view.army);
    if (!army) return 0;
    unsigned id=ResearchWord(L,1),cost=ResearchWord(L,2),level=ResearchWord(L,3);
    bool clear=Option(L,4,false);
    auto* state=army->FindResearch(id);
    if (!state || level>state->costs.size()) return 0;
    // The cost and research state change before the driver tries to allocate
    // an ID. A clear applies to the predicted queue, not the cost history.
    state->flags|=8;
    ++state->count;
    army->mResearchSpent+=cost;
    state->costs.insert(state->costs.begin()+level,cost);
    client->player->IssueResearch(client->driver,client->view.army,SResearchCommand(id,level),clear);
    return 0;
}

int IssueArmyCommand(lua_State* L) {                                           // 0xa41130
    auto* client=static_cast<UserOrderContext*>(LuaBindingContext(L));
    if (!client || !client->player) return 0;
    auto* army=client->player->Army(client->view.army);
    if (!army) return 0;
    SArmyCommand order;
    auto type=gpg::REF_Make(&order.mType);                                    // 0xa4a200
    if (auto* name=LuaArgument(L,1).ToString()) type.mType->SetLexical(type,name);
    if (order.mType==ARMYCOMMAND_None) return 0;
    order.mData=LuaObject(L,2);
    auto* manager=client->player->clients;
    auto* local=manager?manager->LocalClient():nullptr;
    if (!local || local->ValidCommandSources().Count()!=1) return 0;
    order.mSender=local->ValidCommandSources().GetNext(~0u);
    order.mArmy=army->mConstant.mIndex;
    client->driver.IssueArmyCommand(order);                                   // 0xaa1a10
    return 0;
}

void PutUnit(lua_State* L,int index,UserUnit& unit) {
    if (!unit.Table().PushArgument(L).State()) lua_pushnil(L);
    lua_rawseti(L,-2,index);
}

int PushUnits(lua_State* L,const UserSelection& selected) {
    int index=0;
    for (auto& entry:selected) {
        if (auto* unit=dynamic_cast<UserUnit*>(entry.second.Get())) {
            if (!index) lua_createtable(L,int(selected.size()),0);
            PutUnit(L,++index,*unit);
        }
    }
    if (!index) lua_pushnil(L);
    return 1;
}

int SessionIsActive(lua_State* L) {                                           // 0xa8ecc0
    auto* client=static_cast<UserOrderContext*>(LuaBindingContext(L));
    lua_pushboolean(L,client && client->view.session);
    return 1;
}

int DebugFacilitiesEnabled(lua_State* L) {                                    // 0xacc930
    lua_pushboolean(L,0);
    return 1;
}

// Validation returns the original live objects, in order and with duplicates.
// It does not select the containing transport or filter by army or command caps.
int ValidateUnitsList(lua_State* L) {                                         // 0xab1690
    auto* client=static_cast<UserOrderContext*>(LuaBindingContext(L));
    if (!client || !client->view.session) return 0;
    unsigned n=lua_istable(L,1)?LuaLength(L,1):0;
    lua_newtable(L);
    for (unsigned i=1;i<=n;++i) {
        lua_rawgeti(L,1,int(i));
        auto* unit=RequireScriptObject<UserUnit>(L,-1,true);
        lua_pop(L,1);
        if (unit && !unit->mDead) LuaTableInsert(L,unit->Table());
    }
    return 1;
}

int SimCallback(lua_State* L) {                                               // 0xaaf0d0
    auto* client=static_cast<UserOrderContext*>(LuaBindingContext(L));
    if (!client) return 0;
    lua_settop(L,2);
    if (!lua_istable(L,1)) throw LuaRuntimeError("SimCallback requires a table");
    lua_pushliteral(L,"Func");
    lua_rawget(L,1);
    auto* text=lua_tostring(L,-1);
    if (!text) throw LuaRuntimeError("SimCallback requires a function name");
    std::string name=text;
    lua_pop(L,1);
    lua_pushliteral(L,"Args");
    lua_rawget(L,1);
    LuaObject data(L,-1);
    BVIntSet ids;
    if (lua_toboolean(L,2) && client->view.session) {
        auto& selected=client->view.selected;
        for (auto it=selected.begin();it!=selected.end();) {
            if (auto* entity=it->second.Get()) {
                ids.Add(entity->mId.value);
                ++it;
            } else it=selected.erase(it);
        }
    }
    client->driver.SimCallback(name.c_str(),data,ids);
    return 0;
}

int GetSelectedUnits(lua_State* L) {                                           // 0xab2800
    auto* client=static_cast<UserOrderContext*>(LuaBindingContext(L));
    return client?PushUnits(L,client->Selected()):0;
}

int GetValidAttackingUnits(lua_State* L) {                                     // 0xab2540
    auto* client=static_cast<UserOrderContext*>(LuaBindingContext(L));
    return client?PushUnits(L,UserWorldView(*client).ValidAttackingUnits()):0;
}

template<bool Factory> int GetIdleUnits(lua_State* L) {                        // 0xab2060,0xab22d0
    auto* client=static_cast<UserOrderContext*>(LuaBindingContext(L));
    auto* player=client?client->player:nullptr;
    auto* army=player?player->Army(client->view.army):nullptr;
    if (!army) return 0;
    if constexpr (Factory) return PushUnits(L,army->GetIdleFactories());
    auto engineers=LiveIdleBuilders(army->GetIdleEngineers(),true);
    if (engineers.empty()) lua_pushnil(L);
    else {
        lua_createtable(L,int(engineers.size()),0);
        int i=0;
        for (auto* unit:engineers) PutUnit(L,++i,*unit);
    }
    return 1;
}

int SelectUnits(lua_State* L) {                                                // 0xab2ac0
    auto* client=static_cast<UserOrderContext*>(LuaBindingContext(L));
    if (!client) return 0;
    UserSelection selected;
    unsigned n=lua_istable(L,1)?LuaLength(L,1):0;
    int index=0;
    lua_newtable(L);
    for (unsigned i=1;i<=n;++i) {
        lua_rawgeti(L,1,int(i));
        auto* unit=RequireScriptObject<UserUnit>(L,-1,true);
        lua_pop(L,1);
        if (!unit || unit->mDead) continue;
        if (auto* actual=client->SelectableUnit(*unit)) selected.try_emplace(actual,actual);
        // The return table lists live input units, including duplicates,
        // even if the effective selection instead contains their transport.
        PutUnit(L,++index,*unit);
    }
    client->Select(selected);
    return 1;
}

UserOrderContext* SelectionSession(lua_State* L) {
    auto* client=static_cast<UserOrderContext*>(LuaBindingContext(L));
    if (!client) ConsolePrint("%s",LOC(L,"<LOC _No_session>").c_str());
    return client;
}

WorldCamera* SelectionCamera(UserOrderContext& client) {
    auto* input=client.view.world;
    auto* camera=input ? input->camera : nullptr;
    // Both UIZoomTo and UISelectAndZoomTo use the same diagnostic.
    if (!camera) ConsolePrint("UISelectAndZoomTo: No world camera found.");
    return camera;
}

int SelectionByCategory(lua_State* L) {                                        // 0xc12db0
    auto* client=SelectionSession(L);
    if (!client || !client->view.world) return 0;
    const char* expression=LuaArgument(L,1).ToString();
    CategorySelection options;
    options.add=LuaArgument(L,2).ToBoolean();
    options.inView=LuaArgument(L,3).ToBoolean();
    options.nearest=LuaArgument(L,4).ToBoolean();
    options.idle=LuaArgument(L,5).ToBoolean();
    client->view.world->SelectByCategory(expression ? expression : "",options);
    return 0;
}

int SelectAndZoomTo(lua_State* L) {                                            // 0xc12f90
    auto* unit=RequireScriptObject<UserUnit>(L,1);
    auto* client=SelectionSession(L);
    if (!client) return 0;
    auto* camera=SelectionCamera(*client);
    if (!camera) return 0;
    UserSelection one;
    one.try_emplace(unit,unit);
    client->Select(one);
    camera->FocusEntity(unit,lua_gettop(L)==2 ? LuaArgument(L,2).ToNumber() : 0.f);
    return 0;
}

int ZoomTo(lua_State* L) {                                                     // 0xc13220
    auto* client=SelectionSession(L);
    if (!client) return 0;
    auto* camera=SelectionCamera(*client);
    if (!camera || !lua_istable(L,1)) return 0;
    const float inf=std::numeric_limits<float>::infinity();
    float minX=inf,minZ=inf,maxX=-inf,maxZ=-inf,y=0,count=0;
    const auto n=LuaLength(L,1);
    for (unsigned i=1;i<=n;++i) {
        lua_rawgeti(L,1,int(i));
        auto* unit=RequireScriptObject<UserUnit>(L,-1,true);
        lua_pop(L,1);
        if (!unit) continue;
        const auto p=unit->mPosition;
        if (p.x<minX) minX=p.x;
        if (p.x>maxX) maxX=p.x;
        if (p.z<minZ) minZ=p.z;
        if (p.z>maxZ) maxZ=p.z;
        y+=p.y;
        count+=1;
    }
    if (count) {
        const float h=.5f*std::max(maxX-minX,maxZ-minZ);
        y/=count;
        gpg::AxisAlignedBox box{{minX-20,y-h-20,minZ-20},{maxX+20,y+h+20,maxZ+20}};
        camera->FocusBounds(box,lua_gettop(L)==2 ? LuaArgument(L,2).ToNumber() : 0.f);
        camera->StopTracking();
    }
    return 0;
}

int UnselectAll(lua_State* L) {                                                // 0xc136b0
    if (auto* client=SelectionSession(L)) client->Select({},true);
    return 0;
}

const LuaBinding menuBindings[]={
    {"SessionIsActive","Return true if there is a session currently running",ani_lua::Invoke<SessionIsActive>},
    {"DebugFacilitiesEnabled","bool DebugFacilitiesEnabled() - returns true if debug facilities are enabled.",
        DebugFacilitiesEnabled},
};
const LuaBinding bindings[]={
    {"ValidateUnitsList","Validate a list of units ",ani_lua::Invoke<ValidateUnitsList>},
    {"SimCallback","SimCallback(callback[,bool]): Execute a lua function in sim\n"
                   "callback = {\n   Func    =   function name (in the SimCallbacks.lua module) to call\n"
                   "   Args    =   Arguments as a lua object\n}\n"
                   "If bool is specified and true, sends the current selection with the command\n",
        ani_lua::Invoke<SimCallback>},
    {"UISelectionByCategory","UISelectionByCategory(expression, addToCurSel, inViewFrustum, nearestToMouse, mustBeIdle) - selects units based on a category expression",
        ani_lua::Invoke<SelectionByCategory>},
    {"UISelectAndZoomTo","UISelectAndZoomTo(userunit,[seconds])",ani_lua::Invoke<SelectAndZoomTo>},
    {"UIZoomTo","UIZoomTo(units,[seconds])",ani_lua::Invoke<ZoomTo>},
    {"UISelectionUnselectAll","UISelectionUnselectAll() - de-selects everything/anything",ani_lua::Invoke<UnselectAll>},
    {"IssueResearchCommand","IssueResearchCommand(researchId, cost, [boostLevel], [clear])",
        ani_lua::Invoke<IssueResearchCommand>},
    {"IssueArmyCommand","IssueCommand(command,cmdData",ani_lua::Invoke<IssueArmyCommand>},
    {"GetUnitCommandData","orders, buildableCategories, GetUnitCommandData(unitSet) -- given a set of units, gets the union of orders and unit categories (for determining builds)",
        ani_lua::Invoke<GetUnitCommandData>},
    {"GetUnitCommandFromCommandCap","string GetUnitCommandFromCommandCap(string) - given a RULEUCC type command, return the equivalent UNITCOMMAND command",
        ani_lua::Invoke<GetUnitCommandFromCommandCap>},
    {"IssueDockCommand","IssueDockCommand(clear)",ani_lua::Invoke<IssueDockCommand>},
    {"IssueCommand","IssueCommand(command,[string],[clear],[immediate])",ani_lua::Invoke<IssueCommand>},
    {"IssueUnitCommand","IssueUnitCommand(unitList,command,[string],[clear])",ani_lua::Invoke<IssueUnitCommand>},
    {"GetIdleEngineers","table GetIdleEngineers() - return a table of idle engineer units for the army",
        ani_lua::Invoke<GetIdleUnits<false>>},
    {"GetIdleFactories","table GetIdleFactories() - return a table of idle factory units for the army",
        ani_lua::Invoke<GetIdleUnits<true>>},
    {"GetValidAttackingUnits","table GetValidAttackingUnits() - return a table of the currently selected units",
        ani_lua::Invoke<GetValidAttackingUnits>},
    {"GetSelectedUnits","table GetSelectedUnits() - return a table of the currently selected units",
        ani_lua::Invoke<GetSelectedUnits>},
    {"SelectUnits","Select the specified units",ani_lua::Invoke<SelectUnits>},
    {"IssueBlueprintCommand","IssueBlueprintCommand(command, blueprintid, count, clear = false)",
        ani_lua::Invoke<IssueBlueprintCommand>},
};
} // namespace

void UserOrderLuaBindings::RegisterMenu(lua_State* L) {
    if (!L) return;
    for (const auto& fn:menuBindings) {
        lua_getglobal(L,fn.name);
        bool missing=lua_isnil(L,-1);
        lua_pop(L,1);
        if (missing) RegisterLuaBindings(L,&fn,1,nullptr);
    }
}

UserOrderLuaBindings::UserOrderLuaBindings(LuaInitGroups& groups,UserOrderContext& client) {
    UserUnit::RegisterReflection();
    ARMY_RegisterConstants();
    UNIT_RegisterEnums();
    UNITCOMMAND_RegisterEnums();
    STI_RegisterStates();
    auto bind=[&](const LuaBinding& fn) {
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,fn,"<global>",nullptr,&client));
    };
    for (const auto& fn:menuBindings) bind(fn);
    for (const auto& fn:bindings) bind(fn);
}
} // namespace Moho
