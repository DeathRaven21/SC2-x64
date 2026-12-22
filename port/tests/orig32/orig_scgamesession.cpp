#include "gsm_launch32_fixture.h"
#include "blueprint.h"
#include "../scgamesession_fixture.h"

namespace gsmsession {
static U prefs,vt[17],wrapper;
static SCTrial trial{Trial{0}};
static long long __cdecl Clock() { return 1; }
static U __cdecl Prefs() { return P(&prefs); }
static U __fastcall Read(U owner,U,U* value,stats32::Text* key) {
    Check(owner==P(&prefs) && !std::strcmp(key->c_str(),"profile"));
    std::memset(value,0,20);
    blueprint32::Get(wrapper,value,key->c_str());
    return P(value);
}
static int __fastcall GetInt(U owner,U,stats32::Text* key,int fallback) {
    Check(owner==P(&prefs) && !std::strcmp(key->c_str(),"profile.current") && !fallback);
    return trial.ProfileIndex();
}
static U __cdecl Command(const char* name,U argument) {
    if (std::strcmp(name,"/nonis")) return 0;
    Check(!argument);
    return trial.ForceNoNIS();
}
static void __thiscall Mute(U owner,U id,U on) {
    Check(owner==0x18f0b38 && on==1);
    Muted(id,on);
}
struct Original {
    vfs32::Vfs files{{},"."};
    script32::State vm;
    gsmpeers::Tree tree;
    explicit Original(const char* dir) {
        for (auto prefix:{"/lua","/maps/test","/maps/longname","/maps/incomplete","/maps/tiny","/maps/other","/maps/eight"})
            files.Add(dir,prefix,true);
        Word(0x18ca654)=wrapper=P(vm.wrapper);
        prefs=P(vt);
        vt[4]=P(reinterpret_cast<void*>(GetInt));
        vt[16]=P(reinterpret_cast<void*>(Read));
        Word(link+4)=Word(link+8)=link+4;
        tree.nil.head=257;
        Word(0x18f20ac)=P(&tree.nil);
        Check(!vm.Run(scInit));
    }
    ~Original() {
        Word(0x18ca654)=Word(0x18f20ac)=0;
    }
    void Step(SCTrial t) {
        trial=t;
        blueprint32::Run(vm,t.InitVM()+" profile="+t.Profile());
        U s=current=Call(0xc942f0);
        Check(s && bvser32::Slot(s,0)==0xc91da0);
        Word(s+0x1d0)=t.Local();
        B(s+0x298)=1;
        U g=s+0x18;
        Word(g+20)=t.Flags();
        Assign(g+0x48,"unused");
        Assign(g+0x64,t.Path());
        B(g+0x80)=t.Limit();
        Assign(g+0xa0,t.Victory());
        Word(g+0xfc)=U(t.Cap());
        Assign(g+0x11c,t.Prebuilt());
        Assign(g+0x138,t.Rush());
        Assign(g+0x100,t.Fog());
        Assign(g+0xe0,t.Spawn());
        B(g+0x154)=t.Allow();
        Word(g+0x158)=U(t.Difficulty());
        B(g+0x15c)=t.NoNIS();
        B(g+0x1a5)=t.Ranked();
        B(g+0x1b7)=t.DLC();
        for (auto& item:t.Options()) gsmgame::Option(g,item);
        Word(g+0xbc)=t.Seed();
        B(g+0xd0)=t.Opt();
        B(g+0xd1)=t.Replays();
        Word(g+0xd4)=U(t.Owner());
        Word(g+0xd8)=U(t.Speed());
        B(g+0xdc)=t.Adjustable();
        B(g+0xdd)=t.Campaign();
        for (U j=0;j<t.Count();++j) {
            gsmgame::PlayerPair pair{j,{}};
            U p=P(&pair.data);
            Word(p+0x10)=t.Id(j);
            Word(p+0x18)=9;
            B(p+0x28)=j;
            B(p+0x29)=t.Faction(j);
            B(p+0x2a)=j<t.Humans();
            B(p+0x2b)=t.Observer(j);
            Assign(p+0x40,t.Name(j));
            Assign(p+0x5c,t.Group(j));
            Word(p+0x24)=U(t.Team(j));
            Word(p+0x1c)=U(t.ArmyColor(j));
            Word(p+0x20)=U(t.Color(j));
            Assign(p+0x78,t.AI(j));
            B(p+0x35)=t.Start(j);
            B(p+0x36)=t.Ready(j);
            B(p+0x2c)=t.Civilian(j);
            auto& fields=*reinterpret_cast<sti32::strings::RawMap*>(p+0x94);
            for (auto& kv:t.Fields(j)) sti32::strings::Insert(fields,kv,true);
            U result[2]{};
            Check(Call(0xadd560,{g+0x18,0,0,0,P(result)},{P(&pair)})==P(result));
        }
        Peer peers[9];
        auto ids=t.Peers();
        Check(Word(link+4)==link+4 && Word(link+8)==link+4);
        for (U i=0;i<ids.size();++i) peers[i].Start(ids[i]);
        Check(s && (Call(0xad4eb0,{0,s},{9,P(reinterpret_cast<void*>(Started))})&255));
        auto ok=(t.ViaLaunch()?Call(0xad6c60,{0,s},{1}):Call(0xc91da0,{0,s}))&255;
        U launch=Word(0x18f069c);
        Check(t.ViaLaunch()?ok:(ok==bool(launch)));
        Check(!Word(link+0x50));
        for (U i=0;i<ids.size();++i) {
            auto* slots=peers[i].object+3;
            std::printf(" w%u.%u.%u",ids[i],slots[110]==link,slots[130]==link);
        }
        std::printf(" =%u.%d.%u",ok,int(Word(s+0x29c)),Word(0x18ca630));
        U out=s+24;
        std::printf(" speed%d.%u",int(Word(out+0xd8)),B(out+0xdc));
        blueprint32::Run(vm,"result=tostring((profile and profile.LoadingFaction) or -1)");
        int loading=std::atoi(blueprint32::Result(vm).c_str());
        blueprint32::Run(vm,"result=tostring(calls)");
        Settings(B(g+0x15c),loading,std::atoi(blueprint32::Result(vm).c_str()));
        U end=Word(out+0x1c),it=Word(end);
        while (it!=end) {
            U p=it+16;
            std::printf(" slot%u",B(p+0x35));
            Player(B(it+12),Word(p+16),int(Word(p+20)),int(Word(p+24)),int(Word(p+36)),
                   B(p+41),B(p+42),B(p+43),Word(p+48),String(p+64),String(p+92));
            Call(0xa7c7d0,{0,0,P(&it)});
        }
        if (launch) {
            std::printf(" ranked%u",B(Word(launch+0x1c)+0x98));
            ReadLaunch(launch,s);
            Word(launch+0x2c)=0;
            Call(0xa75020,{0x18f069c});
            Word(0x18f069c)=Word(0x18ca630)=0;
        }
        Call(bvser32::Slot(s,2),{0,s},{1});
        Check(!vm.Top());
    }
};
} // namespace gsmsession

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    vfs32::Prepare(nullptr);
    bvser32::Redirect();
    clients::Init();
    HookJump(0xaca9b0,reinterpret_cast<void*>(gsmsession::Prefs));
    HookJump(0x41f790,reinterpret_cast<void*>(gsmsession::Command));
    HookJump(0xa9b0b0,reinterpret_cast<void*>(gsmsession::Mute));
    HookJump(0xb81330,reinterpret_cast<void*>(gsmsession::Clock));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(gsmsession::Log));
    SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
    int result=gsmsession::Run<gsmsession::Original>(argc,argv);
    disk32::Finish();
    return result;
}
