#include "../src/moho/ConsoleArgs.h"
#include "float_fixture.h"
using namespace Moho;

static void Setup() {
    ConsoleArgs input{"one","two two","more than sixteen characters","last"};
    ConsoleArgs copy=input;
    ConsoleArgs tail(copy.begin()+1,copy.end());
    copy.reserve(16);
    copy.insert(copy.begin()+2,tail.begin(),tail.end());
    std::puts(JoinConsoleArgs(copy).c_str());
    copy.insert(copy.begin()+1,tail.begin(),tail.end());
    std::puts(JoinConsoleArgs(copy).c_str());
}
static void Test(const char* text) {
    ConsoleArgs args{"sentinel","long sentinel value"};
    std::string rest="unchanged";
    ParseConsoleCommand(text,args,rest);
    std::printf("[%s] %s",rest.c_str(),JoinConsoleArgs(args).c_str());
    for (auto& x:args) std::printf("|%s",QuoteConsoleArg(x).c_str());
    std::putchar('\n');
    ConsoleArgs roundTrip;
    std::string next;
    ParseConsoleCommand(JoinConsoleArgs(args).c_str(),roundTrip,next);
    if (roundTrip!=args || !next.empty()) std::abort();
}
#include "consoleargs_script.inc"
int main(int argc,char** argv) {
    return Exercise(argc>1?std::atoi(argv[1]):10000);
}
