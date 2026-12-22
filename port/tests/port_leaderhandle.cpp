#include "LeaderboardHandle.h"
#include "leaderhandle_fixture.h"

namespace leaderhandle {
using namespace Moho;
using BoardActor=CLeaderboardHandle;

struct Native {
    LeaderboardService service;
    BoardActor actor{service};
    Native() {
        service.user=Player;
        service.find=Find;
        service.name=Name;
        service.download=Download;
        service.read=[](ID id,int index,LeaderboardEntry& entry) {
            Read(id,index);
            entry={Player(),55,Score(),6};
        };
        service.write=Write;
        service.listen=[this](auto& source,U kind,ID id,bool add) {
            Check(&source==&actor);
            Listen(kind,id,add);
        };
        service.log=Log;
        service.dlcAvailable=Available();
        service.customName=Custom();
        Check(actor.ResultSize(BoardActor::Find)==16 && actor.ResultSize(BoardActor::Download)==24);
    }
    void Request(const char* name,bool prefix) {
        LeaderboardInfo info=prefix?LeaderboardInfo("Uni",Display()?2:3,name):LeaderboardInfo(name);
        actor.Request(info);
    }
    ID Pending(bool data) { return actor.Pending(data?BoardActor::Download:BoardActor::Find); }
    void FindResult(bool wrong) {
        if (!wrong && Simple()) actor.Found(Board(),Found());
        else actor.Found(Board(),Found(),Error(),Pending(false)+U(wrong));
    }
    void DownloadResult(bool wrong) {
        if (!wrong && Simple()) actor.Scores(Entries(),Count());
        else actor.Scores(Entries(),Count(),DownloadError(),Pending(true)+U(wrong));
    }
    void WriteValue(int value) { actor.Write(value); }
    void Increment() { actor.Increment(); }
    void ShowState() {
        auto entry=actor.Entry();
        Show(actor.Name(),actor.Ready(),actor.Board(),entry.user,entry.rank,entry.score,entry.details,
             Pending(false),Pending(true),service.bread,service.patch,service.extra,service.custom);
    }
};
} // namespace leaderhandle
int main(int argc,char** argv) { return leaderhandle::Run<leaderhandle::Native>(argc,argv); }
