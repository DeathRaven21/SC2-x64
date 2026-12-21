#include "ai_brain_lua.h"
#include "unitprefetch_fixture.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitMeshLua.h"
#include "../src/moho/UnitLifecycle.h"
#include "../src/moho/EntityClass.h"
#include "../src/moho/MeshBlueprint.h"
#include "../src/moho/ScmResource.h"

namespace unitprefetch {
using namespace aibrain64;
struct Host : ResourceFactoryHost {
    inline static U released=0;
    struct Ticket : DeferredResource {
        ~Ticket() override { ++released; }
        std::string name;
        explicit Ticket(const char* n):name(n) {}
        bool IsReady() const override { return false; }
        const char* GetName() const override { return name.c_str(); }
    };
    std::vector<std::weak_ptr<DeferredResource>> pending;
    void Register(ResourceFactoryBase&) override {}
    void Unregister(ResourceFactoryBase&) override {}
    std::shared_ptr<void> Get(const char*,ResourceWatcher*,gpg::RType*) override { std::abort(); }
    std::shared_ptr<DeferredResource> Request(const char* name,gpg::RType* type) override {
        Check(type && type==gpg::RTYPE_Of<RScmResource>());
        Requested(name);
        auto ptr=std::make_shared<Ticket>(name);
        pending.push_back(ptr);
        return ptr;
    }
    ~Host() { for (auto& p:pending) Check(p.expired()); }
};
struct Rules : Catalog {
    RMeshBlueprint mesh{"model",this};
    RMeshBlueprint* FindMesh(const RResId& id) override {
        Lookup(id.mName.c_str());
        return id.mName=="model"?&mesh:nullptr;
    }
};
struct Native {
    ScriptState vm;
    Host host;
    LuaInitGroups groups;
    UnitMeshLuaBindings bindings{groups,&host};
    Rules rules;
    Sim sim;
    Unit unit;
    explicit Native(const Case& c) {
        for (U j=0;j<c.Count();++j) rules.mesh.mLODs.emplace_back().mMeshName=c.Path(j);
        auto* L=vm.Get();
        groups.sim.Apply(L);lua_settop(L,0);
        Check(UnitMethods().Get(L).Push());lua_setglobal(L,"methods");
        Run(vm,init);
        unit.mSim=&sim;sim.mRules=&rules;
        Check(unit.CScriptObject::Attach(Global(L,"unit")));
    }
    U Play(const Case& c) {
        Run(vm,c.Program());
        auto n=host.pending.size();
        if (n) Check(unit.mLifecycle && unit.mLifecycle->mMeshes.mHandles.size()==n);
        for (U i=0;i<n;++i) {
            auto& handle=unit.mLifecycle->mMeshes.mHandles[i];
            Check(handle.mData && host.pending[i].lock()==handle.mData);
        }
        if (c.seed&4) return U(n); // Also exercise ordinary unit teardown with requests pending.
        Host::released=0;
        U released=0;
        for (U i=0;i<n;++i) {
            auto& handle=unit.mLifecycle->mMeshes.mHandles[i];
            bool retain=(c.seed+i)&1,observe=(c.seed+i)&2;
            std::shared_ptr<DeferredResource> extra;
            if (retain) extra=handle.mData;
            if (!observe) host.pending[i].reset();
            handle.mData.reset();
            Check(Host::released==i+!retain);
            if (observe) Check(host.pending[i].expired()==!retain);
            released+=!retain;
            extra.reset();
            Check(Host::released==i+1 && host.pending[i].expired());
        }
        std::printf(" released=%u",released);
        return U(n);
    }
};
} // namespace unitprefetch
int main(int argc,char** argv) { return unitprefetch::Cases<unitprefetch::Native>(argc,argv); }
