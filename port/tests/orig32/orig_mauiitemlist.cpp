#include "maui_frame.h"
#include "../mauiitemlist_fixture.h"

namespace mauitest {
struct Original : FrameRoot {
    U child=0;
    void Direct() {
        U table[5]{},body[0x170/4]{},p=P(body),empty=0;
        body[0x168/4]=0x13579bdf;
        Global(table,"manual");
        Check(Call(0x99d2a0,{},{p,P(table),0})==p);
        Release(table);
        Check(body[0]==0x1390094 && !body[0x3c/4] && body[0x168/4]==0x13579bdf);
        Call(0x99d570,{0,0,0,0,0,p},{P(&empty)});
        for (U k=0;k<6;++k) {
            Call(0x99d010+16*k,{p,127+k});
            Check(Word(p+0x134+k*4)==127+k);
        }
        Regs r{p};
        r.xmm0=Bits(-3.125f);
        Call(0x99d070,r);
        Check(Word(p+0x168)==r.xmm0);
        Call(0x99d660,{p,1},{2,3,4,5,6});
        for (U k=0;k<6;++k) Check(Word(p+0x134+k*4)==1+k);
        Call(0x99d100,{p,0});Call(0x99d110,{p,1});
        Check(!Byte(p+0x164) && Byte(p+0x165));
        stats32::Text rows[3]{};
        for (auto& row:rows) stats32::Init(row,"A long string remains copied");
        U vec[]{0,P(rows),P(rows+3),P(rows+3)};
        Call(0x99d6a0,{0,0,0,0,P(vec),p});
        Check(Call(0x99d080,{p})==3 && !Call(0x99d0a0,{p}));
        U item=Call(0x99d0d0,{1,0,p});
        Check(std::strcmp(reinterpret_cast<stats32::Text*>(item)->c_str(),"A long string remains copied")==0);
        Call(0x99d8e0,{0,0,0,0,p,2});
        vec[2]=P(rows+2);
        Call(0x99d6a0,{0,0,0,0,P(vec),p});
        Check(Call(0x99d0f0,{p})==2 && Call(0x99d080,{p})==2);
        Run("assert(moho.item_list_methods.AddItem(manual,'extra')==manual)");
        Check(Call(0x99d0f0,{p})==3 && Call(0x99d080,{p})==3);
        vec[2]=vec[1];
        Call(0x99d6a0,{0,0,0,0,P(vec),p});
        Check(Call(0x99d0f0,{p})==~0u && Call(0x99d0a0,{p})==1);
        for (auto& row:rows) Check(stats32::Take(row)=="A long string remains copied");
        Call(0x99d8b0,{0,0,0,0,p});
        Call(0x99d420,{},{p});
    }
    void BindChild() {
        child=Call(0x983d70,{0,RootPtr(),RootPtr()});
        Check(child && Word(child)==0x1390094);
        U ref[2]{};
        Check(Call(0x99cff0,{0,child},{P(ref)})==P(ref));
        Check(ref[0]==child && ref[1]==0x18eb8f8 && Call(0x9a0fd0,{},{P(ref)})==child);
        for (U axis:{0u,1u}) Check((Call(0x99d150,{0,child},{axis})&255)==!axis);
    }
    float Row() { return Float(CallSSE(0x99e780,{child})); }
    U Hit(float y) { return Call(0x99df60,{0,0,0,0,child},{Bits(y)}); }
    void Draw(U i) {
        Word(child+0xf8)=Style{i}.Color(3);
        U renderer[2]{};
        Call(0x99d920,{0,child},{P(renderer),i});
    }
    void Scroll(U axis,U op,float value) {
        U fn[]{0x99e450,0x99e4b0,0x99e530};
        Call(fn[op],{0,child},{axis,Bits(value)});
    }
    void Log() {
        dump=true;
        Call(0x99d4c0,{0,child});
        dump=false;
    }
    bool Event(U type,U key,int wheel,float y) {
        U ev[15]{type,0,Bits(7.f),Bits(y),U(wheel),120,key,key+7,8};
        ev[14]=14;
        int before=vm.Top();
        bool handled=Call(0x99e000,{0,child},{P(ev)})&255;
        Check(before==vm.Top());
        return handled;
    }
    void Snapshot() {
        U p=child;
        for (U k=0;k<6;++k) geometry.Word(Word(p+0x134+k*4));
        geometry.Word(Call(0x99d080,{p}));
        geometry.Word((Word(p+0x158)-Word(p+0x150))/28);
        geometry.Word(Call(0x99d0f0,{p}));
        geometry.Word(Word(p+0x160));
        geometry.Word(Byte(p+0x164)|(Byte(p+0x165)<<8));
        geometry.Word(Word(p+0x168));
        geometry.Word(Call(0x99d120,{p}));
        geometry.Word(CallSSE(0x99d130,{p},{P("AV test")}));
        geometry.Word(Call(0x99e740,{p})&255);
        U values[4]{};
        Check(Call(0x99e3d0,{0,p},{P(values),1})==P(values));
        for (U x:values) geometry.Word(x);
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace mauitest;
    PrepareFrame();
    Call(0x10867c0);
    Call(0xb661b0);
    U type=bvser32::Lookup(0x156acb0);
    Check(type==0x18eb8f8 && Word(type+8)==0x170);
    Check(Call(0x99cfb0)==type && Call(0x99cfd0)==type && Call(0x9a0de0)==type);
    Check(!std::strcmp(reinterpret_cast<char*>(Call(0x99d1e0)),"CMauiItemList"));
    U tmp[20]{};
    Check(Call(0x99d1f0,{0,P(tmp)},{0})==P(tmp) && tmp[0]==0x131f4a4);
    tmp[0]=0;
    Call(0x99d250,{0,0,0,0,P(tmp)});
    Check(tmp[0]==0x131f4a4);
    for (U fn:{0x1086980,0x10867e0,0x1086800}) Call(fn);
    for (U fn=0x1086820;fn<=0x1086970;fn+=16) Call(fn);
    U solid[2]{};
    Call(0x44d3d0,{},{P(solid),0});
    solidType=Word(solid[0]);
    Call(0x44d5f0,{P(solid)});
    int result=ListCases<Original>(argc,argv);
    Check(Call(0x9a0fb0)==0x1577e64);
    Call(0x10b9780);
    FinishFrame();
    return result;
}
