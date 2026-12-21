#include "bvser.h"
#include "../float_fixture.h"
#include "../../include/gpg/Geometry.h"

using namespace bvser32;
static U types[2];

static const char* Name(U t) {
    return reinterpret_cast<const char*>(Call(Slot(t,3),{0,t}));
}
static void Info(U t) {
    std::printf("%s %d %d %d %d",Name(t),Word(t+8),Word(t+12),
                Word(t+0x1c)!=0,Word(t+0x14)!=0);
    for (U p=Word(t+0x3c);p!=Word(t+0x40);p+=0x14)
        std::printf(" %s.%s.%d",reinterpret_cast<const char*>(Word(p)),Name(Word(p+4)),Word(p+8));
    std::putchar('\n');
}

static void Setup() {
    Redirect();
    Call(0xb5e800);
    Call(0x51c3f0);
    Call(0x51c5f0);
    Call(0x49a1c0);
    Call(0x49a410);
    types[0]=Lookup(0x152e0f8);
    types[1]=Lookup(0x152e0d8);
    for (U t:types) Info(t);
    Call(0xb661b0);
    for (U t:types) Info(t);
    Call(0x10671e0);
    floats::Print(*reinterpret_cast<const gpg::Vector3*>(Call(0x51c690)));
}

static void Save(FILE* file,gpg::Sphere& source,bool sphere,bool direct) {
    Writer a(file);
    if (direct) Call(Word(types[sphere]+0x14),{},{P(&a),P(&source),0,0});
    else a.Write(types[sphere],&source);
}

static void Load(FILE* file,gpg::Sphere& target,bool sphere,bool direct) {
    Reader a(file);
    if (direct) Call(Word(types[sphere]+0x1c),{},{P(&a),P(&target),0,0});
    else a.Read(types[sphere],&target);
}

#include "../boundsreflect_script.inc"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    int result=Run(argc>1 ? std::atoi(argv[1]) : 2048,"boundsreflect_orig.tmp");
    for (U t:types)
        if (Call(Slot(t,2),{0,t},{0})!=t || Word(t+0x3c) || Word(t+0x40)) std::abort();
    return result;
}
