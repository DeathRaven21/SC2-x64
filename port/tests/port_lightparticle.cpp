#include "../src/moho/EffectManager.h"
#include "../src/moho/SimulationControl.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/SimConsoleCommands.h"
#include "../src/moho/Sim.h"
#include "../src/moho/WorldParticles.h"
#include "lightparticle_fixture.h"

namespace lightparticle {
using namespace Moho;
struct Driver {
    Sim sim;
    CEffectManagerImpl manager{sim};
    static void Setup() {
        IEffectManager* base=new CEffectManagerImpl(nullptr);
        delete base;
        Console console;
        SimConsoleCommands aliases(console);
        SIM_RegisterVariables();
        auto* alias=console.Find(name);
        auto* command=CSimConCommand::Find(name);
        Require(alias && command);
        std::printf("%s %s %u\n",alias->Name(),alias->Help(),U(command->mUnrestricted));
    }
    static void Finish() {}
    Driver() { sim.mEffects=&manager; }
    void Direct(const float* p,const char* texture,const char* ramp,float size,float lifetime,int army) {
        manager.CreateLightParticle({p[0],p[1],p[2]},texture,ramp,size,lifetime,army);
    }
    void Execute(const std::vector<const char*>& args,const float* p) {
        ConsoleArgs words(args.begin(),args.end());
        gpg::Vector3 position{p[0],p[1],p[2]};
        CSimConCommand::Find(name)->Execute(sim,words,{&position,nullptr,nullptr});
    }
    void Count() {
        auto& list=SIM_Control(sim).mWorldParticles;
        std::printf(" %d",list?int(list->particles.size()):-1);
    }
    void Show() {
        auto& list=SIM_Control(sim).mWorldParticles;
        if (!list) return;
        for (auto& p:list->particles) {
            std::printf(" ");
            Emit(Bits(p.scale));
            for (auto d:{p.position,p.velocity,p.acceleration})
                for (float x:{d.x,d.y,d.z}) Emit(Bits(x));
            Emit(Bits(p.startTime));Emit(Bits(p.lifetime));
            Require(p.parameters[4]==0); // +0x40 has no defined x86 value.
            for (U i=0;i<10;++i) if (i!=4) Emit(Bits(p.parameters[i]));
            for (float x:p.extra) Emit(Bits(x));
            for (auto& t:p.textures) Texture(t?U(t->mRefCount.load()):0,t?t->GetName().c_str():"");
            Emit(p.first);Emit(p.second);Emit(U(p.blend));Emit(U(p.z));
            Emit(U(p.flags[0])|(U(p.flags[1])<<8));
        }
    }
};
} // namespace lightparticle
int main(int argc,char** argv) { return lightparticle::Cases<lightparticle::Driver>(argc,argv); }
