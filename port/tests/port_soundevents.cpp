#include "sound_events.h"
#include "../src/moho/StatValues.h"
namespace soundtest {
using Handle=SoundHandle;
static void SetGlobal(const char* name,float value) { Manager().SetAudioParameter(name,value); }
static void Options(EventSystem& sys,bool connected,bool disable,bool verbose,bool enforce,bool delay,int lod) {
    auto& m=Manager();
    m.system=connected ? &sys : nullptr;
    m.profileAudio=profile;
    m.settings.disabled=disable;
    m.settings.logEvents=m.settings.logOverride=verbose;
    m.settings.enforceVOLimit=enforce;
    m.settings.eventDelay=delay;
    m.lod=lod;
}
static void Acquire(Handle& h,const char* name) { std::printf(" +%d",Manager().GetEvent(name,h)); }
static void Inspect(Handle& h) { std::printf(" (%s:%d:%d)",h.name.c_str(),!!h.event,h.IsPlaying()); }
static void Adjust(Handle& h,Point p) {
    h.SetPosition({p.x,p.y,p.z});
    h.SetParameter("playback",p.z);
    h.SetParameter("?not found in the database",p.x);
    std::printf(" X%08x",Bits(h.Property("test sound property")));
    std::printf(" Y%08x",Bits(h.Property("absent")));
    h.ResetParameters();
}
static void Start(Handle& h) { h.Start(); }
static void Replay(Handle& h) { h.Replay(); }
static void Stop(Handle& h,bool immediate) { h.Stop(immediate); }
static void Update(float dt) { Manager().Update(dt); }
static void Show(EventSystem& system) {
    auto& m=Manager();
    m.events.clear();
    std::vector<SoundLabel> list;
    m.AppendLabels(list);
    for (auto& e:system.events) m.events.push_back(&e);
    m.events.push_back(nullptr);
    m.AppendLabels(list);
    m.AppendLabels(list);
    for (const auto& e:list)
        Label({e.position.x,e.position.y,e.position.z},e.text.c_str(),e.lifetime,e.color);
}
static void Snapshot() {
    auto& m=Manager();
    auto* stat=EngineStats::Get().GetItem("Audio_NumberPlaying",false);
    auto* voice=static_cast<Event*>(m.voice.load());
    std::printf(" <%d:%u:%u:%08x:%d>",voice ? voice->id : -1,unsigned(m.waiting.size()),
                unsigned(m.ducks.size()),Bits(m.gain),stat ? stat->mValue.load() : -1);
}
static void Finish() { Manager().system=nullptr; }
} // namespace soundtest
#include "soundevents_script.inc"
int main(int argc,char** argv) { return soundtest::Run(argc>1 ? std::atoi(argv[1]) : 512); }
