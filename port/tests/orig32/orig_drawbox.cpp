#include "bvser.h"
#include "../float_fixture.h"
#include "../../include/gpg/Geometry.h"

using namespace bvser32;
struct Box { gpg::Vector3 center,axis[3],extent; };
static U type;

static void Setup() {
    Redirect();
    Call(0xb5e800);
    Call(0x51c3f0);
    Call(0x51c5f0);
    Call(0x49c500);
    Call(0x49c880);
    type=Lookup(0x152e198);
    Call(0xb661b0);
    std::printf("%s %d %d %d ",reinterpret_cast<const char*>(Call(Slot(type,3),{0,type})),
                Word(type+8),Word(type+0x1c)!=0,Word(type+0x14)!=0);
    Call(0x10671e0);
    Call(0x10647a0);
    floats::Print(*reinterpret_cast<const Box*>(Call(0x49c6e0)));
    std::putchar('\n');
}

static void Geometry(const Box& a,const Box& b) {
    using floats::Bits;
    using floats::Print;
    Box out{};
    auto s=Bits(a.extent.x);
    Call(0x49c310,{0,P(&out)},{P(&a.center),P(a.axis),P(a.axis+1),P(a.axis+2),s,
                               Bits(a.extent.y),Bits(a.extent.z)});
    Print(out);
    gpg::AxisAlignedBox bounds{};
    Call(0x49b9a0,{0,P(a.axis),P(&a.center)},{P(&bounds)});
    Print(bounds);
    gpg::Sphere sphere{};
    Call(0x49beb0,{0,P(&sphere)},{P(&a.center),s});
    Print(sphere);
    float segment[7]{};
    Call(0x49c4a0,{0,P(segment)},{P(&a.center),P(a.axis),s});
    Print(segment);
    gpg::Vector4 tuple{};
    Call(0x49bfa0,{0,P(&tuple)},{Bits(a.center.x),Bits(a.center.y),Bits(a.center.z),s});
    Print(tuple);
    gpg::Vector3 v{};
    Call(0x49c000,{},{P(&v),s,P(&b.center)});
    Print(v);
    Call(0x49da30,{0,P(&v)},{P(b.axis+2)});
    Print(v);
    Call(0x49da70,{0,P(&v)},{Bits(b.extent.y)});
    Print(v);
    gpg::Vector3 corners[8]{};
    Call(0x49ba20,{0,P(&a)},{P(corners)});
    Print(corners);
    Call(0x49b710,{0,P(&a),0,0,P(&bounds)});
    Print(bounds);
    Call(0x49b7a0,{0,P(&a),0,0,P(&bounds)},{P(&b)});
    Print(bounds);
}

static void Save(FILE* file,Box& source,bool direct) {
    Writer a(file);
    if (direct) Call(Word(type+0x14),{},{P(&a),P(&source),0,0});
    else a.Write(type,&source);
}

static void Load(FILE* file,Box& target,bool direct) {
    Reader a(file);
    if (direct) Call(Word(type+0x1c),{},{P(&a),P(&target),0,0});
    else a.Read(type,&target);
}

#include "../drawbox_script.inc"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    int result=Run(argc>1 ? std::atoi(argv[1]) : 2048,"drawbox_orig.tmp");
    if (Call(Slot(type,2),{0,type},{0})!=type || Word(type+0x3c) || Word(type+0x40)) std::abort();
    return result;
}
