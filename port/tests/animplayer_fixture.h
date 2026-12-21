#pragma once
#include "animcontrol_fixture.h"
namespace animplayer {
using U=std::uint32_t;
using floats::Bits;
using scmtest::Check;
inline constexpr const char* script=R"(
unit={log=""}
function unit:OnClip(s,n) self.log=self.log..s..":"..n..";" end
function unit:AnimEventPlayEffectCallback(a,b,c) self.log=self.log..a.."/"..b.."/"..c..";" end
)";
inline void Emit(U x) { std::printf("%x,",x); }
inline void Trace(U set,U id,U count,U flags,U rate,U time,U frame,U previous,U event,U serial) {
    Emit(set);Emit(id);Emit(count);Emit(flags);Emit(rate);Emit(time);Emit(frame);Emit(previous);Emit(event);Emit(serial);
}
inline void Control(U id,U mode,U speed,U fadeTarget,U fadeDuration,U time,U prev,U rate,U usePrevious) {
    Emit(id);Emit(mode);Emit(speed);Emit(fadeTarget);Emit(fadeDuration);Emit(time);Emit(prev);Emit(rate);Emit(usePrevious);
}

template<class Driver> int Cases(int argc,char** argv) {
    Driver::Setup();
    U n=argc>1?U(std::atoi(argv[1])):128;
    for (U k=0;k<n;++k) {
        scmtest::trial=k;
        animtest::Generate(k);
        float duration=floats::FromBits(scmtest::Get(scatest::file.data()+12));
        Driver d(k);
        d.Show();
        d.Play(k&1,k&2,-1,"start");
        d.Show();
        d.Rate((k&4)?-1.25f:2.f);
        d.Loop(k&8);
        d.Configure(k&16,k&32,k&64);
        for (float v:{0.f,.0001f,.25f,duration*.5f,duration,duration+1,-.125f}) {
            d.Time(v);d.Step();d.Show();
        }
        d.Play(k&2,k&1,.325f,"second");
        d.Rate((k&1)?-.5f:1.25f);
        d.Configure(!(k&8),false,false);
        d.Time(.35f);d.Step();d.Show();
        d.Fraction(k&8?-1.75f:1.3f);
        d.Show();
        d.DropFirst();
        d.Rate(0);d.Step();d.Show();
        d.Rate(1);d.Loop(false);d.Time(duration);d.Step();d.Show();
        d.Fire();
        d.Tree(k);
        d.Finish();
        std::puts("");
    }
    Driver::Done();
    return 0;
}
} // namespace animplayer
