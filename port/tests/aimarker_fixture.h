#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace aimarker {
using U=unsigned;
inline void Check(bool value) { if (!value) std::abort(); }
inline U Bits(float f) { U u;std::memcpy(&u,&f,4);return u; }
inline void Print(float x,float y,float z) { std::printf("%x,%x,%x ",Bits(x),Bits(y),Bits(z)); }
constexpr const char* Labels[]{"BaseMarker","DefensivePoint","ExpansionMarker","RallyPoint","NavalArea",
    "NavalRallyPoint","MassMarker","ExpansionArea","WaterMarker","PathNode","All"};
template<class T> int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):128;
    for (U i=0;i<n;++i) {
        T f;
        U k=i%11;
        U count=(i*37)%97;
        float x=float(int(i%4)-2),z=float(int(i%6)-3);
        for (U j=0;j<count;++j) {
            auto name=(j%5 ? "node": "long marker identifier number ")+std::to_string(j);
            f.Add(k,j%8==0,float(int((j*11)%17)-8),float(j),float(int((j*23)%19)-9),name.c_str());
        }
        f.Add(14,false,1,2,3,"absent");
        f.Nearest(k,false,x,77,z);
        f.Nearest(k,true,x,-100,z);
        f.Nearest(14,false,x,0,z);
        f.Within(k,x,0,z,float(int(i%36)-21));
        f.Within(k,x,55,z,0.f);
        f.Copies(k);
        std::puts("");
    }
    return 0;
}
} // namespace aimarker
