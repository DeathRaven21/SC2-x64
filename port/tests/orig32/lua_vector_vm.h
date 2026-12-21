#pragma once
#include "script_state.h"
#include "../luavectors_fixture.h"

namespace luavectors {
using namespace script32;
template<class T> T* At(U address) { return reinterpret_cast<T*>(address); }
struct Original {
    State vm;
    U L=vm.Get();
    explicit Original(U extra=0) {
        static bool first=true;
        if (first) {
            Check(Call(0x5046e0)==0x15282b4 && *At<U>(0x15282b8)==1);
            Check(Call(0x1066630)==2 && *At<U>(0x15282b8)==2);
            U cell[2]{},arg[2]{P(vm.wrapper),1};
            Check(!CallSSE(0x50dc90,{P(arg)}));
            Check(Call(0x50df00,{},{floats::Bits(-2.75f),P(cell)})==P(cell));
            Check(cell[0]==3 && cell[1]==floats::Bits(-2.75f));
            Call(0x50df20,{},{L,cell[1]});
            Check(vm.Top()==1 && CallSSE(0x50dc90,{P(arg)})==cell[1]);
            Call(0x426690,{},{L,1});
            Call(0xecf870,{},{L,P("50.5")});
            Check(CallSSE(0x50dc90,{P(arg)})==floats::Bits(50.5f));
            Call(0x426690,{},{L,1});
            U* head=At<U>(0x1528288);
            for (U i=0;i<4+extra;++i) {
                U prior=*head;
                U* b=At<U>(Call(0x1066650+16*i));
                Check(*head==P(b) && b[4]==prior && !b[6]);
                Metadata(At<char>(b[1]),At<char>(b[2]),At<char>(b[3]));
            }
        }
        first=false;
        for (U addr=*At<U>(0x1528288);addr;addr=At<U>(addr)[4])
            Call(*At<U>(*At<U>(addr)),{0,addr},{P(vm.wrapper)});
        Check(!vm.Top());
    }
    void Run(const char* source) {
        if (!vm.Run(source) && !vm.Top()) return;
        std::fprintf(stderr,"Lua error %s\n",At<char>(Call(0x41b060,{},{L,U(-1)})));
        std::abort();
    }
    void Set(const char* name,Shape kind,const void* src) {
        U obj[5]{},w=P(vm.wrapper),p=P(src),b=P(obj),result=0;
        float copy[6];
        switch (kind) {
            case XY: result=Call(0x5049c0,{0,p},{b,w}); break;
            case XYZ: result=Call(0x504cf0,{0,w},{b,p}); break;
            case WXYZ: result=Call(0x504700,{0,w},{b,p}); break;
            case Point:
                Check(Call(0x505470,{P(copy),p})==P(copy));
                result=Call(0x5050d0,{0,0,0,0,0,P(copy)},{b,w});
                break;
            case Rect: result=Call(0x5056e0,{0,0,0,0,0,p},{b,w}); break;
            case RectInt: result=Call(0x505790,{0,0,0,0,0,p},{b,w}); break;
        }
        Check(result==b);
        Call(0xecf870,{},{L,P(name)});
        Call(0x4267e0,{0,b});
        Call(0x4709a0,{},{L,U(-10002)});
        Call(0x41f710,{0,b});
        Check(!vm.Top());
    }
    void Print(const char* name,Shape kind) {
        U obj[5]{};
        Call(0x46f8c0,{},{L,P(name)});
        Call(0x46f450,{0,P(obj)},{P(vm.wrapper),U(-1)});
        Call(0x426690,{},{L,1});
        static const U readers[]={0x504aa0,0x504de0,0x504800,0x5051a0,0x505850,0x505a30};
        static const int sizes[]={2,3,4,6,4,4};
        U out[6]{};
        Check(Call(readers[kind],{0,0,0,0,P(out),P(obj)})==P(out));
        for (int i=0;i<sizes[kind];++i) floats::Print(out[i]);
        Call(0x41f710,{0,P(obj)});
        Check(!vm.Top());
    }
};
} // namespace luavectors
