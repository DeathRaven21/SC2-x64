#include "../src/moho/ClientManager.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SelectionLua.h"
#include "../src/moho/SelectionPass.h"
#include "../src/moho/UserOrder.h"
#include "blinky_fixture.h"
extern "C" {
#include <lua.h>
}

namespace blinky {
using namespace Moho;
struct Native {
    CClientManagerImpl manager{0,0,false};
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB db{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    UserEntity entities[5];
    draw::SelectionPass selection;
    LuaInitGroups groups;
    draw::SelectionLuaBindings binding{groups,orders,selection};
    ScriptState vm;

    Native() {
        for (unsigned i=0;i<5;++i) {
            entities[i].mId={ids[i]};
            orders.entities[ids[i]]=i==3?nullptr:&entities[i];
        }
        const auto& fn=*groups.user.First();
        Metadata(fn.Name(),fn.Category(),fn.Help());
        groups.user.Apply(vm.Get());
    }
    void Tick(const char* script,bool direct) {
        Verify(!vm.Run(script,"@blink"));
        Verify(!lua_gettop(vm.Get()));
        if (direct) draw::AddBlinkyBox(selection,&entities[1],10,20,30);
        for (auto& flash:selection.flashes) {
            auto* entity=flash.entity.Get();
            Verify(entity);
            Entry(entity->mId.value,flash.visible,Bits(flash.elapsed),Bits(flash.phase),
                  Bits(flash.onTime),Bits(flash.offTime),Bits(flash.duration));
        }
        selection.flashes.clear();
        for (auto& e:entities) Verify(!e.mWeakHead);
    }
};
} // namespace blinky

int main(int argc,char** argv) {
    return blinky::Run<blinky::Native>(argc,argv);
}
