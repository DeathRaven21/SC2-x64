#include "console_args.h"
using namespace console32;

static void Setup() {
    TempArgs input,copy,tail;
    for (const char* s:{"one","two two","more than sixteen characters","last"}) input.Push(s);
    Call(0x4231a0,{},{P(&copy),P(&input)});
    Call(0x425000,{},{P(&tail),P(copy.begin+1),P(copy.end),0});
    // Grow the destination, then keep the capacity to exercise both
    // branches of the original range insertion and reversal helpers.
    for (int i=0;i<12;++i) copy.Push("temporary");
    U it=0;
    Call(0x41fd70,{},{P(&copy),P(&it),P(copy.begin+4),P(copy.end)});
    for (int index:{2,1}) {
        Call(0x425e30,{0,P(&copy)},{P(copy.begin+index),P(tail.begin),P(tail.end),0});
        std::puts(JoinArgs(copy).c_str());
    }
}
static void Test(const char* text) {
    TempArgs args;
    args.Push("sentinel");
    args.Push("long sentinel value");
    TempText rest("unchanged");
    Call(0x420180,{},{P(text),P(&args),P(&rest)});
    std::printf("[%s] %s",rest.c_str(),JoinArgs(args).c_str());
    for (auto* p=args.begin;p!=args.end;++p) {
        Text quoted{};
        Call(0x420570,{},{P(&quoted),P(p)});
        Call(0x4264e0,{quoted.size+7,P(&quoted)});
        std::printf("|%s",stats32::Take(quoted).c_str());
    }
    std::putchar('\n');
}
#include "../consoleargs_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Exercise(argc>1?std::atoi(argv[1]):10000);
}
