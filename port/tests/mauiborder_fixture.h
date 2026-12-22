#pragma once
#include "maui_host.h"

namespace mauitest {
inline constexpr char start[]=R"(
m=moho.border_methods
c=moho.control_methods
function expect(ok) assert(ok) end
a={OnInit=function(self) emit('i') end}
expect(m[1]==c)
expect(InternalCreateBorder(a,root)==a)
expect(c.GetParent(a)==root and c.GetRootFrame(a)==root)
expect(c.GetName(a)=='border')
function size() emit('('..a.BorderWidth()..','..a.BorderHeight()..')') end
size()
expect(m.SetNewTextures(a,'vertical.dds',nil,'tl.dds',nil,'bl.dds',nil)==a)
size()
)";
inline void Vertex(float x,float y,float z,U color,float u,float v) {
    std::printf(" %08x/%08x/%08x/%08x/%08x/%08x",Bits(x),Bits(y),Bits(z),color,Bits(u),Bits(v));
}
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):256;
    for (U n=0;n<count;++n) {
        Driver d;
        std::printf("%u",n);
        d.Run(start);
        d.Draw(n,false);
        char src[256];
        std::snprintf(src,sizeof(src),"box(a,%d+0.5,%d+0.25,%d,%d,0) "
            "expect(m.SetNewTextures(a,nil,'horizontal.dds',nil,'tr.dds',nil,'br.dds')==a) size()",
            int(n%13)-6,int(n%17)-8,int(n%52)-2,int((n*19)%55)-3);
        d.Run(src);
        d.Draw(n,!(n%43));
        if (n&1) {
            std::snprintf(src,sizeof(src),"a.BorderWidth:SetValue(%d+0.75) a.BorderHeight:SetValue(%d+0.25) size()",
                          int((n*7)%18)-1,int((n*5)%16)-1);
            d.Run(src);
            d.Draw(n,false);
        }
        static constexpr const char* colors[]{"'red'","'FFCC3300'","'0'","'xyz'","'aaffff'","'white'"};
        std::snprintf(src,sizeof(src),"expect(m.SetSolidColor(a,%s)==a) size()",colors[n%6]);
        d.Run(src);
        d.Draw(n,false);
        d.Run("m.SetNewTextures(a,'missing.dds','h.dds',nil,nil,'edge.dds',nil) size()");
        d.Draw(n,false);
        std::printf(" %s\n",d.Result().c_str());
    }
    return 0;
}
} // namespace mauitest
