#include "MovieTimer.h"
#include "movietimer_fixture.h"

namespace movietimer {
struct Counter final : Moho::MovieCounter {
    Wide Frequency() override { return movietimer::Frequency(); }
    Wide Now() override { return movietimer::Now(); }
};
struct Native {
    Counter counter;
    std::optional<Moho::MovieTimer> raw{std::in_place,counter};
    Moho::MovieSystemTimer timer{counter};
    void RawStart() { raw->Start(); }
    void RawStop() { raw->Stop(); }
    void RawTime() {
        auto t=raw->Time();
        Query(t.count,t.frequency);
        Milli(raw->Milliseconds());
    }
    void RawPrint() { raw->Print(); }
    void RawClose() { raw.reset(); }
    void Pause(U mode) { timer.Pause(mode); }
    void Start() { timer.Start(); }
    void Stop() { timer.Stop(); }
    void Time() {
        timer.Sync();
        auto t=timer.Time();
        Query(t.count,t.frequency);
    }
};
} // namespace movietimer
int main(int argc,char** argv) { return movietimer::Run<movietimer::Native>(argc,argv); }
