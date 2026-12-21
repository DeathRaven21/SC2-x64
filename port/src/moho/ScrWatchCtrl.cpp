#include "ScrWatchCtrl.h"
#include "LuaTable.h"
#include "gpg/Str.h"
#include "../gpg/FloatText.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
std::string Format(const LuaObject& value,bool key) {
    auto* state=value.State();
    if (!value.Push()) return "<unknown>";
    std::string result;
    switch (lua_type(state,-1)) {
    case LUA_TBOOLEAN:
        result=lua_toboolean(state,-1)?"true":"false";
        break;
    case LUA_TNUMBER: {
        result=gpg::FloatText(float(lua_tonumber(state,-1)),gpg::FloatFormat::General6).data;
        break;
    }
    case LUA_TSTRING:
        result=lua_tostring(state,-1);
        break;
    case LUA_TTHREAD:
        result="<unknown>";
        break;
    default:
        if (key) result="<unknown>";
        break;
    }
    lua_pop(state,1);
    return result;
}
}

std::string ScrWatchCtrl::Type(const ScrWatch& watch) {
    auto* state=watch.mValue.State();
    if (!watch.mValue.Push()) return "no value";
    const char* type=lua_typename(state,lua_type(state,-1));
    lua_pop(state,1);
    return type;
}
std::string ScrWatchCtrl::Value(const ScrWatch& watch) { return Format(watch.mValue,false); }
std::string ScrWatchCtrl::Key(const LuaObject& key) { return Format(key,true); }

ScrWatchCtrl::ScrWatchCtrl(ScrWatchHost& host,int id,const std::array<int,3>& widths)
    : mHost(host) {
    host.CreateTree(*this,id,0x2809,L"treelistctrl");
    host.AddColumn(L"Variable",widths[0],0);
    host.AddColumn(L"Type",widths[1],0);
    host.AddColumn(L"Value",widths[2],0);
    mRoot=host.AddRoot(L"VARIABLES");
    host.BindActivation(id);
}
ScrWatchCtrl::~ScrWatchCtrl() {
    mRows.clear();
    mHost.DestroyTree();
}
void ScrWatchCtrl::Refresh(const std::vector<ScrWatch>& watches) {
    Clear();
    for (const auto& watch:watches) Append(mRoot,watch);
    mHost.SortChildren(mRoot);
}
void ScrWatchCtrl::Clear() {
    mHost.DeleteChildren(mRoot);
    mRows.clear();
}
void ScrWatchCtrl::Activate(Item item) {
    if (!item) return;
    const auto row=mRows.find(item);
    if (row==mRows.end() || !LuaIsTable(row->second.mValue)) return;
    if (!mHost.HasChildren(item)) {
        for (LuaTableIterator it(row->second.mValue);it;++it)
            Append(item,ScrWatch(Key(it.Key()),it.Value()));
        mHost.SortChildren(item);
    }
    if (mHost.Expanded(item)) mHost.Collapse(item);
    else mHost.Expand(item);
}
void ScrWatchCtrl::Append(Item parent,const ScrWatch& watch) {
    auto item=mHost.Append(parent,gpg::STR_Utf8ToWide(watch.mName.c_str()));
    mRows.emplace(item,watch);
    mHost.SetText(item,1,gpg::STR_Utf8ToWide(Type(watch).c_str()));
    mHost.SetText(item,2,gpg::STR_Utf8ToWide(Value(watch).c_str()));
}

} // namespace Moho
