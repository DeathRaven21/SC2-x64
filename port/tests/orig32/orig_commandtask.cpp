#include "commandtask.h"

namespace commandtest {
using namespace command32;
static U type;
static void Trace() { Counts(taskcounts32::Count(0x409980),taskcounts32::Count(0x653f00)); }
static void Life() {
    Trace();
    U thread[7]{};
    Call(0x408980,{},{P(thread)});
    U opaque[2]{},u=P(opaque),s=P(opaque+1);
    int out=1;
    Task parent{},child{};
    Check(Call(0x6d3ca0,{0,0,0,0,0,P(thread)},{P(&parent),u,s,P(&out)})==P(&parent));
    Check(thread[4]==P(&parent) && parent.owned && !parent.next && !parent.state);
    Check(parent.out==&out && !out && !parent.result);
    parent.result=3;
    Trace();
    Check(Call(0x6d3d50,{0,0,0,0,0,P(&parent)},{P(&child)})==P(&child));
    Check(child.out==&parent.result && !parent.result && !child.result);
    Check(child.unit==u && child.sim==s && child.thread==P(thread));
    Check(child.next==P(&parent) && child.owned && thread[4]==P(&child));
    *child.out=2;
    Trace();
    child.Drop();
    Check(thread[4]==P(&parent) && parent.result==2);
    auto p=Call(0xefe00e,{},{sizeof(Task)});
    Call(0x6d3ca0,{},{p,0,0,0});
    Trace();
    Call(0x651d20,{0,p},{1});
    Trace();
    parent.Drop();
    Call(0x408570,{},{P(thread)});
}

struct Original {
    Task task{};
    U e=bvser32::Lookup(0x15483b0);
    Original() {
        task.Init();
        Check(Word(type+0x2c) && Word(Word(type+0x2c)+4)==bvser32::Lookup(0x151d250));
        Check(Word(type+0x30)==Word(type+0x2c)+20 && !Word(Word(type+0x2c)+8));
        Check(Word(e+8)==4 && Word(e+28)==0x6d8020 && Word(e+20)==0x6d8040);
        Check(!task.unit && !task.sim && !task.out && !task.thread);
        auto name=[](U t) { return reinterpret_cast<const char*>(Call(Slot(t,3),{0,t})); };
        std::printf("%s %d %s %d\n",name(type),Word(type+12),name(e),Word(e+12));
        for (int k=0;k<2;++k) {
            U tmp[30]{};
            Call(0x41f430,{},{P(tmp)});
            tmp[0]=Word(e);
            Call(k ? 0x6d39d0:0x6d39f0,{0,P(tmp),0,0,P(tmp)},{0});
            Check(tmp[0]==0x131f4a4);
            Call(0xb5cb00,{0,P(tmp)});
            tmp[0]=Word(type);
            Call(0x6d3ba0,{P(tmp)});
            Check(tmp[11] && tmp[12]==tmp[11]+20);
            Call(k ? 0x6d3b00:0x6d3b60,{0,P(tmp),0,0,P(tmp)},{0});
            Check(tmp[0]==0x131f4a4);
        }
    }
    ~Original() { task.Drop(); }
    void Save(FILE* f,U n) {
        bvser32::Writer a(f);
        U ref[2]{};
        Call(0x61b250,{},{P(ref),P(&task)});
        Check(ref[0]==P(&task) && ref[1]==type && Call(0x61b210,{},{P(ref)})==P(&task));
        Call(0xb67050,{P(ref),0,0,0,0,P(&a)});
        for (U i=0;i<n;++i) {
            int result=Result(i);
            U owner[2]{};
            Check(Call(0x61b0d0,{P(owner),Exists(i)? P(&task):0},{P(&a)})==P(&a));
            a.Write(e,&result);
        }
    }
    void Load(FILE* f,U n) {
        bvser32::Reader a(f);
        U ref[]{P(&task),type};
        Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(ref)});
        U q=0;
        for (U i=0;i<n;++i) {
            U owner[2]{};
            Check(Call(0x61b070,{P(owner),0,0,0,P(&a),P(&q)})==P(&a));
            int result=0;
            a.Read(e,&result);
            Check(result==Result(i) && q==(Exists(i)? P(&task):0));
            std::printf("%d %s %u\n",result,reinterpret_cast<char*>(Call(0x6d3c60,{U(result)})),q!=0);
        }
    }
};
} // namespace commandtest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    for (unsigned f:{0x6d3a00,0x6d7d60,0x6d3a10,0x6d8060,0x6d3a40}) Call(f);
    commandtest::type=command32::Register();
    commandtest::Life();
    commandtest::Trace();
    auto rc=anires::Run<commandtest::Original>(argc>1 ? std::atoi(argv[1]) : 256,"commandtask32.tmp");
    commandtest::Trace();
    command32::Finish();
    return rc;
}
