#include "platoon.h"
#include "statvalues.h"
#include "../armydebugstats_fixture.h"

namespace armydebugstats {
using namespace platoon32;

// As in armytrigger, fail the nested wait on the original nonrecursive
// statistics lock. Clear the failed lock state before subsequent lookups.
static U __stdcall Event(U a,U b,U c,U d) {
    Check(!(a|b|c|d));
    return 71;
}
static U __stdcall Wait(U event,U ms) {
    Check(event==71 && ms==0xffffffff);
    return WAIT_FAILED;
}
static U __stdcall Signal(U event) { Check(event==71);return 1; }
static U __stdcall Close(U event) { Check(event==71);return 1; }
static void __thiscall Remove(U stats,const char* path) {
    Call(0x822510,{0,stats},{P(path)});
    Check(Word(stats+8)==0xc0000000);
    Word(stats+8)=0;
}

struct Original {
    World world;
    Brain brain;
    Stats tree{brain};
    U stats=P(tree.data),army=P(world.army),slot=P(reinterpret_cast<void*>(Remove));
    U queue[12]{},command[2]{};
    unit32::Unit unit;
    Platoon platoon;
    explicit Original(const Trial& q) {
        Word(army+0x2b4)=stats;
        Word(stats)=P(&slot);
        U u=unit.Obj();
        Word(u+0x1b0)=army;
        Word(u+0x198)=1;
        stats32::Init(*reinterpret_cast<stats32::Text*>(unit.Entity()+0x288),q.unit.c_str());
        auto mask=q.Mask();
        std::memcpy(reinterpret_cast<void*>(u+0x318),&mask,8);
        if (q.Queue()) Word(u+0x75c)=P(queue);
        if (q.Queue()>=2) {
            queue[4]=P(command);queue[5]=P(command+2);
            if (q.Queue()==3) command[0]=P(command+1);
        }
        platoon.Init(world,q.platoon.c_str(),q.plan.c_str(),"");
        if (q.Assigned()) Call(0x8421d0,{0,0,0,0,0,q.Squad()},{platoon.Obj(),u});
    }
    ~Original() {
        Word(stats)=0x137c858;
        Call(0x4034a0,{0,unit.Entity()+0x288});
    }
    void Categories(const Trial& q) {
        category32::Category remove{};
        auto* c=reinterpret_cast<category32::Category*>(army+0x198);
        c[0].Init();c[1].Init();remove.Init();
        q.Categories([&](U i,U value) { (i==2 ? remove:c[i]).Add(value); });
        Call(0x80bb40,{0,army},{P(&remove)});
        for (auto* item:{&c[0],&c[1],&remove}) {
            Show(item->first);
            Show(U(item->end-item->begin));
            for (auto p=item->begin;p!=item->end;++p) Show(*p);
            item->Reset();
        }
    }
    static void Dump(stats32::Node* p) {
        Item(p->mName.c_str(),p->mType,p->mMode,p->mValue,p->mString.c_str());
        for (auto* c=p->FirstChild();c;c=c->NextSibling()) Dump(c);
    }
    void Strings(const Trial& q) {
        U key=P("State_Focus");
        if (q.i%2) Call(0x64e0b0,{0,stats,0,0,0,P(&q.i)},{key});
        auto* raw=reinterpret_cast<stats32::Node*>(Call(0x81a750,{0,stats},{key}));
        stats32::SetMode(*raw,1);
        Dump(raw);
        Check(Call(0x819810,{0,stats},{key})==P(raw));
        Dump(raw);
        stats32::SetMode(*raw,0x7fffffff);
        for (auto* value:{&q.plan,&q.platoon}) {
            stats32::Text t{};
            stats32::Init(t,value->c_str());
            Call(0x817a70,{0,stats},{key,P(&t)});
            Dump(raw);
            Call(0x4034a0,{0,P(&t)});
            // The paired initial technology record destroys the same text
            // at +4 in the 0x80e830 unwind path.
            struct { U id;stats32::Text name;U flags; } record{q.i,{},3};
            stats32::Init(record.name,value->c_str());
            Call(0x80ebb0,{0,0,0,0,P(&record)});
            Check(record.id==q.i && record.flags==3 && record.name.capacity==15 &&
                  !record.name.size && !record.name.small[0]);
        }
    }
    void Enable() {
        Call(0x80f580,{0,army},{unit.Obj()});
        *reinterpret_cast<unsigned char*>(unit.Obj()+0x9aa)=1;
    }
    void Detach() {
        Call(0x80f1d0,{0,army},{unit.Obj()});
        Word(unit.Obj()+0x318)=1<<4;Word(unit.Obj()+0x31c)=0;
        Word(unit.Obj()+0x75c)=0;
    }
    void Write() {
        Call(0x79c130,{},{unit.Obj()});
        Dump(reinterpret_cast<stats32::Node*>(tree.data[1]));
    }
};
} // namespace armydebugstats
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    stats32::PrepareValues(true);
    platoon32::Register();
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    for (auto f:{0x106b940,0x107eb90,0xb661b0}) Call(f);
    SetImport(0x10c55ac,reinterpret_cast<void*>(armydebugstats::Wait));
    SetImport(0x10c55b4,reinterpret_cast<void*>(armydebugstats::Signal));
    SetImport(0x10c55b8,reinterpret_cast<void*>(armydebugstats::Event));
    SetImport(0x10c55bc,reinterpret_cast<void*>(armydebugstats::Close));
    int status=armydebugstats::Cases<armydebugstats::Original>(argc,argv);
    Call(0x10b1060);
    Call(0x10b0fa0);
    Call(0x10b0f60);
    Call(0x10a3be0);
    return status;
}
