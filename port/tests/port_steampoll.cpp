#include "SteamMatchUpdate.h"
#include "LuaObject.h"
#include "SteamLobbyProvider.h"
#include "SteamPlayerStats.h"
#include "GameSessionManager.h"
#include "GSMUpdate.h"
#include "SessionExit.h"
#include "UserFrameServices.h"
#include "RankedMenu.h"
#include "steampoll_fixture.h"

namespace steampoll {
using namespace Moho;
struct Worker final : AsyncThreadedNetworkCall::Worker {
    void Join() override {}
};

void Integration() {
    SteamPlayerStats stats({});
    stats.OnReceived(0,1);
    stats.SetFloat(101,1000.5f);
    GSMGameData game;
    game.mUnknownD1=true;
    GSMPlayerData local,other;
    local.mUnknown10=0;
    other.mUnknown10=1;
    other.mUnknown0C=1002;
    game.mPlayers.emplace(0,local);
    game.mPlayers.emplace(1,other);
    game.mUnknown40=local.mUnknown10;
    auto manager=GameSessionManager::Create(game,0);
    SteamConnObject* owner=nullptr;
    SteamConnObject::Services s;
    s.initialize=s.subscribed=s.games.allowMultiplayer=[] { return true; };
    s.friends.localUser=s.games.localUser=[] { return 0x11000010000002aULL; };
    s.friends.persona=[](auto) { return std::string("Local"); };
    s.playerStats=[&] { return &stats; };
    s.createLobby=[](int,unsigned) { return 42; };
    s.createLobbyHost=[&](const GSMGameData&,const GSMPlayerData&) { return manager.get(); };
    s.readGame=[&](GSMGameData& value) {
        value=owner->PendingMatch();
        return true;
    };
    s.localPlayer=[&] { return local; };
    s.withManager=[&](const auto& visit) { visit(manager.get()); };
    s.releaseLobbyHost=[&] { owner->Close(); };
    s.joinGame=[&](const GSMPlayerData& player,const GSMGameData& selected) {
        Check(player.mUnknown10==~0u && selected.mId==0x180000000000101LL);
        return owner->JoinLobby(false,0,selected.mUnknown08,selected.mId);
    };
    UserFrameServices frame;
    s.currentRounds=[&]() -> std::optional<unsigned> { return frame.request.rounds; };
    s.ticks=[] { return 55; };
    std::function<void()> work;
    s.games.worker.launch=[&](auto fn) {
        work=std::move(fn);
        return std::make_unique<Worker>();
    };
    s.games.worker.sleep=[](U) {};
    s.games.request=[] { return 17; };
    U results=0,average=0;
    s.games.runCallbacks=[&] { owner->Games().ListResult(17,results,false); };
    s.games.numericFilter=[&](const std::string& name,int value,int comparison) {
        if (name=="AverageRanking") {
            Check(value==1032 && comparison==-2);
            ++average;
        }
    };
    s.games.at=[](U) { return 0x180000000000101ULL; };
    s.games.data=[](auto,const std::string& key) -> std::string {
        if (key=="LobbyReady" || key=="Ranked") return "1";
        if (key=="name") return "Candidate";
        if (key=="MaxRanking") return "1250";
        if (key=="AverageRanking") return "1000";
        return "0";
    };
    {
        SteamConnObject instance(s);
        owner=&instance;
        auto tick=[&](float seconds,U expect) {
            instance.Update(seconds);
            Check(instance.Snapshot().progress==expect);
        };
        Check(instance.StartRanked(game,RankedRequest{}));
        tick(0,5);
        instance.Events().Callbacks().lobbyCreated(0x180000000000011ULL,1);
        Check(instance.Snapshot().state==3);
        for (results=0;results<2;++results) {
            tick(8,5);
            tick(0.125f,6);
            tick(0,7);
            tick(0,8);
            Check(bool(work));
            work();
            Check(average==results+1);
            Check(instance.Snapshot().progress==(results?9u:11u));
            tick(0,results?10:5);
        }
        tick(0,12);
        tick(0,13);
        tick(0,14);
        tick(0,15);
        Check(instance.Snapshot().state==4);
        Check(instance.Validate(GSMPlayerData{}) && instance.Joined(manager.get()));
        Check(instance.LaunchGame());
        frame.request.rounds=3;
        tick(0,18);
        Check(stats.Integer(177)==3);
    }
    unsigned pumps=0,events=0;
    s.games.runCallbacks=[&] { ++pumps; };
    SessionPhase phase;
    SessionExit exit(phase);
    auto link=std::make_shared<GSMConnection>();
    GSMUpdateServices update;
    {
        SteamLobbyProvider bridge(s,link);
        bridge.Bind(update);
        Check(update.isPlatformAvailable());
        auto session=bridge.Owner().lock();
        session->Queue().Post([&] { ++events; });
        link->Poll(0,exit,update);
        Check(pumps==1 && events==1);
        session->OnDisconnected();
        Check(!update.isPlatformAvailable());
        link->Poll(0,exit,update);
        Check(pumps==1);
        session->OnConnected();
        link->Poll(0,exit,update);
        Check(pumps==2);
    }
    link->Poll(0,exit,update);
    Check(pumps==2 && !update.isPlatformAvailable());
}

struct Native {
    Case c;
    matching::State state;
    bool retain;
    U stat=31;
    explicit Native(Case data):c(data),retain(c.progress()==13) {}
    void Offer() { std::printf(" offer"); }
    void Select() { std::printf(" select"); }
    void Join() { std::printf(" join"); }
    void Notify(U event,bool session) { Case::Notice(event,session && c.manager()); }
    void Release() { retain=true;std::printf(" release"); }
    void Released() { retain=false; }
    double Elapsed() const { return c.total(); }
    void QuickFailure() { std::printf(" quickfailure"); }
    std::optional<unsigned> Rounds() const {
        return c.hasSession()?std::optional<unsigned>(c.rounds()):std::nullopt;
    }
    void Record(U value) { stat=value; }
    bool Republish() {
        std::printf(" read");
        if (c.readable()) std::printf(" publish");
        return c.readable();
    }
    void StringFilter(const std::string& k,const std::string& v) { Case::Text(k.c_str(),v.c_str()); }
    void NumericFilter(const std::string& k,int n,int op) { Case::Number(k.c_str(),n,op); }
    void Search(U flags,U distance) { Case::Find(flags,distance); }
    bool Search() {
        std::printf(" clear");
        GSMGameData game;
        game.mUnknown1A0=c.lobbyType();
        game.mUnknown1A5=c.multiplayer();
        game.mUnknown1B7=c.dlc();
        PatchableMetadata metadata(LuaObject{});
        metadata.brackets.insert({1,2500,"Alpha",0});
        state.rating=matching::State::Rank(c.rating(state.kind==2 && game.mUnknown1A5?101:178));
        return matching::Filters(state,game,&metadata,*this);
    }
    void Exercise() {
        state.state=c.state();
        state.kind=c.kind();
        state.rating=19;
        state.progress=c.progress();
        state.elapsed=c.oldTime();
        state.range=c.range();
        state.ladder=c.ladder();
        state.rankedValue=c.previous();
        matching::Advance(state,c.seconds(),*this);
        Case::Result(state.state,state.kind,state.progress,retain,state.elapsed,
                     state.rating,state.rankedValue,stat);
    }
};
} // namespace steampoll
int main(int argc,char** argv) {
    steampoll::Integration();
    return steampoll::Run<steampoll::Native>(argc,argv);
}
