#include "platoonlua_native.h"
#include "platoonorderlua_fixture.h"
#include "../src/moho/CUnitCommand.h"
#include "../src/moho/PlatoonOrderLua.h"

namespace platoonorders {
using namespace Moho;
struct Native : platoonlua64::World<PlatoonOrderLuaBindings> {
    RUnitBlueprint bp[8]{{"a",&rules},{"b",&rules},{"c",&rules},{"d",&rules},
                         {"e",&rules},{"f",&rules},{"g",&rules},{"h",&rules}};
    CUnitCommand command;
    Native() : World(init) {
        aibrain64::PutCategory(game.L,rules,"all",{1,33,65,97,129,161,193,225});
        aibrain64::PutCategory(game.L,rules,"odd",{33,97,161,225});
        aibrain64::PutCategory(game.L,rules,"unused",{0,96});
        for (U j=0;j<8;++j) {
            auto kind=ESquadClass(j%3);
            if (j<3) p[0].AddSquad(kind,"None");
            units[j].mConstant.mBlueprint=bp+j;
            p[0].Assign(units[j],kind);
        }
        aibrain64::Check(command.Attach(aibrain64::Global(game.L,"cmd")));
    }
    void Trial(U i) {
        for (U j=0;j<8;++j) {
            Member m(i,j);
            bp[j].mBlueprintOrdinal=int(m.ordinal);
            bp[j].mDefense.mAirThreatLevel=m.air;
            bp[j].mDefense.mSurfaceThreatLevel=m.surface;
            bp[j].mDefense.mEconomyThreatLevel=m.economy;
            auto& u=units[j];
            u.mVariable.mTransform28.position={m.x,m.y,m.z};
            u.mVariable.mUnknown114=m.flag==1;
            u.mVariable.mUnknown115=m.flag==2;
            u.mUnknown1A1=m.flag==3;
        }
        Values v(i);
        auto& g=p[0];
        g.mValue104=v.a;g.mValue108=v.b;g.mValue10C=v.c;g.mValue110=v.d;
        g.mFlag12D=false;
        Run("sample("+std::to_string(i)+")");
        Show(U(g.mValue104),U(g.mValue108),Bits(g.mValue10C),Bits(g.mValue110),g.mFlag12D,
             g.mTextBC.c_str(),Result());
    }
};
} // namespace platoonorders

int main(int argc,char** argv) {
    return platoonorders::Cases<platoonorders::Native>(argc,argv);
}
