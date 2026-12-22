#include "blueprint_types.h"

namespace {
using namespace bvser32;
using bptest::Check;

std::string Lexical(U type,U object) {
    U ref[]{object,type};
    reftest::Text text;
    Call(Slot(type,4),{0,type},{P(&text),P(ref)});
    return {reftest::Data(text),text.size};
}

void Probe(U descriptor,U targetId,int n) {
    U type=bptest::Describe(descriptor,4),target=Lookup(targetId);
    U idx=Call(Slot(type,6),{0,type});
    Check(idx && idx==Call(Slot(type,7),{0,type}));
    for (int i=0;i<n;++i) {
        U value[2]{},ref[2]{};
        if (i%3) Call(Word(target+0x48),{},{P(value)});
        U object=value[0];
        Call(Slot(idx,2),{0,idx},{P(value),U(i%2)});
        Call(Slot(idx,3),{0,idx},{P(value),0});
        U count=Call(Slot(idx,1),{0,idx},{P(value)});
        Check(value[0]==object && count==U(bool(object)));
        Call(Slot(idx,0),{0,idx},{P(ref),P(value),U((i%7)-3)});
        Check(ref[0]==object && ref[1]==target);
        auto text=Lexical(type,P(value));
        Check(text==(object ? "["+Lexical(target,object)+"]":"NULL"));
        std::printf("%u/%s ",count,bptest::Name(ref[1]));
        if (object) Call(Word(target+0x50),{},{object});
    }
    std::putchar('\n');
    bptest::ReleaseType(type);
}
}

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    int n=argc>1 ? std::atoi(argv[1]):256;
    ClassicLocale32 locale;
    bvser32::Redirect();
    for (U f:{0x1084b50,0x1083b10,0x1083dc0,0x1080000,0x1080020,0x1080040,0xb661b0}) Call(f);
    Probe(0x155d250,0x155d140,n);
    Probe(0x155d294,0x155d0f0,n);
    Probe(0x155d2d4,0x155d11c,n);
    for (U f:{0x10b1e40,0x10b1e70,0x10b1ea0,0x10b2050,0x10b20b0,0x10b2110,
              0x10b66f0,0x10b6260,0x10b7810}) Call(f);
}
