#pragma once
#include "maui_host.h"

namespace mauitest {
inline constexpr char setup[]=R"(
m=moho.bitmap_methods
c=moho.control_methods
w=moho.wheelselector_methods
function expect(x) emit(x and '1' or '0') end
function trace()
    emit('['..w.GetCurrentSelectionIndex(a)..','..w.GetSelectionAngle(a)..','..
        w.GetDefaultOffsetAngle(a)..','..w.GetNumberOfSelections(a)..']')
end
a={
    OnInit=function(self) emit('i') end,
    OnDestroy=function(self) emit('d') end,
    HandleEvent=function(self,e) emit('E') return consumed end,
    HasSelectableItems=function(self) emit('H') return enabled end,
    IsSelectableItem=function(self,n)
        emit('?'..n)
        return n==0 or n==1 or n%stride==0
    end,
    OnSelectionChanged=function(self,new,old)
        emit('!'..(new or '-')..','..(old or '-')) trace()
    end,
    OnFrame=function(self,delta) emit('f') end,
    OnHide=function(self,hidden) emit(hidden and 'h' or 's') end,
}
expect(w[1]==m)
expect(not pcall(w.GetSelectionAngle,{}))
expect(not pcall(w.SetRadius,root,1))
expect(InternalCreateWheelSelector(a,root)==a)
expect(c.GetParent(a)==root and c.GetRootFrame(a)==root)
emit(c.GetName(a))
trace()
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
enabled=true
box(a,x,y,width,height,4)
c.SetAlpha(a,opacity)
expect(w.SelectAnalogControl(a,axis)==a)
emit(c.GetName(a))
expect(w.SelectAnalogControl(a,other)==a)
emit(c.GetName(a))
expect(w.SetNumberOfSelections(a,other)==a)
emit(c.GetName(a))
trace()
expect(w.SetNumberOfSelections(a,count+.75)==a)
emit(c.GetName(a))
expect(w.SetRadius(a,radius)==a)
expect(w.SetDefaultOffsetAngle(a,angle)==a)
expect(w.RethinkSelection(a)==a)
if texture>0 then expect(w.SetUnderlayTexture(a,'x.dds')==a) end
if texture==2 then expect(w.SetUnderlayTexture(a,'missing.dds')==a) end
if texture==3 then expect(w.SetUnderlayTexture(a,123,3)==a) end
if texture==4 then expect(w.SetUnderlayTexture(a,false,2)==a) end
if bitmap then m.SetNewTexture(a,{'a.dds','b.dds'},1) end
if dynamic then
    lazy(a.Top,'T') lazy(a.Left,'L')
    lazy(a.Width,'W') lazy(a.Height,'H')
end
for _,i in ipairs({0,1,count-1,count,-2,2.75}) do
    local px,py=w.GetIconPosition(a,i,count)
    emit('('..px..','..py..')')
end
trace()
)";
inline void Trace(U axis,U active,U offset,U angle,U display,U input,U count,U selected,U index,
                  U elapsed,U hidden,U frame) {
    std::printf(" %u%u:%08x/%08x/%08x/%08x %u,%u,%u %08x:%u%u",
                axis,active,offset,angle,display,input,count,selected,index,elapsed,hidden,frame);
}
inline void Bound(U w,U h) { std::printf(" bind(%u,%u)",w,h); }
struct Event {
    U type,axis;
    std::int16_t x,y,a,b;
};

template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Driver d;
        std::printf("%u",i);
        d.Run(setup);
        d.Start();
        d.Read(i);
        const char* values[]{"-5.5","2147483648","4294967296","true","nil","'3.25'","1e30"};
        char script[512];
        U axis=1+i%2,count=2+i%15;
        std::snprintf(script,sizeof(script),
            "axis=%u count=%u stride=%u angle=%d/3 radius=%d/2 other=%s "
            "x=%d/4 y=%d/4 width=%d/2 height=%d/4 opacity=%u/8 texture=%u bitmap=%s dynamic=%s",
            axis,count,1+(i/3)%5,int((i*191)%2701)-1350,int(i%101)-8,values[i%7],
            int(i%27)-13,int(i%31)-15,int(i%97)-19,int(i%89)-13,i%9,i%5,
            i%4==1?"true":"false",i%7==2?"true":"false");
        d.Run(script);
        d.Run(update);
        for (U j:{0u,1u,count-1,count,~0u}) d.Position(j,count);
        d.Position(i+1,0x80000001u);
        auto send=[&](U type,U control,int x,int y,int a,int b) {
            Event event{type,control,std::int16_t(x),std::int16_t(y),std::int16_t(a),std::int16_t(b)};
            std::printf(" %d",int(d.Send(event)));
            d.Read(i);
        };
        send(12,3-axis,1,0,100,200);
        send(1,axis,1,0,100,200);
        d.Run("consumed=true");
        send(12,axis,0,1,100,200);
        d.Run("consumed=false");
        send(12,axis,1,0,int(i*4119),int(i*65733));
        d.Run("trace()");
        send(12,axis,0,-1,int(i*9923+11),int(i*37+301));
        d.Draw(i);
        for (float delta:{1.f/60,.001f,.025f,.25f,.016f,.25f}) {
            d.Frame(delta);
            d.Read(i);
        }
        d.Run("expect(w.RethinkSelection(a)==a) trace()");
        if (i%3==0) d.Run("enabled=false w.RethinkSelection(a) enabled=true");
        else if (i%3==1) d.Run("w.SetNumberOfSelections(a,count) trace()");
        send(12,axis,0,0,0,1);
        send(12,axis,1,0,-32768,0);
        if (!(i%4)) {
            d.Run("w.SetDefaultOffsetAngle(a,90) w.SetNumberOfSelections(a,8) stride=3");
            for (int y:{0,-32768,32767}) send(12,axis,-1,y,-32768,y);
        }
        d.Hide(true);
        d.Hide(false);
        d.Read(i);
        d.End();
        d.Run("expect(not pcall(w.GetCurrentSelectionIndex,a))");
        std::printf(" %s\n",d.Result().c_str());
    }
    return 0;
}
} // namespace mauitest
