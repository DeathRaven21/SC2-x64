#include "ai_brain_lua.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/SimSpatialLua.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "simrect_fixture.h"

namespace simrect {
using namespace Moho;
static gpg::Vector3 V(Point p) { return {p.x,p.y,p.z}; }
struct Native {
    ScriptState vm;
    Sim sim;
    SpatialDB db{64,64};
    STIMap terrain{64,64};
    gpg::BitArray2D mask{64,64};
    BuildOccupancy space{terrain,mask,mask,&db};
    Entity others[count];
    Unit units[count];
    Entity* items[count]{};
    std::unique_ptr<SpatialEntry> entries[count];
    LuaInitGroups groups;
    SimSpatialLuaBindings forms{groups,&sim};
    Native() {
        auto* L=sim.mLua=vm.Get();
        sim.mOccupancy=&space;
        for (auto* f=groups.sim.First();f;f=f->Next())
            std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        groups.sim.Apply(L);
        aibrain64::Run(vm,Init());
        for (U i=0;i<count;++i) {
            auto* e=items[i]=IsUnit(i) ? static_cast<Entity*>(&units[i]):&others[i];
            aibrain64::Check(e->CScriptObject::Attach(aibrain64::Global(L,Name(i).c_str())));
            lua_settop(L,0);
            entries[i]=std::make_unique<SpatialEntry>(db,Layer(i),e);
        }
    }
    void Update(U i,Point position,Box box) {
        items[i]->mVariable.mTransform28.position=V(position);
        entries[i]->Update({V(box.low),V(box.high)});
    }
    std::string Run(const char* text) {
        aibrain64::Run(vm,text);
        return aibrain64::Result(vm);
    }
};
} // namespace simrect

int main(int argc,char** argv) {
    return simrect::Cases<simrect::Native>(argc,argv);
}
