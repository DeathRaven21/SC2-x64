#include "console.h"
#include "classic_locale.h"
using namespace console32;
static Command booleanVar,intVar,floatVar,stringVar,uintVar;
static bool flag;
static int integer;
static unsigned word;
static float number;
static auto& byteValue=*reinterpret_cast<unsigned char*>(0x18ca469);
static Text text;
static void Output(U,const char* value) { std::printf("[%s]",value); }
static void Init(U entry,Command& cmd,const char* name,void* value) {
    Call(entry,{P(name),P("Test variable - not used."),0,0,P(&cmd)},{P(value)});
}
static void Execute(const char* command) { ExecuteCommand(command); }
static void SetNumbers(floats::Random& rng) {
    flag=bool(rng.Next()&1);
    integer=int(rng.Next());
    byteValue=static_cast<unsigned char>(rng.Next());
    number=rng.Value();
    word=rng.Next();
}
static void Status() {
    std::printf(" %d %d %u %u %08x [%s]\n",int(flag),integer,word,
                unsigned(byteValue),floats::Bits(number),text.c_str());
}
#include "../consolevars_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    SetupCommands();
    Handler handler(1,Output);
    handler.Add();
    Call(0x1077d30);
    auto* beam=FindCommand("dbg_CollisionBeam");
    if (!beam) return 3;
    std::printf("%s %s\n",beam->name,beam->help);
    for (const char* cmd:{"dbg_CollisionBeam show","dbg_CollisionBeam","dbg_CollisionBeam show","dbg_CollisionBeam off","dbg_CollisionBeam show"})
        Execute(cmd);
    Call(0x10ac500);
    stats32::Init(text,"string");
    Init(0x423a00,booleanVar,"con_TestVarBool",&flag);
    Init(0x423a50,intVar,"con_TestVar",&integer);
    Call(0x423ae0);
    Init(0x423b90,floatVar,"con_TestVarFloat",&number);
    Init(0x423be0,stringVar,"con_TestVarStr",&text);
    Init(0xa055c0,uintVar,"uint",&word);
    const int result=Exercise(argc>1?std::atoi(argv[1]):5000);
    Destroy(uintVar);
    Destroy(stringVar);
    Destroy(floatVar,0x423110);
    Call(0x4230e0);
    Destroy(intVar,0x4230c0);
    Destroy(booleanVar,0x4230a0);
    Call(0x4034a0,{0,P(&text)});
    FinishCommands();
    return result;
}
