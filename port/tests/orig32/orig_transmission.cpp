#include "frontend_scene.h"
#include "blueprint.h"
#include "scene_movie.h"
#include "classic_locale.h"
#include "../transmission_fixture.h"

namespace transmission {
using frontend32::Byte;
using frontend32::Word;
using frontend32::Control;
using frontend32::Scene;
using stats32::Text;
inline Scene* screen;
inline Control* elements;
inline bool hasVoice;
inline std::string speaker,message;
inline U shutdown=0;

static U __cdecl AtExit(U entry) { shutdown=entry;return 0; }
static U __stdcall LoadScene(const char* alias,const char* file) {
    Load(alias,file);
    return screen->Address();
}
static void __stdcall RemoveScene(const char* alias) {
    if (Word(elements[3].Address()+0x84)) scenemovie::Sample::Released();
    Remove(alias);
}
static void __cdecl ShowScene(U scene) {
    Check(scene==screen->Address() && screen->Visible());
    Visible(true);
}
static void __cdecl HideScene(U scene) {
    Check(scene==screen->Address() && !screen->Visible());
    Visible(false);
}
static void __stdcall Set(U p,const Text* s,U a,U b) {
    Check(!a && !b);
    if (p==elements[2].Address()) speaker=s->c_str();
    else {
        Check(p==elements[1].Address());
        message=s->c_str();
        Word(p+0xa0)=Word(p+0x9c)+28*Lines(message);
    }
}
static U __cdecl Sound() { return 1; }
static U __stdcall FindCue(U manager,const char* cue,U owner) {
    Check(manager==1 && owner==0x18f4498);
    Acquire(cue);
    Word(owner)=hasVoice;
    return hasVoice;
}
static U __cdecl Voice() { Play();return 1; }

static U State(U handle) {
    U state=Word(handle);
    Check(state && !Word(handle+4));
    Check(!std::strcmp(reinterpret_cast<Text*>(state+8)->c_str(),"Load PIP"));
    Check(Word(state+0x30)==0xbf65c0);
    return state;
}
extern "C" __attribute__((used)) void __cdecl QueueTransmission(U owner) {
    Check(owner==Word(0x18f44d4) && Word(State(owner)+0x48)==0);
}
static __attribute__((naked)) void Start() {
    asm volatile("pushl %esi;call _QueueTransmission;addl $4,%esp;ret");
}
// No operating-system worker is created. The fixture advances the saved
// callback and changes the task state explicitly on Finish().
static void __stdcall Release(U owner) {
    U state=State(owner);
    stats32::Take(*reinterpret_cast<Text*>(state+8));
    Call(0xbbc8a0,{},{state});
    Word(owner)=0;
}

struct Original : scenemovie::MovieHost {
    Case c;
    Scene scene;
    Control widgets[4];
    script32::State vm;
    U font[8]{},rows[28*16/4]{};
    explicit Original(Case current):MovieHost(current.n),c(current) {
        screen=&scene;
        elements=widgets;
        hasVoice=c.HasVoice();
        speaker.clear();
        message.clear();
        scene.Reset(c.Initial(),c.Active());
        for (int i=0;i<4;++i) {
            widgets[i].Init(controls[i]);
            if (i!=3 || c.HasMovie()) scene.Add(widgets[i]);
        }
        auto dialog=widgets[1].Address();
        font[5]=Bits(8);
        Word(dialog+0x14)=U(c.Height());
        Word(dialog+0xe4)=P(font);
        Word(dialog+0x9c)=Word(dialog+0xa0)=P(rows);
        Byte(widgets[3].Address()+0x80)=c.Loop();
        stats32::Init(*reinterpret_cast<Text*>(widgets[3].Address()+0x88),"");
        Word(0x18f2500)=Word(0x18f2504)=~0u;
        Word(0x18ca654)=P(vm.wrapper);
        Byte(0x18ca540)=c.Controller();
        Word(0x18ca770)=P(reinterpret_cast<void*>(ShowScene));
        Word(0x18ca66c)=P(reinterpret_cast<void*>(HideScene));
        Call(0x10913b0);
        Check(shutdown==0x10bff00);
        auto form=Word(0x1528298);
        for (U callback:{0xbf7380u,0xbf7140u}) {
            Check(form && Word(form+20)==callback);
            if (!c.n) std::printf(" %s %s %s",reinterpret_cast<char*>(Word(form+4)),
                reinterpret_cast<char*>(Word(form+8)),reinterpret_cast<char*>(Word(form+12)));
            form=Word(form+16);
        }
        Check(!form);
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
    }
    static void Filter(const char* input,U n,char value,char* out,U& found,U& copied) {
        U result[2]{};
        U owner=0xfffffffcu,output=0xfffffff8u;
        Call(0xbf7730,{P(result)},{P(&value),owner,P(input),owner,P(input+n)});
        Check(result[0]==owner);
        found=result[1]-P(input);
        Check(found<=n);
        U other[2]{};
        Call(0xbf77a0,{0,0,0,0,P(&value),P(other)},{owner,P(input),owner,P(input+n)});
        Check(other[0]==owner && other[1]==result[1]);
        if (found<n) {
            U before[2]{};
            Call(0xbf7820,{P(before),P(other)});
            Check(before[0]==owner && before[1]==result[1] && other[1]==result[1]+1);
        }
        Call(0xbf7760,{0,0,0,0,P(result),P(&value)},
             {owner,P(input),owner,P(input+n),output,P(out)});
        Check(result[0]==output);
        copied=result[1]-P(out);
        Check(copied<=n);
    }
    void Run(const std::string& code) { blueprint32::Run(vm,code); }
    void Init() {
        Call(0xbf62d0);
        Check(Word(0x18f4490)==widgets[0].Address());
        Check(Word(0x18f4494)==(c.HasMovie()?widgets[3].Address():0));
    }
    void Show(bool value) { Call(0xbf6f80,{},{U(value)}); }
    void Tick(float delta) { Call(0xbf6dc0,{},{Bits(delta)}); }
    void Finish() {
        if (U task=Word(0x18f44d4)) {
            auto state=State(task);
            Check(Call(Word(state+0x30))&255);
            Word(state+0x48)=4;
        }
    }
    void Inspect() {
        auto dialog=widgets[1].Address();
        auto path=Call(0xbf6170);
        Check(path==0x18f44b8 && Call(0xbf6160)==0x18f44d8);
        Check(Call(0xbf6140,{widgets[3].Address()})==widgets[3].Address()+0x88);
        Check((Call(0xbf6150,{0,0x18f4498})&255)==bool(Word(0x18f4498)));
        Check(Byte(dialog+4)==Byte(dialog+0xf4));
        transmission::Inspect(scene.Visible(),Byte(0x18f4480),Word(0x18f44d4)!=0,
             Word(0x18f447c),int(Word(0x18f4484)),speaker.c_str(),message.c_str(),
             Byte(dialog+0xf4),Word(dialog+0xf8),reinterpret_cast<Text*>(path)->c_str(),
             widgets[3].Flag(0xa4));
    }
    void Close() {
        auto dialog=widgets[1].Address();
        Call(0xbf6120,{c.n&1,dialog});
        Check(Byte(dialog+4)==(c.n&1) && Byte(dialog+0xf4)==(c.n&1));
        Call(0xbf6130,{dialog,0,0,0,0,0,c.n*46013});
        Check(Word(dialog+0xf8)==c.n*46013);
        Call(0xbf7000);
        Check(!Word(0x18f44d4) && !Word(0x18f4470) && Word(0x18f44dc)==Word(0x18f44e0));
        stats32::Take(*reinterpret_cast<Text*>(widgets[3].Address()+0x88));
        Call(shutdown);
        Word(0x18ca654)=Word(0x18ca770)=Word(0x18ca66c)=0;
        Check(!vm.Top());
    }
};
inline void Prepare() {
    frontend32::Prepare();
    scenemovie::MovieHost::Setup();
    HookJump(0xefdfec,reinterpret_cast<void*>(AtExit));
    HookJump(0xb26ad0,reinterpret_cast<void*>(LoadScene));
    HookJump(0xb26c20,reinterpret_cast<void*>(RemoveScene));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(Set));
    HookJump(0x50fd20,reinterpret_cast<void*>(Sound));
    HookJump(0x511c40,reinterpret_cast<void*>(FindCue));
    HookJump(0x5127a0,reinterpret_cast<void*>(Voice));
    HookJump(0x414f20,reinterpret_cast<void*>(Start));
    HookJump(0x414d50,reinterpret_cast<void*>(Release));
    HookJump(0x475260,reinterpret_cast<void*>(Preload));
    HookJump(0x475380,reinterpret_cast<void*>(Evict));
    Call(0x1066560);
    Call(0x10913d0);
    Call(0x10913e0);
}
} // namespace transmission
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    script32::Runtime runtime;
    transmission::Prepare();
    return transmission::Run<transmission::Original>(argc,argv);
}