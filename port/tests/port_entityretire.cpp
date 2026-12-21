#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/Entity.h"
#include "../src/moho/EntityAttach.h"
#include "../src/moho/EntityRuntime.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimSpawn.h"
#include "../src/moho/SimBeat.h"
#include "entityretire_fixture.h"
extern "C" {
#include <lua.h>
}

namespace retirement {
using namespace Moho;
struct Host : SimSpawnService {
    Unit* ConstructUnit(const SUnitCreationData&) override { std::abort(); }
};
struct Beat : SimBeatServices {
    void BindRules(Sim&) override {}
    void UpdatePaths(int) override {}
    void UpdateRecon(IAiReconDB&,unsigned) override {}
    void AfterRecon() override {}
    void AfterEntities() override {}
    void UpdateDecals(Sim&) override {}
    void UpdateChecksum(Sim&) override {}
};
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    SpatialDB grid{32,32};
    STIMap terrain{32,32};
    gpg::BitArray2D mask{32,32};
    BuildOccupancy map{terrain,mask,mask,&grid};
    Sim sim;
    EntityDB db;
    Beat beat;
    std::unique_ptr<Host> host=std::make_unique<Host>();
    Entity* objects[4]{};
    EntId ids[4]{};
    Native() {
        CScriptObject::Register(L);
        lua_settop(L,0);
        sim.mLua=L;
        sim.mOccupancy=&map;
        sim.mEntities=&db;
        sim.mBeatServices=&beat;
        sim.mStopped=true;
    }
    void Begin(U) { Check(!vm.Run(Init,"@new")); }
    void Create(U j,U i,bool report=true) {
        char source[]="item=make(0)";
        source[10]+=char(j);
        Check(!vm.Run(source,"@create"));
        lua_getglobal(L,"item");
        ids[j]=db.Allocate(0x10000000);
        auto owned=std::make_unique<Entity>(sim,LuaObject(L,-1),ids[j]);
        if (report) Print(U(lua_gettop(L)));
        lua_settop(L,0);
        auto* e=objects[j]=host->Adopt(std::move(owned));
        Check(e && db.Find(ids[j])==e && sim.mSpawn==host.get());
        e->mThread->mPending=int(i+j+2);
        if ((i>>j)&1) e->mThread->StartWaiting();
        for (U k=0;k<(i+j*3)%8;++k) e->mSpatial->lights.push_back({k,1000*i+100*j+k});
    }
    void Join(U child,U parent,U i) {
        VTransform offset{{1,0,0,0},{float(i),float(child),-2.f}};
        Print(U(AttachEntity(*objects[child],*objects[parent],int(i+parent),int(child+3),offset)));
    }
    void Separate(U child,U parent) { Print(U(DetachEntity(*objects[child],*objects[parent]))); }
    void Show(U j) {
        auto& e=*objects[j];
        Print(U(EntityChildren(e).size()));
        Print(e.mParent.Get()?e.mParent.Get()->mConstant.mEntity.value:~0u);
        Print(U(e.mThread->mPending));Print(U(e.mThread->mWaiting));
        Print(U(e.mParentBone));Print(U(e.mBone));
        const auto& r=e.mAttachOffset.rotation;
        const auto& p=e.mAttachOffset.position;
        for (float f:{r.w,r.x,r.y,r.z,p.x,p.y,p.z}) Print(Bits(f));
    }
    void Destroy(U j) {
        auto& e=*objects[j];
        MarkDestroyed(e);
        Check(sim.mDestroyed.size()==1 && sim.mDestroyed.front()==&e);
        auto count=host->ActiveCount();
        if (j&1) SIM_Advance(sim,1);
        else beat.DestroyEntity(e);
        Check(!host->Retire(e) && sim.mDestroyed.empty() && host->ActiveCount()==count-1);
        Check(e.mUnknown1A2 && e.mSpatial->lights.empty() && db.Find(ids[j])==&e);
        Print(U(db.mDeferred.size()));
        objects[j]=nullptr;
    }
    void Update() {
        db.Update();
        for (U j=0;j<4;++j) Check(db.Find(ids[j])==objects[j]);
    }
    void InsertLight(U id,U offset,U source) {
        auto& list=sim.mRemovedLights;
        auto at=list.begin()+offset%(list.size()+1);
        if (source && !list.empty()) list.insert(at,list[source%list.size()]);
        else list.insert(at,id);
    }
    void End() {
        for (auto id:sim.mRemovedLights) Print(id);
        sim.mRemovedLights.clear();
        lua_getglobal(L,"events");
        std::printf("%s\n",lua_tostring(L,-1));
        lua_pop(L,1);
        sim.mStage958.Tick();
        Check(!lua_gettop(L));Check(!host->ActiveCount());Check(sim.mDirty.mPrev==&sim.mDirty);
    }
    void Shutdown() {
        Check(!host->Adopt(nullptr));
        Begin(0);
        for (U i=0;i<3;++i) Create(i,0,false);
        auto badId=db.Allocate(0x10000000);
        auto rejected=std::make_unique<Entity>(sim,badId,1);
        MarkDestroyed(*rejected);
        Host other;
        try { other.Adopt(std::move(rejected));Check(false); }
        catch (const std::logic_error&) {}
        Check(!db.Find(badId) && sim.mDestroyed.empty() && sim.mSpawn==host.get());
        ScopedWeakPtr<Entity> saved(objects[0]),deferred(objects[1]);
        MarkDestroyed(*objects[0]);
        Check(host->Retire(*objects[1]));
        host.reset();
        Check(!sim.mSpawn && !saved.Get() && deferred.Get() && sim.mDestroyed.empty());
        Check(!db.Find(ids[0]) && !db.Find(ids[2]));
        db.Update();
        Check(!deferred.Get());
        sim.mStage958.Tick();
        Entity borrowed(&sim);
        beat.DestroyEntity(borrowed);
        Check(borrowed.mUnknown1A2 && db.mDeferred.empty());
    }
};
} // namespace retirement
int main(int argc,char** argv) { return retirement::Cases<retirement::Native>(argc,argv); }