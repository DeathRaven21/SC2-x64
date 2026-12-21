#include "unit_runtime.h"
#include "anipose.h"
#include "../transport_fixture.h"

namespace transport {
using bvser32::Word;
using stats32::Text;
template<class T> using Vec=stats32::Vector<T>;
struct Rules {
    U* vt;
    U methods[51]{},category[8][8]{},bits[8]{};
    static U __thiscall Lookup(Rules* r,const char* name) { return P(r->category[Key(name)]); }
    Rules():vt(methods) {
        methods[50]=P(reinterpret_cast<void*>(Lookup));
        for (U i=0;i<8;++i) {
            category[i][4]=P(&bits[i]);category[i][5]=category[i][4]+4;
        }
    }
};
static Text TextOf(const char* name) {
    Text value{};
    value.size=U(std::strlen(name));value.capacity=std::max(15u,value.size);
    if (value.size>15) value.heap=const_cast<char*>(name);
    else std::memcpy(value.small,name,value.size+1);
    return value;
}
struct Group { Text name;Vec<Text> bones; };
static void Bones(U p) {
    U last=Word(p+8);
    Show((last-Word(p+4))/20);
    for (U b=Word(p+4);b!=last;b+=20) {
        for (U i=0;i<16;i+=4) Show(Word(b+i));
        Show(Word(b+16)&255);
    }
}
struct Original {
    Rules rules;
    scm32::Resource mesh;
    U raw[0xb70/4]{},db[0x50/4]{},s=P(raw),head=P(db)+0x18;
    Original() {
        scm32::Prepare();
        Call(0x1098220);
        Check(mesh.Load("cargo.scm"));
        Word(s+0x8cc)=P(&rules);Word(s+0x9cc)=P(db);
        Word(head)=Word(head+4)=head;
    }
    ~Original() { mesh.Drop(); }
    void Test(const Trial& t) {
        pose32::Pose pose(mesh,.75f);
        U actor[6]{pose.p};
        unit32::Unit units[children+1];
        unit32::Entity prop;
        U u=units[0].Obj(),bp[children+1][0x940/4]{},b=P(bp[0]),links[children+2]{};
        for (U j=0;j<8;++j) rules.bits[j]=t.masks[j]<<9;
        for (U i=0;i<=children;++i) {
            U a=units[i].Obj(),p=P(bp[i]);
            Word(a+0x1ac)=s;Word(a+0x19c)=p;
            Word(p)=0x135aef0;Word(p+0x5c)=9+i;
            if (i) {
                U index=i-1;
                auto& d=t.data[index];
                Word(a+0x198)=t.id[index];links[index]=a+8;
                Word(a+0x758)=t.motion>>index&1;
                Word(a+0x9ac)=(t.air>>index&1)<<24;
                Word(a+0x318)=(t.skip>>index&1)<<31;
                Word(p+0x800)=t.classes>>index&1;
                Word(p+0x7f4)=floats::Bits(d.time);Word(p+0x7f8)=U(d.size);
                *reinterpret_cast<Text*>(p+0x804)=TextOf(types[d.type]);
            }
        }
        links[children]=prop.Obj();links[children+1]=links[1];
        Word(u+0x1e8)=P(links);Word(u+0x1ec)=P(links+children+2);
        Word(u+0x82c)=t.actor?P(actor):0;Word(u+0x198)=1;
        Word(b+0x7fc)=U(t.first);
        Text names[]{TextOf("joint_1"),TextOf("joint_3"),TextOf("unknown")};
        Group sets[]{
            {TextOf(types[0]),{0,names,names+1,names+1}},
            {TextOf(types[1]),{0,names,names+3,names+3}},
            {TextOf(types[3]),{}},
            {TextOf(types[0]),{0,names+1,names+2,names+2}}};
        *reinterpret_cast<Vec<Text>*>(b+0x83c)={0,names,names+3,names+3};
        *reinterpret_cast<Vec<Text>*>(b+0x84c)={0,names+2,names+3,names+3};
        *reinterpret_cast<Vec<Group>*>(b+0x85c)={0,sets,sets+4,sets+4};
        U p=Call(0x6a7240,{},{u});
        Check(Word(p)==0x1368974 && Word(p+12)==u);
        Word(u+0x864)=p;
        U last=head;
        for (U off:{0xe8,0x38,0x60,0x88}) {
            Check(Word(last+4)==p+off && Word(p+off)==last);last=p+off;
        }
        Check(Word(last+4)==head);
        for (U f:{0x6a4520,0x6a4530,0x6a4540}) Show(Call(f,{0,p})&255);
        Show(Word(p+0x130));
        Bones(p+0x134);Bones(p+0x144);
        Show(Word(u+0x734));Show(Call(0x6a6700,{0,p}));
        Call(0x6a6710,{0,p},{U(t.capacity)});
        Word(p+0x2c)=U(t.used);Word(p+0x30)=U(t.reserved);Word(p+0x24)=floats::Bits(-1.f);
        Show(Word(u+0x734));Show(Call(0x6a66f0,{0,p}));
        U temp[2]{},attached[4]{1};
        for (U i=0;i<children;++i) {
            U child=units[i+1].Obj();
            if (t.stored>>i&1) Call(0x630920,{p+0x60},{P(temp),child});
            Call(0x630920,{p+0x88},{P(temp),child});
        }
        Call(0x6a6670,{0,p});
        Show(Call(0x6a66f0,{0,p}));Show(Word(p+0x24));Show(Word(p+0x94)==Word(p+0x90));
        if (t.occupied) { Word(p+0xb4)=P(attached);Word(p+0xb8)=P(attached+4); }
        Show(Call(0x6a4d90,{0,p},{0})&255);
        for (U i=0;i<children;++i) {
            U child=units[i+1].Obj();
            Show(Call(0x6a66c0,{0,p},{child})&255);
            Show(Call(0x6a5190,{0,p},{P(bp[i+1])})&255);
            Show(Call(0x6a4d90,{0,p},{child})&255);
        }
        Word(p+0xb4)=Word(p+0xb8)=0;
        for (U flag:{0,1}) {
            U out[10]{};
            Check(Call(0x6a4550,{0,p},{P(out),flag})==P(out));
            Show((out[3]-out[2])/4);
            for (U q=out[2];q!=out[3];q+=4) Show(Word(Word(q)+0x190));
            Check(out[2]==P(out+6));
        }
        U request[10]{},starts[4]{};
        request[2]=P(starts);request[3]=P(starts)+(t.single?4:16);
        Word(u+0xa0)=floats::Bits(.8f);Word(u+0xa8)=floats::Bits(.6f);
        Word(u+0xb4)=floats::Bits(-2.5f);Word(p+0x1c)=t.mode;
        for (U i=0;i<children;++i) {
            U child=units[i+1].Obj(),blue=P(bp[i+1]);
            starts[i]=child+8;
            Word(child+0x82c)=P(actor);Word(child+0xa0)=Word(child+0xa4)=Word(child+0xa8)=Word(child+0xac)=floats::Bits(.5f);
            Word(blue+0xdc)=0x00000201+i;
            Word(blue+0x2d4)=(t.air>>i&1)<<16;
            *reinterpret_cast<Text*>(blue+0x820)=TextOf(i&1?"joint_1":"");
            Show(Call(0x6a5290,{0,p},{child,U(t.preferred[i])})&255);
            Show(Call(0x6a5290,{0,p},{child,U(t.preferred[i])})&255);
            if (t.motion>>i&1) {
                Word(child+0x77c)=u+4;Word(child+0x780)=Word(u+4);Word(u+4)=child+0x77c;
            }
        }
        for (U i=0;i<23 && t.actor;++i) {
            U j=i%children,child=units[j+1].Obj(),out[7]{};
            Show(Call(0x6a6460,{0,p},{P(bp[j+1])})&255);
            Show(Call(0x6a64b0,{0,p},{child,P(out),P(out+3),P(out+6)}));
            for (U x:out) Show(x);
            if (i%3==0) for (U k=0;k<2;++k) Call(0x6a6620,{0,p},{child});
            Show(Word(p+0x30));Show(Word(p+0x20));Show(Word(p+0x28));
        }
        Call(0x6a46b0,{0,p},{P(request),floats::Bits(t.point[0]),floats::Bits(t.point[1])});
        for (U off=0xc0;off<0xe4;off+=4) Show(Word(p+off));
        for (U off=0x11c;off<0x128;off+=4) Show(Word(p+off));
        for (U i=0;i<children;++i) {
            U child=units[i+1].Obj(),out[3]{};
            Show(Call(0x6a5d10,{0,p},{child}));
            if (t.actor) {
                Call(0x6a5d30,{0,p},{P(out),child});
                for (U x:out) Show(x);
                U target[7]{};
                Call(0x6a5e40,{0,p},{P(target),child});
                for (U x:target) Show(x);
                Call(0x6a5eb0,{0,p},{P(out),child});
                for (U x:out) Show(x);
                for (U f:{0x6a5bc0,0x6a4bb0}) {
                    Call(f,{0,p},{P(out),child});Show(out[0]);
                }
            }
            if (t.skip>>i&1) Word(child+0x18c)=0x100;
        }
        Show(Call(0x6a4ab0,{0,p}));
        for (U pass:{0,1}) {
            if (pass) Call(0x6a49e0,{0,p});
            Show((Word(p+0xb8)-Word(p+0xb4))/16);
            for (U r=Word(p+0xb4);r!=Word(p+0xb8);r+=16) {
                Show(Word(r));Show(Word(r+4));Show(Word(Word(r+8)+0x194));
            }
        }
        for (U i=1;i<=children;++i) Word(units[i].Obj()+0x18c)=0x100;
        Call(0x6a6cd0,{0,p},{1});
        Check(Word(head)==head && Word(head+4)==head);
    }
};
} // namespace transport
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return transport::Run<transport::Original>(argc,argv);
}
