// Verify the displayed labels and highlighted ties against the PC formatter.
#define SC2_TEST_GAME_PRINTF
#include "classic_locale.h"
#include "frontend_scene.h"
#include "gsm_game.h"
#include "../mppages_fixture.h"

namespace mppages {
using frontend32::Word;
using frontend32::Byte;
struct Widget : frontend32::Control {
    U definition[32]{};
    std::string image;
    stats32::Text& Label() { return *reinterpret_cast<stats32::Text*>(Address()+0x7c); }
    Widget() {
        Word(Address()+0x48)=P(definition);
        Label().capacity=15;
    }
    ~Widget() { stats32::Take(Label()); }
};
static void __stdcall SetText(Widget* w,const stats32::Text* text,U a,U b) {
    Check(w && !a && b==(std::strstr(w->Name().c_str(),"name")!=nullptr));
    stats32::Take(w->Label());
    stats32::Init(w->Label(),text->c_str());
}
extern "C" __attribute__((used)) void __cdecl SetScoreImage(Widget* w,const char* name) {
    Check(w);
    w->image=name;
}
static __attribute__((naked)) void Texture() {
    asm volatile("pushl 4(%esp);pushl %edi;call _SetScoreImage;addl $8,%esp;ret $4");
}
static U __fastcall TopColor(const char* key) { return Color(key); }
static U release;
static int __cdecl RegisterExit(U fn) { release=fn;return 0; }
static void Prepare() {
    frontend32::Prepare();
    frontend32::localize=Localize;
    stats32::PrepareValues();
    HookJump(0xefdfec,reinterpret_cast<void*>(RegisterExit));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(SetText));
    HookJump(0xb17f00,reinterpret_cast<void*>(Texture));
    HookJump(0xb27c40,reinterpret_cast<void*>(TopColor));
}
static void Text(U key,const std::string& value) {
    Call(0x405770,{0,key},{P(value.data()),U(value.size())});
}
struct Original {
    Trial t;
    std::vector<std::string> names;
    std::map<std::string,Widget> widgets;
    frontend32::Scene scene;
    U actor,world[0x580/4]{},rows[8]{},winners[8]{},losers[8]{};
    explicit Original(Trial state):t(state),names(t.Names()) {
        std::memset(reinterpret_cast<void*>(0x18f76f8),0,0x1f0);
        Call(0x1094dd0);
        Check(release==0x10c0f60);
        Byte(0x18ca540)=t.Pad();
        Word(0x18ca63c)=t.Session()?P(world):0;
        Word(0x18f77bc)=scene.Address();
        scene.Reset(true,true);
        for (U j=0;j<names.size();++j) {
            auto& w=widgets[names[j]];
            w.Init(names[j].c_str());
            w.Flag(0x78)=t.Shown(j);
            Word(w.Address()+0xe8)=defaultColor;
            scene.Add(w);
        }
        for (int j=0;j<4;++j) {
            auto& w=widgets.at(tabs[j]);
            w.definition[0x5c/4]=j;
            Word(0x18f7828+4*j)=w.Address();
            if (t.Pad()) {
                Word(0x18f7838+4*j)=widgets.at("p"+std::to_string(j+1)+"_selected").Address();
                Word(0x18f7848+4*j)=widgets.at("g_player"+std::to_string(j+1)).Address();
            }
        }
        Word(0x18f7820)=t.Current();Word(0x18f781c)=t.Stat();Word(0x18f7824)=t.Tab();
        for (auto* key:keys) {
            stats32::Text entry{};
            stats32::Init(entry,key);
            Word(Call(0xcac6e0,{0,P(&entry)},{0x18f77e8}))=t.Page();
            stats32::Take(entry);
        }
        Byte(0x18f77c5)=t.Ended();
        U won=0,lost=0;
        gsmgame::Record game;
        for (U j=0;j<t.Count();++j) {
            U p=rows[j]=Call(0xcac580,{0,0,0,0,0,0x18f77dc},{P(&j)});
            Word(p)=t.Slot(j);Word(p+0x68)=t.Team(j);
            Text(p+4,t.Name(j));Text(p+0x44,t.Flag(j));Text(p+0x28,t.Icon(j));
            for (U page=1;page<=3;++page) for (U k=0;k<4;++k) if (t.HasStat(j,k)) {
                stats32::Text key{};
                stats32::Init(key,keys[k]);
                Word(Call(0x513ee0,{0,P(&key)},{p+0x70+12*(page-1)}))=floats::Bits(t.Value(j,k,page));
                stats32::Take(key);
            }
            U counters=Word(p+0x6c)=Call(0x87f980,{0,0x18f77d0},{P(&j)});
            if (t.Scored(j)) {
                stats32::Text key{};
                stats32::Init(key,"TotalScore");
                Word(Call(0x513ee0,{0,P(&key)},{counters}))=floats::Bits(t.Points(j));
                stats32::Take(key);
            }
            if (t.Won(j)) winners[won++]=p;
            else losers[lost++]=p;
            if (t.HasSlot(j)) {
                gsmgame::PlayerPair pair{U(j),{}};
                U data=P(&pair.data),out[2]{};
                Word(data+0x10)=t.Slot(j);
                Byte(data+0x29)=t.Faction(j);
                Check(Call(0xadd560,{P(&game)+24,0,0,0,P(out)},{P(&pair)})==P(out));
            }
        }
        Word(0x18f77b0)=P(rows);
        Word(0x18f77b4)=P(rows+t.Count());
        Word(0x18f7790)=P(winners);
        Word(0x18f7794)=P(winners+won);
        Word(0x18f77a0)=P(losers);
        Word(0x18f77a4)=P(losers+lost);
        actor=Word(P(world)+0x564)=Call(0xad5420,{},{P(&game),0});
        Check(actor);
    }
    ~Original() {
        Word(0x18ca63c)=0;
        Word(0x18f77b0)=Word(0x18f77b4)=0;
        Word(0x18f7790)=Word(0x18f7794)=0;
        Word(0x18f77a0)=Word(0x18f77a4)=0;
        Call(bvser32::Slot(actor,2),{0,actor},{1});
        Call(release);
    }
    void Show() {
        static constexpr U functions[]{0,0xcab250,0xcab2d0,0xcab350};
        Call(t.overview?0xcaa130:functions[t.Page()]);
    }
    void Scroll() { Word(0x18f781c)=(t.Stat()+1)%4;Call(0xca9cf0); }
    void Dump() {
        std::printf(" c%u",colors);
        if (t.overview) for (U j=0;j<t.Count();++j)
            std::printf(" r%08x/%u",Word(rows[j]+0x64),Word(Word(rows[j]+0x6c)+8));
        for (U j=0;j<names.size();++j) {
            auto& w=widgets.at(names[j]);
            U fill=Word(w.Address()+0xa4);
            if (t.overview && fill) std::printf(" f%u:%08x",j,fill);
            Emit(j,w.Flag(0x78)!=t.Shown(j),Word(w.Address()+0xe8),w.Label().c_str(),w.image);
        }
    }
};
} // namespace mppages
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    mppages::Prepare();
    return mppages::Run<mppages::Original>(argc,argv);
}
