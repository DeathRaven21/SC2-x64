#pragma once
#include "maui_host.h"

namespace mauitest {
inline constexpr char start[]=R"(
m=moho.mesh_methods
c=moho.control_methods
a={OnInit=function(self) emit('i') end}
assert(m[1]==c)
assert(InternalCreateMesh(a,root)==a)
assert(c.GetName(a)=='Mesh' and c.GetParent(a)==root and c.NeedsFrameUpdate(a))
)";
struct Surface {
    U width=0,height=0,size=0;
    bool fail=false,locked=false;
    unsigned char bytes[104]{};
    bool Create(U n,U x,U y,U format) {
        Check(format==2);
        std::printf(" T%u,%u",x,y);
        width=x;height=y;
        size=n%96;
        fail=bool(n&8);
        locked=false;
        std::memset(bytes,0x56,sizeof(bytes));
        return n%17!=0;
    }
    bool Lock(U& pitch,void*& pixels) {
        Check(!locked);
        std::printf(" L%d",!fail);
        if (fail) return false;
        pitch=64;
        pixels=bytes+4;
        locked=true;
        return true;
    }
    bool Unlock() {
        Check(locked);
        for (U i=0;i<104;++i) Check(bytes[i]==(i>=4 && i<4+size ? 0 : 0x56));
        std::printf(" U%u",size);
        locked=false;
        return true;
    }
};
inline bool Found(const char* name) {
    std::printf(" F%s",name);
    return std::strcmp(name,"missing")!=0;
}
inline void Trace(bool mesh,bool sheet,bool dirty,int option,float w,float x,float y,float z) {
    std::printf(" %d%d%d.%d/%08x/%08x/%08x/%08x",mesh,sheet,dirty,option,Bits(w),Bits(x),Bits(y),Bits(z));
}
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):256;
    for (U n=0;n<count;++n) {
        Driver d(n);
        std::printf("%u",n);
        d.Run(start);
        char script[128]{};
        std::snprintf(script,sizeof(script),"box(a,-2.25,13.5,%d+%g,%d+%g,3)",
                      int(n%24)-2,n&1?.75:0.,int(n%25)+1,n&2?.5:0.);
        d.Run(script);
        d.Inspect();
        if (n&4) d.Frame();
        d.Run("assert(m.SetMesh(a,'Ignored')==a)");
        d.Connect();
        d.Run("assert(m.SetMesh(a,'Mixed/Folder\\\\MyMesh')==a)");
        d.Inspect();
        d.Frame();
        d.Run("assert(m.SetOrientation(a,{0.125,-1.25,3.5,0.375})==a)");
        d.Frame();
        d.Direct(n);
        d.Frame();
        d.Frame();
        if (!(n%7)) {
            d.Run("a.Width:SetValue(0/0) a.Height:SetValue(1/0)");
            d.Frame();
        }
        if (!(n%13)) {
            d.Run("a.Width:SetValue(4294968320) a.Height:SetValue(-1e30)");
            d.Frame();
        }
        d.Run("assert(m.SetMesh(a,'MISSING')==a) a.Width:SetValue(12.25) a.Height:SetValue(-6)");
        d.Frame();
        d.Draw();
        std::printf(" %s\n",d.Result().c_str());
    }
    return 0;
}
} // namespace mauitest
