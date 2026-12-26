#include "stock_peer_fixture.h"
#include "stock_peer_launch.h"
#include <cstdlib>

namespace localpeer {
using Status=LocalPeer::Status;
using Match=stockskirmish::Match;

static SkirmishSetup Catalog() {
    DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
    DISK_GetFileSystem()->AddSearchPath("lua.old","/",false);
    SkirmishSetup setup;
    setup.Load();
    DISK_SetFileSystem({});
    return setup;
}

static Match Selection(const SkirmishSetup& catalog,bool interrupted) {
    Match choice;
    choice.sides[1].personality.clear();
    choice.sides[0].color=3;
    choice.sides[1].color=8;
    choice.seed=interrupted?98761u:73531u;
    choice.settings=catalog.Defaults();
    choice.settings["Timeouts"]=interrupted?"0":"3";
    Check(!choice.settings.empty(),"empty option catalog");
    return choice;
}

static void Guards() {
    {
        LocalPeer peer(25);
        Check(peer.Listen() && !peer.WaitReady() && peer.State()==Status::TimedOut,"listener deadline");
    }
    {
        LocalPeer peer;
        peer.SetCancellation([] { return true; });
        Check(peer.Listen() && !peer.WaitReady() && peer.State()==Status::Cancelled,"listener cancellation");
    }
    Check(!LocalPeer().Join(0) && !LocalPeer().Join(65536),"invalid port accepted");
    auto catalog=Catalog();
    auto choice=Selection(catalog,true);
    auto reject=[&](auto edit) {
        auto copy=choice;
        edit(copy);
        try { stockpeer::detail::Resolve(catalog,copy); }
        catch (const std::runtime_error&) { return; }
        throw std::runtime_error("invalid launch accepted");
    };
    reject([](Match& m){ m.id="unknown"; });
    reject([](Match& m){ m.sides.resize(1); });
    reject([](Match& m){ m.sides[1].personality="Normal"; });
    reject([](Match& m){ m.sides[1].army="ARMY_17"; });
    reject([](Match& m){ m.sides[1].army=m.sides[0].army; });
    reject([](Match& m){ m.sides[0].faction=4; });
    reject([](Match& m){ m.sides[1].team=0; });
    reject([](Match& m){ m.sides[0].color=10; });
    reject([](Match& m){ m.sides[0].color=m.sides[1].color; });
    reject([](Match& m){ m.settings["unknown"]="unknown"; });
    reject([](Match& m){ m.settings["Timeouts"]="4"; });
    reject([](Match& m){ m.settings["Timeouts"]=""; });
    for (const char* option:{"0","3","-1"}) {
        auto copy=choice;
        copy.settings["Timeouts"]=option;
        auto decoded=stockpeer::detail::Decode(stockpeer::detail::Encode(copy),catalog);
        Check(decoded.Timeouts()==std::atoi(option),"pause allowance exchange");
    }
    reject([](Match& m){ m.settings.begin()->second="unknown"; });
    stockpeer::detail::Resolve(catalog,choice);
    auto packet=stockpeer::detail::Encode(choice);
    Check(stockpeer::detail::Encode(stockpeer::detail::Decode(packet,catalog))==packet,
          "catalog exchange mismatch");
    for (auto bad:{packet.substr(0,packet.size()-1),packet+"."}) {
        try { stockpeer::detail::Decode(bad,catalog); }
        catch (const std::runtime_error&) { continue; }
        throw std::runtime_error("invalid launch length accepted");
    }
    std::puts("listener timeout cancellation settings ok");
}

// Only this ephemeral port passes through the inherited one-way pipe.
// The match choice, Ready, commands and all receipts go over the connector.
static void Connect(LocalPeer& peer,unsigned seat,HANDLE channel) {
    Check(GetFileType(channel)==FILE_TYPE_PIPE,"missing port pipe");
    unsigned port=0;
    DWORD size=0;
    if (!seat) {
        Check(peer.Listen(),"loopback listen");
        port=peer.Port();
        Check(port && WriteFile(channel,&port,sizeof port,&size,nullptr) && size==sizeof port,
              "port publication");
    } else {
        auto start=GetTickCount64();
        for (;;) {
            DWORD available=0;
            Check(PeekNamedPipe(channel,nullptr,0,nullptr,&available,nullptr) &&
                  GetTickCount64()-start<peer.TimeoutMs(),"waiting for listener");
            if (available>=sizeof port) break;
            Sleep(1);
        }
        Check(ReadFile(channel,&port,sizeof port,&size,nullptr) && size==sizeof port &&
              peer.Join(port),"loopback connect");
    }
    Check(CloseHandle(channel) && peer.Port()==port && peer.Seat()==seat,"handoff");
}

template<class Condition>
static void Pump(LocalPeer& peer,Condition done) {
    auto start=GetTickCount64();
    while (!done()) {
        bool pending=peer.Poll();
        if (done()) return;
        Check(pending && GetTickCount64()-start<peer.TimeoutMs(),"local receipt timeout");
        Sleep(1);
    }
}

static void Immediate(LocalPeer& peer) {
    bool ready=false;
    peer.SetPayloadHandler([&](const auto& msg) {
        Check(!ready && !peer.Seat() && msg.Size()==1 && *msg.mBegin=='!',"unexpected ready message");
        ready=true;
    });
    Check(peer.WaitReady(),"ready handshake");
    if (peer.Seat()) Check(peer.SendPayload("!",1),"ready confirmation");
    else {
        Pump(peer,[&]{ return ready; });
        peer.Close();
    }
    Pump(peer,[&]{ return peer.Disconnected(); });
    peer.SetPayloadHandler({});
    Check(peer.State()==Status::Closed,"immediate close");
    std::puts("immediate close ok");
}

// Decode exactly what each player would receive in OnSync. Keep the
// game script and the simulation's Sync table untouched.
struct Outcomes {
    ScriptState user;
    int winner=0,loser=0;
    void Observe(const SimFrame& frame) {
        if (frame.mSync.empty()) return;
        auto* L=user.Get();
        auto sync=LuaDecode(frame.mSync,L);
        Check(sync.Push() && lua_istable(L,-1),"result sync");
        lua_getfield(L,-1,"GameResult");
        if (lua_istable(L,-1)) {
            for (int i=1;i<=int(lua_objlen(L,-1));++i) {
                lua_rawgeti(L,-1,i);
                Check(lua_istable(L,-1),"result pair");
                lua_rawgeti(L,-1,1);
                lua_rawgeti(L,-2,2);
                Check(lua_isnumber(L,-2) && lua_type(L,-1)==LUA_TSTRING,"result fields");
                const int army=lua_tointeger(L,-2);
                std::string result=lua_tostring(L,-1);
                std::printf("outcome tick %d army %d %s\n",frame.mTick,army,result.c_str());
                if (army==1 && result=="victory" && !winner) winner=frame.mTick;
                else if (army==2 && result=="defeat" && !loser) loser=frame.mTick;
                else throw std::runtime_error("unexpected or duplicate outcome");
                lua_pop(L,3);
            }
        }
        lua_pop(L,2);
    }
};

static int MatchTest(LocalPeer& peer,const char* gameData,bool interrupted,bool concede) {
    unsigned seat=peer.Seat();
    auto catalog=Catalog();
    Match choice;
    if (!seat) {
        choice=Selection(catalog,interrupted);
        if (concede) choice.settings["Timeouts"]="-1";
    }
    else { choice.id.clear(); choice.seed=1; }
    stockpeer::Exchange(peer,catalog,choice);
    auto expected=Selection(catalog,interrupted);
    if (concede) expected.settings["Timeouts"]="-1";
    stockpeer::detail::Resolve(catalog,expected);
    Check(stockpeer::detail::Encode(choice)==stockpeer::detail::Encode(expected),
          "negotiated match parameters");
    stockreplay::Recorder recording;
    auto capture=[&](LaunchInfoNew& info) {
        Check(info.mRandomSeed==choice.seed && info.mCommandSources.size()==2,"launch consistency");
        std::printf("launch %s seed %u colors %u %u settings %zu\n",choice.id.c_str(),
                    info.mRandomSeed,choice.sides[0].color,choice.sides[1].color,choice.settings.size());
        if (!interrupted && !concede) Check(recording.Capture(info),"launch capture");
    };
    auto game=[&](Sim& sim,freshproduction::LocalClient& client) {
        Check(client.clients.LocalClient()->mCommandSource==seat && !client.initialFrame,
              "local player selection");
        auto* other=static_cast<CNetClient*>(client.clients.Client(1-seat));
        Check(other && other->mCommandSource==1-seat && other->Active(),"remote player selection");
        for (unsigned i=0;i<2;++i) {
            auto& sources=sim.mArmies.at(i)->mVariable.mSetC0;
            Check(sources.Count()==1 && sources.Contains(i),"launch command sources");
        }
        std::array<unsigned,6> receipt{};
        bool received=false;
        peer.SetPayloadHandler([&](const auto& msg) {
            Check(msg.Size()==sizeof receipt && !received,"unexpected peer message");
            std::memcpy(receipt.data(),msg.mBegin,sizeof receipt);
            received=true;
        });
        if (!interrupted && !concede) Check(recording.Start(filename,client),"local recording");
        Check(SIM_Control(sim).players.size()==2,"two timeout budgets");
        for (const auto& player:SIM_Control(sim).players)
            Check(player.pauses==(interrupted?0:concede?-1:3),"negotiated pause allowance");
        Orders commands{seat};
        Observation result;
        SimChecksum last;
        std::unique_ptr<Outcomes> outcome;
        if (concede) outcome=std::make_unique<Outcomes>();
        client.onFrame=[&](const SimFrame& frame) {
            last=result.Inspect(sim,frame);
            if (outcome) outcome->Observe(frame);
        };
        unsigned stop=interrupted || concede?75:steps;
        for (unsigned tick=0;tick<stop;++tick) {
            if (concede && seat && tick==20) client.send.QuitGame();
            if (!concede) commands.Submit(sim,client.send);
            if (tick<10) client.Advance();
            else for (unsigned polls=1;!client.TryAdvance();++polls) {
                if (!(polls%64)) Sleep(1);
                else SwitchToThread();
            }
        }
        client.onFrame={};
        std::array<unsigned,6> proof{sim.mBeat,sim.mCommandSequence,last[0],last[1],last[2],last[3]};
        if (!interrupted || !seat)
            Check(peer.SendPayload(proof.data(),sizeof proof),"final proof transmission");
        if (!interrupted || seat) {
            Pump(peer,[&]{ return received; });
            Check(receipt==proof && other->LatestBeatDispatchedRemote()==stop &&
                  other->AvailableBeatRemote()==stop,"remote final state");
        }
        peer.SetPayloadHandler({});
        if (interrupted) {
            if (seat) peer.Cancel();
            Pump(peer,[&]{ return peer.Disconnected(); });
            Check(peer.State()==(seat?Status::Cancelled:Status::Dropped),"unexpected drop status");
            if (!seat) Check(!other->Active() && !other->Connection(),"remote still active");
            std::puts(seat?"cancelled at 75":"dropped at 75");
        } else {
            if (concede) {
                Check(outcome->winner==23 && outcome->loser==23,"concession result timing");
                stockskirmish::Script(sim.mLua,"assert(not ArmyBrains[1]:IsDefeated() and ArmyBrains[2]:IsDefeated())");
                Check(sim.mArmies.at(0)->mVariable.mSetC0.Contains(0) &&
                      sim.mArmies.at(1)->mVariable.mSetC0.empty(),"conceding command source");
            } else {
                result.Finish(sim);
                Check(commands.submitted==3 && recording.Beats()==steps && recording.Finish(),
                      "recorded production");
            }
            if (!seat) peer.Close();
            Pump(peer,[&]{ return peer.Disconnected(); });
            Check(peer.State()==Status::Closed && !other->Active() && !other->Connection(),
                  "clean loopback shutdown");
            std::puts(concede?"agreed 75 concession disconnected":"agreed 600 disconnected");
        }
    };
    return stockpeer::Run(peer,choice,game,gameData,nullptr,nullptr,capture);
}
} // namespace localpeer

int main(int argc,char** argv) {
    using namespace localpeer;
    if (argc!=3 && argc!=5) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    LocalPeer peer;
    try {
        UserUnit::RegisterReflection();
        auto before=Instances();
        int result=0;
        if (argc==3 && !std::strcmp(argv[2],"guard")) Guards();
        else if (argc==5 && (!std::strcmp(argv[3],"0") || !std::strcmp(argv[3],"1"))) {
            Connect(peer,unsigned(argv[3][0]-'0'),Handle(argv[4]));
            if (!std::strcmp(argv[2],"quick")) Immediate(peer);
            else if (!std::strcmp(argv[2],"drop") || !std::strcmp(argv[2],"live") || !std::strcmp(argv[2],"concede"))
                result=MatchTest(peer,argv[1],!std::strcmp(argv[2],"drop"),!std::strcmp(argv[2],"concede"));
            else return 2;
        } else return 2;
        Check(Instances()==before,"session teardown");
        std::puts("released");
        return result;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Local peer test failed at %s (%u %s)\n",
                     e.what(),unsigned(peer.State()),peer.LastError().c_str());
        return 1;
    }
}
