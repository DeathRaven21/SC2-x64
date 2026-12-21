#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace userdecal {
using U=std::uint32_t;
struct Point { float x,y,z; };
inline Point Project(float x,float y) { return {x*2,7.25f,y-3}; }
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"userdecal line %d\n",line);std::abort(); }
}
inline U Bits(float f) { U n;std::memcpy(&n,&f,4);return n; }
inline void Trace(Point s,Point p) {
    std::printf(" %x %x %x %x %x %x",Bits(s.x),Bits(s.y),Bits(s.z),Bits(p.x),Bits(p.y),Bits(p.z));
}

template<class Driver> void Run(int count) {
    Driver d;
    for (int i=0;i<count;++i) {
        std::printf("%x",i);
        d.Run("m=moho.userDecal_methods; t={}; assert(_c_CreateDecal(t)==t);"
              "assert(not m.SetTexture(t,'/target.dds')); m.SetPosition(t,{7.25,3.5,19})");
        d.CheckType();
        d.State();
        char cmd[128];
        std::snprintf(cmd,sizeof cmd,"m.SetScale(t,{%.5f,1,%.5f})",(i%63)*.125,((53*i)%37)*.0625);
        d.Run(cmd);
        d.State();
        std::snprintf(cmd,sizeof cmd,"m.SetPositionByScreen(t,{%.4f,%.4f})",i*.5-31,(i%74)*.25);
        d.Run(cmd);
        d.State();
        d.Run("m.SetPosition(t,{0/0,3,4})");
        d.State();
        d.Direct();
        d.Run("m.Destroy(t)");
        d.Done();
        std::putchar('\n');
    }
}
} // namespace userdecal
