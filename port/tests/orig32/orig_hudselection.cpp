#include "world_view.h"
#include "frontend_scene.h"
#include "../hudselection_fixture.h"

namespace hudselection {
using frontend32::Word;
using frontend32::Byte;
constexpr U panel=0x18f3e10;
constexpr U callbacks[]{0xbe7890,0xbe7960,0xbe7a70,0xbe7e70,0xbe7f80};
static frontend32::Scene scene;
static frontend32::Control widgets[ControlCount],parent;
static U record[ControlCount][24]{},children[6]{},cleanup,registered;
static std::string labels[ControlCount];
static U __cdecl AtExit(U f) { cleanup=f;return 0; }
static U __stdcall Load(const char* alias,const char* file) {
    Verify(!std::strcmp(alias,"hud_selection") && !std::strcmp(alias,file));return scene.Address();
}
static void __stdcall Remove(const char* name) { Verify(!registered && !std::strcmp(name,"hud_selection")); }
static void Bind(const char* name,U fn) {
    for (U i=0;i<5;++i) if (fn==callbacks[i]) {
        Verify(!std::strcmp(name,actions[i]));
        registered|=1u<<i;
        return;
    }
    std::abort();
}
static void __fastcall Drop(U,const char* key) {
    for (U i=0;i<5;++i) if (!std::strcmp(key,actions[i])) { registered&=~(1u<<i);return; }
    std::abort();
}
static void __cdecl Hide(U p) { Verify(p==scene.Address());std::printf("-"); }
static void __cdecl Show(U p) { Verify(p==scene.Address());std::printf("+"); }
static void __stdcall SetText(U item,stats32::Text* text,U a,U b) {
    Verify(!a && !b);
    for (U i=0;i<ControlCount;++i) if (item==widgets[i].Address()) {
        labels[i]=text->c_str();
        return;
    }
    std::abort();
}
extern "C" __attribute__((used)) void __cdecl SetSelectionIcon(U item,const char* name) {
    for (U i=0;i<ControlCount;++i) if (item==widgets[i].Address()) {
        labels[i]=name;return;
    }
    std::abort();
}
static __attribute__((naked)) void SetImage() {
    asm volatile("pushl 4(%esp);pushl %edi;call _SetSelectionIcon;addl $8,%esp;ret $4");
}
static U __stdcall Command(stats32::Text* out,U command) {
    stats32::Init(*out,Icon(command).c_str());return P(out);
}
static U sound[8]{};
static void __thiscall Sound(void*,stats32::Text* token) {
    std::printf("%c",std::strstr(token->c_str(),"deselection")?'-':'+');
}
static void __attribute__((naked)) Background() { asm volatile("ret $12"); }
static void RefreshButton(U) {}
static void __stdcall Submit(U,U set,U stop) {
    Verify(stop==1);
    U head=Word(set+4),mask=0;
    for (U p=Word(head);p!=head;Call(0x9cc9b0,{0,0,P(&p)}))
        mask|=1u<<Word(Word(p+16)-8+0x1a8);
    std::printf("S%x ",mask);
}
template<class F> static void Hook(U a,F f) { HookJump(a,reinterpret_cast<void*>(f)); }
static void Prepare() {
    frontend32::Prepare();frontend32::registration=Bind;
    Hook(0xefdfec,AtExit);Hook(0xb26ad0,Load);Hook(0xb26c20,Remove);Hook(0xb27250,Drop);
    Hook(0xb1b3d0,SetText);Hook(0xb17f00,SetImage);Hook(0xbcb5e0,Command);
    Hook(0xa8c3f0,Submit);Hook(0xf21edc,stats32::Format);
    Hook(0xb102c0,Background);frontend32::refresh=RefreshButton;
    sound[7]=P(reinterpret_cast<void*>(Sound));Word(0x18f0c20)=P(sound);
    Call(0x9c5d40,{0,0,0,0,0x18f3800});
    Word(0x18ca66c)=P(reinterpret_cast<void*>(Hide));Word(0x18ca770)=P(reinterpret_cast<void*>(Show));
    parent.data[10]=parent.data[11]=P(children);parent.data[12]=P(children+6);
    for (U i=0;i<ControlCount;++i) {
        auto& w=widgets[i];
        w.Init(Name(i).c_str());
        w.data[21]=3;
        w.data[0x48/4]=P(record[i]);
        if (i>=Button && i<Picture) record[i][0x5c/4]=i-Button;
        if (i>=Target && i<LeftPC) {
            record[i][0x5c/4]=i-Target;
            Call(0xb121f0,{0,0,0,0,0,w.Address()},{parent.Address()});
        }
    }
}

struct Original {
    Trial t;
    U rules;
    orders32::Unit units[24];
    worldselect::Original world;
    Original(worldselect::Data& grid,U catalog,Trial trial):t(trial),rules(catalog),world(grid,rules) {}
    auto& Ability(U i) { return *reinterpret_cast<stats32::Text*>(units[i].data+0x6a0/4); }
    void Begin() {
        scene.Reset(t.Visible(),t.Active());
        for (U i=0;i<ControlCount;++i) {
            auto& w=widgets[i];w.Flag(0x78)=1;
            w.data[2]=L(i);w.data[3]=R(i);w.data[4]=20;w.data[5]=48;
            labels[i].clear();scene.Add(w);
        }
        auto session=world.view.Address();
        Byte(session+0x560)=t.Hidden();Byte(0x18ca540)=t.Controller();
        Byte(0x18f253c)=0;
        for (U i=0;i<t.Count();++i) {
            auto& unit=units[i];unit.Init(i);
            auto bp=Call(0x5b6f60,{0,rules},{t.Ordinal(i)});
            unit.data[3]=session;unit.data[0x180/4]=P(world.view.army);
            unit.data[0x1ac/4]=bp;unit.data[0x5c0/4]=bp;
            unit.data[0x69c/4]=t.Command(i);
            stats32::Init(Ability(i),t.Ability(i));
            U pair[3]{};
            Call(0x9c5d70,{0,0,0,0,P(pair)},{world.Selection(),unit.Address()});
        }
        std::memset(reinterpret_cast<void*>(panel),0x5a,0x11c);
        Call(0x1090e80);Verify(cleanup==0x10bfdb0 && !Word(panel));
        for (U i=0;i<60;++i) Verify(!Word(panel+0x20+4*i));
        Word(panel+0x114)=0;
        Call(0xbe52b0);
        Verify(registered==31 && Word(panel)==scene.Address());
        if (t.Controller()) for (U i=0;i<60;++i) Verify(Word(panel+0x20+4*i)==widgets[i].Address());
    }
    void Refresh() {
        if (t.n%2) Call(0xbe65b0,{world.Selection()});
        else Call(0xbe6530,{},{panel});
    }
    void Start() { Call(0xbe5a40,{0,0,0,0,panel}); }
    void Move(bool right) { Call(0xbe76d0,{},{right}); }
    void Hover() {
        U event[20]{};
        auto& source=widgets[Target];
        Verify(frontend32::Dispatch(callbacks[3],source,event,"selection hover"));
        U unit=Call(0xbe5180,{panel});
        std::printf("T%u ",unit?Word(unit+0x1a8)+1:0);
        Verify(frontend32::Dispatch(callbacks[4],source,event,"selection tooltip leave"));
        Verify(!Call(0xbe5180,{panel}));
        if (t.Count()) {
            Call(0xbe5190,{panel,units[0].Address()});Verify(Call(0xbe5180,{panel})==units[0].Address());
            Call(0xbe5190,{panel,0});
        }
        auto first=Call(0xbe5130),selected=Word(panel+0x18);
        Call(0xbe5140,{first});Call(0xbe5120,{selected});
    }
    void Finish() {
        if (t.n%2) Call(0xbe7550,{},{panel});
        else Call(0xbe5a90,{0,0,0,0,panel});
    }
    void PC() {
        auto click=[](U action,U index,bool secondary) {
            U event[20]{};event[6]=secondary?3:0;
            Verify(frontend32::Dispatch(callbacks[action],widgets[Button+index],event,"selection action"));
        };
        std::printf("pc%u ",U(scene.Visible()));
        if (!scene.Visible()) return;
        for (U i=0;i<t.n%8 && widgets[RightPC].Flag(0x78);++i) click(1,0,false);
        if (t.n%3!=2 && widgets[LeftPC].Flag(0x78)) click(0,0,false);
        std::printf("%u %u%u ",Word(panel+0x18),U(widgets[LeftPC].Flag(0x78)),U(widgets[RightPC].Flag(0x78)));
        for (U j=0;j<10;++j) {
            Image(labels[Picture+j]);Image(labels[Number+j]);
        }
        U index=(t.n/9)%10;
        click(3,index,false);
        U hovered=Call(0xbe5180,{panel});
        std::printf("T%u ",hovered?Word(hovered+0x1a8)+1:0);
        click(4,index,false);
        click(2,index,t.n%2);
    }
    void Report() {
        std::printf("[%u%u%u%u%u:%u,%u,%u,%d,%d",U(scene.Visible()),U(Byte(panel+5)),U(Byte(0x18f253c)),
            Call(0xbe5170,{panel})&255,U(widgets[Nav].Flag(0x78)),Call(0xbe5150),Word(panel+0x18),
            Call(0xbe5130),int(Word(panel+0x114)),int(widgets[Right].data[2]));
        for (U i=0;i<6;++i) {
            U mask=0;for (U j=0;j<10;++j) mask|=U(widgets[i*10+j].Flag(0x78))<<j;
            std::printf(" %x",mask);
            for (U j:{4,6,7,8,9}) Image(labels[i*10+j]);
        }
        std::printf("] ");
    }
    void End() {
        Call(0xbe5980);
        // Tooltip membership borrows these units until the next mouseover.
        Call(0x9c2560,{0x18f3800});
        Call(0x9c5d40,{0,0,0,0,0x18f3800});
        Verify(!Word(panel) && !registered);
        if (t.n%2) Call(0xbe5270);
        Call(cleanup);
        Verify(!Word(panel+12) && !Word(panel+16) && !Word(panel+20));
        for (U i=0;i<t.Count();++i) stats32::Take(Ability(i));
    }
};
} // namespace hudselection

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    script32::Runtime runtime;
    std::uint32_t originalName[2]{};
    std::memcpy(originalName,reinterpret_cast<void*>(0xefdd2e),sizeof originalName);
    taskcounts32::Prepare();
    bind32::Entities();
    bind32::Install({});
    Call(0x106a160);
    bind32::CategoryBindings();
    cmd32::RegisterCommand();
    orders32::RegisterUserUnit(true);
    Call(0xb661b0);
    clients::Init();
    Call(0x1066560);
    Call(0x108b260);
    {
        bind32::EntitiesSession catalog(worldselect::BarRecords().c_str());
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        hudselection::Prepare();
        worldselect::Data grid;
        int n=argc>1?std::atoi(argv[1]):512;
        for (int i=0;i<n;++i) {
            hudselection::Trial t{unsigned(i)};
            hudselection::Original test(grid,catalog.rules,t);
            hudselection::Exercise(test,t);
        }
    }
    Call(0x9c2560,{0x18f3800});
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
