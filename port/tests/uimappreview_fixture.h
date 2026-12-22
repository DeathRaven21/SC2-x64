#pragma once
#include "maui_host.h"

namespace mauitest {
inline constexpr char start[]=R"(
m=moho.ui_map_preview_methods
local c=moho.control_methods
assert(m[1]==c)
a={OnInit=function() emit('i') end}
assert(InternalCreateMapPreview(a,root)==a)
assert(c.GetParent(a)==root and c.GetRootFrame(a)==root)
assert(c.GetName(a)=='mappreview')
local function listen(key)
    local mt=getmetatable(a[key])
    local get=mt.__call
    mt.__call=function(var) emit(key) return get(var) end
end
listen('Left')
listen('Right')
listen('Top')
listen('Bottom')
assert(m.ClearTexture(a)==nil)
assert(m.SetTexture(a,nil)==false)
assert(m.SetTexture(a,'')==false)
assert(m.SetTexture(a,'missing.dds')==false)
assert(m.SetTextureFromMap(a,'ignored.scmap')==false)
)";
inline void Size(U n,float& w,float& h) {
    const float dims[]{1,128,16.5f,70.25f,1537,720,-25,0,9.75f,63.875f,1.75f};
    w=dims[n%11];
    h=dims[(n/11)%11];
    std::printf(" S%08x/%08x",Bits(w),Bits(h));
}
inline bool Load(const char* name) {
    std::printf(" L%s",name);
    return std::strcmp(name,"missing.dds")!=0;
}
template<class T> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):1024;
    for (U n=0;n<count;++n) {
        T t(n);
        std::printf("%u",n);
        t.Run(start);
        char script[192];
        std::snprintf(script,sizeof script,"box(a,%d/13,%d/9,%d/7,%d/11,4)",
                      int(n*5%370)-100,int(n*29%99)-25,int(n*191%2176)-200,int(n*11%1023)-55);
        t.Run(script);
        t.Draw(false);
        t.Run("assert(m.SetTexture(a,'image.dds'))");
        t.Draw(true);
        t.Run("assert(m.SetTexture(a,-3.25))");
        t.Run("assert(not m.SetTextureFromMap(a,'world.scmap'))");
        t.Draw(false);
        t.Run("assert(m.SetTexture(a,'second.dds')) assert(not m.SetTexture(a,'missing.dds'))");
        t.Draw(false);
        t.Run("assert(m.SetTexture(a,'final.dds'))");
        t.Direct();
        if (n&1) t.Run("m.ClearTexture(a)");
        t.Draw(!(n&1));
        std::printf(" %s\n",t.Result().c_str());
    }
    return 0;
}
} // namespace mauitest