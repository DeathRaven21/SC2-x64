#include "gpg/Time.h"
#include "gpg/Platform.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "gpgelapsed_script.inc"
static void Reset() { gpg::time::gFrequency=0; }
static double Seconds(int64_t start) { return gpg::time::Timer{start}.ElapsedSeconds(); }
static int64_t Micros(int64_t start) { return gpg::time::Timer{start}.ElapsedMicroseconds(); }
void PLAT_QueryPerformanceCounter(int64_t* out) { *out=now; }
void PLAT_QueryPerformanceFrequency(int64_t* out) { *out=frequency; }
int main(int argc,char** argv) { Run(argc>1 ? std::atoi(argv[1]) : 4096); }
