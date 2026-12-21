#include "freshspawn_native.h"
#include "../src/moho/Prop.h"
#include "../src/moho/PropCreate.h"
#include "../src/moho/PropLua.h"
#include "proplua_fixture.h"

namespace bounded {
using namespace Moho;
using armycreate::Show;
struct Native {
    Sim& s;
    EntityDB& db;
    Prop* last=nullptr;
    explicit Native(Sim& sim) : s(sim),db(*sim.mEntities) {
        Verify(PropMethods().Get(s.mLua).Push());
        lua_setglobal(s.mLua,"prop_methods");
    }
    void Add(const float* pose,U tick,float mass,const char* text) {
        VTransform frame;
        std::memcpy(&frame,pose,28);
        s.mTick=int(tick);
        last=CreateProp(s,"rock",frame,1,true);
        Verify(last && last->mBoundedHandle==-1);
        last->mReclaimMass=mass;
        Run(s.mLua,text);
        Show(last->mConstant.mEntity.value);
        Show(last->mBoundedHandle);Show(last->mPriority);Show(last->mPriorityTick);
    }
    U Size() const { return U(db.mHeap.size()); }
    U Last() const { return U(db.mIndices.at(last->mBoundedHandle)); }
    U Destroyed() const { return U(s.mDestroyed.size()); }
    void Row(U i) const {
        auto& row=db.mHeap.at(i);
        auto* prop=row.entity.Get()->AsProp();
        Verify(prop && prop->mBoundedHandle==row.handle && db.mIndices.at(row.handle)==int(i));
        Show(row.first);Show(row.second);Show(row.handle);Show(prop->mConstant.mEntity.value);
    }
    void Remove(U i) {
        Verify(s.mSpawn->Retire(*db.mHeap.at(i).entity.Get()));
        db.Update();
    }
    void Expired() {
        // Native script checks for expired and unbound receivers.
        Run(s.mLua,expired);
        Run(s.mLua,"assert(not pcall(prop_methods.AddBoundedProp, {}, 2)) "
                   "assert(not pcall(prop_methods.GetMassValue, 42))");
    }
};
static void Test(U n) {
    bindtest::EntitiesSession catalog(records);
    catalog.Publish();
    Plan d;
    ScriptState source;
    HeightMap heights(d.map.w,d.map.h);
    LaunchInfoNew launch;
    freshgame::Prepare(launch,source,d,&heights);
    launch.mCommandSources.push_back({0,"host",0});
    LuaInitGroups groups;
    UnitEconomyBindings methods(groups);
    PropLuaBindings props(groups);
    for (auto* method=groups.sim.First(); method; method=method->Next()) {
        if (!std::strcmp(method->Category(),"Prop"))
            std::printf("%s [%s] [%s]\n",method->Name(),method->Category(),method->Help());
    }
    mapbdf::Reader input;
    CDiskWatchHost watch;
    SimBoot boot;
    SimInit init{mapcosts::source,&groups,&input,nullptr,false,Script,{}};
    SimSessionOptions options;
    options.noProps=true;
    options.watch=&watch;
    boot.Launch(launch,*catalog.rules,init,options);
    auto& s=boot.State();
    Run(s.mLua,Check());
    Native driver(s);
    Cases::Run(driver,n);
    boot.DestroySession();
    s.mEntities->Update();
    Verify(!ActivePropInstances() && s.mEntities->mHeap.empty());
    Trace(s.mLua);
    std::putchar('\n');
}
} // namespace bounded

int main(int argc,char** argv) {
    using namespace bounded;
    bindtest::Entities host;
    DISK_SetFileSystem(std::make_unique<freshproduction::Files>());
    Register();
    RULES_RegisterReflection();
    UNIT_RegisterBlueprintReflection();
    gpg::SER_RunHelpers();
    Test(argc>1?U(std::atoi(argv[1])):1152);
}
