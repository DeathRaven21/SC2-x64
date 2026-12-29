#include "SessionListeners.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "UserWorldInput.h"
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace Moho {

std::size_t SessionListenerList::Growth(std::size_t capacity,std::size_t size) {
    if (size>=Limit) throw std::length_error("vector<T> too long");           // 0xa68c20
    if (capacity>size) return capacity;
    auto extra=capacity/2;
    if (capacity>Limit-extra || capacity+extra<=size) return size+1;
    return capacity+extra;
}

void SessionListenerList::Insert(std::size_t index,ISessionListener& listener) {
    if (index>Size()) throw std::out_of_range("session listener index");
    if (Size()==Capacity()) entries.reserve(Growth(Capacity(),Size()));
    entries.insert(entries.begin()+index,&listener);
}

void SessionListenerList::Attach(UserWorldInput& world) {
    const auto count=Size();
    for (std::size_t i=0;i<count;++i) entries[i]->Attach(world);
}

void SessionListenerList::Detach(UserWorldInput& world) {
    const auto count=Size();
    for (std::size_t i=0;i<count;++i) entries[i]->Detach(world);
}

SessionListeners::SessionListeners(UserWorldInput& input) : world(input) {
    listeners.Add(selection);                                                // 0x108c910
    listeners.Add(pause);                                                    // 0x108c990
    listeners.Attach(world);                                                 // 0xa81cbb
}

SessionListeners::~SessionListeners() {
    listeners.Detach(world);                                                 // 0xa820a8
}

void SelectionListener::Attach(UserWorldInput& input) {
    input.Orders().selectionChanged.Subscribe(*this);
    world=&input;
}

void SelectionListener::Detach(UserWorldInput&) {
    Unsubscribe();
    world=nullptr;
}

void PauseListener::Attach(UserWorldInput& input) {
    input.pause.changed.Subscribe(*this);
    world=&input;
}

void PauseListener::Detach(UserWorldInput&) {
    Unsubscribe();
    world=nullptr;
}

namespace {
lua_State* CurrentUI(UserWorldInput* input) {
    if (!input) return nullptr;
    auto& view=input->Orders().view;
    return view.world==input ? view.lua : nullptr;
}

// The PC passes the ACU first when it is added with the engineers.
// selection.lua uses the first UISelection it finds. Heap order varies
// between runs on x64, so preserve this ordering only for that delta.
UserUnit* BuilderCommander(const UserSelection& added,const RRuleGameRules* rules) {
    if (!rules || added.size()<2) return nullptr;
    UserUnit* commander=nullptr;
    for (auto& item:added) {
        auto* unit=dynamic_cast<UserUnit*>(item.second.Get());
        if (!unit || !unit->mBlueprint) return nullptr;
        if (unit->HasCategory(rules,"COMMAND")) {
            if (commander) return nullptr;
            commander=unit;
        } else if (!unit->HasCategory(rules,"ENGINEER")) return nullptr;
    }
    return commander;
}

void PushUnits(lua_State* L,const UserSelection& selection,UserUnit* first=nullptr) {
    lua_newtable(L);
    int index=1;
    auto append=[&](UserUnit* unit) {
        if (unit->Table().PushArgument(L).State()) lua_rawseti(L,-2,index);
        ++index;
    };
    if (first) append(first);
    for (auto& item:selection) {
        auto* unit=dynamic_cast<UserUnit*>(item.second.Get());
        if (unit && unit!=first) append(unit);
    }
}

// Both original callbacks catch lua_RuntimeError. A failed import or
// callback ends this notification and leaves the previous stack intact.
void NotifyUI(lua_State* L,int base,const char* name) {
    const int count=lua_gettop(L)-base;
    auto module=LuaImport(L,"/lua/ui/game/gamemain.lua");
    if (module.Push()) {
        auto callback=LuaRawField(LuaObject(L,-1),name);
        lua_pop(L,1);
        if (callback.Push()) {
            lua_insert(L,base+1);
            lua_pcall(L,count,0,0);
        }
    }
    lua_settop(L,base);
}
} // namespace

void SelectionListener::OnEvent(const UserSelectionChange& change) {
    auto* L=CurrentUI(world);
    if (!L) return;
    const int base=lua_gettop(L);
    PushUnits(L,change.previous);
    PushUnits(L,change.current);
    PushUnits(L,change.added,BuilderCommander(change.added,world->Orders().rules));
    PushUnits(L,change.removed);
    NotifyUI(L,base,"OnSelectionChanged");
}

void PauseListener::OnEvent(bool paused) {
    auto* L=CurrentUI(world);
    if (!L) return;
    const int base=lua_gettop(L);
    lua_pushboolean(L,paused);
    NotifyUI(L,base,"OnUserPause");
}
} // namespace Moho
