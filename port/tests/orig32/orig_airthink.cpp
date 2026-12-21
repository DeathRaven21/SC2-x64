#include "recon_target_host.h"
#include "influence_map.h"
#include "../air_think_fixture.h"

namespace airThink {
using namespace platoon32;
struct Driver : reconTarget::Original {
    Plan plan;
    std::uint16_t elevation[129*129]{};
    std::uint8_t cells[128*128]{};
    struct Grid {
        std::uint16_t width=128,height=128;
        U pad=0,origin=0;
        const std::uint8_t* values;
    } grid{128,128,0,0,cells};
    U cellData=P(&grid),entries[16]{},paths[5]{0,P(entries),P(entries+8),P(entries+8),P(entries+16)},address=P(paths);
    U armies[3]{army,P(enemy),army};
    influence32::Map influence;
    aibrain32::Brain storage,other;
    U first[0x280/4]{};
    U* NetworkOwner() { return plan.Shared()?other.data:brain; }
    U old=0;
    static U __thiscall Parse(void* rules,Category* out,const char* name) {
        out->Init();out->helper=P(rules);
        if (std::strcmp(name,"DEFENSE") && std::strncmp(name,"SILO ",5))
            for (U j=0;j<N;++j) out->Add(32+j);
        return P(out);
    }
    static U __thiscall Lookup(void*,const char* name) {
        return !std::strcmp(name,"COMMAND")?P(&current->capture):P(&current->empty);
    }
    U& Var(U var) {
        U obj=Call(0x87a370,{0,0,0,0,0,sim},{var});
        return Word(Call(Word(Word(obj)+8),{0,obj}));
    }
    explicit Driver(Plan t) : reconTarget::Original(t.Scene()),plan(t) {
        rules.vt[50]=P(reinterpret_cast<void*>(Lookup));
        rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        Word(army+0x120)=0;bits=2;enemy[2]=1;
        heights[0]=P(elevation);heights[1]=heights[2]=129;
        map[4]=map[5]=128;
        Word(sim+0x92c)=P(&address);
        for (U& entry:entries) entry=P(&cellData);
        Word(sim+0x938)=P(armies);Word(sim+0x93c)=Word(sim+0x940)=P(armies+3);
        brain[0xd4/4]=0;
        stats32::Init(At(P(brain)+0x5c),"supremacy");
        brain[0x7c/4]=storage.At(0x7c);
        first[0]=Word(army);first[0x268/4]=sim;first[0x26c/4]=P(other.data);
        other.At(0xcc)=sim;
        if (plan.Shared()) armies[0]=P(first);
        influence.Init(sim,army);
        for (int j=0;j<10;++j) influence.ScoresAt(0,1).observed[j]=t.Score(j);
        blueprint32::Run(vm,fixture);
        platoon.Attach(vm,"p");
        for (int i=0;i<N;++i) {
            auto u=units[i].Obj();
            scripttask32::Attach(vm,u+8,t.Script(i));
            Word(u+0xdc)=Bits(t.Done(i));
            Word(u+0x6f8)=Word(u+0x700)=0;
            Word(types[i].Obj()+0x760)=0;
        }
        Point position{8,1,8};
        std::memcpy(reinterpret_cast<void*>(actor+0xb0),&position,12);
        Word(actor+0x738)=~0u;
        Word(actor+0x94)=Bits(100);
        Word(slot+0x10c)=1;
        Word(slot+0xb0)=Bits(12);
        Word(slot+0xbc)=Bits(.5f);
        Word(slot+0xc4)=Bits(25);
        if (t.surface) {
            Word(types[0].Obj()+0x260)=Bits(25);
            attacker[0x44/4]=slot;
        }
        bp[0xfc/4]=1;
        capture.Add(33);
        Var(t.Naval()?0x18e7ea4:t.Land()?0x18e7cfc:0x18e7b90)=Bits(t.Cut()?.5f:1.25f);
        Var(t.Naval()?0x18e7f58:t.Land()?0x18e7dec:0x18e7c44)=Bits(t.Scale());
        Var(t.Naval()?0x18e7ee0:t.Land()?0x18e7d74:0x18e7bcc)=t.Rethink();
        *reinterpret_cast<bool*>(&Var(t.Naval()?0x18e7f1c:t.Land()?0x18e7d38:0x18e7c08))=t.Announce();
        *reinterpret_cast<bool*>(&Var(0x18e7db0))=t.Random();
        Call(0x411510,{t.Seed(),0,P(rng)});
    }
    ~Driver() {
        storage.At(0x80)=brain[0x80/4];
        stats32::Take(At(P(brain)+0x5c));
        influence.Reset();
        for (auto& unit:units) Call(0x4fb400,{},{unit.Entity()});
        for (auto p=Word(sim+0x9fc);p!=Word(sim+0xa00);p+=4)
            if (U v=Word(p)) Call(Word(Word(v)),{0,v},{1});
        if (U p=Word(sim+0x9fc)) Call(0xbbc8a0,{},{p});
    }
    bool Read() {
        std::string source,kind;
        if (!bpdata::Read(stdin,vm.Get(),source,kind)) return false;
        plan.Validate(kind);
        U obj[5]{};
        Call(0x46f450,{0,P(obj)},{P(vm.wrapper),U(-1)});
        Call(0x426690,{},{vm.Get(),1});
        blueprint32::Set(vm.Get(),obj,"data");
        blueprint32::Release(obj);
        return true;
    }
    void Begin() {
        if (plan.Cache()) {
            U name[7]{};
            name[5]=std::strlen(plan.Key());name[6]=15;
            std::memcpy(name+1,plan.Key(),name[5]+1);
            old=Call(0x62f940,{},{P(NetworkOwner()),name[0],name[1],name[2],name[3],name[4],name[5],name[6],
                                   34,U(plan.Width()),U(plan.Outputs())});
            Word(old+0x24)=51;
        }
        Word(root+0x40)=plan.Type();
        Check(!Call(0x9009e0,{0,root}));
        task=Word(Word(root+12)+16);
        Check(Word(task)==(plan.Naval()?0x13877bcu:plan.Land()?0x138711cu:0x13868a0u));
        if (plan.Land()) *reinterpret_cast<unsigned char*>(task+0x74)=0;
        Word(task+0x24)=2;
        // The old constructor never assigns the origin until the first target.
        std::memset(reinterpret_cast<void*>(task+0x68),0,12);
        std::memset(reinterpret_cast<void*>(task+0x44),0,12);
    }
    bool Step(int step) {
        U offset=plan.Land()?4:0;
        U target=task+0xa0+offset;
        U think=task+0xbc+2*offset;
        if (plan.Retarget() && step==1 && Word(target)) {
            Word(Word(target)-4+0x18c)|=256;
        }
        if (plan.Drop() && step==1)
            for (int j=1;j<N;++j) Word(units[j].Obj()+0x18c)|=256;
        Value(Call(plan.Naval()?0x8f8490:plan.Land()?0x8efd00:0x8e7570,{0,task}));
        Value(Word(task+0x24));
        Value(Word(think));
        Value(*reinterpret_cast<std::uint8_t*>(task+0x95+offset));
        Value(*reinterpret_cast<std::uint8_t*>(task+0x96+offset));
        Value(Word(think+4));
        if (plan.surface) {
            Value(plan.Land()?Word(task+0xb4):0);
            Value(plan.Land()?Word(task+0x74)&255:0);
        }
        Value(Word(task+(plan.Land()?0xd0:plan.Naval()?0xc4:0x150)));
        auto link=Word(target);
        Value(link?Word(link-4+0x198):0);
        Value(Word(task+0xa8+offset));Value(Word(task+0xac+offset));Value(Word(task+0xb4+2*offset));
        std::printf("[%s] ",At(platoon.Obj()+0x134).c_str());
        if (!step) {
            Value(rng[624]);
            auto* owner=NetworkOwner();
            U net=owner[0x80/4]?Word(Word(owner[0x7c/4])+0x28):0;
            Value(net?Word(net+0xd0):0);
            if (old && old!=net) {
                Call(0x667a30,{},{old});
                Call(0xbbc8a0,{},{old});
            }
            if (net) {
                for (U j:{0x68,0x6c,0x70}) Value(Word(task+j));
                U members=task+(plan.Naval()?0x110:plan.Land()?0x120:0x130);
                U a=Word(members),b=Word(members+4);
                Value((b-a)/4);
                for (;a!=b;a+=4) Value(Word(Word(a)+0x190));
            }
            U vectors=task+(plan.Naval()?0xc8:plan.Land()?0xd4:0xe4);
            for (U offset:{0,16,32,48}) {
                U a=Word(vectors+offset+4),b=Word(vectors+offset+8);
                Value((b-a)/4);
                for (;a!=b;a+=4) Value(Word(a));
            }
        }
        return Word(task+0x24)==3;
    }
    void Finish() {
        blueprint32::Run(vm,"result=tostring(calls)..'/'..tostring(actor.clears)..'/'..tostring(circles)");
        std::printf("events=%s ",blueprint32::Result(vm).c_str());
        Report();
        Close();
        // Superseded orders remain in the command database until their cleanup beat.
        auto count=Word(db+12);
        for (U i=0;i<count;++i) {
            U cmd=Call(0x7ebdc0,{0,0,0,0,db},{0x80000000u+i});
            Check(cmd);
            bool present=false;
            for (auto& q:queues) for (U j=0;j<q.values.Size();++j)
                if (q.values.At(j)==cmd) present=true;
            if (!present) Call(0x7f3070,{0,cmd},{1});
        }
    }
};
} // namespace airThink

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    spatial32::Prepare();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skirmres::Log));
    for (unsigned f:{0x1082b20,0x1082ba0,0x1082c20,0x1082ca0,
                     0x1082d90,0x1082e10,0x1082e90,0x1082f10,0x1082f90,
                     0x1083080,0x1083100,0x1083180,0x1083200}) Call(f);
    int result=airThink::Cases<airThink::Driver>(argc,argv);
    for (unsigned f:{0x10b59b0,0x10b5940,0x10b58d0,0x10b5860,
                     0x10b5740,0x10b56d0,0x10b5660,0x10b55f0,0x10b5580,
                     0x10b5460,0x10b53f0,0x10b5380,0x10b5310}) Call(f);
    porder::Finish();
    return result;
}
