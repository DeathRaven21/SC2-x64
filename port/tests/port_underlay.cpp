#include "ai_brain_lua.h"
#include "underlay_fixture.h"
#include "../src/moho/BatchCache.h"
#include "../src/moho/BatchFactory.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitMeshLua.h"
#include "../src/moho/EntityClass.h"

namespace underlay {
using namespace aibrain64;
struct Host final : ResourceFactoryHost {
    void Register(ResourceFactoryBase&) override {}
    void Unregister(ResourceFactoryBase&) override {}
    std::shared_ptr<void> Get(const char* path,ResourceWatcher* watcher,gpg::RType* type) override {
        Check(!watcher && type==gpg::RTYPE_Of<SBatchTextureData>());
        unsigned char bytes[256];
        if (!Load(path,bytes)) return {};
        auto data=std::make_shared<SBatchTextureData>();
        Check(data->Assign(16,16,bytes,64));
        return data;
    }
};
struct Native {
    Host host;
    ScriptState vm;
    LuaInitGroups groups;
    UnitMeshLuaBindings bindings{groups,&host};
    Sim sim;
    Unit units[2];
    Native() {
        for (auto* p=groups.sim.First();p;p=p->Next())
            if (!std::strcmp(p->Name(),"SetStrategicUnderlay")) Info(p->Name(),p->Category(),p->Help());
        auto* L=vm.Get();
        groups.sim.Apply(L);
        lua_settop(L,0);
        Check(UnitMethods().Get(L).Push());
        lua_setglobal(L,"methods");
        aibrain64::Run(vm,init);
        for (U i=0;i<2;++i) {
            units[i].mSim=&sim;
            Check(units[i].CScriptObject::Attach(Global(L,i?"two":"one")));
        }
    }
    void Apply(const std::string& code,bool reset) {
        if (reset) for (auto& u:units) u.mDirty.Unlink();
        aibrain64::Run(vm,code);
        for (auto& u:units) {
            auto& p=u.mVariable.mStrategicIcon;
            if (!p) std::printf(" none");
            else Icon(p->Name().c_str(),U(p.use_count()),p->width,p->height,p->border);
        }
        std::printf(" dirty");
        auto* root=&sim.mDirty;
        for (auto* p=root->mNext;p!=root;p=p->mNext) {
            Check(p==&units[0].mDirty || p==&units[1].mDirty);
            std::printf("%d",p==&units[1].mDirty);
        }
    }
};
} // namespace underlay
int main(int argc,char** argv) {
    return underlay::Run<underlay::Native>(argc,argv);
}
