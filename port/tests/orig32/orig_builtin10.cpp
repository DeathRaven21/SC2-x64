#include "../builtin10_fixture.h"
#include "orig32.h"
using namespace builtin10;

static HCURSOR WINAPI Cursor(HCURSOR previous) { Require(!previous); return nullptr; }
static void Test() {
    U dev[0x13c/4]{0x13a79b4};
    Call(0xbb2580,{0,0,0,0,P(dev)});
    Require(dev[0x4c/4]==P(reinterpret_cast<void*>(Compile)));
    dev[0xd4/4]=P(&d);
    // The first shader and flags are from the device creation call at 0xbb020f.
    Compile(reinterpret_cast<void*>(0x151e138),0x1e6d,nullptr,nullptr,nullptr,0x800,0,&d,
            nullptr,nullptr,reinterpret_cast<ID3D10Effect**>(dev+0xd8/4),nullptr);
    Call(0xbb35b0,{P(dev)});
    Require(dev[0xdc/4]==P(effects+1) && dev[0xe0/4]==P(&tech));
    Require(dev[0xe4/4]==((flags&1) ? 0 : P(&buffer)));
    Require(dev[0xe8/4]==((flags&2) ? 0 : P(&layout)));
    dev[0xd4/4]=0;
    Call(0xbb02c0,{0,0,0,0,0,P(dev)});
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    SetImport(0x10c5360,reinterpret_cast<void*>(Load));
    SetImport(0x10c54c8,reinterpret_cast<void*>(Lookup));
    SetImport(0x10c54c4,reinterpret_cast<void*>(Unload));
    SetImport(0x10c58dc,reinterpret_cast<void*>(Cursor));
    return Run(argc>1 ? std::atoi(argv[1]) : 4,Test);
}
