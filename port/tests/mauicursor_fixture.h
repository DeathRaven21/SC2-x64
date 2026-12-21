#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>

namespace pointers {
using U=std::uint32_t;
struct Point { float x,y; };
constexpr Point sizes[]={{0,0},{32,32},{18,15},{47,31}};
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Texture(int x,int y,U id) { std::printf("T%d,%d,%u ",x,y,id); }
inline void Enable(bool value) { std::printf("V%d ",int(value)); }
inline void SetSheet(U id) { std::printf("S%u ",id); }
inline U Load(const char* name) {
    U result=*name>='1' && *name<='3'?U(*name-'0'):0;
    std::printf("L%u ",result);
    return result;
}
inline void State(U current,U fallback,U flags,int x,int y,int dx,int dy,U color,float a,float b) {
    std::printf("(%u,%u,%02x,%d,%d,%d,%d,%08x,%.1f,%.1f) ",
                current,fallback,flags,x,y,dx,dy,color,a,b);
}
struct Sample {
    U bits;
    Point screen,world;
    explicit Sample(U i) : bits(1664525u*(i+1)+1013904223u),
        screen{float(i%122)-28.5f,float(i%84)+3.25f},
        world{float(i%728)*1.25f,float(600-int(i%940u))*.5f} {}
    bool Test(U n) const { return (bits>>n)&1; }
};

template<class Host> void Run(int n) {
    for (int i=0;i<n;++i) {
        Sample s(i);
        Host host(s);
        auto run=[&](const char* cmd) { host.Run(cmd); };
        std::printf("%d ",i);
        run("p={} f=moho.cursor_methods assert(GetCursor()==nil)");
        run(s.Test(1)?"assert(_c_CreateCursor(p,nil,false)==p)":
            s.Test(3)?"assert(_c_CreateCursor(p)==p)":
            s.Test(20)?"assert(_c_CreateCursor(p,nil,nil)==p)":"assert(_c_CreateCursor(p,nil,true)==p)");
        run("SetCursor(p) assert(GetCursor()==p)");
        host.Verify();
        host.Trace();
        run("f.SetDefaultTexture(p,'1',3.9,-6.5) f.ResetToDefault(p) f.UseQuadCursor(p,true)");
        run(s.Test(4)?"assert(f.IsJoystickCursor(p))":"assert(not f.IsJoystickCursor(p))");
        host.Trace();
        host.Display();
        host.Display();
        run(s.Test(17)?"f.SetNewTexture(p,'3',-12,5)":"f.SetNewTexture(p,'2',6.3,7.6)");
        run(s.Test(8)?"f.SetColor(p,2147450880)":"f.SetColor(p,-4785102)");
        if (s.Test(10)) run("f.HideJoystickCursor(p)");
        if (s.Test(11)) run("f.Hide(p)");
        if (s.Test(12)) run("f.HideDeviceCursor(p)");
        if (s.Test(13)) run("f.UseQuadCursor(p,nil)");
        host.Display();
        host.Trace();
        if (s.Test(10)) run("f.ShowJoystickCursor(p)");
        if (s.Test(12)) run("f.ShowDeviceCursor(p)");
        if (s.Test(13)) run("f.UseQuadCursor(p,true)");
        run("f.Show(p)");
        if (s.Test(14)) run("f.SetDefaultTexture(p,'2',5.75,9.2)");
        if (s.Test(15)) run("f.SetNewTexture(p,'missing')");
        host.Display();
        host.Direct();
        host.Trace();
        run("UI_HideCursor() UI_HideCursor()");
        host.Display();
        run("UI_ShowCursor() UI_ShowCursor() f.ResetToDefault(p)");
        host.Trace();
        host.Display();
        run("SetCursor(nil) assert(GetCursor()==nil)");
        std::puts("");
    }
}
} // namespace pointers
