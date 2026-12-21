#include "bvser.h"
#include "../colreflect_fixture.h"

namespace colreflect {
using bvser32::Word;
using bvser32::Slot;
using bvser32::Lookup;
struct Box { Vector3 center,axis[3],extent; };
static U shape,base,primitives32[2];

static const char* Name(U t) {
    return reinterpret_cast<const char*>(Call(Slot(t,3),{0,t}));
}
static void Describe(U t,U size) {
    std::printf("%s %d %d %d%d%d%d%d",Name(t),Word(t+8)==size,Word(t+12),
        !!Word(t+16),!!Word(t+20),!!Word(t+24),!!Word(t+28),!!Word(t+80));
    for (U p=Word(t+0x2c);p<Word(t+0x30);p+=20)
        std::printf(" %s.%s.%d",Name(Word(p+4)),reinterpret_cast<const char*>(Word(p)),Word(p+8));
    std::putchar('\n');
}
static void Init() {
    bvser32::Redirect();
    for (U fn:{0xb5e800,0x51c3f0,0x51c5f0,0x49a1c0,0x49a410,0x49c500,0x49c880}) Call(fn);
    // Exercise the out-of-line initializers and unlinks before normal startup.
    for (U fn:{0x5310b0,0x52fa20,0x5315b0,0x52fa50,
               0x5301b0,0x530210,0x531200,0x530240,0x530310,0x530340,0x531260,0x530370,
               0x5304d0,0x530500,0x5312c0,0x530530,0x530ce0,0x530d50,0x5313b0,0x530d80,
               0x530e50,0x530e80,0x531410,0x530eb0,0x531020,0x531050,0x531470,0x531080}) Call(fn);
    for (U fn:{0x10675d0,0x10675f0,0x1067630,0x1067650,0x1067670,0x10676a0,0x10676e0,
               0x1067720,0x1067740,0x1067770,0x10677b0}) Call(fn);
    shape=Call(0x5315e0);
    base=Call(0x531900);
    primitives32[0]=Call(0x531600);
    primitives32[1]=Call(0x531620);
    Check(shape==Lookup(0x1533710) && base==Lookup(0x1533734));
    Check(primitives32[0]==Lookup(0x153375c) && primitives32[1]==Lookup(0x1533794));
    Check(Call(Slot(shape,8),{0,shape})==shape);
    std::printf("%s",reinterpret_cast<const char*>(Word(shape+0x64)));
    for (U p=Word(shape+0x6c);p<Word(shape+0x70);p+=8)
        std::printf(" %d=%s",Word(p),reinterpret_cast<const char*>(Word(p+4)));
    std::putchar('\n');
    for (auto text:{"COLSHAPE_None","Box","sPhErE","COLSHAPE_Box|2","unknown"}) {
        int n=50;
        U ref[]{P(&n),shape};
        Print(Call(Slot(shape,5),{0,shape},{P(ref),P(text)})&255);
        Print(n);
    }
    for (int phase=0;phase<2;++phase) {
        if (phase) Call(0xb661b0);
        Describe(shape,4);
        Describe(base,4);
        Describe(primitives32[0],32);
        Describe(primitives32[1],76);
    }
    for (U fn:{0x52f8c0,0x52f8a0,0x52fb60,0x52fb00,0x52fca0,0x52fc40,0x530650,0x5305f0}) {
        U type[30]{};
        if (fn<0x52fa80) Call(0x41f430,{},{P(type)});
        else Call(0xb5cb00,{0,P(type)});
        if (fn==0x52fc40 || fn==0x5305f0) {
            Call(fn==0x52fc40 ? 0x52fce0:0x530690,{P(type)});
            Check(Word(type[11]+4)==base);
        }
        Call(fn,{0,P(type),0,0,P(type)},{0});
        Check(*type==0x131f4a4);
    }
    for (U fn:{0x52fba0,0x530d40,0x531790,0x5317a0,0x5318e0,0x5318f0}) Call(fn);
}
static void Test(primitives::Sample<Box> s,U index) {
    bool box=index&1;
    U t=primitives32[box],obj[19]{};
    Call(0x5314d0,{P(obj)});
    Check(*obj==0x134c4c4);
    if (box) Call(0x531320,{P(&s.box),0,0,0,P(obj),P(&s.velocity0)});
    else Call(0x531110,{0,P(&s.sphere),P(&s.velocity0)},{P(obj)});
    U ref[2]{},null[2]{};
    for (auto* r:{ref+0,null+0}) {
        U p=r==ref ? P(obj):0;
        Call(box ? 0x5318b0:0x531760,{p,0,0,0,P(r)});
        Check(r[0]==p && r[1]==t);
    }
    U mode=(index/2)%4;
    int value=EnumValue(index),loaded=29;
    U geometry=box ? P(&s.box):P(&s.sphere);
    {
        bvser32::Writer a(file);
        a.Write(shape,&value);
        if (mode==0) {
            for (auto* r:{ref+0,null+0,ref+0})
                Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(r),1,0});
        } else if (mode==1) {
            U result[]{0,1};
            Call(Word(t+16),{},{P(&a),P(obj),0,0,P(result)});
            Check(result[0]==1 && result[1]==1);
            Call(Word(t+20),{},{P(&a),P(obj),0,0});
        } else if (mode==2) {
            Check(Call(box ? 0x531810:0x5316a0,{0,0,0,0,0,P(&a)},{geometry,0})==P(&a));
        } else {
            Call(box ? 0x5319c0:0x531950,{},{P(&a),geometry,0});
        }
    }
    Trace(mode==1 && index%3==0);
    bvser32::Reader a(file);
    a.Read(shape,&loaded);
    Check(loaded==value);
    Print(loaded);
    U object=0,storage[15]{};
    if (mode==0) {
        U p=Call(0xb66610,{},{P(&a),0});
        object=Word(p);
        Check(object && Word(p+4)==t && Word(p+16)==1);
        Check(!Word(Call(0xb66610,{},{P(&a),0})));
        Check(Word(Call(0xb66610,{},{P(&a),0}))==object);
    } else if (mode==1) {
        U result[]{0,0,0,0,0,1};
        Call(Word(t+24),{},{P(&a),0,0,P(result)});
        object=result[0];
        Check(object && result[1]==t && result[4]==1 && result[5]==1);
        Call(Word(t+28),{},{P(&a),object,0,0});
    } else {
        U dest=P(storage);
        Check(Call(box ? 0x531860:0x531710,{0,dest})==dest);
        if (mode==2) Check(Call(box ? 0x531870:0x531720,{P(&a)},{dest,0})==P(&a));
        else Call(box ? 0x531990:0x531920,{0,0,0,0,P(&a)},{dest,0});
    }
    U data=object ? object+4:P(storage);
    if (box) Print(*reinterpret_cast<const Box*>(data));
    else Print(*reinterpret_cast<const Sphere*>(data));
    if (object) {
        Vector3 offset{};
        Call(Slot(object,4),{0,object},{P(&offset)});
        Print(offset);
        if (mode==1) Call(Word(t+80),{},{object});
    }
}
} // namespace colreflect

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    colreflect::Init();
    int rc=colreflect::Run<colreflect::Box>(argc,argv,colreflect::Test,"colreflect32.tmp");
    for (uint32_t fn:{0x109cce0,0x109ccb0,0x109cc80,0x109cc20,0x109cbf0,0x109cbc0,0x109cb90,
                      0x109cb30,0x109cad0,0x109caa0,0x109ca90}) Call(fn);
    return rc;
}
