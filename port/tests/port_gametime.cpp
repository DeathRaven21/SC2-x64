#include "../src/moho/GameTime.h"
#include "float_fixture.h"
namespace gametime {
using namespace Moho;
static void Check(bool ok) { if (!ok) std::abort(); }
static GameDateTime Capture();
static double Since(GameDateTime a,GameDateTime b) { return a.Since(b); }
static void Print(GameDateTime t) {
    LocalDate date{};
    std::tm utc{};
    Check(t.Local(date) && t.UTC(utc));
    std::printf("%s %u %u %u %u %u %u %u %u %d %d %d ",LogTimestamp(t.timestamp).c_str(),
                date.year,date.month,date.day,date.hour,date.minute,date.second,date.weekday,date.yearday,
                utc.tm_year,utc.tm_yday,utc.tm_hour);
}
static int64_t Ticks() { return GameTicks(); }
static double Elapsed() { return GameSeconds(); }
} // namespace gametime
#include "gametime_script.inc"
namespace gametime {
static GameDateTime Capture() {
    static const GameDateTime::Source clock{Now,Sample};
    return GameDateTime::Capture(&clock);
}
}
int main(int argc,char** argv) {
    gpg::time::gLastTicks=INT64_C(1)<<61;
    gpg::time::gFrequency=8;
    gpg::time::gSecondsPerTick=0.125f;
    gametime::Run(argc>1 ? std::atoi(argv[1]) : 4096);
}
