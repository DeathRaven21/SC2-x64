#include "float_fixture.h"
#include "../src/moho/SharedRandom.h"
#include <optional>
namespace {
Moho::CMersenneTwister stream;
std::optional<Moho::SharedRandom> global;
void Seed(int64_t seconds,unsigned ticks,unsigned seed) {
    stream.Seed(seed);
    global.emplace(seconds,ticks);
}
double Local(float a,float b) { return Moho::RandomRange(stream,a,b); }
float Shared(float a,float b) { return global->Range(a,b); }
unsigned Next() { return global->Next(); }
unsigned Integer(unsigned high) { return global->Integer(high); }
unsigned Integer(unsigned low,unsigned high) { return global->Integer(low,high); }
unsigned Bit() { return global->Bit(); }
#include "sharedrandom_script.inc"
}
int main(int argc,char** argv) { return Run(argc>1 ? std::atoi(argv[1]) : 16384); }
