#include "../src/moho/Entity.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/MeshBlueprint.h"
#include "../src/moho/Sim.h"
#include "../src/moho/UIConsole.h"
#include "../src/moho/UserOrder.h"
#include "gpg/Log.h"
#include "meshselect_fixture.h"

namespace meshselect {
using namespace Moho;
struct Native final : ISpec,ISTIDriver {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    unsigned DoSimCommand(const SimConsoleRequest&) override { std::abort(); }
    RMeshBlueprint mesh{"texture",this};
    Sim sim;
    EntityDB db;
    Entity entities[4];
    UserUnit users[4];
    UserEntity prop;
    SimConsoleContext view;
    Console console;
    UIConsole ui{console,view};
    UIConsole::Session session{ui,sim,view,{}};
    explicit Native(Plan p) {
        if (!p.i) for (auto* name:commands) {
            auto* cmd=console.Find(name);
            Check(cmd && Console::Get().Find(name));
            std::printf(" %s %s",cmd->Name(),cmd->Help());
        }
        sim.mEntities=&db;
        view.session=p.Session()?this:nullptr;
        mesh.mLODs.resize(p.Lods());
        for (U j=0;j<p.Lods();++j) {
            auto& sets=mesh.mLODs[j].mMaterialSets;
            sets.resize(j?5:p.Sets());
            for (U k=0;k<sets.size();++k) sets[k].mName=names[k];
        }
        for (U j=0;j<4;++j) {
            auto& entity=entities[j];
            entity.mSim=&sim;
            entity.mConstant.mEntity.value=p.Id(j);
            entity.mVariable.mMesh=p.Model(j)?&mesh:nullptr;
            entity.mVariable.mUnknown110=98;
            entity.mVariable.mUnknown119=p.Show(j);
            Check(db.Index(entity));
            UserEntity* actor=j==2?&prop:&users[j];
            actor->mId.value=p.Id(j);
            if (p.Select(j)) view.selected.try_emplace(j,actor);
        }
        if (p.Expired()) view.selected.try_emplace(4);
    }
    ~Native() {
        view.selected.clear();
        for (auto& entity:entities) db.Unindex(entity);
    }
    void Execute(const char* s) {
        console.Execute(s);
        std::printf(" %u",U(view.selected.size()));
        for (auto& e:entities) State(e.mVariable.mUnknown110,e.mVariable.mUnknown119,!e.mDirty.Empty());
    }
};
struct LogSink final : gpg::LogTarget {
    void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
        Check(category==1);
        Log(text.c_str());
    }
};
} // namespace meshselect
int main(int argc,char** argv) {
    meshselect::LogSink sink;
    gpg::GetLogBuffer()->AddTarget(&sink);
    return meshselect::Run<meshselect::Native>(argc>1?std::atoi(argv[1]):512);
}
