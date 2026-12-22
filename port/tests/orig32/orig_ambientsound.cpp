#include "sound_events.h"
#include "sti_strings.h"
#include "../ambientsound_fixture.h"

namespace soundtest {
constexpr U user=0x18f0c20;
static U list[4],slots[21],*camera=slots;
static U __cdecl CameraList() { return P(list); }
static const char* __thiscall Name(U) { return "WorldCamera"; }
static void __thiscall Viewport(U,float* origin,float* size) {
    origin[0]=origin[1]=0;size[0]=size[1]=2;
}
static float* __thiscall Project(U,float* dst,float* p) {
    dst[0]=1+p[0];dst[1]=1-p[1];return dst;
}
static float __thiscall Distance(U) { return 31.f+attempt; }

struct Original {
    U players[0x500/4]{},army[0x300/4]{},link=P(army),entities[2][0x200/4]{},handles[2]{};
    sti32::strings::RawMap tags[2]{};
    Original() {
        HookJump(0x9c12a0,reinterpret_cast<void*>(CameraList));
        slots[1]=Method(Name);slots[4]=Method(Viewport);
        slots[5]=Method(Project);slots[20]=Method(Distance);
        static U entry=P(&camera);
        list[1]=P(&entry);
        Word(0x18ca63c)=P(players);
        Word(P(players)+0x408)=P(&link);
        Word(P(players)+0x40c)=P(&link)+4;
        Word(P(army)+0x264)=P(players);
        Call(0x108dbe0);
        Check(Call(0xa9edd0)==user && Word(user)==0x139f0b0);
        U base[3]{};
        base[1]=base[2]=P(base+1);
        Call(0xa9fa60,{P(base+1)});
        Call(0xa9d6b0,{P(base)});
        Check(base[0]==0x139f078 && base[1]==base[2]);
    }
    ~Original() {
        Word(0x18ca63c)=0;
        Call(0x10be600);
        Finish();
    }
    void Begin(EventSystem& sys) {
        list[2]=list[1]+(attempt%3?4:0);
        Word(P(players)+0x4c0)=attempt%4==1?0:~0u;
        Word(P(players)+0x4c4)=attempt%4==2?0:~0u;
        Word(manager)=attempt%13?P(&sys):0;
        Word(manager+0x118)=attempt%4;
        for (U p:{0x18ca4cd,0x1527723,0x1526abb}) *reinterpret_cast<unsigned char*>(p)=0;
        *reinterpret_cast<unsigned char*>(0x15205b6)=!(attempt&4);
        for (int i=0;i<2;++i) {
            auto e=P(entities[i]);
            Word(e+0xa8)=Bits(1.f);
            Word(e+0x1a0)=Bits(-1.f);
            Word(e+0x70)=Word(e+0x8c)=Bits(1.f);
            Point p{.25f*float(attempt%9),.125f*i,1},q{.25f,-.25f,2};
            std::memcpy(entities[i]+0x80/4,&p,12);
            std::memcpy(entities[i]+0x9c/4,&q,12);
            handles[i]=Call(0xa9d7b0,{0,user},{e});
            Check(handles[i] && Word(handles[i])==0x139f0a8);
        }
    }
    void Controls(const std::string& name,float scale) {
        Text key(name.c_str());
        Call(0xa9eae0,{0,user},{P(&key),Bits(scale)});
        std::printf(" V%08x",Bits(float(CallF(0xa9eb90,{0,user},{P(&key)}))));
    }
    void Effects(bool value) { Call(0xa9ec30,{0,user},{U(value)}); }
    void Play() {
        Text path("F_test");
        Call(0xa9ec40,{0,user},{P(&path)});
        Call(0xa9ecd0,{0,user});
    }
    void Set(int i,int mode,const Tags& values) {
        using namespace sti32::strings;
        if (tags[i].head) Drop(tags[i],0);
        Init(tags[i],0);
        for (auto& pair:values) Insert(tags[i],pair,true);
        U e=P(entities[i]);
        Word(e+0x120)=U(mode);
        Word(e+0x150)=P(&tags[i]);
        Check(Call(0xa9d6c0,{e})==U(mode) && Call(0xa9d6d0,{e})==P(&tags[i]));
    }
    void Tick(int n) {
        Call(0xa9e730,{0,user});
        Check(Word(0x18f9584) && Word(Word(0x18f9584)+0x24)==U(n));
    }
    void Frame(float t) {
        for (auto handle:handles) Call(0xa9d8f0,{},{handle,Bits(t)});
    }
    void End() {
        for (int i:{1,0}) {
            Call(0xa9e0a0,{0,handles[i]});
            sti32::strings::Drop(tags[i],0);
        }
        Check(Word(user+0x74)==user+0x74 && Word(user+0x78)==user+0x74);
    }
};
} // namespace soundtest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return soundtest::TestAmbient<soundtest::Original>(argc,argv);
}
