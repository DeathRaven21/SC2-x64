#pragma once
#include "script_state.h"
#include "statvalues.h"
#include "sti_strings.h"
#include "../campaignmenu_fixture.h"

namespace campaignmenu {
using bvser32::Word;
constexpr U self=0x18f5a50;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
inline U wrapper=0;
inline U __cdecl State() { return wrapper; }

struct Panel {
    U scene[0x44/4]{},items[128]{};
    U wheel[0xb0/4]{};
    Panel() {
        scene[2]=scene[3]=P(items);
        scene[4]=P(items+128);
        stats32::Init(*reinterpret_cast<stats32::Text*>(wheel+22),"rs_menu_wheel");
    }
    void Configure(Case t,int i) {
        Byte(P(scene)+0x24)=t.Visible(i);
        Byte(P(scene)+0x25)=t.Active(i);
        scene[3]=scene[2];
        wheel[0x98/4]=0;
        if (i && t.Wheel()) Add(wheel);
    }
    void Add(U* control) { Word(scene[3])=P(control);scene[3]+=4; }
};
inline Panel* screens;
inline U __stdcall Resolve(stats32::Text* text,const char* name,const char* suffix) {
    Check(!*suffix);
    stats32::Init(*text,name);
    return P(text);
}
inline U __stdcall LoadScene(const char* alias,const char* name) {
    Load(alias,name);
    return P(screens[std::strcmp(alias,"campaign_menu")?1:0].scene);
}
inline void __stdcall RemoveScene(const char* alias) { Remove(alias); }
inline void __cdecl Hidden(U pointer) {
    const int id=pointer==P(screens[0].scene)?0:1;
    Check(P(screens[id].scene)==pointer && !Byte(pointer+0x24) && Byte(pointer+0x25));
    Hide(id);
}
extern "C" __attribute__((used)) void __cdecl AddCallback(const char* name,U f) {
    constexpr U table[]{0xc31150,0xc31550,0xc31440,0xc316a0,0xc317a0,0xc31870,0xc31930,
                        0xc319a0,0xc31a10,0xc31aa0,0xc31bb0,0xc31c20,0xc31cb0};
    for (U i=0;i<13;++i) if (table[i]==f) { Add(name,i);return; }
    Check(false);
}
static __attribute__((naked)) void Bind() {
    asm volatile("pushl 4(%esp); pushl %edi; call _AddCallback; addl $8,%esp; ret $4");
}
inline void __fastcall Unbind(U,const char* name) { Drop(name); }

struct Original {
    script32::State vm;
    Panel panels[2];
    Case trial{};
    Original() {
        wrapper=P(vm.wrapper);screens=panels;
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Hidden));
        HookJump(0xac1100,reinterpret_cast<void*>(State));
        HookJump(0xb27830,reinterpret_cast<void*>(Resolve));
        HookJump(0xb26ad0,reinterpret_cast<void*>(LoadScene));
        HookJump(0xb26c20,reinterpret_cast<void*>(RemoveScene));
        HookJump(0xb27110,reinterpret_cast<void*>(Bind));
        HookJump(0xb27250,reinterpret_cast<void*>(Unbind));
        Check(!vm.Run(setup));
        Check(Call(0xc2b7a0)==self);
    }
    ~Original() {
        Call(0xc2b8a0);
        Word(0x18ca66c)=Word(0x18ca540)=0;
    }
    void Start(Case t) {
        trial=t;
        Word(0x18ca540)=t.Controller();
        panels[0].Configure(t,0);
        panels[1].Configure(t,1);
        Check(!vm.Run(("i="+std::to_string(t.i)).c_str()));
        Word(self+0x40)=99;
        Call(0xc2b9b0,{0,self});
        Check(!vm.Top() && Byte(self+0x78) && !Word(self+0x40));
    }
    void Verify() {
        std::printf(" %d/%u/%u/%u/%u",int(Word(self+0x58)),Word(self+0x74),
                    Byte(P(panels[0].scene)+0x24),Byte(P(panels[1].scene)+0x24),panels[1].wheel[0x98/4]);
        for (auto* cue:{"launch","select"}) {
            reftest::Text key;
            key.assign(cue,std::strlen(cue));
            auto* text=reinterpret_cast<const char*>(Call(0xc31010,{},{P(&key)}));
            std::printf(" [%s]",text?text:"<nil>");
        }
    }
    void Stop() {
        Call(0xc2be90);
        Check(!Byte(self+0x78) && !vm.Top());
    }
};
} // namespace campaignmenu
