#pragma once
#include "simresume_fixture.h"
#include <cstdint>
#include <cstdio>
#include <string>

namespace driversave {
using simresume::Check;
using simresume::U;

struct Case : simresume::Record {
    explicit Case(U index) : Record(index) {}
    bool Hold() const { return i&1; }
    bool BlockFrame() const { return i&2; }
    bool Step() const { return (i%5)<2; }
    bool Worker() const { return !Step() && !BlockFrame() && Global(); }
    bool Global() const { return i&8; }
    std::int64_t Epoch() const { return (std::int64_t(i)*13587)-10; }
    std::int64_t Time() const { return 0x500000005LL+i*85000ULL; }
};
// Both drivers start in an ineligible phase. Delivery occurs one host poll
// after writing, with the command lock released during both callbacks.
template<class Driver>
void Exercise(Driver& driver,Case d) {
    auto next=d.i*0xdeadbeefu;
    Check(!driver.Ready(next,next-1));
    Check(!driver.Ready(next,next+0x80000000u));
    Check(driver.Ready(next,next));
    Check(driver.Ready(next,next+0x7fffffffu));
    driver.Hold();
    driver.Hold();
    driver.Release();
    Check(driver.Last()==0 && driver.signals==1);
    if (!d.Hold()) driver.Release();
    if (!d.Global()) driver.Acquire();
    driver.Frame(d.BlockFrame());
    driver.Phase(4);
    driver.Request();
    driver.Poll(d.Global());
    Check(!driver.writes && !driver.deliveries);
    if (d.Worker()) driver.Poll(false);
    driver.Phase(d.Step()?2:1);
    if (d.BlockFrame()) {
        driver.Poll(d.Global());
        Check(!driver.writes && !driver.deliveries && !driver.steps);
        driver.Frame(false);
    }
    if (d.Worker()) driver.Worker();
    else driver.Poll(d.Global());
    Check(driver.writes==1 && !driver.deliveries && driver.steps==d.Step());
    Check(driver.Last()==(d.Hold()?0:d.Time()-d.Epoch()));
    if (d.Hold()) driver.Release();
    if (!d.Global()) driver.Drop();
    driver.Poll(false);
    Check(driver.Last()==d.Time()-d.Epoch());
    Check(driver.signals==3 && driver.deliveries==1 && driver.result);
    if (d.Skip()) {
        // The driver reports success on both the skipped and actual write.
        driver.Request();
        driver.Poll(true);
        Check(driver.writes==2 && driver.deliveries==1);
        driver.Poll(false);
    }
    driver.Poll(false);
    Check(driver.writes==1+d.Skip() && driver.deliveries==driver.writes);
    Check(driver.signals==3+d.Skip() && driver.result);
    std::printf("%u %u %u %u %lld\n",driver.writes,driver.deliveries,driver.signals,
        driver.steps,static_cast<long long>(driver.Last()));
}
struct Counts {
    U writes=0,deliveries=0,signals=0,steps=0;
    bool result=false;
};
} // namespace driversave
