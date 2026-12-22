#pragma once
#include "maui_host.h"

namespace mauitest {
inline constexpr char start[]=R"(
m=moho.bitmap_methods
c=moho.control_methods
function expect(ok) emit(ok and '1' or '0') end
function init(self) emit('i') end
a={OnInit=init,OnAnimationStopped=function(self) emit('s') end}
b={OnInit=init}
expect(m[1]==c)
expect(InternalCreateBitmap(a,root)==a)
expect(InternalCreateBitmap(b,root)==b)
expect(c.GetParent(a)==root and c.GetRootFrame(a)==root)
expect(c.GetName(a)=='Bitmap')
function size(w,h)
    if w then emit('('..w..','..h..')') else emit('-') end
end
size(GetTextureDimensions('x.dds'))
size(GetTextureDimensions('x.dds',3))
size(GetTextureDimensions('x.dds',1,2))
size(GetTextureDimensions('missing.dds'))
)";
inline constexpr char controls[]=R"(
expect(m.SetNewTexture(a,'x.dds')==a)
emit(c.GetName(a))
size(a.BitmapWidth(),a.BitmapHeight())
expect(m.SetNewTexture(a,{'x.dds','missing.dds','y.dds'},border)==a)
emit(c.GetName(a))
size(a.BitmapWidth(),a.BitmapHeight())
expect(m.ShareTextures(b,a)==b)
size(b.BitmapWidth(),b.BitmapHeight())
expect(m.SetUV(a,-0.5,0.25,1.1,0.625)==a)
expect(m.UseAlphaHitTest(a,true)==a)
expect(m.SetTiled(a,tile)==a)
expect(m.Loop(a,tile)==a)
expect(m.Play(a)==a)
expect(m.Stop(a)==a)
expect(m.SetForwardPattern(a)==a and m.GetNumFrames(a)==3)
expect(m.SetBackwardPattern(a)==a)
expect(m.SetPingPongPattern(a)==a and m.GetNumFrames(a)==5)
expect(m.SetLoopPingPongPattern(a)==a and m.GetNumFrames(a)==4)
expect(m.SetFramePattern(a,{-1,2,0,1,5,1})==a)
expect(m.SetFrame(a,frame)==a)
emit('['..m.GetFrame(a)..'/'..m.GetNumFrames(a)..']')
expect(m.SetFrameRate(a,rate)==a)
expect(m.OverrideTechnique(a,'BitmapWithTechnique')==a)
expect(m.Play(a)==a)
)";
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):256;
    for (U n=0;n<count;++n) {
        Driver d;
        std::printf("%u",n);
        d.Run(start);
        char source[168];
        std::snprintf(source,sizeof(source),"border=%u tile=%s frame=%d rate=%d",
            n%4,(n&4)?"true":"false",int(n%10)-2,int(n%48)-4);
        d.Run(source);
        d.Run(controls);
        d.Trace();
        static constexpr const char* colors[]{"'red'","'FFCC3300'","'0'","'xyz'","'aaffff'","'white'"};
        std::snprintf(source,sizeof(source),"expect(m.InternalSetSolidColor(a,%s)==a) "
            "emit(c.GetName(a)) size(a.BitmapWidth(),a.BitmapHeight())",colors[n%6]);
        d.Run(source);
        d.Trace();
        std::printf(" %s\n",d.Result().c_str());
    }
    return 0;
}
} // namespace mauitest
