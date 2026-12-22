#pragma once
#include "maui_host.h"

namespace mauitest {
inline constexpr char setup[]=R"(
function create(tag)
    return {tag=tag,
        OnHide=function(self,v)
            emit(self.tag..(v and 'H' or 'S')..(self.Left and '+' or '-'))
            return veto==self.tag
        end,
        OnInit=function(self) emit(self.tag..'I') end,
        OnDestroy=function(self) emit(self.tag..'D') end,
        OnKeyboardFocusChange=function(self) emit(self.tag..'K') end,
        OnLoseJoystickFocus=function(self) emit(self.tag..'J') end,
        IsScrollable=function(self,axis) emit(axis) return axis=='Vert' end,
        GetScrollValues=function(self,axis)
            emit(axis)
            if axis=='Vert' then return 0,-1.5,'3',4 end
            return 0,1,2
        end,
        ScrollLines=function(self,k,v) emit(k..(v<0 and 'l' or 'L')) end,
        ScrollSetTop=function(self,k,v) emit(k..(v<0 and 't' or 'T')) end,
        OnLoseKeyboardFocus=function(self) emit(self.tag..'L') end,
        OnFrame=function(self,d) emit(self.tag..(d==0.125 and 'F' or '?')) end,
        HandleRepeaterMigration=function(self,b) emit(self.tag..'M'..b.tag) end,
        HandleRepeaterEvent=function(self,e) emit(self.tag..'R') end,
        HandleEvent=function(self,e) emit(self.tag..'E') return stop==self.tag end}
end
a=create('a')
b=create('b')
c=create('c')
d=create('d')
)";
inline void TraceLog(std::string line) {
    auto address=line.find("]:0x");
    if (address!=std::string::npos) line.resize(address+1);
    std::printf(" {%s}",line.c_str());
}
inline void Trace(const char* name,U flags,U color,float depth) {
    std::printf(" %s/%03x/%08x/%08x",name,flags,color,Bits(depth));
}
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U n=0;n<count;++n) {
        Driver state;
        state.Run(setup);
        state.Build(n);
        state.Run("box(a,0,0,64,64,0) box(b,1,1,24,24,0) "
                  "box(c,4,2,12,8,0) box(d,0,3,7,4,0)");
        state.Run(n&2?"veto='b'":"veto=nil");
        state.Run(n&4?"stop='b'":"stop=nil");
        static constexpr U alpha[]={0,0x3f800000,0x3e99999a,0xbe800000,0x3fc00000,
                                    0x7fc00000,0x7f800000,0xff7fffff};
        std::printf("%u",n);
        state.Focus(n);
        state.Change(n,Float(alpha[(n>>3)%8]),Float(alpha[(n>>6)%8]));
        constexpr float coords[]{-1,0,1,3,4,6,7,10,16,25,63,64};
        for (auto x:coords) std::printf(" %u",state.Pick(x,(n&32)?x:4.f));
        std::printf(" %u",state.Pick(Float(0x7fc01234),1));
        state.End(n);
        std::printf(" %s\n",state.Result().c_str());
    }
    return 0;
}
} // namespace mauitest
