#pragma once
#include "float_fixture.h"

namespace ornament {
using U=std::uint32_t;
using floats::Bits;
inline void Verify(bool ok) { if (!ok) std::abort(); }
inline void Emit(U word) { std::printf("%x ",word); }

template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):1024;
    for (U i=0;i<n;++i) {
        Driver d;
        floats::Random rnd{0x75f360+i*11};
        auto value=[&] { return rnd.Value()/256.f; };
        float transform[7],rotation[4];
        for (float& x:transform) x=value();
        for (float& x:rotation) x=value();
        d.Axes(i%7?value():0.f,i%11?value():0.f,i%13?value():0.f);
        Verify(d.Add(-1,0,0,false,false)==~0u);
        d.Show();
        U a=d.Add(-1,1,0,false,true);
        d.Add(int(i),value(),value(),true,true);
        U b=d.Add(int(i*7),value(),value(),false,true);
        d.Show();
        for (U key:{a,~0u,b,a}) {
            Emit(d.Offset(key,transform+4));
            Emit(d.Rotate(key,rotation));
            Emit(d.Transform(key,transform));
            Emit(d.Hide(key));d.Show();
            Emit(d.ShowOne(key));
            d.Set(key,value());d.Show();
        }
        Emit(d.Remove(a));d.Show();
        Emit(d.Remove(a));d.Show();
        Emit(d.Remove(b));d.Show();
        std::puts("");
    }
    return 0;
}
} // namespace ornament
