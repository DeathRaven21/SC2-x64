#include "sound_mixer.h"
namespace soundtest {
static void Options(System& system,bool connected,bool loaded,bool verbose) {
    Manager().system=connected ? &system : nullptr;
    Manager().banksLoaded=loaded;
    Manager().noReverb=noReverb;
    Manager().settings.verbose=verbose;
}
static void Inspect() {
    auto& m=Manager();
    std::printf(" {%s:%d:%d:%u:%u:%u:%u:%08x:%08x:%08x}",m.localizedFEV.c_str(),m.lod,m.musicCue,
        unsigned(m.baseVolume.size()),unsigned(m.parameters.size()),unsigned(m.pendingVolume.size()),
        unsigned(m.ducks.size()),Bits(m.fadeDuration),Bits(m.fadeFrom),Bits(m.fadeTo));
}
static void Set(const char* name,float value) { Manager().SetCategoryVolume(name,value); }
static void Read(const char* name) { std::printf(" =%08x",Bits(Manager().CategoryVolume(name))); }
static void Silence(const char* name,bool mute) {
    Manager().SetCategoryMute(name,mute);
    Manager().MuteMaster(mute);
    Manager().MuteEffects(!mute);
}
static void Filter(const char* name) {
    Manager().MuteExcept(name);
    Manager().UnmuteAll();
    if (Manager().system) Manager().StopAllSounds();
}
static void MusicCue(const char* name) { Manager().ActivateMusicCue(name); }
static void Parameter(const char* name,float value) { Manager().SetAudioParameter(name,value); }
static void Ambient(const char* name,bool enable) {
    Manager().SetAmbientReverb(name);
    Manager().EnableReverb(enable);
}
static void Level(float level) { Manager().gain=level; }
static U Duck(float db) { return Manager().Duck(db); }
static void Undo(U id) { Manager().EndDuck(id); }
static void Mix(const float* in,float* out,U n,U channels) { Manager().Mix(in,out,n,channels); }
static void Finish() { Manager().system=nullptr; }
} // namespace soundtest
#include "soundmix_script.inc"
int main(int argc,char** argv) { return soundtest::Run(argc>1 ? std::atoi(argv[1]) : 1024); }
