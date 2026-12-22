#include "ObjectiveHud.h"
#include "AniLuaInternal.h"
#include "LuaTable.h"
#include "SimVectorCount.h"
#include "gpg/Str.h"

namespace Moho::ui {
namespace {
std::string Text(const LuaObject& value) {
    if (!value.Push()) return {};
    auto* state=value.State();
    auto* text=LuaArgument(state,-1).ToString();
    std::string result=text?text:"";
    lua_pop(state,1);
    return result;
}

int Integer(const LuaObject& value) {
    if (!value.Push()) return 0;
    auto* state=value.State();
    int result=LuaArgument(state,-1).ToInteger();
    lua_pop(state,1);
    return result;
}

void ReadTargets(Objective& item,const LuaObject& table) {
    int index=0;
    for (LuaTableIterator it(table);it;++it,++index) {
        auto& source=it.Value();
        auto type=Text(LuaRawField(source,"Type"));
        ObjectiveTarget target;
        target.active=true;
        if (type=="Area") {
            target.type=type;
            target.tag=index;
            target.value=LuaRawField(source,"Value");
        } else if (type=="Position") {
            target.type=type;
            target.name=Text(LuaRawField(source,"BlueprintId"));
            auto tag=LuaRawField(source,"TargetTag");
            target.tag=LuaIsNil(tag)?index:Integer(tag);
            target.value=LuaRawField(source,"Value");
        } else if (type=="Research") {
            target.type=type;
            target.tag=index;
            target.name=Text(LuaRawField(source,"Name"));
            target.value=LuaRawField(source,"Value");
        } else if (type=="Timer") {
            target.type=type;
            target.tag=index;
            target.value=LuaRawField(source,"Time");
        } else target.type="Invalid";
        item.Target(target.tag)=target;                                         // 0xbeebb0
    }
}

void Research(Objective& item,const LuaObject& data) {
    auto value=Text(LuaRawField(data,"Value"));
    auto split=value.find(':');                                                 // 0xbf3f20
    auto name=value.substr(0,split);
    value.erase(0,name.size()+1);
    // Research entries are numbered from zero. Only the matching event
    // disables its target. A second colon separates the progress suffix.
    for (auto& pair:item.targets) {
        auto& target=pair.second;
        if (Text(target.value)!=name) continue;
        target.active=false;
        item.progress=value.substr(value.find(':')+1);
        break;
    }
}

int Set(lua_State* L) {                                                         // 0xbf3c30
    static_cast<ObjectiveHud*>(LuaBindingContext(L))->SetObjectives(LuaObject(L,1));
    return 1;
}
int Update(lua_State* L) {                                                      // 0xbf3da0
    static_cast<ObjectiveHud*>(LuaBindingContext(L))->SetObjectivesUpdate(LuaObject(L,1));
    return 1;
}
const LuaBinding bindings[]{
    {"SetObjectives","SetObjectives(objectivestable) - Get the objectives table from the UserSyn",ani_lua::Invoke<Set>},
    {"SetObjectivesUpdate","SetObjectivesUpdate(objectivesupdatetable) - Get the objectives update table from the UserSyn",ani_lua::Invoke<Update>}
};
} // namespace

void ObjectiveHud::Register(lua_State* state) {
    RegisterLuaBindings(state,bindings,2,this);
}

void ObjectiveHud::Register(LuaInitGroups& groups) {
    set=std::make_unique<CScrLuaBinder>(groups.user,bindings[0],"<global>",nullptr,this);
    update=std::make_unique<CScrLuaBinder>(groups.user,bindings[1],"<global>",nullptr,this);
}

ObjectiveTarget& Objective::Target(int key) {
    auto next=targets.lower_bound(key);
    if (next!=targets.end() && next->first==key) return next->second;
    if (targets.size()>0x2e8ba2cu) throw std::length_error("map/set<T> too long");
    return targets.emplace_hint(next,key,ObjectiveTarget{})->second;
}

void ObjectiveHud::Queue(Objective& item) {                                      // 0xbf42d0
    if (notifications.size()==0x3fffffffu) throw std::length_error("list<T> too long");
    notifications.push_back(&item);
}

void ObjectiveHud::SetObjectives(const LuaObject& table) {
    for (LuaTableIterator it(table);it;++it) {
        auto entry=std::make_unique<Objective>();
        auto& item=*entry;
        item.tag=Text(it.Key());
        for (LuaTableIterator field(it.Value());field;++field) {
            auto key=Text(field.Key());
            auto& data=field.Value();
            if (key=="type") item.type=gpg::STR_ToLower(Text(data).c_str());
            else if (key=="title") item.title=Text(data);
            else if (key=="description") item.description=Text(data);
            else if (key=="progress") item.progress=Text(data);
            else if (key=="StartTime") item.startTime=Integer(data);
            else if (key=="timer") item.timer=Integer(data);
            else if (key=="actionImage") item.actionImage="/textures/ui/common"+Text(data);
            else if (key=="complete") item.complete=Text(data);
            else if (key=="targets") ReadTargets(item,data);
        }
        if (items.size()==items.capacity()) items.reserve(SimVectorAppendCapacity<4>(items.size()));
        items.push_back(std::move(entry));
        if (!controller && items.size()<=dirty.size()) dirty[items.size()-1]=true;
        Queue(item);
        added=true;
    }
    if (refresh) refresh();
}

void ObjectiveHud::Change(ObjectiveChange change) {                              // 0xbf0290
    if (change.tag.empty()) return;
    for (auto& entry:items) {
        auto& item=*entry;
        if (change.tag!=item.tag) continue;
        auto& field=change.field;
        auto& data=change.data;
        if (field=="title") item.title=Text(data);
        else if (field=="description") item.description=Text(data);
        else if (field=="progress") item.progress=Text(data);
        else if (field=="actionImage") item.actionImage="/textures/ui/common"+Text(data);
        else if (field=="complete") {
            item.complete=Text(data);
            if (item.complete=="complete") {
                Queue(item);
                if (!controller && completed) completed(item);
            }
        } else if (field=="target") {
            ObjectiveTarget target;
            target.type=Text(LuaRawField(data,"Type"));
            if (target.type=="Research") Research(item,data);
            else {
                target.name=Text(LuaRawField(data,"BlueprintId"));
                target.tag=Integer(LuaRawField(data,"TargetTag"));
                target.value=LuaRawField(data,"Value");
                target.active=!LuaIsNil(target.value);
                item.Target(target.tag)=target;
            }
        }
    }
    if (refresh) refresh();
}

void ObjectiveHud::SetObjectivesUpdate(const LuaObject& table) {
    for (LuaTableIterator it(table);it;++it) {
        if (!LuaIsTable(it.Value())) continue;
        ObjectiveChange change;
        for (LuaTableIterator member(it.Value());member;++member) {
            if (member.Key().Type()!=LUA_TSTRING) continue;
            auto key=Text(member.Key());
            auto& value=member.Value();
            if (value.Type()==LUA_TSTRING) {
                if (key=="tag") change.tag=Text(value);
                else if (key=="title") change.title=Text(value);
                else if (key=="updateField") change.field=Text(value);
                else if (key=="updateData") change.data=value;
            } else if (LuaIsTable(value) && key=="updateData") change.data=value;
        }
        Change(change);
    }
}

void ObjectiveHud::Clear() {
    notifications.clear();
    items.clear();
    dirty={};
    added=false;
}
} // namespace Moho::ui