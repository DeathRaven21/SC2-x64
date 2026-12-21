#include "scr_window.h"
#include "../emitterpreview_fixture.h"

namespace emitterpreview {
using scrwx::W;
using scrwx::Fn;
using scrwx::String;

struct Panel {
    U panel[0x150/4]{},curve[0x1a8/4]{};
    Key key{};
    U fields[5][2]{};
    void Init(U i,U vt) {
        panel[0x134/4]=P(curve);
        for (U j=0;j<5;++j) {
            fields[j][0]=vt;fields[j][1]=0x26e+j;
            panel[0x138/4+j]=P(fields[j]);
        }
        curve[0]=vt;curve[1]=i;
        curve[0x130/4]=P(&key);
        curve[0x13c/4]=curve[0x144/4]=Bits(2.f*i);
        curve[0x140/4]=Bits(1);
        curve[0x148/4]=curve[0x154/4]=P(&key);
        curve[0x14c/4]=curve[0x150/4]=P(&key+1);
        curve[0x17c/4]=Bits(-2);curve[0x180/4]=Bits(1);curve[0x184/4]=Bits(3);
        key={.5f,2.f*i,.03125f};
    }
};
struct Driver {
    static inline Driver* instance;
    static inline U managerMethods[17]{},methods[18]{},vt[140]{},sliderMethods[140]{},playMethods[140]{};
    Trial& t;
    U data[0x260/4]{},self=P(data);
    U sim[0xb70/4]{},manager=P(managerMethods),effect[8]{P(methods)},unit[0x1000/4]{};
    U fields[6][2]{},choice[0x138/4]{},slider=P(sliderMethods),play=P(playMethods);
    U children[4]{};
    Panel panels[4];

    static U __thiscall Create(U,float x,float y,float z,const char* name,int army,bool flag) {
        float point[]{x,y,z};
        return instance->t.Create(name,army,flag,0,point)?P(instance->effect):0;
    }
    static U __thiscall Attach(U,U entity,int bone,const char* name,int army,bool flag) {
        Check(entity==P(instance->unit)+8);
        return instance->t.Create(name,army,flag,bone,nullptr)?P(instance->effect):0;
    }
    static void __thiscall Put(U,U i,float value) {
        Parameter(i,value);
        if (i==3) instance->t.tick=value;
    }
    static float __thiscall Get(U,U i) { return instance->t.Get(i); }
    static void __thiscall SetTexture(U,U i,const char* value) { Texture(i,value); }
    static void __thiscall SetCurve(U,U i,U c) {
        U begin=W(c+0x10),end=W(c+0x14);
        Curve(i,(end-begin)/12,floats::FromBits(W(c+8)));
        for (U p=begin;p<end;p+=12) Show(*reinterpret_cast<Key*>(p));
    }
    static String* __thiscall GetText(U control,String* out) {
        out->text=scrwx::Keep(instance->t.Number(W(control+4)));
        return out;
    }
    static void __thiscall SetText(U control,String* value) { Field(W(control+4),value->text); }
    static int __thiscall Selection(U) { return instance->t.Blend(); }
    static bool __thiscall Menu(U menu,int id) { return instance->t.Option(menu,id); }
    static bool __thiscall Checked(U) { return instance->t.Play(); }
    static int __thiscall GetSlider(U) { return instance->t.Scroll(); }
    static void __thiscall PutSlider(U,int tick) { Slider(tick); }
    static void __thiscall SetRange(U,int low,int high) { Range(low,high); }
    static void __thiscall Refresh(U object,U erase,U rect) {
        Check(erase && !rect);
        Refreshed(W(object+4));
    }
    __attribute__((regparm(1))) static U AllocationSize(void* p) { return _msize(p); }
    static void Setup() {
        HookJump(0xbbc9d0,Fn(AllocationSize));
        HookJump(0xcf6d50,Fn(Menu));
        managerMethods[2]=P(Fn(Create));
        managerMethods[3]=P(Fn(Attach));
        methods[0x10/4]=P(Fn(SetTexture));
        methods[0x1c/4]=P(Fn(Get));
        methods[0x30/4]=P(Fn(Put));
        methods[0x38/4]=P(Fn(SetCurve));
        vt[0x20/4]=P(Fn(Selection));
        vt[0xf0/4]=P(Fn(Refresh));
        vt[0x218/4]=P(Fn(GetText));
        vt[0x21c/4]=P(Fn(SetText));
        playMethods[0x21c/4]=P(Fn(Checked));
        sliderMethods[0x218/4]=P(Fn(GetSlider));
        sliderMethods[0x21c/4]=P(Fn(PutSlider));
        sliderMethods[0x220/4]=P(Fn(SetRange));
    }
    static void Finish() {}
    explicit Driver(Trial& value) : t(value) {
        instance=this;
        scrwx::storage.clear();
        W(self+0x17c)=P(sim);
        sim[0x8c8/4]=P(&manager);
        std::memcpy(data+0x180/4,t.position,sizeof t.position);
        if (t.attached) W(self+0x204)=P(unit)+4;
        stats32::Init(*reinterpret_cast<stats32::Text*>(self+0x20c),t.bone);
        stats32::Init(*reinterpret_cast<stats32::Text*>(self+0x228),t.blueprint);
        if (t.active) Call(0x74d1a0,{self+0x1fc,P(effect)});
        W(self+0x1e8)=U(t.paused);
        double repeat=1;
        std::memcpy(data+0x1e0/4,&repeat,8);
        U n=0;
        for (U id:{0x18c,0x190,0x1a0,0x1a4,0x1a8,0x1ac}) {
            fields[n][0]=P(vt);fields[n][1]=id;
            W(self+id)=P(fields[n++]);
        }
        if (t.k%17==6) W(self+0x190)=0;
        W(self+0x1b0)=P(&play);W(self+0x1b4)=P(&slider);
        choice[0x130/4]=P(vt);W(self+0x1b8)=P(choice);
        W(self+0x24c)=0x24c;W(self+0x250)=0x250;
        for (U i=0;i<3;++i) data[0x1cc/4+i]=P(scrwx::Keep(t.textures[i]));
        for (U i=0;i<t.panels;++i) {
            panels[i].Init(i,P(vt));children[i]=P(panels[i].panel);
        }
        W(self+0x1f0)=P(children);
        W(self+0x1f4)=W(self+0x1f8)=P(children+t.panels);
    }
    ~Driver() {
        Expire();
        Call(0x4034a0,{0,self+0x20c});Call(0x4034a0,{0,self+0x228});
    }
    void Apply(bool update) {
        if (update) Call(0x74a350,{0,self},{0});
        else Call(0x749120,{},{self});
        double repeat;
        std::memcpy(&repeat,data+0x1e0/4,8);
        State(repeat,W(self+0x1fc)!=0);
    }
    void Play() { Call(0x74a3b0,{0,self},{0}); }
    void Scroll() { Call(0x74a420,{0,self},{0}); }
    void Tick() { Call(0x74a470,{0,self},{0}); }
    void Expire() { Call(0x74d1a0,{self+0x1fc,0}); }
};
} // namespace emitterpreview
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return emitterpreview::Cases<emitterpreview::Driver>(argc,argv);
}
