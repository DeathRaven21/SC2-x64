#include "scgamemap_fixture.h"
#include "../src/moho/SCGameSessionManager.h"
#include "../src/moho/DiskBootstrap.h"

namespace scgamemap {
using namespace Moho;
struct Native {
    explicit Native(const char* dir) {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        for (auto root:{"/lua","/maps"}) DISK_GetFileSystem()->AddSearchPath(dir,root,true);
    }
    ~Native() { DISK_SetFileSystem({}); }
    void Step(Trial t) {
        SCGameSessionHost host;
        host.ticks=[] { return 1; };
        auto manager=SCGameSessionManager::Create(host);
        GSMGameData game;
        game.mUnknown64=t.Path();
        game.mUnknown80=71;
        game.mUnknown25=95;
        for (U j=0;j<Size(t);++j) {
            auto p=t.Entry(false,j);
            auto& value=game.mPlayers.emplace(p.slot,GSMPlayerData{})->second;
            value.mUnknown10=p.id;
            value.mUnknown28=p.slot;
            value.mUnknown35=p.start;
            value.mUnknown2A=Human(t,j);
            value.mUnknown2B=Observer(t,j);
            value.mUnknown40=Label(t,j);
        }
        if (Active(t)) {
            GSMPlayerData local;
            manager->Host(game,local);
        }
        manager->UpdateGame(game);
        GameSessionManager& base=*manager;
        bool ok=base.RefreshMap();
        auto out=manager->CopyGame();
        Report(ok,out->mUnknown80,out->mUnknown25,U(out->mPlayers.size()));
        for (const auto& entry:out->mPlayers) {
            const auto& p=entry.second;
            Row(entry.first,p.mUnknown10,p.mUnknown28,p.mUnknown35,p.mUnknown2A,p.mUnknown2B,p.mUnknown40);
        }
    }
};
} // namespace scgamemap

int main(int argc,char** argv) {
    int result=gsmmap::Run<scgamemap::Native>(argc,argv);
    Moho::SCGameSessionManager::CheckPlayerListSize(0x18f9c17);
    try {
        Moho::SCGameSessionManager::CheckPlayerListSize(0x18f9c18);
        scgamemap::Check(false);
    } catch (const std::length_error& e) { std::puts(e.what()); }
    return result;
}
