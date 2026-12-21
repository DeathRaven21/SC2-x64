#include "research_task.h"
#include "../research_data.h"

namespace researchtask {
using namespace aibrain32;
static U scriptType;
static void __stdcall Record(stats32::Text name) {
    Verify(name.capacity<16);
    std::printf("AI[%s] ",name.c_str());
}
struct Original {
    script32::State vm;
    Brain brain;
    Stats stats{brain};
    rules32::Rules rules{0x3c};
    research32::World world{vm};
    U sim=world.sim,army=world.entries[1],economy[33]{};
    armyresearch32::Data data{army};
    research32::Stage stage{sim};
    research32::Owner owner{army};
    Option quick;
    U setting=P(&quick),ids[4]{};

    static U __thiscall Parse(void* rules,category32::Category* c,const char*) {
        c->Init();
        c->helper=P(rules);
        return P(c);
    }

    explicit Original(FILE* file=nullptr) {
        Apply(vm);
        blueprint32::Run(vm,init);
        brain.Attach(vm,"brain");
        brain.At(0x34)=army;
        brain.At(0xcc)=sim;
        Word(army+0x26c)=P(&brain);
        Word(army+0x2b4)=P(&stats);
        Word(army+0x274)=P(economy);
        Check(Call(0x8a3020,{0,1},{P(economy),sim,0,0,0})==P(economy));
        Word(sim+0x8cc)=P(&rules);
        Word(sim+0x9fc)=P(&setting);
        Word(sim+0xa00)=Word(sim+0xa04)=P(&setting)+4;
        Word(0x18e6b3c)=0;
        rules.vt[0xcc/4]=P(reinterpret_cast<void*>(Parse));
        if (file) {
            std::string path,kind;
            Check(bpdata::Read(file,vm.Get(),path,kind) && kind=="ResearchDefinitions");
            U loaded[5]{};
            Call(0x46f450,{0,P(loaded)},{P(vm.wrapper),U(-1)});
            Call(0x426690,{},{vm.Get(),1});
            Set(vm.Get(),loaded,"loadedDefs");
            Release(loaded);
        }
        armyresearch32::Load(army);
        if (file) return;
        Check(data.Count()==4);
        armyresearch32::Walk(data.definitions,[&](U key,U def) {
            char c=reinterpret_cast<stats32::Text*>(def+20)->c_str()[0];
            ids[c=='a'?0:c=='b'?1:c=='g'?2:3]=key;
        });
        Check(!vm.Top());
    }
    ~Original() { Call(0x8a31b0,{0,P(economy)}); }

    U Count() const { return data.Count(); }
    U Find(const std::string& name) const {
        U id=~0u;
        armyresearch32::Walk(data.definitions,[&](U key,U def) {
            if (name==reinterpret_cast<stats32::Text*>(def+20)->c_str()) id=key;
        });
        return id;
    }
    U Stat(const char* key) {
        U it=Call(0x64f9a0,{},{P(&stats),P(key),0});
        return it ? Word(it+0x24):0;
    }
    std::string Callbacks() { return Result(vm); }
    void StartCatalog(bool useQuick,float points) {
        blueprint32::Run(vm,"reset()");
        economy[14]=Bits(777.25f);economy[15]=Bits(111.5f);economy[16]=Bits(points);
        quick.enabled=useQuick;
        owner.Init();
    }
    void Enqueue(U id) { research32::Issue(sim,1,~0u,id,1,false); }
    Progress Step() {
        stage.Tick();
        U root=owner.Root(),t=Word(root+12),c=Word(t+16);
        if (!owner.queue->Get(0)) {
            Check(c==root);
            return {};
        }
        Check(Word(c)==0x1384cdc && Word(c+0x70)==owner.queue->Get(0));
        U id=Word(c+0xac),def=data.Find(id);
        Check(Word(c+0xa8)==def);
        return {Call(0x8bfc90,{0,P(owner.queue)}),id,Word(c+0xa4),
                Word(c+0x24),Word(t+0x14),Word(def),Word(def+4),
                {economy[14],economy[15],economy[16]}};
    }
    void Begin(U i) {
        blueprint32::Run(vm,"reset()");
        for (U j=0;j<3;++j) economy[14+j]=Bits(Balance(i,j));
        for (U j=0;j<4;++j) {
            U def=data.Find(j);
            Word(def)=j+i%2;
            Word(def+4)=j&2;
        }
        quick.enabled=i%3==1;
        brain.At(0xd4)=(i&1)?P(this):0;
        owner.Init();
        Check(Word(owner.Root()+0x44)==P(owner.queue));
        research32::Issue(sim,1,~0u,ids[0],i%4,false);
        research32::Issue(sim,1,~0u,ids[1+(i/4)%3],1,false);
        if (i%10==1) {
            U c=world.Create(~0u,1,4,1,0);
            Call(0x8bff60,{c},{P(owner.queue),0});
        }
    }

