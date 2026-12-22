#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/GameSort.h"
#include "../src/moho/ScmFactory.h"
#include "../src/moho/ThreadDispatch.h"
#include "../src/moho/UIConsole.h"
#include "../src/moho/UserMesh.h"
#include "gpg/Log.h"
#include "skeletoninfo_fixture.h"

namespace skeletoninfo {
using namespace Moho;
struct Capture final : gpg::LogTarget {
    void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
        if (category==1) Log(text.c_str());
    }
};
struct Native final : ISpec,ISTIDriver,ResourceFactoryHost {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    unsigned DoSimCommand(const SimConsoleRequest&) override { std::abort(); }
    void Register(ResourceFactoryBase&) override { std::abort(); }
    void Unregister(ResourceFactoryBase&) override { std::abort(); }
    std::shared_ptr<void> Get(const char* name,ResourceWatcher* watcher,gpg::RType* type) override {
        Check(!watcher && type==gpg::RTYPE_Of<RScmResource>());
        if (!std::strcmp(name,"absent")) return {};
        if (!std::strcmp(name,"primary")) return primary;
        Check(!std::strcmp(name,"alternate"));
        return alternate;
    }
    std::shared_ptr<RScmResource> primary,alternate;
    Sim sim;
    Console console;
    SimConsoleContext view;
    UIConsole ui{console,view};
    Capture log;
    Native() {
        auto* cmd=console.Find(command);
        Check(cmd && Console::Get().Find(command));
        std::printf("%s %s\n",cmd->Name(),cmd->Help());
        gpg::GetLogBuffer()->AddTarget(&log);
    }
    void Sort(std::vector<U>& keys,int budget) { GameSort(keys.begin(),keys.end(),budget); }
    void Invoke(Plan p) {
        primary=RScmResource::Create("primary",gpg::CopyMemBuffer(file.data(),U(file.size())));
        scmtest::Generate(p.i+137);
        alternate=RScmResource::Create("alternate",gpg::CopyMemBuffer(file.data(),U(file.size())));
        Check(bool(primary) && bool(alternate));
        UserEntity users[3];
        RUnitBlueprint blueprint{"model",this};
        blueprint.mBlueprintId=p.Name();
        RMeshBlueprint visual{"visual",this};
        UserMesh mesh;
        mesh.pose=CAniPose(1.f,primary);
        for (U i=0;i<primary->Header().bones;++i) mesh.pose.SetVisible(int(i),p.Visible(i),false);
        mesh.body.emplace();
        mesh.body->blueprint=&visual;
        if (p.Level(0)==2) mesh.body->primary=primary;
        visual.mLODs.resize(p.Lods());
        for (U j=0;j<p.Lods();++j) {
            const char* names[]{"","absent","primary","alternate"};
            visual.mLODs[j].mMeshName=names[p.Level(j)];
            if (j==1 && p.Level(j) && p.i%3==0) {
                mesh.lodIndex=1;
                if (p.Level(j)>=2) mesh.resource=p.Level(j)==2?primary:alternate;
            }
        }
        UIConsole::Session session{ui,sim,view,[&](const UserEntity&) { return p.Model()?&mesh:nullptr; }};
        session.resources=this;
        view.session=p.Session()?this:nullptr;
        for (U j=0;j<3;++j) {
            users[j].mBlueprint=&blueprint;
            if (p.Select(j)) view.selected.try_emplace(j,&users[j]);
        }
        if (p.Expired()) WEAK_InvalidateAll(users[2].mWeakHead);
        auto primaryRefs=primary.use_count(),alternateRefs=alternate.use_count();
        console.Execute("dbg_DumpSkeletonInfo ignored");
        std::printf(" live %u",U(view.selected.size()));
        Check(primaryRefs==primary.use_count() && alternateRefs==alternate.use_count());
        view.selected.clear();
    }
};
} // namespace skeletoninfo
int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    Moho::SCM_RegisterReflection();
    return skeletoninfo::Run<skeletoninfo::Native>(argc>1?std::atoi(argv[1]):512);
}
