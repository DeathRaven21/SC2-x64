#include "../src/moho/EntityDB.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/ThreadDispatch.h"
#include "../src/moho/UIConsole.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UserMesh.h"
#include "unitscale_fixture.h"

namespace unitscale {
using namespace Moho;
struct Native : IConOutputHandler,ISpec,ISTIDriver {
    Sim sim;
    ScriptState vm;
    EntityDB db;
    Unit unit;
    Entity prop;
    UserUnit users[2];
    UserMesh meshes[2];
    RUnitBlueprint definitions[2]{{"unit0",this},{"unit1",this}};
    UIConsole& ui=UIConsole::Get();
    SimConsoleContext view;
    UIConsole::Session binding{ui,sim,view,[this](const UserEntity& e) {
        return &meshes[&e==&users[0]?0:1];
    }};
    std::shared_ptr<RScmResource> mesh;
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    unsigned DoSimCommand(const SimConsoleRequest&) override { std::abort(); }
    void Output(const char* s) override { Message(s); }
    static void Start() {
        MainThreadDispatcher().RegisterCurrentThread();
        SIM_RegisterVariables();
        auto* step=Console::Get().Find("ren_ScaleStep");
        Check(step);
        std::printf("%s %s %08x\n",step->Name(),step->Help(),Bits(UIConsole::Get().scaleStep));
    }
    static void Finish() {
        Check(!SimConsoleCommands::Get().context.session && SimConsoleCommands::Get().context.selected.empty());
    }
    explicit Native(const Plan& p) {
        auto& bytes=scmtest::file;
        mesh=RScmResource::Create("test.scm",gpg::CopyMemBuffer(bytes.data(),U(bytes.size())));
        Check(bool(mesh));
        Check(!vm.Run(setup,"@scale"));
        sim.mEntities=&db;
        unit.mConstant.mEntity.value=p.Id(0);
        prop.mConstant.mEntity.value=p.Id(1);
        Check(db.Index(unit) && db.Index(prop));
        unit.mActor=std::make_unique<CAniActor>();
        *unit.mActor->mPose=CAniPose(.75f,mesh);
        view.lua=vm.Get();
        view.session=p.Connected()?this:nullptr;
        for (U j=0;j<2;++j) {
            users[j].mId.value=p.Id(j);
            definitions[j].mBlueprintId=p.Name(j);
            users[j].mBlueprint=&definitions[j];
            meshes[j].body.emplace();
            meshes[j].body->axes={p.Scale(j),3,-4};
            meshes[j].body->primary=mesh;
            if (j<p.Count()) view.selected.try_emplace(j,&users[j]);
        }
        AddConsoleOutputHandler(*this);
    }
    ~Native() {
        view.selected.clear();
        view.lua=nullptr;
        view.session=nullptr;
        db.Unindex(unit);
        db.Unindex(prop);
    }
    void Step(const char* text) {
        Console::Get().Execute(text);
        std::printf(" %08x",Bits(ui.scaleStep));
    }
    void Execute(U i,const char* value) {
        auto* cmd=CSimConCommand::Find(names[i]);
        Check(cmd && !cmd->mUnrestricted);
        ConsoleArgs args{names[i]};
        if (value) args.push_back(value);
        cmd->Execute(sim,args,{});
        for (auto& m:meshes) {
            auto scale=m.Scale();
            Axes(Bits(scale.x),Bits(scale.y),Bits(scale.z));
        }
        const auto& pose=unit.mActor->mPose;
        Check(pose->mBoneCount==int(pose->mBones.size()));
        Actor(Bits(pose->mScale),U(pose->mBoneCount),pose==unit.mActor->mPrevious,pose->mMesh==mesh,U(pose.use_count()));
    }
};
} // namespace unitscale
int main(int argc,char** argv) {
    return unitscale::Compare<unitscale::Native>(argc>1?std::atoi(argv[1]):512);
}
