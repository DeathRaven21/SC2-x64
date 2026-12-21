#include "classic_locale.h"
#include "lua_stack.h"
#include <string>

using namespace luastack32;
static std::string Write(float value) {
    Stack s;
    s.Push(Slot::Number(value));
    s.Push(Slot::Number(value));
    U n=Call(0xecfa50,{},{P(s.state),1});
    U length=0;
    U text=Call(0xecabd0,{},{P(s.state),P(&s.Item(2)),P(&length)});
    if (s.Item(1).tag!=4 || s.Item(2).tag!=4 || text!=P(s.Item(2).Text()) || n!=length ||
        n!=std::strlen(s.Item(1).Text()) || std::strcmp(s.Item(1).Text(),s.Item(2).Text()))
    {
        std::fprintf(stderr,"mismatch %08x %08x %08x n=%u len=%u a=%s b=%s\n",floats::Bits(value),
                     text,P(s.Item(2).Text()),n,length,s.Item(1).Text()?s.Item(1).Text():"?",s.Item(2).Text()?s.Item(2).Text():"?");
        ExitProcess(3);
    }
    return s.Item(1).Text();
}
static bool Read(const std::string& text,float& out) {
    return Call(0xed5650,{},{P(text.c_str()),U(text.size()),P(&out)})!=0;
}
#include "../luanumber_script.inc"
int main(int argc,char** argv) {
    SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    // Keep the original formatter, decimal and hex parsers. Only VM
    // string allocation is supplied by the stack fixture.
    PrepareStack();
    Run(argc>1 ? unsigned(std::atoi(argv[1])) : 65536);
}
