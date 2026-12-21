#include "../src/moho/AnimControl.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/DoScript.h"
#include "../src/moho/EntityAnimationLua.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/Prop.h"
#include "../src/moho/ResourceManager.h"
#include "../src/moho/ScaResource.h"
#include "../src/moho/ScmFactory.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UserMesh.h"
#include "../src/moho/VirtualFileSystem.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace {
using namespace Moho;
struct Manager final : CClientManagerImpl {
    Manager() : CClientManagerImpl(0,0,false) {}
    void Broadcast(const CMessage&) override { std::abort(); }
};
struct Rules final : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};

void Check(bool ok,const char* why) {
    if (!ok) throw std::runtime_error(why);
}

void Play(ResourceManager& resources,const std::string& stem,int spin=0) {
    ScriptState vm;
    auto* L=vm.Get();
    Sim sim;
    sim.mLua=L;
    sim.mTick=50;
    CScriptObject::Register(L);
    RegisterDoScript(L);
    LuaInitGroups groups;
    EntityLuaBindings entities(groups);
    EntityAnimationLuaBindings animations(groups,&resources);
    groups.sim.Apply(L);
    lua_settop(L,0);
    auto run=[&](const char* code) {
        if (vm.Run(code,"@stockanim")) throw std::runtime_error(lua_tostring(L,-1));
        Check(!lua_gettop(L),"Lua stack");
    };
    // Only the base class and module import are fixture code. The registered
    // entity methods are called by the stock prop's own OnCreate body.
    run(R"lua(
        local base={OnCreate=function(self) self.started=true end}
        setmetatable(base,{__index=moho.entity_methods})
        function import(name)
            if name=='/lua/system/utilities.lua' then
                return {GetRandomInt=function(lo,hi) assert(lo==1 and hi==3) return spin end}
            end
            assert(name=='/lua/sim/Prop.lua')
            return {Prop=base}
        end
        function Class(parent)
            return function(m) return setmetatable(m,{__index=parent}) end
        end
    )lua");
    lua_pushinteger(L,spin);
    lua_setglobal(L,"spin");
    Check(DoScript(L,(stem+"_script.lua").c_str()),"stock prop script");
    run("object=setmetatable({},{__index=TypeClass})");
    Manager manager;
    CMarshaller send(manager);
    CSimDriver driver(send);
    UserCommandDB commands(0);
    SimConsoleContext view;
    UserOrderContext orders(driver,commands,view);
    Rules rules;
    orders.rules=&rules;
    RMeshBlueprint model("prop",&rules);
    auto& level=model.mLODs.emplace_back();
    level.mMeshName=stem+"_lod0.scm";
    level.mLODCutoff=10000;
    level.mMaterialSets.emplace_back().mMaterials.resize(1);
    Prop prop(&sim);
    prop.mConstant.mEntity={0x2ff00026};
    prop.mUnknown244=VIZMODE_Always;
    auto& v=prop.mVariable;
    v.mMesh=&model;
    v.mScmResource=GetScmResource(resources,level.mMeshName.c_str());
    Check(bool(v.mScmResource),"stock prop mesh");
    v.mTransform28.position=v.mTransform44.position={64,0,64};
    v.mUnknown0C={.1f,.1f,.1f};
    lua_getglobal(L,"object");
    Check(prop.CScriptObject::Attach(LuaObject(L,-1)),"script object");
    lua_pop(L,1);
    run("object:OnCreate() assert(object.started)");
    Check(v.mUserAnimations.size()==1,"OnCreate animation");
    auto& request=v.mUserAnimations.front();
    auto id=request.mId;
    Check(request.mAnimation && request.mLooping && request.mRate==1 && request.mStartTick==50,"clip request");
    if (spin) Check(request.mAnimation->mName.find("0"+std::to_string(spin)+".")!=std::string::npos,
                    "windmill variant");
    auto duration=request.mAnimation->Header().duration;
    Check(duration>0,"clip duration");

    UserFrameReceiver receiver(orders,128,128);
    SimFrame frame;
    frame.mTick=sim.mTick;
    PublishEntity(frame,prop);
    receiver.Apply(frame);
    auto& record=receiver.Entries().at(prop.mConstant.mEntity.value);
    Check(record.data.mUserAnimations.size()==1 && record.data.mUserAnimations[0].mId==id,"player frame");
    Check(RemoveUserThreadAnimation(prop,id) && v.mUserAnimations.empty(),"remove");
    UserMesh mesh;
    draw::Camera camera;
    std::vector<SkinMatrix> first;
    bool moved=false;
    for (int i=0;i<=8;++i) {
        float time=duration*float(i)/8.f;
        auto tick=unsigned(time*10);
        float fraction=time*10-float(tick);
        Check(mesh.Update(record,resources,camera,50+tick,fraction),"mesh update");
        Check(mesh.Animated() && !mesh.palette.empty() && mesh.pose.mUserControls.size()==1,"animated palette");
        if (!i) first=mesh.palette;
        Check(first.size()==mesh.palette.size(),"palette length");
        for (size_t j=0;j<first.size();++j) {
            float a[12],b[12];
            std::memcpy(a,&first[j],sizeof a);
            std::memcpy(b,&mesh.palette[j],sizeof b);
            for (unsigned f=0;f<12;++f) {
                Check(std::isfinite(b[f]),"pose component");
                if (std::fabs(a[f]-b[f])>.0001f) moved=true;
            }
        }
    }
    Check(moved,"stationary skin matrices");
    SimFrame next;
    next.mTick=++sim.mTick;
    PublishEntity(next,prop);
    receiver.Apply(next);
    Check(mesh.Update(record,resources,camera,next.mTick,1) && !mesh.Animated(),"static after removal");
    std::printf("ok %s %.3fs bones %zu\n",stem.c_str(),duration,first.size());
}
} // namespace

int main(int argc,char** argv) {
    if (argc!=3) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Prop::RegisterReflection();
        SCM_RegisterReflection();
        SCA_RegisterReflection();
        ResourceManager resources;
        CScmResourceFactory meshes(&resources);
        CScaResourceFactory animations(&resources);
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        DISK_GetFileSystem()->AddSearchPath("lua.old","/",false);
        DISK_GetFileSystem()->AddSearchPath(argv[1],"/",false);
        DISK_GetFileSystem()->AddSearchPath(argv[2],"/",false);
        resources.Initialize();
        for (auto* stem:{"/props/Structures/mp_201_tubeprop/MP_201_tubeprop",
                         "/props/Structures/MP_204_Fan01/MP_204_Fan01",
                         "/props/Structures/U01_satellite/U01_satellite",
                         "/props/Cranes/UEF_Driller/driller01"})
            Play(resources,stem);
        for (int spin=1;spin<=3;++spin) Play(resources,"/props/Structures/windmill/windmill",spin);
        AnimControl::ClearBoneCache();
        resources.Shutdown();
        DISK_SetFileSystem(nullptr);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"stock animation failed: %s\n",e.what());
        return 1;
    }
    return 0;
}
