#include "unit_types.h"
#include "command_list.h"
#include "../projattrs_fixture.h"

namespace projattrs {
using namespace bvser32;
struct Original {
    U bp[0x280/4]{0x13544b8};
    U fields[5]{},event=0;
    U type=0,bpType=0,enumType=0;
    Original() {
        unit32::Register();
        for (U f:{0x1069070,0x1069090,0x10690b0,0x10690d0,0x10690f0,0x1069120}) Call(f);
        for (U f:{0x1079560,0x1079580,0x10795c0,0x10795e0,0xb661b0}) Call(f);
        type=bptest::Describe(0x1550cf8,0x14);
        enumType=bptest::Describe(0x1550ccc,4);
        bpType=Lookup(0x15377c0);
        Check(Word(type+20)==0x789890 && Word(type+28)==0x789880);
        Check(Word(enumType+20)==0x78e0c0 && Word(enumType+28)==0x78e0a0);
        Check(bpType && Word(bpType+8)==sizeof bp);
    }
    ~Original() {
        bptest::ReleaseType(type);
        U data[32]{};
        Call(0xb5cb00,{0,P(data)});
        data[0]=Word(type);
        Call(0x789830,{0,0,0,0,P(data)});
        for (U fn:{0x7896b0,0x7896d0}) {
            Call(0x41f430,{},{P(data)});
            data[0]=Word(enumType);
            Call(0x789690,{0,P(data)});
            Check(data[2]==4);
            if (fn==0x7896b0) Call(fn,{0,P(data)},{0});
            else Call(fn,{0,0,0,0,P(data)});
        }
        for (U fn:{0x7896e0,0x789870,0x7898d0,0x789900,0x7898a0,0x10ad930,
                   0x7896f0,0x789720,0x10ad8a0,0x10ad8d0,0x10ad890}) Call(fn);
    }
    void Trace() {
        Check(!fields[0] || fields[0]==P(bp));
        Print(U(fields[0]!=0));
        for (U j=1;j<=4;++j) Print(fields[j]);
        if (fields[0]) for (U fn:{0x7894c0,0x7894e0,0x789500,0x789520})
            Print(CallSSE(fn,{P(fields)}));
        Print(event);
    }
    void Set(const U* bits,U i,U value) {
        event=value;
        for (U j=0;j<4;++j) {
            constexpr U offsets[]{0x25c,0x260,0x1f4,0x1f8};
            Word(P(bp)+offsets[j])=bits[j+4];
        }
        if (i%7) Call(0x7894a0,{P(fields),P(bp)});
        else Call(0x789470,{P(fields)});
        Trace();
        for (U j=0;j<4;++j) fields[j+1]=bits[j];
        Trace();
    }
    void Save(FILE* f,U i) {
        Writer a(f);
        cmdlist32::Bind(a,false,P(bp),bpType);
        if (i%3==0) a.Write(type,fields);
        if (i%3==1) Call(0x789890,{},{P(&a),P(fields),0,0});
        if (i%3==2) Call(0x78e2b0,{P(&a),0,0,0,P(fields)});
        a.Write(enumType,&event);
    }
    void Load(FILE* f,U i) {
        Reader a(f);
        cmdlist32::Bind(a,true,P(bp),bpType);
        event=0;
        Call(0x789470,{P(fields)});
        if (i%3==0) a.Read(type,fields);
        if (i%3==1) Call(0x789880,{},{P(&a),P(fields),0,0});
        if (i%3==2) Call(0x78e250,{P(fields),P(&a)});
        a.Read(enumType,&event);
        Trace();
    }
};
} // namespace projattrs
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return projattrs::Cases<projattrs::Original>(argc,argv,"projattrs32.tmp");
}
