#include "addbeam_fixture.h"
#include "../src/moho/RuntimeEffect.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/SimConsoleCommands.h"
#include "../src/moho/Sim.h"
#include "../src/moho/InstanceCounter.h"

namespace addbeam {
using namespace Moho;
using floats::Bits;
struct Manager : IEffectManager {
    U which;
    IEffect* CreateAttached(Entity&,int,const char*,int,bool) override { std::abort(); }
    IEffect* CreateDetached(Entity&,int,const char*,int,bool) override { std::abort(); }
    void Destroy(IEffect&) override { std::abort(); }
    IEffect* CreateCustomBeam(const BeamParameters& p) override {
        U fields[]{p.entity!=nullptr,U(p.bone),U(p.army),Bits(p.start.x),Bits(p.start.y),
                   Bits(p.start.z),Bits(p.end.x),Bits(p.end.y),Bits(p.end.z),Bits(p.lifetime),
                   Bits(p.thickness),Bits(p.length)};
        U tail[]{Bits(p.color[0]),Bits(p.color[1]),Bits(p.color[2]),Bits(p.color[3]),
                 Bits(p.uShift),Bits(p.vShift),Bits(p.repeat),U(p.blend)};
        Output(which,fields,p.texture.c_str(),tail);
        return nullptr;
    }
};
struct Native {
    Manager managers[2];
    Sim sims[2];
    CSimConCommand* command;
    Native() {
        Console console;
        SimConsoleCommands aliases(console);
        SIM_RegisterVariables();
        auto* alias=console.Find(name);
        command=CSimConCommand::Find(name);
        Require(alias && command);
        std::printf("%s %s %u\n",alias->Name(),alias->Help(),U(command->mUnrestricted));
        for (U i=0;i<2;++i) {
            managers[i].which=i;
            sims[i].mEffects=&managers[i];
        }
        InstanceCounter count{"class Moho::IEffect"};
        gpg::DListNode head;
        {
            CEfxBeam beam;
            beam.MoveToTailOf(&head);
            Require(!head.Empty() && count.Update(0)==1);
        }
        Require(head.Empty() && count.Update(0)==0);
    }
    void Execute(U i,const Args& args,const Vec& p) {
        command->Execute(sims[i],ConsoleArgs(args.begin(),args.end()),{&p,nullptr,nullptr});
    }
};
} // namespace addbeam

int main(int argc,char** argv) {
    return addbeam::Run<addbeam::Native>(argc,argv);
}
