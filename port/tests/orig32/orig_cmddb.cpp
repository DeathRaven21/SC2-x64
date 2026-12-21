#include "unit_runtime.h"
#include "script_state.h"
#include "unit_command.h"
#include "command_list.h"
#include "taskcounts.h"
#include "../cmddb_fixture.h"

namespace commanddb {
using bvser32::Word;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Original {
    script32::State vm;
    alignas(8) U raw[0xaf0/4]{},commands[0xcd0/4]{};
    unit32::Unit actors[participants];
    U entries[maxIssued]{},ids[maxIssued]{};
    U sim=P(raw),db=P(commands);
    void Begin(U sequence) {
        Check(!vm.Run(setup));
        Word(sim+0x8dc)=P(vm.wrapper);
        Word(sim+0x9d0)=db;
        Word(sim+0x9d8)=sequence;
        Call(0xb7f3f0,{sim+0x58});
        Call(0x7f7710,{P(&sequence),sim});
        Word(sim+0xae8)=Word(sim+0xaec)=sim+0xae8;
        Check(Call(0x7eb8f0,{},{db,sim})==db);
    }
    void Configure(U i,U id,bool flag) {
        Word(actors[i].Obj()+0x198)=id;
        Word(actors[i].Entity()+0x1a4)=sim;
        Visible(i,flag);
    }
    void Visible(U i,bool visible) { Byte(actors[i].Obj()+0x190)=visible; }
    U Create(U i,U id,U link,U type,U n) {
        cmd32::Command value(type);
        auto* p=value.values;
        p[0]=id; p[1]=link;
        if (n%2) { p[4]=2; p[6]=Bits(float(n)); p[7]=Bits(-3.f); p[8]=Bits(9.f); }
        U copy[38]{},owner[5]{};
        if (n%3) blueprint32::Get(P(vm.wrapper),p+32,"payload");
        std::memcpy(copy,p,sizeof(copy));
        // The x86 call consumes an inline copy by value. Its Lua link uses
        // a separate predecessor while the source stays rooted in the VM.
        copy[35]=0; copy[36]=P(owner);
        Regs regs{0,db};
        call_orig(0x7ebce0,&regs,copy,38);
        U c=entries[i]=regs.eax;
        Check(c && Word(c+0x3c)==sim);
        Show(Word(c+0x144)); Show(Word(c+0x40)); Show(Word(c+0x98)); Show(Word(c+0x124));
        Show(Word(c+0x20)!=0);
        Check(Call(0x7ebdc0,{0,0,0,0,db},{Word(c+0x40)})==c);
        U constant[15]{};
        Call(0x602f70,{P(constant)});
        Call(0x7f88c0,{c+0x40,0,0,0,P(constant)});
        Check(constant[0]==Word(c+0x40) && constant[13]==Word(c+0x74));
        Call(0x7f9920,{0,0,0,0,P(constant)});
        Call(0x7f99a0,{c+0x40,P(constant)});
        Check(constant[0]==Word(c+0x40) && constant[13]==Word(c+0x74));
        Call(0x7f96f0,{0,0,0,0,P(constant)});
        U variable[30]{};
        Call(0x6031f0,{P(variable)});
        Check(Call(0x7f8980,{0,0,0,0,P(variable),c+0x80})==P(variable));
        Check(variable[6]==type);
        Call(0x620880,{0,0,0,0,P(variable)});
        return ids[i]=Word(c+0x40);
    }
    void Change(U i,U j,bool add) {
        if (add) Call(0x7f4470,{0,0,0,0,actors[j].Obj(),entries[i]});
        else Call(0x7f44b0,{actors[j].Obj(),0,0,0,entries[i]});
    }
    void Inspect(U count) {
        std::putchar('|');
        for (U i=0;i<count;++i) if (auto c=entries[i]) {
            Show(Word(c+0x40));
            Show(Byte(c+0x148)); Show(Byte(c+0x149));
            U begin{};
            Call(0x7f6200,{P(&begin),c+0x150});
            Check(begin==Word(c+0x154));
            for (U p=begin;p!=Word(c+0x158);p+=8) Show(Word(p)?Word(Word(p)-4+0x40):~0u);
            std::putchar(';');
        }
    }
    void AssignUnit(U i,U j) { Call(0x65a020,{entries[i]+0x160,actors[j].Obj()}); }
    void Erase(U i) {
        Call(0x7f3070,{0,entries[i]},{1});
        entries[i]=0;
    }
    void Update(bool force,bool output) {
        alignas(8) U frame[0x200/4]{};
        Call(0x7ebe80,{db},{force,P(frame)});
        if (output) {
            std::putchar('/'); Show(Word(db+12));
            U a[4]{},b[4]{};
            Call(0x7ee3c0,{P(a)});
            Call(0x7eda20,{},{P(b),P(frame)+0xd4});
            for (U ptr:{P(frame)+0xc4,P(b),P(frame)+0xc4}) {
                Call(0x7edae0,{P(a)},{ptr});
                U bytes=Word(ptr+8)-Word(ptr+4);
                Check(a[2]-a[1]==bytes);
                if (bytes) Check(!std::memcmp(reinterpret_cast<void*>(a[1]),reinterpret_cast<void*>(Word(ptr+4)),bytes));
            }
            Call(0x7ee1b0,{0,0,0,0,P(a)});
            Call(0x7ee1e0,{0,0,0,0,P(b)});
        }
        for (U offset:{0xa4u,0xb4u,0xc4u,0xd4u}) {
            auto p=P(frame)+offset;
            U start=Word(p+4),end=Word(p+8),stride=offset==0xa4?60:offset==0xb4?128:4;
            if (output) Show((end-start)/stride);
            for (U it=start;it!=end;it+=stride) {
                Check(output);
                U id=Word(it);
                Show(id);
                if (offset==0xa4) {
                    Show(Word(it+4)); Show(Word(it+24));
                    Data(reinterpret_cast<const char*>(Word(it+56)<16?it+36:Word(it+36)),Word(it+52));
                    Call(0x4034a0,{0,it+32});
                } else if (offset==0xb4) {
                    Show(Word(it+32)); Show(Word(it+36)); Show((Word(it+12)-Word(it+8))/4);
                    for (U pos=Word(it+8);pos!=Word(it+12);pos+=4) Show(Word(pos));
                    Call(0x620880,{0,0,0,0,it+8});
                } else if (offset==0xd4) {
                    Check(!Call(0x7ebdc0,{0,0,0,0,db},{id}));
                    for (U slot=0;slot<maxIssued;++slot) if (ids[slot]==id) entries[slot]=0;
                }
            }
            if (start) Call(0xbbc8a0,{},{start});
        }
    }
    void End() {
        U words[4]{};
        Call(0xb7fcd0,{0,0,0,0,sim+0x58,P(words)});
        for (auto x:words) Show(x);
        Show(Word(sim+0x9d8));
        U queue=sim+0xac8,blocks=Word(queue+0x10),size=Word(queue+0x1c);
        Show(size);
        for (U i=0;i<size;++i) Show(Word(Word(Word(blocks+4*(i/4))+4*(i%4))+0x190));
        for (U i=0;i<Word(queue+0x14);++i) if (U block=Word(blocks+4*i)) Call(0xbbc8a0,{},{block});
        if (blocks) Call(0xbbc8a0,{},{blocks});
        Check(!Word(db+12));
        Call(0x7eb9a0,{},{db});
    }
};
} // namespace commanddb

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    taskcounts32::Prepare();
    bvser32::Redirect();
    for (unsigned fn:{0xb5ec70,0xb5edb0,0x1066240,0x10662a0,0x10662b0,0x107cb20,0x107cb40,
                      0x107cb80,0x107cc50,0x10709f0,0x107cc70,0x107cc90,0x107ccb0,0xb661b0}) Call(fn);
    commanddb::Check(Call(0x7f88a0)==0x1577dc4);
    int result=commanddb::Cases<commanddb::Original>(argc>1?std::atoi(argv[1]):256);
    Call(0x109bca0); Call(0x109bc40); Call(0x109bbb0);
    return result;
}
