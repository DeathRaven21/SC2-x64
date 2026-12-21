#include "anipose.h"
#include "command_list.h"
#include "script_task.h"
#include "../anibind_fixture.h"

namespace anibind {
using namespace bvser32;
static U element,vectorType,indexType,ptr,poseType;
struct Vector {
    U start{},end{},cap{},storage{},items[4]{};
    U Addr() const { return P(this); }
    Vector() { Call(0x713bd0,{Addr()}); }
    ~Vector() { if (start!=storage) Call(0xefe003,{},{start}); }
    U Size() const { return Call(0x713bf0,{0,Addr()}); }
    U Capacity() const { return Call(0x714560,{0,Addr()}); }
    U At(U i) const { return Call(0x7145c0,{Addr(),0,i}); }
};

struct Original {
    Vector data;
    pose32::Pose pose;
    static void Init() {
        scripttask32::Setup();scm32::Prepare();
        for (U f:{0x1098040,0x1098090,0x1098220,0x10756e0,0x1075050,0x638f70,0x638f90,
                  0x1075660,0x1075680,0x1075780}) Call(f);
        pose32::RegisterTypes();
        Call(0xb661b0);
        element=bptest::Describe(0x154aa04,8);
        vectorType=bptest::Describe(0x154aa28,16);
        indexType=Call(0x713fa0,{0,vectorType});
        Check(indexType==vectorType+100 && element==Call(0x714540));
        Check(Call(0x715760)==0x1935208);
        ptr=bptest::Describe(0x154aa60,4);
        poseType=Lookup(0x153c60c);
        U empty[2]{};
        Call(0x711ff0,{P(empty)});
        Check(empty[0]==~0u && empty[1]==0);
        for (U f:{0x715cb0,0x715cf0,0x715d00}) {
            U ops[26]{};
            Call(f,{P(ops)});
            for (U i=18;i<=22;++i) if (ops[i]) Check(ops[i]==Word(ptr+4*i));
        }
        Pointer(false);Pointer(true);
    }
    static void Finish() {
        for (U t:{vectorType,element,ptr}) bptest::ReleaseType(t);
        U temp[26]{};
        Call(0xb5cb00,{0,P(temp)});
        temp[0]=Word(ptr);
        Call(0x715840,{0,0,0,0,P(temp)});
        Check(temp[0]==0x131f4a4);
        for (U f:{0x10aa780,0x10aa720,0x10aa690,0x10aa6c0,0x10aa5d0,0x10aa570,
                  0x10aa240,0x10aa600}) Call(f);
        pose32::UnregisterTypes();
        scripttask32::Finish();
    }
    static void Pointer(bool valid) {
        U obj[2]{};
        Call(0x70e3d0,{},{P(obj)});
        U p=valid?obj[0]:0,ref[2]{},other[2]{};
        Check(Call(0x715280,{},{P(ref),P(&p)})==P(ref));
        Check(ref[0]==P(&p) && ref[1]==ptr && Call(0x716520,{},{P(ref)})==P(&p));
        Check(Call(0x7162d0,{P(&p),0,0,0,P(other)})==P(other));
        Check(ref[0]==other[0] && ref[1]==other[1]);
        reftest::Text text;
        Call(0x715a10,{0,ptr},{P(&text),P(ref)});
        std::string value(reftest::Data(text),text.size);
        Check(valid?value.front()=='[' && value.back()==']':value=="NULL");
        U index=ptr+100;
        Check(Call(0x715b90,{0,ptr})==index && Call(0x715ba0,{0,ptr})==index);
        Check(Call(0x715bb0,{0,index},{P(&p)})==U(valid));
        U target[2]{};
        Call(0x715bc0,{0,index},{P(target),P(&p),0});
        Check(target[0]==p && target[1]==(valid?obj[1]:Lookup(0x1549db8)));
        U source[]{p,target[1],0,0,1},slot=~0u;
        Call(0x715c00,{0,index},{P(&slot),P(source)});
        Check(slot==p);
        U temp[2]{};
        Check(Call(0x715d10,{},{P(temp)})==P(temp) && temp[0] && temp[1]==ptr);
        Call(0x715ce0,{},{temp[0]});
        Check(Call(0x715d50,{},{P(temp),P(ref)})==P(temp) && Word(temp[0])==p && temp[1]==ptr);
        Call(0x715ce0,{},{temp[0]});
        slot=obj[0];
        Check(Call(0x715de0,{},{P(temp),P(&slot)})==P(temp) && temp[0]==P(&slot) && slot==obj[0]);
        Check(Call(0x715e10,{},{P(temp),P(&slot),P(ref)})==P(temp) && temp[0]==P(&slot) && slot==p);
        Check(Call(0x715e10,{},{P(temp),0,P(ref)})==P(temp) && !temp[0] && temp[1]==ptr);
        Call(0x70e450,{},{obj[0]});
    }
    void Populate(const Sample& s) {
        U v=data.Addr();
        Call(0x713fc0,{0,indexType},{v,s.n});
        Check(Call(0x713fb0,{0,indexType},{v})==s.n);
        for (U j=0;j<s.n;++j) {
            U ref[2]{},alias[2]{};
            Call(0x713ff0,{0,indexType},{P(ref),v,j});
            Check(ref[0]==data.At(j) && ref[1]==element);
            Check(Call(0x714c10,{ref[0],0,0,0,P(alias)})==P(alias));
            Check(alias[0]==ref[0] && alias[1]==element);
            Check(Word(ref[0])==~0u && !Word(ref[0]+4));
            *reinterpret_cast<Value*>(ref[0])=s.At(j);
        }
        bptest::Lexical(vectorType,v);
        if (s.k&4) Call(0x714570,{v,s.n+7});
        U i=s.n?(s.seed>>9)%s.n:0;
        Value fill[3]{{-1,4,-2},{123,2,-12},{234,0,35}};
        Call(0x714110,{v},{data.At(i),P(fill),P(fill+3)});
        Call(0x714590,{data.At(i),data.At(i+2),0,0,0,v});
        Call(0x713c00,{v,0,P(fill+1)});
        Emit(data.Size());Emit(data.Capacity());
    }
    void Save(FILE* f,const Sample& s) {
        Writer a(f);
        cmdlist32::Bind(a,false,pose.p,poseType);
        if (s.k&1) a.Write(vectorType,&data);
        else Call(0x714460,{},{P(&a),data.Addr(),1,0});
        auto x=data.At(s.k%data.Size());
        if (s.k&2) Call(0x712f80,{},{P(&a),x,s.k%4,0});
        else Call(0x714930,{P(&a),0,0,0,x},{s.k%4});
        if (s.k&1) Call(0x714ce0,{0,0,0,0,0,P(&a)},{x,0});
        else Call(0x714e50,{},{P(&a),x,0});
        Call(s.k&2?0x712040:0x7154c0,{0,s.k&2?P(&a):x+4,x+4,0,P(&a)});
        U ref[]{pose.p,poseType},empty[2]{};
        Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),1,P(empty)});
        auto* value=reinterpret_cast<Value*>(x);
        Call(Slot(P(&a),9),{0,P(&a)},{U(value->index)});
        Call(Slot(P(&a),10),{0,P(&a)},{value->flags});
        Call(Slot(P(&a),11),{0,P(&a)},{U(value->extra)});
    }
    void Load(FILE* f,const Sample& s) {
        Reader a(f);
        cmdlist32::Bind(a,true,pose.p,poseType);
        Vector got;
        if (s.k&2) Call(0x713fc0,{0,indexType},{got.Addr(),24});
        if (s.k&1) a.Read(vectorType,&got);
        else Call(0x714390,{},{P(&a),got.Addr(),1,0});
        Check(got.Size()==data.Size() && !std::memcmp(reinterpret_cast<void*>(got.start),
                                                       reinterpret_cast<void*>(data.start),8*data.Size()));
        Emit(got.Capacity());
        auto* v=reinterpret_cast<Value*>(data.At(s.k%data.Size()));
        Value x{},y{},z{};
        Call(0x712f60,{},{P(&a),P(&x),s.k%4,0});
        if (s.k&1) Call(0x714ca0,{P(&a)},{P(&y),0});
        else Call(0x714e20,{0,0,0,0,P(&a)},{P(&y),0});
        unsigned short flags{};
        Call(0x712030,{0,P(&a),P(&flags)});
        Call(0x7148b0,{P(&z),0,0,0,P(&a)},{1});
        Check(flags==v->flags && !std::memcmp(&x,v,8) && !std::memcmp(&y,v,8) && !std::memcmp(&z,v,8));
    }
};
} // namespace anibind
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return anibind::Run<anibind::Original>(argc,argv,"anibind32.tmp");
}
