#include "world_view.h"
#include "hud_cleanup.h"
#include "frontend_scene.h"
#include "../hudidle_fixture.h"

namespace hudidle {
using frontend32::Word;
using frontend32::Byte;
constexpr U panel=0x18f3f48;
static frontend32::Scene scene;
static frontend32::Control widgets[Count];
static U cleanup,registered;
static std::string labels[Count];
static U __cdecl AtExit(U f) { cleanup=f;return 0; }
static U __stdcall Load(const char* alias,const char* file) {
    Check(!std::strcmp(alias,"pc_hud_idle_builders") && !std::strcmp(file,"hud_idle_builders"));
    return scene.Address();
}
static void __stdcall Remove(const char* name) {
    Check(!registered && !std::strcmp(name,"pc_hud_idle_builders"));
}
static void Bind(const char* name,U fn) {
    Check(fn==0xbea740 && !std::strcmp(name,"GotoBuilder"));registered=fn;
}
static void __fastcall Drop(U,const char* key) {
    Check(registered && !std::strcmp(key,"GotoBuilder"));registered=0;
}
static void __cdecl Hide(U p) { Check(p==scene.Address());std::printf("-"); }
static void __cdecl Show(U p) { Check(p==scene.Address());std::printf("+"); }
static void __stdcall SetText(U item,stats32::Text* text,U a,U b) {
    Check(!a && !b);
    for (U i=0;i<Count;++i) if (item==widgets[i].Address()) {
        labels[i]=text->c_str();
        return;
    }
    std::abort();
}
extern "C" __attribute__((used)) void __cdecl SetIdleIcon(U item,const char* name) {
    for (U i=0;i<Count;++i) if (item==widgets[i].Address()) {
        labels[i]=name;return;
    }
    std::abort();
}
static __attribute__((naked)) void SetImage() {
    asm volatile("pushl 4(%esp);pushl %edi;call _SetIdleIcon;addl $8,%esp;ret $4");
}
static void Refresh(U) {}
static U Selection(U set) {
    U head=Word(set+4),node=Word(head);
    Check(node!=head && Word(set+8)==1);
    return Word(Word(node+16)-8+0x1a8);
}
static void __stdcall Submit(U,U set,U stop) {
    Check(stop==1);std::printf("S%u ",Selection(set));
}
static U camera[24],table[24];
static U __cdecl Cameras() { return 1; }
static U __stdcall World(U id,const char* name) {
    Check(id==1 && !std::strcmp(name,"WorldCamera"));return P(camera);
}
static float __thiscall Distance(U* self) { Check(self==camera);return 54.5f; }
static void __thiscall Focus(U* self,U selected,U track,float distance,float time) {
    Check(self==camera && !track && distance==54.5f && time==0);
    std::printf("F%u",Selection(selected));
}
template<class F> static void Hook(U a,F f) { HookJump(a,reinterpret_cast<void*>(f)); }
static void Prepare() {
    hud32::Cleanup(0xbea7b0,{{0xbea834,0xa390c0}});
    hud32::Cleanup(0xbea900,{{0xbea997,0xa38f50}});
    frontend32::Prepare();frontend32::registration=Bind;frontend32::refresh=Refresh;
    Hook(0xefdfec,AtExit);Hook(0xb26ad0,Load);Hook(0xb26c20,Remove);Hook(0xb27250,Drop);
    Hook(0xb1b3d0,SetText);Hook(0xb17f00,SetImage);
    Hook(0xa8c3f0,Submit);Hook(0xf21edc,stats32::Format);
    Hook(0x9c12a0,Cameras);Hook(0x9c11a0,World);
    table[0x50/4]=P(reinterpret_cast<void*>(Distance));
    table[0x34/4]=P(reinterpret_cast<void*>(Focus));camera[0]=P(table);
    Word(0x18ca66c)=P(reinterpret_cast<void*>(Hide));Word(0x18ca770)=P(reinterpret_cast<void*>(Show));
    for (U i=0;i<Count;++i) widgets[i].Init(names[i]);
}

struct Original {
    Trial t;
    U rules;
    orders32::Unit units[Units];
    worldselect::Original world;
    U army[0x300/4]{},armies[1]{},queue[30]{},quick[2]{};
    Original(worldselect::Data& grid,U catalog,Trial trial):t(trial),rules(catalog),world(grid,catalog) {}
    void Start() {
        scene.Reset(t.Visible(),t.Active());
        for (U i=0;i<Count;++i) {
            auto& w=widgets[i];w.Flag(0x78)=w.Flag(0x9d)=1;
            w.data[0x50/4]=0;w.data[0x120/4]=w.data[0xc4/4]=~0u;
            labels[i].clear();scene.Add(w);
        }
        auto session=world.view.Address();
        Byte(session+0x560)=t.Hidden();Byte(0x18ca540)=t.Controller();
        Word(session+0x4c0)=t.Observer()?~0u:0;Word(session+0x408)=P(armies);
        armies[0]=t.Missing()?0:P(army);
        for (U k:{0x278,0x284,0x290}) Call(0x9ca190,{0,P(army)+k});
        for (U i=0;i<Units;++i) {
            auto& unit=units[i];unit.Init(i);
            auto bp=Call(0x5b6f60,{0,rules},{t.Ordinal(i)});
            unit.data[3]=session;unit.data[0x180/4]=P(army);
            unit.data[0x1ac/4]=bp;unit.data[0x5c0/4]=bp;
            if (t.Engineer(i)) Call(0xaa3380,{unit.Address(),P(army)});
            if (t.Factory(i)) Call(0xaa3480,{unit.Address(),P(army)});
            if (i==2) Call(0xaa3400,{unit.Address(),P(army)});
        }
        quick[0]=units[0].Address()+8;
        army[0x26c/4]=P(quick);army[0x270/4]=P(quick+(t.Commander()?2:0));army[0x274/4]=P(quick+2);
        units[0].data[0x680/4]=P(queue);queue[3]=t.Busy()?4:0;
        Byte(units[0].Address()+0x15d)=t.Dead();
        std::memset(reinterpret_cast<void*>(panel),0,0x10c);
        Call(0x1090f10);
        Check(cleanup==0x10bfe10 && !Word(panel) && Byte(panel+0x40));
        for (U i=0;i<5;++i) Check(Word(panel+0x48+i*4)==1);
        Call(0xbe92f0);
        if (t.Controller()) Check(!Word(panel) && !registered);
        else {
            Check(registered && Word(panel)==scene.Address());
            for (U i=0;i<Count;++i) Check(Word(panel+0x5c+i*4)==widgets[i].Address());
        }
    }
    void Update(U frame) {
        Byte(0x18f3b25)=t.Blocked(frame);
        Byte(units[0].Address()+0x292)=t.Idle()==bool(frame);
        army[0x188/4]=t.Faction(frame);
        Call(0xbe9950);
        std::printf("V%u%u ",U(scene.Visible()),U(Byte(panel+0x40)));
        if (t.Controller() || t.Missing() || t.Observer()) return;
        for (U i=0;i<6;++i) {
            auto k=3*i;
            std::printf("%u%u:%s:%x:%x:",U(widgets[k].Flag(0x78)),U(Enabled(i)),labels[k].c_str(),
                        widgets[k+1].data[0x120/4],widgets[k+2].data[0xc4/4]);
            Image(labels[k+2]);
            if (i<5) std::printf("%u/%u ",Word(panel+4+12*i+8),Word(panel+0x48+4*i));
        }
        std::printf("I%u ",U(widgets[18].Flag(0x78)));
    }
    void Expire() {
        // Remove a previously published land factory from every weak list.
        auto head=units[2].Address()+8;
        while (U link=Word(head)) {
            Word(head)=Word(link+4);
            Word(link)=Word(link+4)=0;
        }
    }
    bool Enabled(U i) { return widgets[3*i+1].Flag(0x9d); }
    void Click(U i) {
        U event[20]{};
        Check(frontend32::Dispatch(registered,widgets[3*i+1],event,"idle builder callback"));
    }
    void Shutdown() {
        Call(0xbe9820);Check(!registered && !Word(panel));
        for (U k:{0x278,0x284,0x290}) Call(0x9ca100,{0,P(army)+k});
        Call(cleanup);
    }
};
} // namespace hudidle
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
        bind32::EntitiesSession catalog(hudidle::records);
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        hudidle::Prepare();
        worldselect::Data grid;
        int n=argc>1?std::atoi(argv[1]):512;
        for (int i=0;i<n;++i) {
            hudidle::Trial t{unsigned(i)};
            hudidle::Original test(grid,catalog.rules,t);
            hudidle::Exercise(test,t);
        }
    }
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
