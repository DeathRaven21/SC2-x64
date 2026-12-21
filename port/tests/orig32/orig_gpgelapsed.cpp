#include "orig32.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "../gpgelapsed_script.inc"
static void Reset() { *reinterpret_cast<int64_t*>(0x18ca790)=0; }
static double Seconds(int64_t start) { return CallF(0x4cfbb0,{0,0,0,0,P(&start)}); }
static int64_t Micros(int64_t start) { return int64_t(Call64(0x4b06c0,{0,0,0,0,P(&start)})); }
static int __stdcall Counter(int64_t* out) { *out=now; return 1; }
static int __stdcall Frequency(int64_t* out) { *out=frequency; return 1; }
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
    SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
    Run(argc>1 ? std::atoi(argv[1]) : 4096);
}
