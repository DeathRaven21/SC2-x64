// port64_gpgtime.exe: runs tests/gpgtime_script.inc against the 64-bit port of gpg timing.
#include "gpg/Time.h"
#include "gpg/Platform.h"
#include <cstdlib>

static void T_reset();
static int64_t T_ticks() { return gpg::time::GetTicks(); }
static double T_toMs(int64_t t) { return gpg::time::TicksToMilliseconds(t); }
static int64_t T_toUs(int64_t t) { return gpg::time::TicksToMicroseconds(t); }
static int64_t T_secToTicks(float s) { return gpg::time::SecondsToTicks(s); }
static int64_t T_msToTicks(float s) { return gpg::time::MillisecondsToTicks(s); }
static int64_t T_usToTicks(int64_t us) { return gpg::time::MicrosecondsToTicks(us); }
static gpg::time::Timer g_timer;
static void T_timerReset() { g_timer.Reset(); }
static int64_t T_timerElapsed() { return g_timer.ElapsedTicks(); }
static int64_t T_sinceLast() { return gpg::time::TicksSinceLastCall(); }
static int64_t T_start() { return *gpg::time::GetStartTicks(); }

#include "gpgtime_script.inc"

static void T_reset() { gpg::time::gFrequency = 0; }                 // the next conversion asks for the frequency again
void PLAT_QueryPerformanceCounter(int64_t* ticks) { *ticks = g_counter; }
void PLAT_QueryPerformanceFrequency(int64_t* perSecond) { *perSecond = g_frequency; }

int main(int argc, char** argv) { return RunScript(argc > 1 ? atoi(argv[1]) : 20000); }
