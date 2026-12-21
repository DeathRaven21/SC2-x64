#include "unit_methods.h"
#include <cstring>
#include "unitsilolua_fixture.h"
#include "../src/moho/AiSiloBuild.h"
#include "../src/moho/UnitSiloLua.h"

namespace unitsilolua {
using namespace unitmethods64;
struct Native : Scene<UnitSiloBindings> {
    CAiSiloBuildImpl silo;
    Native() : Scene("GetAntiNukeSiloAmmoCount",init) { silo.mUnit=&actor; }
    ~Native() { actor.mSiloBuild=nullptr; }
    void Play(const Trial& t) {
        actor.mSiloBuild=t.present ? &silo:nullptr;
        actor.mUnknown9B2=false;
        for (U j=0;j<3;++j) silo.mInfo[j].ammo=int(t.ammo[j]);
        actor.mVariable.mUnknown116=false;
        auto& v=actor.mUnitVariable;
        v.mFlags68[0]=true;
        v.mUnknown20=1ll<<44;
        v.mUnknown2C[3]=.5f;
        silo.mStage=ESiloBuildStage(t.ammo[1]%4);
        Sample();
        U progress;
        std::memcpy(&progress,&v.mUnknown2C[3],sizeof(progress));
        std::printf("%x %x %x %x %x ",U(silo.mStage),U(actor.mVariable.mUnknown116)<<16,
                    U(v.mFlags68[0]),U(v.mUnknown20>>32),progress);
        std::printf("%08x %08x %08x %u\n",U(silo.Ammo(0)),U(silo.Ammo(1)),U(silo.Ammo(2)),
                    U(actor.mUnknown9B2));
    }
};
} // namespace unitsilolua
int main(int argc,char** argv) { return unitsilolua::Run<unitsilolua::Native>(argc,argv); }
