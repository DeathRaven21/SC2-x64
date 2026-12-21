#include "orig32.h"
#include "../float_fixture.h"
#include <ctime>
namespace gametime {
struct Stamp {
    int64_t timestamp;
    uint64_t seconds;
    uint32_t milliseconds;
};
struct Date {
    uint16_t year;
    uint8_t month,day,hour,minute,second,weekday;
    uint16_t yearday;
};
static void Check(bool ok) { if (!ok) std::abort(); }
static Stamp Capture() {
    Stamp t{};
    Check(Call(0x51b6b0,{0,0,0,0,P(&t)})==P(&t));
    return t;
}
static double Since(Stamp a,Stamp b) { return CallF(0x51b790,{P(&b),P(&a)}); }
static void Print(Stamp t) {
    Date date{};
    Check(Call(0x51b6f0,{P(&t),0,0,0,P(&date)})&255);
    const auto* utc=reinterpret_cast<std::tm*>(Call(0x519da0,{P(&t)}));
    int year=utc->tm_year,day=utc->tm_yday,hour=utc->tm_hour;
    const char* text=reinterpret_cast<const char*>(Call(0x51b750,{P(&t)}));
    std::printf("%s %u %u %u %u %u %u %u %u %d %d %d ",text,
                date.year,date.month,date.day,date.hour,date.minute,date.second,date.weekday,date.yearday,
                year,day,hour);
}
static int64_t Ticks() { return int64_t(Call64(0x519d60)); }
static double Elapsed() { return CallF(0x51b820); }
} // namespace gametime
#include "../gametime_script.inc"
namespace gametime {
static int64_t __cdecl Clock(void*) { return Now(); }
static void __cdecl Fill(void* data) {
    uint64_t s;
    uint32_t m;
    Sample(s,m);
    std::memcpy(data,&s,8);
    std::memcpy(static_cast<char*>(data)+8,&m,2);
}
static int64_t __cdecl Counter() { static int n=0; return ++n; }
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0xf012b6,reinterpret_cast<void*>(gametime::Clock));
    HookJump(0xf02e5c,reinterpret_cast<void*>(gametime::Fill));
    HookJump(0xf0311f,reinterpret_cast<void*>(_localtime64));
    HookJump(0xefe585,reinterpret_cast<void*>(_gmtime64));
    HookJump(0xf031d0,reinterpret_cast<void*>(_ctime64));
    HookJump(0xb81330,reinterpret_cast<void*>(gametime::Counter));
    *reinterpret_cast<float*>(0x18ca78c)=0.125f;
    *reinterpret_cast<int64_t*>(0x18ca790)=8;
    gametime::Run(argc>1 ? std::atoi(argv[1]) : 4096);
}
