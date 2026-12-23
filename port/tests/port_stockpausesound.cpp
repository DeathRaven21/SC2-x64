#include "stock_play_audio.h"
#include "stock_play_clock.h"
#include "stock_play_pause.h"
#include "stock_replay_record_fixture.h"
#include "../src/moho/AudioBank.h"
#include "../src/moho/UserSessionLua.h"

namespace {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;
using World=stockworld::Session;

// Wrap the installed Lua calls to observe their order and keep their
// native behavior, including no return values from the PC pause bindings.
constexpr const char* trace=R"lua(
    local sequence={}
    local function event(name,value)
        table.insert(sequence,name..(value and '+' or '-'))
    end
    function checkPauseTrace(expected)
        local actual=table.concat(sequence,' ')
        assert(actual==expected,'pause sequence ['..actual..']')
        sequence={}
    end
    local sound,voice=PauseSound,PauseVoice
    function PauseSound(name,value)
        event(name,value)
        assert(select('#',sound(name,value))==0)
    end
    function PauseVoice(name,value)
        event(name,value)
        assert(select('#',voice(name,value))==0)
    end
    local tabs=import('/lua/ui/game/tabs.lua')
    local source=tabs.OnPause
    function tabs.OnPause(value,by,remaining,owner)
        if value then
            assert(by==1 and remaining==-1 and owner==(by==SessionGetLocalCommandSource()))
        end
        event('tabs',value)
        return source(value,by,remaining,owner)
    end
    local mission=import('/lua/ui/game/missiontext.lua')
    local pause,resume,frame=mission.PauseTransmission,mission.ResumeTransmission,mission.OnGamePause
    function mission.PauseTransmission()
        event('user',true)
        return pause()
    end
    function mission.ResumeTransmission()
        event('user',false)
        return resume()
    end
    function mission.OnGamePause(value)
        event('frame',value)
        return frame(value)
    end
)lua";

struct Scripts {
    World& s;
    stockplay::AudioScripts audio{s.groups};
    UserSessionLuaBindings time{s.groups,s.orders};
    bool held=false;
    stockplay::PlayerPause pause{s,held};
    stockplay::LocalClock clock;
    float fraction=1;
    explicit Scripts(World& session):s(session) {
        s.Prepare(trace,[&](const SimFrame&) { audio.Tick(); },nullptr,
                  [&](lua_State* L) { audio.Install(L,false,true); });
        Require(s.client.beat==10 && s.sim.mTick==10 && !lua_gettop(s.L),"startup frames");
    }
    void Update(double dt) {
        clock.Update(s,held,dt,fraction,[&] { s.client.Advance(); });
    }
    void Published() {
        Require(s.client.beat==11 && s.sim.mTick==10 && s.sim.mPausedBy==0,"pause frame");
        Script(s.L,"checkPauseTrace('World+ Music+ VO+ tabs+ frame+') assert(playerSync.paused==1)");
    }
    void Resumed() {
        Require(s.client.beat==12 && s.sim.mTick==11 && s.sim.mPausedBy==-1,"resume frame");
        Script(s.L,"checkPauseTrace('World- Music- VO- tabs- frame-') assert(playerSync.paused==false)");
        Require(!lua_gettop(s.L),"pause callback stack");
    }
};

