#include "console_output.h"
#include <string>

using console32::U;
static void Delivered(unsigned id,const char* text);
struct Handler : console32::Handler {
    explicit Handler(U id) : console32::Handler(id,Delivered) {}
};
static void Init() { console32::PrepareOutput(); }
static void Register() { Call(0x417a30); }
static void Drain() { console32::DrainOutput(); }
static void Print(unsigned key,const char* text,bool worker) {
    console32::otherThread=worker;
    Call(0x420b30,{},{P("%u:%s"),key,P(text)});
    if (key%11==0) Call(0x420b30,{},{0});
    if (key%19==0) Call(0x420b30,{},{P("literal")});
    console32::otherThread=false;
}
static void Finish() { Call(0x420000); }
#include "../consoleout_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc>1?std::atoi(argv[1]):1000);
}
