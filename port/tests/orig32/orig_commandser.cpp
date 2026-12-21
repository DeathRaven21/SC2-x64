#include "command_list.h"
#include "entity_set.h"
#include "taskcounts.h"
#include "unit_command.h"
#include "command_vectors.h"
#include "../commandser_fixture.h"

namespace cmdser {
using namespace bvser32;
static U type,dbType,simType,unitType,luaType;

inline unsigned char& Byte(U addr) { return *reinterpret_cast<unsigned char*>(addr); }
struct Listener {
    U table=0x1368da4;
    U prev=P(this)+4,next=prev;
    void Subscribe(U c) {
        U head=c+0x34;
        prev=Word(head);
        next=head;
        Word(prev+4)=Word(head)=P(this)+4;
    }
};
struct Original {
    Listener listeners[3];
    script32::State vm;
    alignas(8) U data[0xb70/4]{0x1381b24};
    unit32::Unit actors[count];
    U sim=P(data);
    Original() {
        blueprint32::Run(vm,setup);
        Word(sim+0x8dc)=P(vm.wrapper);
        Call(0xb7f3f0,{sim+0x58});
        Word(sim+0xae8)=Word(sim+0xaec)=sim+0xae8;
        for (U j=0;j<count;++j) {
            Word(actors[j].Obj()+0x198)=j+101;
            Word(actors[j].Entity()+0x1a4)=sim;
        }
    }
    static void Init() {
        Redirect();
        taskcounts32::Prepare();
        for (U f:{0xb5ec70,0xb5edb0,0x10985e0,0x10657f0,0x1065810,0x1065850,0x1065870,
                  0x10658a0,0x10658e0,0x1065920,0x1065940,0x1065970,0x10659b0,0x1065c60,
                  0x1065e00,0x1065e20,0x1065e60,0x1065e90,0x1065ed0,0x1066240,0x1066260,
                  0x10662a0,0x10662b0}) Call(f);
        unit32::RegisterUnits(false);
        entityset32::Register();
        sti32::RegisterStates();
        cmd32::RegisterCommand();
        cmd32::RegisterVectors();
        for (U f:{0x1067060,0x10670c0,0x1067330,0x1068ed0,0x1068ef0,0x1068f10,0x1068f30,
                  0x106b810,0x106b830,0x106b200,0x106b220,0x106b260,0x106b280,
                  0x106fe10,0x106fe30,0x106fe70,0x106fe90,
                  0x107fdd0,0x107ca30,0x107ca50,0x107ca80,0x107cac0,
                  0x107cb20,0x107cb40,0x107cb80,0x107cc50,0x10709f0,0x107cc70,0x107cc90,
                  0x107cba0,0x107cbe0,0xb661b0}) Call(f);
        type=bptest::Describe(0x1541ee4,0x180);
        for (U f:{0x7f4830,0x7f4970,0xb661b0,0x7f4860,0x7f49a0,
                  0x7f5fe0,0x7f6040,0xb661b0,0x7f4890,0x7f49d0}) Call(f);
        Check(Word(type+0x18)==0x7f48c0 && Word(type+0x14)==0x7f4960 &&
              Word(type+0x1c)==0x7f4950 && Word(type+0x50)==0x7f7750);
        Call(0x7f7750,{},{0});
        dbType=Lookup(0x15572b0);
        simType=Lookup(0x153feb4);
        unitType=Lookup(0x1541984);
        luaType=Lookup(0x1530854);
    }
    static void Finish() {
        Check(!taskcounts32::Count(0x7f6240));
        bptest::ReleaseType(type);
        for (U f:{0x10af2b0,0x10af280}) Call(f);
    }
    template<class Archive> void Bind(Archive& a,bool reading) {
        cmdlist32::Bind(a,reading,P(vm.wrapper),luaType);
        cmdlist32::Bind(a,reading,sim,simType);
        for (auto& actor:actors) cmdlist32::Bind(a,reading,actor.Obj(),unitType);
        for (auto& l:listeners) cmdlist32::Bind(a,reading,P(&l),Lookup(0x1547480));
    }
    static void Add(U db,U id,U c) {
        U value[]{id,c},result[2]{};
        Call(0x7ec520,{db+4},{P(result),P(value)});
        Check(result[1]&255);
    }
    void Clear(U db) {
        // Suppress the unrelated destroyed-entity queue while deleting links.
        for (auto& actor:actors) Byte(actor.Entity()+0x1a1)=1;
        for (auto& l:listeners) Call(0x626510,{P(&l)+4});
        while (Word(db+12)) {
            U cmd=Word(Word(Word(db+8))+16);
            Call(0x7f7750,{},{cmd});
        }
        for (auto& actor:actors) Check(!Word(actor.Entity()+4) && !Word(actor.Obj()+4));
        Call(0x7ed700,{},{db});
    }
    U NewDB() {
        U p=Call(0xefe00e,{},{0xcd0});
        Check(Call(0x7eb8f0,{},{p,sim})==p);
        return Word(sim+0x9d0)=p;
    }
    void Save(FILE* file,const Sample& s) {
        U db=NewDB(),items[5]{};
        for (U i=0;i<s.Size();++i) {
            U c=items[i]=Call(0xefe00e,{},{0x180});
            Check(Call(0x7f2f00,{},{c})==c);
            Add(db,s.Id(i),c);
            U seed=s.Seed(i);
            Word(c+0x3c)=sim;
            Word(c+0x40)=s.Id(i);
            auto data=s.Data(i);
            Call(0x405770,{0,c+0x60},{P(data.data()),U(data.size())});
            Word(c+0x44)=seed^0xabcdef;
            Word(c+0x98)=s.k%30;
            Word(c+0xf0)=seed*17;
            Word(c+0x144)=seed;
            Word(c+0x124)=seed%3;
            if (seed&1) Call(0x664000,{c+0x128,actors[s.Actor(i,0)].Entity()});
            Word(c+0x13c)=seed+11;
            Byte(c+0x140)=bool(seed&2);
            if (seed&4) Call(0x65a020,{c+0x160,actors[s.Actor(i,1)].Obj()});
            for (U j=0;j<s.Participants(i);++j) Call(0x7f4470,{0,0,0,0,actors[s.Actor(i,j)].Obj(),c});
            Byte(c+0x120)=bool(seed&8);
            Byte(c+0x121)=bool(seed&16);
            Byte(c+0x148)=1;
            Byte(c+0x149)=0;
            Byte(c+0x14a)=bool(seed&32);
            Byte(c+0x14b)=bool(seed&64);
            Byte(c+0x14c)=bool(seed&128);
            if (seed&256) blueprint32::Get(P(vm.wrapper),reinterpret_cast<U*>(c+0x168),"payload");
        }
        for (U j=0;j<s.k%4;++j) listeners[j].Subscribe(items[(j+s.k)%s.Size()]);
        Writer a(file);
        Bind(a,false);
        if (!s.Mode()) {
            for (U i=0;i<s.Size();++i) Call(0x7f4700,{0,items[(i+1)%s.Size()],items[i]});
            U ref[]{db,dbType},owner[2]{};
            Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),2,P(owner)});
        } else if (s.Mode()==1) a.Write(type,reinterpret_cast<void*>(items[0]));
        else if (s.Mode()==2) Call(0x7f4960,{},{P(&a),items[0],0,0});
        else Call(s.Mode()==3?0x7f7790:0x7f80d0,{items[0]},{P(&a)});
        Clear(db);
    }
    void Load(FILE* file,const Sample& s) {
        Reader a(file);
        Bind(a,true);
        U db=0;
        if (!s.Mode()) {
            U owner[2]{};
            U info=Call(0xb66610,{},{P(&a),P(owner)});
            Check(info && Word(info+4)==dbType);
            Word(info+0x10)=2;
            db=Word(info);
        } else {
            db=NewDB();
            U result[6]{0,0,0,0,0,1};
            if (s.Mode()==4) Call(0x7f7770,{0,0,0,0,P(result)});
            else Call(0x7f48c0,{},{P(&a),2,0,P(result)});
            Check(result[1]==type && result[4]==1 && result[5]==1);
            U c=result[0];
            if (s.Mode()==1) a.Read(type,reinterpret_cast<void*>(c));
            else if (s.Mode()==2) Call(0x7f4950,{},{P(&a),c,0,0});
            else Call(s.Mode()==3?0x7f7780:0x7f80c0,{c},{P(&a)});
            Check(Word(c+0x40)==~0u);
            Add(db,~0u,c);
        }
        Check(Word(db)==sim && Word(db+12)==s.Size());
        Word(sim+0x9d0)=db;
        U i=0;
        for (U node=Word(Word(db+8));node!=Word(db+8);Call(0x7ecff0,{0,0,P(&node)})) {
            U c=Word(node+16);
            auto& data=*reinterpret_cast<reftest::Text*>(c+0x60);
            Check(Word(c+0x3c)==sim && Word(c+0x144)==s.Seed(i) &&
                  std::string(reftest::Data(data),data.size)==s.Data(i));
            for (U offset:{0x40,0x144,0x44,0x98,0xf0,0x124,0x13c}) Show(Word(c+offset));
            for (U offset:{0x140,0x120,0x121,0x148,0x149,0x14a,0x14b,0x14c}) Show(Byte(c+offset));
            Show((Word(c+0x104)-Word(c+0x100))/4);
            for (U p=Word(c+0x100);p!=Word(c+0x104);p+=4) Show(Word(Word(p)+0x190));
            U e=Word(c+0x128),u=Word(c+0x160);
            Show(e?Word(e-4+0x190):0); Show(u?Word(u-4+0x198):0);
            Show((Word(c+0x158)-Word(c+0x154))/8);
            for (U p=Word(c+0x154);p!=Word(c+0x158);p+=8) Show(Word(p)?Word(Word(p)-4+0x40):0);
            Show(Word(c+0x168)!=0);
            if (Word(c+0x168)) {
                blueprint32::Set(vm.Get(),reinterpret_cast<U*>(c+0x168),"loaded");
                blueprint32::Run(vm,check);
            }
            for (U p=Word(c+0x38);p!=c+0x34;p=Word(p+4)) Show((p-4-P(listeners))/sizeof(Listener));
            ++i;
        }
        Clear(db);
    }
};
} // namespace cmdser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return cmdser::Cases<cmdser::Original>(argc>1?std::atoi(argv[1]):128,"commandser32.tmp");
}