    void Cancel() { Call(0x8c04c0,{P(owner.queue)}); }
    void Clear() { owner.queue->Clear(); }
    void Remove() { Call(0x8c0030,{P(owner.queue)}); }
    void Signal() {
        if (auto c=owner.queue->Get(0)) Call(0x8b7ac0,{c});
    }
    void Replace() { research32::Issue(sim,1,~0u,ids[3],1,true); }
    void Tick() {
        stage.Tick();
        U root=owner.Root(),thread=Word(root+12),top=Word(thread+16);
        Check(thread && Word(thread+12)==stage.value && top);
        Show(Word(thread+20));Show(Word(root+0x40)&255);
        Show(Word(root+0x2c));
        Show(Call(0x8bfc90,{0,P(owner.queue)}));
        Show(taskcounts32::Count(0x8bf420));
        if (top!=root) {
            Verify(Word(top)==0x1384cdc && Word(top+0x10)==root && Word(top+0x28)==root+0x2c);
            Verify(Call(0x8c1a00,{0,top+0x30})==scriptType);
            U ref[2]{};
            Call(0x8c1a20,{0,top+0x30},{P(ref)});
            Verify(ref[0]==top && ref[1]==scriptType);
            U tech=Word(top+0xac),cmd=Word(top+0x70);
            Verify(Call(0x8c1910,{cmd})==tech && Call(0x8c1920,{cmd})==Word(cmd+0x48));
            Verify(Word(top+0xa8)==data.Find(tech));
            Show(tech);Show(Word(top+0xa4));Show(Word(top+0x24));
            Show(Word(top+0x70)==owner.queue->Get(0));
        }
        for (U j=0;j<4;++j) {
            U def=data.Find(j);
            Show(Word(def));Show(Word(def+4));
        }
        for (U j=0;j<3;++j) Show(economy[14+j]);
        Show(Word(data.changes+8));
        armyresearch32::Walk(data.changes,[](U id,U value) {
            Show(id);Show(Word(value));Show(Word(value+4));
        });
    }
    void End() {
        owner.Reset();
        stage.Tick();
        Check(!Word(army+0x278) && !Word(army+0x27c));
        Check(!taskcounts32::Count(0x8bf420) && Word(stage.value)==stage.value);
        brain.At(0xd4)=0;
        for (auto* key:{learned,unlocked,spentMass,spentEnergy}) Show(Stat(key));
        std::printf("%s ",Result(vm).c_str());
        armyresearch32::ClearMap(data.changes,false);
        research32::Frame frame;
        world.Advance(frame,false);
        U digest[4]{};
        world.Digest(digest);
        for (U v:digest) Show(v);
        Check(!Word(world.db+12) && !vm.Top());
    }
};

void Reflection() {
    for (auto id:{0x1560328,0x15606a0,0x1558ec8}) bptest::Describe(id,4);
    bptest::Describe(0x1560354,8);
    bptest::Describe(0x15600b0,12);
    bptest::Describe(0x155fc5c,12);
    bptest::Describe(0x1558ea4,0x28);
    bptest::Describe(0x156008c,0x30);
    bptest::Describe(0x1560060,0x48);
    scriptType=bptest::Describe(0x1560530,0xb0);
    U blank[0xb0/4]{},ref[2]{};
    Check(Call(0x8bee80,{0,0,0,0,P(blank)})==P(blank));
    Check(!blank[3] && !blank[7] && !blank[8] && !blank[16] && !blank[17]);
    Call(0x8becf0,{},{P(blank)});
    Call(Word(scriptType+0x54),{},{P(ref),P(blank)});
    Check(ref[0]==P(blank) && ref[1]==scriptType && !blank[3] && !blank[7] && !blank[8]);
    Check(!blank[28] && !blank[41] && !blank[42] && !blank[43]);
    Call(Word(scriptType+0x5c),{},{P(blank)});
    Call(Word(scriptType+0x48),{},{P(ref)});
    Check(ref[0] && ref[1]==scriptType);
    Call(Word(scriptType+0x50),{},{ref[0]});
    Call(Word(scriptType+0x48),{},{P(ref)});
    Call(0x8c3690,{0,ref[0]+0x30},{1});
    Check(Call(0x8c19e0)==scriptType);
    Check(Call(0x8c1250)==bvser32::Lookup(0x1560354));
    Call(0x8be980,{0,P(blank)});
    Check(blank[0]==0x13849fc);
    Call(0x8be990,{0,P(blank)},{0});
    Call(0x8bea40,{},{P(blank)});
    Call(0x8beac0,{0,P(blank)},{0});
    for (U f:{0x8bf340,0x8c2ba0}) {
        U anchor[2]{P(blank+1),P(blank+1)};
        blank[1]=blank[2]=P(anchor);
        Call(f,{P(blank)});
        Check(anchor[0]==P(anchor) && anchor[1]==P(anchor) && blank[1]==P(blank+1));
    }
    Check(!taskcounts32::Count(0x8bf420));
    script32::State vm;
    U meta[5]{},other[5]{};
    Check(Call(0x500cb0,{0,0,0,0,P(vm.wrapper)},{0x1577dfc,P(meta)})==P(meta));
    Check(Call(0x500cb0,{0,0,0,0,P(vm.wrapper)},{0x1577dfc,P(other)})==P(other));
    Check(vm.Top()==1 && meta[1] && meta[1]==other[1]);
    Call(0x41f710,{0,P(other)});
    Call(0x41f710,{0,P(meta)});
}
void Cleanup() {
    for (U d:{0x1560530,0x1560060,0x156008c,0x1558ec8,0x1558ea4,
              0x155fc5c,0x15600b0,0x1560354})
        bptest::ReleaseType(bvser32::Lookup(d));
    for (U d:{0x18e69f0,0x18e6bc0}) {
        U type[30]{};
        Call(0x41f430,{},{P(type)});
        type[0]=Word(d);
        Call(Word(type[0]+8),{0,P(type)},{0});
    }
    for (U f:{0x10b3e50,0x10b3e20,0x10b3e10,0x10b3d90,0x10b3cd0,0x10b3b80,
              0x10b3be0,0x10b3a30,0x10b3a20,0x10b3940,0x10b38e0})
        Call(f);
}
} // namespace researchtask
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    research32::PrepareTasks();
    researchtask::Reflection();
    HookJump(0x967610,reinterpret_cast<void*>(researchtask::Record));
    int n=argc>1 ? std::atoi(argv[1]):256;
    int status=n ? researchtask::Cases<researchtask::Original>(n):
                   researchtask::Catalogs<researchtask::Original>();
    researchtask::Cleanup();
    Call(0x109bca0);Call(0x109bc40);Call(0x109bbb0);
    return status;
}
