#include "sound_mixer.h"
namespace soundtest {
static void Options(System& system,bool connected,bool loaded,bool verbose) {
    Word(manager)=connected ? P(&system) : 0;
    Word(manager+0x134)=loaded;
    *reinterpret_cast<bool*>(0x18ca4ce)=verbose;
}
static void Inspect() {
    auto m=[](U offset) { return Word(manager+offset); };
    std::printf(" {%s:%d:%d:%u:%u:%u:%u:%08x:%08x:%08x}",
        reinterpret_cast<Text*>(manager+0x5c)->c_str(),int(m(0x118)),int(m(0x114)),m(0x28),
        m(0x1c),(m(0x34)-m(0x30))/32,m(0x10),m(0x120),m(0x124),m(0x128));
}
static void Set(const char* name,float value) {
    Text key(name);
    Call(0x5113b0,{0,P(&key),manager},{Bits(value)});
}
static void Read(const char* name) {
    Text key(name);
    std::printf(" =%08x",CallSSE(0x511520,{manager,0,0,0,P(&key)}));
}
static void Silence(const char* name,bool mute) {
    Text key(name);
    Call(0x5122b0,{P(&key)},{U(mute)});
    Call(0x512090,{},{U(mute)});
    Call(0x512140,{},{U(!mute)});
}
static void Filter(const char* name) {
    Text key(name);
    Call(0x511600,{0,0,0,0,0,manager},{P(&key)});
    Call(0x5116c0,{0,0,0,0,0,manager});
    if (Word(manager)) Call(0x512430);
}
static void MusicCue(const char* name) {
    Text key(name);
    Call(0x511a60,{manager,0,0,0,0,P(&key)});
}
static void Parameter(const char* name,float value) {
    Text key(name);
    Call(0x512320,{P(&key)},{Bits(value)});
}
static void Ambient(const char* name,bool enable) {
    Text key(name);
    Call(0x5118a0,{P(&key),manager});
    Call(0x511910,{0,manager,U(enable)});
}
static void Level(float level) { Word(manager+4)=Bits(level); }
static U Duck(float db) { return Call(0x511720,{0,0,0,0,manager},{Bits(db)}); }
static void Undo(U id) { Call(0x5117d0,{0,0,0,0,manager},{id}); }
static void Mix(const float* in,float* out,U n,U channels) {
    Check(!Call(0x511e80,{},{0,P(in),P(out),n,channels,0}));
}
} // namespace soundtest
#include "../soundmix_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return soundtest::Run(argc>1 ? std::atoi(argv[1]) : 1024);
}
