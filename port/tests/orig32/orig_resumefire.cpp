#include "unitfire.h"
#include "attacker_tasks.h"
#include "entity_category.h"
#include "weapon.h"
#include "../resumefire_fixture.h"

namespace unitfire {
struct Saved : Driver {
    U stageType=0,attackerType=0,methodsWithLocator[52]{};
    Saved() {
        // The unit factory registered its script, blueprint and task bases.
        // Add just the missing serialization descriptors and helper nodes.
        for (U f:{0x51c3f0,0x51c5f0,0x1067040,0x10670a0,0x1067310,
                  0x406610,0x4067d0,0x406ca0,0x4079c0,0x4083b0,0x408860,0x408a30,
                  0x409050,0x408bb0,0x40a1e0,0x10985e0,0x10657f0,0x1065810,0x1065850,
                  0x1065870,0x10658a0,0x10658e0,0x1065920,0x1065940,0x1065970,0x10659b0,
                  0x10659f0,0x1065a10,0x1065a40,0x1065a80,0x1065ac0,0x1065ae0,0x1065b10,
                  0x1065b50,0x1065b90,0x1065bb0,0x1065be0,0x1065c20,0x1065c60,0x1065c80,
                  0x1065cb0,0x1065cf0,0x1065d30,0x1065d50,0x1065d80,0x1065dc0,
                  0x1065e00,0x1065e20,0x1065e60,0x1065e90,0x1065ed0,
                  0x1066260,0x10663c0,0x1066400,0x1066420,0x1066460}) Call(f);
        category32::RegisterCategory();
        weapon32::RegisterWeapon();
        attacker32::RegisterTypes();
        attacker32::RegisterTasks();
        for (U f:{0x106fe10,0x106fe30,0x106fe70,0x106fe90,0x107fdd0,0x1098040,0x1098090,
                  0x107c500,0x107c520,0x107c560,0x107c580,0x107c5c0,0x107c5e0,
                  0x107c640,0x107c680,0x107c9a0,0x107c9c0,0x107ca10,0x106fb10,0x106fb50,
                  0xb661b0}) Call(f);
        stageType=bvser32::Lookup(0x151d28c);
        attackerType=bvser32::Lookup(0x1545e44);
        Word(active[0].b)=0x135d6c8;
        Word(sim)=0x1381b24;
        // Preserve the mock calls and provide the game's typeid locator.
        methodsWithLocator[0]=Word(0x135eaf0);
        std::memcpy(methodsWithLocator+1,rules.methods,sizeof rules.methods);
        rules.vt=methodsWithLocator+1;
    }
    template<class A> void Roots(A& a,bool read,U shooter,U victim) {
        auto bind=[&](U p,U type){ cmdlist32::Bind(a,read,p,bvser32::Lookup(type)); };
        bind(P(vm.wrapper),0x1530854);
        bind(shooter,0x1541984);
        bind(victim,0x1541984);
        bind(sim,0x153feb4);
        bind(P(&rules),0x1535524);
        bind(active[0].b,0x153a3dc);
        bind(projectile,0x15377c0);
        cmdlist32::Bind(a,read,P(&army.stages[2]),stageType);
    }
    void Expose(U p) {
        U w=Word(p+0x44);
        Check(w!=0);
        blueprint32::Set(vm.Get(),reinterpret_cast<U*>(w+0x30),"active");
    }
    void Checkpoint(U shooter,U victim) {
        U& p=Word(shooter+0x848);
        auto& external=army.stages[2];
        Expose(p);
        blueprint32::Run(vm,PrepareCheckpoint);
        FILE* file=std::fopen("resumefire32.tmp","w+b");
        Check(file!=nullptr);
        U owner[2]{};
        {
            bvser32::Writer a(file);
            Roots(a,false,shooter,victim);
            U ref[]{p,attackerType};
            Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),2,P(owner)});
            a.Write(stageType,&external);
        }
        external.Destroy();
        Call(0x69d060,{},{p});p=0;
        std::rewind(file);
        for (int c;(c=std::fgetc(file))!=EOF;) std::printf("%02x",c);
        std::rewind(file);
        {
            bvser32::Reader a(file);
            Roots(a,true,shooter,victim);
            U info=Call(0xb66610,{},{P(&a),P(owner)});
            p=Word(info);
            Check(p && Word(info+4)==attackerType);Word(info+16)=2;
            a.Read(stageType,&external);
        }
        Check(std::fgetc(file)==EOF);std::fclose(file);
        Check(Word(p+64)==shooter && Word(p+72)!=0);
        Expose(p);
        blueprint32::Run(vm,VerifyCheckpoint);
    }
    void Test(const Sample&) {
        Battle([this](U src,U other){ Checkpoint(src,other); });
    }
};
} // namespace unitfire
int main(int argc,char** argv) {
    int rc=RunSpawnFixture<unitfire::Saved>(argc,argv);
    if (!rc && std::remove("resumefire32.tmp")) return 2;
    return rc;
}
