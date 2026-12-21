#include "ai_brain_lua.h"
#include "effectcalls_fixture.h"
#include "../src/moho/EffectManager.h"
#include "../src/moho/EffectBlueprint.h"
#include "../src/moho/EffectLua.h"
#include "../src/moho/Entity.h"
#include <windows.h>

namespace effectcalls {
using namespace aibrain64;
struct Item final : CEffectInstance {
    Entity* right=nullptr;
    using CScriptObject::Attach;
    void Attach(Entity& e) override { std::printf(" F%d",&e==right); }
    void Attach(Entity& e,int bone) override { std::printf(" B%d/%d",&e==right,bone); }
    void Place(Entity&) override { std::abort(); }
    void Place(Entity&,int) override { std::abort(); }
    void Place(const gpg::Vector3&,const gpg::Vector3&) override { std::abort(); }
    void Update() override { std::abort(); }
    gpg::RType* GetClass() const override { return nullptr; }
    gpg::RRef GetDerivedObjectRef() override { return {this,nullptr}; }
    float Parameter(unsigned slot) const override { return effectcalls::Parameter(slot); }
    void SetParameter(unsigned slot,float value) override { effectcalls::Parameter(slot,value); }
    void SetParameters(unsigned slot,const float* values,unsigned count) override {
        Parameters(slot,values,count);
    }
};
struct Rules : Catalog {
    RBeamBlueprint beam;
    RBeamBlueprint* FindBeam(const RResId& id) override {
        std::printf(" [%s]",id.mName.c_str());
        return id.mName=="missing" ? nullptr:&beam;
    }
};
struct Native : IEffectManager {
    Sim sim;
    LuaInitGroups groups;
    EffectLuaBindings calls{groups,&sim};
    ScriptState vm;
    lua_State* L=vm.Get();
    Rules rules;
    Entity left,right;
    Item fx;
    CAiBrain brain;
    Army named{brain,&sim};
    Native() {
        gpg::SER_RunHelpers();
        for (auto* f=groups.sim.First();f;f=f->Next())
            if (!std::strcmp(f->Category(),"<global>")) std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        groups.sim.Apply(L);
        lua_settop(L,0);
        sim.mEffects=this;
        fx.right=&right;
        sim.mRules=&rules;
        named.mConstant.mArmyName="ARMY_7";
        named.mConstant.mIndex=6;
        sim.mArmies={&named};
        Run(vm,init);
        Check(left.CScriptObject::Attach(Global(L,"left")) && right.CScriptObject::Attach(Global(L,"right")) && fx.Attach(Global(L,"handle")));
        left.mVariable.mTransform28.position={13.375f,0,-.125f};
        right.mVariable.mTransform28.position={0,6.25f,22.5f};
        lua_settop(L,0); // first reference metatable lookup leaves the registry miss
        // The original dereferences failed emitters when writing parameters.
        Run(vm,"local t=CreateAttachedEmitters(left,0,0,{'missing-test'},true,1,{1,2,3}) "
               "assert(type(t)=='table' and next(t)==nil)");
    }
    std::string Play(const std::string& s) { Run(vm,s);return Result(vm); }
    void CreateLightParticle(const gpg::Vector3& p,const std::string& texture,const std::string& ramp,
                             float size,float lifetime,int army) override {
        float position[]{p.x,p.y,p.z};
        Light(position,texture.c_str(),ramp.c_str(),size,lifetime,army);
    }
    IEffect* CreateAtEntity(Entity& e,const char* name,int army,bool flag) override {
        return Record('e',&e==&right,0,name,army,flag) ? &fx:nullptr;
    }
    IEffect* CreateOnEntity(Entity& e,const char* name,int army,bool flag) override {
        return Record('o',&e==&right,0,name,army,flag) ? &fx:nullptr;
    }
    IEffect* CreateAttached(Entity& e,int bone,const char* name,int army,bool flag) override {
        if (!std::strcmp(name,"missing-test")) return nullptr;
        return Record('a',&e==&right,bone,name,army,flag) ? &fx:nullptr;
    }
    IEffect* CreateTrail(Entity& e,int bone,const char* name,int army,bool flag) override {
        return Record('t',&e==&right,bone,name,army,flag) ? &fx:nullptr;
    }
    IEffect* CreateDetached(Entity& e,int bone,const char* name,int army,bool flag) override {
        return Record('d',&e==&right,bone,name,army,flag) ? &fx:nullptr;
    }
    IEffect* CreateAt(const gpg::Vector3& p,const gpg::Vector3& dir,const char* name,int army,bool flag) override {
        Parameters(0,&p.x,3);
        Parameters(3,&dir.x,3);
        return Record('v',0,0,name,army,flag) ? &fx:nullptr;
    }
    IEffect* CreateCustomBeam(const BeamParameters& p) override {
        Parameters(0,&p.start.x,3);
        Parameters(3,&p.end.x,3);
        Parameter(6,p.length);
        Parameter(16,p.thickness);
        return Record('x',p.entity==&left,p.bone,p.texture.c_str(),p.army,true) ? &fx:nullptr;
    }
    CEffectInstance* CreateBeam(RBeamBlueprint* bp,int army) override {
        return Pair(-1,-1,army,bp!=nullptr) ? &fx:nullptr;
    }
    IEffect* CreateDetachedBeam(Entity& a,int first,Entity& b,int last,RBeamBlueprint* bp,int army) override {
        return AttachBeam(a,first,b,last,bp,army);
    }
    IEffect* AttachBeam(Entity& a,int first,Entity& b,int last,RBeamBlueprint* bp,int army) override {
        Check(&a==&left && &b==&right);
        return Pair(first,last,army,bp!=nullptr) ? &fx:nullptr;
    }
    void Destroy(IEffect&) override { std::abort(); }
};
} // namespace effectcalls

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return effectcalls::Cases<effectcalls::Native>(argc,argv);
}
