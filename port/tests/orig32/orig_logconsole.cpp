#include "console.h"
#include "log_fixture.h"
#include "classic_locale.h"

using namespace console32;
static bool ScriptLine(int,int,const std::string&,const std::vector<std::string>&,int) { return false; }
static void StartHistory() { Call(0xb7e980); }
static std::string History() {
    Text text{};
    if (Call(0x4a1ca0,{},{P(&text)})!=P(&text)) std::abort();
    return stats32::Take(text);
}
static void Open() { L_open(0,"scope"); }
static void Close() { L_close(0); }
static void Write(int category,const char* message) { L_write(category,message); }
static void Execute(const char* command) { ExecuteCommand(command); }
static std::string Join(const std::vector<std::string>& args,const char* sep) {
    TempArgs values;
    for (auto& a:args) values.Push(a.c_str());
    Text text{};
    Call(0x4a1f10,{0,P(&values.begin)},{P(&text),P(&values.end),P(sep)});
    return stats32::Take(text);
}

static unsigned action;
static void __cdecl Debug(const Args* args) {
    std::printf("%u",action);
    for (auto* a=args->begin;a!=args->end;++a) std::printf(" [%s]",a->c_str());
    std::putchar('\n');
}

static void Streams() {
    U buffer[18]{},pos[6]{};
    const U b=P(buffer);
    Call(0x4a3130,{},{b,3});
    Call(0x4a3070,{0,0,0,0,b},{P("Hello"),5});
    char chars[6]{};
    if (Call(0x4a3770,{0,b},{P(chars),3})!=3 || Call(0x4a33e0,{0,b},{'X'})!='X') std::abort();
    std::printf("%s %c ",chars,char(Call(0x4a37f0,{0,b})));
    Call(0x4a34a0,{0,b},{P(pos),0,2,2});
    if (pos[0]!=5) std::abort();
    std::string bytes(300,'a');
    if (Call(0x4a3930,{0,b},{P(bytes.data()),U(bytes.size())})!=300) std::abort();
    Call(0x4a3640,{0,b},{P(pos),1,0,0,0,0,0,1});
    if (pos[0]!=1 || Call(0x4a3830,{0,b},{P(chars),5,5})!=5) std::abort();
    Text value{};
    Call(0x4a1fc0,{0,b,0,0,P(&value)});
    std::printf("%s %s\n",chars,stats32::Take(value).c_str());
    Call(0x4a31a0,{0,b},{0});
    U facet[6]{};
    Call(0x4a2670,{0,0,0,0,P(facet)});
    Call(0x4a2480,{0,P(facet)},{P(chars),P(chars+5)});
    std::printf("%s %c ",chars,char(Call(0x4a24b0,{0,P(facet)},{'Q'})));
    Call(0x4a24d0,{0,P(facet)},{P(chars),P(chars+5)});
    std::printf("%s %c\n",chars,char(Call(0x4a2500,{0,P(facet)},{'q'})));
    Call(0x4a23c0,{0,P(facet)},{0});
}

#include "../logconsole_script.inc"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    InitLog();
    SetupCommands();
    for (U i=0;i<6;++i) {
        Call(0x1064800+i*0x40);
        auto* cmd=reinterpret_cast<Command*>(0x1527ce8+i*0x10);
        if (FindCommand(cmd->name)!=cmd) std::abort();
        std::printf("%s %s\n",cmd->name,cmd->help);
        if (!i) {
            if (cmd->value!=0x4a1e10) std::abort();
            continue;
        }
        // Verify the original registration and replace its intentional
        // breakpoint or fault callback before dispatching any input.
        action=i-1;
        if (cmd->value!=0x4a1ec0+action*0x10) std::abort();
        cmd->value=P(reinterpret_cast<void*>(Debug));
        Execute((std::string(cmd->name)+" test \"two words\"").c_str());
    }
    Streams();
    int result=Run(argc>1 ? std::atoi(argv[1]) : 512);
    for (U i=6;i>0;--i) Call(0x109a310+(i-1)*0x30);
    if (FindCommand("Log") || FindCommand("Debug_Warn")) return 3;
    FinishCommands();
    auto* history=*At<OTarget*>(0x18f31f8);
    Call(*At<U>(history->vt),{0,P(history)},{1});
    return result;
}
