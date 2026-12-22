#include "maui_control.h"
#include <cstring>

namespace mauitest {
using namespace maui32;
// The offline host cannot propagate MSVC exceptions across compilers.
// Invoke the actual copy and cleanup functions and validate both throw sites
// against the original catchable type list without entering the unwinder.
static void Metadata() {
    Check(Word(0x99ace9+1)==0x14436e4 && Word(0x99aae0+1)==0x14436e4);
    Check(Word(0x14436e4+4)==0x99a9e0 && Word(0x14436e4+12)==0x14436c8);
    Check(Word(0x14436c8)==6);
    Check(Word(0x144363c+24)==0x99ab70 && Word(0x1443658+24)==0x99ac00);
    Check(Word(0x1443674+24)==0x99ac90 && Word(0x138f670)==0x99aad0);
    Check(!std::strcmp(reinterpret_cast<char*>(Word(0x1443674+4)+8),".?AVbad_weak_ptr@boost@@"));
}
static void Exercise(U i) {
    U error[3]{},copy[3]{},info[8]{},second[8]{},clone[9]{},again[9]{};
    Check(Call(0x99ad30,{0,0,0,0,P(error)})==P(error));
    Check(error[0]==0x138f638);
    Check(Call(0x99ac90,{0,P(copy)},{P(error)})==P(copy));
    Check(Call(i%2 ? 0x99a9a0:0x99a960,{P(copy),0,0,0,P(info)})==P(info));
    Check(info[0]==0x138f644 && info[3]==0x138f650 && !info[4] && info[7]==~0u);
    info[7]=i;
    Check(Call(0x99ac00,{0,P(second)},{P(info)})==P(second) && second[7]==i);
    Check(Call(0x99a940,{0,P(second),0,0,P(clone)})==P(clone));
    Check(clone[0]==0x138f658 && clone[3]==0x138f664 && clone[8]==0x138f66c);
    Check(Call(0x99ab70,{0,P(again)},{P(clone)})==P(again) && again[7]==i);
    U view=Call(0x99aa60,{0,P(again+8)});
    Check(view && Word(view-4)==i && Word(view)==0x138f66c);
    auto msg=Call(Slot(view-32,1),{0,view-32});
    std::puts(reinterpret_cast<char*>(msg));
    U slot=i%3,sub=slot==0?0:slot==1?12:32;
    Check(Call(slot==0?0x99ab10:slot==1?0x99aa50:0x99ab60,{0,view-32+sub},{1})==view-32);
    Call(0x99a9e0,{0,P(again)});
    Call(0x99a9e0,{0,P(clone)});
    Call(0x99aa20,{0,0,0,0,P(second)});
    Check(Call(i%2 ? 0x99aba0:0x99abf0,{0,P(info)+(i%2 ? 0u:12u)},{0})==P(info));
    Check(Call(0x99ad00,{0,P(copy)},{0})==P(copy));
    Call(0x99ad40,{0,P(error)});
}
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    mauitest::Metadata();
    unsigned n=argc>1?std::atoi(argv[1]):256;
    for (unsigned i=0;i<n;++i) mauitest::Exercise(i);
}