// PC PauseSound and PauseVoice return immediately. A VO already in flight
// must continue advancing while a paused simulation publishes no new tick.
void Voice(Scripts& ui) {
    auto& s=ui.s;
    auto& manager=SoundManager::Get();
    auto* mixer=dynamic_cast<audio::EventMixer*>(manager.system);
    Require(mixer && mixer->Stats().banks==9,"offline player mixer");
    manager.StopAllSounds();
    mixer->Update();
    Require(!mixer->ChannelsPlaying(),"isolated VO");
    audio::AudioBank reference;
    auto root=std::filesystem::path(_wgetenv(L"SC2_PCM_BANKS"));
    Require(reference.Open(root/"SC2_VO.fsb"),"plain VO reference");
    constexpr unsigned index=1008;
    const auto& wave=reference.Samples().at(index);
    Require(wave.channels==1 && wave.rate==48000 && wave.frames>4096,"VO format");
    SoundHandle handle;
    Require(manager.GetEvent("SC2/VOC/COMPUTER/VOC_SC2_COMPUTER",handle) && handle.event,"VO event");
    float gain=manager.CategoryVolume("VO/Reg_VO");
    handle.Start();
    Require(handle.IsPlaying() && manager.ducks.size()==1,"VO started");
    unsigned at=0,signal=0;
    auto block=[&] {
        std::array<float,1024> stereo;
        std::array<int16_t,512> pcm;
        unsigned count=std::min(512u,wave.frames-at);
        Require(count && reference.Read(index,at,count,pcm.data()) &&
                mixer->Render(stereo.data(),512)==512,"offline PCM block");
        for (unsigned i=0;i<512;++i) {
            float wanted=i<count?gain*(pcm[i]/32768.f):0.f;
            Require(stereo[i*2]==wanted && stereo[i*2+1]==wanted,"VO continuity");
            if (wanted!=0) ++signal;
        }
        at+=count;
        Require(handle.IsPlaying()==(at<wave.frames),"VO lifetime");
    };
    block();
    Script(s.L,"SessionTogglePause() checkPauseTrace('user+') assert(SessionIsPaused())");
    Require(ui.held,"user pause");
    ui.Update(.2);
    ui.Published();
    while (at<wave.frames/2) block();
    ui.Update(1);
    Require(s.client.beat==11 && handle.IsPlaying() && manager.ducks.size()==1,"held simulation and VO");
    Script(s.L,"checkPauseTrace('') SessionTogglePause() checkPauseTrace('user-') assert(not SessionIsPaused())");
    ui.Update(.25);
    Require(s.client.beat==11 && !ui.held,"pending resume");
    ui.Update(.001);
    ui.Resumed();
    while (at<wave.frames) block();
    Require(signal && manager.ducks.empty() && !mixer->Stats().readErrors,"VO completion");
    std::printf("offline VO %u frames continuous across pause and resume\n",at);
}

int Local(const char* data) {
    std::unique_ptr<stockrecord::Title> title;
    std::unique_ptr<SessionLaunch> setup;
    {
        stockfiles::Mount files(data);
        title=std::make_unique<stockrecord::Title>();
        setup=stockrecord::Queue(*title);
    }
    stockplay::MatchRecording recording(setup.get());
    auto play=[&](Sim& sim,freshproduction::LocalClient& client,stocksave::Session& slot) {
        World s(sim,client);
        s.launch.manager=slot.SkirmishManager();
        Require(recording.Attach(s) && recording.Recording(),"offline recording");
        Scripts ui(s);
        Voice(ui);
    };
    int rc=stocksave::Run(true,play,data,nullptr,nullptr,nullptr,nullptr,{},setup.get());
    if (rc) return rc;
    Require(recording.Finish() && recording.Beats()==12 &&
            recording.SaveCopy("Voice.SC2Replay"),"local replay copy");
    return 0;
}
int Observer(const char* data) {
    auto watch=[&](Sim& sim,freshproduction::LocalClient& client,stockreplay::Playback& replay) {
        World s(sim,client);
        Scripts ui(s);
        Script(s.L,"assert(SessionIsReplay() and GetArmiesTable().focusArmy==-1)");
        s.input.RequestPause();
        Script(s.L,"checkPauseTrace('user+')");
        s.input.RequestResume();
        Script(s.L,"checkPauseTrace('user-')");
        auto step=[&] {
            InputSnapshot observer;
            observer.Capture(s.driver);
            Require(replay.Step(&observer),"observer frame");
        };
        step();
        ui.Published();
        Script(s.L,"assert(not SessionIsPaused())");
        step();
        ui.Resumed();
        Require(replay.Finished() && !replay.Step(),"observer EOF");
        std::puts("observer local holds separated from recorded pause audio callbacks");
    };
    return stockreplay::Run("Voice.SC2Replay",watch,data);
}
}
int main(int argc,char** argv) {
    if (argc!=3) return 2;
    try {
        Moho::UserUnit::RegisterReflection();
        stockplay::PlayerAudio audio(argv[1],true);
        Require(stockplay::PlayerAudio::Enabled(),"explicit offline PCM banks");
        std::string mode=argv[2];
        int rc=mode=="record"?Local(argv[1]):mode=="play"?Observer(argv[1]):2;
        stockplay::PlayerAudio::EndSession();
        return rc;
    } catch (const std::exception& error) {
        std::fprintf(stderr,"stockpausesound failed at %s\n",error.what());
        return 1;
    }
}
