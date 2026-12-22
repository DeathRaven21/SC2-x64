#include "gsm_launch32_fixture.h"

namespace gsmsession {
struct Original {
    vfs32::Vfs files{{},"."};
    script32::State vm;
    gsmpeers::Tree tree;
    explicit Original(const char* dir) {
        for (auto prefix:{"/lua","/maps/test","/maps/longname","/maps/incomplete","/maps/tiny","/maps/other","/maps/eight"})
            files.Add(dir,prefix,true);
        Word(0x18ca654)=P(vm.wrapper);
        Word(link+4)=Word(link+8)=link+4;
        tree.nil.head=257;
        Word(0x18f20ac)=P(&tree.nil);
        Check(!vm.Run(init));
    }
    ~Original() {
        Word(0x18ca654)=Word(0x18f20ac)=0;
    }
    void Step(Trial t) {
        gsmgame::Record game;
        U g=P(&game);
        Word(g+20)=t.Flags();
        Assign(g+0x48,t.Map());
        Assign(g+0x64,"/maps/unrelated");
        Word(g+0xbc)=t.Seed();
        B(g+0xd0)=t.Opt();
        B(g+0xd1)=t.Ranked();
        Word(g+0xd4)=U(t.Owner());
        Word(g+0xd8)=U(-22);
        B(g+0xdc)=1;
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
            U result[2]{};
            Check(Call(0xadd560,{g+0x18,0,0,0,P(result)},{P(&pair)})==P(result));
        }
        Peer peers[9];
        auto ids=t.Peers();
        Check(Word(link+4)==link+4 && Word(link+8)==link+4);
        for (U i=0;i<ids.size();++i) peers[i].Start(ids[i]);
        U s=current=Call(0xad5420,{},{g,t.Local()});
        Check(s && (Call(0xad4eb0,{0,s},{9,P(reinterpret_cast<void*>(Started))})&255));
        auto ok=(t.ViaLaunch()?Call(0xad6c60,{0,s},{1}):Call(0xad9bc0,{0,s}))&255;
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
        U end=Word(out+0x1c),it=Word(end);
        while (it!=end) {
            U p=it+16;
            Player(B(it+12),Word(p+16),int(Word(p+20)),int(Word(p+24)),int(Word(p+36)),
                   B(p+41),B(p+42),B(p+43),Word(p+48),String(p+64),String(p+92));
            Call(0xa7c7d0,{0,0,P(&it)});
        }
        if (launch) {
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
    HookJump(0xb7d2b0,reinterpret_cast<void*>(gsmsession::Log));
    SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
    int result=gsmsession::Run<gsmsession::Original>(argc,argv);
    disk32::Finish();
    return result;
}
