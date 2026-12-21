#include "beamcleanup_fixture.h"
#include "../src/moho/WeaponBeam.h"
#include "../src/moho/Entity.h"
#include "../src/moho/EntityScript.h"
#include "../src/moho/LuaCallObserver.h"
#include "../src/moho/ScriptState.h"
#include <stdexcept>

namespace beamcleanup {
using namespace Moho;
struct Native {
    Entity entities[3];
    ScopedWeakPtr<Entity> sentinels[3];
    std::vector<BeamHit> hits;
    void Fill(Plan plan) {
        hits.resize(plan.Count());
        for (U i=0;i<hits.size();++i) {
            if (U id=plan.Target(i,0)) hits[i].target.mEntity.Set(&entities[id-1]);
            if (U id=plan.Target(i,1)) hits[i].entity.Set(&entities[id-1]);
        }
        for (U j=0;j<3;++j) sentinels[j].Set(&entities[j]);
    }
    void Trace() {
        for (U j=0;j<3;++j) {
            U n=0;
            for (auto* v=entities[j].mWeakHead;v;v=v->mNext) {
                Check(v->mOwner==&entities[j].mWeakHead && n<80);
                ++n;
            }
            Check(entities[j].mWeakHead==&sentinels[j]);
            std::printf(" %u",n);
        }
    }
    void Drop(Plan plan) {
        if (plan.i%3==1) hits.clear();
        if (plan.i%3==2) while (!hits.empty()) hits.pop_back();
        std::vector<BeamHit>{}.swap(hits);
        Check(hits.empty() && !hits.capacity());
    }
};
struct Observer final : LuaCallObserver {
    bool failed=false;
    void OnError(const char* method,const char* reason) noexcept override {
        failed=!std::strcmp(method,"OnImpact") && std::strstr(reason,"beam test failure");
    }
};
static void Errors() {
    std::vector<BeamHit> hits;
    try { hits.reserve(hits.max_size()+1);std::abort(); }
    catch (const std::length_error&) {}
    ScriptState vm;
    auto* L=vm.Get();
    CScriptObject::Register(L);
    Check(!vm.Run("beam={OnImpact=function() error('beam test failure') end}","@beamtest"));
    Entity beam;
    lua_getglobal(L,"beam");
    Check(beam.CScriptObject::Attach(LuaObject(L,-1)));
    int top=lua_gettop(L);
    auto* head=beam.mWeakHead;
    Observer observer;
    CallEntityMethod(beam,"OnImpact","Air",LuaObject{});
    Check(observer.failed && lua_gettop(L)==top && beam.mWeakHead==head);
    lua_pop(L,1);
}
} // namespace beamcleanup
int main(int argc,char** argv) {
    beamcleanup::Errors();
    return beamcleanup::Run<beamcleanup::Native>(argc,argv);
}
