#include "../src/moho/ResourceClock.h"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

using Clock=Moho::ResourceTime;
using T=Clock::Ticks;
static void Print(T t) { std::printf("%llx ",static_cast<unsigned long long>(t)); }
static T Add(T a,T b) { return Clock::Add(a,b); }
static T Epoch() { return Clock::Epoch(); }
static T Midnight(uint32_t day) { return Clock::Midnight(day); }
static T Duration(int s,T d) { return Add(Clock::Seconds(s),Clock::Microseconds(d)); }
static T Whole(T t) { return Clock::WholeSeconds(t); }
static T Part(T t) { return Clock::Fraction(t); }
static T To(T s,int ns) { return Clock{s,ns}.ToUTC(); }
static Clock From(T t) { return Clock::FromUTC(t); }
static Clock Current(uint64_t ft) { return From(gpg::calendar::UtcFromFileTime(ft)); }
#include "resourceclock_script.inc"
int main(int argc,char** argv) { return Run(argc>1 ? std::atoi(argv[1]) : 2048); }
