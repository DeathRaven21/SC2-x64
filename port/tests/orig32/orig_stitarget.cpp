#include "sti_states.h"
#include "../stitarget_fixture.h"

namespace stitarget {
using bvser32::Word;
using bvser32::Slot;
struct Original {
    U type;
    Original() {
        bvser32::Redirect();
        Call(0xb5e800);
        Call(0x51c3f0);
        Call(0x51c5f0);
        sti32::RegisterStates();
        for (U fn:{0x612dc0,0x612df0,0x612e20,0x612ef0,0x612e50,0x612e80,
                   0x106b810,0x106b830,0xb661b0}) Call(fn);
        type=bvser32::Lookup(0x153d060);
        Check(type && Word(type+28)==0x612dd0 && Word(type+20)==0x612de0);
        std::printf("%s %u %u\n",reinterpret_cast<char*>(Call(Slot(type,3),{0,type})),
                    Word(type+8),Word(type+12));
    }
    ~Original() {
        for (U fn:{0x612d20,0x612d80}) {
            U tmp[25]{};
            Call(0xb5cb00,{0,P(tmp)});
            tmp[0]=Word(type);
            Call(fn,{0,P(tmp),0,0,P(tmp)},{0});
            Check(tmp[0]==0x131f4a4);
        }
        Call(0x10a3b30);
        Call(0x10a3ad0);
        Check(Word(type)==0x131f4a4);
    }
    void Save(FILE* f,std::vector<Record>& source) {
        bvser32::Writer a(f);
        U i=0;
        for (auto& v:source) {
            if (i++&1) Call(0x612de0,{},{P(&a),P(&v),0,0});
            else a.Write(type,&v);
            if (i&1) Check(Call(0x6131b0,{0,0,0,0,0,P(&a)},{P(&v.type),0})==P(&a));
            else Call(0x613220,{},{P(&a),P(&v.type),0});
            auto bits=Bits(v);
            Call(0x613340,{P(&bits),P(&a)});
        }
    }
    void Load(FILE* f,const std::vector<Record>& source) {
        bvser32::Reader a(f);
        U i=0;
        for (auto& v:source) {
            Record out{-1,0xfedcba98,{33,-88,11}};
            if (i++&1) Call(0x612dd0,{},{P(&a),P(&out),0,0});
            else a.Read(type,&out);
            int repeated=0;
            if (i&1) Check(Call(0x613170,{P(&a)},{P(&repeated),0})==P(&a));
            else Call(0x6131f0,{0,0,0,0,P(&a)},{P(&repeated),0});
            long long bits=0;
            Call(0x613330,{0,P(&a),P(&bits)});
            Validate(v,out,repeated,bits);
        }
    }
};
} // namespace stitarget

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return stitarget::Run<stitarget::Original>(argc,argv,"stitarget32.tmp");
}
