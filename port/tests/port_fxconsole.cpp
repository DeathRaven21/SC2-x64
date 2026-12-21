#include "../src/moho/EffectManager.h"
#include "../src/moho/EffectBlueprint.h"
#include "../src/moho/CommandUnits.h"
#include "../src/moho/RuntimeEffect.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/SimConsoleCommands.h"
#include "../src/moho/Entity.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/Sim.h"
#include "fxconsole_fixture.h"

namespace fxconsole {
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
    Entity* entities;
    U id;
    Item(Entity* e,U number) : entities(e),id(number) {}
    gpg::RType* GetClass() const override { return nullptr; }
    gpg::RRef GetDerivedObjectRef() override { return {this,nullptr}; }
    void SetParameter(unsigned,float) override { std::abort(); }
    void Attach(Entity&) override { std::abort(); }
    void Place(Entity&) override { std::abort(); }
    void Attach(Entity& e,int bone) override { Attached(U(&e-entities),id,bone); }
    void Place(Entity&,int) override { std::abort(); }
    void Place(const gpg::Vector3&,const gpg::Vector3&) override { std::abort(); }
    void Update() override { std::abort(); }
    ~Item() override { Removed(id); }
};
struct Driver final : EmitterFactory {
    Sim sim;
    Entity entities[4];
    Rules rules;
    U count=0;
    CEffectManagerImpl manager{sim,this};
    static void Setup() {
        Console console;
        SimConsoleCommands aliases(console);
        SIM_RegisterVariables();
        for (auto* name:names) {
            auto* alias=console.Find(name);
            auto* command=CSimConCommand::Find(name);
            Require(alias && command);
            std::printf("%s %s %u\n",alias->Name(),alias->Help(),U(command->mUnrestricted));
        }
    }
    static void Finish() {}
    explicit Driver(U fidelity) {
        sim.mRules=&rules;sim.mEffects=&manager;
        manager.mFidelity=fidelity;
        Require(&manager.GetSim()==&sim);
    }
    std::unique_ptr<CEffectInstance> Create(CEffectManagerImpl& m,const gpg::Vector3& p,
                                            REmitterBlueprint& bp,int army,bool flag) override {
        Require(&m==&manager && &bp==&rules.bp);
        Parameter(p.x,p.y,p.z);
        Creation(++count,army,flag);
        return std::make_unique<Item>(entities,count);
    }
    void Blank(const float* p) {
        auto* e=dynamic_cast<CEfxEmitter*>(manager.CreateAtPosition({p[0],p[1],p[2]},nullptr,4,false));
        Require(e && !e->mBlueprint && e->mArmy==4);
        for (U i=0;i<3;++i) Require(e->Parameter(i)==p[i]);
    }
    void Execute(U k,const std::vector<const char*>& args,const float* p,U n) {
        ConsoleArgs words(args.begin(),args.end());
        CommandUnits selection;
        selection.mMembers.resize(n,nullptr);
        for (U i=0;i<n;++i) selection.mMembers[i]=entities+i;
        gpg::Vector3 position{p[0],p[1],p[2]};
        CSimConCommand::Find(names[k])->Execute(sim,words,{&position,nullptr,&selection});
    }
    void Collect() { manager.Collect(); }
};
} // namespace fxconsole
int main(int argc,char** argv) { return fxconsole::Cases<fxconsole::Driver>(argc,argv); }
