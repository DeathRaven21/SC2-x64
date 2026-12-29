#include "../src/moho/ClientManager.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SessionListeners.h"
#include "../src/moho/UserWorldInput.h"
#include "sessionevents_fixture.h"
#include "rule_entities.h"
extern "C" {
#include <lua.h>
}

namespace sessionevents {
using namespace Moho;
struct Native : CClientManagerImpl {
    CMarshaller send{*this};
    CSimDriver driver{send};
    UserCommandDB commands{0};
    ScriptState vm;
    SimConsoleContext view;
    UserOrderContext orders{driver,commands,view};
    UserWorldView world{orders};
    WorldOrderServices services;
    struct Control final : CScriptObject {
        gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
        gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    } control;
    UserUnit units[4];
    UserEntity other;
    std::unique_ptr<UserWorldInput> input;
    Native() : CClientManagerImpl(0,0,false) {
        auto* L=vm.Get();
        view.lua=L;
        EnsureEvent(!vm.Run(script,"@ui"));
        for (U j=0;j<4;++j) {
            units[j].mId={j+1};
            lua_getglobal(L,names[j]);
            EnsureEvent(units[j].Attach(LuaObject(L,-1)));
            lua_pop(L,1);
        }
    }
    void Start() {
        EnsureEvent(!vm.Run("result=''","@session"));
        input=std::make_unique<UserWorldInput>(world,services,control);
        EnsureEvent(orders.selectionChanged.First() && input->pause.changed.First());
    }
    void Stop() {
        input.reset();
        EnsureEvent(!orders.selectionChanged.First());
        Select({0,0,false,false});
    }
    void Pause(bool paused) {
        const int top=lua_gettop(vm.Get());
        input->pause.changed.Notify(paused);
        EnsureEvent(lua_gettop(vm.Get())==top);
    }
    void Select(const Step& step) {
        UserSelection maps[4];
        const int top=lua_gettop(vm.Get());
        for (U j=0;j<4;++j) {
            if (step.expired) {
                auto expired=std::make_unique<UserEntity>();
                maps[j].try_emplace(expired.get(),expired.get());
                continue;
            }
            for (U k=0;k<4;++k) if (step.Mask(j)&(1u<<k)) {
                UserEntity* item=(step.other && k==1)?&other:&units[k];
                maps[j].try_emplace(item,item);
            }
        }
        orders.selectionChanged.Notify({maps[0],maps[1],maps[2],maps[3]});
        EnsureEvent(lua_gettop(vm.Get())==top);
    }
    std::string Result() {
        auto* L=vm.Get();
        lua_getglobal(L,"result");
        std::string value=lua_tostring(L,-1);
        lua_pop(L,1);
        return value;
    }
    void Registry() {
        struct Item final : ISessionListener {
            U key=0;
            UserWorldInput* session=nullptr;
            void Attach(UserWorldInput& world) override {
                EnsureEvent(session==&world);
                Notice(key,true);
            }
            void Detach(UserWorldInput& world) override {
                EnsureEvent(session==&world);
                Notice(key,false);
            }
        } items[28];
        SessionListenerList list;
        for (U j=0;j<28;++j) {
            items[j].key=j;
            items[j].session=input.get();
            auto index=Position(j);
            list.Insert(index,items[j]);
            EnsureEvent(&list[index]==&items[j]);
            sessionevents::Record(U(list.Size()),U(list.Capacity()),items[j].key);
        }
        list.Attach(*input);
        list.Detach(*input);
        auto limit=SessionListenerList::Limit;
        EnsureEvent(SessionListenerList::Growth(limit-1,limit-1)==limit);
        bool failed=false;
        try { SessionListenerList::Growth(limit,limit); }
        catch (const std::length_error& e) { failed=!std::strcmp(e.what(),"vector<T> too long"); }
        EnsureEvent(failed);
    }
};

void TestBuilderSoundOrder() {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(R"(
        RegisterUnitBlueprint{BlueprintId='a',Categories={'COMMAND','ENGINEER'}}
        RegisterUnitBlueprint{BlueprintId='b',Categories={'ENGINEER'}}
        RegisterUnitBlueprint{BlueprintId='c',Categories={'LAND'}}
    )");
    catalog.Publish();
    Native session;
    session.orders.rules=catalog.rules.get();
    // Deliberately give the commander a higher address than both engineers.
    for (U i=0;i<4;++i) {
        auto* bp=static_cast<RUnitBlueprint*>(catalog.rules->AtOrdinal(i<2?1:i==2?0:2));
        session.units[i].mBlueprint=bp;
        session.units[i].mUnitVariable.mAttributes.mBlueprint=bp;
    }
    session.Start();
    session.Select({0,7,false,false});
    EnsureEvent(session.Result()=="i[][abc][cab][]");
    session.Select({4,7,false,false});
    EnsureEvent(session.Result()=="i[][abc][cab][]i[c][abc][ab][]");
    session.Select({0,15,false,false});
    EnsureEvent(session.Result()=="i[][abc][cab][]i[c][abc][ab][]i[][abcd][abcd][]");
    session.Stop();
}

void TestErrors() {
    Native session;
    session.Start();
    session.view.lua=nullptr;
    session.Select({1,2,false,false});
    session.Pause(true);
    session.view.lua=session.vm.Get();
    EnsureEvent(!session.vm.Run("function import() error('missing') end","@missing"));
    session.Select({4,3,false,false});
    session.Pause(false);
    EnsureEvent(session.Result().empty());
    EnsureEvent(!session.vm.Run(
        "function import() return {OnSelectionChanged=function() result=result..'s';error('s') end,"
        "OnUserPause=function() result=result..'p';error('p') end} end","@fails"));
    session.Select({0,3,false,false});
    session.Pause(true);
    session.Stop();
    EnsureEvent(session.Result()=="sp");
}
} // namespace sessionevents

int main(int argc,char** argv) {
    Moho::UserUnit::RegisterReflection();
    sessionevents::TestErrors();
    sessionevents::TestBuilderSoundOrder();
    return sessionevents::Run<sessionevents::Native>(argc,argv);
}
