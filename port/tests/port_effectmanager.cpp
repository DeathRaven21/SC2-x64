#include "../src/moho/EffectManager.h"
#include "../src/moho/EffectBlueprint.h"
#include "../src/moho/EngineStats.h"
#include "../src/moho/Entity.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/Sim.h"
#include "effectmanager_fixture.h"

namespace emgr {
using namespace Moho;
struct Rules final : RRuleGameRules {
    REmitterBlueprint bp;
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    REmitterBlueprint* FindEmitter(const std::string& name) override {
        auto mask=Lookup(name.c_str());
        bp.mHighFidelity=(mask&4)!=0;
        bp.mMedFidelity=(mask&2)!=0;
        bp.mLowFidelity=(mask&1)!=0;
        return mask==8?nullptr:&bp;
    }
};
struct Item final : CEffectInstance {
    CEffectManagerImpl& manager;
    Entity& entity;
    U id;
    Item(CEffectManagerImpl& m,Entity& e,U number) : manager(m),entity(e),id(number) {}
    gpg::RType* GetClass() const override { return nullptr; }
    gpg::RRef GetDerivedObjectRef() override { return {this,nullptr}; }
    void SetParameter(unsigned,float) override { std::abort(); }
    void Attach(Entity& e) override { Require(&entity==&e); Placement('o',id,0); }
    void Place(Entity& e) override { Require(&entity==&e); Placement('e',id,0); }
    void Attach(Entity& e,int bone) override { Require(&entity==&e); Placement('a',id,bone); }
    void Place(Entity& e,int bone) override { Require(&entity==&e); Placement('d',id,bone); }
    void Place(const gpg::Vector3& p,const gpg::Vector3& d) override {
        Require(p.x==2 && p.z==5 && d.x==3 && d.y==4);
        Placement('p',id,int(p.y));
    }
    void Update() override {
        ++EngineStats::Get().GetItem("Render_ActiveEmitters")->mValue;
        if (Advance(id)) manager.Destroy(*this);
    }
    ~Item() override { Removed(id); }
};
struct Driver final : EmitterFactory {
    Sim sim;
    Entity entity;
    Rules rules;
    U count=0;
    CEffectManagerImpl manager{sim,this};
    explicit Driver(U fidelity) {
        sim.mRules=&rules;
        manager.mFidelity=fidelity;
        Require(&manager.GetSim()==&sim);
    }
    std::unique_ptr<CEffectInstance> Create(CEffectManagerImpl& m,const gpg::Vector3& p,
                                            REmitterBlueprint& bp,int army,bool flag) override {
        Require(&m==&manager && &bp==&rules.bp && !p.x && !p.y && !p.z);
        Creation(++count,army,flag);
        return std::make_unique<Item>(m,entity,count);
    }
    IEffect* Add(U kind,int bone,const char* name,int army,bool flag) {
        if (!kind) return manager.CreateAttached(entity,bone,name,army,flag);
        if (kind==1) return manager.CreateDetached(entity,bone,name,army,flag);
        if (kind==3) return manager.CreateAtEntity(entity,name,army,flag);
        if (kind==4) return manager.CreateOnEntity(entity,name,army,flag);
        return manager.CreateAt({2,float(bone),5},{3,4,0},name,army,flag);
    }
    void Expire(IEffect* item) { manager.Destroy(*item); }
    void Collect() { manager.Collect(); }
    void Step() {
        auto& value=EngineStats::Get().GetItem("Render_ActiveEmitters")->mValue;
        value=123;
        manager.Update();
        std::printf(" =%d",value.load());
    }
};
} // namespace emgr

int main(int argc,char** argv) { return emgr::Run<emgr::Driver>(argc>1?std::atoi(argv[1]):256); }
