#include "bvser.h"
#include "script_state.h"
#include "taskcounts.h"
#include "../userdecal_fixture.h"

namespace userdecal {
using bvser32::Word;
using bvser32::Slot;
static U wrapper,current;
static int __cdecl Read(U) {
    U argument[5]{};
    Call(0x46f450,{0,P(argument)},{wrapper,1});
    current=Call(0xa76a40,{0,0,0,0,0,P(argument)},{wrapper});
    Call(0x41f710,{0,P(argument)});
    return 0;
}
struct Camera {
    U slots[8]{},vt=P(slots);
    Camera() {
        slots[1]=P(reinterpret_cast<void*>(&Name));
        slots[7]=P(reinterpret_cast<void*>(&Screen));
    }
    static const char* __thiscall Name(void*) { return "WorldCamera"; }
    static U __thiscall Screen(void*,Point* out,float* p,U ground) {
        Check((ground&255)==1);
        *out=Project(p[0],p[1]);
        return P(out);
    }
};
struct Original {
    script32::State vm;
    Camera camera;
    U registry=P(&camera.vt);
    U read[7]{0x133b3ac,P("read"),P(""),P(""),0,P(reinterpret_cast<void*>(&Read))};
    Original() {
        wrapper=P(vm.wrapper);
        U group=Call(0x9c12a0);
        Word(group+4)=P(&registry);
        Word(group+8)=Word(group+12)=P(&registry)+4;
        Word(0x18ca63c)=P(&registry);
        for (U form=Word(0x1528298);form;form=Word(form+16))
            Call(Slot(form,0),{0,form},{wrapper});
        Call(0x501450,{0,P(read)},{wrapper});
        Call(0x426690,{},{vm.Get(),U(vm.Top())});
        U meta[5]{},cached[5]{};
        Check(Call(0xa769b0,{0,0x1577f04},{P(meta),wrapper})==P(meta));
        Check(Call(0x500cb0,{0,0,0,0,wrapper},{0x1577f04,P(cached)})==P(cached));
        Check(meta[1]==5 && cached[1]==5 && meta[2]!=cached[2] && meta[2] && !vm.Top());
        Check(!vm.Run("local m=moho.userDecal_methods; assert(m.__index==m and type(m.__gc)=='function')"));
        Call(0x41f710,{0,P(meta)});
        Call(0x41f710,{0,P(cached)});
        // Use private vector buffers so the registered type remains live.
        U descriptor[25]{};
        descriptor[0]=Word(0x18f03b8);
        for (U i:{11u,15u}) {
            descriptor[i]=Call(0xefe00e,{},{12});
            descriptor[i+1]=descriptor[i+2]=descriptor[i]+12;
        }
        Check(Slot(P(descriptor),2)==0xa75f00);
        Check(Call(0xa75f00,{0,P(descriptor)},{0})==P(descriptor) && descriptor[0]==0x131f4a4);
        for (U i:{11u,12u,13u,15u,16u,17u}) Check(!descriptor[i]);
    }
    ~Original() {
        Word(0x193477c)=Word(0x1934780)=Word(0x1934784)=0;
        Word(0x18ca63c)=0;
    }
    void Run(const char* code) {
        if (vm.Run(code)) {
            std::fprintf(stderr,"%s => %s\n",code,reinterpret_cast<char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
            std::abort();
        }
        Check(!vm.Top());
    }
    void CheckType() {
        Run("read(t)");
        Check(current && Word(current+0x34)==registry);
        U ref[2]{};
        Check(Call(Slot(current,0),{0,current})==0x18f03b8);
        Call(Slot(current,1),{0,current},{P(ref)});
        Check(ref[0]==current && ref[1]==Call(0xa75de0) && Call(0xa76990)==ref[1]);
        Check(Word(ref[1]+8)==0x50);
        Check(!std::strcmp(reinterpret_cast<const char*>(Call(Slot(ref[1],3),{0,ref[1]})),"ScriptedDecal"));
    }
    void State() {
        Trace(*reinterpret_cast<Point*>(current+0x38),*reinterpret_cast<Point*>(current+0x44));
    }
    void Direct() {
        Point v{3.75f,7,9};
        Call(0xa75c90,{P(&v),0,0,0,0,current});
        State();
        Call(0xa75d60,{P(&v),0,0,0,0,current});
        State();
        Call(0xa75cf0,{0,0,P(&v),0,0,current});
        Call(0xa75dd0);
        State();
    }
    void Done() { current=0; }
};
} // namespace userdecal

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    taskcounts32::Prepare();
    bvser32::Redirect();
    for (auto fn:{0xb5ec70,0xb5edb0,0x1066240,0x10662a0,0x10662b0,0x1066630,
                 0x108cd90,0x108cdb0,0x108cdd0,0x108cde0,0x108cdf0,0x108ce00,
                 0x108ce10,0x108ce20}) Call(fn);
    userdecal::Run<userdecal::Original>(argc>1?std::atoi(argv[1]):1024);
    Call(0x10bdc00);
    Call(0x109bca0);
    Call(0x109bc40);
    Call(0x109bbb0);
}
