#include "appwindow_native.h"
#include "unitcopy_fixture.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/ThreadDispatch.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UserDebugConsole.h"
#include "../src/moho/UserFrame.h"
#include "../src/moho/UserWorldInput.h"
extern "C" {
#include <lua.h>
}

namespace unitcopy {
using namespace Moho;
struct Player {
    struct Manager : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage&) override { Check(false); }
    } manager;
    struct Rules : RRuleGameRules {
        int NextBlueprintOrdinal() override { return 1; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    } rules;
    struct Widget : CScriptObject {
        gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
        gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    } widget;
    CMarshaller sink{manager};
    CSimDriver driver{sink};
    UserCommandDB commands{0};
    ScriptState vm;
    SimConsoleContext view;
    Console registry;
    UserDebugConsole bindings{registry,view};
    UserOrderContext orders{driver,commands,view};
    UserWorldView world{orders};
    WorldOrderServices services;
    UserWorldInput input{world,services,widget};
    Player() {
        view.lua=vm.Get();
        view.windows=&appwin::ui;
        orders.rules=&rules;
        for (auto* name:names) {
            auto* c=registry.Find(name);
            Check(c && Console::Get().Find(name));
            std::printf("%s %s\n",c->Name(),c->Help());
        }
        Check(!vm.Run(script,"@fixture"));
    }
    static void RemoveLinks(U i) {
        WeakLink* head=nullptr;
        WeakLink nodes[7];
        for (auto& node:nodes) node.Set(&head);
        for (U n=0;n<7;++n) {
            auto& link=nodes[(i+n*3)%7];
            link.UnlinkFromChain();
            Check(link.mOwner==&head);
            for (auto* p=head;p;p=p->mNext) std::printf("%u",U(p-nodes));
            std::putchar('/');
        }
        Check(!head);
        WeakLink{}.UnlinkFromChain();
    }
    void Copy(const Plan& p) {
        view.session=p.session?&driver:nullptr;
        input.selection.debugAllowed=p.enabled;
        RUnitBlueprint a(p.items[0].name,&rules),b(p.items[1].name,&rules);
        Check(!view.frames);
        UserFrameReceiver frames(orders,1024,1024);
        Check(view.frames==&frames);
        SimFrame f;
        for (U i=0;i<Plan::size;++i) {
            const auto& item=p.items[i];
            auto& constant=item.prop?f.mNewEntities.emplace_back():f.mNewUnits.emplace_back().mEntity;
            constant.mEntity={item.id};
            constant.mBlueprint=i%2?&b:&a;
            auto& u=f.mUpdates.mEntities.emplace_back();
            u.mId=constant.mEntity;
            std::memcpy(&u.mData.mTransform28,item.pose,28);
        }
        frames.Apply(f);
        // The x86 fixture keeps its entity array in ascending address order.
        // The player view stores the resulting selection order as indices.
        U index=0;
        for (auto& item:p.items) {
            auto* e=orders.entities.at(item.id);
            if (item.active) view.selected.try_emplace(index++,e);
            if (item.expired) WEAK_InvalidateAll(e->mWeakHead);
        }
        registry.Execute(names[0]);
        std::printf(" live %u",U(view.selected.size()));
        view.selected.clear();
    }
    void Paste() {
        Check(!view.frames);
        registry.Execute(names[1]);
        Check(lua_gettop(view.lua)==0);
        lua_getglobal(view.lua,"count");
        std::printf(" count %s",lua_tostring(view.lua,-1));
        lua_pop(view.lua,1);
    }
};
} // namespace unitcopy
int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return unitcopy::Run<unitcopy::Player>(argc,argv);
}
