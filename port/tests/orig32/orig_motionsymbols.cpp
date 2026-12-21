#include "unit_motion_types.h"
#include "../motionsymbols_fixture.h"

namespace motionsymbols {
using namespace bvser32;
struct Original {
    U types[6]{};
    Original() {
        Redirect();
        for (U j=0;j<6;++j) {
            Call(0x7b48b0+0x60*j);Call(0x7b1a00+0x120*j);
            Call(0x7b4bf0+0x70*j);Call(0x7b1a30+0x120*j);
        }
        motion32::RegisterEnums();
        Call(0xb661b0);
        U descriptor[]{0x1552520,0x1552548,0x1552574,0x15525a0,0x15525cc,0x15525f8};
        for (U j=0;j<6;++j) {
            U t=types[j]=Lookup(descriptor[j]);
            Check(t && Call(0x7b4e50+0x20*j)==t && Word(t+8)==4);
            Check(Word(t+0x6c)==Word(t+0x70));
            std::puts(reinterpret_cast<const char*>(Call(Slot(t,3),{0,t})));
            for (U k=0;k<2;++k) {
                U tmp[32]{};
                Call(0x41f430,{},{P(tmp)});tmp[0]=Word(t);
                if (!k) Call(0x7b19c0+0x120*j,{0,P(tmp)},{0});
                else Call(0x7b19e0+0x120*j,{0,0,0,0,P(tmp)});
                Check(tmp[0]==0x131f4a4);
            }
            Call(0x7b19f0+0x120*j);
        }
    }
    ~Original() { motion32::FinishEnums(); }
    static U FieldNumber(U j) { return j==1?4:(j>1 && j<5?j-1:j); }
    void Save(FILE* file,U i) {
        Writer writer(file);
        U a=P(&writer),owner[2]{};
        for (U j=0;j<6;++j) {
            int v=WordValue(i,j);
            U h=FieldNumber(j);
            if (i%3==0) writer.Write(types[j],&v);
            else if (i%3==1) Check(Call(0x7b60c0+64*h,{0,0,0,0,0,a},{P(&v),P(owner)})==a);
            else Call(0x7b6270+112*h,{},{a,P(&v),P(owner)});
        }
    }
    void Load(FILE* file,U i) {
        Reader reader(file);
        U a=P(&reader),owner[2]{};
        for (U j=0;j<6;++j) {
            int v=~WordValue(i,j);
            U h=FieldNumber(j);
            if (i%3==0) reader.Read(types[j],&v);
            else if (i%3==1) Check(Call(0x7b5f40+64*h,{a},{P(&v),P(owner)})==a);
            else Call(0x7b6240+112*h,{0,0,0,0,a},{P(&v),P(owner)});
            Check(v==WordValue(i,j));
        }
    }
};
} // namespace motionsymbols
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return entityser::Run<motionsymbols::Original>(argc>1?std::atoi(argv[1]):1024);
}
