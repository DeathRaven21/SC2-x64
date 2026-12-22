#include "GameSessionManager.h"
#include "DiskBootstrap.h"
#include "gsmmap_fixture.h"

namespace gsmmap {
using namespace Moho;
using Event=GameSessionManager::Event;
static GSMGameData Game(Trial t,bool old) {
    GSMGameData g;
    g.mUnknown48=t.Map(old);
    g.mUnknown64=old?"/maps/group.lua":t.Path();
    g.mUnknown80=old?43:71;
    for (U j=0;j<t.Size(old);++j) {
        auto p=t.Entry(old,j);
        auto& r=g.mPlayers.emplace(p.slot,GSMPlayerData{})->second;
        r.mUnknown10=p.id;
        r.mUnknown28=p.slot;
        r.mUnknown35=p.start;
    }
    return g;
}
struct Native {
    explicit Native(const char* dir) {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        for (auto prefix:{"/lua","/maps"}) DISK_GetFileSystem()->AddSearchPath(dir,prefix,true);
    }
    ~Native() { DISK_SetFileSystem({}); }
    void Step(Trial t) {
        auto manager=GameSessionManager::Create(Game(t,!t.Direct()),t.i);
        for (int kind:{2,3,4,7}) manager->AddListener(kind,[](const Event& e) {
            if (e.player) {
                auto& v=*e.player;
                Player{v.mUnknown10,v.mUnknown28,v.mUnknown35}.Print(e.kind,e.value);
            } else std::printf(" game");
            return true;
        });
        if (t.Direct()) std::printf(" direct%u",unsigned(manager->RefreshMap()));
        else Check(manager->UpdateGame(Game(t,false)));
        auto g=manager->CopyGame();
        std::printf(" =%u.%zu.%s",g->mUnknown80,g->mPlayers.size(),g->mUnknown64.c_str());
    }
};
} // namespace gsmmap
int main(int argc,char** argv) { return gsmmap::Run<gsmmap::Native>(argc,argv); }
