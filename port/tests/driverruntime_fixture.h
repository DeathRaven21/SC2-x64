#pragma once
#include "client_fixture.h"
#include <string>

namespace driverruntime {
using clients::Check;
using clients::U;
inline constexpr char message[]="Sim crashed hard in DoSimBeat(): fixture";
struct Script {
    U trial=0,launched=0,steps=0,closed=0,detached=0,release=0,requests=0,clientsGone=0;
    U events=0,source=0,received=0;
    std::string failure;
    bool Interlocked() const { return trial%4<2; }
    bool FailLaunch() const { return trial%7==1; }
    bool FailStep() const { return trial%9==3 && !Interlocked() && !FailLaunch(); }
    bool Replay() const { return trial%5!=0; }
    U Count() const { return FailStep()?1:trial%4; }
    int Focus() const { return int(trial%7)-1; }
    U Source() const { return (trial*37)&255; }
    U Frames() const { return FailLaunch() ? 0:1+(FailStep()?0:Count()); }
    void Receive(U beat,U focus) {
        Check(beat==received++ && int(focus)==Focus());
        std::printf(" %u/%d",beat,int(focus));
    }
    void Finish(U phase) {
        Check(source==Source() && events==2 && closed==2 && detached==1);
        Check(release==unsigned(Replay()) && requests==1 && clientsGone==1);
        Check(received==Frames()+!FailLaunch() && launched==(FailLaunch()?1u:2u));
        Check(steps==(FailLaunch()?0:Count()));
        Check(failure==(FailStep()?message:""));
        Check(phase==(FailLaunch()||FailStep()?5u:4u));
        std::printf(" %u/%u/%u/%u/%u/%u/%u %s\n",phase,source,steps,events,closed,launched,release,failure.c_str());
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):128;
    for (U i=0;i<count;++i) {
        Driver d;
        d.trial=i;
        std::printf("%u",i);
        d.Run();
    }
    return 0;
}
} // namespace driverruntime
