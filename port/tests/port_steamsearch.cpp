#include "steamowner_native.h"
#include "friendfinder_native.h"
#include "steamsearch_fixture.h"

namespace steamsearch {
using namespace Moho;
struct Native : steamowner::Runtime {
    gamefinder::Trial& t;
    U tick=0;
    SteamConnObject conn;
    explicit Native(steamowner::Trial& owner,gamefinder::Trial& trial)
        :Runtime(owner),t(trial),conn(Services()) {}
    SteamConnObject::Services Services() {
        using namespace gamefinder;
        auto services=Runtime::Services();
        services.monitorEnabled=[] { return false; };
        services.friends.worker=scheduler.Services();
        services.friends.friendCount=Count;
        services.friends.runCallbacks=FriendStep;
        auto& s=services.games;
        s.worker=scheduler.Services();
        s.watchList=[](auto&,Id request,bool active) { Watch(510,4,false,request,active); };
        s.stringFilter=[](const auto& key,const auto& value,int cmp) { gamefinder::Filter(key.c_str(),value.c_str(),cmp); };
        s.numericFilter=[](const auto& key,int value,int cmp) { Numeric(key.c_str(),value,cmp); };
        s.nearFilter=[](const auto& key,int value) { Near(key.c_str(),value); };
        s.resultLimit=Limit;
        s.distance=Distance;
        s.localUser=services.friends.localUser;
        s.allowMultiplayer=[this] { return t.enabled(); };
        s.findMismatchedBuilds=[this] { return t.mismatch(); };
        s.request=[this] { return t.ticket(); };
        s.runCallbacks=[this] {
            auto& finder=conn.Games();
            std::printf(" step");
            Check(++tick<20);
            if (tick==1) finder.ListResult(t.ticket()+1,777,true);
            if (tick==1+t.i%3) {
                if (t.failed() || t.i%2) finder.ListResult(t.ticket(),t.count(),t.failed());
                else finder.ListResult(t.count());
            }
        };
        s.at=[this](U index) { return t.at(index); };
        s.data=[this](Id id,const char* key) { return t.data(id,key); };
        s.requestData=RequestData;
        return services;
    }
    void Add(const std::string& query) {
        conn.AddQuery(query);
        for (auto& term:conn.Games().Terms()) std::printf(" term(%s)",term.c_str());
    }
    void Clear() { conn.ClearQuery(); }
    void Filter(U i) {
        conn.NumericFilter("Mode",int(i-127),int(i%6)-3);
        conn.NearFilter("SlotsInUse",int(i));
    }
    void Begin(int kind,U distance,bool password,bool dlc) {
        conn.BeginFind(friendfinder::Record,kind,distance,password,dlc);
    }
    void Stop() { conn.StopFind(); }
    void Pump() { if (scheduler.pending) scheduler.Pump(); }
};
} // namespace steamsearch
int main(int argc,char** argv) { return steamsearch::Run<steamsearch::Native>(argc,argv); }
