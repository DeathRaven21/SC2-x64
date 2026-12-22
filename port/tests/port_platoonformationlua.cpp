#include "platoonlua_native.h"
#include "platoonformationlua_fixture.h"
#include "../src/moho/PlatoonFormationLua.h"
#include "../src/moho/PlatoonTask.h"

namespace platoonformationlua {
using namespace Moho;
struct Native : platoonlua64::World<PlatoonFormationLuaBindings,count,1> {
    CTaskStage stage;
    RUnitBlueprint bp[4]{{ids[0],&rules},{ids[1],&rules},{ids[2],&rules},{ids[3],&rules}};
    Native() : World(init) {
        game.self.mTaskStages[5]=&stage;
        for (U i=0;i<4;++i) bp[i].mBlueprintOrdinal=32+i;
        aibrain64::PutCategory(game.L,rules,"mobile",{32,33});
        aibrain64::PutCategory(game.L,rules,"all",{32,33,34,35});
        p[0].AddSquad(SQUADCLASS_Unassigned,"None");
        for (U j=count;j-->0;) p[0].Assign(units[j],SQUADCLASS_Unassigned);
    }
    ~Native() { game.self.mTaskStages[5]=nullptr; }
    static void Dump(CPlatoon& group) {
        std::printf("[%s,%s]",group.mTemplateName.c_str(),group.mAI.c_str());
        for (auto* squad:group.mSquads) {
            std::printf(" %u/%s/",U(squad->mClass),squad->mFormationName.c_str());
            for (auto* entity:squad->mMembers) {
                auto* u=static_cast<Unit*>(entity);
                aibrain64::Check(u->mPlatoon==&group);
                std::printf("%u,",u->GetId().value-0x400000);
            }
        }
    }
    void Trial(Scene s) {
        for (U j=0;j<count;++j) {
            auto& u=units[j];
            auto flags=s.Flags(j);
            auto pos=s.Position(j);
            u.mVariable.mTransform28.position={pos.x,pos.y,pos.z};
            u.mConstant.mBlueprint=bp+s.Type(j);
            u.mVariable.mUnknown114=flags==1;
            u.mVariable.mUnknown115=flags==2;
            u.mUnknown1A1=flags==3;
            u.mUnitVariable.mUnknown20=U(flags==4)<<14;
        }
        Run("sample("+std::to_string(s.i)+")");
        aibrain64::Check(game.army.mPlatoons.size()==2);
        auto* group=game.army.mPlatoons[1];
        std::printf("%s ",Result().c_str());
        Dump(*group);Dump(p[0]);std::putchar('\n');
        game.army.Disband(*group);
        stage.Tick();
        aibrain64::Check(game.army.mPlatoons.size()==1);
    }
};
} // namespace platoonformationlua

int main(int argc,char** argv) {
    return platoonformationlua::Cases<platoonformationlua::Native>(argc,argv);
}
