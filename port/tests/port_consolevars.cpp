#include "../src/moho/ConsoleVariables.h"
#include "../src/moho/ThreadDispatch.h"
#include "float_fixture.h"

using namespace Moho;
struct Handler final : IConOutputHandler {
    void Output(const char* text) override { std::printf("[%s]",text); }
};
static Console console;
static TestConsoleVariables vars(console);
static unsigned word=0;
static void Execute(const char* text) { console.Execute(text); }
static void SetNumbers(floats::Random& rng) {
    vars.boolean=bool(rng.Next()&1);
    vars.integer=int(rng.Next());
    vars.byte=static_cast<unsigned char>(rng.Next());
    vars.number=rng.Value();
    word=rng.Next();
}
static void Status() {
    std::printf(" %d %d %u %u %08x [%s]\n",int(vars.boolean),vars.integer,word,
                unsigned(vars.byte),floats::Bits(vars.number),vars.text.c_str());
}
#include "consolevars_script.inc"
int main(int argc,char** argv) {
    MainThreadDispatcher().RegisterCurrentThread();
    Handler handler;
    AddConsoleOutputHandler(handler);
    TConVar<unsigned> extra(console,"uint","test word",word);
    vars.integer=7;
    Execute("con_TestVar /=");
    Execute("con_TestVar /= 0");
    Execute("con_TestVar %= 0");
    if (vars.integer!=7) return 3;
    vars.integer=0;
    return Exercise(argc>1?std::atoi(argv[1]):5000);
}
