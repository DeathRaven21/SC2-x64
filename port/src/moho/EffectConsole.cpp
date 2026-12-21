#include "EffectConsole.h"
#include "EffectManager.h"
#include "CommandUnits.h"
#include "Entity.h"
#include "GameRules.h"
#include "Sim.h"
#include "SimConsole.h"
#include "STIMap.h"
#include <cstdlib>

namespace Moho {
namespace {
void AddBeam(Sim& sim,const ConsoleArgs& args,SimCommandArgs context) {        // 0x738b90
    if (!context.position) return;
    static bool first=true;
    static gpg::Vector3 start{};
    if (first) {
        start=*context.position;
        first=false;
        return;
    }

    // The scratch beam holds a white texture until the call returns. The
    // parameter block sent to the manager starts with an empty texture.
    ParticleTexturePtr white(new CParticleTexture("/textures/particles/beam_white_01.dds"));
    BeamParameters beam;
    beam.start=start;
    beam.end=*context.position;
    beam.lifetime=10;
    for (std::size_t i=1;i+1<args.size();++i) {
        if (args[i]=="width") beam.thickness=float(std::atof(args[i+1].c_str()));
        else if (args[i]=="texture") beam.texture=args[i+1];
        else if (args[i]=="lifetime") beam.lifetime=float(std::atof(args[i+1].c_str()));
    }
    sim.mEffects->CreateCustomBeam(beam);
    first=true;
}

void NewEmitter(Sim& sim,const ConsoleArgs& args,SimCommandArgs context) {      // 0x740370
    if (args.size()<2 || !context.position || !HasCoordinates(*context.position)) return;
    sim.mEffects->CreateAtPosition(*context.position,args[1].c_str(),-1,true);
}

void AttachEmitter(Sim& sim,const ConsoleArgs& args,SimCommandArgs context) {   // 0x7403f0
    // The first blueprint gates the entire command. Subsequent blueprints
    // are looked up by the manager separately for every selected entity.
    if (args.size()<3 || !sim.mRules->FindEmitter(args[2]) || !context.units) return;
    for (auto* entity:context.units->mMembers) {
        for (std::size_t i=2;i<args.size();++i) {
            int bone=entity->FindBone(args[1].c_str());
            sim.mEffects->CreateAttached(*entity,bone,args[i].c_str(),-1,true);
        }
    }
}

void AddLightParticle(Sim& sim,const ConsoleArgs& args,SimCommandArgs context) { // 0x74edb0
    if (!context.position || !HasCoordinates(*context.position)) return;
    float lifetime=2,size=1;
    std::string texture;
    // The original scans every word, including values of preceding options.
    for (std::size_t i=1;i+1<args.size();++i) {
        if (args[i]=="lifetime") lifetime=float(std::atof(args[i+1].c_str()));
        if (args[i]=="size") size=float(std::atof(args[i+1].c_str()));
        if (args[i]=="texture") texture=args[i+1];
    }
    sim.mEffects->CreateLightParticle(*context.position,texture,"ramp_white_01",size,lifetime,-1);
}
} // namespace

void EFFECT_RegisterCommands() {
    static CSimConFunc beam("AddBeam",false,AddBeam);                        // 0x1077270
    static CSimConFunc create("efx_NewEmitter",false,NewEmitter);              // 0x1077520
    static CSimConFunc attach("efx_AttachEmitter",false,AttachEmitter);        // 0x1077590
    static CSimConFunc light("AddLightParticle",false,AddLightParticle);       // 0x10777e0
}
} // namespace Moho
