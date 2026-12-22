#pragma once
#include "maui_host.h"

namespace mauitest {
inline constexpr char frameScript[]=R"(
frame={}
local old=import
function import(path)
    if path=='/lua/keymap/joyNames.lua' then return false end
    return old(path)
end
)";
inline constexpr char dragScript[]=R"(
m=moho.dragger_methods
function make(label)
    local d={
        OnMove=function(self,x,y) emit(label..'m('..x..','..y..')') end,
        OnRelease=function(self,x,y) emit(label..'r('..x..','..y..')') end,
        OnCancel=function(self) emit(label..'!') end,
    }
    assert(InternalCreateDragger(d)==d)
    return d
end
a=make('a')
b=make('b')
)";
inline void Capture(bool captured) { std::printf(" c%d",captured); }
inline void Status(bool active,int key) { std::printf(" %d/%d",active,key); }
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):256;
    for (U n=0;n<count;++n) {
        Driver d;
        std::printf("%u",n);
        d.Run(dragScript);
        static constexpr const char* keys[]{"301","302","304","303","-4.5","'LBUTTON'","'RBUTTON'",
            "'MBUTTON'","'SHIFT'","'CONTROL'","false","nil","19.75","9999999999"};
        char source[144];
        std::snprintf(source,sizeof(source),"origin=%s PostDragger(origin,%s,a)",
                      n&1?"frame":"nil",keys[n%14]);
        d.Run(source);
        d.Trace();
        d.Run("PostDragger(origin,99,a)");
        d.Trace();
        if (n&2) d.Run("a.OnCancel=function(self) emit('del') m.Destroy(self) end");
        d.Update(int(n)*31261-10001,14171076-int(n)*9761,float(n)*.75f-44.125f,-float(n)-1.5f);
        d.Run("PostDragger(origin,301,b)");
        d.Trace();
        d.Run("assert(m.Destroy(a)==a) assert(m.Destroy(a)==a)");
        if (n&4) d.Run("b.OnMove=nil");
        d.Update(-2,3,-.25f,4.75f);
        if (n&8) d.Run("m.Destroy(b)");
        else d.Run("PostDragger(origin,nil,nil) m.Destroy(b)");
        d.Trace();
        d.Run("c=make('c') PostDragger(nil,302,c)");
        d.Drop();
        d.Trace();
        d.Run("assert(m.Destroy(c)==c)");
        std::printf(" %s\n",d.Result().c_str());
    }
    return 0;
}
} // namespace mauitest
