#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <vector>

namespace stitarget {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Record { int type; U id; gpg::Vector3 position; };
static_assert(sizeof(Record)==20);

template<class Test> int Run(int argc,char** argv,const char* path) {
    U count=argc>1 ? U(std::atoi(argv[1])) : 1024;
    Test t;
    floats::Random r{0x612fe0};
    std::vector<Record> source;
    for (U i=0;i<count;++i) {
        int type=i%4==3 ? int(r.Next()) : int(i%4);
        source.push_back({type,r.Next(),{r.Finite(),r.Finite(),r.Finite()}});
    }
    auto* f=std::fopen(path,"w+b");
    Check(f);
    t.Save(f,source);
    std::rewind(f);
    for (int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
    std::putchar('\n');
    std::rewind(f);
    t.Load(f,source);
    Check(!std::ferror(f) && !std::fclose(f) && !std::remove(path));
    return 0;
}

inline long long Bits(const Record& v) {
    return static_cast<long long>(v.type)*4294967296LL+v.id;
}
inline void Validate(const Record& src,const Record& out,int repeated,long long bits) {
    Record expected{src.type,0xfedcba98,{33,-88,11}};
    if (src.type==1) expected.id=src.id;
    if (src.type==2) expected.position=src.position;
    Check(repeated==src.type && Bits(src)==bits && !std::memcmp(&expected,&out,sizeof out));
    floats::Print(out);
    std::putchar('\n');
}
} // namespace stitarget
