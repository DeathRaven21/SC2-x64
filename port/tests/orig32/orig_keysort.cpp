#include "orig32.h"
#include "../keysort_fixture.h"

namespace keysort {
void Sort(Key* data,unsigned count,unsigned budget) {
    Call(0x56a650,{},{P(data),P(data+count),budget,0});
}
void Pop(Key* data,unsigned count) {
    Call(0x56bd60,{P(data+count),0,0,0,P(data)},{0});
}
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return keysort::Run(argc,argv);
}
