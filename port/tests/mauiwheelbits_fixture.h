#pragma once
#include "maui_host.h"

namespace mauitest {
inline constexpr char setup[]=R"(
m=moho.bitmap_methods
c=moho.control_methods
w=moho.wheelbits_methods
function expect(x) emit(x and '1' or '0') end
a={OnInit=function(self) emit('i') end,OnDestroy=function(self) emit('d') end}
expect(w[1]==m)
expect(not pcall(w.AddColorLayer,{}))
expect(not pcall(w.SetColor,root,'ffffff'))
expect(InternalCreateWheelBits(a,root)==a)
expect(c.GetParent(a)==root and c.GetRootFrame(a)==root)
emit(c.GetName(a))
function lazy(t,k)
    local x=t[1]
    local n=0
    t[1]=nil
    setmetatable(t,{__call=function()
        emit(k)
        n=n+1
        return x+n/8
    end})
end
)";
inline constexpr char update[]=R"(
box(a,x,y,width,height,4)
if dynamic then
    lazy(a.Top,'T') lazy(a.Left,'L') lazy(a.Right,'R') lazy(a.Bottom,'B')
    lazy(a.Width,'W') lazy(a.Height,'H')
end
if texture>0 then
    expect(w.SetTextureSheet(a,'first.dds')==a)
    emit('['..a.BitmapWidth()..','..a.BitmapHeight()..']')
end
if texture>1 then
    expect(w.SetTextureSheet(a,123)==a)
    emit('['..a.BitmapWidth()..','..a.BitmapHeight()..']')
end
expect(w.AddLayer(a,order,u,v,1-u,1-v,alpha)==a)
expect(w.SetColor(a,color)==a)
expect(w.AddColorLayer(a,order+1,v,u,u-v,v-u)==a)
expect(w.AddLayer(a,other,u+v,nil,v,u,alpha)==a)
if extra then
    expect(w.AddColorLayer(a,-1,1,2,3,4)==a)
    expect(w.AddLayer(a)==a)
end
)";
inline constexpr char rotate[]=R"(
for i=1,extra and 5 or 3 do
    expect(w.SetLayerRotation(a,i+.25,rotation*i)==a)
end
expect(w.SetLayerRotation(a,.75,rotation)==a)
)";
// The original AddLayer temporaries leave the rotation word uninitialized.
// Check its exact contribution in this process, then compare all coordinates
// again with explicit rotations. The old vertices are never recomputed.
inline U initialZ[5];
inline void Trace(U index,U color,U sheet,U nl,U cl,U nv,U cv,U ni,U ci,
                  const void* layers,const void* vertices,const std::uint16_t* indices) {
    std::printf(" %d:%08x:%u %u/%u %u/%u %u/%u",int(index),color,sheet,nl,cl,nv,cv,ni,ci);
    auto raw=[](const void* p,U bytes) {
        for (U i=0;i<bytes;i+=4) {
            U value;
            std::memcpy(&value,static_cast<const char*>(p)+i,4);
            std::printf(" %08x",value);
        }
    };
    auto* l=static_cast<const char*>(layers);
    auto* v=static_cast<const char*>(vertices);
    Check(nl<=5 && (nv==nl*4 || nv==nl*8) && ni==nv/4*6);
    const bool added=nv==nl*4;
    for (U j=0;j<nl;++j) {
        const char* row=l+28*j;
        raw(row,added?24:28);
        if (added) {
            int order;
            float rotation;
            std::memcpy(&order,row,4);
            std::memcpy(&rotation,row+24,4);
            initialZ[j]=Bits(rotation*.1f+float(order));
        }
    }
    for (U j=0;j<nv;++j) {
        auto* row=v+32*j;
        if (j<4*nl) {
            U z;
            std::memcpy(&z,row+8,4);
            Check(z==initialZ[j/4]);
            raw(row,8);
            raw(row+12,20);
        } else raw(row,32);
    }
    for (U i=0;i<ni;++i) std::printf("%04x",indices[i]);
}
inline void Wrapped(U nv,U ni,const std::uint16_t* data) {
    Check(nv==(16384+1)*4 && ni==(16384+1)*6);
    for (U j=ni-12;j<ni;++j) std::printf(" %04x",data[j]);
}
inline bool Load(const char* name,bool watcher,bool fallback) {
    Check(!watcher && fallback);
    std::printf(" load(%s)",name);
    return !std::strcmp(name,"123");
}

template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        Driver d;
        std::printf("%u",i);
        d.Run(setup);
        d.Start();
        d.Draw();
        static const char* color[]={"'ff102030'","'80ffbb44'","'red'","'ff2222'","'oops'","nil","true","123456"};
        static const char* other[]={"-5.5","2147483648","4294967296","true","nil","'3.25'","1e30"};
        char script[512];
        std::snprintf(script,sizeof(script),
            "order=%d/8 alpha=%d/7 u=%d/9 v=%d/11 rotation=%d/3 color=%s other=%s "
            "x=%d/4 y=%d/4 width=%d/2 height=%d/4 texture=%u extra=%s dynamic=%s",
            int(i%57)-21,int(i%19)-5,int(i%17)-3,int(i%21)-5,int((i*47)%3600)-1800,
            color[i%8],other[i%7],int(i%27)-13,int(i%31)-15,int(i%97)-19,int(i%89)-13,i%3,
            i%4==1?"true":"false",i%5==2?"true":"false");
        d.Run(script);
        d.Read(i);
        d.Run(update);
        d.Read(i);
        d.Draw();
        d.Run(rotate);
        d.Add();
        d.Read(i);
        d.Draw();
        if (!i) d.Wrap();
        d.End();
        d.Run("expect(not pcall(w.SetColor,a,'ffffff'))");
        std::printf(" %s\n",d.Result().c_str());
    }
    return 0;
}
} // namespace mauitest
