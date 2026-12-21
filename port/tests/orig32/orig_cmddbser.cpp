#include "command_list.h"
#include "../cmddbser_fixture.h"

namespace dbser {
using namespace bvser32;
static U dbType,simType,cmdType;
struct Command { U vt=0x137b770,rest[95]{}; };
static Command decoded[capacity+1];
static unsigned next;

static U* __cdecl NewCommand(U* out) {
    Check(next<=capacity);
    out[0]=P(decoded+next++);
    out[1]=cmdType;
    return out;
}
static void __cdecl SaveCommand(Writer* a,Command* c,int,void*) {
    Call(Slot(P(a),8),{0,P(a)},{Word(P(c)+0x144)});
}
static void __cdecl LoadCommand(Reader* a,Command* c,int,void*) {
    Call(Slot(P(a),9),{0,P(a)},{P(c)+0x144});
}

struct Original {
    U sim[0xb70/4]{0x1381b24};
    static void Init() {
        cmdlist32::RegisterList();
        for (U f:{0x107fdd0,0x107ca30,0x107ca50,0x107ca80,0x107cac0,0xb661b0}) Call(f);
        simType=bptest::Describe(0x153feb4,0xb70);
        dbType=bptest::Describe(0x15572b0,0xcd0);
        cmdType=Lookup(0x1541ee4);
        Check(simType==0x18e4dd8 && dbType==0x18e2168 && Call(0x7ed060)==dbType);
        for (U f:{0x7ebf20,0x7ec080,0x7ec1e0,0xb661b0,0x7ebfa0,0x7ec0b0,0x7ec210,
                  0x7ec970,0x7ec9d0,0x7eca30,0xb661b0,0x7ebfd0,0x7ec0e0,0x7ec240}) Call(f);
        Check(Word(dbType+0x10)==0x7ebf50 && Word(dbType+0x14)==0x7ec1d0 &&
              Word(dbType+0x18)==0x7ec110 && Word(dbType+0x1c)==0x7ec1c0 &&
              Word(dbType+0x50)==0x7ed700);
        Check(!Word(cmdType+0x48) && !Word(cmdType+0x18));
        Word(cmdType+0x48)=P(reinterpret_cast<void*>(NewCommand));
        Word(cmdType+0x14)=P(reinterpret_cast<void*>(SaveCommand));
        Word(cmdType+0x1c)=P(reinterpret_cast<void*>(LoadCommand));
        Call(0x7ed700,{},{0});
    }
    static void Finish() {
        bptest::ReleaseType(simType);
        bptest::ReleaseType(dbType);
        for (U f:{0x10af1b0,0x10af180,0x10af150,0x10af0f0,0x10b1cd0}) Call(f);
    }
    void Clear(U db) {
        U result{},head=Word(db+8);
        Call(0x7ed2e0,{0,0,0,0,db+4,P(&result)},{Word(head),head});
        Check(result==head && !Word(db+12));
    }
    void Save(FILE* f,U mode,bool withSim,U n) {
        Writer archive(f);
        U a=P(&archive),owner[2]{};
        U source=withSim?P(sim):0;
        U simRef[]{P(sim),simType};
        Call(0xb67050,{P(simRef),0,0,0,0,a});
        alignas(8) U data[0xcd0/4]{};
        U db=Call(0x7eb8f0,{},{P(data),source});
        Command commands[capacity];
        for (U i=0;i<n;++i) {
            auto cmd=P(commands+i);
            U id=(i*7%capacity) | ((i%2)<<31);
            Word(cmd+0x40)=id;
            Word(cmd+0x144)=i*71+29;
            U value[]{id,cmd},result[2]{};
            Call(0x7ec520,{db+4},{P(result),P(value)});
            Check(result[1]&255);
        }
        if (!mode) {
            U ref[2]{};
            Call(0x7ed720,{db,0,0,0,P(ref)});
            Check(ref[0]==db && ref[1]==dbType);
            Call(0xb66e90,{0,0,0,0,0,a},{P(ref),2,P(owner)});
        } else if (mode==1) archive.Write(dbType,data);
        else {
            U output[2]{0,1};
            if (mode==2) Call(0x7ebf50,{},{a,db,0,0,P(output)});
            else Call(mode==3?0x7ec000:mode==4?0x7ec040:0x7ed6c0,
                      {0,0,0,0,0,a},{db,P(output)});
            Check(output[0]==1 && output[1]==1);
            if (mode==2) Call(0x7ec270,{a,0,0,0,db});
            else Call(mode==3?0x7ed760:mode==4?0x7ede60:0x7edfe0,{a,0,0,0,db});
        }
        Check(Call(0x63cbf0,{P(owner),source},{a})==a);
        Command extra;
        Word(P(&extra)+0x144)=0x1234;
        Check(Call(0x7ed770,{P(owner),P(&extra)},{a})==a);
        Check(Call(0x7ed7a0,{P(owner),a})==a);
        Clear(db);
        Call(0x7eb9a0,{},{db});
    }
    void Load(FILE* f,U mode,bool withSim,U n) {
        Reader archive(f);
        U a=P(&archive),owner[2]{};
        next=0;
        U source=withSim?P(sim):0;
        U simRef[]{P(sim),simType};
        Call(0xb668c0,{0,0,0,0,0,a},{P(simRef)});
        Check(Call(0x63d0d0,{},{P(simRef)})==P(sim));
        U db=0;
        if (!mode) {
            U entry=Call(0xb66610,{},{a,P(owner)});
            Check(entry && Word(entry+4)==dbType && Word(entry+0x10)==1);
            Word(entry+0x10)=2;
            db=Word(entry);
        } else {
            U info[6]{0,0,0,0,0,1};
            if (mode==1) {
                db=Call(0xefe00e,{},{0xcd0});
                Call(0x7eb8f0,{},{db,source});
                archive.Read(dbType,reinterpret_cast<void*>(db));
            } else {
                Call(0x7ec110,{},{a,0,0,P(info)});
                Check(info[1]==dbType && info[4]==1 && info[5]==1);
                db=info[0];
                if (mode==5) {
                    U result[3]{};
                    Word(db+16)=12;
                    Call(0x404650,{0,0,0,0,3,P(result)},{db+0x18});
                }
                if (mode==2) Call(0x7ec300,{},{db,a});
                else Call(mode==3?0x7ed750:mode==4?0x7ede50:0x7edfd0,{a,db});
            }
        }
        Check(db && Word(db)==source && Word(db+12)==n && Word(db+16)==(mode==5?12+n-U(n>0):n));
        U p=Word(Word(db+8)),count=0;
        for (;p!=Word(db+8);Call(0x7ecff0,{0,0,P(&p)})) {
            U c=Word(p+16);
            Check(c && Word(p+12)==Word(c+0x40));
            Show(Word(c+0x40)); Show(Word(c+0x144)); ++count;
        }
        Check(count==n);
        U ptr=~0u;
        Check(Call(0x63cb90,{P(owner),0,0,0,a,P(&ptr)})==a && ptr==source);
        Check(Call(0x7ed7d0,{P(owner),0,0,0,0,a},{P(&ptr)})==a && Word(ptr+0x144)==0x1234);
        Check(Call(0x7ed7d0,{P(owner),0,0,0,0,a},{P(&ptr)})==a && !ptr);
        Check(next==n+1);
        Clear(db);
        if (mode==4) Call(0x7ed990,{0,0,0,0,db});
        else Call(0x7ed700,{},{db});
    }
};
} // namespace dbser

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return dbser::Cases<dbser::Original>(argc>1?std::atoi(argv[1]):256,"cmddbser32.tmp");
}
