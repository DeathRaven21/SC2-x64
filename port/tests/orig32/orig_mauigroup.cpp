#include "maui_frame.h"
#include "../mauigroup_fixture.h"

namespace mauitest {
struct Original : FrameRoot {
    void Direct() {
        U table[5]{},body[0x130/4]{};
        Global(table,"manual");
        Check(Call(0x99af60,{0,0,0,0,P(body)},{P(table),0})==P(body));
        Release(table);
        Check(body[0]==0x138f704 && !body[0x3c/4]);
        Run("assert(moho.control_methods.GetName(manual)=='group')");
        Call(0x99afd0,{0,P(body)});
    }
    void Verify() {
        U body=Call(0x983d70,{0,RootPtr(),RootPtr()});
        Check(body && Word(body)==0x138f704);
        U ref[2]{};
        Check(Call(0x99ae00,{0,body},{P(ref)})==P(ref));
        Check(ref[0]==body && ref[1]==0x18eb758);
        Call(0x99afe0,{0,body},{0,0});
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace mauitest;
    PrepareFrame();
    Call(0x1086670);
    Call(0xb661b0);
    U type=bvser32::Lookup(0x156a438);
    Check(type==0x18eb758 && Word(type+8)==0x130);
    Check(Call(0x99ade0)==type && Call(0x99b230)==type);
    Check(!std::strcmp(reinterpret_cast<char*>(Call(0x99aea0)),"CMauiGroup"));
    U temporary[20]{};
    Check(Call(0x99aeb0,{0,P(temporary)},{0})==P(temporary) && temporary[0]==0x131f4a4);
    temporary[0]=0;
    Call(0x99af10,{0,0,0,0,P(temporary)});
    Check(temporary[0]==0x131f4a4);
    for (U fn:{0x10866e0,0x1086690,0x10866b0,0x10866d0}) Call(fn);
    int result=GroupCases<Original>(argc,argv);
    Check(Call(0x99b2e0)==0x1577e54);
    Call(0x10b96c0);
    FinishFrame();
    return result;
}
