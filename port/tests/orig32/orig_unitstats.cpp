#include "blueprint.h"
#include "console.h"
#include "entity_spawn.h"
#include "statvalues.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../unitstats_fixture.h"
#include <cstdarg>

namespace unitstats {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Army {
    U commands[22]{},stats[1]{};
    U obj[2]{P(commands),P(&tree)},tree[2]{P(stats),P(this)};
    bool present=false;
    static U __thiscall GetStats(U* p) { return p[1]; }
    static void __thiscall Remove(U* p,const char* path) {
        Check(!std::strcmp(path,"RealTimeStats"));
        reinterpret_cast<Army*>(p[1])->present=false;
    }
    Army() {
        commands[0x54/4]=P(reinterpret_cast<void*>(&GetStats));
        stats[0]=P(reinterpret_cast<void*>(&Remove));
    }
};
struct Blueprint { U header[2]{};stats32::Text name{}; };
static void __cdecl Log(const char* format,...) {
    if (std::strcmp(format,"%s %i")) return;
    va_list args;
    va_start(args,format);
    std::printf("[");std::vprintf(format,args);std::printf("]");
    va_end(args);
}
struct Original {
    script32::State vm;
    alignas(8) U data[0xb70/4]{},sim=P(data),db[20]{};
    Army armies[2];
    U roster[3]{P(armies[0].obj),0,P(armies[1].obj)};
    std::unique_ptr<unit32::Unit[]> units=std::make_unique<unit32::Unit[]>(maximum+1);
    Blueprint bp[maximum+1];
    Original() {
        Call(0xb7f3f0,{sim+0x58});
        Word(sim+0x954)=0xff;Word(sim+0x8dc)=P(vm.wrapper);
        Word(sim+0x938)=P(roster);Word(sim+0x93c)=P(roster+3);
        Word(sim+0x9cc)=Call(0x76cb10,{},{P(db)});
        for (U f:{0x1066630,0x1098040,0x1098090,0x1098220,0x1080610,0x1080680}) Call(f);
        for (U j=0;j<=maximum;++j) stats32::Init(bp[j].name,Name(j).c_str());
        HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
    }
    ~Original() {
        for (auto& row:bp) Call(0x4034a0,{0,P(&row.name)});
        Call(0x76cc90,{},{P(db)});
        Call(0x10b24e0);Call(0x10b2470);
        for (U offset:{0x90c,0x9fc,0xaac}) if (Word(sim+offset)) Call(0xbbc8a0,{},{Word(sim+offset)});
    }
    U Owner(U id) { return id<2 ? P(armies[id].obj):0; }
    void Run(Sample s) {
        U members[8]{},selection[4]{0,0,P(members),P(members+s.Selected())};
        for (U j=0;j<8;++j) {
            U u=units[j].Obj();
            Word(u+0x1b0)=Owner(s.Owner(j));
            Byte(u+0x2bd)=(j+s.i)%2;
            members[j]=units[j].Entity();
        }
        for (auto& army:armies) army.present=true;
        Byte(sim+0x906)=s.Cheats();
        Call(0x861fa0,{},{sim,P(s.Command()),0,Owner(s.Sender()),P(selection)});
        for (U j=0;j<8;++j) Emit(Byte(units[j].Obj()+0x2bd));
        for (auto& army:armies) Emit(army.present);
        U ids[maximum+1]{};
        for (U j=0;j<=s.Size();++j) {
            U u=units[j].Obj();
            Word(u+0x19c)=P(bp+(j==s.Size() ? maximum:s.Key(j)));
            Call(0x76cd60,{},{P(db),P(ids+j),s.Prefix(j)});
            Word(u+0x198)=ids[j];
            Call(0x76cdf0,{0,P(db)},{ids[j],units[j].Entity()});
        }
        Call(0x861fa0,{},{sim,P("DumpUnits"),0,0,0});
        for (U j=0;j<=s.Size();++j) Call(0x76cf70,{P(db)},{ids[j]});
        for (U p=Word(sim+0xaac);p!=Word(sim+0xab0);p+=sizeof(console32::Text)) {
            std::printf("[%s]",reinterpret_cast<console32::Text*>(p)->c_str());
            Call(0x4034a0,{0,p});
        }
        Word(sim+0xab0)=Word(sim+0xaac);
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,sim+0x58,P(digest)});
        floats::Print(digest);
    }
    void Sort(Sample s) {
        U rows[4]{};
        for (U j=0;j<s.Size();++j) {
            U value[]{P(bp+j),U(s.Count(j))};
            Call(0x89b250,{0,P(rows)},{rows[1]+s.Index(j)*8,P(value)});
            Check(rows[2]==rows[1]+(j+1)*8);
            Emit((rows[3]-rows[1])/8);
        }
        Call(0x89b840,{},{rows[1],rows[2],s.Budget(),0});
        for (U p=rows[1];p<rows[2];p+=8) {
            U k=(Word(p)-P(bp))/sizeof(Blueprint);
            Check(k<s.Size());
            Emit(k);Emit(Word(p+4));
        }
        Call(0x89af30,{0,0,0,0,P(rows)});
        Check(!rows[1] && !rows[2] && !rows[3]);
    }
    void Limits() {
        Check(vector32::Read(0x89b293)==0xffffffffu/8);
        vector32::Cleanup(0x89b250,{0x89b39e,0x89b3aa});
        vector32::captured=false;
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0x89b470);
        Check(vector32::captured);
    }
};
} // namespace unitstats

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();
    console32::PrepareOutput();
    Call(0x417a30);Call(0x420030);
    int result=unitstats::Cases<unitstats::Original>(argc,argv);
    console32::FinishCommands();
    weaponvm::Finish();
    return result;
}
