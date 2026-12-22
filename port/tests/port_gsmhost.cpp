#include "GSMHost.h"
#include "GameSessionManager.h"
#include "GSMConnection.h"
#include "DiskBootstrap.h"
#include "gsmhost_fixture.h"

namespace gsmhost {
using namespace Moho;
static void ShowPlayer(const char* label,const GSMPlayerData& p) {
    Display(label,p.mUnknown10,p.mUnknown28,p.mUnknown2D,p.mUnknown0C);
}
struct Native {
    explicit Native(const char* dir) {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        for (auto prefix:{"/lua","/maps"}) DISK_GetFileSystem()->AddSearchPath(dir,prefix,true);
    }
    ~Native() { DISK_SetFileSystem({}); }
    void Step(Input input) {
        auto ratings=std::make_shared<GSMRatings>();
        ratings->primary=input.Value(0);
        ratings->alternate=input.Value(1);
        ratings->loaded=input.Ready();
        auto link=std::make_shared<GSMConnection>();
        auto holder=GameSessionManager::Create();
        if (input.Busy()) Check(link->Attach(holder.get()));
        auto s=GameSessionManager::Create();
        auto services=std::make_shared<GSMHostServices>();
        if (input.Enabled() && input.Profile()) services->ratings=ratings;
        services->flag2E0=input.Flag();
        services->start=[&](const auto& g,bool mode) {
            std::printf(" h%u.%u.%u.%u",unsigned(mode),g.mUnknown80,
                        unsigned(link->IsCurrent(s.get())),g.mUnknown10);
            return !input.Reject();
        };
        services->join=[](const GSMPlayerData& player,GSMGameData g) {
            std::printf(" j%u.%u.%zu",player.mUnknown10,g.mUnknown80,g.mPlayers.size());
            return (player.mUnknown10&1u)!=0;
        };
        auto transport=std::make_shared<GameSessionManager::Transport>();
        transport->connection=link;
        transport->host=services;
        s->SetTransport(transport);
        GSMGameData g;
        g.mUnknown1A5=input.Alt();
        g.mUnknownD1=input.Ranked();
        g.mUnknown10=input.First();
        g.mUnknown64="/maps/lobby.lua";
        g.mUnknown48="different_name";
        g.mUnknown80=77;
        g.mUnknown25=13;
        auto& old=g.mPlayers.emplace(1,GSMPlayerData{})->second;
        old.mUnknown10=29;
        old.mUnknown28=1;
        GSMPlayerData candidate;
        candidate.mUnknown10=input.Id();
        candidate.mUnknown28=input.Slot();
        candidate.mUnknown0C=-39.75f;
        candidate.mUnknown2D=input.First();
        bool ok=true;
        if (input.Mode()==0) ok=s->BeginHost(g,candidate);
        else if (input.Mode()==1) ok=s->PrepareHost(g,candidate);
        else ok=s->BeginJoin(g,candidate);
        auto game=s->CopyGame();
        std::printf(" %u.%u.%d.%u.%u.%u.%u.%zu",ok,s->Active(),s->SessionState(),
                    link->IsCurrent(s.get()),game->mUnknown10,game->mUnknown80,
                    game->mUnknown25,game->mPlayers.size());
        ShowPlayer("in",candidate);
        ShowPlayer("local",s->LocalPlayer());
        for (auto& entry:game->mPlayers) ShowPlayer("r",entry.second);
        auto rating=GetLobbyRating(g,services->ratings.get());
        std::printf(" %08x %08x %08x",Bits(rating),Bits(ratings->primary),Bits(ratings->alternate));
        s.reset();
        if (input.Busy()) Check(link->Detach(holder.get()));
        Check(!link->HasSession());
    }
};
} // namespace gsmhost
int main(int argc,char** argv) { return gsmhost::Run<gsmhost::Native>(argc,argv); }
