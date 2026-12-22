#include "SelectionConsole.h"
#include "AniPose.h"
#include "ScmResource.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
#include <set>
#include "Localization.h"
#include "LuaCallObserver.h"
#include "LuaTable.h"
#include "LuaTableInsert.h"
#include "LuaUtility.h"
#include "UserOrder.h"
#include "UserWorldInput.h"
#include <cstring>

namespace Moho {
namespace {
using Bone=CAniSkel::Bone;
using Hierarchy=std::map<const Bone*,std::set<const Bone*>>;

void PrintBones(Hierarchy& tree,const Bone* parent,std::size_t depth) {        // 0x9c9c70
    for (const auto* bone:tree[parent]) {
        const auto& p=bone->local.position;
        const auto& q=bone->local.rotation;
        const auto width=depth+bone->name.size();
        const std::string indent(depth,' '),padding(width<48?50-width:2,' ');
        auto line=gpg::STR_Printf("%s%s%sp=<%5.2f,%5.2f,%5.2f> q=<%5.2f,%5.2f,%5.2f,%5.2f>",
            indent.c_str(),bone->name.c_str(),padding.c_str(),p.x,p.y,p.z,q.x,q.y,q.z,q.w);
        ConsolePrint("%s",line.c_str());
        gpg::LOG_Printf("%s",line.c_str());
        PrintBones(tree,bone,depth+2);
    }
}

void DumpSkeleton(SimConsoleContext& view) {                                 // 0x9c9ed0
    auto units=SelectedUserUnits(view);
    if (units.empty()) {
        ConsolePrint("There is no selected unit.");
        return;
    }
    auto* unit=static_cast<UserUnit*>(units.begin()->second.Get());
    const auto& pose=unit->mPoses[1];
    if (!pose || !pose->mMesh || !pose->mMesh->Skeleton()) return;

    // Both keys in the original tree are addresses in the same bone array.
    // Thus siblings are visited in mesh order, independently of their names.
    auto& bones=pose->mMesh->Skeleton()->Bones();
    Hierarchy tree;
    for (auto& bone:bones) {
        const auto i=std::size_t(bone.parent);
        tree[i<bones.size()?&bones[i]:nullptr].insert(&bone);
    }
    PrintBones(tree,nullptr,0);
}

LuaObject SelectionMethod(lua_State* L,const char* name) {
    auto module=LuaImport(L,"/lua/ui/game/selection.lua");
    if (!module.Push()) return {};
    auto method=LuaRawField(LuaObject(L,-1),name);
    lua_pop(L,1);
    return method;
}

void SelectionCommand(SimConsoleContext& view,const ConsoleArgs& args,bool apply) {
    auto* L=view.lua;
    if (!view.session) {
        ConsolePrint("%s",LOC(L,"<LOC _No_session>").c_str());
        return;
    }
    if (args.size()<2) {
        ConsolePrint("%s",apply ? "USAGE: UI_ApplySelectionSet [name] - apply a named selections et"
            : "USAGE: UI_MakeSelectionSet [name] - create a named selection set based on the current selection");
        return;
    }
    if (!L) return;
    const char* name=apply?"ApplySelectionSet":"AddCurrentSelectionSet";
    auto method=SelectionMethod(L,name);
    if (!method.Push()) return;
    lua_pushlstring(L,args[1].data(),args[1].size());
    if (LuaCallback(L,1,0,name)) {                                            // 0xa35e50
        const char* text=lua_tostring(L,-1);
        LuaRuntimeError error(text ? text:name);
        lua_pop(L,1);
        throw error;
    }
}

void SelectByCategory(SimConsoleContext& view,const ConsoleArgs& args) {
    if (!view.session) {
        ConsolePrint("%s",LOC(view.lua,"<LOC _No_session>").c_str());
        return;
    }
    if (args.size()<2) {
        ConsolePrint("UI_SelectByCategory [+add] [+nearest] [+idle] [+goto] categoryExpression\n"
                     "Select a set of units with the following parameters....\n"
                     "+add : add to current selection\n"
                     "+nearest : select only nearest unit matching category\n"
                     "+idle : select only idle units\n"
                     "+inview: select only units in the current view\n"
                     "+goto: goto the unit if it's already selected\n"
                     "+excludeengineers: exclude engineers from the selection\n"
                     "+selectengineerslast: only excludes engineers if there are no other charcters that would be selected\n"
                     "+remove: remove all of set of units from the current selection\n"
                     "categoryExpression uses the format CAT1 CAT2, CAT3 CAT4 where a space means intersection and a comma means union\n");
        return;
    }
    CategorySelection options;
    std::string expression;
    for (std::size_t i=1;i<args.size();++i) {
        const char* token=args[i].c_str();
        if (*token!='+') {
            expression+=token;
            expression+=' ';
        } else if (!_stricmp(token,"+add")) options.add=true;
        else if (!_stricmp(token,"+nearest")) options.nearest=true;
        else if (!_stricmp(token,"+idle")) options.idle=true;
        else if (!_stricmp(token,"+inview")) options.inView=true;
        else if (!_stricmp(token,"+goto")) options.goTo=true;
        else if (!_stricmp(token,"+excludeengineers")) options.excludeEngineers=true;
        else if (!_stricmp(token,"+selectengineerslast")) options.engineersLast=true;
        else if (!_stricmp(token,"+remove")) options.remove=true;
        else ConsolePrint("Unknown modifier %s",token);
    }
    if (view.world) view.world->SelectByCategory(expression.c_str(),options);
}
} // namespace

SelectionConsole::SelectionConsole(Console& console,SimConsoleContext& view)
    : mMake(console,"UI_MakeSelectionSet",
            "Takes a name, and makes a named selection set from the current selection",
            [&view](const ConsoleArgs& args){ SelectionCommand(view,args,false); }), // 0xa33b40
      mApply(console,"UI_ApplySelectionSet",
             "Takes a selection set name and applies the selection",
             [&view](const ConsoleArgs& args){ SelectionCommand(view,args,true); }), // 0xa33cc0
      mExpand(console,"UI_ExpandCurrentSelection",
              "Expand selection to all units in view that is found in our current selection group",
              [&view](const ConsoleArgs&) {                                   // 0xc12880
                  if (!view.session) ConsolePrint("%s",LOC(view.lua,"<LOC _No_session>").c_str());
                  else if (view.world) view.world->ExpandCurrentSelection();
              }),
      mCategory(console,"UI_SelectByCategory","Select a set of units by category",
                [&view](const ConsoleArgs& args) { SelectByCategory(view,args); }), // 0xc12960
      mSkeleton(console,"ANI_DumpSkeleton","Dump the skeleton for the selected entity",
                [&view](const ConsoleArgs&) { DumpSkeleton(view); }) {}        // 0x1088230

void RestoreSelectionSets(UserOrderContext& orders,std::shared_ptr<SavedSelectionSets>& saved) {
    if (!saved) return;
    auto* L=orders.view.lua;
    if (!L) return;
    struct Stack {
        lua_State* L;
        int top;
        ~Stack() { lua_settop(L,top); }
    } stack{L,lua_gettop(L)};
    lua_newtable(L);
    const int groups=lua_gettop(L);
    for (const auto& [id,name]:*saved) {
        const auto it=orders.entities.find(id);
        auto* unit=it==orders.entities.end() ? nullptr : dynamic_cast<UserUnit*>(it->second);
        if (!unit) continue;
        unit->AddSelectionSet(name.c_str());
        lua_getfield(L,groups,name.c_str());
        if (lua_isnil(L,-1)) {
            lua_pop(L,1);
            lua_newtable(L);
            lua_pushvalue(L,-1);
            lua_setfield(L,groups,name.c_str());
        }
        LuaTableInsert(L,unit->Table());
        lua_pop(L,1);
    }
    auto reset=SelectionMethod(L,"ResetSelectionSets");
    if (reset.Push()) {
        lua_pushvalue(L,groups);
        // The original catches an error from the final UI notification
        // before it releases the saved table.
        if (LuaCallback(L,1,0,"ResetSelectionSets")) lua_pop(L,1);
    }
    saved.reset();                                                            // 0xa8bc20
}

} // namespace Moho
